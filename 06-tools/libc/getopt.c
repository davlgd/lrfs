/* getopt, as in POSIX and with the additions of GNU: long options, and options after the
   other arguments, which are moved to the end. */

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *optarg;
int optind = 1, opterr = 1, optopt = '?';

static char *rest;                      /* the next letters of -abc */
static int first_other, last_other;     /* the arguments that were skipped */

/* Moves the options that were just read before the arguments that were skipped. */
static void exchange(char **argv)
{
  int options = optind - last_other, i;

  for (; options > 0; options--, last_other++, first_other++) {
    char *option = argv[last_other];
    for (i = last_other; i > first_other; i--) argv[i] = argv[i - 1];
    argv[first_other] = option;
  }
}

static int complain(char **argv, int silent, const char *format, const char *name, int result)
{
  if (opterr && !silent) {
    fprintf(stderr, "%s: ", argv[0]);
    fprintf(stderr, format, name);
    fputc('\n', stderr);
  }
  return result;
}

static int long_option(int argc, char **argv, char *text, const struct option *list,
                       int *index, int silent, int missing, int only)
{
  size_t length = strcspn(text, "=");
  int i, found = -1, several = 0;
  const char *dashes = argv[optind][1] == '-' ? "--" : "-";
  char name[128];

  for (i = 0; list[i].name; i++) {
    if (strncmp(list[i].name, text, length) != 0) continue;
    if (strlen(list[i].name) == length) {
      found = i;
      several = 0;
      break;
    }
    if (found < 0) found = i;           /* an abbreviation */
    else if (list[i].has_arg != list[found].has_arg || list[i].flag != list[found].flag
             || list[i].val != list[found].val) several = 1;
  }
  if (found < 0 && only) return -2;
  snprintf(name, sizeof name, "%s%.*s", dashes, (int)length, text);
  optind++;
  optopt = 0;
  if (several) return complain(argv, silent, "option '%s' is ambiguous", name, '?');
  if (found < 0) return complain(argv, silent, "unrecognized option '%s'", name, '?');
  optopt = list[found].val;
  if (text[length]) {
    if (!list[found].has_arg)
      return complain(argv, silent, "option '%s' doesn't allow an argument", name, '?');
    optarg = text + length + 1;
  } else if (list[found].has_arg == required_argument) {
    if (optind >= argc)
      return complain(argv, silent, "option '%s' requires an argument", name, missing);
    optarg = argv[optind++];
  }
  optopt = '?';
  if (index) *index = found;
  if (!list[found].flag) return list[found].val;
  *list[found].flag = list[found].val;
  return 0;
}

static int parse(int argc, char **argv, const char *letters, const struct option *list,
                 int *index, int only)
{
  int in_order = 0, as_options = 0, silent = 0, missing;
  char letter[2];
  const char *known;

  optarg = 0;
  if (optind == 0 || !rest) {           /* the first time, or again from the start */
    if (optind == 0) optind = 1;
    first_other = last_other = optind;
    rest = "";
  }
  if (*letters == '+') in_order = 1, letters++;
  else if (*letters == '-') as_options = 1, letters++;
  else if (getenv("POSIXLY_CORRECT")) in_order = 1;
  if (*letters == ':') silent = 1, letters++;
  missing = silent ? ':' : '?';

  if (!*rest) {
    char *arg;
    if (last_other > optind) last_other = optind;
    if (first_other > optind) first_other = optind;
    if (!in_order && !as_options) {
      if (first_other != last_other && last_other != optind) exchange(argv);
      else if (last_other != optind) first_other = optind;
      while (optind < argc && (argv[optind][0] != '-' || !argv[optind][1])) optind++;
      last_other = optind;
    }
    if (optind < argc && strcmp(argv[optind], "--") == 0) {
      optind++;
      if (first_other != last_other && last_other != optind) exchange(argv);
      else if (first_other == last_other) first_other = optind;
      last_other = optind = argc;
    }
    if (optind >= argc) {
      if (first_other != last_other) optind = first_other;
      return -1;
    }
    arg = argv[optind];
    if (arg[0] != '-' || !arg[1]) {
      if (!as_options) return -1;
      optarg = argv[optind++];
      return 1;
    }
    if (list && (arg[1] == '-' || (only && (arg[2] || !strchr(letters, arg[1]))))) {
      int two = arg[1] == '-';
      int r = long_option(argc, argv, arg + 1 + two, list, index, silent, missing,
                          !two && strchr(letters, arg[1]));
      if (r != -2) return r;
    }
    rest = arg + 1;
  }

  letter[0] = *rest++;
  letter[1] = 0;
  known = strchr(letters, letter[0]);
  if (!*rest) optind++;
  if (!known || letter[0] == ':' || letter[0] == ';') {
    optopt = letter[0];
    return complain(argv, silent, "invalid option -- '%s'", letter, '?');
  }
  if (known[0] == 'W' && known[1] == ';' && list) {     /* -W name is --name */
    if (!*rest) {
      if (optind >= argc) {
        optopt = letter[0];
        return complain(argv, silent, "option requires an argument -- '%s'", letter, missing);
      }
      rest = argv[optind];
    }
    known = rest;
    rest = "";
    return long_option(argc, argv, (char *)known, list, index, silent, missing, 0);
  }
  if (known[1] != ':') return letter[0];
  if (*rest) {
    optarg = rest;
    optind++;
  } else if (known[2] != ':') {
    if (optind >= argc) {
      optopt = letter[0];
      return complain(argv, silent, "option requires an argument -- '%s'", letter, missing);
    }
    optarg = argv[optind++];
  }
  rest = "";
  return letter[0];
}

int getopt(int argc, char *const *argv, const char *letters)
{
  return parse(argc, (char **)argv, letters, 0, 0, 0);
}

int getopt_long(int argc, char *const *argv, const char *letters, const struct option *list, int *index)
{
  return parse(argc, (char **)argv, letters, list, index, 0);
}

int getopt_long_only(int argc, char *const *argv, const char *letters, const struct option *list, int *index)
{
  return parse(argc, (char **)argv, letters, list, index, 1);
}
