/* The preprocessor. */
#include "/dev/null"
#include "twice.h"
#include <twice.h>
int printf(const char *, ...);
static int self = 3;
static int f(int x) { return 100 + x; }
static int g(int x) { return 200 + x; }
#define EMPTY
#define STRING(x) #x
#define EXPANDED(x) STRING(x)
#define JOIN(a, b) a ## b
#define JOIN3(a, b, c) a##b##c
#define JOINED(a, b) JOIN(a, b)
#define SHOW(name, x) printf("%s = %ld\n", #name, (long)(x))
#define THREE(x) 3 x
#define f(x) (x + f(x - 1))
#define g(x) h(x)
#define h(x) g(x) + 1
#define self self + 1
#define ADD(a, b) \
  ((a) + \
   (b))
#define PAIR 1, 2
#define FIRST(a, b) a
#define later (NOW * 2)
#define NOW 21
#define q(x) x
#undef NEVER_DEFINED
#define NOW 21
#if 1 + 1 == 2 && defined(NOW) && !defined NEVER && (3 > 2 ? 1 : 0)
#define A 1
#else
#error wrong branch
#endif
#if -1 > 0u && 0xFFFFFFFFFFFFFFFF == -1 && (-1 >> 1) == -1 && '\n' == 10 && 7 / 2 * 2 != 7
#define B 1
#elif 1
#error wrong branch
#endif
#if 0
#error skipped ' text
# if 1
 "unfinished
# else
# endif
/* #endif */
#elif defined UNKNOWN
#error no
#elif NOW == 21 // comment
#define C 1
#else
#error no
#endif
#ifdef NOW
# ifndef NOW
#  error no
# else
#  define D 1
# endif
#endif
#if 0 && 1 / 0
#endif
#if ADD(1, NOW) == 22 && FIRST(1, 0)
#define E 1
#endif
#if (!0 << 31) > 0 && ((1 && 1) << 31) > 0 && ((0 || 1) << 31) > 0 && ((1 || 0) << 31) > 0
#define F 1                             /* 1 and 0 are long too */
#endif
#if (1 == 1) << 40 == 0x10000000000 && (1 && 1) << 40 && (2 > 1) * 0x7FFFFFFF + (1 == 1) > 0 && -(1 < 2) < 0 && !(3 && 0) << 32
#define G 1
#endif

int main(void)
{
  int xy = 12, x1 = 4; long g0 = 0;
  printf("%s|%s|%s\n", STRING( a ), EXPANDED(JOIN(x, y)), EXPANDED(NOW));
  SHOW(1, JOIN(x, y)); SHOW(2, JOINED(x, A)); SHOW(3, self); SHOW(4, ADD(1, ADD(2, 3))); SHOW(5, later); SHOW(6, JOIN3(1, 2, 3)); SHOW(7, JOIN(0x, ff));
  SHOW(9, FIRST(EMPTY 6, 7)); SHOW(ten, q(8)); SHOW(eleven, FIRST((1, 2), 3)); SHOW(twelve, A + B + C + D + E + F + G);
  SHOW(13, THREE()); SHOW(14, THREE(EMPTY)); SHOW(15, THREE(+ 1)); SHOW(16, f(2)); SHOW(17, g(1));
  printf("%d %d %s\n", header, NEAR, STRING(\
split)); printf("%d\n", ADD(1,
  NOW)); printf("%d\n", x1 - -x1 - - -1 EMPTY- -1);
  printf("%lu %lu\n", sizeof "??=", sizeof(1 == 1) + sizeof(1 && 1)); /* no trigraphs */
  printf("%s\n", "a" "\101" "B"); printf("%d %d\n", __STDC__, FROM_COMMAND);
  g0 = JOIN(1, L) + JOIN(3, ); printf("%ld %d\n", g0, COMMAND_TEXT);
#undef q
#define q 5
  return q;
}
