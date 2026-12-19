.section .text.boot, "ax"
.global _start
.type _start, %function

_start:
    // Preserve the boot-info pointer supplied by the UEFI loader in x0.
    mov x20, x0
    msr daifset, #0xf

    // Only the primary CPU performs early initialization.
    mrs x0, mpidr_el1
    and x0, x0, #0xff
    cbz x0, 1f
0:
    wfe
    b 0b

1:
    ldr x0, =__stack_top
    mov sp, x0

    // Clear BSS before entering C.
    ldr x0, =__bss_start
    ldr x1, =__bss_end
2:
    cmp x0, x1
    b.hs 3f
    str xzr, [x0], #8
    b 2b

3:
    mov x0, x20
    bl kernel_main
4:
    wfe
    b 4b

.size _start, . - _start
