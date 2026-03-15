#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

TOOLCHAIN_ROOT="${TOOLCHAIN_ROOT:-${REPO_ROOT}/_toolchains/armv7-eabihf--musl--stable-2018.11-1}"
TOOLCHAIN_TRIPLET="${TOOLCHAIN_TRIPLET:-arm-buildroot-linux-musleabihf}"
SDL2_VERSION="${SDL2_VERSION:-2.30.11}"
SDL2_PREFIX="${SDL2_PREFIX:-${REPO_ROOT}/_third_party/sdl2-musl-armv7}"
SDL2_BUILD_ROOT="${SDL2_BUILD_ROOT:-/tmp/sdl2-musl-build}"

CC="${TOOLCHAIN_ROOT}/bin/${TOOLCHAIN_TRIPLET}-gcc"
CXX="${TOOLCHAIN_ROOT}/bin/${TOOLCHAIN_TRIPLET}-g++"
AR="${TOOLCHAIN_ROOT}/bin/${TOOLCHAIN_TRIPLET}-ar"
RANLIB="${TOOLCHAIN_ROOT}/bin/${TOOLCHAIN_TRIPLET}-ranlib"
STRIP="${TOOLCHAIN_ROOT}/bin/${TOOLCHAIN_TRIPLET}-strip"

ARCHIVE="${SDL2_BUILD_ROOT}/SDL2-${SDL2_VERSION}.tar.gz"
SRC_DIR="${SDL2_BUILD_ROOT}/SDL2-${SDL2_VERSION}"
URL="https://github.com/libsdl-org/SDL/releases/download/release-${SDL2_VERSION}/SDL2-${SDL2_VERSION}.tar.gz"

if [[ ! -x "${CC}" ]]; then
  echo "missing musl cross compiler: ${CC}" >&2
  exit 2
fi

mkdir -p "${SDL2_BUILD_ROOT}"

if [[ ! -f "${ARCHIVE}" ]]; then
  echo "[phase8] downloading SDL2 ${SDL2_VERSION}"
  curl -L --fail -o "${ARCHIVE}" "${URL}"
fi

rm -rf "${SRC_DIR}"
tar -xf "${ARCHIVE}" -C "${SDL2_BUILD_ROOT}"

echo "[phase8] configuring SDL2 for ${TOOLCHAIN_TRIPLET}"
cd "${SRC_DIR}"
export PATH="${TOOLCHAIN_ROOT}/bin:${PATH}"
export CC CXX AR RANLIB STRIP

./configure \
  --host="${TOOLCHAIN_TRIPLET}" \
  --prefix="${SDL2_PREFIX}" \
  --disable-shared \
  --enable-static

echo "[phase8] building SDL2"
make -j"$(nproc)"

echo "[phase8] installing SDL2 to ${SDL2_PREFIX}"
make install

echo "[phase8] SDL2 build complete"
echo "[phase8] libdir: ${SDL2_PREFIX}/lib"
