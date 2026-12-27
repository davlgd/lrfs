#include "t.h"
double id(double x) { return x; }
float fl(float x) { return x; }
static ul ut[] = {0,
                  1,
                  0x7fffffff,
                  0x80000000,
                  0xffffffff,
                  0x100000000,
                  0x7fffffffffffffff,
                  0x8000000000000000,
                  0x8000000000000400,
                  0x8000000000000401,
                  0x8000000000000c00,
                  0xffffffffffffffff,
                  0xfffffffffffffbff,
                  0xfffffffffffffc00,
                  0x8000008000000000,
                  0x8000008000000001,
                  9007199254740993,
                  0x20000000000003};
static double dt[] = {0,
                      0.5,
                      1.5,
                      255.9,
                      65535.9,
                      2147483647.5,
                      4294967295.9,
                      9.2e18,
                      1.8e19,
                      9223372036854775808.0,
                      18446744073709549568.0};
int main(void) {
  int i;
  for (i = 0; i < sizeof ut / 8; i++) {
    ul u = ut[i];
    long s = u;
    unsigned w = u;
    int n = u;
    us h = u;
    uc b = u;
    signed char c = u;
    double d;
    float f;
    long double l;
    d = u;
    f = u;
    l = u;
    printf("%.17g %.9g %.21Lg\n", d, f, l);
    d = s;
    f = s;
    l = s;
    printf("%.17g %.9g %.21Lg\n", d, f, l);
    d = w;
    f = w;
    l = w;
    printf("%.17g %.9g %.21Lg\n", d, f, l);
    d = n;
    f = n;
    l = n;
    printf("%.17g %.9g %.21Lg\n", d, f, l);
    d = h;
    f = b;
    l = c;
    printf("%.17g %.9g %.21Lg\n", d, f, l);
    d = (float)u;
    printf("%.17g\n", d);
    printf("%.17g\n", (double)(u * 1.0f));
    printf("%.17g %.17g\n", u + 0.5, w + 0.5f + (double)c);
    d = (int)u;
    f = (short)u;
    printf("%g %g\n", d, f);
    d = (unsigned)(u >> 3);
    printf("%g\n", d);
  }
  for (i = 0; i < sizeof dt / 8; i++) {
    double d = dt[i];
    float f = d;
    if (d < 1.8446744073709552e19)
      printf("%lu %lu %d\n", (ul)d, f < 1.8446744e19f ? (ul)f : 1, (ul)d == (ul)(long double)d);
    if (d < 9.2233720368547758e18) printf("%ld %ld\n", (long)d, (long)-d);
    if (d < 4294967296.) {
      unsigned u = d;
      printf("%u\n", u);
      printf("%u\n", (unsigned)d);
      u = f < 4294967296.f ? f : 7;
      printf("%u\n", u);
    }
    if (d < 2147483648.) printf("%d %d\n", (int)d, (int)-d);
    if (d < 256) printf("%d %d\n", (uc)d, (us)d);
    printf("%d %d\n", (_Bool)d, !d);
  }
  {
    ul u = 5;
    u += 0.9;
    P(u);
    u = 0xffffffffffffff00;
    u *= 0.5;
    P(u);
    int k = 7;
    k *= 1.5;
    P(k);
    uc c = 200;
    c += 10.7;
    P(c);
    c /= 0.9f;
    P(c);
    unsigned w = 3000000000u;
    w += 0.5;
    P(w);
    w = -1;
    double q = w;
    printf("%g\n", q);
    long s = -3;
    q = s;
    printf("%g\n", q + w);
    float g = 3;
    g += 0x7fffffff;
    printf("%g\n", g);
    g = 0.1;
    printf("%d %d\n", g == 0.1, g == 0.1f);
    printf("%.17g\n", g * 3.0f + 0.1);
  }
  printf("%.17g %.17g %.17g\n", 1.0 / 49 * 49, 0.1 + 0.2, 1e16 + 2.9999);
  {
    volatile double x = 1e16, y = 2.9999;
    printf("%d\n", x + y == 1e16 + 2.9999);
  }
  return 0;
}
