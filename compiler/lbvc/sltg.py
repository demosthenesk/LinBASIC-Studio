# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Reader for the older 'SLTG' type library format (the VBA libraries of Office 95/97, VB5/6's VBAEN32.OLB,
stdole32.tlb), written from the published description of the format (the layout Wine's oleaut32 documents).
It fills the same model as the MSFT reader (typelib.TypeInfo / Member / Param / TypeDesc), so that the
compiler, the Object Browser and IntelliSense see no difference.

    lib = TypeLib.load("VBAEN32.OLB")      # typelib.TypeLib.load hands SLTG data to SltgLib
"""
import struct

from .typelib import (TKIND, INVKIND, TypeDesc, Param, Member, TypeInfo, TypeLibError, guid_str,
                      PARAMFLAG_IN, PARAMFLAG_OUT, PARAMFLAG_LCID, PARAMFLAG_RETVAL, PARAMFLAG_OPT)

LIBBLK_MAGIC = 0x51CC
TIHEADER_MAGIC = 0x0501
IMPL_MAGIC = 0x004A
REF_MAGIC = 0xDF
FUNC_MAGICS = {0x4C: 1, 0xCB: 4, 0x8B: 3}      # -> FUNCKIND: purevirtual, dispatch, static
FUNC_FLAGS_PRESENT = 0x20
VAR_MAGIC, VAR_WITH_FLAGS_MAGIC = 0x0A, 0x2A


class SltgLib:
    """Same interface as typelib.TypeLib: name, guid, version, lcid, helpfile, helpstring, types, by_name."""

    def __init__(self, data, source=None):
        self.d = data
        self.source = source
        self.types = []
        self.helpfile = self.helpstring = ""
        self.helpcontext = 0
        self._parse()

    # ---- low level -------------------------------------------------------------------
    def u16(self, o):
        return struct.unpack_from("<H", self.d, o)[0]

    def i32(self, o):
        return struct.unpack_from("<i", self.d, o)[0]

    def u32(self, o):
        return struct.unpack_from("<I", self.d, o)[0]

    def cstr(self, o):
        e = self.d.index(b"\0", o)
        return self.d[o:e].decode("cp1252", "replace")

    def nm(self, off):
        return self.cstr(self.names + off)

    def lstr(self, o):
        """a WORD length then the characters; (string or None, bytes used)"""
        n = self.u16(o)
        if n == 0xFFFF:
            return None, 2
        return self.d[o + 2:o + 2 + n].decode("cp1252", "replace"), 2 + n

    # ---- the file --------------------------------------------------------------------------
    def _parse(self):
        d = self.d
        if d[:4] != b"SLTG":
            raise TypeLibError("not an SLTG type library")
        nblk, _, _, first = struct.unpack_from("<HHHH", d, 4)
        ents = [struct.unpack_from("<IHH", d, 0x24 + 8 * i) for i in range(nblk - 1)]   # len, index string, next
        magic = 0x24 + 8 * (nblk - 1)
        if d[magic + 1:magic + 8] != b"CompObj":
            raise TypeLibError("SLTG: no CompObj magic")
        first_blk = magic + 13 + 11 * (nblk - 2) + 9          # CompObj magic, one index string per type, 9 zeros
        # the blocks, in the order the chain gives; the last is the library block
        blocks = []
        pos, order = first_blk, first - 1
        while True:
            ln, idx, nxt = ents[order]
            blocks.append((pos, ln, self.cstr(magic + idx)))
            if nxt == 0:
                break
            pos += ln
            order = nxt - 1
        lib = blocks[-1][0]
        self._libblk(lib)
        ntypes = nblk - 2
        p = lib + self._liblen + 0x40
        others = []
        for _ in range(ntypes):
            w1 = self.u16(p + 2)
            l1 = 0 if w1 == 0xFFFF else w1
            index_name = self.d[p + 4:p + 4 + l1].decode("cp1252", "replace") if l1 else None
            w2 = self.u16(p + 4 + l1)
            l = l1 + (0 if w2 == 0xFFFF else w2)
            name_offs = self.u16(p + 8 + l)
            extra = self.u16(p + 10 + l)
            l += extra
            helpctx = self.u32(p + 14 + l)
            guid = guid_str(self.d[p + 20 + l:p + 36 + l])
            others.append((index_name, name_offs, helpctx, guid))
            p += 36 + l
        self.names = lib + self.u32(p + 2)
        w = self.u16(self.names)
        if w == 0x0200:
            self.names += 0x20
        elif w != 0xFFFF:
            raise TypeLibError(f"SLTG: name table marker {w:#x}")
        self.names += 0x216 + 2
        self.name = self.nm(self._libname)
        self._others = others
        self._typenames = [self.nm(o[1]) for o in others]
        for i in range(ntypes):
            pos = blocks[i][0]
            self.types.append(self._typeinfo(i, pos, others[i]))
        self.by_name = {t.name.lower(): t for t in self.types}

    def _libblk(self, o):
        if self.u16(o) != LIBBLK_MAGIC:
            raise TypeLibError("SLTG: library block magic")
        self._libname = self.u16(o + 4)
        p = o + 6
        w = self.u16(p)
        if w != 0xFFFF:
            p += w
        p += 2
        s, n = self.lstr(p)
        self.helpstring = s or ""
        p += n
        s, n = self.lstr(p)
        self.helpfile = s or ""
        p += n
        self.helpcontext = self.u32(p)
        self.syskind = self.u16(p + 4)
        self.lcid = self.u16(p + 6)
        self.libflags = self.u16(p + 12)
        self.version = (self.u16(p + 14), self.u16(p + 16))
        self.guid = guid_str(self.d[p + 18:p + 34])
        self._liblen = p + 34 - o

    # ---- one type ------------------------------------------------------------------------------
    def _typeinfo(self, i, o, other):
        d = self.d
        if self.u16(o) != TIHEADER_MAGIC:
            raise TypeLibError(f"SLTG: type {i}: header magic {self.u16(o):#x}")
        href_table, _, elem_table, _ = struct.unpack_from("<IIII", d, o + 2)
        vmaj, vmin = struct.unpack_from("<HH", d, o + 0x12)
        tf1, tf2, tf3, tkind = d[o + 0x1A], d[o + 0x1B], d[o + 0x1C], d[o + 0x1D]
        ti = TypeInfo(self, i)
        ti.name = self._typenames[i]
        ti.guid = other[3]
        ti.helpcontext = other[2]
        ti.version = (vmaj, vmin)
        ti.flags = (tf1 >> 3) | (tf2 << 5) | ((tf3 & ~2) << 13)    # the 0x02 of byte 3 is no flag
        kind = tkind
        if ti.flags & 0x40:                     # dual: the dispinterface is the one shown
            kind = 4
        ti.kind = TKIND.get(kind, f"kind{kind}")
        mh = o + elem_table
        cb_extra = self.u32(mh + 5)
        blk = mh + 9                            # member data; their offsets count from here
        tail = blk + cb_extra
        (c_funcs, c_vars, c_impl, _, funcs_off, vars_off, impls_off, _, _, _, alias_vt, _, _, _,
         simple_alias) = struct.unpack_from("<15H", d, tail)
        refs = self._refs(o + href_table) if href_table != 0xFFFFFFFF else []
        ctx = (blk, refs)
        if tkind == 6:                          # alias
            if simple_alias:
                ti.alias = TypeDesc(alias_vt)
            else:
                ti.alias, _ = self._type(blk + alias_vt, ctx)
        elif tkind in (0, 1, 7):                # enum, record, union
            if vars_off != 0xFFFF:
                self._vars(ti, blk + vars_off, c_vars, ctx)
        elif tkind == 5:                        # coclass
            if self.u16(blk) == IMPL_MAGIC:
                self._impls(ti, blk, ctx)
        elif tkind == 3:                        # interface
            if self.u16(blk) == IMPL_MAGIC:
                self._impls(ti, blk, ctx)
            if funcs_off != 0xFFFF:
                self._funcs(ti, blk + funcs_off, c_funcs, ctx)
        elif tkind in (4, 2):                   # dispatch, module
            if vars_off != 0xFFFF:
                self._vars(ti, blk + vars_off, c_vars, ctx)
            if funcs_off != 0xFFFF:
                self._funcs(ti, blk + funcs_off, c_funcs, ctx)
            if tkind == 4 and impls_off != 0xFFFF:
                self._impls(ti, blk + impls_off, ctx)
        return ti

    def _refs(self, o):
        """the reference table of a type: [name the model uses for a VT_USERDEFINED]"""
        if self.d[o] != REF_MAGIC:
            raise TypeLibError("SLTG: reference table magic")
        number = self.u32(o + 0x44)
        p = o + 0x4F + number
        out = []
        for _ in range(number >> 3):
            s, n = self.lstr(p)
            p += n
            s = s or ""
            ref = None
            if s.startswith("*\\R") and "*#" in s:
                lib_offs, _, num = s[3:].partition("*#")
                lib_offs, num = int(lib_offs, 16), int(num, 16)
                if lib_offs == 0xFFFF:
                    ref = self._typenames[num] if 0 <= num < len(self._typenames) else f"#{num}"
                else:
                    # "*\G{guid}#maj.min#lcid#path#" in the name table
                    t = self.cstr(self.names + lib_offs)
                    path = t.split("#")[3] if t.count("#") >= 4 else t
                    fname = path.replace("\\", "/").split("/")[-1]
                    ref = f"{fname}:#{num}"
            out.append(ref)
        return out

    def _ref(self, ctx, k):
        refs = ctx[1]
        return refs[k] if 0 <= k < len(refs) else f"#{k}"

    def _type(self, o, ctx):
        """(TypeDesc, offset after it)"""
        root = cur = None

        def put(td):
            nonlocal root, cur
            if root is None:
                root = td
            else:
                cur.inner = td
            cur = td

        while True:
            w = self.u16(o)
            if (w & 0xE00) == 0xE00:
                put(TypeDesc(26))
            vt = w & 0x3F
            if vt == 26:
                put(TypeDesc(26))
            elif vt == 29:
                o += 2
                put(TypeDesc(29, ref=self._ref(ctx, self.u16(o) // 4)))
                return root, o + 2
            elif vt == 28:
                o += 2
                sa = ctx[0] + self.u16(o)
                ndims = self.u16(sa)
                dims = [struct.unpack_from("<Ii", self.d, sa + 16 + 8 * k) for k in range(ndims)]
                put(TypeDesc(28, dims=dims))
            elif vt == 27:                      # a WORD follows, then the element type
                put(TypeDesc(27))
                o += 2
            else:
                put(TypeDesc(vt))
                return root, o + 2
            o += 2

    def _elem(self, o, ctx):
        """(TypeDesc, PARAMFLAGs, offset after it)"""
        w = self.u16(o)
        if w & 0xC000 == 0xC000:
            fl = 0
        elif w & 0x8000:
            fl = PARAMFLAG_IN | PARAMFLAG_OUT
        elif w & 0x4000:
            fl = PARAMFLAG_OUT
        else:
            fl = PARAMFLAG_IN
        if w & 0x2000:
            fl |= PARAMFLAG_LCID
        if w & 0x80:
            fl |= PARAMFLAG_RETVAL
        td, end = self._type(o, ctx)
        return td, fl, end

    def _impls(self, ti, o, ctx):
        blk = ctx[0]
        p = o
        for _ in range(64):
            nxt, _, flags = struct.unpack_from("<HHB", self.d, p + 2)
            ref = self.u16(p + 0x0A)
            ti.impl.append((self._ref(ctx, ref), flags))
            if nxt == 0xFFFF:
                break
            p = blk + nxt

    def _vars(self, ti, o, n, ctx):
        blk = ctx[0]
        prev = None
        p = o
        for _ in range(n):
            magic, flags, nxt, nm, byte_offs, typ = struct.unpack_from("<BBHHHH", self.d, p)
            memid = self.i32(p + 10)
            if magic not in (VAR_MAGIC, VAR_WITH_FLAGS_MAGIC):
                raise TypeLibError(f"SLTG: {ti.name}: variable magic {magic:#x}")
            name = prev if nm == 0xFFFE else self.nm(nm)
            td, _, _ = self._elem(p + 8 if flags & 0x02 else blk + typ, ctx)
            vflags = self.u16(p + 18) if magic == VAR_WITH_FLAGS_MAGIC else 0
            if flags & 0x80:
                vflags |= 0x1                   # VARFLAG_FREADONLY
            value = None
            const = bool(flags & 0x10) and not flags & 0x40
            if const:
                if flags & 0x08:
                    value = byte_offs
                    if value & 0x8000 and td.vt in (2, 3, 22):
                        value -= 0x10000
                elif td.vt in (8, 30, 31):
                    value, _ = self.lstr(blk + byte_offs)
                    value = value or ""             # vbNullString: OLEAUT32 gives an empty BSTR
                elif td.vt in (2,):
                    value = struct.unpack_from("<h", self.d, blk + byte_offs)[0]
                elif td.vt in (18,):
                    value = self.u16(blk + byte_offs)
                elif td.vt in (19, 23):
                    value = self.u32(blk + byte_offs)
                elif td.vt == 4:
                    value = struct.unpack_from("<f", self.d, blk + byte_offs)[0]
                elif td.vt in (5, 7):
                    value = struct.unpack_from("<d", self.d, blk + byte_offs)[0]
                elif td.vt == 6:
                    value = struct.unpack_from("<q", self.d, blk + byte_offs)[0] / 10000
                elif td.vt == 11:
                    value = struct.unpack_from("<h", self.d, blk + byte_offs)[0] != 0
                elif td.vt in (16, 17):
                    value = self.d[blk + byte_offs]
                else:
                    value = self.i32(blk + byte_offs)
            ti.members.append(Member(name=name, memid=memid, kind="const" if const else "var", type=td,
                                     flags=vflags, value=value, helpcontext=0, helpstring=""))
            prev = name
            if nxt == 0xFFFF:
                break
            p = blk + nxt

    def _funcs(self, ti, o, n, ctx):
        blk = ctx[0]
        p = o
        for _ in range(n):
            magic, inv, nxt, nm = struct.unpack_from("<BBHH", self.d, p)
            memid = self.i32(p + 6)
            arg_off = self.u16(p + 14)
            nacc, rno = self.d[p + 16], self.d[p + 17]
            rettype, vtblpos = self.u16(p + 18), self.u16(p + 20)
            fk = FUNC_MAGICS.get(magic & ~FUNC_FLAGS_PRESENT)
            if fk is None:
                raise TypeLibError(f"SLTG: {ti.name}: function magic {magic:#x}")
            fflags = self.u16(p + 22) if magic & FUNC_FLAGS_PRESENT else 0
            nparams, nopt = nacc >> 3, (rno & 0x7E) >> 1
            rt, _, _ = self._elem(p + 18 if rno & 0x80 else blk + rettype, ctx)
            params = []
            a = blk + arg_off
            fname = self.nm(nm)
            for k in range(nparams):
                w = self.u16(a)
                pname = None if w in (0xFFFF, 0xFFFE) else self.nm(w & ~1)
                a += 2
                if not w & 1:                   # the next WORD: the offset of the type
                    td, fl, _ = self._elem(blk + self.u16(a), ctx)
                    a += 2
                else:
                    td, fl, a = self._elem(a, ctx)
                if nparams - k <= nopt:
                    fl |= PARAMFLAG_OPT
                params.append(Param(pname or f"arg{k + 1}", td, fl))
            ti.members.append(Member(
                name=fname, memid=memid, kind="func", invkind=INVKIND.get(inv >> 4, "func"), funckind=fk,
                callconv=nacc & 7, type=rt, params=params, flags=fflags, vtoffset=vtblpos & ~1, nopt=nopt,
                helpcontext=0, helpstring="", entry=None))
            if nxt == 0xFFFF:
                break
            p = blk + nxt

    def __repr__(self):
        return f"SltgLib({self.name} {self.guid} v{self.version[0]}.{self.version[1]}, {len(self.types)} types)"
