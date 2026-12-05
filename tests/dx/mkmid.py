#!/usr/bin/env python3
"""mkmid.py OUT.mid [variant]: a small Standard MIDI File of our own for the tests of DirectMusic (Phase 20.3) - no
media of Microsoft in tests/. Format 1, 96 ticks a quarter: the tempo (120, or 90 for variant 'slow' from bar 2) and
4/4 in track 0; track 1 a piano (program 0) C E G C' a quarter each, twice; track 2 drums (channel 10) on the beats.
Two bars: 8 quarters, 768 ticks.

Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import struct
import sys


def vlq(n):
    b = [n & 0x7F]
    n >>= 7
    while n:
        b.append(0x80 | (n & 0x7F))
        n >>= 7
    return bytes(reversed(b))


def track(events):
    """events: (tick, bytes) sorted; the end of the track at the last tick"""
    out, last = b'', 0
    for t, ev in sorted(events, key=lambda e: e[0]):
        out += vlq(t - last) + ev
        last = t
    return b'MTrk' + struct.pack('>I', len(out)) + out


def main():
    out = sys.argv[1]
    variant = sys.argv[2] if len(sys.argv) > 2 else ''
    q = 96
    t0 = [(0, b'\xFF\x51\x03' + (500000).to_bytes(3, 'big')),            # 120 a minute
          (0, b'\xFF\x58\x04\x04\x02\x18\x08')]                           # 4/4
    if variant == 'slow':
        t0.append((4 * q, b'\xFF\x51\x03' + (666667).to_bytes(3, 'big')))  # 90 from bar 2
    t0.append((8 * q, b'\xFF\x2F\x00'))
    t1 = [(0, b'\xC0\x00'), (0, b'\xB0\x07\x64')]
    for i, n in enumerate([60, 64, 67, 72, 60, 64, 67, 72]):
        t1 += [(i * q, bytes([0x90, n, 100])), (i * q + 90, bytes([0x80, n, 0]))]
    t1.append((8 * q, b'\xFF\x2F\x00'))
    t2 = []
    for i in range(8):
        t2 += [(i * q, bytes([0x99, 36 if i % 2 == 0 else 38, 110])), (i * q + 40, bytes([0x89, 36 if i % 2 == 0 else 38, 0]))]
    t2.append((8 * q, b'\xFF\x2F\x00'))
    data = b'MThd' + struct.pack('>IHHH', 6, 1, 3, q) + track(t0) + track(t1) + track(t2)
    open(out, 'wb').write(data)


if __name__ == '__main__':
    main()
