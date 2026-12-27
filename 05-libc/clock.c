/* The time now. */

#include <sys/time.h>
#include <time.h>
#include "libc.h"

int clock_gettime(clockid_t clock, struct timespec *t) { return CALL2(clock_gettime, clock, t); }
int clock_settime(clockid_t clock, const struct timespec *t) { return CALL2(clock_settime, clock, t); }
int clock_getres(clockid_t clock, struct timespec *t) { return CALL2(clock_getres, clock, t); }

int gettimeofday(struct timeval *t, struct timezone *zone) { return CALL2(gettimeofday, t, zone); }
int settimeofday(const struct timeval *t, const struct timezone *zone) { return CALL2(settimeofday, t, zone); }

time_t time(time_t *to)
{
  struct timespec t;
  clock_gettime(CLOCK_REALTIME, &t);
  if (to) *to = t.tv_sec;
  return t.tv_sec;
}

int stime(const time_t *to)
{
  struct timespec t;
  t.tv_sec = *to;
  t.tv_nsec = 0;
  return clock_settime(CLOCK_REALTIME, &t);
}

clock_t clock(void)
{
  struct timespec t;
  if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t) < 0) return -1;
  return t.tv_sec * CLOCKS_PER_SEC + t.tv_nsec / 1000;
}

double difftime(time_t a, time_t b)
{
  return a - b;
}
