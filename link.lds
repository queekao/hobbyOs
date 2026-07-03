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
    /* Kernel starts at 0xffff000000080000 */
    . = 0xffff000000080000;

    /* .text contains executable instructions */
    .text : {
        *(.text)
    }

    /* Read-only data. */
    .rodata : {
        *(.rodata)
    }

    /* Move the current address to the next multiple of 16. */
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

    /*Current position of the end of the kernel*/
    kernel_end = .;
    end = .;
}
