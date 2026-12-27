#include <stdio.h>
#include <stdlib.h>

int vasprintf(char **result, const char *format, va_list args)
{
  va_list again;
  int n;

  *result = 0;
  va_copy(again, args);
  n = vsnprintf(0, 0, format, again);
  va_end(again);
  if (n < 0) return -1;
  *result = malloc((size_t)n + 1);
  if (!*result) return -1;
  return vsnprintf(*result, (size_t)n + 1, format, args);
}

int asprintf(char **result, const char *format, ...)
{
  va_list args;
  int n;
  va_start(args, format);
  n = vasprintf(result, format, args);
  va_end(args);
  return n;
}
