/* Processes, signals, pipes, the environment, users, options. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <grp.h>
#include <poll.h>
#include <pwd.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

static volatile int seen, count;
static sigjmp_buf back;

static void handler(int n) { seen = n; count++; }
static void jump(int n) { siglongjmp(back, n); }
static void info(int n, siginfo_t *i, void *context) { seen = n * 1000 + (i->si_pid == getpid()) + (context != 0) * 2; }

static void end(const char *what, int status)
{
  if (WIFEXITED(status)) printf("%s: exit %d\n", what, WEXITSTATUS(status));
  else if (WIFSIGNALED(status)) printf("%s: signal %d %s\n", what, WTERMSIG(status), strsignal(WTERMSIG(status)));
  else if (WIFSTOPPED(status)) printf("%s: stopped %d\n", what, WSTOPSIG(status));
  else printf("%s: %x\n", what, status);
}

static void at_exit(void) { puts("atexit"); }
static void at_exit_first(void) { puts("atexit, first"); }
static void on_exit_too(int status, void *arg) { printf("on_exit %d %s\n", status, (char *)arg); }

static void options(int n, ...)
{
  static char *args[][8] = {
    { "x", "-a", "-b", "value", "-cvalue", "rest", 0 },
    { "x", "file", "-ab", "2", "file2", "--", "-a", 0 },
    { "x", "--all", "--size=10", "--size", "20", "--verb", "file", 0 },
    { "x", "--s", "--nothing", "-z", "-b", 0 },
    { "x", "--size", 0 },
    { "x", "--all=5", "-", "-a-", "--ver", 0 },
    { "x", "-c", "-cx", "-ac", "y", 0 }
  };
  static const char *const texts[] = { "ab:c::", "+ab:c::", "-ab:c::", ":ab:c::" };
  int flag = 0, index, c, i, j;
  struct option longs[5];
  memset(longs, 0, sizeof longs);
  longs[0].name = "all"; longs[0].val = 'A';
  longs[1].name = "size"; longs[1].has_arg = required_argument; longs[1].val = 'S';
  longs[2].name = "verbose"; longs[2].has_arg = optional_argument; longs[2].flag = &flag; longs[2].val = 7;
  longs[3].name = "version"; longs[3].val = 'V';
  for (i = 0; i < 28; i++) {
    char *copy[8];
    memcpy(copy, args[i / 4], sizeof copy);
    for (c = 0; copy[c]; c++) ;
    j = c;
    optind = 0;
    opterr = i / 4 != 5;                /* --ver may be two options: the message depends on the libc */
    index = -1;
    while ((c = n ? getopt_long(j, copy, texts[i % 4], longs, &index) : getopt(j, copy, texts[i % 4])) != -1) {
      printf(" [%d %s %d %d %d]", c, optarg ? optarg : "-", index, flag, c == '?' ? optopt : 0);
      flag = 0;
    }
    printf(" rest:");
    for (c = 0; c < j; c++) printf(" %s%s", c == optind ? "* " : "", copy[c]);
    putchar('\n');
  }
}

int main(int argc, char **argv)
{
  int status, fd[2], i;
  pid_t pid;
  char text[200];
  struct sigaction act, old;
  sigset_t set, before;
  struct itimerval timer;
  struct pollfd p;
  struct timeval tv;
  struct tms tms;
  struct utsname u;
  struct rlimit limit;
  struct passwd *pw;
  struct group *gr;
  struct termios t;
  fd_set reads;
  FILE *f;
  jmp_buf env;
  char *map;

  if (argc > 1) {                       /* started by exec, below */
    printf("%d: %s %s %s\n", argc, argv[0], argv[1], getenv("NAME") ? getenv("NAME") : "no NAME");
    for (i = 0; environ[i]; i++) ;
    printf("%d variables\n", i);
    return argc;
  }
  setvbuf(stdout, 0, _IONBF, 0);

  if ((pid = fork()) == 0) _exit(3);
  printf("%d ", waitpid(pid, &status, 0) == pid);
  end("fork", status);
  if ((pid = vfork()) == 0) _exit(4);
  wait(&status);
  end("vfork", status);
  if ((pid = fork()) == 0) abort();
  wait(&status);
  end("abort", status);
  if ((pid = fork()) == 0) {
    raise(SIGSTOP);
    pause();
  }
  waitpid(pid, &status, WUNTRACED);
  end("stop", status);
  printf("%d\n", (int)waitpid(pid, &status, WNOHANG));
  kill(pid, SIGCONT);
  kill(pid, SIGTERM);
  waitpid(pid, &status, 0);
  end("kill", status);
  printf("%d", (int)wait(0));
  printf(" %s\n", strerror(errno));

  setenv("NAME", "value", 1);
  if ((pid = fork()) == 0) execl(argv[0], "program", "one", "two", (char *)0);
  wait(&status);
  end("execl", status);
  if ((pid = fork()) == 0) {
    char *args[3], *none[1];
    args[0] = "program";
    args[1] = "x";
    args[2] = none[0] = 0;
    execve(argv[0], args, none);
  }
  wait(&status);
  end("execve", status);
  if ((pid = fork()) == 0) {
    execlp("sh", "sh", "-c", "echo in sh; exit 7", (char *)0);
    _exit(127);
  }
  wait(&status);
  end("execlp", status);
  if ((pid = fork()) == 0) {
    execlp("no-such-program", "x", (char *)0);
    puts(strerror(errno));
    _exit(127);
  }
  wait(&status);
  end("execlp", status);
  f = fopen("script", "w");             /* without #!, given to the shell */
  fputs("echo script $1\n", f);
  fchmod(fileno(f), 0755);
  fclose(f);
  setenv("PATH", "/nowhere:.:/bin", 1);
  if ((pid = fork()) == 0) {
    char *args[3];
    args[0] = "script";
    args[1] = "argument";
    args[2] = 0;
    execvp("script", args);
    puts(strerror(errno));
    _exit(127);
  }
  wait(&status);
  end("execvp", status);
  end("system", system("exit 5"));
  end("system", system("kill -9 $$"));
  printf("%d\n", system(0) != 0);

  f = popen("echo from popen; read x; echo $x; exit 2", "r");
  while (fgets(text, sizeof text, f)) printf("> %s", text);
  end("pclose", pclose(f));
  f = popen("cat; exit 1", "w");
  fputs("to popen\n", f);
  end("pclose", pclose(f));

  pipe(fd);
  if ((pid = fork()) == 0) {
    dup2(fd[1], 1);
    close(fd[0]);
    close(fd[1]);
    execlp("echo", "echo", "through a pipe", (char *)0);
  }
  close(fd[1]);
  i = read(fd[0], text, sizeof text);
  printf("%d %.*s", i, i, text);
  printf("%d\n", (int)read(fd[0], text, sizeof text));
  close(fd[0]);
  wait(&status);

  printf("%d\n", signal(SIGUSR1, handler) == SIG_DFL);
  raise(SIGUSR1);
  printf("%d %d\n", seen, count);
  printf("%d\n", signal(SIGUSR1, SIG_IGN) == handler);
  raise(SIGUSR1);
  memset(&act, 0, sizeof act);
  act.sa_sigaction = info;
  act.sa_flags = SA_SIGINFO | SA_RESETHAND;
  sigfillset(&act.sa_mask);
  sigaction(SIGUSR2, &act, &old);
  raise(SIGUSR2);
  printf("%d\n", seen);
  sigaction(SIGUSR2, 0, &old);
  printf("%d\n", old.sa_handler == SIG_DFL);
  signal(SIGUSR1, handler);
  sigemptyset(&set);
  sigaddset(&set, SIGUSR1);
  sigprocmask(SIG_BLOCK, &set, &before);
  count = 0;
  raise(SIGUSR1);
  raise(SIGUSR1);
  sigpending(&set);
  printf("%d %d %d\n", count, sigismember(&set, SIGUSR1), sigismember(&set, SIGUSR2));
  sigsuspend(&before);
  printf("%d %s\n", count, strerror(errno));
  sigprocmask(SIG_SETMASK, &before, 0);
  signal(SIGALRM, handler);
  memset(&timer, 0, sizeof timer);
  timer.it_value.tv_usec = 20000;
  setitimer(ITIMER_REAL, &timer, 0);
  pause();
  printf("%d\n", seen);
  siginterrupt(SIGALRM, 1);
  setitimer(ITIMER_REAL, &timer, 0);
  pipe(fd);
  printf("%d", (int)read(fd[0], text, 1));
  printf(" %s\n", strerror(errno));
  signal(SIGSEGV, jump);
  i = sigsetjmp(back, 1);
  printf("jumped %d %d\n", i, count);
  if (count++ < 5) *(volatile char *)8 = 0;     /* several times: the signal must not stay blocked */
  signal(SIGSEGV, SIG_DFL);
  i = setjmp(env);
  printf("setjmp %d\n", i);
  if (i < 3) longjmp(env, i ? i + 1 : 0);

  p.fd = fd[0];
  p.events = POLLIN;
  printf("poll %d\n", poll(&p, 1, 5));
  write(fd[1], "x", 1);
  printf("poll %d", poll(&p, 1, 1000));
  printf(" %d\n", p.revents == POLLIN);
  FD_ZERO(&reads);
  FD_SET(fd[0], &reads);
  tv.tv_sec = 1;
  tv.tv_usec = 0;
  printf("select %d", select(fd[0] + 1, &reads, 0, 0, &tv));
  printf(" %d\n", FD_ISSET(fd[0], &reads) != 0);
  read(fd[0], text, 1);
  tv.tv_sec = 0;
  printf("select %d\n", select(fd[0] + 1, &reads, 0, 0, &tv));
  printf("isatty %d", isatty(fd[0]));
  printf(" %d %s\n", tcgetattr(fd[0], &t), strerror(errno));

  map = mmap(0, 8192, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
  if ((pid = fork()) == 0) {
    strcpy(map, "shared");
    _exit(0);
  }
  wait(0);
  printf("%s", map);
  printf(" %d\n", munmap(map, 8192));

  printf("%s %s\n", getenv("NAME"), getenv("NAM") ? "" : "none");
  setenv("NAME", "new", 0);
  printf("%s\n", getenv("NAME"));
  setenv("NAME", "a longer value", 1);
  printf("%s\n", getenv("NAME"));
  putenv("OTHER=1");
  printf("%s\n", getenv("OTHER"));
  unsetenv("NAME");
  printf("%d %d\n", getenv("NAME") == 0, setenv("A=B", "x", 1));
  putenv("OTHER");
  printf("%d\n", getenv("OTHER") == 0);
  for (i = 0; i < 300; i++) {
    sprintf(text, "V%d", i);
    setenv(text, text, 1);
  }
  printf("%s %s\n", getenv("V7"), getenv("V299"));
  clearenv();
  printf("%d\n", environ == 0 || !environ[0]);

  pw = getpwuid(0);
  printf("%s %s %d %d %s\n", pw->pw_name, pw->pw_dir, (int)pw->pw_uid, (int)pw->pw_gid, pw->pw_shell);
  pw = getpwnam("daemon");
  printf("%s %d\n", pw->pw_name, (int)pw->pw_uid);
  printf("%d %d\n", getpwnam("nobody here") == 0, getpwuid(12345) == 0);
  for (setpwent(), i = 0; (pw = getpwent()); i++) printf("%s,", pw->pw_name);
  endpwent();
  printf(" %d\n", i);
  gr = getgrgid(0);
  printf("%s %d\n", gr->gr_name, gr->gr_mem[0] == 0);
  gr = getgrnam("adm");
  printf("%s %d\n", gr->gr_name, (int)gr->gr_gid);

  printf("%d %d %d\n", (int)getuid(), (int)getgid(), getppid() > 0);
  printf("%d\n", times(&tms) != (clock_t)-1 && tms.tms_utime >= 0);
  uname(&u);
  printf("%s %s\n", u.sysname, u.machine);
  getrlimit(RLIMIT_CORE, &limit);
  limit.rlim_cur = 0;
  printf("%d\n", setrlimit(RLIMIT_CORE, &limit));
  printf("%ld %ld %d\n", sysconf(_SC_PAGESIZE), sysconf(_SC_CLK_TCK), sysconf(_SC_NPROCESSORS_ONLN) > 0);
  printf("%d\n", time(0) > 1700000000 && clock() != (clock_t)-1);
  gettimeofday(&tv, 0);
  printf("%d\n", tv.tv_sec - time(0) <= 1);

  optind = 1;
  close(2);
  dup2(1, 2);                           /* the messages too, but argv[0] is always x */
  options(0);
  options(1);

  atexit(at_exit_first);
  on_exit(on_exit_too, "arg");
  atexit(at_exit);
  if (fork() == 0) {
    signal(SIGPIPE, SIG_DFL);
    exit(9);
  }
  wait(&status);
  end("exit", status);
  return 11;
}
