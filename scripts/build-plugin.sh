#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
RUN_ID="$(date -u +%Y%m%dT%H%M%SZ)-${RANDOM}"
BUILD_DIR="${PLUGIN_BUILD_DIR:-$ROOT_DIR/build/gh-auto-jailbreak/$RUN_ID}"
OUTPUT_DIR="${PLUGIN_OUTPUT_DIR:-$ROOT_DIR/bin/gh-auto-jailbreak/$RUN_ID}"
PS4_KIT_SDK="${PS4_KIT_SDK:-${OO_PS4_TOOLCHAIN:-}}"
GOLDHEN_SDK="${GOLDHEN_SDK:-${GH_SDK:-}}"
CLANG="${CLANG:-clang-23}"
LD="${LD:-ld.lld-23}"
CREATE_FSELF="${CREATE_FSELF:-create-fself}"

fail() { printf 'build-plugin: %s\n' "$*" >&2; exit 1; }
need_file() { [[ -f "$1" ]] || fail "required file not found: $1"; }
need_exe() {
    if [[ "$1" == */* ]]; then
        [[ -x "$1" ]] || fail "executable not found: $1"
        printf '%s\n' "$1"
    else
        command -v "$1" || fail "command not found on PATH: $1"
    fi
}

[[ -n "$PS4_KIT_SDK" ]] || fail 'set PS4_KIT_SDK to the exported PS4-Kit SDK'
[[ -n "$GOLDHEN_SDK" ]] || fail 'set GOLDHEN_SDK to the GoldHEN Plugin SDK checkout'
need_file "$PS4_KIT_SDK/link.x"
need_file "$GOLDHEN_SDK/include/Common.h"
need_file "$GOLDHEN_SDK/source/GoldHEN.c"
need_file "$GOLDHEN_SDK/source/Syscall.c"
need_file "$GOLDHEN_SDK/crt/crtprx.c"
[[ ! -e "$BUILD_DIR" && ! -e "$OUTPUT_DIR" ]] || fail 'refusing to overwrite an existing build; choose new PLUGIN_BUILD_DIR and PLUGIN_OUTPUT_DIR'

CLANG="$(need_exe "$CLANG")"
LD="$(need_exe "$LD")"
CREATE_FSELF="$(need_exe "$CREATE_FSELF")"

export OO_PS4_TOOLCHAIN="$PS4_KIT_SDK"

mkdir -p "$BUILD_DIR" "$OUTPUT_DIR"
flags=(
    --target=x86_64-pc-freebsd12-elf
    -isysroot "$PS4_KIT_SDK"
    -isystem "$PS4_KIT_SDK/include"
    -I"$GOLDHEN_SDK/include"
    -fPIC -funwind-tables -Wall -Wextra
    -D__FINAL__=1 -D__USE_PRINTF__ -c
)

"$CLANG" "${flags[@]}" "$ROOT_DIR/plugin_src/gh_auto_jailbreak/source/main.c" -o "$BUILD_DIR/main.o"
"$CLANG" "${flags[@]}" "$GOLDHEN_SDK/source/GoldHEN.c" -o "$BUILD_DIR/GoldHEN.o"
"$CLANG" "${flags[@]}" "$GOLDHEN_SDK/source/Syscall.c" -o "$BUILD_DIR/Syscall.o"
"$CLANG" "${flags[@]}" "$GOLDHEN_SDK/crt/crtprx.c" -o "$BUILD_DIR/crtprx.o"
"$LD" -m elf_x86_64 -pie --script "$PS4_KIT_SDK/link.x" -e _init --eh-frame-hdr \
    -L"$PS4_KIT_SDK/lib" "$BUILD_DIR/crtprx.o" "$BUILD_DIR/main.o" \
    "$BUILD_DIR/GoldHEN.o" "$BUILD_DIR/Syscall.o" \
    -lSceLibcInternal -lkernel -o "$BUILD_DIR/gh_auto_jailbreak.elf"

FINAL_PRX="$OUTPUT_DIR/gh_auto_jailbreak.prx"
"$CREATE_FSELF" -in="$BUILD_DIR/gh_auto_jailbreak.elf" \
    -out="$BUILD_DIR/gh_auto_jailbreak.oelf" \
    -lib="$FINAL_PRX" -libname=gh_auto_jailbreak -paid=0x3800000000000011
[[ -s "$FINAL_PRX" ]] || fail 'create-fself did not produce the final .prx'
printf 'Built GoldHEN plugin PRX: %s\n' "$FINAL_PRX"
printf 'Intermediate ELF/oelf files: %s\n' "$BUILD_DIR"