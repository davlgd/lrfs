#include <unistd.h>

long length(char *s) {
  long n = 0;
  while (s[n]) n = n + 1;
  return n;
}

long main(long argc, char **argv) {
  char *who = "world";
  if (argc > 1) who = argv[1];
  syscall(1, 1, "Hello, ", 7);
  syscall(1, 1, who, length(who));
  syscall(1, 1, "!\n", 2);
  return 0;
}
