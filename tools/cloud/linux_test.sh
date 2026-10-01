#!/usr/bin/env bash
# Install dependencies, configure, build and run the unit tests on Ubuntu 24.04.
#   tools/cloud/linux_test.sh [extra gtest args]
# Env: BUILD_DIR (default build), JOBS (default nproc), SDL3_VERSION, SDL3_PREFIX,
#      SKIP_DEPS=1 to skip apt/SDL3 installation.
# Tests need neither a display nor game data. GameNetworkingSockets is not in apt,
# so the network transport is built out and its socket tests self-skip.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
JOBS="${JOBS:-$(nproc)}"
SDL3_VERSION="${SDL3_VERSION:-3.4.8}"
SDL3_PREFIX="${SDL3_PREFIX:-/opt/sdl3}"
SUDO=""; [ "$(id -u)" -eq 0 ] || SUDO="sudo"

if [ -z "${SKIP_DEPS:-}" ]; then
    export DEBIAN_FRONTEND=noninteractive
    $SUDO apt-get update -qq
    $SUDO apt-get install -y -qq build-essential cmake ninja-build pkg-config git \
        libboost-all-dev libgtest-dev libgmock-dev libmad0-dev libopenal-dev \
        libgl-dev libglu1-mesa-dev xvfb libgl1-mesa-dri \
        libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev \
        libxss-dev libxtst-dev libxrender-dev libxinerama-dev libxkbcommon-dev \
        libwayland-dev libdrm-dev libgbm-dev libegl-dev libasound2-dev libpulse-dev \
        libudev-dev libdecor-0-dev libibus-1.0-dev

    # SDL3 is not packaged for Ubuntu 24.04; build it from source.
    if [ ! -f "$SDL3_PREFIX/lib/pkgconfig/sdl3.pc" ] && ! pkg-config --exists sdl3; then
        src="$(mktemp -d)"
        git clone -q --depth 1 --branch "release-$SDL3_VERSION" https://github.com/libsdl-org/SDL.git "$src/SDL"
        cmake -S "$src/SDL" -B "$src/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_INSTALL_PREFIX="$SDL3_PREFIX" -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
        cmake --build "$src/build" -j"$JOBS"
        $SUDO cmake --install "$src/build"
        rm -rf "$src"
    fi
fi

export PKG_CONFIG_PATH="$SDL3_PREFIX/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="$SDL3_PREFIX/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_LAUNCHER=OFF -DBUILD_TOOLKIT=OFF -DBUILD_DATAMINER=OFF \
    -DBUILD_GFF2JSON=OFF -DBUILD_UNERF=OFF -DBUILD_NCSRUN=OFF -DENABLE_MOVIE=OFF
cmake --build "$BUILD_DIR" --target tests -j"$JOBS"

exec "$BUILD_DIR/bin/tests" --gtest_brief=1 "$@"
