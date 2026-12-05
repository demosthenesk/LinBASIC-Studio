#!/usr/bin/env python3
"""mkwav.py OUT.wav [seconds] [hz]: a WAV file of our own for the tests of DirectSound / DirectMusic (Phase 20) - a
sine, 22050 Hz, 16 bits, mono, fading out at the end. No media of Microsoft in tests/.

Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import math
import struct
import sys


def main():
    out = sys.argv[1]
    secs = float(sys.argv[2]) if len(sys.argv) > 2 else 0.5
    hz = float(sys.argv[3]) if len(sys.argv) > 3 else 440.0
    rate = 22050
    n = int(rate * secs)
    data = b''.join(struct.pack('<h', int(12000 * math.sin(2 * math.pi * hz * i / rate) * min(1.0, (n - i) / (rate * 0.05))))
                    for i in range(n))
    hdr = b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 1, rate, rate * 2, 2, 16)
    open(out, 'wb').write(hdr + b'data' + struct.pack('<I', len(data)) + data)


if __name__ == '__main__':
    main()
