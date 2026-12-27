#include "t.h"
#define F(a, op, b)                                                                                \
  {                                                                                                \
    volatile double x = a, y = b;                                                                  \
    double r = x op y;                                                                             \
    if (r != (a)op(b)) printf("%s %.17g %.17g\n", #a #op #b, r, (a)op(b));                         \
  }
int main(void) {
  F(1.0, +, 1.1102230246251568e-16)
  F(1.0, +, 1.1102230246251565e-16) F(9007199254740992.0, +, 1.0000000000000002)
      F(4503599627370497.5, *, 1.0000000000000002) F(1.0000000000000002, *, 1.0000000000000002)
          F(1.0000000000000004, *, 1.4999999999999998) F(2.2250738585072014e-308, /, 3.0)
              F(1.7976931348623157e308, /, 0.1) F(5e-324, *, 0.7)
                  F(3.0000000000000004, /, 1.9999999999999998)
                      printf("%g %g\n", (const double)1.5 + (const double)2.5,
                             (const float)1.5f * (volatile float)2.0f);
  const double k = 1.5;
  printf("%g\n", (const double)1.0 / k);
  printf("%d %d %d\n", 1.0 < 2.0, 1.5f == 1.5, 0.0 == -0.0);
  printf("%g %g %g\n", -0.0, 0.0 * -1, -(0.0));
  {
    double z = 0;
    printf("%g %g\n", -z, 0 - z);
    float f = 0;
    printf("%g\n", -f);
    long double l = 0;
    printf("%Lg\n", -l);
  }
  printf("%lu %ld %d %u\n", 0xffffffffffffffffUL / 3, -7L / 2, -7 % 3, -7u % 3);
  printf("%d %d %ld %u\n", -8 >> 1, (int)(-8u >> 1), -1L >> 63, 1u << 31);
  printf("%d %d\n", (char)200, (uc)-1);
  printf("%d %d\n", (short)40000, -1 < 0u);
  printf("%ld %lu\n", (long)-1.5, (ul)1.8e19);
  printf("%lx\n", ~0U + 1L);
  printf("%d %d\n", 'a' - 'b', sizeof('a'));
  printf("%d\n", '\377');
  printf("%d %d\n", 0x80000000 < 0, 2147483648 < 0);
  printf("%d\n", (_Bool)0.5);
  printf("%d\n", (_Bool)0x100000000);
  enum { A = -1, B = 0x7fffffff };
  enum { C = 0x80000000u };
  enum { D = 0x100000000 };
  printf("%d %d %ld\n", A < 0, C > 0, (long)D);
  printf("%ld %ld\n", (long)A, (long)C);
  return 0;
}
