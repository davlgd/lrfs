/* Legal but unusual C: scopes, declarations, operators, long expressions. */
int printf(const char *, ...);
typedef struct T T; struct T { T *self; int T; }; typedef int A[3], *P, F(int); typedef enum { X, Y } E;
F twice; int twice(int x) { return 2 * x; } unsigned long int long ull = 1; int short unsigned su = 65535; char const *const cs = "c";
static const struct { const char *n; int v; } t[] = { { "a", 1 }, { "b", 2 } };
struct opaque; struct opaque *o; int proto(int), (parens)(int (x)), array[sizeof(A) / sizeof(int)]; int proto(int a) { return a; }
int parens(int x) { return x + 1; } void nothing(void) { return; } void also(void) { nothing(); }
static inline int in(register int a) { auto int b = a; return b; } typedef enum E2 { M = 3, N = M * 2, O } E2; E2 e2 = O;
union un { int i; float f; }; unsigned char high = '\351'; int hi = '\351';
int noreturn_value(int x) { if (x) return 4; return 0; } struct { int only; } unnamed; long l1 = 1l, l2 = 2LL; struct T forward;
int main(void)
{
  T v; A a = { 1, 2, 3 }; P p = a; F *f = twice; E e = Y; int i = 0, n; unsigned u;
  v.self = &v; v.T = 9; { int T = 3; typedef char A; A c = 'x'; printf("%d %d %c %lu\n", v.self->self->T, T, c, sizeof(A)); }
  printf("%d %d %d %d %d\n", f(4), p[2], e, parens(1), proto(8)); printf("%lu %d %d %d\n", ull, su, high, hi); also();
  i = 5; n = -i--; printf("%d %d %d\n", n, i, - -i); printf("%d\n", i+++4);
  printf("%d %d %d\n", 1 + 2 * 3 - 4 / 2 % 3, 1 | 2 ^ 3 & 4, 1 << 2 + 1); printf("%d %d\n", 5 > 4 > 3, 1 == 1 != 0); printf("%d\n", ~0 & 0xF0 | !0 << 3);
  n = (i = 3, i + 4); printf("%d %d\n", n, i); u = 3; printf("%d %d\n", u - 4 > 0, (int)u - 4 > 0); printf("%lu\n", sizeof(i = 100)); printf("%d\n", i);
  printf("%s %d %d\n", t[1].n, t[1].v, (int)(sizeof t / sizeof t[0])); printf("%c%c\n", "xyz"[1], *("abc" + 2));
  printf("%d\n", ((((((((((1+2)*3)-4)/5)+6)*7)-8)%9)+10)*(11-(12-(13-(14-(15-(16-(17-18))))))))); printf("%d %d\n", (int)(char)(short)-300, N + e2);
  { E2 low = 0; E minus = X; printf("%d %d %d\n", low - 4 < 0, minus - 1 > 0, M - 4 < 0); }     /* enums are unsigned, their constants are not */
  { union un un; un.f = 1; printf("%x %d\n", un.i, in(6)); }
  { int x = 1, y = x + 1, z[2] = { x, y }; x ^= y; y ^= x; x ^= y; printf("%d %d %d\n", z[1], y, sizeof z / sizeof *z == 2); } return noreturn_value(1);
}
