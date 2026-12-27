#include "t.h"
struct x {
  unsigned int u3 : 3;
  signed long s31 : 31;
  signed long s32 : 32;
  ul u31 : 31;
  ul u32 : 32;
  unsigned long long ull3 : 3, ull35 : 35;
  unsigned u15 : 15;
} x;
#pragma pack(push, 1)
struct y {
  char c;
  unsigned u32 : 32;
  ul u40 : 40, u63 : 63;
  long s40 : 40;
  _Bool b : 1;
} y;
#pragma pack(pop)
struct z {
  ul u33 : 33, u63 : 63, u64 : 64;
  long s63 : 63;
  int s32 : 32;
  unsigned u32 : 32;
} z;
int main(void) {
  P(x.u3 - 2 < 0);
  P(x.s31 - 2 < 0);
  P(x.s32 - 2 < 0);
  P(x.u15 - 2 < 0);
  P(x.u31 - 2 < 0);
  P(x.u32 - 2 < 0);
  P(x.ull3 - 2 < 0);
  x.u32 = -1;
  y.u32 = -1;
  y.u40 = -1;
  y.u63 = -1;
  z.u33 = -1;
  z.u63 = -1;
  z.u64 = -1;
  y.s40 = -5;
  z.s63 = -5;
  z.u32 = -1;
  x.ull35 = -1;
  P(x.u32 > 5);
  P(x.u32 / 2);
  P(x.u32 >> 1);
  P(x.u32 < 1);
  P(y.u32 > 5);
  P(y.u32 / 3);
  P(y.u32 >> 1);
  P(y.u32 % 7);
  P(x.u32 + 0L);
  P(y.u32 + 0L);
  P(-1 < y.u32);
  {
    double d = x.u32;
    printf("%g\n", d);
    d = y.u32;
    printf("%g\n", d);
    d = z.u63;
    printf("%g\n", d);
    d = y.u40;
    printf("%g\n", d);
  }
  P(y.u40 / 2);
  P(y.u40 >> 1);
  P(z.u63 >> 1);
  P(z.u63 / 2);
  P(z.u63 % 10);
  P(z.u64 > 1);
  P(y.s40 >> 1);
  P(y.s40 / 2);
  P(z.s63 % 3);
  P(y.s40 < 0);
  P(z.u32 > 1);
  P(z.s32 - 1);
  P((x.u32 = 7) + 1);
  P(x.u32++);
  P(++x.u32);
  P(x.ull3--);
  P(x.ull3);
  P(x.s31 -= 5);
  P(x.s31);
  P((x.ull3 = 13));
  P(y.b = 5);
  P(y.b);
  P(x.u3 += 9);
  P((x.u15 = 70000) == 70000);
  P(~x.ull3);
  P(~x.u3);
  P(sizeof(x.u3 + 0));
  P(sizeof(x.ull3 + 0));
  {
    int n = x.u32 ? x.u3 : x.s31;
    P(n);
  }
  return 0;
}
