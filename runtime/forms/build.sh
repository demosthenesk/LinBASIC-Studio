#!/bin/sh
# build.sh - builds libvbforms.a, the forms runtime (Qt6) of programs compiled by lbvc
cd "$(dirname "$0")" || exit 1
CXX=${CXX:-g++}
CC=${CC:-gcc}
$CXX -O2 -g0 -fPIC -std=c++17 -Wall $(pkg-config --cflags ${LBVC_QT_PKG:-Qt6Widgets}) -c vbforms.cpp -o vbforms.o || exit 1
# CHMLib (chm/, LGPL): the .chm help files of the programs (help.inc), its names lbchm_...
for f in chm_lib lzx; do
    $CC -O2 -g0 -fPIC -w -include chm/lbchm.h -c chm/$f.c -o chm-$f.o || exit 1
done
# the screen of X11 (MIT-SHM, XFIXES, XTEST) and of Wayland (the portals, PipeWire) - Phase 59: their libraries by dlopen
$CC -O2 -g0 -fPIC -Wall -c screen_x11.c -o screen_x11.o || exit 1
$CC -O2 -g0 -fPIC -Wall $(pkg-config --cflags libpipewire-0.3 dbus-1 2>/dev/null) -c screen_wl.c -o screen_wl.o || exit 1
rm -f libvbforms.a && ar rcs libvbforms.a vbforms.o chm-chm_lib.o chm-lzx.o screen_x11.o screen_wl.o && \
    rm -f vbforms.o chm-chm_lib.o chm-lzx.o screen_x11.o screen_wl.o \
    && echo "runtime/forms/libvbforms.a built"
# libvbforms.so: the same runtime as a shared library, for the programs the bundled Tiny C Compiler
# of the AppImage builds (tcc links C, not the C++ of libvbforms.a); it goes next to such a program
$CXX -shared -o libvbforms.so -Wl,--whole-archive libvbforms.a -Wl,--no-whole-archive \
    $(pkg-config --libs ${LBVC_QT_PKG:-Qt6Widgets}) -s || exit 1
echo "runtime/forms/libvbforms.so built"
# libvbweb.so: the WebBrowser on Qt WebEngine (vbweb.cpp, Phase 34), opened by the forms runtime when it is there;
# Qt6Network: the synchronous messages of the pages of a DHTML Application (Phase 61)
WEBPKG=${LBVC_WEB_PKG:-Qt6WebEngineWidgets}
if pkg-config --exists $WEBPKG; then
    $CXX -O2 -g0 -fPIC -std=c++17 -Wall -shared $(pkg-config --cflags $WEBPKG ${LBVC_QT_PKG:-Qt6Widgets} Qt6PrintSupport Qt6Network) vbweb.cpp \
        -o libvbweb.so $(pkg-config --libs $WEBPKG Qt6PrintSupport Qt6Network) -s || exit 1
    echo "runtime/forms/libvbweb.so built"
else
    echo "runtime/forms/libvbweb.so not built: no $WEBPKG (sudo apt install qt6-webengine-dev)"
fi
