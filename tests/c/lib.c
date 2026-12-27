/* The smallest library for the tests: they must not depend on the real one. */
#include <stdarg.h>
long __syscall(long n, long a, long b, long c, long d, long e, long f);
int main(int argc, char **argv);

void exit(int n) { __syscall(60, n, 0, 0, 0, 0, 0); }
void __libc_start(long *stack) { exit(main(stack[0], (char **)(stack + 1))); }

static void put(char c) { __syscall(1, 1, (long)&c, 1, 0, 0, 0); }

static void number(unsigned long n, unsigned base)
{
  if (n >= base) number(n / base, base);
  put("0123456789abcdef"[n % base]);
}

int printf(const char *f, ...)          /* %d %u %x %ld %lu %lx %c %s %% */
{
  va_list ap;
  va_start(ap, f);
  for (; *f; f++) {
    int l = 0;
    long v;
    if (*f != '%') { put(*f); continue; }
    if (*++f == 'l') l = 1, f++;
    switch (*f) {
    case 'd':
      v = l ? va_arg(ap, long) : va_arg(ap, int);
      if (v < 0) put('-');
      number(v < 0 ? -(unsigned long)v : v, 10);
      break;
    case 'u': number(l ? va_arg(ap, unsigned long) : va_arg(ap, unsigned), 10); break;
    case 'x': number(l ? va_arg(ap, unsigned long) : va_arg(ap, unsigned), 16); break;
    case 'c': put(va_arg(ap, int)); break;
    case 's': { char *s = va_arg(ap, char *); while (*s) put(*s++); } break;
    case '%': put('%'); break;
    default: exit(99);
    }
  }
  va_end(ap);
  return 0;
}
