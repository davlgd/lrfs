/* Rounding and exceptions of floating-point numbers. The processor has two units, x87 for
   long doubles and SSE for the others: both are changed together. */

#include <fenv.h>

/* In x87.S */
void __get_fpu(fenv_t *env);
void __set_fpu(const fenv_t *env);

int fegetenv(fenv_t *env)
{
  __get_fpu(env);
  return 0;
}

int fesetenv(const fenv_t *env)
{
  static const fenv_t usual = { { 0x37f, 0, 0xffff }, 0x1f80 };
  __set_fpu(env == FE_DFL_ENV ? &usual : env);
  return 0;
}

int fetestexcept(int which)
{
  fenv_t env;
  __get_fpu(&env);
  return (env.__x87[1] | env.__mxcsr) & which & FE_ALL_EXCEPT;
}

static void change_flags(int which, int flags)
{
  fenv_t env;
  which &= FE_ALL_EXCEPT;
  __get_fpu(&env);
  env.__x87[1] = (env.__x87[1] & ~which) | (flags & which);
  env.__mxcsr = (env.__mxcsr & ~which) | (flags & which);
  __set_fpu(&env);
}

int feclearexcept(int which)
{
  change_flags(which, 0);
  return 0;
}

int feraiseexcept(int which)
{
  change_flags(which, which);
  return 0;
}

int fegetexceptflag(fexcept_t *flags, int which)
{
  *flags = fetestexcept(which);
  return 0;
}

int fesetexceptflag(const fexcept_t *flags, int which)
{
  change_flags(which, *flags);
  return 0;
}

int fegetround(void)
{
  fenv_t env;
  __get_fpu(&env);
  return env.__x87[0] & 0xc00;
}

int fesetround(int how)
{
  fenv_t env;
  if (how & ~0xc00) return -1;
  __get_fpu(&env);
  env.__x87[0] = (env.__x87[0] & ~0xc00) | how;
  env.__mxcsr = (env.__mxcsr & ~0x6000) | how << 3;
  __set_fpu(&env);
  return 0;
}

int feholdexcept(fenv_t *env)
{
  __get_fpu(env);
  return feclearexcept(FE_ALL_EXCEPT);
}

int feupdateenv(const fenv_t *env)
{
  int flags = fetestexcept(FE_ALL_EXCEPT);
  fesetenv(env);
  return feraiseexcept(flags);
}
