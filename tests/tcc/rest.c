/* The corrections that no other program shows. */
#include "t.h"

/* Many addresses: their list grows while it is read. */
static int ten(void) { return 10; }
static int eleven(void) { return 11; }
struct entry { int x; int (*f)(void); int (*g)(void); };
static struct entry many[5000] = {[0 ... 4999] = {1, ten, eleven}, [4000] = {2, eleven, ten}};

static void addresses(void)
{
  int i, sum = 0;
  for (i = 0; i < 5000; i++) sum += many[i].x * (many[i].f() * 3 + many[i].g());
  P(sum);
}

/* Bit-fields without a name. */
struct unnamed { char c; int : 5; char d; };
union either { char c; int : 5; };
struct holder { char c; union either u; char d; };

struct pair { long a, b, c; };
static struct pair pair(long x) { struct pair p = {x, x + 1, x + 2}; return p; }

/* The value is not wanted, whatever it is. */
static int unwanted(int c)
{
  struct pair a = {1, 2, 3}, b = {4, 5, 6};
  long double x = 1;
  int i, n = 0;
  for (i = 0; i < 20; i++) {
    c ? (void)a : (void)b;
    c ? (void)pair(1) : (void)n++;
    c ? (void)x : (void)(n += 2);
    c ? (void)(c > 1 && n) : (void)0;
    (void)(c ? a : b);
  }
  return n;
}

/* Tables whose size is known at run time. */
static int variable(int n)
{
  int m[n][n + 1], a[n], i;
  int(*rows)[n + 1] = m, (*all)[n] = &a;
  for (i = 0; i < n; i++) a[i] = i * 7;
  m[1][2] = 5;
  P(sizeof m);
  P(sizeof m[0]);
  P(rows[1][2]);
  P((rows + 1) - rows);
  i = -1;
  rows += 2;
  P(rows[i][2] + rows[-1][2] + *(*(rows + i) + 2));
  rows += i;
  P(rows[0][2]);
  rows -= i;
  P(rows[-1][2]);
  rows = m;
  P((char *)(rows + 1) - (char *)rows);
  P((char *)(m + 1) - (char *)m);
  return (*all)[n - 1];
}

int v = 3;
static int hidden(void) { int v = 4; { extern int v; extern int v; v++; } return v; }

int main(void)
{
  addresses();
  P(sizeof(struct unnamed));
  P(sizeof(union either));
  P(sizeof(struct holder));
  P(sizeof(!0));
  P(sizeof(!v));
  P(unwanted(0));
  P(unwanted(1));
  P(unwanted(2));
  P(variable(3));
  P(variable(8));
  P(hidden());
  P(v);
  printf("main ends without a return: its status is 0\n");
}
