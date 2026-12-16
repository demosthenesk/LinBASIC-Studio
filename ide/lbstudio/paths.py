"""Where LinBASIC Studio keeps its read-only data, the user's settings, and where the
compiler and the runtime are (based on paths.py of Linpad++)."""
import os
import re
import shutil

APP_DIR = os.path.dirname(os.path.abspath(__file__))
DATA_DIR = os.path.join(APP_DIR, "data")
RES_DIR = os.path.join(APP_DIR, "res")
ICON_DIR = os.path.join(RES_DIR, "icons")

# the source tree: ide/lbstudio -> ide -> <root> with compiler/, runtime/, data/vb6/
ROOT = os.path.normpath(os.path.join(APP_DIR, "..", ".."))
COMPILER = os.path.join(ROOT, "compiler")
RUNTIME = os.path.join(ROOT, "runtime")
VB6_DATA = os.path.join(ROOT, "data", "vb6")

_config_override = None
NO_WINDOW = {"creationflags": 0x08000000} if os.name == "nt" else {}   # CREATE_NO_WINDOW: the tools of the IDE


def host_target():
    """what Run and Make build by default: linux, or win32 / win64 on Windows (the bitness of the IDE)"""
    if os.name != "nt":
        return "linux"
    import struct
    return "win64" if struct.calcsize("P") == 8 else "win32"


def runtime_file(which="vbrt", target=None):
    """the file of the runtime of LinBASIC Studio that has a library itself (Project > References, Components:
    its Location): which "vbrt" (VBA, VBRUN, the libraries of the runtime) or "forms" (VB, the controls of the
    .ocx the forms runtime has)"""
    t = target or host_target()
    if t == "linux":
        names = ("libvbforms.so", "libvbforms.a") if which == "forms" else ("libvbrt.a",)
        sub = os.path.join(RUNTIME, "forms") if which == "forms" else RUNTIME
    else:
        names = ("vbforms.dll",) if which == "forms" else ("vbrt.dll",)
        sub = os.path.join(RUNTIME, t, "dll")
    for n in names:
        if os.path.exists(os.path.join(sub, n)):
            return os.path.join(sub, n)
    return os.path.join(sub, names[0])


def set_config_dir(path):
    global _config_override
    _config_override = os.path.abspath(os.path.expanduser(path))


def portable():
    """the portable package of Windows (packaging/make-win.py writes portable.ini): the settings stay
    in its folder, so the folder can be carried on a USB stick"""
    return os.path.exists(os.path.join(ROOT, "portable.ini"))


def default_config_dir():
    if portable():
        return os.path.join(ROOT, "settings")
    if os.name == "nt":
        base = os.environ.get("APPDATA") or os.path.expanduser("~")
    else:
        base = os.environ.get("XDG_CONFIG_HOME") or os.path.join(os.path.expanduser("~"), ".config")
    return os.path.join(base, "linbasic-studio")


def cache_dir(*parts):
    if portable():
        base = os.path.join(ROOT, "settings", "cache")
    elif os.name == "nt":
        base = os.path.join(os.environ.get("LOCALAPPDATA") or os.path.expanduser("~"), "linbasic-studio", "cache")
    else:
        base = os.path.join(os.environ.get("XDG_CACHE_HOME") or os.path.join(os.path.expanduser("~"), ".cache"),
                            "linbasic-studio")
    return os.path.join(base, *parts)


def config_dir():
    if _config_override:
        d = _config_override
    else:
        d = default_config_dir()
    os.makedirs(d, exist_ok=True)
    return d


def cfg(*parts):
    return os.path.join(config_dir(), *parts)


def data(*parts):
    return os.path.join(DATA_DIR, *parts)


def icon(name):
    return os.path.join(ICON_DIR, name)


# the icon of LinBASIC Studio (phase 47): res/appicon/linbasic-studio-<n>.png, made from res/Icon.png by
# packaging/make-icons.py
APPICON_DIR = os.path.join(RES_DIR, "appicon")
APPICON_SIZES = (16, 24, 32, 48, 64, 128, 256, 512)


def app_icon_file(n=256):
    return os.path.join(APPICON_DIR, f"linbasic-studio-{n}.png")


def app_icon():
    """a QIcon with every size of the icon (each place takes the size it shows: the title bar 16, the task bar 32...)"""
    from PyQt6.QtCore import QSize
    from PyQt6.QtGui import QIcon
    ic = QIcon()
    for n in APPICON_SIZES:
        f = app_icon_file(n)
        if os.path.exists(f):
            ic.addFile(f, QSize(n, n))
    return ic


def set_app_icon(app):
    """the icon of the windows of a QApplication (the IDE, the tools that run on their own)"""
    ic = app_icon()
    if not ic.isNull():
        app.setWindowIcon(ic)
    return ic


def ensure_user_files():
    d = config_dir()
    for src, dst in (("stylers.model.xml", "stylers.xml"), ("langs.model.xml", "langs.xml")):
        target = os.path.join(d, dst)
        if not os.path.exists(target):
            try:
                shutil.copyfile(data(src), target)
            except OSError:
                pass
    _vb_preprocessor_blue(os.path.join(d, "stylers.xml"))
    os.makedirs(os.path.join(d, "themes"), exist_ok=True)
    return d


def _vb_preprocessor_blue(path):
    """#If / #Const lines are keywords in VB6 (blue); the stylers.xml of earlier versions had Notepad++'s red,
    which looked like an error (fafalone, Discord 29/11/2026): the old default is changed, a colour the user chose
    is kept (the file as bytes: its line ends stay)"""
    try:
        with open(path, "rb") as f:
            s = f.read()
    except OSError:
        return
    i = s.find(b'<LexerType name="vb"')
    j = s.find(b'</LexerType>', i) if i >= 0 else -1
    if j < 0:
        return
    blk = s[i:j]
    new = re.sub(rb'(<WordsStyle name="PREPROCESSOR" styleID="5" fgColor=")FF0000(" bgColor="FFFFFF")', rb'\g<1>0000FF\2', blk)
    if new != blk:
        try:
            with open(path, "wb") as f:
                f.write(s[:i] + new + s[j:])
        except OSError:
            pass


def user_or_model(user_name, model_name):
    p = cfg(user_name)
    return p if os.path.exists(p) else data(model_name)


def theme_dirs():
    return [data("themes"), cfg("themes")]


def list_themes():
    out = [("Default (stylers.xml)", user_or_model("stylers.xml", "stylers.model.xml"))]
    seen = set()
    for d in theme_dirs():
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d), key=str.lower):
            if f.lower().endswith(".xml") and f not in seen:
                seen.add(f)
                out.append((f[:-4], os.path.join(d, f)))
    final = {}
    for name, path in out:
        final[name] = path
    return list(final.items())


# ---------------------------------------------------------------- the temporary folder (MR, Discord 2026-12-08)
# Everything LinBASIC Studio writes for a while - the program F5 builds and runs, Make's work folder, the C files and
# objects of lbvc, the user controls of the designer - goes into one folder of its own, so that an antivirus can be
# told to leave that one folder alone and not the whole %TEMP%: by default a folder of LinBASIC Studio in the
# system's temporary folder (%TEMP%\LinBASIC Studio, /tmp/linbasic-studio-<uid>), or the folder of Tools > Options >
# Environment > Temporary folder. The programs run by F5 keep the system's TEMP, as in VB6.
import tempfile as _tempfile

SYSTEM_TEMP = _tempfile.gettempdir()           # (before tempfile.tempdir is set: TMPDIR / TEMP / TMP or the default)
TEMP_PREFIXES = ("lbstudio-", "lbvc-", "lbax")   # what is ours in the folder (the clean-up leaves the rest alone)
TEMP_ERROR = ""                                 # why the folder of the Options could not be used (the Output window)


def default_temp_dir():
    if os.name == "nt":
        return os.path.join(SYSTEM_TEMP, "LinBASIC Studio")
    return os.path.join(SYSTEM_TEMP, f"linbasic-studio-{os.getuid()}")


def _usable_temp(d):
    """the folder exists (made if not), is ours on Linux (a folder of another user in /tmp is not used) and can be
    written; else the reason"""
    try:
        os.makedirs(d, mode=0o700, exist_ok=True)
        if os.name != "nt" and os.stat(d).st_uid != os.getuid():
            return "it belongs to another user"
        fd, t = _tempfile.mkstemp(prefix="lbstudio-w", dir=d)
        os.close(fd)
        os.remove(t)
        return ""
    except OSError as e:
        return e.strerror or str(e)


def set_temp_dir(path=""):
    """use `path` (empty: the default folder) as the temporary folder of the IDE: tempfile and the processes of lbvc
    it starts; a folder that cannot be used falls back to the default one, then to the system's (TEMP_ERROR says
    why). Leftovers of earlier runs (a day old) are removed. -> the folder"""
    global TEMP_ERROR
    TEMP_ERROR = ""
    want = os.path.abspath(os.path.expanduser(path.strip())) if path and path.strip() else default_temp_dir()
    for d in dict.fromkeys([want, default_temp_dir(), SYSTEM_TEMP]):
        why = _usable_temp(d)
        if not why:
            break
        if not TEMP_ERROR:
            TEMP_ERROR = f"The temporary folder {d} cannot be used ({why})"
    else:
        d = SYSTEM_TEMP
    if TEMP_ERROR:
        TEMP_ERROR += f": {d} is used instead (Tools > Options > Environment > Temporary folder)"
    _tempfile.tempdir = d
    clean_temp(d)
    return d


def temp_dir():
    return _tempfile.gettempdir()


def temp_env(env):
    """the temporary folder for a process of lbvc (and the C compilers it runs): TMPDIR, TEMP, TMP of a
    QProcessEnvironment or a dict"""
    d = temp_dir()
    for n in ("TMPDIR", "TEMP", "TMP"):
        if hasattr(env, "insert"):
            env.insert(n, d)
        else:
            env[n] = d
    return env


def clean_temp(d, age=86400):
    """remove what LinBASIC Studio left in `d` (a run that ended badly), older than `age` seconds: only our own
    names, so a folder shared with other programs keeps theirs; another IDE that runs now has newer files"""
    import time
    try:
        names = os.listdir(d)
    except OSError:
        return
    old = time.time() - age
    for n in names:
        if not n.startswith(TEMP_PREFIXES):
            continue
        p = os.path.join(d, n)
        try:
            if os.lstat(p).st_mtime > old:
                continue
            if os.path.isdir(p) and not os.path.islink(p):
                shutil.rmtree(p, ignore_errors=True)
            else:
                os.remove(p)
        except OSError:
            pass
