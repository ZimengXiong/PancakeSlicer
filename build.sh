#!/bin/sh
set -eu
cd "$(dirname "$0")"
obj=$(mktemp)
trap 'rm -f "$obj"' EXIT
nasm -f elf64 -Ox -Isrc/ src/panasm.asm -o "$obj"
ld -static -s --build-id=none -z noexecstack -z noseparate-code "$obj" -o panasm
