#include <unistd.h>
enum { ZERO, ONE, TEN = 10, ELEVEN, LETTER = 'a', NEXT, HEX = 0xfF };
enum { ONLY = 3 };
long calls;
char digits[32];
void number(long n) {
  long i = 31;
  long negative = n < 0;
  long d = 1;
  digits[i] = '\n';
  while (d) {
    d = n % 10;
    if (d < 0) d = -d;
    i = i - 1;
    digits[i] = '0' + d;
    n = n / 10;
    d = n != 0;
  }
  if (negative) { i = i - 1; digits[i] = '-'; }
  syscall(1, 1, digits + i, 32 - i);
}
char low(long value) { return value; }
char three() { return 0x103; }
long yes(long value) { calls = calls + 1; return value; }
long main(long argc, char **argv) {
  number(ZERO); number(ONE); number(TEN); number(ELEVEN); number(LETTER); number(NEXT);
  number(HEX); number(ONLY); number(00); number(0x0);
  number(1 + 2 * 3 - 4 / 2 % 3); number((1 + 2) * 3); number(-7 / 2); number(-7 % 2);
  number(1 << 3 + 1); number(-16 >> 2); number(5 & 3 | 8 ^ 2); number(-1 ^ 5); number(!5);
  number(!0); number(!!7); number(- -3); number(2 - 3 - 4); number(100 / 5 / 2);
  number(1 < 2); number(2 < 1); number(2 <= 2); number(3 >= 4); number(3 > 2); number(-1 > 1);
  number(4 == 4); number(4 != 4); number(1 < 2 == 1); number(0x7fffffffffffffff);
  number(-0x7fffffffffffffff - 1); number(9223372036854775807 + 0);
  calls = 0; number(yes(0) && yes(1)); number(calls);
  calls = 0; number(yes(2) && yes(3)); number(calls);
  calls = 0; number(yes(2) || yes(0)); number(calls);
  calls = 0; number(yes(0) || yes(9)); number(calls);
  calls = 0; number(yes(0) || yes(1) && yes(0) || yes(5)); number(calls);
  number('\n'); number('\t'); number('\r'); number('\\'); number('\''); number('"');
  number(low(0x1234) == 0x34); number(low(200)); number(three()); number(3 - -2);
  number(3-1); number(3<-1); number(3==-1); number(3&-2); number(6/ *"\t"); number(-(3)*-(2));
  return 42;
}
