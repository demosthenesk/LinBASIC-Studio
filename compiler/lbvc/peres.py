# LinBASIC Studio - lbvc: resources added to a PE image that tcc linked (tcc links no resources). A COM server keeps
# its type library inside, as VB6 links it (TYPELIB 1): LoadTypeLibEx("x.dll") of a registration-free loader (FtaGuy's
# LayeredImageSDK, Discord 2026-12-15) reads it there, and so do the tools that read a server's type library. The
# project's resource file (ResFile32) goes in too, as VB6 links it: DialogBoxParam(App.hInstance, 101 ...) of a dialog of
# the .res (GitHub issue #14: 1812, no resource section, in a program tcc made).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""add_resources(path, resources): a new .rsrc section with resources = [(type, id, bytes)] or [(type, id, language,
bytes)] (type and id a number or a name such as "TYPELIB"; language neutral when not given). The image must have no
resources yet. The tree is ordered as Windows looks it up: named entries first (by name), then the numbers."""
import struct


class PeResError(Exception):
    pass


def _align(n, a):
    return (n + a - 1) // a * a


def _key(k):
    return (0, k) if isinstance(k, str) else (1, k)


def _directory(resources, base_rva):
    """the bytes of the resource tree (types, ids, languages), the names and the data, for the section at base_rva"""
    tree = {}
    for r in resources:
        rtype, rid, lang, data = r if len(r) == 4 else (r[0], r[1], 0, r[2])
        rtype = rtype.upper() if isinstance(rtype, str) else rtype
        rid = rid.upper() if isinstance(rid, str) else rid
        tree.setdefault(rtype, {}).setdefault(rid, {})[lang & 0xFFFF] = bytes(data)
    types = sorted(tree, key=_key)
    # the layout: the root, the id directories, the language directories, the data entries, the names, the data
    dirs = 16 + 8 * len(types)
    id_off = {}
    for t in types:
        id_off[t] = dirs
        dirs += 16 + 8 * len(tree[t])
    lang_off = {}
    for t in types:
        for i in sorted(tree[t], key=_key):
            lang_off[(t, i)] = dirs
            dirs += 16 + 8 * len(tree[t][i])
    leaves = [(t, i, l) for t in types for i in sorted(tree[t], key=_key) for l in sorted(tree[t][i])]
    entries_at = dirs
    names_at = entries_at + 16 * len(leaves)
    names = bytearray()
    name_off = {}
    for n in [t for t in types if isinstance(t, str)] + sorted({i for t in types for i in tree[t] if isinstance(i, str)}):
        if n not in name_off:
            name_off[n] = names_at + len(names)
            names += struct.pack('<H', len(n)) + n.encode('utf-16-le')
    data_at = _align(names_at + len(names), 4)

    def head(keys):
        nn = sum(1 for k in keys if isinstance(k, str))
        return struct.pack('<IIHHHH', 0, 0, 0, 0, nn, len(keys) - nn)

    def ent(k, off, sub=True):
        return struct.pack('<II', (0x80000000 | name_off[k]) if isinstance(k, str) else k, (0x80000000 | off) if sub else off)
    out = bytearray(head(types))
    for t in types:
        out += ent(t, id_off[t])
    for t in types:
        ids = sorted(tree[t], key=_key)
        out += head(ids)
        for i in ids:
            out += ent(i, lang_off[(t, i)])
    leaf_no = 0
    for t in types:
        for i in sorted(tree[t], key=_key):
            ls = sorted(tree[t][i])
            out += head(ls)
            for l in ls:
                out += ent(l, entries_at + 16 * leaf_no, False)
                leaf_no += 1
    if len(out) != entries_at:
        raise PeResError("resource directory layout")
    blobs = bytearray()
    for t, i, l in leaves:
        data = tree[t][i][l]
        out += struct.pack('<IIII', base_rva + data_at + len(blobs), len(data), 0, 0)
        blobs += data + b'\0' * (_align(len(data), 4) - len(data))
    out += names
    out += b'\0' * (data_at - len(out))
    out += blobs
    return bytes(out)


def add_resources(path, resources):
    pe = bytearray(open(path, 'rb').read())
    if pe[:2] != b'MZ':
        raise PeResError("not a PE image")
    e = struct.unpack_from('<I', pe, 0x3C)[0]
    if pe[e:e + 4] != b'PE\0\0':
        raise PeResError("not a PE image")
    nsec, = struct.unpack_from('<H', pe, e + 6)
    optsz, = struct.unpack_from('<H', pe, e + 20)
    opt = e + 24
    magic, = struct.unpack_from('<H', pe, opt)
    if magic not in (0x10B, 0x20B):
        raise PeResError("unknown optional header")
    sect_align, file_align = struct.unpack_from('<II', pe, opt + 32)
    size_of_headers, = struct.unpack_from('<I', pe, opt + 60)
    ddir = opt + (96 if magic == 0x10B else 112)
    ndirs, = struct.unpack_from('<I', pe, ddir - 4)
    if ndirs < 3:
        raise PeResError("no resource directory entry")
    rva_res, = struct.unpack_from('<I', pe, ddir + 16)
    if rva_res:
        raise PeResError("the image has resources already")
    sec0 = opt + optsz
    new_hdr = sec0 + 40 * nsec
    raws = [struct.unpack_from('<I', pe, sec0 + 40 * i + 20)[0] for i in range(nsec)]
    first_raw = min([r for r in raws if r] or [size_of_headers])
    if new_hdr + 40 > min(size_of_headers, first_raw):
        # (tcc's .exe: its headers fill their 512 bytes) - the headers grow by FileAlignment and the sections move
        # down, if the first section starts far enough (its RVA) for the bigger headers
        delta = _align(new_hdr + 40 - min(size_of_headers, first_raw), file_align)
        first_va = min([struct.unpack_from('<I', pe, sec0 + 40 * i + 12)[0] for i in range(nsec)] or [sect_align])
        if size_of_headers + delta > first_va or new_hdr + 40 > size_of_headers + delta:
            raise PeResError("no room for one more section header")
        dbg_rva, dbg_size = struct.unpack_from('<II', pe, ddir + 48) if ndirs > 6 else (0, 0)
        sec_rva, sec_size = struct.unpack_from('<II', pe, ddir + 32) if ndirs > 4 else (0, 0)
        if sec_rva:
            raise PeResError("a signed image")
        pe[first_raw:first_raw] = b'\0' * delta
        for i in range(nsec):
            rp = struct.unpack_from('<I', pe, sec0 + 40 * i + 20)[0]
            if rp:
                struct.pack_into('<I', pe, sec0 + 40 * i + 20, rp + delta)
        size_of_headers += delta
        struct.pack_into('<I', pe, opt + 60, size_of_headers)
        for k in range(dbg_size // 28):         # the debug directory's file pointers
            for i in range(nsec):
                vs, va, rs, rp = struct.unpack_from('<IIII', pe, sec0 + 40 * i + 8)
                if va <= dbg_rva < va + max(vs, rs):
                    at = dbg_rva - va + rp + 28 * k + 24
                    praw = struct.unpack_from('<I', pe, at)[0]
                    if praw:
                        struct.pack_into('<I', pe, at, praw + delta)
    end_va = end_raw = 0
    for i in range(nsec):
        vsize, va, rawsz, rawptr = struct.unpack_from('<IIII', pe, sec0 + 40 * i + 8)
        end_va = max(end_va, va + max(vsize, rawsz))
        end_raw = max(end_raw, rawptr + rawsz)
    if len(pe) > end_raw:                       # (data after the sections: an overlay or a signature, not ours to move)
        if any(pe[end_raw:]):
            raise PeResError("data after the last section")
        del pe[end_raw:]
    va = _align(end_va, sect_align)
    body = _directory(resources, va)
    raw = _align(len(pe), file_align)
    rawsz = _align(len(body), file_align)
    pe += b'\0' * (raw - len(pe)) + body + b'\0' * (rawsz - len(body))
    struct.pack_into('<8sIIIIIIHHI', pe, new_hdr, b'.rsrc\0\0\0', len(body), va, rawsz, raw, 0, 0, 0, 0, 0x40000040)
    struct.pack_into('<H', pe, e + 6, nsec + 1)
    struct.pack_into('<I', pe, opt + 56, _align(va + len(body), sect_align))     # SizeOfImage
    struct.pack_into('<II', pe, ddir + 16, va, len(body))
    struct.pack_into('<I', pe, opt + 64, 0)    # CheckSum: none needed for a DLL / EXE
    ids, = struct.unpack_from('<I', pe, opt + 8)
    struct.pack_into('<I', pe, opt + 8, ids + rawsz)   # SizeOfInitializedData
    with open(path, 'wb') as f:
        f.write(pe)
