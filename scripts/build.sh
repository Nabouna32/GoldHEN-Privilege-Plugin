#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build/goldhen-probes"
OUTPUT_DIR="$ROOT_DIR/bin/goldhen-probes"
PS4_KIT_SDK="${PS4_KIT_SDK:-${SDK:-${OO_PS4_TOOLCHAIN:-}}}"
GOLDHEN_SDK="${GOLDHEN_SDK:-${GH_SDK:-}}"
CLANG="${CLANG:-clang-23}"
LD="${LD:-ld.lld-23}"
CREATE_FSELF="${CREATE_FSELF:-create-fself}"
CREATE_GP4="${CREATE_GP4:-}"
PKGTOOL="${PKGTOOL:-}"
PS4_KIT_MODE="${PS4_KIT_MODE:-debug}"

die() { printf 'build: %s\n' "$*" >&2; exit 1; }
need_file() { [[ -f "$1" ]] || die "file not found: $1"; }
need_exe() {
    if [[ "$1" == */* ]]; then
        [[ -x "$1" ]] || die "executable not found: $1"
        printf '%s\n' "$1"
    else
        command -v "$1" || die "command not found on PATH: $1"
    fi
}

[[ -n "$PS4_KIT_SDK" ]] || die "set PS4_KIT_SDK (the exported PS4 Kit SDK)"
[[ -n "$GOLDHEN_SDK" ]] || die "set GOLDHEN_SDK (the GoldHEN Plugin SDK checkout)"
[[ -f "$PS4_KIT_SDK/bin/ps4-kit-cc" ]] || die "PS4 Kit SDK is missing bin/ps4-kit-cc: $PS4_KIT_SDK"
[[ -f "$PS4_KIT_SDK/link.x" ]] || die "PS4 Kit SDK is missing link.x: $PS4_KIT_SDK"
[[ -f "$GOLDHEN_SDK/include/GoldHEN.h" ]] || die "GoldHEN SDK is missing include/GoldHEN.h: $GOLDHEN_SDK"
[[ "$PS4_KIT_MODE" == debug || "$PS4_KIT_MODE" == release ]] || die "PS4_KIT_MODE must be debug or release"

CLANG="$(need_exe "$CLANG")"
LD="$(need_exe "$LD")"
CREATE_FSELF="$(need_exe "$CREATE_FSELF")"
export PS4_KIT_MODE OO_PS4_TOOLCHAIN="$PS4_KIT_SDK"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT="${DOTNET_SYSTEM_GLOBALIZATION_INVARIANT:-1}"

build_plugin() {
    [[ -f "$GOLDHEN_SDK/crt/crtprx.c" ]] || die "GoldHEN SDK is missing crt/crtprx.c"
    [[ -f "$GOLDHEN_SDK/source/GoldHEN.c" ]] || die "GoldHEN SDK is missing source/GoldHEN.c"
    [[ -f "$GOLDHEN_SDK/source/Syscall.c" ]] || die "GoldHEN SDK is missing source/Syscall.c"

    local dir="$BUILD_DIR/plugin"
    local output="$OUTPUT_DIR/plugins/gh_auto_jailbreak.prx"
    mkdir -p "$dir" "$(dirname "$output")"

    local flags=(
        --target=x86_64-pc-freebsd12-elf
        -fPIC -funwind-tables -Wall -Wextra -O2 -c
        -isysroot "$PS4_KIT_SDK"
        -isystem "$PS4_KIT_SDK/include"
        -I"$GOLDHEN_SDK/include"
    )

    "$CLANG" "${flags[@]}" "$ROOT_DIR/plugin_src/gh_auto_jailbreak/source/main.c" -o "$dir/main.o"
    "$CLANG" "${flags[@]}" "$GOLDHEN_SDK/source/GoldHEN.c" -o "$dir/GoldHEN.o"
    "$CLANG" "${flags[@]}" "$GOLDHEN_SDK/source/Syscall.c" -o "$dir/Syscall.o"
    "$CLANG" "${flags[@]}" "$GOLDHEN_SDK/crt/crtprx.c" -o "$dir/crtprx.o"

    "$LD" -m elf_x86_64 -pie --script "$PS4_KIT_SDK/link.x" -e _init --eh-frame-hdr \
        -L"$PS4_KIT_SDK/lib" "$dir/crtprx.o" "$dir/main.o" "$dir/GoldHEN.o" "$dir/Syscall.o" \
        -lSceLibcInternal -lkernel -o "$dir/gh_auto_jailbreak.elf"

    "$CREATE_FSELF" -in="$dir/gh_auto_jailbreak.elf" -out="$dir/gh_auto_jailbreak.oelf" \
        -lib="$output" -libname=gh_auto_jailbreak -paid=0x3800000000000011
    printf 'Built plugin: %s\n' "$output"
}

set_sfo_entry() {
    "$PKGTOOL" sfo_setentry "$1" "$2" --type "$3" --maxsize "$4" --value "$5" >/dev/null
}

build_probe_package() {
    local name="$1" title_id="$2" title="$3" label="$4"
    local stage="$BUILD_DIR/stage/$name"
    local content_id="IV0000-${title_id}_00-${label}"
    local package="$OUTPUT_DIR/packages/$content_id.pkg"

    mkdir -p "$stage/sce_sys" "$OUTPUT_DIR/packages"
    cp "$ROOT_DIR/assets/icon0.png" "$stage/sce_sys/icon0.png"
    "$PKGTOOL" sfo_new "$stage/sce_sys/param.sfo"
    set_sfo_entry "$stage/sce_sys/param.sfo" APP_TYPE Integer 4 1
    set_sfo_entry "$stage/sce_sys/param.sfo" ATTRIBUTE Integer 4 2
    set_sfo_entry "$stage/sce_sys/param.sfo" CATEGORY Utf8 4 gd
    set_sfo_entry "$stage/sce_sys/param.sfo" SYSTEM_VER Integer 4 0
    set_sfo_entry "$stage/sce_sys/param.sfo" APP_VER Utf8 8 01.00
    set_sfo_entry "$stage/sce_sys/param.sfo" CONTENT_ID Utf8 48 "$content_id"
    set_sfo_entry "$stage/sce_sys/param.sfo" DOWNLOAD_DATA_SIZE Integer 4 0
    set_sfo_entry "$stage/sce_sys/param.sfo" TITLE Utf8 128 "$title"
    set_sfo_entry "$stage/sce_sys/param.sfo" TITLE_ID Utf8 12 "$title_id"
    set_sfo_entry "$stage/sce_sys/param.sfo" VERSION Utf8 8 01.00

    (cd "$stage" && "$CREATE_GP4" -out pkg.gp4 -content-id="$content_id" \
        -files "eboot.bin sce_sys/icon0.png sce_sys/param.sfo")
    (cd "$stage" && "$PKGTOOL" pkg_build pkg.gp4 "$OUTPUT_DIR/packages")
    "$PKGTOOL" pkg_validate "$package" >/dev/null
    printf 'Built and validated probe: %s\n' "$package"
}

build_probes() {
    [[ -n "$PKGTOOL" ]] || die "set PKGTOOL to the PS4 Kit PkgTool.Core executable"
    [[ -n "$CREATE_GP4" ]] || die "set CREATE_GP4 to the OpenOrbis create-gp4 executable"
    PKGTOOL="$(need_exe "$PKGTOOL")"
    CREATE_GP4="$(need_exe "$CREATE_GP4")"

    local plain="$BUILD_DIR/probes/plain"
    local sdk="$BUILD_DIR/probes/sdk"
    mkdir -p "$plain" "$sdk"

    "$PS4_KIT_SDK/bin/ps4-kit-cc" "$ROOT_DIR/probes/probe_plain.c" -o "$plain/probe_plain.elf"
    "$PS4_KIT_SDK/bin/ps4-kit-cc" -I"$GOLDHEN_SDK/include" \
        "$ROOT_DIR/probes/probe_sdk.c" "$GOLDHEN_SDK/source/GoldHEN.c" \
        "$GOLDHEN_SDK/source/Syscall.c" -o "$sdk/probe_sdk.elf"

    mkdir -p "$BUILD_DIR/stage/plain" "$BUILD_DIR/stage/sdk"
    "$CREATE_FSELF" -in="$plain/probe_plain.elf" -out="$plain/probe_plain.oelf" \
        -eboot="$BUILD_DIR/stage/plain/eboot.bin" -paid=0x3800000000000011
    "$CREATE_FSELF" -in="$sdk/probe_sdk.elf" -out="$sdk/probe_sdk.oelf" \
        -eboot="$BUILD_DIR/stage/sdk/eboot.bin" -paid=0x3800000000000011

    build_probe_package plain GHPR00001 "GoldHEN Probe Plain" GHPRPLAIN0000000
    build_probe_package sdk GHPR00002 "GoldHEN Probe SDK" GHPRSDK000000000
}

case "${1:-all}" in
    all)
        build_probes
        build_plugin
        ;;
    probes)
        build_probes
        ;;
    plugin)
        build_plugin
        ;;
    *)
        die "usage: $0 [all|probes|plugin]"
        ;;
esac
