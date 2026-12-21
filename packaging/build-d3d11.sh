#!/bin/bash
# build-d3d11.sh - Direct3D 11 for the Linux programs (Phase 58): DXVK-native (d3d11, dxgi over Vulkan; zlib) and
# vkd3d's HLSL compiler (vkd3d-utils, vkd3d-shader; LGPL-2.1-or-later), built from their sources into a cache outside
# the source tree, which packaging/build-appimage.sh and tests/dx take them from (nothing is fetched there):
#
#   ${LINBASIC_D3D11_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/linbasic-studio/d3d11}/
#       lib/        libdxvk_d3d11.so.0 libdxvk_dxgi.so.0 libvkd3d-utils.so.1 libvkd3d-shader.so.1 libvkd3d.so.1
#       licenses/   the licenses of DXVK and of what it carries, of vkd3d
#       VERSIONS.txt
#
#   bash packaging/build-d3d11.sh [--src FOLDER]
#
# --src FOLDER: the sources downloaded before (dxvk/ as a git clone with its submodules, vkd3d-2.2.tar.xz,
# glslang-16.7.0.tar.gz); without it they are downloaded into the cache (src/) from the projects' own sites. The
# versions are pinned below: the commits of DXVK and of its submodules, the SHA-256 of the archives. glslang is a tool
# of DXVK's build only (its shaders), not part of the libraries.
# Needs: git curl meson ninja cmake gcc g++ bison flex pkg-config python3 (Ubuntu 24.04: sudo apt install git curl
# meson ninja-build cmake build-essential bison flex pkg-config); the libraries need Vulkan at run time (libvulkan1,
# a driver: mesa-vulkan-drivers has lavapipe, the software one).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
set -euo pipefail

DXVK_URL=https://github.com/doitsujin/dxvk.git
DXVK_TAG=v3.2.1
DXVK_COMMIT=83247ae03db742faee609d31619a86dcdbfe0a3e
# the submodules of DXVK v3.2.1 (path commit)
DXVK_SUBS="include/native/directx 9df86f2341616ef1888ae59919feaa6d4fad693d
include/spirv 04f10f650d514df88b76d25e83db360142c7b174
include/vulkan 6802bb4733b63ed5efd3adb308a6c885ef180ea1
subprojects/dxbc-spirv 2ecf5bc90a18faf8ed54d2e54f5bb973fdfc445f
subprojects/dxbc-spirv/submodules/spirv_headers c8ad050fcb29e42a2f57d9f59e97488f465c436d
subprojects/libdisplay-info e31831929007a7b46c4150a43597a2ba73d0db76"
VKD3D_VER=2.2
VKD3D_URL=https://dl.winehq.org/vkd3d/source/vkd3d-$VKD3D_VER.tar.xz
VKD3D_SHA256=6f8cdbfc52e36eb74ab6aff42b1e958c3d9af912ab8f23d16d63711f2bab051b
GLSLANG_VER=16.7.0
GLSLANG_URL=https://github.com/KhronosGroup/glslang/archive/refs/tags/$GLSLANG_VER.tar.gz
GLSLANG_SHA256=68b6beb0d4575fdac61b0530a46a427993543124f751fd08954048b4bf6ec04e

CACHE=${LINBASIC_D3D11_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/linbasic-studio/d3d11}
SRC=""
while [ $# -gt 0 ]; do
    case "$1" in
        --src) SRC=$2; shift 2 ;;
        *) echo "usage: $0 [--src FOLDER]"; exit 2 ;;
    esac
done
for t in git curl meson ninja cmake gcc g++ bison flex pkg-config python3 strip; do
    command -v $t >/dev/null || { echo "missing: $t"; exit 1; }
done
mkdir -p "$CACHE"
# (autotools and libtool do not take paths with spaces: a link without them)
LINK=$(mktemp -d /tmp/lbd3d11.XXXXXX)
trap 'rm -rf "$LINK"' EXIT
ln -s "$CACHE" "$LINK/c"
C="$LINK/c"
if [ -z "$SRC" ]; then
    SRC="$CACHE/src"
    mkdir -p "$SRC"
    [ -d "$SRC/dxvk/.git" ] || git clone --quiet --depth 1 --branch "$DXVK_TAG" --recurse-submodules --shallow-submodules \
        "$DXVK_URL" "$SRC/dxvk"
    [ -f "$SRC/vkd3d-$VKD3D_VER.tar.xz" ] || curl -sSfL -o "$SRC/vkd3d-$VKD3D_VER.tar.xz" "$VKD3D_URL"
    [ -f "$SRC/glslang-$GLSLANG_VER.tar.gz" ] || curl -sSfL -o "$SRC/glslang-$GLSLANG_VER.tar.gz" "$GLSLANG_URL"
fi
ln -s "$(cd "$SRC" && pwd)" "$LINK/s"
S="$LINK/s"
# ---- the pinned versions
[ "$(git -C "$S/dxvk" rev-parse HEAD)" = "$DXVK_COMMIT" ] || { echo "dxvk: not $DXVK_TAG ($DXVK_COMMIT)"; exit 1; }
while read -r p c; do
    [ "$(git -C "$S/dxvk/$p" rev-parse HEAD)" = "$c" ] || { echo "dxvk/$p: not $c"; exit 1; }
done <<< "$DXVK_SUBS"
echo "$VKD3D_SHA256  $S/vkd3d-$VKD3D_VER.tar.xz" | sha256sum -c --quiet
echo "$GLSLANG_SHA256  $S/glslang-$GLSLANG_VER.tar.gz" | sha256sum -c --quiet
B="$C/build"
rm -rf "$B"
mkdir -p "$B"
tar xf "$S/vkd3d-$VKD3D_VER.tar.xz" -C "$B"
tar xzf "$S/glslang-$GLSLANG_VER.tar.gz" -C "$B"
# ---- glslang (the tool DXVK compiles its shaders with)
cmake -S "$B/glslang-$GLSLANG_VER" -B "$B/glslang" -G Ninja -DCMAKE_BUILD_TYPE=Release -DENABLE_OPT=OFF \
    -DGLSLANG_TESTS=OFF -DBUILD_SHARED_LIBS=OFF -DENABLE_HLSL=OFF -DCMAKE_INSTALL_PREFIX="$B/tools" > "$B/glslang.log" 2>&1
ninja -C "$B/glslang" install >> "$B/glslang.log" 2>&1
export PATH="$B/tools/bin:$PATH"
# ---- DXVK-native: d3d11 and dxgi, the window systems of X11 (xcb) and Wayland (the windows of LinBASIC's forms)
meson setup "$B/dxvk" "$S/dxvk" --buildtype release --prefix "$B/dxvk-inst" --libdir lib \
    -Denable_d3d8=false -Denable_d3d9=false -Denable_d3d10=false -Dnative_sdl2=disabled -Dnative_sdl3=disabled \
    -Dnative_glfw=disabled -Dnative_xcb=enabled -Dnative_wayland=enabled > "$B/dxvk.log" 2>&1
ninja -C "$B/dxvk" install >> "$B/dxvk.log" 2>&1
# ---- vkd3d: its HLSL compiler (libvkd3d-utils: D3DCompile ...; it needs libvkd3d-shader and libvkd3d); the headers of
# SPIR-V and Vulkan are DXVK's. (--without-metal would leave a conditional of configure undefined: tested for instead)
mkdir -p "$B/vkd3d"
( cd "$B/vkd3d" && "$B/vkd3d-$VKD3D_VER/configure" --prefix="$B/vkd3d-inst" --disable-tests --disable-demos \
    --without-ncurses --without-xcb --without-opengl --disable-doxygen-doc --disable-static \
    CPPFLAGS="-I$S/dxvk/include/spirv/include -I$S/dxvk/include/vulkan/include" ) > "$B/vkd3d.log" 2>&1
make -C "$B/vkd3d" -j"$(nproc)" >> "$B/vkd3d.log" 2>&1
make -C "$B/vkd3d" install >> "$B/vkd3d.log" 2>&1
# ---- into the cache
rm -rf "$C/lib" "$C/licenses"
mkdir -p "$C/lib" "$C/licenses"
for f in libdxvk_d3d11.so.0 libdxvk_dxgi.so.0; do cp -L "$B/dxvk-inst/lib/$f" "$C/lib/$f"; done
for f in libvkd3d-utils.so.1 libvkd3d-shader.so.1 libvkd3d.so.1; do cp -L "$B/vkd3d-inst/lib/$f" "$C/lib/$f"; done
strip --strip-unneeded "$C"/lib/*.so.*
chmod 755 "$C"/lib/*.so.*
cp "$S/dxvk/LICENSE" "$C/licenses/DXVK-zlib.txt"
cp "$S/dxvk/subprojects/dxbc-spirv/LICENSE" "$C/licenses/dxbc-spirv-MIT.txt"
cp "$S/dxvk/subprojects/libdisplay-info/LICENSE" "$C/licenses/libdisplay-info-MIT.txt"
cp "$S/dxvk/include/vulkan/LICENSE.md" "$C/licenses/Vulkan-Headers-LICENSE.md"
cp "$S/dxvk/include/vulkan/LICENSES/Apache-2.0.txt" "$C/licenses/Vulkan-Headers-Apache-2.0.txt"
cp "$S/dxvk/include/vulkan/LICENSES/MIT.txt" "$C/licenses/Vulkan-Headers-MIT.txt"
cp "$S/dxvk/include/spirv/LICENSE" "$C/licenses/SPIRV-Headers-LICENSE.txt"
cp "$S/dxvk/include/native/directx/COPYING.MinGW-w64.txt" "$C/licenses/mingw-directx-headers-COPYING.txt"
cp "$B/vkd3d-$VKD3D_VER/COPYING" "$C/licenses/vkd3d-COPYING.txt"
cp "$B/vkd3d-$VKD3D_VER/LICENSE" "$C/licenses/vkd3d-LICENSE.txt"
cp "$B/vkd3d-$VKD3D_VER/AUTHORS" "$C/licenses/vkd3d-AUTHORS.txt"
{
    echo "DXVK $DXVK_TAG $DXVK_COMMIT ($DXVK_URL)"
    while read -r p c; do echo "  $p $c"; done <<< "$DXVK_SUBS"
    echo "vkd3d $VKD3D_VER sha256 $VKD3D_SHA256 ($VKD3D_URL)"
    echo "glslang $GLSLANG_VER sha256 $GLSLANG_SHA256 (the build of DXVK's shaders only)"
    echo "built $(date -u '+%Y-%m-%d %H:%M') UTC, $(gcc --version | head -1)"
    ( cd "$C/lib" && sha256sum ./*.so.* )
} > "$C/VERSIONS.txt"
rm -rf "$B"
echo "$CACHE: $(du -sh "$C/lib" | cut -f1)"
ls -l "$C/lib"
