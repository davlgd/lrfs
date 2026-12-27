#include <ctype.h>
#include <inttypes.h>
#include <limits.h>
#include <stdlib.h>
#include "libc.h"

/* The value without its sign. It overflows if it does not fit in 64 bits. */
static unsigned long parse(const char *s, char **end, int base, int *negative, int *overflow)
{
  const char *start = s;
  unsigned long n = 0;
  int any = 0;

  *negative = *overflow = 0;
  if (base < 0 || base == 1 || base > 36) {
    if (end) *end = (char *)s;
    errno = EINVAL;
    return 0;
  }
  while (isspace((unsigned char)*s)) s++;
  if (*s == '-' || *s == '+') *negative = *s++ == '-';
  if ((base == 0 || base == 16) && *s == '0' && (s[1] | 32) == 'x' && isxdigit((unsigned char)s[2])) {
    s += 2;
    base = 16;
  }
  if (base == 0) base = *s == '0' ? 8 : 10;
  for (;; s++) {
    int digit = (unsigned char)*s;
    if (isdigit(digit)) digit -= '0';
    else if (isalpha(digit)) digit = (digit | 32) - 'a' + 10;
    else break;
    if (digit >= base) break;
    any = 1;
    if (n > (ULONG_MAX - digit) / base) *overflow = 1;
    else n = n * base + digit;
  }
  if (end) *end = (char *)(any ? s : start);
  return n;
}

long strtol(const char *s, char **end, int base)
{
  int negative, overflow;
  unsigned long n = parse(s, end, base, &negative, &overflow);

  if (overflow || n > (unsigned long)LONG_MAX + negative) {
    errno = ERANGE;
    return negative ? LONG_MIN : LONG_MAX;
  }
  return negative ? -n : n;
}

unsigned long strtoul(const char *s, char **end, int base)
{
  int negative, overflow;
  unsigned long n = parse(s, end, base, &negative, &overflow);

  if (overflow) {
    errno = ERANGE;
    return ULONG_MAX;
  }
  return negative ? -n : n;
}

long long strtoll(const char *s, char **end, int base) { return strtol(s, end, base); }
unsigned long long strtoull(const char *s, char **end, int base) { return strtoul(s, end, base); }
intmax_t strtoimax(const char *s, char **end, int base) { return strtol(s, end, base); }
uintmax_t strtoumax(const char *s, char **end, int base) { return strtoul(s, end, base); }
int atoi(const char *s) { return strtol(s, 0, 10); }
long atol(const char *s) { return strtol(s, 0, 10); }
long long atoll(const char *s) { return strtol(s, 0, 10); }
