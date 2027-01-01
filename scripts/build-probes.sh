#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
RUN_ID="$(date -u +%Y%m%dT%H%M%SZ)-${RANDOM}"
BUILD_DIR="${PROBE_BUILD_DIR:-$ROOT_DIR/build/goldhen-probes-v2/$RUN_ID}"
OUTPUT_DIR="${PROBE_OUTPUT_DIR:-$ROOT_DIR/bin/goldhen-probes-v2/$RUN_ID}"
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
    local runtime_dir="$BUILD_DIR/runtime"
    local sdk_variant="$BUILD_DIR/sdk-runtime"

    [[ "$runtime_dir" == "$BUILD_DIR/"* && "$sdk_variant" == "$BUILD_DIR/"* ]] || die "unsafe generated path"
    [[ ! -L "$BUILD_DIR" && ! -L "$runtime_dir" && ! -L "$sdk_variant" ]] || die "refusing symlinked build paths"

    PATH="$(dirname "$CLANG"):$PATH" python3 -B "$PS4_KIT_SOURCE/toolchain/export-sdk.py" runtime \
        --sdk "$PS4_KIT_SDK" --output "$runtime_dir"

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
build_module_witness() {
    local module_dir="$BUILD_DIR/module-witness"
    export SDK="$PS4_KIT_SDK" LLVM="$(dirname "$CLANG")" OPENORBIS
    bash "$PS4_KIT_SOURCE/samples/module-check/build.sh" \
        "$module_dir" "$ROOT_DIR/probes/module_witness.c" libGHProbeWitness gh_probe_witness_marker
    cp "$module_dir/libGHProbeWitness.prx" "$module_dir/gh_probe_witness.prx"
}

build_one() {
    local mode="$1"
    local title_id="$2"
    local title="$3"
    local label="$4"
    local report="$5"
    local fallback_report="$6"
    local variant="$BUILD_DIR/sdk-runtime"
    local stage="$BUILD_DIR/stage/$mode"
    local build_id=unknown
    local build_state=unknown
    if git -C "$ROOT_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        build_id="$(git -C "$ROOT_DIR" rev-parse --short=12 HEAD)"
        build_state=clean
        if [[ -n "$(git -C "$ROOT_DIR" status --porcelain=v1 --untracked-files=all -- Makefile assets probes scripts/build-probes.sh)" ]]; then
            build_state=dirty
        fi
    fi
    local elf="$BUILD_DIR/$mode/probe.elf"
    local package="$OUTPUT_DIR/packages/IV0000-${title_id}_00-${label}.pkg"

    mkdir -p "$BUILD_DIR/$mode" "$stage/sce_sys" "$stage/sce_module" "$OUTPUT_DIR/packages"
    cp "$BUILD_DIR/module-witness/gh_probe_witness.prx" "$stage/sce_module/gh_probe_witness.prx"
    "$variant/bin/ps4-kit-cc" \
        "-DPROBE_NAME=\"goldhen_privilege_$mode\"" \
        "-DPROBE_BUILD_ID=\"$build_id\"" \
        "-DPROBE_TREE_STATE=\"$build_state\"" \
        "-DPROBE_MODULE_PATH=\"/app0/sce_module/gh_probe_witness.prx\"" \
        "-DPROBE_REPORT_PATH=\"$report\"" \
        "-DPROBE_FALLBACK_REPORT_PATH=\"$fallback_report\"" \
        "$ROOT_DIR/probes/probe_privileged_diff.c" -o "$elf"
    "$CREATE_FSELF" -in="$elf" -out="$BUILD_DIR/$mode/probe.oelf" \
        -eboot="$stage/eboot.bin" -paid=0x3800000000000011
    cp "$ROOT_DIR/assets/icon0.png" "$stage/sce_sys/icon0.png"
    OPENORBIS="$OPENORBIS" PKGTOOL="$PKGTOOL" GP4_FILES_MODE=1 \
        bash "$PS4_KIT_SOURCE/scripts/make-pkg.sh" "$stage" "$title_id" "$title" 01.07 "$label" "$OUTPUT_DIR/packages"
    "$PKGTOOL" pkg_validate "$package" >/dev/null
    printf 'Built and validated probe: %s\n' "$package"
}

[[ ! -e "$BUILD_DIR" && ! -e "$OUTPUT_DIR" ]] || die "refusing to overwrite an existing probe build; choose new PROBE_BUILD_DIR and PROBE_OUTPUT_DIR"
mkdir -p "$BUILD_DIR" "$OUTPUT_DIR/packages"
prepare_runtime_sdk
build_module_witness
build_one off GHPR00001 "GoldHEN Probe Privileges Off" GHPRPLAIN0000000 /data/gh_probe_privileges_off_v107 /savedata0/gh_probe_privileges_off_v107
build_one on GHPR00002 "GoldHEN Probe Privileges On" GHPRSDK000000000 /data/gh_probe_privileges_on_v107 /savedata0/gh_probe_privileges_on_v107
