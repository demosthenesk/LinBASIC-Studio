# LinBASIC Studio - a small reader of Jet 3 / Jet 4 files (.mdb), for the Visual Component Manager (Phase 60)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Read the tables of a Jet database (.mdb) without the runtime: the catalog (MSysObjects), the column descriptors of a
table (TDEF) and its rows, with their long values (memo / OLE / long binary). LinBASIC Studio's own code, the reading
half of the Jet engine work of Phase 14 (the format as mdbtools' HACKING describes it). Used to read the repository of
VB6's Visual Component Manager (a Microsoft Repository 2.0 database, VCM.MDB) read-only.

    db = JetFile(path)
    for row in db.rows("VcmPublish"):       # {column name: value}
        ...
Values: TEXT / MEMO -> str; BINARY / OLE / GUID -> bytes; BYTE / INT / LONG -> int; DOUBLE / DATETIME -> float;
BOOL -> bool; NULL -> None."""
import struct

u16 = lambda b, o: struct.unpack_from("<H", b, o)[0]
u32 = lambda b, o: struct.unpack_from("<I", b, o)[0]

BOOL, BYTE, INT, LONG, MONEY, FLOAT, DOUBLE, DATETIME, BINARY, TEXT, OLE, MEMO, GUID, NUMERIC = 1, 2, 3, 4, 5, 6, 7, \
    8, 9, 10, 11, 12, 15, 16
FIXLEN = {BOOL: 0, BYTE: 1, INT: 2, LONG: 4, MONEY: 8, FLOAT: 4, DOUBLE: 8, DATETIME: 8, GUID: 16, NUMERIC: 17}
HDR_KEY = 0x6B39DAC7                    # the RC4 key of the header of page 0


class JetError(Exception):
    pass


def _rc4(key, data):
    s = list(range(256))
    k = key.to_bytes(4, "little")
    j = 0
    for i in range(256):
        j = (j + s[i] + k[i % 4]) & 255
        s[i], s[j] = s[j], s[i]
    out = bytearray(data)
    i = j = 0
    for n in range(len(out)):
        i = (i + 1) & 255
        j = (j + s[i]) & 255
        s[i], s[j] = s[j], s[i]
        out[n] ^= s[(s[i] + s[j]) & 255]
    return bytes(out)


class _Col:
    __slots__ = ("name", "type", "num", "len", "flags", "offv", "offf")

    @property
    def fixed(self):
        return bool(self.flags & 1)


class _Table:
    def __init__(self, name, page):
        self.name, self.page = name, page
        self.cols = []
        self.nvar = 0


class JetFile:
    def __init__(self, path, codepage="cp1252"):
        with open(path, "rb") as f:
            self.data = f.read()
        if len(self.data) < 4096 or self.data[4:19] != b"Standard Jet DB":
            raise JetError("not a Jet database (.mdb)")
        self.jet4 = self.data[0x14] >= 1
        self.ps = 4096 if self.jet4 else 2048
        self.dhdr = 14 if self.jet4 else 10
        self.npages = len(self.data) // self.ps
        self.codepage = codepage
        p0 = bytearray(self.page(0))
        hl = 128 if self.jet4 else 126
        p0[0x18:0x18 + hl] = _rc4(HDR_KEY, p0[0x18:0x18 + hl])
        if u32(p0, 0x3E):
            raise JetError("an encrypted database (database key set)")
        self._tables = None
        self._owned = None

    def page(self, n):
        return self.data[n * self.ps:(n + 1) * self.ps]

    # ------------------------------------------------------------ the catalog
    def tables(self):
        """{name: TDEF page} of the tables (MSysObjects Type 1)"""
        if self._tables is None:
            cat = self._tdef(2, "MSysObjects")
            out = {}
            for r in self._rows(cat):
                ty = r.get("Type")
                if ty is None or (ty & 0x7FFF) != 1:
                    continue
                pg = r["Id"] & 0x00FFFFFF
                if pg != 2:
                    out[r["Name"]] = pg
            self._tables = out
        return self._tables

    def has_table(self, name):
        return any(n.lower() == name.lower() for n in self.tables())

    def rows(self, name):
        pg = next((p for n, p in self.tables().items() if n.lower() == name.lower()), None)
        if pg is None:
            raise JetError(f"no table {name}")
        return self._rows(self._tdef(pg, name))

    # ------------------------------------------------------------ TDEF
    def _tdef(self, pg, name):
        b = bytearray()
        p, first = pg, True
        while p:
            blk = self.page(p)
            if blk[0] != 2:
                raise JetError("page %d is not a table definition" % p)
            b += blk if first else blk[8:]
            first = False
            p = u32(blk, 4)
        b = bytes(b)
        t = _Table(name, pg)
        if self.jet4:
            t.nvar, ncol, nridx = u16(b, 0x2B), u16(b, 0x2D), u32(b, 0x33)
            o, csz = 0x3F + 12 * nridx, 25
        else:
            t.nvar, ncol, nridx = u16(b, 0x17), u16(b, 0x19), u32(b, 0x1F)
            o, csz = 0x2B + 8 * nridx, 18
        for i in range(ncol):
            c = b[o:o + csz]
            col = _Col()
            col.type = c[0]
            if self.jet4:
                col.num, col.offv, col.flags, col.offf, col.len = u16(c, 5), u16(c, 7), c[15], u16(c, 21), u16(c, 23)
            else:
                col.num, col.offv, col.flags, col.offf, col.len = u16(c, 1), u16(c, 3), c[13], u16(c, 14), u16(c, 16)
            t.cols.append(col)
            o += csz
        for col in t.cols:
            if self.jet4:
                n = u16(b, o)
                col.name = b[o + 2:o + 2 + n].decode("utf-16le")
                o += 2 + n
            else:
                n = b[o]
                col.name = b[o + 1:o + 1 + n].decode(self.codepage, "replace")
                o += 1 + n
        return t

    # ------------------------------------------------------------ rows
    def _slices(self, pg):
        b = self.page(pg)
        h = self.dhdr
        out, prev = [], self.ps
        for i in range(u16(b, h - 2)):
            off = u16(b, h + 2 * i)
            start = off & 0x1FFF
            out.append((i, off, b[start:prev]))
            prev = start
        return out

    def _lvrow(self, dp):
        pg, row = dp >> 8, dp & 0xFF
        for i, off, r in self._slices(pg):
            if i == row:
                return r
        raise JetError("no long value row %x" % dp)

    def _longvalue(self, h):
        ln = u32(h, 0)
        kind, ln = ln >> 30, ln & 0x3FFFFFFF
        if kind == 2:
            return h[12:12 + ln]
        dp = u32(h, 4)
        if kind == 1:
            return self._lvrow(dp)[:ln]
        out = bytearray()
        while dp and len(out) < ln:
            r = self._lvrow(dp)
            dp = u32(r, 0)
            out += r[4:]
        return bytes(out[:ln])

    def _text(self, v):
        if not self.jet4:
            return bytes(v).decode(self.codepage, "replace")
        if v[:2] == b"\xff\xfe":                  # Jet 4 compressed text
            out, comp, i = [], True, 2
            while i < len(v):
                if v[i] == 0:
                    comp = not comp
                    i += 1
                elif comp:
                    out.append(chr(v[i]))
                    i += 1
                else:
                    out.append(v[i:i + 2].decode("utf-16le", "replace"))
                    i += 2
            return "".join(out)
        return bytes(v).decode("utf-16le", "replace")

    def _value(self, c, v):
        t = c.type
        if t in (OLE, MEMO):
            v = self._longvalue(v)
        if t in (TEXT, MEMO):
            return self._text(v)
        if t == BYTE:
            return v[0]
        if t == INT:
            return struct.unpack("<h", v[:2])[0]
        if t == LONG:
            return struct.unpack("<i", v[:4])[0]
        if t in (DOUBLE, DATETIME):
            return struct.unpack("<d", v[:8])[0]
        if t == FLOAT:
            return struct.unpack("<f", v[:4])[0]
        if t == MONEY:
            return struct.unpack("<q", v[:8])[0] / 10000
        return bytes(v)

    def _crack(self, t, r):
        if self.jet4:
            nc = u16(r, 0)
            nb = (nc + 7) // 8
            mask = r[len(r) - nb:]
            nvar = u16(r, len(r) - nb - 2) if t.nvar else 0
            tab = [u16(r, len(r) - nb - 4 - 2 * k) for k in range(nvar + 1)] if t.nvar else []
            fixed0 = 2
        else:
            nc = r[0]
            nb = (nc + 7) // 8
            mask = r[len(r) - nb:]
            if t.nvar:
                nvar = r[len(r) - nb - 1]
                njump = (len(r) - 1) // 256
                pos = len(r) - nb - 1 - njump
                jumps = [r[len(r) - nb - 2 - j] for j in range(njump)]
                tab = []
                for k in range(nvar + 1):
                    hi = sum(1 for jv in jumps if jv != 0xFF and k >= jv)
                    tab.append(r[pos - 1 - k] + 256 * hi)
            else:
                nvar, tab = 0, []
            fixed0 = 1
        res = {}
        for c in t.cols:
            n = c.num
            bit = (mask[n // 8] >> (n % 8)) & 1 if n < nc else 0
            if c.type == BOOL:
                res[c.name] = bool(bit)
                continue
            if not bit:
                res[c.name] = None
                continue
            if c.fixed:
                s = fixed0 + c.offf
                v = r[s:s + FIXLEN.get(c.type, c.len)]
            else:
                k = c.offv
                if k >= nvar:
                    res[c.name] = None
                    continue
                v = r[tab[k]:tab[k + 1]]
            try:
                res[c.name] = self._value(c, v)
            except (struct.error, IndexError, JetError):
                res[c.name] = None
        return res

    def _owned_pages(self):
        if self._owned is None:
            own = {}
            for p in range(self.npages):
                b = self.page(p)
                if b[0] == 1 and b[4:8] != b"LVAL":
                    own.setdefault(u32(b, 4), []).append(p)
            self._owned = own
        return self._owned

    def _rows(self, t):
        out = []
        for p in self._owned_pages().get(t.page, []):
            for i, off, r in self._slices(p):
                if off & 0xC000:
                    if off & 0x4000 and not off & 0x8000:   # the row lives on another page
                        out.append(self._crack(t, self._lvrow(u32(r, 0))))
                    continue
                out.append(self._crack(t, r))
        return out
