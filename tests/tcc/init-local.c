#include "t.h"
static int f0(void) { return 10; }
static int f1(void) { return 11; }
struct s {
  int x;
  const char *n;
  int (*f)(void);
};
struct in {
  char a, b;
};
struct out {
  int x;
  struct in i;
  int y;
  struct in j[2];
};
union u {
  char c;
  long l;
  struct in i;
};
static void t1(void) {
  int i;
  int a[] = {[0 ... 5] = 1, [2] = 2};
  int two[3][4] = {[0 ... 2] = {1, 2, 3, 4}, [1][2] = 9};
  int (*fn[8])(void) = {[0 ... 7] = f0, [3] = f1};
  struct s ss[] = {[0 ... 3] = {1, "n", f0}, [2] = {2, "two", f1}};
  char ch[2][5] = {[0 ... 1] = "abc"};
  char ch3[3][3] = {[0 ... 2] = {1, 2, 3}};
  for (i = 0; i < 6; i++) printf("%d\n", a[i]);
  for (i = 0; i < 12; i++) printf("%d\n", two[0][i]);
  for (i = 0; i < 8; i++) printf("%d\n", fn[i]());
  for (i = 0; i < 4; i++) printf("%d %s %d\n", ss[i].x, ss[i].n, ss[i].f());
  hex("ch", ch, sizeof ch);
  hex("ch3", ch3, sizeof ch3);
}
static void t2(void) {
  struct in v = {7, 8};
  struct out o = {1, v, 2, {v, {9}}};
  struct out q = {.j[1].b = 5};
  struct out arr[3] = {[1] = o, [2].y = 6};
  union u u1 = {1}, u2 = {.i = {.b = 2}};
  union u ua[2] = {{3}, {.l = -1}};
  hex("o", &o, sizeof o);
  hex("q", &q, sizeof q);
  hex("arr", arr, sizeof arr);
  hex("u1", &u1, 8);
  hex("u2", &u2, 2);
  hex("ua", ua, 16);
  char s1[8] = "ab", s2[] = {"xyz"}, s3[3] = "abc", s4[4] = {'a'};
  hex("s", s1, 8);
  hex("s", s2, sizeof s2);
  hex("s", s3, 3);
  hex("s", s4, 4);
}
static void t3(void) {
  struct {
    int n;
    struct {
      int a[3];
      char *s;
    } e[2];
  } x = {5, {{{1, 2}, "q"}, {.a = {[2] = 7}}}};
  int i;
  printf("%d\n", x.n);
  for (i = 0; i < 2; i++)
    printf("%d %d %d %s\n", x.e[i].a[0], x.e[i].a[1], x.e[i].a[2], x.e[i].s ? x.e[i].s : "0");
  struct {
    int a;
    struct {
      int b, c;
    };
    union {
      int d;
      char e;
    };
    int f;
  } an = {1, {2, 3}, {4}, 5};
  printf("%d %d %d %d %d\n", an.a, an.b, an.c, an.d, an.f);

  int m[2][3] = {1, 2, 3, 4};
  for (i = 0; i < 6; i++) printf("%d ", m[0][i]);
  printf("\n");
}
int main(void) {
  dirty();
  t1();
  dirty();
  t2();
  dirty();
  t3();
  return 0;
}
