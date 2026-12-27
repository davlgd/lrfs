/* Addresses as integers: a sum with a constant is the same as with a variable. */
int printf(const char *, ...);
struct s { int a[4]; int b; } s;
static int table[4];
char big[0x20000000];
int function(void) { return 3; }

/* initial values are written by the compiler, not computed by the program */
unsigned long far_table = (unsigned long)((char *)table + 0x9E3779B97F4A7C15UL);
unsigned long far_member = (unsigned long)((char *)&s.b - 0x9E3779B97F4A7C15UL);
unsigned long before = (unsigned long)((char *)table - 0x500000UL);

#define SAME(address, k, n) ((unsigned long)(address) + k == n + v), ((unsigned long)(address) - k == n - v)
#define TEST(k) { \
  volatile unsigned long v = k; \
  printf("%lx: %d %d ", v, SAME(table, k, t)); printf("%d %d ", SAME(&s.b, k, m)); \
  printf("%d %d ", SAME(local, k, l)); printf("%d %d ", SAME(function, k, f)); \
  printf("%d %d\n", SAME(big + 0x1FFFFFFF, k, b)); }

int main(void)
{
  int local[3];
  unsigned long t = (unsigned long)table, m = (unsigned long)&s.b, l = (unsigned long)local;
  unsigned long f = (unsigned long)function, b = (unsigned long)(big + 0x1FFFFFFF);
  volatile unsigned long golden = 0x9E3779B97F4A7C15UL;
  TEST(1UL) TEST(0xFFFFFUL) TEST(0x100000UL) TEST(0x100001UL) TEST(0x500000UL) TEST(0x7FFFFFFUL)
  TEST(0x8000000UL) TEST(0x7FFFFFFFUL) TEST(0x80000000UL) TEST(0x80000001UL) TEST(0x200000000UL)
  TEST(0x7FFF00000000UL) TEST(0x9E3779B97F4A7C15UL) TEST(0x8000000000000000UL) TEST(0xFFFFFFFFFFFFFFFFUL)
  printf("%d %d %d\n", far_table == t + golden, far_member == m - golden, before + 0x500000 == t);
  printf("%ld %ld\n", ((long)&s + 0x200000000L) - (long)&s, ((long)&s - 0x70000000L) - (long)&s);
  big[0x1FFFFFFF] = 5; printf("%d %ld\n", big[0x1FFFFFFF], (long)(&big[0x1FFFFFFF] - big));
  return 0;
}
