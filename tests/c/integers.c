/* Integer types: conversions, promotions, all operators on all types. */
int printf(const char *, ...);

long values[] = { 0, 1, -1, 2, -2, 127, 128, -128, -129, 255, 256, 32767, 32768, -32768, 65535,
  65536, 2147483647, 2147483648, -2147483648, -2147483649, 4294967295, 4294967296,
  9223372036854775807, -9223372036854775807 - 1, 0x123456789ABCDEF };
#define COUNT (sizeof values / sizeof *values)

static unsigned long sum = 0;
#define MIX(x) (sum = sum * 1000003 ^ (unsigned long)(x))

#define PAIR(S, T) { \
  S a; T b; int i, j; sum = 7; \
  for (i = 0; i < COUNT; i++) for (j = 0; j < COUNT; j++) { \
    a = values[i]; b = values[j]; \
    MIX(a + b); MIX(a - b); MIX(a * b); MIX(a & b); MIX(a | b); MIX(a ^ b); \
    MIX(a < b); MIX(a <= b); MIX(a > b); MIX(a >= b); MIX(a == b); MIX(a != b); \
    if (b != 0 && b != (T)-1) { MIX(a / b); MIX(a % b); } \
    MIX(a << (b & 7)); MIX(a >> (b & 7)); MIX(a && b); MIX(a || b); MIX(b ? a : b); \
    a += b; MIX(a); a -= 3; MIX(a); a *= b; MIX(a); a &= b; MIX(a); a |= 5; MIX(a); a ^= b; MIX(a); \
    a <<= 3; MIX(a); a >>= 2; MIX(a); if (b != 0 && b != (T)-1) { a /= b; MIX(a); a = values[i]; a %= b; MIX(a); } \
    MIX(a++); MIX(a--); MIX(++a); MIX(--a); MIX(-a); MIX(~a); MIX(!a); MIX(a = b); \
    MIX(sizeof(a + b)); MIX((S)b); \
  } \
  printf(#S " " #T " %lx\n", sum); }

typedef signed char schar; typedef unsigned char uchar; typedef unsigned short ushort;
typedef unsigned uint; typedef unsigned long ulong; typedef long long llong; typedef unsigned long long ullong;
#define ALL(S) \
  PAIR(S, char) PAIR(S, schar) PAIR(S, uchar) PAIR(S, short) PAIR(S, ushort) PAIR(S, int) \
  PAIR(S, uint) PAIR(S, long) PAIR(S, ulong) PAIR(S, llong) PAIR(S, ullong)

unsigned char wrap(int n) { return n; }
int truth(double d) { return d ? 1 : 0; }

int main(void)
{
  unsigned char uc = 255; signed char sc = -128; unsigned u = 0; short s = -1; unsigned short us = 65535;
  ALL(char) ALL(schar) ALL(uchar) ALL(short) ALL(ushort) ALL(int) ALL(uint) ALL(long) ALL(ulong)
  printf("%d ", uc++); printf("%d ", uc); printf("%d\n", --sc);
  printf("%d %d %d %d\n", -1 < u, -1 < us, s == us, (unsigned short)s == us);
  printf("%d %d %d\n", wrap(511), wrap(-1), truth(1 / 4.0) + truth(0.0));
  printf("%lu %lu %d\n", u - 1, u - 1L, 1 - 2u > 0);
  printf("%ld %ld\n", (long)(int)0x80000000u, (long)0x80000000u);
  printf("%ld %ld %ld\n", 0x7FFFFFFF + 1L, (long)(0xFFFFFFFF + 1), 0xFFFFFFFF + 1L);
  printf("%d %d %d %d\n", (char)200, (short)40000, -7 / 2, -7 % 2);
  printf("%d %u %d\n", -8 >> 1, -8u >> 1, (int)(-8L >> 1));
  printf("%lu %lu %lu %lu\n", sizeof 1, sizeof 2147483648, sizeof 0xFFFFFFFF, sizeof 1ull);
  printf("%lu %lu %lu\n", sizeof 'a', sizeof((char)1), sizeof(uc + uc));
  printf("%d %d %d %d\n", 010, 0x1fU, '\377', '\177');
  return uc;
}
