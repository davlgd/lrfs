/* Directories, files and names. */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>

static void show(const char *what, long r)
{
  if (r < 0) printf("%s: %s\n", what, strerror(errno));
  else printf("%s: %ld\n", what, r);
}

static void show_stat(const char *name)
{
  struct stat s;
  if (lstat(name, &s) < 0) {
    show(name, -1);
    return;
  }
  if (s.st_mtime > 1500000000) s.st_mtime = s.st_mtim.tv_nsec = 0;      /* just now */
  printf("%s: %o %ld %ld %d%d%d%d %ld.%09ld\n", name, s.st_mode, (long)s.st_nlink, S_ISDIR(s.st_mode) ? 0 : (long)s.st_size,
         S_ISREG(s.st_mode), S_ISDIR(s.st_mode), S_ISLNK(s.st_mode), S_ISFIFO(s.st_mode), (long)s.st_mtime, s.st_mtim.tv_nsec);
}

static int only_even(const struct dirent *d) { return d->d_name[0] != '.' && (d->d_name[4] - '0') % 2 == 0; }

static int touch(const char *name, int mode)
{
  int fd = open(name, O_CREAT | O_WRONLY | O_EXCL, mode);
  struct utimbuf t;
  if (fd < 0) return -1;
  write(fd, name, strlen(name));
  t.actime = 1000000;
  t.modtime = 1234567890;
  utime(name, &t);
  return close(fd);
}

int main(void)
{
  char name[PATH_MAX], real[PATH_MAX], start[PATH_MAX];
  struct dirent *d, **list;
  struct stat s;
  struct statvfs v;
  struct timeval tv[2];
  struct timespec ts[2];
  DIR *dir;
  long at, sum;
  int i, n;

  umask(027);
  getcwd(start, sizeof start);
  show("mkdir", mkdir("dir", 0777));
  show("mkdir", mkdir("dir", 0777));
  show("chdir", chdir("dir"));
  for (i = 0; i < 1500; i++) {
    sprintf(name, "file%d-with-quite-a-long-name-%d", i, i * i);
    if (touch(name, 0666) < 0) show(name, -1);
  }
  dir = opendir(".");
  for (n = sum = 0; (d = readdir(dir)); n++) sum += strlen(d->d_name) + (d->d_type == DT_REG) + (d->d_ino != 0);
  printf("%d entries %ld\n", n, sum);
  rewinddir(dir);
  for (i = 0; i < 700; i++) readdir(dir);
  at = telldir(dir);
  strcpy(name, readdir(dir)->d_name);
  for (i = 0; i < 300; i++) readdir(dir);
  seekdir(dir, at);
  printf("same place: %d\n", !strcmp(name, readdir(dir)->d_name));
  printf("dirfd: %d\n", dirfd(dir) > 2);
  show("closedir", closedir(dir));
  n = scandir(".", &list, only_even, alphasort);
  printf("scandir: %d\n", n);
  for (i = 0; i < n; i++) {
    if (i < 20) puts(list[i]->d_name);
    free(list[i]);
  }
  free(list);
  for (i = 0; i < 1500; i++) {
    sprintf(name, "file%d-with-quite-a-long-name-%d", i, i * i);
    if (unlink(name) < 0) show(name, -1);
  }
  show("opendir", opendir("nothing") ? 0 : -1);
  touch("plain", 0755);
  show("opendir", opendir("plain") ? 0 : -1);
  show_stat("plain");
  show("chmod", chmod("plain", 04711));
  show_stat("plain");
  show("symlink", symlink("plain", "link"));
  show("link", link("plain", "other"));
  show("mkfifo", mkfifo("fifo", 0600));
  utimes("fifo", (tv[0].tv_sec = tv[1].tv_sec = 5, tv[0].tv_usec = tv[1].tv_usec = 123456, tv));
  ts[0].tv_sec = 7;
  ts[0].tv_nsec = UTIME_NOW;
  ts[1].tv_sec = 7;
  ts[1].tv_nsec = 987654321;
  show("utimensat", utimensat(AT_FDCWD, "link", ts, AT_SYMLINK_NOFOLLOW));
  show_stat("link");
  show_stat("other");
  show_stat("fifo");
  show("stat", stat("link", &s));
  printf("%o\n", s.st_mode);
  n = readlink("link", name, sizeof name);
  printf("readlink: %.*s\n", n, name);
  show("readlink", readlink("plain", name, sizeof name));
  show("truncate", truncate("plain", 2));
  show_stat("other");
  show("access", access("plain", X_OK));
  show("access", access("nothing", R_OK));
  mkdir("sub", 0700);
  mkdir("sub/deep", 0700);
  symlink("../sub/./deep", "sub/way");
  symlink("round", "round");
  {
    static const char *const names[] = { ".", "..", "sub/way/..", "sub//way", "link", "nothing", "sub/nothing", "round", "plain/x", "/", "//", "/..", "", "sub/way/../../link" };
    for (i = 0; i < 14; i++) {
      char *r = realpath(names[i], real);
      n = strlen(start);
      if (!r) show(names[i], -1);
      else printf("%s = %s\n", names[i], !strncmp(r, start, n) ? r + n : r[1] ? "outside" : r);
    }
  }
  strcpy(name, "tempXXXXXX");
  n = mkstemp(name);
  fstat(n, &s);
  printf("mkstemp: %o %d %d\n", s.st_mode, strncmp(name, "temp", 4), strstr(name, "XXXXXX") != 0);
  close(n);
  unlink(name);
  strcpy(name, "bad");
  show("mkstemp", mkstemp(name));
  strcpy(name, "dirXXXXXX");
  printf("mkdtemp: %d\n", mkdtemp(name) == name);
  show("rmdir", rmdir(name));
  show("rmdir", rmdir("sub"));
  show("statvfs", statvfs(".", &v));
  printf("%d %d\n", v.f_bsize > 0, (int)v.f_namemax);
  n = open("plain", O_RDWR | O_APPEND);
  write(n, "abc", 3);
  show("lseek", lseek(n, 0, SEEK_CUR));
  show("pread", pread(n, name, 10, 1));
  show("fchmod", fchmod(n, 0600));
  show("ftruncate", ftruncate(n, 10000));
  show("fsync", fsync(n));
  close(n);
  show_stat("plain");
  show("rename", rename("plain", "sub/moved"));
  show("unlink", unlink("sub/moved"));
  show("unlink", unlink("sub/way"));
  show("unlink", unlink("other"));
  show("unlink", unlink("fifo"));
  show("unlink", unlink("link"));
  show("unlink", unlink("round"));
  show("unlink", unlink("round"));
  show("rmdir", rmdir("sub/deep"));
  show("remove", remove("sub"));
  chdir("..");
  show("getcwd", getcwd(name, sizeof name) ? strcmp(name, start) : -1);
  show("getcwd", getcwd(name, 1) ? 0 : -1);
  show("rmdir", rmdir("dir"));
  show("pathconf", pathconf(".", _PC_NAME_MAX));
  return 0;
}
