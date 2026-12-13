#!/usr/bin/env python3
"""Phase 44: small Windows Help files of our own, for the tests of the reader of LinBASIC Studio and for WinHelp itself
(the oracle, WinXP DEV): a WinHelp 3.0 file (HC30, Minor 15) and SHG pictures with hotspots (SHED's format), as the
public description of the formats (helpfile.txt of helpdeco, M. Winterhoff) gives them.

    python3 hlpwrite.py h30 <out.hlp>          the WinHelp 3.0 file of the tests (h30b.hlp: with phrases)
    python3 hlpwrite.py h30n <out.hlp>         the same without phrases (h30c.hlp)
    python3 hlpwrite.py shg <out.shg>          a 16-colour picture with five hotspots (jump, pop-up, macro, ...)
"""
import struct, sys, time

# ------------------------------------------------------------------ the file system (B+ trees)
def btree(entries, structure, pagesize=2048, directory=False):
    """one leaf page of (key bytes, value bytes) sorted by key, after a BTREEHEADER"""
    page = b''.join(k + v for k, v in entries)
    if 8 + len(page) > pagesize:
        raise ValueError('B+ tree of one page only')
    leaf = struct.pack('<HhhH', pagesize - 8 - len(page), len(entries), -1, 0xFFFF) + page
    leaf += b'\0' * (pagesize - len(leaf))
    hdr = struct.pack('<HHH', 0x293B, 0x0402 if directory else 0x0002, pagesize)
    hdr += structure.ljust(16, b'\0')
    hdr += struct.pack('<hhhhhhi', 0, 0, 0, -1, 1, 1, len(entries))
    return hdr + leaf


def helpfile(files):
    """the bytes of a help file: header, the internal files (FILEHEADER + data), the directory last"""
    out = bytearray(16)
    offs = {}
    for name in sorted(files, key=lambda n: n.encode('latin-1')):
        data = files[name]
        offs[name] = len(out)
        out += struct.pack('<iiB', 9 + len(data), len(data), 4) + data
    dirdata = btree([(n.encode('latin-1') + b'\0', struct.pack('<i', offs[n])) for n in sorted(offs, key=lambda n: n.encode('latin-1'))],
                    b'z4', 1024, True)
    dstart = len(out)
    out += struct.pack('<iiB', 9 + len(dirdata), len(dirdata), 4) + dirdata
    struct.pack_into('<iiii', out, 0, 0x00035F3F, dstart, -1, len(out))
    return bytes(out)


# ------------------------------------------------------------------ compressed numbers of LinkData1
def cul(v):          # compressed unsigned long
    return struct.pack('<H', v * 2) if v < 0x8000 else struct.pack('<I', v * 2 + 1)
def cus(v):          # compressed unsigned short
    return bytes([v * 2]) if v < 0x80 else struct.pack('<H', v * 2 + 1)
def csl(v):          # compressed signed long
    return cul(v + 0x4000) if -0x4000 <= v < 0x4000 else struct.pack('<I', (v + 0x40000000) * 2 + 1)


# ------------------------------------------------------------------ WinHelp 3.0
def para(parts):
    """LinkData1 and LinkData2 of a text record (RecordType 1): parts = [str | (cmd bytes)] of one paragraph;
    the strings go to LinkData2 (each one NUL-terminated, one before every command)"""
    l1 = bytearray(b'\x00\x80') + struct.pack('<HH', 0, 0)      # unknown, biased char, id, bits (no spacing)
    texts, cur = [], b''
    for p in parts:
        if isinstance(p, str):
            cur += p.encode('cp1252')
        else:
            texts.append(cur); cur = b''
            l1 += p
    texts.append(cur)
    l1 += b'\xff'
    return bytes(l1), b'\0'.join(texts) + b'\0'


def h30(use_phrases=True):
    """three topics (16 Contents, 17 Second, 18 a pop-up), a jump and a pop-up of HC30 (0xE1 / 0xE0 with the topic
    number), a browse sequence 16 -> 17, keywords, a [MAP] and phrase compression of HC30"""
    F0, F1, F2 = b'\x80\0\0', b'\x80\1\0', b'\x80\2\0'
    END_HOT, END_PARA = b'\x89', b'\x82'
    topics = [
        (16, 'Contents', -1, 17, ['contents', 'start'], [
            [F1, 'WinHelp 3.0 test file'],
            [F0, 'This help file was written by LinBASIC Studio in the format of HC30.'],
            [F0, 'See the ', b'\xe1' + struct.pack('<i', 17), 'second topic', END_HOT, ' or a ',
             b'\xe0' + struct.pack('<i', 18), 'pop-up', END_HOT, '.'],
        ]),
        (17, 'Second topic', 16, -1, ['second', 'start'], [
            [F1, 'Second topic'],
            [F0, 'The help of the help file. Back to the ', b'\xe1' + struct.pack('<i', 16), 'contents', END_HOT, '.'],
            [F2, 'Courier text in the topic.'],
        ]),
        (18, 'A pop-up', -1, -1, [], [
            [F0, 'The text of the pop-up topic.'],
        ]),
    ]
    phrases = [b'the ', b'help', b'topic'] if use_phrases else []

    def phrase_compress(b):
        out = bytearray(); i = 0
        while i < len(b):
            for k, ph in enumerate(phrases):
                if b.startswith(ph, i) and b[i] != 0:
                    n = 2 * k + 0x100                 # (k * 2 + 256): first byte 1..15, second byte
                    space = i + len(ph) < len(b) and b[i + len(ph)] == 0x20 and not ph.endswith(b' ')
                    n += 1 if space else 0
                    out += bytes([n >> 8, n & 0xFF]); i += len(ph) + (1 if space else 0)
                    break
            else:
                out.append(b[i]); i += 1
        return bytes(out)

    # the records: (type, LinkData1, LinkData2 as stored, DataLen2, topic number or None)
    recs = []
    for num, title, prev, nxt, kws, paras in topics:
        recs.append([2, None, b'', 0, num, prev, nxt])
        for p in paras:
            l1, l2 = para(p)
            stored = phrase_compress(l2)
            recs.append([1, csl(len(l1)) + l1, stored, len(l2), None])   # (TopicSize: the bytes of LinkData1 after it)
    recs.append([2, struct.pack('<iii', 0, -1, -1), b'', 0, None])    # the last TOPICLINK (no data)
    # the topic sizes (all its TOPICLINKs) for the topic headers
    i = 0
    while i < len(recs) - 1:
        if recs[i][0] == 2:
            j = i + 1; size = 21 + 12
            while j < len(recs) - 1 and recs[j][0] != 2:
                size += 21 + len(recs[j][1]) + len(recs[j][2]); j += 1
            recs[i][1] = struct.pack('<iii', size, recs[i][5], recs[i][6])
            i = j
        else:
            i += 1
    # the stream of TOPICLINKs, in blocks of 2 kB (12 bytes of header each); a TOPICPOS is the position in |TOPIC
    blobs = []
    for r in recs:
        blobs.append(21 + len(r[1]) + len(r[2]))
    starts, o = [], 0
    for n in blobs:
        starts.append(o); o += n
    pos = lambda s: (s // 2036) * 2048 + 12 + s % 2036
    stream = bytearray()
    for k, r in enumerate(recs):
        l1, l2, dl2, typ = r[1], r[2], r[3], r[0]
        prev = pos(starts[k]) - pos(starts[k - 1]) if k else -1
        nxt = pos(starts[k + 1]) - pos(starts[k]) if k + 1 < len(recs) else 0x7FFFFFFF
        stream += struct.pack('<iiiiiB', 21 + len(l1) + len(l2), dl2, prev, nxt, 21 + len(l1), typ) + l1 + l2
    topic = bytearray()
    lasthdr = -1
    for b in range((len(stream) + 2035) // 2036):
        chunk = stream[b * 2036:(b + 1) * 2036]
        first = next((pos(s) for s in starts if b * 2036 <= s < (b + 1) * 2036), -1)
        last_prev = max([pos(s) for s in starts if s < b * 2036] or [-1])
        hdrs = [pos(starts[k]) for k, r in enumerate(recs) if r[0] == 2 and starts[k] < (b + 1) * 2036]
        topic += struct.pack('<iii', last_prev, first, hdrs[-1] if hdrs else -1) + chunk
        if b + 1 < (len(stream) + 2035) // 2036:
            topic += b'\0' * (2048 - 12 - len(chunk))
    tpos = {r[4]: pos(starts[k]) for k, r in enumerate(recs) if r[0] == 2 and r[4]}
    files = {}
    files['|SYSTEM'] = struct.pack('<HHHiH', 0x036C, 15, 1, 0, 0) + b'H30 Help\0'
    faces = [b'Helv', b'Tms Rmn', b'Courier']
    font = struct.pack('<HHHH', len(faces), 3, 8, 8 + 20 * len(faces)) + b''.join(f.ljust(20, b'\0') for f in faces)
    for attr, hp, fam, face in ((0, 20, 3, 0), (1, 28, 3, 0), (0, 20, 1, 2)):
        font += struct.pack('<BBBH', attr, hp, fam, face) + b'\0\0\0' + b'\xff\xff\xff'
    files['|FONT'] = font
    files['|TOPIC'] = bytes(topic)
    tomap = [tpos[16]] + [0] * 15 + [tpos[16], tpos[17], tpos[18]]
    files['|TOMAP'] = struct.pack('<%di' % len(tomap), *tomap)
    files['|TTLBTREE'] = btree(sorted((struct.pack('<i', tpos[n]), t.encode('cp1252') + b'\0') for n, t, *_ in topics), b'Lz')
    kw = {}
    for n, _t, _p, _x, kws, _ in topics:
        for k in kws:
            kw.setdefault(k, []).append(tpos[n])
    kwdata, ents = b'', []
    for k in sorted(kw, key=lambda s: s.upper()):
        ents.append((k.encode('cp1252') + b'\0', struct.pack('<Hi', len(kw[k]), len(kwdata))))
        kwdata += struct.pack('<%di' % len(kw[k]), *kw[k])
    files['|KWBTREE'] = btree(ents, b'F24', 1024)
    files['|KWDATA'] = kwdata
    files['|CTXOMAP'] = struct.pack('<H', 2) + struct.pack('<ii', 100, tpos[16]) + struct.pack('<ii', 200, tpos[17])
    po = [2 * (len(phrases) + 1)]
    for p in phrases:
        po.append(po[-1] + len(p))
    if phrases: files['|Phrases'] = struct.pack('<HH', len(phrases), 0x0100) + struct.pack('<%dH' % len(po), *po) + b''.join(phrases)
    return helpfile(files)


# ------------------------------------------------------------------ SHG (SHED): a picture with hotspots
HASH_TABLE = None
def hash_ctx(s):
    h = 0
    for ch in s.encode('latin-1'):
        c = ch
        if 97 <= c <= 122: c -= 32
        if 65 <= c <= 90: x = c - 65 + 17
        elif 49 <= c <= 57: x = c - 48
        elif c == 48: x = 10
        elif c == 46: x = 12
        elif c == 95: x = 13
        elif c == 33: x = 11
        else: x = (c - 0x30) & 0xFF
        h = (h * 43 + x) & 0xFFFFFFFF
    return h if h else 1


def shg(hotspots, w=240, h=120):
    """a 16-colour DIB (bands of colour, one per hotspot) with hotspots (kind, x, y, w, h, name, target)"""
    pal = [(255, 255, 255), (0, 0, 128), (0, 128, 0), (128, 0, 0), (128, 128, 0), (0, 128, 128), (128, 0, 128),
           (192, 192, 192), (128, 128, 128), (0, 0, 255), (0, 255, 0), (255, 0, 0), (255, 255, 0), (0, 255, 255),
           (255, 0, 255), (0, 0, 0)]
    stride = ((w * 4 + 31) // 32) * 4
    rows = []
    for y in range(h):
        row = bytearray(stride)
        for x in range(w):
            c = 0
            for k, (kind, hx, hy, hw, hh, *_r) in enumerate(hotspots):
                if hx <= x < hx + hw and hy <= y < hy + hh:
                    c = 1 + k
            if x == 0 or y == 0 or x == w - 1 or y == h - 1: c = 15
            row[x // 2] |= c << (4 if x % 2 == 0 else 0)
        rows.append(bytes(row))
    bits = b''.join(reversed(rows))         # (a DIB from the bottom up)
    ids = {'macro': (0xC8, 0, 0), 'macro-': (0xCC, 4, 0), 'popup': (0xE2, 0, 0), 'jump': (0xE3, 0, 0),
           'popup-': (0xE6, 4, 0), 'jump-': (0xE7, 4, 0), 'xpopup': (0xEA, 0, 0), 'xjump': (0xEB, 0, 0),
           'xpopup-': (0xEE, 4, 0), 'xjump-': (0xEF, 4, 0)}
    macrodata = b''
    recs = b''
    for kind, x, y, hw, hh, name, target in hotspots:
        i0, i1, i2 = ids[kind]
        if i0 in (0xC8, 0xCC):
            v = len(macrodata); macrodata += target.encode('cp1252') + b'\0'
        elif i0 in (0xE2, 0xE3, 0xE6, 0xE7):
            v = hash_ctx(target)
        else:
            v = 0
        recs += struct.pack('<BBBHHHHI', i0, i1, i2, x, y, hw, hh, v)
    strings = b''.join(n.encode('cp1252') + b'\0' + t.encode('cp1252') + b'\0' for _k, _x, _y, _w, _h, n, t in hotspots)
    hot = struct.pack('<BHI', 1, len(hotspots), len(macrodata)) + recs + macrodata + strings
    head = cul(96) + cul(96) + cus(1) + cus(4) + cul(w) + cul(h) + cul(16) + cul(0) + cul(len(bits)) + cul(len(hot))
    fixed = 2 + len(head) + 8
    palb = b''.join(bytes([b, g, r, 0]) for r, g, b in pal)
    coff = fixed + len(palb)
    pic = bytes([6, 0]) + head + struct.pack('<II', coff, coff + len(bits)) + palb + bits + hot
    return struct.pack('<HHI', 0x506C, 1, 8) + pic


SHG_HOTSPOTS = [('jump', 8, 8, 70, 40, 'jump1', 'IDH_SECOND'),
                ('popup', 86, 8, 70, 40, 'popup1', 'IDH_POPUP'),
                ('macro', 164, 8, 68, 40, 'macro1', 'JI(`h44.hlp>main\',`IDH_THIRD\')'),
                ('jump-', 8, 64, 110, 48, 'hidden1', 'IDH_THIRD'),
                ('popup-', 126, 64, 106, 48, 'hidden2', 'IDH_POPUP')]

if __name__ == '__main__':
    what, out = sys.argv[1], sys.argv[2]
    data = h30() if what == 'h30' else h30(False) if what == 'h30n' else shg(SHG_HOTSPOTS)
    open(out, 'wb').write(data)
    print(out, len(data))
