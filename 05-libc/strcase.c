/* Comparisons that ignore the case, and the old BSD names. */

#include <ctype.h>
#include <string.h>

int strncasecmp(const char *a, const char *b, size_t n)
{
  for (; n; n--, a++, b++) {
    int c = tolower((unsigned char)*a), d = tolower((unsigned char)*b);
    if (c != d || !c) return c - d;
  }
  return 0;
}

int strcasecmp(const char *a, const char *b)
{
  return strncasecmp(a, b, -1);
}

int bcmp(const void *a, const void *b, size_t n)
{
  return memcmp(a, b, n);
}

void bcopy(const void *from, void *to, size_t n)
{
  memmove(to, from, n);
}

void bzero(void *to, size_t n)
{
  memset(to, 0, n);
}

int ffs(int n)
{
  int i;
  for (i = 0; i < 32; i++) if (n >> i & 1) return i + 1;
  return 0;
}

char *index(const char *s, int c)
{
  return strchr(s, c);
}

char *rindex(const char *s, int c)
{
  return strrchr(s, c);
}
