/* Initial values: nested, partial, strings, addresses, static and local. */
int printf(const char *, ...);
static void show(const char *name, void *p, int n)
{
  unsigned char *b = p;
  printf("%s:", name);
  while (n--) printf(" %x", *b++);
  printf("\n");
}
#define SHOW(v) show(#v, &v, sizeof v)

struct point { short x, y; };
struct shape { char name[6]; struct point p[2]; union { int i; char c[8]; } u; long last; unsigned f : 3, g : 9; };
static int f(int x) { return x + 1; }
static int g(int x) { return x * 2; }

int a1[] = { 1, 2, 3, }, a2[5] = { 7 }, a3[2][3] = { { 1, 2, 3 }, { 4 } }, a4[][2] = { { 1 }, { 2, 3 }, { }, { 4, 5 } };
char s1[] = "hello", s2[8] = "abc", s3[3] = "xyz", s4[] = "br" "ace", s5[2][4] = { "ab", { 'c', 'd' } };
unsigned char s6[] = "\001\377\n\\\"";
struct shape sh[] = { { "one", { { 1, 2 }, { 3, 4 } }, { 5 }, 7 }, { "two", { { 1 } } },
  { "three", { { 0 }, { 0, 12 } }, { 6 }, -1 }, { } };
int number = 42, *address = &number, *inside = &a3[1][2], *after = a1 + 3;
char *text = "text", *part = "partial" + 3, **ptext = &text;
int (*functions[])(int) = { f, &g, 0 };
struct { struct shape *s; short *y; int (*f)(int); } deep = { &sh[1], &sh[2].p[1].y, g };
long distance = (char *)&((struct shape *)0)->last - (char *)0, big = -5, positive = 3000000000;
char fromlong = 0x141; unsigned long ul = -1;
enum { RED, GREEN = 5, BLUE, NEGATIVE = -3 } color = BLUE;
const char *const words[] = { "if", "else", 0 };
long mask = ~(1L << 40) & 0xFFFFFFFFFFF, chosen = sizeof(int) == 4 ? 11 : 22;

int main(int argc, char **argv)
{
  int i;
  int x1[4] = { argc, argc + 1 }, x2[2][2] = { { 1 }, { 0, argc } }, x3[] = { 5, 6, argc };
  char y1[10] = "ab", y2[] = "local", y3[4] = { 'q' }, y4[3] = "xyz";
  struct shape z1 = { "loc", { { argc, 2 } }, { argc + 4 }, 9 }, z2 = z1, z3 = { { 0 } };
  static int counter = 10; static char *names[] = { "first", "second" }; static struct point origin;
  struct point pt = { 0, argc }, two[2] = { pt, { 8, 9 } };
  SHOW(a1); SHOW(a2); SHOW(a3); SHOW(a4); SHOW(s1); SHOW(s2); SHOW(s3); SHOW(s4); SHOW(s5); SHOW(s6);
  for (i = 0; i < 4; i++) { printf("%s %d %d %d %d %ld\n", sh[i].name, sh[i].p[0].x, sh[i].p[0].y, sh[i].p[1].x,
    sh[i].p[1].y, sh[i].u.i, sh[i].last); }
  printf("%d %d %d %s %s %s %d\n", *address, *inside, after[-1], text, part, *ptext, **ptext);
  printf("%d %d %d\n", functions[0](5), (*functions[1])(5), functions[2] == 0);
  printf("%s %d %d\n", deep.s->name, *deep.y, deep.f(21));
  printf("%ld %ld %ld %d\n", distance, big, positive, fromlong);
  printf("%lx %d %s %lx %ld\n", ul, color, words[1], mask, chosen);
  SHOW(x1); SHOW(x2); SHOW(x3); SHOW(y1); SHOW(y2); SHOW(y3); SHOW(y4); SHOW(pt); SHOW(two); SHOW(origin);
  printf("%s %d %d %d %ld %d %s\n", z1.name, z1.p[0].x, z1.p[1].y, z2.u.i, z2.last, z3.p[1].x, names[1]);
  printf("%d\n", counter++); if (argc < 3 && counter < 13) return main(argc, argv);
  return counter;
}
