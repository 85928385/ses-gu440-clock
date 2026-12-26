set -eu
cd "$(dirname "$0")"
mkdir -p build
name=clock
flags=""
if [ "${1:-}" = auto ]; then name=auto; flags="-DJS_FAST -DJS_CLEAN -DPANEL_AUTO"; fi
if [ "${1:-}" = fs ]; then name=fs; flags=-DPANEL_FS; fi
if [ "${1:-}" = trial ]; then name=trial; flags="-DPANEL_TRIAL -DJS_FAST -DJS_CLEAN"; fi
if [ "${1:-}" = quick ]; then name=quick; flags=-DJS_FAST; fi
if [ "${1:-}" = clean ]; then name=clean; flags="-DJS_FAST -DJS_CLEAN"; fi
arm-none-eabi-gcc $flags -Wall -Wextra -Os -mcpu=cortex-m33 -mthumb -mfloat-abi=soft -ffreestanding -nostdlib -I. -I../cc2510 -Tclock.ld -Wl,-Map=build/$name.map clock.c -lgcc -o build/$name.elf
arm-none-eabi-objcopy -O binary build/$name.elf build/$name.bin
arm-none-eabi-size build/$name.elf