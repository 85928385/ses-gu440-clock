MEMORY {
    ROM (rx) : ORIGIN = 0, LENGTH = 240K
    RAM (rw) : ORIGIN = 0x20000000, LENGTH = 24K
}
SECTIONS {
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > ROM
    .data : { _data = .; *(.ramfunc*) *(.data*) . = ALIGN(4); _edata = .; } > RAM AT> ROM
    _load = LOADADDR(.data);
    .bss (NOLOAD) : { _bss = .; *(.bss*) *(COMMON) . = ALIGN(4); _end = .; } > RAM
}
