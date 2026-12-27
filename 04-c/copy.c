/* copy FROM TO: copies a file, or a directory with all it holds, and makes the
   directories that are missing on the way. Files keep their right to be executed. */

#include "system.h"

enum { NAME_MAX = 4096, DIRECTORY = 0040000, REGULAR = 0100000, KIND = 0170000 };

static char buffer[65536];

/* What is copied now. Both names get longer in each directory, then shorter again. */
static char from[NAME_MAX], to[NAME_MAX];

static void copy_file(int mode)
{
  long in = call(OPEN, (long)from, 0, 0), out, n;
  if (in < 0) fail(from, "cannot read");
  call(UNLINK, (long)to, 0, 0);
  out = call(OPEN, (long)to, NEW_FILE, mode & 0111 ? 0755 : 0644);
  if (out < 0) fail(to, "cannot write");
  while ((n = read_some(in, buffer, sizeof buffer, from)) != 0) write_all(out, buffer, n, to);
  call(CLOSE, in, 0, 0);
  if (call(CLOSE, out, 0, 0) < 0) fail(to, "cannot write");
}

static long add(char *path, long at, const char *name)     /* returns where path ends */
{
  if (at + length(name) >= NAME_MAX) fail(path, "the name is too long");
  while (*name) path[at++] = *name++;
  path[at] = 0;
  return at;
}

static void copy(long from_end, long to_end)
{
  union { unsigned bytes[36]; long align; } stat;          /* the mode is at byte 24 */
  char list[2048], *entry, *name;       /* small: each level of directories has its own */
  long directory, n;
  int mode;

  if (call(STAT, (long)from, (long)&stat, 0) < 0) fail(from, "cannot read");
  mode = stat.bytes[6];
  if ((mode & KIND) == REGULAR) {
    copy_file(mode);
    return;
  }
  if ((mode & KIND) != DIRECTORY) fail(from, "not a file nor a directory");
  n = call(MKDIR, (long)to, 0755, 0);
  if (n < 0 && n != EXISTS) fail(to, "cannot make this directory");
  directory = call(OPEN, (long)from, 0, 0);
  if (directory < 0) fail(from, "cannot read");
  while ((n = call(LIST, directory, (long)list, sizeof list)) > 0)
    for (entry = list; entry < list + n; entry += *(unsigned short *)(entry + 16)) {
      name = entry + 19;
      if (same(name, ".") || same(name, "..")) continue;
      copy(add(from, add(from, from_end, "/"), name), add(to, add(to, to_end, "/"), name));
      from[from_end] = to[to_end] = 0;
    }
  if (n < 0) fail(from, "cannot read");
  call(CLOSE, directory, 0, 0);
}

/* Only looks at the names: "d" and "./d" are not seen as the same directory. */
static int is_inside(const char *path, const char *directory)
{
  long i, n = length(directory);
  while (n && directory[n - 1] == '/') n--;
  for (i = 0; i < n; i++) if (path[i] != directory[i]) return 0;
  return path[n] == '/';
}

int main(int argc, char **argv)
{
  program = "copy";
  if (argc != 3) fail("usage", "copy FROM TO");
  if (is_inside(argv[2], argv[1])) fail(argv[2], "this is inside what is copied");
  make_parents(argv[2]);
  copy(add(from, 0, argv[1]), add(to, 0, argv[2]));
  return 0;
}
