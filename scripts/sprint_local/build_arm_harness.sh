#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

TOOLCHAIN_ROOT="${TOOLCHAIN_ROOT:-${REPO_ROOT}/_toolchains/armv7-eabihf--musl--stable-2018.11-1}"
TOOLCHAIN_TRIPLET="${TOOLCHAIN_TRIPLET:-arm-buildroot-linux-musleabihf}"
MUSL_SYSROOT="${MUSL_SYSROOT:-${TOOLCHAIN_ROOT}/${TOOLCHAIN_TRIPLET}/sysroot}"

CC="${CC:-${TOOLCHAIN_ROOT}/bin/${TOOLCHAIN_TRIPLET}-gcc}"
CXX="${CXX:-${TOOLCHAIN_ROOT}/bin/${TOOLCHAIN_TRIPLET}-g++}"

HARNESS_SRC="${REPO_ROOT}/test/harness/arm_sprint_local/mini_sprint_host.c"
STATIC_LIB="${REPO_ROOT}/bin/arm-sprint/libjzintv_boolib.a"
OUT_DIR="${REPO_ROOT}/bin/arm-sprint"
OUT_BIN="${OUT_DIR}/mini_sprint_host"
OUT_OBJ="${OUT_DIR}/mini_sprint_host.o"
HARNESS_LINK_STATIC="${HARNESS_LINK_STATIC:-1}"

SPRINT_SDL2_LIBDIR="${SPRINT_SDL2_LIBDIR:-${MUSL_SYSROOT}/usr/lib}"

if [[ ! -f "${HARNESS_SRC}" ]]; then
  echo "missing harness source: ${HARNESS_SRC}" >&2
  exit 2
fi

if [[ ! -f "${STATIC_LIB}" ]]; then
  echo "missing static library: ${STATIC_LIB}" >&2
  echo "build it first: make -C ${REPO_ROOT}/src -f Makefile.rpi_sdl2 CROSS_SPRINT=1 SPRINT_LIBC=musl jzIntvA" >&2
  exit 3
fi

if [[ ! -x "${CC}" ]]; then
  echo "missing compiler: ${CC}" >&2
  exit 4
fi

if [[ ! -x "${CXX}" ]]; then
  echo "missing linker compiler: ${CXX}" >&2
  exit 5
fi

if [[ ! -f "${SPRINT_SDL2_LIBDIR}/libSDL2.so" && ! -f "${SPRINT_SDL2_LIBDIR}/libSDL2.a" ]]; then
  echo "missing ARM SDL2 in selected lib directory: ${SPRINT_SDL2_LIBDIR}" >&2
  echo "set SPRINT_SDL2_LIBDIR to a directory containing libSDL2.so or libSDL2.a for the same toolchain/ABI" >&2
  exit 6
fi

mkdir -p "${OUT_DIR}"

CFLAGS=(
  -std=gnu99
  -O2
  --sysroot="${MUSL_SYSROOT}"
  -I"${REPO_ROOT}/include"
)

LDFLAGS=(
  --sysroot="${MUSL_SYSROOT}"
  -L"${MUSL_SYSROOT}/lib"
  -L"${MUSL_SYSROOT}/usr/lib"
  -L"${SPRINT_SDL2_LIBDIR}"
  -Wl,-rpath-link,"${MUSL_SYSROOT}/lib"
  -Wl,-rpath-link,"${MUSL_SYSROOT}/usr/lib"
  -Wl,-rpath-link,"${SPRINT_SDL2_LIBDIR}"
)

if [[ "${HARNESS_LINK_STATIC}" == "1" ]]; then
  LDFLAGS+=( -static )
fi

LIBS=(
  "${STATIC_LIB}"
  -lSDL2
  -lpthread
  -ldl
  -lrt
  -lm
)

echo "[phase8] compiling harness object"
"${CC}" "${CFLAGS[@]}" -c "${HARNESS_SRC}" -o "${OUT_OBJ}"

echo "[phase8] linking harness binary"
"${CXX}" "${LDFLAGS[@]}" -o "${OUT_BIN}" "${OUT_OBJ}" "${LIBS[@]}"

echo "[phase8] built: ${OUT_BIN}"
