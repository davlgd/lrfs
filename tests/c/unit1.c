/* Several files: static and shared names. The other half is in unit2.c. */
int printf(const char *, ...);
extern int shared, table[]; int common; static int mine = 1;
int other(int); int (*get(void))(int); extern const char *const label;
static int same(void) { return 10; }
#define ONLY_HERE 1
int back(int x) { return x + mine + same(); }
int main(void)
{
  extern int hidden;
  common = 5;
  printf("%d %d %d %d\n", other(1), shared, table[2], common);
  printf("%d %s %d %d\n", get()(3), label, hidden, back(0));
  return mine;
}
