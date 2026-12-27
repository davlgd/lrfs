#include <signal.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include "libc.h"

void __restore(void);                   /* where handlers return, in arch.S */

#ifdef __LRFS_C__
void __restore(void)
{
  __code(0xC9);                         /* leave: the kernel wants the stack as it was */
  __code(0xB8, 0x0F, 0, 0, 0);          /* mov eax, 15: rt_sigreturn */
  __code(0x0F, 0x05);                   /* syscall */
}
#endif

int sigaction(int number, const struct sigaction *new, struct sigaction *old)
{
  /* the kernel has the same fields in another order */
  struct {
    void (*handler)(int);
    unsigned long flags;
    void (*restorer)(void);
    sigset_t mask;
  } n, o;
  long r;

  if (new) {
    n.handler = new->sa_handler;
    n.flags = (unsigned int)new->sa_flags | 0x04000000;         /* there is a restorer */
    n.restorer = __restore;
    n.mask = new->sa_mask;
  }
  r = CALL4(rt_sigaction, number, new ? &n : 0, old ? &o : 0, 8);
  if (r < 0) return r;
  if (old) {
    old->sa_handler = o.handler;
    old->sa_flags = o.flags & ~0x04000000UL;
    old->sa_restorer = 0;
    old->sa_mask = o.mask;
  }
  return 0;
}

static sigset_t interrupting;           /* see siginterrupt */

void (*signal(int number, void (*handler)(int)))(int)
{
  struct sigaction new, old;
  new.sa_handler = handler;
  new.sa_mask = 0;
  new.sa_flags = number > 0 && number < NSIG && interrupting >> (number - 1) & 1 ? 0 : SA_RESTART;
  return sigaction(number, &new, &old) < 0 ? SIG_ERR : old.sa_handler;
}

void (*bsd_signal(int number, void (*handler)(int)))(int)
{
  return signal(number, handler);
}

int siginterrupt(int number, int yes)
{
  struct sigaction act;
  if (sigaction(number, 0, &act) < 0) return -1;
  if (yes) {
    sigaddset(&interrupting, number);
    act.sa_flags &= ~SA_RESTART;
  } else {
    sigdelset(&interrupting, number);
    act.sa_flags |= SA_RESTART;
  }
  return sigaction(number, &act, 0);
}

int kill(pid_t pid, int number) { return CALL2(kill, pid, number); }
int raise(int number) { return kill(getpid(), number); }

int killpg(pid_t group, int number)
{
  if (group < 0) {
    errno = EINVAL;
    return -1;
  }
  return kill(-group, number);
}

int sigprocmask(int how, const sigset_t *set, sigset_t *old) { return CALL4(rt_sigprocmask, how, set, old, 8); }
int sigpending(sigset_t *set) { return CALL2(rt_sigpending, set, 8); }
int sigsuspend(const sigset_t *set) { return CALL2(rt_sigsuspend, set, 8); }
int sigaltstack(const stack_t *new, stack_t *old) { return CALL2(sigaltstack, new, old); }
int pause(void) { return CALL0(pause); }

int sigwait(const sigset_t *set, int *number)
{
  long r;
  do r = SYSCALL6(rt_sigtimedwait, set, 0, 0, 8, 0, 0); while (r == -EINTR);
  if (r < 0) return -r;
  *number = r;
  return 0;
}

int sigemptyset(sigset_t *set) { *set = 0; return 0; }
int sigfillset(sigset_t *set) { *set = ~0UL; return 0; }

static int wrong(int number)
{
  if (number > 0 && number < NSIG) return 0;
  errno = EINVAL;
  return -1;
}

int sigaddset(sigset_t *set, int number)
{
  if (wrong(number)) return -1;
  *set |= 1UL << (number - 1);
  return 0;
}

int sigdelset(sigset_t *set, int number)
{
  if (wrong(number)) return -1;
  *set &= ~(1UL << (number - 1));
  return 0;
}

int sigismember(const sigset_t *set, int number)
{
  return wrong(number) ? -1 : *set >> (number - 1) & 1;
}

static int change(int how, int mask)
{
  sigset_t set = (unsigned int)mask, old;
  sigprocmask(how, &set, &old);
  return old;
}

int sigblock(int mask) { return change(SIG_BLOCK, mask); }
int sigsetmask(int mask) { return change(SIG_SETMASK, mask); }
int siggetmask(void) { return change(SIG_BLOCK, 0); }

/* Timers, which end with a signal. */

unsigned int alarm(unsigned int seconds) { return CALL1(alarm, seconds); }
int getitimer(int which, struct itimerval *now) { return CALL2(getitimer, which, now); }
int setitimer(int which, const struct itimerval *new, struct itimerval *old) { return CALL3(setitimer, which, new, old); }
int nanosleep(const struct timespec *time, struct timespec *left) { return CALL2(nanosleep, time, left); }

unsigned int sleep(unsigned int seconds)
{
  struct timespec t;
  t.tv_sec = seconds;
  t.tv_nsec = 0;
  if (nanosleep(&t, &t) == 0) return 0;
  return t.tv_sec + (t.tv_nsec >= 500000000);
}

int usleep(useconds_t n)
{
  struct timespec t;
  t.tv_sec = n / 1000000;
  t.tv_nsec = n % 1000000 * 1000;
  return nanosleep(&t, 0);
}
