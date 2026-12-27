/* System calls on processes, users and the system. */

#include <grp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/sysinfo.h>
#include <sys/times.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#include "libc.h"

pid_t fork(void) { return CALL0(fork); }
pid_t getpid(void) { return CALL0(getpid); }
pid_t getppid(void) { return CALL0(getppid); }
pid_t getpgid(pid_t pid) { return CALL1(getpgid, pid); }
pid_t getpgrp(void) { return getpgid(0); }
pid_t getsid(pid_t pid) { return CALL1(getsid, pid); }
pid_t setsid(void) { return CALL0(setsid); }
int setpgid(pid_t pid, pid_t group) { return CALL2(setpgid, pid, group); }
int setpgrp(void) { return setpgid(0, 0); }

pid_t wait4(pid_t pid, int *status, int options, struct rusage *usage) { return CALL4(wait4, pid, status, options, usage); }
pid_t wait3(int *status, int options, struct rusage *usage) { return wait4(-1, status, options, usage); }
pid_t waitpid(pid_t pid, int *status, int options) { return wait4(pid, status, options, 0); }
pid_t wait(int *status) { return wait4(-1, status, 0, 0); }

uid_t getuid(void) { return CALL0(getuid); }
uid_t geteuid(void) { return CALL0(geteuid); }
gid_t getgid(void) { return CALL0(getgid); }
gid_t getegid(void) { return CALL0(getegid); }
int setuid(uid_t uid) { return CALL1(setuid, uid); }
int setgid(gid_t gid) { return CALL1(setgid, gid); }
int setreuid(uid_t real, uid_t effective) { return CALL2(setreuid, real, effective); }
int setregid(gid_t real, gid_t effective) { return CALL2(setregid, real, effective); }
int setresuid(uid_t real, uid_t effective, uid_t saved) { return CALL3(setresuid, real, effective, saved); }
int setresgid(gid_t real, gid_t effective, gid_t saved) { return CALL3(setresgid, real, effective, saved); }
int seteuid(uid_t uid) { return setresuid(-1, uid, -1); }
int setegid(gid_t gid) { return setresgid(-1, gid, -1); }
int getgroups(int n, gid_t *list) { return CALL2(getgroups, n, list); }
int setgroups(size_t n, const gid_t *list) { return CALL2(setgroups, n, list); }

int getrlimit(int what, struct rlimit *limit) { return CALL2(getrlimit, what, limit); }
int setrlimit(int what, const struct rlimit *limit) { return CALL2(setrlimit, what, limit); }
int getrusage(int who, struct rusage *usage) { return CALL2(getrusage, who, usage); }
int setpriority(int what, id_t who, int priority) { return CALL3(setpriority, what, who, priority); }
clock_t times(struct tms *t) { return CALL1(times, t); }
int uname(struct utsname *u) { return CALL1(uname, u); }
int sysinfo(struct sysinfo *s) { return CALL1(sysinfo, s); }
int sethostname(const char *name, size_t n) { return CALL2(sethostname, name, n); }

int getpriority(int what, id_t who)
{
  long r = CALL2(getpriority, what, who);
  return r < 0 ? -1 : 20 - r;           /* the kernel shifts it, to be positive */
}

int nice(int more)
{
  int saved = errno, now;
  errno = 0;
  now = getpriority(PRIO_PROCESS, 0);
  if (now == -1 && errno) return -1;
  now += more;
  if (now < -20) now = -20;
  if (now > 19) now = 19;
  if (setpriority(PRIO_PROCESS, 0, now) < 0) {
    if (errno == EACCES) errno = EPERM;
    return -1;
  }
  errno = saved;
  return now;
}

void *mmap(void *at, size_t n, int protection, int flags, int fd, off_t from) { return (void *)CALL6(mmap, at, n, protection, flags, fd, from); }
int munmap(void *at, size_t n) { return CALL2(munmap, at, n); }
int mprotect(void *at, size_t n, int protection) { return CALL3(mprotect, at, n, protection); }
int msync(void *at, size_t n, int flags) { return CALL3(msync, at, n, flags); }
int madvise(void *at, size_t n, int advice) { return CALL3(madvise, at, n, advice); }

void *mremap(void *at, size_t from, size_t to, int flags, ...)
{
  va_list args;
  void *target;
  va_start(args, flags);
  target = flags & 2 ? va_arg(args, void *) : 0;        /* MREMAP_FIXED */
  va_end(args);
  return (void *)CALL5(mremap, at, from, to, flags, target);
}

/* The kernel gives the end of the data, which has not moved if this is not possible. */
static char *data_end;

int brk(void *end)
{
  data_end = (char *)SYSCALL3(brk, end, 0, 0);
  if (data_end >= (char *)end) return 0;
  errno = ENOMEM;
  return -1;
}

void *sbrk(intptr_t more)
{
  char *before;
  if (!data_end) brk(0);
  before = data_end;
  if (more && brk(before + more) < 0) return (void *)-1;
  return before;
}

long syscall(long n, ...)
{
  va_list args;
  long a, b, c, d, e, f;
  va_start(args, n);
  a = va_arg(args, long);
  b = va_arg(args, long);
  c = va_arg(args, long);
  d = va_arg(args, long);
  e = va_arg(args, long);
  f = va_arg(args, long);
  va_end(args);
  return __result(__syscall(n, a, b, c, d, e, f));
}
