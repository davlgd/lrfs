#include <stdlib.h>
#include <string.h>

char *strndup(const char *s, size_t n)
{
  const char *end = memchr(s, 0, n);
  char *copy;
  if (end) n = end - s;
  copy = malloc(n + 1);
  if (!copy) return 0;
  copy[n] = 0;
  return memcpy(copy, s, n);
}

char *strdup(const char *s)
{
  return strndup(s, strlen(s));
}
