#!/bin/bash
# Tests 04-c/c.c: c.sh DIRECTORY, where the tools of the first steps are. gcc is the
# witness: for each program, the same output and the same exit status.
set -eu
tools=$(cd "$1" && pwd)
cd "$(dirname "$0")/c"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

"$tools/cc" "$tmp/c" ../../04-c/c.c
gcc -w -fwrapv -O1 -o "$tmp/reference" ../../04-c/c.c
library="lib.c ../../05-libc/arch-c.c"
includes="-I include -I ../../04-c/include -I ../../05-libc/include"

# Both must always give the same bytes.
compile() {
  "$tmp/c" -o "$tmp/ours" "$@"
  "$tmp/reference" -o "$tmp/again" "$@"
  cmp "$tmp/ours" "$tmp/again"
}

for source in [!l]*.c; do
  others=
  case $source in unit2.c | undefined.c) continue;; unit1.c) others=unit2.c;; esac
  options="-D FROM_COMMAND=3 -D COMMAND_TEXT=xy==12"
  compile $includes $options "$source" $others $library
  # c computes with long doubles, then rounds: gcc does the same with the x87 only
  case $source in reals.c) options="$options -mfpmath=387 -fexcess-precision=standard";; esac
  for level in -O0 -O2; do
    gcc -w -fwrapv -fno-strict-aliasing -fno-builtin $level -I include $options -o "$tmp/theirs" "$source" $others
    status=0; timeout 20 "$tmp/ours" > "$tmp/ours.txt" || status=$?
    expected=0; "$tmp/theirs" > "$tmp/theirs.txt" || expected=$?
    [ "$status" = "$expected" ] || { echo "$source: status $status, expected $expected"; exit 1; }
    cmp "$tmp/ours.txt" "$tmp/theirs.txt" || { diff "$tmp/ours.txt" "$tmp/theirs.txt" | head -20; exit 1; }
    [ -s "$tmp/ours.txt" ]
  done
  echo "$source: same results as gcc ($(wc -l < "$tmp/ours.txt") lines)"
done

# Wrong or unsupported programs: errors.txt gives the line, the message and the program,
# where @ is a line end. No program must be written.
count=0
wrong=0
while IFS='|' read -r message program; do
  printf '%s\n' "$program" | tr '@' '\n' > "$tmp/bad.c"
  for compiler in c reference; do
    rm -f "$tmp/bad"
    status=0; "$tmp/$compiler" -o "$tmp/bad" $includes "$tmp/bad.c" $library 2> "$tmp/$compiler.txt" || status=$?
    if [ "$status" != 1 ] || [ -e "$tmp/bad" ] || [ "$(cat "$tmp/$compiler.txt")" != "c: $tmp/bad.c:$message" ]; then
      echo "$compiler, status $status: $(cat "$tmp/$compiler.txt")"
      echo "  instead of $message for: $program"
      wrong=1
    fi
  done
  count=$((count + 1))
done < errors.txt
[ "$wrong" = 0 ]
[ "$count" = "$(wc -l < errors.txt)" ]
usage='c: usage: c -o OUTPUT [-I DIR]... [-D NAME=VALUE]... FILE.c...'
refused() {                             # refused MESSAGE ARGUMENTS...
  message=$1; shift
  for compiler in c reference; do
    status=0; "$tmp/$compiler" "$@" 2> "$tmp/message.txt" || status=$?
    [ "$status" = 1 ] && [ "$(cat "$tmp/message.txt")" = "$message" ] || { cat "$tmp/message.txt"; exit 1; }
    count=$((count + 1))
  done
}
refused "$usage"
refused "$usage" -o "$tmp/bad"
refused "$usage" lib.c
refused "$usage" -o "$tmp/bad" -c lib.c
refused "$usage" -o
refused "$usage" -o "$tmp/bad" -D NAME lib.c
refused "$usage" -o "$tmp/bad" -Iinclude lib.c
refused "c: cannot find the file 'none.c'" -o "$tmp/bad" none.c
refused "c: undefined name '_start'" -o "$tmp/bad" unit2.c
refused "c: undefined name 'missing'" -o "$tmp/bad" $includes undefined.c $library
refused "c: cannot write the program" -o /missing/bad $includes jumps.c $library
refused "c: cannot write the program" -o /dev/full $includes jumps.c $library
{ printf 'struct {%.0s' $(seq 100000); echo ' int a;'; } > "$tmp/deep.c"
refused "c: $tmp/deep.c:1: too many levels" -o "$tmp/bad" "$tmp/deep.c"
[ ! -e "$tmp/bad" ]
echo "errors: $count refusals, with the right messages"

(cd "$tmp" && python3 "$OLDPWD/../c-fuzz.py" "$tmp/c" "$tmp/reference" \
  -I "$OLDPWD/include" -I "$OLDPWD/../../04-c/include" -I "$OLDPWD/../../05-libc/include" \
  "$OLDPWD/lib.c" "$OLDPWD/../../05-libc/arch-c.c" -- "$OLDPWD"/[!l]*.c)
