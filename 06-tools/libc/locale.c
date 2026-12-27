/* The C locale, the only one. */

#include <errno.h>
#include <langinfo.h>
#include <limits.h>
#include <locale.h>
#include <string.h>

char *setlocale(int category, const char *name)
{
  if (category < LC_CTYPE || category > LC_ALL) return 0;
  /* The environment may ask for a language: programs go on in English. */
  if (name && *name && strcmp(name, "C") != 0 && strcmp(name, "POSIX") != 0) {
    errno = ENOENT;
    return 0;
  }
  return "C";
}

struct lconv *localeconv(void)
{
  static struct lconv c = {
    ".", "", "", "", "", "", "", "", "", "",
    CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX
  };
  return &c;
}

/* In the order of langinfo.h. */
char *nl_langinfo(nl_item item)
{
  static const char *const texts[] = {
    "ANSI_X3.4-1968", ".", "", "^[yY]", "^[nN]", "", "", "-",
    "%a %b %e %H:%M:%S %Y", "%m/%d/%y", "%H:%M:%S", "%I:%M:%S %p", "AM", "PM",
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday",
    "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat",
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December",
    "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
  };
  if (item < 0 || (size_t)item >= sizeof texts / sizeof *texts) return "";
  return (char *)texts[item];
}
