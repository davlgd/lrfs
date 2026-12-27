/* /etc/passwd goes away, then comes back, while a program looks for users. Runs in a root of
   its own, and only with our library: the one of glibc needs other files for this. */

#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void show(void)
{
  struct passwd *user = getpwuid(0);
  printf("%s\n", user ? user->pw_dir : "nobody");
}

int main(void)
{
  char *block[8];
  int i, j, damaged = 0;
  struct passwd *root = getpwuid(0);

  if (!root || strcmp(root->pw_dir, "/the/home/of/root")) {
    printf("not in the root of this test\n");
    return 1;
  }
  show();
  rename("/etc/passwd", "/etc/away");
  show();
  for (i = 0; i < 8; i++) memset(block[i] = malloc(24), 'A', 24);
  rename("/etc/away", "/etc/passwd");
  show();
  for (i = 0; i < 8; i++) for (j = 0; j < 24; j++) damaged += block[i][j] != 'A';
  printf("%d\n", damaged);
  return 0;
}
