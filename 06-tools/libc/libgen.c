#include <libgen.h>
#include <string.h>

/* Both can change the name they get. */

char *basename(char *name)
{
  size_t n;
  char *slash;

  if (!name || !*name) return ".";
  for (n = strlen(name); n > 1 && name[n - 1] == '/'; n--) name[n - 1] = 0;
  slash = strrchr(name, '/');
  return slash && slash[1] ? slash + 1 : name;
}

char *dirname(char *name)
{
  size_t n;

  if (!name || !*name) return ".";
  n = strlen(name);
  while (n > 1 && name[n - 1] == '/') n--;      /* at the end */
  while (n && name[n - 1] != '/') n--;          /* the last part */
  if (!n) return ".";
  while (n > 1 && name[n - 1] == '/') n--;
  name[n] = 0;
  return name;
}
