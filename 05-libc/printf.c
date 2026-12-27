/* The printf family: all goes through __format. */

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "stdio-internal.h"

struct spec {                           /* what is between % and the conversion */
  int left, plus, space, other, zero;   /* the flags - + space # 0 */
  int width, precision;                 /* precision: -1 if there is none */
  int size;                             /* sizeof the integer, or 16 for a long double */
};

union arg {
  long i;
  long double f;
  void *p;
};

static void add(struct out *o, const char *s, size_t n)
{
  if (n > INT_MAX - o->count) n = INT_MAX - o->count;
  if (o->stream) {
    if (fwrite(s, 1, n, o->stream) < n) o->failed = 1;
  } else {
    size_t room = o->count < o->room ? o->room - o->count : 0;
    memcpy(o->string + o->count, s, n < room ? n : room);
  }
  o->count += n;
}

static void repeat(struct out *o, char c, long n)
{
  char block[64];
  if (n <= 0) return;
  memset(block, c, sizeof block);
  for (; n > 64; n -= 64) add(o, block, 64);
  add(o, block, n);
}

/* The sign or 0x, zeros, digits, and the spaces around them. */
static void add_number(struct out *o, struct spec *f, const char *prefix, long zeros,
                       const char *digits, long n)
{
  long length = strlen(prefix) + zeros + n;
  if (f->zero && !f->left && f->width > length) {
    zeros += f->width - length;
    length = f->width;
  }
  if (!f->left) repeat(o, ' ', f->width - length);
  add(o, prefix, strlen(prefix));
  repeat(o, '0', zeros);
  add(o, digits, n);
  if (f->left) repeat(o, ' ', f->width - length);
}

static void add_text(struct out *o, struct spec *f, const char *s, long n)
{
  if (!f->left) repeat(o, ' ', f->width - n);
  add(o, s, n);
  if (f->left) repeat(o, ' ', f->width - n);
}

static const char *sign(struct spec *f, int negative)
{
  return negative ? "-" : f->plus ? "+" : f->space ? " " : "";
}

static void add_integer(struct out *o, struct spec *f, int kind, long value)
{
  char text[24], *p = text + sizeof text;
  const char *prefix = "", *numerals = kind == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
  unsigned long n = value;
  long zeros;

  if (kind == 'd' || kind == 'i') {
    prefix = sign(f, value < 0);
    if (value < 0) n = -n;
  } else if (f->size < 8) {
    n &= (1UL << f->size * 8) - 1;
  }
  if (f->other && n && kind == 'x') prefix = "0x";
  if (f->other && n && kind == 'X') prefix = "0X";
  if (kind == 'x' || kind == 'X') for (; n; n >>= 4) *--p = numerals[n & 15];
  else if (kind == 'o') for (; n; n >>= 3) *--p = '0' + (n & 7);
  else for (; n; n /= 10) *--p = '0' + n % 10;

  zeros = (f->precision < 0 ? 1 : f->precision) - (text + sizeof text - p);
  if (zeros < 0) zeros = 0;
  if (kind == 'o' && f->other && !zeros) zeros = 1;
  if (f->precision >= 0) f->zero = 0;
  add_number(o, f, prefix, zeros, p, text + sizeof text - p);
}

/* All the decimal digits of x > 0, and the place of the decimal point: 0.ddd * 10^point.
   x is m * 2^e. If e < 0, this is m * 5^-e / 10^-e: a large whole number, and a point to
   place in it. The smallest long double has 11514 digits. */
#define DIGITS_MAX 11520

static int all_digits(long double x, char *text, int *point)
{
  unsigned int part[DIGITS_MAX / 9 + 2];        /* 9 digits each, the lowest first */
  unsigned long m, t;
  int e = __split(x, &m);
  int size = 0, i, k, n = 0;

  *point = 0;
  while (!(m & 1)) {
    m >>= 1;
    e++;
  }
  for (; m; m /= 1000000000) part[size++] = m % 1000000000;
  if (e < 0) *point = e;
  while (e) {
    int step = e < -13 ? -13 : e > 32 ? 32 : e;
    unsigned long by = 1;
    if (step > 0) by <<= step;
    else for (i = 0; i < -step; i++) by *= 5;
    t = 0;
    for (i = 0; i < size; i++) {
      t += part[i] * by;
      part[i] = t % 1000000000;
      t /= 1000000000;
    }
    for (; t; t /= 1000000000) part[size++] = t % 1000000000;
    e -= step;
  }
  for (i = size - 1; i >= 0; i--) {
    char nine[9];
    t = part[i];
    for (k = 8; k >= 0; k--) {
      nine[k] = '0' + t % 10;
      t /= 10;
    }
    for (k = 0; k < 9; k++) if (n || nine[k] != '0') text[n++] = nine[k];
  }
  *point += n;
  return n;
}

/* Keeps this number of digits, rounded to the nearest, or to the even one. */
static int round_digits(char *text, int n, int keep, int *point)
{
  int up, i;

  if (keep >= n) return n;
  if (keep < 0) return 0;
  up = text[keep] > '5';
  if (text[keep] == '5') {
    for (i = keep + 1; i < n && text[i] == '0'; i++) ;
    up = i < n || (keep > 0 && (text[keep - 1] & 1));
  }
  n = keep;
  if (!up) return n;
  while (n && text[n - 1] == '9') n--;
  if (n) {
    text[n - 1]++;
  } else {
    text[n++] = '1';
    ++*point;
  }
  return n;
}

static void add_exponent(char *p, char letter, int exponent)
{
  int unit = 10;
  *p++ = letter;
  *p++ = exponent < 0 ? '-' : '+';
  if (exponent < 0) exponent = -exponent;
  if (letter == 'p' || letter == 'P') unit = 1;
  while (exponent / unit >= 10) unit *= 10;
  for (; unit; unit /= 10) *p++ = '0' + exponent / unit % 10;
  *p = 0;
}

/* Some of the n digits of the text. There are only zeros before and after them. */
static void add_digits(struct out *o, const char *text, int n, long from, long count)
{
  if (from < 0) {
    long zeros = count < -from ? count : -from;
    repeat(o, '0', zeros);
    from += zeros;
    count -= zeros;
  }
  if (from < n) {
    long given = count < n - from ? count : n - from;
    add(o, text + from, given);
    count -= given;
  }
  repeat(o, '0', count);
}

static void add_decimal(struct out *o, struct spec *f, int kind, const char *prefix, long double x)
{
  char text[DIGITS_MAX], tail[8];
  int upper = kind < 'a', style = kind | 32;
  int precision = f->precision < 0 ? 6 : f->precision;
  int point = 1, n = 0;
  long before, length;                  /* digits before the point, and everything */
  long first;                           /* where they start in the text, or before it */

  if (x != 0) n = all_digits(x, text, &point);
  if (style == 'g') {
    if (!precision) precision = 1;
    n = round_digits(text, n, precision, &point);
    if (point - 1 < -4 || point - 1 >= precision) {
      style = 'e';
      precision--;
    } else {
      style = 'f';
      precision -= point;
    }
    if (!f->other) {                    /* no 0 at the end */
      int useful;
      while (n && text[n - 1] == '0') n--;
      useful = style == 'e' ? n - 1 : n - point;
      if (useful < 0) useful = 0;
      if (precision > useful) precision = useful;
    }
  } else if (style == 'e') {
    n = precision < INT_MAX ? round_digits(text, n, precision + 1, &point) : n;
  } else if (precision < INT_MAX - 5000) {
    n = round_digits(text, n, point + precision, &point);
  }
  if (!n && style == 'f') point = 1;    /* 0, or rounded to 0 */

  tail[0] = 0;
  if (style == 'e') add_exponent(tail, upper ? 'E' : 'e', point - 1);
  before = style == 'e' ? 1 : point > 0 ? point : 1;
  length = strlen(prefix) + before + (precision || f->other) + (long)precision + strlen(tail);

  if (!f->left && !f->zero) repeat(o, ' ', f->width - length);
  add(o, prefix, strlen(prefix));
  if (!f->left && f->zero) repeat(o, '0', f->width - length);
  first = style == 'e' || point > 0 ? 0 : point - 1;
  add_digits(o, text, n, first, before);
  if (precision || f->other) add(o, ".", 1);
  add_digits(o, text, n, first + before, precision);
  add(o, tail, strlen(tail));
  if (f->left) repeat(o, ' ', f->width - length);
}

/* %a: 0xh.hhhp+d */
static void add_hexadecimal(struct out *o, struct spec *f, int kind, const char *prefix, long double x)
{
  const char *numerals = kind == 'A' ? "0123456789ABCDEFX" : "0123456789abcdefx";
  char digits[24], start[8], tail[12];
  unsigned long m = 0;
  int e = 0, n = 0, i, precision = f->precision;
  int first = f->size == 16 ? 4 : 1;    /* bits before the point */
  long length;

  if (x != 0) e = __split(x, &m) + 64 - first;
  if (f->size != 16) {
    /* the smallest doubles are shown as 0x0.hhhp-1022 */
    if (e < -1022) {
      m >>= -1022 - e;
      e = -1022;
    }
  } else if (m && !(m >> 63)) {
    while (!(m >> 63)) {
      m <<= 1;
      e--;
    }
  }
  if (precision >= 0 && precision * 4 + first < 64) {
    int drop = 64 - first - precision * 4;
    unsigned long unit = drop < 64 ? 1UL << drop : 0, tail_bits = m & (unit - 1);
    m -= tail_bits;
    if (tail_bits > unit / 2 || (tail_bits == unit / 2 && (m & unit))) {
      m += unit;
      if (!m) {                         /* 0xf.f rounded up */
        m = 1UL << (first == 4 ? 60 : 63);
        e += first == 4 ? 4 : 1;
      }
    }
  }
  digits[n++] = numerals[m >> (64 - first)];
  for (m <<= first; m; m <<= 4) digits[n++] = numerals[m >> 60];
  if (precision < 0) precision = n - 1;

  strcpy(start, prefix);
  i = strlen(start);
  start[i++] = '0';
  start[i++] = numerals[16];
  start[i] = 0;
  add_exponent(tail, kind == 'A' ? 'P' : 'p', e);
  length = strlen(start) + 1 + (precision || f->other) + (long)precision + strlen(tail);
  if (!f->left && !f->zero) repeat(o, ' ', f->width - length);
  add(o, start, strlen(start));
  if (!f->left && f->zero) repeat(o, '0', f->width - length);
  add(o, digits, 1);
  if (precision || f->other) add(o, ".", 1);
  add(o, digits + 1, n - 1);
  repeat(o, '0', precision - (n - 1));
  add(o, tail, strlen(tail));
  if (f->left) repeat(o, ' ', f->width - length);
}

static void add_float(struct out *o, struct spec *f, int kind, long double x)
{
  int negative = __signbitl(x);
  const char *prefix = sign(f, negative);

  if (negative) x = -x;
  if (x != x || x - x != 0) {
    char text[8];
    strcpy(text, prefix);
    strcat(text, x != x ? (kind < 'a' ? "NAN" : "nan") : (kind < 'a' ? "INF" : "inf"));
    add_text(o, f, text, strlen(text));
  } else if ((kind | 32) == 'a') {
    add_hexadecimal(o, f, kind, prefix, x);
  } else {
    add_decimal(o, f, kind, prefix, x);
  }
}

static void add_wide(struct out *o, struct spec *f, const wchar_t *s)
{
  size_t n, i;
  char *copy;

  for (n = 0; (f->precision < 0 || n < (size_t)f->precision) && s[n]; n++) ;
  copy = malloc(n + 1);
  if (!copy) {
    o->failed = 1;
    return;
  }
  for (i = 0; i < n; i++) if (wcrtomb(copy + i, s[i], 0) != 1) o->failed = 1;
  add_text(o, f, copy, n);
  free(copy);
}

/* Reads the next argument, of the type that a conversion needs. */
static void next_arg(struct out *o, union arg *a, int kind, int size)
{
  if (!kind) return;
  if (strchr("eEfFgGaA", kind)) {
    if (size == 16) a->f = va_arg(o->args, long double);
    else a->f = va_arg(o->args, double);
  } else if (strchr("spnS", kind)) {
    a->p = va_arg(o->args, void *);
  } else if (size == 8) {
    a->i = va_arg(o->args, long);
  } else {
    a->i = va_arg(o->args, int);
    if (size == 2) a->i = (short)a->i;
    if (size == 1) a->i = (signed char)a->i;
  }
}

static int number(const char **p)
{
  int n = 0;
  while (isdigit((unsigned char)**p)) {
    n = n > INT_MAX / 10 - 1 ? INT_MAX : n * 10 + (**p - '0');
    ++*p;
  }
  return n;
}

/* The place given by the n$ of a conversion or of a star, if there is one. */
static int place(const char **p)
{
  const char *q = *p;
  int n = number(&q);
  if (n == 0 || *q != '$') return 0;
  *p = q + 1;
  return n;
}

/* Arguments in another order: %2$s %1$s. A first pass finds the types of all of them. */
#define PLACES 32
struct ordered {
  int count;                            /* 0 when places are not used */
  int kind[PLACES], size[PLACES];
  union arg value[PLACES];
};

static void note_place(struct ordered *all, int n, int kind, int size)
{
  if (n < 1 || n > PLACES) return;
  all->kind[n - 1] = kind;
  all->size[n - 1] = size;
  if (all->count < n) all->count = n;
}

/* Reads what is between % and the conversion, included. With a first pass over the
   places, only notes the types. */
static int parse(struct out *o, const char **format, struct spec *f, struct ordered *all,
                 int first_pass, int *at)
{
  const char *p = *format;
  union arg a;
  int kind;

  memset(f, 0, sizeof *f);
  f->precision = -1;
  f->size = 4;
  *at = place(&p);
  for (;; p++) {
    if (*p == '-') f->left = 1;
    else if (*p == '+') f->plus = 1;
    else if (*p == ' ') f->space = 1;
    else if (*p == '#') f->other = 1;
    else if (*p == '0') f->zero = 1;
    else if (*p != '\'') break;
  }
  if (*p == '*') {
    int n;
    p++;
    n = place(&p);
    if (first_pass) {
      note_place(all, n, 'd', 4);
    } else {
      if (n && n <= PLACES) a = all->value[n - 1];
      else next_arg(o, &a, 'd', 4);
      f->width = a.i;
      if (a.i < 0) {
        f->left = 1;
        f->width = a.i == INT_MIN ? INT_MAX : -a.i;
      }
    }
  } else {
    f->width = number(&p);
  }
  if (*p == '.') {
    p++;
    if (*p == '*') {
      int n;
      p++;
      n = place(&p);
      if (first_pass) {
        note_place(all, n, 'd', 4);
      } else {
        if (n && n <= PLACES) a = all->value[n - 1];
        else next_arg(o, &a, 'd', 4);
        f->precision = a.i < 0 ? -1 : a.i;
      }
    } else {
      f->precision = number(&p);
    }
  }
  for (;; p++) {
    if (*p == 'h') f->size = f->size == 2 ? 1 : 2;
    else if (*p == 'l' || *p == 'q') f->size = 8;
    else if (*p == 'j' || *p == 'z' || *p == 't' || *p == 'Z') f->size = 8;
    else if (*p == 'L') f->size = 16;
    else break;
  }
  kind = (unsigned char)*p;
  if (kind) p++;
  if (f->size == 16 && kind && strchr("diouxX", kind)) f->size = 8;
  if (f->size != 16 && kind && strchr("eEfFgGaA", kind)) f->size = 8;
  *format = p;
  return kind;
}

static void find_places(struct out *o, const char *format, struct ordered *all)
{
  struct spec f;
  int i, kind, at;

  memset(all, 0, sizeof *all);
  while ((format = strchr(format, '%'))) {
    format++;
    kind = parse(o, &format, &f, all, 1, &at);
    if (kind != '%' && kind != 'm') note_place(all, at, kind, f.size);
  }
  for (i = 0; i < all->count; i++) next_arg(o, &all->value[i], all->kind[i], all->size[i]);
}

static int uses_places(const char *format)
{
  while ((format = strchr(format, '%'))) {
    format++;
    if (place(&format)) return 1;
    if (*format == '%') format++;
  }
  return 0;
}

int __format(struct out *o, const char *format)
{
  int saved_errno = errno;
  struct ordered *all = 0, places;

  if (strchr(format, '$') && uses_places(format)) {
    all = &places;
    find_places(o, format, all);
  }
  for (;;) {
    const char *start = format;
    struct spec f;
    union arg a;
    int kind, at;
    char c;

    while (*format && *format != '%') format++;
    if (format > start) add(o, start, format - start);
    if (!*format) break;
    start = format++;
    if (*format == '%') {
      format++;
      add(o, "%", 1);
      continue;
    }
    kind = parse(o, &format, &f, all, 0, &at);
    if (!kind) {                        /* the format ends too early */
      errno = EINVAL;
      return -1;
    }
    if (kind == 'm') {
      a.p = strerror(saved_errno);
      kind = 's';
    } else if (kind != '%') {
      if (!strchr("diouxXcCsSpneEfFgGaA", kind)) {
        add(o, start, format - start);  /* not a conversion: shown as it is */
        continue;
      }
      if (at && all && at <= PLACES) a = all->value[at - 1];
      else next_arg(o, &a, kind, kind == 'c' || kind == 'C' ? 4 : f.size);
    }
    switch (kind) {
      case 'd': case 'i': case 'o': case 'u': case 'x': case 'X':
        add_integer(o, &f, kind, a.i);
        break;
      case 'p':
        if (!a.p) {
          add_text(o, &f, "(nil)", 5);
          break;
        }
        f.other = 1;
        f.size = 8;
        add_integer(o, &f, 'x', (long)a.p);
        break;
      case 'c': case 'C':
        c = a.i;
        add_text(o, &f, &c, 1);
        break;
      case 'S':
        f.size = 8;
        /* fall through */
      case 's':
        if (f.size == 8 && a.p) {
          add_wide(o, &f, a.p);
          break;
        }
        if (!a.p) a.p = f.precision < 0 || f.precision >= 6 ? "(null)" : "";
        if (f.precision < 0) {
          add_text(o, &f, a.p, strlen(a.p));
        } else {
          const char *end = memchr(a.p, 0, f.precision);
          add_text(o, &f, a.p, end ? end - (const char *)a.p : f.precision);
        }
        break;
      case 'n':
        if (f.size == 8) *(long *)a.p = o->count;
        else if (f.size == 2) *(short *)a.p = o->count;
        else if (f.size == 1) *(signed char *)a.p = o->count;
        else *(int *)a.p = o->count;
        break;
      case '%':
        add(o, "%", 1);
        break;
      default:
        add_float(o, &f, kind, a.f);
    }
  }
  if (o->count >= INT_MAX) {
    errno = EOVERFLOW;
    return -1;
  }
  return o->failed ? -1 : (int)o->count;
}

/* To strings. The ones to streams are in fprintf.c. */

int vsnprintf(char *to, size_t size, const char *format, va_list args)
{
  struct out o;
  int n;

  o.stream = 0;
  o.string = to;
  o.room = size;
  o.count = 0;
  o.failed = 0;
  va_copy(o.args, args);
  n = __format(&o, format);
  va_end(o.args);
  if (size) to[o.count < size ? o.count : size - 1] = 0;
  return n;
}

int vsprintf(char *to, const char *format, va_list args)
{
  return vsnprintf(to, INT_MAX, format, args);
}

int snprintf(char *to, size_t size, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vsnprintf(to, size, format, args);
  va_end(args);
  return n;
}

int sprintf(char *to, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vsnprintf(to, INT_MAX, format, args);
  va_end(args);
  return n;
}
