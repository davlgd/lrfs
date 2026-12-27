/* Changes to the exponent of a number. */

#include <limits.h>
#include <math.h>
#include "libc.h"

static long double scale(long double x, long n, int bits)
{
  unsigned long m;
  int e;

  if (x == 0 || x - x != 0) return x;   /* also for infinity and what is not a number */
  if (n > 40000) n = 40000;
  if (n < -40000) n = -40000;
  e = __split(x, &m);
  return __make(x < 0, m, e + n, 0, bits);
}

float ldexpf(float x, int n) { return scale(x, n, 24); }
double ldexp(double x, int n) { return scale(x, n, 53); }
long double ldexpl(long double x, int n) { return scale(x, n, 64); }
float scalbnf(float x, int n) { return scale(x, n, 24); }
double scalbn(double x, int n) { return scale(x, n, 53); }
long double scalbnl(long double x, int n) { return scale(x, n, 64); }
float scalblnf(float x, long n) { return scale(x, n, 24); }
double scalbln(double x, long n) { return scale(x, n, 53); }
long double scalblnl(long double x, long n) { return scale(x, n, 64); }

/* x = result * 2^e, with a result from 0.5 to 1 */
long double frexpl(long double x, int *e)
{
  unsigned long m;

  *e = 0;
  if (x == 0 || x - x != 0) return x;
  *e = __split(x, &m) + 64;
  while (!(m >> 63)) {
    m <<= 1;
    --*e;
  }
  return __make(x < 0, m, -64, 0, 64);
}

double frexp(double x, int *e) { return frexpl(x, e); }
float frexpf(float x, int *e) { return frexpl(x, e); }

int ilogbl(long double x)
{
  int e;
  if (x == 0) return FP_ILOGB0;
  if (x != x) return FP_ILOGBNAN;
  if (x - x != 0) return INT_MAX;
  frexpl(x, &e);
  return e - 1;
}

int ilogb(double x) { return ilogbl(x); }
int ilogbf(float x) { return ilogbl(x); }

long double logbl(long double x)
{
  if (x == 0) return -1 / (x * x);
  if (x - x != 0) return x * x;
  return ilogbl(x);
}

double logb(double x) { return logbl(x); }
float logbf(float x) { return logbl(x); }
