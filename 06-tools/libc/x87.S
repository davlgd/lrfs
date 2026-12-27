/* The operations that the processor has for floating-point numbers. A long double comes on
   the stack, 16 bytes each, and is returned in the first register of the x87 unit. */

.text

.globl sqrtl
sqrtl:
  fldt 8(%rsp)
  fsqrt
  ret

/* Not through sqrtl: the result would be rounded twice. tcc does not know these names. */
.globl sqrt
sqrt:
  .byte 0xf2, 0x0f, 0x51, 0xc0          /* sqrtsd %xmm0, %xmm0 */
  ret

.globl sqrtf
sqrtf:
  .byte 0xf3, 0x0f, 0x51, 0xc0          /* sqrtss %xmm0, %xmm0 */
  ret

.globl fabsl
fabsl:
  fldt 8(%rsp)
  fabs
  ret

.globl rintl
rintl:
  fldt 8(%rsp)
  frndint
  ret

.globl llrintl
llrintl:
  fldt 8(%rsp)
  fistpll -8(%rsp)
  movq -8(%rsp), %rax
  ret

/* Rounds with bits 10 and 11 of the control word: 01 down, 10 up, 11 to zero. */
.globl floorl
floorl:
  movl $0x400, %edx
  jmp 1f
.globl ceill
ceill:
  movl $0x800, %edx
  jmp 1f
.globl truncl
truncl:
  movl $0xc00, %edx
1:
  fnstcw -4(%rsp)
  movzwl -4(%rsp), %eax
  andl $0xf3ff, %eax
  orl %edx, %eax
  movl %eax, -8(%rsp)
  fldcw -8(%rsp)
  fldt 8(%rsp)
  frndint
  fldcw -4(%rsp)
  ret

/* The remainder comes in several times, while bit 10 of the status word is set. */
.globl fmodl
fmodl:
  fldt 24(%rsp)
  fldt 8(%rsp)
1:
  fprem
  fnstsw %ax
  testl $0x400, %eax
  jne 1b
  fstp %st(1)
  ret

.globl remainderl
remainderl:
  fldt 24(%rsp)
  fldt 8(%rsp)
1:
  fprem1
  fnstsw %ax
  testl $0x400, %eax
  jne 1b
  fstp %st(1)
  ret

/* For angles that are small enough. */
.globl __sin
__sin:
  fldt 8(%rsp)
  fsin
  ret

.globl __cos
__cos:
  fldt 8(%rsp)
  fcos
  ret

/* The angle of the point x, y: arguments y, x */
.globl atan2l
atan2l:
  fldt 8(%rsp)
  fldt 24(%rsp)
  fpatan
  ret

/* y * log2(x): arguments y, x */
.globl __ylog2
__ylog2:
  fldt 8(%rsp)
  fldt 24(%rsp)
  fyl2x
  ret

/* y * log2(1 + x), for a small x */
.globl __ylog2_1p
__ylog2_1p:
  fldt 8(%rsp)
  fldt 24(%rsp)
  fyl2xp1
  ret

/* 2^x - 1, for x between -1 and 1 */
.globl __exp2m1
__exp2m1:
  fldt 8(%rsp)
  f2xm1
  ret

/* The state of both units, in 32 bytes: see fenv.c. Reading it changes it, so it is
   written back. */
.globl __get_fpu
__get_fpu:
  .byte 0xd9, 0x37                      /* fnstenv (%rdi) */
  .byte 0xd9, 0x27                      /* fldenv (%rdi) */
  .byte 0x0f, 0xae, 0x5f, 0x1c          /* stmxcsr 28(%rdi) */
  ret

.globl __set_fpu
__set_fpu:
  .byte 0xd9, 0x27                      /* fldenv (%rdi) */
  .byte 0x0f, 0xae, 0x57, 0x1c          /* ldmxcsr 28(%rdi) */
  ret
