OUTPUT_ARCH(riscv)
ENTRY(_start)
MEMORY {
    rom (rx) : ORIGIN = 0, LENGTH = 48K
    ram (rw) : ORIGIN = 0x10000, LENGTH = 16K
}
SECTIONS {
    .text : {
        KEEP(*(.start))
        *(.text .text.*)
        *(.rodata .rodata.* .srodata .srodata.*)
        . = ALIGN(4);
    } > rom
    .data : {
        _data_start = .;
        *(.data .data.* .sdata .sdata.*)
        . = ALIGN(4);
        _data_end = .;
    } > ram AT>rom
    _data_image = LOADADDR(.data);
    .bss (NOLOAD) : {
        _bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > ram
    _stack_top = ORIGIN(ram) + LENGTH(ram);
    ASSERT(_bss_end <= _stack_top - 4096, "less than 4 KiB available for stack")
}
