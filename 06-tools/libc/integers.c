#include <inttypes.h>
#include <stdlib.h>

int abs(int n) { return n < 0 ? -n : n; }
long labs(long n) { return n < 0 ? -n : n; }
long long llabs(long long n) { return n < 0 ? -n : n; }
intmax_t imaxabs(intmax_t n) { return n < 0 ? -n : n; }

div_t div(int a, int b)
{
  div_t r;
  r.quot = a / b;
  r.rem = a % b;
  return r;
}

ldiv_t ldiv(long a, long b)
{
  ldiv_t r;
  r.quot = a / b;
  r.rem = a % b;
  return r;
}

lldiv_t lldiv(long long a, long long b)
{
  lldiv_t r;
  r.quot = a / b;
  r.rem = a % b;
  return r;
}

imaxdiv_t imaxdiv(intmax_t a, intmax_t b)
{
  imaxdiv_t r;
  r.quot = a / b;
  r.rem = a % b;
  return r;
}
