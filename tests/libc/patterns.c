/* fnmatch: a list of patterns, then all the short ones, on all the short names. */
#define _GNU_SOURCE
#include <fnmatch.h>
#include <stdio.h>
#include <string.h>

static const char *const patterns[] = {
  "", "*", "?", "*.c", "a*b*c", "[a-c]x", "[!a-c]x", "[^a-c]x", "[]a]", "[!]a]", "[a-]", "[a", "[", "a\\*", "\\", "a\\",
  "[\\]]", "[[:alpha:]]", "[[:digit:][:space:]]*", "[![:upper:]]x", "[[:none:]]", "*/b", "a/*", "a/?b", "*a", "a?b", "a[/]b",
  "a[.]b", "?a", "[.]a", "*/.b", "lib*.so*", "x[0-9][0-9]", "**", "*?*", "[a-c-e]", "[z-a]", "[[]", "[[a]", "A*", "[A-C]x",
  "[\\a-\\c]x", "[--/]", "a*/b*/c", "*\\?", "[a]]", "[[:alpha:]-z]"
};
static const char *const names[] = {
  "", "a", "b", "]", "-", "x", "bx", "dx", "Bx", "a.c", ".c", ".a", "a/b", "a/.b", "a/xb", "a.b", "a*", "axbxc", "abcabc", "\\", "a\\",
  "[", "[a", "5", " 5", "libc.so.6", "x12", "x1", "abc", "ABC", "/", "a/", "a/b/c", "ax/bx/c", "a?", "a]", "z", ".", "e", "Ax"
};
static const int flags[] = {
  0, FNM_NOESCAPE, FNM_PATHNAME, FNM_PERIOD, FNM_PATHNAME | FNM_PERIOD, FNM_CASEFOLD, FNM_LEADING_DIR,
  FNM_PATHNAME | FNM_LEADING_DIR, FNM_PATHNAME | FNM_NOESCAPE | FNM_CASEFOLD
};
#define COUNT(table) (int)(sizeof(table) / sizeof *(table))

/* The number i, written with these letters. */
static const char *word(char *to, const char *letters, int i)
{
  int n = strlen(letters);
  char *start = to;
  for (; i; i = (i - 1) / n) *to++ = letters[(i - 1) % n];
  *to = 0;
  return start;
}

int main(void)
{
  char pattern[10], name[10];
  int f, i, j;

  for (i = 0; i < COUNT(patterns); i++) for (f = 0; f < COUNT(flags); f++) {
    printf("%s %d:", patterns[i], f);
    for (j = 0; j < COUNT(names); j++) printf("%d", fnmatch(patterns[i], names[j], flags[f]));
    printf("\n");
  }
  for (i = 0; i < 9 + 81 + 729 + 6561; i++) {
    word(pattern, "ab*?[]!-/", i);
    printf("%s ", pattern);
    for (f = 0; f < 3; f += 2) {
      /* [a/b]: POSIX takes this [ as an ordinary character here, glibc does not always */
      if (flags[f] && strchr(pattern, '[') && strchr(pattern, '/')) continue;
      for (j = 0; j < 1 + 5 + 25 + 125; j++) printf("%d", fnmatch(pattern, word(name, "ab]-/", j), flags[f]));
    }
    printf("\n");
  }
  return 0;
}
