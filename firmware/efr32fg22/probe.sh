set -eu
cd "$(dirname "$0")"
mkdir -p build
arm-none-eabi-gcc -Os -mcpu=cortex-m33 -mthumb -mfloat-abi=soft -nostdlib -ffreestanding -I../cc2510 -Wl,-Tdata=0x20006000,-Ttext=0x20000000,-e,entry "${1:-probe}.c" -o build/${1:-probe}.elf
arm-none-eabi-objcopy -O binary build/${1:-probe}.elf build/${1:-probe}.bin
arm-none-eabi-nm build/${1:-probe}.elf | grep ' T entry' >build/${1:-probe}.start
