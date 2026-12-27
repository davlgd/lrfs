#include "t.h"
static int a[] = {[0 ... 5] = 1, [2] = 2};
static char c[] = {[0 ... 5] = 'a', [2] = 'b'};
static short sh[] = {[0 ... 5] = 5, [2] = 10};
static long l[] = {[0 ... 5] = 5, [2] = 10};
static double d[] = {[0 ... 5] = 1.5, [2] = 2.5};
static int f0(void) { return 10; }
static int f1(void) { return 11; }
static int (*fn[8])(void) = {[0 ... 7] = f0, [3] = f1};
static int (*fz[4])(void) = {[0 ... 3] = f0, [2] = 0};
static const char *str[] = {[0 ... 3] = "def", [1] = "one"};
struct s {
  int x;
  const char *n;
  int (*f)(void);
};
static struct s ss[] = {[0 ... 3] = {1, "n", f0}, [2] = {2, "two", f1}};
static struct s s2 = {.x = 1, .x = 2, .n = "a", .n = "bb"};
static int two[3][4] = {[0 ... 2] = {1, 2, 3, 4}};
static int two2[3][4] = {[0 ... 2] = {1, 2, 3, 4}, [1][2] = 9};
struct b {
  unsigned a : 3, b : 5;
  int c;
};
static struct b b1[] = {[0 ... 2] = {1, 2, 3}, [1] = {4, 5, 6}, [2].b = 7};
/* A list of addresses that grows while it is written. */
#define TEN(x) x "0", x "1", x "2", x "3", x "4", x "5", x "6", x "7", x "8", x "9"
#define HUNDRED(x) TEN(x "0"), TEN(x "1"), TEN(x "2"), TEN(x "3"), TEN(x "4"), \
  TEN(x "5"), TEN(x "6"), TEN(x "7"), TEN(x "8"), TEN(x "9")
struct names { const char *p[300]; };
static struct names names = (struct names){{HUNDRED("a"), HUNDRED("b"), HUNDRED("c")}};
int main(void) {
  int i;
  for (i = 0; i < 6; i++) printf("%d %d %d %ld %g\n", a[i], c[i], sh[i], l[i], d[i]);
  for (i = 0; i < 8; i++) printf("%d\n", fn[i] ? fn[i]() : -1);
  for (i = 0; i < 4; i++) printf("%d %s\n", fz[i] ? fz[i]() : -1, str[i] ? str[i] : "null");
  for (i = 0; i < 4; i++)
    printf("%d %s %d\n", ss[i].x, ss[i].n ? ss[i].n : "null", ss[i].f ? ss[i].f() : -1);
  printf("%d %s\n", s2.x, s2.n);
  for (i = 0; i < 12; i++) printf("%d %d\n", two[0][i], two2[0][i]);
  for (i = 0; i < 3; i++) printf("%d %d %d\n", b1[i].a, b1[i].b, b1[i].c);
  for (i = 0; i < 300; i++) printf("%s ", names.p[i]);
  return 0;
}
