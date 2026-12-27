#ifndef _SETJMP_H
#define _SETJMP_H

#include <sys/cdefs.h>

__BEGIN_DECLS

/* rbx, rbp, r12 to r15, rsp and the return address */
typedef unsigned long jmp_buf[8];
/* the same, whether the signal mask was saved, and the mask */
typedef unsigned long sigjmp_buf[10];

int setjmp(jmp_buf);
int _setjmp(jmp_buf);
void longjmp(jmp_buf, int) __NORETURN;
void _longjmp(jmp_buf, int) __NORETURN;
void siglongjmp(sigjmp_buf, int) __NORETURN;

/* A macro, because setjmp must be called from the function that will be resumed. */
int __savemask(sigjmp_buf, int);
#define sigsetjmp(env, save) (__savemask(env, save), setjmp(env))
#define setjmp(env) setjmp(env)

__END_DECLS

#endif
