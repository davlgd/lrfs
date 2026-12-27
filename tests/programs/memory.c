#include <unistd.h>
char bytes[7];
long after;   // always zero at start, but not at a multiple of 8
long numbers[10];
long *table[4];
char big[5000000];
long shadow;
void *nowhere;
void **places;
void number(long n);
long set(long *where, long value) { *where = value; return value; }
void swap(char *a, char *b) { char t = *a; *a = *b; *b = t; }
long same_name(long shadow) { { long shadow = 3; shadow = shadow + 1; } return shadow; }
long sum(long a, long b, long c, long d, long e, long f, long g, long h) {
  return a - b * c + d - e * f + g - h;
}
long fibonacci(long n) {
  if (n < 2) return n;
  return fibonacci(n - 1) + fibonacci(n - 2);
}
long is_even(long n);
long is_odd(long n) { if (n == 0) return 0; return is_even(n - 1); }
long is_even(long n) { if (n == 0) return 1; return is_odd(n - 1); }
void *through(void *p) { return p; }
void nothing() { return; }
void change(char **s) { *s = "new"; }
long main(long argc, char **argv) {
  long i;
  long j;
  char c;
  long *p;
  char *s;
  char **words;
  i = j = 5; number(i + j);
  while (i > 0) { i = i - 1; bytes[i] = 'a' + i; numbers[i] = i * i; }
  number(after); after = -2; number(after); after = 0; number(numbers[0]);
  number(bytes[4]); number(numbers[3]); number(numbers[4]);
  p = numbers; number(*(p + 2)); number(p[4]); p = p + 3; number(*p); number(*(p - 1));
  number(p == numbers + 3); number(p > numbers); number(p <= numbers); number(p != numbers);
  s = bytes; number(s[1]); number(*(s + 2)); number(s + 4 - s); number(s + 4 - bytes - 1);
  number(*"xyz"); number("abc"[1]); number(""[0]);
  c = 200; number(c); c = c + 1; number(c); number(c = 511); bytes[0] = 300; number(bytes[0]);
  number(bytes[1]);
  number(set(numbers + 9, -9)); number(numbers[9]); numbers[numbers[1]] = 6; number(numbers[1]);
  table[2] = numbers; table[2][1] = 55; number(*(*(table + 2) + 1)); number(numbers[1]);
  swap(bytes, bytes + 1); number(bytes[0]); number(bytes[1]);
  nowhere = through(bytes); s = nowhere; number(s == bytes); number(s[2]);
  words = argv + 1; number((*words)[2]); number(**words); change(words); number(argv[1][0]);
  number(same_name(8)); number(sum(1, 2, 3, 4, 5, 6, 7, 8)); number(fibonacci(15));
  number(is_even(10)); number(is_odd(10)); nothing();
  big[4999999] = 9; number(big[4999999]); number(big[4999998]);
  number(argc); number(argv[0] != 0); number(argv[2] == 0);
  i = 0;
  while (i < 10) {
    i = i + 1;
    j = 0;
    while (j < i && j < 5) j = j + 1;
    if (i == 8) i = 20; else if (i == 2) number(1000); else { number(i * 100 + j); }
  }
  if (i) if (0) number(1); else number(2);
  syscall(1, 1, "a\tb\\ \"q\" \'x\' 'é' /* // --\n", 26);
  return 256 + 7;
}
char digits[32];
void number(long n) {
  long i = 31;
  long negative = n < 0;
  digits[i] = '\n';
  if (negative) n = -n;
  while (n > 9) { i = i - 1; digits[i] = '0' + n % 10; n = n / 10; }
  i = i - 1;
  digits[i] = '0' + n;
  if (negative) { i = i - 1; digits[i] = '-'; }
  syscall(1, 1, digits + i, 32 - i);
}
