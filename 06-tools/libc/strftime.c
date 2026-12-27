#include <langinfo.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* The ISO 8601 week: the first one of a year has its first Thursday. Gives the year. */
static long iso_week(const struct tm *tm, int *week)
{
  long year = 1900L + tm->tm_year;
  int thursday = tm->tm_yday - (tm->tm_wday + 6) % 7 + 3;       /* of the same week */
  int length;

  if (thursday < 0) {
    year--;
    thursday += 365 + (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
  } else {
    length = 365 + (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
    if (thursday >= length) {
      year++;
      thursday -= length;
    }
  }
  *week = thursday / 7 + 1;
  return year;
}

static const char *name(int first, int n, int count)
{
  return n < 0 || n >= count ? "?" : nl_langinfo(first + n);
}

size_t strftime(char *to, size_t size, const char *format, const struct tm *tm)
{
  size_t n = 0;

  for (; *format; format++) {
    char text[64], flag = 0, pad = '0';
    const char *s = text, *sub = 0;
    int width = 0, week, hour12 = tm->tm_hour % 12 ? tm->tm_hour % 12 : 12;
    long value = 0;
    size_t length;

    if (*format != '%') {
      if (n + 1 >= size) return 0;
      to[n++] = *format;
      continue;
    }
    format++;
    /* flags of GNU: no padding, spaces, zeros, upper case */
    while (*format && strchr("-_0^#", *format)) flag = *format++;
    while (*format == 'E' || *format == 'O') format++;
    *text = 0;
    switch (*format) {
      case 'a': s = name(ABDAY_1, tm->tm_wday, 7); break;
      case 'A': s = name(DAY_1, tm->tm_wday, 7); break;
      case 'b': case 'h': s = name(ABMON_1, tm->tm_mon, 12); break;
      case 'B': s = name(MON_1, tm->tm_mon, 12); break;
      case 'c': sub = "%a %b %e %H:%M:%S %Y"; break;
      case 'C':
        value = 1900L + tm->tm_year;
        value = value / 100 - (value % 100 < 0);
        width = 2;
        break;
      case 'd': value = tm->tm_mday; width = 2; break;
      case 'D': case 'x': sub = "%m/%d/%y"; break;
      case 'e': value = tm->tm_mday; width = 2; pad = ' '; break;
      case 'F': sub = "%Y-%m-%d"; break;
      case 'g': value = (iso_week(tm, &week) % 100 + 100) % 100; width = 2; break;
      case 'G': value = iso_week(tm, &week); width = 1; break;
      case 'H': value = tm->tm_hour; width = 2; break;
      case 'I': value = hour12; width = 2; break;
      case 'j': value = tm->tm_yday + 1; width = 3; break;
      case 'k': value = tm->tm_hour; width = 2; pad = ' '; break;
      case 'l': value = hour12; width = 2; pad = ' '; break;
      case 'm': value = tm->tm_mon + 1; width = 2; break;
      case 'M': value = tm->tm_min; width = 2; break;
      case 'n': s = "\n"; break;
      case 'p': s = tm->tm_hour < 12 ? "AM" : "PM"; break;
      case 'P': s = tm->tm_hour < 12 ? "am" : "pm"; break;
      case 'r': sub = "%I:%M:%S %p"; break;
      case 'R': sub = "%H:%M"; break;
      case 's': { struct tm copy = *tm; value = mktime(&copy); width = 1; break; }
      case 'S': value = tm->tm_sec; width = 2; break;
      case 't': s = "\t"; break;
      case 'T': case 'X': sub = "%H:%M:%S"; break;
      case 'u': value = tm->tm_wday ? tm->tm_wday : 7; width = 1; break;
      case 'U': value = (tm->tm_yday + 7 - tm->tm_wday) / 7; width = 2; break;
      case 'V': iso_week(tm, &week); value = week; width = 2; break;
      case 'w': value = tm->tm_wday; width = 1; break;
      case 'W': value = (tm->tm_yday + 7 - (tm->tm_wday + 6) % 7) / 7; width = 2; break;
      case 'y': value = ((1900L + tm->tm_year) % 100 + 100) % 100; width = 2; break;
      case 'Y': value = 1900L + tm->tm_year; width = 1; break;
      case 'z': s = "+0000"; break;
      case 'Z': s = "UTC"; break;
      case '%': s = "%"; break;
      case 0: format--; s = "%"; break;
      default: text[0] = '%'; text[1] = *format; text[2] = 0;
    }
    if (sub) {
      length = strftime(to + n, size - n, sub, tm);
      if (!length) return 0;
    } else {
      if (width) {
        if (flag == '_') pad = ' ';
        if (flag == '0') pad = '0';
        if (flag == '-') width = 1;
        sprintf(text, pad == ' ' ? "%*ld" : "%0*ld", width, value);
      }
      length = strlen(s);
      if (n + length >= size) return 0;
      memcpy(to + n, s, length);
    }
    if (flag == '^') {
      size_t i;
      for (i = n; i < n + length; i++) if (to[i] >= 'a' && to[i] <= 'z') to[i] -= 32;
    }
    n += length;
  }
  if (n >= size) return 0;
  to[n] = 0;
  return n;
}
