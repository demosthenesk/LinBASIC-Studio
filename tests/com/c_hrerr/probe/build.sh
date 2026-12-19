#!/bin/sh
# build.sh [OUTDIR]: lbdisperr32.dll and lbdisperr64.dll (mingw-w64) from lbdisperr.c - the COM object of c_hrerr / c_case
D=$(cd "$(dirname "$0")" && pwd); O=${1:-$D}
for a in 32 64; do
    case $a in 32) cc=i686-w64-mingw32-gcc ;; 64) cc=x86_64-w64-mingw32-gcc ;; esac
    $cc -O2 -Wall -shared -o "$O/lbdisperr$a.dll" "$D/lbdisperr.c" -Wl,--kill-at -static-libgcc -lole32 -loleaut32 -luuid || exit 1
done
