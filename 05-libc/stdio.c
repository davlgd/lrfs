/* Streams. */

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include "stdio-internal.h"

/* stdio.h must announce the right size. */
typedef char same_size[sizeof(struct __FILE) == 12 * sizeof(long) ? 1 : -1];

static struct __FILE standard[3];
FILE *stdin = &standard[0];
FILE *stdout = &standard[1];
FILE *stderr = &standard[2];

FILE *__streams;                        /* all the others, the newest first */

/* The three standard streams have no static values: they are made ready at first use. */
static void prepare(FILE *f)
{
  struct termios t;

  if (f == stdin && !f->flags) f->flags = CAN_READ;
  if (f == &standard[1] && !f->flags) {
    f->fd = 1;
    f->flags = CAN_WRITE;
  }
  if (f == &standard[2] && !f->flags) {
    f->fd = 2;
    f->flags = CAN_WRITE | UNBUFFERED;
  }
  if (f->flags & READY) return;
  f->flags |= READY;
  if (!f->buffer && !(f->flags & UNBUFFERED)) {
    int saved = errno;
    f->buffer = malloc(UNGET + BUFSIZ);
    if (f->buffer) {
      f->buffer += UNGET;
      f->size = BUFSIZ;
      f->flags |= OWN_BUFFER;
    }
    if (!(f->flags & BY_LINE) && tcgetattr(f->fd, &t) == 0) f->flags |= BY_LINE;
    errno = saved;
  }
  if (!f->buffer) {
    f->buffer = f->small + UNGET;
    f->size = 1;
  }
}

static void release_buffer(FILE *f)
{
  if (f->flags & OWN_BUFFER) free(f->buffer - UNGET);
  f->buffer = 0;
  f->flags &= ~(OWN_BUFFER | READY | BY_LINE | UNBUFFERED);
}

/* ---- Reading ---- */

int __start_reading(FILE *f)
{
  prepare(f);
  if (!(f->flags & CAN_READ)) {
    errno = EBADF;
    f->flags |= FAILED;
    return -1;
  }
  if (f->flags & WRITING && __sync(f) < 0) return -1;
  if (!(f->flags & READING)) {
    f->flags |= READING;
    f->next = f->last = f->buffer;
  }
  return 0;
}

/* The next byte, when the buffer is empty. */
int __fill(FILE *f)
{
  long n;

  if (__start_reading(f) < 0) return EOF;
  if (f->next < f->last) return *f->next++;
  if (f->flags & (IN_MEMORY | AT_END)) {
    f->flags |= AT_END;
    return EOF;
  }
  /* Show what was asked before waiting for the answer. */
  if (f->flags & (BY_LINE | UNBUFFERED) && standard[1].flags & BY_LINE) __write_out(&standard[1]);
  n = read(f->fd, f->buffer, f->size);
  if (n <= 0) {
    f->flags |= n < 0 ? FAILED : AT_END;
    return EOF;
  }
  f->next = f->buffer;
  f->last = f->buffer + n;
  return *f->next++;
}

int fgetc(FILE *f)
{
  if (f->next < f->last) return *f->next++;
  return __fill(f);
}

size_t fread(void *to, size_t size, size_t count, FILE *f)
{
  char *p = to;
  size_t left = size * count;

  if (!left) return 0;
  if (__start_reading(f) < 0) return 0;
  while (left) {
    size_t n = f->last - f->next;
    if (n) {
      if (n > left) n = left;
      memcpy(p, f->next, n);
      f->next += n;
    } else if (left >= f->size && !(f->flags & (IN_MEMORY | AT_END | BY_LINE | UNBUFFERED))) {
      long r = read(f->fd, p, left);    /* too much for the buffer: no need for it */
      if (r <= 0) {
        f->flags |= r < 0 ? FAILED : AT_END;
        break;
      }
      n = r;
    } else {
      int c = __fill(f);
      if (c == EOF) break;
      *p = c;
      n = 1;
    }
    p += n;
    left -= n;
  }
  return (size * count - left) / size;
}

int ungetc(int c, FILE *f)
{
  if (c == EOF || __start_reading(f) < 0) return EOF;
  if (f->next > f->buffer && f->next[-1] == (unsigned char)c) {
    f->next--;                          /* most often. The text of sscanf is read only */
  } else {
    if (f->flags & IN_MEMORY || f->next == f->buffer - UNGET) return EOF;
    *--f->next = c;
  }
  f->flags &= ~AT_END;
  return (unsigned char)c;
}

/* ---- Writing ---- */

/* All of it, or an error. */
static int write_all(FILE *f, const unsigned char *p, size_t n)
{
  while (n) {
    long r = write(f->fd, p, n);
    if (r < 0) {
      f->flags |= FAILED;
      return -1;
    }
    p += r;
    n -= r;
  }
  return 0;
}

/* Empties the buffer into the file. */
int __write_out(FILE *f)
{
  size_t n;

  if (!(f->flags & WRITING)) return 0;
  n = f->free - f->buffer;
  f->free = f->buffer;
  return write_all(f, f->buffer, n);
}

static int start_writing(FILE *f)
{
  prepare(f);
  if (!(f->flags & CAN_WRITE)) {
    errno = EBADF;
    f->flags |= FAILED;
    return -1;
  }
  if (f->flags & READING && __sync(f) < 0 && errno != ESPIPE) return -1;
  if (!(f->flags & WRITING)) {
    f->flags = (f->flags | WRITING) & ~AT_END;
    f->free = f->buffer;
    /* fputc must look at each byte when there is something to do after some of them */
    f->full = f->flags & (BY_LINE | UNBUFFERED) ? f->buffer : f->buffer + f->size;
  }
  return 0;
}

size_t fwrite(const void *from, size_t size, size_t count, FILE *f)
{
  const unsigned char *p = from;
  size_t n = size * count, now;

  if (!n) return 0;
  if (start_writing(f) < 0) return 0;
  if (f->flags & UNBUFFERED) return write_all(f, p, n) < 0 ? 0 : count;
  if (n > (size_t)(f->buffer + f->size - f->free)) {
    if (__write_out(f) < 0) return 0;
    if (n >= f->size) return write_all(f, p, n) < 0 ? 0 : count;
  }
  memcpy(f->free, p, n);
  f->free += n;
  if (f->flags & BY_LINE) {
    /* up to the last end of line */
    for (now = f->free - f->buffer; now && f->buffer[now - 1] != '\n'; now--) ;
    if (now) {
      n = f->free - f->buffer - now;
      if (write_all(f, f->buffer, now) < 0) return 0;
      memmove(f->buffer, f->buffer + now, n);
      f->free = f->buffer + n;
    }
  }
  return count;
}

int fputc(int c, FILE *f)
{
  unsigned char byte = c;
  if (f->free < f->full) return *f->free++ = byte;
  return fwrite(&byte, 1, 1, f) ? byte : EOF;
}

/* ---- Position, opening and closing ---- */

/* Makes the file agree with the stream: writes what waits in the buffer, or gives back
   what was read in advance. Then the buffer is not used for anything. */
int __sync(FILE *f)
{
  int r = 0;

  if (f->flags & WRITING) {
    r = __write_out(f);
  } else if (f->flags & READING && f->next != f->last && !(f->flags & IN_MEMORY)) {
    if (lseek(f->fd, f->next - f->last, SEEK_CUR) < 0) r = -1;
  }
  f->next = f->last = f->free = f->full = 0;
  f->flags &= ~(READING | WRITING);
  return r;
}

int fflush(FILE *f)
{
  int r = 0;

  if (f) {
    if (f->flags & READING) {
      int saved = errno;                /* a pipe or a terminal keeps what was read */
      if (f->next != f->last && lseek(f->fd, 0, SEEK_CUR) < 0) {
        errno = saved;
        return 0;
      }
    }
    if (f->flags & WRITING) return __write_out(f);
    return __sync(f);
  }
  if (__write_out(&standard[1]) < 0) r = -1;
  if (__write_out(&standard[2]) < 0) r = -1;
  for (f = __streams; f; f = f->older) if (__write_out(f) < 0) r = -1;
  return r;
}

void __stdio_exit(void)
{
  int i;
  FILE *f;
  for (i = 0; i < 3; i++) __sync(&standard[i]);
  for (f = __streams; f; f = f->older) __sync(f);
}

off_t ftello(FILE *f)
{
  off_t at;

  prepare(f);
  /* what waits in the buffer will be written at the end */
  at = lseek(f->fd, 0, f->flags & APPEND && f->free > f->buffer ? SEEK_END : SEEK_CUR);
  if (at < 0) return -1;
  if (f->flags & READING) at -= f->last - f->next;
  if (f->flags & WRITING) at += f->free - f->buffer;
  return at;
}

int fseeko(FILE *f, off_t to, int from)
{
  prepare(f);
  if (f->flags & WRITING) {
    if (__sync(f) < 0) return -1;
  } else if (f->flags & READING) {
    /* where the program thinks it is */
    if (from == SEEK_CUR) to -= f->last - f->next;
  }
  if (lseek(f->fd, to, from) < 0) return -1;
  f->next = f->last = 0;
  f->flags &= ~(READING | AT_END);
  return 0;
}

/* What fopen and the others accept: r, w or a, then + b x e. */
int __parse_mode(const char *mode, int *flags)
{
  int how;

  if (*mode == 'r') how = O_RDONLY;
  else if (*mode == 'w') how = O_WRONLY | O_CREAT | O_TRUNC;
  else if (*mode == 'a') how = O_WRONLY | O_CREAT | O_APPEND;
  else {
    errno = EINVAL;
    return -1;
  }
  *flags = *mode == 'r' ? CAN_READ : *mode == 'w' ? CAN_WRITE : CAN_WRITE | APPEND;
  while (*++mode && *mode != ',') {
    if (*mode == '+') {
      how = (how & ~O_ACCMODE) | O_RDWR;
      *flags |= CAN_READ | CAN_WRITE;
    }
    if (*mode == 'x') how |= O_EXCL;
    if (*mode == 'e') how |= O_CLOEXEC;
  }
  return how;
}

FILE *__new_stream(int fd, int flags)
{
  FILE *f = calloc(1, sizeof *f);
  if (!f) return 0;
  f->fd = fd;
  f->flags = flags;
  f->older = __streams;
  if (__streams) __streams->newer = f;
  __streams = f;
  return f;
}

/* For the mode "a", ftell must give the size of the file even before the first write. This is
   not a mistake for a pipe, so errno does not change. */
static void start_at_end(int fd, int flags)
{
  if (flags & APPEND && !(flags & CAN_READ)) SYSCALL3(lseek, fd, 0, SEEK_END);
}

FILE *fopen(const char *name, const char *mode)
{
  int flags, fd, how = __parse_mode(mode, &flags);
  FILE *f;

  if (how < 0) return 0;
  fd = open(name, how, 0666);
  if (fd < 0) return 0;
  start_at_end(fd, flags);
  f = __new_stream(fd, flags);
  if (!f) close(fd);
  return f;
}

FILE *fdopen(int fd, const char *mode)
{
  int flags, how = __parse_mode(mode, &flags);
  int now;

  if (how < 0) return 0;
  now = fcntl(fd, F_GETFL);
  if (now < 0) return 0;
  if ((now & O_ACCMODE) != O_RDWR && (now & O_ACCMODE) != (how & O_ACCMODE)) {
    errno = EINVAL;
    return 0;
  }
  if (how & O_APPEND && !(now & O_APPEND)) fcntl(fd, F_SETFL, now | O_APPEND);
  start_at_end(fd, flags);
  return __new_stream(fd, flags);
}

FILE *freopen(const char *name, const char *mode, FILE *f)
{
  int flags, fd, how = __parse_mode(mode, &flags);
  int saved = errno;

  prepare(f);
  __sync(f);
  errno = saved;
  if (how < 0) {
    fclose(f);
    return 0;
  }
  if (name) {
    fd = open(name, how, 0666);
    if (fd < 0) {
      saved = errno;
      fclose(f);
      errno = saved;
      return 0;
    }
    /* The same number, as programs expect it for the standard streams. */
    if (f->fd < 0) {
      f->fd = fd;
    } else if (fd != f->fd) {
      dup3(fd, f->fd, how & O_CLOEXEC);
      close(fd);
    }
  }
  start_at_end(f->fd, flags);
  release_buffer(f);
  f->flags = flags | (f == &standard[2] ? UNBUFFERED : 0);
  return f;
}

int fclose(FILE *f)
{
  int r, saved = errno;

  prepare(f);
  if (f->flags & READING) {
    __sync(f);                          /* no error if there is no position */
    errno = saved;
    r = 0;
  } else {
    r = __sync(f);
  }
  if (f->fd >= 0 && close(f->fd) < 0) r = -1;
  release_buffer(f);
  if (f >= standard && f < standard + 3) {
    f->fd = -1;
    f->flags = READY;                   /* neither read nor write */
    f->buffer = f->small + UNGET;
    f->size = 1;
    return r;
  }
  if (f->older) f->older->newer = f->newer;
  if (f->newer) f->newer->older = f->older;
  else __streams = f->older;
  free(f);
  return r;
}

int setvbuf(FILE *f, char *buffer, int kind, size_t size)
{
  prepare(f);
  if (kind != _IOFBF && kind != _IOLBF && kind != _IONBF) {
    errno = EINVAL;
    return -1;
  }
  if (__sync(f) < 0) return -1;
  release_buffer(f);
  if (kind == _IONBF) f->flags |= UNBUFFERED;
  if (kind == _IOLBF) f->flags |= BY_LINE;
  if (kind != _IONBF && buffer && size > UNGET) {
    f->buffer = (unsigned char *)buffer + UNGET;
    f->size = size - UNGET;
    f->flags |= READY;
  } else {
    prepare(f);
    if (kind == _IOFBF) f->flags &= ~BY_LINE;
  }
  return 0;
}

int fileno(FILE *f)
{
  prepare(f);
  if (f->fd < 0) {
    errno = EBADF;
    return -1;
  }
  return f->fd;
}

int feof(FILE *f)
{
  return (f->flags & AT_END) != 0;
}

int ferror(FILE *f)
{
  return (f->flags & FAILED) != 0;
}

void clearerr(FILE *f)
{
  f->flags &= ~(AT_END | FAILED);
}
