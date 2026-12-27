/* Dates. The local time is always UTC. */

#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "libc.h"

char *tzname[2] = { "UTC", "UTC" };
long timezone;
int daylight;

void tzset(void)
{
}

/* Division rounded down, also for negative numbers. */
static long div_down(long a, long b)
{
  return a / b - (a % b < 0);
}

/* Years are counted from March: February, with its variable length, comes last. In this
   order, the days before a month are (153 * month + 2) / 5. */
static long days_before(long year, int month)   /* since 1970, month from 0 */
{
  long y = month < 2 ? year - 1 : year;
  int m = month < 2 ? month + 10 : month - 2;
  return y * 365 + div_down(y, 4) - div_down(y, 100) + div_down(y, 400) + (153 * m + 2) / 5 - 719468;
}

struct tm *gmtime_r(const time_t *time, struct tm *tm)
{
  long days = div_down(*time, 86400);
  long rest = *time - days * 86400;
  long year, day, era;
  int month;

  /* An era has 400 years, of 146097 days, and starts on the first of March. */
  era = div_down(days + 719468, 146097);
  day = days + 719468 - era * 146097;
  year = (day - day / 1460 + day / 36524 - day / 146096) / 365;
  day -= year * 365 + year / 4 - year / 100;
  month = (5 * day + 2) / 153;
  tm->tm_mday = day - (153 * month + 2) / 5 + 1;
  month = month < 10 ? month + 2 : month - 10;
  year += era * 400 + (month < 2);
  if (year - 1900 > INT_MAX || year - 1900 < INT_MIN) {
    errno = EOVERFLOW;
    return 0;
  }
  tm->tm_year = year - 1900;
  tm->tm_mon = month;
  tm->tm_yday = days - days_before(year, 0);
  tm->tm_wday = (days % 7 + 11) % 7;    /* 1 January 1970 was a Thursday: 4 */
  tm->tm_hour = rest / 3600;
  tm->tm_min = rest / 60 % 60;
  tm->tm_sec = rest % 60;
  tm->tm_isdst = 0;
  tm->tm_gmtoff = 0;
  tm->tm_zone = "UTC";
  return tm;
}

static struct tm shared;

struct tm *gmtime(const time_t *time) { return gmtime_r(time, &shared); }
struct tm *localtime(const time_t *time) { return gmtime_r(time, &shared); }
struct tm *localtime_r(const time_t *time, struct tm *tm) { return gmtime_r(time, tm); }

char *asctime_r(const struct tm *tm, char *to)
{
  static const char names[] = "SunMonTueWedThuFriSatJanFebMarAprMayJunJulAugSepOctNovDec";
  int day = tm->tm_wday, month = tm->tm_mon;
  sprintf(to, "%.3s %.3s%3d %.2d:%.2d:%.2d %ld\n",
          day < 0 || day > 6 ? "???" : names + day * 3,
          month < 0 || month > 11 ? "???" : names + 21 + month * 3,
          tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec, 1900L + tm->tm_year);
  return to;
}

char *asctime(const struct tm *tm)
{
  static char text[80];
  return asctime_r(tm, text);
}

char *ctime_r(const time_t *time, char *to)
{
  struct tm tm;
  return gmtime_r(time, &tm) ? asctime_r(&tm, to) : 0;
}

char *ctime(const time_t *time)
{
  struct tm *tm = gmtime(time);
  return tm ? asctime(tm) : 0;
}

/* Any field can be out of its range: 32 January is 1 February. */
time_t timegm(struct tm *tm)
{
  long year = 1900L + tm->tm_year + div_down(tm->tm_mon, 12);
  int month = tm->tm_mon - div_down(tm->tm_mon, 12) * 12;
  time_t t = (days_before(year, month) + tm->tm_mday - 1) * 86400
    + tm->tm_hour * 3600L + tm->tm_min * 60L + tm->tm_sec;
  struct tm copy;

  if (!gmtime_r(&t, &copy)) return -1;
  *tm = copy;
  return t;
}
