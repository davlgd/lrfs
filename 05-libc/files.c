/* System calls on files. */

#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/statfs.h>
#include <sys/uio.h>
#include <poll.h>
#include <unistd.h>
#include "libc.h"

int open(const char *name, int how, ...)
{
  int mode = 0;
  if (how & O_CREAT) {
    va_list args;
    va_start(args, how);
    mode = va_arg(args, int);
    va_end(args);
  }
  return CALL3(open, name, how, mode);
}

int openat(int dir, const char *name, int how, ...)
{
  int mode = 0;
  if (how & O_CREAT) {
    va_list args;
    va_start(args, how);
    mode = va_arg(args, int);
    va_end(args);
  }
  return CALL4(openat, dir, name, how, mode);
}

int fcntl(int fd, int command, ...)
{
  va_list args;
  long arg;
  va_start(args, command);
  arg = va_arg(args, long);
  va_end(args);
  return CALL3(fcntl, fd, command, arg);
}

int ioctl(int fd, unsigned long command, ...)
{
  va_list args;
  long arg;
  va_start(args, command);
  arg = va_arg(args, long);
  va_end(args);
  return CALL3(ioctl, fd, command, arg);
}

int creat(const char *name, mode_t mode) { return CALL2(creat, name, mode); }
int close(int fd) { return CALL1(close, fd); }
ssize_t read(int fd, void *to, size_t n) { return CALL3(read, fd, to, n); }
ssize_t write(int fd, const void *from, size_t n) { return CALL3(write, fd, from, n); }
ssize_t pread(int fd, void *to, size_t n, off_t at) { return CALL4(pread64, fd, to, n, at); }
ssize_t pwrite(int fd, const void *from, size_t n, off_t at) { return CALL4(pwrite64, fd, from, n, at); }
ssize_t readv(int fd, const struct iovec *v, int n) { return CALL3(readv, fd, v, n); }
ssize_t writev(int fd, const struct iovec *v, int n) { return CALL3(writev, fd, v, n); }
off_t lseek(int fd, off_t to, int from) { return CALL3(lseek, fd, to, from); }
int dup(int fd) { return CALL1(dup, fd); }
int dup2(int fd, int to) { return CALL2(dup2, fd, to); }
int dup3(int fd, int to, int flags) { return CALL3(dup3, fd, to, flags); }
int pipe(int *fds) { return CALL1(pipe, fds); }
int pipe2(int *fds, int flags) { return CALL2(pipe2, fds, flags); }
int fsync(int fd) { return CALL1(fsync, fd); }
int fdatasync(int fd) { return CALL1(fdatasync, fd); }
void sync(void) { CALL0(sync); }
int truncate(const char *name, off_t n) { return CALL2(truncate, name, n); }
int ftruncate(int fd, off_t n) { return CALL2(ftruncate, fd, n); }
int flock(int fd, int how) { return CALL2(flock, fd, how); }
int posix_fadvise(int fd, off_t from, off_t n, int advice) { return -SYSCALL6(fadvise64, fd, from, n, advice, 0, 0); }
int posix_fallocate(int fd, off_t from, off_t n) { return -SYSCALL6(fallocate, fd, 0, from, n, 0, 0); }

int access(const char *name, int how) { return CALL2(access, name, how); }
int link(const char *from, const char *to) { return CALL2(link, from, to); }
int linkat(int dir, const char *from, int to_dir, const char *to, int flags) { return CALL5(linkat, dir, from, to_dir, to, flags); }
int symlink(const char *text, const char *name) { return CALL2(symlink, text, name); }
int symlinkat(const char *text, int dir, const char *name) { return CALL3(symlinkat, text, dir, name); }
ssize_t readlink(const char *name, char *to, size_t n) { return CALL3(readlink, name, to, n); }
ssize_t readlinkat(int dir, const char *name, char *to, size_t n) { return CALL4(readlinkat, dir, name, to, n); }
int unlink(const char *name) { return CALL1(unlink, name); }
int unlinkat(int dir, const char *name, int flags) { return CALL3(unlinkat, dir, name, flags); }
int rmdir(const char *name) { return CALL1(rmdir, name); }
int rename(const char *from, const char *to) { return CALL2(rename, from, to); }
int chdir(const char *name) { return CALL1(chdir, name); }
int fchdir(int fd) { return CALL1(fchdir, fd); }
int chroot(const char *name) { return CALL1(chroot, name); }
int chown(const char *name, uid_t uid, gid_t gid) { return CALL3(chown, name, uid, gid); }
int fchown(int fd, uid_t uid, gid_t gid) { return CALL3(fchown, fd, uid, gid); }
int lchown(const char *name, uid_t uid, gid_t gid) { return CALL3(lchown, name, uid, gid); }
int fchownat(int dir, const char *name, uid_t uid, gid_t gid, int flags) { return CALL5(fchownat, dir, name, uid, gid, flags); }

int stat(const char *name, struct stat *st) { return CALL2(stat, name, st); }
int lstat(const char *name, struct stat *st) { return CALL2(lstat, name, st); }
int fstat(int fd, struct stat *st) { return CALL2(fstat, fd, st); }
int fstatat(int dir, const char *name, struct stat *st, int flags) { return CALL4(newfstatat, dir, name, st, flags); }
int chmod(const char *name, mode_t mode) { return CALL2(chmod, name, mode); }
int fchmod(int fd, mode_t mode) { return CALL2(fchmod, fd, mode); }
int mkdir(const char *name, mode_t mode) { return CALL2(mkdir, name, mode); }
int mkdirat(int dir, const char *name, mode_t mode) { return CALL3(mkdirat, dir, name, mode); }
int mknod(const char *name, mode_t mode, dev_t dev) { return CALL3(mknod, name, mode, dev); }
int mknodat(int dir, const char *name, mode_t mode, dev_t dev) { return CALL4(mknodat, dir, name, mode, dev); }
int mkfifo(const char *name, mode_t mode) { return mknod(name, mode | S_IFIFO, 0); }
int mkfifoat(int dir, const char *name, mode_t mode) { return mknodat(dir, name, mode | S_IFIFO, 0); }
mode_t umask(mode_t mode) { return CALL1(umask, mode); }
int statfs(const char *name, struct statfs *st) { return CALL2(statfs, name, st); }
int fstatfs(int fd, struct statfs *st) { return CALL2(fstatfs, fd, st); }

/* The kernel does not know these flags: only what it can do is accepted. */
int fchmodat(int dir, const char *name, mode_t mode, int flags)
{
  if (flags) {
    errno = EOPNOTSUPP;
    return -1;
  }
  return CALL3(fchmodat, dir, name, mode);
}

int faccessat(int dir, const char *name, int how, int flags)
{
  struct stat st;
  int allowed;

  if (!flags || (flags == AT_EACCESS && getuid() == geteuid() && getgid() == getegid()))
    return CALL3(faccessat, dir, name, how);
  if (fstatat(dir, name, &st, flags & AT_SYMLINK_NOFOLLOW) < 0) return -1;
  if (how == F_OK) return 0;
  if (geteuid() == 0) allowed = S_ISDIR(st.st_mode) || st.st_mode & 0111 ? 7 : 6;
  else if (st.st_uid == geteuid()) allowed = st.st_mode >> 6;
  else if (st.st_gid == getegid()) allowed = st.st_mode >> 3;
  else allowed = st.st_mode;
  if ((allowed & how) == how) return 0;
  errno = EACCES;
  return -1;
}

int lockf(int fd, int command, off_t n)
{
  struct flock lock;

  lock.l_type = command == F_ULOCK ? F_UNLCK : F_WRLCK;
  lock.l_whence = SEEK_CUR;
  lock.l_start = 0;
  lock.l_len = n;
  if (command == F_TEST) {
    if (fcntl(fd, F_GETLK, &lock) < 0) return -1;
    if (lock.l_type == F_UNLCK || lock.l_pid == getpid()) return 0;
    errno = EACCES;
    return -1;
  }
  return fcntl(fd, command == F_LOCK ? F_SETLKW : F_SETLK, &lock);
}

int remove(const char *name)
{
  int saved = errno;
  if (unlink(name) == 0) return 0;
  if (errno != EISDIR && errno != EPERM) return -1;
  errno = saved;
  return rmdir(name);
}

int select(int n, fd_set *r, fd_set *w, fd_set *e, struct timeval *wait) { return CALL5(select, n, r, w, e, wait); }
int poll(struct pollfd *list, nfds_t n, int wait) { return CALL3(poll, list, n, wait); }

int pselect(int n, fd_set *r, fd_set *w, fd_set *e, const struct timespec *wait, const sigset_t *mask)
{
  struct timespec copy;                 /* the kernel changes it */
  long signals[2];

  if (wait) copy = *wait;
  signals[0] = (long)mask;
  signals[1] = 8;
  return CALL6(pselect6, n, r, w, e, wait ? &copy : 0, signals);
}
