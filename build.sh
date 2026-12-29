#!/usr/bin/env bash
set -Eeuo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_NAME="$(basename "$PROJECT_ROOT")"

if [[ -z "${EDK2_ROOT:-}" ]]; then
    echo "Set EDK2_ROOT to an EDK II source checkout." >&2
    exit 2
fi

EDK2_ROOT="$(cd "$EDK2_ROOT" && pwd)"
if [[ ! -f "$EDK2_ROOT/edksetup.sh" || \
      ! -f "$EDK2_ROOT/BaseTools/BuildEnv" || \
      ! -f "$EDK2_ROOT/MdePkg/MdePkg.dec" || \
      ! -f "$EDK2_ROOT/EmbeddedPkg/EmbeddedPkg.dec" ]]; then
    echo "EDK2_ROOT must contain edksetup.sh, BaseTools, MdePkg, and EmbeddedPkg." >&2
    exit 2
fi

BUILD_WORKSPACE="${BUILD_WORKSPACE:-$PROJECT_ROOT/.build/workspace}"
mkdir -p "$BUILD_WORKSPACE"
BUILD_WORKSPACE="$(cd "$BUILD_WORKSPACE" && pwd)"
ln -sfn "$PROJECT_ROOT" "$BUILD_WORKSPACE/$PROJECT_NAME"

export WORKSPACE="$BUILD_WORKSPACE"
export CONF_PATH="$BUILD_WORKSPACE/Conf"
export EDK_TOOLS_PATH="$EDK2_ROOT/BaseTools"
export PACKAGES_PATH="$BUILD_WORKSPACE:$EDK2_ROOT${PACKAGES_PATH:+:$PACKAGES_PATH}"
export GCC5_AARCH64_PREFIX="${GCC5_AARCH64_PREFIX:-aarch64-linux-gnu-}"
export PYTHON_COMMAND="${PYTHON_COMMAND:-python3}"
mkdir -p "$CONF_PATH"

cd "$BUILD_WORKSPACE"
# shellcheck source=/dev/null
source "$EDK2_ROOT/edksetup.sh"

build -j2 -s -n 0 -a AARCH64 -t GCC5 \
    -p "$PROJECT_ROOT/S2MPU08RtcPkg.dsc" \
    "$@"
