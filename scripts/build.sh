#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build/goldhen-probes"
OUTPUT_DIR="$ROOT_DIR/bin/goldhen-probes"
PS4_KIT_SDK="${PS4_KIT_SDK:-${SDK:-${OO_PS4_TOOLCHAIN:-}}}"
PS4_KIT_SOURCE="${PS4_KIT_SOURCE:-}"
PS4_KIT_RUNTIME_OFF="${PS4_KIT_RUNTIME_OFF:-}"
PS4_KIT_RUNTIME_ON="${PS4_KIT_RUNTIME_ON:-$HOME/dev/build/goldhen-probes/runtime-on-source}"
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
export PATH="$(dirname "$CLANG"):$PATH"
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

build_probe_package() {
    local name="$1" title_id="$2" title="$3" label="$4"
    local stage="$BUILD_DIR/stage/$name"
    local package="$OUTPUT_DIR/packages/IV0000-${title_id}_00-${label}.pkg"

    mkdir -p "$stage/sce_sys" "$OUTPUT_DIR/packages"
    cp "$ROOT_DIR/assets/icon0.png" "$stage/sce_sys/icon0.png"
    OPENORBIS="$OPENORBIS" PKGTOOL="$PKGTOOL" GP4_FILES_MODE=1 \
        bash "$PS4_KIT_SOURCE/scripts/make-pkg.sh" "$stage" "$title_id" "$title" 01.01 "$label" "$OUTPUT_DIR/packages"
    "$PKGTOOL" pkg_validate "$package" >/dev/null
    printf 'Built and validated probe: %s\n' "$package"
}
prepare_runtime_sdk() {
    local mode="$1" runtime_dir="$2"
    [[ -n "$PS4_KIT_SOURCE" ]] || die "set PS4_KIT_SOURCE to the existing PS4-Kit checkout in WSL"
    [[ -f "$PS4_KIT_SOURCE/toolchain/export-sdk.py" ]] || die "PS4_KIT_SOURCE is not a PS4-Kit checkout: $PS4_KIT_SOURCE"
    [[ "$mode" == on || "$mode" == off ]] || die "runtime mode must be on or off"
    [[ -n "$runtime_dir" ]] || die "set a runtime output path for mode $mode"
    [[ "$runtime_dir" == /* && ! -L "$runtime_dir" ]] || die "runtime output must be an absolute, non-symlink WSL path"

    [[ "$runtime_dir" != "/" && "$runtime_dir" != "$PS4_KIT_SDK" && "$runtime_dir" != "$PS4_KIT_SOURCE" ]] || die "unsafe runtime output path: $runtime_dir"
    [[ ! -L "$runtime_dir" ]] || die "refusing a symlinked runtime output: $runtime_dir"
    rm -rf -- "$runtime_dir"
    mkdir -p "$(dirname "$runtime_dir")"
    PATH="$(dirname "$CLANG"):$PATH" python3 -B "$PS4_KIT_SOURCE/toolchain/export-sdk.py" runtime \
        --sdk "$PS4_KIT_SDK" --output "$runtime_dir" --goldhen-startup "$mode" >&2

    local sdk_variant="$BUILD_DIR/sdk-goldhen-$mode"
    [[ "$sdk_variant" == "$BUILD_DIR/"* ]] || die "unsafe generated SDK path"
    [[ ! -L "$BUILD_DIR" && ! -L "$sdk_variant" ]] || die "refusing to build through a symlinked output directory"
    rm -rf -- "$sdk_variant"
    mkdir -p "$sdk_variant/bin" "$sdk_variant/lib"
    local entry name
    for entry in "$PS4_KIT_SDK"/*; do
        name="${entry##*/}"
        [[ "$name" == bin || "$name" == lib ]] && continue
        ln -s "$entry" "$sdk_variant/$name"
    done
    for entry in "$PS4_KIT_SDK/bin"/*; do
        name="${entry##*/}"
        if [[ "$name" == ps4-kit-cc || "$name" == ps4-kit-c++ ]]; then
            cp "$entry" "$sdk_variant/bin/$name"
        else
            ln -s "$entry" "$sdk_variant/bin/$name"
        fi
    done
    cp -as "$PS4_KIT_SDK/lib/." "$sdk_variant/lib/"
    rm "$sdk_variant/lib/kit-core.o"
    cp "$runtime_dir/lib/kit-core.o" "$sdk_variant/lib/kit-core.o"
    printf '%s\n' "$sdk_variant"
}
build_probes() {
    [[ -n "$PKGTOOL" ]] || die "set PKGTOOL to the PS4 Kit PkgTool.Core executable"
    [[ -n "$OPENORBIS" ]] || die "set OPENORBIS to the OpenOrbis toolchain used for packaging"
    [[ -x "$OPENORBIS/bin/linux/create-gp4" ]] || die "OpenOrbis is missing bin/linux/create-gp4: $OPENORBIS"
    PKGTOOL="$(need_exe "$PKGTOOL")"

    local sdk_off sdk_on
    sdk_off="$(prepare_runtime_sdk off "$PS4_KIT_RUNTIME_OFF")"
    sdk_on="$(prepare_runtime_sdk on "$PS4_KIT_RUNTIME_ON")"
    local off="$BUILD_DIR/probes/startup-off"
    local on="$BUILD_DIR/probes/startup-on"
    mkdir -p "$off" "$on"

    "$sdk_off/bin/ps4-kit-cc" -DPROBE_NAME=\"goldhen_startup_off\" \
        -DPROBE_REPORT_PATH=\"/data/gh_probe_startup_off.txt\" \
        "$ROOT_DIR/probes/probe_startup.c" -o "$off/probe_startup_off.elf"
    "$sdk_on/bin/ps4-kit-cc" -DPROBE_NAME=\"goldhen_startup_on\" \
        -DPROBE_REPORT_PATH=\"/data/gh_probe_startup_on.txt\" \
        "$ROOT_DIR/probes/probe_startup.c" -o "$on/probe_startup_on.elf"

    mkdir -p "$BUILD_DIR/stage/startup_off" "$BUILD_DIR/stage/startup_on"
    "$CREATE_FSELF" -in="$off/probe_startup_off.elf" -out="$off/probe_startup_off.oelf" \
        -eboot="$BUILD_DIR/stage/startup_off/eboot.bin" -paid=0x3800000000000011
    "$CREATE_FSELF" -in="$on/probe_startup_on.elf" -out="$on/probe_startup_on.oelf" \
        -eboot="$BUILD_DIR/stage/startup_on/eboot.bin" -paid=0x3800000000000011

    build_probe_package startup_off GHPR00001 "GoldHEN Startup Off" GHPRPLAIN0000000
    build_probe_package startup_on GHPR00002 "GoldHEN Startup On" GHPRSDK000000000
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
