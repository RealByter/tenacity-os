ENTRY(main)
SECTIONS
{
    . = 0x0; /* Set image base to 0 */
    . = ALIGN(0x200); /* Align sections to 512 bytes */

    .text :
    {
        *(.text)
    }

    . = ALIGN(0x200);
    .data :
    {
        *(.data)
    }

    . = ALIGN(0x200);
    .bss :
    {
        *(.bss)
    }
}