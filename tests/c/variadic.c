/* Functions with a variable number of arguments. */
#include <stdarg.h>
int printf(const char *, ...);
static long walk(const char *kinds, va_list ap)
{
  long sum = 0;
  for (; *kinds; kinds++) switch (*kinds) {
  case 'i': sum = sum * 3 + va_arg(ap, int); break;
  case 'u': sum = sum * 3 + va_arg(ap, unsigned); break;
  case 'l': sum = sum * 3 + va_arg(ap, long); break;
  case 'd': sum = sum * 3 + (long)(va_arg(ap, double) * 100); break;
  case 'D': sum = sum * 3 + (long)(va_arg(ap, long double) * 1000); break;
  case 's': sum = sum * 3 + va_arg(ap, char *)[1]; break;
  }
  return sum;
}
static long all(int skip, const char *kinds, ...)
{
  va_list ap, again; long n;
  va_start(ap, kinds);
  while (skip--) va_arg(ap, int);
  va_copy(again, ap);
  n = walk(kinds, ap);
  n = n * 7 + walk(kinds, again);
  va_end(ap); va_end(again);
  return n;
}
static int last_is_char(char c, ...) { va_list ap; int n; va_start(ap, c); n = va_arg(ap, int) + c; va_end(ap); return n; }
int main(void)
{
  float f = 3 / 2.0; char c = -3; unsigned short us = 65000; signed char b = 1;
  printf("%ld\n", all(0, "ii", -1, 2)); printf("%ld\n", all(2, "il", 9, 9, 3, -4L));
  printf("%ld\n", all(0, "dd", 9 / 4.0, f)); printf("%ld\n", all(0, "dDdi", f, (long double)7 / 2, -1 / 2.0, 7));
  printf("%ld\n", all(1, "iuiiiiiiii", 0, c, 4000000000u, us, b, 'a', 6, 7, 8, 9, 10));
  printf("%ld\n", all(0, "ddddddddddi", 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11));
  printf("%ld\n", all(0, "siDi", "xyz", 4, (long double)5 / 4, 5)); printf("%d\n", last_is_char('a', 1000));
  return 0;
}
