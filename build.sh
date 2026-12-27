#!/bin/sh
set -eu
cd "$(dirname "$0")"
obj=$(mktemp)
trap 'rm -f "$obj"' EXIT
nasm -f elf64 -Ox -w-reloc-rel-dword -w-reloc-abs-qword -Isrc/ src/panasm.asm -o "$obj"
ld --nostdlib -static -s --build-id=none -z noexecstack -z noseparate-code -z nosectionheader "$obj" -o panasm
