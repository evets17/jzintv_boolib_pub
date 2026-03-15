#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

TOOLCHAIN_ROOT="${TOOLCHAIN_ROOT:-${REPO_ROOT}/_toolchains/armv7-eabihf--musl--stable-2018.11-1}"
TOOLCHAIN_TRIPLET="${TOOLCHAIN_TRIPLET:-arm-buildroot-linux-musleabihf}"
MUSL_SYSROOT="${MUSL_SYSROOT:-${TOOLCHAIN_ROOT}/${TOOLCHAIN_TRIPLET}/sysroot}"

HARNESS_BIN="${HARNESS_BIN:-${REPO_ROOT}/bin/arm-sprint/mini_sprint_host}"
SPRINT_SDL2_LIBDIR="${SPRINT_SDL2_LIBDIR:-${MUSL_SYSROOT}/usr/lib}"

QEMU_ARM="${QEMU_ARM:-}"
if [[ -z "${QEMU_ARM}" ]]; then
  if command -v qemu-arm >/dev/null 2>&1; then
    QEMU_ARM="$(command -v qemu-arm)"
  elif command -v qemu-arm-static >/dev/null 2>&1; then
    QEMU_ARM="$(command -v qemu-arm-static)"
  else
    echo "qemu-arm not found (tried qemu-arm and qemu-arm-static)" >&2
    exit 2
  fi
fi

if [[ ! -x "${HARNESS_BIN}" ]]; then
  echo "missing harness binary: ${HARNESS_BIN}" >&2
  echo "build it first: ${REPO_ROOT}/scripts/sprint_local/build_arm_harness.sh" >&2
  exit 3
fi

DEFAULT_ARGS=(
  --gfx-palette=rom/WackyPalette.txt
  -z3
  -e
  rom/exec.bin
  -g
  rom/grom.bin
  rom/Tarmin.int
)

RUN_ARGS=("$@")
if [[ ${#RUN_ARGS[@]} -eq 0 ]]; then
  RUN_ARGS=("${DEFAULT_ARGS[@]}")
fi

export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}"
export PHASE8_RUNTIME_LIMIT_SEC="${PHASE8_RUNTIME_LIMIT_SEC:-20}"
export JZINTV_LIB_STDIO_PIPE_CAPTURE="${JZINTV_LIB_STDIO_PIPE_CAPTURE:-0}"
export JZINTV_LIB_HEADLESS_NO_AUDIO="${JZINTV_LIB_HEADLESS_NO_AUDIO:-0}"
export JZINTV_LIB_HEADLESS_SKIP_SDL_INIT="${JZINTV_LIB_HEADLESS_SKIP_SDL_INIT:-0}"
export JZINTV_LIB_SKIP_PLAT_INIT="${JZINTV_LIB_SKIP_PLAT_INIT:-0}"
export LD_LIBRARY_PATH="${SPRINT_SDL2_LIBDIR}:${MUSL_SYSROOT}/usr/lib:${MUSL_SYSROOT}/lib:${LD_LIBRARY_PATH:-}"

echo "[phase8] qemu: ${QEMU_ARM}"
echo "[phase8] binary: ${HARNESS_BIN}"
echo "[phase8] args: ${RUN_ARGS[*]}"

cd "${REPO_ROOT}"
"${QEMU_ARM}" -L "${MUSL_SYSROOT}" "${HARNESS_BIN}" "${RUN_ARGS[@]}"
