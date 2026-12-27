/* The times of files, all through utimensat. */

#include <fcntl.h>
#include <sys/time.h>
#include <utime.h>
#include "libc.h"

int utimensat(int dir, const char *name, const struct timespec *times, int flags)
{
  return CALL4(utimensat, dir, name, times, flags);
}

int futimens(int fd, const struct timespec *times)
{
  return CALL4(utimensat, fd, 0, times, 0);
}

int utime(const char *name, const struct utimbuf *times)
{
  struct timespec t[2];
  if (!times) return utimensat(AT_FDCWD, name, 0, 0);
  t[0].tv_sec = times->actime;
  t[1].tv_sec = times->modtime;
  t[0].tv_nsec = t[1].tv_nsec = 0;
  return utimensat(AT_FDCWD, name, t, 0);
}

static int set(int fd, const char *name, const struct timeval *times, int flags)
{
  struct timespec t[2];
  int i;
  if (!times) return CALL4(utimensat, fd, name, 0, flags);
  for (i = 0; i < 2; i++) {
    if (times[i].tv_usec < 0 || times[i].tv_usec > 999999) {
      errno = EINVAL;
      return -1;
    }
    t[i].tv_sec = times[i].tv_sec;
    t[i].tv_nsec = times[i].tv_usec * 1000;
  }
  return CALL4(utimensat, fd, name, t, flags);
}

int utimes(const char *name, const struct timeval *times) { return set(AT_FDCWD, name, times, 0); }
int lutimes(const char *name, const struct timeval *times) { return set(AT_FDCWD, name, times, AT_SYMLINK_NOFOLLOW); }
int futimes(int fd, const struct timeval *times) { return set(fd, 0, times, 0); }
