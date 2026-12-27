#include <stdlib.h>
#include <unistd.h>
#include "libc.h"
#include <stdio.h>

int vdprintf(int fd, const char *format, va_list args)
{
  char *text, *p;
  int n = vasprintf(&text, format, args), left = n;

  for (p = text; left > 0;) {
    long r = write(fd, p, left);
    if (r < 0) {
      n = -1;
      break;
    }
    p += r;
    left -= r;
  }
  if (text) free(text);
  return n;
}

int dprintf(int fd, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vdprintf(fd, format, args);
  va_end(args);
  return n;
}
