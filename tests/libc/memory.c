/* Memory allocation: random sizes, with a check of what each block holds. */
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "random.h"

#define BLOCKS 5000
static unsigned char *block[BLOCKS];
static size_t size[BLOCKS];

static void check(int i)
{
  size_t k, step = size[i] > 4096 ? 509 : 1;
  for (k = 0; k < size[i]; k += step) {
    if (block[i][k] != (unsigned char)(i + k)) {
      printf("block %d is damaged\n", i);
      abort();
    }
  }
}

static void fill(int i, size_t from)
{
  size_t k;
  for (k = from; k < size[i]; k++) block[i][k] = i + k;
}

static size_t any_size(void)
{
  switch (below(100)) {
    case 0: return below(3000000);
    case 1: case 2: case 3: return below(100000);
    case 4: return 0;
    default: return below(below(2) ? 64 : 2000);
  }
}

int main(void)
{
  int round, i;
  size_t k;
  char *p;

  for (round = 0; round < 150000; round++) {
    i = below(BLOCKS);
    if (!block[i]) {
      size_t n = any_size(), align = 16;
      switch (below(8)) {
        case 0:
          block[i] = calloc(n / 8 + 1, 8);
          for (k = 0; k < n; k += n > 4096 ? 97 : 1) if (block[i][k]) puts("calloc: not zero");
          break;
        case 1:
          align = 16UL << below(9);
          block[i] = memalign(align, n);
          break;
        default:
          block[i] = malloc(n);
      }
      if (!block[i] || (unsigned long)block[i] & (align - 1)) puts("bad address");
      size[i] = n;
      fill(i, 0);
    } else if (below(3) == 0) {
      size_t n = any_size() + 1, before = size[i];
      check(i);
      block[i] = realloc(block[i], n);
      size[i] = n < before ? n : before;
      check(i);
      size[i] = n;
      fill(i, before < n ? before : n);
    } else {
      check(i);
      free(block[i]);
      block[i] = 0;
    }
  }
  for (i = 0; i < BLOCKS; i++) if (block[i]) {
    check(i);
    free(block[i]);
  }
  /* What was freed must be used again: 40 GB in all. */
  for (i = 0; i < 40000; i++) {
    p = malloc(1000000 - i % 1000);
    if (!p) puts("no memory");
    p[i] = 1;
    free(p);
  }
  p = 0;                                /* a text that grows slowly */
  for (i = 1; i < 3000000; i += 1 + i / 1000) {
    p = realloc(p, i);
    p[i - 1] = 1;
  }
  free(p);
  printf("%d %d\n", malloc(-100UL) == 0, calloc(1UL << 40, 1UL << 40) == 0);
  printf("%d", posix_memalign((void **)&p, 4096, 100));
  printf(" %d\n", (int)((unsigned long)p & 4095));
  printf("%d\n", posix_memalign((void **)&p, 3, 100));
  puts("done");
  return 0;
}
