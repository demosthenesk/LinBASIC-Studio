# LinBASIC Studio - lbvc: resources added to a PE image that tcc linked (tcc links no resources). A COM server keeps
# its type library inside, as VB6 links it (TYPELIB 1): LoadTypeLibEx("x.dll") of a registration-free loader (FtaGuy's
# LayeredImageSDK, Discord 2026-12-15) reads it there, and so do the tools that read a server's type library.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""add_resources(path, resources): a new .rsrc section with resources = [(type, id, bytes)] (type a name such as
"TYPELIB" or a number such as 16, id a number), language neutral. The image must have no resources yet."""
import struct


class PeResError(Exception):
    pass


def _align(n, a):
    return (n + a - 1) // a * a


def _directory(resources, base_rva):
    """the bytes of the resource tree (types, ids, languages), the names and the data, for the section at base_rva"""
    types = {}
    for rtype, rid, data in resources:
        types.setdefault(rtype if isinstance(rtype, int) else rtype.upper(), []).append((rid, data))
    named = sorted(k for k in types if isinstance(k, str))
    numbered = sorted(k for k in types if isinstance(k, int))
    order = named + numbered
    nres = sum(len(v) for v in types.values())
    root = 16 + 8 * len(order)
    id_dirs = sum(16 + 8 * len(types[t]) for t in order)
    lang_dirs = nres * (16 + 8)
    entries_at = root + id_dirs + lang_dirs
    names_at = entries_at + 16 * nres
    names = b''
    name_off = {}
    for t in named:
        name_off[t] = names_at + len(names)
        names += struct.pack('<H', len(t)) + t.encode('utf-16-le')
    data_at = _align(names_at + len(names), 4)

    def dirhead(nn, ni):
        return struct.pack('<IIHHHH', 0, 0, 0, 0, nn, ni)
    out = bytearray(dirhead(len(named), len(numbered)))
    tree = bytearray()                          # the id and language directories, after the root's entries
    leaves = bytearray()
    blobs = bytearray()
    next_dir = root
    id_dir_off = {}
    for t in order:                             # (the offsets of the id directories)
        id_dir_off[t] = next_dir
        next_dir += 16 + 8 * len(types[t])
    lang_off = next_dir
    for t in order:
        key = (0x80000000 | name_off[t]) if isinstance(t, str) else t
        out += struct.pack('<II', key, 0x80000000 | id_dir_off[t])
    leaf_no = 0
    for t in order:
        ids = sorted(types[t], key=lambda x: x[0])
        tree += dirhead(0, len(ids))
        for k, (rid, _) in enumerate(ids):
            tree += struct.pack('<II', rid, 0x80000000 | (lang_off + 24 * (leaf_no + k)))
        leaf_no += len(ids)
    leaf_no = 0
    for t in order:
        for rid, data in sorted(types[t], key=lambda x: x[0]):
            tree += dirhead(0, 1) + struct.pack('<II', 0, entries_at + 16 * leaf_no)   # LANG_NEUTRAL
            leaves += struct.pack('<IIII', base_rva + data_at + len(blobs), len(data), 0, 0)
            blobs += data + b'\0' * (_align(len(data), 4) - len(data))
            leaf_no += 1
    out += tree
    if len(out) != entries_at:
        raise PeResError("resource directory layout")
    out += leaves + names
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
        raise PeResError("no room for one more section header")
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
