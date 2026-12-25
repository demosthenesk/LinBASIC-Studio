#!/usr/bin/env bash
# build-appimage.sh - the Linux AppImage of LinBASIC Studio (x86_64). Run on Ubuntu 24.04.
#   packaging/build-appimage.sh            -> build/LinBASIC-Studio-<version>-x86_64.AppImage
# Build deps: sudo apt install python3.12-venv libxcb-cursor0 curl gcc g++ libc6-dev qt6-base-dev
#             (qt6-base-dev: runtime/forms/build.sh; the AppImage itself carries Qt 6 of PyQt6)
# Needs PyPI and GitHub (appimagetool, the type2 runtime, the excludelist, tinycc) unless
# APPIMAGETOOL / RUNTIME / EXCLUDELIST point at local copies and runtime/tcc-linux exists.
#
# The AppImage: Python 3.12 + PyQt6 + QScintilla (the IDE), the compiler lbvc, the runtime
# (libvbrt.a, libvbdb.a, libvbforms.so) and the Tiny C Compiler (runtime/tcc-linux), so that
# the programs are built without gcc on the computer. The licenses: licenses/README.md.
# Direct3D 11 of the programs (DXVK, vkd3d): from the cache of packaging/build-d3d11.sh, when it was run before.
# PyQt6-WebEngine (the DHTML Page Designer's Qt WebEngine module): from the cache of packaging/fetch-webengine.sh,
# which must have been run before (the build stops without it, where the AppImage has Qt WebEngine).
set -euo pipefail

SRC="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${BUILD:-$SRC/build}"
APPDIR="$BUILD/AppDir"
PY=python3.12
VERSION="$($PY -c "import re;print(re.search(r'VERSION = \"(.*?)\"', open('$SRC/ide/lbstudio/__init__.py').read()).group(1))")"
OUT="$BUILD/LinBASIC-Studio-$VERSION-x86_64.AppImage"
TOOLS="$BUILD/tools"
mkdir -p "$TOOLS"

fetch() { [ -s "$2" ] || curl -sSL -o "$2" "$1"; }
APPIMAGETOOL="${APPIMAGETOOL:-$TOOLS/appimagetool}"
RUNTIME="${RUNTIME:-$TOOLS/runtime-x86_64}"
EXCLUDELIST="${EXCLUDELIST:-$TOOLS/excludelist}"
fetch https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage "$APPIMAGETOOL"
fetch https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64 "$RUNTIME"
fetch https://raw.githubusercontent.com/AppImageCommunity/pkg2appimage/master/excludelist "$EXCLUDELIST"
chmod +x "$APPIMAGETOOL"

echo "== LinBASIC Studio $VERSION"
# ------------------------------------------------------------- the runtime and its tcc
sh "$SRC/runtime/build.sh" >/dev/null
sh "$SRC/runtime/db/build.sh" >/dev/null
sh "$SRC/runtime/forms/build.sh" >/dev/null
[ -x "$SRC/runtime/tcc-linux/tcc" ] || sh "$SRC/packaging/build-tcc-linux.sh"

rm -rf "$APPDIR"
SHARE="$APPDIR/usr/share/linbasic-studio"
LIBDIR="$SHARE/lib"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/lib" "$LIBDIR" \
         "$APPDIR/usr/share/applications"

# ---------------------------------------------------------------- Python 3.12
cp -L /usr/bin/python3.12 "$APPDIR/usr/bin/python3.12"
cp -a /usr/lib/python3.12 "$APPDIR/usr/lib/"
( cd "$APPDIR/usr/lib/python3.12" && rm -rf test idlelib tkinter turtledemo ensurepip lib2to3 pydoc_data \
    config-3.12-* dist-packages site-packages venv sitecustomize.py && \
  find . -name '__pycache__' -prune -exec rm -rf {} + && find . -type d -name tests -prune -exec rm -rf {} + )

# ---------------------------------------------------------- PyQt6 + QScintilla + pefile
VENV="$BUILD/venv"
[ -x "$VENV/bin/pip" ] || $PY -m venv "$VENV"
"$VENV/bin/pip" install -q --upgrade "PyQt6==6.12.*" "PyQt6-Qt6==6.12.*" "PyQt6-QScintilla==2.14.*" pefile \
    "PyQt6-WebEngine-Qt6==6.140.*"         # (Qt WebEngine for the WebBrowser of the programs: libvbweb.so, Phase 34;
                                           #  from Qt 6.12 on it has the number of its Chromium: 6.140 is Qt 6.12's)
SP="$("$VENV/bin/python" -c 'import site;print(site.getsitepackages()[0])')"
cp -a "$SP/pefile.py" "$SP/ordlookup" "$LIBDIR/"
mkdir -p "$LIBDIR/PyQt6"
cp -a "$SP/PyQt6/__init__.py" "$LIBDIR/PyQt6/"
cp -a "$SP"/PyQt6/sip* "$LIBDIR/PyQt6/" 2>/dev/null || true
for m in QtCore QtGui QtWidgets QtNetwork QtPrintSupport QtSvg QtDBus Qsci; do
  cp -a "$SP/PyQt6/$m".abi3.so "$LIBDIR/PyQt6/"
done
mkdir -p "$LIBDIR/PyQt6/Qt6/lib" "$LIBDIR/PyQt6/Qt6/plugins"
QT="$SP/PyQt6/Qt6"
for l in Core Gui Widgets Network PrintSupport DBus Svg XcbQpa WaylandClient WaylandEglClientHwIntegration \
         OpenGL EglFSDeviceIntegration; do
  cp -a "$QT"/lib/libQt6$l.so* "$LIBDIR/PyQt6/Qt6/lib/" 2>/dev/null || true
done
cp -a "$QT"/lib/libicu*.so* "$LIBDIR/PyQt6/Qt6/lib/"
cp -a "$QT"/lib/libqscintilla2_qt6.so* "$LIBDIR/PyQt6/Qt6/lib/" 2>/dev/null || true
for p in platforms platformthemes platforminputcontexts imageformats iconengines printsupport \
         xcbglintegrations wayland-decoration-client wayland-graphics-integration-client \
         wayland-shell-integration; do
  [ -d "$QT/plugins/$p" ] && cp -a "$QT/plugins/$p" "$LIBDIR/PyQt6/Qt6/plugins/"
done
rm -f "$LIBDIR"/PyQt6/Qt6/plugins/platforms/libqeglfs.so "$LIBDIR"/PyQt6/Qt6/plugins/platforms/libqlinuxfb.so \
      "$LIBDIR"/PyQt6/Qt6/plugins/platforms/libqvnc.so "$LIBDIR"/PyQt6/Qt6/plugins/platforms/libqvkkhrdisplay.so \
      "$LIBDIR"/PyQt6/Qt6/plugins/imageformats/libqpdf.so 2>/dev/null || true
[ -d "$QT/translations" ] && { mkdir -p "$LIBDIR/PyQt6/Qt6/translations"
  cp -a "$QT"/translations/qtbase_el.qm "$QT"/translations/qtbase_en.qm "$LIBDIR/PyQt6/Qt6/translations/" 2>/dev/null || true; }
# Qt WebEngine (Chromium) for the WebBrowser of programs run from the IDE (runtime/forms/libvbweb.so): its
# libraries with the Qt ones they need (Quick, Qml, Positioning, WebChannel ...), its process, data and locales,
# in the layout of the Qt prefix that libvbweb.so (vbweb.cpp web_env) looks for
# (only when its libraries find everything in this Qt: the same version of Qt, its private API included)
web_ok() {
  [ -e "$QT/lib/libQt6WebEngineCore.so.6" ] && [ -e "$SRC/runtime/forms/libvbweb.so" ] || return 1
  ! LD_LIBRARY_PATH="$QT/lib" ldd -r "$QT/lib/libQt6WebEngineCore.so.6" 2>&1 | grep -qE "not found|undefined symbol"
}
if web_ok; then
  todo="libQt6WebEngineWidgets.so.6"
  while [ -n "$todo" ]; do
    next=""
    for l in $todo; do
      [ -e "$LIBDIR/PyQt6/Qt6/lib/$l" ] && continue
      cp -a "$QT"/lib/"${l%%.so*}".so* "$LIBDIR/PyQt6/Qt6/lib/"
      next="$next $(LD_LIBRARY_PATH="$QT/lib" ldd "$QT/lib/$l" | awk '$1 ~ /^libQt6/ {print $1}')"
    done
    todo="$(echo $next | tr ' ' '\n' | sort -u | tr '\n' ' ')"
    for l in $todo; do [ -e "$LIBDIR/PyQt6/Qt6/lib/$l" ] && todo="${todo/$l/}"; done
    todo="$(echo $todo)"
  done
  mkdir -p "$LIBDIR/PyQt6/Qt6/libexec" "$LIBDIR/PyQt6/Qt6/translations"
  cp -a "$QT/libexec/QtWebEngineProcess" "$LIBDIR/PyQt6/Qt6/libexec/"
  cp -a "$QT/resources" "$LIBDIR/PyQt6/Qt6/"
  cp -a "$QT/translations/qtwebengine_locales" "$LIBDIR/PyQt6/Qt6/translations/"
  echo "   + Qt WebEngine"
  # its Python module (Phase 61 part 3): the DHTML Page Designer of the IDE edits the page where it is shown with it -
  # PyQt6.QtWebEngineCore / QtWebEngineWidgets of the PyQt6-WebEngine wheel (GPL-3.0-only) in the cache of
  # packaging/fetch-webengine.sh (nothing is fetched here), for the PyQt6 and the Qt WebEngine above (its Requires-Dist
  # checked against them), with PyQt6.QtWebChannel of PyQt6 that they import
  WHEELS_CACHE="${LINBASIC_WHEELS_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/linbasic-studio/wheels}"
  WE_WHEEL="$WHEELS_CACHE/pyqt6_webengine-6.140.1-cp310-abi3-manylinux_2_34_x86_64.whl"
  LINBASIC_WHEELS_CACHE="$WHEELS_CACHE" bash "$SRC/packaging/fetch-webengine.sh" --check ||
    { echo "no PyQt6-WebEngine in $WHEELS_CACHE: bash packaging/fetch-webengine.sh first"; exit 1; }
  "$VENV/bin/python" -I - "$WE_WHEEL" "$LIBDIR/PyQt6" <<'PY'
import sys, zipfile
from importlib import metadata
from pip._vendor.packaging.requirements import Requirement
whl, dest = sys.argv[1], sys.argv[2]
z = zipfile.ZipFile(whl)
meta = z.read(next(n for n in z.namelist() if n.endswith(".dist-info/METADATA"))).decode()
for line in meta.splitlines():                  # (the PyQt6, PyQt6-sip, PyQt6-WebEngine-Qt6 of the venv)
    if line.startswith("Requires-Dist:"):
        r = Requirement(line.split(":", 1)[1].strip())
        have = metadata.version(r.name)
        if not r.specifier.contains(have, prereleases=True):
            sys.exit(f"{whl}: needs {r}, the venv has {r.name} {have}")
for n in ("PyQt6/QtWebEngineCore.abi3.so", "PyQt6/QtWebEngineWidgets.abi3.so"):
    with open(dest + "/" + n.split("/")[1], "wb") as f:
        f.write(z.read(n))
PY
  cp -a "$SP/PyQt6/QtWebChannel.abi3.so" "$LIBDIR/PyQt6/"
  chmod 755 "$LIBDIR"/PyQt6/QtWebEngine*.abi3.so
  QT_QPA_PLATFORM=offscreen LD_LIBRARY_PATH="$LIBDIR/PyQt6/Qt6/lib" "$VENV/bin/python" -I -c "
import sys; sys.path.insert(0, sys.argv[1])
from PyQt6 import QtWebEngineCore, QtWebEngineWidgets
assert QtWebEngineCore.__file__.startswith(sys.argv[1]), QtWebEngineCore.__file__" "$LIBDIR" ||
    { echo "PyQt6.QtWebEngineWidgets of $WE_WHEEL does not load with this Qt"; exit 1; }
  echo "   + PyQt6-WebEngine (the DHTML Page Designer)"
else
  echo "   (no Qt WebEngine: the WebBrowser of programs run from the IDE is the simple one)"
fi
check_qt_deps() {
  local f="$1"
  for need in $(ldd "$f" 2>/dev/null | awk '/libQt6/ {print $1}'); do
    [ -e "$LIBDIR/PyQt6/Qt6/lib/$need" ] || return 1
  done
  return 0
}
find "$LIBDIR/PyQt6/Qt6/plugins" -name '*.so' | while read -r f; do
  check_qt_deps "$f" || { echo "   drop plugin $(basename "$f")"; rm -f "$f"; }
done

# ------------------------------------------------------------------ LinBASIC Studio
mkdir -p "$SHARE/ide" "$SHARE/compiler" "$SHARE/data" "$SHARE/runtime/db" "$SHARE/runtime/forms"
cp -a "$SRC/ide/lbstudio" "$SHARE/ide/"
rm -f "$SHARE/ide/lbstudio/res/Icon.png" "$SHARE/ide/lbstudio/res/logo.png"   # (the pictures of the icon / README: res/appicon)
cp -a "$SRC/compiler/lbvc" "$SRC/compiler/lbvc.py" "$SHARE/compiler/"
cp -a "$SRC/data/vb6" "$SHARE/data/"
cp -a "$SRC/runtime/vbrt.h" "$SRC/runtime/libvbrt.a" "$SRC/runtime/libvbdb.a" "$SHARE/runtime/"
cp -a "$SRC/runtime/db/lbdbinfo" "$SHARE/runtime/db/"
cp -a "$SRC/runtime/db/lbrdsd" "$SHARE/runtime/db/"      # (the server of RDS: AppImage --lbrdsd, Phase 41)
cp -a "$SRC/runtime/forms/libvbforms.so" "$SHARE/runtime/forms/"
[ -e "$SRC/runtime/forms/libvbweb.so" ] && [ -d "$LIBDIR/PyQt6/Qt6/libexec" ] && cp -a "$SRC/runtime/forms/libvbweb.so" "$SHARE/runtime/forms/"
cp -a "$SRC/runtime/tcc-linux" "$SHARE/runtime/"
# the programs for Windows (Make, the Package and Deployment Wizard): the cross Tiny C Compiler, the runtime DLLs
# and Qt 5 for Windows of runtime/win32, runtime/win64 (lbvc with LBVC_WIN_CC=tcc, set by AppRun; no mingw-w64)
for k in win32 win64; do
  kd="$SRC/runtime/$k"
  if [ -x "$kd/tcc/cross-tcc" ] && [ -f "$kd/dll/vbrt.dll" ] && [ -f "$kd/qt/bin/Qt5Core.dll" ]; then
    mkdir -p "$SHARE/runtime/$k/tcc" "$SHARE/runtime/$k/qt/bin" "$SHARE/runtime/$k/qt/plugins"
    cp -a "$kd/tcc/cross-tcc" "$kd/tcc/include" "$kd/tcc/lib" "$kd/tcc/COPYING" "$SHARE/runtime/$k/tcc/"
    cp -a "$kd/dll" "$SHARE/runtime/$k/"
    cp -a "$kd"/qt/bin/*.dll "$SHARE/runtime/$k/qt/bin/"
    for p in platforms imageformats styles; do
      if [ -d "$kd/qt/plugins/$p" ]; then cp -a "$kd/qt/plugins/$p" "$SHARE/runtime/$k/qt/plugins/"; fi
    done
    echo "   + runtime/$k (programs for Windows)"
  else
    echo "   (no runtime/$k: no programs for $k - packaging/build-tcc.sh, build-qt-windows.sh, runtime/build-dll-win.sh)"
  fi
done
# COM (Phase 15.4 / 15.6): the helper of the designer for ActiveX controls and the COM host of the programs, both
# 32-bit programs of Windows that run in the user's Wine (runtime/build-win.sh win32); lbsdicli.exe (Phase 64 part 3):
# the T-SQL Debugger's object for the SQL Server machine (copied there and registered: its server mode from Linux);
# lbautmgr.exe (Phase 65 part 2): the Automation Manager for a Windows server computer (copied there and started)
for x in lbaxhost.exe lbcomhost.exe lbsdicli.exe lbautmgr.exe; do
  if [ -f "$SRC/runtime/win32/$x" ]; then
    mkdir -p "$SHARE/runtime/win32" && cp -a "$SRC/runtime/win32/$x" "$SHARE/runtime/win32/" && echo "   + runtime/win32/$x"
  else
    echo "   (no runtime/win32/$x: runtime/build-win.sh win32)"
  fi
done
# the AppImages of the users' programs (lbvc --package --format appimage): appimagetool and the type2 runtime
mkdir -p "$SHARE/runtime/appimage"
cp "$APPIMAGETOOL" "$SHARE/runtime/appimage/appimagetool"
cp "$RUNTIME" "$SHARE/runtime/appimage/runtime-x86_64"
for l in appimagetool runtime-x86_64; do
  repo=$([ $l = appimagetool ] && echo appimagetool || echo type2-runtime)
  [ -s "$TOOLS/$l.LICENSE" ] || curl -fsSL -o "$TOOLS/$l.LICENSE" "https://raw.githubusercontent.com/AppImage/$repo/main/LICENSE" || true
  if [ -s "$TOOLS/$l.LICENSE" ]; then cp "$TOOLS/$l.LICENSE" "$SHARE/runtime/appimage/"; fi
done
find "$SHARE" -name '__pycache__' -prune -exec rm -rf {} +
cp "$SRC/LICENSE" "$SRC/RUNTIME-EXCEPTION" "$SRC/README.md" "$SHARE/"
cp -a "$SRC/licenses" "$SHARE/"
cp "$SP"/pyqt6_qt6-*.dist-info/LICENSE "$SHARE/licenses/Qt6-of-PyQt6-LICENSE.txt" 2>/dev/null || true
cp "$SP"/pyqt6_webengine_qt6-*.dist-info/LICENSE "$SHARE/licenses/QtWebEngine-of-PyQt6-LICENSE.txt" 2>/dev/null || true

# --------------------------------------------- host libraries not on the excludelist
EXCL="$(grep -v '^\s*#' "$EXCLUDELIST" | awk '{print $1}' | grep -v '^$' | sed 's/\.so.*//' | sort -u)"
is_excluded() { local b="${1%%.so*}"; grep -qx "$b" <<<"$EXCL"; }
collect() {
  # name <TAB> path (the path may have spaces: "LinBASIC Studio")
  ldd "$1" 2>/dev/null | awk -F' => ' '/=> \// {n=$1; sub(/^[ \t]+/, "", n); p=$2; sub(/ \(0x[0-9a-f]+\)$/, "", p); print n "\t" p}' |
  while IFS=$'\t' read -r name path; do
    case "$path" in "$APPDIR"/*|/usr/local/*) continue;; esac
    is_excluded "$name" && continue
    case "$name" in libz.so*|libpython*|libQt6*|libicu*|libstdc++*|libgcc_s*) continue;; esac
    # core system libraries every desktop already has; bundling them only risks clashes
    case "$name" in libglib-2.0*|libgthread*|libgio-2*|libgobject*|libpcre2*|libdbus-1*|libsystemd*|libcap.so*|\
      libgcrypt*|libgpg-error*|liblz4*|libzstd*|libgssapi*|libkrb5*|libk5crypto*|libkeyutils*|libcom_err*|\
      libgnutls*|libp11-kit*|libidn2*|libunistring*|libtasn1*|libnettle*|libhogweed*|libgmp*|libbsd*|libmd.so*|\
      libXau*|libXdmcp*|libcrypt.so*|libdb-5*|libreadline*|libpanelw*|libncursesw*|libtinfo*|libavahi*|\
      libssl.so*|libcrypto.so*|libsqlite3*) continue;; esac
    case "$name" in libgtk-*|libgdk*|libgmodule*|libmount*|libblkid*|libselinux*|libcairo*|libpixman*|libpango*|\
      libthai*|libdatrie*|libgraphite2*|libepoxy*|libX*|libatk*|libatspi*|libjpeg*|libtiff*|libwebp*|librsvg*) continue;; esac
    [ -e "$APPDIR/usr/lib/$name" ] && continue
    cp -L "$path" "$APPDIR/usr/lib/$name" && echo "   + $name" && collect "$path"
  done
}
export LD_LIBRARY_PATH="$LIBDIR/PyQt6/Qt6/lib:$APPDIR/usr/lib"
# (one name a line, NUL-separated: the source folder may have spaces in its path, "LinBASIC Studio")
while IFS= read -r -d '' f; do
  collect "$f" || true                  # (ldd of a file that is not a dynamic object fails: nothing to collect)
done < <(printf '%s\0' "$APPDIR/usr/bin/python3.12"
         [ -e "$LIBDIR/PyQt6/Qt6/libexec/QtWebEngineProcess" ] && printf '%s\0' "$LIBDIR/PyQt6/Qt6/libexec/QtWebEngineProcess"
         find "$APPDIR/usr/lib/python3.12/lib-dynload" "$LIBDIR" -name '*.so*' -type f -not -path '*/platformthemes/*' -print0)
unset LD_LIBRARY_PATH
# which Ubuntu package (and so which license) each of them comes from
( cd "$APPDIR/usr/lib" && for f in *.so*; do
    [ -f "$f" ] || continue
    real="$(readlink -f "$(ldconfig -p | awk -v n="$f" '$1==n {print $NF; exit}')" 2>/dev/null || true)"
    pkg="$( { dpkg -S "$real" 2>/dev/null || dpkg -S "/usr$real" 2>/dev/null || true; } | cut -d: -f1 | head -1)"
    echo "$f  ${pkg:-?}  (/usr/share/doc/${pkg:-?}/copyright)"
  done ) > "$APPDIR/usr/lib/LIBRARIES.txt"

# OpenSSL 3 (Apache-2.0): the cryptography of Windows of the programs run from the IDE (CryptoAPI, crypt32, bcrypt,
# ncrypt, SChannel - Phase 37), and of the packages of programs (lbvc --package takes it from here): libcrypto,
# libssl and the legacy provider (MD4, RC2, RC4, DES of CryptoAPI); the runtime looks in $APPDIR/usr/lib first
for d in /usr/lib/x86_64-linux-gnu /lib/x86_64-linux-gnu; do
  if [ -e "$d/libcrypto.so.3" ]; then
    cp -L "$d/libcrypto.so.3" "$d/libssl.so.3" "$APPDIR/usr/lib/"
    if [ -e "$d/ossl-modules/legacy.so" ]; then mkdir -p "$APPDIR/usr/lib/ossl-modules" && cp -L "$d/ossl-modules/legacy.so" "$APPDIR/usr/lib/ossl-modules/"; fi
    echo "   + OpenSSL 3 (libcrypto, libssl, ossl-modules/legacy.so)"
    break
  fi
done

# Direct3D 11 of the Linux programs (Phase 58): DXVK-native (zlib) and vkd3d's HLSL compiler (LGPL-2.1-or-later, as
# shared libraries that may be replaced), built before by packaging/build-d3d11.sh into its cache - nothing is
# fetched here. The runtime (runtime/forms/d3d11.inc) loads them from $APPDIR/usr/lib when a program run from the
# IDE first calls Direct3D 11; lbvc --package copies them from here into the lib/ of a program. Their licenses:
# licenses/d3d11 (with all of licenses/ above), the versions and checksums: licenses/d3d11/VERSIONS.txt
D3D11_CACHE="${LINBASIC_D3D11_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/linbasic-studio/d3d11}"
D3D11_LIBS="libdxvk_d3d11.so.0 libdxvk_dxgi.so.0 libvkd3d-utils.so.1 libvkd3d-shader.so.1 libvkd3d.so.1"
if ( cd "$D3D11_CACHE/lib" 2>/dev/null && ls $D3D11_LIBS >/dev/null 2>&1 ); then
  for l in $D3D11_LIBS; do cp -L "$D3D11_CACHE/lib/$l" "$APPDIR/usr/lib/"; done
  mkdir -p "$SHARE/licenses/d3d11" && cp "$D3D11_CACHE/VERSIONS.txt" "$SHARE/licenses/d3d11/"
  echo "   + Direct3D 11: DXVK, vkd3d ($D3D11_CACHE)"
else
  echo "   (no Direct3D 11 for the programs: packaging/build-d3d11.sh builds it into $D3D11_CACHE)"
fi

# --------------------------------------------------------- pre-compile .pyc
"$APPDIR/usr/bin/python3.12" -I -m compileall -q -j0 "$APPDIR/usr/lib/python3.12" "$SHARE/ide" "$SHARE/compiler" \
    "$LIBDIR/pefile.py" >/dev/null || true

# ------------------------------------------------- desktop integration + AppRun
cp "$SRC/packaging/linux/linbasic-studio.desktop" "$APPDIR/linbasic-studio.desktop"
cp "$SRC/packaging/linux/linbasic-studio.desktop" "$APPDIR/usr/share/applications/"
# the icon (phase 47): res/appicon, made from res/Icon.png by packaging/make-icons.py; every size in hicolor
ICONS="$SRC/ide/lbstudio/res/appicon"
cp "$ICONS/linbasic-studio-256.png" "$APPDIR/linbasic-studio.png"
cp "$ICONS/linbasic-studio-256.png" "$APPDIR/.DirIcon"
for n in 16 24 32 48 64 128 256 512; do
  mkdir -p "$APPDIR/usr/share/icons/hicolor/${n}x${n}/apps"
  cp "$ICONS/linbasic-studio-$n.png" "$APPDIR/usr/share/icons/hicolor/${n}x${n}/apps/linbasic-studio.png"
done
rm -f "$APPDIR/linbasic-studio.svg" "$APPDIR/usr/share/icons/hicolor/scalable/apps/linbasic-studio.svg"
install -m 755 "$SRC/packaging/linux/AppRun" "$APPDIR/AppRun"

# ------------------------------------------------------------------- squash
# readable by everyone (files copied by some tools are 0600: appimagetool refuses an AppDir like that)
chmod -R a+rX "$APPDIR"
rm -f "$OUT"
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGETOOL" --no-appstream --runtime-file "$RUNTIME" \
     --comp zstd "$APPDIR" "$OUT"
( cd "$(dirname "$OUT")" && sha256sum "$(basename "$OUT")" > "$(basename "$OUT").sha256" )
du -h "$OUT"
