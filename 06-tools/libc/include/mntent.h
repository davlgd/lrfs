#ifndef _MNTENT_H
#define _MNTENT_H

/* BusyBox wants this header, but uses nothing of it here. */
#include <paths.h>
#include <stdio.h>

struct mntent {
  char *mnt_fsname;
  char *mnt_dir;
  char *mnt_type;
  char *mnt_opts;
  int mnt_freq;
  int mnt_passno;
};

#endif
