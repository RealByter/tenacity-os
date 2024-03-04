ENTRY(_start)

SECTIONS {
    . = 0x0;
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

    . = 0x0;
    .headers : {
        *(.headers)
    }
}