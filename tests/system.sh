#!/bin/bash
# Tests the final system, as root on a Debian system with gcc and g++:
# tests/system.sh ROOT [CHECK]..., where ROOT is the sandbox that tests/witness.sh makes.
#   same      the new system is the one that SHA256SUMS records
#   layout    its directories, commands and files of /etc follow the standards
#   clean     nothing in it refers to /tools, and all the libraries are found
#   programs  C and C++ programs give the same results as with Debian's gcc, and the shell works
#   alone     without /tools, it compiles the programs of step 9 again, with the same bytes, then
#             others that it does not have
#   itself    binutils, bash and GCC compiled again by the new system give the same bytes
#   libc      parts of glibc's own tests: needs to mount /proc, and python3
# The first four are the default. JOBS is the number of parallel jobs, 4 by default.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$1" && pwd)
shift
target=x86_64-pc-linux-gnu
system=$root/system/$target
export JOBS=${JOBS:-4} LC_ALL=C TZ=UTC0
tmp=$(mktemp -d "$(dirname "$root")/system-test.XXXXXX")
finish() {
  local mounted
  for mounted in "$tmp/libc/dev/pts" "$tmp/libc/proc"; do
    ! mountpoint -q "$mounted" || umount "$mounted" || exit 1
  done
  rm -rf --one-file-system "${tmp:?}"
}
trap finish EXIT

# A copy of the system, with what a virtual machine would add to it.
copy() {
  cp -a "$system" "$1"
  mkdir -p "$1/dev" "$1/tmp" "$1/build"
  mknod -m 666 "$1/dev/null" c 1 3
}

# The tools that are not compilers: those of the system, and the others that the builds need.
tools() {
  local name
  mkdir -p "$1/tools/bin"
  cp -a "$root/tools/share" "$1/tools/"
  cp -a "$root/tools/bin"/{busybox,m4,bison} "$1/tools/bin/"
  for name in $("$1/tools/bin/busybox" --list) make gawk; do
    if [ -e "$1/usr/bin/$name" ]; then ln -s "/usr/bin/$name" "$1/tools/bin/$name"
    elif [ ! -e "$1/tools/bin/$name" ]; then ln -s busybox "$1/tools/bin/$name"; fi
  done
}

run() { env -i PATH=/usr/bin:/bin:/usr/sbin HOME=/tmp LC_ALL=C JOBS="$JOBS" /usr/sbin/chroot "$@"; }

check_same() {
  "$here/list.sh" "$system" > "$tmp/system.list"
  if ! (cd "$tmp" && grep '  system.list$' "$here/../SHA256SUMS" | sha256sum -c --quiet); then
    cp "$tmp/system.list" "$root.list"
    echo "the list is in $root.list"
    exit 1
  fi
  echo "same: the $(wc -l < "$tmp/system.list") files, links and directories of SHA256SUMS"
}

check_layout() {
  local name others
  cd "$system"
  while read -r name others; do
    [ "$(readlink "$name")" = "$others" ] || { echo "/$name is not a link to $others"; exit 1; }
  done <<'END'
bin usr/bin
sbin usr/bin
lib usr/lib
lib64 usr/lib64
usr/sbin bin
usr/lib/cpp ../bin/cpp
var/run ../run
var/lock ../run/lock
END
  # Sections 3 to 5 of the standard, with /home and /root, which are not required. No other name.
  while read -r name others; do
    [ "$(ls -A "$name" | tr '\n' ' ')" = "$others " ] ||
      { echo "in /$name:" $(ls -A "$name"); exit 1; }
  done <<'END'
. bin boot dev etc home lib lib64 media mnt opt proc root run sbin srv sys tmp usr var
usr bin include lib lib64 libexec local sbin share src
usr/local bin etc games include lib lib64 man sbin share src
usr/local/share man misc
var cache lib local lock log opt run spool tmp
END
  for name in etc/opt run/lock usr/share/{man,misc} usr/local/man var/lib/misc; do
    [ -d "$name" ] || { echo "/$name is not a directory"; exit 1; }
  done
  for name in bash binutils coreutils diffutils gawk gcc glibc grep gzip linux make sed tar; do
    ls usr/share/licenses/$name/COPYING* > "$tmp/licenses"
  done
  for name in bash binutils coreutils gawk gcc glibc grep; do
    [ -s usr/share/licenses/$name/notices ] || { echo "no notices for $name"; exit 1; }
  done
  cmp "$here/../LICENSE" usr/share/licenses/lrfs/LICENSE
  [ "$(stat -c %a root tmp var/tmp | tr '\n' ' ')" = "700 1777 1777 " ]
  if find usr/bin/ -mindepth 1 -type d | grep .; then exit 1; fi
  # Section 3.4. Others will bring dmesg, login, more, mount, ps, su and umount, and shutdown.
  for name in cat chgrp chmod chown cp date dd df echo false hostname kill ln ls mkdir mknod mv \
    pwd rm rmdir sed sh stty sync true uname '[' test tar gzip gunzip zcat; do
    [ -x "bin/$name" ] || { echo "/bin/$name is missing"; exit 1; }
  done
  for name in "$here"/../09-base/etc/*; do
    cmp "$name" "etc/${name##*/}"
    [ "$(stat -L -c %a "etc/${name##*/}")" = 644 ]
  done
  copy "$tmp/layout"
  others=$(run "$tmp/layout" /bin/bash -lc 'unset LC_ALL; whoami; locale charmap
    getent hosts localhost')
  [[ $others == root$'\n'UTF-8$'\n'::1*localhost ]] || { echo "in the shell: $others"; exit 1; }
  cd "$here"
  echo "layout: the directories, commands and files of /etc are right"
}

check_clean() {
  local file header needed count=0
  # Not an address, such as https://tools.ietf.org.
  if (cd "$system" && grep -rlE '(^|[^/]|[^:]/)/tools' .); then
    echo "these files refer to /tools"; exit 1
  fi
  # Some manuals have this word too.
  if (cd "$system" && grep -rl /build . | grep -vE '^./usr/share/(doc|info|man)/'); then
    echo "these files refer to /build"; exit 1
  fi
  # The commands of GCC tell how it was configured.
  if (cd "$system" && grep -rlF "/system/$target" . |
      grep -vE "^./usr/bin/($target-)?(gcc|g\+\+|c\+\+|cpp)(-[0-9.]+)?$"); then
    echo "these files refer to /system"; exit 1
  fi
  if (cd "$system" && find . -type l -lname '*tools*' | grep .); then exit 1; fi
  # A manual can be one line, with the name of another one.
  if (cd "$system" && find usr/share \( -empty ! -path usr/share/misc \
      -o -path '*/man/*' -type f -size -100c ! -exec grep -q '^\.so ' {} \; \) -print |
      grep .); then
    echo "these files or directories are empty"; exit 1
  fi
  while read -r file; do
    header=$(readelf -hldW "$system/$file" 2> /dev/null) || continue
    count=$((count + 1))
    if grep -E 'RPATH|RUNPATH' <<< "$header" | grep -vF '[$ORIGIN]'; then
      echo "$file: library path"; exit 1
    fi
    if grep 'interpreter:' <<< "$header" | grep -v '/lib64/ld-linux-x86-64.so.2]'; then
      echo "$file: other dynamic linker"; exit 1
    fi
    for needed in $(sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' <<< "$header"); do
      [ -e "$system/lib64/$needed" ] || [ -e "$system/usr/lib64/$needed" ] ||
        [ -e "$system/$(dirname "$file")/$needed" ] || { echo "$file: $needed is missing"; exit 1; }
    done
  done < <(cd "$system" && find . -type f)
  echo "clean: nothing refers to /tools, $count programs, libraries and objects checked"
  [ $count -gt 300 ]
}

check_programs() {
  local name out count=0
  copy "$tmp/programs"
  mkdir "$tmp/programs/t"
  cp "$here"/system/* "$tmp/programs/t"
  cd "$tmp/programs/t"
  gcc -w -O1 -o libc.debian libc.c -lm
  gcc -w -O1 -pthread -o threads.debian threads.c
  g++ -w -O1 -pthread -std=c++17 -o cxx.debian cxx.cc
  g++ -w -O1 -pthread -std=c++23 -o modern.debian modern.cc -latomic
  g++ -w -O1 -shared -fPIC -o plugin.so plugin.cc
  g++ -w -O1 -o dlopen.debian dlopen.cc -ldl
  for name in libc threads cxx modern dlopen; do ./$name.debian > $name.expected; done
  bash script.sh > script.expected
  echo "import std: [1, 2, 3, 4]" > module.expected
  rm plugin.so
  cat > commands <<'END'
set -eu
cd /t
[ ! -e /tools ]
cc -dumpfullversion
for how in "-O0" "-O2" "-O3 -march=native" "-O2 -static" "-O2 -fPIE -pie" \
    "-O2 -fsanitize=undefined -fsanitize-trap"; do
  gcc $how -Wall -Werror -o libc libc.c -lm
  gcc $how -Wall -Werror -pthread -o threads threads.c
  g++ $how -Wall -Werror -pthread -std=c++17 -o cxx cxx.cc
  g++ $how -Wall -Werror -pthread -std=c++23 -o modern modern.cc
  for name in libc threads cxx modern; do ./$name > "$name$how.out"; done
done
g++ -O2 -shared -fPIC -o plugin.so plugin.cc
g++ -O2 -o dlopen dlopen.cc -ldl
./dlopen > dlopen.out
g++ -std=c++23 -fmodules -fsearch-include-path -c bits/std.cc
g++ -std=c++23 -fmodules -o module module.cc std.o
./module > module.out
bash script.sh > script.out
END
  run "$tmp/programs" /bin/sh /t/commands
  for out in *.out; do
    diff "${out%%[-.]*}.expected" "$out"
    count=$((count + 1))
  done
  cd "$here"
  echo "programs: $count results are the same as with Debian, without /tools"
}

# The programs of step 9 go to $tmp/alone/system, where check_itself takes them.
check_alone() {
  local new=$tmp/alone name
  copy "$new"
  mkdir "$new/src" "$new/dist"
  cp -r "$here/../09-base" "$here"/../{LICENSE,licenses.sh} "$new/src/"
  # It can only read a .tar.gz.
  for name in coreutils sed grep gawk tar gzip make diffutils m4 bison; do
    python3 -I - "$root/dist/$name.tar" "$new/dist/$name.tar" <<'END'
import bz2, lzma, pathlib, sys
data = pathlib.Path(sys.argv[1]).read_bytes()
for start, module in ((b"BZh", bz2), (b"\xfd7zXZ", lzma)):
    if data.startswith(start):
        data = module.decompress(data)
pathlib.Path(sys.argv[2]).write_bytes(data)
END
  done
  run "$new" /bin/sh /src/09-base/build
  "$here/list.sh" "$new/system" > "$tmp/after"
  diff "$root/base.list" "$tmp/after"
  cat > "$new/build/commands" <<'END'
set -eu
for name in m4 bison; do
  mkdir /build/$name
  cd /build/$name
  tar xf /dist/$name.tar --strip-components=1
  ./configure --prefix=/usr
  make -j$JOBS
  make install
done
[ "$(echo 'eval(6 * 7)' | m4)" = 42 ]
bison --version
END
  run "$new" /bin/sh /build/commands > "$tmp/alone.log" 2>&1 ||
    { tail -n 30 "$tmp/alone.log"; exit 1; }
  echo "alone: without /tools, the same $(wc -l < "$tmp/after") files and directories, m4 and bison"
}

check_itself() {
  local new=$tmp/itself name
  copy "$new"
  tools "$new"
  # The new system, where binutils, bash and GCC must come back.
  mkdir -p "$new/system" "$new/src" "$new/tools/lib/gcc" "$new/tools/$target"
  cp -a "$system" "$new/system/"
  # A file that does not come back must be missing. The programs of glibc stay, and those of
  # step 9 will be the ones of the check "alone".
  [ -e "$tmp/alone/system" ] || check_alone
  (cd "$new/system/$target"
    rm -r usr/libexec/gcc usr/include/c++ usr/lib/{gcc,ldscripts} usr/share/{doc,info,licenses,man}
    rm usr/lib64/{libatomic,libgcc,libstdc++,libsupc++}*
    for name in usr/bin/*; do
      case ${name#usr/bin/} in
        gencat | getconf | getent | iconv | iconvconfig | ld.so | ldconfig | ldd | locale | \
          localedef | makedb | mtrace | pcprofiledump | pldd | sln | sotruss | sprof | xtrace) ;;
        *) rm "$name" ;;
      esac
    done)
  cp -a "$root/dist" "$new/"
  cp -r "$here"/../{08-system,licenses.sh} "$new/src/"
  # The libraries of GCC, that part 8 takes there.
  cp -a "$root/tools/$target"/{lib64,include} "$new/tools/$target/"
  cp -a "$root/tools/lib/gcc/$target" "$new/tools/lib/gcc/"
  for name in ar as gcc g++ ld nm objcopy objdump ranlib readelf strip; do
    [ -e "$new/usr/bin/$target-$name" ] || ln -s $name "$new/usr/bin/$target-$name"
    printf '#!/bin/sh\nexec /usr/bin/%s "$@"\n' $target-$name > "$new/tools/bin/$target-$name"
    chmod 755 "$new/tools/bin/$target-$name"
  done
  ln -s /usr/bin/{as,ld} "$new/tools/bin/"        # gcc looks for them in PATH
  run "$new" /tools/bin/sh /src/08-system/build 1-sources 6-binutils 7-bash 8-gcc
  cp -a "$tmp/alone/system/." "$new/system/$target/"
  "$here/list.sh" "$system" > "$tmp/before"
  "$here/list.sh" "$new/system/$target" > "$tmp/after"
  diff "$tmp/before" "$tmp/after"
  echo "itself: the new system compiles binutils, bash and GCC again, with the same bytes"
}

# glibc, built again by the new system, with the usual devices, and Python, which is Debian's here.
check_libc() {
  local new=$tmp/libc name passed failed=0
  copy "$new"
  tools "$new"
  mkdir -p "$new"/{proc,dev/pts,dev/shm,python/lib,helpers}
  while read -r name major minor; do mknod -m 666 "$new/dev/$name" c $major $minor; done <<'END'
zero 1 5
full 1 7
random 1 8
urandom 1 9
tty 5 0
END
  chmod 1777 "$new/tmp" "$new/dev/shm"
  mount -t proc proc "$new/proc"
  mount -t devpts -o newinstance,ptmxmode=0666 devpts "$new/dev/pts"
  ln -s pts/ptmx "$new/dev/ptmx"
  ln -s /proc/self/fd "$new/dev/fd"

  cp -L /usr/bin/python3 "$new/python/"
  cp -a /usr/lib/python3* "$new/python/lib/"
  for name in $(ldd /usr/bin/python3 $(find /usr/lib/python3*/lib-dynload -name '*.so') 2> /dev/null |
    grep -o '/[^ :]*\.so[^ :]*' | sort -u); do cp -L "$name" "$new/python/lib/"; done
  cat > "$new/helpers/python3" <<'END'
#!/bin/sh
PYTHONHOME=/python exec /python/lib/ld-linux-x86-64.so.2 --library-path /python/lib \
  /python/python3 "$@"
END
  chmod 755 "$new/helpers/python3"

  mkdir "$new/build/glibc-source"
  tar xf "$root/dist/glibc.tar" -C "$new/build/glibc-source" --strip-components=1
  cat > "$new/build/commands" <<'END'
set -eu
export PATH=/helpers:/usr/bin:/tools/bin TZ=UTC0
ulimit -n 1024
[ "$(bash -c 'cat <(echo works)')" = works ]     # the shell needs /proc for this
ldconfig                                        # one test wants its cache
mkdir /build/glibc
cd /build/glibc
CC=gcc CXX=g++ CFLAGS=-O2 ../glibc-source/configure --prefix=/usr --sysconfdir=/etc \
  --build=x86_64-pc-linux-gnu --enable-kernel=5.10 --disable-werror --disable-profile \
  --disable-nscd --disable-build-nscd --disable-timezone-tools --without-selinux --without-gd
make -j$JOBS
for dir in $DIRECTORIES; do make -k -j$JOBS check subdirs=$dir || true; done
END
  env -i PATH=/usr/bin:/bin HOME=/tmp LC_ALL=C JOBS="$JOBS" \
    DIRECTORIES="${DIRECTORIES:-string stdlib nptl malloc math elf dlfcn posix}" \
    /usr/sbin/chroot "$new" /bin/sh /build/commands > "$tmp/libc.log" 2>&1 ||
    { tail -n 30 "$tmp/libc.log"; exit 1; }
  find "$new/build/glibc" -name '*.test-result' -exec cat {} + | grep -E '^[A-Z]+: ' |
    sort > "$tmp/results"
  while read -r name; do
    failed=$((failed + 1))
    echo "FAIL: $name"
    head -n 10 "$new/build/glibc/$name.out" || true
  done < <(sed -n 's/^\(FAIL\|ERROR\|UNRESOLVED\): //p' "$tmp/results")
  passed=$(grep -c '^PASS' "$tmp/results") || true
  echo "libc: $passed of glibc's tests passed, $failed failed"
  # A test that cannot be compiled has no result.
  if grep '^make.*\*\*\* .*Error' "$tmp/libc.log"; then exit 1; fi
  [ $failed = 0 ] && { [ $passed -gt 3000 ] || [ "${DIRECTORIES:-}" ]; }
}

for check in ${*:-same layout clean programs}; do "check_$check"; done
