/*
This file decide:
Where code goes
Where data goes
Where BSS goes
What the entry point is
What symbols exist
*/
ENTRY(start)
SECTIONS
{
    . = 0x400000;

    /* .text contains executable instructions */
    .text : {
        *(.text)
    }

    /* Read-only data. */
    .rodata : {
        *(.rodata)
    }

    . = ALIGN(16);
    .data : {
        *(.data)
    }

    /* Contains uninitialized globals. */
    .bss : {
        bss_start = .;
        *(.bss)
        bss_end = .;
    }

    end = .;
}
