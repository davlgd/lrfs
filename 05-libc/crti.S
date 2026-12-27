/* The start of _init and _fini. Other object files may add calls to them. */
.section .init, "ax"
.globl _init
_init:
  pushq %rax

.section .fini, "ax"
.globl _fini
_fini:
  pushq %rax
