/* printf, with all its conversions and random values. */
#include <float.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "random.h"

/* Any bits, or a number near 1, or a short decimal number. */
static double any_double(void)
{
  union { unsigned long bits; double value; } u;
  switch (below(4)) {
    case 0: u.bits = number(); return u.value;
    case 1: u.bits = (number() & 0x801fffffffffffffUL) + (0x3e0UL + below(64) << 52); return u.value;
    case 2: return (long)below(2000001) / 1000.0 - 1000;
    default: return (long)number() / (double)(1UL << below(63));
  }
}

static long double any_long_double(void)
{
  union { unsigned long bits[2]; long double value; } u;
  u.value = 0;
  u.bits[0] = number() | 1UL << 63;
  u.bits[1] = below(3) ? 16383 - 60 + below(120) : below(32767);
  if (!u.bits[1]) u.bits[1] = 1;
  if (below(50) == 0) u.bits[0] >>= 1 + below(63), u.bits[1] = 0;
  if (below(2)) u.bits[1] |= 0x8000;
  if (below(4) == 0) u.bits[0] &= -1UL << below(64);
  if (u.bits[1] & 0x7fff) u.bits[0] |= 1UL << 63;
  return u.value;
}

static char *make_format(char *f, const char *size, const char *kinds, int floats)
{
  const char *flags = "-+ #0";
  *f++ = '%';
  while (*flags) {
    if (below(4) == 0) *f++ = *flags;
    flags++;
  }
  if (below(3) == 0) f += sprintf(f, "%d", (int)below(30) + 1);
  if (below(2)) f += sprintf(f, ".%d", (int)below(below(8) ? 20 : floats ? 400 : 40));
  while (*size) *f++ = *size++;
  *f++ = kinds[below(strlen(kinds))];
  *f = 0;
  return f;
}

/* There are two right ways to round 0x1.ffp3: 0x2p3 and 0x1p4. */
static int rounds_to_two(double x, const char *format)
{
  union { double value; unsigned long bits; } u;
  u.value = x;
  if (strstr(format, ".0")) return u.bits >> 51 & 1;
  return (u.bits >> 47 & 31) == 31;
}

int main(void)
{
  static const char *const sizes[] = { "hh", "h", "", "l", "ll", "j", "z", "t" };
  static const double special[] = {
    0, 0.5, 1.5, 2.5, 0.05, 0.25, 0.125, 9.5, 99.5, 999999.5, 9999995, 0.0001, 0.00001, 0.00009999995,
    1e15, 1e16, 1e17, 1e22, 1e23, 1e100, 5e-324, 2.2250738585072014e-308, DBL_MAX, DBL_MIN, 123456789, 1e5, 1e6
  };
  static char big[40000];
  double nan = strtod("nan", 0);
  char format[64];
  int i, j, n;
  long count;
  signed char c;
  short s;

  for (i = 0; i < 20000; i++) {
    long value = any_number();
    const char *size = sizes[below(8)];
    if (below(8) == 0) value = 0;
    if (below(2)) value = -value;
    make_format(format, size, "dioxXu", 0);
    printf("%s ", format);
    if (!strcmp(size, "") || *size == 'h') printf(format, (int)value);
    else printf(format, value);
    putchar('\n');
  }
  for (i = 0; i < 30000; i++) {
    double x = any_double();
    make_format(format, "", "eEfFgG", 1);
    printf("%s %.17g [", format, x);
    printf(format, x);
    puts("]");
  }
  for (i = 0; i < 3000; i++) {
    long double x = any_long_double();
    make_format(format, "L", "eEfFgG", 1);
    printf("%s [", format);
    printf(format, x);
    puts("]");
  }
  for (i = 0; i < 3000; i++) {
    double x = any_double();
    make_format(format, "", "aA", 0);
    if (rounds_to_two(x, format)) continue;
    printf("%s %.17g [", format, x);
    printf(format, x);
    puts("]");
  }
  for (i = 0; i < 1000; i++) {
    long double x = any_long_double();
    if (x == 0 || x >= LDBL_MIN || x <= -LDBL_MIN) printf("%La\n", x);        /* others have several right ways */
  }
  for (i = 0; i < (int)(sizeof special / sizeof *special); i++) {
    double x = special[i];
    printf("%f %e %g %a %.0f %.0e %.1f %.3g %#.0f %#.0e %G %+.2e % .10g\n",
           x, x, x, x, x, x, x, x, x, x, x, x, x);
    if (x != 999999.5) printf("%#g\n", x);      /* glibc says 1.e+06, without the zeros */
    printf("%.0f %.1g %.20f %.40g %012.3f %-12.3f| %*.*f\n", -x, -x, -x, -x, -x, -x, 9, 2, -x);
  }
  printf("%f %F %e %G %5.1f %-8f| %08f %+f % f\n", 1 / 0., -1 / 0., 1 / 0., 1 / 0., 1 / 0., 1 / 0., -1 / 0., 1 / 0., 1 / 0.);
  printf("%f %g %.3Lf %E\n", nan, nan, (long double)nan, nan);
  printf("%.1000f\n%.5000f\n", 0.1, DBL_MIN);
  n = snprintf(big, sizeof big, "%.17000Lf", LDBL_MIN);
  printf("%d %s\n", n, big);
  n = snprintf(big, sizeof big, "%Lf", LDBL_MAX);
  printf("%d %s\n", n, big);

  printf("[%s] [%10s] [%-10s] [%.2s] [%10.2s] [%.*s] [%.0s] [%c] [%5c] [%-5c] [%%]\n",
         "hello", "hello", "hello", "hello", "hello", 3, "hello", "hello", 'x', 'y', 'z');
  printf("[%s] [%.3s] [%p] [%20p] [%-20p]\n", (char *)0, (char *)0, (void *)0, (void *)0x1234, (void *)main > (void *)0 ? (void *)0xabc : 0);
  printf("%2$s %1$d %3$*4$d|%3$-*4$d|\n", 5, "two", 33, 8);
  printf("%1$s %1$s %2$.3f %3$Lf %2$g\n", "again", 1.25, 2.5L);
  printf("abc%n%hhn%hn%ln\n", &n, &c, &s, &count);
  printf("%d %d %d %ld\n", n, c, s, count);
  printf("%ls %5ls %.2ls %lc\n", L"wide", L"abc", L"abc", L'w');
  for (i = 0; i < 12; i++) {
    memset(big, 'x', 20);
    j = snprintf(big, i, "%d-%s", 123, "abcdef");
    printf("%d [%.20s]\n", j, i ? big : "");
  }
  printf("%d %u %x %ld %lu %lld\n", INT_MIN, UINT_MAX, UINT_MAX, LONG_MIN, ULONG_MAX, LLONG_MIN);
  return 0;
}
