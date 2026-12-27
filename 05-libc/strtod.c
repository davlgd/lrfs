/* Text to floating-point numbers, always the nearest one.

   A decimal number is D * 10^E, with D a large whole number. This is computed exactly, as
   a division of two large whole numbers: D * 5^E / 1 or D / 5^-E, and a power of 2. */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "libc.h"

/* The longest useful number, half-way between two very small long doubles, has 11515
   digits. After this, only whether something else than 0 follows matters. */
#define DIGITS 11600
#define WORDS 1250

struct big {
  int size;                             /* words in use; the highest one is not 0 */
  unsigned int word[WORDS];             /* the lowest first */
};

static void multiply_add(struct big *b, unsigned int by, unsigned int carry)
{
  unsigned long t = carry;
  int i;
  for (i = 0; i < b->size; i++) {
    t += (unsigned long)b->word[i] * by;
    b->word[i] = t;
    t >>= 32;
  }
  if (t) b->word[b->size++] = t;
}

static void multiply_by_power_of_5(struct big *b, int power)
{
  for (; power >= 13; power -= 13) multiply_add(b, 1220703125, 0);
  for (; power > 0; power--) multiply_add(b, 5, 0);
}

static int bits(const struct big *b)
{
  int n = b->size * 32 - 32;
  unsigned int top = b->word[b->size - 1];
  for (; top; top >>= 1) n++;
  return n;
}

static void shift_left(struct big *b, int n)
{
  int words = n / 32, i;
  unsigned long t = 0;
  n %= 32;
  if (n) {
    for (i = 0; i < b->size; i++) {
      t |= (unsigned long)b->word[i] << n;
      b->word[i] = t;
      t >>= 32;
    }
    if (t) b->word[b->size++] = t;
  }
  if (words) {
    memmove(b->word + words, b->word, b->size * sizeof *b->word);
    memset(b->word, 0, words * sizeof *b->word);
    b->size += words;
  }
}

static int compare(const struct big *a, const struct big *b)
{
  int i;
  if (a->size != b->size) return a->size - b->size;
  for (i = a->size - 1; i >= 0; i--)
    if (a->word[i] != b->word[i]) return a->word[i] > b->word[i] ? 1 : -1;
  return 0;
}

static void subtract(struct big *a, const struct big *b)
{
  long t = 0;
  int i;
  for (i = 0; i < a->size; i++) {
    t += (long)a->word[i] - (i < b->size ? b->word[i] : 0);
    a->word[i] = t;
    t >>= 32;
  }
  while (a->size && !a->word[a->size - 1]) a->size--;
}

/* n * 10^power / 1, which is not 0. */
static long double decimal(int negative, struct big *n, int power, int precision)
{
  struct big d;
  unsigned long m = 0;
  int e = power, shift, order;

  d.size = 1;
  d.word[0] = 1;
  if (power > 0) multiply_by_power_of_5(n, power);
  else multiply_by_power_of_5(&d, -power);
  /* Give both the same number of bits, then get the bits of the result one by one. */
  shift = bits(n) - bits(&d);
  if (shift > 0) shift_left(&d, shift);
  else shift_left(n, -shift);
  e += shift + 1;
  while (!(m >> 63)) {
    m <<= 1;
    e--;
    if (compare(n, &d) >= 0) {
      subtract(n, &d);
      m |= 1;
    }
    shift_left(n, 1);
  }
  order = compare(n, &d);
  return __make(negative, m, e, !n->size ? 0 : order < 0 ? 1 : order == 0 ? 2 : 3, precision);
}

static long double parse_decimal(const char *s, char **end, int negative, int precision)
{
  struct big n;
  const char *p;
  unsigned long small = 0;              /* the value of the first digits */
  unsigned int part = 0, scale = 1;
  int digits = 0, point = 0, power = 0, dropped = 0, any = 0;

  n.size = 0;
  for (;; s++) {
    if (*s == '.' && !point) {
      point = 1;
      continue;
    }
    if (!isdigit((unsigned char)*s)) break;
    any = 1;
    if (point) power--;
    if (digits == 0 && *s == '0') continue;
    if (digits < DIGITS) {
      digits++;
      if (digits <= 18) small = small * 10 + (*s - '0');
      part = part * 10 + (*s - '0');
      scale *= 10;
      if (scale == 1000000000) {
        multiply_add(&n, scale, part);
        part = 0;
        scale = 1;
      }
    } else {
      power++;
      if (*s != '0') dropped = 1;
    }
  }
  if (!any) {
    if (end) *end = 0;
    return 0;
  }
  if (end) *end = (char *)s;
  if ((*s | 32) == 'e') {
    int sign = 0, exponent = 0;
    p = s + 1;
    if (*p == '-' || *p == '+') sign = *p++ == '-';
    if (isdigit((unsigned char)*p)) {
      for (; isdigit((unsigned char)*p); p++)
        if (exponent < 100000000) exponent = exponent * 10 + (*p - '0');
      power += sign ? -exponent : exponent;
      if (end) *end = (char *)p;
    }
  }
  if (!digits) return __make(negative, 0, 0, 0, precision);

  /* When everything fits, one operation of the processor gives the nearest number. */
  if (precision == 53 && digits <= 15 && power >= -22 && power <= 22) {
    double value = (long)small, ten = 1;
    int i;
    for (i = power < 0 ? -power : power; i; i--) ten *= 10;
    value = power < 0 ? value / ten : value * ten;
    return negative ? -value : value;
  }
  if (precision == 64 && sizeof(long double) > 8 && digits <= 18 && power >= -27 && power <= 27) {
    long double value = (long)small, ten = 1;
    int i;
    for (i = power < 0 ? -power : power; i; i--) ten *= 10;
    value = power < 0 ? value / ten : value * ten;
    return negative ? -value : value;
  }

  if (digits + power > 5000) return __make(negative, 1, 20000, 0, precision);
  if (digits + power < -5000) return __make(negative, 1, -20000, 0, precision);
  if (scale > 1) multiply_add(&n, scale, part);
  if (dropped) {
    multiply_add(&n, 10, 1);
    power--;
  }
  return decimal(negative, &n, power, precision);
}

/* After 0x. */
static long double parse_hexadecimal(const char *s, char **end, int negative, int precision)
{
  unsigned long m = 0;
  int e = 0, half = -1, more = 0, point = 0;

  for (;; s++) {
    int digit = (unsigned char)*s, i;
    if (digit == '.' && !point) {
      point = 1;
      continue;
    }
    if (!isxdigit(digit)) break;
    digit = isdigit(digit) ? digit - '0' : (digit | 32) - 'a' + 10;
    if (point) e -= 4;
    for (i = 3; i >= 0; i--) {
      int bit = digit >> i & 1;
      if (!(m >> 63)) {
        m = m << 1 | bit;
      } else {                          /* m is full */
        e++;
        if (half < 0) half = bit;
        else more |= bit;
      }
    }
  }
  if (end) *end = (char *)s;
  if ((*s | 32) == 'p') {
    const char *p = s + 1;
    int sign = 0, exponent = 0;
    if (*p == '-' || *p == '+') sign = *p++ == '-';
    if (isdigit((unsigned char)*p)) {
      for (; isdigit((unsigned char)*p); p++)
        if (exponent < 100000000) exponent = exponent * 10 + (*p - '0');
      e += sign ? -exponent : exponent;
      if (end) *end = (char *)p;
    }
  }
  return __make(negative, m, e, (half > 0) * 2 + more, precision);
}

/* Infinity or "not a number", from the first 16 bits of a double. */
static double special(int negative, unsigned long start)
{
  union { unsigned long bits; double value; } u;
  u.bits = (start | negative << 15) << 48;
  return u.value;
}

static long double parse(const char *s, char **end, int precision)
{
  const char *start = s;
  int negative = 0;
  long double value;

  while (isspace((unsigned char)*s)) s++;
  if (*s == '-' || *s == '+') negative = *s++ == '-';
  if (strncasecmp(s, "inf", 3) == 0) {
    s += strncasecmp(s, "infinity", 8) == 0 ? 8 : 3;
    if (end) *end = (char *)s;
    return special(negative, 0x7ff0);
  }
  if (strncasecmp(s, "nan", 3) == 0) {
    s += 3;
    if (*s == '(') {
      const char *p = s + 1;
      while (isalnum((unsigned char)*p) || *p == '_') p++;
      if (*p == ')') s = p + 1;
    }
    if (end) *end = (char *)s;
    return special(negative, 0x7ff8);
  }
  if (*s == '0' && (s[1] | 32) == 'x'
      && (isxdigit((unsigned char)s[2]) || (s[2] == '.' && isxdigit((unsigned char)s[3]))))
    return parse_hexadecimal(s + 2, end, negative, precision);
  value = parse_decimal(s, end, negative, precision);
  if (end && !*end) *end = (char *)start;
  return value;
}

double strtod(const char *s, char **end)
{
  return parse(s, end, 53);
}

float strtof(const char *s, char **end)
{
  return parse(s, end, 24);
}

long double strtold(const char *s, char **end)
{
  return parse(s, end, 64);
}

double atof(const char *s)
{
  return parse(s, 0, 53);
}
