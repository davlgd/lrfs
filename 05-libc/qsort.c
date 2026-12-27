#include <stdlib.h>
#include <string.h>

typedef int (*comparison)(const void *, const void *);

/* The elements are often pointers: one word. */
static void copy(char *to, const char *from, size_t size)
{
  if (size == 8) *(long *)to = *(const long *)from;
  else memcpy(to, from, size);
}

/* Sorts n elements with the help of a room for half of them. Equal elements keep their
   order, which programs should not expect, but some do. */
static void merge_sort(char *a, size_t n, size_t size, comparison compare, char *room)
{
  size_t half = n / 2, i = 0, j = half, k = 0;

  if (n < 2) return;
  merge_sort(a, half, size, compare, room);
  merge_sort(a + half * size, n - half, size, compare, room);
  if (compare(a + (half - 1) * size, a + half * size) <= 0) return;
  memcpy(room, a, half * size);
  while (i < half) {
    if (j == n || compare(room + i * size, a + j * size) <= 0) {
      copy(a + k * size, room + i * size, size);
      i++;
    } else {
      copy(a + k * size, a + j * size, size);
      j++;
    }
    k++;
  }
}

static void swap(char *a, char *b, size_t size)
{
  while (size--) {
    char c = *a;
    *a++ = *b;
    *b++ = c;
  }
}

void qsort(void *base, size_t n, size_t size, comparison compare)
{
  char *a = base, *room;
  size_t gap, i, j;

  if (n < 2 || !size) return;
  room = malloc(n / 2 * size);
  if (room) {
    merge_sort(a, n, size, compare, room);
    free(room);
    return;
  }
  /* No memory: a shell sort, which needs none. */
  for (gap = n / 2; gap; gap /= 2)
    for (i = gap; i < n; i++)
      for (j = i; j >= gap && compare(a + (j - gap) * size, a + j * size) > 0; j -= gap)
        swap(a + (j - gap) * size, a + j * size, size);
}

void *bsearch(const void *key, const void *base, size_t n, size_t size, comparison compare)
{
  const char *a = base;
  while (n) {
    const char *middle = a + n / 2 * size;
    int order = compare(key, middle);
    if (order == 0) return (void *)middle;
    if (order > 0) {
      a = middle + size;
      n -= n / 2 + 1;
    } else {
      n /= 2;
    }
  }
  return 0;
}
