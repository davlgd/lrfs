/* Characters of several bytes: there are none in the C locale. Bytes above 127 are kept
   as they are, instead of being errors. */

#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "libc.h"

wint_t btowc(int c) { return c == -1 ? WEOF : (wint_t)(c & 255); }
int wctob(wint_t c) { return c < 256 ? (int)c : -1; }
int mbsinit(const mbstate_t *state) { (void)state; return 1; }

size_t mbrtowc(wchar_t *to, const char *s, size_t n, mbstate_t *state)
{
  (void)state;
  if (!s) return 0;
  if (!n) return (size_t)-2;
  if (to) *to = (unsigned char)*s;
  return *s != 0;
}

size_t mbrlen(const char *s, size_t n, mbstate_t *state) { return mbrtowc(0, s, n, state); }

size_t wcrtomb(char *to, wchar_t c, mbstate_t *state)
{
  (void)state;
  if (!to) return 1;
  if (c < 0 || c > 255) {
    errno = EILSEQ;
    return (size_t)-1;
  }
  *to = c;
  return 1;
}

size_t mbsnrtowcs(wchar_t *to, const char **from, size_t bytes, size_t n, mbstate_t *state)
{
  size_t i;
  (void)state;
  for (i = 0; i < bytes && (!to || i < n); i++) {
    if (to) to[i] = (unsigned char)(*from)[i];
    if (!(*from)[i]) {
      if (to) *from = 0;
      return i;
    }
  }
  if (to) *from += i;
  return i;
}

size_t mbsrtowcs(wchar_t *to, const char **from, size_t n, mbstate_t *state)
{
  return mbsnrtowcs(to, from, (size_t)-1, n, state);
}

size_t wcsrtombs(char *to, const wchar_t **from, size_t n, mbstate_t *state)
{
  size_t i;
  char c;
  for (i = 0; !to || i < n; i++) {
    if (wcrtomb(&c, (*from)[i], state) == (size_t)-1) return (size_t)-1;
    if (to) to[i] = c;
    if (!c) {
      if (to) *from = 0;
      return i;
    }
  }
  *from += i;
  return i;
}

int mblen(const char *s, size_t n) { return mbtowc(0, s, n); }
int mbtowc(wchar_t *to, const char *s, size_t n) { return !s ? 0 : n ? (int)mbrtowc(to, s, n, 0) : -1; }
int wctomb(char *to, wchar_t c) { return to ? (int)wcrtomb(to, c, 0) : 0; }
size_t mbstowcs(wchar_t *to, const char *s, size_t n) { return mbsrtowcs(to, &s, n, 0); }
size_t wcstombs(char *to, const wchar_t *s, size_t n) { return wcsrtombs(to, &s, n, 0); }

/* The columns that characters use on a screen. */
int wcwidth(wchar_t c)
{
  if (!c) return 0;
  return c >= ' ' && c < 127 ? 1 : -1;
}

int wcswidth(const wchar_t *s, size_t n)
{
  int total = 0;
  for (; n && *s; n--, s++) {
    if (wcwidth(*s) < 0) return -1;
    total++;
  }
  return total;
}
