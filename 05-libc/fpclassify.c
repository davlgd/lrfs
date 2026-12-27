/* What a floating-point number is. */

#include <math.h>
#include "libc.h"

#undef isnan
#undef isinf

int isnanl(long double x) { return x != x; }
int isinfl(long double x) { return x == x && x - x != 0 ? (x < 0 ? -1 : 1) : 0; }
int finitel(long double x) { return x - x == 0; }
int isnan(double x) { return isnanl(x); }
int isinf(double x) { return isinfl(x); }
int finite(double x) { return finitel(x); }

int __signbitl(long double x)
{
  union {
    long double value;
    double as_double;
    unsigned short part[8];
  } u;
  u.value = x;
  return u.part[sizeof(long double) == 8 ? 3 : 4] >> 15;
}

static int classify(long double x, long double smallest)
{
  if (x != x) return FP_NAN;
  if (x - x != 0) return FP_INFINITE;
  if (x == 0) return FP_ZERO;
  if (x < 0) x = -x;
  return x < smallest ? FP_SUBNORMAL : FP_NORMAL;
}

#ifndef __LRFS_C__                      /* c cannot read these numbers */
int __fpclassifyf(float x) { return classify(x, 1.17549435e-38L); }
int __fpclassify(double x) { return classify(x, 2.2250738585072014e-308L); }
#endif

int __fpclassifyl(long double x)
{
  unsigned long m;
  int kind = classify(x, 0);
  if (kind != FP_NORMAL) return kind;
  __split(x, &m);
  return m >> 63 ? FP_NORMAL : FP_SUBNORMAL;
}
