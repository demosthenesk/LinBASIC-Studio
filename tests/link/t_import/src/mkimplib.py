#!/usr/bin/env python3
# mkimplib.py - an import library of a DLL in the short form of Microsoft, as LIB.EXE of Visual C++, POLIB of Pelles C
# and llvm-dlltool make it: the import descriptor of the DLL, the null descriptor and the null thunk (three COFF
# objects), then one IMPORT_OBJECT_HEADER for each procedure. For t_import (issue #12).
#   mkimplib.py x86|x64 <dll> <out.lib> <symbol>:<code|data>:<name|noprefix|undecorate|ordinal=N> ...
import os
import struct
import sys

NAMETYPES = {'name': 1, 'noprefix': 2, 'undecorate': 3}
DATA_ALIGN4, DATA_ALIGN8, DATA_ALIGN2 = 0xC0300040, 0xC0400040, 0xC0200040


def short_member(machine, sym, dll, kind, how):
    ordinal, ntype = 0, None
    if how.startswith('ordinal='):
        ordinal, ntype = int(how[8:]), 0
    else:
        ntype = NAMETYPES[how]
    names = sym.encode() + b'\0' + dll.encode() + b'\0'
    typ = 1 if kind == 'data' else 0
    return struct.pack('<HHHHIIHH', 0, 0xFFFF, 0, machine, 0, len(names), ordinal, typ | (ntype << 2)) + names


def coff(machine, secs, syms):
    """secs: [(name, bytes, flags, [(offset, symbol index, type)])]; syms: [(name, section, storage class)]"""
    strtab = bytearray(4)
    symtab = bytearray()
    for name, sec, sclass in syms:
        raw = name.encode('latin-1')
        if len(raw) <= 8:
            nm = raw.ljust(8, b'\0')
        else:
            nm = struct.pack('<II', 0, len(strtab))
            strtab += raw + b'\0'
        symtab += nm + struct.pack('<IhHBB', 0, sec, 0, sclass, 0)
    struct.pack_into('<I', strtab, 0, len(strtab))
    pos = 20 + 40 * len(secs)
    hdrs, body = bytearray(), bytearray()
    for name, content, flags, rel in secs:
        rptr = pos + len(body)
        body += content
        relptr = pos + len(body) if rel else 0
        for va, si, rt in rel:
            body += struct.pack('<IIH', va, si, rt)
        hdrs += name.encode().ljust(8, b'\0') + struct.pack('<IIIIIIHHI', 0, 0, len(content), rptr, relptr, 0,
                                                             len(rel), 0, flags)
    symoff = pos + len(body)
    return struct.pack('<HHIIIHH', machine, len(secs), 0, symoff, len(syms), 0, 0) + bytes(hdrs) + bytes(body) + \
        bytes(symtab) + bytes(strtab)


def ar_header(name, size):
    return f"{name:<16}{0:<12}{0:<6}{0:<6}{'0':<8}{size:<10}`\n".encode()


def main():
    arch, dll, out = sys.argv[1:4]
    x64 = arch == 'x64'
    machine = 0x8664 if x64 else 0x14c
    base = os.path.splitext(dll)[0]
    rva = 3 if x64 else 7                        # IMAGE_REL_AMD64_ADDR32NB, IMAGE_REL_I386_DIR32NB
    ptr = 8 if x64 else 4
    desc, null_desc, null_thunk = f'__IMPORT_DESCRIPTOR_{base}', '__NULL_IMPORT_DESCRIPTOR', f'\x7f{base}_NULL_THUNK_DATA'
    name6 = dll.encode() + b'\0'
    name6 += b'\0' * (len(name6) & 1)
    members = [  # (member, the symbols it defines)
        (coff(machine, [('.idata$2', bytes(20), DATA_ALIGN4, [(12, 2, rva), (0, 3, rva), (16, 4, rva)]),
                        ('.idata$6', name6, DATA_ALIGN2, [])],
              [(desc, 1, 2), ('.idata$2', 1, 0x68), ('.idata$6', 2, 3), ('.idata$4', 0, 0x68),
               ('.idata$5', 0, 0x68), (null_desc, 0, 2), (null_thunk, 0, 2)]), [desc]),
        (coff(machine, [('.idata$3', bytes(20), DATA_ALIGN4, [])], [(null_desc, 1, 2)]), [null_desc]),
        (coff(machine, [('.idata$5', bytes(ptr), DATA_ALIGN8 if x64 else DATA_ALIGN4, []),
                        ('.idata$4', bytes(ptr), DATA_ALIGN8 if x64 else DATA_ALIGN4, [])],
              [(null_thunk, 1, 2)]), [null_thunk]),
    ]
    for e in sys.argv[4:]:
        sym, kind, how = e.split(':')
        members.append((short_member(machine, sym, dll, kind, how),
                        ([sym] if kind == 'code' else []) + ['__imp_' + sym]))
    # the first linker member: each symbol and the member that defines it
    syms = [(s, k) for k, (_, names) in enumerate(members) for s in names]
    names = b''.join(s.encode('latin-1') + b'\0' for s, _ in syms)
    index_size = 4 + 4 * len(syms) + len(names)
    off = 8 + 60 + index_size + (index_size & 1)
    offsets = []
    for m, _ in members:
        offsets.append(off)
        off += 60 + len(m) + (len(m) & 1)
    index = struct.pack('>I', len(syms)) + b''.join(struct.pack('>I', offsets[k]) for _, k in syms) + names
    data = b'!<arch>\n' + ar_header('/', len(index)) + index + (b'\n' if len(index) & 1 else b'')
    for m, _ in members:
        data += ar_header(dll + '/', len(m)) + m + (b'\n' if len(m) & 1 else b'')
    open(out, 'wb').write(data)


if __name__ == '__main__':
    main()
