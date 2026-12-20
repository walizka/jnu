/* JNU x86: Multiboot entry, own GDT, interrupt stubs */
.set MAGIC,    0x1BADB002
.set FLAGS,    (1<<0) | (1<<1) | (1<<2)   /* aligned modules, memory info, video mode */
.set CHECKSUM, -(MAGIC + FLAGS)

.section .multiboot
.align 4
.long MAGIC, FLAGS, CHECKSUM
.long 0, 0, 0, 0, 0          /* load addresses: unused, the kernel is ELF */
.long 0, 0, 0, 32            /* graphics mode, any size (the bootloader picks native), 32 bpp */

.section .bss
.align 16
stack_bottom: .skip 16384
stack_top:

.section .data
.align 8
gdt:    .quad 0
        .quad 0x00CF9A000000FFFF      /* 0x08 kod   */
        .quad 0x00CF92000000FFFF      /* 0x10 dane  */
gdt_ptr: .word gdt_ptr - gdt - 1
         .long gdt

.section .text
.global _start
_start:
    mov $stack_top, %esp
    lgdt gdt_ptr
    ljmp $0x08, $1f
1:  mov $0x10, %cx
    mov %cx, %ds
    mov %cx, %es
    mov %cx, %fs
    mov %cx, %gs
    mov %cx, %ss
    push %ebx
    push %eax
    call x86_entry
2:  cli
    hlt
    jmp 2b

/* stubs: vectors 0..47 -> isr_common -> isr_dispatch(vec, err) */
.macro ISR n
isr\n:
    .if (\n == 8 || (\n >= 10 && \n <= 14) || \n == 17)
    .else
    push $0
    .endif
    push $\n
    jmp isr_common
.endm
.altmacro
.set i, 0
.rept 48
    ISR %i
    .set i, i+1
.endr

isr_common:
    pusha
    push 36(%esp)          /* err */
    push 36(%esp)          /* vec (shifted by the push) */
    call isr_dispatch
    add $8, %esp
    popa
    add $8, %esp
    iret

.section .rodata
.global isr_table
.macro ISRADDR n
    .long isr\n
.endm
isr_table:
.set i, 0
.rept 48
    ISRADDR %i
    .set i, i+1
.endr
