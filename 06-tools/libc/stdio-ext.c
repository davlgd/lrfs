/* What a stream is doing, for programs that would otherwise look inside. */

#include "stdio-internal.h"
#include <stdio_ext.h>

size_t __fbufsize(FILE *f) { return f->size; }
size_t __fpending(FILE *f) { return f->flags & WRITING ? f->free - f->buffer : 0; }
size_t __freadahead(FILE *f) { return f->flags & READING ? f->last - f->next : 0; }
int __flbf(FILE *f) { return (f->flags & BY_LINE) != 0; }
int __freadable(FILE *f) { return fileno(f) >= 0 && f->flags & CAN_READ; }
int __fwritable(FILE *f) { return fileno(f) >= 0 && f->flags & CAN_WRITE; }
int __freading(FILE *f) { return (f->flags & READING) || !(f->flags & CAN_WRITE); }
int __fwriting(FILE *f) { return (f->flags & WRITING) || !(f->flags & CAN_READ); }
int __fsetlocking(FILE *f, int how) { (void)f; (void)how; return FSETLOCKING_INTERNAL; }
void __fseterr(FILE *f) { f->flags |= FAILED; }
void _flushlbf(void) { fflush(0); }

void __fpurge(FILE *f)
{
  f->next = f->last = f->free = f->full = 0;
  f->flags &= ~(READING | WRITING);
}
