/* fnmatch: does a name have this form, with * ? and [...] as in a shell? */

#include <ctype.h>
#include <fnmatch.h>
#include <string.h>
#include <wctype.h>

static int fold(int c, int flags)
{
  return flags & FNM_CASEFOLD ? tolower(c) : c;
}

/* Is c in the set that starts at p, after its [? Returns 1 or 0, and where the set ends, or
   -1 if it has no end: then [ is an ordinary character. */
static int in_set(const unsigned char *p, int c, int flags, const unsigned char **end)
{
  int not = *p == '!' || *p == '^', found = 0, from, to;
  const unsigned char *start, *close;
  char class[16];
  p += not;
  start = p;
  while (*p != ']' || p == start) {
    if (!*p || (*p == '/' && flags & FNM_PATHNAME)) return -1;
    if (*p == '[' && p[1] == ':' && (close = (void *)strstr((char *)p + 2, ":]")) != 0
        && close - p < 16) {
      memcpy(class, p + 2, close - p - 2);
      class[close - p - 2] = 0;
      if (iswctype(c, wctype(class))) found = 1;
      p = close + 2;
      continue;
    }
    if (*p == '\\' && !(flags & FNM_NOESCAPE) && p[1]) p++;
    from = to = fold(*p++, flags);
    if (*p == '-' && p[1] && p[1] != ']') {
      p++;
      if (*p == '\\' && !(flags & FNM_NOESCAPE) && p[1]) p++;
      to = fold(*p++, flags);
    }
    if (from <= fold(c, flags) && fold(c, flags) <= to) found = 1;
  }
  *end = p + 1;
  return found != not;
}

/* Only the last * seen can still take more characters: the ones before have done their
   part. With FNM_PATHNAME, it stops at the next /. */
int fnmatch(const char *pattern, const char *name, int flags)
{
  const unsigned char *p = (void *)pattern, *n = (void *)name, *start = n, *end;
  const unsigned char *star = 0, *star_n = 0;
  int c, ok;
  for (;;) {
    int first = n == start || (n[-1] == '/' && flags & FNM_PATHNAME);
    int hidden = *n == '.' && first && flags & FNM_PERIOD;
    if (*p == '*' && !hidden) {
      star = ++p;
      star_n = n;
      continue;
    }
    if (!*n && !*p) return 0;
    if (*n == '/' && !*p && flags & FNM_LEADING_DIR) return 0;
    c = *p;
    end = p + 1;
    if (!*n || !c) ok = 0;
    else if (c == '?') ok = !hidden && !(*n == '/' && flags & FNM_PATHNAME);
    else if (c == '[' && (ok = in_set(p + 1, *n, flags, &end)) >= 0)
      ok = ok && !hidden && !(*n == '/' && flags & FNM_PATHNAME);
    else {
      if (c == '\\' && !(flags & FNM_NOESCAPE)) c = *++p, end = p + 1;
      ok = fold(c, flags) == fold(*n, flags);
    }
    if (ok) {
      p = end;
      n++;
    } else {
      if (!star || !*star_n || (*star_n == '/' && flags & FNM_PATHNAME)) return FNM_NOMATCH;
      p = star;
      n = ++star_n;
    }
  }
}
