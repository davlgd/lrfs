#ifndef _SYS_SELECT_H
#define _SYS_SELECT_H

#include <sys/types.h>

__BEGIN_DECLS

#define FD_SETSIZE 1024
#define NFDBITS 64
typedef unsigned long fd_mask;
typedef struct {
  unsigned long fds_bits[16];
} fd_set;

#define FD_SET(fd, set) ((void)((set)->fds_bits[(fd) / 64] |= 1UL << (fd) % 64))
#define FD_CLR(fd, set) ((void)((set)->fds_bits[(fd) / 64] &= ~(1UL << (fd) % 64)))
#define FD_ISSET(fd, set) (((set)->fds_bits[(fd) / 64] >> (fd) % 64 & 1) != 0)
#define FD_ZERO(set) \
  do { int __i; for (__i = 0; __i < 16; __i++) (set)->fds_bits[__i] = 0; } while (0)

int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
int pselect(int, fd_set *, fd_set *, fd_set *, const struct timespec *, const sigset_t *);

__END_DECLS

#endif
