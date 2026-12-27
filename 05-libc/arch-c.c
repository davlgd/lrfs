/* What cannot be written in C, for our own compiler. The same for the others is in
   arch.S. After the start of a function, [rbp] holds the old rbp, [rbp + 8] the return
   address, and the arguments follow, in 8 bytes each. __code gives bytes to execute. */

#include <setjmp.h>

void __libc_start(long *stack);

/* The program starts here, without a return address: its place holds argc. */
void _start(long first)
{
  __libc_start(&first - 1);
}

long __syscall(long n, long a, long b, long c, long d, long e, long f)
{
  __code(0x48, 0x8B, 0x45, 0x10);       /* mov rax, [rbp + 16] */
  __code(0x48, 0x8B, 0x7D, 0x18);       /* mov rdi, [rbp + 24] */
  __code(0x48, 0x8B, 0x75, 0x20);       /* mov rsi, [rbp + 32] */
  __code(0x48, 0x8B, 0x55, 0x28);       /* mov rdx, [rbp + 40] */
  __code(0x4C, 0x8B, 0x55, 0x30);       /* mov r10, [rbp + 48] */
  __code(0x4C, 0x8B, 0x45, 0x38);       /* mov r8, [rbp + 56] */
  __code(0x4C, 0x8B, 0x4D, 0x40);       /* mov r9, [rbp + 64] */
  __code(0x0F, 0x05);                   /* syscall */
  __code(0xC9, 0xC3);                   /* leave; ret */
}

/* Only rbp, rsp and the return address are kept: no function counts on the rest. They
   have the same places as in arch.S. */

#undef setjmp

int setjmp(jmp_buf env)
{
  long *frame = (long *)&env - 2;
  env[1] = frame[0];
  env[6] = (long)(frame + 2);
  env[7] = frame[1];
  return 0;
}

int _setjmp(jmp_buf env)
{
  long *frame = (long *)&env - 2;
  env[1] = frame[0];
  env[6] = (long)(frame + 2);
  env[7] = frame[1];
  return 0;
}

void longjmp(jmp_buf env, int value)
{
  if (value == 0) value = 1;
  __code(0x48, 0x8B, 0x4D, 0x10);       /* mov rcx, [rbp + 16] */
  __code(0x48, 0x63, 0x45, 0x18);       /* movsxd rax, dword [rbp + 24] */
  __code(0x48, 0x8B, 0x69, 0x08);       /* mov rbp, [rcx + 8] */
  __code(0x48, 0x8B, 0x61, 0x30);       /* mov rsp, [rcx + 48] */
  __code(0xFF, 0x61, 0x38);             /* jmp [rcx + 56] */
}

void _longjmp(jmp_buf env, int value)
{
  longjmp(env, value);
}
