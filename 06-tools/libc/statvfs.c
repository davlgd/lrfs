#include <sys/statfs.h>
#include <sys/statvfs.h>

static int convert(int r, const struct statfs *from, struct statvfs *to)
{
  if (r < 0) return r;
  to->f_bsize = from->f_bsize;
  to->f_frsize = from->f_frsize ? from->f_frsize : from->f_bsize;
  to->f_blocks = from->f_blocks;
  to->f_bfree = from->f_bfree;
  to->f_bavail = from->f_bavail;
  to->f_files = from->f_files;
  to->f_ffree = to->f_favail = from->f_ffree;
  to->f_fsid = (unsigned int)from->f_fsid.__val[0] | (unsigned long)from->f_fsid.__val[1] << 32;
  to->f_flag = from->f_flags & 0xf1f;   /* the others are not for programs */
  to->f_namemax = from->f_namelen;
  return 0;
}

int statvfs(const char *name, struct statvfs *st)
{
  struct statfs s;
  return convert(statfs(name, &s), &s, st);
}

int fstatvfs(int fd, struct statvfs *st)
{
  struct statfs s;
  return convert(fstatfs(fd, &s), &s, st);
}
