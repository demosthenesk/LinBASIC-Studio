"""User controls drawn by their own code in the form designer (issue #5), as VB6's designer runs them: their
Initialize, ReadProperties (Ambient.UserMode False), Resize, WriteProperties, Show and Paint (oracle DEV-21/ucdes).

The project is compiled in the background as it is in the editors (lbvc, like F5); its program then draws each
control: with LBVC_UC_DESIGN=<request> it makes the control on a window nobody sees and writes its picture, before
its startup form or Sub Main (runtime/forms/ucdesign.inc). Until the picture comes, and when the project does not
compile or the control's code fails, the designer keeps the look of the user control's own designer
(designer.uctl_look). The pictures are kept by the project's code, the control's properties and its size."""
import hashlib
import os
import shutil
import tempfile

from . import paths

_BUILDS = {}                                    # hash of the project's code -> {"exe", "proc", "waiting", "failed"}
_CACHE = {}                                     # key of a picture -> QImage
_SAVED = {}                                     # key -> [(name, typed value)] its WriteProperties gave
_PENDING = {}                                   # key -> [callbacks]
_QUEUE = []                                     # draws waiting for a free helper
_RUNNING = []
_COPY = {}                                      # id(project) -> (time, hash, folder, .vbp): one copy for a moment
MAX_RUNNING = 4
TIMEOUT_MS = 15000


def available():
    if os.environ.get("LBSTUDIO_UCDESIGN"):     # (a test of the IDE that asks for it)
        return True
    # (the tests of the IDE: LBSTUDIO_NO_AX, no programs made in the background)
    return not os.environ.get("LBSTUDIO_NO_UCDESIGN") and not os.environ.get("LBSTUDIO_NO_AX")


def _tmp_root():
    d = os.path.join(tempfile.gettempdir(), f"lbstudio-ucdesign-{os.getpid()}")
    os.makedirs(d, exist_ok=True)
    return d


def _project_copy(project):
    """(hash, folder, .vbp) of the project as it is in the editors (its group's projects too)"""
    import time
    now = time.monotonic()
    c = _COPY.get(id(project))
    if c is not None and now - c[0] < 1.0:      # (the controls of one form: one copy)
        return c[1:]
    folder = tempfile.mkdtemp(prefix="src-", dir=_tmp_root())
    group = getattr(project, "group", None)
    vbp = group.write_copy(folder, project) if group is not None else project.write_copy(folder)
    h = hashlib.sha1()
    for dp, dn, fn in sorted(os.walk(folder)):
        dn.sort()
        for n in sorted(fn):
            if os.path.splitext(n)[1].lower() in (".frm", ".frx"):
                continue                        # (the forms: a property changed there needs no new program)
            p = os.path.join(dp, n)
            h.update(os.path.relpath(p, folder).encode("utf-8", "surrogateescape"))
            with open(p, "rb") as f:
                h.update(f.read())
    digest = h.hexdigest()
    b = _BUILDS.get(digest)
    if b is not None:                           # built (or building) from the same code: this copy is not needed
        shutil.rmtree(folder, ignore_errors=True)
        folder, vbp = b["folder"], b["vbp"]
    _COPY[id(project)] = (now, digest, folder, vbp)
    return digest, folder, vbp


def _env():
    from PyQt6.QtCore import QProcessEnvironment
    env = QProcessEnvironment.systemEnvironment()
    env.insert("LBVC_RUNTIME", paths.RUNTIME)
    env.insert("LBVC_MAKE_BAGS", "0")           # (the designer's program: the .frm's properties, it asks them itself)
    return paths.temp_env(env)                  # (the temporary folder of the IDE)


def _build(digest, folder, vbp, codepage, project):
    from PyQt6.QtCore import QProcess
    from .runner import lbvc_command
    exe = os.path.join(folder, "ucdesign-host" + (".exe" if os.name == "nt" else ""))
    b = {"exe": exe, "proc": None, "waiting": [], "failed": False, "folder": folder, "vbp": vbp,
         "dir": os.path.dirname(project.path) if project.path else os.path.expanduser("~")}
    _BUILDS[digest] = b
    p = QProcess()
    env = _env()
    if project.path:
        env.insert("LBVC_PROJECT_VBP", project.path)
    from . import settings
    if settings.S is not None and settings.S["typelib_folders"]:
        env.insert("LBVC_TYPELIB_PATH", os.pathsep.join(settings.S["typelib_folders"]))
    p.setProcessEnvironment(env)

    def done(code, _status=None):
        b["proc"] = None
        if code != 0 or not os.path.exists(exe):
            b["failed"] = True
            if os.environ.get("LBSTUDIO_DEBUG"):
                print("ucdesign: build failed", bytes(p.readAllStandardError()).decode("utf-8", "replace")[-2000:])
        waiting, b["waiting"] = b["waiting"], []
        for req in waiting:
            _queue(req) if not b["failed"] else _finish(req["key"], None)
    p.finished.connect(done)
    b["proc"] = p
    cmd = lbvc_command() + [vbp, "-o", exe, "--codepage", codepage or "1252"]
    if os.environ.get("LBSTUDIO_DEBUG"):
        print("ucdesign: build", cmd)
    p.start(cmd[0], cmd[1:])
    return b


def draw(project, codepage, cls, name, items, w_twips, h_twips, done, wait_ms=0):
    """the picture (QImage) of the user control cls ("Project.Name") with its .frm properties items
    [(name, typed value)] and size, to done(image); done(None) when its code can't draw it"""
    if not available() or project is None or getattr(project, "ptype", "Exe") not in ("Exe", "OleExe") or \
            w_twips < 30 or h_twips < 30:      # (an ActiveX EXE too: a program, its Sub Main - Phase 24)
        done(None)
        return
    try:
        digest, folder, vbp = _project_copy(project)
    except OSError:
        done(None)
        return
    key = hashlib.sha1(repr((digest, cls.lower(), name, list(items), int(w_twips), int(h_twips))).encode("utf-8")).hexdigest()
    if key in _CACHE:
        done(_CACHE[key], _SAVED.get(key))
        return
    if key in _PENDING:
        _PENDING[key].append(done)
        return
    _PENDING[key] = [done]
    req = {"key": key, "digest": digest, "cls": cls, "name": name, "items": list(items), "w": int(w_twips),
           "h": int(h_twips), "wait": int(wait_ms)}
    b = _BUILDS.get(digest)
    if b is None:
        b = _build(digest, folder, vbp, codepage, project)
    if b["failed"]:
        _finish(key, None)
    elif b["proc"] is not None:
        b["waiting"].append(req)
    else:
        _queue(req)


def _queue(req):
    _QUEUE.append(req)
    _next()


def _next():
    from PyQt6.QtCore import QProcess, QTimer
    while _QUEUE and len(_RUNNING) < MAX_RUNNING:
        req = _QUEUE.pop(0)
        b = _BUILDS.get(req["digest"])
        if b is None or b["failed"]:
            _finish(req["key"], None)
            continue
        fd, rq = tempfile.mkstemp(prefix="req-", suffix=".txt", dir=_tmp_root())
        out = os.path.join(_tmp_root(), f"uc-{req['key']}.png")
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            f.write(f"class\t{req['cls']}\nname\t{req['name']}\nsize\t{req['w']}\t{req['h']}\nout\t{out}\n")
            f.write(f"wait\t{req['wait']}\n")
            for k, v in req["items"]:
                if k.lower() in ("left", "top"):
                    continue
                f.write(f"prop\t{k}\t{v}\n")
        p = QProcess()
        env = _env()
        env.insert("LBVC_UC_DESIGN", rq)
        env.insert("VBRT_NO_ERRBOX", "1")
        env.insert("LBVC_THEME", "light")       # (the designer's look, whatever the system's theme)
        env.insert("VBRT_APP_PATH", b["dir"])
        p.setProcessEnvironment(env)
        p.setWorkingDirectory(b["dir"])
        timer = QTimer()
        timer.setSingleShot(True)
        timer.timeout.connect(p.kill)           # (code that never ends: the box keeps its look)

        def finished(code, _status=None, p=p, req=req, rq=rq, out=out, timer=timer):
            timer.stop()
            from PyQt6.QtGui import QImage
            text = bytes(p.readAllStandardOutput()).decode("utf-8", "replace")
            if os.environ.get("LBSTUDIO_DEBUG"):
                print("ucdesign: draw", req["cls"], req["name"], "->", code, text.strip()[-500:],
                      bytes(p.readAllStandardError()).decode("utf-8", "replace")[-500:])
            img = None
            saved = []
            for ln in text.splitlines():        # what WriteProperties wrote: "saved <name> <typed value>"
                f3 = ln.split("\t", 2)
                if len(f3) == 3 and f3[0] == "saved":
                    saved.append((f3[1], f3[2]))
            if code == 0:
                _SAVED[req["key"]] = saved
            if code == 0 and os.path.exists(out) and any(ln.startswith("ok\t") for ln in text.splitlines()):
                img = QImage(out)
                if img.isNull():
                    img = None
            for f in (rq, out):
                try:
                    os.unlink(f)
                except OSError:
                    pass
            entry = (p, timer)
            if entry in _RUNNING:
                _RUNNING.remove(entry)
            _finish(req["key"], img)
            _next()
        p.finished.connect(finished)
        _RUNNING.append((p, timer))
        timer.start(TIMEOUT_MS + req["wait"])
        p.start(b["exe"], [])


def _finish(key, img):
    if img is not None:
        _CACHE[key] = img
    for cb in _PENDING.pop(key, []):
        try:
            cb(img, _SAVED.get(key))
        except RuntimeError:                    # its box is gone (the form was closed)
            pass


STD_OBJECTS = ("{0BE35203-8F91-11CE-9DE3-00AA004BB851}", "{0BE35204-8F91-11CE-9DE3-00AA004BB851}")


def apply_objects(ctl, saved):
    """the objects of Persistable classes the control's WriteProperties wrote (Phase 24: "P" c{CLSID}, then "P.X",
    "P.Child" ...) into its .frm items as VB6's designer writes them: BeginProperty P {CLSID} ... EndProperty (oracle
    DEV-24/uc1); one no longer written goes. True when the items changed."""
    from lbvc.project.source import Property, PropertyBlock
    blocks, tops = {}, []
    for name, tv in saved or ():
        tag, body = tv[:1], tv[1:]
        head, _, last = name.rpartition(".")
        parent = blocks.get(head.lower()) if head else None
        if head and parent is None:
            continue
        if tag == "c":
            if not head and body.upper() in STD_OBJECTS:
                continue
            blk = PropertyBlock(last, body.upper())
            blocks[name.lower()] = blk
            (parent.items if parent is not None else tops).append(blk)
        elif parent is not None and tag in ("n", "s"):
            if tag == "n":
                try:
                    v = int(body)
                except ValueError:
                    try:
                        v = float(body)
                    except ValueError:
                        continue
            else:
                v = body
            parent.items.append(Property(last, v))

    def text(b):
        return "\n".join(x.strip() for x in b.lines(0))
    old = [it for it in ctl.items if isinstance(it, PropertyBlock) and it.guid and
           (it.guid.strip() if it.guid.strip().startswith("{") else "{" + it.guid.strip() + "}").upper() not in STD_OBJECTS]
    if [text(b) for b in old] == [text(b) for b in tops]:
        return False
    for b in old:
        ctl.items.remove(b)
        ctl.order[:] = [(k, it) for k, it in ctl.order if it is not b]
    for b in tops:
        ctl.items.append(b)
        pos = next((i for i, (k, _) in enumerate(ctl.order) if k == "c"), len(ctl.order))
        ctl.order.insert(pos, ("p", b))
    return True


def forget():
    """the IDE closes: the copies and programs go"""
    shutil.rmtree(_tmp_root(), ignore_errors=True)
