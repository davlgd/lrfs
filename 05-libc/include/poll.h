#ifndef _POLL_H
#define _POLL_H

#include <sys/cdefs.h>
#include <signal.h>
#include <time.h>

__BEGIN_DECLS

struct pollfd {
  int fd;
  short events;
  short revents;
};
typedef unsigned long nfds_t;

#define POLLIN 1
#define POLLPRI 2
#define POLLOUT 4
#define POLLERR 8
#define POLLHUP 16
#define POLLNVAL 32

int poll(struct pollfd *, nfds_t, int);
int ppoll(struct pollfd *, nfds_t, const struct timespec *, const sigset_t *);

__END_DECLS

#endif
