#ifndef _SYS_SOCKET_H
#define _SYS_SOCKET_H
/* BusyBox declares its network functions even when they are not there. */
#include <stdint.h>
typedef unsigned socklen_t;
typedef unsigned short sa_family_t;
enum { SOCK_STREAM = 1, SOCK_DGRAM, SOCK_RAW, SOCK_RDM, SOCK_SEQPACKET };
enum { AF_UNSPEC, AF_UNIX, AF_INET, AF_INET6 = 10 };
struct sockaddr { sa_family_t sa_family; char sa_data[14]; };
struct sockaddr_in { sa_family_t sin_family; char rest[14]; };
#define socket(...) (-1)
#define bind(...) (-1)
#define listen(...) (-1)
#define sendto(...) (-1)
#endif
