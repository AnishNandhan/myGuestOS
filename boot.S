#define EL1_SCTLR_NO_MMU		0
#define EL1_SCTLR_WITH_MMU	EL1_SCTLR_NO_MMU | (1 << 0)
#define XN (1 << 54)

.section ".text.boot"

.global _start
.global init_vector_table
.global disable_mmu
.global invalidate_caches
.global setup_mmu
.global page_table_init
.global sp_init
.global enable_mmu
.global interrupt_enable
.global halt

.balign 0x800
vector_table_el1:
curr_el_sp0_sync: // The exception handler for the synchronous
   eret                 // exception from the current EL using SP0.

.balign 0x80
curr_el_sp0_irq: // The exception handler for the IRQ exception
   eret              // from the current EL using SP0.

.balign 0x80
curr_el_sp0_fiq: // The exception handler for the FIQ exception
   eret              // from the current EL using SP0.

.balign 0x80
curr_el_sp0_serror: // The exception handler for the system error
      eret            // exception from the current EL using SP0.

.balign 0x80
curr_el_spx_sync: // The exception handler for the synchronous
      eret            // exception from the current EL using the
                  // current SP.

.balign 0x80
curr_el_spx_irq: // The exception handler for IRQ exception
   b curr_el_spx_irq_handler           // from the current EL using the current SP.

.balign 0x80
curr_el_spx_fiq: // The exception handler for the FIQ exception
   eret              // from the current EL using the current SP.

.balign 0x80
curr_el_spx_serror: // The exception handler for the system error
   eret                  // exception from the current EL using the
                     // current SP.

.balign 0x80
lower_el_aarch64_sync: // The exception handler for the synchronous
   eret                  // exception from a lower EL (AArch64).

.balign 0x80
lower_el_aarch64_irq: // The exception handler for the IRQ exception
   eret                     // from a lower EL (AArch64).

.balign 0x80
lower_el_aarch64_fiq: // The exception handler for the FIQ exception
   eret                  // from a lower EL (AArch64).

.balign 0x80
lower_el_aarch64_serror: // The exception handler for the system error
   eret                     // exception from a lower EL(AArch64).

.balign 0x80
lower_el_aarch32_sync: // The exception handler for the synchronous
   eret                  // exception from a lower EL(AArch32).

.balign 0x80
lower_el_aarch32_irq: // The exception handler for the IRQ exception
   eret                     // from a lower EL (AArch32).

.balign 0x80
lower_el_aarch32_fiq: // The exception handler for the FIQ exception
   eret                  // from a lower EL (AArch32).

.balign 0x80
lower_el_aarch32_serror: // The exception handler for the system error
   eret                     // exception from a lower EL(AArch32).

.balign 4
_start:
   bl init_gic
   bl init_vector_table
   bl sp_init
   // bl invalidate_caches
   // bl setup_mmu
   // bl enable_mmu
   bl main 
   b halt

init_vector_table:
   ldr x0, =vector_table_el1
   msr vbar_el1, x0

   // D, A, I and F bits are initially set in KVM
   // Clear I (IRQ) and F (FIQ) bits to enable 
   // IRQs and FIQs
   msr daifclr, #0x3
   
   ret

disable_mmu:
	ldr x1, =EL1_SCTLR_NO_MMU  
   dsb ish
   isb
   msr sctlr_el1, x1
   isb
	ret

invalidate_caches:
   mrs x0, sctlr_el1
   bic x0, x0, #(1 << 2)   // Disable data caching
   msr sctlr_el1, x0

   mov x0, #0
   msr csselr_el1, x0

   mrs x4, ccsidr_el1
   and x1, x4, #7
   add x1, x1, #4
   ldr x3, =0x7fff
   and x3, x3, x4, lsr #3
   clz w4, w3

   mov x5, #0
   way_loop:
   mov x6, #0
   set_loop:
   lsl x7, x5, x4
   orr x7, x0, x7
   lsl x8, x6, x1
   orr x7, x7, x8
   dc cisw, x7
   add x6, x6, #1
   cmp x6, x2
   ble set_loop
   add x5, x5, #1
   cmp x5, x3
   ble way_loop

   ret

setup_mmu:
   ldr x1, =0x3528     // 16 MB. 4KB granularity. Inner shareable
   msr tcr_el1, x1     // Inner write-back cacheable. Outer write-back cacheable

   ldr x1, =0xff44f400
   msr mair_el1, x1

   adr x0, __page_table_level2
   msr ttbr0_el1, x0

   // Level 2 page table points to 2MB blocks

   // 12MB OS mem region
   ldr x2, =0x0000074d

   mov x4, #4
   ldr x5, =0x00200000

   loop1:
   str x2, [x0], #8
   add x2, x2, x5
   subs x4, x4, #1
   bne loop1

   ldr x2, =0x0080074d
   orr x2, x2, #XN
   mov x4, #2

   loop2:
   str x2, [x0], #8
   add x2, x2, x5
   subs x4, x4, #1
   bne loop2

   // 4 MB MMIO region
   ldr x2, =0x00c00741
   mov x4, #2

   loop3:
   str x2, [x0], #8
   add x2, x2, x5
   subs x4, x4, #1
   bne loop3

   ret
   

page_table_init:
   ret

enable_mmu:
   // Enable SMPEN bit
   mrs x0, s3_1_c15_c2_1
   orr x0, x0, #(0x1 << 6)    // SMP bit
   msr s3_1_c15_c2_1, x0

   mrs x0, sctlr_el1
   orr x0, x0, #(0x1 << 2) // The C bit (data cache).
   orr x0, x0, #(0x1 << 12) // The I bit (instruction cache).
   orr x0, x0, #0x1 // The M bit (MMU).
   msr sctlr_el1, x0
   dsb sy
   isb

   ret

interrupt_enable:
   // ARM strongly recommends that implemented interrupts are grouped to use the lowest ID numbers and as small a
   // range of interrupt IDs as possible, because this reduces the number of registers that must be implemented, and that
   // discovery routines must check.
   
   ret
   
sp_init:
   ldr x1, =0xc00000
   mov sp, x1
   ret

halt:
   wfi
   b halt