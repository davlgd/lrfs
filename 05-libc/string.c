/* The functions of standard C on memory and strings. */

#include <string.h>

#ifdef __LRFS_C__                       /* others have faster ones in arch.S */

void *memcpy(void *to, const void *from, size_t n)
{
  char *d = to;
  const char *s = from;
  for (; n >= 8; n -= 8, d += 8, s += 8) *(long *)d = *(const long *)s;
  while (n--) *d++ = *s++;
  return to;
}

void *memmove(void *to, const void *from, size_t n)
{
  char *d = to;
  const char *s = from;
  if ((size_t)(d - s) >= n) return memcpy(to, from, n);
  while (n--) d[n] = s[n];
  return to;
}

void *memset(void *to, int c, size_t n)
{
  char *d = to;
  long word = (c & 255) * 0x0101010101010101L;
  for (; n >= 8; n -= 8, d += 8) *(long *)d = word;
  while (n--) *d++ = c;
  return to;
}

#endif

int memcmp(const void *a, const void *b, size_t n)
{
  const unsigned char *p = a, *q = b;
  for (; n >= 8 && *(const long *)p == *(const long *)q; n -= 8, p += 8, q += 8) ;
  for (; n; n--, p++, q++) if (*p != *q) return *p - *q;
  return 0;
}

void *memchr(const void *s, int c, size_t n)
{
  const unsigned char *p = s;
  for (; n; n--, p++) if (*p == (unsigned char)c) return (void *)p;
  return 0;
}

size_t strlen(const char *s)
{
  const char *p = s;
  while (*p) p++;
  return p - s;
}

char *strcpy(char *to, const char *from)
{
  memcpy(to, from, strlen(from) + 1);
  return to;
}

char *strncpy(char *to, const char *from, size_t n)
{
  size_t i;
  for (i = 0; i < n && from[i]; i++) to[i] = from[i];
  for (; i < n; i++) to[i] = 0;
  return to;
}

char *strcat(char *to, const char *from)
{
  strcpy(to + strlen(to), from);
  return to;
}

char *strncat(char *to, const char *from, size_t n)
{
  char *d = to + strlen(to);
  while (n-- && *from) *d++ = *from++;
  *d = 0;
  return to;
}

int strcmp(const char *a, const char *b)
{
  while (*a && *a == *b) a++, b++;
  return *(const unsigned char *)a - *(const unsigned char *)b;
}

int strncmp(const char *a, const char *b, size_t n)
{
  for (; n; n--, a++, b++)
    if (!*a || *a != *b) return *(const unsigned char *)a - *(const unsigned char *)b;
  return 0;
}

int strcoll(const char *a, const char *b)
{
  return strcmp(a, b);
}

size_t strxfrm(char *to, const char *from, size_t n)
{
  size_t length = strlen(from);
  if (n) {
    strncpy(to, from, n - 1);
    to[n - 1] = 0;
  }
  return length;
}

char *strchr(const char *s, int c)
{
  for (; *s != (char)c; s++) if (!*s) return 0;
  return (char *)s;
}

char *strrchr(const char *s, int c)
{
  const char *found = 0;
  do if (*s == (char)c) found = s; while (*s++);
  return (char *)found;
}

/* The three next ones need to know quickly whether a character is in a set. */
static size_t span(const char *s, const char *set, int wanted)
{
  char in[256];
  const char *p = s;
  memset(in, 0, 256);
  while (*set) in[(unsigned char)*set++] = 1;
  while (*p && in[(unsigned char)*p] == wanted) p++;
  return p - s;
}

size_t strspn(const char *s, const char *set)
{
  return span(s, set, 1);
}

size_t strcspn(const char *s, const char *set)
{
  return span(s, set, 0);
}

char *strpbrk(const char *s, const char *set)
{
  s += span(s, set, 0);
  return *s ? (char *)s : 0;
}

char *strstr(const char *s, const char *word)
{
  size_t n = strlen(word);
  if (!n) return (char *)s;
  while ((s = strchr(s, *word))) {
    if (strncmp(s, word, n) == 0) return (char *)s;
    s++;
  }
  return 0;
}

char *strtok_r(char *s, const char *set, char **rest)
{
  char *end;
  if (!s) s = *rest;
  if (!s) return 0;
  s += span(s, set, 1);
  if (!*s) {
    *rest = 0;
    return 0;
  }
  end = s + span(s, set, 0);
  *rest = *end ? end + 1 : 0;
  *end = 0;
  return s;
}

char *strtok(char *s, const char *set)
{
  static char *rest;
  return strtok_r(s, set, &rest);
}
