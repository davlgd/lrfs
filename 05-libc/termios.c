/* Terminals. */

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#include "libc.h"

int tcgetattr(int fd, struct termios *t)
{
  memset(t, 0, sizeof *t);
  return ioctl(fd, TCGETS, t);
}

int tcsetattr(int fd, int when, const struct termios *t)
{
  if (when < TCSANOW || when > TCSAFLUSH) {
    errno = EINVAL;
    return -1;
  }
  return ioctl(fd, TCSETS + when, t);
}

int tcdrain(int fd) { return ioctl(fd, TCSBRK, 1); }
int tcsendbreak(int fd, int duration) { (void)duration; return ioctl(fd, TCSBRK, 0); }
int tcflow(int fd, int what) { return ioctl(fd, TCXONC, what); }
int tcflush(int fd, int what) { return ioctl(fd, TCFLSH, what); }
int tcsetpgrp(int fd, pid_t group) { return ioctl(fd, TIOCSPGRP, &group); }

pid_t tcgetpgrp(int fd)
{
  int group;
  return ioctl(fd, TIOCGPGRP, &group) < 0 ? -1 : group;
}

pid_t tcgetsid(int fd)
{
  int session;
  return ioctl(fd, 0x5429, &session) < 0 ? -1 : session;        /* TIOCGSID */
}

speed_t cfgetospeed(const struct termios *t) { return t->c_cflag & CBAUD; }
speed_t cfgetispeed(const struct termios *t) { return t->c_cflag & CBAUD; }

int cfsetospeed(struct termios *t, speed_t speed)
{
  if (speed & ~CBAUD) {
    errno = EINVAL;
    return -1;
  }
  t->c_cflag = (t->c_cflag & ~CBAUD) | speed;
  return 0;
}

int cfsetispeed(struct termios *t, speed_t speed) { return speed ? cfsetospeed(t, speed) : 0; }
int cfsetspeed(struct termios *t, speed_t speed) { return cfsetospeed(t, speed); }

void cfmakeraw(struct termios *t)
{
  t->c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
  t->c_oflag &= ~OPOST;
  t->c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
  t->c_cflag = (t->c_cflag & ~(CSIZE | PARENB)) | CS8;
  t->c_cc[VMIN] = 1;
  t->c_cc[VTIME] = 0;
}

int isatty(int fd)
{
  struct termios t;
  return tcgetattr(fd, &t) == 0;
}

/* The file of a directory that is this terminal. */
static int search(const char *dir, const struct stat *wanted, char *to, size_t size)
{
  DIR *d = opendir(dir);
  struct dirent *entry;
  struct stat st;
  int found = 0;

  if (!d) return 0;
  while (!found && (entry = readdir(d))) {
    if ((size_t)snprintf(to, size, "%s/%s", dir, entry->d_name) >= size) continue;
    if (lstat(to, &st) == 0 && S_ISCHR(st.st_mode) && st.st_rdev == wanted->st_rdev) found = 1;
  }
  closedir(d);
  return found;
}

int ttyname_r(int fd, char *to, size_t size)
{
  int saved = errno, r = 0;
  struct stat st;

  if (!isatty(fd) || fstat(fd, &st) < 0) r = errno;
  else if (!search("/dev/pts", &st, to, size) && !search("/dev", &st, to, size)) r = ENOENT;
  errno = saved;
  return r;
}

char *ttyname(int fd)
{
  static char name[64];
  int r = ttyname_r(fd, name, sizeof name);
  if (!r) return name;
  errno = r;
  return 0;
}

char *ctermid(char *to)
{
  static char own[L_ctermid];
  return strcpy(to ? to : own, "/dev/tty");
}
