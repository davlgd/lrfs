#!/bin/bash
# Compares unpack with GNU tar: unpack.sh UNPACK ARCHIVE...
# The same names, kinds, modes, times, links and contents. The times of directories are
# compared with the archive: tar leaves the current time on some of them. Those that are
# not in the archive have no time to compare.
set -euo pipefail
[ $# -gt 1 ] || { echo "usage: unpack.sh UNPACK ARCHIVE..."; exit 1; }
unpack=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); shift
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

list() {
  (cd "$1" && find . -mindepth 1 -printf '%P %y %m %T@ %n %l ' \( -type f -printf '%s' -o -true \) -printf '\n' | LC_ALL=C sort)
}
for archive in "$@"; do
  rm -rf "$tmp/ours" "$tmp/theirs"
  mkdir "$tmp/theirs"
  start=$(date +%s%N)
  "$unpack" "$archive" "$tmp/ours"
  end=$(date +%s%N)
  tar -x -p --no-same-owner -f "$archive" -C "$tmp/theirs"
  list "$tmp/ours" > "$tmp/ours.txt"
  list "$tmp/theirs" > "$tmp/theirs.txt"
  python3 -I - "$archive" "$tmp/ours.txt" "$tmp/theirs.txt" <<'END'
import sys, tarfile
def when(m):
    seconds, _, rest = m.pax_headers.get('mtime', str(int(m.mtime))).partition('.')
    return seconds + '.' + rest.ljust(10, '0')
times = {m.name.rstrip('/').removeprefix('./'): when(m) for m in tarfile.open(sys.argv[1]) if m.isdir()}
for path in sys.argv[2:]:
    lines = []
    for line in open(path):
        name, kind, mode, time, rest = line.split(' ', 4)
        if kind == 'd' and (path == sys.argv[3] or name not in times): time = times.get(name, 'unknown')
        lines.append(' '.join((name, kind, mode, time, rest)))
    open(path, 'w').writelines(lines)
END
  cmp "$tmp/ours.txt" "$tmp/theirs.txt" || { diff "$tmp/ours.txt" "$tmp/theirs.txt" | head -10; exit 1; }
  diff -r --no-dereference "$tmp/ours" "$tmp/theirs"
  [ -s "$tmp/ours.txt" ]
  echo "$(basename "$archive"): $(wc -l < "$tmp/ours.txt") files as with tar, $(((end - start) / 1000000)) ms"
done
