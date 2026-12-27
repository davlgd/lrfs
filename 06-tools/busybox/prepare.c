/* Writes the headers that the scripts of BusyBox would write: include/autoconf.h and
   include/applets.h. prepare SOURCES [NAME=VALUE]..., in the directory of BusyBox.

   Each option is described in a source file, in comments that start with //config:, or in
   a file named Config.in or Config.src. It keeps its default value there if this source file
   is listed in SOURCES, and is off otherwise. NAME=VALUE gives another value. */

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static char *sources;                   /* the names, each one between two spaces */
static char **changes;                  /* NAME=VALUE */
static FILE *options, *applets;

static void fail(const char *message, const char *name)
{
  fprintf(stderr, "prepare: %s: %s\n", name, message);
  exit(1);
}

static FILE *open_file(const char *name, const char *mode)
{
  FILE *file = fopen(name, mode);
  if (!file) fail("cannot open", name);
  return file;
}

static void write_option(const char *name, const char *value)
{
  char **change;
  size_t size = strlen(name);
  int on;
  for (change = changes; *change; change++)
    if (!strncmp(*change, name, size) && (*change)[size] == '=') value = *change + size + 1;
  on = strcmp(value, "n") != 0;
  if (on && strcmp(value, "y")) fprintf(options, "#define CONFIG_%s %s\n", name, value);
  fprintf(options, "#define ENABLE_%s %d\n#define IF_%s(...) %s\n#define IF_NOT_%s(...) %s\n",
          name, on, name, on ? "__VA_ARGS__" : "", name, on ? "" : "__VA_ARGS__");
}

static void read_file(const char *path, const char *prefix, int chosen)
{
  static char line[65536];
  char name[256] = "", value[256] = "n", word[256];
  size_t size = strlen(prefix);
  FILE *file = open_file(path, "r");
  while (fgets(line, sizeof line, file)) {
    if (chosen && !strncmp(line, "//applet:", 9)) fputs(line + 9, applets);
    if (strncmp(line, prefix, size)) continue;
    if (!strncmp(line + size, "choice", 6) || sscanf(line + size, "config %255s", word) == 1) {
      if (*name) write_option(name, value);
      strcpy(name, line[size + 1] == 'h' ? "" : word);
      strcpy(value, "n");
    } else if (chosen && !strcmp(value, "n") && sscanf(line + size, "\tdefault %255[^\n]", value) == 1)
      if (*value != '"') value[strcspn(value, " \t")] = 0;
  }
  if (*name) write_option(name, value);
  fclose(file);
}

static void read_directory(const char *directory)
{
  char path[4096], word[4098];
  struct dirent *entry;
  struct stat information;
  DIR *list = opendir(directory);
  size_t size;
  if (!list) fail("cannot open", directory);
  while ((entry = readdir(list)) != 0) {
    if (entry->d_name[0] == '.') continue;
    snprintf(path, sizeof path, "%s/%s", directory, entry->d_name);
    if (stat(path, &information)) fail("cannot read", path);
    size = strlen(path);
    snprintf(word, sizeof word, " %s ", path + 2);
    if (S_ISDIR(information.st_mode)) read_directory(path);
    else if (!strcmp(entry->d_name, "Config.in") || !strcmp(entry->d_name, "Config.src"))
      read_file(path, "", 1);
    else if (!strcmp(path + size - 2, ".c"))
      read_file(path, "//config:", strstr(sources, word) != 0);
  }
  closedir(list);
}

int main(int argc, char **argv)
{
  char line[4096];
  size_t size = 1;
  int c;
  FILE *file;
  if (argc < 2) fail("prepare SOURCES [NAME=VALUE]...", "usage");
  sources = calloc(1, 65536);
  sources[0] = ' ';
  file = open_file(argv[1], "r");
  while ((c = getc(file)) != EOF && size < 65534) sources[size++] = c == '\n' ? ' ' : c;
  fclose(file);
  changes = argv + 2;

  options = open_file("include/autoconf.h", "w");
  applets = open_file("include/applets.h", "w");
  file = open_file("include/applets.src.h", "r");
  while (fgets(line, sizeof line, file))
    if (strcmp(line, "INSERT\n")) fputs(line, applets);
    else read_directory(".");
  fclose(file);
  if (fclose(options) || fclose(applets)) fail("cannot write", "include");
  return 0;
}
