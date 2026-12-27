/* Temporary files. */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "libc.h"

/* Replaces the six X before the end, until the name can be used. */
static int choose(char *name, int after, int what)
{
  static const char letters[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  static unsigned long count;
  size_t length = strlen(name);
  char *x = name + length - after - 6;
  int tries, i, r;

  if (after < 0 || length < (size_t)after + 6 || memcmp(x, "XXXXXX", 6) != 0) {
    errno = EINVAL;
    return -1;
  }
  for (tries = 0; tries < 10000; tries++) {
    struct timespec now;
    unsigned long n;
    struct stat st;
    clock_gettime(CLOCK_REALTIME, &now);
    n = now.tv_nsec ^ (unsigned long)now.tv_sec << 20 ^ (unsigned long)getpid() << 32 ^ ++count;
    n = (n ^ n >> 31) * 0x9e3779b97f4a7c15UL;
    for (i = 0; i < 6; i++) {
      n ^= n >> 29;
      x[i] = letters[n % 62];
      n /= 62;
    }
    if (what == 'f') r = open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
    else if (what == 'd') r = mkdir(name, 0700);
    else if (lstat(name, &st) == 0) continue;
    else return errno == ENOENT ? 0 : -1;
    if (r >= 0 || errno != EEXIST) return r;
  }
  errno = EEXIST;
  return -1;
}

int mkstemps(char *name, int after) { return choose(name, after, 'f'); }
int mkstemp(char *name) { return choose(name, 0, 'f'); }
char *mkdtemp(char *name) { return choose(name, 0, 'd') < 0 ? 0 : name; }

char *mktemp(char *name)
{
  if (choose(name, 0, 'n') < 0) *name = 0;
  return name;
}

FILE *tmpfile(void)
{
  char name[] = P_tmpdir "/tmpXXXXXX";
  int fd = mkstemp(name);
  FILE *f;
  if (fd < 0) return 0;
  unlink(name);
  f = fdopen(fd, "w+");
  if (!f) close(fd);
  return f;
}

char *tmpnam(char *to)
{
  static char own[L_tmpnam];
  if (!to) to = own;
  strcpy(to, P_tmpdir "/tmpXXXXXX");
  return *mktemp(to) ? to : 0;
}

char *tempnam(const char *dir, const char *prefix)
{
  const char *wanted = getenv("TMPDIR");
  char *name;
  if (wanted && *wanted) dir = wanted;
  if (!dir || access(dir, W_OK) < 0) dir = P_tmpdir;
  if (!prefix) prefix = "file";
  name = malloc(strlen(dir) + 13);
  if (!name) return 0;
  sprintf(name, "%s/%.5sXXXXXX", dir, prefix);
  if (*mktemp(name)) return name;
  free(name);
  return 0;
}
