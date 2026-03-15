#!/usr/bin/env bash
set -euo pipefail

# Phase 6.0 Sprint sysroot completion helper.
#
# This script downloads a minimal set of Debian Buster ARMHF development
# packages and extracts them into the local sysroot so cross-linking has
# headers, crt objects, and libstdc++ development artifacts.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SYSROOT_DIR="${SYSROOT_DIR:-$ROOT_DIR/_sysroot/buster-armhf}"
TEMP_DIR="${TEMP_DIR:-$ROOT_DIR/_temp_packages}"
SNAPSHOT="${SNAPSHOT:-http://archive.debian.org/debian/pool/main}"

mkdir -p "$SYSROOT_DIR" "$TEMP_DIR"

echo "==> Sprint sysroot completion"
echo "    SYSROOT_DIR=$SYSROOT_DIR"
echo "    TEMP_DIR=$TEMP_DIR"
echo "    SNAPSHOT=$SNAPSHOT"

pushd "$TEMP_DIR" >/dev/null

echo "==> Downloading required Debian Buster ARMHF packages"
wget -nc "${SNAPSHOT}/g/glibc/libc6-dev_2.28-10+deb10u1_armhf.deb"
wget -nc "${SNAPSHOT}/g/glibc/libc6_2.28-10+deb10u1_armhf.deb"
wget -nc "${SNAPSHOT}/l/linux/linux-libc-dev_4.19.249-2_armhf.deb"
wget -nc "${SNAPSHOT}/g/gcc-8/libgcc-8-dev_8.3.0-6_armhf.deb"
wget -nc "${SNAPSHOT}/g/gcc-8/libstdc++-8-dev_8.3.0-6_armhf.deb"
wget -nc "${SNAPSHOT}/libs/libsdl2/libsdl2-2.0-0_2.0.9+dfsg1-1_armhf.deb"
wget -nc "${SNAPSHOT}/libs/libsdl2/libsdl2-dev_2.0.9+dfsg1-1_armhf.deb"

popd >/dev/null

echo "==> Extracting packages into sysroot"
for deb in "$TEMP_DIR"/*.deb; do
    echo "    extracting $(basename "$deb")"
    if command -v dpkg-deb >/dev/null 2>&1; then
        dpkg-deb -x "$deb" "$SYSROOT_DIR"
    elif command -v ar >/dev/null 2>&1 && command -v tar >/dev/null 2>&1; then
        work_dir="$(mktemp -d)"
        cp "$deb" "$work_dir/pkg.deb"
        (
            cd "$work_dir"
            ar x pkg.deb
            data_tar="$(ls data.tar.* 2>/dev/null | head -n 1 || true)"
            if [ -z "$data_tar" ]; then
                echo "ERROR: could not find data.tar.* in $(basename "$deb")" >&2
                exit 1
            fi
            tar -xf "$data_tar" -C "$SYSROOT_DIR"
        )
        rm -rf "$work_dir"
    else
        echo "ERROR: no supported .deb extraction toolchain found (need dpkg-deb or ar+tar)" >&2
        exit 1
    fi
done

echo "==> Creating multiarch compatibility symlinks"
mkdir -p "$SYSROOT_DIR/usr/include" "$SYSROOT_DIR/usr/lib"

pushd "$SYSROOT_DIR/usr/include" >/dev/null
ln -sfn arm-linux-gnueabihf/asm asm
ln -sfn arm-linux-gnueabihf/bits bits
ln -sfn arm-linux-gnueabihf/gnu gnu
ln -sfn arm-linux-gnueabihf/sys sys
popd >/dev/null

pushd "$SYSROOT_DIR/usr/lib" >/dev/null
ln -sfn arm-linux-gnueabihf/crt1.o crt1.o
ln -sfn arm-linux-gnueabihf/crti.o crti.o
ln -sfn arm-linux-gnueabihf/crtn.o crtn.o
popd >/dev/null

LIBC_LDSCRIPT_DIR="$SYSROOT_DIR/usr/lib/arm-linux-gnueabihf"
if [ -d "$LIBC_LDSCRIPT_DIR" ]; then
    echo "==> Writing relative-path libc.so linker script"
    cat > "$LIBC_LDSCRIPT_DIR/libc.so" << 'EOF'
/* GNU ld script - modified for relative paths */
OUTPUT_FORMAT(elf32-littlearm)
GROUP ( ../../lib/arm-linux-gnueabihf/libc.so.6 ./libc_nonshared.a  AS_NEEDED ( ../../lib/arm-linux-gnueabihf/ld-linux-armhf.so.3 ) )
EOF
fi

echo "==> Sysroot setup complete"
echo "    Next: run Sprint cross-build from src with CROSS_SPRINT=1"
