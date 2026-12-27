#include "t.h"
#pragma pack(push, 1)
struct p1 {
  unsigned f0 : 18;
};
struct p2 {
  unsigned a : 5;
  unsigned long b : 37;
  char c;
};
struct p3 {
  char c;
  unsigned long b : 63;
  unsigned d : 1;
  short s;
};
struct p5 {
  short a : 9, b : 9, c : 9;
};
#pragma pack(pop)
struct a {
  unsigned type : 8;
  unsigned char flags;
  int x;
};
struct b {
  unsigned type : 8, key : 8;
  unsigned char flags;
  _Bool c : 1, d : 1;
  unsigned where;
  void *p;
};
struct c {
  unsigned p : 4, q : 4, r : 9;
  long z;
};
struct d {
  long l;
  unsigned p : 3, q : 7;
  char tail;
};
struct e {
  char n;
  struct b in;
  int last;
};
struct f {
  int a;
  unsigned long x : 40, y : 24, z : 33;
  char c;
};
struct g {
  unsigned a : 1;
  unsigned : 0;
  unsigned b : 2;
  int : 5;
  unsigned c : 7;
};
union un {
  unsigned a : 3;
  long l;
  struct c c;
};
#define T(name, type, ...)                                                                         \
  static void name(void) {                                                                         \
    char g1[16];                                                                                   \
    type v = __VA_ARGS__;                                                                          \
    char g2[16];                                                                                   \
    static type s = __VA_ARGS__;                                                                   \
    hex(#name, &v, sizeof v);                                                                      \
    hex("static", &s, sizeof s);                                                                   \
  }
T(a0, struct a, {0})
T(a1, struct a, {1}) T(b0, struct b, {0}) T(b1, struct b, {1}) T(b2, struct b, {1, 2})
    T(b3, struct b, {1, 2, 3, 1}) T(b4, struct b, {.d = 1}) T(b5, struct b, {.d = 1, .type = 3})
        T(c0, struct c, {0}) T(c1, struct c, {.r = 3}) T(d1, struct d, {1, 1})
            T(d2, struct d, {.q = 1}) T(e1, struct e, {1, {.d = 1}, 2}) T(f0, struct f, {0})
                T(f1, struct f, {1, 2}) T(f2, struct f, {.y = 1}) T(f3, struct f, {.z = -1})
                    T(g0, struct g, {1}) T(g1, struct g, {.b = 1}) T(g2, struct g, {1, 2, 3})
                        T(un0, union un, {1}) T(un1, union un, {.c = {1}}) T(pb, struct p2, {1})
                            T(pc, struct p2, {1, 2}) T(pd, struct p2, {.c = 3})
                                T(pe, struct p3, {1, -1}) T(pf, struct p3, {1, 2, 1, 4})
                                    T(ph, struct p5, {1})
                                        T(pj, struct p5, {.b = -1}) static void arr(void) {
  struct p1 v[3] = {{1}, {2}};
  struct p5 w[2] = {[1] = {.b = 3}};
  struct b x[2] = {{1}, {.c = 1}};
  hex("v", v, sizeof v);
  hex("w", w, sizeof w);
  hex("x", x, sizeof x);
}
int main(void) {
#define D(f)                                                                                       \
  dirty();                                                                                         \
  f();
  D(a0)
  D(a1) D(b0) D(b1) D(b2) D(b3) D(b4) D(b5) D(c0) D(c1) D(d1) D(d2) D(e1) D(f0) D(f1) D(f2) D(f3)
      D(g0) D(g1) D(g2) D(un0) D(un1) D(pb) D(pc) D(pd) D(pe) D(pf) D(ph) D(pj) D(arr) return 0;
}
