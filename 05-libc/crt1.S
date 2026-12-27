/* Where a program starts: the kernel leaves argc, argv and the environment on the stack. */
.text
.globl _start
_start:
  xorl %ebp, %ebp
  movq %rsp, %rdi
  andq $-16, %rsp
  call __libc_start
