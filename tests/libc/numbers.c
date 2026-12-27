/* Text to numbers: strtod and the others, with random texts. */
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "random.h"

static void show(const char *s)
{
  char *end;
  union { double value; unsigned long bits; } d;
  union { float value; unsigned int bits; } f;
  union { long double value; unsigned long bits[2]; } l;

  errno = 0;
  d.value = strtod(s, &end);
  printf("%.60s: %016lx %d %d", s, d.bits, (int)(end - s), errno);
  errno = 0;
  f.value = strtof(s, &end);
  printf(" %08x %d %d", f.bits, (int)(end - s), errno);
  errno = 0;
  l.bits[1] = 0;
  l.value = strtold(s, &end);
  printf(" %04lx %016lx %d %d\n", l.bits[1] & 0xffff, l.bits[0], (int)(end - s), errno);
}

static void show_whole(const char *s, int base)
{
  char *end = (char *)s, *end2 = end;       /* not always set when the base is wrong */
  long a;
  unsigned long b;
  int error;
  errno = 0;
  a = strtol(s, &end, base);
  error = errno;
  errno = 0;
  b = strtoul(s, &end2, base);
  printf("%s %d: %ld %d %d %lu %d %d %d\n", s, base, a, (int)(end - s), error, b, (int)(end2 - s), errno, atoi(s));
}

int main(void)
{
  static const char *const texts[] = {
    "", " ", "+", "-", ".", "-.", "e5", ".e5", "1e", "1e+", "1e-x", "0x", "0x.", "0xg", "0x.8", "0x1p", "0x1p+", "0x1.8p1",
    "1.5abc", "  \t\n-1.5", "+1.5", "--1", "1..2", "1.2.3", "inf", "-INF", "infinity", "infinit", "nan", "-nan", "nan(1.)",
    "0", "-0", "0e999999999999", "-0.000", "1e400", "-1e400", "1e-400", "1e5000", "1e-5000", "1e99999999999", "1e-99999999999",
    "2.2250738585072011e-308", "2.2250738585072014e-308", "4.9406564584124654e-324", "2.4703282292062327e-324", "2.4703282292062328e-324",
    "1.7976931348623157e308", "1.7976931348623158e308", "1.7976931348623159e308", "9007199254740993", "9007199254740992.99999999999999999999",
    "9007199254740993.00000000000000000000000000001", "0x1.fffffffffffff8p0", "0x1.fffffffffffff7p0", "0x1.00000000000008p0",
    "0x1.000000000000080000000000000001p0", "0x.0000000000000000000000001p100", "0x123456789abcdef0123456789p-10", "0x1p-1074", "0x1p-1075",
    "0x1.8p-1075", "0x1p-16445", "0x1p-16446", "0x1p1024", "0x1p16384", "3.4028235677973366e38", "3.4028235e38", "1.17549435e-38", "7.006492321624085e-46",
    "7.006492321624086e-46", "3.6e-4951", "1.8e-4951", "1.9e-4951", "1.18973149535723176502e4932", "1.18973149535723176509e4932",
    "0.1", "0.2", "0.3", "1e22", "1e23", "123456789012345678901234567890", "1e27", "1e28", "8.5", "1,5", "1 5"
  };
  char text[3000], *p;
  int i, j, n;

  for (i = 0; i < (int)(sizeof texts / sizeof *texts); i++) show(texts[i]);
  for (i = 0; i < 40000; i++) {                 /* random digits */
    p = text;
    if (below(4) == 0) *p++ = '-';
    n = below(100) ? 1 + below(25) : 1 + below(1500);
    j = below(3) ? below(n + 1) : -1;
    while (n >= 0) {
      if (n-- == j) *p++ = '.';
      *p++ = '0' + below(10);
    }
    if (below(3)) sprintf(p, "e%d", (int)below(below(4) ? 60 : below(3) ? 640 : 9900) * (below(2) ? 1 : -1));
    else *p = 0;
    show(text);
  }
  for (i = 0; i < 20000; i++) {                 /* numbers half-way between two others */
    union { double value; unsigned long bits; } d;
    do d.bits = number() >> 1; while (d.value - d.value != 0);
    if (below(2)) d.bits = (d.bits & 0xfffffffffffffUL) | 0x3f0UL + below(80) << 52;
    if (below(100) == 0) d.bits &= 0xfffffffffffffUL;
    if (d.value == 0) continue;
    if (below(2)) {
      long double half = d.value;
      d.bits++;
      half = (half + d.value) / 2;
      sprintf(text, "%.1080Lg", half);
      p = strchr(text, 'e');
      n = p ? p - text : (int)strlen(text);
      if (p ? below(3) == 0 : below(3) == 0 && strchr(text, '.')) {     /* just more than the half */
        memmove(text + n + 1, text + n, strlen(text + n) + 1);
        text[n] = '1';
      }
    } else {
      sprintf(text, "%.*g", (int)below(20) + 1, d.value);
    }
    show(text);
  }
  for (i = 0; i < 5000; i++) {
    p = text + sprintf(text, below(2) ? "-0x" : "0x");
    p += sprintf(p, "%lx", any_number());
    if (below(2)) p += sprintf(p, ".%lx", any_number());
    if (below(2)) p += sprintf(p, "%lx", any_number());
    n = below(below(2) ? 2300 : 34000);
    if (below(3)) sprintf(p, "p%d", below(2) ? n : -n);
    show(text);
  }

  for (i = 0; i < 20000; i++) {
    static const int bases[] = { 0, 10, 16, 8, 2, 36, 7, 1, 37 };
    static const char letters[] = "0123456789abcdefxzABCDEFXZ-+ .";
    p = text;
    if (below(3) == 0) *p++ = "+- \t"[below(4)];
    if (below(3) == 0) p += sprintf(p, "0x");
    n = below(24);
    j = below(3) ? 10 : sizeof letters - 1;
    while (n--) *p++ = letters[below(j)];
    *p = 0;
    show_whole(text, bases[below(9)]);
  }
  show_whole("9223372036854775807", 10);
  show_whole("9223372036854775808", 10);
  show_whole("-9223372036854775808", 10);
  show_whole("-9223372036854775809", 10);
  show_whole("18446744073709551615", 0);
  show_whole("18446744073709551616", 0);
  show_whole("-18446744073709551615", 0);

  {                                             /* sscanf */
    int a = 0, b = 0, c = 0, at = 0;
    unsigned int u;
    long l;
    char word[20], one, set[20];
    float f;
    double d;
    long double ld;
    short h;
    n = sscanf("12 -34 0x1f rest", "%d%d%i%n", &a, &b, &c, &at);
    printf("%d %d %d %d %d\n", n, a, b, c, at);
    n = sscanf("abc:def,ghi", "%[^:]:%3s%c", word, set, &one);
    printf("%d %s %s %c\n", n, word, set, one);
    n = sscanf("  1.5 2.25e3 -0x1.8p2x", "%f%lf%Lf%c", &f, &d, &ld, &one);
    printf("%d %g %g %Lg %c\n", n, f, d, ld, one);
    n = sscanf("123456", "%2d%3d%d", &a, &b, &c);
    printf("%d %d %d %d\n", n, a, b, c);
    printf("%d\n", sscanf("x", "%d", &a));
    printf("%d\n", sscanf("", "%d", &a));
    printf("%d\n", sscanf("   ", "%s", word));
    printf("%d\n", sscanf("5%", "%d%%%n", &a, &at));
    n = sscanf("77 ff 0755 99999999999", "%o %x %i %ld", &u, &a, &b, &l);
    printf("%d %u %d %d %ld\n", n, u, a, b, l);
    n = sscanf("a]b-c", "%[]a]%[a-z]%*c%hd", word, set, &h);
    printf("%d %s %s\n", n, word, set);
    n = sscanf("10 20 30", "%*d %d %*d%n", &a, &at);
    printf("%d %d %d\n", n, a, at);
    n = sscanf("12:34:56 PM", "%2d:%2d:%2d %2c", &a, &b, &c, word);
    printf("%d %d %d %d %.2s\n", n, a, b, c, word);
  }
  return 0;
}
