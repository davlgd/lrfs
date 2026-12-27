/* What our corrections of tcc change, and what they could break. See 05-libc/build. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Functions in the old style: the caller does not convert the arguments. */
static int bytes(a, b, c) char a; unsigned char b; signed char c; { return a * 1000000 + b * 1000 + c; }
static int shorts(a, b) short a; unsigned short b; { return a * 3 + b; }
static double floats(f, d, g) float f, g; double d; { return f * 100 + d * 10 + g; }
static int many(a, b, c, d, e, f, g, h) char a, b, c, d, e, f; unsigned char g; short h; { return g * 1000 + h + a + b + c + d + e + f; }
static int change(b) unsigned char b; { b += 10; return b; }

static int new_bytes(char a, unsigned char b, signed char c) { return a * 1000000 + b * 1000 + c; }
static long new_mixed(short a, long b, unsigned short c, _Bool d) { return a * b + c + d; }

/* The last argument is a condition: it is computed after the others are in place. */
struct large { long a[4]; };
static long after_large(struct large s, long double x, int last) { return s.a[0] + s.a[3] * 10 + (long)x * 100 + last; }
static long seventh(int a, int b, int c, int d, int e, int f, int last) { return a + b + c + d + e + f * 10 + last * 100; }
static double real_seventh(long double x, int a, int last) { return x * 100 + a * 10 + last; }

/* Unsigned numbers with ones above, or not, once they are cut to 32 bits. */
static unsigned cut(unsigned long x) { return x; }
static unsigned long widened(unsigned long x) { return (unsigned)x; }
static unsigned next(unsigned long x) { return x + 1; }

/* Old style, with a float: the parameter really is a float. */
static int is_tenth(f) float f; { return f == 0.1f; }
static int float_size(f) float f; { return sizeof f + sizeof(f + 1); }
static float stored(f) float f; { float *p = &f; *p += 1; return f; }
static double ten(a, b, c, d, e, f, g, h, i, j) float a, b, c, d, e, f, g, h, i, j;
{ return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8 + i * 9 + j * 10; }
static double old_mixed(a, f, c, d, x, g) int a; float f; char c; double d; long double x; float g;
{ return a + f * 10 + c * 100 + d * 1000 + x * 10000 + g * 100000; }

struct two { double x, y; };
static double after_real(double a, struct two s) { return a * 100 + s.x * 10 + s.y; }
static double after_reals(double a, double b, struct two s, float c) { return a * 1000 + b * 100 + s.x * 10 + s.y + c / 10; }
struct three { int a, b, c; };
static struct three made(int a) { struct three s; s.a = a; s.b = a + 1; s.c = a + 2; return s; }
/* The variable next to the place of the result, with an odd or an even number of others. */
static int beside(void) { int one = 1; return made(100).b + one * 1000; }
static int beside_two(void) { int one = 1, two = made(100).c; return one * 1000 + two; }
struct bits { int a : 5; unsigned b : 7; long c : 20; _Bool d : 1; };

static void arguments(void)
{
  long before[4], after[4];
  struct large large;
  struct two s, t;
  int i, a, b;

  memset(before, 1, sizeof before);
  memset(after, 2, sizeof after);
  for (i = 0; i < 4; i++) large.a[i] = i + 1;
  for (i = 0; i < 1000; i++) {          /* a stack that moves a little each time ends far away */
    a = i & 1;
    b = i & 2;
    if (i < 4) {
      printf("%ld %ld", after_large(large, 5, a || b), after_large(large, 5, a && b));
      printf(" %ld %ld", seventh(1, 2, 3, 4, 5, 6, a || b), seventh(1, 2, 3, 4, 5, 6, !(a && b)));
      printf(" %g %g\n", real_seventh(2.5L, 3, a || b), real_seventh(2.5L, 3, a && b));
      printf("%.1Lf %d %d\n", 1.5L, a, a || b);
      printf("%d %d %d\n", 0 << (a || b), 0 >> (a && b), -1 >> (a || b));
    } else after_large(large, 5, a || b);
  }
  for (i = 0; i < 4; i++) if (before[i] != before[0] || after[i] != after[0]) printf("damaged\n");

  printf("%d %d\n", beside(), beside_two());
  s.x = 2; s.y = 3;
  t.x = 7; t.y = 8;
  printf("%g %g\n", after_real(1, s), after_reals(4, 5, s, 6));
  printf("%g %g\n", (1 ? s : t).y, (0 ? s : t).x);
  s = 1 ? t : s;
  printf("%g %g\n", s.x, s.y);
}

static void conversions(void)
{
  static int constant = -3.5;
  static short small = -300.7;
  static long wide = -1e10;
  unsigned long x = 0xfffffff0fffffff5UL, y = 0x180000003UL;
  unsigned long table[4];
  long double large = 9007199254740993.0L, low = -4611686018427390293.0L;
  double zero = 0, no = zero / zero, real = 1e19;
  struct bits bits;
  unsigned char byte;
  signed char letter;
  short number;
  int i;

  for (i = 0; i < 4; i++) table[i] = i * 11;
  printf("%lx %lx %x %lx\n", (unsigned long)(unsigned)x, widened(x), cut(x), (long)cut(x) + 1);
  printf("%lu %d %lu\n", (unsigned)y % 7UL, (unsigned)y < 5UL, table[(unsigned)y & 3]);
  printf("%lu %lu\n", table[(unsigned)(y - 1)&3], *(table + (unsigned)0x100000002UL));
  printf("%.0f %.0f %.0Lf\n", (double)(unsigned)x, (float)(unsigned)x, (long double)(unsigned)x);
  printf("%lx %lx %lu %d\n", (unsigned long)(unsigned)(x + 1), next(x) + 1UL, (unsigned)(y + 1) % 7UL, (unsigned)(y + 1) < 5UL);
  printf("%.0f %.0f %.0Lf\n", (double)(unsigned)(x + 1), (float)next(x), (long double)next(x));
  printf("%lu %lu\n", (unsigned long)real, (unsigned long)(float)real + (unsigned)x % 10UL);

  printf("%ld %ld %ld\n", (long)large, (long)low, (long)(low / 2));
  printf("%.0Lf %.0Lf\n", strtold("9007199254740993", 0), powl(3, 35));

  printf("%d %d %ld", constant, small, wide);
  printf(" %d %ld %d %d %d\n", (int)-3.5, (long)-1e10, (int)-7.9L, (short)-2.5f, (signed char)-100.9);
  printf("%d %ld %lu\n", (int)-0.9, (long)-9223372036854775808.0, (unsigned long)1.8e19);

  printf("%d%d%d%d%d%d\n", !(no < 1), !(no >= 1), !(no == 1), !(no != 1), !(1 > no), !!(1 > no));
  if (!(no < 1)) printf("not below");
  if (!(no >= 1) && !(1 <= no)) printf(", nor above\n");
  for (i = 0; i < 3 && !(no > i); i++) ;
  printf("%d\n", i);

  bits.a = -2.5;
  bits.b = 100.75f;
  bits.c = -400000.9L;
  bits.d = 0.25;
  printf("%d %d %ld %d\n", bits.a, bits.b, (long)bits.c, bits.d);
  bits.b += 1.5;
  printf("%d\n", bits.b);

  /* the value of an assignment has the type of its left side */
  printf("%d %d %d\n", (byte = 256) ? 1 : 2, (letter = 65536) ? 1 : 2, (number = 65536) ? 1 : 2);
  switch (byte = 257) {
    case 1: puts("one"); break;
    default: puts("other");
  }
  printf("%d %d %d\n", byte = 300, letter = 200, number = 40000);
  if ((byte = 512) || (number = 131072)) puts("wrong");
}

static int by_number(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

int main(void)
{
  int (*function[4])(const char *, const char *);
  void (*sort)(void *, size_t, size_t, int (*)(const void *, const void *)) = qsort;
  int list[5] = { 5, -3, 9, 0, 1 }, i;
  char minus = -1;
  double x = 48.5, y = -3;

  printf("%d %d\n", bytes(minus, minus, minus), bytes(300, 300, 300));
  printf("%d %d\n", shorts(-1, -1), shorts(70000, 70000));
  printf("%g %g\n", floats(1.5, 2.5, 3.5), floats((float)x, y, (float)y));
  printf("%d\n", many(1, 2, 3, 4, 5, 6, -1, 65535));
  printf("%d %d\n", change(250), change(-1));
  printf("%d %ld\n", new_bytes(-1, -1, -1), new_mixed(-2, 3000000000L, -1, 5));

  /* addresses of functions of the library, in variables */
  function[0] = strcmp;
  function[1] = strcoll;
  function[2] = strcasecmp;
  function[3] = strcmp;
  for (i = 0; i < 4; i++) printf("%d", function[i]("a", "a"));
  sort(list, 5, sizeof *list, by_number);
  for (i = 0; i < 5; i++) printf(" %d", list[i]);
  printf("\n%d\n", function[0] == function[3]);

  /* two long doubles made from doubles, in one call */
  printf("%.3Lf %.3Lf\n", atan2l(x, y), fmodl(x, y));
  printf("%.3Lf\n", powl(x, -y) + atan2l(-x, x + y));

  printf("%d %d %d\n", is_tenth(0.1f), is_tenth(0.1), float_size(1.0));
  printf("%g %g\n", stored(1.5), ten(1., 2., 3., 4., 5., 6., 7., 8., 9., 10.));
  printf("%g\n", old_mixed(1, 2.5, 3, 4.5, 5.5L, 6.25));
  arguments();
  conversions();
  return 0;
}
