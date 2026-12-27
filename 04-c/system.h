/* For the small programs of this directory: copy, replace and unpack. They only need
   the system calls and the start of 05-libc/arch-c.c, not the rest of the library. */

long __syscall(long n, long a, long b, long c, long d, long e, long f);
int main(int argc, char **argv);

enum { READ, WRITE, OPEN, CLOSE, STAT, LSTAT = 6, CHDIR = 80, MKDIR = 83, LINK = 86, UNLINK,
       SYMLINK, CHMOD = 90, FCHMOD, EXIT = 60, LIST = 217, SET_TIMES = 280 };
enum { NEW_FILE = 0x241 };              /* to open: write only, create, empty it */
enum { EXISTS = -17, INTERRUPTED = -4 };

static const char *program;             /* its name, for the messages */

static long call(long n, long a, long b, long c) { return __syscall(n, a, b, c, 0, 0, 0); }

static long length(const char *s)
{
  long n = 0;
  while (s[n]) n++;
  return n;
}

static void print(const char *s) { call(WRITE, 2, (long)s, length(s)); }

static void fail(const char *name, const char *message)
{
  print(program);
  print(": ");
  print(name);
  print(": ");
  print(message);
  print("\n");
  call(EXIT, 1, 0, 0);
}

static int same(const char *a, const char *b)
{
  while (*a && *a == *b) a++, b++;
  return *a == *b;
}

static void write_all(long file, const char *from, long n, const char *name)
{
  while (n) {
    long done = call(WRITE, file, (long)from, n);
    if (done == INTERRUPTED) continue;
    if (done <= 0) fail(name, "cannot write");
    from += done;
    n -= done;
  }
}

static long read_some(long file, char *to, long n, const char *name)
{
  long done;
  do done = call(READ, file, (long)to, n); while (done == INTERRUPTED);
  if (done < 0) fail(name, "cannot read");
  return done;
}

/* Makes the directories in which this file will be: all that is before a /. */
static void make_parents(char *name)
{
  char *s;
  for (s = name + 1; *name && *s; s++)
    if (*s == '/') {
      *s = 0;
      call(MKDIR, (long)name, 0755, 0);
      *s = '/';
    }
}

/* In place of the library: stack holds argc, then argv. */
void __libc_start(long *stack)
{
  call(EXIT, main(stack[0], (char **)(stack + 1)), 0, 0);
}
