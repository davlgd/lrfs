#ifndef _SYS_CDEFS_H
#define _SYS_CDEFS_H

#ifdef __cplusplus
# define __BEGIN_DECLS extern "C" {
# define __END_DECLS }
#else
# define __BEGIN_DECLS
# define __END_DECLS
#endif

#ifdef __GNUC__
# define __NORETURN __attribute__((__noreturn__))
# define __PRINTF(format, args) __attribute__((__format__(__printf__, format, args)))
#else
# define __NORETURN
# define __PRINTF(format, args)
#endif

/* For old programs. */
#define __P(args) args
#define __THROW

#endif
