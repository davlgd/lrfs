/* Kinds of wide characters: the same as for bytes. */

#include <ctype.h>
#include <string.h>
#include <wctype.h>

int iswalnum(wint_t c) { return isalnum(c); }
int iswalpha(wint_t c) { return isalpha(c); }
int iswblank(wint_t c) { return isblank(c); }
int iswcntrl(wint_t c) { return iscntrl(c); }
int iswdigit(wint_t c) { return isdigit(c); }
int iswgraph(wint_t c) { return isgraph(c); }
int iswlower(wint_t c) { return islower(c); }
int iswprint(wint_t c) { return isprint(c); }
int iswpunct(wint_t c) { return ispunct(c); }
int iswspace(wint_t c) { return isspace(c); }
int iswupper(wint_t c) { return isupper(c); }
int iswxdigit(wint_t c) { return isxdigit(c); }
wint_t towlower(wint_t c) { return tolower(c); }
wint_t towupper(wint_t c) { return toupper(c); }

static const struct {
  const char *name;
  int (*test)(int);
} kinds[] = {
  { "alnum", isalnum }, { "alpha", isalpha }, { "blank", isblank }, { "cntrl", iscntrl },
  { "digit", isdigit }, { "graph", isgraph }, { "lower", islower }, { "print", isprint },
  { "punct", ispunct }, { "space", isspace }, { "upper", isupper }, { "xdigit", isxdigit }
};

/* The place of the name in the list, from 1. */
wctype_t wctype(const char *name)
{
  int i;
  for (i = 0; i < 12; i++) if (strcmp(kinds[i].name, name) == 0) return i + 1;
  return 0;
}

int iswctype(wint_t c, wctype_t kind)
{
  return kind && kinds[kind - 1].test(c);
}

wctrans_t wctrans(const char *name)
{
  static const int lower, upper = 1;
  if (strcmp(name, "tolower") == 0) return &lower;
  if (strcmp(name, "toupper") == 0) return &upper;
  return 0;
}

wint_t towctrans(wint_t c, wctrans_t how)
{
  return !how ? c : *how ? towupper(c) : towlower(c);
}
