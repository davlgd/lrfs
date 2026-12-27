#include "t.h"
#include <setjmp.h>
struct fl {
  int n;
  char d[];
};
static struct fl fl1 = {3, {1, 2, 3}};
static struct fl fl2 = {5, "hello"};
struct fw {
  char t;
  struct {
    short s;
    int w[];
  } in;
};
static struct {
  int n;
  int d[];
} fl3 = {2, {[3] = 9}};
int after = 77;
extern int ext[];
int ext[3] = {1, 2, 3};
int tent[4];
static int st;
static int st = 5;
struct inc;
extern struct inc x_inc;
struct inc {
  int a[7];
};
struct inc x_inc = {{1, 2, 3, 4, 5, 6, 7}};
typedef int arr3[3];
typedef const arr3 carr3;
carr3 ca = {1, 2, 3};
typedef int un[];
un u1 = {1, 2}, u2 = {1, 2, 3, 4};
int f_old(a, b, c, d)
char a;
float b;
short c;
uc d;
{ return a * 1000 + (int)(b * 10) + c + d; }

static int vla(int n) {
  int i, t = 0;
  for (i = 1; i < n; i++) {
    int a[i], b[i][3];
    a[i - 1] = i;
    b[i - 1][2] = i * 2;
    t += a[i - 1] + b[i - 1][2] + sizeof a + sizeof b[0] + sizeof b;
    if (i == 5) continue;
    if (i == 8) break;
  }
  return t;
}
int big(void) {
  static char z;
  char a[70000];
  int b;
  char c[70000];
  a[0] = 1;
  a[69999] = 2;
  b = 3;
  c[69999] = 4;
  c[0] = 5;
  return a[0] + a[69999] * 10 + b * 100 + c[69999] * 1000 + c[0] * 10000;
}
struct al {
  char c;
  long double l;
};
struct al2 {
  char c;
  int x __attribute__((aligned(16)));
};
int a16 __attribute__((aligned(64))) = 5;
char pad1 = 1;
long long aa __attribute__((aligned(32)));
inline static int in1(int x) { return x + 1; }
const char *fnname(void) { return __func__; }
typedef struct {
  unsigned a : 4;
} bits;
jmp_buf jb;
static int lab(int x) {
  static void *t[] = {&&a, &&b, &&c};
  int r = 0;
  goto *t[x];
a:
  r += 1;
b:
  r += 10;
c:
  r += 100;
  return r;
}
int *ptrs[] = {&after, ext + 1, &ext[2], (int *)((char *)ext + 4), &x_inc.a[3]};
long diff = (char *)&((struct al *)0)->l - (char *)0;
ul sz = sizeof(struct al2);
int deep(int n) { return n ? deep(n - 1) + 1 : 0; }
long cmpp(int *p, int *q) { return (p < q) + (p - q) * 10; }
int gl = 1;
int comma(void) {
  int a = (gl++, gl++, gl);
  return a;
}
char *esc = "\x41\102\0c\u00e9\377"
            "1";
wchar_t w[] = L"a\x1234\u00e9b";
int main(void) {
  int i;
  volatile int vi = 5;
  struct fl *pf = &fl2;
  hex("fl1", &fl1, 7);
  hex("fl2", &fl2, 9);
  hex("fl3", &fl3, 20);
  P(after);
  P(sizeof(struct fl));
  P(st);
  P(sizeof tent);
  P(x_inc.a[6]);
  P(sizeof u1 + sizeof u2);
  P(ca[2]);
  P(f_old('a', 2.5f, -3, 200));
  P(vla(10));
  P(big());
  P(sizeof(struct al));
  P(offsetof(struct al2, x));
  P(((ul)&a16) % 64);
  P(((ul)&aa) % 32);
  printf("%s\n", fnname());
  P(lab(0) + lab(1) * 2 + lab(2) * 3);
  for (i = 0; i < 5; i++) P(*ptrs[i]);
  P(diff);
  P(sz);
  P(deep(50000));
  P(cmpp(ext, ext + 2));
  P(comma());
  hex("esc", esc, 9);
  for (i = 0; i < 5; i++) P(w[i]);
  if ((i = setjmp(jb)) < 3) longjmp(jb, i + 1);
  P(i);
  {
    int x = 5;
    int y = x++ + (x = 7);
    P(x);
    P(vi++ + vi);
    int z[5] = {0};
    i = 2;
    z[i] = i++;
    P(i);
  }
  {
    long double q = 1;
    struct al k = {1, 2};
    q += k.l;
    printf("%Lg\n", q);
    char al16 __attribute__((aligned(16)));
    long double lx;
    P(((ul)&al16) % 16);
    P(((ul)&lx) % 16);
  }
  {
    ul n = 0x100000000;
    char *p = 0;
    p += n;
    P((ul)p);
    p = (char *)5 - n;
    P((ul)p);
    int k = -1;
    int *ip = ext + 2;
    P(ip[k]);
    unsigned uk = 1;
    P(ip[-(int)uk]);
    ip = ext + 1;
    P(ip[-1]);
    P(*(ip + (short)-1));
    P(&ext[2] - &ext[0]);
    long long idx = 1;
    P(ext[idx]);
    P(idx[ext]);
    signed char ci = -1;
    P(ip[ci]);
  }
  {
    union {
      float f;
      unsigned u;
    } q;
    q.f = 1.5f;
    P(q.u);
    q.u ^= 0x80000000;
    printf("%g\n", q.f);
    union {
      double d;
      ul u;
    } r = {1.0};
    r.u++;
    printf("%.17g\n", r.d);
  }
  {
    int a = 1, b = 2;
    a ^= b ^= a ^= b;
    char s[] = "abc";
    s[1]++;
    printf("%s %d\n", s, (int)strlen(s));
    P(-5 / 2);
    P(-5 % 2);
    P(-5 >> 1);
    P(5u - 6 > 0);
    P((uc)~0);
    P(!!5);
    P(- -5);
    P(+(char)200);
  }
  return 0;
}
