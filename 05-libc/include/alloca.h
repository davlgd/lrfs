#ifndef _ALLOCA_H
#define _ALLOCA_H

#include <stddef.h>

/* Part of the compiler: gcc makes its own code for it, tcc has it in libtcc1.a. */
#ifdef __GNUC__
# undef alloca
# define alloca(size) __builtin_alloca(size)
#endif
#ifdef __TINYC__
void *alloca(size_t);
#endif

#endif
