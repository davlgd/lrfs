/* The end of _init and _fini: see crti.S. */
.section .init, "ax"
  popq %rax
  ret

.section .fini, "ax"
  popq %rax
  ret
