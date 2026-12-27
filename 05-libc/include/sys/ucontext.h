#ifndef _SYS_UCONTEXT_H
#define _SYS_UCONTEXT_H

#include <signal.h>

/* What a signal handler gets, as the kernel gives it. */
typedef long greg_t;
typedef greg_t gregset_t[23];
typedef struct _libc_fpstate *fpregset_t;

enum {
  REG_R8, REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15, REG_RDI, REG_RSI,
  REG_RBP, REG_RBX, REG_RDX, REG_RAX, REG_RCX, REG_RSP, REG_RIP, REG_EFL, REG_CSGSFS,
  REG_ERR, REG_TRAPNO, REG_OLDMASK, REG_CR2
};
#define REG_RBP REG_RBP
#define REG_RSP REG_RSP
#define REG_RIP REG_RIP

typedef struct {
  gregset_t gregs;
  fpregset_t fpregs;
  unsigned long __reserved[8];
} mcontext_t;

/* The same registers under their own names. */
struct sigcontext {
  unsigned long r8, r9, r10, r11, r12, r13, r14, r15, rdi, rsi;
  unsigned long rbp, rbx, rdx, rax, rcx, rsp, rip, eflags;
  unsigned short cs, gs, fs, __pad0;
  unsigned long err, trapno, oldmask, cr2;
  fpregset_t fpstate;
  unsigned long __reserved[8];
};

typedef struct ucontext {
  unsigned long uc_flags;
  struct ucontext *uc_link;
  stack_t uc_stack;
  mcontext_t uc_mcontext;
  sigset_t uc_sigmask;
} ucontext_t;

#endif
