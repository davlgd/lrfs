/* Functions on memory and strings that are not in standard C. */

#include <ctype.h>
#include <string.h>

void *memccpy(void *to, const void *from, int c, size_t n)
{
  const char *end = memchr(from, c, n);
  if (!end) {
    memcpy(to, from, n);
    return 0;
  }
  n = end - (const char *)from + 1;
  return (char *)memcpy(to, from, n) + n;
}

void *mempcpy(void *to, const void *from, size_t n)
{
  return (char *)memcpy(to, from, n) + n;
}

/* Some copies of the regex.c of glibc use this name. */
void *__mempcpy(void *to, const void *from, size_t n)
{
  return mempcpy(to, from, n);
}

void *memrchr(const void *s, int c, size_t n)
{
  const char *p = s;
  while (n--) if (p[n] == (char)c) return (void *)(p + n);
  return 0;
}

void *rawmemchr(const void *s, int c)
{
  const char *p = s;
  while (*p != (char)c) p++;
  return (void *)p;
}

void *memmem(const void *s, size_t size, const void *word, size_t n)
{
  const char *p = s;
  if (!n) return (void *)s;
  for (; size >= n; size--, p++)
    if (*p == *(const char *)word && memcmp(p, word, n) == 0) return (void *)p;
  return 0;
}

size_t strnlen(const char *s, size_t n)
{
  const char *end = memchr(s, 0, n);
  return end ? end - s : n;
}

char *stpcpy(char *to, const char *from)
{
  size_t n = strlen(from);
  memcpy(to, from, n + 1);
  return to + n;
}

char *stpncpy(char *to, const char *from, size_t n)
{
  strncpy(to, from, n);
  return to + strnlen(to, n);
}

char *strchrnul(const char *s, int c)
{
  while (*s && *s != (char)c) s++;
  return (char *)s;
}

char *strcasestr(const char *s, const char *word)
{
  size_t n = strlen(word);
  do if (strncasecmp(s, word, n) == 0) return (char *)s; while (*s++);
  return 0;
}

char *strsep(char **s, const char *set)
{
  char *start = *s, *end;
  if (!start) return 0;
  end = start + strcspn(start, set);
  *s = *end ? end + 1 : 0;
  *end = 0;
  return start;
}

/* Digits are compared as numbers. A part that starts with 0 is seen as a fraction, so
   000 < 00 < 01 < 010 < 09 < 0 < 1 < 9 < 10. */
int strverscmp(const char *a, const char *b)
{
  size_t i = 0, start, n = 0;
  while (a[i] == b[i]) if (!a[i++]) return 0;
  /* the start of the digits around the difference */
  start = i;
  while (start > 0 && isdigit((unsigned char)a[start - 1])) start--;
  if (start < i ? a[start] != '0'
      : isdigit((unsigned char)a[i]) && isdigit((unsigned char)b[i]) && a[i] != '0' && b[i] != '0') {
    /* two whole numbers: the longest one is the largest */
    while (isdigit((unsigned char)a[i + n]) && isdigit((unsigned char)b[i + n])) n++;
    if (isdigit((unsigned char)a[i + n])) return 1;
    if (isdigit((unsigned char)b[i + n])) return -1;
  } else if (start < i) {
    /* fractions: only zeros so far, then the end of one of them comes last */
    for (n = start; n < i && a[n] == '0'; n++) ;
    if (n == i) {
      if (!isdigit((unsigned char)a[i]) && isdigit((unsigned char)b[i])) return 1;
      if (isdigit((unsigned char)a[i]) && !isdigit((unsigned char)b[i])) return -1;
    }
  }
  return (unsigned char)a[i] - (unsigned char)b[i];
}
