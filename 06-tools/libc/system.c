/* What the system is and allows. */

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <unistd.h>
#include "libc.h"

int getpagesize(void) { return 4096; }

int getdtablesize(void)
{
  struct rlimit limit;
  if (getrlimit(RLIMIT_NOFILE, &limit) < 0 || limit.rlim_cur > INT_MAX) return OPEN_MAX;
  return limit.rlim_cur;
}

int get_nprocs(void)
{
  unsigned long mask[16];
  long bytes = SYSCALL3(sched_getaffinity, 0, sizeof mask, mask);
  int count = 0, i;
  for (i = 0; i < bytes * 8; i++) count += mask[i / 64] >> i % 64 & 1;
  return count ? count : 1;
}

long sysconf(int what)
{
  struct sysinfo info;
  struct rlimit limit;

  switch (what) {
    case _SC_ARG_MAX: return ARG_MAX;
    case _SC_CHILD_MAX:
      if (getrlimit(RLIMIT_NPROC, &limit) < 0 || limit.rlim_cur == RLIM_INFINITY) return -1;
      return limit.rlim_cur;
    case _SC_CLK_TCK: return 100;
    case _SC_NGROUPS_MAX: return NGROUPS_MAX;
    case _SC_OPEN_MAX: return getdtablesize();
    case _SC_STREAM_MAX: return 1024;
    case _SC_TZNAME_MAX: return _POSIX_TZNAME_MAX;
    case _SC_JOB_CONTROL: case _SC_SAVED_IDS: return 1;
    case _SC_VERSION: case _SC_2_VERSION: return _POSIX_VERSION;
    case _SC_PAGESIZE: return 4096;
    case _SC_IOV_MAX: return IOV_MAX;
    case _SC_LINE_MAX: return LINE_MAX;
    case _SC_NPROCESSORS_CONF: case _SC_NPROCESSORS_ONLN: return get_nprocs();
    case _SC_PHYS_PAGES:
      if (sysinfo(&info) < 0) return -1;
      return info.totalram * info.mem_unit / 4096;
    case _SC_AVPHYS_PAGES:
      if (sysinfo(&info) < 0) return -1;
      return info.freeram * info.mem_unit / 4096;
    case _SC_GETPW_R_SIZE_MAX: case _SC_GETGR_R_SIZE_MAX: return 1024;
  }
  errno = EINVAL;
  return -1;
}

long pathconf(const char *name, int what)
{
  (void)name;
  switch (what) {
    case _PC_LINK_MAX: return LINK_MAX;
    case _PC_MAX_CANON: return MAX_CANON;
    case _PC_MAX_INPUT: return MAX_INPUT;
    case _PC_NAME_MAX: return NAME_MAX;
    case _PC_PATH_MAX: return PATH_MAX;
    case _PC_PIPE_BUF: return PIPE_BUF;
    case _PC_CHOWN_RESTRICTED: case _PC_NO_TRUNC: return 1;
    case _PC_VDISABLE: return 0;
  }
  errno = EINVAL;
  return -1;
}

long fpathconf(int fd, int what)
{
  (void)fd;
  return pathconf(0, what);
}

size_t confstr(int what, char *to, size_t size)
{
  static const char path[] = "/usr/bin:/bin";
  if (what != _CS_PATH) {
    errno = EINVAL;
    return 0;
  }
  strxfrm(to, path, size);
  return sizeof path;
}

int gethostname(char *to, size_t size)
{
  struct utsname u;
  if (uname(&u) < 0) return -1;
  if (strlen(u.nodename) >= size) {
    errno = ENAMETOOLONG;
    return -1;
  }
  strcpy(to, u.nodename);
  return 0;
}

long gethostid(void) { return 0; }

int getloadavg(double *load, int n)
{
  struct sysinfo info;
  int i;
  if (sysinfo(&info) < 0) return -1;
  if (n > 3) n = 3;
  for (i = 0; i < n; i++) load[i] = info.loads[i] / 65536.0;
  return n;
}
