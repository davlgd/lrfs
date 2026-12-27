// c -o OUTPUT [-I DIR]... [-D NAME=VALUE]... FILE.c...
//
// A C compiler, to static x86-64 Linux programs. It is written in the small language
// of 03-cc (see the top of 03-cc/cc.c), and knows enough of C to compile a real
// compiler, tcc, with its library. It knows little more: anything else is refused.
//
// The language: C89, plus long long, // comments, declarations anywhere in a block,
// unnamed struct and union members, and arrays whose size is computed at run time, only
// in the first block of a function and before any label. Such an array has no sizeof.
//
// Not supported, and refused:
//   functions   called without being declared, with () for unknown parameters, with a
//               struct as an argument or as a result (a prototype can have this result),
//               old-style definitions
//   types       _Bool, left out for int, enum NAME after its definition, attributes,
//               bit-fields without a name, a struct NAME defined again in a block
//   constants   numbers with a point, unless only a 0 comes after it, as in 10.0; wide
//               strings; several characters between single quotes; \x; a division by a
//               negative number where a constant is needed
//   variables   of a struct type that is only completed later in the file, or declared
//               again with the size of an array that had none
//   values      initial values that leave out inner braces, have some around one value or
//               one string, give a name or an index, are for a bit-field, or are for a
//               static variable with a real type
//   others      declarations in for (...), case 1 ... 3, the unary +, __alignof__,
//               a member of anything else than a variable, as in (a = b).c
//   macros      with () or with ... for parameters, a name used without its arguments,
//               # and ## on anything else than one name or number
//   directives  all but #define, #undef, #include "..." or <...>, and the #if family,
//               where a name that is not a macro is not 0
//
// There is no __LINE__, __FILE__ or __func__. The last #define of a name is used, even if
// it is different. Trigraphs such as ??= are left as they are. const and volatile are read
// and ignored: nothing is ever optimized. Unlike a full compiler, it does not check that
// pointers have the right type, nor that const objects are left alone. Numbers with a point
// are computed as long doubles, then rounded to their type. A bit-field of more than 32 bits
// is computed with its declared type (gcc keeps its exact width: this changes the result
// when it overflows). In x += f(), x is read before the call (gcc reads it after).
//
// Each FILE is compiled on its own, then all of them are put together in the program,
// which starts at the function _start. Nothing is added: the library is given as
// source files, like the rest.
//
// How the generated code works. An expression leaves its value in rax, always extended
// to 64 bits according to its type. A float or a double is in rax too, as raw bits. A
// long double is on top of the x87 stack. For a struct, rax holds its address. What
// has to wait goes to the stack. A variable is always read and written through its
// address, itself an expression.
//
// How functions are called. This is not the usual convention. All arguments are on the
// stack, the first one at the lowest address, each in a whole number of 8-byte words:
// this makes <stdarg.h> easy to write. The caller removes them. The result is in rax,
// or on top of the x87 stack. No register is preserved, except rsp and rbp. What waits on
// the stack is lost when setjmp returns again: it must come first, as in setjmp(x) == 0.
//
// One statement is not C: __code(0x0F, 0x05); puts these bytes in the program. After
// the start of a function, its first argument is at [rbp + 16].

#include <unistd.h>

enum { BASE = 0x400000, HEADER = 120 };

// Sizes of the tables. Each one is checked when something is added.
enum { INPUT_MAX = 33554432, TEXT_MAX = 16777216, WORD_MAX = 1048000 };
enum { NAMES_MAX = 2097152, TOKENS_MAX = 4194000, CODE_MAX = 33554000 };
enum { TYPES_MAX = 1048000, SYMBOLS_MAX = 4194000, NODES_MAX = 8388000 };
enum { LINKS_MAX = 1048000, RELOCATIONS_MAX = 8388000, SMALL_MAX = 65000 };

// ---- Words ----
// A punctuation mark is its characters: first + 256 * second + 65536 * third.
enum { END, NEWLINE, NAME, NUMBER, CHARACTER, STRING, PARAMETER };
enum {
  IF = 128, ELSE, WHILE, DO, FOR, SWITCH, CASE, DEFAULT, BREAK, CONTINUE, RETURN,
  GOTO, SIZEOF, CODE_BYTES,
  TYPEDEF, EXTERN, STATIC, AUTO, REGISTER, INLINE, CONST, VOLATILE, RESTRICT,
  K_VOID, K_CHAR, K_SHORT, K_INT, K_LONG, K_FLOAT, K_DOUBLE, K_SIGNED, K_UNSIGNED,
  K_STRUCT, K_UNION, K_ENUM
};
enum { INCREMENT = 11051, DECREMENT = 11565, ARROW = 15917, DOTS = 3026478 };
enum { AND_AND = 9766, OR_OR = 31868, SHIFT_LEFT = 15420, SHIFT_RIGHT = 15934 };
enum { IS_EQUAL = 15677, IS_DIFFERENT = 15649, AT_MOST = 15676, AT_LEAST = 15678 };
enum { HASH_HASH = 8995 };

// Every spelling is kept once, in names: numbers and strings too.
enum { N_TEXT, N_LENGTH, N_NEXT, N_WORD, N_MACRO, N_SYMBOL, N_TAG, N_LINK, N_FIELDS };

// Tokens, in three stacks: the text of the macros, what is being read again after an
// expansion, and the arguments of macros once expanded.
enum { T_KIND, T_NAME, T_FLAGS, T_FIELDS };
enum { FIRST = 1, FINAL = 2 };         // first on its line; never expand it again
enum { MACROS, AGAIN = 4194000, EXPANDED = 8388000 };

enum { M_BODY, M_END, M_PARAMETERS, M_ACTIVE, M_FIELDS };
enum { C_NEXT, C_END, C_START, C_MACRO, C_STOP, C_FIELDS };
enum { F_SOURCE, F_LINE, F_NAME, F_START, F_BRANCHES, F_FIELDS };

// ---- Types ----
// In this order: the type of a + b is the last one of both, once they are at least INT.
enum {
  VOID = 8, CHAR = 16, UCHAR = 24, SHORT = 32, USHORT = 40, INT = 48, UINT = 56,
  LONG = 64, ULONG = 72, FLOAT = 80, DOUBLE = 88, LDOUBLE = 96, BASIC_END = 104
};
// For a function, Y_OF is its result and Y_LIST its parameters. For a struct, Y_LIST is
// its members, and Y_COUNT is 1 if it is a union.
enum { Y_KIND, Y_SIZE, Y_ALIGN, Y_OF, Y_COUNT, Y_LIST, Y_VARIADIC, Y_POINTER, Y_FIELDS };
enum { BASIC, POINTER, ARRAY, FUNCTION, STRUCT };

// ---- Symbols ----
// Also used for the members of a struct and the parameters of a function.
enum {
  S_NAME, S_KIND, S_TYPE, S_VALUE, S_NEXT, S_OLD, S_LEVEL, S_SHIFT, S_WIDTH, S_FIELDS
};
enum { S_TYPEDEF = 1, S_CONSTANT, S_LOCAL, S_VARYING, S_GLOBAL, S_TAG, S_MEMBER };

// What has an address in the program: functions, variables, strings.
enum { L_NAME, L_SECTION, L_OFFSET, L_UNIT, L_FIELDS };
enum { UNDEFINED, CODE, DATA, ZERO };
// Where these addresses must be written, once they are known.
enum { R_SECTION, R_PLACE, R_LINK, R_ADD, R_FIELDS };

// ---- Expressions ----
enum { OP, TYPE, A, B, C, VALUE, TARGET, FIELDS };
enum {
  NUM,       // VALUE
  LOCAL,     // the address rbp + VALUE
  GLOBAL,    // the address of TARGET (a link) + VALUE
  DEREF,     // *A: the only variables, with BITS
  BITS,      // C bits of the variable A, from bit B
  CONVERT,   // (TYPE)A
  ADD, SUB, MUL, DIV, MOD, AND, OR, XOR, SHL, SHR, EQ, NE, LT, LE, GT, GE,
  CHOICE,    // A ? B : C
  COMMA, ASSIGN,
  CALL,      // A(B)
  ARGUMENT,  // A, then the next one, B
  INITIAL    // initial value A for TYPE at offset VALUE; then TARGET
};

char input[33554432];
char text[16777216];
char word[1048576];           // the word being read, or a string
char string[1048576];         // a string, with its escapes replaced
long names[2097152];
long buckets[65536];
long tokens[12582912];
long macros[1048576];
long contexts[65536];         // the expansions being read
long files[65536];            // the files being read
long branches[65536];         // the #if being read: 0, or 1 once a branch was taken
long arguments_at[65536];     // the arguments of macros: first token, end
long folders[65536];          // -I
long types[1048576];
long symbols[4194304];
long visible[1048576];        // the symbols of the current blocks
long nodes[8388608];
long links[1048576];
long relocations[8388608];
char code_bytes[33554432];
char data_bytes[33554432];
long labels[1048576];
long jumps[1048576];
long shapes[65536];           // the declarator being read
long cases[1048576];
long user_labels[65536];

long text_end;
long names_end;
long macro_tokens;
long again_end;
long expanded_end;
long macros_end;
long context;                 // the current one, 0 if none
long file;                    // the same
long branches_end;
long arguments_end;
long folders_end;
long types_end;
long symbols_end;
long visible_end;
long nodes_end;
long links_end;
long relocations_end;
long code_end;
long data_end;
long zero_end;
long labels_end;
long jumps_end;
long shapes_end;
long cases_end;
long user_labels_end;

char *src;                    // next character of the input
long input_end;
long line;
long file_name;
long one_line;                // 1 to stop at the end of the line, in a directive
long length;                  // size of word
long string_length;

long token;                   // the last token, before the expansion of macros
long token_name;              // 0 for punctuation
long token_flags;
long tok;                     // the current word, for the compiler
long tok_name;
long in_condition;            // 1 in an #if: no name is accepted, numbers are long

long level;                   // 0 outside functions
long unit;                    // number of the current FILE
long depth;                   // to refuse what would need too much stack
long storage;                 // of the last declaration read
long declared;                // name of the last declarator
long varying;                 // its number of elements, if it is only known at run time
long unnamed;                 // 1 if the last struct is written there, without a name
long member_offset;           // of the last member found
long bits_used;               // by the members of a struct read so far
long setup;                   // what must be computed before the last result of once()

long first_initial;           // the initial values of a variable
long last_initial;
long initial_count;           // the number of elements found, for an array without a size

long frame;                   // bytes used by local variables
long frame_max;
long return_type;
long return_label;
long break_label;             // -1 outside loops and switches
long continue_label;
long switch_type;             // 0 outside switches
long switch_start;            // its first case
long default_label;

// ---- Messages ----

void print(char *s) {
  long n = 0;
  while (s[n]) n = n + 1;
  syscall(1, 2, s, n);
}

void print_number(long n) {
  char *digit = "0123456789";
  if (n > 9) print_number(n / 10);
  syscall(1, 2, digit + n % 10, 1);
}

void fatal_name(char *message, long name) {      // with this name, if it is not 0
  print("c: ");
  if (file_name) {
    print(text + names[file_name + N_TEXT]);
    print(":");
    print_number(line);
    print(": ");
  }
  print(message);
  if (name) {
    print(" '");
    print(text + names[name + N_TEXT]);
    print("'");
  }
  print("\n");
  syscall(60, 1, 0, 0);
}

void fatal(char *message) {
  fatal_name(message, 0);
}

// ---- Names ----

long same_bytes(char *a, char *b, long n) {
  while (n) {
    if (*a != *b) return 0;
    a = a + 1;
    b = b + 1;
    n = n - 1;
  }
  return 1;
}

long intern(char *s, long n) {         // the name spelled like these n characters
  long hash = 0;
  long i = 0;
  long name;
  char *to;
  while (i < n) {
    hash = hash * 31 + s[i] & 0xFFFFFFF;
    i = i + 1;
  }
  hash = (hash ^ hash >> 14) & 65535;
  name = buckets[hash];
  while (name) {
    if (names[name + N_LENGTH] == n && same_bytes(text + names[name + N_TEXT], s, n))
      return name;
    name = names[name + N_NEXT];
  }
  if (names_end + N_FIELDS > NAMES_MAX || text_end + n + 1 > TEXT_MAX)
    fatal("too many names");
  name = names_end;
  names_end = names_end + N_FIELDS;
  names[name + N_TEXT] = text_end;
  names[name + N_LENGTH] = n;
  names[name + N_NEXT] = buckets[hash];
  buckets[hash] = name;
  to = text + text_end;
  i = 0;
  while (i < n) {
    to[i] = s[i];
    i = i + 1;
  }
  to[n] = 0;
  text_end = text_end + n + 1;
  return name;
}

long intern_string(char *s) {
  long n = 0;
  while (s[n]) n = n + 1;
  return intern(s, n);
}

long is(long name, char *s) {
  return name == intern_string(s);
}

void add_character(long c) {
  if (length >= WORD_MAX) fatal("word too long");
  word[length] = c;
  length = length + 1;
}

void add_string(char *s) {
  while (*s) {
    add_character(*s);
    s = s + 1;
  }
}

// ---- Files ----

void push_file(long name) {            // its text will be at input + input_end
  if (file + 2 * F_FIELDS > SMALL_MAX) fatal("too many #include");
  files[file + F_SOURCE] = src - input;
  files[file + F_LINE] = line;
  files[file + F_NAME] = file_name;
  file = file + F_FIELDS;
  files[file + F_START] = input_end;
  files[file + F_BRANCHES] = branches_end;
  file_name = name;
  line = 0;                            // a text starts with an empty line, which we add
}

void pop_file() {
  if (branches_end != files[file + F_BRANCHES]) fatal("missing #endif");
  input_end = files[file + F_START];
  file = file - F_FIELDS;
  src = input + files[file + F_SOURCE];
  line = files[file + F_LINE];
  file_name = files[file + F_NAME];
}

// Joins the lines that end with \. The line ends that go away are put back after
// the joined line, to keep the count.
void join_lines(char *from, char *end) {
  char *to = from;
  long gone = 0;
  while (from < end) {
    if (*from == 0 || *from == '\r') fatal("this is not a text");
    if (*from == '\\' && from[1] == '\n') {
      from = from + 2;
      gone = gone + 1;
    } else {
      *to = *from;
      to = to + 1;
      while (gone && *from == '\n') {
        *to = '\n';
        to = to + 1;
        gone = gone - 1;
      }
      from = from + 1;
    }
  }
  *to = '\n';
  to[1] = 0;
  input_end = to + 2 - input;
}

long open_file(long name) {            // returns 0 if it does not exist
  long number = syscall(2, text + names[name + N_TEXT], 0, 0);
  long n = 1;
  char *start;
  if (number < 0) return 0;
  push_file(name);
  start = input + input_end;
  start[0] = '\n';
  src = start + 1;
  while (n) {
    if (src - input > INPUT_MAX - 70000) fatal("too big");
    n = syscall(0, number, src, 65536);
    if (n < 0) fatal("cannot read this file");
    src = src + n;
  }
  syscall(3, number, 0, 0);
  src[0] = '\n';                       // so that a last \ still finds a line end
  src[1] = 0;
  join_lines(start, src);
  src = start;
  return 1;
}

// ---- Tokens ----

long is_digit(long c) {
  return c >= '0' && c <= '9';
}

long is_letter(long c) {
  return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '_';
}

void skip_comment() {
  long start = line;
  src = src + 2;
  while (*src != '*' || src[1] != '/') {
    if (*src == 0) {
      line = start;
      fatal("unfinished comment");
    }
    if (*src == '\n') line = line + 1;
    src = src + 1;
  }
  src = src + 2;
}

void scan_quoted(long quote) {
  length = 0;
  add_character(quote);
  src = src + 1;
  while (*src != quote) {
    if (*src == '\\') {
      add_character('\\');
      src = src + 1;
    }
    if (*src == '\n') fatal("missing quote");
    add_character(*src);
    src = src + 1;
  }
  add_character(quote);
  src = src + 1;
  token_name = intern(word, length);
}

long is_double(long c, long d) {       // punctuation of two characters
  if (d == '=') return c == '<' || c == '>' || c == '=' || c == '!' || c == '+'
                    || c == '-' || c == '*' || c == '/' || c == '%' || c == '&'
                    || c == '|' || c == '^';
  if (d == c) return c == '<' || c == '>' || c == '&' || c == '|' || c == '+'
                  || c == '-' || c == '#';
  return c == '-' && d == '>';
}

void scan() {                          // reads a token from the file
  long c;
  long going = 1;
  token_flags = 0;
  token_name = 0;
  while (going) {
    c = *src;
    if (c == ' ' || c == '\t' || c == 12) src = src + 1;   // 12: a form feed
    else if (c == '\n') {
      if (one_line) {
        token = NEWLINE;
        return;
      }
      src = src + 1;
      line = line + 1;
      token_flags = FIRST;
    } else if (c == '/' && src[1] == '*') skip_comment();
    else if (c == '/' && src[1] == '/') {
      while (*src != '\n') src = src + 1;
    } else going = 0;
  }
  if (c == 0) {
    token = END;
    return;
  }
  length = 0;
  if (is_letter(c)) {
    while (is_letter(*src) || is_digit(*src)) {
      add_character(*src);
      src = src + 1;
    }
    token = NAME;
    token_name = intern(word, length);
    return;
  }
  if (is_digit(c)) {
    while (is_letter(*src) || is_digit(*src) || *src == '.') {
      add_character(*src);
      src = src + 1;
    }
    token = NUMBER;
    token_name = intern(word, length);
    return;
  }
  if (c == '"') {
    scan_quoted(c);
    token = STRING;
    return;
  }
  if (c == '\'') {
    scan_quoted(c);
    token = CHARACTER;
    return;
  }
  if (c < ' ') fatal("unexpected character");
  src = src + 1;
  token = c;
  if (c == '.' && *src == '.' && src[1] == '.') {
    src = src + 2;
    token = DOTS;
  } else if (is_double(c, *src)) {
    token = c + 256 * *src;
    src = src + 1;
    if ((token == SHIFT_LEFT || token == SHIFT_RIGHT) && *src == '=') {
      src = src + 1;
      token = token + 65536 * '=';
    }
  }
}

void get_token(long at) {
  token = tokens[at + T_KIND];
  token_name = tokens[at + T_NAME];
  token_flags = tokens[at + T_FLAGS];
}

void set_token(long at) {
  tokens[at + T_KIND] = token;
  tokens[at + T_NAME] = token_name;
  tokens[at + T_FLAGS] = token_flags;
}

void copy_token(long to, long from) {
  tokens[to + T_KIND] = tokens[from + T_KIND];
  tokens[to + T_NAME] = tokens[from + T_NAME];
  tokens[to + T_FLAGS] = tokens[from + T_FLAGS];
}

long more_again() {                    // room for one more token there
  long at = again_end;
  if (at + T_FIELDS > AGAIN + TOKENS_MAX) fatal("macro too long");
  again_end = at + T_FIELDS;
  return at;
}

void add_token() {
  set_token(more_again());
}

void unexpected() {                    // the current word is an error
  if (tok == END) fatal("unexpected end");
  if (tok_name == 0) {
    length = 0;
    while (tok) {
      add_character(tok & 255);
      tok = tok >> 8;
    }
    tok_name = intern(word, length);
  }
  fatal_name("unexpected word", tok_name);
}

// ---- Macros ----

void push_context(long start, long end, long macro, long stop) {
  long c = context + C_FIELDS;
  if (c + C_FIELDS > SMALL_MAX) fatal("too many macros");
  contexts[c + C_NEXT] = start;
  contexts[c + C_START] = start;
  contexts[c + C_END] = end;
  contexts[c + C_MACRO] = macro;
  contexts[c + C_STOP] = stop;
  if (macro) macros[macro + M_ACTIVE] = macros[macro + M_ACTIVE] + 1;
  context = c;
}

void pop_context() {
  long macro = contexts[context + C_MACRO];
  if (macro) macros[macro + M_ACTIVE] = macros[macro + M_ACTIVE] - 1;
  if (again_end == contexts[context + C_END]) again_end = contexts[context + C_START];
  context = context - C_FIELDS;
}

void push_back() {                     // the last token will be read again
  add_token();
  push_context(again_end - T_FIELDS, again_end, 0, 0);
}

void directive();

void file_token() {
  while (1) {
    scan();
    if (token == END && file > F_FIELDS) pop_file();
    else if (token == '#' && token_flags & FIRST) directive();
    else return;
  }
}

void read_token() {
  long macro;
  long going = 1;
  while (going && context) {
    if (contexts[context + C_NEXT] < contexts[context + C_END]) {
      get_token(contexts[context + C_NEXT]);
      contexts[context + C_NEXT] = contexts[context + C_NEXT] + T_FIELDS;
      going = 0;
    } else if (contexts[context + C_STOP]) {
      token = END;
      token_flags = 0;
      return;
    } else pop_context();
  }
  if (going) file_token();
  if (token == NAME) {                 // a macro is not expanded inside itself
    macro = names[token_name + N_MACRO];
    if (macro && macros[macro + M_ACTIVE]) token_flags = token_flags | FINAL;
  }
}

void next_token();

// Arguments of a macro: two numbers each, from arguments_at[a].
void start_argument(long a) {
  if (a + 2 > SMALL_MAX) fatal("too many macros");
  arguments_at[a] = again_end;
  arguments_end = a + 2;               // a directive may come here, with its own macros
}

void collect_arguments(long macro) {   // after the parenthesis
  long parentheses = 0;
  long count = 1;
  long a = arguments_end;
  long start = line;
  long start_name = file_name;
  start_argument(a);
  read_token();
  while (token != ')' || parentheses) {
    if (token == END) {
      line = start;
      file_name = start_name;
      fatal("unfinished macro call");
    }
    if (token == ',' && parentheses == 0) {
      arguments_at[a + 1] = again_end;
      a = a + 2;
      start_argument(a);
      count = count + 1;
    } else {
      if (token == '(') parentheses = parentheses + 1;
      if (token == ')') parentheses = parentheses - 1;
      add_token();
    }
    read_token();
  }
  arguments_at[a + 1] = again_end;
  if (count != macros[macro + M_PARAMETERS]) fatal("wrong number of arguments for a macro");
}

// Refuses, for # and ##, what is not only one name or number.
void check_word(long at, long end) {
  if (end != at + T_FIELDS || tokens[at + T_KIND] != NAME && tokens[at + T_KIND] != NUMBER)
    fatal("# and ## are only supported with a name or a number");
}

void add_spelling(long at) {
  add_string(text + names[tokens[at + T_NAME] + N_TEXT]);
}

void make_string(long at, long end) {  // for the # operator
  check_word(at, end);
  length = 0;
  add_character('"');
  add_spelling(at);
  add_character('"');
  token = STRING;
  token_name = intern(word, length);
  token_flags = 0;
  add_token();
}

void paste(long left, long right) {    // for the ## operator; the result is at left
  if (right == again_end) return;      // an argument with nothing in it
  check_word(left, right);
  check_word(right, again_end);
  length = 0;
  add_spelling(left);
  add_spelling(right);
  tokens[left + T_NAME] = intern(word, length);
  tokens[left + T_FLAGS] = 0;
  again_end = right;
}

// Adds what a token of a macro becomes. With raw, an argument is not expanded.
void substitute(long at, long a, long raw) {
  long from;
  long end;
  long old_again = again_end;
  long old_expanded = expanded_end;
  if (tokens[at + T_KIND] != PARAMETER) {
    copy_token(more_again(), at);
    return;
  }
  a = a + 2 * tokens[at + T_NAME];
  from = arguments_at[a];
  end = arguments_at[a + 1];
  if (!raw) {
    push_context(from, end, 0, 1);
    next_token();
    while (token != END) {
      if (expanded_end + T_FIELDS > EXPANDED + TOKENS_MAX) fatal("macro too long");
      set_token(expanded_end);
      expanded_end = expanded_end + T_FIELDS;
      next_token();
    }
    pop_context();
    again_end = old_again;
    from = old_expanded;
    end = expanded_end;
  }
  while (from < end) {
    copy_token(more_again(), from);
    from = from + T_FIELDS;
  }
  expanded_end = old_expanded;
}

void build(long macro, long a) {       // adds the whole text of a macro
  long at = macros[macro + M_BODY];
  long end = macros[macro + M_END];
  long last = again_end;               // where the last item starts
  long raw;
  while (at < end) {
    if (tokens[at + T_KIND] == HASH_HASH) {
      if (last == again_end) fatal("## without a word before");
      last = again_end - T_FIELDS;
      at = at + T_FIELDS;
      substitute(at, a, 1);
      paste(last, last + T_FIELDS);
    } else {
      last = again_end;
      if (tokens[at + T_KIND] == '#' && macros[macro + M_PARAMETERS] >= 0) {
        at = at + T_FIELDS;
        raw = a + 2 * tokens[at + T_NAME];
        make_string(arguments_at[raw], arguments_at[raw + 1]);
      } else {
        raw = at + T_FIELDS < end && tokens[at + T_FIELDS + T_KIND] == HASH_HASH;
        substitute(at, a, raw);
      }
    }
    at = at + T_FIELDS;
  }
}

void expand(long macro) {              // puts the text of the macro in place of its name
  long name = token_name;
  long start = again_end;
  long arguments_start = arguments_end;
  long from;
  if (macros[macro + M_PARAMETERS] >= 0) {
    read_token();
    if (token != '(') fatal_name("arguments expected after the macro", name);
    start = again_end;
    collect_arguments(macro);
  }
  from = again_end;
  build(macro, arguments_start);
  arguments_end = arguments_start;
  push_context(from, again_end, macro, 0);
  contexts[context + C_START] = start;           // its arguments go away with it
}

void next_token() {                    // with all macros expanded
  long macro;
  while (1) {
    read_token();
    if (token != NAME || token_flags & FINAL) return;
    macro = names[token_name + N_MACRO];
    if (macro == 0) return;
    expand(macro);
  }
}

// ---- Directives ----

long conditional();
void next();

void skip_line() {                     // up to its end, without reading what it holds
  long quote;
  while (*src != '\n') {
    if (*src == '/' && src[1] == '*') skip_comment();
    else if (*src == '/' && src[1] == '/') {
      while (*src != '\n') src = src + 1;
    } else if (*src == '"' || *src == '\'') {
      quote = *src;
      src = src + 1;
      while (*src != quote && *src != '\n') {
        if (*src == '\\' && src[1] != '\n') src = src + 1;
        src = src + 1;
      }
      if (*src == quote) src = src + 1;
    } else src = src + 1;
  }
}

long condition() {                     // the value of the rest of the line, for #if
  long start = again_end;
  long parenthesis;
  long old_tok = tok;
  long old_name = tok_name;
  long mark = nodes_end;
  long n;
  char *digits = "01";
  scan();
  while (token != NEWLINE) {
    if (token == NAME && is(token_name, "defined")) {
      scan();
      parenthesis = token == '(';
      if (parenthesis) scan();
      if (token != NAME) fatal("name expected");
      n = names[token_name + N_MACRO] != 0;
      if (parenthesis) {
        scan();
        if (token != ')') fatal("missing )");
      }
      token = NUMBER;
      token_name = intern(digits + n, 1);
    }
    add_token();
    scan();
  }
  push_context(start, again_end, 0, 1);
  in_condition = 1;
  next();
  n = conditional();
  if (tok != END) unexpected();
  if (nodes[n + OP] != NUM) fatal("constant expected");
  n = nodes[n + VALUE] != 0;
  pop_context();
  again_end = start;
  nodes_end = mark;
  in_condition = 0;
  tok = old_tok;
  tok_name = old_name;
  return n;
}

// Skips lines up to the branch to keep, or the end, of the current #if.
void skip_group() {
  long inside = 0;
  while (1) {
    skip_line();
    src = src + 1;
    line = line + 1;
    while (*src == ' ' || *src == '\t' || *src == '/' && src[1] == '*') {
      if (*src == '/') skip_comment();
      else src = src + 1;
    }
    if (*src == 0) fatal("missing #endif");
    if (*src == '#') {
      src = src + 1;
      scan();
      if (token == NAME) {
        if (is(token_name, "if") || is(token_name, "ifdef") || is(token_name, "ifndef"))
          inside = inside + 1;
        else if (is(token_name, "endif")) {
          if (inside == 0) {
            branches_end = branches_end - 1;
            return;
          }
          inside = inside - 1;
        } else if (inside == 0 && is(token_name, "else")) {
          if (branches[branches_end - 1] & 2) fatal("second #else");
          branches[branches_end - 1] = branches[branches_end - 1] | 2;
          if (branches[branches_end - 1] == 2) {
            branches[branches_end - 1] = 3;
            return;
          }
        } else if (inside == 0 && is(token_name, "elif")) {
          if (branches[branches_end - 1] & 2) fatal("#elif after #else");
          if (branches[branches_end - 1] == 0) {
            if (condition()) {
              branches[branches_end - 1] = 1;
              return;
            }
          }
        }
      }
    }
  }
}

void add_macro_token() {
  if (macro_tokens + T_FIELDS > MACROS + TOKENS_MAX) fatal("too many macros");
  set_token(macro_tokens);
  macro_tokens = macro_tokens + T_FIELDS;
}

void read_parameters(long macro) {     // of a macro; they are kept before its text
  long count = 0;
  token = ',';
  src = src + 1;
  while (token == ',') {
    scan();
    if (token != NAME) fatal("name expected");
    add_macro_token();
    count = count + 1;
    scan();
  }
  if (token != ')') fatal("missing )");
  macros[macro + M_PARAMETERS] = count;
}

void define() {
  long macro = macros_end;
  long name;
  long parameters = macro_tokens;
  long count;
  long i;
  long last = 0;
  scan();
  if (token != NAME || is(token_name, "defined")) fatal("name expected");
  name = token_name;
  if (macros_end + M_FIELDS > TYPES_MAX) fatal("too many macros");
  macros_end = macros_end + M_FIELDS;
  macros[macro + M_ACTIVE] = 0;
  macros[macro + M_PARAMETERS] = -1;
  if (*src == '(') read_parameters(macro);
  count = macros[macro + M_PARAMETERS];
  macros[macro + M_BODY] = macro_tokens;
  scan();
  while (token != NEWLINE) {
    if (token == NAME) {
      i = 0;
      while (i < count) {
        if (tokens[parameters + T_FIELDS * i + T_NAME] == token_name) {
          token = PARAMETER;
          token_name = i;
          i = count;
        }
        i = i + 1;
      }
    }
    if (last == '#' && count >= 0 && token != PARAMETER) fatal("# without a parameter");
    if (last == 0 && token == HASH_HASH) fatal("## without a word before");
    last = token;
    add_macro_token();
    scan();
  }
  if (last == HASH_HASH) fatal("## without a word after");
  if (last == '#' && count >= 0) fatal("# without a parameter");
  macros[macro + M_END] = macro_tokens;
  names[name + N_MACRO] = macro;
}

long try_file(long folder, long folder_length, char *name) {
  char *s = text + folder;
  long i = 0;
  length = 0;
  while (i < folder_length && *name != '/') {
    add_character(s[i]);
    i = i + 1;
  }
  add_string(name);
  return open_file(intern(word, length));
}

void include() {
  long close = 0;
  long name;
  long i;
  char *path;
  while (*src == ' ' || *src == '\t') src = src + 1;
  if (*src == '"') close = '"';
  if (*src == '<') close = '>';
  if (close == 0) fatal("file name expected");
  src = src + 1;
  length = 0;
  while (*src != close) {
    if (*src == '\n') fatal("file name expected");
    add_character(*src);
    src = src + 1;
  }
  src = src + 1;
  name = intern(word, length);
  skip_line();
  one_line = 0;
  path = text + names[name + N_TEXT];
  if (close == '"') {                  // first look next to the current file
    i = names[file_name + N_LENGTH];
    while (i && text[names[file_name + N_TEXT] + i - 1] != '/') i = i - 1;
    if (try_file(names[file_name + N_TEXT], i, path)) return;
  }
  i = 0;
  while (i < folders_end) {
    if (try_file(names[folders[i] + N_TEXT], names[folders[i] + N_LENGTH], path)) return;
    i = i + 1;
  }
  fatal_name("cannot find the file", name);
}

void directive() {
  long name;
  long keep;
  one_line = 1;
  scan();
  name = token_name;
  if (token != NAME) fatal("unknown directive");
  if (is(name, "define")) define();
  else if (is(name, "undef")) {
    scan();
    if (token != NAME) fatal("name expected");
    names[token_name + N_MACRO] = 0;
  } else if (is(name, "include")) {
    include();
    return;
  } else if (is(name, "if") || is(name, "ifdef") || is(name, "ifndef")) {
    if (branches_end >= SMALL_MAX) fatal("too many #if");
    if (is(name, "if")) keep = condition();
    else {
      scan();
      if (token != NAME) fatal("name expected");
      keep = names[token_name + N_MACRO] != 0;
      if (is(name, "ifndef")) keep = !keep;
    }
    branches[branches_end] = keep;
    branches_end = branches_end + 1;
    if (!keep) skip_group();
  } else if (is(name, "else") || is(name, "elif")) {
    if (branches_end == files[file + F_BRANCHES]) fatal("#else without #if");
    if (branches[branches_end - 1] & 2) fatal("second #else");
    if (is(name, "else")) branches[branches_end - 1] = 3;
    skip_group();
  } else if (is(name, "endif")) {
    if (branches_end == files[file + F_BRANCHES]) fatal("#endif without #if");
    branches_end = branches_end - 1;
  } else fatal_name("unsupported directive", name);
  skip_line();
  one_line = 0;
}

// ---- Words for the compiler ----

void next() {
  if (context == 0) again_end = AGAIN;
  next_token();
  tok = token;
  tok_name = token_name;
  if (tok == '#' || tok == HASH_HASH || tok == NAME && in_condition) unexpected();
  if (tok == NAME && names[tok_name + N_WORD]) tok = names[tok_name + N_WORD];
}

long followed_by(long wanted) {        // looks at the word after the current one
  next_token();
  push_back();
  return token == wanted;
}

void expect(long wanted) {
  if (tok != wanted) unexpected();
  next();
}

void deeper() {
  depth = depth + 1;
  if (depth > 2000) fatal("too many levels");
}

// ---- Types ----

long new_type(long kind, long size, long align, long of) {
  long t = types_end;
  if (t + Y_FIELDS > TYPES_MAX) fatal("too many types");
  types_end = t + Y_FIELDS;
  types[t + Y_KIND] = kind;
  types[t + Y_SIZE] = size;            // -1 if not known
  types[t + Y_ALIGN] = align;
  types[t + Y_OF] = of;
  types[t + Y_COUNT] = 0;
  types[t + Y_LIST] = 0;
  types[t + Y_VARIADIC] = 0;
  types[t + Y_POINTER] = 0;
  return t;
}

long pointer_to(long t) {
  if (types[t + Y_POINTER] == 0) types[t + Y_POINTER] = new_type(POINTER, 8, 8, t);
  return types[t + Y_POINTER];
}

long is_kind(long t, long kind) {
  return types[t + Y_KIND] == kind;
}

long is_integer(long t) {
  return t >= CHAR && t <= ULONG;
}

long is_real(long t) {
  return t >= FLOAT && t <= LDOUBLE;
}

long is_number(long t) {
  return t >= CHAR && t <= LDOUBLE;
}

long is_scalar(long t) {
  return is_number(t) || is_kind(t, POINTER);
}

long is_unsigned(long t) {
  return t == UCHAR || t == USHORT || t == UINT || t == ULONG || t >= BASIC_END;
}

long promoted(long t) {                // what this type becomes in a computation
  if (is_integer(t) && t < INT) return INT;
  return t;
}

long size_of(long t) {                 // refuses a type without a size
  if (types[t + Y_SIZE] < 0) fatal("the size of this type is not known");
  return types[t + Y_SIZE];
}

long array_of(long t, long count) {
  long size = size_of(t);
  long array;
  if (count > 0 && size > 0 && count > 0x7FFFFFFF / size) fatal("too big");
  if (count < 0) size = -1;
  else size = size * count;
  array = new_type(ARRAY, size, types[t + Y_ALIGN], t);
  types[array + Y_COUNT] = count;
  return array;
}

long same_type(long a, long b) {
  long p = types[a + Y_LIST];
  long q = types[b + Y_LIST];
  if (a == b) return 1;
  if (types[a + Y_KIND] != types[b + Y_KIND]) return 0;
  if (types[a + Y_OF] == 0) return 0;  // two basic types, or two structs
  if (!same_type(types[a + Y_OF], types[b + Y_OF])) return 0;
  if (types[a + Y_COUNT] != types[b + Y_COUNT]) return 0;
  if (types[a + Y_VARIADIC] != types[b + Y_VARIADIC]) return 0;
  while (p && q) {
    if (!same_type(symbols[p + S_TYPE], symbols[q + S_TYPE])) return 0;
    p = symbols[p + S_NEXT];
    q = symbols[q + S_NEXT];
  }
  return p == q;
}

// ---- Program ----

long round_up(long n, long to) {
  return n + to - 1 & -to;
}

void put(char *to, long n, long value) {         // the n low bytes of value
  while (n) {
    *to = value;
    to = to + 1;
    value = value >> 8;
    n = n - 1;
  }
}

void code(long n, long value) {
  if (code_end + 8 > CODE_MAX) fatal("the program is too big");
  put(code_bytes + code_end, n, value);
  code_end = code_end + n;
}

long new_link(long name) {
  long l = links_end;
  if (l + L_FIELDS > LINKS_MAX) fatal("too many names");
  links_end = l + L_FIELDS;
  links[l + L_NAME] = name;
  links[l + L_SECTION] = UNDEFINED;
  return l;
}

void define_link(long l, long section, long offset) {
  // "int x;" then "int x = 1;" is allowed in one file
  if (links[l + L_SECTION] != UNDEFINED
      && (links[l + L_SECTION] != ZERO || links[l + L_UNIT] != unit))
    fatal_name("already defined:", links[l + L_NAME]);
  links[l + L_SECTION] = section;
  links[l + L_OFFSET] = offset;
  links[l + L_UNIT] = unit;
}

// The 8 bytes at this place of the code, or of the data, will be the address of link + add.
void relocate(long section, long place, long link, long add) {
  long r = relocations_end;
  if (r + R_FIELDS > RELOCATIONS_MAX) fatal("the program is too big");
  relocations_end = r + R_FIELDS;
  relocations[r + R_SECTION] = section;
  relocations[r + R_PLACE] = place;
  relocations[r + R_LINK] = link;
  relocations[r + R_ADD] = add;
}

long new_data(long size, long align) {           // returns its place; it is all zero
  long at = round_up(data_end, align);
  if (at + size > CODE_MAX) fatal("the program is too big");
  data_end = at + size;
  return at;
}

long new_label() {
  if (labels_end >= TYPES_MAX) fatal("function too long");
  labels[labels_end] = -1;
  labels_end = labels_end + 1;
  return labels_end - 1;
}

void place(long label) {
  labels[label] = code_end;
}

void jump_field(long label) {          // the end of a jump: its distance, known later
  if (jumps_end + 2 > TYPES_MAX) fatal("function too long");
  jumps[jumps_end] = code_end;
  jumps[jumps_end + 1] = label;
  jumps_end = jumps_end + 2;
  code(4, 0);
}

void jump(long label) {
  code(1, 0xE9);                                 // jmp
  jump_field(label);
}

void jump_if_equal(long label) {
  code(2, 0x840F);                               // je
  jump_field(label);
}

void patch_jumps() {
  long i = 0;
  while (i < jumps_end) {
    put(code_bytes + jumps[i], 4, labels[jumps[i + 1]] - jumps[i] - 4);
    i = i + 2;
  }
  jumps_end = 0;
  labels_end = 0;
}

long allocate(long size) {             // room for a local variable
  frame = round_up(frame + size, 8);
  if (frame > 0x40000000) fatal("too many local variables");
  if (frame > frame_max) frame_max = frame;
  return -frame;
}

// ---- Numbers ----

long below(long a, long b) {           // a < b, unsigned
  if ((a < 0) != (b < 0)) return b < 0;
  return a < b;
}

long shift_right(long a, long n) {     // unsigned
  if (n == 0) return a;
  return (a >> 1 & 0x7FFFFFFFFFFFFFFF) >> n - 1;
}

long fit(long n, long t) {             // converts to an integer type or a pointer
  if (t == CHAR) return (n & 0xFF ^ 0x80) - 0x80;
  if (t == UCHAR) return n & 255;
  if (t == SHORT) return (n & 0xFFFF ^ 0x8000) - 0x8000;
  if (t == USHORT) return n & 0xFFFF;
  if (t == INT) return (n & 0xFFFFFFFF ^ 0x80000000) - 0x80000000;
  if (t == UINT) return n & 0xFFFFFFFF;
  return n;
}

long new_node(long op, long type, long a, long b) {
  long n = nodes_end;
  if (n + FIELDS > NODES_MAX) fatal("expression too long");
  nodes_end = n + FIELDS;
  nodes[n + OP] = op;
  nodes[n + TYPE] = type;
  nodes[n + A] = a;
  nodes[n + B] = b;
  nodes[n + C] = 0;
  nodes[n + VALUE] = 0;
  nodes[n + TARGET] = 0;
  return n;
}

long number(long value, long type) {
  long n;
  if (in_condition && type == INT) type = LONG;
  n = new_node(NUM, type, 0, 0);
  nodes[n + VALUE] = value;
  return n;
}

long digit_value(long c) {
  if (is_digit(c)) return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 255;
}

long convert(long n, long type);

long read_number(long name) {
  char *s = text + names[name + N_TEXT];
  long radix = 10;
  long value = 0;
  long most = 0x1999999999999999;      // 2^64 / 10
  long next;
  long type = LONG;
  long longer = 0;
  long positive = 0;
  if (*s == '0') radix = 8;
  if (*s == '0' && (s[1] == 'x' || s[1] == 'X')) {
    radix = 16;
    s = s + 2;
    if (digit_value(*s) > 15) fatal_name("bad number", name);
  }
  if (radix == 16) most = 0x0FFFFFFFFFFFFFFF;
  while (digit_value(*s) < radix) {
    next = value * radix + digit_value(*s);
    if (below(most, value) || below(next, value)) fatal_name("number too big:", name);
    value = next;
    s = s + 1;
  }
  if (*s == '.') {                     // only whole numbers, such as 1.0
    if (s[1] != '0' || s[2] || value < 0 || radix != 10 && value)
      fatal_name("unsupported number", name);
    return convert(number(value, LONG), DOUBLE);
  }
  while (*s) {
    if (*s == 'u' || *s == 'U') positive = positive + 1;
    else if ((*s == 'l' || *s == 'L') && !longer) {
      longer = 1;
      if (s[1] == *s) s = s + 1;
    } else fatal_name("bad number", name);
    s = s + 1;
  }
  if (positive > 1) fatal_name("bad number", name);
  if (!in_condition && !longer && value >= 0) {
    if (value <= 0x7FFFFFFF && !positive) type = INT;
    else if (value <= 0xFFFFFFFF && (positive || radix != 10)) type = UINT;
  }
  if (type == LONG && (positive || value < 0)) type = ULONG;
  if (type == ULONG && radix == 10 && !positive) fatal_name("number too big:", name);
  return number(value, type);
}

long escape_length;                    // of the last escape read

long read_escape(char *s) {            // s is after the backslash
  long c = *s;
  long value = 0;
  escape_length = 1;
  if (c >= '0' && c <= '7') {
    while (escape_length < 4 && s[escape_length - 1] >= '0' && s[escape_length - 1] <= '7') {
      value = value * 8 + s[escape_length - 1] - '0';
      escape_length = escape_length + 1;
    }
    escape_length = escape_length - 1;
    if (value > 255) fatal("bad character");
    return value;
  }
  if (c == 'n') return 10;
  if (c == 't') return 9;
  if (c == 'r') return 13;
  if (c == 'a') return 7;
  if (c == 'b') return 8;
  if (c == 'f') return 12;
  if (c == 'v') return 11;
  if (c != '\\' && c != '\'' && c != '"' && c != '?') fatal("unknown escape");
  return c;
}

void read_strings() {                  // strings that follow each other are joined
  char *s;
  string_length = 0;
  while (tok == STRING) {
    s = text + names[tok_name + N_TEXT] + 1;
    while (*s != '"') {
      if (string_length >= WORD_MAX) fatal("string too long");
      if (*s == '\\') {
        string[string_length] = read_escape(s + 1);
        s = s + 1 + escape_length;
      } else {
        string[string_length] = *s;
        s = s + 1;
      }
      string_length = string_length + 1;
    }
    next();
  }
  string[string_length] = 0;
}

long read_character(long name) {
  char *s = text + names[name + N_TEXT] + 1;
  char c;
  if (*s == '\'') fatal("bad character");
  if (*s == '\\') {
    c = read_escape(s + 1);
    s = s + 1 + escape_length;
  } else {
    c = *s;
    s = s + 1;
  }
  if (*s != '\'') fatal("only one character is supported between quotes");
  return number(c, INT);
}

// ---- Expressions ----

long value(long n);
long binary(long op, long a, long b);

long is_null(long n) {
  return nodes[n + OP] == NUM && nodes[n + VALUE] == 0;
}

long is_fixed(long n) {                // a number, or an address known by the compiler
  return nodes[n + OP] == NUM || nodes[n + OP] == LOCAL || nodes[n + OP] == GLOBAL;
}

long moved(long n, long by, long type) {         // n + by, where n is fixed
  long copy = new_node(nodes[n + OP], type, 0, 0);
  nodes[copy + VALUE] = nodes[n + VALUE] + by;
  nodes[copy + TARGET] = nodes[n + TARGET];
  return copy;
}

// Converts to another type, as a cast does.
long convert(long n, long type) {
  long from = nodes[n + TYPE];
  if (from == type) return n;
  if (type == VOID) return new_node(CONVERT, VOID, n, 0);
  if (!is_scalar(from) || !is_scalar(type)
      || is_real(from) && is_kind(type, POINTER) || is_real(type) && is_kind(from, POINTER))
    fatal("wrong types");
  if (nodes[n + OP] == NUM && !is_real(type)) return number(fit(nodes[n + VALUE], type), type);
  if (is_fixed(n) && !is_real(type) && types[type + Y_SIZE] == 8) return moved(n, 0, type);
  return new_node(CONVERT, type, n, 0);
}

long address_of(long n) {              // &n
  if (nodes[n + OP] == BITS) fatal("a bit-field has no address");
  if (nodes[n + OP] != DEREF) fatal("not a variable");
  return nodes[n + A];
}

long deref(long p) {                   // *p
  long type = nodes[p + TYPE];
  if (!is_kind(type, POINTER)) fatal("this is not a pointer");
  return new_node(DEREF, types[type + Y_OF], p, 0);
}

long local(long at, long type) {       // the variable at rbp + at
  long n = new_node(LOCAL, pointer_to(type), 0, 0);
  nodes[n + VALUE] = at;
  return deref(n);
}

// A bit-field gets its value from two shifts. Up to 32 bits, it becomes an int, or an
// unsigned int if an int cannot hold it.
long bits_value(long n) {
  long type = nodes[n + TYPE];
  long width = nodes[n + C];
  long wide = LONG;
  long left = number(64 - nodes[n + B] - width, INT);
  if (is_unsigned(type)) wide = ULONG;
  if (width == 32 && is_unsigned(type)) type = UINT;
  else if (width <= 32) type = INT;
  n = binary(SHL, convert(nodes[n + A], wide), left);
  return convert(binary(SHR, n, number(64 - width, INT)), type);
}

long value(long n) {                   // arrays and functions become pointers
  long type = nodes[n + TYPE];
  if (is_kind(type, ARRAY)) return convert(address_of(n), pointer_to(types[type + Y_OF]));
  if (is_kind(type, FUNCTION)) return address_of(n);
  if (nodes[n + OP] == BITS) return bits_value(n);
  return n;
}

long add_bytes(long p, long n) {       // p + n, where n is already a number of bytes
  if (is_fixed(p) && nodes[n + OP] == NUM)
    return moved(p, nodes[n + VALUE], nodes[p + TYPE]);
  return new_node(ADD, nodes[p + TYPE], p, n);
}

long step_of(long type) {              // what p + 1 adds to a pointer
  return size_of(types[type + Y_OF]);
}

long scaled(long n, long pointer) {    // an integer, in units of this pointer
  if (!is_integer(nodes[n + TYPE])) fatal("wrong types");
  return binary(MUL, convert(n, LONG), number(step_of(pointer), LONG));
}

long is_comparison(long op) {
  return op >= EQ && op <= GE;
}

// The value of an operation on two known integers of this type.
long compute(long op, long type, long a, long b) {
  long positive = is_unsigned(type);
  if (op == ADD) return a + b;
  if (op == SUB) return a - b;
  if (op == MUL) return a * b;
  if (op == DIV) return a / b;
  if (op == MOD) return a % b;
  if (op == AND) return a & b;
  if (op == OR) return a | b;
  if (op == XOR) return a ^ b;
  if (op == SHL) return a << b;
  if (op == SHR && positive) return shift_right(a, b);
  if (op == SHR) return a >> b;
  if (op == EQ) return a == b;
  if (op == NE) return a != b;
  if (op == GT) return compute(LT, type, b, a);
  if (op == LE) return !compute(LT, type, b, a);
  if (op == GE) return !compute(LT, type, a, b);
  if (positive) return below(a, b);
  return a < b;
}

long pointer_difference(long a, long b) {
  long step = step_of(nodes[a + TYPE]);
  if (step != step_of(nodes[b + TYPE])) fatal("wrong types");
  a = binary(SUB, convert(a, LONG), convert(b, LONG));
  return binary(DIV, a, number(step, LONG));
}

long binary(long op, long a, long b) { // for the operators from ADD to GE
  long type;
  long other;
  long working;                        // the type of the computation
  long x;
  long y;
  a = value(a);
  b = value(b);
  type = nodes[a + TYPE];
  other = nodes[b + TYPE];
  if (op == ADD && is_kind(type, POINTER)) return add_bytes(a, scaled(b, type));
  if (op == ADD && is_kind(other, POINTER)) return add_bytes(b, scaled(a, other));
  if (op == SUB && is_kind(type, POINTER)) {
    if (is_kind(other, POINTER)) return pointer_difference(a, b);
    return add_bytes(a, binary(SUB, number(0, LONG), scaled(b, type)));
  }
  if (is_kind(type, POINTER) || is_kind(other, POINTER)) {
    if (!is_comparison(op) || !is_kind(type, POINTER) && !is_null(a)
        || !is_kind(other, POINTER) && !is_null(b)) fatal("wrong types");
    type = ULONG;
  } else {
    if (!is_number(type) || !is_number(other)) fatal("wrong types");
    if (op >= MOD && op <= SHR && (is_real(type) || is_real(other))) fatal("wrong types");
    type = promoted(type);
    if (op != SHL && op != SHR && promoted(other) > type) type = promoted(other);
  }
  // Numbers with a point are always computed as long doubles, which C allows.
  working = type;
  if (is_real(type)) working = LDOUBLE;
  a = convert(a, working);
  b = convert(b, working);
  if (nodes[a + OP] == NUM && nodes[b + OP] == NUM) {
    x = nodes[a + VALUE];
    y = nodes[b + VALUE];
    if ((op == SHL || op == SHR) && (y < 0 || y >= 8 * types[type + Y_SIZE]))
      fatal("shift by a wrong number of bits");
    if (is_comparison(op)) return number(compute(op, type, x, y), INT);
    // the program will do the few divisions that are different for the compiler
    if (op != DIV && op != MOD || y > 0 && (x >= 0 || !is_unsigned(type)))
      return number(fit(compute(op, type, x, y), type), type);
  }
  if (is_comparison(op)) return new_node(op, INT, a, b);
  return convert(new_node(op, working, a, b), type);
}

long truth(long n) {                   // 1 or 0
  return binary(NE, n, number(0, INT));
}

long comma(long a, long b) {
  a = value(a);
  b = value(b);
  return new_node(COMMA, nodes[b + TYPE], a, b);
}

// Converts for an assignment, an argument or a result: less is allowed than in a cast.
long assignable(long n, long type) {
  long from;
  n = value(n);
  from = nodes[n + TYPE];
  if (from == type && type != VOID) return n;
  if (is_number(from) && is_number(type)
      || is_kind(type, POINTER) && (is_kind(from, POINTER) || is_null(n)))
    return convert(n, type);
  fatal("wrong types");
  return 0;
}

// The same variable, with its address computed only once, by setup.
long once(long n) {
  long bits = nodes[n + OP] == BITS;
  long variable = n;
  long p;
  long address;
  if (bits) variable = nodes[n + A];
  address = address_of(variable);
  p = local(allocate(8), nodes[address + TYPE]);
  setup = new_node(ASSIGN, nodes[address + TYPE], p, address);
  variable = deref(p);
  if (!bits) return variable;
  p = new_node(BITS, nodes[n + TYPE], variable, nodes[n + B]);
  nodes[p + C] = nodes[n + C];
  return p;
}

long assign(long a, long b) {
  long type = nodes[a + TYPE];
  long all;
  long mask;
  long first;
  if (nodes[a + OP] != DEREF && nodes[a + OP] != BITS
      || !is_scalar(type) && !is_kind(type, STRUCT)) fatal("not a variable");
  size_of(type);
  b = assignable(b, type);
  if (nodes[a + OP] == DEREF) return new_node(ASSIGN, type, a, b);
  // a bit-field: all = b << B & mask | all & ~mask, with b first: it may change other bits
  a = once(a);
  first = setup;
  all = nodes[a + A];
  mask = shift_right(-1, 64 - nodes[a + C]) << nodes[a + B];
  b = binary(SHL, convert(b, ULONG), number(nodes[a + B], INT));
  b = binary(AND, b, number(mask, ULONG));
  b = binary(OR, b, binary(AND, all, number(-1 ^ mask, ULONG)));
  return comma(comma(first, assign(all, b)), a);
}

// a op= b. With after, the result is the value before the change, as in a++.
long update(long op, long a, long b, long after) {
  long first;
  long old;
  a = once(a);
  first = setup;
  if (!after) return comma(first, assign(a, binary(op, a, b)));
  old = local(allocate(16), nodes[value(a) + TYPE]);
  first = comma(first, assign(old, a));
  return comma(comma(first, assign(a, binary(op, old, b))), old);
}

long choice(long test, long a, long b) {
  long type;
  long other;
  long n;
  test = truth(test);
  a = value(a);
  b = value(b);
  type = nodes[a + TYPE];
  other = nodes[b + TYPE];
  if (is_number(type) && is_number(other)) {
    type = promoted(type);
    if (promoted(other) > type) type = promoted(other);
  } else if (is_kind(type, POINTER) && is_kind(other, POINTER)) {
    // a null pointer takes the type of the other side, else void * wins
    if (is_null(a) && types[type + Y_OF] == VOID) type = other;
    else if (types[other + Y_OF] == VOID && !is_null(b)) type = other;
  } else if (is_kind(other, POINTER) && is_null(a)) type = other;
  else if (type == VOID || other == VOID) type = VOID;
  else if (type != other && !(is_kind(type, POINTER) && is_null(b))) fatal("wrong types");
  a = convert(a, type);
  b = convert(b, type);
  if (nodes[test + OP] == NUM) {
    if (nodes[test + VALUE]) return a;
    return b;
  }
  n = new_node(CHOICE, type, test, a);
  nodes[n + C] = b;
  return n;
}

long find_member(long type, long name) {         // sets member_offset
  long s = types[type + Y_LIST];
  long found;
  while (s) {
    if (symbols[s + S_NAME] == name) {
      member_offset = symbols[s + S_VALUE];
      return s;
    }
    if (symbols[s + S_NAME] == 0 && is_kind(symbols[s + S_TYPE], STRUCT)) {
      found = find_member(symbols[s + S_TYPE], name);
      if (found) {
        member_offset = member_offset + symbols[s + S_VALUE];
        return found;
      }
    }
    s = symbols[s + S_NEXT];
  }
  return 0;
}

long member(long n, long name) {
  long type = nodes[n + TYPE];
  long s;
  long p;
  if (!is_kind(type, STRUCT)) fatal("this is not a struct");
  s = find_member(type, name);
  if (s == 0) fatal_name("unknown member", name);
  type = symbols[s + S_TYPE];
  p = convert(address_of(n), pointer_to(type));
  n = deref(add_bytes(p, number(member_offset, LONG)));
  if (symbols[s + S_WIDTH] == 0) return n;
  n = new_node(BITS, type, n, symbols[s + S_SHIFT]);
  nodes[n + C] = symbols[s + S_WIDTH];
  return n;
}

// ---- Code of expressions ----

void generate(long n);

void load(long type) {                 // rax or st0 = the variable at rax
  long size = types[type + Y_SIZE];
  if (type == LDOUBLE) code(2, 0x28DB);                    // fld tbyte [rax]
  else if (size == 8) code(3, 0x008B48);                   // mov rax, [rax]
  else if (type == INT) code(3, 0x006348);                 // movsxd rax, dword [rax]
  else if (size == 4) code(2, 0x008B);                     // mov eax, [rax]
  else if (type == SHORT) code(4, 0x00BF0F48);             // movsx rax, word [rax]
  else if (type == USHORT) code(3, 0x00B70F);              // movzx eax, word [rax]
  else if (type == CHAR) code(4, 0x00BE0F48);              // movsx rax, byte [rax]
  else code(3, 0x00B60F);                                  // movzx eax, byte [rax]
}

void load_number(long reg, long n) {   // 0 for rax, 1 for rcx
  code(2, 0xB848 + 256 * reg);                             // mov r64, n
  code(8, n);
}

void store(long type) {                // the variable at rcx = rax, st0 or the struct at rax
  long size = types[type + Y_SIZE];
  if (type == LDOUBLE) {
    code(2, 0x39DB);                                       // fstp tbyte [rcx]
    code(2, 0x29DB);                                       // fld tbyte [rcx]
  } else if (is_kind(type, STRUCT)) {
    code(3, 0xC68948);                                     // mov rsi, rax
    code(3, 0xCF8948);                                     // mov rdi, rcx
    code(3, 0xC88948);                                     // mov rax, rcx
    load_number(1, size);
    code(2, 0xA4F3);                                       // rep movsb
  } else if (size == 8) code(3, 0x018948);                 // mov [rcx], rax
  else if (size == 4) code(2, 0x0189);                     // mov [rcx], eax
  else if (size == 2) code(3, 0x018966);                   // mov [rcx], ax
  else code(2, 0x0188);                                    // mov [rcx], al
}

void extend(long type) {               // rax, from the low bits of a computation
  if (type == INT) code(3, 0xC06348);            // movsxd rax, eax
  if (type == UINT || type == FLOAT) code(2, 0xC089);      // mov eax, eax
  if (type == SHORT) code(4, 0xC0BF0F48);        // movsx rax, ax
  if (type == USHORT) code(3, 0xC0B70F);         // movzx eax, ax
  if (type == CHAR) code(4, 0xC0BE0F48);         // movsx rax, al
  if (type == UCHAR) code(3, 0xC0B60F);          // movzx eax, al
}

void push_value(long type) {
  if (type == LDOUBLE) {
    code(4, 0x10EC8348);                         // sub rsp, 16
    code(3, 0x243CDB);                           // fstp tbyte [rsp]
  } else code(1, 0x50);                          // push rax
}

void to_long_double(long from) {       // st0 = the number in rax
  if (from == LDOUBLE) return;
  code(1, 0x50);                                 // push rax
  if (from == FLOAT) code(3, 0x2404D9);          // fld dword [rsp]
  else if (from == DOUBLE) code(3, 0x2404DD);    // fld qword [rsp]
  else code(3, 0x242CDF);                        // fild qword [rsp]
  if (from == ULONG) {                 // read as a negative number: add 2^64
    code(3, 0xC08548);                           // test rax, rax
    code(2, 0x0A79);                             // jns, after the fadd
    code(7, 0x5F8000002404C7);                   // mov dword [rsp], 2^64 as a float
    code(3, 0x2404D8);                           // fadd dword [rsp]
  }
  code(1, 0x58);                                 // pop rax
}

void from_long_double(long to) {       // rax = the number in st0
  if (to == LDOUBLE) return;
  if (is_real(to)) {
    code(1, 0x50);                               // push rax
    if (to == FLOAT) code(3, 0x241CD9);          // fstp dword [rsp]
    else code(3, 0x241CDD);                      // fstp qword [rsp]
  } else {                             // from 2^63, subtract 2^64: the bits are the same
    code(5, 0x5F00000068);                       // push 2^63 as a float
    code(3, 0x2404D9);                           // fld dword [rsp]
    code(2, 0xE9DF);                             // fucomip st0, st1
    code(2, 0x0677);                             // ja, after both fsub
    code(3, 0x2424D8);                           // fsub dword [rsp]
    code(3, 0x2424D8);                           // fsub dword [rsp]
    code(3, 0x240CDD);                           // fisttp qword [rsp]
  }
  code(1, 0x58);                                 // pop rax
  extend(to);
}

void convert_code(long from, long to) {
  if (to == VOID) {
    if (from == LDOUBLE) code(2, 0xD8DD);        // fstp st0
  } else if (is_real(from) || is_real(to)) {
    to_long_double(from);
    from_long_double(to);
  } else extend(to);
}

// rax = 1 if left op right, or 0. They are in place as for operate().
void compare(long op, long type) {
  long test;                           // the low bits of the setcc codes
  if (type == LDOUBLE) {
    if (op == LT || op == LE) {        // with a NaN, only the tests of > and >= fail
      code(2, 0xC9D9);                           // fxch
      op = op + GT - LT;
    }
    code(2, 0xE9DF);                             // fucomip st0, st1
    code(2, 0xD8DD);                             // fstp st0
    if (op == EQ || op == NE) {
      code(3, 0xC19B0F);                         // setnp cl
      code(3, 0xC0940F);                         // sete al
      code(2, 0xC820);                           // and al, cl
      code(2, 0x013C);                           // cmp al, 1
    }
  } else code(3, 0xC83948);                      // cmp rax, rcx
  test = 4;
  if (op == NE) test = 5;
  if (op == LT) test = 12;
  if (op == GE) test = 13;
  if (op == LE) test = 14;
  if (op == GT) test = 15;
  if (is_unsigned(type) || type == LDOUBLE) {
    if (op == LT) test = 2;
    if (op == GE) test = 3;
    if (op == LE) test = 6;
    if (op == GT) test = 7;
  }
  code(3, 0xC0900F + 256 * test);                // set.. al
  code(3, 0xC0B60F);                             // movzx eax, al
}

// rax = rax op rcx, or for long doubles st0 = st0 op st1.
void operate(long op, long type) {
  if (type == LDOUBLE) {
    if (op == ADD) code(2, 0xC1DE);              // faddp
    if (op == SUB) code(2, 0xE1DE);              // fsubrp
    if (op == MUL) code(2, 0xC9DE);              // fmulp
    if (op == DIV) code(2, 0xF1DE);              // fdivrp
    return;
  }
  if (op == ADD) code(3, 0xC80148);              // add rax, rcx
  if (op == SUB) code(3, 0xC82948);              // sub rax, rcx
  if (op == MUL) code(4, 0xC1AF0F48);            // imul rax, rcx
  if (op == AND) code(3, 0xC82148);              // and rax, rcx
  if (op == OR) code(3, 0xC80948);               // or rax, rcx
  if (op == XOR) code(3, 0xC83148);              // xor rax, rcx
  if (op == SHL) code(3, 0xE0D348);              // shl rax, cl
  if (op == SHR) {
    if (is_unsigned(type)) code(3, 0xE8D348);    // shr rax, cl
    else code(3, 0xF8D348);                      // sar rax, cl
  }
  if (op == DIV || op == MOD) {
    if (is_unsigned(type)) {
      code(2, 0xD231);                           // xor edx, edx
      code(3, 0xF1F748);                         // div rcx
    } else {
      code(2, 0x9948);                           // cqo
      code(3, 0xF9F748);                         // idiv rcx
    }
    if (op == MOD) code(3, 0xD08948);            // mov rax, rdx
  }
  extend(type);
}

void operands(long a, long b) {        // left in rax or st0, right in rcx or st1
  long type = nodes[a + TYPE];
  generate(a);
  push_value(type);
  generate(b);
  code(3, 0xC18948);                             // mov rcx, rax
  if (type == LDOUBLE) {
    code(3, 0x242CDB);                           // fld tbyte [rsp]
    code(4, 0x10C48348);                         // add rsp, 16
  } else code(1, 0x58);                          // pop rax
}

long push_arguments(long argument) {   // the last one first; returns their size
  long n;
  long total;
  if (argument == 0) return 0;
  total = push_arguments(nodes[argument + B]);
  n = nodes[argument + A];
  generate(n);
  push_value(nodes[n + TYPE]);
  return total + round_up(types[nodes[n + TYPE] + Y_SIZE], 8);
}

void jump_if_zero(long label) {
  code(3, 0xC08548);                             // test rax, rax
  jump_if_equal(label);
}

void generate(long n) {                // the value of n, as said at the top of this file
  long op = nodes[n + OP];
  long type = nodes[n + TYPE];
  long a = nodes[n + A];
  long b = nodes[n + B];
  long label;
  long end;
  deeper();
  if (op == NUM) load_number(0, nodes[n + VALUE]);
  else if (op == LOCAL) {
    load_number(0, nodes[n + VALUE]);
    code(3, 0xE80148);                           // add rax, rbp
  } else if (op == GLOBAL) {
    load_number(0, 0);
    relocate(CODE, code_end - 8, nodes[n + TARGET], nodes[n + VALUE]);
  } else if (op == DEREF) {
    generate(a);
    if (is_scalar(type)) load(type);
  } else if (op == CONVERT) {
    generate(a);
    convert_code(nodes[a + TYPE], type);
  } else if (is_comparison(op)) {
    operands(a, b);
    compare(op, nodes[a + TYPE]);
  } else if (op >= ADD && op <= SHR) {
    operands(a, b);
    operate(op, type);
  } else if (op == CHOICE) {
    label = new_label();
    end = new_label();
    generate(a);
    jump_if_zero(label);
    generate(b);
    jump(end);
    place(label);
    generate(nodes[n + C]);
    place(end);
  } else if (op == COMMA) {
    generate(a);
    convert_code(nodes[a + TYPE], VOID);
    generate(b);
  } else if (op == ASSIGN) {
    operands(b, address_of(a));
    store(type);
  } else if (op == CALL) {
    end = push_arguments(b);
    generate(a);
    code(2, 0xD0FF);                             // call rax
    code(3, 0xC48148);                           // add rsp, size of the arguments
    code(4, end);
  }
  depth = depth - 1;
}

void generate_statement(long n) {      // when nobody uses the value
  n = value(n);
  generate(n);
  convert_code(nodes[n + TYPE], VOID);
}

// ---- Reading expressions ----

long expression();
long assignment();
long unary();
long type_name();

long is_type() {                       // 1 if the current word starts a type
  long s;
  if (tok >= TYPEDEF && tok <= K_ENUM) return 1;
  if (tok != NAME) return 0;
  s = names[tok_name + N_SYMBOL];
  return s && symbols[s + S_KIND] == S_TYPEDEF;
}

long global(long l, long type) {       // the variable or function of this link
  long n = new_node(GLOBAL, pointer_to(type), 0, 0);
  nodes[n + TARGET] = l;
  return deref(n);
}

long string_node() {                   // puts the content of string in the program
  long l = new_link(0);
  long i = 0;
  long at = new_data(string_length + 1, 1);
  while (i < string_length) {
    data_bytes[at + i] = string[i];
    i = i + 1;
  }
  define_link(l, DATA, at);
  return global(l, array_of(CHAR, string_length + 1));
}

long read_name() {
  long name = tok_name;
  if (tok != NAME) unexpected();
  next();
  return name;
}

long primary() {
  long n;
  long s;
  long kind;
  if (tok == NUMBER) {
    n = read_number(tok_name);
    next();
    return n;
  }
  if (tok == CHARACTER) {
    n = read_character(tok_name);
    next();
    return n;
  }
  if (tok == STRING) {
    read_strings();
    return string_node();
  }
  if (tok != NAME) unexpected();
  s = names[tok_name + N_SYMBOL];
  if (s == 0) fatal_name("unknown name", tok_name);
  kind = symbols[s + S_KIND];
  if (kind == S_TYPEDEF) unexpected();
  next();
  if (kind == S_CONSTANT) return number(symbols[s + S_VALUE], INT);
  if (kind == S_GLOBAL) return global(symbols[s + S_VALUE], symbols[s + S_TYPE]);
  n = local(symbols[s + S_VALUE], symbols[s + S_TYPE]);
  if (kind == S_VARYING) return deref(n);
  return n;
}

long call(long function) {
  long type;
  long p;
  long n;
  long first = 0;
  long last = 0;
  function = value(function);
  type = nodes[function + TYPE];
  if (is_kind(type, POINTER)) type = types[type + Y_OF];
  if (!is_kind(type, FUNCTION)) fatal("this is not a function");
  p = types[type + Y_LIST];
  next();
  while (tok != ')') {
    n = assignment();
    if (p) {
      n = assignable(n, symbols[p + S_TYPE]);
      p = symbols[p + S_NEXT];
    } else {
      if (types[type + Y_VARIADIC] == 0) fatal("too many arguments");
      n = value(n);
      if (nodes[n + TYPE] == FLOAT) n = convert(n, DOUBLE);
      n = convert(n, promoted(nodes[n + TYPE]));
      if (is_kind(nodes[n + TYPE], STRUCT)) fatal("a struct as an argument is not supported");
      if (!is_scalar(nodes[n + TYPE])) fatal("wrong types");
    }
    n = new_node(ARGUMENT, 0, n, 0);
    if (last) nodes[last + B] = n;
    else first = n;
    last = n;
    if (tok != ')') {
      expect(',');
      if (tok == ')') unexpected();
    }
  }
  if (p) fatal("too few arguments");
  next();
  type = types[type + Y_OF];
  if (is_kind(type, STRUCT)) fatal("a struct as a result is not supported");
  return new_node(CALL, type, function, first);
}

long postfix(long n) {
  long other;
  while (1) {
    if (tok == '[') {
      next();
      other = expression();
      expect(']');
      n = deref(binary(ADD, n, other));
    } else if (tok == '(') n = call(n);
    else if (tok == '.') {
      next();
      n = member(n, tok_name);
      read_name();
    } else if (tok == ARROW) {
      next();
      n = member(deref(value(n)), tok_name);
      read_name();
    } else if (tok == INCREMENT) {
      next();
      n = update(ADD, n, number(1, INT), 1);
    } else if (tok == DECREMENT) {
      next();
      n = update(SUB, n, number(1, INT), 1);
    } else return n;
  }
}

long size_expression() {               // after sizeof
  long n;
  long type;
  next();
  if (tok == '(') {
    next();
    if (is_type()) {
      type = type_name();
      expect(')');
      return number(size_of(type), ULONG);
    }
    n = expression();
    expect(')');
    n = postfix(n);
  } else n = unary();
  if (nodes[n + OP] == BITS) fatal("a bit-field has no size");
  return number(size_of(nodes[n + TYPE]), ULONG);
}

long cast(long n, long type) {         // the result is not a variable any more
  n = convert(n, type);
  if (nodes[n + OP] == DEREF) return new_node(CONVERT, type, n, 0);
  return n;
}

long unary() {
  long op = tok;
  long type;
  long n;
  deeper();
  if (op == '(') {
    next();
    if (is_type()) {
      type = type_name();
      expect(')');
      n = cast(value(unary()), type);
    } else {
      n = expression();
      expect(')');
      n = postfix(n);
    }
  } else if (op == SIZEOF) n = size_expression();
  else if (op == '-' || op == '~' || op == '!' || op == '*' || op == '&'
           || op == INCREMENT || op == DECREMENT) {
    next();
    n = unary();
    if (op == '-') n = binary(MUL, n, number(-1, INT));    // 0 - n would not give -0.0
    else if (op == '~') n = binary(XOR, n, number(-1, INT));
    else if (op == '!') n = binary(EQ, n, number(0, INT));
    else if (op == '*') n = deref(value(n));
    else if (op == '&') n = address_of(n);
    else if (op == INCREMENT) n = update(ADD, n, number(1, INT), 0);
    else n = update(SUB, n, number(1, INT), 0);
  } else n = postfix(primary());
  depth = depth - 1;
  return n;
}

long precedence(long t) {              // 0 if this is not a binary operator
  if (t == OR_OR) return 1;
  if (t == AND_AND) return 2;
  if (t == '|') return 3;
  if (t == '^') return 4;
  if (t == '&') return 5;
  if (t == IS_EQUAL || t == IS_DIFFERENT) return 6;
  if (t == '<' || t == '>' || t == AT_MOST || t == AT_LEAST) return 7;
  if (t == SHIFT_LEFT || t == SHIFT_RIGHT) return 8;
  if (t == '+' || t == '-') return 9;
  if (t == '*' || t == '/' || t == '%') return 10;
  return 0;
}

long operation(long t) {
  if (t == '|') return OR;
  if (t == '^') return XOR;
  if (t == '&') return AND;
  if (t == IS_EQUAL) return EQ;
  if (t == IS_DIFFERENT) return NE;
  if (t == '<') return LT;
  if (t == '>') return GT;
  if (t == AT_MOST) return LE;
  if (t == AT_LEAST) return GE;
  if (t == SHIFT_LEFT) return SHL;
  if (t == SHIFT_RIGHT) return SHR;
  if (t == '+') return ADD;
  if (t == '-') return SUB;
  if (t == '*') return MUL;
  if (t == '/') return DIV;
  return MOD;
}

long binary_expression(long lowest) {  // operators of at least this precedence
  long n = unary();
  long other;
  long op = tok;
  long p = precedence(tok);
  while (p && p >= lowest) {
    next();
    other = binary_expression(p + 1);
    if (op == OR_OR) n = choice(n, number(1, INT), truth(other));
    else if (op == AND_AND) n = choice(n, truth(other), number(0, INT));
    else n = binary(operation(op), n, other);
    op = tok;
    p = precedence(tok);
  }
  return n;
}

long conditional() {
  long n = binary_expression(1);
  long a;
  long b;
  if (tok != '?') return n;
  deeper();
  next();
  a = expression();
  expect(':');
  b = conditional();
  depth = depth - 1;
  return choice(n, a, b);
}

long assignment() {
  long n = conditional();
  long op = 0;
  if (tok == '=') {
    next();
    return assign(n, assignment());
  }
  if (precedence(tok - 256 * '=')) op = tok - 256 * '=';
  if (tok == SHIFT_LEFT + 65536 * '=') op = SHIFT_LEFT;
  if (tok == SHIFT_RIGHT + 65536 * '=') op = SHIFT_RIGHT;
  if (op == 0) return n;
  next();
  return update(operation(op), n, assignment(), 0);
}

long expression() {
  long n = assignment();
  while (tok == ',') {
    next();
    n = comma(n, assignment());
  }
  return n;
}

long constant() {                      // a constant integer
  long n = value(conditional());
  if (nodes[n + OP] != NUM || !is_integer(nodes[n + TYPE])) fatal("constant expected");
  return nodes[n + VALUE];
}

// ---- Symbols ----

long new_symbol(long name, long kind, long type, long n) {
  long s = symbols_end;
  if (s + S_FIELDS > SYMBOLS_MAX) fatal("too many names");
  symbols_end = s + S_FIELDS;
  symbols[s + S_NAME] = name;
  symbols[s + S_KIND] = kind;
  symbols[s + S_TYPE] = type;
  symbols[s + S_VALUE] = n;
  symbols[s + S_NEXT] = 0;
  symbols[s + S_OLD] = 0;
  symbols[s + S_LEVEL] = level;
  symbols[s + S_SHIFT] = 0;
  symbols[s + S_WIDTH] = 0;
  return s;
}

long declare(long name, long kind, long type, long n) {    // visible in this block
  long s = new_symbol(name, kind, type, n);
  long place = name + N_SYMBOL;
  if (kind == S_TAG) place = name + N_TAG;
  symbols[s + S_OLD] = names[place];
  if (names[place] && symbols[names[place] + S_LEVEL] == level)
    fatal_name("already defined:", name);
  names[place] = s;
  if (visible_end >= TYPES_MAX) fatal("too many names");
  visible[visible_end] = s;
  visible_end = visible_end + 1;
  return s;
}

void leave(long mark) {                // the symbols declared since then disappear
  long s;
  long place;
  while (visible_end > mark) {
    visible_end = visible_end - 1;
    s = visible[visible_end];
    place = symbols[s + S_NAME] + N_SYMBOL;
    if (symbols[s + S_KIND] == S_TAG) place = symbols[s + S_NAME] + N_TAG;
    names[place] = symbols[s + S_OLD];
  }
}

// ---- Reading types ----

long specifiers();
long declarator(long type);

// A bit-field of type T never crosses a multiple of the size of T.
void read_member(long owner, long type) {
  long width = 0;
  long room = 8 * types[type + Y_ALIGN];         // the same as its size, for an integer
  long size = 0;
  long last = types[owner + Y_LIST];
  long s;
  if (declared && find_member(owner, declared)) fatal_name("already defined:", declared);
  if (!is_kind(type, ARRAY) || types[type + Y_COUNT] >= 0) size = 8 * size_of(type);
  if (types[owner + Y_COUNT]) bits_used = 0;     // a union
  if (tok == ':') {
    next();
    width = constant();
    if (!is_integer(type) || width <= 0 || width > size) fatal("bad bit-field");
    size = width;
  }
  if (width == 0 || bits_used / room != (bits_used + width - 1) / room)
    bits_used = round_up(bits_used, room);
  s = new_symbol(declared, S_MEMBER, type, bits_used / room * (room / 8));
  symbols[s + S_SHIFT] = bits_used % room;
  symbols[s + S_WIDTH] = width;
  bits_used = bits_used + size;
  if (types[type + Y_ALIGN] > types[owner + Y_ALIGN])
    types[owner + Y_ALIGN] = types[type + Y_ALIGN];
  if (last == 0) types[owner + Y_LIST] = s;
  else {
    while (symbols[last + S_NEXT]) last = symbols[last + S_NEXT];
    symbols[last + S_NEXT] = s;
  }
}

void read_members(long owner) {
  long base;
  long type;
  long largest = 0;
  long old_bits = bits_used;
  long going;
  deeper();
  bits_used = 0;
  while (tok != '}') {
    base = specifiers();
    if (storage) fatal("unexpected storage class");
    going = 1;
    while (going) {
      declared = 0;
      type = base;
      if (tok != ';' || !is_kind(base, STRUCT) || !unnamed) {
        type = declarator(base);
        if (declared == 0) unexpected();
        if (varying) fatal("constant expected");
      }
      read_member(owner, type);
      if (bits_used > largest) largest = bits_used;
      going = tok == ',';
      if (going) next();
    }
    expect(';');
  }
  next();
  types[owner + Y_SIZE] = round_up(round_up(largest, 8) / 8, types[owner + Y_ALIGN]);
  bits_used = old_bits;
  depth = depth - 1;
}

long struct_type() {
  long is_union = tok == K_UNION;
  long tag = 0;
  long type = 0;
  next();
  if (tok == NAME) {
    tag = tok_name;
    if (names[tag + N_TAG]) type = symbols[names[tag + N_TAG] + S_TYPE];
    next();
  } else if (tok != '{') unexpected();
  if (type == 0) {
    type = new_type(STRUCT, -1, 1, 0);
    types[type + Y_COUNT] = is_union;
    if (tag) declare(tag, S_TAG, type, 0);
  }
  if (types[type + Y_COUNT] != is_union) fatal_name("already defined differently:", tag);
  if (tok == '{') {
    if (types[type + Y_SIZE] >= 0 || types[type + Y_LIST])
      fatal_name("already defined:", tag);
    next();
    read_members(type);
  }
  unnamed = tag == 0;
  return type;
}

long enum_type() {                     // its name cannot be used after
  long type = UINT;
  long n = 0;
  long name;
  next();
  if (tok == NAME) next();
  expect('{');
  while (tok != '}') {
    name = read_name();
    if (tok == '=') {
      next();
      n = constant();
    }
    if (n != fit(n, INT)) fatal("too big for an enum");
    if (n < 0) type = INT;
    declare(name, S_CONSTANT, INT, n);
    n = n + 1;
    if (tok != '}') expect(',');
  }
  next();
  return type;
}

long specifiers() {                    // the start of a declaration; also sets storage
  long type = 0;
  long base = 0;
  long class = 0;
  long sign = 0;
  long shorts = 0;
  long longs = 0;
  long going = 1;
  while (going) {
    if (tok == TYPEDEF || tok == EXTERN || tok == STATIC) {
      if (class) unexpected();
      class = tok;
      next();
    } else if (tok >= AUTO && tok <= RESTRICT) next();
    else if (tok == K_SIGNED || tok == K_UNSIGNED) {
      if (sign || type) unexpected();
      sign = tok;
      next();
    } else if (tok == K_SHORT) {
      if (shorts || longs || type) unexpected();
      shorts = 1;
      next();
    } else if (tok == K_LONG) {
      if (shorts || longs == 2 || type) unexpected();
      longs = longs + 1;
      next();
    } else if (tok == K_STRUCT || tok == K_UNION || tok == K_ENUM) {
      if (type || base || sign || shorts || longs) unexpected();
      if (tok == K_ENUM) type = enum_type();
      else type = struct_type();
    } else if (tok >= K_VOID && tok <= K_DOUBLE) {
      if (base || type) unexpected();
      base = tok;
      next();
    } else if (tok == NAME && is_type() && !(type || base || sign || shorts || longs)) {
      type = symbols[names[tok_name + N_SYMBOL] + S_TYPE];
      unnamed = 0;                     // "T;" in a struct is refused
      next();
    } else going = 0;
  }
  storage = class;
  if (type) return type;
  if (base == 0 && (sign || shorts || longs)) base = K_INT;
  if (base == 0) fatal("type expected");
  if ((sign || shorts || longs) && base != K_INT
      && !(base == K_CHAR && !shorts && !longs)
      && !(base == K_DOUBLE && !sign && !shorts && longs == 1))
    fatal("wrong types");
  if (base == K_VOID) return VOID;
  if (base == K_FLOAT) return FLOAT;
  if (base == K_DOUBLE) {
    if (longs) return LDOUBLE;
    return DOUBLE;
  }
  type = INT;
  if (base == K_CHAR) type = CHAR;
  if (shorts) type = SHORT;
  if (longs) type = LONG;
  if (sign == K_UNSIGNED) type = type + UINT - INT;
  return type;
}

// A declarator, such as *(*f[3])(int), is first read as a list of shapes, the closest
// to the name first: array of 3, pointer, function, pointer. The type is then built
// from the last one. For a function, the shape already has a type, with its parameters.

void add_shape(long kind, long n) {
  if (shapes_end + 2 > SMALL_MAX) fatal("too many levels");
  shapes[shapes_end] = kind;
  shapes[shapes_end + 1] = n;
  shapes_end = shapes_end + 2;
}

void read_parameter_types() {          // after the parenthesis
  long function = new_type(FUNCTION, -1, 1, 0);
  long last = 0;
  long going = 1;
  long old_declared = declared;
  long type;
  long s;
  if (tok == K_VOID && followed_by(')')) {
    next();
    going = 0;
  }
  while (going) {
    if (tok == DOTS && last) {
      types[function + Y_VARIADIC] = 1;
      next();
      going = 0;
    } else {
      if (tok == NAME && !is_type()) fatal_name("this is not a type:", tok_name);
      type = specifiers();
      if (storage) fatal("unexpected storage class");
      type = declarator(type);
      if (is_kind(type, ARRAY)) type = pointer_to(types[type + Y_OF]);
      if (is_kind(type, FUNCTION)) type = pointer_to(type);
      if (is_kind(type, STRUCT)) fatal("a struct as an argument is not supported");
      if (!is_scalar(type)) fatal("wrong types");
      s = new_symbol(declared, S_LOCAL, type, 0);
      if (last) symbols[last + S_NEXT] = s;
      else types[function + Y_LIST] = s;
      last = s;
      going = tok == ',';
      if (going) next();
    }
  }
  expect(')');
  declared = old_declared;
  add_shape(FUNCTION, function);
}

void read_declarator() {
  long stars = 0;
  long count;
  long n;
  deeper();
  while (tok == '*' || tok >= CONST && tok <= RESTRICT) {
    if (tok == '*') stars = stars + 1;
    next();
  }
  if (tok == '(') {
    next();
    read_declarator();
    expect(')');
  } else if (tok == NAME) {
    if (declared) unexpected();
    declared = tok_name;
    next();
  }
  while (tok == '(' || tok == '[') {
    if (tok == '(') {
      next();
      read_parameter_types();
    } else {
      next();
      count = -1;
      if (tok != ']') {
        n = value(conditional());
        if (!is_integer(nodes[n + TYPE])) fatal("wrong types");
        if (nodes[n + OP] == NUM) {
          count = nodes[n + VALUE];
          if (count < 0) fatal("wrong size");
        } else count = -1 - n;
      }
      expect(']');
      add_shape(ARRAY, count);
    }
  }
  while (stars) {
    add_shape(POINTER, 0);
    stars = stars - 1;
  }
  depth = depth - 1;
}

long declarator(long type) {           // returns the type; its name goes to declared
  long start = shapes_end;
  long kind;
  long n;
  declared = 0;
  read_declarator();
  varying = 0;
  while (shapes_end > start) {
    shapes_end = shapes_end - 2;
    kind = shapes[shapes_end];
    n = shapes[shapes_end + 1];
    if (kind == POINTER) type = pointer_to(type);
    else if (kind == ARRAY) {
      if (n < -1) {                    // only for the variable itself
        if (shapes_end > start) fatal("constant expected");
        varying = -1 - n;
        n = -1;
      }
      type = array_of(type, n);
    } else {
      if (is_kind(type, ARRAY) || is_kind(type, FUNCTION)) fatal("wrong types");
      types[n + Y_OF] = type;
      type = n;
    }
  }
  return type;
}

long type_name() {
  long old_declared = declared;
  long type = specifiers();
  if (storage) fatal("unexpected storage class");
  type = declarator(type);
  if (declared) fatal_name("unexpected word", declared);
  declared = old_declared;
  return type;
}

// ---- Initial values ----
// They are read as a list of values, each with its place in the variable.

void add_initial(long type, long offset, long value) {
  long n = new_node(INITIAL, type, value, 0);
  nodes[n + VALUE] = offset;
  if (last_initial) nodes[last_initial + TARGET] = n;
  else first_initial = n;
  last_initial = n;
}

void initial_string(long type, long offset) {    // one value for each character
  long count = types[type + Y_COUNT];
  long i = 0;
  if (types[type + Y_OF] != CHAR && types[type + Y_OF] != UCHAR) fatal("wrong types");
  read_strings();
  if (count < 0) {
    count = string_length + 1;
    initial_count = count;
  }
  if (string_length > count) fatal("string too long");
  while (i <= string_length && i < count) {
    add_initial(CHAR, offset + i, number(string[i], CHAR));
    i = i + 1;
  }
}

void initial(long type, long offset) { // one value, or several between braces
  long count = types[type + Y_COUNT];
  long of = types[type + Y_OF];
  long i = 0;                          // the next element, for an array
  long s = types[type + Y_LIST];       // the next member, for a struct
  deeper();
  if (is_kind(type, ARRAY) && tok == STRING) initial_string(type, offset);
  else if (is_kind(type, ARRAY)) {
    expect('{');
    while (tok != '}') {
      if (i == count) fatal("too many initial values");
      initial(of, offset + i * types[of + Y_SIZE]);
      i = i + 1;
      if (tok != '}') expect(',');
    }
    next();
    if (count < 0) initial_count = i;
  } else if (tok == '{') {
    next();
    while (tok != '}') {
      if (s == 0) fatal("too many initial values");
      if (symbols[s + S_WIDTH] || types[symbols[s + S_TYPE] + Y_SIZE] < 0)
        fatal("no initial value is supported for this member");
      initial(symbols[s + S_TYPE], offset + symbols[s + S_VALUE]);
      s = symbols[s + S_NEXT];
      if (count) s = 0;                // a union
      if (tok != '}') expect(',');
    }
    next();
  } else add_initial(type, offset, assignable(assignment(), type));
  depth = depth - 1;
}

long read_initial(long type) {         // returns the type, with its size now known
  first_initial = 0;
  last_initial = 0;
  initial(type, 0);
  if (is_kind(type, ARRAY) && types[type + Y_COUNT] < 0)
    return array_of(types[type + Y_OF], initial_count);
  return type;
}

void initialize_static(long l, long type) {      // the values were read
  long at = new_data(size_of(type), types[type + Y_ALIGN]);
  long n = first_initial;
  long from;
  long place;
  define_link(l, DATA, at);
  while (n) {
    from = nodes[n + A];
    place = at + nodes[n + VALUE];
    if (nodes[from + OP] == NUM)
      put(data_bytes + place, types[nodes[n + TYPE] + Y_SIZE], nodes[from + VALUE]);
    else if (nodes[from + OP] == GLOBAL)
      relocate(DATA, place, nodes[from + TARGET], nodes[from + VALUE]);
    else fatal("constant expected");
    n = nodes[n + TARGET];
  }
}

void initialize_local(long offset, long type) {  // the same
  long n = first_initial;
  long part;
  if (n == 0 || nodes[n + TYPE] != type) {       // first, all zero
    code(3, 0xBD8D48);                           // lea rdi, [rbp + offset]
    code(4, offset);
    code(2, 0xC031);                             // xor eax, eax
    load_number(1, size_of(type));
    code(2, 0xAAF3);                             // rep stosb
  }
  while (n) {
    part = local(offset + nodes[n + VALUE], nodes[n + TYPE]);
    generate_statement(new_node(ASSIGN, nodes[n + TYPE], part, nodes[n + A]));
    n = nodes[n + TARGET];
  }
}

// ---- Declarations ----

void block();

// A function, or a variable with a place in the program. Returns its symbol.
long declare_global(long name, long type, long class) {
  long s = names[name + N_SYMBOL];
  long l;
  if (s) {
    if (symbols[s + S_KIND] != S_GLOBAL || !same_type(symbols[s + S_TYPE], type))
      fatal_name("already defined differently:", name);
    return s;
  }
  if (class == STATIC) l = new_link(name);
  else {
    l = names[name + N_LINK];
    if (l == 0) {
      l = new_link(name);
      names[name + N_LINK] = l;
    }
  }
  return declare(name, S_GLOBAL, type, l);
}

void static_variable(long s) {         // gives it its place
  long l = symbols[s + S_VALUE];
  long type = symbols[s + S_TYPE];
  if (tok == '=') {
    next();
    type = read_initial(type);
    symbols[s + S_TYPE] = type;
    initialize_static(l, type);
  } else if (links[l + L_SECTION] == UNDEFINED) {
    zero_end = round_up(zero_end, types[type + Y_ALIGN]);
    define_link(l, ZERO, zero_end);
    zero_end = zero_end + size_of(type);
    if (zero_end > 0x60000000) fatal("the program is too big");
  } else if (links[l + L_UNIT] != unit) fatal_name("already defined:", links[l + L_NAME]);
}

void local_variable(long name, long type) {
  long known = types[type + Y_SIZE] >= 0;
  long s = declare(name, S_LOCAL, type, 0);
  if (known) symbols[s + S_VALUE] = allocate(types[type + Y_SIZE]);
  else symbols[s + S_KIND] = S_TYPEDEF;          // refused in its own initial value
  if (tok == '=') {
    next();
    type = read_initial(type);
    if (!known) {
      symbols[s + S_KIND] = S_LOCAL;
      symbols[s + S_TYPE] = type;
      symbols[s + S_VALUE] = allocate(size_of(type));
    }
    initialize_local(symbols[s + S_VALUE], type);
  } else size_of(type);
}

// An array whose size is computed now, known by a pointer. It is on the stack, until the
// end of the function: a loop that comes here again would need more and more room.
void varying_array(long name, long type) {
  long at = allocate(8);
  if (level != 2 || user_labels_end)
    fatal("this array must be in the first block of the function, before any label");
  generate(scaled(varying, pointer_to(types[type + Y_OF])));
  code(4, 0x0FC08348);                           // add rax, 15
  code(4, 0xF0E08348);                           // and rax, -16
  code(3, 0xC42948);                             // sub rsp, rax
  code(3, 0xA58948);                             // mov [rbp + at], rsp
  code(4, at);
  declare(name, S_VARYING, pointer_to(type), at);
}

void function_body(long type, long l) {
  long mark = visible_end;
  long p = types[type + Y_LIST];
  long offset = 16;
  long at;
  define_link(l, CODE, code_end);
  return_type = types[type + Y_OF];
  if (return_type != VOID && !is_scalar(return_type))
    fatal("a struct as a result is not supported");
  return_label = new_label();
  frame = 0;
  frame_max = 0;
  level = 1;
  while (p) {
    if (symbols[p + S_NAME] == 0) fatal("parameter without a name");
    declare(symbols[p + S_NAME], S_LOCAL, symbols[p + S_TYPE], offset);
    offset = offset + round_up(size_of(symbols[p + S_TYPE]), 8);
    p = symbols[p + S_NEXT];
  }
  code(4, 0xE5894855);                           // push rbp; mov rbp, rsp
  code(3, 0xEC8148);                             // sub rsp, frame
  at = code_end;
  code(4, 0);
  block();
  code(2, 0xC031);                               // xor eax, eax
  place(return_label);
  code(2, 0xC3C9);                               // leave; ret
  p = 0;
  while (p < user_labels_end) {
    if (labels[user_labels[p + 1]] < 0) fatal_name("missing label:", user_labels[p]);
    p = p + 2;
  }
  user_labels_end = 0;
  patch_jumps();
  put(code_bytes + at, 4, frame_max);
  leave(mark);
  level = 0;
  next();
}

void declaration() {
  long base = specifiers();
  long class = storage;
  long mark = nodes_end;
  long type;
  long name;
  long s;
  if (tok == ';') {
    next();
    return;
  }
  while (1) {
    type = declarator(base);
    name = declared;
    if (name == 0) unexpected();
    if (varying) {
      if (class || level == 0 || !is_kind(type, ARRAY)) fatal("constant expected");
      varying_array(name, type);
    } else if (class == TYPEDEF) declare(name, S_TYPEDEF, type, 0);
    else if (is_kind(type, FUNCTION)) {
      s = declare_global(name, type, class);
      if (tok == '{' && level == 0) {
        function_body(type, symbols[s + S_VALUE]);
        nodes_end = mark;
        return;
      }
    } else if (type == VOID) fatal("wrong types");
    else if (level && class != EXTERN) {
      if (class == STATIC) static_variable(declare(name, S_GLOBAL, type, new_link(name)));
      else local_variable(name, type);
    } else {
      s = declare_global(name, type, class);
      if (class != EXTERN || tok == '=') static_variable(s);
    }
    nodes_end = mark;
    if (tok != ',') {
      expect(';');
      return;
    }
    next();
  }
}

// ---- Statements ----

void statement();

void block() {                         // stops at the last }, for the caller to skip it
  long mark = visible_end;
  long old_frame = frame;
  if (tok != '{') unexpected();
  next();
  level = level + 1;
  while (tok != '}') {
    if (tok == END) unexpected();
    if (is_type()) declaration();
    else statement();
  }
  level = level - 1;
  leave(mark);
  frame = old_frame;
}

void jump_unless(long n, long label) {
  generate(truth(n));
  jump_if_zero(label);
}

void condition_in_parentheses(long label) {      // jumps there if it is false
  expect('(');
  jump_unless(expression(), label);
  expect(')');
}

void if_statement() {
  long otherwise = new_label();
  long end;
  next();
  condition_in_parentheses(otherwise);
  statement();
  if (tok == ELSE) {
    next();
    end = new_label();
    jump(end);
    place(otherwise);
    statement();
    place(end);
  } else place(otherwise);
}

void loop_body(long end, long again) {
  long old_break = break_label;
  long old_continue = continue_label;
  break_label = end;
  continue_label = again;
  statement();
  break_label = old_break;
  continue_label = old_continue;
}

void while_statement() {
  long again = new_label();
  long end = new_label();
  next();
  place(again);
  condition_in_parentheses(end);
  loop_body(end, again);
  jump(again);
  place(end);
}

void do_statement() {
  long start = new_label();
  long again = new_label();
  long end = new_label();
  next();
  place(start);
  loop_body(end, again);
  place(again);
  expect(WHILE);
  condition_in_parentheses(end);
  jump(start);
  place(end);
  expect(';');
}

void for_statement() {
  long start = new_label();
  long again = new_label();
  long end = new_label();
  long step = 0;
  next();
  expect('(');
  if (tok != ';') generate_statement(expression());
  expect(';');
  place(start);
  if (tok != ';') jump_unless(expression(), end);
  expect(';');
  if (tok != ')') step = expression();
  expect(')');
  loop_body(end, again);
  place(again);
  if (step) generate_statement(step);
  jump(start);
  place(end);
}

// The cases are compared one after the other, after the body, where all are known.
// Two numbers each: value, label.

void switch_statement() {
  long old_type = switch_type;
  long old_start = switch_start;
  long old_default = default_label;
  long old_break = break_label;
  long choose = new_label();
  long end = new_label();
  long c;
  long n;
  next();
  expect('(');
  n = value(expression());
  expect(')');
  if (!is_integer(nodes[n + TYPE])) fatal("wrong types");
  switch_type = promoted(nodes[n + TYPE]);
  generate(convert(n, switch_type));
  jump(choose);
  switch_start = cases_end;
  default_label = -1;
  break_label = end;
  statement();
  jump(end);
  place(choose);
  c = switch_start;
  while (c < cases_end) {
    load_number(1, cases[c]);
    code(3, 0xC83948);                           // cmp rax, rcx
    jump_if_equal(cases[c + 1]);
    c = c + 2;
  }
  if (default_label < 0) default_label = end;
  jump(default_label);
  place(end);
  cases_end = switch_start;
  switch_type = old_type;
  switch_start = old_start;
  default_label = old_default;
  break_label = old_break;
}

void case_label() {
  long c = switch_start;
  long n;
  if (switch_type == 0) unexpected();
  next();
  n = fit(constant(), switch_type);
  expect(':');
  while (c < cases_end) {
    if (cases[c] == n) fatal("this case is already there");
    c = c + 2;
  }
  if (c + 2 > TYPES_MAX) fatal("too many cases");
  cases[c] = n;
  cases[c + 1] = new_label();
  place(cases[c + 1]);
  cases_end = c + 2;
}

long user_label(long name) {
  long i = 0;
  while (i < user_labels_end) {
    if (user_labels[i] == name) return user_labels[i + 1];
    i = i + 2;
  }
  if (i + 2 > SMALL_MAX) fatal("too many labels");
  user_labels[i] = name;
  user_labels[i + 1] = new_label();
  user_labels_end = i + 2;
  return user_labels[i + 1];
}

void return_statement() {
  next();
  if (tok != ';') {
    if (return_type == VOID) fatal("this function returns nothing");
    generate(assignable(expression(), return_type));
  } else if (return_type != VOID) fatal("a value is expected");
  expect(';');
  jump(return_label);
}

void code_statement() {                // __code(1, 2, 3);
  long n;
  next();
  if (tok != '(') unexpected();
  while (tok != ')') {
    next();
    n = constant();
    if (n < 0 || n > 255) fatal("this is not a byte");
    code(1, n);
    if (tok != ',' && tok != ')') unexpected();
  }
  next();
  expect(';');
}

void statement() {
  long mark = nodes_end;
  long label;
  deeper();
  if (tok == '{') {
    block();
    next();
  } else if (tok == ';') next();
  else if (tok == IF) if_statement();
  else if (tok == WHILE) while_statement();
  else if (tok == DO) do_statement();
  else if (tok == FOR) for_statement();
  else if (tok == SWITCH) switch_statement();
  else if (tok == RETURN) return_statement();
  else if (tok == CODE_BYTES) code_statement();
  else if (tok == CASE) {
    case_label();
    statement();
  } else if (tok == DEFAULT) {
    if (switch_type == 0) unexpected();
    if (default_label >= 0) fatal("this case is already there");
    next();
    expect(':');
    default_label = new_label();
    place(default_label);
    statement();
  } else if (tok == BREAK || tok == CONTINUE) {
    label = break_label;
    if (tok == CONTINUE) label = continue_label;
    if (label < 0) unexpected();
    jump(label);
    next();
    expect(';');
  } else if (tok == GOTO) {
    next();
    jump(user_label(tok_name));
    read_name();
    expect(';');
  } else if (tok == NAME && followed_by(':')) {
    label = user_label(tok_name);
    if (labels[label] >= 0) fatal_name("already defined:", tok_name);
    place(label);
    next();
    next();
    if (tok != '}') statement();
  } else {
    if (is_type()) unexpected();
    generate_statement(expression());
    expect(';');
  }
  nodes_end = mark;
  depth = depth - 1;
}

// ---- Main program ----

long add_words(char *s, long word) {   // each one ends with a space; returns the next number
  long n;
  while (*s) {
    n = 0;
    while (s[n] != ' ') n = n + 1;
    names[intern(s, n) + N_WORD] = word;
    word = word + 1;
    s = s + n + 1;
  }
  return word;
}

void prepare_words() {                 // in the order of their constants, from IF
  long word = add_words("if else while do for switch case default break continue ", IF);
  word = add_words("return goto sizeof __code typedef extern static auto register ", word);
  word = add_words("inline const volatile restrict void char short int long float ", word);
  add_words("double signed unsigned struct union enum ", word);
}

void prepare_types() {
  // the size of each basic type, from VOID; also its alignment
  long t = VOID;
  long size = -1;
  types_end = VOID;
  while (t < BASIC_END) {
    if (t == CHAR) size = 1;
    if (t == SHORT) size = 2;
    if (t == INT || t == FLOAT) size = 4;
    if (t == LONG || t == DOUBLE) size = 8;
    if (t == LDOUBLE) size = 16;
    new_type(BASIC, size, size, 0);
    t = t + Y_FIELDS;
  }
}

void usage() {
  fatal("usage: c -o OUTPUT [-I DIR]... [-D NAME=VALUE]... FILE.c...");
}

void add_input(char *s) {
  while (*s) {
    input[input_end] = *s;
    input_end = input_end + 1;
    s = s + 1;
  }
}

// Adds "#define NAME VALUE" to the text that is read before each file.
void add_definition(char *s) {         // NAME=VALUE
  char *equal;
  add_input("\n#define ");
  equal = input + input_end;
  add_input(s);
  while (*equal != '=') {
    if (*equal == 0) usage();
    equal = equal + 1;
  }
  *equal = ' ';
}

void forget_names() {                  // what the previous file declared
  long name = N_FIELDS;
  while (name < names_end) {
    names[name + N_MACRO] = 0;
    names[name + N_SYMBOL] = 0;
    names[name + N_TAG] = 0;
    name = name + N_FIELDS;
  }
  symbols_end = S_FIELDS;
  visible_end = 0;
  macros_end = M_FIELDS;
  macro_tokens = MACROS;
  prepare_types();
}

void compile(char *path) {
  long definitions_end = input_end;
  unit = unit + 1;
  forget_names();
  file = 0;
  if (!open_file(intern_string(path))) fatal_name("cannot find the file", intern_string(path));
  push_file(intern_string("options"));
  src = input;
  next();
  while (tok != END) {
    if (tok == ';') next();
    else declaration();
  }
  pop_file();
  file_name = 0;
  input_end = definitions_end;
}

// The program: a header, the code, the data, then what is zero at the start. They are
// all in one segment, with all rights.

void write_bytes(long number, char *from, long n) {
  long done = 1;
  while (n) {
    done = syscall(1, number, from, n);
    if (done <= 0) fatal("cannot write the program");
    from = from + done;
    n = n - done;
  }
}

long address_of_link(long l) {
  long section = links[l + L_SECTION];
  long at = links[l + L_OFFSET] + BASE + HEADER;
  if (section == CODE) return at;
  at = at + round_up(code_end + HEADER, 16) - HEADER;
  if (section == DATA) return at;
  return at + round_up(data_end, 16);
}

void apply_relocations() {
  long r = 0;
  long l;
  long at;
  long n;
  while (r < relocations_end) {
    l = relocations[r + R_LINK];
    at = relocations[r + R_PLACE];
    if (links[l + L_SECTION] == UNDEFINED) fatal_name("undefined name", links[l + L_NAME]);
    n = address_of_link(l) + relocations[r + R_ADD];
    if (relocations[r + R_SECTION] == CODE) put(code_bytes + at, 8, n);
    else put(data_bytes + at, 8, n);
    r = r + R_FIELDS;
  }
}

void write_program(char *path) {
  long number;
  long start = names[intern_string("_start") + N_LINK];
  long code_size;
  long code_room = round_up(code_end + HEADER, 16) - HEADER;
  long data_room = round_up(data_end, 16);
  long entry;
  if (start == 0) fatal("undefined name '_start'");
  apply_relocations();
  if (links[start + L_SECTION] != CODE) fatal("undefined name '_start'");
  entry = address_of_link(start);
  while (code_end < code_room) code(1, 0);
  code_size = code_end;
  code(8, 0x00010102464C457F);                   // ELF, 64-bit
  code(8, 0);
  code(8, 0x00000001003E0002);                   // executable, x86-64
  code(8, entry);
  code(8, 64);                                   // program header offset
  code(8, 0);
  code(8, 0x0038004000000000);                   // header sizes
  code(8, 1);                                    // one program header
  code(8, 0x0000000700000001);                   // loadable, all rights
  code(8, 0);                                    // offset in the file
  code(8, BASE);                                 // address, twice
  code(8, BASE);
  code(8, HEADER + code_room + data_end);        // size in the file
  code(8, HEADER + code_room + data_room + zero_end);      // size in memory
  code(8, 0x1000);                               // alignment
  number = syscall(2, path, 0x241, 0x1ED);
  if (number < 0) fatal("cannot write the program");
  write_bytes(number, code_bytes + code_size, HEADER);
  write_bytes(number, code_bytes, code_room);
  write_bytes(number, data_bytes, data_end);
}

long main(long argc, char **argv) {
  long i = 1;
  char *output = 0;
  char *option;
  char *value;
  names_end = N_FIELDS;                // in all tables, 0 means nothing
  links_end = L_FIELDS;
  nodes_end = FIELDS;
  again_end = AGAIN;
  expanded_end = EXPANDED;
  break_label = -1;
  continue_label = -1;
  prepare_words();
  add_definition("__LRFS_C__=1");
  add_definition("__STDC__=1");
  add_definition("__x86_64__=1");
  add_definition("__linux__=1");
  while (i + 1 < argc && *argv[i] == '-') {
    option = argv[i];
    value = argv[i + 1];
    if (option[1] == 0 || option[2]) usage();
    if (option[1] == 'o') output = value;
    else if (option[1] == 'D') add_definition(value);
    else if (option[1] == 'I') {
      length = 0;
      add_string(value);
      add_character('/');
      if (folders_end >= SMALL_MAX) fatal("too many folders");
      folders[folders_end] = intern(word, length);
      folders_end = folders_end + 1;
    } else usage();
    i = i + 2;
  }
  if (output == 0 || i == argc) usage();
  add_input("\n");
  input_end = input_end + 1;           // after a 0
  while (i < argc) {
    compile(argv[i]);
    i = i + 1;
  }
  write_program(output);
  return 0;
}
