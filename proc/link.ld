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

    .data : {
        *(.data)
    }

    .bss : {
        *(.bss)
    }
}