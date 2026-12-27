/* Rounding and exceptions, fenv.h. */
#include <fenv.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
  static const int ways[] = { FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO };
  volatile double one = 1, three = 3, zero = 0, big = 1e300, sink;
  volatile long double lone = 1, lthree = 3;
  fenv_t env;
  fexcept_t flags;
  int i;

  for (i = 0; i < 4; i++) {
    printf("%d", fesetround(ways[i]));
    printf(" %d", fegetround() == ways[i]);
    printf(" %a %a", one / three, -one / three);
    printf(" %La %g %g\n", lone / lthree, rint(2.5 * one), (double)rintl(-1.2L * lone));
  }
  printf("%d\n", fesetround(12345) != 0);
  fesetenv(FE_DFL_ENV);
  printf("%d %d\n", fegetround() == FE_TONEAREST, fetestexcept(FE_ALL_EXCEPT));
  sink = one / zero;
  printf("%d\n", fetestexcept(FE_ALL_EXCEPT) == FE_DIVBYZERO);
  fegetexceptflag(&flags, FE_ALL_EXCEPT);
  feclearexcept(FE_DIVBYZERO);
  big = big * big;
  printf("%d\n", fetestexcept(FE_ALL_EXCEPT) == (FE_OVERFLOW | FE_INEXACT));
  feclearexcept(FE_ALL_EXCEPT);
  feraiseexcept(FE_INVALID);
  fesetexceptflag(&flags, FE_DIVBYZERO);
  printf("%d\n", fetestexcept(FE_ALL_EXCEPT) == (FE_INVALID | FE_DIVBYZERO));
  feholdexcept(&env);
  printf("%d\n", fetestexcept(FE_ALL_EXCEPT));
  feraiseexcept(FE_UNDERFLOW);
  feupdateenv(&env);
  printf("%d\n", fetestexcept(FE_ALL_EXCEPT) == (FE_INVALID | FE_DIVBYZERO | FE_UNDERFLOW));
  return 0;
}
