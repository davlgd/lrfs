#!/bin/bash
# Tests steps 4, 5, 8 and 9, and the library of step 6: tests/all.sh DIRECTORY PART..., as root in
# the container of tests/Dockerfile. The other tools of step 6 and the compilers of step 7 only serve
# to make step 8: they are right when the build of the Dockerfile gives the hash of SHA256SUMS.
#
# Builds what the parts need in DIRECTORY, with the archives in DIRECTORY/dist, downloaded if
# they are not there. Each part works in DIRECTORY/PART, which must not exist. The parts, with
# their time on 4 processors:
#   first   the C compiler of step 4, tcc, and the small C library (3 minutes)
#   last    the final system, from other tools, made by Debian's gcc: it must be the one of
#           SHA256SUMS. Then its own tests, in a container with --privileged (1 to 2 hours)
set -eu
here=$(cd "$(dirname "$0")" && pwd)
[ $# -gt 1 ] || { sed -n "2,/^set/s/^# //p" "$here/all.sh"; exit 1; }
mkdir -p "$1/dist"
cd "$1"
shift
sandbox() { python3 -I "$here/chroot.py" "$here/../Dockerfile" dist "$@"; }

for part; do
  [ ! -e "$part" ] || { echo "$PWD/$part exists"; exit 1; }
  case $part in
    first)
      sandbox first sources small tools
      "$here/c.sh" first/small/out
      "$here/c-tools.sh" first/small/out
      "$here/c-tcc.sh" first/small/out first/sources/dist
      "$here/libc.sh" first/tools/tools ;;
    last)
      sandbox last sources
      JOBS=${JOBS:-7} "$here/witness.sh" last/witness last/sources/dist
      "$here/system.sh" last/witness same layout clean programs alone itself libc ;;
    *) echo "$part: not a part"; exit 1 ;;
  esac
done
echo "$*: all passed"
