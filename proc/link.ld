ENTRY(main)

SECTIONS {
    . = 0;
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