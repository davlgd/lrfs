#ifndef _CTYPE_H
#define _CTYPE_H

#include <sys/cdefs.h>

__BEGIN_DECLS

int isalnum(int);
int isalpha(int);
int isascii(int);
int isblank(int);
int iscntrl(int);
int isdigit(int);
int isgraph(int);
int islower(int);
int isprint(int);
int ispunct(int);
int isspace(int);
int isupper(int);
int isxdigit(int);
int toascii(int);
int tolower(int);
int toupper(int);

#define _tolower(c) tolower(c)
#define _toupper(c) toupper(c)

/* What libstdc++ uses on Linux, as in the Linux Standard Base: tables that can be
   indexed from -128 to 255. */
enum {
  _ISupper = 1 << 8, _ISlower = 1 << 9, _ISalpha = 1 << 10, _ISdigit = 1 << 11,
  _ISxdigit = 1 << 12, _ISspace = 1 << 13, _ISprint = 1 << 14, _ISgraph = 1 << 15,
  _ISblank = 1 << 0, _IScntrl = 1 << 1, _ISpunct = 1 << 2, _ISalnum = 1 << 3
};
const unsigned short **__ctype_b_loc(void);
const int **__ctype_tolower_loc(void);
const int **__ctype_toupper_loc(void);
/* Their names before glibc 2.3, that libstdc++ uses when it does not see glibc. */
#define __ctype_b (*__ctype_b_loc())
#define __ctype_tolower (*__ctype_tolower_loc())
#define __ctype_toupper (*__ctype_toupper_loc())

__END_DECLS

#endif
