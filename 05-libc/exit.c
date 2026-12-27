/* The end of a program. */

#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include "libc.h"

#ifndef __LRFS_C__
extern void (*__fini_array_start[])(void);
extern void (*__fini_array_end[])(void);
void _fini(void);
#endif

/* Functions to call, by groups. The last one is called first. */
enum { ATEXIT, ON_EXIT, CXA };
#define GROUP 32
struct group {
  struct group *older;
  int count;
  struct {
    int kind;
    void *function;
    void *arg;
  } list[GROUP];
};
static struct group first;
static struct group *last = &first;

static int add(int kind, void *function, void *arg)
{
  if (last->count == GROUP) {
    struct group *g = malloc(sizeof *g);
    if (!g) return -1;
    g->older = last;
    g->count = 0;
    last = g;
  }
  last->list[last->count].kind = kind;
  last->list[last->count].function = function;
  last->list[last->count].arg = arg;
  last->count++;
  return 0;
}

int atexit(void (*function)(void))
{
  return add(ATEXIT, (void *)function, 0);
}

int on_exit(void (*function)(int, void *), void *arg)
{
  return add(ON_EXIT, (void *)function, arg);
}

/* For the destructors of C++. There is only one module, as programs are static. */
int __cxa_atexit(void (*function)(void *), void *arg, void *module)
{
  (void)module;
  return add(CXA, (void *)function, arg);
}

void exit(int status)
{
  for (;;) {
    void *function, *arg;
    int kind;
    while (last->count == 0 && last->older) last = last->older;
    if (last->count == 0) break;
    last->count--;
    kind = last->list[last->count].kind;
    function = last->list[last->count].function;
    arg = last->list[last->count].arg;
    if (kind == ATEXIT) ((void (*)(void))function)();
    if (kind == ON_EXIT) ((void (*)(int, void *))function)(status, arg);
    if (kind == CXA) ((void (*)(void *))function)(arg);
  }
#ifndef __LRFS_C__
  {
    long i = __fini_array_end - __fini_array_start;
    while (i > 0) __fini_array_start[--i]();
    _fini();
  }
#endif
  __stdio_exit();
  _exit(status);
}

void _exit(int status)
{
  for (;;) SYSCALL3(exit_group, status, 0, 0);
}

void _Exit(int status)
{
  _exit(status);
}

void abort(void)
{
  sigset_t set = 1UL << (SIGABRT - 1);

  raise(SIGABRT);
  /* The program caught or blocked it, and went on. */
  signal(SIGABRT, SIG_DFL);
  sigprocmask(SIG_UNBLOCK, &set, 0);
  raise(SIGABRT);
  _exit(127);
}
