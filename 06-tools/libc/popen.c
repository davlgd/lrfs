/* Commands for the shell. */

#include <fcntl.h>
#include <paths.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "stdio-internal.h"

static void shell(const char *command)
{
  execl(_PATH_BSHELL, "sh", "-c", command, (char *)0);
  _exit(127);
}

int system(const char *command)
{
  struct sigaction ignore, old_int, old_quit;
  sigset_t child, old_mask;
  int status = -1;
  pid_t pid;

  if (!command) return access(_PATH_BSHELL, X_OK) == 0;
  sigemptyset(&ignore.sa_mask);
  ignore.sa_handler = SIG_IGN;
  ignore.sa_flags = 0;
  sigemptyset(&child);
  sigaddset(&child, SIGCHLD);
  sigaction(SIGINT, &ignore, &old_int);
  sigaction(SIGQUIT, &ignore, &old_quit);
  sigprocmask(SIG_BLOCK, &child, &old_mask);
  pid = fork();
  if (pid == 0) {
    sigaction(SIGINT, &old_int, 0);
    sigaction(SIGQUIT, &old_quit, 0);
    sigprocmask(SIG_SETMASK, &old_mask, 0);
    shell(command);
  }
  if (pid > 0) while (waitpid(pid, &status, 0) < 0 && errno == EINTR) ;
  sigaction(SIGINT, &old_int, 0);
  sigaction(SIGQUIT, &old_quit, 0);
  sigprocmask(SIG_SETMASK, &old_mask, 0);
  return status;
}

FILE *popen(const char *command, const char *mode)
{
  int reading = *mode == 'r', fds[2], ours, theirs;
  FILE *f, *other;

  if (!reading && *mode != 'w') {
    errno = EINVAL;
    return 0;
  }
  if (pipe2(fds, O_CLOEXEC) < 0) return 0;
  ours = fds[!reading];
  theirs = fds[reading];
  f = __new_stream(ours, reading ? CAN_READ : CAN_WRITE);
  if (!f) {
    close(ours);
    close(theirs);
    return 0;
  }
  f->pid = fork();
  if (f->pid == 0) {
    /* the other commands must not be kept waiting by this one */
    for (other = __streams; other; other = other->older) if (other->pid > 0) close(other->fd);
    if (theirs == reading) fcntl(theirs, F_SETFD, 0);
    else dup2(theirs, reading);
    shell(command);
  }
  close(theirs);
  if (f->pid < 0) {
    f->pid = 0;
    fclose(f);
    return 0;
  }
  if (!strchr(mode, 'e')) fcntl(ours, F_SETFD, 0);
  return f;
}

int pclose(FILE *f)
{
  int pid = f->pid, status = -1;

  fclose(f);
  while (waitpid(pid, &status, 0) < 0) if (errno != EINTR) return -1;
  return status;
}
