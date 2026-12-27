/* unpack [-s] ARCHIVE [DIR]: extracts a .tar.gz or a .tar.bz2 into DIR, which is made if
   needed, or here. Keeps modes, links and modification times, but not the owners. With -s,
   the names lose their first directory, which often contains a version.

   A decompressor calls output() with what it finds, and output() cuts it in headers and
   files, for tar. All checksums are verified, except the optional one of the gzip header.

   Nothing is written outside DIR: a name that goes up, or through a symbolic link, is
   refused, even if the link stays in DIR. */

#include "system.h"

static const char *archive;
static void broken(const char *message) { fail(archive, message); }

/* ---- Input ---- */

static long input;                      /* the file */
static unsigned char in[65536];
static unsigned char *in_next, *in_end;

static int more(void)                   /* reads again; 0 at the end of the file */
{
  long n = read_some(input, (char *)in, sizeof in, archive);
  in_next = in;
  in_end = in + n;
  return n != 0;
}

static unsigned byte(void)
{
  if (in_next == in_end && !more()) broken("it stops too early");
  return *in_next++;
}

/* ---- tar ---- */

enum { NAME_SIZE = 65536, DIRECTORIES = 65536, NAMES = 16777216 };
enum { KIND = 0170000, DIRECTORY = 0040000, SYMBOLIC = 0120000 };       /* in a mode */

static char header[512];
static long header_size;                /* what was read of it */
static long left;                       /* of the current file */
static long padding;                    /* then, up to a multiple of 512 */
static int finished;                    /* the end mark was seen */
static int strip;                       /* the option -s */

static char name[NAME_SIZE], target[NAME_SIZE];
static int long_name, long_target, exact_time;             /* given before by a special file */
static char kind;
static long mode, time, nanoseconds;
static long output_file = -1;
static char extra[NAME_SIZE];           /* the content of a special file */
static long extra_size;

/* The directories get their mode and their time at the end, once they are full. */
static struct { char *name; int mode; long time, nanoseconds; } directories[DIRECTORIES];
static long directories_count;
static char directory_names[NAMES];
static long directory_names_size;

static long number(const char *field, int size)            /* in base 8 */
{
  long n = 0;
  if (*field & 128) broken("a number is too big");
  while (size && *field == ' ') field++, size--;
  while (size && *field >= '0' && *field <= '7') n = n * 8 + *field++ - '0', size--;
  if (size && *field && *field != ' ') broken("bad number in a header");
  return n;
}

static void set_times(const char *path, long when, long more)      /* for a link, its own */
{
  long times[4];
  times[0] = times[2] = when;
  times[1] = times[3] = more;
  if (__syscall(SET_TIMES, -100, (long)path, (long)times, 0x100, 0, 0) < 0)
    fail(path, "cannot set the time");
}

static long append(char *to, long at, const char *from, long size)
{
  while (size-- && *from) {
    if (at >= NAME_SIZE - 1) broken("a name is too long");
    to[at++] = *from++;
  }
  to[at] = 0;
  return at;
}

static int kind_of(const char *path)    /* of a link, not of its target; 0 if there is nothing */
{
  union { unsigned bytes[36]; long align; } stat;          /* the mode is at byte 24 */
  return call(LSTAT, (long)path, (long)&stat, 0) < 0 ? 0 : stat.bytes[6] & KIND;
}

static void check_name(char *path)      /* it must stay in the directory */
{
  char *s = path;
  if (!*s || *s == '/') fail(path, "refused name");
  while (*s) {
    if (s[0] == '.' && s[1] == '.' && (s[2] == '/' || !s[2])) fail(path, "refused name");
    while (*s && *s != '/') s++;
    while (*s == '/') s++;
  }
  while (s > path + 1 && s[-1] == '/') *--s = 0;
  for (s = path; *s; s++)
    if (*s == '/') {
      *s = 0;
      if (kind_of(path) == SYMBOLIC) fail(path, "refused name, this is a link");
      *s = '/';
    }
}

static void end_file(void)
{
  if (call(FCHMOD, output_file, mode, 0) < 0) fail(name, "cannot set the mode");
  if (call(CLOSE, output_file, 0, 0) < 0) fail(name, "cannot write");
  output_file = -1;
  set_times(name, time, nanoseconds);
}

static void make_directory(void)
{
  long r, i, size = length(name) + 1;
  char *copy = directory_names + directory_names_size;
  if (directories_count == DIRECTORIES || directory_names_size + size > NAMES)
    broken("too many directories");
  r = call(MKDIR, (long)name, 0755, 0);
  if (r < 0 && r != EXISTS) {
    make_parents(name);
    r = call(MKDIR, (long)name, 0755, 0);
  }
  if (r < 0) {
    if (r != EXISTS || kind_of(name) != DIRECTORY) fail(name, "cannot make this directory");
    for (i = 0; i < directories_count; i++)                /* the last one wins */
      if (same(directories[i].name, name)) {
        directories[i].mode = mode;
        directories[i].nanoseconds = nanoseconds;
        directories[i].time = time;
        return;
      }
  }
  append(copy, 0, name, size);
  directory_names_size += size;
  directories[directories_count].name = copy;
  directories[directories_count].mode = mode;
  directories[directories_count].nanoseconds = nanoseconds;
  directories[directories_count++].time = time;
}

static long make(void)                  /* the file, or the link */
{
  if (kind == '1') return call(LINK, (long)target, (long)name, 0);
  if (kind == '2') return call(SYMLINK, (long)target, (long)name, 0);
  return output_file = call(OPEN, (long)name, NEW_FILE, 0600);
}

static void read_time(const char *s)    /* such as 1688714630.665 */
{
  long unit = 1000000000;
  for (time = nanoseconds = 0; *s >= '0' && *s <= '9'; s++) time = time * 10 + *s - '0';
  if (*s == '.')
    while (*++s >= '0' && *s <= '9') nanoseconds += (*s - '0') * (unit /= 10);
  if (*s) broken("bad time");
  exact_time = 1;
}

static int starts(const char *s, const char *with)
{
  while (*with && *s == *with) s++, with++;
  return !*with;
}

/* The content of an 'x' file: lines such as "19 path=the name\n", with their size. */
static void extended(void)
{
  char *s = extra, *end, *key, *value;
  long size;
  while (s < extra + extra_size) {
    for (size = 0, key = s; *key >= '0' && *key <= '9'; key++) size = size * 10 + *key - '0';
    end = s + size;
    if (*key++ != ' ' || end <= key || end > extra + extra_size || end[-1] != '\n')
      broken("bad extended header");
    end[-1] = 0;
    for (value = key; *value && *value != '='; value++);
    if (!*value) broken("bad extended header");
    *value++ = 0;
    if (starts(key, "GNU.sparse.")) broken("a sparse file is not supported");
    if (same(key, "path")) append(name, 0, value, NAME_SIZE), long_name = 1;
    else if (same(key, "linkpath")) append(target, 0, value, NAME_SIZE), long_target = 1;
    else if (same(key, "mtime")) read_time(value);
    else if (same(key, "size")) broken("a file is too big");
    s = end;                            /* the others are about owners and other times */
  }
}

static void end_extra(void)
{
  extra[extra_size] = 0;
  if (kind == 'L') append(name, 0, extra, NAME_SIZE), long_name = 1;
  if (kind == 'K') append(target, 0, extra, NAME_SIZE), long_target = 1;
  if (kind == 'x') extended();
}

static int is_extra(void) { return kind == 'L' || kind == 'K' || kind == 'x' || kind == 'g'; }

static int lose_first_directory(char *path)                /* 0 when there is nothing else */
{
  char *rest = path;
  while (*rest && *rest != '/') rest++;
  while (*rest == '/') rest++;
  append(path, 0, rest, NAME_SIZE);
  return *path != 0;
}

static void read_header(void)
{
  long i, sum = 0, at = 0;
  for (i = 0; i < 512; i++) sum += i >= 148 && i < 156 ? ' ' : (unsigned char)header[i];
  if (sum == 8 * ' ') {                 /* all zero */
    finished = 1;
    return;
  }
  if (sum != number(header + 148, 8)) broken("bad checksum in a header");
  mode = number(header + 100, 8) & 07777;
  left = number(header + 124, 12);
  if (!exact_time) time = number(header + 136, 12), nanoseconds = 0;
  kind = header[156];
  if (kind == 0 || kind == '7') kind = '0';
  padding = -left & 511;

  extra_size = 0;
  if (is_extra()) {
    if (left >= NAME_SIZE) broken("a name is too long");
    if (left == 0) end_extra();
    return;
  }
  if (!long_name) {
    /* a longer name continues in another place, but older archives use it differently */
    if (header[257] == 'u' && header[262] == 0 && header[345]) {
      at = append(name, 0, header + 345, 155);
      at = append(name, at, "/", 1);
    }
    append(name, at, header, 100);
  }
  if (!long_target) append(target, 0, header + 157, 100);
  long_name = long_target = exact_time = 0;
  if (kind == '0' && *name && name[length(name) - 1] == '/') kind = '5';
  if (strip) {
    if (kind == '1') lose_first_directory(target);
    if (!lose_first_directory(name)) {
      if (kind != '5') broken("a file is not in a directory");
      left = padding = 0;
      return;
    }
  }
  check_name(name);

  if (kind == '5') make_directory();
  else if (kind == '0' || kind == '1' || kind == '2') {
    if (kind == '1') check_name(target);
    call(UNLINK, (long)name, 0, 0);
    if (make() < 0) {
      make_parents(name);
      if (make() < 0) fail(name, "cannot make this file");
    }
    if (kind == '2') set_times(name, time, nanoseconds);
    if (kind == '0' && left == 0) end_file();
  } else fail(name, "this kind of file is not supported");
  if (kind != '0') left = padding = 0;  /* links and directories have no content */
}

static void output(char *from, long size)
{
  long n, i;
  while (size && !finished) {
    if (left) {
      n = left < size ? left : size;
      if (is_extra()) for (i = 0; i < n; i++) extra[extra_size++] = from[i];
      else write_all(output_file, from, n, name);
      left -= n;
      if (left == 0) {
        if (is_extra()) end_extra();
        else end_file();
      }
    } else if (padding) {
      n = padding < size ? padding : size;
      padding -= n;
    } else {
      n = 512 - header_size < size ? 512 - header_size : size;
      for (i = 0; i < n; i++) header[header_size++] = from[i];
      if (header_size == 512) {
        header_size = 0;
        read_header();
      }
    }
    from += n;
    size -= n;
  }
}

static void end_output(void)
{
  long i;
  if (left || header_size) broken("a file is not complete");
  for (i = directories_count - 1; i >= 0; i--) {
    if (call(CHMOD, (long)directories[i].name, directories[i].mode, 0) < 0)
      fail(directories[i].name, "cannot set the mode");
    set_times(directories[i].name, directories[i].time, directories[i].nanoseconds);
  }
}

/* ---- gzip ---- */

/* Bits come from the lowest one of each byte. */
static unsigned long bits;              /* those already read */
static int bits_count;

static unsigned take(int n)             /* at most 32 */
{
  unsigned value;
  while (bits_count < n) bits |= (unsigned long)byte() << bits_count, bits_count += 8;
  value = bits & (1UL << n) - 1;
  bits >>= n;
  bits_count -= n;
  return value;
}

/* A Huffman code. The short codes are found at once in a table; each entry is
   16 * symbol + size of the code, or 0. For the others: how many codes have each size,
   and the symbols in the order of their codes. */
enum { SHORT = 10, LONGEST = 15 };
struct code {
  unsigned short table[1 << SHORT], count[LONGEST + 1], symbols[288];
};
static struct code literals, distances;

static void make_code(struct code *c, const unsigned char *sizes, int n)
{
  int size, i, code = 0, start = 0, left = 1, next[LONGEST + 2], position[LONGEST + 2];
  for (size = 0; size <= LONGEST; size++) c->count[size] = 0;
  for (i = 0; i < 1 << SHORT; i++) c->table[i] = 0;
  for (i = 0; i < n; i++) c->count[sizes[i]]++;
  c->count[0] = 0;
  for (size = 1; size <= LONGEST; size++) {
    next[size] = code;
    position[size] = start;
    start += c->count[size];
    code = code + c->count[size] << 1;
    left = left * 2 - c->count[size];
    if (left < 0) broken("bad code");
  }
  for (i = 0; i < n; i++) {
    size = sizes[i];
    if (size == 0) continue;
    c->symbols[position[size]++] = i;
    code = next[size]++;
    if (size <= SHORT) {                /* the bits of a code come from the highest one */
      int reversed = 0, bit;
      for (bit = 0; bit < size; bit++) reversed |= (code >> bit & 1) << size - 1 - bit;
      for (; reversed < 1 << SHORT; reversed += 1 << size) c->table[reversed] = i * 16 + size;
    }
  }
}

static int symbol(struct code *c)
{
  int entry, size, code = 0, first = 0, start = 0;
  if (bits_count < LONGEST && in_next < in_end)            /* there may not be so many left */
    while (bits_count <= 48 && in_next < in_end)
      bits |= (unsigned long)*in_next++ << bits_count, bits_count += 8;
  entry = c->table[bits & (1 << SHORT) - 1];
  size = entry & 15;
  if (size && size <= bits_count) {
    bits >>= size;
    bits_count -= size;
    return entry >> 4;
  }
  for (size = 1; size <= LONGEST; size++) {
    code |= take(1);
    if (code - first < c->count[size]) return c->symbols[start + code - first];
    start += c->count[size];
    first = first + c->count[size] << 1;
    code <<= 1;
  }
  broken("bad code");
  return 0;
}

/* The last 32768 bytes must stay available. */
enum { WINDOW = 32768, ROOM = 1048576 };
static char window[WINDOW + ROOM + 300];
static char *out = window, *out_start = window;            /* not sent to output() yet */
static unsigned crc_table[256];
static unsigned crc;
static unsigned total;

static void send(void)
{
  unsigned char *s = (unsigned char *)out_start, *end = (unsigned char *)out;
  unsigned value = crc;
  long i;
  while (s < end) value = crc_table[(value ^ *s++) & 255] ^ value >> 8;
  crc = value;
  total += out - out_start;
  output(out_start, out - out_start);
  if (out - window > ROOM) {
    for (i = 0; i < WINDOW; i += 8) *(long *)(window + i) = *(long *)(out - WINDOW + i);
    out = window + WINDOW;
  }
  out_start = out;
}

static const unsigned short length_base[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19,
  23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
static const unsigned char length_bits[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
  3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
static const unsigned short distance_base[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65,
  97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385,
  24577 };

static void compressed(void)
{
  int s;
  long size, distance;
  char *from, *end;
  while ((s = symbol(&literals)) != 256) {
    if (s < 256) *out++ = s;
    else {
      s -= 257;
      if (s > 28) broken("bad code");
      size = length_base[s] + take(length_bits[s]);
      s = symbol(&distances);
      if (s > 29) broken("bad code");
      distance = distance_base[s] + take(s < 2 ? 0 : s / 2 - 1);
      from = out - distance;
      if (from < window || distance > total + (out - out_start)) broken("bad distance");
      for (end = out + size; out < end;) *out++ = *from++;
    }
    if (out - window > ROOM) send();
  }
}

static void stored(void)
{
  unsigned size;
  take(bits_count & 7);
  size = take(16);
  if (take(16) != (size ^ 0xFFFF)) broken("bad block");
  while (size--) {
    *out++ = take(8);
    if (out - window > ROOM) send();
  }
}

static void read_codes(void)
{
  static const unsigned char order[] =
    { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
  unsigned char sizes[288 + 32 + 140];
  int count = take(5) + 257, count_distances = take(5) + 1, n = take(4) + 4, i, s, again;
  if (count > 286) broken("bad block");
  for (i = 0; i < 19; i++) sizes[i] = 0;
  for (i = 0; i < n; i++) sizes[order[i]] = take(3);
  make_code(&literals, sizes, 19);
  for (i = 0; i < count + count_distances;) {
    s = symbol(&literals);
    if (s < 16) sizes[i++] = s;
    else {
      if (s == 16 && i == 0) broken("bad block");
      again = s == 16 ? 3 + take(2) : s == 17 ? 3 + take(3) : 11 + take(7);
      s = s == 16 ? sizes[i - 1] : 0;
      while (again--) sizes[i++] = s;
    }
  }
  if (i != count + count_distances) broken("bad block");
  make_code(&literals, sizes, count);
  make_code(&distances, sizes + count, count_distances);
}

static void fixed_codes(void)
{
  unsigned char sizes[288];
  int i;
  for (i = 0; i < 288; i++) sizes[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
  make_code(&literals, sizes, 288);
  for (i = 0; i < 30; i++) sizes[i] = 5;
  make_code(&distances, sizes, 30);
}

static void skip_text(void) { while (take(8)); }

static void gzip(void)                  /* after the two bytes 1F 8B */
{
  int flags, last, type, i;
  if (take(8) != 8) broken("unknown compression");
  flags = take(8);
  if (flags & 0xE0) broken("unknown compression");
  take(32);
  take(16);
  if (flags & 4) for (i = take(16); i; i--) take(8);
  if (flags & 8) skip_text();
  if (flags & 16) skip_text();
  if (flags & 2) take(16);
  crc = 0xFFFFFFFF;
  total = 0;
  do {
    last = take(1);
    type = take(2);
    if (type == 0) stored();
    else {
      if (type == 1) fixed_codes();
      else if (type == 2) read_codes();
      else broken("bad block");
      compressed();
    }
  } while (!last);
  send();
  take(bits_count & 7);
  if (take(32) != ~crc) broken("bad checksum");
  if (take(32) != total) broken("bad size");
}

static void prepare_gzip_crc(void)
{
  unsigned i, k, c;
  for (i = 0; i < 256; i++) {
    for (c = i, k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320 : c >> 1;
    crc_table[i] = c;
  }
}

/* ---- bzip2 ---- */

/* Here bits come from the highest one of each byte. */
static unsigned take_high(int n)        /* at most 24 */
{
  while (bits_count < n) bits = bits << 8 | byte(), bits_count += 8;
  bits_count -= n;
  return bits >> bits_count & (1UL << n) - 1;
}

static unsigned long take_mark(void)
{
  unsigned long high = take_high(24);
  return high << 24 | take_high(24);
}

enum { GROUP = 50, SELECTORS = 18002, SYMBOLS = 258, BLOCK = 900000 };
struct high_code { int limit[22], offset[22], symbols[SYMBOLS], shortest; };
static struct high_code tables[6];
static unsigned char selectors[SELECTORS + 32768];
static unsigned block[BLOCK];           /* a byte, and above it, where the next one is */

static void make_high_code(struct high_code *c, const unsigned char *sizes, int n)
{
  int size, i, count, at = 0, code = 0;
  c->shortest = 0;
  for (size = 1; size <= 20; size++) {
    count = 0;
    c->offset[size] = at - code;
    for (i = 0; i < n; i++) if (sizes[i] == size) c->symbols[at++] = i, count++;
    if (count && !c->shortest) c->shortest = size;
    code += count;
    if (code > 1 << size) broken("bad code");
    c->limit[size] = code;              /* the codes of this size are below */
    code <<= 1;
  }
}

static int high_symbol(struct high_code *c)
{
  int size = c->shortest, code = take_high(size);
  while (code >= c->limit[size]) {
    if (++size > 20) broken("bad code");
    code = code << 1 | take_high(1);
  }
  return c->symbols[code + c->offset[size]];
}

static unsigned bzip2_block(int size)   /* returns its checksum */
{
  unsigned char bytes[256], sizes[SYMBOLS], move[6], b;
  unsigned start, value = 0xFFFFFFFF, at;
  int used, i, j, n = 0, symbols, count, selector = 0, group = 0, s = 0, last = -1, same_bytes = 0;
  long run, weight, k, length = 0, counts[257];
  static struct high_code *c;

  if (take_high(1)) broken("this old kind of block is not supported");
  start = take_high(24);
  used = take_high(16);
  for (i = 0; i < 16; i++)
    if (used >> 15 - i & 1)
      for (j = take_high(16), k = 0; k < 16; k++) if (j >> 15 - k & 1) bytes[n++] = i * 16 + k;
  if (n == 0) broken("bad block");
  symbols = n + 2;
  count = take_high(3);
  used = take_high(15);
  if (count < 2 || count > 6 || used == 0) broken("bad block");
  for (i = 0; i < count; i++) move[i] = i;
  for (i = 0; i < used; i++) {
    for (j = 0; take_high(1); j++) if (j >= count - 1) broken("bad block");
    for (b = move[j]; j; j--) move[j] = move[j - 1];
    selectors[i] = move[0] = b;
  }
  for (i = 0; i < count; i++) {
    int now = take_high(5);
    for (j = 0; j < symbols; j++) {
      while (take_high(1)) now += take_high(1) ? -1 : 1;
      if (now < 1 || now > 20) broken("bad block");
      sizes[j] = now;
    }
    make_high_code(&tables[i], sizes, symbols);
  }

  /* what was read, with the last bytes used first in the list, and the runs of zeros */
  run = 0;
  weight = 1;
  for (i = 0; i < 257; i++) counts[i] = 0;
  while (s != n + 1) {
    if (group == 0) {
      if (selector == used) broken("bad block");
      c = &tables[selectors[selector++]];
      group = GROUP;
    }
    group--;
    s = high_symbol(c);
    if (s < 2) {
      if (weight > BLOCK) broken("bad block");
      run += weight << s;
      weight <<= 1;
      continue;
    }
    if (length + run + (s != n + 1) > size) broken("bad block");
    counts[bytes[0] + 1] += run;
    while (run) block[length++] = bytes[0], run--;
    weight = 1;
    if (s == n + 1) break;
    for (i = s - 1, b = bytes[i]; i; i--) bytes[i] = bytes[i - 1];
    bytes[0] = b;
    block[length++] = b;
    counts[b + 1]++;
  }
  if (start >= length) broken("bad block");

  /* back to the order that was there before the sort */
  for (i = 0; i < 256; i++) counts[i + 1] += counts[i];
  for (k = 0; k < length; k++) block[counts[block[k] & 255]++] |= k << 8;

  /* four equal bytes are followed by how many more there are */
  at = block[start] >> 8;
  for (k = 0; k < length; k++) {
    b = block[at];
    at = block[at] >> 8;
    if (same_bytes == 4) {
      for (i = b; i; i--) {
        value = value << 8 ^ crc_table[value >> 24 ^ last];
        *out++ = last;
      }
      same_bytes = 0;
      last = -1;
    } else {
      same_bytes = b == last ? same_bytes + 1 : 1;
      last = b;
      value = value << 8 ^ crc_table[value >> 24 ^ b];
      *out++ = b;
    }
    if (out - window > ROOM) output(window, out - window), out = window;
  }
  return ~value;
}

static unsigned take_word(void)
{
  unsigned high = take_high(16);
  return high << 16 | take_high(16);
}

static void bzip2(void)                 /* after the two bytes BZ */
{
  int size;
  unsigned long mark;
  unsigned all = 0, expected;
  if (take_high(8) != 'h') broken("unknown compression");
  size = take_high(8) - '0';
  if (size < 1 || size > 9) broken("unknown compression");
  while ((mark = take_mark()) == 0x314159265359) {
    expected = take_word();
    if (bzip2_block(size * 100000) != expected) broken("bad checksum");
    all = (all << 1 | all >> 31) ^ expected;
  }
  if (mark != 0x177245385090) broken("bad block");
  if (take_word() != all) broken("bad checksum");
  output(window, out - window);
  out = window;
  bits_count = 0;                       /* the end of the last byte is not used */
}

static void prepare_bzip2_crc(void)
{
  unsigned i, k, c;
  for (i = 0; i < 256; i++) {
    for (c = i << 24, k = 0; k < 8; k++) c = c >> 31 ? c << 1 ^ 0x04C11DB7 : c << 1;
    crc_table[i] = c;
  }
}

/* ---- */

int main(int argc, char **argv)
{
  unsigned first;
  program = "unpack";
  if (argc > 1 && same(argv[1], "-s")) strip = 1, argc--, argv++;
  if (argc != 2 && argc != 3) fail("usage", "unpack [-s] ARCHIVE [DIR]");
  archive = argv[1];
  input = call(OPEN, (long)archive, 0, 0);
  if (input < 0) broken("cannot read");
  __syscall(95, 0, 0, 0, 0, 0, 0);      /* umask: modes are those of the archive */
  if (argc == 3) {
    make_parents(argv[2]);
    call(MKDIR, (long)argv[2], 0755, 0);
    if (call(CHDIR, (long)argv[2], 0, 0) < 0) fail(argv[2], "cannot go to this directory");
  }
  first = byte();
  first = first << 8 | byte();
  if (first == 0x1F8B) prepare_gzip_crc();
  else if (first == 0x425A) prepare_bzip2_crc();
  else broken("this is not a .gz nor a .bz2 file");
  for (;;) {                            /* there can be several parts */
    if (first == 0x1F8B) gzip();
    else bzip2();
    if (bits_count == 0 && in_next == in_end && !more()) break;
    if (first == 0x1F8B ? take(16) != 0x8B1F : take_high(16) != 0x425A)
      broken("unexpected bytes after the end");
  }
  end_output();
  return 0;
}
