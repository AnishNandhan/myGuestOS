#define EL1_SCTLR_NO_MMU		0
#define EL1_SCTLR_WITH_MMU	EL1_SCTLR_NO_MMU | (1 << 0)

.section ".text.boot"

.global _start
.global disable_mmu
.global setup_mmu
.global page_table_init
.global sp_init
.global enable_mmu
.global halt

_start:
   bl disable_mmu
   bl sp_init
   bl setup_mmu
   bl enable_mmu
   bl main 
   b halt

disable_mmu:
	ldr x1, =EL1_SCTLR_NO_MMU  
   dsb ish
   isb
   msr sctlr_el1, x1
   isb
	ret

setup_mmu:
   ldr x1, =0x3228     // 16 MB. 4KB granularity. Inner shareable
   msr tcr_el1, x1     // Inner write-through cacheable. Outer non-cacheable

   ldr x1, =0x4400
   msr mair_el1, x1

   adr x0, _page_table_level1
   msr ttbr0_el1, x0
   ret

   // First entry in Level 1 page table is 
   // a table descripter pointing to page table level 2
   ldr x1, =_page_table_level2
   ldr x2, =0xfffff000
   and x2, x1, x2
   orr x2, x2, 0x3
   str x2, [x0], #8

   // Level 2 page table points to 2MB blocks

   ldr x0, =_page_table_level2

   ldr x2, <block attributes>

   mov x4, #2
   ldr x5, =0x00200000

   loop1:
   str x2, [x0], #8
   add x2, x2, x5
   subs x4, x4, #1
   bne loop1

   ldr x2, <block attributes>
   mov x4, #6
   ldr x5, =0x00200000

   loop2;
   str x2, [x0], #8
   add x2, x2, x5
   subs x4, x4, #1
   bne loop2

page_table_init:

   ret

enable_mmu:
   ret

sp_init:
   mov spsel, #1
   ldr sp, =0x200000
   ret

halt:
   wfi
   b halt