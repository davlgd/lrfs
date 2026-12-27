/* Floating-point numbers seen as whole numbers: a value is m * 2^e.

   A long double has 80 bits: 64 for m, then 15 for the exponent and the sign. A compiler
   may also make it the same as a double: 52 bits of m without its first 1, then 11 and 1. */

#include "libc.h"

union number {
  long double value;
  double as_double;
  unsigned long bits[2];
};

/* Gives e, and m with its highest bit set, except for the smallest numbers. */
int __split(long double x, unsigned long *m)
{
  union number u;
  int e;

  u.bits[1] = 0;
  u.value = x;
  if (sizeof(long double) == 8) {
    e = u.bits[0] >> 52 & 0x7ff;
    *m = u.bits[0] << 11 | (e ? 1UL << 63 : 0);
    if (!e) e = 1;
    return e - 1023 - 63;
  }
  e = u.bits[1] & 0x7fff;
  *m = u.bits[0];
  if (!e) e = 1;
  return e - 16383 - 63;
}

/* The reverse, with nothing to round. */
static long double join(int negative, unsigned long m, int e)
{
  union number u;

  while (m && !(m >> 63)) {
    m <<= 1;
    e--;
  }
  if (sizeof(long double) == 8) {
    e += 63 + 1023;
    if (e < 1) {
      m >>= 1 - e;
      e = 0;
    }
    u.bits[0] = (m << 1 >> 12) | (unsigned long)(m ? e : 0) << 52 | (unsigned long)negative << 63;
    if (e == 0) u.bits[0] = m >> 11 | (unsigned long)negative << 63;
    return u.as_double;
  }
  e += 63 + 16383;
  if (e < 1) {
    m >>= 1 - e;
    e = 0;
  }
  u.bits[0] = m;
  u.bits[1] = (m ? e : 0) | negative << 15;
  return u.value;
}

/* The number nearest to m * 2^e with this many bits: 24 for a float, 53 for a double, 64
   for a long double. The rest tells what follows m, in halves of its last unit: 0 nothing,
   1 less than a half, 2 exactly a half, 3 more. If it is not 0, m has its highest bit. */
long double __make(int negative, unsigned long m, int e, int rest, int bits)
{
  int lowest = bits == 24 ? -149 : bits == 53 ? -1074 : -16445;
  int highest = bits == 24 ? 127 : bits == 53 ? 1023 : 16383;
  int drop = 64 - bits;
  int up, exact;

  if (!m) return join(negative, 0, 0);
  while (!(m >> 63)) {
    m <<= 1;
    e--;
  }
  if (e + drop < lowest) drop = lowest - e;
  if (drop <= 0) {
    exact = !rest;
    up = rest == 3 || (rest == 2 && (m & 1));
  } else {
    unsigned long tail = drop < 64 ? m << (64 - drop) : drop == 64 ? m : 1;
    unsigned long half = 1UL << 63;
    exact = !tail && !rest;
    m = drop < 64 ? m >> drop : 0;
    up = tail > half || (tail == half && (rest || (m & 1)));
    e += drop;
  }
  if (up && ++m == 0) {
    m = 1UL << 63;
    e++;
  }
  if (!m) {
    errno = ERANGE;
    return join(negative, 0, 0);
  }
  /* the place of the highest bit */
  {
    unsigned long n = m;
    int top = e;
    while (n >>= 1) top++;
    if (top > highest) {
      errno = ERANGE;
      if (sizeof(long double) == 8) return join(negative, 1UL << 63, 1024 - 63);
      return join(negative, 1UL << 63, 16384 - 63);
    }
    if (top < lowest + bits - 1 && !exact) errno = ERANGE;
  }
  return join(negative, m, e);
}
