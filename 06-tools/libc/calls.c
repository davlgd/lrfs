/* System calls that few programs of steps 6 to 8 make: socket and connect are for the GCC of step 8. */

#include "libc.h"
#include <poll.h>
#include <stdarg.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/socket.h>

int connect(int fd, const struct sockaddr *to, socklen_t size)
{
  return CALL3(connect, fd, to, size);
}

int mincore(void *start, size_t size, unsigned char *present)
{
  return CALL3(mincore, start, size, present);
}

int ppoll(struct pollfd *list, nfds_t n, const struct timespec *wait, const sigset_t *mask)
{
  struct timespec copy;                 /* the kernel changes it */
  if (wait) copy = *wait;
  return CALL5(ppoll, list, n, wait ? &copy : 0, mask, 8);
}

int prctl(int what, ...)
{
  va_list list;
  long a, b, c, d;
  va_start(list, what);
  a = va_arg(list, long), b = va_arg(list, long), c = va_arg(list, long), d = va_arg(list, long);
  va_end(list);
  return CALL5(prctl, what, a, b, c, d);
}

int socket(int family, int type, int protocol)
{
  return CALL3(socket, family, type, protocol);
}
