/* What happens before main. */

#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "libc.h"

char **environ;
char *program_invocation_name = "";
char *program_invocation_short_name = "";

int main(int, char **, char **);

#ifndef __LRFS_C__

/* Functions that other object files ask to call: made by the linker and crti.o. */
extern void (*__init_array_start[])(int, char **, char **);
extern void (*__init_array_end[])(int, char **, char **);
void _init(void);

/* Variables declared with __thread, even without any thread: libstdc++ has some. The
   fs register points to their end, where a pointer to itself is also expected. */
static void set_tls(unsigned long *aux)
{
  static unsigned long nothing[8];
  unsigned long *base = nothing, *header = 0, *tls = 0;
  unsigned long size = 0, count = 0, i;

  for (; aux[0]; aux += 2) {
    if (aux[0] == 3) header = (unsigned long *)aux[1];
    if (aux[0] == 4) size = aux[1];
    if (aux[0] == 5) count = aux[1];
  }
  for (i = 0; header && i < count; i++) {
    if (*(int *)header == 7) tls = header;
    header = (unsigned long *)((char *)header + size);
  }
  if (tls) {
    /* tls[2]: address of the initial values, 4: their size, 5: total size, 6: alignment */
    unsigned long align = tls[6] < 16 ? 16 : tls[6];
    unsigned long room = (tls[5] + align - 1) & -align;
    char *p = mmap(0, room + align + 64, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) _Exit(127);
    p = (char *)(((unsigned long)p + align - 1) & -align);
    base = (unsigned long *)(p + room);
    memcpy(p + room - ((tls[5] + tls[6] - 1) & -tls[6]), (void *)tls[2], tls[4]);
  }
  base[0] = (unsigned long)base;
  SYSCALL3(arch_prctl, 0x1002, base, 0);
}

#endif

void __libc_start(long *stack)
{
  int argc = stack[0];
  char **argv = (char **)(stack + 1);
  char **p = argv + argc + 1;

  environ = p;
  while (*p) p++;
  if (argc > 0) {
    program_invocation_name = argv[0];
    program_invocation_short_name = strrchr(argv[0], '/');
    if (program_invocation_short_name) program_invocation_short_name++;
    else program_invocation_short_name = argv[0];
  }
#ifndef __LRFS_C__
  {
    long i, count = __init_array_end - __init_array_start;
    set_tls((unsigned long *)(p + 1));
    _init();
    for (i = 0; i < count; i++) __init_array_start[i](argc, argv, environ);
  }
#endif
  exit(main(argc, argv, environ));
}
