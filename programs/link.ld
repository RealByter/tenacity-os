ENTRY(main)

SECTIONS {
    . = 0x800000;
    .headers : {
        *(.headers)
    }

    .text : {
        *(.text)
        *(.rodata)
    }

    . = 0x801000; 
    .data : {
        *(.data)
    }

    .bss : {
        *(.bss)
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        __bss_end = .;
    }

    _PROG_END_ = .;
}