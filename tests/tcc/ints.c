#include "t.h"
static ul v[] = {0,
                 1,
                 2,
                 3,
                 7,
                 8,
                 127,
                 128,
                 255,
                 256,
                 32767,
                 32768,
                 65535,
                 65536,
                 0x7fffffff,
                 0x80000000,
                 0x80000001,
                 0xffffffff,
                 0x100000000,
                 0x7fffffffffffffff,
                 0x8000000000000000,
                 0x8000000000000001,
                 -1,
                 -2,
                 -128,
                 -129,
                 -32768,
                 -32769,
                 -2147483648L,
                 -2147483649L,
                 0x123456789abcdef0};
#define N (sizeof v / sizeof *v)
static ul h;
static void m(ul x) { h = (h ^ x) * 0x100000001b3 + (h >> 29); }
#define OPS(X, Y)                                                                                  \
  m(x + y);                                                                                        \
  m(x - y);                                                                                        \
  m(x *y);                                                                                         \
  m(x &y);                                                                                         \
  m(x | y);                                                                                        \
  m(x ^ y);                                                                                        \
  m(x < y);                                                                                        \
  m(x > y);                                                                                        \
  m(x <= y);                                                                                       \
  m(x >= y);                                                                                       \
  m(x == y);                                                                                       \
  m(x != y);                                                                                       \
  m(x &&y);                                                                                        \
  m(x || y);                                                                                       \
  m(-x);                                                                                           \
  m(~x);                                                                                           \
  m(!x);                                                                                           \
  m((Y)x);                                                                                         \
  m((X)y);                                                                                         \
  m(x << (y & 7));                                                                                 \
  m(x >> (y & 7));                                                                                 \
  if (y && !((long)y == -1)) {                                                                     \
    m(x / y);                                                                                      \
    m(x % y);                                                                                      \
  }                                                                                                \
  {                                                                                                \
    X t = x;                                                                                       \
    t += y;                                                                                        \
    m(t);                                                                                          \
    t -= 3;                                                                                        \
    m(t);                                                                                          \
    t *= y;                                                                                        \
    m(t);                                                                                          \
    t ^= y;                                                                                        \
    m(t);                                                                                          \
    t |= 5;                                                                                        \
    m(t);                                                                                          \
    t &= y;                                                                                        \
    m(t);                                                                                          \
    t <<= 3;                                                                                       \
    m(t);                                                                                          \
    t >>= 2;                                                                                       \
    m(t);                                                                                          \
    m(t++);                                                                                        \
    m(++t);                                                                                        \
    m(t--);                                                                                        \
    m(--t);                                                                                        \
    if (y && (long)y != -1) {                                                                      \
      t = x;                                                                                       \
      t /= y;                                                                                      \
      m(t);                                                                                        \
      t = x;                                                                                       \
      t %= y;                                                                                      \
      m(t);                                                                                        \
    }                                                                                              \
    m(t = y);                                                                                      \
    m((Y)(X)y);                                                                                    \
    m((long)(X)y);                                                                                 \
    m((ul)(X)y);                                                                                   \
    m((int)x);                                                                                     \
    m((unsigned)x);                                                                                \
    m((short)x);                                                                                   \
    m((us)x);                                                                                      \
    m((signed char)x);                                                                             \
    m((uc)x);                                                                                      \
    m((_Bool)x);                                                                                   \
    double d = x;                                                                                  \
    m((long)(d / 3));                                                                              \
    d = (Y)x;                                                                                      \
    m((long)(d / 5));                                                                              \
    m(x + 1 > y);                                                                                  \
    m(x - 1 < (Y)(y + 1));                                                                         \
    m(x * 8);                                                                                      \
    m(x / 8);                                                                                      \
    m(x % 8);                                                                                      \
    m((ul)x / 16);                                                                                 \
    m(x == 0x80);                                                                                  \
    m(x < 100);                                                                                    \
    m(x >= -1);                                                                                    \
    m(x > 0xffu);                                                                                  \
    m(x <= 0x100000000);                                                                           \
    m(1 << (x & 15));                                                                              \
    m(5 - x);                                                                                      \
    m(100 / (x | 1));                                                                              \
    m(x ? y : 1);                                                                                  \
    m(y ? x : (X) - 1);                                                                            \
  }
#define T(X, Y, name)                                                                              \
  static void name(void) {                                                                         \
    int i, j;                                                                                      \
    h = 1;                                                                                         \
    for (i = 0; i < N; i++)                                                                        \
      for (j = 0; j < N; j++) {                                                                    \
        X x = v[i];                                                                                \
        Y y = v[j];                                                                                \
        OPS(X, Y)                                                                                  \
      }                                                                                            \
    printf("%s %s %lx\n", #X, #Y, h);                                                              \
  }
#define L(X, n)                                                                                    \
  T(X, signed char, n##0)                                                                          \
  T(X, uc, n##1) T(X, short, n##2) T(X, us, n##3) T(X, int, n##4) T(X, unsigned, n##5)             \
      T(X, long, n##6) T(X, ul, n##7)
L(signed char, a)
L(uc, b) L(short, c) L(us, d) L(int, e) L(unsigned, f) L(long, g) L(ul, k)
#define C(n)                                                                                       \
  n##0();                                                                                          \
  n##1();                                                                                          \
  n##2();                                                                                          \
  n##3();                                                                                          \
  n##4();                                                                                          \
  n##5();                                                                                          \
  n##6();                                                                                          \
  n##7();
    int main(void) {
  C(a) C(b) C(c) C(d) C(e) C(f) C(g) C(k) return 0;
}
