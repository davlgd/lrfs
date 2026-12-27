#ifdef ONLY_HERE
#error macros of the other file
#endif
int shared = 7, table[3] = { 1, 2, 3 }, hidden = 44; extern int common; static int mine = 100;
const char *const label = "label";
int back(int);
static int same(void) { mine++; return 20; }
int other(int x) { common++; return back(x) + mine + same(); }
static int local(int x) { static int count; return x * 2 + ++count + mine; }
int (*get(void))(int) { return local; }
