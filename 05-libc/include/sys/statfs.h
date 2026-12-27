#ifndef _SYS_STATFS_H
#define _SYS_STATFS_H

#include <sys/types.h>

__BEGIN_DECLS

typedef struct {
  int __val[2];
} fsid_t;

struct statfs {
  long f_type;
  long f_bsize;
  fsblkcnt_t f_blocks;
  fsblkcnt_t f_bfree;
  fsblkcnt_t f_bavail;
  fsfilcnt_t f_files;
  fsfilcnt_t f_ffree;
  fsid_t f_fsid;
  long f_namelen;
  long f_frsize;
  long f_flags;
  long __spare[4];
};

int statfs(const char *, struct statfs *);
int fstatfs(int, struct statfs *);

__END_DECLS

#endif
