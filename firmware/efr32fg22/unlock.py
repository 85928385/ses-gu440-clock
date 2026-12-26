"""Series 2 DCI status & unlock/erase helper for EFR32FG22 (RFRTx023L).

Supports nRST-less recovery with automatic USB unplug/replug polling to
defeat SWD parasitic back-powering (observed 3.13 V on VDD when only 3.3 V
is unplugged).

Usage:
  python unlock.py                  # read-only: watch & read SE lock status
  python unlock.py --erase          # interactive confirm, then DEVICE_ERASE
  python unlock.py --erase --yes    # skip confirmation prompt
  python unlock.py --timeout 180    # custom polling timeout (seconds)

Set PROBE_ID to select a specific probe when multiple CMSIS-DAP / DAPLink
probes are connected.
"""
import argparse
import os
import sys
import time
from pyocd.core.helpers import ConnectHelper
from pyocd.core.session import Session
from pyocd.probe.debug_probe import DebugProbe

DCI_WDATA = 0x1000
DCI_RDATA = 0x1004
DCI_STATUS = 0x1008
DCI_ID = 0x10FC
WPENDING = 0x0001
RDATAVALID = 0x0100
EXPECTED_DPIDR = 0x6BA02477
EXPECTED_DCIID = 0x000DC11D


def select_probe(serial=None):
    wanted = serial or os.getenv("PROBE_ID") or os.getenv("FLASH_PRO_ID")
    probes = [
        p for p in ConnectHelper.get_all_connected_probes(blocking=False)
        if not wanted or p.unique_id == wanted
    ]
    if not probes:
        return None
    if len(probes) > 1:
        names = ", ".join(f"{p.description} ({p.unique_id})" for p in probes)
        raise RuntimeError(f"Multiple probes found; set --serial or PROBE_ID: {names}")
    return probes[0]


def clear_sticky(probe):
    try:
        probe.write_dp(0x00, 0x1E)
    except Exception:
        pass


def dci_select(probe):
    probe.write_dp(0x08, 0x01000000)       # AP 1, bank 0
    probe.write_ap(0x01000000, 0x22000002) # CSW = 32-bit, no inc


def dci_read(probe, offset):
    probe.write_dp(0x08, 0x01000000)
    probe.write_ap(0x01000004, offset)
    return probe.read_ap(0x0100000C)


def dci_write(probe, offset, val):
    probe.write_dp(0x08, 0x01000000)
    probe.write_ap(0x01000004, offset)
    probe.write_ap(0x0100000C, val)


def dci_status(probe):
    return dci_read(probe, DCI_STATUS)


def dci_drain(probe):
    for i in range(16):
        st = dci_status(probe)
        if not (st & RDATAVALID):
            return
        v = dci_read(probe, DCI_RDATA)
        print(f"  drain[{i}]: RDATA=0x{v:08x} (STATUS=0x{st:08x})", flush=True)


def dci_write_word(probe, word, timeout=1.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        st = dci_status(probe)
        if st & WPENDING:
            time.sleep(0.005)
            continue
        if st & RDATAVALID:
            stale = dci_read(probe, DCI_RDATA)
            print(f"  (drained stale RDATA=0x{stale:08x} before 0x{word:08x})", flush=True)
            continue
        dci_write(probe, DCI_WDATA, word)
        return
    raise RuntimeError(f"DCI write timeout for 0x{word:08x}")


def dci_read_word(probe, timeout=2.0):
    t0 = time.time()
    st = 0
    while time.time() - t0 < timeout:
        st = dci_status(probe)
        if st & RDATAVALID:
            return dci_read(probe, DCI_RDATA)
        time.sleep(0.005)
    raise RuntimeError(f"DCI read timeout (last STATUS=0x{st:08x})")


def read_se_status(probe):
    print("--- DCI READ_SE_STATUS (0xFE010000) ---", flush=True)
    dci_drain(probe)
    dci_write_word(probe, 8)
    dci_write_word(probe, 0xFE010000)
    hdr = dci_read_word(probe, timeout=2.0)
    print(f"  header = 0x{hdr:08x}", flush=True)
    if hdr & 0xFFFF0000:
        print(f"  SE status cmd error: 0x{hdr:08x}", flush=True)
        return None
    length = hdr & 0xFFFF
    nwords = (length - 4) // 4
    arr = []
    for i in range(nwords):
        w = dci_read_word(probe, timeout=1.0)
        arr.append(w)
        print(f"  sestatus[{i}] = 0x{w:08x}", flush=True)
    idx = 7 if length == 0x28 else 3
    if idx < len(arr):
        dl = arr[idx]
        print(f"  Debug lock (config):    {'Enabled' if (dl & 0x01) else 'Disabled'}", flush=True)
        print(f"  Device erase:           {'Enabled' if (dl & 0x02) else 'Disabled'}", flush=True)
        print(f"  Secure debug:           {'Enabled' if (dl & 0x04) else 'Disabled'}", flush=True)
        print(f"  Debug lock (hw status): {'Enabled' if (dl & 0x20) else 'Disabled'}", flush=True)
        return dl
    return None


def read_ap0(probe, addr):
    probe.write_dp(0x08, 0x00)
    probe.write_ap(0x00, 0x23000052)
    probe.write_ap(0x04, addr)
    return probe.read_ap(0x0C)


def power_up(probe):
    clear_sticky(probe)
    probe.write_dp(0x04, 0x50000000)
    stat = 0
    for _ in range(40):
        stat = probe.read_dp(0x04)
        if (stat & 0xA0000000) == 0xA0000000:
            break
        time.sleep(0.002)
    return stat


def connect_dci(deadline, serial=None):
    probe = None
    while time.time() < deadline:
        probe = select_probe(serial)
        if probe is None:
            time.sleep(0.05)
            continue
        Session(probe, auto_open=False, connect_mode="attach", target_override="cortex_m")
        print(f"PROBE_ONLINE: {probe.product_name} ({probe.unique_id})", flush=True)
        connected_ok = False
        try:
            probe.open()
            probe.set_clock(400_000)
            probe.connect(DebugProbe.Protocol.SWD)
            tries = 0
            while time.time() < deadline:
                tries += 1
                try:
                    probe.swj_sequence(56, (1 << 56) - 1)
                    probe.swj_sequence(16, 0xE79E)
                    probe.swj_sequence(56, (1 << 56) - 1)
                    probe.swj_sequence(8, 0x00)
                    dpidr = probe.read_dp(0x00)
                    if dpidr != EXPECTED_DPIDR:
                        continue
                except Exception as e:
                    msg = str(e).lower()
                    if any(k in msg for k in ("usb", "pipe", "no such device", "not found", "transfer failed", "io error", "could not open")):
                        print(f"PROBE_OFFLINE ({e}), waiting for replug...", flush=True)
                        break
                    if tries % 1000 == 0:
                        print(f"  ... {tries} tries, rem {deadline - time.time():.0f}s", flush=True)
                    time.sleep(0.001)
                    continue
                print(f"CONNECTED on try {tries}! DPIDR = 0x{dpidr:08x}", flush=True)
                try:
                    stat = power_up(probe)
                    print(f"CTRL/STAT = 0x{stat:08x}", flush=True)
                    dci_select(probe)
                    dci_id = dci_read(probe, DCI_ID)
                    dci_st = dci_status(probe)
                    print(f"DCIID = 0x{dci_id:08x}, STATUS = 0x{dci_st:08x}", flush=True)
                    if dci_id != EXPECTED_DCIID:
                        print(f"  (unexpected DCIID 0x{dci_id:08x}, retrying...)", flush=True)
                        time.sleep(0.02)
                        continue
                    connected_ok = True
                    return probe
                except Exception as e:
                    print(f"  (transient err after DPIDR: {e} - continuing...)", flush=True)
                    time.sleep(0.02)
        except Exception as e:
            print(f"PROBE_ERR ({e}), waiting for replug...", flush=True)
            time.sleep(0.1)
        finally:
            if not connected_ok and probe is not None:
                try:
                    probe.close()
                except Exception:
                    pass
    return None


def main():
    parser = argparse.ArgumentParser(description="EFR32FG22 Series 2 DCI status & unlock/erase helper")
    parser.add_argument("--erase", action="store_true", help="Send DEVICE_ERASE (0x430F0000) to wipe flash and clear debug lock")
    parser.add_argument("--yes", action="store_true", help="Skip interactive confirmation prompt for --erase")
    parser.add_argument("--timeout", type=float, default=180.0, help="Max polling time in seconds (default: 180)")
    parser.add_argument("--serial", help="Probe unique ID (optional; overrides PROBE_ID)")
    parser.add_argument("--factory-only", action="store_true",
                        help="Erase only a confirmed factory lock. Exit 10 if already unlocked.")
    args = parser.parse_args()

    if args.erase and not args.yes:
        print("WARNING: DEVICE_ERASE will PERMANENTLY wipe the factory firmware on EFR32FG22.")
        print("         Do NOT use this to upgrade clock firmware (use device.py flash instead).")
        ans = input("Type ERASE to continue: ").strip()
        if ans != "ERASE":
            print("Aborted.")
            return 1

    print(
        f"USB_WATCH_START (erase={args.erase}, max {args.timeout:.0f}s)\n"
        "Tip: unplug/replug the probe USB (wait ~2s) for a true cold power-cycle\n"
        "     because SWD lines can back-power VDD (~3.1 V).",
        flush=True,
    )
    deadline = time.time() + args.timeout
    probe = connect_dci(deadline, args.serial)
    if probe is None:
        print("ABORT: failed to lock onto DCI before timeout", flush=True)
        return 3

    try:
        dl = read_se_status(probe)
        if not args.erase:
            return 0
        if args.factory_only:
            if dl == 0x02:
                return 10
            if dl != 0x27:
                print("Unknown or transitional lock state. Power-cycle and check the board.")
                return 4
        if dl is not None and not (dl & 0x02):
            print("ABORT: Device erase is DISABLED on this chip (permanent lock)!", flush=True)
            return 4

        print("--- SENDING DCI DEVICE_ERASE (0x430F0000) ---", flush=True)
        dci_drain(probe)
        dci_write_word(probe, 8)
        dci_write_word(probe, 0x430F0000)
        print("  sent [8, 0x430F0000], waiting for response (up to 5s)...", flush=True)
        try:
            resp = dci_read_word(probe, timeout=5.0)
            print(f"  ERASE RESPONSE = 0x{resp:08x}", flush=True)
            if resp == 0x00000004:
                print("  SE_RESPONSE_OK! Now unplug/replug the probe USB once to release the hw lock.", flush=True)
            elif args.factory_only:
                print("Erase not confirmed. Stopping.")
                return 5
            elif resp == 0x00010004:
                print("  SE_RESPONSE_INVALID_COMMAND - cold power-cycle and retry.", flush=True)
                return 5
        except Exception as e:
            print(f"  (response read: {e} - chip may have reset itself on erase)", flush=True)

            if args.factory_only:
                return 5

        # Quick AP0 check; if still locked, user needs one cold power-cycle.
        time.sleep(2.0)
        unlocked = False
        try:
            power_up(probe)
            for name, addr in (("CPUID", 0xE000ED00), ("DEVINFO_PART", 0x0FE08004), ("FLASH_0", 0x00000000)):
                try:
                    v = read_ap0(probe, addr)
                    st = probe.read_dp(0x04)
                    if st & 0x20:
                        clear_sticky(probe)
                        print(f"  {name}: STICKYERR", flush=True)
                    else:
                        print(f"  {name} = 0x{v:08x}", flush=True)
                        if name == "FLASH_0" and v == 0xFFFFFFFF:
                            unlocked = True
                except Exception as e:
                    print(f"  {name}: err {e}", flush=True)
                    clear_sticky(probe)
        except Exception as e:
            print(f"  (post-erase check skipped: {e})", flush=True)

        if unlocked:
            print("RESULT: UNLOCKED (FLASH[0x00] = 0xffffffff)!", flush=True)
        else:
            print("NEXT STEP: Unplug/replug the probe USB once (wait ~2s), then run `python unlock.py` to confirm.", flush=True)
        return 0
    finally:
        try:
            probe.close()
        except Exception:
            pass


if __name__ == "__main__":
    sys.exit(main())
