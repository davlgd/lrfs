#!/bin/bash
# Tests our library, in 05-libc and 06-tools/libc: libc.sh TOOLS, where TOOLS is the /tools
# directory that 06-tools/build made.
# glibc is the witness: each program of tests/libc is built with glibc, with our library
# compiled by gcc, and with the one of TOOLS, and must always print the same thing.
set -eu
tools=$(cd "$1" && pwd)
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
libc=$tmp/libc
cp -r 05-libc "$libc"
cp -r 06-tools/libc/. "$libc"

# Our library, by gcc
gcc="gcc -std=gnu89 -O1 -fno-builtin -fno-stack-protector -fno-pie -nostdinc"
gcc="$gcc -isystem $(gcc -print-file-name=include) -isystem $libc/include"
by_gcc() { $gcc -no-pie -nostdlib -static -o "$@" "$tmp"/crt?.o -Wl,--start-group "$tmp/libc.a" -lgcc -Wl,--end-group; }
sources=()
for source in "$libc"/*.[cS]; do
  name=$(basename "$source")
  [ "$name" = arch-c.c ] && continue
  grep -qw "$name" 05-libc/library 06-tools/libc/build ||
    { echo "$name is not compiled"; exit 1; }
  sources+=("$source")
done
(cd "$tmp" && printf '%s\n' "${sources[@]}" | xargs -P 2 -n 16 $gcc -Wall -Wextra -Wno-sign-compare -Wno-long-long -Werror -c)
ar rcs "$tmp/libc.a" $(ls "$tmp"/*.o | grep -v '/crt.\.o$')

# Our library and our tcc, not in their final place
tcc="$tools/bin/tcc -B$tools/lib/tcc -nostdinc -I$tools/lib/tcc/include -I$tools/include"
by_tcc() { local out=$1; shift; $tcc -w -nostdlib -o "$out" "$tools"/lib/crt[1i].o "$@" "$tools/lib/libc.a" "$tools/lib/crtn.o"; }

# ---- Headers: each one alone, twice, for C and C++; then all that they declare exists ----
(cd "$libc/include" && find . -name '*.h' | sed 's,^./,,' | LC_ALL=C sort) > "$tmp/headers"
strict="-nostdinc -isystem $(gcc -print-file-name=include) -I$libc/include -Wall -Wno-long-long -Werror -fsyntax-only"
while read -r header; do
  printf '#include <%s>\n#include <%s>\nint x;\n' "$header" "$header" > "$tmp/one.c"
  cp "$tmp/one.c" "$tmp/one.cc"
  gcc $strict -std=c89 -pedantic -Wextra -Wstrict-prototypes "$tmp/one.c"
  g++ $strict -std=gnu++98 "$tmp/one.cc"
  $tcc -c -o "$tmp/one.obj" "$tmp/one.c"
done < "$tmp/headers"
sed 's/.*/#include <&>/' "$tmp/headers" > "$tmp/all.c"
$gcc -aux-info "$tmp/declared" -fsyntax-only "$tmp/all.c"
perl -ne 'print "$1\n" if /\*\/ extern .*?(\w+) \((?!\*)/ && !/__builtin/' "$tmp/declared" | LC_ALL=C sort -u > "$tmp/names"
{ echo 'void *all[] = {'; sed 's/.*/(void *)&,/' "$tmp/names"; echo '0 }; int main(void) { return !all[0]; }'; } >> "$tmp/all.c"
by_gcc "$tmp/all" -w "$tmp/all.c"
"$tmp/all"
echo "headers: $(wc -l < "$tmp/headers"), and the $(wc -l < "$tmp/names") functions that they declare exist"

# ---- Programs ----
# The functions that no program calls: only these, and all of these.
cat > "$tmp/exceptions" <<'END'
__freadahead    not in glibc: gnulib asks for it
__fseterr       not in glibc: gnulib asks for it
stime           glibc does not link it any more
sync            waits for all the disks of the machine
END
programs="compiler strings numbers format functions maths rounding memory dates streams"
programs="$programs directories patterns processes system"
for name in $programs; do $gcc -w -c -o "$tmp/$name.obj" "tests/libc/$name.c"; done
nm -u "$tmp"/*.obj | sed -n 's/^ *U //p' | LC_ALL=C sort -u > "$tmp/called"
LC_ALL=C comm -23 "$tmp/names" "$tmp/called" > "$tmp/uncalled"
if ! cut -d' ' -f1 "$tmp/exceptions" | diff - "$tmp/uncalled" > "$tmp/difference"; then
  echo "functions that no test calls (>), or that one does call (<):"
  grep '^[<>]' "$tmp/difference"
  exit 1
fi
echo "every function is called by a test, except $(wc -l < "$tmp/exceptions")"

try() {
  local name=$1 kind
  # glibc advises against some of the functions, each time that they are linked
  gcc -std=gnu89 -D_GNU_SOURCE -O1 -w -fno-builtin -o "$tmp/$name.glibc" "tests/libc/$name.c" -lm 2> "$tmp/advice" ||
    { cat "$tmp/advice"; exit 1; }
  by_gcc "$tmp/$name.gcc" -w "tests/libc/$name.c"
  by_tcc "$tmp/$name.tcc" "tests/libc/$name.c"
  for kind in glibc gcc tcc; do
    mkdir "$tmp/$name-$kind"
    (cd "$tmp/$name-$kind"; status=0
     env -i HOME=/ PATH=/bin:/usr/bin timeout 60 "../$name.$kind" > "../$name.$kind.txt" 2>&1 || status=$?
     echo "status $status" >> "../$name.$kind.txt")
  done
  for kind in gcc tcc; do
    if [ "$name" = maths ]; then
      "$tmp/near" "$tmp/$name.$kind.txt" "$tmp/$name.glibc.txt"
    else
      diff -a "$tmp/$name.glibc.txt" "$tmp/$name.$kind.txt" | head -20
      cmp "$tmp/$name.glibc.txt" "$tmp/$name.$kind.txt"
    fi
  done
  echo "$name: same results as glibc ($(wc -l < "$tmp/$name.tcc.txt") lines)"
}
gcc -std=gnu89 -w -O1 -o "$tmp/near" tests/libc/near.c -lm
for name in $programs; do try "$name"; done

# ---- tcc: the programs that show the mistakes corrected in 05-libc, against gcc ----
for program in tests/tcc/*.c; do
  name=$(basename "$program" .c)
  for kind in gcc tcc; do
    case $kind in
      gcc) by_gcc "$tmp/program" -w -std=gnu17 -O0 -fwrapv "$program" ;;
      tcc) by_tcc "$tmp/program" "$program" ;;
    esac
    status=0
    timeout 60 "$tmp/program" > "$tmp/program.$kind" || status=$?
    echo "status $status" >> "$tmp/program.$kind"
  done
  diff -a "$tmp/program.gcc" "$tmp/program.tcc" | head -20
  cmp "$tmp/program.gcc" "$tmp/program.tcc"
  echo "tcc, $name: same results as gcc ($(wc -l < "$tmp/program.tcc") lines)"
done
echo 'static int n = "abc"[2];' > "$tmp/refused.c"
if $tcc -c -o "$tmp/refused.o" "$tmp/refused.c" 2> /dev/null; then echo "tcc: not refused"; exit 1; fi
# As if the disk were full, after 4 KB.
echo 'int main(void) { return 0; } int table[4096] = {1};' > "$tmp/large.c"
$tcc -c -o "$tmp/large.o" "$tmp/large.c"
"$tools/bin/tcc" -ar rcs "$tmp/large.a" "$tmp/large.o"
for write in "$tcc -c -o $tmp/cut.o $tmp/large.c" \
    "$tools/bin/tcc -ar rcs $tmp/cut.a $tmp/large.o"; do
  if (trap '' XFSZ; ulimit -f 4; $write) 2> /dev/null; then echo "tcc: cut file"; exit 1; fi
done
echo "tcc: it stops on an error, and when the disk is full"

if [ "$(id -u)" = 0 ]; then
  by_gcc "$tmp/users.gcc" -w tests/libc/users.c
  by_tcc "$tmp/users.tcc" tests/libc/users.c
  mkdir -p "$tmp/root/etc"
  echo "root:x:0:0:A long enough name for the superuser of this small root:/the/home/of/root:/bin/sh" > "$tmp/root/etc/passwd"
  for kind in gcc tcc; do
    cp "$tmp/users.$kind" "$tmp/root/users"
    chroot "$tmp/root" /users > "$tmp/users.txt"
    printf '/the/home/of/root\n/\n/the/home/of/root\n0\n' | cmp - "$tmp/users.txt"
  done
  echo "users: right"
else
  echo "users: not tried, it needs root"
fi

# ---- tcc: what it writes in object files ----
readelf -SW "$tools/lib/crti.o" | grep -q '\.fini .* AX ' || { echo ".fini is not executable"; exit 1; }

# ---- tcc: random programs, always the same ones, against gcc ----
PROGRAMS=150 python3 -I tests/libc/fuzz.py "$tools"
