#!/bin/sh
# build.sh - the files of t_import and t_importg (issue #12): lbimp.dll, its import libraries and caller.obj, for
# win32 and win64 (mingw-w64, nasm). t_import: lbimp.lib in the short form of Microsoft (mkimplib.py); t_importg:
# lbimp.lib in the long form of GNU dlltool.
set -e
cd "$(dirname "$0")"
t=..
g=../../t_importg
mkdir -p $t/win32 $t/win64 $g/win32 $g/win64
i686-w64-mingw32-gcc -O2 -shared -s -static-libgcc -o $t/win32/lbimp.dll lbimp.c lbimp32.def
x86_64-w64-mingw32-gcc -O2 -shared -s -static-libgcc -o $t/win64/lbimp.dll lbimp.c lbimp64.def
nasm -f win32 caller32.asm -o $t/win32/caller.obj
nasm -f win64 caller64.asm -o $t/win64/caller.obj
python3 mkimplib.py x86 lbimp.dll $t/win32/lbimp.lib _Add@8:code:undecorate _Mul@8:code:noprefix \
    _Sub3:code:noprefix _Neg@4:code:ordinal=7 _Counter:data:noprefix
python3 mkimplib.py x64 lbimp.dll $t/win64/lbimp.lib Add:code:name Mul:code:name Sub3:code:name \
    Neg:code:ordinal=7 Counter:data:name
s="$(pwd)"
(cd $g/win32 && i686-w64-mingw32-dlltool -d "$s/implibg32.def" -D lbimp.dll -l lbimp.lib)
(cd $g/win64 && x86_64-w64-mingw32-dlltool -d "$s/lbimp64.def" -D lbimp.dll -l lbimp.lib)
for k in win32 win64; do
    cp $t/$k/lbimp.dll $t/$k/caller.obj $g/$k/
done
