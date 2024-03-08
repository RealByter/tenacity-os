ENTRY(main)

SECTIONS {
    . = 0x200000;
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