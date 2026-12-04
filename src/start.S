    .section .text.start,"ax",@progbits
    .global _start

_start:
    mov.l   #__stack_top, r0
    bsr.a   _kernel_main

.Lhalt:
    bra.b   .Lhalt