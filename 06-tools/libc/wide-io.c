/* Wide characters in streams: each one is a byte, in the C locale. */

#include <errno.h>
#include <stdio.h>
#include <wchar.h>

wint_t fgetwc(FILE *f)
{
  int c = fgetc(f);
  return c == EOF ? WEOF : (wint_t)c;
}

wint_t getwc(FILE *f) { return fgetwc(f); }
wint_t getwchar(void) { return fgetwc(stdin); }
wint_t ungetwc(wint_t c, FILE *f) { return c < 256 && ungetc(c, f) != EOF ? c : WEOF; }

wint_t fputwc(wchar_t c, FILE *f)
{
  if (c < 0 || c > 255) {
    errno = EILSEQ;
    return WEOF;
  }
  return fputc(c, f) == EOF ? WEOF : (wint_t)c;
}

wint_t putwc(wchar_t c, FILE *f) { return fputwc(c, f); }
wint_t putwchar(wchar_t c) { return fputwc(c, stdout); }

int fputws(const wchar_t *s, FILE *f)
{
  for (; *s; s++) if (fputwc(*s, f) == WEOF) return -1;
  return 1;
}
