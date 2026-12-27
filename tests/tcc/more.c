#include "t.h"
int v = 3, w = 9;
static int sv = 8;
static int f(void) {
  int v = 4;
  {
    extern int v;
    if (v != 3) return 1;
  }
  return v;
}
static int g(int w) {
  {
    extern int w;
    w++;
  }
  return w;
}
static int hh(void) {
  extern int late;
  return late;
}
int late = 6;
struct z0 {
  char x[0];
};
struct z1 {
  char x[1];
};
static int zz(int a, ...) {
  va_list ap;
  struct z0 z;
  struct z1 o;
  int r;
  va_start(ap, a);
  z = va_arg(ap, struct z0);
  o = va_arg(ap, struct z1);
  r = o.x[0];
  r = r * 10 + va_arg(ap, int);
  va_end(ap);
  return r;
}
static int zy(struct z0 a, int b, struct z0 c, int d) { return b * 10 + d; }
const long double cld(void) { return 1.0L + 0x1p-63L; }
volatile double cdd(void) { return 2.5; }
typedef const long double cl;
cl cl2(long double x) { return x * 3; }
typedef int fn(int);
int inc1(int x) { return x + 1; }
int dec1(int x) { return x - 1; }
fn *pick(int x) { return x ? inc1 : dec1; }
int one = 1, zero;
struct p {
  int x;
  int *q;
};
static int counter(void) {
  static int n;
  return ++n;
}
struct big {
  int a[100];
};
static struct big mk(int x) {
  struct big b;
  int i;
  for (i = 0; i < 100; i++) b.a[i] = x + i;
  return b;
}
static int sum(struct big b) {
  int i, s = 0;
  for (i = 0; i < 100; i++) s += b.a[i];
  return s;
}
static int goin(int x) {
  int r = 0;
  if (x) goto in;
  if (0) {
  in:
    r = 5;
  }
  while (0) { r += 100; }
  for (;;) {
    r++;
    if (r > 7) break;
    else continue;
    r = 50;
  }
  switch (x) {
    for (;;) {
    case 1: r += 10; break;
    }
  default: r += 1;
  }
  do {
    if (r) break;
    r = 99;
  } while (0);
  return r;
}
static int duff(int n) {
  int c = 0;
  switch (n % 4) {
  case 0: do { c++;
    case 3: c++;
    case 2: c++;
    case 1: c++;
    } while ((n -= 4) > 0);
  }
  return c;
}
int main(void) {
  P(f());
  P(g(5));
  P(w);
  P(hh());
  P(zz(1, (struct z0){}, (struct z1){{4}}, 7));
  {
    struct z0 z;
    P(zy(z, 3, z, 4));
  }
  printf("%.21Lg %g %.21Lg\n", cld(), cdd(), cl2(1.0L / 3));
  printf("%.21Lg %.21Lg %.17g %.9g\n", 0x1.fffffffffffffffep0L, 0xf.123456789abcdefp-3L, 0x1.8p1,
         0x1.0000011p0f);
  printf("%.17g %.17g\n", 0x1.00000000000008001p0, 0x123456789abcdef12345p0);
  printf("%.21Lg %.17g %.9g\n", 1.1L, 1.1, 1.1f);
  printf("%.17g %.9g\n", 1e-320, 1e-44f);
  printf("%d\n", 1.0000000596046448f == 1.0000001f);
  P((one ? inc1 : dec1)(5));
  P((zero ? inc1 : dec1)(5));
  P(pick(1)(1));
  P((*pick(0))(1));
  P((one ? inc1 : 0)(7));
  {
    fn *u = zero ? inc1 : (fn *)0;
    P(!u);
  }
  {
    int arr[3] = {1, 2, 3}, *q = arr + 1;
    int *r = one ? arr : q;
    P(*r);
    P(*(zero ? arr : q));
    P(sizeof(one ? arr : q));
    struct p s = {1, arr}, t = {2, q};
    P((one ? s : t).x);
    P(*(zero ? &s : &t)->q);
    P((one ? s : t).q[2]);
  }
  P(counter() + counter() * 10);
  {
    struct big x = mk(1);
    P(sum(x));
    P(sum(mk(5)));
    P(mk(3).a[7]);
    struct big y[2];
    y[1] = x;
    y[0] = y[1] = mk(2);
    P(y[0].a[5] + y[1].a[99]);
  }
  P(goin(0));
  P(goin(1));
  P(duff(4));
  P(duff(7));
  P(duff(1));
  {
    static const char *const names[] = {[2] = "two", [0] = "zero"};
    P(names[1] == 0);
    printf("%s %s\n", names[0], names[2]);
  }
  {
    int i = 0, a[4] = {0};
    a[i++] += 5;
    P(i);
    P(a[0]);
    a[++i] = a[0]++;
    P(a[2]);
    P(a[0]);
    int *p = a;
    *p++ = 7;
    P(p - a);
    P(*--p);
    (*p)--;
    P(*p);
    p[1] = p[0] = 3;
    P(a[1]);
  }
  hex("u8", "\u00e9\U0001F600\u20ac", 10);
  hex("L", L"\u00e9\U0001F600é", 16);
  P('ab');
  P(L'é');
  P('\x80');
  P("\x80"[0]);
  P("a"
    "\0"
    "b"[2]);
  P(sizeof "a\0b");
  P(sizeof(L"ab"
           L"c"));
  P(sizeof("ab"
           "\x1"
           "2"));
  {
    unsigned long u = 1;
    u <<= 40;
    u |= 1u << 31;
    P(u);
    int s = 33;
    P(1L << s);
    u = 1u << 31;
    P(u);
    u = 1 << 31;
    P(u);
    u = (unsigned)-1 + 1L;
    P(u);
    P((unsigned)-1 + 1);
    long l = -1;
    P(l < 1u);
    P((int)l < 1u);
    short h = -1;
    P(h < 1u);
    P(h == (us)h);
    uc x = 255, y = 1;
    P(x + y);
    P((uc)(x + y));
    P(~x);
    P(-x);
    P(x << 24);
    P((unsigned)x << 24);
    P(x >> 1);
    P(!x);
    P((char)x < 0);
  }
  {
    double z = 0.0, n = z / z;
    P(n == n);
    P(n != n);
    P(!(n < 1));
    P(!(n > 1));
    P(n < 1 || n >= 1);
    P(!n);
    if (n) P(1);
    P(n ? 5 : 6);
    P(n && 1);
    P(!(n == n) && !(n <= n));
    float fn = n;
    P(fn != fn);
    P(!(fn >= 0));
    long double ln = n;
    P(ln != ln);
    P(ln < 1);
    P(!(ln < 1));
    P(ln ? 1 : 0);
    P(z == -z);
    P((n > 1) + 1);
    P(1 - (n <= 1));
    P((n != n) * 3);
    P(!(!(n < 1)));
    int q = n >= 1;
    P(q);
    while (n < 1) {
      P(9);
      break;
    }
    P(1 / -z < 0);
  }
  return 0;
}
