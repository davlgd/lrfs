#include <fcntl.h>
#include <unistd.h>

int eaccess(const char *name, int how) { return faccessat(AT_FDCWD, name, how, AT_EACCESS); }
int euidaccess(const char *name, int how) { return eaccess(name, how); }
