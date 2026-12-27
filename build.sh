#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ "$(uname -s)-$(uname -m)" = Darwin-arm64 ]; then
    case ${1:-} in
        ""|--arm64) ;;
        *) echo "usage: build.sh [--arm64]" >&2; exit 2 ;;
    esac
    exec /usr/bin/clang -arch arm64 -march=armv8.4-a -mmacosx-version-min=13.0 \
        -nostdlib -Wl,-x,-no_data_const,-e,_main src-arm64/panasm.S -lSystem -o panasm-arm64
fi
obj=$(mktemp)
trap 'rm -f "$obj"' EXIT

build() {
    src=$1
    bin=$2
    shift 2
    nasm -f elf64 -Ox -w-reloc-rel-dword -w-reloc-abs-qword -Isrc/ "$src/panasm.asm" -o "$obj"
    ld --nostdlib -static -s --build-id=none -z noexecstack -z noseparate-code "$@" "$obj" -o "$bin"
}

case ${1:-} in
    --avx2) build src-avx2 panasm-avx2 ;;
    --avx512) build src panasm -z nosectionheader ;;
    '') build src-avx2 panasm-avx2; build src panasm -z nosectionheader ;;
    *) echo 'usage: build.sh [--avx2|--avx512]' >&2; exit 2 ;;
esac
