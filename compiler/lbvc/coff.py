# LinBASIC Studio - lbvc: object files of Windows (Microsoft COFF: Pelles C, POASM, MASM, MSVC, MinGW, NASM -f win32 /
# win64) made into ELF objects, for the Tiny C Compiler that links the Windows programs of the AppImage and of the IDE
# of Windows (it reads only ELF). A Declare whose Lib is a .obj or .lib links it into the program (issue #7).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""coff_to_elf(data) -> bytes of an ELF relocatable object (ELF32 i386 or ELF64 x86-64), or raise CoffError.
read_lib(data) -> ([(name, COFF bytes)], [import]) of a .lib archive: its object files, and the procedures of DLLs
its import objects name (an import library of a DLL: the short form of Visual C++ / Pelles C / LLVM, and the long
form of GNU dlltool). tcc_imports(imports, is64) -> the .def files and the archive of stubs that make tcc import them."""
import re
import struct

I386, AMD64 = 0x14c, 0x8664


class CoffError(Exception):
    pass


# COFF section flags
SCN_CNT_CODE, SCN_CNT_INIT, SCN_CNT_UNINIT = 0x20, 0x40, 0x80
SCN_LNK_INFO, SCN_LNK_REMOVE, SCN_MEM_DISCARDABLE = 0x200, 0x800, 0x02000000
SCN_MEM_EXECUTE, SCN_MEM_WRITE = 0x20000000, 0x80000000


def is_coff(data):
    return len(data) >= 20 and struct.unpack_from('<H', data, 0)[0] in (I386, AMD64)


def _out_section(name, flags):
    """the ELF section a COFF section goes to, or None (directives, debug data, unwind tables)"""
    base = name.split('$', 1)[0]
    if flags & (SCN_LNK_INFO | SCN_LNK_REMOVE) or base in ('.drectve', '.debug', '.pdata', '.xdata', '.eh_frame',
                                                           '.comment', '.note', '.llvm_addrsig') \
            or (flags & SCN_MEM_DISCARDABLE) or base.startswith('.debug'):
        return None
    if flags & SCN_CNT_UNINIT or base == '.bss':
        return '.bss'
    if flags & SCN_CNT_CODE or flags & SCN_MEM_EXECUTE:
        return '.text'
    if flags & SCN_MEM_WRITE:
        return '.data'
    return '.rodata'


def tcc_name(name):
    """a global name of an x86 COFF object as the tcc of LinBASIC Studio names it: a C (cdecl) name has no
    underscore there (_strlen -> strlen); __stdcall (_F@8), __fastcall (@F@8) and C++ (?F@@...) names stay. The
    pointer to a procedure of a DLL (dllimport) is __imp_ and the plain name for tcc: __imp__GetTickCount@0 ->
    __imp_GetTickCount"""
    if name.startswith('__imp_'):
        base = name[6:]
        if base.startswith('_'):
            base = base[1:]
            at = base.rfind('@')
            if at > 0 and base[at + 1:].isdigit():
                base = base[:at]
        return '__imp_' + base
    if name.startswith('_') and '@' not in name:
        return name[1:]
    return name


STDCALL_NAME = re.compile(r'^_[^@]+@\d+$')        # _F@8: a __stdcall procedure of 32-bit Windows


def coff_data_only(data):
    """an object of data alone (bin2coff's, a block of bytes): no code and no relocation in what is kept, so it is
    the same for x86, x64 and Linux - only the names differ (issue #13)"""
    if not is_coff(data):
        return False
    machine, nsec, _, _, _, optsize, _ = struct.unpack_from('<HHIIIHH', data, 0)
    kept = 0
    for i in range(nsec):
        o = 20 + optsize + i * 40
        name = data[o:o + 8].rstrip(b'\0').decode('latin-1')
        nrel = struct.unpack_from('<H', data, o + 32)[0]
        flags = struct.unpack_from('<I', data, o + 36)[0]
        out = _out_section(name if not name.startswith('/') else '.data', flags)
        if out is None:
            continue
        if out == '.text' or nrel:
            return False
        kept += 1
    return kept > 0


def coff_retarget(data, machine):
    """the COFF object of data alone made for the other machine: x86 names have an underscore before a C name
    (_pString), x64 ones not (pString) - its external names change with it"""
    m0, nsec, ts, symoff, nsym, optsize, ch = struct.unpack_from('<HHIIIHH', data, 0)
    if m0 == machine:
        return data
    strtab_off = symoff + nsym * 18
    old_tab = data[strtab_off + 4:strtab_off + struct.unpack_from('<I', data, strtab_off)[0]] \
        if len(data) >= strtab_off + 4 else b''
    new_tab = bytearray(old_tab)
    syms = bytearray(data[symoff:strtab_off])
    i = 0
    while i < nsym:
        o = i * 18
        raw = bytes(syms[o:o + 8])
        sclass, naux = syms[o + 16], syms[o + 17]
        if sclass in (2, 105):                       # EXTERNAL, WEAK_EXTERNAL
            if raw[:4] == b'\0\0\0\0':
                so = struct.unpack_from('<I', raw, 4)[0] - 4
                name = old_tab[so:old_tab.index(b'\0', so)].decode('latin-1')
            else:
                name = raw.rstrip(b'\0').decode('latin-1')
            if machine == AMD64 and name.startswith('_') and not STDCALL_NAME.match(name):
                name = name[1:]
            elif machine == I386 and not name.startswith(('_', '@', '?')):
                name = '_' + name
            nb = name.encode('latin-1')
            if len(nb) <= 8:
                syms[o:o + 8] = nb.ljust(8, b'\0')
            else:
                syms[o:o + 8] = b'\0\0\0\0' + struct.pack('<I', len(new_tab) + 4)
                new_tab += nb + b'\0'
        i += 1 + naux
    head = bytearray(data[:symoff])
    struct.pack_into('<H', head, 0, machine)
    return bytes(head) + bytes(syms) + struct.pack('<I', len(new_tab) + 4) + bytes(new_tab)


def coff_to_elf(data, what='object', rename=True):
    if not is_coff(data):
        raise CoffError(f"{what}: not an object file of Windows (Microsoft COFF)")
    machine, nsec, _, symoff, nsym, optsize, _ = struct.unpack_from('<HHIIIHH', data, 0)
    is64 = machine == AMD64
    strtab_off = symoff + nsym * 18

    def cname(raw):                              # an 8-byte name, or /offset into the string table
        if raw[:1] == b'/' and raw[1:].rstrip(b'\0').isdigit():
            o = strtab_off + int(raw[1:].rstrip(b'\0'))
            return data[o:data.index(b'\0', o)].decode('latin-1')
        return raw.rstrip(b'\0').decode('latin-1')

    def symname(raw):
        if raw[:4] == b'\0\0\0\0':
            o = strtab_off + struct.unpack_from('<I', raw, 4)[0]
            return data[o:data.index(b'\0', o)].decode('latin-1')
        return raw.rstrip(b'\0').decode('latin-1')

    secs = []
    for i in range(nsec):
        o = 20 + optsize + i * 40
        raw = data[o:o + 8]
        vsize, vaddr, rsize, rptr, relptr, _, nrel, _, flags = struct.unpack_from('<IIIIIIHHI', data, o + 8)
        name = cname(raw)
        align = (flags >> 20) & 0xF
        align = 1 << (align - 1) if align else (16 if is64 else 4)
        if flags & 0x01000000 and nrel == 0xFFFF:  # IMAGE_SCN_LNK_NRELOC_OVFL: the real count is the first relocation
            nrel = struct.unpack_from('<I', data, relptr + 4)[0]
            relptr += 10
        secs.append(dict(name=name, flags=flags, size=rsize, ptr=rptr, relptr=relptr, nrel=nrel, align=align,
                         out=_out_section(name, flags)))
    # the symbols
    syms = []                                    # index in COFF -> dict
    i = 0
    while i < nsym:
        o = symoff + i * 18
        raw = data[o:o + 8]
        value, secno, typ, sclass, naux = struct.unpack_from('<IhHBB', data, o + 8)
        syms.append(dict(i=i, name=symname(raw), value=value, sec=secno, type=typ, sclass=sclass))
        i += 1 + naux
        for _ in range(naux):
            syms.append(None)
    # ELF sections: the kept COFF sections, each with its relocations
    kept = [k for k, s in enumerate(secs) if s['out']]
    shstr = bytearray(b'\0')
    strtab = bytearray(b'\0')

    def add_str(tab, s):
        off = len(tab)
        tab += s.encode('latin-1') + b'\0'
        return off

    elf_index = {}                               # COFF section number (1-based) -> ELF section index
    for n, k in enumerate(kept):
        elf_index[k + 1] = 1 + n
    # ELF symbols: null, a section symbol for each kept section, the locals, then the globals
    esyms = [(0, 0, 0, 0, 0, 0)]                 # (name, value, size, info, other, shndx)
    sym_map = {}                                 # COFF symbol index -> ELF symbol index
    for k in kept:
        esyms.append((0, 0, 0, 3, 0, elf_index[k + 1]))   # STT_SECTION, STB_LOCAL
    sec_sym = {k + 1: 1 + n for n, k in enumerate(kept)}
    locals_, globals_ = [], []
    for s in syms:
        if s is None or s['sclass'] in (103, 104):  # FILE, SECTION (of COMDAT) / debug ones
            continue
        if s['sclass'] == 3 and s['value'] == 0 and s['sec'] > 0 and s['name'] == secs[s['sec'] - 1]['name']:
            if s['sec'] in sec_sym:
                sym_map[s['i']] = sec_sym[s['sec']]   # the symbol of a section: the section symbol
            continue
        if s['sclass'] in (2, 105):              # EXTERNAL, WEAK_EXTERNAL
            if rename and not is64:
                s['name'] = tcc_name(s['name'])
            globals_.append(s)
        elif s['sclass'] in (3, 6, 101):         # STATIC, LABEL, FUNCTION
            if s['sec'] > 0 and s['sec'] in elf_index:
                locals_.append(s)
    for s in locals_:
        sym_map[s['i']] = len(esyms)
        typ = 2 if (s['type'] >> 4) == 2 else 0  # STT_FUNC for a function
        esyms.append((add_str(strtab, s['name']), s['value'], 0, typ, 0, elf_index[s['sec']]))
    first_global = len(esyms)
    for s in globals_:
        sym_map[s['i']] = len(esyms)
        if s['sec'] > 0:
            if s['sec'] not in elf_index:         # defined in a section left out: unusable, but known
                esyms.append((add_str(strtab, s['name']), 0, 0, 0x10, 0, 0))
                continue
            typ = 2 if (s['type'] >> 4) == 2 else 1 if secs[s['sec'] - 1]['out'] in ('.data', '.rodata', '.bss') else 0
            esyms.append((add_str(strtab, s['name']), s['value'], 0, 0x10 | typ, 0, elf_index[s['sec']]))
        elif s['sec'] == 0 and s['value']:       # a common symbol: its size
            esyms.append((add_str(strtab, s['name']), 16 if is64 else 4, s['value'], 0x11, 0, 0xFFF2))
        elif s['sec'] == -1:                     # absolute
            esyms.append((add_str(strtab, s['name']), s['value'], 0, 0x10, 0, 0xFFF1))
        else:                                    # undefined
            # a __stdcall procedure (_MessageBoxA@16, issue #12) marked as tcc marks its own (ST_PE_STDCALL): tcc
            # then finds it in a DLL under its plain name (MessageBoxA), as the import libraries of Windows do
            other = 0x40 if not is64 and STDCALL_NAME.match(s['name']) else 0
            esyms.append((add_str(strtab, s['name']), 0, 0, 0x10, other, 0))
    # the contents and the relocations
    contents = []
    relocs = []
    for k in kept:
        s = secs[k]
        body = bytearray(data[s['ptr']:s['ptr'] + s['size']]) if s['out'] != '.bss' and s['ptr'] else bytearray(s['size'])
        rel = []
        for r in range(s['nrel']):
            o = s['relptr'] + r * 10
            va, si, rtype = struct.unpack_from('<IIH', data, o)
            if si not in sym_map:
                sm = syms[si] if si < len(syms) else None
                raise CoffError(f"{what}: a relocation against {sm['name'] if sm else si} that cannot be kept")
            es = sym_map[si]
            if is64:
                if rtype == 1:                   # ADDR64
                    a = struct.unpack_from('<q', body, va)[0]; struct.pack_into('<q', body, va, 0)
                    rel.append((va, es, 1, a))   # R_X86_64_64
                elif rtype == 2:                 # ADDR32
                    a = struct.unpack_from('<i', body, va)[0]; struct.pack_into('<i', body, va, 0)
                    rel.append((va, es, 10, a))  # R_X86_64_32
                elif 4 <= rtype <= 9:            # REL32, REL32_1 .. REL32_5
                    a = struct.unpack_from('<i', body, va)[0]; struct.pack_into('<i', body, va, 0)
                    rel.append((va, es, 2, a - 4 - (rtype - 4)))   # R_X86_64_PC32
                elif rtype == 3:                 # ADDR32NB: an address relative to the image (unwind data)
                    raise CoffError(f"{what}: an image-relative address (ADDR32NB) in {s['name']} is not supported")
                elif rtype == 0:
                    continue
                else:
                    raise CoffError(f"{what}: relocation type {rtype} of x64 is not supported")
            else:
                if rtype == 6:                   # DIR32
                    rel.append((va, es, 1, None))    # R_386_32, the addend in place
                elif rtype == 0x14:              # REL32: COFF counts from the end of the field, ELF from its start
                    a = struct.unpack_from('<i', body, va)[0]
                    struct.pack_into('<i', body, va, a - 4)
                    rel.append((va, es, 2, None))    # R_386_PC32
                elif rtype == 0:
                    continue
                else:
                    raise CoffError(f"{what}: relocation type {rtype} of x86 is not supported")
        contents.append(body)
        relocs.append(rel)
    # the ELF file
    sh = []                                      # (name, type, flags, data, link, info, align, entsize)
    for n, k in enumerate(kept):
        s = secs[k]
        out = s['out']
        flags = 2 | (4 if out == '.text' else 0) | (1 if out in ('.data', '.bss') else 0)   # ALLOC, EXEC, WRITE
        sh.append([out, 8 if out == '.bss' else 1, flags, contents[n], 0, 0, s['align'], 0, len(contents[n])])
    nprog = len(sh)
    symtab_index = 1 + nprog + sum(1 for r in relocs if r)
    for n, rel in enumerate(relocs):
        if not rel:
            continue
        b = bytearray()
        for va, es, rt, a in rel:
            if is64:
                b += struct.pack('<QQq', va, (es << 32) | rt, a)
            else:
                b += struct.pack('<II', va, (es << 8) | rt)
        sh.append([('.rela' if is64 else '.rel') + sh[n][0], 4 if is64 else 9, 0x40, bytes(b), symtab_index, 1 + n,
                   8 if is64 else 4, 24 if is64 else 8, len(b)])
    sb = bytearray()
    for name, value, size, info, other, shndx in esyms:
        if is64:
            sb += struct.pack('<IBBHQQ', name, info, other, shndx, value, size)
        else:
            sb += struct.pack('<IIIBBH', name, value, size, info, other, shndx)
    sh.append(['.symtab', 2, 0, bytes(sb), symtab_index + 1, first_global, 8 if is64 else 4, 24 if is64 else 16, len(sb)])
    sh.append(['.strtab', 3, 0, bytes(strtab), 0, 0, 1, 0, len(strtab)])
    sh.append(['.shstrtab', 3, 0, None, 0, 0, 1, 0, 0])
    names = [add_str(shstr, x[0]) for x in sh]
    sh[-1][3] = bytes(shstr)
    sh[-1][8] = len(shstr)
    ehsize = 64 if is64 else 52
    shentsize = 64 if is64 else 40
    body = bytearray()
    offsets = []
    pos = ehsize
    for x in sh:
        al = max(x[6], 1)
        pad = (-pos) % al
        body += b'\0' * pad
        pos += pad
        offsets.append(pos)
        if x[1] != 8:                            # NOBITS (.bss): no bytes in the file
            body += x[3]
            pos += len(x[3])
    pad = (-pos) % 8
    body += b'\0' * pad
    pos += pad
    shoff = pos
    shdrs = bytearray(shentsize)                 # the null section
    for n, x in enumerate(sh):
        name, typ, flags, _, link, info, align, entsize, size = x
        if is64:
            shdrs += struct.pack('<IIQQQQIIQQ', names[n], typ, flags, 0, offsets[n], size, link, info, align, entsize)
        else:
            shdrs += struct.pack('<IIIIIIIIII', names[n], typ, flags, 0, offsets[n], size, link, info, align, entsize)
    nsh = len(sh) + 1
    ident = b'\x7fELF' + bytes([2 if is64 else 1, 1, 1, 0]) + b'\0' * 8
    if is64:
        eh = ident + struct.pack('<HHIQQQIHHHHHH', 1, 62, 1, 0, 0, shoff, 0, ehsize, 0, 0, shentsize, nsh, nsh - 1)
    else:
        eh = ident + struct.pack('<HHIIIIIHHHHHH', 1, 3, 1, 0, 0, shoff, 0, ehsize, 0, 0, shentsize, nsh, nsh - 1)
    return bytes(eh) + bytes(body) + bytes(shdrs)


def read_lib(data, what='library'):
    """the object files of a library of Windows (.lib: an archive of COFF objects) and the procedures of DLLs its
    import objects name: ([(name, COFF bytes)], [import]); an import is a dict(dll, pub, name, ordinal, data):
    pub the name the code calls (_MessageBoxA@16), name the one the DLL exports (MessageBoxA; None: by ordinal)"""
    if not data.startswith(b'!<arch>\n'):
        raise CoffError(f"{what}: not a library of Windows (.lib)")
    out, imports = [], []
    pos = 8
    longnames = b''
    seen = set()
    while pos + 60 <= len(data):
        hdr = data[pos:pos + 60]
        name = hdr[:16].decode('latin-1').rstrip()
        size = int(hdr[48:58].decode('latin-1').strip() or 0)
        body = data[pos + 60:pos + 60 + size]
        pos += 60 + size + (size & 1)
        if name in ('/', '/SYM64/'):              # the symbol indexes
            continue
        if name == '//':
            longnames = body
            continue
        if name.startswith('/') and name[1:].isdigit():
            o = int(name[1:])
            end = longnames.find(b'\0', o)
            end = longnames.find(b'/\n', o) if end < 0 else end
            name = longnames[o:end].decode('latin-1').rstrip('/')
        else:
            name = name.rstrip('/')
        if body[:4] == b'\0\0\xff\xff':          # an import object (the short form): a procedure of a DLL
            imp = _short_import(body, what)
            if imp and (imp['dll'].lower(), imp['pub']) not in seen:
                seen.add((imp['dll'].lower(), imp['pub']))
                imports.append(imp)
            continue
        if is_coff(body):
            out.append((name, body))
    # the long form (GNU dlltool): objects with .idata$ sections, a head and a tail for each DLL
    longs = [(n, m, _coff_parts(m)) for n, m in out]
    if any(p['idata'] for _, _, p in longs):
        imports += [i for i in _long_imports([p for _, _, p in longs if p['idata']], what)
                    if (i['dll'].lower(), i['pub']) not in seen]
        out = [(n, m) for n, m, p in longs if not p['idata']]
    return out, imports


def lib_members(data, what='library'):
    """the object files of a static library of Windows (.lib: an archive of COFF objects)"""
    return read_lib(data, what)[0]


def _short_import(body, what):
    """IMPORT_OBJECT_HEADER, the symbol name, the DLL name (and the export name of IMPORT_OBJECT_NAME_EXPORTAS)"""
    if len(body) < 20:
        raise CoffError(f"{what}: a broken import object")
    _, _, _, machine, _, size, ordhint, flags = struct.unpack_from('<HHHHIIHH', body, 0)
    parts = body[20:20 + size].split(b'\0')
    if len(parts) < 2:
        raise CoffError(f"{what}: a broken import object")
    pub, dll = parts[0].decode('latin-1'), parts[1].decode('latin-1')
    typ, ntype = flags & 3, (flags >> 2) & 7
    if typ == 2:                                 # IMPORT_OBJECT_CONST: no code can use it
        return None
    if ntype == 0:                               # IMPORT_OBJECT_ORDINAL
        exp = None
    elif ntype == 1:                             # NAME: as the symbol
        exp = pub
    elif ntype in (2, 3):                        # NAME_NOPREFIX, NAME_UNDECORATE (the _ only of x86)
        exp = pub[1:] if pub[:1] in ('?', '@') or pub[:1] == '_' and machine == I386 else pub
        if ntype == 3 and '@' in exp:
            exp = exp[:exp.index('@')]
    else:                                        # NAME_EXPORTAS: the name after the DLL's
        exp = parts[2].decode('latin-1') if len(parts) > 2 and parts[2] else pub
    return dict(dll=dll, pub=pub, name=exp, ordinal=ordhint if ntype == 0 else 0, data=typ == 1,
                machine=machine)


def _coff_parts(data):
    """the sections (name, bytes) and the symbols of a COFF object, and
    whether it is a piece of an import library of GNU dlltool (.idata$ sections)"""
    machine, nsec, _, symoff, nsym, optsize, _ = struct.unpack_from('<HHIIIHH', data, 0)
    strtab_off = symoff + nsym * 18

    def sname(raw, sym):
        if sym and raw[:4] == b'\0\0\0\0':
            o = strtab_off + struct.unpack_from('<I', raw, 4)[0]
            return data[o:data.index(b'\0', o)].decode('latin-1')
        if not sym and raw[:1] == b'/' and raw[1:].rstrip(b'\0').isdigit():
            o = strtab_off + int(raw[1:].rstrip(b'\0'))
            return data[o:data.index(b'\0', o)].decode('latin-1')
        return raw.rstrip(b'\0').decode('latin-1')
    secs = []
    for i in range(nsec):
        o = 20 + optsize + i * 40
        _, _, rsize, rptr = struct.unpack_from('<IIII', data, o + 8)
        secs.append(dict(name=sname(data[o:o + 8], False), data=data[rptr:rptr + rsize] if rptr else b''))
    syms = {}
    i = 0
    while i < nsym:
        o = symoff + i * 18
        value, secno, _, sclass, naux = struct.unpack_from('<IhHBB', data, o + 8)
        syms[i] = dict(name=sname(data[o:o + 8], True), value=value, sec=secno, sclass=sclass)
        i += 1 + naux
    return dict(machine=machine, secs=secs, syms=syms, idata=any(s['name'].startswith('.idata$') for s in secs))


def _long_imports(parts, what):
    """the procedures of DLLs in the pieces of an import library of GNU dlltool: a tail (.idata$7: the name of the
    DLL, the symbol ..._iname), a head (_head_...: its import descriptor, pointing to the tail's _iname) and one
    piece for each procedure (__imp_... in .idata$5, its name in .idata$6, pointing to the head)"""
    is64 = parts[0]['machine'] == AMD64
    iname_dll, head_iname = {}, {}
    for p in parts:
        defined = [s['name'] for s in p['syms'].values() if s['sec'] > 0 and s['sclass'] == 2]
        undef = [s['name'] for s in p['syms'].values() if s['sec'] == 0 and s['sclass'] == 2 and not s['value']]
        for d in defined:
            if d.endswith('_iname'):
                i7 = next((s['data'] for s in p['secs'] if s['name'] == '.idata$7'), b'')
                iname_dll[d] = i7.split(b'\0', 1)[0].decode('latin-1')
        for d in defined:
            if 'head' in d:
                head_iname[d] = next((u for u in undef if u.endswith('_iname')), None)
    dlls = set(iname_dll.values())
    out = []
    for p in parts:
        syms = p['syms']
        secno = {s['name']: k + 1 for k, s in enumerate(p['secs'])}
        if '.idata$5' not in secno:
            continue
        imps = [s for s in syms.values() if s['sclass'] == 2 and s['sec'] == secno['.idata$5']
                and s['name'].startswith('__imp_')]
        if not imps:
            continue
        pub = next((s['name'] for s in syms.values() if s['sclass'] == 2 and s['sec'] > 0
                    and p['secs'][s['sec'] - 1]['name'].split('$')[0] == '.text'), None)
        data_ = pub is None
        pub = pub or imps[0]['name'][6:]
        heads = [s['name'] for s in syms.values() if s['sclass'] == 2 and s['sec'] == 0 and s['name'] in head_iname]
        dll = iname_dll.get(head_iname[heads[0]]) if heads else (next(iter(dlls)) if len(dlls) == 1 else None)
        if not dll:
            raise CoffError(f"{what}: an import library whose DLL of {pub} cannot be found")
        i6 = next((s['data'] for s in p['secs'] if s['name'] == '.idata$6'), None)
        if i6:
            out.append(dict(dll=dll, pub=pub, name=i6[2:].split(b'\0', 1)[0].decode('latin-1'), ordinal=0,
                            data=data_, machine=p['machine']))
        else:
            i5 = next((s['data'] for s in p['secs'] if s['name'] == '.idata$5'), b'')
            ordv = int.from_bytes(i5[:8 if is64 else 4], 'little') if len(i5) >= (8 if is64 else 4) else 0
            out.append(dict(dll=dll, pub=pub, name=None, ordinal=ordv & 0xFFFF, data=data_, machine=p['machine']))
    return out


def _tcc_finds(n, stdcall, key):
    """whether tcc finds the name n of the code as the import key of a .def (pe_check_symbols of tccpe.c: the name
    itself, then without the decoration of __stdcall, or with an underscore, or without __imp_ / _imp__)"""
    if n == key:
        return True
    if stdcall:
        return n.startswith('_') and '@' in n and n[1:n.rindex('@')] == key
    if not n.startswith('_'):
        return '_' + n == key
    return n[:6] in ('_imp__', '__imp_') and n[6:] == key


def tcc_imports(imports, is64):
    """what makes tcc import the procedures of an import library: a .def for each DLL ({dll: text}) and, for the
    names tcc cannot match to the name the DLL exports (Foo@4 exported, _Foo@4 called), an archive (bytes or None)
    of stubs: Foo@4's thunk under the name the code calls, and its __imp_ pointer"""
    defs, stubs = {}, []
    for i in imports:
        pub = i['pub']
        if i['name'] is None:                    # by ordinal: the key is the plain name
            key = pub
            if not is64 and STDCALL_NAME.match(key):
                key = key[1:key.rindex('@')]
            elif not is64 and key.startswith('_'):
                key = key[1:]
            line = f"{key} @{i['ordinal']}"
        else:
            key = line = i['name']
        d = defs.setdefault(i['dll'], [])
        if line not in d:
            d.append(line)
        thunk = pub if is64 else tcc_name(pub)
        imp = '__imp_' + pub if is64 else tcc_name('__imp_' + pub)
        need_thunk = not i['data'] and not _tcc_finds(thunk, not is64 and bool(STDCALL_NAME.match(thunk)), key)
        need_imp = not _tcc_finds(imp, False, key) and not i['data']
        if need_thunk or need_imp:
            stubs.append((thunk if need_thunk else None, imp if need_imp else None, key))
    texts = {dll: f'LIBRARY "{dll}"\nEXPORTS\n' + ''.join(f'{x}\n' for x in lines) for dll, lines in defs.items()}
    if not stubs:
        return texts, None
    members = []
    for k, (thunk, imp, key) in enumerate(stubs):
        members.append((f'lbimp{k}.o', coff_to_elf(_stub_coff(thunk, imp, key, is64), rename=False),
                        [n for n in (thunk, imp) if n]))
    return texts, _ar(members)


def _stub_coff(thunk, imp, key, is64):
    """a COFF object: thunk: jmp key (the thunk tcc makes for the import key); imp: a pointer to it"""
    secs, syms = [], [(key, 0, 0, 2)]           # (name, value, section, storage class): key undefined
    if thunk:
        secs.append(('.text', b'\xe9\0\0\0\0', [(1, 0, 4 if is64 else 0x14)], 0x60500020))
        syms.append((thunk, 0, len(secs), 2))
    if imp:
        secs.append(('.data', bytes(8 if is64 else 4), [(0, 0, 1 if is64 else 6)], 0xC0400040 if is64 else 0xC0300040))
        syms.append((imp, 0, len(secs), 2))
    strtab = bytearray(4)
    symtab = bytearray()
    for name, value, sec, sclass in syms:
        raw = name.encode('latin-1')
        if len(raw) <= 8:
            nm = raw.ljust(8, b'\0')
        else:
            nm = struct.pack('<II', 0, len(strtab))
            strtab += raw + b'\0'
        symtab += nm + struct.pack('<IhHBB', value, sec, 0x20 if sec and secs[sec - 1][0] == '.text' else 0, sclass, 0)
    struct.pack_into('<I', strtab, 0, len(strtab))
    pos = 20 + 40 * len(secs)
    hdrs, body = bytearray(), bytearray()
    for name, content, rel, flags in secs:
        rptr = pos + len(body)
        body += content
        relptr = pos + len(body)
        for va, si, rt in rel:
            body += struct.pack('<IIH', va, si, rt)
        hdrs += name.encode().ljust(8, b'\0') + struct.pack('<IIIIIIHHI', 0, 0, len(content), rptr, relptr, 0,
                                                             len(rel), 0, flags)
    symoff = pos + len(body)
    head = struct.pack('<HHIIIHH', AMD64 if is64 else I386, len(secs), 0, symoff, len(syms), 0, 0)
    return head + bytes(hdrs) + bytes(body) + bytes(symtab) + bytes(strtab)


def _ar(members):
    """an ar archive of ELF objects with the index tcc reads (the "/" member): [(name, bytes, [defined names])]"""
    names = b''.join(n.encode('latin-1') + b'\0' for _, _, ns in members for n in ns)
    nsyms = sum(len(ns) for _, _, ns in members)
    index_size = 4 + 4 * nsyms + len(names)
    off = 8 + 60 + index_size + (index_size & 1)
    offsets, blobs = [], []
    for name, data, ns in members:
        offsets += [off] * len(ns)
        hdr = f"{name + '/':<16}{0:<12}{0:<6}{0:<6}{'644':<8}{len(data):<10}`\n".encode('latin-1')
        blobs.append(hdr + data + (b'\n' if len(data) & 1 else b''))
        off += 60 + len(data) + (len(data) & 1)
    index = struct.pack('>I', nsyms) + b''.join(struct.pack('>I', o) for o in offsets) + names
    hdr = f"{'/':<16}{0:<12}{0:<6}{0:<6}{'0':<8}{len(index):<10}`\n".encode('latin-1')
    return b'!<arch>\n' + hdr + index + (b'\n' if len(index) & 1 else b'') + b''.join(blobs)
