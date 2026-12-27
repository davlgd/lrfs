// run FILE
//
// Runs the commands of FILE, one on each line. This is what we have before a shell.
// Such a file is also a valid shell script, with the same meaning (sh -e):
//   words      separated by spaces; the first one is a program, with its path
//   quotes     'text' or "text", where $ ` and \ are refused in the second one
//   # comment  up to the end of the line
//   \          at the end of a line, the command goes on with the next line
//   cd DIR     is the only command that is not a program
// cd goes to the real directory, as "cd -P" in a shell: this matters for a ".." after a
// symbolic link. The variable PWD, if there is one, is not changed.
//
// What a shell would understand in another way is refused. It stops at the first
// command that fails, says which line it is, and ends with the same status.
//
// It is written in the small language of 03-cc: cc /tools/bin/run 04-c/run.c

#include <unistd.h>

enum { TEXT_MAX = 1048576, ARGUMENTS_MAX = 8000 };

char text[1048577];           // the whole file
char words[1048577];          // the words of the current command, without their quotes
char *arguments[8001];        // where each one starts, then 0
long status[1];               // of the last command

char *name;                   // of the file
char *src;                    // the next character to read
char *to;                     // the end of the words
long line;
long command_line;            // where the current command starts

void print(char *s) {
  long n = 0;
  while (s[n]) n = n + 1;
  syscall(1, 2, s, n);
}

void print_number(long n) {
  char *digits = "0123456789";
  if (n > 9) print_number(n / 10);
  syscall(1, 2, digits + n % 10, 1);
}

void fail(char *message, long at) {
  print("run: ");
  if (at) {
    print(name);
    print(":");
    print_number(at);
    print(": ");
  }
  print(message);
  print("\n");
  syscall(60, 1, 0, 0);
}

long is_blank(long c) {
  return c == ' ' || c == '\t';
}

long is_special(long c) {              // for a shell, outside quotes
  return c == '$' || c == '`' || c == '\\' || c == '*' || c == '?' || c == '[' || c == ']'
      || c == '{' || c == '}' || c == '|' || c == '&' || c == ';' || c == '<' || c == '>'
      || c == '(' || c == ')' || c == '~' || c == '!' || c == '\r';
}

void add_quoted(long quote) {
  long start = line;
  src = src + 1;
  while (*src != quote) {
    if (*src == 0) fail("missing quote", start);
    if (quote == '"' && (*src == '$' || *src == '`' || *src == '\\'))
      fail("this is not supported between these quotes", line);
    if (*src == '\n') line = line + 1;
    *to = *src;
    to = to + 1;
    src = src + 1;
  }
  src = src + 1;
}

void add_word() {
  while (*src && *src != '\n' && !is_blank(*src)) {
    if (*src == '"' || *src == '\'') add_quoted(*src);
    else if (*src == '\\' && src[1] == '\n') {
      src = src + 2;
      line = line + 1;
    } else {
      if (is_special(*src)) fail("a character is not supported outside quotes", line);
      *to = *src;
      to = to + 1;
      src = src + 1;
    }
  }
  *to = 0;
  to = to + 1;
}

long read_command() {                  // returns the number of words
  long count = 0;
  to = words;
  command_line = line;
  while (*src && *src != '\n') {
    if (is_blank(*src)) src = src + 1;
    else if (*src == '\\' && src[1] == '\n') {
      src = src + 2;
      line = line + 1;
    } else if (*src == '#') {
      while (*src && *src != '\n') src = src + 1;
    } else {
      if (count == ARGUMENTS_MAX) fail("too many words", line);
      arguments[count] = to;
      count = count + 1;
      add_word();
    }
  }
  if (*src) {
    src = src + 1;
    line = line + 1;
  }
  arguments[count] = 0;
  return count;
}

long is_path(char *s) {                // the word has a /
  while (*s && *s != '/') s = s + 1;
  return *s == '/';
}

// wait4 has a fourth argument, where to write what the command used. It is in r10,
// which is 0 when a program starts, and the programs made by cc never change it.
void execute(char **environment) {
  long child = syscall(57, 0, 0, 0);             // fork
  long code;
  if (child < 0) fail("cannot start a command", command_line);
  if (child == 0) {
    code = syscall(59, arguments[0], arguments, environment);        // execve
    print("run: cannot run ");         // it only returns if it fails
    print(arguments[0]);
    print(", error ");
    print_number(-code);
    print("\n");
    syscall(60, 127, 0, 0);
  }
  while (syscall(61, child, status, 0) == -4) {  // wait4, again after a signal
  }
  code = status[0] >> 8 & 255;
  if (status[0] & 127) code = 128 + (status[0] & 127);     // stopped by a signal
  if (code == 0) return;
  print("run: ");
  print(name);
  print(":");
  print_number(command_line);
  print(": ");
  print(arguments[0]);
  print(" failed, status ");
  print_number(code);
  print("\n");
  syscall(60, code, 0, 0);
}

long main(long argc, char **argv) {
  long file;
  long n = 1;
  long size = 0;
  long count;
  char *first;
  if (argc != 2) fail("usage: run FILE", 0);
  name = argv[1];
  file = syscall(2, name, 0, 0);
  if (file < 0) fail("cannot read the file", 0);
  while (n) {
    n = syscall(0, file, text + size, TEXT_MAX - size);
    if (n < 0) fail("cannot read the file", 0);
    size = size + n;
  }
  if (size == TEXT_MAX) fail("the file is too big", 0);
  syscall(3, file, 0, 0);
  line = 1;
  src = text;                          // nothing is executed if the file is not a text
  while (src < text + size) {
    if (*src == 0) fail("this is not a text", line);
    if (*src == '\n') line = line + 1;
    src = src + 1;
  }
  line = 1;
  src = text;
  while (src < text + size) {
    count = read_command();
    if (count) {
      first = arguments[0];
      if (*first == 'c' && first[1] == 'd' && first[2] == 0) {
        if (count != 2) fail("usage: cd DIRECTORY", command_line);
        if (syscall(80, arguments[1], 0, 0) < 0)
          fail("cannot go to this directory", command_line);
      } else {
        if (!is_path(first)) fail("the program must be given with its path", command_line);
        execute(argv + argc + 1);
      }
    }
  }
  return 0;
}
