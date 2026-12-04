/* DIAG-01 executable link candidate; export disabled pending hardware review.
 * No C calls before data/bss initialization. NMI/fault never returns.
 */
.syntax unified
.cpu cortex-m4
.thumb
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
 /* No return, no speculative writes on unsupported hardware.
    Physical shutdown after fault and early UART still need qualification. */
 b Fault_Handler
.ltorg
