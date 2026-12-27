/* The same as in ctype.c, as the tables that libstdc++ reads. */

#include <ctype.h>

static unsigned short kinds[384];
static int lower[384], upper[384];
static const unsigned short *kinds_at_zero;
static const int *lower_at_zero = lower + 128;
static const int *upper_at_zero = upper + 128;

static void fill(void)
{
  int c;

  for (c = -128; c < 256; c++) {
    unsigned short k = 0;
    if (isupper(c)) k |= _ISupper;
    if (islower(c)) k |= _ISlower;
    if (isalpha(c)) k |= _ISalpha;
    if (isdigit(c)) k |= _ISdigit;
    if (isxdigit(c)) k |= _ISxdigit;
    if (isspace(c)) k |= _ISspace;
    if (isprint(c)) k |= _ISprint;
    if (isgraph(c)) k |= _ISgraph;
    if (isblank(c)) k |= _ISblank;
    if (iscntrl(c)) k |= _IScntrl;
    if (ispunct(c)) k |= _ISpunct;
    if (isalnum(c)) k |= _ISalnum;
    kinds[c + 128] = k;
    lower[c + 128] = c < -1 ? c + 256 : tolower(c);
    upper[c + 128] = c < -1 ? c + 256 : toupper(c);
  }
  kinds_at_zero = kinds + 128;
}

const unsigned short **__ctype_b_loc(void)
{
  if (!kinds_at_zero) fill();
  return &kinds_at_zero;
}

const int **__ctype_tolower_loc(void)
{
  if (!kinds_at_zero) fill();
  return &lower_at_zero;
}

const int **__ctype_toupper_loc(void)
{
  if (!kinds_at_zero) fill();
  return &upper_at_zero;
}
