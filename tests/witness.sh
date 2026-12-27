#!/bin/bash
# Steps 8 and 9 from other tools: as root on a throwaway Debian system with gcc and g++,
# tests/witness.sh DIRECTORY ARCHIVES. DIRECTORY must not exist: it becomes the sandbox in which
# 08-system/build runs, with the archives of the directory ARCHIVES. The final system is then in
# DIRECTORY/system/x86_64-pc-linux-gnu.
#
# The programs of /tools, which steps 4 to 7 make with our compilers, are made here by Debian's
# gcc, which also takes the place of GCC 5.5. The new system must be the same, byte for byte.
# BusyBox is common to both ways: this comparison does not show what its commands would do wrong.
# JOBS is the number of parallel jobs, 4 by default.
set -eu
repository=$(cd "$(dirname "$0")/.." && pwd)
archives=$(cd "$2" && pwd)
mkdir "$1" "$1.work"
root=$(cd "$1" && pwd)
work=$root.work
target=x86_64-pc-linux-gnu
export JOBS=${JOBS:-4} LC_ALL=C TZ=UTC0

# The compilers of /tools only make static programs. libtool would remove a simple option.
names=$work/names
mkdir "$names"
for name in gcc g++; do
  printf '#!/bin/sh\nexec /usr/bin/%s -static "$@"\n' $name > "$names/$name"
  chmod 755 "$names/$name"
done

busybox() {
  mkdir busybox
  cd busybox
  tar xf "$archives/busybox.tar" --strip-components=1
  make defconfig
  sed -i -e 's/.*CONFIG_STATIC is not set/CONFIG_STATIC=y/' \
    -e 's/^CONFIG_TC=y/# CONFIG_TC is not set/' .config      # not with recent headers of Linux
  (yes '' || true) | make oldconfig
  make -j$JOBS busybox
  cp busybox "$root/tools/bin/"
  for name in $(./busybox --list); do
    [ -e "$root/tools/bin/$name" ] || ln -s busybox "$root/tools/bin/$name"
  done
}

ordinary() {                           # NAME OPTION...
  mkdir -p "$1" "$1.build"
  tar xf "$archives/$1.tar" -C "$1" --strip-components=1
  cd "$1.build"
  M4=/tools/bin/m4 "../$1/configure" --prefix=/tools --build=x86_64-build-linux-gnu \
    --disable-nls "${@:2}"
  make -j$JOBS MAKEINFO=true
  make install MAKEINFO=true DESTDIR="$root"
}

without_extensions() {                 # the configure of gawk still changes this file
  mkdir -p "$1.build/extension"
  touch "$1.build/extension/Makefile"
  ordinary "$@" --disable-extensions
}

part() {                               # COMMAND...: in the directory of the work, with a log
  name=$* log=$work/$1-${2:-}.log      # not local: the trap runs after the function
  trap 'if [ $? != 0 ]; then tail -n 30 "$log"; echo "witness: $name failed"; fi' EXIT
  cd "$work"
  export PATH=$names:$PATH CFLAGS="-O2 -w"
  "$@" > "$log" 2>&1
}
# When one fails, the others stop, with all their programs: each one is a group of processes.
set -m
trap 'for job in $(jobs -p); do kill -- -$job 2> /dev/null || true; done' EXIT
mkdir -p "$root/tools/bin"
part busybox &
part ordinary make --without-guile &
part ordinary m4 &
part ordinary bison &
part without_extensions gawk --disable-pma &
part ordinary binutils --target=$target --with-sysroot=/system/$target --disable-shared \
  --disable-gprofng --enable-deterministic-archives &
for i in 1 2 3 4 5 6; do wait -n; done
ln -sf gawk "$root/tools/bin/awk"
trap - EXIT
set +m
echo "witness: the tools are ready"

mkdir -p "$root"/{build,dev,dist,src}
mknod -m 666 "$root/dev/null" c 1 3
cp -r "$repository/08-system" "$repository/licenses.sh" "$root/src/"
cp "$archives"/* "$root/dist/"
build() { env -i JOBS="$JOBS" /usr/sbin/chroot "$root" /tools/bin/sh /src/08-system/build "$@"; }

# Debian's compilers, for the first of the two GCC only.
cp -a /usr "$root/usr"
for name in bin lib lib64; do ln -s usr/$name "$root/$name"; done
cp "$names"/* "$root/tools/bin/"
for name in ar as ld nm objcopy objdump ranlib readelf strip; do
  ln -sf /usr/bin/$name "$root/tools/bin/$name"
done
build 1-sources 2-gcc
rm "${root:?}/tools/bin/gcc" "${root:?}/tools/bin/g++"
rm "${root:?}/bin" "${root:?}/lib" "${root:?}/lib64"
rm -r "${root:?}/usr"
for file in "$root/tools/$target/bin"/*; do
  ln -sf "../$target/bin/${file##*/}" "$root/tools/bin/${file##*/}"
done
if find "$root/tools" -type f -perm -100 -exec readelf -l {} \; 2> /dev/null | grep INTERP; then
  echo "witness: a program of /tools is not static"; exit 1
fi

build 3-headers 4-glibc 5-libraries 6-binutils 7-bash 8-gcc
rm -r "${work:?}"

base=$root/base
cp -a "$root/system/$target" "$base"
mkdir -p "$base"/{build,dev,src,tools/bin}
mknod -m 666 "$base/dev/null" c 1 3
cp "$root"/tools/bin/{busybox,make} "$base/tools/bin/"
cp -r "$repository/09-base" "$repository"/{LICENSE,licenses.sh} "$base/src/"
cp -r "$root/dist" "$base/"
env -i JOBS="$JOBS" /usr/sbin/chroot "$base" /bin/sh /src/09-base/build
"$repository/tests/list.sh" "$base/system" > "$root/base.list"
cp -a "$base/system/." "$root/system/$target/"
rm -r "${base:?}"
