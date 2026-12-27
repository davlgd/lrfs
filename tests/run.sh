#!/bin/bash
# Tests the first four steps with ordinary tools as witnesses. See the README.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

./build.sh "$tmp/out"
./build.sh "$tmp/again"
diff -r "$tmp/out" "$tmp/again"
grep -v ' system.list$' SHA256SUMS > "$tmp/expected"
(cd "$tmp/out" && sha256sum -c --quiet "$tmp/expected")
echo "first steps: two builds, same results, as recorded in SHA256SUMS"

cmp 00-seed/seed "$tmp/out/seed"
sed 's/#.*//' 00-seed/seed.hex0 | tr -d ' \n' | xxd -r -p | cmp - 00-seed/seed
for tool in 00-seed/seed 01-hex1/hex1 02-asm/asm; do
  nasm -f bin -o "$tmp/witness" "$tool.nasm"
  cmp "$tmp/witness" "$tmp/out/$(basename "$tool")"
done
python3 tests/check-instructions.py 03-cc/x86.def
echo "seed, hex1, asm: same bytes as nasm"

cc=$tmp/out/cc
gcc -w -O1 -o "$tmp/reference" 03-cc/cc.c
"$tmp/reference" "$tmp/cc-by-gcc" 03-cc/cc.c
"$cc" "$tmp/cc-by-cc" 03-cc/cc.c
"$tmp/cc-by-cc" "$tmp/cc-by-itself" 03-cc/cc.c
cmp "$tmp/cc-by-gcc" "$tmp/cc-by-cc"
cmp "$tmp/cc-by-cc" "$tmp/cc-by-itself"
python3 tests/fuzz.py "$cc" "$tmp/reference" 03-cc/cc.c tests/programs/*.c examples/hello.c > "$tmp/fuzz.txt" 2>&1 &
fuzz=$!
python3 tests/refusals.py "$tmp/out" "$tmp/reference" > "$tmp/refusals.txt" 2>&1 &
refusals=$!
echo "cc: cc.asm and cc.c give the same program, stable when it compiles itself"

for source in tests/programs/*.c; do
  "$cc" "$tmp/ours" "$source"
  gcc -w -fwrapv -o "$tmp/theirs" "$source"
  status=0; "$tmp/ours" word > "$tmp/ours.txt" || status=$?
  expected=0; "$tmp/theirs" word > "$tmp/theirs.txt" || expected=$?
  diff "$tmp/ours.txt" "$tmp/theirs.txt"
  echo "$source: status $status, expected $expected"
  [ "$status" = "$expected" ]
  [ -s "$tmp/ours.txt" ]
done
[ "$("$tmp/out/hello")" = "Hello, world!" ]
[ "$("$tmp/out/hello" you)" = "Hello, you!" ]
echo "programs: same results as gcc"

count=0
while IFS='|' read -r message program; do
  printf '%s\n' "$program" > "$tmp/bad.c"
  for compiler in "$cc" "$tmp/reference"; do
    rm -f "$tmp/bad"
    status=0; "$compiler" "$tmp/bad" "$tmp/bad.c" 2> "$tmp/bad.txt" || status=$?
    if [ "$status" != 1 ] || [ -e "$tmp/bad" ] || ! grep -q "^cc: line [12]: $message$" "$tmp/bad.txt"; then
      echo "wrong error for: $program (status $status)"; cat "$tmp/bad.txt"; exit 1
    fi
  done
  count=$((count + 1))
done < tests/errors.txt
echo "errors: $count wrong programs refused"

wait "$refusals" || { cat "$tmp/refusals.txt"; exit 1; }
cat "$tmp/refusals.txt"
wait "$fuzz" || { cat "$tmp/fuzz.txt"; exit 1; }
cat "$tmp/fuzz.txt"
echo "all tests passed"
