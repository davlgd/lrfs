/* Mathematical functions: the results are compared by near.c, as they may differ a little. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "random.h"

static double between(double low, double high)
{
  return low + (high - low) * ((number() >> 11) / 9007199254740992.0);
}

/* From very small to very large, with a sign. */
static double any(int power)
{
  double x = 1 + (number() >> 12) / 4503599627370496.0;
  x = ldexp(x, (int)below(2 * power) - power);
  return below(2) ? x : -x;
}

/* The witness uses its functions for long doubles: some others give 2 or 3 wrong units. */
#ifdef __GLIBC__
#define DOUBLE(name) name ## l
#else
#define DOUBLE(name) name
#endif

#define SHOW(name, value) printf("%s %.20g %a\n", name, x, (double)(value))
#define SHOW_LONG(name, value) printf("%s %.20g %La\n", name "l", x, (long double)(value))
#define ONE(name) SHOW(#name, DOUBLE(name)(x)); SHOW_LONG(#name, name ## l((long double)x)); SHOW(#name "f", (double)name ## f((float)x))
#define EXACT(name) printf("= %s %a %a %La %a\n", #name, x, (double)(name(x)), (long double)(name ## l((long double)x * 1.0000001L)), (double)name ## f((float)x))
#define EXACT2(name) printf("= %s %a %a %a %La %a\n", #name, x, y, (double)(name(x, y)), plain(name ## l(x, (long double)y)), (double)name ## f((float)x, (float)y))

/* The smallest long doubles can be written in several ways: make them larger. */
static long double plain(long double x)
{
  return fabsl(x) < 1e-4900L ? x * 0x1p100L : x;
}

/* At 0, -0 and the infinities, the results are exact. Whether "not a number" has a sign
   does not matter. */
static void edge(const char *name, double x, double y, long double z, float t)
{
  if (y != y) printf("= %s %g nan %d %d\n", name, x, z != z, t != t);
  else printf("= %s %g %.15g %.15Lg %.6g\n", name, x, y, z, t);
}
#define EDGE(name) edge(#name, x, name(x), name ## l(x), name ## f(x))

int main(void)
{
  double special[] = { 0, -0.0, 0.5, -0.5, 1, -1, 1.5, -1.5, 2, -2, 2.5, -2.5, 3, 1e300, -1e300, 1e-310, HUGE_VAL, -HUGE_VAL };
  int i, j, e;
  double x, y;
  long double l;

  for (i = 0; i < 4000; i++) {
    x = below(2) ? between(-30, 30) : any(20);
    ONE(sin); ONE(cos); ONE(tan); ONE(atan);
    if (fabs(x) < 700) { ONE(exp); ONE(sinh); ONE(cosh); ONE(exp2); ONE(expm1); }
    ONE(tanh); ONE(asinh); ONE(cbrt);
    x = between(-1, 1);
    ONE(asin); ONE(acos); ONE(atanh); ONE(log1p);
    x = below(2) ? between(0, 10) : fabs(any(600));
    ONE(log); ONE(log2); ONE(log10);
    printf("= sqrt %a %a %La %a\n", x, sqrt(x), sqrtl(x), sqrtf(x));
    if (x >= 1) { ONE(acosh); }
    y = between(-40, 40);
    if (below(3) == 0) y = (int)y;
    if (fabs(log2(x) * y) < 1000) { SHOW("pow", DOUBLE(pow)(x, y)); SHOW_LONG("pow", powl(x, y)); }
    y = any(10);
    x = any(10);
    SHOW("atan2", DOUBLE(atan2)(x, y)); SHOW("hypot", DOUBLE(hypot)(x, y)); SHOW_LONG("hypot", hypotl(x, y));
  }
  for (i = 0; i < 4000; i++) {
    x = i < 18 ? special[i] : below(2) ? any(60) : (long)below(41) / 2.0 - 10;
    y = below(18) == 0 ? special[below(18)] : below(2) ? any(60) : (long)below(41) / 2.0 - 10;
    EXACT(floor); EXACT(ceil); EXACT(trunc); EXACT(round); EXACT(rint); EXACT(nearbyint); EXACT(fabs);
    if (y != 0 && fabs(x) < 1e300) { EXACT2(fmod); EXACT2(remainder); }
    EXACT2(copysign); EXACT2(fdim); EXACT2(fmax); EXACT2(fmin); EXACT2(nextafter);
    if (fabs(x) < 1e18) printf("= %ld %ld %lld %lld\n", lrint(x), lround(x), llrintl(x), llroundf(x));
    printf("= %a", modf(x, &y));
    printf(" %a", y);
    printf(" %a", frexp(x, &e));
    printf(" %d", e);
    printf(" %La", frexpl(x, &e));
    if (x != 0 && fabs(x) < 1e301) printf(" %d %a", ilogb(x), logb(x));
    j = (int)below(4400) - 2200;
    printf(" %a %La %a\n", ldexp(x, j), plain(ldexpl(x, j * 8)), ldexpf(x, j / 8));
    printf("= %d %d %d %d %d\n", fpclassify(x) == FP_SUBNORMAL, !!isnan(x), !!isinf(x), !!isfinite(x), !!signbit(x));
  }
  for (i = 0; i < 18; i++) for (j = 0; j < 18; j++) {
    x = special[i];
    y = special[j];
    if (pow(x, y) != pow(x, y)) printf("= pow %g %g nan\n", x, y);
    else if (fabs(x) < 4 && fabs(y) < 4) printf("pow(,%g) %.20g %a\n", y, x, pow(x, y));
    else printf("= pow %g %g %g\n", x, y, pow(x, y));
    printf("atan2(,%g) %.20g %a\n", y, x, atan2(x, y));
  }
  for (i = 0; i < 18; i++) {
    x = special[i];
    if (x != 0 && x - x == 0) continue;
    EDGE(sin); EDGE(cos); EDGE(tan); EDGE(asin); EDGE(acos); EDGE(atan);
    EDGE(sinh); EDGE(cosh); EDGE(tanh); EDGE(asinh); EDGE(acosh); EDGE(atanh);
    EDGE(exp); EDGE(exp2); EDGE(expm1); EDGE(log); EDGE(log2); EDGE(log10); EDGE(log1p);
    EDGE(sqrt); EDGE(cbrt); EDGE(logb); EDGE(fabs); EDGE(floor); EDGE(rint); EDGE(round);
  }
  l = nextafterl(1, 2);
  printf("= %La %La %d\n", l, nextafterl(1, 0), nextafterl(0, 1) == ldexpl(1, -16445));
  printf("= %g %g %g %g %g %g\n", exp(1000), exp(-1000), log(0), exp(-HUGE_VAL), atan(HUGE_VAL), tanh(HUGE_VAL));
  return 0;
}
