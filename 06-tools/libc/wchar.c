/* Strings of wide characters. */

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

size_t wcslen(const wchar_t *s)
{
  size_t n = 0;
  while (s[n]) n++;
  return n;
}

size_t wcsnlen(const wchar_t *s, size_t max)
{
  size_t n = 0;
  while (n < max && s[n]) n++;
  return n;
}

wchar_t *wmemcpy(wchar_t *to, const wchar_t *from, size_t n) { return memcpy(to, from, n * sizeof *to); }
wchar_t *wmemmove(wchar_t *to, const wchar_t *from, size_t n) { return memmove(to, from, n * sizeof *to); }

wchar_t *wmemset(wchar_t *to, wchar_t c, size_t n)
{
  while (n--) to[n] = c;
  return to;
}

wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n)
{
  for (; n; n--, s++) if (*s == c) return (wchar_t *)s;
  return 0;
}

int wmemcmp(const wchar_t *a, const wchar_t *b, size_t n)
{
  for (; n; n--, a++, b++) if (*a != *b) return *a < *b ? -1 : 1;
  return 0;
}

wchar_t *wcscpy(wchar_t *to, const wchar_t *from) { return wmemcpy(to, from, wcslen(from) + 1); }

wchar_t *wcsncpy(wchar_t *to, const wchar_t *from, size_t n)
{
  size_t length = wcsnlen(from, n);
  wmemcpy(to, from, length);
  wmemset(to + length, 0, n - length);
  return to;
}

wchar_t *wcscat(wchar_t *to, const wchar_t *from)
{
  wcscpy(to + wcslen(to), from);
  return to;
}

wchar_t *wcsncat(wchar_t *to, const wchar_t *from, size_t n)
{
  wchar_t *end = to + wcslen(to);
  n = wcsnlen(from, n);
  wmemcpy(end, from, n);
  end[n] = 0;
  return to;
}

int wcsncmp(const wchar_t *a, const wchar_t *b, size_t n)
{
  for (; n; n--, a++, b++) if (*a != *b || !*a) return *a < *b ? -1 : *a > *b;
  return 0;
}

int wcscmp(const wchar_t *a, const wchar_t *b) { return wcsncmp(a, b, (size_t)-1); }
int wcscoll(const wchar_t *a, const wchar_t *b) { return wcscmp(a, b); }
wchar_t *wcschr(const wchar_t *s, wchar_t c) { return wmemchr(s, c, wcslen(s) + 1); }

wchar_t *wcsrchr(const wchar_t *s, wchar_t c)
{
  const wchar_t *found = 0;
  do if (*s == c) found = s; while (*s++);
  return (wchar_t *)found;
}

size_t wcsspn(const wchar_t *s, const wchar_t *set)
{
  size_t n = 0;
  while (s[n] && wcschr(set, s[n])) n++;
  return n;
}

size_t wcscspn(const wchar_t *s, const wchar_t *set)
{
  size_t n = 0;
  while (s[n] && !wcschr(set, s[n])) n++;
  return n;
}

wchar_t *wcspbrk(const wchar_t *s, const wchar_t *set)
{
  s += wcscspn(s, set);
  return *s ? (wchar_t *)s : 0;
}

wchar_t *wcsstr(const wchar_t *s, const wchar_t *word)
{
  size_t n = wcslen(word);
  do if (wcsncmp(s, word, n) == 0) return (wchar_t *)s; while (*s++);
  return 0;
}

wchar_t *wcsdup(const wchar_t *s)
{
  size_t n = wcslen(s) + 1;
  wchar_t *copy = malloc(n * sizeof *copy);
  return copy ? wmemcpy(copy, s, n) : 0;
}
