"""ActiveX controls of COM in the designer (Phase 15.4): the control itself, through runtime/win32/lbaxhost.exe
(runtime/lbaxhost.c: the forms runtime makes the control in a window nobody sees, as the program will).

  save(): what a new control saves (IPersistPropertyBag::Save): the properties VB6's designer writes into the .frm,
          in the control's order, its fonts as BeginProperty blocks;
  draw(): its picture with the properties it has now (OleDraw), for the box of the designer; made in the background
          (QProcess) and kept by its properties, so a form opens at once and the pictures come as they are made.

On Windows the helper runs as it is; on Linux through Wine (the Wine of Tools > Options, else WINEPREFIX or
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
