#!/usr/bin/env python3
"""mkx.py OUTDIR: our own .x test files (text and binary) and a checkerboard texture for tests/dx r_xfile"""
import struct, sys, os
from PIL import Image

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
# an 8x8 checkerboard: red/white quarters
im = Image.new('RGB', (8, 8))
for y in range(8):
    for x in range(8):
        im.putpixel((x, y), (255, 0, 0) if (x < 4) != (y < 4) else (255, 255, 255))
im.save(os.path.join(out, 'chk.bmp'))

V = [(-1, -1, -1), (-1, 1, -1), (1, 1, -1), (1, -1, -1), (-1, -1, 1), (-1, 1, 1), (1, 1, 1), (1, -1, 1)]
F = [(0, 1, 2, 3), (7, 6, 5, 4), (4, 5, 1, 0), (3, 2, 6, 7), (1, 5, 6, 2), (4, 0, 3, 7)]
N = [(0, 0, -1), (0, 0, 1), (-1, 0, 0), (1, 0, 0), (0, 1, 0), (0, -1, 0)]
UV = [(0, 1), (0, 0), (1, 0), (1, 1), (1, 1), (1, 0), (0, 0), (0, 1)]
MATI = [0, 1, 1, 1, 0, 0]


def text():
    o = ['xof 0302txt 0032', '', 'Header {', ' 1;', ' 0;', ' 1;', '}', '']
    o += ['Material Red {', ' 1.000000;0.000000;0.000000;1.000000;;', ' 10.000000;', ' 1.000000;1.000000;1.000000;;',
          ' 0.000000;0.000000;0.000000;;', '}', '']
    o += ['Mesh BoxMesh {', '  %d;' % len(V)]
    o += ['  %f;%f;%f;%s' % (x, y, z, ',' if i < len(V) - 1 else ';') for i, (x, y, z) in enumerate(V)]
    o += ['  %d;' % len(F)]
    o += ['  4;%s;%s' % (','.join(map(str, f)), ',' if i < len(F) - 1 else ';') for i, f in enumerate(F)]
    o += ['  MeshMaterialList {', '   2;', '   %d;' % len(F)]
    o += ['   %d%s' % (m, ',' if i < len(F) - 1 else ';') for i, m in enumerate(MATI)]
    o += ['   {Red}', '   Material Checker {', '    1.000000;1.000000;1.000000;1.000000;;', '    0.000000;',
          '    0.000000;0.000000;0.000000;;', '    0.200000;0.200000;0.200000;;', '    TextureFilename {', '     "chk.bmp";', '    }', '   }', '  }']
    o += ['  MeshNormals {', '   %d;' % len(N)]
    o += ['   %f;%f;%f;%s' % (x, y, z, ',' if i < len(N) - 1 else ';') for i, (x, y, z) in enumerate(N)]
    o += ['   %d;' % len(F)]
    o += ['   4;%d,%d,%d,%d;%s' % (i, i, i, i, ',' if i < len(F) - 1 else ';') for i in range(len(F))]
    o += ['  }', '  MeshTextureCoords {', '   %d;' % len(UV)]
    o += ['   %f;%f;%s' % (u, v, ',' if i < len(UV) - 1 else ';') for i, (u, v) in enumerate(UV)]
    o += ['  }', '}', '']
    o += ['Frame Box {', ' FrameTransformMatrix {', '  1.0,0.0,0.0,0.0,0.0,1.0,0.0,0.0,0.0,0.0,1.0,0.0,0.5,0.0,0.0,1.0;;', ' }', ' {BoxMesh}']
    o += [' Frame Child {', '  FrameTransformMatrix {', '   1.0,0.0,0.0,0.0,0.0,1.0,0.0,0.0,0.0,0.0,1.0,0.0,0.0,2.0,0.0,1.0;;', '  }', ' }', '}', '']
    o += ['AnimationSet Spin {', ' Animation {', '  {Box}', '  AnimationKey {', '   2;', '   3;',
          '   0;3;0.0,0.0,0.0;;,', '   10;3;4.0,0.0,0.0;;,', '   20;3;4.0,4.0,0.0;;;', '  }',
          '  AnimationOptions {', '   1;', '   1;', '  }', ' }', '}']
    return '\r\n'.join(o) + '\r\n'


# binary: the tokens of the DirectX file format
def tname(s): return struct.pack('<HI', 1, len(s)) + s.encode()
def tstr(s, term=0x14): return struct.pack('<HI', 2, len(s)) + s.encode() + struct.pack('<H', term)
def tints(l): return struct.pack('<HI', 6, len(l)) + b''.join(struct.pack('<I', x & 0xffffffff) for x in l)
def tflts(l): return struct.pack('<HI', 7, len(l)) + b''.join(struct.pack('<f', x) for x in l)
OB, CB = struct.pack('<H', 0x0a), struct.pack('<H', 0x0b)


def obj(typ, name, body):
    return tname(typ) + (tname(name) if name else b'') + OB + body + CB


def binary():
    b = b'xof 0302bin 0032'
    b += obj('Header', None, tints([1, 0, 1]))
    mesh = tints([len(V)]) + tflts([c for p in V for c in p]) + tints([len(F)] + [x for f in F for x in [4] + list(f)])
    mat_red = obj('Material', 'Red', tflts([1, 0, 0, 1, 10, 1, 1, 1, 0, 0, 0]))
    mat_chk = obj('Material', 'Checker', tflts([1, 1, 1, 1, 0, 0, 0, 0, .2, .2, .2]) + obj('TextureFilename', None, tstr('chk.bmp')))
    mesh += obj('MeshMaterialList', None, tints([2, len(F)] + MATI) + mat_red + mat_chk)
    mesh += obj('MeshNormals', None, tints([len(N)]) + tflts([c for p in N for c in p]) + tints([len(F)] + [x for i in range(len(F)) for x in [4, i, i, i, i]]))
    mesh += obj('MeshTextureCoords', None, tints([len(UV)]) + tflts([c for p in UV for c in p]))
    child = obj('Frame', 'Child', obj('FrameTransformMatrix', None, tflts([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 2, 0, 1])))
    b += obj('Mesh', 'BoxMesh', mesh)
    b += obj('Frame', 'Box', obj('FrameTransformMatrix', None, tflts([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, .5, 0, 0, 1]))
             + OB + tname('BoxMesh') + CB + child)
    return b


open(os.path.join(out, 'cube.x'), 'w', newline='').write(text())
open(os.path.join(out, 'cubeb.x'), 'wb').write(binary())
print('ok')
