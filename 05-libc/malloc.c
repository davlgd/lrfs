/* Memory allocation.

   Memory is made of blocks that touch each other. A block starts with 8 bytes: its size, a
   multiple of 16, and flags in the lowest bits. What the program gets comes just after.
   A free block also has links to other free blocks, and its size again in its last 8 bytes,
   so that the next block can find its start. Two free blocks never touch: they are merged.

   Free blocks are kept in lists, by size. Very large blocks have their own mapping. */

#include <malloc.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "libc.h"

struct block {
  unsigned long size;                   /* and flags */
  struct block *next, *previous;        /* only when it is free */
};

enum { USED = 1, PREVIOUS_USED = 2, MAPPED = 4, FLAGS = 15 };
#define HEADER 8
#define SMALLEST 32
#define GROW (1UL << 20)                /* asked to the kernel at once */
#define LARGE (1UL << 20)               /* from this size, a mapping */

#define SIZE(b) ((b)->size & ~(unsigned long)FLAGS)
#define AFTER(b, n) ((struct block *)((char *)(b) + (n)))
#define LAST_WORD(b) (*(unsigned long *)((char *)(b) + SIZE(b) - 8))
#define BLOCK(p) ((struct block *)((char *)(p) - HEADER))
#define MEMORY(b) ((void *)((char *)(b) + HEADER))

/* Lists 0 to 63 have one size each: 16 times their number. After that, there are four
   lists for each power of 2. */
#define LISTS 256
static struct block *lists[LISTS];
static unsigned long not_empty[LISTS / 64];     /* one bit for each list */

static int list_of(unsigned long size)
{
  int power = 10;
  if (size < 1024) return size / 16;
  while (size >> (power + 1)) power++;
  return 64 + (power - 10) * 4 + (size >> (power - 2) & 3);
}

static void insert(struct block *b)
{
  int i = list_of(SIZE(b));
  LAST_WORD(b) = SIZE(b);
  b->previous = 0;
  b->next = lists[i];
  if (b->next) b->next->previous = b;
  lists[i] = b;
  not_empty[i / 64] |= 1UL << i % 64;
}

static void take_out(struct block *b)
{
  if (b->next) b->next->previous = b->previous;
  if (b->previous) {
    b->previous->next = b->next;
  } else {
    int i = list_of(SIZE(b));
    lists[i] = b->next;
    if (!b->next) not_empty[i / 64] &= ~(1UL << i % 64);
  }
}

/* Marks a block as free, merged with its free neighbours. */
static struct block *release(struct block *b)
{
  unsigned long size = SIZE(b);
  struct block *after = AFTER(b, size);

  if (!(b->size & PREVIOUS_USED)) {
    struct block *before = (struct block *)((char *)b - ((unsigned long *)b)[-1]);
    take_out(before);
    size += SIZE(before);
    b = before;
  }
  if (!(after->size & USED)) {
    take_out(after);
    size += SIZE(after);
    after = AFTER(b, size);
  }
  b->size = size | PREVIOUS_USED;       /* as free blocks never touch */
  after->size &= ~(unsigned long)PREVIOUS_USED;
  insert(b);
  return b;
}

/* Makes a used block smaller, if what remains can be a block. */
static void cut(struct block *b, unsigned long size)
{
  unsigned long rest = SIZE(b) - size;
  struct block *end;

  if (rest < SMALLEST) return;
  b->size -= rest;
  end = AFTER(b, size);
  end->size = rest | USED | PREVIOUS_USED;
  release(end);
}

/* More memory from the kernel, as a free block. The end is marked by a used block of size
   0, which is replaced when the next memory comes just after it. */
static struct block *grow(unsigned long size)
{
  static char *end;
  struct block *b;
  char *p;

  size = (size + 64 + GROW - 1) & -GROW;
  p = sbrk(size);
  if (p == (char *)-1) {
    p = mmap(0, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) return 0;
  }
  if (p == end) {
    b = (struct block *)(p - HEADER);
    b->size = size | USED | (b->size & PREVIOUS_USED);
  } else {                              /* someone else also uses sbrk, or the first time */
    unsigned long skip = -(unsigned long)p & 15;
    b = (struct block *)(p + skip + HEADER);
    b->size = ((size - skip - 16) & -16UL) | USED | PREVIOUS_USED;
  }
  AFTER(b, SIZE(b))->size = USED | PREVIOUS_USED;
  end = (char *)AFTER(b, SIZE(b)) + HEADER;
  return release(b);
}

static struct block *find(unsigned long size)
{
  int i = list_of(size), tries = 0;
  struct block *b;
  unsigned long bits;

  for (b = lists[i]; b; b = b->next) {
    if (SIZE(b) >= size) return b;
    if (++tries == 50) break;           /* the next lists only have larger blocks */
  }
  i++;
  bits = not_empty[i / 64] & (-1UL << i % 64);
  i /= 64;
  while (!bits) {
    if (++i == LISTS / 64) return 0;
    bits = not_empty[i];
  }
  i *= 64;
  while (!(bits & 0xff)) {
    bits >>= 8;
    i += 8;
  }
  while (!(bits & 1)) {
    bits >>= 1;
    i++;
  }
  return lists[i];
}

/* Takes a free block for the program, and gives back what is too much. */
static void *use(struct block *b, unsigned long size)
{
  take_out(b);
  b->size |= USED;
  AFTER(b, SIZE(b))->size |= PREVIOUS_USED;
  cut(b, size);
  return MEMORY(b);
}

static void *map(unsigned long size)
{
  struct block *b;
  char *p;

  size = (size + 8 + 4095) & -4096UL;   /* 8 more, to start at a multiple of 16 */
  p = mmap(0, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) return 0;
  b = (struct block *)(p + 8);
  b->size = size | USED | MAPPED;
  return MEMORY(b);
}

/* The size of a block for what the program asks, 0 if this is absurd. */
static unsigned long block_size(size_t n)
{
  if (n > 1UL << 47) {
    errno = ENOMEM;
    return 0;
  }
  n = (n + HEADER + 15) & -16UL;
  return n < SMALLEST ? SMALLEST : n;
}

void *malloc(size_t n)
{
  unsigned long size = block_size(n);
  struct block *b;

  if (!size) return 0;
  if (size >= LARGE) return map(size);
  b = find(size);
  if (!b) b = grow(size);
  return b ? use(b, size) : 0;
}

void free(void *p)
{
  struct block *b;

  if (!p) return;
  b = BLOCK(p);
  if (!(b->size & USED) || (long)p & 15) {
    static const char message[] = "free: this is not an allocated block\n";
    write(2, message, sizeof message - 1);
    abort();
  }
  if (b->size & MAPPED) {
    int saved = errno;
    munmap((char *)b - 8, SIZE(b));
    errno = saved;
  } else {
    release(b);
  }
}

size_t malloc_usable_size(void *p)
{
  if (!p) return 0;
  return SIZE(BLOCK(p)) - (BLOCK(p)->size & MAPPED ? 16 : HEADER);
}

void *calloc(size_t count, size_t n)
{
  void *p;

  if (n && count > (1UL << 47) / n) {
    errno = ENOMEM;
    return 0;
  }
  n *= count;
  p = malloc(n);
  if (p && !(BLOCK(p)->size & MAPPED)) memset(p, 0, n);
  return p;
}

void *realloc(void *p, size_t n)
{
  unsigned long size, now;
  struct block *b, *after;
  void *q;

  if (!p) return malloc(n);
  if (!n) {
    free(p);
    return 0;
  }
  size = block_size(n);
  if (!size) return 0;
  b = BLOCK(p);
  now = SIZE(b);
  if (b->size & MAPPED) {
    if (size >= LARGE) {
      size = (size + 8 + 4095) & -4096UL;
      if (size == now) return p;
      q = mremap((char *)b - 8, now, size, MREMAP_MAYMOVE);
      if (q == MAP_FAILED) return 0;
      b = (struct block *)((char *)q + 8);
      b->size = size | USED | MAPPED;
      return MEMORY(b);
    }
  } else {
    after = AFTER(b, now);
    if (size > now && !(after->size & USED) && now + SIZE(after) >= size) {
      take_out(after);                  /* there is enough room just after */
      b->size += SIZE(after);
      AFTER(b, SIZE(b))->size |= PREVIOUS_USED;
      now = SIZE(b);
    }
    if (size <= now) {
      cut(b, size);
      return p;
    }
  }
  q = malloc(n);
  if (!q) return 0;
  now = malloc_usable_size(p);
  memcpy(q, p, now < n ? now : n);
  free(p);
  return q;
}

void *memalign(size_t align, size_t n)
{
  char *p, *q;
  struct block *b, *a;
  unsigned long size, all;

  if (align & (align - 1)) {
    errno = EINVAL;
    return 0;
  }
  if (align <= 16) return malloc(n);
  size = block_size(n);
  all = block_size(align);
  if (!size || !all) return 0;
  all += size + SMALLEST;
  b = find(all);                        /* never a mapping, which cannot be cut */
  if (!b) b = grow(all);
  if (!b) return 0;
  p = use(b, all);
  if ((unsigned long)p & (align - 1)) {
    /* The start becomes a free block. */
    q = (char *)(((unsigned long)p + SMALLEST + align - 1) & -align);
    a = BLOCK(q);
    a->size = (SIZE(b) - (q - p)) | USED | PREVIOUS_USED;
    b->size = (q - p) | (b->size & FLAGS);
    release(b);
    b = a;
  }
  cut(b, size);
  return MEMORY(b);
}

int posix_memalign(void **p, size_t align, size_t n)
{
  int saved = errno;
  void *q;

  if (align < sizeof(void *) || align & (align - 1)) return EINVAL;
  q = memalign(align, n);
  errno = saved;
  if (!q) return ENOMEM;
  *p = q;
  return 0;
}

void *valloc(size_t n)
{
  return memalign(4096, n);
}
