/* printf to streams. */

#include <unistd.h>
#include "stdio-internal.h"

int vfprintf(FILE *f, const char *format, va_list args)
{
  struct out o;
  char block[BUFSIZ];
  int n, unbuffered;

  fileno(f);                            /* makes the standard streams ready */
  /* Without a buffer, each part would be a system call: borrow one for this time. */
  unbuffered = (f->flags & (UNBUFFERED | CAN_WRITE)) == (UNBUFFERED | CAN_WRITE);
  if (unbuffered) setvbuf(f, block, _IOFBF, sizeof block);
  o.stream = f;
  o.string = 0;
  o.room = 0;
  o.count = 0;
  o.failed = 0;
  va_copy(o.args, args);
  n = __format(&o, format);
  va_end(o.args);
  if (unbuffered) {
    int failed = f->flags & FAILED;
    f->flags &= ~FAILED;
    if (__write_out(f) < 0 || f->flags & FAILED) n = -1;
    f->flags |= failed;
    setvbuf(f, 0, _IONBF, 0);
  }
  return n;
}

int fprintf(FILE *f, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vfprintf(f, format, args);
  va_end(args);
  return n;
}

int vprintf(const char *format, va_list args)
{
  return vfprintf(stdout, format, args);
}

int printf(const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vfprintf(stdout, format, args);
  va_end(args);
  return n;
}
