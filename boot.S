.section ".text.boot"

.globl _run
.globl halt

_run:
   bl main 
   b halt

halt:
   wfi
   b halt