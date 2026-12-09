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

    .data : {
        *(.data)
    }

    /* End of file-backed kernel bytes; the disk image is appended here. */
    kernel_file_end = ADDR(.data) + SIZEOF(.data);

    /* Contains uninitialized globals. disk.img*/
    /*. = ALIGN(16);*/
    .bss : {
        bss_start = .;
        *(.bss)
        bss_end = .;
    }

    /*Current position of the end of the kernel*/
    kernel_end = .;
    end = .;
}
