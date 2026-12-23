"""ActiveX controls of COM in the designer (Phase 15.4): the control itself, through runtime/win32/lbaxhost.exe
(runtime/lbaxhost.c: the forms runtime makes the control in a window nobody sees, as the program will).

Phase 62 (the Windows IDE): pages() - the control's own property pages (OleCreatePropertyFrame) and what it saves after
them; a control that saves a stream (no property bag) gets its OleObjectBlob of the .frx; ole_new() / ole_edit() /
ole_draw() - the OLE container control: Insert Object, editing in the server, its picture. On Linux (no Wine set up)
none of this runs: the designer keeps the box and saves the .frx data it read unchanged.

  save(): what a new control saves (IPersistPropertyBag::Save): the properties VB6's designer writes into the .frm,
          in the control's order, its fonts as BeginProperty blocks;
  draw(): its picture with the properties it has now (OleDraw), for the box of the designer; made in the background
          (QProcess) and kept by its properties, so a form opens at once and the pictures come as they are made.

On Windows the helper runs as it is. On Linux (Phase 62) it does not run: the designer keeps the box with the name of
the control; LBSTUDIO_AX_WINE=1 runs it through Wine as before (the Wine of Tools > Options, else WINEPREFIX or
~/.wine: where reflibs finds the type libraries of the registry; lbvc/wine.py), when Wine is there. Without it (or
when the control is not registered there) the designer keeps the box with the name of the control, and a new control gets only the Extender's properties (the
program then makes it with InitNew)."""
import hashlib
import os
import shutil
import subprocess
import tempfile

from . import paths

_FAILED = set()                                 # CLSIDs the helper could not make (not asked again)
_CACHE = {}                                     # key of (CLSID, properties, size) -> QImage
_PENDING = {}                                   # key -> [callbacks], while its QProcess runs
_PROCS = []


def helper():
    """lbaxhost.exe of the runtime: win32 (the .ocx of VB6 are 32-bit), or None"""
    for t in ("win32", "win64"):
        p = os.path.join(os.environ.get("LBVC_RUNTIME") or paths.RUNTIME, t, "lbaxhost.exe")
        if os.path.exists(p):
            return p
    return None


def available():
    if os.environ.get("LBSTUDIO_NO_AX"):        # (the tests of the IDE: no Wine)
        return False
    if os.name != "nt" and os.environ.get("LBSTUDIO_AX_WINE") != "1":
        return False                            # (Phase 62: on Linux the designer keeps the box of a control of another
                                                # .ocx and of an OLE object - no Wine; LBSTUDIO_AX_WINE=1: the picture
                                                # through Wine, as before 2.2)
    return helper() is not None and (os.name == "nt" or shutil.which(_wine().program()) is not None)


def _wine():
    from lbvc import wine
    return wine


def _cmd(args):
    exe = helper()
    return ([exe] if os.name == "nt" else [_wine().program(), exe]) + list(args)


def _env():
    if os.name == "nt":
        return dict(os.environ)
    return _wine().env()


def typed_items(ctl):
    """the properties of a control as the compiler gives them to the runtime ("name", "typed value")"""
    from lbvc.project.source import Property, PropertyBlock
    out = []

    def val(v):
        if isinstance(v, bool):
            return "n-1" if v else "n0"
        if isinstance(v, int):
            return f"n{v}"
        if isinstance(v, float):
            return "n" + repr(v)
        if isinstance(v, str):
            return "s" + v.replace("\t", " ").replace("\r", " ").replace("\n", " ")
        return None

    def walk(items, prefix):
        for it in items:
            if isinstance(it, PropertyBlock):
                if it.guid:
                    g = it.guid.strip()
                    out.append((prefix + it.name, "c" + (g if g.startswith("{") else "{" + g + "}").upper()))
                walk(it.items, prefix + it.name + ".")
            elif isinstance(it, Property):
                t = val(it.value)
                if t is not None:
                    out.append((prefix + it.name, t))
    walk(ctl.items, "")
    return out


def _winpath(p):
    """a file of this computer as the helper sees it (Wine: drive Z: is /)"""
    return p if os.name == "nt" else "Z:" + p.replace("/", "\\")


def _props_file(items):
    fd, path = tempfile.mkstemp(prefix="lbax", suffix=".txt")
    with os.fdopen(fd, "w", encoding="utf-8") as f:
        for k, v in items:
            f.write(f"{k}\t{v}\n")
    return path


def ambient(name="", back=0x8000000F, fore=0x80000012):
    """the ambient properties VB6's designer gives a control (lbaxhost: LBAX_AMBIENT): its name (DisplayName: what
    ButtonPlus shows as its caption) and the BackColor / ForeColor of its form (UserMode is False there)"""
    def sgn(v):
        v = int(v) & 0xFFFFFFFF
        return v - 0x100000000 if v & 0x80000000 else v
    return f"{name}\t{sgn(back)}\t{sgn(fore)}"


def save(clsid, w_px, h_px, items=(), amb=None):
    """(extent (w, h) twips or None, invisible, [(name, typed value)]) of a new control, or None"""
    if not available() or clsid in _FAILED:
        return None
    pf = _props_file(items)
    env = _env()
    if amb:
        env["LBAX_AMBIENT"] = amb
    try:
        r = subprocess.run(_cmd(["save", clsid, _winpath(pf), str(max(1, w_px)), str(max(1, h_px))]), capture_output=True,
                           text=True, timeout=90, env=env,
                           **({"creationflags": 0x08000000} if os.name == "nt" else {}))
    except (OSError, subprocess.TimeoutExpired):
        return None
    finally:
        os.unlink(pf)
    if r.returncode not in (0, 3):
        _FAILED.add(clsid)
        return None
    extent, invisible, out = None, False, []
    for line in r.stdout.splitlines():
        k, _, v = line.partition("\t")
        if k == "extent":
            a, _, b = v.partition("\t")
            try:
                extent = (int(float(a)), int(float(b)))
            except ValueError:
                pass
        elif k == "invisible":
            invisible = v.strip() == "1"
        elif k and v:
            out.append((k, v))
    return extent, invisible, out


def _run_modal(args, env=None):
    """lbaxhost with a window of its own (a dialog, a server): the IDE keeps painting while it waits; (code, stdout)"""
    from PyQt6.QtCore import QEventLoop, QProcess, QProcessEnvironment
    proc = QProcess()
    penv = QProcessEnvironment.systemEnvironment()
    for k, v in (env or {}).items():
        penv.insert(k, v)
    for k, v in _env().items():
        if k in ("WINEDEBUG", "WINEPREFIX"):
            penv.insert(k, v)
    proc.setProcessEnvironment(penv)
    loop = QEventLoop()
    proc.finished.connect(lambda *a: loop.quit())
    cmd = _cmd(args)
    proc.start(cmd[0], cmd[1:])
    if not proc.waitForStarted(30000):
        return None, ""
    loop.exec()
    return proc.exitCode(), bytes(proc.readAllStandardOutput()).decode("utf-8", "replace")


def _parse_saved(text):
    extent, invisible, out = None, False, []
    for line in text.splitlines():
        k, _, v = line.partition("\t")
        if k == "extent":
            a, _, b = v.partition("\t")
            try:
                extent = (int(float(a)), int(float(b)))
            except ValueError:
                pass
        elif k == "invisible":
            invisible = v.strip() == "1"
        elif k and v:
            out.append((k, v))
    return extent, invisible, out


def pages(clsid, w_px, h_px, items=(), amb=None, caption=""):
    """Phase 62: the property pages of a control of COM, as VB6's designer shows them (Windows: OleCreatePropertyFrame
    in lbaxhost); then what the control saves: (extent, invisible, [(name, typed value)]), or None when it has no
    pages (VB6: Properties shows "None") or cannot be made"""
    if not available() or clsid in _FAILED:
        return None
    pf = _props_file(items)
    env = {"LBAX_CAPTION": caption}
    if amb:
        env["LBAX_AMBIENT"] = amb
    try:
        code, text = _run_modal(["pages", clsid, _winpath(pf), str(max(1, w_px)), str(max(1, h_px))], env)
    finally:
        os.unlink(pf)
    if code not in (0, 3):
        return None
    return _parse_saved(text)


def replace_saved(ctl, saved, kinds):
    """the control's own properties (not the Extender's) as it saved them after its pages"""
    from lbvc.project.source import Property, PropertyBlock
    from . import vbprops as V
    ext = {str(getattr(n, "name", n)).lower() for n in getattr(V, "_OCX_EXT", ())} | {"name", "left", "top", "width", "height", "tabindex",
                                                              "tabstop", "visible", "tag", "tooltiptext", "index",
                                                              "helpcontextid", "whatsthishelpid", "dragmode", "dragicon",
                                                              "causesvalidation", "datafield", "datasource",
                                                              "datamember"}
    keep = [it for it in ctl.items if isinstance(it, Property) and it.name.lower() in ext]
    gone = [it for it in ctl.items if it not in keep]
    for it in gone:
        ctl.items.remove(it)
    ctl.order[:] = [(k, it) for k, it in ctl.order if it not in gone]
    apply_saved(ctl, saved, kinds)


def ole_new(w_px, h_px, typeallowed=2, sizemode=0):
    """Phase 62: the Insert Object dialog of an OLE container control (Windows), as VB6's designer shows it when the
    control is drawn: (blob bytes of the .frx, {"class", "type", "display", "extent"}, QImage or None), or None (Cancel,
    no Windows)"""
    if not available():
        return None
    fd, frx = tempfile.mkstemp(prefix="lbole", suffix=".frx")
    os.close(fd)
    bmp = frx[:-4] + ".bmp"
    try:
        code, text = _run_modal(["olenew", _winpath(frx), _winpath(bmp), str(max(1, w_px)), str(max(1, h_px)),
                                 str(typeallowed), str(sizemode)])
        return _ole_result(code, text, frx, bmp)
    finally:
        for p in (frx, bmp):
            try:
                os.unlink(p)
            except OSError:
                pass


def _ole_result(code, text, frx, bmp):
    if code not in (0, 3) or not os.path.exists(frx) or os.path.getsize(frx) < 30:
        return None
    from PyQt6.QtGui import QImage
    info = {}
    for line in text.splitlines():
        k, _, v = line.partition("\t")
        info[k] = v
    img = QImage(bmp) if os.path.exists(bmp) else None
    with open(frx, "rb") as f:
        blob = f.read()
    return blob, info, (img if img is not None and not img.isNull() else None)


def ole_edit(blob, w_px, h_px, verb=-2, sizemode=0, display=0):
    """Phase 62: the object of an OLE container edited in its server (the designer's Edit / Open); its new blob, info and
    picture when the server closes, or None"""
    if not available() or not blob:
        return None
    fd, src = tempfile.mkstemp(prefix="lbole", suffix=".frx")
    with os.fdopen(fd, "wb") as f:
        f.write(blob)
    out = src[:-4] + "-new.frx"
    bmp = src[:-4] + ".bmp"
    try:
        code, text = _run_modal(["oleedit", _winpath(src), _winpath(out), _winpath(bmp), str(max(1, w_px)),
                                 str(max(1, h_px)), str(verb), str(sizemode), str(display)])
        return _ole_result(code, text, out, bmp)
    finally:
        for p in (src, out, bmp):
            try:
                os.unlink(p)
            except OSError:
                pass


_OLE_CACHE = {}


def ole_draw(blob, w_px, h_px, sizemode=0, display=0):
    """Phase 62: the picture of the object of an OLE container (its blob of the .frx), or None"""
    if not available() or not blob or w_px < 2 or h_px < 2:
        return None
    key = hashlib.sha1(blob + repr((w_px, h_px, sizemode, display)).encode()).hexdigest()
    if key in _OLE_CACHE:
        return _OLE_CACHE[key]
    fd, src = tempfile.mkstemp(prefix="lbole", suffix=".frx")
    with os.fdopen(fd, "wb") as f:
        f.write(blob)
    bmp = src[:-4] + ".bmp"
    try:
        r = subprocess.run(_cmd(["oledraw", _winpath(src), _winpath(bmp), str(w_px), str(h_px), str(sizemode),
                                 str(display)]), capture_output=True, timeout=90, env=_env(),
                           **({"creationflags": 0x08000000} if os.name == "nt" else {}))
        from PyQt6.QtGui import QImage
        img = QImage(bmp) if r.returncode == 0 and os.path.exists(bmp) else None
        img = img if img is not None and not img.isNull() else None
    except (OSError, subprocess.TimeoutExpired):
        img = None
    finally:
        for p in (src, bmp):
            try:
                os.unlink(p)
            except OSError:
                pass
    _OLE_CACHE[key] = img
    return img


def apply_saved(ctl, saved, kinds):
    """the properties a control saved into its .frm items (after the Extender's, in its order; a "c" entry and the
    "Name.X" after it: BeginProperty Name {CLSID}); kinds: name -> kind of the Properties window (bool ...)"""
    from lbvc.project.source import Property, PropertyBlock
    from .designer import append_prop
    blocks = {}
    for name, tv in saved:
        tag, body = tv[0], tv[1:]
        if tag == "c":
            blk = PropertyBlock(name, body)
            blocks[name.lower()] = blk
            ctl.items.append(blk)
            pos = next((i for i, (k, _) in enumerate(ctl.order) if k == "c"), len(ctl.order))
            ctl.order.insert(pos, ("p", blk))
            continue
        if tag == "n":
            try:
                v = int(body)
            except ValueError:
                v = float(body)
        elif tag == "s":
            v = body
        elif tag == "b" and name.lower() == "oleobjectblob":   # (Phase 62) a control that saves a stream: the .frx
            from lbvc.project.frx import FrxData                 # record as VB6 writes it (its length, the stream)
            try:
                append_prop(ctl, name, FrxData("raw", bytes.fromhex(body)))
            except ValueError:
                pass
            continue
        else:
            continue                            # bytes of the .frx: the control's default then
        head, _, rest = name.partition(".")
        if rest and head.lower() in blocks:
            if rest in ("Underline", "Italic", "Strikethrough") and isinstance(v, int):
                v = bool(v)
            blocks[head.lower()].items.append(Property(rest, v))
            continue
        if kinds.get(name.lower()) == "bool" and isinstance(v, int):
            v = bool(v)
        append_prop(ctl, name, v)
    for blk in blocks.values():                 # an object that saved nothing (Wine's StdFont): not written
        if not blk.items:
            ctl.items.remove(blk)
            ctl.order[:] = [(k, it) for k, it in ctl.order if it is not blk]


def draw(clsid, items, w_px, h_px, done, amb=None):
    """its picture (QImage) to done(image), now from what was made before, or when its helper has finished;
    done(None) when it cannot be drawn"""
    from PyQt6.QtCore import QProcess
    from PyQt6.QtGui import QImage
    if not available() or clsid in _FAILED or w_px < 2 or h_px < 2:
        done(None)
        return
    key = hashlib.sha1(repr((clsid, list(items), w_px, h_px, amb)).encode("utf-8")).hexdigest()
    if key in _CACHE:
        done(_CACHE[key])
        return
    if key in _PENDING:
        _PENDING[key].append(done)
        return
    _PENDING[key] = [done]
    pf = _props_file(items)
    out = os.path.join(tempfile.gettempdir(), f"lbax-{key}.bmp")
    from PyQt6.QtCore import QProcessEnvironment
    proc = QProcess()
    env = QProcessEnvironment.systemEnvironment()
    for k, v in _env().items():
        if k in ("WINEDEBUG", "WINEPREFIX"):
            env.insert(k, v)
    if amb:
        env.insert("LBAX_AMBIENT", amb)
    proc.setProcessEnvironment(env)
    cmd = _cmd(["draw", clsid, _winpath(pf), str(w_px), str(h_px), _winpath(out)])

    def finished(code, _status=None):
        if os.environ.get("LBSTUDIO_DEBUG"):
            print("axhost: draw", clsid, w_px, h_px, "->", code, os.path.exists(out), len(_PENDING.get(key, [])))
        img = None
        if code == 0 and os.path.exists(out):
            img = QImage(out)
            if img.isNull():
                img = None
        elif code not in (0, 3):
            _FAILED.add(clsid)
        for p in (pf, out):
            try:
                os.unlink(p)
            except OSError:
                pass
        if img is not None:
            _CACHE[key] = img
        for cb in _PENDING.pop(key, []):
            try:
                cb(img)
            except RuntimeError:                # its widget is gone (the form was closed)
                pass
        if proc in _PROCS:
            _PROCS.remove(proc)
    proc.finished.connect(finished)
    _PROCS.append(proc)
    if os.environ.get("LBSTUDIO_DEBUG"):
        print("axhost: start", cmd)
    proc.start(cmd[0], cmd[1:])
