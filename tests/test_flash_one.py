"""Offline tests only. No USB enumeration."""
import sys
import unittest
from pathlib import Path
from unittest.mock import Mock, patch
from types import SimpleNamespace

root = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(root / "tools"), str(root / "firmware/efr32fg22")]
import flash_one as app
import repair_nfc
import device
import unlock


class Install(unittest.TestCase):
    @patch.object(app.cc_install, "install")
    def test_cc(self, install):
        for status, expected in [("0xb6 locked=True", ["id", "erase", "flash"]),
                                 ("0xb2 locked=False", ["id", "flash"]),
                                 ("0xff locked=True", ["id"])]:
            with patch.object(app.subprocess, "run") as run:
                run.return_value.stdout = (
                    "CC Debug v1: GPIO16 DD, GPIO17 DC, GPIO6 RESET_N\r\n"
                    "CC2510 0x81 rev 0x04 status " + status + "\r\n"
                )
                if len(expected) == 1:
                    with self.assertRaises(RuntimeError):
                        app.flash_cc("tool", "driver", "helper", "image")
                else:
                    app.flash_cc("tool", "driver", "helper", "image")
                    install.assert_called_once_with("driver", "erase" in expected, "helper", "image")
                install.reset_mock()
                calls = [c.args[0] for c in run.call_args_list]
                self.assertEqual([c[3] for c in calls], ["id"])
                self.assertTrue(all("--drive-reset" in c for c in calls))

    def test_cc_missing_or_conflicting_status(self):
        for output in ["CC Debug v1: GPIO16 DD, GPIO17 DC, GPIO6 RESET_N",
                       "CC2510 0x81 rev 0x04 status 0xb6 locked=True\n"
                       "CC2510 0x81 rev 0x04 status 0xb2 locked=False"]:
            with patch.object(app.subprocess, "run") as run:
                run.return_value.stdout = output
                with self.assertRaises(RuntimeError):
                    app.flash_cc("tool", "driver", "helper", "image")
                run.assert_called_once()

    def test_factory_gate(self):
        for state, result in [(None, 4), (0x02, 10), (0xff, 4), (0x22, 4)]:
            with patch.object(sys, "argv", ["unlock", "--factory-only", "--erase", "--yes"]),                  patch.object(unlock, "connect_dci", return_value=Mock()),                  patch.object(unlock, "read_se_status", return_value=state),                  patch.object(unlock, "dci_write_word") as send:
                self.assertEqual(unlock.main(), result)
                send.assert_not_called()

    def test_efr(self):
        for result in (0, 10, 5):
            with patch.dict(app.os.environ), patch.object(unlock, "select_probe", return_value=SimpleNamespace(unique_id="test")),                  patch.object(app.subprocess, "run", return_value=SimpleNamespace(returncode=result)),                  patch.object(device, "connect") as conn, patch.object(device, "check"),                  patch.object(device, "program") as program, patch.object(device, "sync") as sync,                  patch.object(device, "status"), patch.object(app.time, "sleep"):
                t = conn.return_value.__enter__.return_value.target
                t.read32.return_value = 0xffffffff
                if result == 5:
                    with self.assertRaises(RuntimeError):
                        app.flash_efr(b"image")
                    conn.assert_not_called()
                    program.assert_not_called()
                else:
                    app.flash_efr(b"image")
                    program.assert_called_once_with(t, b"image", erase_main=True)
                    sync.assert_called_once_with(t)

    def test_main_flash(self):
        class Target:
            def __init__(self, fail):
                self.mem = bytearray(0x40000)
                self.fail = fail
            def halt(self): pass
            def flush(self): pass
            def read32(self, addr): return 8
            def read_memory_block8(self, addr, size): return self.mem[addr:addr+size]
            def write32(self, addr, val):
                if addr == 0x40030014:
                    self.pos = val
                if addr == 0x40030010 and val == 2 and not self.fail:
                    self.mem[self.pos:self.pos+8192] = b"\xff"*8192
                if addr == 0x40030018:
                    self.mem[self.pos:self.pos+4] = val.to_bytes(4, "little")
                    self.pos += 4
        image = app.checked_image("EFR32FG22", "JS")[1]
        t = Target(False)
        device.program(t, image, erase_main=True)
        self.assertEqual(t.mem, image.ljust(0x40000, b"\xff"))
        with self.assertRaisesRegex(RuntimeError, "Erase verify failed"):
            device.program(Target(True), image, erase_main=True)
        with self.assertRaisesRegex(RuntimeError, "Unexpected DEVINFO"):
            device.check(t)



class CherryProduction(unittest.TestCase):
    def test_repair(self):
        from contextlib import nullcontext
        helper=app.checked_image("CC2510","AUTO",True)[1]
        image=app.checked_image("CC2510","AUTO")[1]
        for error in (0,6):
            cc,p=Mock(),Mock()
            cc.connect.return_value=nullcontext(p)
            mem=bytearray(image)
            cc.flash_read.side_effect=lambda p,a,n:mem[a:a+n]
            log=bytearray(32)
            log[:2]=b'G\x04'
            log[7]=0x55
            def command(op,payload=b'',length=0):
                if op==14:return bytes(log)
                if op==12 and len(payload)==10:
                    self.assertEqual(payload[:6],b'\0\0NFC!')
                    log[:8]=bytes([168,0,error,0 if error else 119])+payload[6:]
            p.command.side_effect=command
            def write(cc,p,data,label,count,start):
                mem[:count*1024]=data.ljust(count*1024,b'\xff')
            with patch.object(repair_nfc.ci,'enter'),patch.object(repair_nfc.ci,'write_image',side_effect=write),patch.object(app.time,'sleep'):
                if error:
                    with self.assertRaisesRegex(RuntimeError,'NFC'):repair_nfc.repair(cc,helper,[image])
                else:repair_nfc.repair(cc,helper,[image])
            self.assertEqual(mem,image)

    def simulate(self, locked, bad_report=False, nfc=(0,119), lost_nonce=False):
        from contextlib import nullcontext
        cc = Mock()
        p = Mock()
        cc.connect.return_value = nullcontext(p)
        p.enter.side_effect = ([(4, 0xb6)] if locked else []) + [(4, 0xb2)]*2
        p.identify.return_value = (4, 0xb6)
        mem = bytearray([255])*32768
        stage = bytearray()
        pages = []
        def command(op, payload=b"", length=0):
            if op == 10:
                self.assertTrue(locked)
                return bytes([54,1,182,24])
            if op == 11:
                return bytes([90,165])
            if op == 12:
                self.assertEqual(len(stage), int.from_bytes(payload[:2],"big"))
                stage.extend(payload[2:])
            if op == 13:
                self.assertEqual(len(stage),1024)
                self.assertEqual(payload[1:],b"\1WRITE")
                pages.append(payload[0])
                start=payload[0]*1024
                mem[start:start+1024]=stage
                stage.clear()
            if op == 3 and stage[:4] == b"W25X":
                self.nonce=bytes(stage[4:])
                stage.clear()
            if op == 14:
                return bytes([167, int(bad_report), *nfc])+(bytes(4) if lost_nonce else self.nonce)+bytes(24)
            if op == 15:
                self.assertEqual(stage[:2],b"GD")
        p.command.side_effect=command
        cc.flash_read.side_effect=lambda p,a,n:mem[a:a+n]
        helper=app.checked_image("CC2510","JS",True)[1]
        data=app.checked_image("CC2510","JS")[1]
        with patch.object(app.time,"sleep"):
            if lost_nonce or bad_report or nfc!=(0,119):
                with self.assertRaisesRegex(RuntimeError,"回执" if lost_nonce else "W25X10" if bad_report else "NFC"):
                    app.cc_install.install(cc, locked, helper, data)
                self.assertEqual(mem[:len(helper)],helper)
            else:
                app.cc_install.install(cc, locked, helper, data)
                self.assertEqual(mem,data.ljust(32768,b"\xff"))
                self.assertEqual(pages[-31:],list(reversed(range(31))))

    def test_success_codes_without_request_id(self):
        with patch.object(app.cc_install.secrets, "token_bytes", return_value=b"abcd"):
            self.simulate(False,lost_nonce=True)

    def test_js_auto_entry(self):
        for mode in ("JS", "AUTO"):
            self.assertEqual(app.checked_image("CC2510", mode)[0].name, "auto.bin")
        self.assertEqual(app.IMAGES["CC2510"]["FS"], "canvas.bin")
        self.assertEqual(app.IMAGES["EFR32FG22"]["JS"], "clean.bin")

    def test_production(self):
        self.simulate(True)
        self.simulate(False)
        self.simulate(False,True)
        self.simulate(False,nfc=(0,0))
        self.simulate(False,nfc=(6,0))


if __name__ == "__main__":
    unittest.main()
