#ifndef _SYS_PARAM_H
#define _SYS_PARAM_H

#include <limits.h>
#include <sys/types.h>
#include <endian.h>

#define MAXPATHLEN PATH_MAX
#define MAXSYMLINKS SYMLOOP_MAX
#define MAXHOSTNAMELEN HOST_NAME_MAX
#define NGROUPS NGROUPS_MAX
#define NOFILE 256
#define NCARGS ARG_MAX
#define DEV_BSIZE 512
#define EXEC_PAGESIZE 4096
#ifndef HZ
# define HZ 100
#endif

#ifndef MIN
# define MIN(a, b) ((a) < (b) ? (a) : (b))
# define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#define howmany(n, d) (((n) + (d) - 1) / (d))
#define roundup(n, d) (howmany(n, d) * (d))

#endif
