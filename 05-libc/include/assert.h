/* Can be included several times, with and without NDEBUG. */
#include <sys/cdefs.h>

#undef assert
#ifdef NDEBUG
# define assert(e) ((void)0)
#else
# define assert(e) ((e) ? (void)0 : __assert_fail(#e, __FILE__, __LINE__))
#endif

__BEGIN_DECLS
void __assert_fail(const char *, const char *, int) __NORETURN;
__END_DECLS
