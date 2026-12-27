/* For our own compiler: arguments wait on the stack, one after the other, each in a
   whole number of 8-byte words. The other compilers bring their own stdarg.h. */
#ifndef _STDARG_H
#define _STDARG_H

typedef char *va_list;

#define __va_size(x) (sizeof(x) + 7 & -8)
#define va_start(list, last) ((void)((list) = (char *)&(last) + __va_size(last)))
#define va_arg(list, type) (*(type *)(((list) += __va_size(type)) - __va_size(type)))
#define va_copy(to, from) ((void)((to) = (from)))
#define va_end(list) ((void)(list))

#endif
