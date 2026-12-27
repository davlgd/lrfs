/* The same numbers with every libc. */
static unsigned long seed = 42;

static unsigned long number(void)
{
  unsigned long n = seed += 0x9e3779b97f4a7c15UL;
  n = (n ^ n >> 30) * 0xbf58476d1ce4e5b9UL;
  n = (n ^ n >> 27) * 0x94d049bb133111ebUL;
  return n ^ n >> 31;
}

static unsigned long below(unsigned long n)
{
  return number() % n;
}

/* Of any length, as likely short as long. */
static unsigned long any_number(void)
{
  unsigned long n = number();
  return n >> below(64);
}
