#!/bin/bash
# The strongest test of 04-c/c.c: c-tcc.sh DIRECTORY SOURCES, with the tools of the first
# steps, and where tcc.tar is. Needs to be root, for chroot.
#
# In an empty file system, 05-libc/build makes tcc with c, then twice with itself. In
# another one, the first tcc is made by gcc instead. A mistake of c in tcc would change
# what this tcc writes: all the files of /tools must be the same in the end.
set -eu
tools=$(cd "$1" && pwd)
sources=$(cd "$2" && pwd)
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

prepare() {
  mkdir -p "$1/tools/bin" "$1/src" "$1/dist" "$1/build"
  cp "$tools/cc" "$1/tools/bin/cc"
  cp "$sources/tcc.tar" "$1/dist/"
  cp -r 04-c 05-libc "$1/src/"
}
build() {
  chroot "$1" /tools/bin/cc /tools/bin/run /src/04-c/run.c
  chroot "$1" /tools/bin/run /src/04-c/build
  chroot "$1" /tools/bin/run /src/05-libc/build
  cmp "$1/build/tcc-2" "$1/build/tcc-3"
  cmp "$1/build/tcc-3" "$1/tools/bin/tcc"
}

prepare "$tmp/ours"
build "$tmp/ours"
echo "tcc made by c works, and gives the same tcc twice: $(sha256sum < "$tmp/ours/tools/bin/tcc" | cut -c1-64)"

prepare "$tmp/theirs"
gcc -w -O1 -static -o "$tmp/theirs/build/witness" -DONE_SOURCE=1 -I 05-libc/tcc "$tmp/ours/build/tcc/tcc.c" -lm -ldl 2> /dev/null
python3 - "$tmp/theirs/src/05-libc/build" <<'END'
import re, sys
text = open(sys.argv[1]).read()
new, count = re.subn(r'(?m)^/tools/bin/c -o /tools/bin/tcc (.*\\\n)*.*\n', '/tools/bin/copy /build/witness /tools/bin/tcc\n', text)
assert count == 1
open(sys.argv[1], 'w').write(new)
END
build "$tmp/theirs"
diff -r "$tmp/ours/tools" "$tmp/theirs/tools"
echo "starting from a tcc made by gcc: the same $(find "$tmp/ours/tools" -type f | wc -l) files in /tools"

# Two builds give the same files.
prepare "$tmp/again"
build "$tmp/again"
diff -r "$tmp/ours/tools" "$tmp/again/tools"
echo "a second build: the same files"
