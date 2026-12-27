#!/bin/bash
# Lists what is in a directory, with modes, and hashes or targets: list.sh DIRECTORY
# Two builds are the same when their lists are. Needs Linux. Fails if a file cannot be read.
set -eo pipefail
export LC_ALL=C
cd "$1"
find . -mindepth 1 \( -type l -printf '%P -> %l\n' \) -o \( -type d -printf '%P %m\n' \) \
  -o \( ! -type f -printf '%P is of type %y\n' \) -o -type f -exec bash -c '
    set -e
    for file; do
      hash=$(sha256sum < "$file")
      echo "${file#./} $(stat -c %a "$file") $hash"
    done' bash {} + | sort
