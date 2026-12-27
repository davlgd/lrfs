/* The functions on streams that only use the ones of stdio.c. */

#include <string.h>
#include <unistd.h>
#include "stdio-internal.h"

int getc(FILE *f) { return fgetc(f); }
int getchar(void) { return fgetc(stdin); }
int getc_unlocked(FILE *f) { return fgetc(f); }
int getchar_unlocked(void) { return fgetc(stdin); }
int putc(int c, FILE *f) { return fputc(c, f); }
int putchar(int c) { return fputc(c, stdout); }
int putc_unlocked(int c, FILE *f) { return fputc(c, f); }
int putchar_unlocked(int c) { return fputc(c, stdout); }

/* There are no threads. */
void flockfile(FILE *f) { (void)f; }
void funlockfile(FILE *f) { (void)f; }
int ftrylockfile(FILE *f) { (void)f; return 0; }

int fseek(FILE *f, long to, int from) { return fseeko(f, to, from); }
long ftell(FILE *f) { return ftello(f); }

void rewind(FILE *f)
{
  fseeko(f, 0, SEEK_SET);
  clearerr(f);
}

int fgetpos(FILE *f, fpos_t *at)
{
  *at = ftello(f);
  return *at < 0 ? -1 : 0;
}

int fsetpos(FILE *f, const fpos_t *at)
{
  return fseeko(f, *at, SEEK_SET);
}

void setbuf(FILE *f, char *buffer)
{
  setvbuf(f, buffer, buffer ? _IOFBF : _IONBF, BUFSIZ);
}

void setbuffer(FILE *f, char *buffer, size_t size)
{
  setvbuf(f, buffer, buffer ? _IOFBF : _IONBF, size);
}

void setlinebuf(FILE *f)
{
  setvbuf(f, 0, _IOLBF, 0);
}

int fputs(const char *s, FILE *f)
{
  size_t n = strlen(s);
  return n && fwrite(s, 1, n, f) < n ? EOF : 1;
}

int puts(const char *s)
{
  return fputs(s, stdout) < 0 || fputc('\n', stdout) < 0 ? EOF : 1;
}

char *fgets(char *to, int size, FILE *f)
{
  char *p = to;
  int left = size - 1;
  int before = f->flags & FAILED;       /* an older error does not stop this call */

  if (size <= 0) return 0;
  f->flags &= ~FAILED;
  while (left > 0) {
    size_t n = f->last - f->next;
    char *end;
    int c;
    if (n > (size_t)left) n = left;
    if (n) {                            /* a line, or what the buffer has of it */
      end = memchr(f->next, '\n', n);
      if (end) n = end - (char *)f->next + 1;
      memcpy(p, f->next, n);
      f->next += n;
      p += n;
      left -= n;
      if (end) break;
      continue;
    }
    c = __fill(f);
    if (c == EOF) {
      int failed = f->flags & FAILED;
      f->flags |= before;
      if (p == to || failed) return 0;
      break;
    }
    *p++ = c;
    left--;
    if (c == '\n') break;
  }
  *p = 0;
  f->flags |= before;
  return to;
}

char *gets(char *to)
{
  size_t n;
  if (!fgets(to, 0x7fffffff, stdin)) return 0;
  n = strlen(to);
  if (n && to[n - 1] == '\n') to[n - 1] = 0;
  return to;
}

int getw(FILE *f)
{
  int n;
  return fread(&n, sizeof n, 1, f) ? n : EOF;
}

int putw(int n, FILE *f)
{
  return fwrite(&n, sizeof n, 1, f) ? 0 : EOF;
}
