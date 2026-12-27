# Applies the corrections of bash, which are in the "context" format: BusyBox does not read it, and
# its patch may correct another place that looks the same. Here, the old lines must be exactly once
# in the file. Each hunk has the old lines, then the new ones. When one side is empty, it only has
# the lines that the other side shows as unchanged.
function fail(message) {
  print FILENAME ": line " NR ": " message > "/dev/stderr"
  failed = 1; exit 1
}
function load(name,    status, line) {
  file = name; total = 0
  while ((status = (getline line < file)) > 0) lines[++total] = line
  close(file)
  if (status < 0 || !total) fail("cannot read " file)
}
function save(    i) {
  if (file == "") return
  printf "" > file
  for (i = 1; i <= total; i++) print lines[i] > file
  close(file)
  file = ""
}
function begin(side, range,    part) {
  if (split(range, part, ",") == 1) part[2] = part[1]
  size[side] = part[2] - part[1] + 1; count[side] = 0
}
function finish(    side, other, i, at, found, place, more) {
  if (!open) return
  if (open != 2) fail("the new lines of a hunk are missing")
  for (side = 1; side <= 2; side++) {
    other = 3 - side
    if (!count[side])
      for (i = 1; i <= count[other]; i++)
        if (kind[other, i] == " ") text[side, ++count[side]] = text[other, i]
    if (count[side] != size[side]) fail("a hunk does not have the right number of lines")
  }
  for (at = 0; at <= total - count[1]; at++) {
    for (i = 1; i <= count[1] && lines[at + i] "" == text[1, i] ""; i++);
    if (i > count[1]) { found++; place = at }
  }
  if (found != 1) fail("the old lines are " found + 0 " times in " file)
  more = count[2] - count[1]
  if (more > 0) for (i = total; i > place + count[1]; i--) lines[i + more] = lines[i]
  if (more < 0) for (i = place + count[1] + 1; i <= total; i++) lines[i + more] = lines[i]
  for (i = 1; i <= count[2]; i++) lines[place + i] = text[2, i]
  total += more; open = 0; hunks++
}
/^\*\*\* [0-9,]+ \*\*\*\*$/ { finish(); open = 1; begin(1, $2); next }
/^--- [0-9,]+ ----$/ && open == 1 { open = 2; begin(2, $2); next }
# An empty line at the end of a hunk may have lost the two spaces that all the lines start with.
open && count[open] < size[open] && (/^[ !+-] / || $0 == "" && count[open]) {
  kind[open, ++count[open]] = $0 == "" ? " " : substr($0, 1, 1)
  text[open, count[open]] = substr($0, 3); next
}
/^\\ / { fail("a file without a newline at its end") }
{ finish() }
/^--- [^0-9]/ { save(); load($2) }
END { if (!failed) { finish(); save(); if (!hunks) fail("no correction") } }
