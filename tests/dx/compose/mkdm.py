#!/usr/bin/env python3
# mkdm.py - the files of DirectMusic of the composer's test (Phase 20.10), all of ours: two chord maps (RIFF 'DMPR')
# and a style (RIFF 'DMST'), written from the structures of DirectX 8 (DMUS_IO_*).
#   mkdm.py <dir>  ->  ca.cdm cb.cdm cs.sty
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
import os, struct, sys


def ck(fcc, data):
    data = bytes(data)
    return fcc.encode() + struct.pack('<I', len(data)) + data + (b'\0' if len(data) & 1 else b'')


def lst(typ, *chunks, kind='LIST'):
    body = typ.encode() + b''.join(chunks)
    return kind.encode() + struct.pack('<I', len(body)) + body


def wstr(s, n):
    b = s.encode('utf-16-le')[:2 * (n - 1)]
    return b + b'\0' * (2 * n - len(b))


def guid(k):
    return struct.pack('<IHH8s', 0x4C424D44, 0x2010, k, b'LinBASIC')


MAJ, MIN, DOM7, MIN7, MAJ7, DIM = 0x91, 0x89, 0x491, 0x489, 0x891, 0x49
CMAJ = 0xAB5AB5                                  # (two octaves of C major)


class ChordMap:
    def __init__(self, name, scale, root):
        self.name, self.scale, self.root = name, scale, root
        self.sub = []                            # (pattern, root)

    def subchord(self, pat, root):
        k = (pat, root)
        if k not in self.sub:
            self.sub.append(k)
        return self.sub.index(k)

    def chord(self, name, pat, root, upper=None):
        """a chord of the map: its name, four subchords (the lowest level the chord, the others the chord or another)"""
        a = self.subchord(pat, root)
        b = self.subchord(*(upper or (pat, root)))
        return lst('chrd', ck('INAM', wstr(name, 12)), ck('sbcn', struct.pack('<4H', a, b, a, a)))

    def write(self, path, palette, entries, signposts):
        """palette: 24 (name, pattern, root); entries: (id, flags, chord, [(id, weight, min, max)]);
        signposts: (groups, flags, chord, cadence1, cadence2)"""
        chpl = lst('chpl', *[self.chord(*c) for c in palette])
        choes = []
        for cid, fl, ch, nxt in entries:
            ncsq = struct.pack('<H', 12) + b''.join(struct.pack('<IHHHH', 0, w, mn, mx, n) for n, w, mn, mx in nxt)
            choes.append(lst('choe', ck('cheh', struct.pack('<IH', fl, cid) + b'\0\0'), self.chord(*ch), ck('ncsq', ncsq)))
        cmap = lst('cmap', *choes)
        spsts = []
        for groups, fl, ch, c1, c2 in signposts:
            parts = [ck('spsh', struct.pack('<II', groups, fl)), self.chord(*ch)]
            if c1 or c2:
                parts.append(lst('cade', self.chord(*(c1 or ch)), self.chord(*(c2 or ch))))
            spsts.append(lst('spst', *parts))
        spsq = lst('spsq', *spsts)
        perh = ck('perh', wstr(self.name, 20) + struct.pack('<II', (self.scale & 0xFFFFFF) | (self.root << 24), 1))
        # (the database of the subchords last: the chords above made it)
        chdt = struct.pack('<H', 20) + b''.join(struct.pack('<IIIBBHI', p, self.scale, 0xFFFFFF, r, self.root, 0, 0xFFFFFFFF)
                                                for p, r in self.sub)
        body = [perh, ck('guid', guid(0x100 + len(self.name))), ck('chdt', chdt), chpl, cmap, spsq]
        open(path, 'wb').write(lst('DMPR', *body, kind='RIFF'))


def chordmap_a(path, dag=False):
    """C major; dag: ChordMap C, its next chords only forward (no loop: dmcompos of Windows never hangs on it, the
    composer seeds its rand with the time under dx8vb - DEV-20/r_dcomp)"""
    M = ChordMap('ChordMap C' if dag else 'ChordMap A', CMAJ, 0)
    I, ii, iii, IV, V, vi, V7 = ('C', MAJ, 0), ('Dm', MIN, 2), ('Em', MIN, 4), ('F', MAJ, 5), ('G', MAJ, 7), ('Am', MIN, 9), ('G7', DOM7, 7)
    degs = [I, ii, iii, IV, V, vi, ('Bdim', DIM, 11)]
    palette = [(n + ("'" if k >= 7 else ''), p, r + (12 if k >= 7 else 0)) for k in range(24) for n, p, r in [degs[k % 7]]]
    I7 = ('Cmaj7', MAJ7, 0, (MAJ, 0))
    entries = [
        (1, 0x6, I, [(2, 50, 2, 4), (4, 30, 1, 4), (5, 20, 2, 8)]),
        (2, 0x6, IV, [(3, 40, 1, 4), (7, 40, 2, 4), (1, 20, 4, 8)]),
        (3, 0x4, V, [(1, 60, 2, 4), (4, 40, 2, 4)]),
        (4, 0x6, vi, [(5, 50, 2, 4), (2, 50, 1, 2)]),
        (5, 0x2, ii, [(7, 70, 2, 4), (3, 30, 2, 8)]),
        (6, 0x0, iii, [(4, 50, 2, 4), (2, 50, 2, 4)]),
        (7, 0x4, V7, [(1, 60, 2, 4), (8, 40, 4, 8)]),
        (8, 0x2, I7, [(1, 100, 1, 2)]),
        (9, 0x6, iii, [(4, 50, 2, 4), (6, 30, 1, 2), (3, 20, 2, 4)]),
    ]
    if dag:
        entries = [(i, fl, ch, [x for x in nx if x[0] > i]) for i, fl, ch, nx in entries]
    signposts = [
        (0x0100, 0x6, I, V7, IV),
        (0x0800, 0x2, IV, I, None),
        (0x1000, 0x4, V, None, ii),
        (0x2000, 0x0, vi, None, None),
        (0x0001, 0x2, ii, vi, None),
        (0x0600, 0x0, iii, None, None),
        (0x0002 | 0x0004, 0x6, ('Am7', MIN7, 9), ('E7', DOM7, 4), V),
    ]
    M.write(path, palette, entries, signposts)


def chordmap_b(path):
    sc = 0                                       # (D minor: D E F G A Bb C, root 2)
    for s in (0, 2, 3, 5, 7, 8, 10):
        sc |= 1 << s
    sc |= sc << 12
    M = ChordMap('ChordMap B', sc, 2)
    i, iv, v, VI, III, VII, V7 = ('Dm', MIN, 2), ('Gm', MIN, 7), ('Am', MIN, 9), ('Bb', MAJ, 10), ('F', MAJ, 5), ('C', MAJ, 0), ('A7', DOM7, 9)
    degs = [i, ('Edim', DIM, 4), III, iv, v, VI, VII]
    palette = [(n + ("'" if k >= 7 else ''), p, r) for k in range(24) for n, p, r in [degs[k % 7]]]
    entries = [
        (1, 0x6, i, [(2, 50, 2, 4), (4, 50, 2, 4)]),
        (2, 0x6, iv, [(3, 60, 2, 4), (6, 40, 2, 4)]),
        (3, 0x4, V7, [(1, 80, 2, 4), (7, 20, 4, 8)]),
        (4, 0x6, VI, [(2, 50, 2, 4), (5, 50, 2, 4)]),
        (5, 0x6, III, [(6, 50, 2, 4), (3, 50, 2, 4)]),
        (6, 0x2, VII, [(5, 50, 2, 4), (1, 50, 2, 4)]),
        (7, 0x4, i, []),
    ]
    signposts = [
        (0x0100, 0x6, i, V7, iv),
        (0x0800, 0x2, iv, i, None),
        (0x1000, 0x0, v, None, None),
        (0x2000, 0x4, VI, None, III),
        (0x0001 | 0x0200, 0x0, III, None, None),
    ]
    M.write(path, palette, entries, signposts)


def style(path):
    ts = struct.pack('<BBH', 4, 4, 4)
    styh = ck('styh', ts + b'\0' * 4 + struct.pack('<d', 100.0))
    pid = guid(0x200)
    prth = ts + struct.pack('<32I', *([0x7FFFFFFF] * 32)) + pid + struct.pack('<HBBB3sI', 2, 14, 127, 0, b'\0\0\0', 0)
    notes = []
    for m in range(2):
        for b in range(4):
            mv = [0x0000, 0x0100, 0x0200, 0x0100][b] | (0x3000 if m else 0x2000)   # (the chord's tones, a beat each)
            notes.append(struct.pack('<iIihHBBBBBBBx', (m * 4 + b) * 4, 0xFFFFFFFF, 360, 0, mv, 100 - 10 * b, 0, 0, 0, 0, 0, 0))
    part = lst('part', ck('prth', prth), ck('note', struct.pack('<I', 24) + b''.join(notes)))

    def pattern(name, groove, emb, measures):
        ptnh = ck('ptnh', ts + struct.pack('<BBHHBBI', groove[0], groove[1], emb, measures, 0, 0, 0))
        rhtm = ck('rhtm', struct.pack('<%dI' % measures, *([0x5] * measures)))
        prfc = ck('prfc', pid + struct.pack('<HBBBBHI', 0, 0, 0, 0, 0, 0, 0))
        return lst('pttn', ptnh, rhtm, lst('UNFO', ck('UNAM', (name + '\0').encode('utf-16-le'))), lst('pref', prfc))
    pats = [pattern('Main', (1, 100), 0, 2), pattern('Main hi', (60, 100), 0, 1), pattern('Intro', (1, 100), 4, 2),
            pattern('End', (1, 100), 8, 1), pattern('Fill', (1, 100), 1, 1), pattern('Break', (1, 100), 2, 1)]
    body = [styh, ck('guid', guid(0x300)), lst('UNFO', ck('UNAM', 'Our Style\0'.encode('utf-16-le'))), part] + pats
    open(path, 'wb').write(lst('DMST', *body, kind='RIFF'))


if __name__ == '__main__':
    d = sys.argv[1] if len(sys.argv) > 1 else '.'
    os.makedirs(d, exist_ok=True)
    chordmap_a(os.path.join(d, 'ca.cdm'))
    chordmap_b(os.path.join(d, 'cb.cdm'))
    chordmap_a(os.path.join(d, 'cc.cdm'), dag=True)
    style(os.path.join(d, 'cs.sty'))
