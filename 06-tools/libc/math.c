/* Mathematical functions. All are computed as long doubles, with 11 bits more than a
   double: the results for doubles are nearly always the nearest ones. */

#include <limits.h>
#include <math.h>
#include "libc.h"

#undef isnan
#undef isinf

/* In x87.S */
long double __sin(long double);
long double __cos(long double);
long double __ylog2(long double, long double);
long double __ylog2_1p(long double, long double);
long double __exp2m1(long double);

#define LN2 0.693147180559945309417232121458176568L
#define LOG2_E 1.442695040888963407359924681001892137L
#define LOG10_2 0.301029995663981195213738894724493027L

/* ---- Exponentials and logarithms ---- */

/* 2^n * 2^x */
static long double exp2_sum(long double n, long double x)
{
  return ldexpl(1 + __exp2m1(x), n);
}

long double exp2l(long double x)
{
  long double n;
  if (x != x) return x;
  if (x > 20000) return HUGE_VALL;
  if (x < -20000) return 0;
  n = rintl(x);
  return exp2_sum(n, x - n);
}

long double expl(long double x)
{
  long double n;
  if (x != x) return x;
  if (x > 12000) return HUGE_VALL;
  if (x < -12000) return 0;
  /* x - n * ln(2), with ln(2) in two parts: the first product is exact */
  n = rintl(x * LOG2_E);
  x = (x - n * 0x0.B17217F7p0L) - n * 0x0.D1CF79ABC9E3B398p-32L;
  return exp2_sum(n, x * LOG2_E);
}

long double expm1l(long double x)
{
  if (x > -0.4L && x < 0.4L) return x == 0 ? x : __exp2m1(x * LOG2_E);
  return expl(x) - 1;
}

long double logl(long double x) { return __ylog2(LN2, x); }
long double log2l(long double x) { return __ylog2(1, x); }
long double log10l(long double x) { return __ylog2(LOG10_2, x); }

long double log1pl(long double x)
{
  if (x > -0.29L && x < 0.29L) return x == 0 ? x : __ylog2_1p(LN2, x);
  return logl(1 + x);
}

long double powl(long double x, long double y)
{
  int negative = 0, whole, odd;
  long double t, n;

  if (y == 0 || x == 1) return 1;
  if (x != x || y != y) return x + y;
  whole = rintl(y) == y;                /* also for infinity */
  odd = whole && fabsl(fmodl(y, 2)) == 1;
  if (isinfl(y)) {
    t = fabsl(x);
    if (t == 1) return 1;
    return (t > 1) == (y > 0) ? HUGE_VALL : 0;
  }
  if (x == 0 || isinfl(x)) {
    t = (x == 0) == (y > 0) ? 0 : HUGE_VALL;
    return odd && __signbitl(x) ? -t : t;
  }
  if (x < 0) {
    if (!whole) return (x - x) / (x - x);
    x = -x;
    negative = odd;
  }
  if (whole && fabsl(y) <= 64) {        /* exact, when the result is a small number */
    int i = fabsl(y);
    for (t = 1, n = x; i; i >>= 1, n *= n) if (i & 1) t *= n;
    if (y < 0) t = 1 / t;
    if (t != 0 && !isinfl(t)) return negative ? -t : t;
  }
  t = __ylog2(y, x);
  if (t > 20000) t = HUGE_VALL;
  else if (t < -20000) t = 0;
  else {
    n = rintl(t);
    t = exp2_sum(n, t - n);
  }
  return negative ? -t : t;
}

long double cbrtl(long double x)
{
  long double y;
  if (x == 0 || x - x != 0) return x;
  y = exp2l(log2l(fabsl(x)) / 3);
  if (x < 0) y = -y;
  return y - (y * y * y - x) / (3 * y * y);
}

/* ---- Angles ---- */

/* The processor only knows 66 bits of pi. To keep a good result near its multiples, remove
   n times pi/2 here, in three parts. The first two products are exact up to 2^31. Above,
   the result gets less and less precise. */
static long double reduce(long double x, int *quarter)
{
  long double n;
  if (fabsl(x) >= 2147483648.0L) x = fmodl(x, 6.283185307179586476925286766559005768L);
  n = rintl(x * 0.636619772367581343075535053490057448L);
  *quarter = (long)n & 3;
  x = x - n * 0x1.921FB544p0L;
  x = x - n * 0x0.42D18469p-32L;
  return x - n * 0x0.898CC51701B839A2p-64L;
}

long double sinl(long double x)
{
  int quarter;
  if (x == 0) return x;                 /* -0 stays -0 */
  if (x - x != 0) return x - x;
  x = reduce(x, &quarter);
  x = quarter & 1 ? __cos(x) : __sin(x);
  return quarter & 2 ? -x : x;
}

long double cosl(long double x)
{
  int quarter;
  if (x - x != 0) return x - x;
  x = reduce(x, &quarter);
  x = quarter & 1 ? __sin(x) : __cos(x);
  return quarter == 1 || quarter == 2 ? -x : x;
}

long double tanl(long double x)
{
  int quarter;
  if (x == 0) return x;                 /* -0 stays -0 */
  if (x - x != 0) return x - x;
  x = reduce(x, &quarter);
  return quarter & 1 ? -__cos(x) / __sin(x) : __sin(x) / __cos(x);
}

long double atanl(long double x) { return atan2l(x, 1); }
long double asinl(long double x) { return atan2l(x, sqrtl((1 - x) * (1 + x))); }
long double acosl(long double x) { return atan2l(sqrtl((1 - x) * (1 + x)), x); }

/* ---- Hyperbolic functions ---- */

long double sinhl(long double x)
{
  long double t = fabsl(x);
  if (x == 0 || x - x != 0) return x;
  if (t < 1) {
    t = expm1l(t);
    t = (t + t / (t + 1)) / 2;
  } else if (t < 11000) {
    t = expl(t);
    t = (t - 1 / t) / 2;
  } else {
    t = expl(t / 2);                    /* only the half does not overflow */
    t = t / 2 * t;
  }
  return x < 0 ? -t : t;
}

long double coshl(long double x)
{
  long double t = fabsl(x);
  if (t < 11000) {
    t = expl(t);
    return (t + 1 / t) / 2;
  }
  t = expl(t / 2);
  return t / 2 * t;
}

long double tanhl(long double x)
{
  long double t = fabsl(x);
  if (x == 0 || x != x) return x;
  if (t > 40) {
    t = 1;
  } else {
    t = expm1l(2 * t);
    t = t / (t + 2);
  }
  return x < 0 ? -t : t;
}

long double asinhl(long double x)
{
  long double t = fabsl(x);
  if (x == 0 || x - x != 0) return x;
  if (t > 1e10L) t = logl(t) + LN2;
  else t = log1pl(t + t * t / (1 + sqrtl(1 + t * t)));
  return x < 0 ? -t : t;
}

long double acoshl(long double x)
{
  if (x < 1) return (x - x) / (x - x);
  if (x > 1e10L) return logl(x) + LN2;
  x -= 1;
  return log1pl(x + sqrtl(2 * x + x * x));
}

long double atanhl(long double x)
{
  long double t = fabsl(x);
  if (x == 0) return x;
  t = log1pl(2 * t / (1 - t)) / 2;
  return x < 0 ? -t : t;
}

/* ---- Others ---- */

long double hypotl(long double x, long double y)
{
  int e = 0;
  if (isinfl(x) || isinfl(y)) return HUGE_VALL;
  x = fabsl(x);
  y = fabsl(y);
  if (x < y) {
    long double t = x;
    x = y;
    y = t;
  }
  if (y == 0) return x;
  if (x > 0x1p8000L) e = 9000;          /* the squares would overflow, or vanish */
  if (x < 0x1p-8000L) e = -9000;
  if (e) {
    x = ldexpl(x, -e);
    y = ldexpl(y, -e);
  }
  x = sqrtl(x * x + y * y);
  return e ? ldexpl(x, e) : x;
}

long double nearbyintl(long double x) { return rintl(x); }

long double roundl(long double x)       /* halves go away from 0 */
{
  long double t = truncl(x);
  if (fabsl(x - t) >= 0.5L) t += x < 0 ? -1 : 1;
  return t;
}

long long llroundl(long double x) { return (long)roundl(x); }
long lroundl(long double x) { return (long)roundl(x); }
long lrintl(long double x) { return llrintl(x); }

long double modfl(long double x, long double *whole)
{
  long double t = isinfl(x) ? x : truncl(x);
  *whole = t;
  return copysignl(t == x ? 0 : x - t, x);
}

double modf(double x, double *whole)
{
  long double t;
  x = modfl(x, &t);
  *whole = t;
  return x;
}

float modff(float x, float *whole)
{
  long double t;
  x = modfl(x, &t);
  *whole = t;
  return x;
}

long double copysignl(long double x, long double y)
{
  return __signbitl(x) == __signbitl(y) ? x : -x;
}

long double fdiml(long double x, long double y)
{
  if (x != x || y != y) return x + y;
  return x > y ? x - y : 0;
}

long double fmaxl(long double x, long double y) { return x != x || (y == y && x < y) ? y : x; }
long double fminl(long double x, long double y) { return x != x || (y == y && x > y) ? y : x; }

/* The next number, by adding 1 to the bits of x seen as a whole number. */
#define NEXT(function, type, whole) \
type function(type x, type y) \
{ \
  union { type value; whole bits; } u; \
  if (x != x || y != y) return x + y; \
  if (x == y) return y; \
  u.value = x; \
  if (x == 0) { \
    u.bits = 1; \
    return y < 0 ? -u.value : u.value; \
  } \
  if ((x < y) == (x > 0)) u.bits++; \
  else u.bits--; \
  return u.value; \
}
NEXT(nextafter, double, unsigned long)
NEXT(nextafterf, float, unsigned int)

long double nextafterl(long double x, long double y)
{
  union { long double value; unsigned long m; unsigned short part[8]; } u;
  if (x != x || y != y) return x + y;
  if (x == y) return y;
  u.value = x == 0 ? 0 : x;
  if (x == 0) {
    u.m = 1;
    return y < 0 ? -u.value : u.value;
  }
  if ((x < y) == (x > 0)) {
    if (++u.m == 0 || (u.m == 1UL << 63 && !(u.part[4] & 0x7fff))) {
      u.m = 1UL << 63;
      u.part[4]++;
    }
  } else {
    if (u.m-- == 1UL << 63) {
      if ((--u.part[4] & 0x7fff) != 0) u.m = ~0UL;
    }
  }
  return u.value;
}

/* From its bits: what the processor gives for 0 / 0 is negative. */
float nanf(const char *text)
{
  union { unsigned int bits; float value; } u;
  (void)text;
  u.bits = 0x7fc00000;
  return u.value;
}

double nan(const char *text) { return nanf(text); }
long double nanl(const char *text) { return nanf(text); }

/* ---- The same ones for double and float ---- */

#define ONE(name) \
  double name(double x) { return name ## l(x); } \
  float name ## f(float x) { return name ## l(x); }
#define TWO(name) \
  double name(double x, double y) { return name ## l(x, y); } \
  float name ## f(float x, float y) { return name ## l(x, y); }
#define WHOLE(type, name) \
  type name(double x) { return name ## l(x); } \
  type name ## f(float x) { return name ## l(x); }

ONE(exp) ONE(exp2) ONE(expm1) ONE(log) ONE(log2) ONE(log10) ONE(log1p) ONE(cbrt)
ONE(sin) ONE(cos) ONE(tan) ONE(asin) ONE(acos) ONE(atan)
ONE(sinh) ONE(cosh) ONE(tanh) ONE(asinh) ONE(acosh) ONE(atanh)
ONE(fabs) ONE(floor) ONE(ceil) ONE(trunc) ONE(rint) ONE(nearbyint) ONE(round)
TWO(pow) TWO(atan2) TWO(fmod) TWO(remainder) TWO(hypot) TWO(copysign)
TWO(fdim) TWO(fmax) TWO(fmin)
WHOLE(long, lrint) WHOLE(long, lround) WHOLE(long long, llrint) WHOLE(long long, llround)
