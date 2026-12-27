/* float, double and long double: every bit is shown. The few constants that c knows are
   enough to compute the others. gcc is told to use long doubles everywhere, as c does. */
int printf(const char *, ...);
static void bits(void *p, int n) { unsigned char *b = p; while (n) { n--; printf("%x%x", b[n] >> 4, b[n] & 15); } printf(" "); }
static void f(float x) { bits(&x, 4); }
static void d(double x) { bits(&x, 8); }
static void l(long double x) { bits(&x, 10); }
#define ALL(x) f(x), d(x), l(x), printf("\n")

static double zero, table[16];
long integers[] = { 0, 1, -1, 255, -129, 16777217, 2147483647, -2147483647 - 1, 4294967295, 9007199254740993, 9223372036854775807, -9223372036854775807 - 1 };

static int compare(double a, double b) { return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5 | !a << 6 | (a && b) << 7; }
static int comparef(float a, float b) { return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5 | !a << 6; }
static int comparel(long double a, long double b) { return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5 | !a << 6; }
static long double power(long double x, int n) { return n ? x * power(x, n - 1) : 1; }

static void fill(void)
{
  long double ten = 10.0;
  table[1] = -0.0; table[2] = 1.0; table[3] = -1.0; table[4] = 1 / 2.0; table[5] = 3 / 2.0; table[6] = 5 / 2.0;
  table[7] = power(ten, 10); table[8] = -power(ten, 10); table[9] = 1 / ten; table[10] = 1 / power(ten, 300);
  table[11] = power(ten, 300); table[12] = 123456789125 / 1000.0; table[13] = 4294967296.0; table[14] = 3000000000.0;
  table[15] = 1 / power(ten, 310);
}

int main(void)
{
  int i, j; double nan, inf, x; float y; long double z; union { long double v; unsigned short part[8]; } u;
  fill(); nan = zero / zero; inf = 1 / zero;
  printf("%lu %lu %lu\n", sizeof(float), sizeof(double), sizeof(long double));
  for (i = 0; i < 16; i++) ALL(table[i]);
  for (i = 0; i < 12; i++) { ALL(integers[i]); ALL((unsigned long)integers[i]); ALL((int)integers[i]); ALL((unsigned)integers[i]); ALL((char)integers[i]); ALL((unsigned short)integers[i]); }
  for (i = 0; i < 14; i++) for (j = 0; j < 14; j++) {
    x = table[i]; y = table[j]; z = table[j];
    printf("%d %d %d ", compare(table[i], table[j]), comparef(x, y), comparel(x, z));
    d(x + table[j]); d(x - y); f(y * (float)x); l(x + z); l(z - x); l(x * z); if (j > 1) { d(x / table[j]); f((float)x / y); l(x / z); } printf("\n");
  }
  printf("%d %d %d %d\n", compare(nan, 1), compare(1, nan), compare(nan, nan), compare(inf, 1)); printf("%d %d %d\n", comparef(nan, nan), comparel(nan, 1), comparel(1, nan));
  printf("%d %d %d\n", nan ? 1 : 2, nan < 1 ? 1 : 2, !(nan >= 1) ? 1 : 2); if (nan != nan && !(nan == nan)) printf("nan\n");
  for (i = 2; i < 9; i++) printf("%d %d %u %ld ", (int)table[i % 7], (short)(table[i % 7] * 3), (unsigned)(table[i % 7] < 0 ? 0 : table[i % 7] / 8), (long)table[i]); printf("\n");
  x = power(10, 19); y = x; z = 18446744073709551615UL; printf("%lu %lu %lu %lu %u\n", (unsigned long)x, (unsigned long)y, (unsigned long)z, (unsigned long)(51 / 4.0), (unsigned)table[14]);
  x = 5; x += 2; x *= table[5]; x -= 1 / 4.0; x /= 3; d(x); d(x++); d(--x); d(-x); y = x; y += 1 / 1000.0; f(y); f(y--); f(++y); z = y; z *= 3; z /= 7; z -= 1; l(z++); l(--z); l(-z); printf("\n");
  i = 7; i *= table[5]; printf("%d ", i); i += 9 / 10.0; printf("%d ", i); i -= (long double)5 / 2; printf("%d ", i); { unsigned char c = 200; c *= 5 / 4.0; c /= (float)2; printf("%d\n", c); }
  d(i / 2 + 1.0); d(1 ? 1 : 2.0); d((float)table[9]); f((float)table[9] * 3); l(table[9] + 1 / (long double)5); l(power(11 / (long double)10, 50)); printf("%lu %lu\n", sizeof((float)1 + 1), sizeof((float)1 + (long double)1));
  u.v = -1.0; printf("%x %x %x\n", u.part[4], u.part[3], u.part[0]); u.part[4] = 0x4000; l(u.v); printf("%d\n", (int)u.v);
  { float a[2] = { 3 / 2.0, 2 }; long double b[2] = { 3, a[1] }; double (*g)(double) = 0; a[0] += b[1]; l(b[0] * a[0]); printf("%d %d\n", (int)(b[0] + a[0]), g == 0); }
  z = 1 / power(10, 4940); l(z / 2); x = table[15]; d(x / 4); y = 1 / power(10, 40); f(y / 2); d(table[6] * (z != 0)); f(table[11]); f(table[10]); printf("\n");
  return 0;
}
