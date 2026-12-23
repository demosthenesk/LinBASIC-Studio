#!/bin/bash
# fetch-webengine.sh - the Qt WebEngine module of the IDE's PyQt (Phase 61 part 3): the DHTML Page Designer edits the
# page where it is shown (WYSIWYG) with it. Downloads the wheels from PyPI into a cache outside the source tree,
# which packaging/build-appimage.sh and packaging/make-win.py take them from (nothing is fetched there):
#
#   ${LINBASIC_WHEELS_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/linbasic-studio/wheels}/
#       pyqt6_webengine-6.140.1-cp310-abi3-manylinux_2_34_x86_64.whl   the AppImage: PyQt6.QtWebEngineCore /
#                                                                       QtWebEngineWidgets (GPL-3.0-only) for the
#                                                                       PyQt6 6.12 + PyQt6-WebEngine-Qt6 6.140.1 it has
#       win32/ win64/   PyQtWebEngine-5.15.6 (PyQt5.QtWebEngine*, GPL-3.0) and PyQtWebEngine_Qt5-5.15.2 (Qt WebEngine
#                       5.15.2 of the PyQt5-Qt5 5.15.2 the Windows IDE has: LGPL-3.0, Chromium's BSD-style licences)
#       SHA256SUMS
#
#   bash packaging/fetch-webengine.sh            downloads what the cache does not have (as pinned)
#   bash packaging/fetch-webengine.sh --check    only checks the cache (the build scripts: no network)
#
# The versions are pinned with their SHA-256 (PyPI's): they must be those of the PyQt the packages carry -
# build-appimage.sh ("PyQt6==6.12.*", "PyQt6-WebEngine-Qt6==6.140.*") and make-win.py (PyQt5 5.15.10, PyQt5-Qt5 5.15.2).
# PyQtWebEngine 5.15.6 is the binding of PyQt5 5.15.10's time (5.15.7 came with PyQt5 5.15.11, 5.15.8 is cp310 only);
# PyQtWebEngine-Qt5 5.15.2 is the only one with wheels for Windows. Needs: curl, sha256sum.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
set -euo pipefail

CACHE=${LINBASIC_WHEELS_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/linbasic-studio/wheels}
P=https://files.pythonhosted.org/packages
# subfolder  file  url  sha256
WHEELS="
. pyqt6_webengine-6.140.1-cp310-abi3-manylinux_2_34_x86_64.whl $P/8e/c6/0b71389ddcb3cdfdac2769f1463330531184bfbf86ed21b9f2992266af49/pyqt6_webengine-6.140.1-cp310-abi3-manylinux_2_34_x86_64.whl 016e6f2831923ffd7cdef3f3ccffaecc6dd3077a5eab7a8f1751ec968102d747
win32 PyQtWebEngine-5.15.6-cp37-abi3-win32.whl $P/81/67/041d81bd0a16ac62e7663f170afe0c1cf9e47ddeb1cd35decc8ad0546f05/PyQtWebEngine-5.15.6-cp37-abi3-win32.whl a90c945606683a53c9b264a7509943fd835d50366d535c22ddde952f23d35748
win64 PyQtWebEngine-5.15.6-cp37-abi3-win_amd64.whl $P/65/d9/4b480349ac6d05cb5e82a37582479696beb6717bb717ad64c7d543d1a56a/PyQtWebEngine-5.15.6-cp37-abi3-win_amd64.whl dbd1a768877040050d3159270f5ab95758af4954c4cb4e54195bd3cad519d5b6
win32 PyQtWebEngine_Qt5-5.15.2-py3-none-win32.whl $P/4d/25/42925450ba25cc8a2748cbb602f9ccca6c01c45bf23810c3b3219e917962/PyQtWebEngine_Qt5-5.15.2-py3-none-win32.whl 9e80b408d8de09d4e708d5d84c3ceaf3603292ff8f5e566ae44bb0320fa59c33
win64 PyQtWebEngine_Qt5-5.15.2-py3-none-win_amd64.whl $P/e0/db/0f29bd882aee8b5754f3e1ab104d2d09cdd9138a889558b43badcd81ce11/PyQtWebEngine_Qt5-5.15.2-py3-none-win_amd64.whl 24231f19e1595018779977de6722b5c69f3d03f34a5f7574ff21cd1e764ef76d
"

if [ "${1:-}" = "--check" ]; then             # (the build scripts: is the cache there, as pinned? nothing fetched)
    bad=0
    while read -r sub f url sum; do
        [ -n "$sub" ] || continue
        if [ ! -f "$CACHE/$sub/$f" ]; then echo "missing: $CACHE/$sub/$f"; bad=1
        elif ! echo "$sum  $CACHE/$sub/$f" | sha256sum -c --status; then echo "not as pinned (SHA-256): $CACHE/$sub/$f"; bad=1
        fi
    done <<< "$WHEELS"
    [ $bad = 0 ] || echo "(bash packaging/fetch-webengine.sh downloads them)"
    exit $bad
fi

mkdir -p "$CACHE"
: > "$CACHE/SHA256SUMS.tmp"
while read -r sub f url sum; do
    [ -n "$sub" ] || continue
    mkdir -p "$CACHE/$sub"
    out="$CACHE/$sub/$f"
    if [ -f "$out" ] && echo "$sum  $out" | sha256sum -c --status; then
        echo "   have $sub/$f"
    else
        echo "   get  $sub/$f"
        rm -f "$out.part"
        curl -fsSL --retry 3 -o "$out.part" "$url"
        echo "$sum  $out.part" | sha256sum -c --status || { echo "SHA-256 of $f is not $sum"; rm -f "$out.part"; exit 1; }
        mv "$out.part" "$out"
    fi
    echo "$sum  $sub/$f" >> "$CACHE/SHA256SUMS.tmp"
done <<< "$WHEELS"
mv "$CACHE/SHA256SUMS.tmp" "$CACHE/SHA256SUMS"
echo "== $CACHE"
cat "$CACHE/SHA256SUMS"
