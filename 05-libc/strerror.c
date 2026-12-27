/* Messages for errors: the ones that programs of this system can meet. */

#include <errno.h>
#include <stdio.h>
#include <string.h>

static const char *const first[] = {
  "Success",
  "Operation not permitted",
  "No such file or directory",
  "No such process",
  "Interrupted system call",
  "Input/output error",
  "No such device or address",
  "Argument list too long",
  "Exec format error",
  "Bad file descriptor",
  "No child processes",
  "Resource temporarily unavailable",
  "Cannot allocate memory",
  "Permission denied",
  "Bad address",
  "Block device required",
  "Device or resource busy",
  "File exists",
  "Invalid cross-device link",
  "No such device",
  "Not a directory",
  "Is a directory",
  "Invalid argument",
  "Too many open files in system",
  "Too many open files",
  "Inappropriate ioctl for device",
  "Text file busy",
  "File too large",
  "No space left on device",
  "Illegal seek",
  "Read-only file system",
  "Too many links",
  "Broken pipe",
  "Numerical argument out of domain",
  "Numerical result out of range",
  "Resource deadlock avoided",
  "File name too long",
  "No locks available",
  "Function not implemented",
  "Directory not empty",
  "Too many levels of symbolic links",
};

static const struct {
  int number;
  const char *message;
} others[] = {
  { ENOMSG, "No message of desired type" },
  { EIDRM, "Identifier removed" },
  { EPROTO, "Protocol error" },
  { EBADMSG, "Bad message" },
  { EOVERFLOW, "Value too large for defined data type" },
  { EILSEQ, "Invalid or incomplete multibyte or wide character" },
  { ENOTSOCK, "Socket operation on non-socket" },
  { EOPNOTSUPP, "Operation not supported" },
  { EADDRINUSE, "Address already in use" },
  { ECONNRESET, "Connection reset by peer" },
  { ECONNREFUSED, "Connection refused" },
  { ENOTCONN, "Transport endpoint is not connected" },
  { ETIMEDOUT, "Connection timed out" },
  { ESTALE, "Stale file handle" },
  { EDQUOT, "Disk quota exceeded" },
  { ECANCELED, "Operation canceled" },
  { EALREADY, "Operation already in progress" },
  { EINPROGRESS, "Operation now in progress" },
  { EISCONN, "Transport endpoint is already connected" },
  { ENETUNREACH, "Network is unreachable" },
  { EHOSTUNREACH, "No route to host" },
  { EUSERS, "Too many users" },
  { ENODATA, "No data available" },
  { ETIME, "Timer expired" },
  { EREMOTEIO, "Remote I/O error" },
  { ENOMEDIUM, "No medium found" },
  { EMEDIUMTYPE, "Wrong medium type" },
};

char *strerror(int number)
{
  static char unknown[40];
  size_t i;

  if (number >= 0 && (size_t)number < sizeof first / sizeof *first) return (char *)first[number];
  for (i = 0; i < sizeof others / sizeof *others; i++)
    if (others[i].number == number) return (char *)others[i].message;
  sprintf(unknown, "Unknown error %d", number);
  return unknown;
}

/* The one of GNU, which returns the message. */
char *strerror_r(int number, char *buffer, size_t size)
{
  if (size) {
    buffer[0] = 0;
    strncat(buffer, strerror(number), size - 1);
  }
  return buffer;
}

void perror(const char *s)
{
  const char *message = strerror(errno);
  if (s && *s) fprintf(stderr, "%s: %s\n", s, message);
  else fprintf(stderr, "%s\n", message);
}
