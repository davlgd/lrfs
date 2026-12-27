/* Shared by the files of our library, here and in 06-tools/libc. */

#ifndef LIBC_H
#define LIBC_H

#include <stddef.h>
#include <errno.h>
#include <sys/syscall.h>

/* The raw result of the kernel: an error is a small negative number. In arch.S. */
long __syscall(long n, long a, long b, long c, long d, long e, long f);

/* Turns it into what C functions return: -1, and the error in errno. */
long __result(long r);

#define SYSCALL3(n, a, b, c) __syscall(__NR_ ## n, (long)(a), (long)(b), (long)(c), 0, 0, 0)
#define SYSCALL6(n, a, b, c, d, e, f) \
  __syscall(__NR_ ## n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f))
#define CALL0(n) __result(SYSCALL3(n, 0, 0, 0))
#define CALL1(n, a) __result(SYSCALL3(n, a, 0, 0))
#define CALL2(n, a, b) __result(SYSCALL3(n, a, b, 0))
#define CALL3(n, a, b, c) __result(SYSCALL3(n, a, b, c))
#define CALL4(n, a, b, c, d) __result(SYSCALL6(n, a, b, c, d, 0, 0))
#define CALL5(n, a, b, c, d, e) __result(SYSCALL6(n, a, b, c, d, e, 0))
#define CALL6(n, a, b, c, d, e, f) __result(SYSCALL6(n, a, b, c, d, e, f))

/* Floating-point numbers seen as m * 2^e, in float.c. */
int __split(long double x, unsigned long *m);
long double __make(int negative, unsigned long m, int e, int rest, int bits);

/* Writes out and closes the streams, for exit. In stdio.c. */
void __stdio_exit(void);

#endif
