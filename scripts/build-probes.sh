#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build/goldhen-probes"
OUTPUT_DIR="$ROOT_DIR/bin/goldhen-probes"
PS4_KIT_SDK="${PS4_KIT_SDK:-${SDK:-${OO_PS4_TOOLCHAIN:-}}}"
PS4_KIT_SOURCE="${PS4_KIT_SOURCE:-}"
OPENORBIS="${OPENORBIS:-}"
PKGTOOL="${PKGTOOL:-}"
CREATE_FSELF="${CREATE_FSELF:-create-fself}"
CLANG="${CLANG:-clang-23}"
PS4_KIT_MODE="${PS4_KIT_MODE:-debug}"

die() { printf 'build-probes: %s\n' "$*" >&2; exit 1; }
need_exe() {
    if [[ "$1" == */* ]]; then
        [[ -x "$1" ]] || die "executable not found: $1"
        printf '%s\n' "$1"
    else
        command -v "$1" || die "command not found on PATH: $1"
    fi
}

[[ -n "$PS4_KIT_SDK" && -d "$PS4_KIT_SDK" ]] || die "set PS4_KIT_SDK to the active exported PS4 Kit"
[[ -n "$PS4_KIT_SOURCE" && -f "$PS4_KIT_SOURCE/toolchain/export-sdk.py" ]] || die "set PS4_KIT_SOURCE to the PS4-Kit source checkout"
[[ -n "$OPENORBIS" && -x "$OPENORBIS/bin/linux/create-gp4" ]] || die "set OPENORBIS to the OpenOrbis toolchain"
[[ -n "$PKGTOOL" ]] || die "set PKGTOOL to PkgTool.Core"
[[ "$PS4_KIT_MODE" == debug || "$PS4_KIT_MODE" == release ]] || die "PS4_KIT_MODE must be debug or release"

CLANG="$(need_exe "$CLANG")"
CREATE_FSELF="$(need_exe "$CREATE_FSELF")"
PKGTOOL="$(need_exe "$PKGTOOL")"
export PATH="$(dirname "$CLANG"):$PATH"
export PS4_KIT_MODE OO_PS4_TOOLCHAIN="$PS4_KIT_SDK"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT="${DOTNET_SYSTEM_GLOBALIZATION_INVARIANT:-1}"

prepare_runtime_sdk() {
    local mode="$1"
    local runtime_dir="$BUILD_DIR/runtime-$mode"
    local sdk_variant="$BUILD_DIR/sdk-goldhen-$mode"

    [[ "$mode" == on || "$mode" == off ]] || die "invalid runtime mode: $mode"
    [[ "$runtime_dir" == "$BUILD_DIR/"* && "$sdk_variant" == "$BUILD_DIR/"* ]] || die "unsafe generated path"
    [[ ! -L "$BUILD_DIR" && ! -L "$runtime_dir" && ! -L "$sdk_variant" ]] || die "refusing symlinked build paths"

    rm -rf -- "$runtime_dir" "$sdk_variant"
    PATH="$(dirname "$CLANG"):$PATH" python3 -B "$PS4_KIT_SOURCE/toolchain/export-sdk.py" runtime \
        --sdk "$PS4_KIT_SDK" --output "$runtime_dir" --goldhen-startup "$mode"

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
}

build_one() {
    local mode="$1"
    local title_id="$2"
    local title="$3"
    local label="$4"
    local report="$5"
    local variant="$BUILD_DIR/sdk-goldhen-$mode"
    local stage="$BUILD_DIR/stage/$mode"
    local elf="$BUILD_DIR/$mode/probe.elf"
    local package="$OUTPUT_DIR/packages/IV0000-${title_id}_00-${label}.pkg"

    "$variant/bin/ps4-kit-cc" -DPROBE_NAME="\"goldhen_startup_$mode\"" -DPROBE_REPORT_PATH="\"$report\"" "$ROOT_DIR/probes/probe_startup.c" -o "$elf"
    mkdir -p "$BUILD_DIR/$mode" "$stage/sce_sys" "$OUTPUT_DIR/packages"
        "$ROOT_DIR/probes/probe_startup.c" -o "$elf"
    "$CREATE_FSELF" -in="$elf" -out="$BUILD_DIR/$mode/probe.oelf" \
        -eboot="$stage/eboot.bin" -paid=0x3800000000000011
    cp "$ROOT_DIR/assets/icon0.png" "$stage/sce_sys/icon0.png"
    OPENORBIS="$OPENORBIS" PKGTOOL="$PKGTOOL" GP4_FILES_MODE=1 \
        bash "$PS4_KIT_SOURCE/scripts/make-pkg.sh" "$stage" "$title_id" "$title" 01.01 "$label" "$OUTPUT_DIR/packages"
    "$PKGTOOL" pkg_validate "$package" >/dev/null
    printf 'Built and validated probe: %s\n' "$package"
}

mkdir -p "$BUILD_DIR" "$OUTPUT_DIR/packages"
prepare_runtime_sdk off
prepare_runtime_sdk on
build_one off GHPR00001 "GoldHEN Startup Off" GHPRPLAIN0000000 /data/gh_probe_startup_off.txt
build_one on GHPR00002 "GoldHEN Startup On" GHPRSDK000000000 /data/gh_probe_startup_on.txt
