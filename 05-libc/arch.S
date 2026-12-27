/* What cannot be written in C, for tcc and gcc. The same for our own compiler is in
   arch-c.c. Arguments come in rdi, rsi, rdx, rcx, r8, r9. */

.text

/* long __syscall(long n, long a, long b, long c, long d, long e, long f) */
.globl __syscall
__syscall:
  movq %rdi, %rax
  movq %rsi, %rdi
  movq %rdx, %rsi
  movq %rcx, %rdx
  movq %r8, %r10
  movq %r9, %r8
  movq 8(%rsp), %r9
  syscall
  ret

/* Signal handlers return here: rt_sigreturn. */
.globl __restore
__restore:
  movl $15, %eax
  syscall

/* The child runs on the stack of its parent: the return address must not stay there. */
.globl vfork
vfork:
  popq %rdx
  movl $58, %eax
  syscall
  pushq %rdx
  movq %rax, %rdi
  jmp __result

.globl setjmp
.globl _setjmp
setjmp:
_setjmp:
  movq %rbx, (%rdi)
  movq %rbp, 8(%rdi)
  movq %r12, 16(%rdi)
  movq %r13, 24(%rdi)
  movq %r14, 32(%rdi)
  movq %r15, 40(%rdi)
  leaq 8(%rsp), %rdx
  movq %rdx, 48(%rdi)
  movq (%rsp), %rdx
  movq %rdx, 56(%rdi)
  xorl %eax, %eax
  ret

.globl longjmp
.globl _longjmp
longjmp:
_longjmp:
  movl %esi, %eax
  testl %eax, %eax
  jne 1f
  incl %eax
1:
  movq (%rdi), %rbx
  movq 8(%rdi), %rbp
  movq 16(%rdi), %r12
  movq 24(%rdi), %r13
  movq 32(%rdi), %r14
  movq 40(%rdi), %r15
  movq 48(%rdi), %rsp
  jmp *56(%rdi)

/* The processor's own copy loops: 8 bytes at a time, then the last ones. */
.globl memcpy
memcpy:
  movq %rdi, %rax
  movq %rdx, %rcx
  shrq $3, %rcx
  rep movsq
  movl %edx, %ecx
  andl $7, %ecx
  rep movsb
  ret

.globl memmove
memmove:
  movq %rdi, %rax
  subq %rsi, %rax
  cmpq %rdx, %rax          /* does the destination start inside the source? */
  jae memcpy
  movq %rdi, %rax
  movq %rdx, %rcx
  leaq -1(%rdi,%rdx), %rdi
  leaq -1(%rsi,%rdx), %rsi
  std                      /* then copy from the end */
  andl $7, %ecx
  rep movsb
  subq $7, %rdi
  subq $7, %rsi
  movq %rdx, %rcx
  shrq $3, %rcx
  rep movsq
  cld
  ret

.globl memset
memset:
  movq %rdi, %r8
  movzbl %sil, %eax
  movq $0x0101010101010101, %rcx
  imulq %rcx, %rax
  movq %rdx, %rcx
  shrq $3, %rcx
  rep stosq
  movl %edx, %ecx
  andl $7, %ecx
  rep stosb
  movq %r8, %rax
  ret
