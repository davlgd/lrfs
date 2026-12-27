#include "t.h"
static void c(long double x) {
  printf("%d %u %ld %lu %d %d %d\n", (int)x, x >= 0 ? (unsigned)x : 0, (long)x, x >= 0 ? (ul)x : 0,
         (short)x, (signed char)x, x != 0);
}
long double z = 0;
int main(void) {
  long double one = 1;
  int i = one - 1e-19L;
  unsigned u = 4294967296.0L - 1e-9L;
  P(i);
  P(u);
  c(0.99999999999999999999L);
  c(-0.99999999999999999999L);
  c(2.9999999999999999999L);
  long double big = 4294967295.99999999L;
  u = big;
  P(u);
  big = 2147483647.99999999L;
  i = big;
  P(i);
  big = 9223372036854775807.0L;
  long l = big;
  P(l);
  big = 18446744073709551615.0L;
  ul v = big;
  printf("%lu\n", v);
  double d = 9007199254740993.0L;
  printf("%.0f\n", d);
  float f = 16777217.0L;
  printf("%.0f\n", f);
  l = 9007199254740993L;
  big = l;
  printf("%.0Lf\n", big);
  v = 18446744073709551615UL;
  big = v;
  printf("%.0Lf\n", big);
  u = 4294967295u;
  big = u;
  printf("%.0Lf\n", big);
  i = -5;
  big = i;
  printf("%.0Lf\n", big);
  big = -z;
  printf("%Lg\n", big);
  big = -one;
  printf("%Lg %Lg\n", big, -big);
  printf("%d %d %d\n", one<z, one> z, !(one == z));
  big = one + one * one - one / one;
  printf("%Lg\n", big);
  long double a[3] = {1, 2, 3};
  printf("%Lg\n", a[0] + a[1] * a[2] - (a[0] / a[1] + (a[2] - a[1]) * (a[0] + a[2])));
  printf("%Lg %d %Lg %d\n", one, 1, one + 1, 2);
  a[1]++;
  --a[2];
  printf("%Lg %Lg %Lg\n", a[0]++, a[1], a[2]);
  big = one ? a[1] : 5;
  printf("%Lg\n", big);
  return 0;
}
