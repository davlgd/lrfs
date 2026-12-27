#include "t.h"
struct s {
  int a, b;
  char c[20];
};
struct s3 {
  char c[3];
};
struct s f(int x) {
  struct s r = {x, x + 1, "hello"};
  return r;
}
struct s gs = {7, 8, "g"};
__attribute__((weak)) extern int wk(void);
__attribute__((weak)) extern int wv;
__attribute__((weak)) int wd(void) { return 3; }
int one = 1, zero;
long lm1 = -1;
unsigned um1 = -1;
char ch = -3;
uc uch = 200;
short sh = -5;
static int side;
int se(int v) {
  side = side * 3 + v;
  return v;
}
int cc(char *p) { return *p ? 1 : 2; }
int main(void) {
  struct s a = {1, 2, "a"}, b = {3, 4, "b"}, c;
  struct s *p;
  c = one ? a : b;
  P(c.a);
  c = zero ? a : b;
  P(c.b);
  P((one ? a : b).b);
  P((zero ? f(5) : f(9)).b);
  P((a, b).a);
  P(f(3).c[1]);
  c = (se(1), f(4));
  P(c.a);
  printf("%s\n", (one ? f(1) : gs).c);
  p = &(*(one ? &a : &b));
  P(p->a);
  c = a = b;
  P(c.a + a.b);
  P(one ? -1 : 1u);
  P((one ? -1 : 1u) > 0);
  P((zero ? 1u : -1) / 2);
  P((one ? um1 : lm1));
  P(one ? ch : uch);
  P(one ? uch : ch);
  P(zero ? ch : sh);
  P(sizeof(one ? ch : ch));
  P(sizeof(1 ? 1 : 1.0));
  printf("%g %g\n", one ? 1 : 2.5, zero ? 1 : 2.5f);
  P((one ? 0 : lm1) == 0);
  P(one ? 1L << 40 : 3);
  P(zero ? 3 : 1L << 40);
  {
    ul u = one ? -1 : 0UL;
    printf("%lu\n", u);
    u = one ? um1 : 0L;
    printf("%lu\n", u);
  }
  {
    void *v = one ? (void *)&a : 0;
    P(v == &a);
    const char *q = one ? "x" : NULL;
    printf("%s\n", q);
    q = zero ? NULL : "yy";
    printf("%s\n", q);
  }
  P(!wk);
  P(wk == 0);
  P(wk ? 1 : 2);
  P(wk && 1);
  P((_Bool)wk);
  P(&wv != 0);
  {
    _Bool x = wk;
    P(x);
    x = &wv;
    P(x);
    int y = !&wv;
    P(y);
    if (wk) P(1);
    if (!wk) P(2);
    if (&wv) P(3);
    x = wd;
    P(x);
    P(wd && 1);
    P(!wd);
  }
  P(0 << (se(1) && se(0)));
  P(0 >> (se(1) || se(0)));
  P(-1 >> (zero || one));
  P((zero && one) * 0);
  P((one || zero) & 0);
  P((one && zero) % 1);
  P((one > 0) * 0);
  P((zero || one) | -1);
  P(0 * (zero || one));
  P(side);
  P(se(2) ?: 5);
  P(se(0) ?: 5);
  P((ch = 300) ? 1 : 2);
  P((ch = 256) ? 1 : 2);
  P((ch = 256) || 0);
  P(!(ch = 256));
  P((ch = 200) == 200);
  P((uch = -1) == 255);
  P((sh = 70000));
  P((ch = sh = 0x1ff));
  P((sh = ch = 0x1ff));
  P((uch += 10));
  P(uch++);
  P(ch-- < 0);
  P((uch = 255, ++uch));
  P((char)(sh = 0x180));
  P((long)(ch = 0x80));
  {
    double d = (ch = 0x181);
    printf("%g\n", d);
    d = (uch = 511);
    printf("%g\n", d);
  }
  {
    long l = (uc)(ch = -1);
    P(l);
    int t[3] = {1, 2, 3};
    uch = 1;
    P(t[(uc)(ch = 257)]);
    P(t[(ch = 258)]);
    while ((ch = 512)) {
      P(99);
      break;
    }
    if ((sh = 65536)) P(98);
    do { side++; } while ((uch = 256));
    switch ((ch = 257)) {
    case 1: P(97);
    }
    P(((ch = 256) ? 1 : 0) + ((sh = 1) ? 1 : 0));
    P((ch = 256) + 1);
    P(-(ch = 128));
    P(~(uch = 256));
    P((ch = 256) && one);
    P(one && (ch = 256));
  }
  P((one, 2) + 1);
  P((lm1, 1) ? 5 : 6);
  P(({
    int q = 5;
    q + 1;
  }));
  P(({
      struct s w = f(8);
      w;
    }).a);
  {
    int k = ({
      int j;
      for (j = 0; j < 5; j++)
        if (j == 3) break;
      j;
    });
    P(k);
  }
  P(one ? ({
    goto l1;
  l1:
    4;
  })
        : 5);
  P(zero && ({
      se(7);
      1;
    }));
  P(side);
  return 0;
}
