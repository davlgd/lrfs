/* Directories. */

#include <dirent.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "libc.h"

struct __DIR {
  int fd;
  int next, last;                       /* what is left in the buffer */
  long at;                              /* the place after the last entry given */
  long buffer[2048];                    /* aligned for the numbers in it */
};

DIR *fdopendir(int fd)
{
  struct stat st;
  DIR *d;

  if (fstat(fd, &st) < 0) return 0;
  if (!S_ISDIR(st.st_mode)) {
    errno = ENOTDIR;
    return 0;
  }
  d = malloc(sizeof *d);
  if (!d) return 0;
  d->fd = fd;
  d->next = d->last = 0;
  d->at = 0;
  fcntl(fd, F_SETFD, FD_CLOEXEC);
  return d;
}

DIR *opendir(const char *name)
{
  int fd = open(name, O_RDONLY | O_DIRECTORY | O_NONBLOCK | O_CLOEXEC);
  DIR *d;

  if (fd < 0) return 0;
  d = fdopendir(fd);
  if (!d) close(fd);
  return d;
}

struct dirent *readdir(DIR *d)
{
  struct dirent *entry;

  if (d->next == d->last) {
    long n = CALL3(getdents64, d->fd, d->buffer, sizeof d->buffer);
    if (n <= 0) return 0;
    d->next = 0;
    d->last = n;
  }
  entry = (struct dirent *)((char *)d->buffer + d->next);
  d->next += entry->d_reclen;
  d->at = entry->d_off;
  return entry;
}

int closedir(DIR *d)
{
  int fd = d->fd;
  free(d);
  return close(fd);
}

int dirfd(DIR *d) { return d->fd; }
long telldir(DIR *d) { return d->at; }

void seekdir(DIR *d, long at)
{
  lseek(d->fd, at, SEEK_SET);
  d->next = d->last = 0;
  d->at = at;
}

void rewinddir(DIR *d) { seekdir(d, 0); }

int alphasort(const struct dirent **a, const struct dirent **b)
{
  return strcmp((*a)->d_name, (*b)->d_name);
}

int scandir(const char *name, struct dirent ***result, int (*wanted)(const struct dirent *),
            int (*compare)(const struct dirent **, const struct dirent **))
{
  DIR *d = opendir(name);
  struct dirent *entry, *copy, **list = 0;
  size_t n = 0, room = 0;
  int saved = errno;

  if (!d) return -1;
  for (;;) {
    errno = 0;
    entry = readdir(d);
    if (!entry) break;
    if (wanted && !wanted(entry)) continue;
    if (n == room) {
      struct dirent **more = realloc(list, (room = room * 2 + 32) * sizeof *list);
      if (!more) break;
      list = more;
    }
    copy = malloc(entry->d_reclen);
    if (!copy) break;
    list[n++] = memcpy(copy, entry, entry->d_reclen);
  }
  if (errno) {
    saved = errno;
    while (n) free(list[--n]);
    free(list);
    closedir(d);
    errno = saved;
    return -1;
  }
  closedir(d);
  errno = saved;
  if (compare) qsort(list, n, sizeof *list, (int (*)(const void *, const void *))compare);
  *result = list;
  return n;
}
