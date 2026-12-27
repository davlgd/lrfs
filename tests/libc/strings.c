/* Strings, memory, characters, qsort, bsearch, wide characters. */
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <libgen.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wchar.h>
#include <wctype.h>
#include "random.h"

static int sign(long n) { return n < 0 ? -1 : n > 0; }

/* A short text with few different characters, so that things are found. */
static char *text(char *to, const char *letters, int max)
{
  int n = below(max + 1), i;
  for (i = 0; i < n; i++) to[i] = letters[below(strlen(letters))];
  to[n] = 0;
  return to;
}

static long at(const void *start, const void *p) { return p ? (const char *)p - (const char *)start : -1; }

static int compare_int(const void *a, const void *b)
{
  return *(const int *)a < *(const int *)b ? -1 : *(const int *)a > *(const int *)b;
}
static int compare_text(const void *a, const void *b) { return strcmp(*(char **)a, *(char **)b); }
static int compare_first(const void *a, const void *b) { return *(unsigned char *)a - *(unsigned char *)b; }

int main(void)
{
  static const char *const sets[] = { "ab", "abcAB", "01a", "0129.", "a\x80\xff z" };
  char a[600], b[600], c[600], d[1300];
  int i, j, n;

  for (i = -1; i < 256; i++)
    printf("%d%d%d%d%d%d%d%d%d%d%d%d %d %d\n", !!isalnum(i), !!isalpha(i), !!isblank(i), !!iscntrl(i), !!isdigit(i), !!isgraph(i),
           !!islower(i), !!isprint(i), !!ispunct(i), !!isspace(i), !!isupper(i), !!isxdigit(i), tolower(i), toupper(i));
  for (i = 0; i < 60000; i++) {
    const char *set = sets[below(5)];
    char *rest, *p;
    int k = below(12);
    text(a, set, 12);
    text(b, set, below(3) ? 3 : 12);
    n = below(12);
    j = set[below(strlen(set) + 1)];
    printf("%d %d %d %d %d %d %d %d ", sign(strcmp(a, b)), sign(strncmp(a, b, n)), sign(strcasecmp(a, b)), sign(strncasecmp(a, b, n)),
           sign(memcmp(a, b, strlen(b) < strlen(a) ? strlen(b) : strlen(a))), sign(strverscmp(a, b)), sign(strcoll(a, b)), n);
    printf("%ld %ld %ld %ld %ld %ld %ld ", at(a, strchr(a, j)), at(a, strrchr(a, j)), at(a, strchrnul(a, j)), at(a, memchr(a, j, strlen(a))),
           at(a, memrchr(a, j, strlen(a))), at(a, strstr(a, b)), at(a, strcasestr(a, b)));
    printf("%ld %ld %ld %ld %ld %ld ", (long)strspn(a, b), (long)strcspn(a, b), at(a, strpbrk(a, b)), (long)strnlen(a, n), (long)strlen(a),
           at(a, memmem(a, strlen(a), b, strlen(b))));
    memset(c, '#', 50);
    strcpy(c, a);
    strcat(c, b);
    strncat(c, a, n);
    printf("%s ", c);
    memset(c, '#', 50);
    printf("%ld ", at(c, stpncpy(c, a, n)));
    printf("%ld ", at(c, stpcpy(c + 20, a)));
    printf("%ld ", at(c, memccpy(c + 35, a, j, strlen(a))));
    for (k = 0; k < 50; k++) printf("%02x", (unsigned char)c[k]);
    strcpy(c, a);
    for (p = strtok_r(c, b, &rest); p; p = strtok_r(0, b, &rest)) printf(" <%s>", p);
    strcpy(c, a);
    rest = c;
    while ((p = strsep(&rest, b))) printf(" (%s)", p);
    putchar('\n');
  }
  for (i = 0; i < 20000; i++) {                 /* copies of all lengths and positions */
    int from = below(600), to = below(600), k;
    n = below(600);
    for (k = 0; k < 1300; k++) d[k] = k * 7 + (k >> 8);
    if (below(2)) memmove(d + to, d + from, n);
    else if (below(2)) memset(d + to, from, n);
    else {
      if (abs(from - to) < n) n = abs(from - to);
      memcpy(d + to, d + from, n);
    }
    for (j = k = 0; k < 1300; k++) j = j * 31 + d[k];
    printf("%d %d %d %x\n", from, to, n, j);
  }
  for (i = 0; i < 300; i++) {
    static int numbers[3000];
    static char *texts[3000], records[3000][7];
    size_t count = below(below(10) ? 30 : 3000), k, bad = 0;
    int key;
    for (k = 0; k < count; k++) {
      numbers[k] = below(below(2) ? 100 : 1000000);
      texts[k] = strdup(text(a, "abc", 6));
      for (j = 0; j < 7; j++) records[k][j] = below(20);
    }
    qsort(numbers, count, sizeof(int), compare_int);
    qsort(texts, count, sizeof(char *), compare_text);
    qsort(records, count, 7, compare_first);
    for (k = 1; k < count; k++) bad += numbers[k - 1] > numbers[k] || strcmp(texts[k - 1], texts[k]) > 0 || records[k - 1][0] > records[k][0];
    for (k = 0; k < count; k++) printf("%d %s %d,", numbers[k], texts[k], records[k][0]);
    key = below(100);
    printf(" %d %d\n", (int)bad, bsearch(&key, numbers, count, sizeof(int), compare_int) != 0);
    for (k = 0; k < count; k++) free(texts[k]);
  }
  {
    static const char *const names[] = { "", "/", "a", "a/", "/a", "/a/", "a/b", "a//b//", "///a", ".", "..", "/usr/lib", "usr/" };
    for (i = 0; i < 13; i++) {
      strcpy(a, names[i]);
      strcpy(b, names[i]);
      printf("%s: %s %s\n", names[i], (basename)(a), dirname(b));
    }
  }
  for (i = 0; i < 41; i++) if (i != 0) printf("%s\n", strerror(i));
  for (i = 1; i < 32; i++) printf("%s\n", strsignal(i));
  printf("%s, %s\n", strerror(1000), strerror(EOVERFLOW));
  {
    wchar_t w[50], v[50];
    printf("%d", (int)mbstowcs(w, "wide text", 50));
    printf(" %d\n", (int)wcslen(w));
    wcscpy(v, w);
    wcscat(v, L" more");
    printf("%d %d %ld %ld\n", (int)wcstombs(a, v, 100), wcscmp(w, v) < 0, (long)(wcschr(v, L't') - v), (long)(wcsstr(v, L"mo") - v));
    puts(a);
    printf("%d %d %d %d\n", !!iswctype(L'a', wctype("alpha")), !!iswctype(L'1', wctype("alpha")), (int)wctype("no"), (int)towupper(L'q'));
    printf("%d %d %d\n", (int)mbrtowc(w, "x", 1, 0), (int)mbrtowc(w, "", 1, 0), (int)mbrtowc(w, "x", 0, 0));
    printf("%d %d %d\n", (int)MB_CUR_MAX, wcswidth(L"abc", 5), wctob(L'a'));
  }
  return 0;
}
