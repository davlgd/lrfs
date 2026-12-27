// Parts of the C library: text, numbers, files, memory, processes, time.
#define _GNU_SOURCE
#include <errno.h>
#include <iconv.h>
#include <inttypes.h>
#include <locale.h>
#include <math.h>
#include <pwd.h>
#include <regex.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>

static int by_value(const void *a, const void *b) {
  return *(const int *)a - *(const int *)b;
}

static jmp_buf jump;
static volatile sig_atomic_t signals;

static void on_signal(int number) { signals += number; }

static void leaf(int n) { longjmp(jump, n); }

int main(void) {
  char text[200];
  printf("%d %5.3f %-8s| %#x %" PRId64 " %e %a %Lg\n", -42, 3.14159, "left", 255,
         INT64_MIN, 1e300, 0.1, 1.0L / 3);
  printf("%.17g %.0f %g\n", 0.1 + 0.2, 1e22, strtod("0x1.8p3", NULL));
  double x = strtod("2.2250738585072011e-308", NULL);
  printf("%a %d\n", x, errno);

  printf("%.15g %.15g %.15g %.15g\n", sin(1), exp(1), pow(2, 0.5), lgamma(10.5));
  printf("%.15g %.15g %.15g\n", atan2(1, -2), cbrt(27), fma(3, 4, 5));
  printf("%.8g %.18Lg\n", expf(1), sqrtl(2));

  int numbers[1000];
  unsigned seed = 1;
  for (int i = 0; i < 1000; i++) numbers[i] = seed = (seed * 1103515245u + 12345u) % 100003;
  qsort(numbers, 1000, sizeof *numbers, by_value);
  for (int i = 1; i < 1000; i++)
    if (numbers[i - 1] > numbers[i]) return 1;
  printf("%d %d %d\n", numbers[0], numbers[500], numbers[999]);

  // Every size and alignment of the string functions, which are chosen for the processor.
  static char from[600], to[600];
  long sum = 0;
  for (int i = 0; i < 599; i++) from[i] = 'a' + i % 26;
  for (int start = 0; start < 40; start++)
    for (int size = 0; size < 300; size += 7) {
      memset(to, 0, sizeof to);
      memcpy(to + start, from + size % 33, size);
      if (strlen(to + start) != (size_t)size) return 2;
      if (memcmp(to + start, from + size % 33, size)) return 3;
      char *found = strchr(to + start, 'z');
      sum += found ? found - to : -1;
    }
  printf("%ld %s\n", sum, strstr(from, "xyza") - from == 23 ? "strstr" : "wrong");

  void *blocks[500];
  for (int round = 0; round < 20; round++) {
    for (int i = 0; i < 500; i++) blocks[i] = malloc(1 + i * round * 7 % 9000);
    for (int i = 0; i < 500; i++) blocks[i] = realloc(blocks[i], 1 + i * 5);
    for (int i = 0; i < 500; i++) free(blocks[i]);
  }
  void *big = malloc(50 << 20);
  memset(big, 1, 50 << 20);
  free(big);

  FILE *file = tmpfile();
  fprintf(file, "one 2 three\nfour\n");
  rewind(file);
  int two = 0;
  char three[20];
  fscanf(file, "one %d %19s ", &two, three);
  printf("%d %s %s", two, three, fgets(text, sizeof text, file));
  fclose(file);

  regex_t regex;
  regmatch_t match[3];
  regcomp(&regex, "([a-z]+)-([0-9]+)", REG_EXTENDED);
  printf("%d", regexec(&regex, "see gcc-10 now", 3, match, 0));
  printf(" %d-%d %d\n", (int)match[1].rm_so, (int)match[1].rm_eo, (int)match[2].rm_so);
  regfree(&regex);

  int jumped = setjmp(jump);
  if (!jumped) leaf(7);
  signal(SIGUSR1, on_signal);
  raise(SIGUSR1);
  printf("jump %d, signal %d\n", jumped, (int)signals);

  time_t when = 1000000000;
  strftime(text, sizeof text, "%A %d %B %Y %H:%M:%S", gmtime(&when));
  printf("%s, locale %s\n", text, setlocale(LC_ALL, "C"));
  printf("%s\n", strerror(ENOENT));

  FILE *shell = popen("echo from the shell; exit 3", "r");
  printf("%s", fgets(text, sizeof text, shell));
  printf("status %d\n", WEXITSTATUS(pclose(shell)));
  fflush(stdout);
  pid_t child = fork();
  if (!child) _exit(5);
  int status;
  waitpid(child, &status, 0);
  printf("child %d\n", WEXITSTATUS(status));

  wchar_t wide[20];
  printf("%d %ls\n", (int)mbstowcs(wide, "wide", 20), wide);
  printf("%s\n", setlocale(LC_ALL, "C.UTF-8"));
  int size = mbstowcs(wide, "\u00e9\u20ac\U0001f427", 20);
  printf("%d %x %lc %d %d\n", size, wide[2], towupper(wide[0]), !!iswalpha(wide[0]),
         strcoll("\u00e9", "z") > 0 && strcoll("\u00e9", "\u20ac") < 0);
  return 0;
}
