/* The exec family. */

#include <limits.h>
#include <paths.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "libc.h"

int execve(const char *name, char *const *argv, char *const *env)
{
  return CALL3(execve, name, argv, env);
}

int execv(const char *name, char *const *argv)
{
  return execve(name, argv, environ);
}

/* A file without a known format is run by the shell, as a script. */
static void run(const char *name, char *const *argv, char *const *env)
{
  execve(name, argv, env);
  if (errno == ENOEXEC) {
    size_t n = 0;
    char **list;
    while (argv[n]) n++;
    list = malloc((n + 3) * sizeof *list);
    if (!list) return;
    list[0] = _PATH_BSHELL;
    list[1] = (char *)name;
    list[2] = 0;
    if (n > 1) memcpy(list + 2, argv + 1, n * sizeof *list);
    execve(_PATH_BSHELL, list, env);
    free(list);
    errno = ENOEXEC;
  }
}

int execvpe(const char *name, char *const *argv, char *const *env)
{
  const char *path = getenv("PATH");
  size_t length = strlen(name);
  int denied = 0;

  if (!*name) {
    errno = ENOENT;
    return -1;
  }
  if (strchr(name, '/')) {
    run(name, argv, env);
    return -1;
  }
  if (!path) path = _PATH_DEFPATH;
  for (;;) {
    char full[PATH_MAX];
    size_t n = strcspn(path, ":");
    if (n + length + 2 <= sizeof full) {
      memcpy(full, path, n);
      if (n) full[n] = '/';             /* an empty part is the current directory */
      strcpy(full + n + (n > 0), name);
      run(full, argv, env);
      if (errno == EACCES) denied = 1;
      else if (errno != ENOENT && errno != ENOTDIR) return -1;
    }
    if (!path[n]) break;
    path += n + 1;
  }
  errno = denied ? EACCES : ENOENT;
  return -1;
}

int execvp(const char *name, char *const *argv)
{
  return execvpe(name, argv, environ);
}

/* The next three ones have the arguments one by one, up to a null one. */

static size_t count(const char *first, va_list args)
{
  size_t n = 0;
  if (first) for (n = 1; va_arg(args, char *); n++) ;
  return n;
}

static char **collect(const char *first, size_t n, va_list args)
{
  char **argv = malloc((n + 1) * sizeof *argv);
  size_t i;
  if (!argv) return 0;
  argv[0] = (char *)first;
  for (i = 1; i <= n; i++) argv[i] = va_arg(args, char *);
  return argv;
}

int execl(const char *name, const char *first, ...)
{
  va_list args;
  size_t n;
  char **argv;
  va_start(args, first);
  n = count(first, args);
  va_end(args);
  va_start(args, first);
  argv = collect(first, n, args);
  va_end(args);
  if (argv) execv(name, argv);
  free(argv);
  return -1;
}

int execlp(const char *name, const char *first, ...)
{
  va_list args;
  size_t n;
  char **argv;
  va_start(args, first);
  n = count(first, args);
  va_end(args);
  va_start(args, first);
  argv = collect(first, n, args);
  va_end(args);
  if (argv) execvp(name, argv);
  free(argv);
  return -1;
}

int execle(const char *name, const char *first, ...)
{
  va_list args;
  size_t n;
  char **argv, **env;
  va_start(args, first);
  n = count(first, args);
  env = va_arg(args, char **);
  va_end(args);
  va_start(args, first);
  argv = collect(first, n, args);
  va_end(args);
  if (argv) execve(name, argv, env);
  free(argv);
  return -1;
}
