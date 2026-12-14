#!/usr/bin/env python3
"""make-icons.py - the icons of LinBASIC Studio from ide/lbstudio/res/Icon.png (Phase 47).

Icon.png is the picture of the icon on a black background (RGB, no alpha). The black around the rounded square
becomes transparent: from each edge of the picture, the dark pixels joined to it are the background; their alpha
comes from their brightness (the glow of the frame fades into the black), and their color is divided by it (the
picture was that color over black). The picture is then cut to the square and scaled; the small sizes are sharpened.

    python3 packaging/make-icons.py
    python3 packaging/make-icons.py --check [APPDIR | "LinBASIC Studio.exe" | a folder of win32/win64] ...

--check (ce.sh release, phase 47): the icons in the source are those of Icon.png now (made again in memory,
compared pixel by pixel), the .ico is them, and each AppDir / .exe / Windows folder given has them.

writes
    ide/lbstudio/res/appicon/linbasic-studio-<n>.png  n = 16 24 32 48 64 128 256 512 (the IDE, the AppImage)
    ide/lbstudio/res/linbasic-studio-256.png          (the default icon of a packaged program)
    ide/lbstudio/res/linbasic-studio.svg              (the 256 picture in an .svg, for what asks for one)
    packaging/win/linbasic-studio.ico                 16 24 32 48 64 128 256 (the launcher of Windows)
Pillow is the only thing it needs."""
import base64
import os
import shutil
import sys
from collections import deque

from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RES = os.path.join(ROOT, "ide", "lbstudio", "res")
SIZES = (16, 24, 32, 48, 64, 128, 256, 512)
ICO_SIZES = (16, 24, 32, 48, 64, 128, 256)
DARK = 48                       # a pixel of the background: its brightest channel below this


def transparent(src):
    """RGBA: the dark background joined to the edges made transparent"""
    w, h = src.size
    px = src.load()
    bright = [[max(px[x, y]) for x in range(w)] for y in range(h)]
    bg = [[False] * w for _ in range(h)]
    q = deque()
    for x in range(w):
        q.extend(((x, 0), (x, h - 1)))
    for y in range(h):
        q.extend(((0, y), (w - 1, y)))
    while q:
        x, y = q.popleft()
        if bg[y][x] or bright[y][x] >= DARK:
            continue
        bg[y][x] = True
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and not bg[ny][nx]:
                q.append((nx, ny))
    out = Image.new("RGBA", (w, h))
    op = out.load()
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y]
            if not bg[y][x]:
                op[x, y] = (r, g, b, 255)
                continue
            a = bright[y][x] * 255 // DARK          # (the glow over black: its alpha, its own color)
            if a <= 6:
                op[x, y] = (0, 0, 0, 0)
            else:
                op[x, y] = tuple(min(255, c * 255 // a) for c in (r, g, b)) + (a,)
    return out


def square(im):
    """the picture cut to what is not transparent, centered on a square"""
    box = im.getchannel("A").point(lambda v: 255 if v > 6 else 0).getbbox()
    im = im.crop(box)
    n = max(im.size)
    sq = Image.new("RGBA", (n, n))
    sq.paste(im, ((n - im.width) // 2, (n - im.height) // 2))
    return sq


def scaled(sq, n):
    im = sq.resize((n, n), Image.LANCZOS)
    if n <= 48:                                     # (small sizes: sharper)
        im = im.filter(ImageFilter.UnsharpMask(radius=1, percent=60 if n <= 24 else 40, threshold=2))
    return im


def make_all():
    sq = square(transparent(Image.open(os.path.join(RES, "Icon.png")).convert("RGB")))
    return sq, {n: scaled(sq, n) for n in SIZES}


def ico_images(data):
    """the pictures of an .ico: {(w, h): bytes}"""
    import struct
    _, typ, count = struct.unpack_from("<HHH", data, 0)
    if typ != 1:
        raise ValueError("not an .ico")
    out = {}
    for i in range(count):
        w, h, _, _, _, _, size, off = struct.unpack_from("<BBBBHHII", data, 6 + 16 * i)
        out[(w or 256, h or 256)] = data[off:off + size]
    return out


def exe_icons(path):
    """the RT_ICON pictures of a PE file (an .exe): [bytes] (read by hand: no pefile here)"""
    import struct
    with open(path, "rb") as f:
        d = f.read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    if d[pe:pe + 4] != b"PE\0\0":
        raise ValueError(path + ": not a PE file")
    nsec, = struct.unpack_from("<H", d, pe + 6)
    optsz, = struct.unpack_from("<H", d, pe + 20)
    opt = pe + 24
    magic, = struct.unpack_from("<H", d, opt)
    dd = opt + (96 if magic == 0x10B else 112)
    rsrc_rva, _ = struct.unpack_from("<II", d, dd + 8 * 2)
    secs = [struct.unpack_from("<IIII", d, opt + optsz + 40 * i + 8) for i in range(nsec)]

    def off(rva):
        for vsize, va, rawsize, raw in secs:
            if va <= rva < va + max(vsize, rawsize):
                return rva - va + raw
        raise ValueError("rva %x" % rva)
    base = off(rsrc_rva)

    def entries(o):
        named, ids = struct.unpack_from("<HH", d, base + o + 12)
        for i in range(named + ids):
            name, to = struct.unpack_from("<II", d, base + o + 16 + 8 * i)
            yield name, to
    out = []
    for typ, to in entries(0):
        if typ != 3 or not to & 0x80000000:             # RT_ICON
            continue
        for _, to2 in entries(to & 0x7FFFFFFF):
            for _, leaf in entries(to2 & 0x7FFFFFFF):
                rva, size = struct.unpack_from("<II", d, base + leaf)
                out.append(d[off(rva):off(rva) + size])
    return out


def check(targets):
    bad = []
    _, imgs = make_all()
    d = os.path.join(RES, "appicon")
    for n, im in imgs.items():
        f = os.path.join(d, f"linbasic-studio-{n}.png")
        if not os.path.exists(f) or Image.open(f).convert("RGBA").tobytes() != im.tobytes():
            bad.append(f"{os.path.relpath(f, ROOT)}: not the icon of Icon.png now (packaging/make-icons.py)")
    with open(os.path.join(d, "linbasic-studio-256.png"), "rb") as f:
        p256 = f.read()
    with open(os.path.join(RES, "linbasic-studio-256.png"), "rb") as f:
        if f.read() != p256:
            bad.append("ide/lbstudio/res/linbasic-studio-256.png: not res/appicon/linbasic-studio-256.png")
    ico = os.path.join(ROOT, "packaging", "win", "linbasic-studio.ico")
    with open(ico, "rb") as f:
        ico_data = f.read()
    icos = ico_images(ico_data)
    if sorted(icos) != [(n, n) for n in ICO_SIZES]:
        bad.append(f"packaging/win/linbasic-studio.ico: sizes {sorted(icos)}")
    import io
    for (w, _), b in icos.items():
        im = Image.open(io.BytesIO(b)) if b[:8] == b"\x89PNG\r\n\x1a\n" else None
        if im is not None and im.convert("RGBA").tobytes() != imgs[w].tobytes():
            bad.append(f"packaging/win/linbasic-studio.ico: the {w}x{w} picture is not the icon")
    want = set(icos.values())
    for t in targets:
        exes = []
        if os.path.isdir(os.path.join(t, "usr", "share")):            # an AppDir
            for rel in [".DirIcon", "linbasic-studio.png"] + \
                       [f"usr/share/icons/hicolor/{n}x{n}/apps/linbasic-studio.png" for n in SIZES]:
                f = os.path.join(t, rel)
                n = int(rel.split("/")[4].split("x")[0]) if rel.startswith("usr/") else 256
                with open(os.path.join(d, f"linbasic-studio-{n}.png"), "rb") as g:
                    ok = os.path.exists(f) and open(f, "rb").read() == g.read()
                if not ok:
                    bad.append(f"{t}: {rel} is not the icon")
            if os.path.exists(os.path.join(t, "linbasic-studio.svg")):
                bad.append(f"{t}: the old linbasic-studio.svg")
            ide = os.path.join(t, "usr", "share", "linbasic-studio", "ide", "lbstudio", "res", "appicon")
            if not os.path.exists(os.path.join(ide, "linbasic-studio-256.png")):
                bad.append(f"{t}: no ide/lbstudio/res/appicon (the windows of the IDE)")
        elif os.path.isdir(t):                                          # a Windows folder
            exes.append(os.path.join(t, "LinBASIC Studio.exe"))
            if not os.path.exists(os.path.join(t, "ide", "lbstudio", "res", "appicon", "linbasic-studio-256.png")):
                bad.append(f"{t}: no ide/lbstudio/res/appicon (the windows of the IDE)")
        else:
            exes.append(t)
        for e in exes:
            try:
                got = exe_icons(e)
            except (OSError, ValueError) as ex:
                bad.append(f"{e}: {ex}")
                continue
            if set(got) != want:
                bad.append(f"{e}: its icon is not packaging/win/linbasic-studio.ico ({len(got)} pictures)")
    for b in bad:
        print("ICON:", b)
    print("icons: " + ("OK" if not bad else f"{len(bad)} problem(s)") +
          (f" ({len(targets)} target(s))" if targets else ""))
    return 1 if bad else 0


def main():
    if sys.argv[1:2] == ["--check"]:
        return check(sys.argv[2:])
    sq, imgs = make_all()
    d = os.path.join(RES, "appicon")
    os.makedirs(d, exist_ok=True)
    for n, im in imgs.items():
        im.save(os.path.join(d, f"linbasic-studio-{n}.png"), optimize=False)
    shutil.copyfile(os.path.join(d, "linbasic-studio-256.png"), os.path.join(RES, "linbasic-studio-256.png"))
    with open(os.path.join(RES, "linbasic-studio-256.png"), "rb") as f:
        b64 = base64.b64encode(f.read()).decode()
    with open(os.path.join(RES, "linbasic-studio.svg"), "w") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
                'width="256" height="256" viewBox="0 0 256 256">\n'
                f'<image width="256" height="256" xlink:href="data:image/png;base64,{b64}"/>\n</svg>\n')
    ico = os.path.join(ROOT, "packaging", "win", "linbasic-studio.ico")
    os.makedirs(os.path.dirname(ico), exist_ok=True)
    imgs[256].save(ico, format="ICO", sizes=[(n, n) for n in ICO_SIZES],
                   append_images=[imgs[n] for n in ICO_SIZES if n != 256])
    print(f"{sq.size[0]}x{sq.size[1]} -> {', '.join(map(str, SIZES))}; {os.path.relpath(ico, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
