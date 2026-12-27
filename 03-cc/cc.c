// cc OUTPUT INPUT
//
// A compiler for a small part of C, to static x86-64 Linux programs.
//
// This file is the readable twin of cc.asm, with the same main functions. It is
// NOT part of the build chain: the tests check that both give the same results. It
// is written in the language it compiles, so it can also compile itself.
//
// The language is what 04-c/c.c and 04-c/run.c need:
//   types         long, char, and pointers to them; void for functions
//   declarations  functions, prototypes, enum constants, global variables and
//                 arrays (always zero at start), local variables; every size of an
//                 array and value of an enum constant is a single number
//   statements    if else while return { }
//   operators     = || && | ^ & == != < > <= >= << >> + - * / % ! and unary - *
//                 calls, a[i]; a pointer minus a pointer only for char *
//   others        numbers such as 12 and 0x1F, 'c', "text", \n \t \r \\ \' \"
//   system calls  syscall(number, a, b, c), always with four arguments
// The program starts with main, always with two arguments. Unlike in C, every value is
// computed as a long, even a small number like 1. #include lines are ignored: they are
// only there for a real C compiler. Tabs are refused outside quotes.
//
// It refuses what it does not support, but does not find every mistake: a name
// declared twice in a block, or that is a word of C such as for, wrong types, a number
// above 64 bits... So always check a program with a real C compiler too.
//
// How the generated code works: an expression leaves its value in rax. Operands
// and arguments wait on the stack. Each function is called through a slot, 8
// bytes placed before it that hold its address once it is known.

#include <unistd.h>

// Nothing checks the size of the output, nor the number of symbols: the size of the
// input is enough. A character of the input never gives more than 16 bytes of code. The
// worst is a<a<a: 14 bytes for each a, a char, and 15 for each <. And a name takes at
// least two characters, with the one that separates it from the next name. Only the stack
// has no check: more than 100000 nested parentheses can stop cc with a segmentation fault,
// before it writes anything.

enum { INPUT_MAX = 1048575 };
enum { BASE = 0x400000, DATA = 0x1800000, DATA_MAX = 0x7F000000 };

// Words. Other ones are the character itself, or both: first + 256 * second.
enum { END, NUMBER = '0', WORD = 'a', STRING = '"' };
enum { IF = 65536, ELSE, WHILE, RETURN, ENUM, VOID, CHAR, LONG };

// Kinds of symbols. An array is a constant: the address of its first element. A function
// is DECLARED as long as it has no body.
enum { NEW, KEYWORD, CONSTANT, LOCAL, GLOBAL, DECLARED, FUNCTION };

// Types: 0 is char, 1 is long, and each pointer level adds 2. void is -1, which makes
// void * a long: it can be passed around, but not used as a pointer.

char input[1048576];
char output[16778000];

char *names[525000];         // symbols start at 1; each name stays in the input
long lengths[525000];
long kinds[525000];
long types[525000];
long values[525000];         // number, address, or distance from rbp
long sizes[525000];          // of the arguments of a function

char *src;        // next character of the input
char *input_end;
long line;        // its line number
long here;        // size of the output
long symbols_end;
long data;        // address of the next global variable

long tok;         // current word
long num;         // its value, for a number
char *name;       // its place and its length, for a name
long len;
long sym;         // its symbol, for a name; 0 if unknown

long type;        // type of the last expression
long lval;        // 1 if rax holds the address of its value, not the value
long frame;       // place of the last local variable, from rbp: below 0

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

void fatal(char *message) {
  print("cc: line ");
  print_number(line);
  print(": ");
  print(message);
  print("\n");
  syscall(60, 1, 0, 0);
}

// ---- Output ----

void code(long n, long value) {        // the n low bytes of value
  while (n) {
    output[here] = value;
    here = here + 1;
    value = value >> 8;
    n = n - 1;
  }
}

void put(long at, long value) {        // 4 bytes, somewhere earlier
  long end = here;
  here = at;
  code(4, value);
  here = end;
}

void patch(long at) {                  // makes the jump that ends here land here
  put(at - 4, here - at);
}

// ---- Words ----

long is_digit(long c) {
  return c >= '0' && c <= '9';
}

long is_letter(long c) {               // or a digit
  return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '_' || is_digit(c);
}

long digit_value(long c) {
  if (is_digit(c)) return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 255;
}

long character() {                     // one character between quotes
  long c = *src;
  if (c == 0 || c == '\n') fatal("missing quote");
  src = src + 1;
  if (c != '\\') return c;
  c = *src;
  src = src + 1;
  if (c == 'n') return '\n';
  if (c == 't') return '\t';
  if (c == 'r') return '\r';
  if (c != '\\' && c != '\'' && c != '"') fatal("unknown escape");
  return c;
}

void read_number() {
  long radix = 10;
  if (*src == '0') {
    radix = 1;                         // only zeros: there are no octal numbers
    if (src[1] == 'x') {
      radix = 16;
      src = src + 2;
    }
  }
  num = 0;
  while (is_letter(*src)) {
    if (digit_value(*src) >= radix) fatal("bad number");
    num = num * radix + digit_value(*src);
    src = src + 1;
  }
  if (src[-1] == 'x') fatal("bad number");       // 0x alone
  tok = NUMBER;
}

long same(char *a, char *b, long n) {
  while (n) {
    if (*a != *b) return 0;
    a = a + 1;
    b = b + 1;
    n = n - 1;
  }
  return 1;
}

void read_name() {
  name = src;
  while (is_letter(*src)) src = src + 1;
  len = src - name;
  tok = WORD;
  sym = symbols_end - 1;               // the last symbol of this name
  while (sym) {
    if (lengths[sym] == len && same(names[sym], name, len)) {
      if (kinds[sym] == KEYWORD) tok = values[sym];
      return;
    }
    sym = sym - 1;
  }
}

long is_include() {
  return *src == '#' && src[1] == 'i' && src[2] == 'n' && src[3] == 'c';
}

void skip_blanks() {                   // and comments
  while (1) {
    if (*src == '\n') {
      line = line + 1;
      src = src + 1;
    } else if (*src == ' ') {
      src = src + 1;
    } else if (*src == '/' && src[1] == '/' || is_include()) {
      while (*src != 0 && *src != '\n') {
        // in C, the comment would go on
        if (*src == '\\' && src[1] == '\n') fatal("unknown escape");
        src = src + 1;
      }
    } else return;
  }
}

long precedence(long op) {             // 0 if this is not a binary operator
  if (op == '|' + 256 * '|') return 1;
  if (op == '&' + 256 * '&') return 2;
  if (op == '|') return 3;
  if (op == '^') return 4;
  if (op == '&') return 5;
  if (op == '=' + 256 * '=' || op == '!' + 256 * '=') return 6;
  if (op == '<' || op == '>') return 7;
  if (op == '<' + 256 * '=' || op == '>' + 256 * '=') return 7;
  if (op == '<' + 256 * '<' || op == '>' + 256 * '>') return 8;
  if (op == '+' || op == '-') return 9;
  if (op == '*' || op == '/' || op == '%') return 10;
  return 0;
}

// These two are refused, as C reads them as one word: a--b, a/*b.
long is_refused(long op) {
  return op == '-' + 256 * '-' || op == '/' + 256 * '*';
}

void next() {
  long pair;
  skip_blanks();
  if (is_digit(*src)) read_number();
  else if (is_letter(*src)) read_name();
  else if (*src == '\'') {
    src = src + 1;
    num = character();
    if (*src != '\'') fatal("missing quote");
    src = src + 1;
    tok = NUMBER;
  } else {
    tok = *src & 255;                  // a string starts after its quote
    src = src + 1;
    pair = tok + 256 * *src;
    if (*src && (precedence(pair) || is_refused(pair))) {
      tok = pair;
      src = src + 1;
    }
  }
}

void expect(long t) {
  if (tok != t) fatal("unexpected word");
  next();
}

// ---- Symbols ----

void add(long kind, long t, long value) {        // with the current name
  sym = symbols_end;
  symbols_end = symbols_end + 1;
  names[sym] = name;
  lengths[sym] = len;
  kinds[sym] = kind;
  types[sym] = t;
  values[sym] = value;
}

long type_and_name() {                 // returns the type of the current name
  long t = tok - CHAR;
  if (tok < VOID) fatal("unexpected word");
  next();
  while (tok == '*') {
    t = t + 2;
    next();
  }
  if (tok != WORD) fatal("unexpected word");
  return t;
}

// ---- Expressions ----

void expression();

void rvalue() {                        // turns an address into its value
  if (lval) {
    if (type == 0) code(4, 0x00BE0F48);          // movsx rax, byte [rax]
    else code(3, 0x008B48);                      // mov rax, [rax]
    lval = 0;
  }
}

void store() {                         // the address is on the stack
  if (type == 0) {
    code(3, 0x018859);                           // pop rcx; mov [rcx], al
    code(4, 0xC0BE0F48);                         // movsx rax, al
  } else code(4, 0x01894859);                    // pop rcx; mov [rcx], rax
}

void load_number(long n) {
  code(2, 0xB848);                               // mov rax, n
  code(8, n);
}

void string() {
  long at;
  code(1, 0xE8);                                 // call over the string
  code(4, 0);
  at = here;
  while (*src != '"') code(1, character());
  src = src + 1;
  code(1, 0);
  patch(at);
  code(1, 0x58);                                 // pop rax
  type = 2;
  next();
}

void call(long s) {
  long size = 0;                       // of the arguments
  next();
  expect('(');
  if (tok != ')') {
    expression();
    rvalue();
    code(1, 0x50);                               // push rax
    size = 8;
    while (tok == ',') {
      next();
      expression();
      rvalue();
      code(1, 0x50);                             // push rax
      size = size + 8;
    }
  }
  expect(')');
  if (size != sizes[s]) fatal("wrong number of arguments");
  code(3, 0x2514FF);                             // call [slot]
  code(4, values[s]);
  code(3, 0xC48148);                             // add rsp, size
  code(4, size);
  type = types[s];
  if (type == 0) code(4, 0xC0BE0F48);            // movsx rax, al
}

void primary() {
  lval = 0;
  if (tok == STRING) string();
  else if (tok == NUMBER) {
    load_number(num);
    type = 1;
    next();
  } else {
    if (tok != WORD) fatal("unexpected word");
    if (sym == 0) fatal("unknown name");
    if (kinds[sym] >= DECLARED) call(sym);
    else {
      type = types[sym];
      if (kinds[sym] != CONSTANT) lval = 1;
      if (kinds[sym] == LOCAL) {
        code(3, 0x858D48);                       // lea rax, [rbp + offset]
        code(4, values[sym]);
      } else load_number(values[sym]);
      next();
    }
  }
}

void postfix() {
  long t;
  while (tok == '[') {
    rvalue();
    t = type;
    if (t < 2) fatal("bad use of a pointer");
    code(1, 0x50);                               // push rax
    next();
    expression();
    rvalue();
    expect(']');
    if (t > 2) code(4, 0x03E0C148);              // shl rax, 3
    code(4, 0xC8014859);                         // pop rcx; add rax, rcx
    type = t - 2;
    lval = 1;
  }
}

void unary() {
  long op = tok;
  if (op == '(') {
    next();
    expression();
    expect(')');
    postfix();
  } else if (op == '-' || op == '!' || op == '*') {
    next();
    unary();
    rvalue();
    if (op == '*') {
      if (type < 2) fatal("bad use of a pointer");
      type = type - 2;
      lval = 1;
    } else {
      if (op == '-') code(3, 0xD8F748);          // neg rax
      else {
        code(4, 0x0FC08548);                     // test rax, rax
        code(2, 0xC094);                         // sete al
        code(4, 0xC0B60F48);                     // movzx rax, al
      }
      type = 1;
    }
  } else {
    primary();
    postfix();
  }
}

void compare(long set) {
  code(3, 0xC83948);                             // cmp rax, rcx
  code(3, 0xC0000F + 256 * set);                 // set.. al
  code(4, 0xC0B60F48);                           // movzx rax, al
}

void operate(long op) {                // left on the stack, right in rax
  code(4, 0x58C18948);                           // mov rcx, rax; pop rax
  if (op == '+') code(3, 0xC80148);              // add rax, rcx
  if (op == '-') code(3, 0xC82948);              // sub rax, rcx
  if (op == '*') code(4, 0xC1AF0F48);            // imul rax, rcx
  if (op == '&') code(3, 0xC82148);              // and rax, rcx
  if (op == '|') code(3, 0xC80948);              // or rax, rcx
  if (op == '^') code(3, 0xC83148);              // xor rax, rcx
  if (op == '/' || op == '%') {
    code(2, 0x9948);                             // cqo
    code(3, 0xF9F748);                           // idiv rcx
    if (op == '%') code(3, 0xD08948);            // mov rax, rdx
  }
  if (op == '<' + 256 * '<') code(3, 0xE0D348);  // shl rax, cl
  if (op == '>' + 256 * '>') code(3, 0xF8D348);  // sar rax, cl
  if (op == '=' + 256 * '=') compare(0x94);
  if (op == '!' + 256 * '=') compare(0x95);
  if (op == '<') compare(0x9C);
  if (op == '>' + 256 * '=') compare(0x9D);
  if (op == '<' + 256 * '=') compare(0x9E);
  if (op == '>') compare(0x9F);
}

void normalize() {                     // rax = 0 or 1; keeps the zero flag
  code(4, 0x0FC08548);                           // test rax, rax
  code(2, 0xC095);                               // setne al
  code(4, 0xC0B60F48);                           // movzx rax, al
}

void binary(long lowest) {             // operators of at least this precedence
  long op;
  long p;
  long t;
  long at;
  unary();
  while (precedence(tok) >= lowest) {
    op = tok;
    p = precedence(op);
    t = type;
    rvalue();
    if (p <= 2) {
      normalize();
      if (p == 2) code(2, 0x840F);               // je end
      else code(2, 0x850F);                      // jne end
      code(4, 0);
      at = here;
      next();
      binary(p + 1);
      rvalue();
      normalize();
      patch(at);
      type = 1;
    } else {
      code(1, 0x50);                             // push rax
      next();
      binary(p + 1);
      rvalue();
      if (p == 9 && type < 2 && t >= 2) {        // pointer + or - number
        if (t > 2) code(4, 0x03E0C148);          // shl rax, 3
        operate(op);
        type = t;
      } else {
        if (p == 9 && type >= 2) {               // only char * - char *
          if (op != '-' || t != 2 || type != 2) fatal("bad use of a pointer");
        }
        operate(op);
        type = 1;
      }
    }
  }
}

void assignment() {
  long t;
  if (tok == '=') {
    if (lval == 0) fatal("not a variable");
    t = type;
    code(1, 0x50);                               // push rax
    next();
    expression();
    rvalue();
    type = t;
    store();
  }
}

void expression() {
  binary(1);
  assignment();
}

// ---- Statements ----

void statement();

void block() {
  long mark = symbols_end;
  next();
  while (tok != '}') statement();
  symbols_end = mark;                  // forgets the variables of the block
  next();
}

void condition() {                     // ends with a jump to patch
  next();
  expect('(');
  expression();
  rvalue();
  expect(')');
  code(5, 0x840FC08548);                         // test rax, rax; je
  code(4, 0);
}

void if_statement() {
  long at;
  condition();
  at = here;
  statement();
  if (tok == ELSE) {
    code(1, 0xE9);                               // jmp end
    code(4, 0);
    patch(at);
    at = here;
    next();
    statement();
  }
  patch(at);
}

void while_statement() {
  long start = here;
  long at;
  condition();
  at = here;
  statement();
  code(1, 0xE9);                                 // jmp start
  code(4, start - here - 4);
  patch(at);
}

void return_statement() {
  next();
  if (tok != ';') {
    expression();
    rvalue();
  }
  code(2, 0xC3C9);                               // leave; ret
  expect(';');
}

void local_variable() {                // long x = 1; continues as x = 1;
  long t = type_and_name();
  frame = frame - 8;
  add(LOCAL, t, frame);
  primary();
  assignment();
  expect(';');
}

void statement() {
  if (tok == '{') block();
  else if (tok == IF) if_statement();
  else if (tok == WHILE) while_statement();
  else if (tok == RETURN) return_statement();
  else if (tok >= VOID) local_variable();
  else {
    expression();
    expect(';');
  }
}

// ---- Declarations ----

void enumerator(long n) {              // and the next ones; n is the default value
  if (tok != WORD) fatal("unexpected word");
  if (sym) fatal("already defined");
  add(CONSTANT, 1, n);
  next();
  if (tok == '=') {
    next();
    expect(NUMBER);
    n = num;
    values[symbols_end - 1] = n;
  }
  if (tok == ',') {
    next();
    enumerator(n + 1);
  }
}

void enumeration() {
  next();
  expect('{');
  enumerator(0);
  expect('}');
  expect(';');
}

void argument() {                      // and the next ones
  long t = type_and_name();
  add(LOCAL, t, 0);
  next();
  if (tok == ',') {
    next();
    argument();
  }
}

void function(long s) {
  long mark = symbols_end;
  long size = 0;                       // of the arguments
  long at = 0;
  next();
  if (tok != ')') argument();
  expect(')');
  while (mark + at < symbols_end) {    // the last argument is at rbp + 16
    at = at + 1;
    values[symbols_end - at] = 16 + size;
    size = size + 8;
  }
  if (kinds[s] == NEW) {
    kinds[s] = DECLARED;
    values[s] = BASE + here;
    sizes[s] = size;
    code(8, 0);                                  // the slot
  }
  if (kinds[s] != DECLARED) fatal("already defined");
  if (sizes[s] != size) fatal("wrong number of arguments");
  if (tok == ';') {
    symbols_end = mark;
    next();
    return;
  }
  if (tok != '{') fatal("unexpected word");
  kinds[s] = FUNCTION;
  put(values[s] - BASE, BASE + here);            // fills the slot
  code(4, 0xE5894855);                           // push rbp; mov rbp, rsp
  code(3, 0xC48148);                             // add rsp, frame
  code(4, 0);
  at = here;
  frame = 0;
  block();
  put(at - 4, frame);
  code(4, 0xC3C9C031);                           // xor eax, eax; leave; ret
  symbols_end = mark;
}

void declaration() {
  long t;
  long s;
  long size = 8;
  if (tok == ENUM) {
    enumeration();
    return;
  }
  t = type_and_name();
  if (sym == 0) add(NEW, t, 0);
  s = sym;
  next();
  if (tok == '(') {
    function(s);
    return;
  }
  if (kinds[s] != NEW) fatal("already defined");
  kinds[s] = GLOBAL;
  values[s] = data;
  if (tok == '[') {
    kinds[s] = CONSTANT;
    types[s] = types[s] + 2;
    next();
    expect(NUMBER);
    expect(']');
    size = num;
    if (size < 0 || size > DATA_MAX) fatal("too big");
    if (types[s] != 2) size = size * 8;
  }
  data = data + size;
  if (data > DATA_MAX) fatal("too big");
  expect(';');
}

// ---- Program ----

void header() {
  code(8, 0x00010102464C457F);                   // ELF, 64-bit
  code(8, 0);
  code(8, 0x00000001003E0002);                   // executable, x86-64
  code(8, BASE + 120);                           // entry point
  code(8, 64);                                   // program header offset
  code(8, 0);
  code(8, 0x0038004000000000);                   // header sizes
  code(8, 1);                                    // one program header
  code(8, 0x0000000700000001);                   // loadable, all rights
  code(8, 0);                                    // offset in the file
  code(8, BASE);                                 // address, twice
  code(8, BASE);
  code(8, 0);                                    // size in the file, patched
  code(8, 0);                                    // size in memory, patched
  code(8, 0x1000);                               // alignment
  code(4, 0x24048B48);                           // mov rax, [rsp]
  code(5, 0x08244C8D48);                         // lea rcx, [rsp + 8]
  code(2, 0x5150);                               // push rax; push rcx
  code(3, 0x2514FF);                             // call [the slot of main,
  code(4, BASE + 147);                           //   just after this code]
  code(2, 0xC789);                               // mov edi, eax
  code(5, 0x3CB8);                               // mov eax, 60: exit
  code(2, 0x050F);                               // syscall
}

void syscall_body() {                  // of the last symbol
  kinds[symbols_end - 1] = FUNCTION;
  put(here - 8, BASE + here);                    // its slot
  code(5, 0x2024448B48);                         // mov rax, [rsp + 32]
  code(5, 0x18247C8B48);                         // mov rdi, [rsp + 24]
  code(5, 0x1024748B48);                         // mov rsi, [rsp + 16]
  code(5, 0x0824548B48);                         // mov rdx, [rsp + 8]
  code(3, 0xC3050F);                             // syscall; ret
}

void prelude() {                       // what is known before the input
  long n = IF;
  src = "if else while return enum void char long ";
  while (n <= LONG) {
    next();
    add(KEYWORD, 0, n);
    n = n + 1;
  }
  src = "long main(long argc, char **argv); long syscall(long n, long a, long b, long c);;";
  next();
  declaration();
  declaration();
  syscall_body();
}

void read_input(char *path) {
  long file = syscall(2, path, 0, 0);
  long n = 1;
  src = input;
  while (n) {
    if (src == input + INPUT_MAX) fatal("too big");
    n = syscall(0, file, src, input + INPUT_MAX - src);
    if (n < 0) fatal("cannot read the input");
    src = src + n;
  }
  input_end = src;
}

long main(long argc, char **argv) {
  long s = 1;
  long file;
  line = 1;
  if (argc != 3) fatal("usage: cc OUTPUT INPUT");
  read_input(argv[2]);
  symbols_end = 1;
  data = DATA;
  header();
  prelude();
  src = input;
  next();
  while (tok != END) declaration();
  if (src != input_end + 1) fatal("unexpected word");       // a zero, but not the final one
  while (s < symbols_end) {
    if (kinds[s] == DECLARED) fatal("function without a body");
    s = s + 1;
  }
  put(96, here);
  put(104, data - BASE);
  file = syscall(2, argv[1], 0x241, 0x1ED);
  if (syscall(1, file, output, here) != here) fatal("cannot write the output");
  return 0;
}
