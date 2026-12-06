    .section .text.start,"ax",@progbits
    .global _start

_start:
    clrpsw  i               /* Polling kernel: mask interrupts from the USB loader. */
    mov.l   #__stack_top, r0

    mov.l   #__data_load_start, r1
    mov.l   #__data_start, r2
    mov.l   #__data_end, r3

.Lcopy_data:
    cmp     r3, r2
    beq.b   .Ldata_done
    movu.b  [r1+], r4
    mov.b   r4, [r2+]
    bra.b   .Lcopy_data

.Ldata_done:
    mov.l   #__bss_start, r2
    mov.l   #__bss_end, r3
    mov.l   #0, r4

.Lzero_bss:
    cmp     r3, r2
    beq.b   .Lbss_done
    mov.b   r4, [r2+]
    bra.b   .Lzero_bss

.Lbss_done:
    mov.l   #_interrupt_vectors, r1
    mvtc    r1, intb
    bsr.a   _kernel_main

.Lhalt:
    bra.b   .Lhalt
