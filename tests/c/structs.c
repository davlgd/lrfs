/* Layout and copies of structs and unions, bit-fields. */
int printf(const char *, ...);
#define offsetof(t, m) ((unsigned long)&((t *)0)->m)

struct a { char c; short s; char d; int i; char e; long l; char f; };
struct b { char c; double d; float f; long double x; char z; };
struct c { char s[3]; };
struct d { struct c x[3]; short y; union { char c; long l; struct { int p, q; }; }; int last; };
union u { char c[5]; int i; struct c x; };

struct f1 { int a : 3, b : 5; unsigned c : 7; char d : 4; char e : 5; long g : 33; int h : 31; };
struct f2 { char x; int a : 9; short b : 5; unsigned char c : 8, d : 1; long l; };
struct f3 { unsigned a : 32; long b : 40; unsigned long c : 64; int d : 1; };
struct f4 { short a : 9; int b : 20; char c; int d : 24; };
struct f5 { int w : 5; int x : 6; } ;
union f6 { int a : 5; unsigned b : 9; char c; };

static void bytes(const char *name, void *p, int n, int align)
{
  unsigned char *b = p;
  int i;
  printf("%s %d %d:", name, n, align);
  for (i = 0; i < n; i++) printf(" %x", b[i]);
  printf("\n");
}
#define ALIGN(t) offsetof(struct { char c; t x; }, x)
#define DUMP(v, align) bytes(#v, &v, sizeof v, align)
static void clear(void *p, int n) { char *b = p; while (n) b[--n] = 0; }

/* structs and unions written there, without a name: their members are ours */
typedef struct { int a; } T;
struct g1 { struct { int a; }; int b; };
struct g2 { struct { int a; } const; union { T t; long l; struct { char c, d; }; }; int b; };

struct pair { int x, y; };
struct big { long v[5]; char name[7]; };
struct tiny { char c; };
struct pair swap(int x, int y);                /* it can be declared, but not called */
void grow(struct big *to, struct big *from, int by, struct tiny *t) { int i; struct big b = *from; for (i = 0; i < 5; i++) b.v[i] += by; b.name[0] = t->c; *to = b; }
long total(struct big *b) { long s = 0; int i; for (i = 0; i < 5; i++) s += b->v[i]; return s; }
struct list { struct list *next; int v; };

int main(void)
{
  struct f1 f1; struct f2 f2; struct f3 f3; struct f4 f4; struct f5 f5; union f6 f6;
  struct pair p = { 1, 2 }, q, *pp = &p, array[3];
  struct big b = { { 1, 2, 3, 4, 5 }, "abc" }, b2;
  struct tiny t = { 'x' }, t2 = t;
  struct list l3 = { 0, 3 }, l2 = { &l3, 2 }, l1 = { &l2, 1 }, *l;
  struct { int a; struct pair in[2]; } n = { 5, { { 6, 7 }, { 8, 9 } } }, m;
  int i;
  printf("%lu %lu %lu %lu %lu %lu %lu\n", sizeof(struct a), offsetof(struct a, s), offsetof(struct a, d),
    offsetof(struct a, i), offsetof(struct a, e), offsetof(struct a, l), offsetof(struct a, f));
  printf("%lu %lu %lu %lu %lu\n", sizeof(struct b), offsetof(struct b, d), offsetof(struct b, f),
    offsetof(struct b, x), offsetof(struct b, z));
  printf("%lu %lu %lu %lu %lu %lu\n", sizeof(struct d), offsetof(struct d, x[2]), offsetof(struct d, y),
    offsetof(struct d, l), offsetof(struct d, q), offsetof(struct d, last));
  printf("%lu %lu %lu\n", sizeof(union u), sizeof(struct c), ALIGN(union u));
  printf("%lu %lu %lu %lu ", sizeof(struct g1), offsetof(struct g1, b), sizeof(struct g2), offsetof(struct g2, b));
  printf("%lu %lu\n", offsetof(struct g2, t), offsetof(struct g2, d));
  clear(&f1, sizeof f1); clear(&f2, sizeof f2); clear(&f3, sizeof f3); clear(&f4, sizeof f4);
  clear(&f5, sizeof f5); clear(&f6, sizeof f6);
  f1.a = -1; f1.b = 9; f1.c = 100; f1.d = -3; f1.e = 11; f1.g = -5000000000; f1.h = 123456789; DUMP(f1, ALIGN(struct f1));
  printf("%d %d %d %d %d %ld %d\n", f1.a, f1.b, f1.c, f1.d, f1.e, (long)f1.g, f1.h);
  f2.x = 1; f2.a = -200; f2.b = 15; f2.c = 0xAB; f2.d = 1; f2.l = -1; DUMP(f2, ALIGN(struct f2));
  printf("%d %d %d %d\n", f2.a, f2.b, f2.c, f2.d);
  f3.a = -2; f3.b = 0x1234567890; f3.c = -3; f3.d = 1; DUMP(f3, ALIGN(struct f3));
  printf("%u %ld %lu %d\n", f3.a, (long)f3.b, (unsigned long)f3.c, f3.d);
  f4.a = 255; f4.b = -77777; f4.c = 9; f4.d = 7654321; DUMP(f4, ALIGN(struct f4));
  f5.w = -9; f5.x = 33; DUMP(f5, ALIGN(struct f5)); f6.b = 300; DUMP(f6, ALIGN(union f6)); printf("%d %d\n", f6.a, f6.c);
  printf("%d ", f1.a += 3); printf("%d ", f1.b++); printf("%d\n", --f1.c); printf("%d %d %d\n", f1.a, f1.b, f1.c);
  f1.c *= 5; f1.b <<= 1; f1.a = f1.b = 7; printf("%d %d %d\n", f1.a, f1.b, f1.c); DUMP(f1, 0);
  printf("%d ", (f1.a = 5)); printf("%d\n", f1.c - 200 < 0);
  { struct { unsigned long a : 1, b : 32; } n; n.a = n.b = 1;       /* small bit-fields become int, wherever they are */
    printf("%d %d %d %d", -1 < n.a, -1 < (0, n.a), -1 < (n.a = 1), -1 < n.a++); n.a = 1;
    printf(" %d %d %d %d\n", -1 < (unsigned long)n.a, -1 < (unsigned long)(0, n.a), -1 < n.b, -1 < (n.a ? n.a : n.b)); }
  q = *pp; q.x += 8; printf("%d %d %d %d\n", p.x, p.y, q.x, q.y);
  i = 1; p = i ? q : p; (i ? pp : &q)->y = 6; printf("%d %d %d\n", p.x, p.y, q.y);
  array[2] = array[1] = p; i = 1, array[i] = q; array[0] = i ? p : q;
  for (i = 0; i < 3; i++) printf("%d/%d ", array[i].x, array[i].y); printf("\n");
  t2.c++; grow(&b2, &b, 10, &t2); printf("%ld %ld %s %s %c\n", total(&b), total(&b2), b.name, b2.name, t.c);
  for (l = &l1; l; l = l->next) printf("%d ", l->v); printf("%d\n", l1.next->next->v);
  m = n; m.in[1].y = 1; printf("%d %d %d\n", n.in[1].y, m.in[1].y, m.in[0].x);
  { struct local { char a; } inner; struct local *z = (struct local *)&inner; z->a = 3; printf("%lu %d\n", sizeof inner, z->a); }
  return 3;
}
