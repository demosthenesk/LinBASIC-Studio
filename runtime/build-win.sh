#!/bin/sh
# build-win.sh - libvbrt.a for Windows with mingw-w64 (on Linux: sudo apt install mingw-w64)
#   ./build-win.sh win64      runtime/win64/libvbrt.a
#   ./build-win.sh win32      runtime/win32/libvbrt.a
cd "$(dirname "$0")" || exit 1
case "$1" in
    win64) T=x86_64-w64-mingw32 ;;
    win32) T=i686-w64-mingw32 ;;
    *) echo "usage: $0 win32|win64"; exit 2 ;;
esac
CC=$(command -v $T-gcc-posix || command -v $T-gcc) || { echo "$T-gcc not found (sudo apt install mingw-w64)"; exit 1; }
python3 mkerrors.py >/dev/null || exit 1
OUT=$1
mkdir -p "$OUT/obj"
SRCS="core variant longlong decimal intl array io lib object binfile dll varray format settings resource os scripting vbscript xml xmlhttp xmlsax tli component probe mts mci mci_win serial net inet stdfmt lbmapi mapi addin com comhost debug ec_os dbgpipe_win winui ws64 crypt64 webclass dhtml rpcnt racli dcomcli"
for f in $SRCS; do $CC -O2 -g0 -Wall -Wno-unused-result -Wno-unused-function -Wno-unused-variable -c $f.c -o "$OUT/obj/$f.o" || exit 1; done
rm -f "$OUT/libvbrt.a" && ${CC%gcc*}ar rcs "$OUT/libvbrt.a" "$OUT"/obj/*.o 2>/dev/null || $T-ar rcs "$OUT/libvbrt.a" "$OUT"/obj/*.o
rm -rf "$OUT/obj"
echo "runtime/$OUT/libvbrt.a built"
# lbaxhost.exe: an ActiveX control of COM for the designer of the IDE (what it saves, its picture; Phase 15.4)
$CC -O2 -g0 -Wall -mwindows lbaxhost.c "$OUT/libvbrt.a" -lwinmm -lws2_32 -lwininet -static -s -o "$OUT/lbaxhost.exe" \
    && echo "runtime/$OUT/lbaxhost.exe built"
# lbcomhost.exe: the COM host of the programs on Linux, in Wine (Phase 15.6)
$CC -O2 -g0 -Wall lbcomhost.c -lole32 -loleaut32 -luuid -lgdi32 -static -s -o "$OUT/lbcomhost.exe" \
    && echo "runtime/$OUT/lbcomhost.exe built"
# lbaddinhost.exe: the host of the add-ins compiled by VB6 (COM DLLs) for the Windows IDE (Phase 63; its VBIDE / Office
# interfaces: lbaddinhost_tab.inc, made by mkaddinhost.py)
python3 mkaddinhost.py >/dev/null && $CC -O2 -g0 -Wall -mwindows lbaddinhost.c -lole32 -loleaut32 -luuid -lws2_32 -lshell32 \
    -static -s -o "$OUT/lbaddinhost.exe" && echo "runtime/$OUT/lbaddinhost.exe built"
# lbsdicli.exe: the T-SQL Debugger's object that SQL Server's debugging interface (SDI) calls back (Phase 64 part 3; 32-bit
# programs of Windows on the SQL Server machine or on the client, both packages and the AppImage carry the win32 one)
$CC -O2 -g0 -Wall -mwindows lbsdicli.c -lole32 -loleaut32 -luuid -lws2_32 -lshell32 -static -s -o "$OUT/lbsdicli.exe" \
    && echo "runtime/$OUT/lbsdicli.exe built"
# lbautmgr.exe: the Automation Manager (Phase 65 part 2), the server of Remote Automation as AUTMGR32 of VB6 Enterprise
# (the packages carry the win32 one: it makes the 32-bit classes of VB6 in its process too, as AUTMGR32)
$CC -O2 -g0 -Wall -mwindows lbautmgr.c -lrpcrt4 -lole32 -loleaut32 -luuid -lws2_32 -ladvapi32 -static -s \
    -o "$OUT/lbautmgr.exe" && echo "runtime/$OUT/lbautmgr.exe built"
