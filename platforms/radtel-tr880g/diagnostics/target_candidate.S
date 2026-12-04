/* DIAG-01 executable link candidate; export disabled pending hardware review.
 * No C calls before data/bss initialization. NMI/fault never returns.
 */
.syntax unified
.cpu cortex-m4
.thumb
/* Stack-independent external-low requests, only for known F423.
 * This is a GPIO containment attempt, not a physical RF-off guarantee. */
.macro change addr, mask, value
 ldr r0, =\addr
 ldr r1,[r0]
 ldr r2, =\mask
 bic r1,r1,r2
 ldr r2, =\value
 orr r1,r1,r2
 str r1,[r0]
.endm
.macro low port, pins, fields, mode, drive
 ldr r0, =\port
 ldr r1,[r0,#0x1c]
 tst r1,#0x10000
 beq .Lunlocked\@
 ldr r2, =\pins
 tst r1,r2
 bne .Lskip\@
.Lunlocked\@:
 ldr r1, =\pins
 str r1,[r0,#0x28]
 change (\port+4), \pins, 0
 change (\port+12), \fields, 0
 change (\port+8), \fields, \drive
 change \port, \fields, \mode
.Lskip\@:
.endm

.section .vectors,"a",%progbits
.balign 512
.word _stack_top
.word Reset_Handler
.rept 126
.word Fault_Handler
.endr
.section .text.Reset_Handler,"ax",%progbits
.global Reset_Handler
.thumb_func
Reset_Handler:
 cpsid i
 mrs r0, ipsr
 cmp r0,#0
 bne Fault_Handler
 mrs r0, control
 tst r0, #3
 bne Fault_Handler
 ldr r0, =_stack_top
 msr msp, r0
 ldr r0, =0xe000ed08
 ldr r1, =0x08002800
 str r1, [r0]
 dsb
 isb
 /* Exact MCU identity before peripheral writes. */
 ldr r0, =0xe0042000
 ldr r1, [r0]
 ldr r2, =0x700a3243
 cmp r1, r2
 beq 1f
 ldr r2, =0x700a3246
 cmp r1, r2
 bne Fault_Handler
1:
 ldr r0, =0xe0042020
 ldr r1, [r0]
 ldr r2, =0xff07
 ands r1, r2
 cmp.w r1, #0x1200
 bne Fault_Handler
 ldr r0, =0x1ffff7e0
 ldrh r1, [r0]
 cmp.w r1, #256
 bne Fault_Handler
 /* Stop inherited DMA before touching C RAM. */
 ldr r0, =0x40023830
 ldr r1, [r0]
 ldr r2, =0x01400000
 bics r1,r2
 str r1,[r0]
 ldr r0, =0x40023810
 ldr r1,[r0]
 orrs r1,r2
 str r1,[r0]
 ldr r0, =0x40023834
 ldr r1,[r0]
 bic r1,r1,#0x80
 str r1,[r0]
 ldr r0, =0x40023814
 ldr r1,[r0]
 orr r1,r1,#0x80
 str r1,[r0]
 dsb
 ldr r0, =0x40023830
 ldr r1,[r0]
 tst r1,r2
 bne Fault_Handler
 ldr r0, =0x40023810
 ldr r1,[r0]
 ands r1,r2
 cmp r1,r2
 bne Fault_Handler
 ldr r0, =0x40023834
 ldr r1,[r0]
 tst r1,#0x80
 bne Fault_Handler
 ldr r0, =0x40023814
 ldr r1,[r0]
 tst r1,#0x80
 beq Fault_Handler
 /* External-low containment before RAM; verify later in C. */
 bl Early_Low
 cmp r0,#0
 bne Fault_Handler
 /* RAM initialization. */
 ldr r0, =_sidata
 ldr r1, =_sdata
 ldr r2, =_edata
2:
 cmp r1,r2
 bhs 3f
 ldr r3,[r0],#4
 str r3,[r1],#4
 b 2b
3:
 ldr r1, =_sbss
 ldr r2, =_ebss
 movs r3,#0
4:
 cmp r1,r2
 bhs 5f
 str r3,[r1],#4
 b 4b
5:
 bl bsp_target_boot
 cmp r0,#0
 bne Fault_Handler
6:
 bl bsp_target_service
 cmp r0,#0
 bne Fault_Handler
 b 6b
.global Fault_Handler
.thumb_func
Fault_Handler:
 cpsid i
 /* Independent attempt, no stack or initialized RAM needed. */
 bl Early_Low
.Lterminal:
 b .Lterminal
.global Early_Low
.thumb_func
Early_Low:
 ldr r0, =0xe0042000
 ldr r1,[r0]
 ldr r2, =0x700a3243
 cmp r1,r2
 beq .Lpid
 ldr r2, =0x700a3246
 cmp r1,r2
 bne .Lreject
.Lpid:
 ldr r0, =0xe0042020
 ldr r1,[r0]
 ldr r2, =0xff07
 and r1,r1,r2
 cmp.w r1,#0x1200
 bne .Lreject
 ldr r0, =0x1ffff7e0
 ldrh r1,[r0]
 cmp.w r1,#256
 bne .Lreject
 ldr r0, =0x40023870
 ldr r1,[r0]
 tst r1,#1
 bne .Lreject
 change 0x40023830, 0, 0x27
 ldr r0, =0x40023830
 ldr r1,[r0]
 and r1,r1,#0x27
 cmp r1,#0x27
 bne .Lreject
 dsb
 low 0x40020800, 0x8030, 0xc0000f00, 0x40000500, 0x80000a00
 low 0x40020400, 0x0800, 0x00c00000, 0x00400000, 0x00800000
 low 0x40021400, 0x0100, 0x00030000, 0x00010000, 0x00020000
 low 0x40020000, 0x0010, 0x00000300, 0x00000100, 0x00000200
 dsb
 isb
 /* Lock-skipped or failed output requests must not pass startup. */
 ldr r0, =0x40020814
 ldr r1,[r0]
 ldr r2, =0x8030
 tst r1,r2
 bne .Lreject
 ldr r0, =0x40020414
 ldr r1,[r0]
 tst r1,#0x800
 bne .Lreject
 ldr r0, =0x40021414
 ldr r1,[r0]
 tst r1,#0x100
 bne .Lreject
 ldr r0, =0x40020014
 ldr r1,[r0]
 tst r1,#0x10
 bne .Lreject
 movs r0,#0
 bx lr
.Lreject:
 movs r0,#1
 bx lr
.ltorg
