/* The environment. A program may also change environ by itself at any time. */

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "libc.h"

static char **ours;                     /* the list, once it has been copied to grow */

/* The place of a variable in the list, or of its end. */
static char **find(const char *name, size_t n)
{
  static char *empty[1];
  char **p;
  if (!environ) environ = empty;
  for (p = environ; *p; p++) if (strncmp(*p, name, n) == 0 && (*p)[n] == '=') break;
  return p;
}

char *getenv(const char *name)
{
  size_t n = strlen(name);
  char **p = find(name, n);
  return *p ? *p + n + 1 : 0;
}

static int set(char *text, size_t name_length)
{
  char **p = find(text, name_length);

  if (!*p) {
    size_t n = p - environ;
    char **copy = realloc(environ == ours ? ours : 0, (n + 2) * sizeof *copy);
    if (!copy) return -1;
    if (environ != ours) memcpy(copy, environ, n * sizeof *copy);
    copy[n + 1] = 0;
    environ = ours = copy;
    p = copy + n;
  }
  *p = text;
  return 0;
}

int putenv(char *text)
{
  char *equal = strchr(text, '=');
  if (!equal) return unsetenv(text);
  return set(text, equal - text);
}

static int wrong(const char *name)
{
  if (name && *name && !strchr(name, '=')) return 0;
  errno = EINVAL;
  return 1;
}

int setenv(const char *name, const char *value, int replace)
{
  size_t n;
  char *text;

  if (wrong(name)) return -1;
  n = strlen(name);
  if (!replace && *find(name, n)) return 0;
  text = malloc(n + strlen(value) + 2);
  if (!text) return -1;
  memcpy(text, name, n);
  text[n] = '=';
  strcpy(text + n + 1, value);
  return set(text, n);
}

int unsetenv(const char *name)
{
  char **p;

  if (wrong(name)) return -1;
  while (*(p = find(name, strlen(name)))) do *p = p[1]; while (*p++);
  return 0;
}

int clearenv(void)
{
  environ = 0;
  return 0;
}
