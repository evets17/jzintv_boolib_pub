# ARMv7 Sprint Library Build HOWTO (Phase 6)

## Scope
This HOWTO documents the Phase 6 bootstrap workflow for building Sprint-compatible ARMv7 library artifacts from this repo.

Current coverage:
- Phase 6.0 scaffolding (toolchain/sysroot configuration + setup script)
- Phase 6.1 target skeleton wiring (`jzIntvSO`)
- Phase 6.x static archive wiring (`jzIntvA`) for musl-based Sprint Boost integration
- Dry-run validation of command expansion
- Confirmed non-dry ARM shared-library build output

Validation status:
- Confirmed now: make availability checks, `jzIntvSO` dry-run command expansion, and successful non-dry ARM build producing `bin/arm-sprint/libjzintv.so`
- Confirmed now: successful non-dry musl static build producing `bin/arm-sprint/libjzintv_boolib.a`

Boundary note:
- This HOWTO records operational commands and observed results.
- The authoritative bootstrap checklist and sequencing live in `_spec/phase_6_arm7_sprint_library_plan.md`.

## Prerequisites
- Windows host with MSYS2 installed at `C:\msys64`
- WSL Ubuntu available (`wsl.exe -d Ubuntu`) for symlink-heavy archive extraction and reproducible cross-build execution.
- Repo rooted at `C:\repos\jzintv_boolib`
- Bootlin ARMv7 toolchain unpacked to:
  - `C:\repos\jzintv_boolib\_toolchains\armv7-eabihf--glibc--stable-2018.11-1`
- For musl static builds, Bootlin ARMv7 musl toolchain unpacked to:
  - `C:\repos\jzintv_boolib\_toolchains\armv7-eabihf--musl--stable-2018.11-1`
- Debian Buster ARMHF sysroot root at:
  - `C:\repos\jzintv_boolib\_sysroot\buster-armhf`

## What “Sprint-ready” means (avoid mixed Windows/ARM outputs)

In this repo, a **Sprint-ready** build means:

- In practice, when someone says “Sprint-ready” they almost always mean the **static archive** `bin/arm-sprint/libjzintv_boolib.a` (the file Sprint Boost links against).

- You run the build from **WSL Ubuntu** (recommended) so paths/symlinks behave like Linux.
- You pass `CROSS_SPRINT=1` so the build uses the ARM cross toolchain and writes outputs under `bin/arm-sprint/`.
- You build one (or more) of the Sprint artifacts below, and you verify they are **ARM ELF**, not Windows COFF.

**Sprint artifacts**

- Static archive (Sprint Boost default; musl or glibc): `bin/arm-sprint/libjzintv_boolib.a`
- Shared library (glibc): `bin/arm-sprint/libjzintv.so` (also copies to `bin/arm-sprint/jzintv_boolib.so`)

Note: the static archive filename is the same for musl vs glibc builds; the content differs. Don’t overwrite one flavor with the other unless that’s intended for your deployment.

### Hard rule: always `clean` before switching platforms/targets

If you build *anything* on Windows/MinGW (or you previously built a different target), and then you cross-build for Sprint without a clean, you can end up with stale objects (including **Windows x64 COFF**) getting packed into `libjzintv_boolib.a`.

When that happens, the ARM linker will report “incompatible” objects and then fail to resolve `-ljzintv_boolib`.

For Sprint builds, always do:

```bash
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 [SPRINT_LIBC=glibc|musl] clean
```

before producing the final Sprint-ready `.so` or `.a`.

## Files Added for Phase 6 Bootstrap
- `src/buildcfg/06-cross-armv7-buster-sysroot.mak`
- `scripts/setup_complete_sysroot.sh`

## 1) Confirm make availability (PowerShell)
Use MSYS2 `mingw32-make` from PowerShell:

```powershell
& 'C:\msys64\mingw64\bin\mingw32-make.exe' --version
```

## 2) Prepare/complete toolchain + sysroot
Run from WSL Ubuntu (recommended):

```bash
cd /mnt/c/repos/jzintv_boolib/_toolchains
wget -nc https://toolchains.bootlin.com/downloads/releases/toolchains/armv7-eabihf/tarballs/armv7-eabihf--glibc--stable-2018.11-1.tar.bz2
rm -rf armv7-eabihf--glibc--stable-2018.11-1
tar xf armv7-eabihf--glibc--stable-2018.11-1.tar.bz2

cd /mnt/c/repos/jzintv_boolib
bash ./scripts/setup_complete_sysroot.sh
```

MSYS2 bash remains useful for general tooling, but WSL is the reliable path for symlink-heavy extraction in this environment.

If you only need to rerun sysroot setup (after toolchain is already present):

```bash
cd /mnt/c/repos/jzintv_boolib
bash ./scripts/setup_complete_sysroot.sh
```

This script downloads/extracts required Buster ARMHF dev packages and applies multiarch compatibility symlinks + `libc.so` linker script adjustment.

## 2b) Install + verify musl toolchain (for static Sprint Boost route)
Run from WSL Ubuntu:

```bash
cd /mnt/c/repos/jzintv_boolib/_toolchains
wget -nc https://toolchains.bootlin.com/downloads/releases/toolchains/armv7-eabihf/tarballs/armv7-eabihf--musl--stable-2018.11-1.tar.bz2
rm -rf armv7-eabihf--musl--stable-2018.11-1
tar xf armv7-eabihf--musl--stable-2018.11-1.tar.bz2
```

Verify compiler tools are present:

```bash
ls -l /mnt/c/repos/jzintv_boolib/_toolchains/armv7-eabihf--musl--stable-2018.11-1/bin/arm-buildroot-linux-musleabihf-gcc
ls -l /mnt/c/repos/jzintv_boolib/_toolchains/armv7-eabihf--musl--stable-2018.11-1/bin/arm-buildroot-linux-musleabihf-ar
```

PowerShell equivalent quick check:

```powershell
Test-Path C:\repos\jzintv_boolib\_toolchains\armv7-eabihf--musl--stable-2018.11-1\bin\arm-buildroot-linux-musleabihf-gcc.exe
```

## 3) Dry-run the ARM shared-library target
From PowerShell:

```powershell
& 'C:\msys64\msys2_shell.cmd' -mingw64 -defterm -no-start -here -c "cd /c/repos/jzintv_boolib/src; mingw32-make -f Makefile.rpi_sdl2 -n CROSS_SPRINT=1 jzIntvSO"
```

Expected dry-run behavior:
- Emits shared-link command targeting `../bin/arm-sprint/libjzintv.so`
- Includes ARM toolchain (`arm-buildroot-linux-gnueabihf-*`) and sysroot paths
- Includes SDL2/libm/pthread/dl link flags from Sprint config

## 4) Build command (first real attempt, shared)
When toolchain/sysroot are in place, run from WSL Ubuntu:

```bash
cd /mnt/c/repos/jzintv_boolib/src
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 clean
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 jzIntvSO
```

Expected artifact path:
- `bin/arm-sprint/libjzintv.so`

Observed result:
- Confirmed success on this machine with output at `bin/arm-sprint/libjzintv.so`.

Build ID behavior:
- Sprint cross-build path now defaults `BUILD_ID` to `date +%y%m%d%H%M` (format `YYMMDDHHmm`) when `CROSS_SPRINT=1`.

## 4b) Build command (musl static archive for Sprint Boost)
Sprint Boost static-link route should build with the musl toolchain flavor:

```bash
cd /mnt/c/repos/jzintv_boolib/src
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 SPRINT_LIBC=musl clean
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 SPRINT_LIBC=musl jzIntvA
```

Default static artifact contract:
- `bin/arm-sprint/libjzintv_boolib.a`

This corresponds to Sprint Boost expectation:
- `../jzintv_boolib/bin/arm-sprint/libjzintv_boolib.a`

Optional override variables:
- `JZINTV_STATIC_LIB_DIR` (default `../bin/arm-sprint`)
- `JZINTV_STATIC_LIB_NAME` (default `libjzintv_boolib.a`)

Example with explicit override:

```bash
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 SPRINT_LIBC=musl \
  JZINTV_STATIC_LIB_DIR=../bin/arm-sprint \
  JZINTV_STATIC_LIB_NAME=libjzintv_boolib.a \
  jzIntvA
```

Notes:
- `SPRINT_LIBC=musl` defaults toolchain root to `../_toolchains/armv7-eabihf--musl--stable-2018.11-1`.
- If your musl toolchain lives elsewhere, set `TOOLCHAIN_ROOT=...`.
- Current musl defaults use musl toolchain sysroot for compiler runtime and reuse `../_sysroot/buster-armhf` for SDL2 headers/libs (`SPRINT_SDL2_INCLUDE`, `SPRINT_SDL2_LIBDIR`) unless overridden.

## 4c) Build command (glibc static archive)

If your integration expects a static archive built against the **glibc** toolchain/sysroot (still ARM), build `jzIntvA` with `SPRINT_LIBC=glibc`:

```bash
cd /mnt/c/repos/jzintv_boolib/src
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 SPRINT_LIBC=glibc clean
make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 SPRINT_LIBC=glibc jzIntvA
```

## 5) Initial artifact checks
Run after successful build (from MSYS2 shell or Linux host with readelf/file):

```bash
file bin/arm-sprint/libjzintv.so
readelf -d bin/arm-sprint/libjzintv.so | grep NEEDED
readelf -sV bin/arm-sprint/libjzintv.so | grep -E 'GLIBC_|GLIBCXX_' | sort -Vu

Note: the build also drops a compatibility copy at `bin/arm-sprint/jzintv_boolib.so`.
```

For static archive verification:

```bash
file bin/arm-sprint/libjzintv_boolib.a

# List archive members using the matching toolchain 'ar'
/mnt/c/repos/jzintv_boolib/_toolchains/armv7-eabihf--musl--stable-2018.11-1/bin/arm-buildroot-linux-musleabihf-ar -t bin/arm-sprint/libjzintv_boolib.a | head
# OR (glibc flavor)
/mnt/c/repos/jzintv_boolib/_toolchains/armv7-eabihf--glibc--stable-2018.11-1/bin/arm-buildroot-linux-gnueabihf-ar -t bin/arm-sprint/libjzintv_boolib.a | head

# Sanity check: extract one member and confirm it's ARM ELF (not COFF)
mkdir -p /tmp/jz_a_check && cd /tmp/jz_a_check
/mnt/c/repos/jzintv_boolib/_toolchains/armv7-eabihf--glibc--stable-2018.11-1/bin/arm-buildroot-linux-gnueabihf-ar x /mnt/c/repos/jzintv_boolib/bin/arm-sprint/libjzintv_boolib.a jzintv.o
file jzintv.o
```

Expected `file jzintv.o` output:
- `ELF 32-bit LSB relocatable, ARM, EABI5 ...`

If you see `COFF` (or `PE32+`), you are holding a Windows object and the archive is **not Sprint-ready**.

## Known Notes (Current State)
- `buildcfg/90-svn.mak` may print script invocation warnings in this Windows/MSYS2 path style; dry-run still resolves the `jzIntvSO` target command graph.
- `jzIntvSO` currently represents the Phase 6.1 skeleton target. ABI ceiling and runtime compatibility verification gates are tracked in the Phase 6 plan.
- `jzIntvA` musl static path is validated on this machine and writes `bin/arm-sprint/libjzintv_boolib.a`.
- Phase 10 memory endpoints (`jzintv_lib_mem_read_u16`, `jzintv_lib_mem_write_u16`, `jzintv_lib_mem_read_range_u16`) are compiled into current library artifacts; glibc static validation succeeded on 2026-02-28 via `make -f Makefile.rpi_sdl2 CROSS_SPRINT=1 SPRINT_LIBC=glibc jzIntvA`.
- If Sprint Boost reports the archive contains Windows x64 COFF objects, the fix is to rebuild from WSL using `CROSS_SPRINT=1` and start with the appropriate `clean` (see “Hard rule” above).
- Verified build artifact signature:
  - `ELF 32-bit LSB shared object, ARM, EABI5`
  - `NEEDED`: `libSDL2-2.0.so.0`, `libm.so.6`, `libstdc++.so.6`, `libgcc_s.so.1`, `libc.so.6`
  - GLIBC max observed: `2.28`
  - GLIBCXX max observed: `3.4.21`

## Related Planning Doc
- `_spec/phase_6_arm7_sprint_library_plan.md`
- `doc/boost/build/sprint_boost_static_link_guidance.md`
