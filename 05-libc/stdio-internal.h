/* The streams, for the files that implement stdio. */

#ifndef STDIO_INTERNAL_H
#define STDIO_INTERNAL_H

#include <stddef.h>

/* Room kept before the buffer, for ungetc. */
#define UNGET 8

struct __FILE {
  unsigned char *next, *last;           /* read: what is in the buffer and not given yet */
  unsigned char *free, *full;           /* write: where the next byte goes, while < full */
  unsigned char *buffer;
  size_t size;
  int fd;
  int flags;
  int pid;                              /* popen */
  struct __FILE *older, *newer;         /* the list of open streams */
  unsigned char small[UNGET + 1];       /* the buffer of a stream that should have none */
};
#define __FILE_IS_KNOWN

#include <stdio.h>
#include "libc.h"

/* flags */
enum {
  CAN_READ = 1, CAN_WRITE = 2,
  READING = 4, WRITING = 8,             /* what the buffer is used for now */
  AT_END = 16, FAILED = 32,
  UNBUFFERED = 64, BY_LINE = 128,
  READY = 256,                          /* the kind of buffer has been chosen */
  OWN_BUFFER = 512,                     /* to free */
  IN_MEMORY = 1024,                     /* there is no file, only the buffer: sscanf */
  APPEND = 2048                         /* all is written at the end */
};

extern FILE *__streams;

int __start_reading(FILE *f);
int __fill(FILE *f);
int __write_out(FILE *f);
int __sync(FILE *f);
FILE *__new_stream(int fd, int flags);
int __parse_mode(const char *mode, int *flags);

/* Where printf writes: to a stream, or to a string of limited size. */
struct out {
  FILE *stream;
  char *string;
  size_t room;
  size_t count;                         /* all the bytes, even without enough room */
  int failed;
  va_list args;
};
int __format(struct out *o, const char *format);

#endif
