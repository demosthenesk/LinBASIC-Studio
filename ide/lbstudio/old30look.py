"""The old controls of the VB6 CD at design time (phase 30): THREED32 (SSCheck, SSOption, SSCommand, SSRibbon, SSFrame,
SSPanel), GAUGE32, SPIN32, KEYSTA32, ANIBTN32, GRID32, MSOUTL32, GRAPH32 - drawn as the .ocx draws itself in the VB6
designer (VB6 oracle DEV-30 d2_designer.png, i_threed), from the properties of the .frm."""
from PyQt6.QtCore import QPointF, QRect, QRectF, Qt
from PyQt6.QtGui import QColor, QPen, QPolygonF

TYPES = {"SSCheck", "SSOption", "SSCommand", "SSRibbon", "SSFrame", "SSPanel", "Gauge", "SpinButton", "MhState",
         "AniPushButton", "Grid", "Outline", "Graph"}


def _num(c, name, d):
    try:
        return int(float(str(c.get(name, d)).split()[0]))
    except (TypeError, ValueError, IndexError):
        return d


def _true(c, name, d):
    v = c.get(name)
    return d if v is None else str(v).strip().split()[0] not in ("0", "False")


def _bevel(p, r, width, raised, light, dark):
    r = QRect(r)
    for _ in range(max(0, width)):
        if r.width() < 2 or r.height() < 2:
            break
        p.setPen(light if raised else dark)
        p.drawLine(r.topLeft(), r.topRight()); p.drawLine(r.topLeft(), r.bottomLeft())
        p.setPen(dark if raised else light)
        p.drawLine(r.bottomLeft(), r.bottomRight()); p.drawLine(r.topRight(), r.bottomRight())
        r.adjust(1, 1, -1, -1)


def paint(p, k, c, r, vb_color, fm):
    """draw the control c of type k in the rectangle r (its whole widget, right / bottom included)"""
    light, dark, black = QColor("#FFFFFF"), QColor("#A0A0A0"), QColor("#696969")
    face = vb_color(c.get("BackColor"), 0x8000000F)
    fore = vb_color(c.get("ForeColor"), 0x80000012)
    en = True                                   # (the designer draws them enabled: DEV-30 d2_designer.png)
    cap = str(c.get("Caption", c.name if k not in ("SSRibbon", "Gauge", "SpinButton", "MhState", "Grid", "Outline", "Graph")
                    else ""))
    tf = Qt.TextFlag.TextShowMnemonic
    A = Qt.AlignmentFlag
    if not en:
        fore = dark
    if k in ("SSCheck", "SSOption"):
        left = _num(c, "Alignment", 0) == 1
        box = 13
        b = QRect(r.width() - box if left else 0, (r.height() - box) // 2, box, box)
        if k == "SSCheck":
            p.fillRect(b, light)
            _bevel(p, b, 2, False, light, dark)
            if _true(c, "Value", False):
                p.setPen(QPen(fore, 2))
                p.drawLine(b.left() + 4, b.top() + 4, b.right() - 3, b.bottom() - 3)
                p.drawLine(b.left() + 4, b.bottom() - 3, b.right() - 3, b.top() + 4)
        else:
            p.setRenderHint(p.RenderHint.Antialiasing, True)
            p.setPen(dark); p.setBrush(light); p.drawEllipse(b.adjusted(0, 0, -1, -1)); p.setBrush(Qt.BrushStyle.NoBrush)
            if _true(c, "Value", False):
                p.setPen(Qt.PenStyle.NoPen); p.setBrush(fore); p.drawEllipse(QRectF(b).center(), 2, 2)
                p.setBrush(Qt.BrushStyle.NoBrush)
            p.setRenderHint(p.RenderHint.Antialiasing, False)
        t = QRect(0, 0, r.width() - box - 6, r.height()) if left else QRect(box + 6, 0, r.width() - box - 6, r.height())
        p.setPen(fore)
        p.drawText(t, tf | A.AlignVCenter | (A.AlignRight if left else A.AlignLeft), cap)
    elif k in ("SSCommand", "SSRibbon", "AniPushButton"):
        p.fillRect(r, face)
        b = QRect(r)
        if k != "AniPushButton" and _true(c, "Outline", True):
            p.setPen(black); p.drawRect(b.adjusted(0, 0, -1, -1)); b.adjust(1, 1, -1, -1)
        if k == "AniPushButton":
            if _num(c, "BorderStyle", 0):
                p.setPen(black); p.drawRect(b.adjusted(0, 0, -1, -1))
        else:
            down = k == "SSRibbon" and _true(c, "Value", False)
            _bevel(p, b, _num(c, "BevelWidth", 2), not down, light, dark)
        if cap:
            p.setPen(fore)
            p.drawText(r, tf | A.AlignCenter, cap)
    elif k == "SSFrame":
        th = fm.height()
        y = th // 2
        fr = QRect(0, y, r.width() - 1, r.height() - y - 1)
        sc = black if _num(c, "ShadowColor", 0) else dark
        raised = _num(c, "ShadowStyle", 0) == 1
        p.setPen(light if raised else sc); p.drawRect(fr)
        p.setPen(sc if raised else light); p.drawRect(fr.translated(1, 1).adjusted(0, 0, -1, -1))
        if cap:
            tw = fm.horizontalAdvance(cap.replace("&", "")) + 4
            al = _num(c, "Alignment", 0)
            x = r.width() - 8 - tw if al == 1 else (r.width() - tw) // 2 if al == 2 else 8
            p.fillRect(QRect(x, 0, tw, th), vb_color(None, 0x8000000F))
            p.setPen(fore); p.drawText(QRect(x, 0, tw, th), tf | A.AlignCenter, cap)
    elif k == "SSPanel":
        p.fillRect(r, face)
        b = QRect(r)
        if _true(c, "Outline", False):
            p.setPen(black); p.drawRect(b.adjusted(0, 0, -1, -1)); b.adjust(1, 1, -1, -1)
        bw, outer, inner = _num(c, "BevelWidth", 1), _num(c, "BevelOuter", 2), _num(c, "BevelInner", 0)
        if outer:
            _bevel(p, b, bw, outer == 2, light, dark); b.adjust(bw, bw, -bw, -bw)
        if inner:
            w = _num(c, "BorderWidth", 3)
            b.adjust(w, w, -w, -w); _bevel(p, b, bw, inner == 2, light, dark); b.adjust(bw, bw, -bw, -bw)
        ft, pc = _num(c, "FloodType", 0), max(0, min(100, _num(c, "FloodPercent", 0)))
        if ft:
            fc = vb_color(c.get("FloodColor"), 0xFF0000)
            if ft == 5:
                d = min(b.width(), b.height()) * pc // 100
                e = QRect(0, 0, d, d); e.moveCenter(b.center())
                p.setPen(Qt.PenStyle.NoPen); p.setBrush(fc); p.drawEllipse(e); p.setBrush(Qt.BrushStyle.NoBrush)
            else:
                f = QRect(b)
                if ft == 1: f.setWidth(b.width() * pc // 100)
                elif ft == 2: f.setLeft(b.right() + 1 - b.width() * pc // 100)
                elif ft == 3: f.setHeight(b.height() * pc // 100)
                else: f.setTop(b.bottom() + 1 - b.height() * pc // 100)
                p.fillRect(f, fc)
            if _true(c, "FloodShowPct", True):
                p.setPen(fore); p.drawText(b, A.AlignCenter, f"{pc}%")
        elif cap:
            al = (A.AlignLeft | A.AlignTop, A.AlignLeft | A.AlignVCenter, A.AlignLeft | A.AlignBottom,
                  A.AlignRight | A.AlignTop, A.AlignRight | A.AlignVCenter, A.AlignRight | A.AlignBottom,
                  A.AlignHCenter | A.AlignTop, A.AlignHCenter | A.AlignVCenter, A.AlignHCenter | A.AlignBottom)
            p.setPen(fore); p.drawText(b.adjusted(2, 1, -2, -1), tf | al[max(0, min(8, _num(c, "Alignment", 7)))], cap)
    elif k == "Gauge":
        p.fillRect(r, face)
        it, il, ir, ib = (_num(c, n, 5) for n in ("InnerTop", "InnerLeft", "InnerRight", "InnerBottom"))
        b = r.adjusted(il, it, -ir, -ib)
        mn, mx, v, st = _num(c, "Min", 0), _num(c, "Max", 100), _num(c, "Value", 0), _num(c, "Style", 0)
        f = (v - mn) / (mx - mn) if mx > mn else 0
        if st == 0:
            p.fillRect(QRect(b.left(), b.top(), round(b.width() * f), b.height()), fore)
        elif st == 1:
            h = round(b.height() * f)
            p.fillRect(QRect(b.left(), b.bottom() + 1 - h, b.width(), h), fore)
    elif k == "SpinButton":
        p.fillRect(r, face)
        horiz = _num(c, "SpinOrientation", 0) == 1
        halves = (QRect(0, 0, r.width() // 2, r.height()), QRect(r.width() // 2, 0, r.width() - r.width() // 2, r.height())) \
            if horiz else (QRect(0, 0, r.width(), r.height() // 2), QRect(0, r.height() // 2, r.width(), r.height() - r.height() // 2))
        for i, q in enumerate(halves):
            _bevel(p, q.adjusted(0, 0, -1, -1), max(1, _num(c, "TdThickness", 0)), True, light, dark)
            cc, s = QRectF(q).center(), max(2.0, min(q.width(), q.height()) / 4)
            if horiz:
                tri = [QPointF(cc.x() + (s / 2 if i == 0 else -s / 2), cc.y() - s), QPointF(cc.x() + (s / 2 if i == 0 else -s / 2), cc.y() + s),
                       QPointF(cc.x() + (-s / 2 if i == 0 else s / 2), cc.y())]
            else:
                tri = [QPointF(cc.x() - s, cc.y() + (s / 2 if i == 0 else -s / 2)), QPointF(cc.x() + s, cc.y() + (s / 2 if i == 0 else -s / 2)),
                       QPointF(cc.x(), cc.y() + (-s / 2 if i == 0 else s / 2))]
            p.setPen(Qt.PenStyle.NoPen); p.setBrush(fore); p.drawPolygon(QPolygonF(tri)); p.setBrush(Qt.BrushStyle.NoBrush)
    elif k == "MhState":
        p.fillRect(r, face)
        _bevel(p, r, 1, True, light, dark)
        p.setPen(fore)
        p.drawText(r, A.AlignCenter, ("Caps", "Num", "Ins", "Scrl")[max(0, min(3, _num(c, "Style", 0)))])
    elif k == "Grid":
        p.fillRect(r, vb_color(c.get("BackColor"), 0x80000005))
        rows, cols = max(1, _num(c, "Rows", 2)), max(1, _num(c, "Cols", 2))
        fr, fc = _num(c, "FixedRows", 1), _num(c, "FixedCols", 1)
        rh, cw = fm.height() + 3, 64
        for j in range(cols):
            for i in range(rows):
                q = QRect(j * cw, i * rh, cw, rh)
                if i < fr or j < fc:
                    p.fillRect(q, QColor("#F0F0F0"))
                if _true(c, "GridLines", True):
                    p.setPen(dark); p.drawRect(q)
        if _num(c, "BorderStyle", 1):
            p.setPen(black); p.drawRect(r)
    elif k == "Outline":                        # the sample items VB6 shows: Closed, Open, Leaf
        p.fillRect(r, face)
        h = fm.height() + 1
        p.fillRect(QRect(2, 2, r.width() - 4, h), QColor("#3399FF"))
        for i, (ind, name) in enumerate(((0, "Closed"), (1, "Open"), (2, "Leaf"))):
            p.setPen(QColor("#FFFFFF") if i == 0 else fore)
            p.drawText(QRect(4 + ind * 14 + 16, 2 + i * h, r.width(), h), A.AlignVCenter | A.AlignLeft, name)
            p.setPen(dark); p.drawRect(QRect(4 + ind * 14 + 2, 4 + i * h, 10, h - 5))
        if _num(c, "BorderStyle", 1):
            p.setPen(black); p.drawRect(r)
    elif k == "Graph":
        p.fillRect(r, QColor("#FFFFFF"))
        p.setPen(black); p.drawRect(r)
        pa = r.adjusted(8, 8, -8, -8)
        vals = (40, 65, 30, 80, 55)
        bw = pa.width() / len(vals)
        for i, v in enumerate(vals):
            h = round(pa.height() * v / 100)
            p.fillRect(QRect(round(pa.left() + i * bw + 2), pa.bottom() - h, max(1, round(bw) - 4), h), QColor(0, 0, 0))
