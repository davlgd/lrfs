/* The functions that only compute, and that the other programs do not call. Each result is
   put in a variable before it is shown when the call changes something: compilers do not
   evaluate arguments in the same order. */
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <fenv.h>
#include <inttypes.h>
#include <langinfo.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdio_ext.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>
#include "random.h"

static int sign(long n) { return n < 0 ? -1 : n > 0; }

static void strings(void)
{
  char a[100], b[100], *p, *q;
  int i, n;

  strcpy(a, ",,one,two;;three,");
  i = 0;
  for (p = strtok(a, ",;"); p; p = strtok(0, i ? ";," : ",")) {
    i = strlen(p) & 1;
    printf("[%s] ", p);
  }
  strcpy(a, "x");
  p = strtok(a, "y");
  printf("%s", p);
  printf(" %d\n", strtok(0, "y") == 0);
  for (i = 0; i < 12; i++) {
    memset(a, '#', 20);
    p = strncpy(a, "seven..", i);
    printf("%d %.20s", p == a, a);
    memset(b, '#', 20);
    n = strxfrm(b, "seven..", i);
    if (n < i) printf(" %s", b);
    p = strndup("seven..", i);
    printf(" %d %s\n", n, p);
    free(p);
  }
  p = mempcpy(a, "abcdef", 4);
  *p = 0;
  printf("%d %s", (int)(p - a), a);
  p = __mempcpy(a + 1, "xyz", 2);
  printf(" %d %s", (int)(p - a), a);
  p = rawmemchr("abcdef", 'd');
  printf(" %s %s", p, index("abcabc", 'b'));
  printf(" %s %d %d\n", rindex("abcabc", 'b'), index("abc", 'x') == 0, rindex("abc", 'x') == 0);
  strcpy(a, "0123456789");
  bcopy(a, a + 2, 6);
  printf("%s", a);
  bcopy(a + 3, a, 4);
  printf(" %s", a);
  bzero(a + 1, 3);
  printf(" %d %d%d%d%d %s\n", (int)strlen(a), a[1], a[2], a[3], a[4] == 0, a + 4);
  printf("%d %d %d\n", bcmp("abc", "abd", 2) != 0, bcmp("abc", "abd", 3) != 0, bcmp("a", "b", 0));
  for (i = 0; i < 32; i += 5) printf("%d %d,", ffs(1 << i), ffs((int)(0xc0000000 | 1U << i)));
  printf("%d\n", ffs(0));
  for (i = 0; i < 300; i += 13) printf("%d %d,", isascii(i) != 0, toascii(i));
  printf("\n%s", strerror_r(ENOENT, b, sizeof b));
  printf(" %s\n", strerror_r(12345, b, sizeof b));
}

static void numbers(void)
{
  static const char *const texts[] = { "0", "-7", "  42x", "9223372036854775807", "9223372036854775808", "-9223372036854775809",
    "0x1F", "017", "18446744073709551616", "", "z" };
  static const int bases[] = { 0, 10, 16, 36 };
  div_t d;
  ldiv_t l;
  lldiv_t ll;
  imaxdiv_t m;
  char *end;
  int i, j;

  for (i = 0; i < 11; i++) {
    printf("%g %ld %lld", atof(texts[i]), atol(texts[i]), atoll(texts[i]));
    for (j = 0; j < 4; j++) {
      long long s;
      unsigned long long u;
      intmax_t is;
      uintmax_t iu;
      errno = 0;
      s = strtoll(texts[i], &end, bases[j]);
      printf(" %lld %d %d", s, (int)(end - texts[i]), errno);
      errno = 0;
      u = strtoull(texts[i], &end, bases[j]);
      printf(" %llu %d %d", u, (int)(end - texts[i]), errno);
      is = strtoimax(texts[i], &end, bases[j]);
      printf(" %ld %d", (long)is, (int)(end - texts[i]));
      iu = strtoumax(texts[i], &end, bases[j]);
      printf(" %lu %d\n", (unsigned long)iu, (int)(end - texts[i]));
    }
  }
  for (i = 0; i < 50; i++) {
    long a = any_number(), b = any_number() | 1;
    if (i & 1) a = -a;
    if (i & 2) b = -b;
    if (b == -1) b = 1;
    l = ldiv(a, b);
    ll = lldiv(a, b);
    m = imaxdiv(a, b);
    printf("%ld %ld %lld %lld %ld %ld", l.quot, l.rem, ll.quot, ll.rem, (long)m.quot, (long)m.rem);
    d = div((int)a / 2, (int)b | 2);
    printf(" %d %d %ld %lld %ld\n", d.quot, d.rem, labs(a / 2), llabs(b / 2), (long)imaxabs(a / 2));
  }
}

/* Nothing says which numbers these are: only that the same start gives the same ones, in the
   right range. */
static void random_numbers(void)
{
  char one[64], two[64], *before;
  unsigned int seed = 9;
  int first[5], i, bad = 0, same = 1;

  srand(3);
  for (i = 0; i < 5; i++) first[i] = rand();
  srand(3);
  for (i = 0; i < 5; i++) same &= rand() == first[i];
  srandom(3);
  for (i = 0; i < 1000; i++) {
    long n = random();
    int r = rand_r(&seed);
    if (n < 0 || n > 2147483647 || r < 0) bad++;
    if (n == first[0] && i > 0) bad++;
  }
  printf("%d %d", same, bad);
  before = initstate(7, one, sizeof one);
  first[0] = random();
  initstate(8, two, sizeof two);
  random();
  setstate(one);
  first[1] = random();
  setstate(before);
  random();
  initstate(7, two, sizeof two);
  same = first[0] == random();
  same &= first[1] == random();
  setstate(before);
  printf(" %d\n", same);
}

static void print(char *to, size_t size, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vsnprintf(to, size, format, args);
  va_end(args);
  printf("%d", n);
  va_start(args, format);
  n = vsprintf(to + 50, format, args);
  va_end(args);
  printf(" %d %s %s\n", n, to, to + 50);
  fflush(stdout);
  va_start(args, format);
  n = vdprintf(1, format, args);
  va_end(args);
  printf(" %d\n", n);
}

static void scan(const char *text, FILE *f, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vsscanf(text, format, args);
  va_end(args);
  printf("%d", n);
  va_start(args, format);
  n = vfscanf(f, format, args);
  va_end(args);
  printf(" %d", n);
  va_start(args, format);
  n = vscanf(format, args);
  va_end(args);
  printf(" %d\n", n);
}

static void streams(void)
{
  char text[200], buffer[BUFSIZ];
  FILE *f, *g;
  int a = 0, b = 0, i;

  memset(text, 0, sizeof text);
  print(text, 10, "%s %d %.2f", "some text", 42, 1.5);
  f = fopen("numbers", "w");
  fputs("1 2\n3 4\n5 six\n", f);
  fclose(f);
  f = fopen("numbers", "r");
  freopen("numbers", "r", stdin);
  scan("7 8", f, "%d %d", &a, &b);
  printf("%d %d", a, b);
  i = scanf("%d", &a);
  printf(" %d %d", i, a);
  i = getchar();
  printf(" %d", i);
  i = getchar_unlocked();
  printf(" %d\n", i);
  i = getc_unlocked(f);
  printf("%d %ld", i, (long)ftello(f));
  i = fseeko(f, 4, SEEK_SET);
  printf(" %d", i);
  i = getw(f);
  printf(" %d", i);
  printf(" %ld\n", (long)ftello(f));
  printf("%d", gets(text) != 0);        /* the rest of the line */
  printf(" [%s]", text);
  printf(" %d", gets(text) != 0);
  printf(" [%s]", text);
  printf(" %d\n", gets(text) != 0);
  freopen("numbers", "r", stdin);
  printf("%d", (int)getwchar());
  printf(" %d\n", ftrylockfile(f));
  flockfile(f);
  funlockfile(f);
  funlockfile(f);
  putchar_unlocked('u');
  putc_unlocked('v', stdout);
  puts("");

  printf("%d %d %d", !!__freadable(f), !!__fwritable(f), !!__freading(f));
  printf(" %d %d\n", !!__fwriting(f), __fsetlocking(f, FSETLOCKING_QUERY) == FSETLOCKING_INTERNAL);
  __fpurge(f);
  fclose(f);
  f = fopen("out", "w");
  setbuffer(f, buffer, 1000);
  fputs("line\nnot", f);
  printf("%d %d %d %d", (int)__fpending(f), !!__fwriting(f), !!__flbf(f), __fbufsize(f) > 900);
  __fpurge(f);
  printf(" %d\n", (int)__fpending(f));
  fclose(f);
  f = fopen("out", "a+");
  g = fopen("out", "r");
  setlinebuf(f);
  fputs("one\ntwo", f);
  printf("%d", !!__flbf(f));
  printf(" %s", fgets(text, 100, g));
  printf("%d", fgets(text, 100, g) == 0);
  _flushlbf();
  clearerr(g);
  printf(" %d\n", fgets(text, 100, g) != 0);
  fclose(f);
  fclose(g);
  f = fopen("out", "w");
  setbuf(f, 0);
  g = fopen("out", "r");
  setbuf(g, buffer);
  fputs("at once", f);
  printf("%s\n", fgets(text, 100, g));
  fclose(f);
  fclose(g);
  remove("out");
  remove("numbers");
}

static void wide(void)
{
  static const wchar_t *const words[] = { L"", L"a", L"ab", L"abc", L"b", L"ba", L"cab c", L"zz" };
  static const char *const kinds[] = { "alnum", "alpha", "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper", "xdigit" };
  wchar_t w[50], v[50], *p;
  const wchar_t *from;
  const char *s;
  char text[50];
  mbstate_t state;
  int i, j, n;

  for (i = -1; i < 128; i++) {
    wint_t c = i;
    printf("%d%d%d%d%d%d%d%d%d%d%d%d %d", !!iswalnum(c), !!iswalpha(c), !!iswblank(c), !!iswcntrl(c), !!iswdigit(c), !!iswgraph(c),
           !!iswlower(c), !!iswprint(c), !!iswpunct(c), !!iswspace(c), !!iswupper(c), !!iswxdigit(c), (int)towlower(c));
    printf(" %d %d %d", (int)towctrans(c, wctrans("toupper")), (int)towctrans(c, wctrans("tolower")), (int)btowc(i));
    if (i >= 0) printf(" %d", wcwidth(c));
    for (j = 0; j < 12; j++) if (iswctype(c, wctype(kinds[j]))) printf(" %s", kinds[j]);
    printf("\n");
  }
  printf("%d %d %d\n", iswalpha(0x4e00), iswprint(300), (int)wctrans("no"));
  for (i = 0; i < 8; i++) for (j = 0; j < 8; j++) {
    const wchar_t *a = words[i], *b = words[j];
    printf("%d %d %d %d", sign(wcscoll(a, b)), sign(wcsncmp(a, b, 1)), sign(wcsncmp(a, b, 9)), sign(wmemcmp(a, b, wcslen(a) < wcslen(b) ? wcslen(a) : wcslen(b))));
    p = wcspbrk(a, b);
    printf(" %d %d %d", (int)wcscspn(a, b), (int)wcsspn(a, b), p ? (int)(p - a) : -1);
    wcscpy(w, a);
    printf(" %d", wcsncat(w, b, 1) == w);
    printf(" %d %d\n", (int)wcslen(w), (int)w[wcslen(a)]);
  }
  for (i = 0; i < 6; i++) {
    wmemset(w, L'#', 10);
    wcsncpy(w, L"abc", i);
    for (j = 0; j < 8; j++) printf("%d ", (int)w[j]);
    printf("%d\n", (int)wcsnlen(L"abc", i));
  }
  p = wmemcpy(v, L"0123456789", 11);
  printf("%d", p == v);
  wmemmove(v + 2, v, 5);
  p = wmemchr(v, L'4', 10);
  printf(" %d %d %d", (int)(p - v), wmemchr(v, L'5', 7) == 0, (int)(wcsrchr(v, L'1') - v));
  p = wcsdup(v);
  printf(" %d %d\n", wcscmp(p, v), wcsrchr(p, L'x') == 0);
  free(p);

  memset(&state, 0, sizeof state);
  printf("%d %d %d %d", mblen("ab", 2), mblen("", 1), mblen("a", 0), mblen(0, 0));
  printf(" %d %d %d", (int)mbrlen("ab", 2, &state), (int)mbrlen("", 1, &state), mbsinit(&state) != 0);
  n = mbtowc(w, "xy", 2);
  printf(" %d %d", n, (int)w[0]);
  n = wctomb(text, L'y');
  printf(" %d %c", n, text[0]);
  n = wcrtomb(text, L'z', &state);
  printf(" %d %c %d\n", n, text[0], (int)wcrtomb(0, L'a', &state));
  s = "some text";
  n = mbsrtowcs(w, &s, 4, &state);
  printf("%d %s", n, s);
  n = mbsrtowcs(w, &s, 40, &state);
  printf(" %d %d %d", n, s == 0, (int)w[5]);
  s = "some text";
  n = mbsnrtowcs(w, &s, 6, 40, &state);
  printf(" %d %s", n, s);
  s = "some text";
  n = mbsrtowcs(0, &s, 0, &state);
  printf(" %d %s\n", n, s);
  from = L"wide text";
  memset(text, 0, sizeof text);
  n = wcsrtombs(text, &from, 6, &state);
  printf("%d [%s] %d", n, text, (int)*from);
  n = wcsrtombs(text, &from, 40, &state);
  printf(" %d [%s] %d", n, text, from == 0);
  from = L"wide";
  n = wcsrtombs(0, &from, 0, &state);
  printf(" %d %d\n", n, (int)*from);
}

static void reals(void)
{
  static const double values[] = { 0, 0.4, 0.5, 1.5, 2.5, -0.5, -2.5, 1e9, -123456.75, 3e-5, 1024, 4503599627370497.5 };
  long double large = 4611686018427390293L, whole;
  float part;
  fenv_t env;
  int i, e;

  for (i = 0; i < 12; i++) {
    double x = values[i], y;
    printf("%lld %lld %lld %lld %lld", llrint(x), llrintf(x), llround(x), llroundl(x), llrintl(x));
    printf(" %ld %ld %ld %ld", lrintf(x), lrintl(x), lroundf(x), lroundl(x));
    if (x) printf(" %d %d", ilogbf(x), ilogbl(x));
    y = frexpf(x, &e);
    printf(" %a %d", y, e);
    y = modff(x, &part);
    printf(" %a %a", y, part);
    y = modfl(x, &whole);
    printf(" %a %a", y, (double)whole);
    printf(" %a %a %a", scalbn(x, 5), scalbnf(x, -3), (double)scalbnl(x, 70));
    printf(" %a %a %a", scalbln(x, -5L), scalblnf(x, 3L), (double)scalblnl(x, 2L));
    printf(" %d %d %d %d\n", (isnan)(x), (isinf)(1 / x) != 0, finite(x) != 0, finite(1 / x) != 0);
  }
  printf("%.6g %.6g %.6g\n", atan2f(1, -2), hypotf(3, 4), powf(2, 0.5f));
  /* more digits than a double has */
  printf("%ld %lld %ld %ld\n", lroundl(large), llroundl(large), lrintl(-large), lroundl(-large));
  printf("%f %f %f %Lf\n", NAN, nan(""), nanf(""), nanl(""));
  printf("%d %d %d %d\n", signbit(NAN) != 0, signbit(nan("")) != 0, signbit(nanf("")) != 0, signbit(nanl("")) != 0);
  printf("%d %d %d\n", fpclassify(1.5f) == FP_NORMAL, fpclassify(1e-40f) == FP_SUBNORMAL, fpclassify(0.0L) == FP_ZERO);
  /* there is no such angle: not a number, even when the computation is rounded */
  printf("%d", acosh(-1e300) != acosh(-1e300));
  printf("%d", acosh(-1e19) != acosh(-1e19));
  printf("%d", acosh(-4503599627370495.5) != acosh(-4503599627370495.5));
  printf(" %g\n", acosh(1));
  fesetround(FE_UPWARD);
  fegetenv(&env);
  fesetround(FE_TONEAREST);
  fesetenv(&env);
  printf("%d\n", fegetround() == FE_UPWARD);
  fesetround(FE_TONEAREST);
}

static void others(void)
{
  time_t t = 1234567890;
  struct tm tm;
  char text[100], *p;
  struct lconv *c;
  int i;

  tzset();
  printf("%s", asctime(localtime(&t)));
  localtime_r(&t, &tm);
  printf("%d %d %d %s", tm.tm_yday, tm.tm_wday, tm.tm_isdst, asctime_r(&tm, text));
  printf("%s", ctime_r(&t, text));
  p = setlocale(LC_ALL, "");
  printf("%s", p);
  p = setlocale(LC_ALL, 0);
  printf(" %s", p);
  printf(" %d\n", setlocale(LC_CTYPE, "xx_YY") == 0);
  c = localeconv();
  printf("[%s] [%s] [%s] %d\n", c->decimal_point, c->thousands_sep, c->currency_symbol, c->frac_digits == CHAR_MAX);
  printf("%s %s %s %s\n", nl_langinfo(CODESET), nl_langinfo(RADIXCHAR), nl_langinfo(DAY_1), nl_langinfo(ABMON_12));
  printf("%s %s %s\n", nl_langinfo(D_T_FMT), nl_langinfo(AM_STR), nl_langinfo(YESEXPR));
  for (i = -128; i < 256; i++) printf("%x %d %d,", (*__ctype_b_loc())[i], (*__ctype_tolower_loc())[i], (*__ctype_toupper_loc())[i]);
  printf("\n");
}

/* The last one: glibc then refuses characters of one byte on this stream. */
static void wide_output(void)
{
  char text[10];
  int c, n, fd = dup(1);
  freopen("wide", "w+", stdout);
  c = putwchar(L'w');
  fflush(stdout);
  n = pread(1, text, sizeof text, 0);
  dprintf(fd, "%d %d %c\n", c, n, text[0]);
  remove("wide");
}

int main(void)
{
  strings();
  numbers();
  random_numbers();
  streams();
  wide();
  reals();
  others();
  wide_output();
  return 0;
}
