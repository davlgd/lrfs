/* Streams: random operations on a file, then the other functions one by one. */
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdio_ext.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <wchar.h>
#include "random.h"

static unsigned int sum(const char *p, size_t n)
{
  unsigned int s = n;
  while (n--) s = s * 31 + (unsigned char)*p++;
  return s;
}

static void show_file(const char *name);

/* Wide characters. The ones that do not exist in the C locale are an error for us, while
   glibc writes something else instead: not compared. */
static void wide(void)
{
  FILE *f = fopen("wide", "w");
  wint_t c;
  printf("%d", fputwc('a', f) == 'a');
  printf(" %d", putwc('\n', f) == '\n');
  printf(" %d\n", fputws(L"wide text", f) >= 0);
  fclose(f);
  show_file("wide");
  f = fopen("wide", "r");
  printf("%d", fgetwc(f));
  printf(" %d", (int)getwc(f));
  printf(" %d", ungetwc('z', f) == 'z');
  while ((c = fgetwc(f)) != WEOF) printf(" %d", (int)c);
  printf(" %d\n", feof(f) != 0);
  fclose(f);
  remove("wide");
}

static void show_file(const char *name)
{
  static char all[1000000];
  int fd = open(name, O_RDONLY);
  long n = read(fd, all, sizeof all);
  close(fd);
  printf("%s: %ld bytes %x\n", name, n, sum(all, n));
}

static void random_operations(const char *mode, int kind, size_t size)
{
  static char data[30000], own[70000];
  FILE *f = fopen("file", mode);
  int i, n, c, last = 0;                /* 1 after a read, 2 after a write */
  int pushed = 0;

  if (kind >= 0) printf("setvbuf %d\n", setvbuf(f, below(2) ? own : 0, kind, size));
  for (i = 0; i < 3000; i++) {
    int what = below(14);
    int reads = what >= 5 && what < 10, writes = what < 5;
    if ((reads && last == 2) || (writes && last == 1)) {        /* as the standard asks */
      if (below(2)) printf("seek %d\n", fseek(f, 0, SEEK_CUR));
      else rewind(f);
    }
    if (pushed && (what == 10 || what == 12)) continue;         /* not clearly defined */
    if (reads) last = 1;
    if (writes) last = 2;
    if (*mode == 'r' && !mode[1] && writes) continue;
    n = below(below(20) ? 40 : 30000);
    switch (what) {
      case 0: printf("fputc %d\n", fputc(below(256), f)); break;
      case 1:
        for (c = 0; c < n; c++) data[c] = 'a' + (c * 7 + i) % 27 - (c % 40 == 39 ? 'a' - '\n' : 0);
        printf("fwrite %d\n", (int)fwrite(data, 1, n, f));
        break;
      case 2: printf("fputs %d\n", fputs("some text\n", f) >= 0); break;
      case 3: printf("fprintf %d\n", fprintf(f, "%d %*s\n", i, n % 100, "x")); break;
      case 4: printf("putw %d\n", putw(i, f)); break;
      case 5:
        c = fgetc(f);
        printf("fgetc %d\n", c);
        if (c != EOF && below(3) == 0) {
          printf("ungetc %d\n", ungetc(below(2) ? c : 'z', f));
          pushed = 1;
          continue;
        }
        break;
      case 6:
        c = fread(data, 1, n, f);
        printf("fread %d %x\n", c, sum(data, c));
        break;
      case 7:
        c = fread(data, 7, n / 7, f);
        printf("fread %d\n", c);
        break;
      case 8:
        data[0] = 0;
        c = fgets(data, n + 2, f) != 0;
        printf("fgets %d %d %x\n", c, (int)strlen(data), sum(data, strlen(data)));
        break;
      case 9:
        c = 0;
        n = fscanf(f, "%d", &c);
        printf("fscanf %d %d\n", n, c);
        break;
      case 10:
        c = below(3);
        n = below(20000) - (c ? 10000 : 0);
        printf("fseek %d", fseek(f, n, c));
        printf(" %ld\n", ftell(f));
        last = 0;
        break;
      case 11:
        printf("ftell %ld\n", ftell(f));
        break;
      case 12:
        if (last == 1 && feof(f)) break;        /* not clearly defined */
        printf("fflush %d\n", fflush(f));
        if (last == 2) last = 0;
        break;
      case 13:
        printf("feof %d ferror %d\n", feof(f), ferror(f));
        if (below(4) == 0) clearerr(f);
        if (below(20) == 0) {
          rewind(f);
          last = 0;
        }
        break;
    }
    if (what < 9) pushed = 0;
  }
  printf("fclose %d\n", fclose(f));
  show_file("file");
}

static void by_list(const char *format, ...)
{
  va_list args, again;
  char *text;
  va_start(args, format);
  va_copy(again, args);
  vprintf(format, args);
  vfprintf(stdout, format, again);
  va_end(again);
  va_end(args);
  va_start(args, format);
  printf("%d %s", vasprintf(&text, format, args), "\n");
  va_end(args);
  printf("%s\n", text);
  free(text);
}

int main(void)
{
  static const char *const modes[] = { "w+", "r+", "a+", "r", "w+", "r+", "w+", "r" };
  char text[100], *line = 0;
  FILE *f, *g;
  size_t size = 0;
  fpos_t at;
  int i, j, fd[2];
  long n;

  umask(022);
  for (i = 0; i < 8; i++) random_operations(modes[i], i < 4 ? -1 : below(3), below(2) ? 100 : 65536);

  f = fopen("lines", "wx");
  for (i = 0; i < 300; i++) {
    for (j = 0; j < i * i / 10; j++) putc('a' + j % 26, f);
    if (i % 50 == 49) putc(0, f);
    if (i != 299) putc('\n', f);
  }
  fclose(f);
  errno = 0;
  printf("%d", fopen("lines", "wx") == 0);
  printf(" %s\n", strerror(errno));
  printf("%d", fopen("not here", "r") == 0);
  printf(" %s\n", strerror(errno));
  printf("%d", fopen("lines", "what") == 0);
  printf(" %s\n", strerror(errno));
  f = fopen("lines", "r");
  while ((n = getline(&line, &size, f)) >= 0) printf("%ld %x\n", n, sum(line, n));
  printf("%d %d\n", feof(f), ferror(f));
  rewind(f);
  for (i = 0; i < 20; i++) if ((n = getdelim(&line, &size, 'k', f)) >= 0) printf("%ld %x\n", n, sum(line, n));
  fgetpos(f, &at);
  i = getc(f);
  fsetpos(f, &at);
  printf("%d\n", i == getc(f));
  printf("%d", fputc('x', f));
  printf(" %d\n", ferror(f));
  fclose(f);
  free(line);
  line = 0;

  f = fopen("lines", "a");
  printf("%ld\n", ftell(f));
  fputs("the end\n", f);
  printf("%ld\n", ftell(f));
  f = freopen("lines", "r", f);
  fseek(f, -8, SEEK_END);
  printf("%s", fgets(text, 100, f));
  printf("%d\n", fseek(f, -100000000, SEEK_SET));
  printf("%d\n", fgetc(f));
  fclose(f);

  /* An older error does not hide what fgets reads, even a last line without an end. It stops
     getline. */
  f = fopen("lines", "w");
  fputs("abc\nlast", f);
  fclose(f);
  for (i = 0; i < 2; i++) {
    f = fopen("lines", "r");
    fputc('x', f);
    if (i) while ((n = getline(&line, &size, f)) >= 0) printf("%ld %s,", n, line);
    else while (fgets(text, 100, f)) printf("%s,", text);
    printf(" %d %d\n", ferror(f) != 0, feof(f) != 0);
    fclose(f);
  }
  free(line);

  /* The place in a file opened to write at its end, before and after something is written. */
  for (i = 0; i < 6; i++) {
    static const char *const ends[] = { "a", "a+" };
    f = fopen("lines", i < 2 ? ends[i & 1] : "r");
    if (i / 2 == 1) f = freopen("lines", ends[i & 1], f);
    if (i / 2 == 2) {
      fclose(f);
      f = fdopen(open("lines", O_RDWR), ends[i & 1]);
    }
    printf("%ld", ftell(f));
    fputs("1234", f);
    printf(" %ld\n", ftell(f));
    fclose(f);
  }

  f = tmpfile();
  fputs("0123456789", f);
  rewind(f);
  for (i = 0; i < 4; i++) ungetc(getc(f), f);
  getc(f);
  ungetc('x', f);
  printf("%c%c", getc(f), 0x20);
  printf("%s\n", fgets(text, 5, f));
  fclose(f);

  /* Pipes: what waits in the buffer must be written before a fork, and lines at once. */
  pipe(fd);
  f = fdopen(fd[1], "w");
  g = fdopen(fd[0], "r");
  printf("%d", fdopen(fd[0], "w") == 0);
  printf(" %s\n", strerror(errno));
  setvbuf(f, 0, _IOLBF, 1000);
  fputs("first line\nsecond", f);
  i = fcntl(fd[0], F_GETFL);
  fcntl(fd[0], F_SETFL, i | O_NONBLOCK);
  printf("%s", fgets(text, 100, g));
  printf("%d", getc(g));
  printf(" %d %s\n", ferror(g), strerror(errno));
  clearerr(g);
  fclose(f);
  printf("%s\n", fgets(text, 100, g));
  printf("%d", getc(g));
  printf(" %d\n", feof(g));
  printf("%d", fseek(g, 0, SEEK_SET));
  printf(" %s\n", strerror(errno));
  printf("%ld\n", ftell(g));
  fclose(g);

  by_list("%d %s %c %.2f %ld %s\n", 1, "two", '3', 4.0, 5L, "six");
  dprintf(1, "%s", "");
  i = asprintf(&line, "%s-%d", "text", 5);
  printf("%d %s\n", i, line);
  free(line);
  fflush(stdout);
  write(1, "direct\n", 7);
  dprintf(1, "%s %d\n", "dprintf", 1);

  wide();
  printf("%d", rename("lines", "moved"));
  printf(" %d", access("lines", F_OK));
  printf(" %d\n", remove("moved"));
  printf("%d\n", remove("moved"));
  printf("%d", fflush(stdin));
  printf(" %d\n", fileno(stdin));
  n = dup(1);
  freopen("output", "w", stdout);
  puts("in a file");
  fflush(stdout);
  dup2(n, 1);
  puts("back");
  show_file("output");
  errno = EINTR;
  perror("perror");
  errno = ENOENT;
  perror("");
  fclose(stdout);
  return puts("closed") != EOF;
}
