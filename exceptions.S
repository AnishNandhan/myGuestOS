#define GICD_BASE 0x1000000
#define GICC_BASE 0x1001000

#define GICD_CTLR 0x0000
#define GICD_IGROUPR 0x0080
#define GICD_ISENABLER 0x0100

#define GICC_CTLR 0x0000
#define GICC_PMR 0x0004
#define GICC_IAR 0x000c
#define GICC_EOIR 0x0010

.global init_gic
.global curr_el_spx_irq_handler
.global read_gicc_iar
.global write_gicc_eoir

init_gic:
    // Enable Group 0 and Group 1 interrupts in Distributor
    ldr x0, =GICD_BASE
    add x1, x0, #GICD_CTLR
    ldr w2, [x1]
    orr w2, w2, #0x3
    str w2, [x1]

    // Since we are not setting FIQEn bit, Group 0 interrupts will
    // be signalled as IRQs

    // Set interrupt 16 as Group 0
    add x1, x0, #GICD_IGROUPR
    ldr w2, [x1]
    bic w2, w2, #(1 << 16)
    str w2, [x1]

    // By default priority of all interrupts will be 0x00 (highest priority)

    // Enable required interrupts (only ID 16 as of now)
    add x1, x0, #GICD_ISENABLER
    ldr w2, [x1]
    orr w2, w2, #(1 << 16)
    str w2, [x1]

    // Enable signaling of Group 0 and Group 1 interrupts in CPU interfaces
    ldr x0, =GICC_BASE
    add x1, x0, #GICC_CTLR
    ldr w2, [x1]
    orr w2, w2, #0x3
    str w2, [x1]

    // Set interrupt priority mask
    // An interrupt must be *higher* priority than the mask to be signalled. 
    // In GIC, the lower the numeric value, the higher the priority.  
    // This register resets to 0x0, which means ALL interrupts are masked.  
    // Writing 0xff means all interrupt will be signalled.
    add x1, x0, #GICC_PMR
    ldr w2, [x1]
    orr w2, w2, #0xff
    str w2, [x1]

    ret

read_gicc_iar:
    ldr x1, =GICC_BASE
    add x1, x1, #GICC_IAR
    ldr w0, [x1]
    ret

write_gicc_eoir:
    ldr x1, =GICC_BASE
    add x1, x1, #GICC_EOIR
    str w0, [x1]
    ret

curr_el_spx_irq_handler:
    //19 up are callee saved
    //so we have to preserve all below?
    stp x0,x1,[sp,#-16]!
    stp x2,x3,[sp,#-16]!
    stp x4,x5,[sp,#-16]!
    stp x6,x7,[sp,#-16]!
    stp x8,x9,[sp,#-16]!
    stp x10,x11,[sp,#-16]!
    stp x12,x13,[sp,#-16]!
    stp x14,x15,[sp,#-16]!
    stp x16,x17,[sp,#-16]!
    stp x18,x30,[sp,#-16]!

    bl c_irq_handler

    ldp x18,x30,[sp],#16
    ldp x16,x17,[sp],#16
    ldp x14,x15,[sp],#16
    ldp x12,x13,[sp],#16
    ldp x10,x11,[sp],#16
    ldp x8,x9,[sp],#16
    ldp x6,x7,[sp],#16
    ldp x4,x5,[sp],#16
    ldp x2,x3,[sp],#16
    ldp x0,x1,[sp],#16

    eret