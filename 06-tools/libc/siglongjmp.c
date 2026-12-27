#include <setjmp.h>
#include <signal.h>

int __savemask(sigjmp_buf env, int save)
{
  env[8] = save != 0;
  if (save) sigprocmask(SIG_BLOCK, 0, &env[9]);
  return 0;
}

void siglongjmp(sigjmp_buf env, int value)
{
  if (env[8]) sigprocmask(SIG_SETMASK, &env[9], 0);
  longjmp(env, value);
}
