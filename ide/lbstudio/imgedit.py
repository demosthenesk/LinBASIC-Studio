# LinBASIC Studio - the Image Editor of the Resource Editor (Phase 45δ): icons, cursors and bitmaps drawn pixel by
# pixel, as the Image Editor of the Visual Studio 6 CD (and the image editor of Visual C++ 6) does
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The Image Editor (Resource Editor: Edit Image..., New Icon / New Cursor / New Bitmap).

  - an icon or a cursor has several images (Device Images: 16x16, 32x32, 48x48 ...; Monochrome, 16 colors,
    256 colors, True color, 32-bit with alpha); New Device Image..., Delete Device Image; a cursor has its hot spot
    (the Hot Spot tool);
  - a bitmap has one image, of any size (Image > Size...) and colours;
  - the tools: Pencil, Line, Rectangle, Filled Rectangle, Ellipse, Filled Ellipse, Fill, Eraser, Pick Color, Hot Spot;
    the palette: the left and the right button's colours, and for icons and cursors the Screen colour (transparent:
    the AND mask of the image);
  - the image at its own size beside the zoomed one; Undo / Redo; OK writes the images back as the resource file has
    them (RT_ICON / RT_CURSOR DIBs with their AND masks, RT_BITMAP without the file header) and Cancel leaves the
    resource as it was.

The model (decode_dib, encode_dib, the palettes) is kept apart from the window, for the tests.
"""
import struct
from collections import deque

from PyQt6.QtCore import Qt, QPoint, QRect, QSize, pyqtSignal
from PyQt6.QtGui import QImage, QPainter, QColor, QPen, QBrush, QPixmap, QIcon, QAction, QActionGroup, qRgba, qAlpha
from PyQt6.QtWidgets import (QDialog, QWidget, QVBoxLayout, QHBoxLayout, QGridLayout, QListWidget, QListWidgetItem,
                             QPushButton, QToolBar, QLabel, QScrollArea, QDialogButtonBox, QComboBox, QSpinBox,
                             QFormLayout, QColorDialog, QMessageBox, QFrame)

VGA16 = [(0, 0, 0), (128, 0, 0), (0, 128, 0), (128, 128, 0), (0, 0, 128), (128, 0, 128), (0, 128, 128), (192, 192, 192),
         (128, 128, 128), (255, 0, 0), (0, 255, 0), (255, 255, 0), (0, 0, 255), (255, 0, 255), (0, 255, 255),
         (255, 255, 255)]
MONO = [(0, 0, 0), (255, 255, 255)]


def pal256():
    p = list(VGA16)
    for r in range(6):
        for g in range(6):
            for b in range(6):
                p.append((r * 51, g * 51, b * 51))
    for k in range(24):
        v = 8 + k * 10
        p.append((v, v, v))
    return p[:256]


PALETTES = {1: MONO, 4: VGA16, 8: pal256()}
COLORS = {1: "Monochrome", 4: "16 colors", 8: "256 colors", 24: "True color", 32: "32-bit (alpha)"}
TRANSPARENT = qRgba(0, 0, 0, 0)


def format_name(w, h, bits):
    return "%dx%d, %s" % (w, h, COLORS.get(bits, "%d bits" % bits))


def _stride(w, bits):
    return ((w * bits + 31) // 32) * 4


# ------------------------------------------------------------------ DIBs
def decode_dib(dib, mask=False):
    """a packed DIB (BITMAPINFOHEADER, palette, bits[, AND mask]) -> (QImage ARGB32, bits); mask: an icon or cursor
    image (its height is twice the image's; the AND mask makes pixels transparent)"""
    hsz, w, h, planes, bits, comp = struct.unpack_from("<IiiHHI", dib, 0)
    used = struct.unpack_from("<I", dib, 32)[0] if hsz >= 36 else 0
    top_down = h < 0
    h = abs(h)
    if mask:
        h //= 2
    ncol = used if used else (1 << bits if bits <= 8 else 0)
    pal = []
    for k in range(ncol):
        b, g, r, _ = struct.unpack_from("<BBBB", dib, hsz + 4 * k)
        pal.append(qRgba(r, g, b, 255))
    off = hsz + 4 * ncol + (12 if comp == 3 and hsz == 40 else 0)
    st = _stride(w, bits)
    img = QImage(w, h, QImage.Format.Format_ARGB32)
    img.fill(TRANSPARENT)
    any_alpha = False
    for y in range(h):
        row = off + (y if top_down else h - 1 - y) * st
        for x in range(w):
            if bits == 32:
                b, g, r, a = struct.unpack_from("<BBBB", dib, row + 4 * x)
                any_alpha |= a != 0
                img.setPixel(x, y, qRgba(r, g, b, a))
            elif bits == 24:
                b, g, r = struct.unpack_from("<BBB", dib, row + 3 * x)
                img.setPixel(x, y, qRgba(r, g, b, 255))
            elif bits == 16:
                v = struct.unpack_from("<H", dib, row + 2 * x)[0]
                img.setPixel(x, y, qRgba(((v >> 10) & 31) * 255 // 31, ((v >> 5) & 31) * 255 // 31, (v & 31) * 255 // 31, 255))
            else:
                byte = dib[row + (x * bits) // 8]
                shift = 8 - bits - (x * bits) % 8
                i = (byte >> shift) & ((1 << bits) - 1)
                img.setPixel(x, y, pal[i] if i < len(pal) else qRgba(0, 0, 0, 255))
    if bits == 32 and not any_alpha:            # (32 bits without alpha: opaque, the mask decides)
        for y in range(h):
            for x in range(w):
                c = img.pixel(x, y)
                img.setPixel(x, y, c | 0xFF000000)
    if mask:
        moff = off + st * h
        ms = _stride(w, 1)
        if moff + ms * h <= len(dib):
            for y in range(h):
                row = moff + (y if top_down else h - 1 - y) * ms
                for x in range(w):
                    if (dib[row + x // 8] >> (7 - x % 8)) & 1 and not (bits == 32 and any_alpha):
                        img.setPixel(x, y, TRANSPARENT)
    return img, bits


def nearest(pal, rgb, cache):
    i = cache.get(rgb)
    if i is None:
        r, g, b = rgb
        i = min(range(len(pal)), key=lambda k: (pal[k][0] - r) ** 2 + (pal[k][1] - g) ** 2 + (pal[k][2] - b) ** 2)
        cache[rgb] = i
    return i


def encode_dib(img, bits, mask=False):
    """QImage -> a packed DIB with bits per pixel; mask: with the AND mask of an icon / a cursor (the transparent
    pixels: 1 in the mask, black in the colours) and the height twice"""
    w, h = img.width(), img.height()
    pal = PALETTES.get(bits, [])
    st = _stride(w, bits)
    xor = bytearray(st * h)
    ms = _stride(w, 1)
    andm = bytearray(ms * h)
    cache = {}
    for y in range(h):
        row = (h - 1 - y) * st
        mrow = (h - 1 - y) * ms
        for x in range(w):
            c = img.pixel(x, y)
            a = qAlpha(c)
            r, g, b = (c >> 16) & 255, (c >> 8) & 255, c & 255
            clear = a < 128
            if clear:
                andm[mrow + x // 8] |= 0x80 >> (x % 8)
            if bits == 32:
                xor[row + 4 * x:row + 4 * x + 4] = bytes((b, g, r, a)) if mask else bytes((b, g, r, 0))
            elif bits == 24:
                xor[row + 3 * x:row + 3 * x + 3] = bytes((0, 0, 0)) if clear and mask else bytes((b, g, r))
            else:
                i = 0 if clear and mask else nearest(pal, (r, g, b), cache)
                xor[row + (x * bits) // 8] |= i << (8 - bits - (x * bits) % 8)
    head = struct.pack("<IiiHHIIiiII", 40, w, h * 2 if mask else h, 1, bits, 0,
                       len(xor) + (len(andm) if mask else 0), 0, 0, 0, 0)
    paltab = b"".join(struct.pack("<BBBB", b, g, r, 0) for r, g, b in pal)
    return head + paltab + bytes(xor) + (bytes(andm) if mask else b"")


def image_entry(kind, w, h, bits, lang, img, hot=(0, 0)):
    """an image of an icon / a cursor as the resource file keeps it: (group entry, data, lang)"""
    dib = encode_dib(img, bits, mask=True)
    if kind == "cursor":
        return ({"w": w, "h": h, "planes": 0, "bits": 0}, struct.pack("<HH", hot[0], hot[1]) + dib, lang)
    return ({"w": w, "h": h * 2, "colors": 16 if bits == 4 else 2 if bits == 1 else 0, "res": 0, "planes": 1, "bits": bits},
            dib, lang)


class Doc:
    """the images being edited: [(QImage, bits, hot spot)] of an icon / a cursor, or one of a bitmap"""

    def __init__(self, item):
        self.kind = item.kind
        self.lang = item.lang
        self.images = []
        if item.kind == "bitmap":
            img, bits = decode_dib(item.data) if len(item.data) >= 40 else (self.blank(32, 32, False), 24)
            self.images.append([img, bits, (0, 0)])
        else:
            for ent, data, lang in item.images:
                hot = (0, 0)
                if item.kind == "cursor":
                    hot = struct.unpack_from("<HH", data, 0)
                    data = data[4:]
                if len(data) < 40:
                    continue
                img, bits = decode_dib(data, mask=True)
                self.images.append([img, bits, hot])

    @staticmethod
    def blank(w, h, clear=True):
        img = QImage(w, h, QImage.Format.Format_ARGB32)
        img.fill(TRANSPARENT if clear else qRgba(255, 255, 255, 255))
        return img

    def store(self, item):
        """the images back into the resource"""
        if self.kind == "bitmap":
            img, bits, _ = self.images[0]
            item.data = encode_dib(img, bits if bits != 32 else 24)
            return
        item.images = [image_entry(self.kind, img.width(), img.height(), bits, self.lang, img, hot)
                       for img, bits, hot in self.images]


# ------------------------------------------------------------------ the window
TOOLS = (("pencil", "Pencil"), ("line", "Line"), ("rect", "Rectangle"), ("frect", "Filled Rectangle"),
         ("ellipse", "Ellipse"), ("fellipse", "Filled Ellipse"), ("fill", "Fill"), ("eraser", "Eraser"),
         ("pick", "Pick Color"), ("hotspot", "Hot Spot"))


def tool_icon(name):
    pm = QPixmap(16, 16)
    pm.fill(Qt.GlobalColor.transparent)
    g = QPainter(pm)
    g.setPen(QPen(QColor(30, 30, 30), 1))
    if name == "pencil":
        g.drawLine(3, 13, 12, 4); g.drawLine(4, 13, 13, 4); g.drawPoint(2, 14)
    elif name == "line":
        g.drawLine(2, 13, 13, 2)
    elif name in ("rect", "frect"):
        if name == "frect":
            g.setBrush(QColor(90, 90, 200))
        g.drawRect(2, 4, 11, 8)
    elif name in ("ellipse", "fellipse"):
        if name == "fellipse":
            g.setBrush(QColor(90, 90, 200))
        g.drawEllipse(2, 3, 11, 10)
    elif name == "fill":
        g.setBrush(QColor(60, 120, 220)); g.drawPolygon([QPoint(3, 7), QPoint(8, 2), QPoint(13, 7), QPoint(8, 12)])
        g.drawLine(13, 8, 13, 13)
    elif name == "eraser":
        g.setBrush(QColor(240, 170, 170)); g.drawRect(3, 6, 10, 6)
    elif name == "pick":
        g.drawLine(3, 13, 10, 6); g.setBrush(QColor(30, 30, 30)); g.drawEllipse(9, 2, 5, 5)
    elif name == "hotspot":
        g.drawLine(8, 1, 8, 15); g.drawLine(1, 8, 15, 8); g.drawEllipse(5, 5, 6, 6)
    g.end()
    return QIcon(pm)


class Canvas(QWidget):
    """the image zoomed, with its grid; the tools on the mouse"""
    changed = pyqtSignal()

    def __init__(self, ed):
        super().__init__()
        self.ed = ed
        self.zoom = 8
        self.start = None
        self.last = None
        self.preview = None
        self.setMouseTracking(True)

    def img(self):
        return self.ed.cur_img()

    def sizeHint(self):
        im = self.img()
        return QSize(im.width() * self.zoom + 1, im.height() * self.zoom + 1) if im is not None else QSize(64, 64)

    def fit(self):
        self.setFixedSize(self.sizeHint())
        self.update()

    def cell(self, pos):
        return QPoint(pos.x() // self.zoom, pos.y() // self.zoom)

    def paintEvent(self, e):
        im = self.preview if self.preview is not None else self.img()
        if im is None:
            return
        g = QPainter(self)
        z = self.zoom
        for y in range(im.height()):            # the checkered screen colour under the transparent pixels
            for x in range(im.width()):
                if ((x + y) & 1) == 0:
                    g.fillRect(x * z, y * z, z, z, QColor(230, 230, 230))
                else:
                    g.fillRect(x * z, y * z, z, z, QColor(200, 200, 200))
        g.drawImage(QRect(0, 0, im.width() * z, im.height() * z), im)
        if z >= 4:
            g.setPen(QColor(160, 160, 160))
            for x in range(im.width() + 1):
                g.drawLine(x * z, 0, x * z, im.height() * z)
            for y in range(im.height() + 1):
                g.drawLine(0, y * z, im.width() * z, y * z)
        if self.ed.doc.kind == "cursor":        # the hot spot
            hx, hy = self.ed.cur_hot()
            g.setPen(QPen(QColor(255, 0, 0), 2))
            g.drawRect(hx * z + 1, hy * z + 1, z - 2, z - 2)

    def _color(self, button):
        return self.ed.right if button == Qt.MouseButton.RightButton else self.ed.left

    def mousePressEvent(self, e):
        im = self.img()
        if im is None:
            return
        p = self.cell(e.position().toPoint())
        if not im.rect().contains(p):
            return
        c = self._color(e.button())
        t = self.ed.tool
        if t == "pick":
            self.ed.set_color(e.button() == Qt.MouseButton.RightButton, QColor.fromRgba(im.pixel(p)))
            return
        if t == "hotspot":
            self.ed.push_undo()
            self.ed.set_hot(p.x(), p.y())
            self.update()
            return
        self.ed.push_undo()
        if t == "fill":
            flood(im, p.x(), p.y(), c.rgba())
            self.changed.emit()
            self.update()
            return
        self.start = (p, c, e.button())
        self.last = p
        if t in ("pencil", "eraser"):
            self._plot(p, p)

    def _plot(self, a, b):
        im = self.img()
        t = self.ed.tool
        c = QColor.fromRgba(self.ed.eraser_rgba()) if t == "eraser" else self.start[1]
        draw_line(im, a, b, c.rgba())
        self.changed.emit()
        self.update()

    def mouseMoveEvent(self, e):
        p = self.cell(e.position().toPoint())
        self.ed.show_pos(p)
        if self.start is None:
            return
        t = self.ed.tool
        if t in ("pencil", "eraser"):
            self._plot(self.last or self.start[0], p)
            self.last = p
        else:
            self.preview = self.img().copy()
            shape(self.preview, t, self.start[0], p, self.start[1].rgba())
            self.update()

    def mouseReleaseEvent(self, e):
        if self.start is None:
            return
        t = self.ed.tool
        p = self.cell(e.position().toPoint())
        if t not in ("pencil", "eraser"):
            shape(self.img(), t, self.start[0], p, self.start[1].rgba())
            self.changed.emit()
        self.start = None
        self.last = None
        self.preview = None
        self.update()


def draw_line(im, a, b, rgba):
    """the pixels of a line (Bresenham), as the pencil sets them: no blending, the alpha as it is"""
    x0, y0, x1, y1 = a.x(), a.y(), b.x(), b.y()
    dx, dy = abs(x1 - x0), -abs(y1 - y0)
    sx, sy = (1 if x0 < x1 else -1), (1 if y0 < y1 else -1)
    err = dx + dy
    while True:
        if 0 <= x0 < im.width() and 0 <= y0 < im.height():
            im.setPixel(x0, y0, rgba)
        if x0 == x1 and y0 == y1:
            break
        e2 = 2 * err
        if e2 >= dy:
            err += dy
            x0 += sx
        if e2 <= dx:
            err += dx
            y0 += sy


def shape(im, tool, a, b, rgba):
    if tool == "line":
        draw_line(im, a, b, rgba)
        return
    r = QRect(a, b).normalized()
    if tool in ("rect", "frect"):
        for x in range(r.left(), r.right() + 1):
            for y in range(r.top(), r.bottom() + 1):
                if tool == "frect" or x in (r.left(), r.right()) or y in (r.top(), r.bottom()):
                    if im.rect().contains(x, y):
                        im.setPixel(x, y, rgba)
        return
    if tool in ("ellipse", "fellipse"):             # the pixels whose centres are inside (filled) or on the border
        cx, cy = (r.left() + r.right()) / 2.0, (r.top() + r.bottom()) / 2.0
        rx, ry = max(0.5, r.width() / 2.0), max(0.5, r.height() / 2.0)
        inside = set()
        for y in range(r.top(), r.bottom() + 1):
            for x in range(r.left(), r.right() + 1):
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                    inside.add((x, y))
        for x, y in inside:
            edge = any((x + dx, y + dy) not in inside for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if (tool == "fellipse" or edge) and im.rect().contains(x, y):
                im.setPixel(x, y, rgba)


def flood(im, x, y, rgba):
    old = im.pixel(x, y)
    if old == rgba:
        return
    q = deque([(x, y)])
    w, h = im.width(), im.height()
    while q:
        x, y = q.popleft()
        if 0 <= x < w and 0 <= y < h and im.pixel(x, y) == old:
            im.setPixel(x, y, rgba)
            q.extend(((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)))


class NewImageDialog(QDialog):
    """New Device Image... (an icon / a cursor) or Size... (a bitmap): the size and the colours"""

    def __init__(self, parent, title, w=32, h=32, bits=4, sizes_only=False, square=True):
        super().__init__(parent)
        self.setWindowTitle(title)
        f = QFormLayout(self)
        self.w = QSpinBox()
        self.h = QSpinBox()
        for s, v in ((self.w, w), (self.h, h)):
            s.setRange(1, 1024 if not square else 256)
            s.setValue(v)
        self.bits = QComboBox()
        for b in (1, 4, 8, 24) + ((32,) if square else ()):
            self.bits.addItem(COLORS[b], b)
        self.bits.setCurrentIndex(max(0, self.bits.findData(bits)))
        f.addRow("&Width:", self.w)
        f.addRow("&Height:", self.h)
        f.addRow("&Colors:", self.bits)
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        bb.accepted.connect(self.accept)
        bb.rejected.connect(self.reject)
        f.addRow(bb)

    def values(self):
        return self.w.value(), self.h.value(), self.bits.currentData()


class ImageEditor(QDialog):
    def __init__(self, parent, item, title=None):
        super().__init__(parent)
        self.item = item
        self.doc = Doc(item)
        if not self.doc.images:                 # a new icon / cursor: one 32x32 image of 16 colours
            self.doc.images.append([Doc.blank(32, 32), 4, (0, 0)])
        self.cur = 0
        self.tool = "pencil"
        self.left, self.right = QColor(0, 0, 0), QColor(255, 255, 255)
        self.undo_stack, self.redo_stack = [], []
        kinds = {"icon": "Icon", "cursor": "Cursor", "bitmap": "Bitmap"}
        self.setWindowTitle(title or "Image Editor - %s %s" % (kinds[item.kind], item.name))
        lay = QVBoxLayout(self)
        tb = QToolBar()
        self.tool_acts = {}
        grp = QActionGroup(self)
        for key, text in TOOLS:
            if key == "hotspot" and item.kind != "cursor":
                continue
            a = tb.addAction(tool_icon(key), text)
            a.setToolTip(text)
            a.setCheckable(True)
            grp.addAction(a)
            a.triggered.connect(lambda checked=False, k=key: self.set_tool(k))
            self.tool_acts[key] = a
        self.tool_acts["pencil"].setChecked(True)
        tb.addSeparator()
        self.a_undo = tb.addAction("Undo", self.undo)
        self.a_redo = tb.addAction("Redo", self.redo)
        lay.addWidget(tb)
        mid = QHBoxLayout()
        side = QVBoxLayout()
        self.formats = QListWidget()
        self.formats.setMaximumWidth(170)
        self.formats.currentRowChanged.connect(self.pick_image)
        side.addWidget(QLabel("Device Images:" if item.kind != "bitmap" else "Image:"))
        side.addWidget(self.formats)
        if item.kind != "bitmap":
            b_new = QPushButton("&New Device Image...")
            b_del = QPushButton("&Delete Device Image")
            b_new.clicked.connect(self.new_image)
            b_del.clicked.connect(self.delete_image)
            side.addWidget(b_new)
            side.addWidget(b_del)
        else:
            b_size = QPushButton("&Size...")
            b_size.clicked.connect(self.resize_bitmap)
            side.addWidget(b_size)
        self.actual = QLabel()
        self.actual.setFrameShape(QFrame.Shape.Box)
        self.actual.setMinimumSize(64, 64)
        self.actual.setAlignment(Qt.AlignmentFlag.AlignCenter)
        side.addWidget(QLabel("Actual size:"))
        side.addWidget(self.actual)
        side.addStretch()
        mid.addLayout(side)
        self.canvas = Canvas(self)
        self.canvas.changed.connect(self.refresh_actual)
        sc = QScrollArea()
        sc.setWidget(self.canvas)
        sc.setAlignment(Qt.AlignmentFlag.AlignCenter)
        mid.addWidget(sc, 1)
        lay.addLayout(mid, 1)
        lay.addLayout(self._palette())
        self.pos = QLabel("")
        lay.addWidget(self.pos)
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        bb.accepted.connect(self.ok)
        bb.rejected.connect(self.reject)
        lay.addWidget(bb)
        self.fill_formats()
        self.resize(720, 560)

    # ---- the palette
    def _palette(self):
        row = QHBoxLayout()
        self.sw_left = QLabel()
        self.sw_right = QLabel()
        for s in (self.sw_left, self.sw_right):
            s.setFixedSize(26, 26)
            s.setFrameShape(QFrame.Shape.Box)
        box = QVBoxLayout()
        box.addWidget(self.sw_left)
        box.addWidget(self.sw_right)
        row.addLayout(box)
        grid = QGridLayout()
        grid.setSpacing(1)
        cols = list(VGA16)
        for k, (r, g, b) in enumerate(cols):
            btn = QPushButton()
            btn.setFixedSize(18, 18)
            btn.setStyleSheet("background: rgb(%d,%d,%d); border: 1px solid #555;" % (r, g, b))
            btn.setToolTip("Left: the left button's colour; right: the right button's")
            btn.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
            btn.clicked.connect(lambda checked=False, c=QColor(r, g, b): self.set_color(False, c))
            btn.customContextMenuRequested.connect(lambda pos, c=QColor(r, g, b): self.set_color(True, c))
            grid.addWidget(btn, k % 2, k // 2)
        row.addLayout(grid)
        if self.item.kind != "bitmap":
            scr = QPushButton("Screen")
            scr.setToolTip("Transparent: the screen shows through (the AND mask)")
            scr.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
            scr.clicked.connect(lambda: self.set_color(False, QColor.fromRgba(TRANSPARENT)))
            scr.customContextMenuRequested.connect(lambda pos: self.set_color(True, QColor.fromRgba(TRANSPARENT)))
            row.addWidget(scr)
        more = QPushButton("Other Color...")
        more.clicked.connect(self.other_color)
        row.addWidget(more)
        row.addStretch()
        self.paint_swatches()
        return row

    def paint_swatches(self):
        for s, c in ((self.sw_left, self.left), (self.sw_right, self.right)):
            pm = QPixmap(24, 24)
            pm.fill(QColor(220, 220, 220) if c.alpha() < 128 else c)
            if c.alpha() < 128:
                g = QPainter(pm)
                g.setPen(QColor(150, 0, 0))
                g.drawLine(0, 0, 23, 23)
                g.end()
            s.setPixmap(pm)

    def set_color(self, right, c):
        if right:
            self.right = QColor(c)
        else:
            self.left = QColor(c)
        self.paint_swatches()

    def other_color(self):
        c = QColorDialog.getColor(self.left, self, "Other Color")
        if c.isValid():
            self.set_color(False, c)

    def eraser_rgba(self):
        return TRANSPARENT if self.doc.kind != "bitmap" else self.right.rgba()

    # ---- the images
    def cur_img(self):
        return self.doc.images[self.cur][0] if self.doc.images else None

    def cur_hot(self):
        return self.doc.images[self.cur][2]

    def set_hot(self, x, y):
        self.doc.images[self.cur][2] = (x, y)

    def fill_formats(self):
        self.formats.blockSignals(True)
        self.formats.clear()
        for img, bits, _ in self.doc.images:
            self.formats.addItem(format_name(img.width(), img.height(), bits))
        self.formats.blockSignals(False)
        self.formats.setCurrentRow(min(self.cur, self.formats.count() - 1))
        self.pick_image(self.formats.currentRow())

    def pick_image(self, row):
        if 0 <= row < len(self.doc.images):
            self.cur = row
            im = self.cur_img()
            self.canvas.zoom = max(2, min(16, 384 // max(im.width(), im.height())))
            self.canvas.fit()
            self.refresh_actual()

    def refresh_actual(self):
        im = self.cur_img()
        if im is not None:
            self.actual.setPixmap(QPixmap.fromImage(im))

    def new_image(self):
        d = NewImageDialog(self, "New Device Image")
        if d.exec() != QDialog.DialogCode.Accepted:
            return
        w, h, bits = d.values()
        for img, b, _ in self.doc.images:
            if img.width() == w and img.height() == h and b == bits:
                QMessageBox.information(self, "Image Editor", "There is already a device image of that size and colours.")
                return
        self.push_undo(all_images=True)
        src = self.cur_img()
        img = src.scaled(w, h, Qt.AspectRatioMode.IgnoreAspectRatio, Qt.TransformationMode.FastTransformation) \
            if src is not None else Doc.blank(w, h)
        self.doc.images.append([img, bits, (0, 0)])
        self.cur = len(self.doc.images) - 1
        self.fill_formats()

    def delete_image(self):
        if len(self.doc.images) <= 1:
            QMessageBox.information(self, "Image Editor", "An icon or a cursor needs at least one device image.")
            return
        self.push_undo(all_images=True)
        del self.doc.images[self.cur]
        self.cur = max(0, self.cur - 1)
        self.fill_formats()

    def resize_bitmap(self):
        img, bits, hot = self.doc.images[0]
        d = NewImageDialog(self, "Size", img.width(), img.height(), bits, square=False)
        if d.exec() != QDialog.DialogCode.Accepted:
            return
        w, h, bits = d.values()
        self.push_undo(all_images=True)
        new = Doc.blank(w, h, clear=False)
        g = QPainter(new)
        g.drawImage(0, 0, img)
        g.end()
        self.doc.images[0] = [new, bits, hot]
        self.fill_formats()

    # ---- the tools
    def set_tool(self, key):
        self.tool = key
        if key in self.tool_acts:
            self.tool_acts[key].setChecked(True)

    def show_pos(self, p):
        im = self.cur_img()
        if im is not None and im.rect().contains(p):
            self.pos.setText("%d, %d" % (p.x(), p.y()))

    def push_undo(self, all_images=False):
        self.undo_stack.append(([(i.copy(), b, h) for i, b, h in self.doc.images], self.cur))
        del self.undo_stack[:-50]
        self.redo_stack.clear()

    def _restore(self, state):
        self.doc.images = [[i.copy(), b, h] for i, b, h in state[0]]
        self.cur = min(state[1], len(self.doc.images) - 1)
        self.fill_formats()
        self.canvas.update()

    def undo(self):
        if not self.undo_stack:
            return
        self.redo_stack.append(([(i.copy(), b, h) for i, b, h in self.doc.images], self.cur))
        self._restore(self.undo_stack.pop())

    def redo(self):
        if not self.redo_stack:
            return
        self.undo_stack.append(([(i.copy(), b, h) for i, b, h in self.doc.images], self.cur))
        self._restore(self.redo_stack.pop())

    def ok(self):
        self.doc.store(self.item)
        self.accept()
