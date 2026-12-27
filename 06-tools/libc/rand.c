/* Numbers that look random. All programs get the same ones for the same start. */

#include <stdlib.h>

static unsigned long state = 1;

static unsigned long next(unsigned long *s)
{
  unsigned long n = *s += 0x9e3779b97f4a7c15UL;
  n = (n ^ n >> 30) * 0xbf58476d1ce4e5b9UL;
  n = (n ^ n >> 27) * 0x94d049bb133111ebUL;
  return n ^ n >> 31;
}

long random(void) { return next(&state) >> 33; }
void srandom(unsigned int seed) { state = seed; }
int rand(void) { return random(); }
void srand(unsigned int seed) { srandom(seed); }

int rand_r(unsigned int *seed)
{
  unsigned long s = *seed;
  int r = next(&s) >> 33;
  *seed = s;
  return r;
}

/* The state only needs 8 of the bytes that the program gives. */
static char *current = (char *)&state;

char *initstate(unsigned int seed, char *room, size_t size)
{
  char *old = setstate(current);
  if (size < 8) return 0;
  setstate(room);
  state = seed;
  return old;
}

char *setstate(char *room)
{
  char *old = current;
  int i;
  if (old != (char *)&state) for (i = 0; i < 8; i++) old[i] = ((char *)&state)[i];
  if (room != (char *)&state) for (i = 0; i < 8; i++) ((char *)&state)[i] = room[i];
  current = room;
  return old;
}
