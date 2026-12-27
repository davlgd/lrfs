/* replace FILE OLD NEW: changes a text that must be in FILE exactly once. This is how
   we repair the sources of others while there is no patch program. */

#include "system.h"

static char text[8388608];

int main(int argc, char **argv)
{
  long file, size = 0, old, n, i, place = -1;

  program = "replace";
  if (argc != 4 || !argv[2][0]) fail("usage", "replace FILE OLD NEW");
  file = call(OPEN, (long)argv[1], 0, 0);
  if (file < 0) fail(argv[1], "cannot read");
  while ((n = read_some(file, text + size, sizeof text - size, argv[1])) != 0) size += n;
  if (size == sizeof text) fail(argv[1], "too big");
  call(CLOSE, file, 0, 0);

  old = length(argv[2]);
  for (i = 0; i + old <= size; i++) {
    for (n = 0; n < old && text[i + n] == argv[2][n]; n++);
    if (n < old) continue;
    if (place >= 0) fail(argv[1], "the text is there several times");
    place = i;
  }
  if (place < 0) fail(argv[1], "the text is not there");

  file = call(OPEN, (long)argv[1], 0x201, 0);              /* write only, empty it */
  if (file < 0) fail(argv[1], "cannot write");
  write_all(file, text, place, argv[1]);
  write_all(file, argv[3], length(argv[3]), argv[1]);
  write_all(file, text + place + old, size - place - old, argv[1]);
  if (call(CLOSE, file, 0, 0) < 0) fail(argv[1], "cannot write");
  return 0;
}
