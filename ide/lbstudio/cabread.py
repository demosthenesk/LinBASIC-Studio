# LinBASIC Studio - the files of a cabinet (.cab), for the Visual Component Manager (Phase 60)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The files of a Microsoft cabinet (MSCF): stored (no compression) and MSZIP folders (deflate blocks that share
their dictionary), as VB6's Visual Component Manager keeps the files of an item in its repository
(VcmComponentContainer.Cabinet). LinBASIC Studio's own code, from the published CAB format.

    for name, data, (date, time), attribs in files(blob): ..."""
import struct
import zlib


class CabError(Exception):
    pass


def files(blob):
    """[(name, bytes, (DOS date, DOS time), attributes)] in the order of the cabinet"""
    b = bytes(blob)
    if b[:4] != b"MSCF":
        raise CabError("not a cabinet")
    coff_files, = struct.unpack_from("<I", b, 16)
    nfolders, nfiles, flags = struct.unpack_from("<HHH", b, 26)
    o = 36
    cb_folder = cb_data = 0
    if flags & 4:                               # reserved areas
        cb_header, cb_folder, cb_data = struct.unpack_from("<HBB", b, 36)
        o = 40 + cb_header
    if flags & 1:                               # a previous cabinet
        for _ in range(2):
            o = b.index(b"\0", o) + 1
    if flags & 2:                               # a next cabinet
        for _ in range(2):
            o = b.index(b"\0", o) + 1
    folders = []
    for _ in range(nfolders):
        start, ndata, comp = struct.unpack_from("<IHH", b, o)
        folders.append((start, ndata, comp & 0x0F))
        o += 8 + cb_folder
    data = {}

    def folder_bytes(i):
        if i in data:
            return data[i]
        start, ndata, comp = folders[i]
        out = bytearray()
        p = start
        window = b""
        for _ in range(ndata):
            csum, ncomp, nunc = struct.unpack_from("<IHH", b, p)
            p += 8 + cb_data
            chunk = b[p:p + ncomp]
            p += ncomp
            if comp == 0:
                out += chunk
            elif comp == 1:
                if chunk[:2] != b"CK":
                    raise CabError("a bad MSZIP block")
                d = zlib.decompressobj(-15, zdict=window) if window else zlib.decompressobj(-15)
                piece = d.decompress(chunk[2:]) + d.flush()
                out += piece
                window = (window + piece)[-32768:]
            else:
                raise CabError("the compression of this cabinet (LZX / Quantum) is not supported")
        data[i] = bytes(out)
        return data[i]

    o = coff_files
    out = []
    for _ in range(nfiles):
        size, off, ifolder, date, time, attribs = struct.unpack_from("<IIHHHH", b, o)
        o += 16
        end = b.index(b"\0", o)
        raw = b[o:end]
        o = end + 1
        name = raw.decode("utf-8" if attribs & 0x80 else "cp1252", "replace")
        if ifolder >= 0xFFFD:                   # continued from / to another cabinet
            ifolder = 0 if ifolder in (0xFFFD, 0xFFFF) else len(folders) - 1
        fb = folder_bytes(ifolder)
        out.append((name, fb[off:off + size], (date, time), attribs))
    return out
