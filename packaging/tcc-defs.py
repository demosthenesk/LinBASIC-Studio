#!/usr/bin/env python3
# tcc-defs.py - the import lists (.def) of more DLLs of Windows for the Tiny C Compiler of LinBASIC Studio, so that
# an object file of the user (Declare ... Lib "x.obj") can call them when tcc links the program (tinycc has only
# kernel32, user32, gdi32, msvcrt and ws2_32). The names are read from the export tables of Wine's DLLs
# (LGPL-2.1, https://www.winehq.org/): only the names of the functions, no code.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 packaging/tcc-defs.py [wine-dll-folder]   -> packaging/tcc-defs/*.def (build-tcc.sh copies them)
import os, struct, sys

DLLS = ['advapi32.dll', 'comctl32.dll', 'comdlg32.dll', 'ole32.dll', 'oleaut32.dll', 'shell32.dll',
        'shlwapi.dll', 'version.dll', 'winmm.dll', 'winspool.drv', 'wininet.dll', 'msimg32.dll']


def exports(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    assert d[pe:pe + 4] == b'PE\0\0', path
    nsec, = struct.unpack_from('<H', d, pe + 6)
    optsz, = struct.unpack_from('<H', d, pe + 20)
    opt = pe + 24
    magic, = struct.unpack_from('<H', d, opt)
    erva, = struct.unpack_from('<I', d, opt + (96 if magic == 0x10b else 112))
    secs = [struct.unpack_from('<8sIIII', d, opt + optsz + 40 * i) for i in range(nsec)]

    def off(rva):
        for _, vsz, va, rsz, ptr in secs:
            if va <= rva < va + max(vsz, rsz):
                return rva - va + ptr
        raise ValueError(hex(rva))
    e = off(erva)
    nnames, = struct.unpack_from('<I', d, e + 24)
    names_rva, = struct.unpack_from('<I', d, e + 32)
    out = []
    for i in range(nnames):
        r, = struct.unpack_from('<I', d, off(names_rva) + 4 * i)
        s = off(r)
        out.append(d[s:d.index(b'\0', s)].decode('ascii'))
    return sorted(set(out))


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else '/usr/lib/x86_64-linux-gnu/wine/x86_64-windows'
    dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'tcc-defs')
    os.makedirs(dst, exist_ok=True)
    for dll in DLLS:
        names = [n for n in exports(os.path.join(src, dll)) if not n.lower().startswith(('__wine', 'wine_'))]
        base = os.path.splitext(dll)[0]
        with open(os.path.join(dst, base + '.def'), 'w', newline='\n') as f:
            f.write(f'LIBRARY {dll}\n\nEXPORTS\n')
            f.write(''.join(n + '\n' for n in names))
        print(f'{base}.def: {len(names)}')


if __name__ == '__main__':
    main()
