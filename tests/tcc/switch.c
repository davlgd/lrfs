#include "t.h"
static int a(unsigned x) {
  switch (x) {
  case 0: return 1;
  case 1: return 2;
  case 5 ... 9: return 3;
  case ~0u: return 4;
  case 0x80000000: return 5;
  case 0x7fffffff: return 6;
  case 0xfffffff0 ... 0xfffffffa: return 7;
  case ~1: return 8;
  }
  return 0;
}
static int b(long x) {
  switch (x) {
  case 0: return 1;
  case -1: return 2;
  case 0x100000000: return 3;
  case 0x7fffffffffffffff: return 4;
  case 0x8000000000000000: return 5;
  case -100 ... - 50: return 6;
  case 0x200000000 ... 0x200000005: return 7;
  case 1: return 8;
  default: return 9;
  }
}
static int c(ul x) {
  switch (x) {
  case 0: return 1;
  case -1: return 2;
  case 0x100000000: return 3;
  case 0x7fffffffffffffff: return 4;
  case 0x8000000000000000: return 5;
  case 0x7ffffffffffffff0 ... 0x7ffffffffffffff5: return 6;
  case 0xfffffffffffffff0 ... 0xfffffffffffffff8: return 7;
  case 0xffffffff: return 8;
  case 7 ... 9: return 10;
  default: return 9;
  }
}
static int c2(ul x) {
  switch (x) {
  case 0x7ffffffffffffff0 ... 0x8000000000000010: return 6;
  case 5: return 5;
  }
  return 0;
}
static int d(uc x) {
  switch (x) {
  case 0 ... 9: return 1;
  case 200: return 2;
  case 'a' ... 'z': return 3;
  case 255: return 4;
  case 128: return 5;
  case -1: return 6;
  }
  return 0;
}
static int e(signed char x) {
  switch (x) {
  case 0 ... 9: return 1;
  case -56: return 2;
  case 'a' ... 'z': return 3;
  case -1: return 4;
  case -128: return 5;
  case 30: return 6;
  }
  return 0;
}
static int f(int x) {
  int r = 0;
  switch (x) {
  default: r += 1;
  case 1: r += 2; break;
  case 2: {
    r += 4;
    if (0) {
    case 3: r += 8;
    }
  }
  case 4: r += 16;
  }
  switch (x)
  case 3:
    r += 100;
  switch (x) { r = 7; }
  return r;
}
static int g(us x) {
  switch (x) {
  case 65535: return 1;
  case 0: return 2;
  case 1: return 3;
  case 2: return 4;
  case 32768: return 5;
  case 3: return 6;
  }
  return 0;
}
enum en { E0, E1, E9 = 0xffffffff };
static int h(enum en x) {
  switch (x) {
  case E0: return 1;
  case E1: return 2;
  case E9: return 3;
  case 4: return 4;
  case 5: return 5;
  case 6: return 6;
  }
  return 0;
}
struct bf {
  unsigned a : 3;
  unsigned b : 32;
  long c : 40;
};
static int k(struct bf *p) {
  int r = 0;
  switch (p->a) {
  case 0: r = 1; break;
  case 7: r = 2; break;
  case 3: r = 3; break;
  case 4: r = 4; break;
  case 5: r = 5; break;
  }
  switch (p->b) {
  case 0xffffffff: r += 10; break;
  case 0: r += 20; break;
  case 1:
  case 2:
  case 3: r += 30;
  }
  switch (p->c) {
  case -1: return r + 100;
  case 0:
  case 1:
  case 2:
  case 3: return r + 200;
  }
  return r;
}
int main(void) {
  static ul t[] = {0,
                   1,
                   2,
                   3,
                   4,
                   5,
                   6,
                   7,
                   9,
                   10,
                   30,
                   'a',
                   'm',
                   'z',
                   'z' + 1,
                   127,
                   128,
                   200,
                   255,
                   256,
                   32768,
                   65535,
                   65536,
                   0x7fffffff,
                   0x80000000,
                   0xfffffff0,
                   0xfffffff5,
                   0xfffffffa,
                   0xfffffffe,
                   0xffffffff,
                   0x100000000,
                   0x200000000,
                   0x200000003,
                   0x200000006,
                   0x7ffffffffffffff0,
                   0x7ffffffffffffff3,
                   0x7fffffffffffffff,
                   0x8000000000000000,
                   0x8000000000000010,
                   0x8000000000000011,
                   0xffffffff80000000,
                   0xfffffffffffffff0,
                   0xfffffffffffffff8,
                   0xfffffffffffffffe,
                   -1,
                   -50,
                   -100,
                   -101,
                   -56};
  int i;
  for (i = 0; i < sizeof t / 8; i++) {
    ul x = t[i];
    struct bf q = {x, x, x};
    printf("%lx: %d %d %d %d %d %d %d %d %d %d\n", x, a(x), b(x), c(x), c2(x), d(x), e(x), f(x),
           g(x), h(x), k(&q));
  }
  return 0;
}
