/* The functions that ask something of the system, and that the other programs do not call:
   files by directory, users and groups, sessions, terminals, clocks, memory. What the machine
   decides is not shown, only whether it is plausible. */
#define _GNU_SOURCE
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <grp.h>
#include <limits.h>
#include <malloc.h>
#include <poll.h>
#include <pwd.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static volatile int seen;
static sigjmp_buf back;

static void handler(int n) { seen = n; }
static void on_other_stack(int n) { char here; seen = (long)&here % 1000 + n; siglongjmp(back, 1); }

/* Shows a result, and the error when there is one. */
static void show(const char *what, long result)
{
  if (result == -1) printf("%s: %s\n", what, strerror(errno));
  else printf("%s: %ld\n", what, result);
}

/* Runs the function in a new process, and shows how it ends. */
static void apart(const char *what, void (*function)(void))
{
  int status;
  pid_t pid;
  struct rusage use;
  fflush(stdout);
  if ((pid = fork()) == 0) {
    function();
    fflush(stdout);
    _Exit(0);
  }
  memset(&use, 0, sizeof use);
  printf("%d ", wait4(pid, &status, 0, &use) == pid);
  printf("%s: %x %d\n", what, status, use.ru_minflt > 0);
}

static void files(void)
{
  struct stat st;
  struct statfs fs;
  struct statvfs vfs;
  struct timespec times[2];
  struct timeval old[2];
  struct iovec parts[3];
  struct flock lock;
  char text[PATH_MAX], other[PATH_MAX], *p;
  DIR *d;
  int dir, fd, i, pair[2];

  show("mkdir", mkdir("dir", 0755));
  dir = open("dir", O_RDONLY | O_DIRECTORY);
  fd = openat(dir, "file", O_RDWR | O_CREAT, 0644);
  parts[0].iov_base = "one "; parts[0].iov_len = 4;
  parts[1].iov_base = ""; parts[1].iov_len = 0;
  parts[2].iov_base = "two three"; parts[2].iov_len = 9;
  show("writev", writev(fd, parts, 3));
  show("pwrite", pwrite(fd, "TWO", 3, 4));
  lseek(fd, 2, SEEK_SET);
  memset(text, 0, sizeof text);
  parts[0].iov_base = text; parts[0].iov_len = 3;
  parts[1].iov_base = text + 10; parts[1].iov_len = 20;
  show("readv", readv(fd, parts, 2));
  printf("%s|%s\n", text, text + 10);
  show("fdatasync", fdatasync(fd));
  show("posix_fadvise", posix_fadvise(fd, 0, 0, POSIX_FADV_SEQUENTIAL));
  show("posix_fadvise", posix_fadvise(-1, 0, 0, POSIX_FADV_SEQUENTIAL));
  show("posix_fallocate", posix_fallocate(fd, 0, 100));
  show("posix_fallocate", posix_fallocate(fd, -1, 100));
  fstat(fd, &st);
  printf("%ld\n", (long)st.st_size);

  show("mkdirat", mkdirat(dir, "sub", 0700));
  show("linkat", linkat(dir, "file", dir, "sub/hard", 0));
  show("symlinkat", symlinkat("file", dir, "soft"));
  memset(text, 0, sizeof text);
  show("readlinkat", readlinkat(dir, "soft", text, sizeof text));
  printf("%s\n", text);
  show("fstatat", fstatat(dir, "soft", &st, AT_SYMLINK_NOFOLLOW));
  printf("%d", S_ISLNK(st.st_mode));
  fstatat(dir, "soft", &st, 0);
  printf(" %d %d\n", S_ISREG(st.st_mode), (int)st.st_nlink);
  show("fstatat", fstatat(dir, "none", &st, 0));
  show("faccessat", faccessat(dir, "file", R_OK, 0));
  show("faccessat", faccessat(dir, "none", F_OK, 0));
  show("fchmodat", fchmodat(dir, "file", 0604, 0));
  fstat(fd, &st);
  printf("%o\n", (int)st.st_mode);
  show("eaccess", eaccess("dir/file", R_OK));
  show("euidaccess", euidaccess("dir/none", R_OK));
  show("mkfifoat", mkfifoat(dir, "fifo", 0600));
  show("mknodat", mknodat(dir, "node", S_IFREG | 0600, 0));
  show("mknod", mknod("dir/node", S_IFIFO | 0600, 0));
  show("mknod", mknod("dir/node2", S_IFIFO | 0600, 0));
  show("chown", chown("dir/file", getuid(), getgid()));
  show("chown", chown("dir/none", -1, -1));
  show("lchown", lchown("dir/soft", -1, getgid()));
  show("fchown", fchown(fd, -1, -1));
  show("fchownat", fchownat(dir, "soft", -1, getgid(), AT_SYMLINK_NOFOLLOW));

  times[0].tv_sec = 1000000000; times[0].tv_nsec = 5;
  times[1].tv_sec = 1100000000; times[1].tv_nsec = 7;
  show("futimens", futimens(fd, times));
  fstat(fd, &st);
  printf("%ld %ld %ld\n", (long)st.st_atime, (long)st.st_mtime, (long)st.st_mtim.tv_nsec);
  old[0].tv_sec = 1200000000; old[0].tv_usec = 3;
  old[1].tv_sec = 1300000000; old[1].tv_usec = 4;
  show("futimes", futimes(fd, old));
  fstat(fd, &st);
  printf("%ld %ld %ld\n", (long)st.st_atime, (long)st.st_mtime, (long)st.st_mtim.tv_nsec);
  show("lutimes", lutimes("dir/soft", old));
  lstat("dir/soft", &st);
  printf("%ld %d\n", (long)st.st_mtime, S_ISLNK(st.st_mode));

  show("statfs", statfs(".", &fs));
  show("fstatfs", fstatfs(fd, &fs));
  show("fstatvfs", fstatvfs(fd, &vfs));
  printf("%d %d %d\n", (unsigned long)fs.f_bsize == vfs.f_bsize, vfs.f_namemax == (unsigned long)fs.f_namelen, fs.f_blocks > 0);
  show("statfs", statfs("none", &fs));
  printf("%ld %ld\n", fpathconf(fd, _PC_NAME_MAX), fpathconf(fd, _PC_PIPE_BUF));

  show("flock", flock(fd, LOCK_EX | LOCK_NB));
  i = open("dir/file", O_RDWR);
  show("flock", flock(i, LOCK_EX | LOCK_NB));
  show("flock", flock(fd, LOCK_UN));
  close(i);
  lseek(fd, 0, SEEK_SET);
  show("lockf", lockf(fd, F_LOCK, 10));
  show("lockf", lockf(fd, F_TEST, 10));
  fflush(stdout);
  if (fork() == 0) {                    /* a lock belongs to a process */
    show("lockf", lockf(fd, F_TLOCK, 10));
    show("lockf", lockf(fd, F_TEST, 10));
    lock.l_type = F_WRLCK; lock.l_whence = SEEK_SET; lock.l_start = 0; lock.l_len = 5;
    show("fcntl", fcntl(fd, F_GETLK, &lock));
    printf("%d\n", lock.l_pid == getppid());
    fflush(stdout);
    _Exit(0);
  }
  show("wait3", wait3(&i, 0, 0) > 0);
  show("lockf", lockf(fd, F_ULOCK, 0));
  close(fd);

  show("unlinkat", unlinkat(dir, "sub", 0));
  show("unlinkat", unlinkat(dir, "sub/hard", 0));
  show("unlinkat", unlinkat(dir, "sub", AT_REMOVEDIR));
  d = fdopendir(dup(dir));
  for (i = 0; readdir(d); i++) ;
  printf("%d", i);
  printf(" %d\n", dirfd(d) >= 0);
  closedir(d);

  getcwd(text, sizeof text);
  p = get_current_dir_name();
  printf("%d", strcmp(p, text));
  free(p);
  p = getwd(other);
  printf(" %d\n", strcmp(p, text));
  show("fchdir", fchdir(dir));
  getcwd(other, sizeof other);
  printf("%s\n", other + strlen(text));
  chdir("..");
  close(dir);

  strcpy(text, "maskXXXXXX.txt");
  fd = mkstemps(text, 4);
  printf("%d %d %s", fd >= 0, (int)strlen(text), text + 10);
  printf(" %d", unlink(text));
  close(fd);
  strcpy(text, "maskXXXXXX");
  mktemp(text);
  printf(" %d %d %d\n", strncmp(text, "mask", 4), strcmp(text, "maskXXXXXX") != 0, access(text, F_OK));
  p = tmpnam(0);
  printf("%d", strncmp(p, P_tmpdir "/", 5));
  p = tempnam("/tmp", "abc");
  printf(" %d %d\n", strncmp(p, "/tmp/abc", 8), access(p, F_OK));
  free(p);
  fd = creat("created", 0600);
  show("write", write(fd, "x", 1));
  show("read", read(fd, text, 1));
  show("dup3", dup3(fd, 30, O_CLOEXEC));
  show("fcntl", fcntl(30, F_GETFD));
  show("dup3", dup3(fd, fd, 0));
  close(30);
  close(fd);
  unlink("created");
  show("pipe2", pipe2(pair, O_CLOEXEC | O_NONBLOCK));
  show("fcntl", fcntl(pair[0], F_GETFD));
  show("read", read(pair[0], text, 1));
  write(pair[1], "abc", 3);
  show("ioctl", ioctl(pair[0], FIONREAD, &i));
  printf("%d\n", i);
  close(pair[0]);
  close(pair[1]);
}

static void users(void)
{
  struct passwd *pw;
  struct group *gr;
  gid_t list[100];
  char text[100], names[] = "root,daemon,bin", *p;
  int i, n;

  /* a search during a walk changes neither the walk nor its entry */
  for (setpwent(), i = 0; i < 100 && (pw = getpwent()); i++) {
    strcpy(text, pw->pw_name);
    getpwnam("daemon");
    getpwuid(1);
    if (i > 2) printf("%d", strcmp(text, pw->pw_name));
  }
  endpwent();
  printf(" %d\n", i);
  for (setgrent(), i = 0; i < 100 && (gr = getgrent()); i++) {
    strcpy(text, gr->gr_name);
    getgrnam("bin");
    getgrgid(0);
    if (i > 2) printf("%d", strcmp(text, gr->gr_name));
  }
  endgrent();
  printf(" %d\n", i);
  /* and does not disturb the strtok of the program */
  for (p = strtok(names, ","); p; p = strtok(0, ",")) {
    gr = getgrnam(p);
    printf("%s %d\n", p, gr ? (int)gr->gr_gid : -1);
  }
  n = 100;
  printf("getgrouplist %d", getgrouplist("daemon", 1, list, &n));
  printf(" %d %d\n", n, (int)list[0]);
  n = 0;
  printf("getgrouplist %d", getgrouplist("daemon", 1, list, &n));
  printf(" %d\n", n);
  printf("%d %d\n", getuid() == geteuid(), getgid() == getegid());
  n = getgroups(0, 0);
  printf("%d", n);
  printf(" %d\n", getgroups(100, list) == n);
  /* without a terminal, glibc finds nobody */
  p = getlogin();
  printf("%d", !p || *p);
  n = getlogin_r(text, sizeof text);
  printf(" %d\n", n || *text);
}

/* In a process apart, as they cannot always be undone. */
static void change_user(void)
{
  gid_t list[2] = { 1, 2 };
  show("initgroups", initgroups("daemon", 1));
  show("setgroups", setgroups(2, list));
  show("getgroups", getgroups(0, 0));
  show("setregid", setregid(-1, 2));
  printf("%d\n", (int)getegid());
  show("setegid", setegid(getgid()));
  show("setresgid", setresgid(1, 1, 1));
  show("setgid", setgid(1));
  show("setreuid", setreuid(-1, 2));
  printf("%d\n", (int)geteuid());
  show("seteuid", seteuid(getuid()));
  show("setresuid", setresuid(1, 1, 1));
  show("setuid", setuid(1));
  show("setuid", setuid(0));
  printf("%d %d %d %d\n", (int)getuid(), (int)geteuid(), (int)getgid(), (int)getegid());
}

static void change_root(void)
{
  show("chroot", chroot("dir"));
  chdir("/");
  show("access", access("file", F_OK));
  printf("%d\n", getpwnam("bin") == 0);
}

/* The file of users, with long lines, disappears for one search and comes back: the blocks
   that the program takes in between must not be written by the library. */
static void lost_users(void)
{
  char *blocks[8];
  int i, j, damaged = 0;
  FILE *f;

  if (chroot(".") < 0) return;
  mkdir("etc", 0755);
  f = fopen("/etc/passwd", "w");
  fprintf(f, "one:x:1:1:%0100d:/:/bin/sh\n", 0);
  fprintf(f, "two:x:2:2:%0100d:/:/bin/sh\n", 0);
  fclose(f);
  printf("%d", getpwnam("two") != 0);
  rename("/etc/passwd", "/etc/other");
  printf(" %d", getpwnam("two") == 0);
  for (i = 0; i < 8; i++) memset(blocks[i] = malloc(24), 'A', 24);
  rename("/etc/other", "/etc/passwd");
  printf(" %d", getpwnam("two") != 0);
  for (i = 0; i < 8; i++) for (j = 0; j < 24; j++) damaged += blocks[i][j] != 'A';
  printf(" %d\n", damaged);
  unlink("/etc/passwd");
  rmdir("/etc");
}

static void sessions(void)
{
  pid_t pid;
  int status;
  printf("%d", setpgid(0, 0));
  printf(" %d", getpgrp() == getpid());
  printf(" %d %d", getpgid(0) == getpid(), getsid(0) == getpgid(0));
  printf(" %d\n", setpgrp());
  show("setsid", setsid());             /* refused to the first of a group */
  fflush(stdout);
  if (fork() == 0) {
    printf("%d", setsid() == getpid());
    printf(" %d\n", getsid(0) == getpid());
    fflush(stdout);
    if ((pid = fork()) == 0) {
      alarm(5);
      for (;;) pause();
    }
    signal(SIGTERM, handler);
    killpg(getpgrp(), SIGTERM);         /* to this process and to its child */
    waitpid(pid, &status, 0);
    printf("%d %x\n", seen, status);
    fflush(stdout);
    _Exit(0);
  }
  wait(0);
  show("killpg", killpg(2147483, 0));
}

static void priorities(void)
{
  errno = 0;
  show("nice", nice(3));
  show("getpriority", getpriority(PRIO_PROCESS, 0) == nice(0));
  show("setpriority", setpriority(PRIO_PROCESS, 0, 19));
  show("getpriority", getpriority(PRIO_PROCESS, 0));
  show("setpriority", setpriority(PRIO_PROCESS, 1 << 30, 5));
}

static void terminals(void)
{
  struct termios t;
  char name[100], text[100], *p;
  int control, fd, number = 0, zero = 0, i;

  control = open("/dev/ptmx", O_RDWR | O_NOCTTY);
  if (control < 0 || ioctl(control, TIOCGPTN, &number) < 0) return;
  ioctl(control, TIOCSPTLCK, &zero);
  sprintf(name, "/dev/pts/%d", number);
  setsid();
  fd = open(name, O_RDWR);
  if (fd < 0) return;
  show("isatty", isatty(fd));
  p = ttyname(fd);
  printf("%d", p && strcmp(p, name) == 0);
  i = ttyname_r(fd, text, sizeof text);
  printf(" %d %d\n", i, strcmp(text, name));
  show("ttyname_r", ttyname_r(control + 100, text, sizeof text));
  printf("%s\n", ctermid(0));
  show("TIOCSCTTY", ioctl(fd, TIOCSCTTY, 0));
  printf("%d %d\n", tcgetsid(fd) == getpid(), tcgetpgrp(fd) == getpgrp());
  show("tcsetpgrp", tcsetpgrp(fd, getpgrp()));
  show("tcgetattr", tcgetattr(fd, &t));
  printf("%o %o %o %o\n", (int)t.c_iflag, (int)t.c_oflag, (int)t.c_cflag, (int)t.c_lflag);
  printf("%d %d\n", cfgetospeed(&t) == B38400, cfgetispeed(&t) == B38400);
  cfmakeraw(&t);
  printf("%d", cfsetospeed(&t, B9600));
  printf(" %d", cfsetispeed(&t, B9600));
  printf(" %d", cfsetspeed(&t, B19200));
  printf(" %d\n", cfsetospeed(&t, 12345678));
  show("tcsetattr", tcsetattr(fd, TCSANOW, &t));
  memset(&t, 0, sizeof t);
  tcgetattr(fd, &t);
  printf("%o %o %o %o %d %d\n", (int)t.c_iflag, (int)t.c_oflag, (int)t.c_cflag, (int)t.c_lflag, t.c_cc[VMIN], t.c_cc[VTIME]);
  printf("%d %d\n", cfgetospeed(&t) == B19200, cfgetispeed(&t) == B19200);
  show("tcsetattr", tcsetattr(fd, 77, &t));
  write(control, "a\r", 2);
  show("read", read(fd, text, 10));     /* raw: no line is awaited, nothing is changed */
  printf("%d\n", text[1]);
  show("tcsendbreak", tcsendbreak(fd, 0));
  show("tcflow", tcflow(fd, TCOOFF));
  show("tcflow", tcflow(fd, TCOON));
  write(control, "lost", 4);
  show("tcflush", tcflush(fd, TCIOFLUSH));
  show("tcflush", tcflush(fd, 77));
  show("tcdrain", tcdrain(fd));
  show("tcdrain", tcdrain(-1));
}

static void refused(void)
{
  assert(seen == 0);
  close(2);                             /* the text of the message depends on the libc */
  assert(seen == 1234);
}

static void by_exec(void)
{
  char *args[3];
  args[0] = "sh"; args[1] = "-c"; args[2] = 0;
  execv("/bin/none", args);
  show("execv", -1);
  if (fork() == 0) execle("/bin/sh", "sh", "-c", "echo $ONE $HOME", (char *)0, &args[2]);
  wait(0);
  {
    char *all[4], *env[2];
    all[0] = "sh"; all[1] = "-c"; all[2] = "echo $ONE; exit 6"; all[3] = 0;
    env[0] = "ONE=1"; env[1] = 0;
    execvpe("sh", all, env);
  }
}

static void signals(void)
{
  static char room[65536];
  stack_t stack, old;
  sigset_t set;
  struct timeval tv;
  struct timespec wait;
  struct itimerval timer;
  fd_set none;
  jmp_buf env;
  int n;

  bsd_signal(SIGUSR1, handler);
  raise(SIGUSR1);
  printf("%d\n", seen);
  seen = 0;
  printf("%d", sigblock(sigmask(SIGUSR1)));
  printf(" %d", siggetmask() == sigmask(SIGUSR1));
  raise(SIGUSR1);
  printf(" %d", seen);
  sigfillset(&set);
  sigdelset(&set, SIGUSR1);
  printf(" %d %d", sigismember(&set, SIGUSR1), sigismember(&set, SIGUSR2));
  sigemptyset(&set);
  sigaddset(&set, SIGUSR1);
  n = 0;
  printf(" %d", sigwait(&set, &n));
  printf(" %d %d", n, seen);
  raise(SIGUSR1);
  printf(" %d", sigsetmask(0) == sigmask(SIGUSR1));
  printf(" %d\n", seen);

  stack.ss_sp = room;
  stack.ss_size = sizeof room;
  stack.ss_flags = 0;
  show("sigaltstack", sigaltstack(&stack, &old));
  {
    struct sigaction act;
    memset(&act, 0, sizeof act);
    act.sa_handler = on_other_stack;
    act.sa_flags = SA_ONSTACK;
    sigaction(SIGUSR2, &act, 0);
    if (!sigsetjmp(back, 1)) raise(SIGUSR2);
  }
  show("sigaltstack", sigaltstack(0, &old));
  printf("%d\n", old.ss_sp == room);
  n = _setjmp(env);
  printf("_setjmp %d\n", n);
  if (n < 2) _longjmp(env, n + 1);

  signal(SIGALRM, handler);
  seen = 0;
  show("alarm", alarm(100));
  show("alarm", alarm(0) > 90);
  show("alarm", alarm(1));
  getitimer(ITIMER_REAL, &timer);
  printf("%d\n", timer.it_value.tv_sec * 1000000 + timer.it_value.tv_usec <= 1000000 && timer.it_interval.tv_sec == 0);
  show("sleep", sleep(20) > 15);
  printf("%d\n", seen);
  show("sleep", sleep(0));
  show("usleep", usleep(1000));
  wait.tv_sec = 0; wait.tv_nsec = 1000;
  show("nanosleep", nanosleep(&wait, 0));
  wait.tv_nsec = -1;
  show("nanosleep", nanosleep(&wait, 0));
  FD_ZERO(&none);
  wait.tv_nsec = 1000;
  show("pselect", pselect(0, &none, 0, 0, &wait, 0));
  psignal(SIGTERM, "psignal");
  psignal(SIGTERM, "");

  show("clock_getres", clock_getres(CLOCK_MONOTONIC, &wait));
  printf("%ld %ld\n", (long)wait.tv_sec, wait.tv_nsec);
  show("clock_gettime", clock_gettime(CLOCK_REALTIME, &wait));
  gettimeofday(&tv, 0);
  printf("%d\n", tv.tv_sec - wait.tv_sec >= 0 && tv.tv_sec - wait.tv_sec < 5);
  show("clock_gettime", clock_gettime(1234, &wait));
  /* wrong times: refused to all */
  wait.tv_nsec = tv.tv_usec = -1;
  printf("%d", clock_settime(CLOCK_MONOTONIC, &wait));
  printf(" %d\n", settimeofday(&tv, 0));
}

/* poll, with a time in nanoseconds and other signals; sockets; and the name of a process. */
static void waiting(void)
{
  struct pollfd list[2];
  struct timespec wait;
  sigset_t set;
  char name[16];
  int pair[2];

  pipe(pair);
  list[0].fd = pair[0]; list[0].events = POLLIN; list[0].revents = 0;
  list[1].fd = pair[1]; list[1].events = POLLOUT; list[1].revents = 0;
  wait.tv_sec = 0; wait.tv_nsec = 1000;
  show("ppoll", ppoll(list, 1, &wait, 0));
  printf("%ld %ld\n", (long)wait.tv_sec, wait.tv_nsec);
  show("ppoll", ppoll(list, 2, 0, 0));
  printf("%d %d\n", list[0].revents, list[1].revents);
  write(pair[1], "x", 1);
  show("ppoll", ppoll(list, 1, 0, 0));
  printf("%d\n", list[0].revents);
  wait.tv_nsec = -1;
  show("ppoll", ppoll(list, 1, &wait, 0));
  close(pair[1]);
  read(pair[0], name, 1);
  signal(SIGUSR1, handler);
  sigemptyset(&set);
  sigaddset(&set, SIGUSR1);
  sigprocmask(SIG_BLOCK, &set, 0);
  raise(SIGUSR1);
  seen = 0;
  sigemptyset(&set);
  show("ppoll", ppoll(0, 0, 0, &set));  /* the signal was waiting */
  printf("%d\n", seen);
  close(pair[0]);

  {
    struct sockaddr_un to;
    memset(&to, 0, sizeof to);
    to.sun_family = AF_UNIX;
    strcpy(to.sun_path, "nobody");
    pair[0] = socket(AF_UNIX, SOCK_STREAM, 0);
    printf("%d\n", pair[0] >= 0);
    show("connect", connect(pair[0], (struct sockaddr *)&to, sizeof to));
    close(pair[0]);
    printf("%d", socket(12345, SOCK_STREAM, 0));
    printf(" %d\n", errno);
  }

  show("prctl", prctl(PR_SET_NAME, "a new name", 0, 0, 0));
  show("prctl", prctl(PR_GET_NAME, name, 0, 0, 0));
  printf("%s\n", name);
  show("prctl", prctl(12345, 0, 0, 0, 0));
}

static void memory(void)
{
  char *p, *q;
  unsigned char present[3];
  struct rusage use;

  p = mmap(0, 3 * 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  p[4096] = 1;
  show("mincore", mincore(p, 3 * 4096, present));
  printf("%d %d %d\n", present[0] & 1, present[1] & 1, present[2] & 1);
  show("mincore", mincore(p + 1, 4096, present));
  munmap(p, 3 * 4096);
  show("mincore", mincore(p, 4096, present));
  p = sbrk(0);
  show("brk", brk(p + 10000));
  p[9999] = 7;
  printf("%d", (int)((char *)sbrk(5000) - p));
  p[14999] = 8;
  printf(" %d", (int)((char *)sbrk(-15000) - p));
  printf(" %d\n", sbrk(0) == p);
  p = mmap(0, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  strcpy(p, "moved");
  q = mremap(p, 8192, 1 << 20, MREMAP_MAYMOVE);
  q[(1 << 20) - 1] = 1;
  printf("%s\n", q);
  show("mremap", (long)mremap(q + 1, 8192, 4096, 0));
  show("mprotect", mprotect(q, 4096, PROT_READ));
  signal(SIGSEGV, on_other_stack);
  if (!sigsetjmp(back, 1)) q[0] = 1;
  else puts("protected");
  signal(SIGSEGV, SIG_DFL);
  show("mprotect", mprotect(q + 1, 4096, PROT_READ));
  show("madvise", madvise(q + 4096, 4096, MADV_DONTNEED));
  show("msync", msync(q, 8192, MS_SYNC));
  show("msync", msync(q + 1, 8192, MS_SYNC));
  show("munmap", munmap(q, 1 << 20));
  p = malloc(100);
  printf("%d %d\n", malloc_usable_size(p) >= 100, malloc_usable_size(0) == 0);
  memset(p, 1, malloc_usable_size(p));
  free(p);
  p = malloc(1 << 26);                  /* a large block goes back to the system */
  q = p + (1 << 25) - (long)p % 4096;
  show("msync", msync(q, 4096, MS_ASYNC));
  free(p);
  show("msync", msync(q, 4096, MS_ASYNC));
  p = valloc(100);
  printf("%d\n", (int)((long)p % 4096));
  free(p);
  show("getrusage", getrusage(RUSAGE_SELF, &use));
  printf("%d\n", use.ru_minflt > 0);
}

static void machine(void)
{
  struct sysinfo info;
  double load[3];
  char text[300];

  printf("%d %d", getpagesize(), getdtablesize() > 0);
  printf(" %d", get_nprocs() == sysconf(_SC_NPROCESSORS_ONLN));
  gethostid();
  printf(" %d", getloadavg(load, 3));
  printf(" %d", load[0] >= 0 && load[0] < 100000);
  show("sysinfo", sysinfo(&info));
  printf("%d", info.totalram > 0);
  printf(" %d", gethostname(text, sizeof text));
  printf(" %d", (int)strlen(text) > 0);
  printf(" %d\n", confstr(_CS_PATH, text, sizeof text) == strlen(text) + 1);
  show("gethostname", gethostname(text, 0));
  show("syscall", syscall(SYS_getpid) == getpid());
  show("syscall", syscall(SYS_close, -1));
  show("sethostname", sethostname("no", -1));   /* refused to all */
}

static void options(void)
{
  static struct option longs[] = { { "all", 0, 0, 'A' }, { "size", 1, 0, 'S' }, { "b", 0, 0, 'B' }, { 0, 0, 0, 0 } };
  static char *args[] = { "x", "-all", "-size", "10", "-size=20", "-b", "-c", "file", "--al", "-xc", 0 };
  int c, index = -1;
  dup2(1, 2);
  optind = 0;
  while ((c = getopt_long_only(10, args, "bcx:", longs, &index)) != -1)
    printf("%d %s %d\n", c, optarg ? optarg : "-", index);
  printf("%s\n", args[optind]);
}

int main(void)
{
  setvbuf(stdout, 0, _IONBF, 0);
  dup2(1, 2);
  umask(022);
  files();
  users();
  apart("change_user", change_user);
  apart("change_root", change_root);
  apart("lost_users", lost_users);
  apart("sessions", sessions);
  apart("priorities", priorities);
  apart("terminals", terminals);
  apart("refused", refused);
  apart("by_exec", by_exec);
  apart("signals", signals);
  apart("waiting", waiting);
  memory();
  machine();
  options();
  return 0;
}
