/* setjmp and longjmp. */
#include <setjmp.h>
int printf(const char *, ...);
static jmp_buf outer, inner;
static int deep(int n) { long pad[10]; pad[n % 10] = n; if (n == 0) longjmp(inner, 5); return deep(n - 1) + pad[n % 10]; }
int main(void)
{
  volatile int count = 0; int r;
  r = setjmp(outer);
  printf("outer %d %d\n", r, count);
  if (r == 3) return count;
  if ((r = setjmp(inner)) == 0) { count++; deep(30); printf("never\n"); }
  printf("inner %d\n", r);
  if (count < 3) { count++; longjmp(outer, 0); }
  if (setjmp(inner)) longjmp(outer, 3);
  longjmp(inner, 1);
}
