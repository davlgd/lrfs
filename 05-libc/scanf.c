/* The scanf family. */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "stdio-internal.h"

#define LONGEST 1024                    /* the longest number */

struct in {
  FILE *stream;
  long count;                           /* bytes read */
  long left;                            /* what the width still allows */
};

static int get(struct in *in)
{
  int c;
  if (in->left <= 0) return EOF;
  c = getc(in->stream);
  if (c != EOF) {
    in->count++;
    in->left--;
  }
  return c;
}

static void unget(struct in *in, int c)
{
  if (c == EOF) return;
  ungetc(c, in->stream);
  in->count--;
  in->left++;
}

/* Adds the next character to the text if it is one of these ones. */
static int take(struct in *in, char *text, int *n, const char *wanted)
{
  int c = get(in);
  if (c == EOF) return 0;
  if (!c || !strchr(wanted, c) || *n >= LONGEST - 1) {
    unget(in, c);
    return 0;
  }
  text[(*n)++] = c;
  text[*n] = 0;
  return 1;
}

static int read_integer(struct in *in, char *text, int *base)
{
  int n = 0, digits = 0;
  const char *set;

  take(in, text, &n, "+-");
  if ((*base == 0 || *base == 16) && take(in, text, &n, "0")) {
    digits = 1;
    if (take(in, text, &n, "xX")) {
      *base = 16;
      digits = 0;
    } else if (*base == 0) {
      *base = 8;
    }
  }
  if (*base == 0) *base = 10;
  set = *base == 16 ? "0123456789abcdefABCDEF" : *base == 8 ? "01234567" : "0123456789";
  while (take(in, text, &n, set)) digits = 1;
  return digits;
}

static int read_float(struct in *in, char *text)
{
  int n = 0, digits = 0, i;
  const char *set = "0123456789", *letter = "eE";

  take(in, text, &n, "+-");
  if (take(in, text, &n, "iI")) {
    static const char *const word[] = { "nN", "fF", "iI", "nN", "iI", "tT", "yY" };
    for (i = 0; i < 7 && take(in, text, &n, word[i]); i++) ;
    return i == 2 || i == 7;
  }
  if (take(in, text, &n, "nN")) return take(in, text, &n, "aA") && take(in, text, &n, "nN");
  if (take(in, text, &n, "0")) {
    digits = 1;
    if (take(in, text, &n, "xX")) {
      digits = 0;
      set = "0123456789abcdefABCDEF";
      letter = "pP";
    }
  }
  while (take(in, text, &n, set)) digits = 1;
  if (take(in, text, &n, ".")) while (take(in, text, &n, set)) digits = 1;
  if (digits && take(in, text, &n, letter)) {
    take(in, text, &n, "+-");
    digits = 0;
    while (take(in, text, &n, "0123456789")) digits = 1;
  }
  return digits;
}

int vfscanf(FILE *f, const char *format, va_list args)
{
  struct in in;
  char text[LONGEST], set[256];
  int done = 0, c;

  in.stream = f;
  in.count = 0;
  for (; *format; format++) {
    int skip = 0, size = 4, base = 10, kind;
    long width = 0;
    void *to = 0;

    in.left = 0x7fffffff;
    if (isspace((unsigned char)*format)) {
      do c = get(&in); while (isspace(c));
      unget(&in, c);
      continue;
    }
    if (*format != '%' || format[1] == '%') {
      if (*format == '%') {
        format++;
        do c = get(&in); while (isspace(c));
      } else {
        c = get(&in);
      }
      if (c == EOF) return done ? done : EOF;
      if (c != (unsigned char)*format) {
        unget(&in, c);
        return done;
      }
      continue;
    }
    format++;
    if (*format == '*') {
      skip = 1;
      format++;
    }
    while (isdigit((unsigned char)*format)) width = width * 10 + (*format++ - '0');
    for (;; format++) {
      if (*format == 'h') size = size == 2 ? 1 : 2;
      else if (*format && strchr("lqjzt", *format)) size = 8;
      else if (*format == 'L') size = 16;
      else break;
    }
    kind = (unsigned char)*format;
    if (!kind) return done;
    if (!skip) to = va_arg(args, void *);
    if (kind == 'n') {
      if (skip) continue;
      if (size == 8 || size == 16) *(long *)to = in.count;
      else if (size == 4) *(int *)to = in.count;
      else if (size == 2) *(short *)to = in.count;
      else *(signed char *)to = in.count;
      continue;
    }
    if (kind != 'c' && kind != '[') {
      do c = get(&in); while (isspace(c));
      unget(&in, c);
    }
    c = get(&in);                       /* is there anything left? */
    if (c == EOF) return done ? done : EOF;
    unget(&in, c);
    if (width) in.left = width;

    if (kind == 'c' || kind == 's' || kind == '[') {
      char *p = to;
      long n = 0;
      memset(set, 1, 256);
      if (kind == 'c' && !width) in.left = 1;
      if (kind == 's') for (c = 0; c < 256; c++) set[c] = !isspace(c);
      if (kind == '[') {
        int inside = 1;
        format++;
        if (*format == '^') {
          inside = 0;
          format++;
        }
        memset(set, !inside, 256);
        do {                            /* a ] in first place is an ordinary one */
          int from = (unsigned char)*format, until = from;
          if (!from) return done;
          if (format[1] == '-' && format[2] && format[2] != ']') {
            until = (unsigned char)format[2];
            format += 2;
          }
          for (; from <= until; from++) set[from] = inside;
          format++;
        } while (*format != ']');
      }
      while ((c = get(&in)) != EOF) {
        if (!set[c]) {
          unget(&in, c);
          break;
        }
        if (!skip) p[n] = c;
        n++;
      }
      if (!n || (kind == 'c' && n < width)) return done;
      if (!skip && kind != 'c') p[n] = 0;
    } else if (strchr("diouxXp", kind)) {
      unsigned long value;
      if (kind == 'i') base = 0;
      if (kind == 'o') base = 8;
      if (kind == 'x' || kind == 'X' || kind == 'p') base = 16;
      if (kind == 'p') size = 8;
      text[0] = 0;
      if (!read_integer(&in, text, &base)) return done;
      if (skip) continue;
      if (kind == 'd' || kind == 'i') value = strtol(text, 0, base);
      else value = strtoul(text, 0, base);
      if (size == 8 || size == 16) *(unsigned long *)to = value;
      else if (size == 4) *(unsigned int *)to = value;
      else if (size == 2) *(unsigned short *)to = value;
      else *(unsigned char *)to = value;
    } else if (strchr("eEfFgGaA", kind)) {
      text[0] = 0;
      if (!read_float(&in, text)) return done;
      if (skip) continue;
      if (size == 16) *(long double *)to = strtold(text, 0);
      else if (size == 8) *(double *)to = strtod(text, 0);
      else *(float *)to = strtof(text, 0);
    } else {
      return done;
    }
    if (!skip) done++;
  }
  return done;
}

int vsscanf(const char *s, const char *format, va_list args)
{
  struct __FILE f;

  memset(&f, 0, sizeof f);
  f.fd = -1;
  f.flags = CAN_READ | READING | IN_MEMORY | READY;
  f.buffer = f.next = (unsigned char *)s;
  f.last = f.next + strlen(s);
  return vfscanf(&f, format, args);
}

int vscanf(const char *format, va_list args)
{
  return vfscanf(stdin, format, args);
}

int scanf(const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vfscanf(stdin, format, args);
  va_end(args);
  return n;
}

int fscanf(FILE *f, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vfscanf(f, format, args);
  va_end(args);
  return n;
}

int sscanf(const char *s, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vsscanf(s, format, args);
  va_end(args);
  return n;
}
