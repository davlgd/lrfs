/* Dates, over a wide range. The local time is UTC. */
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "random.h"

int main(void)
{
  static const char kinds[] = "aAbBcCdDeFgGhHIjklmMnpPrRsStTuUVwWxXyYzZ%";
  char text[300], format[8];
  int i, j;

  for (i = 0; i < 40000; i++) {
    time_t t = number() >> 1;
    struct tm tm, other;
    t >>= below(4) ? 30 : below(10) + 8;
    if (below(2)) t = -t;
    if (i < 1000) t = i * 86399L * 200;
    if (!gmtime_r(&t, &tm)) {
      puts("no date");
      continue;
    }
    printf("%ld %d %d %d %d %d %d %d %d %d", t, tm.tm_year, tm.tm_mon, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, tm.tm_wday, tm.tm_yday, tm.tm_isdst);
    other = tm;
    if (timegm(&other) != t) puts(" timegm: another time");
    if (tm.tm_year < 8000 && tm.tm_year > -900) printf(" %s", asctime(&tm));
    other = tm;
    other.tm_mon += (int)below(100) - 50;
    other.tm_mday += (int)below(1000) - 500;
    other.tm_hour += (int)below(100) - 50;
    other.tm_min += (int)below(1000) - 500;
    other.tm_sec += (int)below(100000) - 50000;
    if (tm.tm_year < 1000000 && tm.tm_year > -1000000) {
      t = mktime(&other);
      printf(" %ld %d %d %d %d", t, other.tm_year, other.tm_mon, other.tm_mday, other.tm_wday);
    }
    j = below(sizeof kinds - 1);
    sprintf(format, "%%%s%c", below(4) ? "" : below(2) ? "-" : "_", kinds[j]);
    if (kinds[j] == 'Z') tm.tm_zone = "UTC";
    if (strchr("yCgGYF", kinds[j]) && tm.tm_year < -900) continue;
    if (strchr("ntaAbBhcDFrRTxXzZpP%", kinds[j])) sprintf(format, "%%%c", kinds[j]);
    if (tm.tm_year > 8000 || tm.tm_year < -900) continue;
    text[0] = 0;
    j = strftime(text, sizeof text, format, &tm);
    printf(" %s %d %s\n", format, j, text);
  }
  /* Weeks, around the first of January: 1801, 1901, 2001, 2101 and 2201 follow the last year of
     a century. */
  for (i = 1790; i < 2210; i++) for (j = -4; j < 5; j++) {
    struct tm tm;
    memset(&tm, 0, sizeof tm);
    tm.tm_year = i - 1900;
    tm.tm_mday = 1 + j;
    timegm(&tm);
    strftime(text, sizeof text, "%F %a %j %G-%V %g %u %w %U %W", &tm);
    puts(text);
  }
  {
    struct tm tm;
    time_t t = 1234567890;
    tm = *gmtime(&t);
    for (i = 0; i < 40; i++) {
      memset(text, 0, 40);
      j = strftime(text, i, "%A %d %B %Y %T", &tm);
      printf("%d %s\n", j, j ? text : "");
    }
    printf("%s", ctime(&t));
    printf("%.0f\n", difftime(5, 3));
  }
  return 0;
}
