#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "libc.h"

char *getcwd(char *to, size_t size)
{
  char name[PATH_MAX];
  long n;

  if (to && !size) {
    errno = EINVAL;
    return 0;
  }
  n = CALL2(getcwd, name, sizeof name);
  if (n < 0) return 0;
  if (name[0] != '/') {                 /* not under the root of this process */
    errno = ENOENT;
    return 0;
  }
  if (size && (size_t)n > size) {
    errno = ERANGE;
    return 0;
  }
  if (!to) to = malloc(size ? size : (size_t)n);
  return to ? memcpy(to, name, n) : 0;
}

char *getwd(char *to) { return getcwd(to, PATH_MAX); }
char *get_current_dir_name(void) { return getcwd(0, 0); }
