.section .text
.global writeu
.global sleepu

writeu:
    sub sp, sp, #16
    mov x8, #0

    stp x0, x1, [sp]
    mov x0, #2
    mov x1, sp
    svc #1234

    add sp, sp, #16 // Restore the state of stack
    ret

sleepu:
    sub sp, sp, #8
    mov x8, #1
    
    str x0, [sp]
    mov x0, #1
    mov x1, sp
    svc #1234 // Execute svc instruction
    
    add sp, sp, #8
    ret
