#!/bin/bash
# Tests run, copy, replace and unpack: c-tools.sh DIRECTORY, where the tools of the first
# steps are. The witnesses are sh, cp and GNU tar.
set -euo pipefail
tools=$(cd "$1" && pwd)
tests=$(cd "$(dirname "$0")" && pwd)
cd "$tests/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

"$tools/cc" "$tmp/run" 04-c/run.c
"$tools/cc" "$tmp/c" 04-c/c.c
for tool in copy replace unpack; do
  "$tmp/c" -o "$tmp/$tool" -I 05-libc/include 04-c/$tool.c 05-libc/arch-c.c
done
cd "$tmp"

# refused MESSAGE COMMAND...: it must end with status 1, with only this message
refused() {
  local message=$1 status=0
  shift
  "$@" > ours.txt 2> message.txt || status=$?
  if [ "$status" != 1 ] || [ -s ours.txt ] || [ "$(cat message.txt)" != "$message" ]; then
    echo "$*: status $status, instead of a refusal with: $message"
    cat ours.txt message.txt
    exit 1
  fi
}

# run: the same output and status as sh -e
cat > show <<'END'
#!/bin/sh
printf '[%s]' "$VARIABLE" "$PWD" "$@"; echo
END
printf '#!/bin/sh\nexit $1\n' > leave
printf '#!/bin/sh\nkill -9 $$\n' > die
chmod +x show leave die
export VARIABLE="a value"
check_run() {
  printf '%b' "$1" > script
  status=0; ./run script > ours.txt 2> message.txt || status=$?
  expected=0; sh -e script > theirs.txt 2> /dev/null || expected=$?
  cmp ours.txt theirs.txt || { cat script message.txt; exit 1; }
  [ "$status" = "$expected" ] || { echo "run: status $status, expected $expected: $1"; exit 1; }
  [ "$(cat message.txt)" = "$2" ] || { echo "run: $1"; cat message.txt; exit 1; }
  scripts=$((scripts + 1))
}
scripts=0
check_run '' ''
check_run "$tmp/show a  b\tc # no\n\n  # comment ' \" \$\n$tmp/show 'a  b' \"c 'd'\" e\"f\"'g'h '' a#b x=y -%,.:/@^+" ''
check_run "$tmp/show one \\\\\n  two\\\\\n three\n$tmp/show 'on\ntwo lines'\ncd /tmp\n$tmp/show\ncd /\n$tmp/show last" ''
check_run "$tmp/show 1\n$tmp/leave 3\n$tmp/show 2\n" "run: script:2: $tmp/leave failed, status 3"
check_run "\n\n$tmp/die \\\\\n x\n$tmp/show 2\n" "run: script:3: $tmp/die failed, status 137"
check_run "/none/program a" "run: cannot run /none/program, error 2
run: script:1: /none/program failed, status 127"
check_refusal() {                       # what sh would do in another way
  printf '%s\n' "$1" > script
  refused "run: $2" ./run script
  scripts=$((scripts + 1))
}
for c in '$' '`' '\' '*' '?' '[' ']' '{' '}' '|' '&' ';' '<' '>' '(' ')' '~' '!'; do
  check_refusal "$tmp/show a$c b" "script:1: a character is not supported outside quotes"
done
for c in '$' '`' '\'; do check_refusal "$tmp/show \"a$c\"" "script:1: this is not supported between these quotes"; done
check_refusal "$tmp/show 'a" "script:1: missing quote"
check_refusal "show a" "script:1: the program must be given with its path"
check_refusal "cd /none" "script:1: cannot go to this directory"
check_refusal "cd" "script:1: usage: cd DIRECTORY"
printf '%b' "$tmp/show one\n$tmp/show a\0b\n" > script          # nothing is executed
refused "run: script:2: this is not a text" ./run script
refused "run: cannot read the file" ./run none
refused "run: usage: run FILE" ./run
mkdir -p real/sub; ln -s real/sub link                         # cd is cd -P
printf '%s\n' "cd $tmp/link" "cd .." "/bin/pwd" > script
[ "$(./run script)" = "$tmp/real" ]
[ "$(sed 's/^cd /cd -P /' script | sh -e)" = "$tmp/real" ]
echo "run: $scripts scripts as with sh, or refused"

# copy
mkdir -p from/a/b/c "from/empty"
echo text > from/a/file; seq 200000 > from/a/b/big; : > from/nothing
for i in $(seq 300); do echo "$i" > "from/a/b/c/a file with a rather long name, number $i"; done
cp show from/a/show; chmod 700 from/a/show; chmod 600 from/a/file
./copy from to/x/y
diff -r from to/x/y
[ "$(stat -c %a to/x/y/a/show to/x/y/a/file to/x/y/a | xargs)" = "755 644 755" ]
echo other > from/a/file; ./copy from to/x/y; diff -r from to/x/y
./copy from/a/file new/dir/name; cmp from/a/file new/dir/name
refused "copy: none: cannot read" ./copy none to
refused "copy: /dev/null/x: cannot make this directory" ./copy from /dev/null/x
refused "copy: /dev/null/x: cannot write" ./copy from/a/file /dev/null/x
refused "copy: usage: copy FROM TO" ./copy from
refused "copy: usage: copy FROM TO" ./copy from to other
mkfifo pipe; refused "copy: pipe: not a file nor a directory" ./copy pipe to/pipe
# a directory into itself: nothing is made. The names only look the same in the last ones.
find from | sort > before
refused "copy: from/new/dir: this is inside what is copied" ./copy from from/new/dir
refused "copy: from/new: this is inside what is copied" ./copy from// from/new
refused "copy: $tmp/new: this is inside what is copied" ./copy / "$tmp/new"
find from | sort | cmp before -
./copy from from-again; diff -r from from-again
./copy from/a from/aa; diff -r from/a from/aa
# many levels of directories, then a name longer than what the system accepts
python3 -I -c '
import os
os.mkdir("deep"); os.chdir("deep")
for i in range(900): open("f", "w").write(str(i)); os.mkdir("d"); os.chdir("d")'
./copy deep deep-again; diff -r deep deep-again
[ "$(find deep-again -type d | wc -l)" = 901 ]
long=$(printf "$(printf 'x%.0s' $(seq 200))/%.0s" $(seq 15))
status=0; ./copy deep "$long" 2> message.txt || status=$?
[ "$status" = 1 ]; grep -q '^copy: xxx.*: the name is too long$' message.txt
echo "copy: same files"

# replace
printf 'one two\n\tthree\001\n' > text; ./replace text "	three" 'a longer text'; printf 'one two\na longer text\001\n' | cmp - text
./replace text two ''; printf 'one \na longer text\001\n' | cmp - text
cp text before
refused "replace: text: the text is there several times" ./replace text o x
refused "replace: text: the text is not there" ./replace text none x
refused "replace: none: cannot read" ./replace none a x
refused "replace: usage: replace FILE OLD NEW" ./replace text '' x
refused "replace: usage: replace FILE OLD NEW" ./replace text one
cmp before text
echo "replace: same results, and refusals"

# unpack: small archives of all kinds
mkdir -p tree/sub/deep "tree/$(printf 'd%.0s' $(seq 90))/$(printf 'e%.0s' $(seq 90))"
long=tree/$(printf 'd%.0s' $(seq 90))/$(printf 'e%.0s' $(seq 90))
echo a > "$long/$(printf 'f%.0s' $(seq 200))"; echo b > tree/sub/file; : > tree/empty
ln tree/sub/file tree/hard; ln "$long"/f* tree/hard-long
ln -s ../none tree/sub/link; ln -s "$(printf 'x/%.0s' $(seq 200))y" tree/long-link
printf 'x%.0s' $(seq 512) > tree/512; printf 'x%.0s' $(seq 513) > tree/513
head -c 3000000 /dev/urandom > tree/random; head -c 3000000 /dev/zero > tree/zeros; seq 300000 > tree/numbers
printf 'aaaa' > tree/four; printf 'a%.0s' $(seq 259) > tree/259; printf 'a%.0s' $(seq 260) > tree/260
chmod 4755 tree/512; chmod 400 tree/513; chmod 1777 tree/sub/deep; chmod 555 tree/sub
touch -d @1 tree/empty; touch -d @1234567890 tree/sub tree/sub/file; touch -h -d @1111111111 tree/sub/link
for format in gnu pax; do
  tar -c --format=$format --mtime=@1300000000 -f a.tar tree
  gzip -9 < a.tar > $format-9.tar.gz; gzip -1 < a.tar > $format-1.tar.gz; bzip2 -9 < a.tar > $format-9.tar.bz2
done
touch -d @1500000000.123456789 tree/four tree/sub/deep; touch -d @1500000000.5 tree/259
tar -c --format=pax -f a.tar tree; gzip < a.tar > nanoseconds.tar.gz
tar -c --format=gnu -f a.tar tree; gzip < a.tar > times.tar.gz; bzip2 -1 < a.tar > times.tar.bz2
tar -c --format=ustar -f a.tar --exclude='*long*' --exclude='f*' tree; gzip -n < a.tar > ustar.tar.gz
# blocks that are not compressed, fixed codes, several parts, all the optional fields of a
# gzip header, a bzip2 block that is exactly full, and a directory given twice
python3 - <<'END'
import bz2, io, itertools, os, struct, tarfile, zlib
data = open('a.tar', 'rb').read()
def member(level, strategy, part):
    z = zlib.compressobj(level, zlib.DEFLATED, 31, 9, strategy)
    return z.compress(part) + z.flush()
open('stored.tar.gz', 'wb').write(member(0, 0, data))
open('fixed.tar.gz', 'wb').write(member(9, zlib.Z_FIXED, data))
open('huffman.tar.gz', 'wb').write(member(9, zlib.Z_HUFFMAN_ONLY, data))
open('parts.tar.gz', 'wb').write(member(9, 0, data[:100000]) + member(1, 0, data[100000:]))
open('parts.tar.bz2', 'wb').write(bz2.compress(data[:100000]) + bz2.compress(data[100000:]))
fields = bytes([0x1F, 0x8B, 8, 30, 0, 0, 0, 0, 0, 3]) + b'\3\0abcname\0a comment\0'
fields += struct.pack('<H', zlib.crc32(fields) & 0xFFFF)
open('fields.tar.gz', 'wb').write(fields + member(9, 0, data)[10:])

def archive(name, items):
    with tarfile.open(name, 'w' + (':gz' if name.endswith('gz') else ''), format=tarfile.GNU_FORMAT) as t:
        for kind, path, more in items:
            info = tarfile.TarInfo(path)
            info.type, info.mode, info.mtime = kind, 0o755, 5
            content = more if kind == b'0' else b''
            info.size = len(content)
            if kind in b'12': info.linkname = more
            if kind == b'5': info.mode, info.mtime = more
            t.addfile(info, io.BytesIO(content))
archive('twice.tar.gz', [(b'5', 'd', (0o700, 1)), (b'0', 'd/f', b'text'), (b'5', 'd/', (0o755, 2))])

# bzip2 first replaces 4 to 255 equal bytes by 5 bytes, then fills a block with the result.
# The program bzip2 never fills it completely: we take a larger size, then change the header.
def first_size(data):
    runs = (len(list(run)) for _, run in itertools.groupby(data))
    return sum(n // 255 * 5 + (n % 255 if n % 255 < 4 else 5) for n in runs)
archive('a.tar', [(b'0', 'numbers', b''.join(b'%d,' % i for i in range(15000)))])
data = open('a.tar', 'rb').read()       # what follows the end of an archive is ignored
for name, size in ('full.tar.bz2', 100000), ('fuller', 100001):
    packed = bz2.compress(data + (b'ab' * 100000)[:size - first_size(data)], 2)
    assert packed.count(bytes.fromhex('314159265359')) == 1 and packed[:4] == b'BZh2'
    open(name, 'wb').write(b'BZh1' + packed[4:])

# archives to refuse: outside is a directory that they must not change
here = os.getcwd()
link = (b'2', 'l', here + '/outside')
archive('link-1.gz', [link, (b'0', 'l/file', b'text')])
archive('link-2.gz', [(b'2', 'l', '../outside'), (b'0', './l/file', b'text')])
archive('link-3.gz', [link, (b'5', 'l/new', (0o755, 5))])
archive('link-4.gz', [link, (b'2', 'l/new', 'x')])
archive('link-5.gz', [(b'5', 'd', (0o755, 5)), (b'2', 'd/l', '../../outside'), (b'0', 'd/l//sub/file', b'text')])
archive('link-hard.gz', [link, (b'1', 'file', 'l/secret')])
archive('link-mode.gz', [link, (b'5', 'l', (0o777, 5))])
archive('file-directory.gz', [(b'0', 'd', b'text'), (b'5', 'd', (0o755, 5))])
for i, name in enumerate(('/tmp/x', '../x', 'a/../../x', '..')): archive(f'name-{i}.gz', [(b'0', name, b'text')])
archive('name-hard.gz', [(b'1', 'file', '../outside/secret')])
END
"$tests/unpack.sh" ./unpack ./*.tar.gz ./*.tar.bz2 | sed 's/, [0-9]* ms$//'

# damaged archives are always refused, never accepted with other contents
python3 -I - <<'END'
import os, random, shutil, subprocess
rng, refused, same = random.Random(1), 0, 0
os.makedirs('small/x'); open('small/x/file', 'w').write('some text ' * 300); os.symlink('file', 'small/x/link')
subprocess.run('tar -czf good.gz small; tar -cjf good.bz2 small', shell=True, check=True)
def contents(root):
    return sorted((os.path.relpath(os.path.join(d, f), root), os.path.islink(os.path.join(d, f)) or open(os.path.join(d, f), 'rb').read()) for d, _, fs in os.walk(root) for f in fs)
for name in 'good.gz', 'good.bz2':
    data = open(name, 'rb').read()
    for i in range(400):
        bad = bytearray(data)
        if i % 4: bad[rng.randrange(len(bad))] ^= 1 << rng.randrange(8)
        else: del bad[rng.randrange(len(bad)):]
        open('bad', 'wb').write(bad)
        shutil.rmtree('out', ignore_errors=True)
        done = subprocess.run(['./unpack', 'bad', 'out'], capture_output=True, timeout=20)
        assert done.returncode in (0, 1), done
        if done.returncode: assert done.stderr.startswith(b'unpack: '); refused += 1
        else: assert contents('out/small') == contents('small'), i; same += 1
assert refused > 700
print(f'unpack: {refused} damaged archives refused, {same} with the same contents (unused bits)')
END

# nothing is written outside the directory, whatever the names and the links are
mkdir outside; echo secret > outside/secret; chmod 750 outside; touch -d @7 outside
state() { find outside /tmp/x x -printf '%p %m %n %T@\n' 2> /dev/null || true; }
state > before
names=0
for name in /tmp/x ../x a/../../x ..; do
  refused "unpack: $name: refused name" ./unpack name-$((names++)).gz out
done
refused "unpack: ../outside/secret: refused name" ./unpack name-hard.gz out
for i in 1 2 3 4 5 hard mode; do
  message="unpack: l: refused name, this is a link"
  case $i in 2) message=${message/l:/.\/l:};; 5) message=${message/l:/d\/l:};; esac
  [ $i != mode ] || message="unpack: l: cannot make this directory"
  refused "$message" ./unpack link-$i.gz "out-$i"
done
state | cmp before -
echo "unpack: names outside the directory are refused, also through a link"

# with -s, the names lose their first directory
list() { (cd "$1" && find . -mindepth 1 ! -type d -printf '%P %y %m %T@ %n %s %l\n' | sort); }
for archive in times.tar.gz gnu-9.tar.bz2 ustar.tar.gz; do
  rm -rf ours theirs; mkdir theirs
  ./unpack -s $archive ours
  tar -x -p --no-same-owner --strip-components=1 -f $archive -C theirs
  diff -r --no-dereference ours theirs
  diff <(list ours) <(list theirs)
  [ -s ours/numbers ]
done
refused "unpack: full.tar.bz2: a file is not in a directory" ./unpack -s full.tar.bz2 out-none
refused "unpack: l: refused name, this is a link" ./unpack -s link-5.gz out-strip
refused "unpack: ../../x: refused name" ./unpack -s name-2.gz out-strip
state | cmp before -
echo "unpack: the same files as tar without their first directory, and refusals"

refused "unpack: d: cannot make this directory" ./unpack file-directory.gz out-file
refused "unpack: fuller: bad block" ./unpack fuller out-fuller
truncate -s 5M sparse; echo end >> sparse
for version in 0.0 0.1 1.0; do
  tar -c --sparse --format=pax --sparse-version=$version -f a.tar sparse; gzip < a.tar > sparse.gz
  grep -q 'GNU\.sparse\.' a.tar
  refused "unpack: sparse.gz: a sparse file is not supported" ./unpack sparse.gz out-sparse
done
tar -c --sparse --format=gnu -f a.tar sparse; gzip < a.tar > sparse.gz
refused "unpack: sparse: this kind of file is not supported" ./unpack sparse.gz out-sparse
echo "unpack: a directory over a file, a block that is too long, and sparse files are refused"
