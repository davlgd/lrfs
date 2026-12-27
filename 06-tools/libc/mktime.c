#include <time.h>

time_t mktime(struct tm *tm)
{
  return timegm(tm);
}
