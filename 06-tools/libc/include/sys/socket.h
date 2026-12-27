#ifndef _SYS_SOCKET_H
#define _SYS_SOCKET_H

#include <sys/types.h>

__BEGIN_DECLS

/* Only what a program needs to talk to another one, on the same machine. */
#define AF_UNIX 1
#define SOCK_STREAM 1

typedef unsigned short sa_family_t;
struct sockaddr {
  sa_family_t sa_family;
  char sa_data[14];
};

int socket(int, int, int);
int connect(int, const struct sockaddr *, socklen_t);

__END_DECLS

#endif
