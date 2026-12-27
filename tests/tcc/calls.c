#include "t.h"
struct i1 {
  char c;
};
struct i3 {
  char c[3];
};
struct i5 {
  char c[5];
};
struct i8 {
  int a, b;
};
struct i12 {
  int a, b, c;
};
struct i16 {
  long a, b;
};
struct i24 {
  long a, b, c;
};
struct f4 {
  float a;
};
struct f8 {
  float a, b;
};
struct f12 {
  float a, b, c;
};
struct f16 {
  float a, b, c, d;
};
struct d8 {
  double a;
};
struct d16 {
  double a, b;
};
struct d24 {
  double a, b, c;
};
struct m1 {
  double a;
  int b;
};
struct m2 {
  int a;
  double b;
};
struct m3 {
  float a;
  int b;
};
struct m4 {
  char c;
  float f;
  double d;
};
struct ld {
  long double a;
};
struct ldi {
  long double a;
  int b;
};
struct em {};
union un {
  double d;
  long l;
  char c[12];
};
#define R(T, name, ...)                                                                            \
  struct T r##T(int k) {                                                                           \
    struct T v = {__VA_ARGS__};                                                                    \
    return v;                                                                                      \
  }
R(i1, a, 1)
R(i3, a, {1, 2, 3}) R(i5, a, {1, 2, 3, 4, 5}) R(i8, a, 1, 2) R(i12, a, 1, 2, 3) R(i16, a, 1, 2)
    R(i24, a, 1, 2, 3) R(f4, a, 1) R(f8, a, 1, 2) R(f12, a, 1, 2, 3) R(f16, a, 1, 2, 3, 4)
        R(d8, a, 1) R(d16, a, 1, 2) R(d24, a, 1, 2, 3) R(m1, a, 1, 2) R(m2, a, 1, 2) R(m3, a, 1, 2)
            R(m4, a, 1, 2, 3) R(ld, a, 1)
                R(ldi, a, 1, 2) void h(int a, struct i16 s, long b, struct d16 t, int c,
                                       struct i16 u, int d, struct i24 v, struct i12 w, double e,
                                       struct f12 x, struct f16 y, struct m1 z, int f,
                                       long double g, struct ld l, char i) {
  printf("%d %ld %ld %ld %g %g %d %ld %ld %d %ld %ld %ld %d %d %d %g %g %g %g %g %g %g %g %g %d %d "
         "%Lg %Lg %d\n",
         a, s.a, s.b, b, t.a, t.b, c, u.a, u.b, d, v.a, v.b, v.c, w.a, w.b, w.c, e, x.a, x.b, x.c,
         y.a, y.b, y.c, y.d, z.a, z.b, f, g, l.a, i);
}
void h2(double a, double b, double c, double d, double e, double f, double g, struct d16 s,
        double i, struct d8 j, float k, struct f8 l) {
  printf("%g %g %g %g %g %g %g %g %g %g %g %g %g %g\n", a, b, c, d, e, f, g, s.a, s.b, i, j.a, k,
         l.a, l.b);
}
void h3(int a, int b, int c, int d, int e, struct i16 s, int f, struct i3 g, struct i5 i, char j,
        short k, _Bool l, float m) {
  printf("%d %d %d %d %d %ld %ld %d %d %d %d %d %d %d %d %g\n", a, b, c, d, e, s.a, s.b, f, g.c[0],
         g.c[2], i.c[0], i.c[4], j, k, l, m);
}
struct i24 big(struct i24 a, int k, ...) {
  va_list ap;
  struct i24 r = a;
  va_start(ap, k);
  r.a += va_arg(ap, int);
  r.b += va_arg(ap, long);
  r.c += va_arg(ap, struct i16).b;
  r.a += va_arg(ap, double);
  va_end(ap);
  return r;
}
struct i24 (*pbig)(struct i24, int, ...) = big;
struct i16 (*pf[2])(int) = {ri16, ri16};
void va(const char *f, ...) {
  va_list ap, aq;
  char first = *f;
  va_start(ap, f);
  va_copy(aq, ap);
  for (; *f; f++) switch (*f) {
    case 'i': printf("i%d ", va_arg(ap, int)); break;
    case 'l': printf("l%ld ", va_arg(ap, long)); break;
    case 'd': printf("d%g ", va_arg(ap, double)); break;
    case 'L': printf("L%Lg ", va_arg(ap, long double)); break;
    case 'p': printf("p%s ", va_arg(ap, char *)); break;
    case '1': {
      struct i1 s = va_arg(ap, struct i1);
      printf("i1:%d ", s.c);
      break;
    }
    case '3': {
      struct i3 s = va_arg(ap, struct i3);
      printf("i3:%d,%d ", s.c[0], s.c[2]);
      break;
    }
    case '8': {
      struct i8 s = va_arg(ap, struct i8);
      printf("i8:%d,%d ", s.a, s.b);
      break;
    }
    case 'c': {
      struct i12 s = va_arg(ap, struct i12);
      printf("i12:%d,%d,%d ", s.a, s.b, s.c);
      break;
    }
    case 'q': {
      struct i16 s = va_arg(ap, struct i16);
      printf("i16:%ld,%ld ", s.a, s.b);
      break;
    }
    case 'b': {
      struct i24 s = va_arg(ap, struct i24);
      printf("i24:%ld,%ld,%ld ", s.a, s.b, s.c);
      break;
    }
    case 'f': {
      struct f8 s = va_arg(ap, struct f8);
      printf("f8:%g,%g ", s.a, s.b);
      break;
    }
    case 'g': {
      struct f12 s = va_arg(ap, struct f12);
      printf("f12:%g,%g,%g ", s.a, s.b, s.c);
      break;
    }
    case 'D': {
      struct d16 s = va_arg(ap, struct d16);
      printf("d16:%g,%g ", s.a, s.b);
      break;
    }
    case 'E': {
      struct d8 s = va_arg(ap, struct d8);
      printf("d8:%g ", s.a);
      break;
    }
    case 'T': {
      struct d24 s = va_arg(ap, struct d24);
      printf("d24:%g,%g,%g ", s.a, s.b, s.c);
      break;
    }
    case 'm': {
      struct m1 s = va_arg(ap, struct m1);
      printf("m1:%g,%d ", s.a, s.b);
      break;
    }
    case 'n': {
      struct m2 s = va_arg(ap, struct m2);
      printf("m2:%d,%g ", s.a, s.b);
      break;
    }
    case 'o': {
      struct m3 s = va_arg(ap, struct m3);
      printf("m3:%g,%d ", s.a, s.b);
      break;
    }
    case 'x': {
      struct ld s = va_arg(ap, struct ld);
      printf("ld:%Lg ", s.a);
      break;
    }
    case 'y': {
      struct ldi s = va_arg(ap, struct ldi);
      printf("ldi:%Lg,%d ", s.a, s.b);
      break;
    }
    case 'e': {
      struct em s = va_arg(ap, struct em);
      printf("em ");
      break;
    }
    case 'u': {
      union un s = va_arg(ap, union un);
      printf("un:%ld ", s.l);
      break;
    }
    }
  printf("| %ld\n", first == 'l' ? va_arg(aq, long) : first == 'i' ? va_arg(aq, int) : 0L);
  va_end(ap);
  va_end(aq);
}
int main(void) {
  struct i1 a1 = {1};
  struct i3 a3 = {{1, 2, 3}};
  struct i5 a5 = {{1, 2, 3, 4, 5}};
  struct i8 a8 = {1, 2};
  struct i12 a12 = {1, 2, 3};
  struct i16 a16 = {1, 2};
  struct i24 a24 = {1, 2, 3};
  struct f8 f8 = {1, 2};
  struct f12 f12 = {1, 2, 3};
  struct f16 f16 = {1, 2, 3, 4};
  struct d8 d8 = {1};
  struct d16 d16 = {1, 2};
  struct d24 d24 = {1, 2, 3};
  struct m1 m1 = {1, 2};
  struct m2 m2 = {1, 2};
  struct m3 m3 = {1, 2};
  struct ld ld = {1};
  struct ldi ldi = {1, 2};
  struct em em;
  union un un;
  un.l = 77;
  printf("%d %d %d %d %d %ld %ld %g %g %g %g %g %g %g %d %g %d %g %Lg %Lg\n", ri1(0).c, ri3(0).c[2],
         ri5(0).c[4], ri8(0).b, ri12(0).c, ri16(0).b, ri24(0).c, rf4(0).a, rf8(0).b, rf12(0).c,
         rf16(0).d, rd8(0).a, rd16(0).b, rd24(0).c, rm1(0).b, rm2(0).b, rm3(0).b, rm4(0).d,
         rld(0).a, rldi(0).a);
  h(1, a16, 2, d16, 3, a16, 4, a24, a12, 5, f12, f16, m1, 6, 7, ld, 8);
  h2(1, 2, 3, 4, 5, 6, 7, d16, 8, d8, 9, f8);
  h3(1, 2, 3, 4, 5, a16, 6, a3, a5, -7, -8, 1, 9);
  h(rand() ? 1 : 0, ri16(0), 2, rd16(0), 3, pf[1](0), 4, ri24(0), ri12(1), 5, rf12(0), rf16(0),
    rm1(0), 6, 7, rld(0), 1 && 2);
  {
    struct i24 r = big(a24, 1, 10, 20L, a16, 30.0);
    printf("%ld %ld %ld\n", r.a, r.b, r.c);
    r = pbig(big(a24, 1, 10, 20L, a16, 30.0), 1, 1, 1L, a16, 1.0);
    printf("%ld %ld %ld\n", r.a, r.b, r.c);
  }
  va("il", 5, 6L);
  va("ildLp", 1, 2L, 3.0, 4.0L, "s");
  va("138cqb", a1, a3, a8, a12, a16, a24);
  va("iiiiqqii", 1, 2, 3, 4, a16, a16, 5, 6);
  va("iiiicii", 1, 2, 3, 4, a12, 5, 6);
  va("iiiiiqi", 1, 2, 3, 4, 5, a16, 6);
  va("fgDET", f8, f12, d16, d8, d24);
  va("DDDDDDd", d16, d16, d16, d16, d16, d16, 5.0);
  va("dddddddDd", 1., 2., 3., 4., 5., 6., 7., d16, 8.);
  va("mnoxyeu", m1, m2, m3, ld, ldi, em, un);
  va("iLiLxiy", 1, 2.0L, 3, 4.0L, ld, 5, ldi);
  va("iiiiiiiiLi", 1, 2, 3, 4, 5, 6, 7, 8, 9.0L, 10);
  va("iiiiiiiLi", 1, 2, 3, 4, 5, 6, 7, 9.0L, 10);
  va("mmmmm", m1, m1, m1, m1, m1);
  va("iimmmm", 1, 2, m1, m1, m1, m1);
  return 0;
}
