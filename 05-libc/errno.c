#include "libc.h"

int errno;

long __result(long r)
{
  if (r < 0 && r > -4096) {
    errno = -r;
    return -1;
  }
  return r;
}
