#!/bin/bash
# Makes the files of a release, on Linux: ./release.sh SYSTEM DIST OUT
#   SYSTEM  what docker build --output SYSTEM . writes
#   DIST    the directory dist of what docker build --target sources --output DIRECTORY . writes
#   OUT     a new directory, for the two archives and their checksums. The text goes to OUT.md
# The same commit gives the same bytes.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# = 3 ] || { sed -n "2,/^set/s/^# //p" "$here/release.sh"; exit 1; }
system=$1 dist=$2 out=$3
export LC_ALL=C TZ=UTC0

git -C "$here" diff --quiet HEAD || { echo "some changes are not committed"; exit 1; }
chmod 755 "$system"                    # Docker makes it for its user only
mkdir "$out" "$out.tmp"
"$here/tests/list.sh" "$system" > "$out.tmp/system.list"
(cd "$out.tmp" && grep '  system.list$' "$here/SHA256SUMS" | sha256sum -c)
version=$(sed -n 's/^VERSION_ID=//p' "$system/usr/lib/os-release")
date=$(date -d "${version%.*}" +%s)
pack() {
  tar --sort=name --format=gnu --mtime="@$date" --owner=0 --group=0 --numeric-owner \
    --hard-dereference -cf - "$@"
}

# With several threads, the result would depend on their number.
pack -C "$system" . | xz -9 -T1 > "$out/lrfs-$version-x86_64.tar.xz"

# This repository, and all that its Dockerfile downloads, with the official names.
name=lrfs-$version-sources
mkdir -p "$out.tmp/$name/dist"
git -C "$here" archive --prefix="$name/lrfs/" HEAD | tar -xf - -C "$out.tmp"
programs=
while read -r _ checksum url file; do
  echo "${checksum#--checksum=sha256:}  $dist/${file#/dist/}" | sha256sum -c --quiet
  cp "$dist/${file#/dist/}" "$out.tmp/$name/dist/${url##*/}"
  file=${file#/dist/}
  if [ -d "$system/usr/share/licenses/${file%.tar}" ]; then
    url=${url##*/}
    url=${url%.tar.*}
    programs+="${programs:+, }${url%-*} ${url##*-}"
  fi
done < <(grep '^ADD ' "$here/Dockerfile")
pack --mode=u=rwX,go=rX -C "$out.tmp" "$name" > "$out/$name.tar"

(cd "$out" && sha256sum lrfs-* > SHA256SUMS)
sed "s/VERSION/$version/g; s/PROGRAMS/$programs/" "$here/.github/release.md" > "$out.md"
rm -r "${out:?}.tmp"
