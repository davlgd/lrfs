/* For the programs that show the mistakes of tcc: see libc.sh. */
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long ul;
typedef unsigned char uc;
typedef unsigned short us;

#define P(x) printf("%s = %ld\n", #x, (long)(x))

/* Leaves something else than zeros on the stack. */
static void dirty(void)
{
  volatile unsigned char b[3000];
  int i;
  for (i = 0; i < 3000; i++) b[i] = 0xa5 + i;
}

static void hex(const char *name, const void *p, int size)
{
  const unsigned char *c = p;
  printf("%s:", name);
  while (size--) printf(" %02x", *c++);
  printf("\n");
}
