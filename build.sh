#!/bin/sh
# Runs the first four steps, from the seed to cc. Usage: build.sh OUTPUT_DIRECTORY
# The Dockerfile runs the same commands without any shell or other program, then the others.
set -eu
mkdir -p "${1:?usage: build.sh OUTPUT_DIRECTORY}"
out=$(cd "$1" && pwd)
cd "$(dirname "$0")"
rm -f "$out/seed" "$out/hex1" "$out/asm" "$out/cc" "$out/hello"

00-seed/seed "$out/seed" 00-seed/seed.hex0
"$out/seed" "$out/hex1" 01-hex1/hex1.hex0
"$out/hex1" "$out/asm" 02-asm/asm.hex1
"$out/asm" "$out/cc" 03-cc/x86.def 03-cc/cc.asm
"$out/cc" "$out/hello" examples/hello.c
