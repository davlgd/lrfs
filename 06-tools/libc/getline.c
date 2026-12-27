#include <stdlib.h>
#include <string.h>
#include "stdio-internal.h"

ssize_t getdelim(char **line, size_t *size, int delimiter, FILE *f)
{
  size_t length = 0;

  if (f->flags & FAILED) return -1;     /* glibc stops at an older error here, not in fgets */
  if (!*line) *size = 0;
  for (;;) {
    size_t n = f->last - f->next;
    unsigned char *from, one;
    char *end = 0;

    if (n) {                            /* take what the buffer has */
      from = f->next;
      end = memchr(from, delimiter, n);
      if (end) n = end - (char *)from + 1;
      f->next += n;
    } else {
      int c = __fill(f);
      if (c == EOF) break;
      one = c;
      from = &one;
      n = 1;
      if (one == (unsigned char)delimiter) end = (char *)from;
    }
    if (length + n + 1 > *size) {
      size_t more = *size * 2 > length + n + 1 ? *size * 2 : length + n + 120;
      char *p = realloc(*line, more);
      if (!p) return -1;
      *line = p;
      *size = more;
    }
    memcpy(*line + length, from, n);
    length += n;
    if (end) break;
  }
  if (!length) return -1;
  (*line)[length] = 0;
  return length;
}

ssize_t getline(char **line, size_t *size, FILE *f)
{
  return getdelim(line, size, '\n', f);
}
