/* near FILE FILE: compares two results of maths.c. A line that starts with = must be the
   same. Others are: a function, an argument, a result, which may be a few units of the
   last place away: see allowed(). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_long(const char *name)
{
  return !strcmp(name + strlen(name) - 1, "l");
}

/* For long doubles, exponentials of large numbers are less precise. */
static double allowed(const char *name)
{
  if (!is_long(name)) return 1;
  return strcmp(name, "powl") == 0 ? 3000 : 6;
}

int main(int argc, char **argv)
{
  FILE *a = fopen(argv[1], "r"), *b = fopen(argv[2], "r");
  char line[1000], other[1000], name[100], x[100], first[100], second[100];
  static struct { char name[100]; double worst; } seen[200];
  int bad = 0, i;

  while (fgets(line, sizeof line, a)) {
    long double p, q, unit;
    double error;
    int e;
    if (!fgets(other, sizeof other, b)) return puts("missing lines"), 1;
    if (!strcmp(line, other)) continue;
    if (*line == '=' || *other == '=' || sscanf(line, "%99s %99s %99s", name, x, first) != 3 || sscanf(other, "%*s %*s %99s", second) != 1) {
      printf("%s%s", line, other);
      bad++;
      continue;
    }
    p = strtold(first, 0);
    q = strtold(second, 0);
    frexpl(p, &e);
    unit = ldexpl(1, e - (is_long(name) ? 64 : strlen(name) > 1 && name[strlen(name) - 1] == 'f' ? 24 : 53));
    error = fabsl(p - q) / unit;
    for (i = 0; i < 199 && *seen[i].name && strcmp(seen[i].name, name); i++) ;
    strcpy(seen[i].name, name);
    if (error > seen[i].worst) seen[i].worst = error;
    if (!(error <= allowed(name))) {
      if (bad++ < 20) printf("%s %s: %s, expected %s: %g units\n", name, x, first, second, error);
    }
  }
  if (argc > 3) for (i = 0; *seen[i].name; i++) printf("%s %g\n", seen[i].name, seen[i].worst);
  return bad != 0;
}
