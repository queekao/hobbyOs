.section .text
.global vector_table

.balign 0x800
vector_table:
current_el_sp0_sync:
    b error

.balign 0x80
current_el_sp0_irq:
    b error

.balign 0x80
current_el_sp0_fiq:
    b error

.balign 0x80 // 0x80 -> 128
current_el_sp0_serror:
    b error

.balign 0x80
current_el_spn_sync:
    b sync_handler


current_el_spn_irq:
    b error

.balign 0x80
current_el_spn_fiq:
    b error

.balign 0x80
current_el_spn_serror:
    b error

.balign 0x80
lower_el_aarch64_sync:
    b error

.balign 0x80
lower_el_aarch64_irq:
    b error

.balign 0x80
lower_el_aarch64_fiq:
    b error

.balign 0x80
lower_el_aarch64_serror:
    b error

.balign 0x80
lower_el_aarch32_sync:
    b error

.balign 0x80
lower_el_aarch32_irq:
    b error

.balign 0x80
lower_el_aarch32_fiq:
    b error

.balign 0x80
lower_el_aarch32_serror:
    b error

sync_handler:
    mov x0, #1
    mrs x1, esr_el1 // Hold the information about current exception
    mrs x2, elr_el1 // Hold the information about return address
    BL handler

    ERET

error:
    mov x0, #0
    bl handler // LR: Linker Register

    ERET // load spsr to pstate, load value in elr register into program counter