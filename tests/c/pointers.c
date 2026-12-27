/* Pointers, arrays of several dimensions, function pointers, complex declarations. */
int printf(const char *, ...);
typedef unsigned long size;
typedef int (*operation)(int, int);
static int add(int a, int b) { return a + b; }
static int sub(int a, int b) { return a - b; }
static operation pick(int c) { return c == '+' ? add : sub; }
static int (*(*picker)(int))(int, int) = pick;
static int apply(int f(int, int), int a, int b) { return (*f)(a, b) + f(a, b) + (**f)(a, b); }
static int sum(int m[][3], int rows) { int i, j, s = 0; for (i = 0; i < rows; i++) for (j = 0; j < 3; j++) s = s * 3 + m[i][j]; return s; }
static char *skip(char *s) { while (*s && *s != ' ') s++; return s; }
extern int later[3]; int first(void) { return later[1]; } int later[3] = { 1, 2, 3 };
static int cube[2][3][4];
/* arrays with a size known when they are reached */
static long several(int n)
{
  char a[n + n % 7], b[100]; short c[2 * n]; long d[n][3]; char e[n][sizeof(int)]; int i;
  for (i = 0; i < n; i++) { a[i] = c[i] = c[n + i] = i; d[i][0] = d[i][2] = -i; }
  e[n - 1][3] = 2; b[99] = e[n - 1][3] + sizeof e[0] - 5; if (n > 1) b[99] += several(n - 1);
  return a[n - 1] * 1000 + c[2 * n - 1] * 100 + d[n - 1][2] * 10 + d[n / 2][0] + b[99];
}
/* an array of pointers to functions, with such a size in their parameters: its size is 8 */
static int empty(int n)
{
  int (*p[8])(int a[n]); int (*q[8])(int a[n]); int i, count = 0;
  for (i = 0; i < 8; i++) p[i] = 0;
  for (i = 0; i < 8; i++) q[i] = 0;
  for (i = 0; i < 8; i++) if (p[i] == 0) count++;
  return count;
}
static int dynamic(int n) { long v[n]; int i; long s = 0; for (i = 0; i < n; i++) v[i] = i * i; for (i = 0; i < n; i++) s += v[i]; return s; }
struct node { struct node *left, *right; int (*visit)(struct node *); int v; };
static int visit(struct node *n) { return n ? n->v + (n->left ? n->left->visit(n->left) : 0) + visit(n->right) : 0; }

int main(int argc, char **argv)
{
  int m[2][3] = { { 1, 2, 0 }, { 2, 1, 1 } }, (*row)[3] = m, *p = &m[0][0], i, j, k;
  int *many[3] = { p, p + 2, *(m + 1) }, **pp = many;
  char text[] = "one two three", *s = text; void *v = text; const char *volatile cv = "cv";
  struct node a = { 0, 0, visit, 1 }, b = { &a, 0, visit, 10 }, c = { &a, &b, visit, 100 };
  unsigned short shorts[4] = { 1, 2, 3, 65535 }, *us = shorts + 4;
  long double ld[3], *pl = &ld[2];
  printf("%d %d %d\n", sum(m, 2), row[1][0], (*(row + 1))[1]);
  i = *p++; j = *++p; k = (*p)++; printf("%d %d %d %d\n", i, j, k, m[0][2]); printf("%d %d %ld\n", 1[p], p[-1], (long)(p - m[0]));
  i = *pp[2]; j = **++pp; printf("%d %d %d\n", i, j, *(*(pp + 1) + 1));
  printf("%d %d %d\n", pick('+')(3, 4), picker('-')(3, 4), apply(sub, 9, 2));
  for (i = 0; i < 2; i++) for (j = 0; j < 3; j++) for (k = 0; k < 4; k++) cube[i][j][k] = i * 100 + j * 10 + k;
  printf("%d %d %lu %lu %lu\n", *(*(*(cube + 1) + 2) + 3), ((int *)cube)[17], sizeof cube, sizeof cube[0], sizeof *cube[0]);
  printf("%s|%s|%ld\n", skip(s), skip(skip(s) + 1) + 1, (long)(skip(s) - s));
  printf("%c %d %d\n", ((char *)v)[4], v == s, (char *)v + 1 - s == 1); printf("%s\n", cv);
  i = *--us; printf("%d %d %d\n", i, us > shorts, (int)(us - shorts)); printf("%ld %ld\n", (long)(pl - ld), (char *)pl - (char *)ld);
  printf("%d %d %d\n", c.visit(&c), first(), dynamic(10) + dynamic(3));
  printf("%ld %d\n", several(30), empty(1));
  printf("%d %d %d\n", !p, p && 1, p != 0); printf("%lu %lu %lu\n", sizeof text, sizeof &text, sizeof(int (*[4])(void)));
  p = 0; printf("%d %d %d\n", !p, p == (void *)0, (argc ? p : &i) == 0);
  us = shorts; us += 2; us -= 1; *us += 5; *us++ *= 2; printf("%d %d\n", shorts[1], *us);
  { int *q = &i; int **qq = &q; **qq = 12; *&i += 1; printf("%d %d\n", i, *(&*q)); }
  { char (*pa)[14] = &text; printf("%c %d\n", (*pa)[2], (int)((char *)(pa + 1) - text)); }
  s = text; while (*s) *s++ ^= 32; printf("%s\n", text);
  return apply(add, 1, 2);
}
