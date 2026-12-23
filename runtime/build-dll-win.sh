#!/bin/sh
# build-dll-win.sh - the runtime of LinBASIC Studio as DLLs for Windows, for the programs that the
# bundled Tiny C Compiler (tcc) builds on Windows (Phase 5): runtime/<target>/dll/
#   vbrt.dll     libvbrt (the language)            vbrt.def
#   vbdb.dll     libvbdb (DAO / ADO over SQLite)   vbdb.def
#   vbforms.dll  libvbforms (the forms, Qt 5)      vbforms.def
#   lbsrv.o, lbsrv-ocx.o, lbsrv-exe.o   the COM server of an ActiveX DLL, Control, EXE (comserver.c, ocxsrv.c)
# The .def files are what tcc links with (tcc -impdef). The static libraries are built first
# (build-win.sh, db/build-win.sh, forms/build-win.sh).
#   ./build-dll-win.sh win64 | win32 [a tcc that runs here; default <target>/tcc/cross-tcc of
#                                    packaging/build-tcc.sh]
cd "$(dirname "$0")" || exit 1
case "$1" in
    win64) T=x86_64-w64-mingw32; TCC=${2:-$1/tcc/cross-tcc} ;;
    win32) T=i686-w64-mingw32; TCC=${2:-$1/tcc/cross-tcc} ;;
    *) echo "usage: $0 win32|win64 [tcc]"; exit 2 ;;
esac
CC=$(command -v $T-gcc-posix || command -v $T-gcc) || { echo "$T-gcc not found (sudo apt install mingw-w64)"; exit 1; }
CXX=$(command -v $T-g++-posix || command -v $T-g++)
K=$1
D=$K/dll
mkdir -p "$D"
for f in "$K/libvbrt.a" "$K/libvbdb.a" "$K/libvbforms.a"; do
    [ -f "$f" ] || { echo "$f is missing (build-win.sh, db/build-win.sh, forms/build-win.sh)"; exit 1; }
done
# vbrt.dll: everything of libvbrt; the C runtime of mingw inside (no libgcc DLL)
$CC -shared -o "$D/vbrt.dll" -Wl,--whole-archive "$K/libvbrt.a" -Wl,--no-whole-archive \
    -Wl,--export-all-symbols -Wl,--add-stdcall-alias -static-libgcc -lwinmm -lws2_32 -lwininet -lgdi32 -lm -s || exit 1
# (--add-stdcall-alias: vb_comvt_qi as well as vb_comvt_qi@12, the name tcc looks for - the vtables of a COM server)
# vbdb.dll: SQLite, the .mdb import and DAO / ADO, on vbrt.dll
$CC -shared -o "$D/vbdb.dll" -Wl,--whole-archive "$K/libvbdb.a" -Wl,--no-whole-archive \
    "$D/vbrt.dll" -lws2_32 -lwininet -Wl,--export-all-symbols -static-libgcc -static -s || exit 1   # (ws2_32: RDS, Phase 41; wininet: its https, Phase 51)
# vbforms.dll: the forms on Qt 5 (its DLLs go next to the program), on vbrt.dll
Q=$K/qt/lib
$CXX -shared -o "$D/vbforms.dll" -Wl,--whole-archive "$K/libvbforms.a" -Wl,--no-whole-archive \
    "$D/vbrt.dll" -L"$Q" -lQt5Widgets -lQt5Gui -lQt5Core -lwinmm -lws2_32 -lwininet -lgdi32 -luser32 -lwinspool -Wl,--export-all-symbols \
    -static-libgcc -static-libstdc++ -static -s || exit 1
# the COM servers that tcc links (Phase 21: an ActiveX DLL / EXE / Control made by the IDE of Windows): comserver.c
# (and ocxsrv.c for an .ocx) made here, with what they take of mingw-w64's libuuid (the IIDs) in the same object;
# entries lb_srv_* (LB_SRV_STUB) that the compiler's stub exports; the runtime's data from vbrt.dll (VB_DLL_IMPORT)
LD=$(command -v $T-ld) || { echo "$T-ld not found"; exit 1; }
UUID=$(dirname "$($CC -print-file-name=libuuid.a)")
for v in "" ocx exe doc dhtml; do
    case $v in
        ocx) defs="-DVB_OCX" ;; doc) defs="-DVB_UDOC" ;; dhtml) defs="-DVB_DHTML" ;; *) defs="" ;;
    esac
    $CC -O1 -w -D__USE_MINGW_ANSI_STDIO=0 -DVB_DLL_IMPORT -DLB_SRV_STUB $defs -I. -c comserver.c -o "$D/cs.o" || exit 1
    objs="$D/cs.o"
    if [ "$v" = ocx ]; then
        $CC -O1 -w -D__USE_MINGW_ANSI_STDIO=0 -DVB_DLL_IMPORT -DVB_OCX -I. -c ocxsrv.c -o "$D/ocxsrv.o" || exit 1
        objs="$objs $D/ocxsrv.o"
    fi
    if [ "$v" = doc ]; then                    # (Phase 56: the user documents of an ActiveX Document DLL / EXE)
        $CC -O1 -w -D__USE_MINGW_ANSI_STDIO=0 -DVB_DLL_IMPORT -I. -c udocsrv.c -o "$D/udocsrv.o" || exit 1
        objs="$objs $D/udocsrv.o"
    fi
    if [ "$v" = dhtml ]; then                  # (Phase 61: the objects of the pages of a DHTML Application in IE)
        $CC -O1 -w -D__USE_MINGW_ANSI_STDIO=0 -DVB_DLL_IMPORT -I. -c dhtmlsrv.c -o "$D/dhtmlsrv.o" || exit 1
        objs="$objs $D/dhtmlsrv.o"
    fi
    $LD -r -o "$D/lbsrv${v:+-$v}.o" $objs -L"$UUID" -luuid -lmingwex || exit 1
    rm -f "$D/cs.o" "$D/ocxsrv.o" "$D/udocsrv.o" "$D/dhtmlsrv.o"
done
# what tcc links with
case "$TCC" in /*) ;; */*) TCC="$PWD/$TCC" ;; esac
if command -v "$TCC" >/dev/null 2>&1; then
    for n in vbrt vbdb vbforms; do
        (cd "$D" && "$TCC" -impdef $n.dll -o $n.def) || exit 1
    done
else
    echo "($TCC not found: no .def files; tcc -impdef makes them)"
fi
echo "runtime/$K/dll built"
