#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "libc.h"

/* Adds the parts of the name one by one, and replaces links by their text. */
char *realpath(const char *name, char *result)
{
  char done[PATH_MAX], left[PATH_MAX], link[PATH_MAX];
  size_t n, length;
  int links = 0;
  struct stat st;

  if (!name) {
    errno = EINVAL;
    return 0;
  }
  if (!*name) {
    errno = ENOENT;
    return 0;
  }
  if (strlen(name) >= PATH_MAX) goto too_long;
  strcpy(left, name);
  if (*name == '/') strcpy(done, "/");
  else if (!getcwd(done, sizeof done)) return 0;
  length = strlen(done);

  while (*left) {
    char *part = left + strspn(left, "/"), *after;
    n = strcspn(part, "/");
    after = part + n;
    if (n == 0) break;
    if (n == 2 && part[0] == '.' && part[1] == '.') {
      while (length > 1 && done[length - 1] != '/') length--;
      if (length > 1) length--;
      done[length] = 0;
    } else if (n != 1 || part[0] != '.') {
      size_t before = length;
      if (length + n + 2 > PATH_MAX) goto too_long;
      if (length > 1) done[length++] = '/';
      memcpy(done + length, part, n);
      length += n;
      done[length] = 0;
      if (lstat(done, &st) < 0) return 0;
      if (S_ISLNK(st.st_mode)) {
        ssize_t size = readlink(done, link, sizeof link - 1);
        if (size < 0) return 0;
        if (++links > SYMLOOP_MAX) {
          errno = ELOOP;
          return 0;
        }
        if (size + strlen(after) >= PATH_MAX) goto too_long;
        memmove(left + size, after, strlen(after) + 1);
        memcpy(left, link, size);
        length = *link == '/' ? 1 : before;
        done[length] = 0;
        continue;
      }
      if (*after && !S_ISDIR(st.st_mode)) {
        errno = ENOTDIR;
        return 0;
      }
    }
    memmove(left, after, strlen(after) + 1);
  }
  if (!result) return strdup(done);
  return strcpy(result, done);

too_long:
  errno = ENAMETOOLONG;
  return 0;
}
