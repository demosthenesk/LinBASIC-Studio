#!/usr/bin/env python3
"""make-win.py - the portable LinBASIC Studio for Windows (Phase 5): one folder that runs from
anywhere (a USB stick too) on Windows 7 and later, 32-bit or 64-bit.

    packaging/make-win.py win64 <python-3.8.10-embed-amd64.zip> <out folder> [--wheels DIR] [--version V]
    packaging/make-win.py win32 <python-3.8.10-embed-win32.zip> <out folder> [--wheels DIR] [--version V]

<out folder>/LinBASIC-Studio-<version>-<target>/
    LinBASIC Studio.exe      the launcher (packaging/win/launcher.c): python\\pythonw.exe -m lbstudio
    lbvc.cmd                 the compiler on the command line
    portable.ini             the settings stay in settings\\ (paths.py)
    python\\                  Python 3.8.10 embeddable (the last Python for Windows 7) + PyQt5 5.15,
                             QScintilla 2.14, pefile in Lib\\site-packages, and Qt WebEngine 5.15 for the
                             DHTML Page Designer (PyQtWebEngine, PyQtWebEngine-Qt5: the cache of
                             packaging/fetch-webengine.sh, --webengine DIR; --no-webengine: without it)
    ide\\lbstudio, compiler\\, data\\vb6
    runtime\\vbrt.h, runtime\\<target>\\{dll (+ lbsrv*.o of the COM servers), tcc, qt\\bin, qt\\plugins, lbdbinfo.exe}
                             what the programs are built with: the Tiny C Compiler (LGPL), the runtime
                             as DLLs (build-dll-win.sh), Qt 5 for the forms (build-qt-windows.sh)
    README.md, LICENSE, RUNTIME-EXCEPTION, licenses\\       the licenses of the third-party software (licenses/README.md)

The wheels: --wheels DIR (the .whl files), or pip downloads them (cp38, the target's platform).
The Python zip comes from python.org (python-3.8.10-embed-*.zip)."""
import argparse
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.dirname(HERE)
PLAT = {"win32": "win32", "win64": "win_amd64"}
MINGW = {"win32": "i686-w64-mingw32", "win64": "x86_64-w64-mingw32"}
WHEELS = ["PyQt5==5.15.10", "PyQt5-Qt5==5.15.2", "PyQt5-sip==12.15.0", "QScintilla==2.14.1", "pefile"]
# the Qt of PyQt5 the IDE does not use (QtCore, QtGui, QtWidgets, QtNetwork, QtPrintSupport, Qsci stay)
QT_DROP = ("Qt5Quick", "Qt5Qml", "Qt5WebSockets", "Qt5WebChannel", "Qt5Multimedia", "Qt5Bluetooth", "Qt5Nfc",
           "Qt5Location", "Qt5Positioning", "Qt5Sensors", "Qt5SerialPort", "Qt5RemoteObjects", "Qt5Sql",
           "Qt5Test", "Qt5Designer", "Qt5Help", "Qt5Xml", "Qt5XmlPatterns", "Qt5DBus", "Qt5OpenGL",
           "Qt5TextToSpeech", "Qt5WinExtras", "Qt5Svg", "Qt5WebView", "opengl32sw", "d3dcompiler_47", "libEGL",
           "libGLESv2", "libcrypto", "libssl", "libeay32", "ssleay32")
PYQT_KEEP = ("QtCore", "QtGui", "QtWidgets", "QtNetwork", "QtPrintSupport", "Qsci", "sip")
PLUGINS_KEEP = ("platforms", "imageformats", "styles", "printsupport")
# Qt WebEngine of the DHTML Page Designer (Phase 61 part 3): PyQtWebEngine 5.15.6 (the binding, GPL-3.0) and
# PyQtWebEngine-Qt5 5.15.2 (Qt WebEngine of Qt 5.15.2, LGPL-3.0, with Chromium) from the cache of
# packaging/fetch-webengine.sh (pinned there with their SHA-256; nothing is fetched here), with the Qt of PyQt5-Qt5
# and the PyQt5 modules they need
WEBENGINE = {t: [f"PyQtWebEngine-5.15.6-cp37-abi3-{PLAT[t]}.whl", f"PyQtWebEngine_Qt5-5.15.2-py3-none-{PLAT[t]}.whl"]
             for t in PLAT}
# OpenGL, which Qt WebEngine needs (the contexts shared from the start - app.share_gl): where the computer has no
# OpenGL 2 (a virtual machine without 3D, an old driver) Qt 5 takes ANGLE (OpenGL ES over Direct3D) or Mesa's
# software OpenGL (opengl32sw) - without them the IDE stops at its start (Win7-32 VM, Phase 61 part 3). Not
# d3dcompiler_47.dll, a file of Microsoft: ANGLE takes the system's (Windows 8.1 and later), else Mesa is used
QT_WEB_GL = ("libEGL.dll", "libGLESv2.dll", "opengl32sw.dll")
QT_WEB_KEEP = ("Qt5Quick.dll", "Qt5QuickWidgets.dll", "Qt5Qml.dll", "Qt5QmlModels.dll", "Qt5WebChannel.dll",
               "Qt5Positioning.dll") + QT_WEB_GL
PYQT_WEB_KEEP = ("QtWebChannel", "QtWebEngineCore", "QtWebEngineWidgets")
WEB_LOCALES = ("en-US.pak", "el.pak")           # (Chromium's texts: those of the IDE, as qtbase_el / qtbase_en)


def webengine_cache():
    base = os.environ.get("LINBASIC_WHEELS_CACHE") or \
        os.path.join(os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"), "linbasic-studio", "wheels")
    return base


def webengine_wheels(target, cache):
    """the two wheels of the target in the cache, checked against the SHA-256 that fetch-webengine.sh pins"""
    import hashlib
    import re
    pins = {}
    with open(os.path.join(HERE, "fetch-webengine.sh"), encoding="utf-8") as f:
        for m in re.finditer(r"^(\S+) (\S+\.whl) (\S+) ([0-9a-f]{64})$", f.read(), re.M):
            pins[(m.group(1), m.group(2))] = m.group(4)
    out = []
    for name in WEBENGINE[target]:
        p = os.path.join(cache, target, name)
        want = pins.get((target, name))
        if want is None:
            raise SystemExit(f"{name} is not pinned in packaging/fetch-webengine.sh")
        if not os.path.isfile(p):
            raise SystemExit(f"{p} is missing: bash packaging/fetch-webengine.sh (or --no-webengine: the DHTML Page "
                             "Designer edits the HTML text)")
        h = hashlib.sha256()
        with open(p, "rb") as f:
            for b in iter(lambda: f.read(1 << 20), b""):
                h.update(b)
        if h.hexdigest() != want:
            raise SystemExit(f"{p}: SHA-256 {h.hexdigest()}, fetch-webengine.sh pins {want}")
        out.append(p)
    return out


def add_webengine(site, files):
    """Qt WebEngine for the IDE's PyQt5: the widgets' module and its process, resources and two locales"""
    for w in files:
        with zipfile.ZipFile(w) as z:
            z.extractall(site)
    q = os.path.join(site, "PyQt5")
    qt = os.path.join(q, "Qt5")
    for f in ("QtWebEngine.pyd", "QtWebEngine.pyi", os.path.join("Qt5", "bin", "Qt5WebEngine.dll")):
        p = os.path.join(q, f)                          # (the QML module: not used)
        if os.path.exists(p):
            os.remove(p)
    for sub in ("bindings", os.path.join("Qt5", "qml"), os.path.join("Qt5", "qsci")):
        shutil.rmtree(os.path.join(q, sub), ignore_errors=True)
    loc = os.path.join(qt, "translations", "qtwebengine_locales")
    for f in os.listdir(loc):
        if f not in WEB_LOCALES:
            os.remove(os.path.join(loc, f))
    for f in glob.glob(os.path.join(qt, "translations", "qtwebengine_*.qm")):
        os.remove(f)
    # the closure of what it imports: every Qt5*.dll there, every PyQt5 module there
    sys.path.insert(0, site)
    import pefile
    import re
    b = os.path.join(qt, "bin")
    inbin = {f.lower(): os.path.join(b, f) for f in os.listdir(b)}     # (Windows' names: any case)
    todo = [os.path.join(b, "Qt5WebEngineWidgets.dll"), os.path.join(b, "QtWebEngineProcess.exe")] + \
        [os.path.join(q, m + ".pyd") for m in PYQT_WEB_KEEP] + [inbin.get(n.lower(), os.path.join(b, n)) for n in QT_WEB_GL]
    seen, missing = set(), []
    while todo:
        f = todo.pop()
        if f in seen:
            continue
        seen.add(f)
        if not os.path.isfile(f):
            missing.append(os.path.relpath(f, site))
            continue
        pe = pefile.PE(f, fast_load=True)
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        for e in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
            n = e.dll.decode().lower()
            if n.startswith(("qt5", "msvcp140")):
                todo.append(inbin.get(n, os.path.join(b, n)))
        pe.close()
        if f.endswith(".pyd"):
            with open(f, "rb") as fh:
                for m in set(re.findall(rb"PyQt5\.(Qt[A-Za-z]+)", fh.read())):
                    todo.append(os.path.join(q, m.decode() + ".pyd"))
    if missing:
        raise SystemExit("Qt WebEngine needs what the package has not: " + ", ".join(sorted(missing)))
    with zipfile.ZipFile(files[1]) as z:                # its licence (LGPL-3.0 and the Qt Company's text)
        return z.read(next(n for n in z.namelist() if n.endswith(".dist-info/LICENSE")))


def version():
    with open(os.path.join(SRC, "ide", "lbstudio", "__init__.py"), encoding="utf-8") as f:
        for line in f:
            if line.startswith("VERSION"):
                return line.split("=", 1)[1].strip().strip("\"'")
    return "0.0.0"


def copytree(src, dst):
    shutil.copytree(src, dst, ignore=shutil.ignore_patterns("__pycache__", "*.pyc", ".git*"))


def wheels(target, wdir, work):
    if wdir:
        files = glob.glob(os.path.join(wdir, "*.whl"))
    else:
        d = os.path.join(work, "wheels")
        subprocess.run([sys.executable, "-m", "pip", "download", "-q", "--only-binary=:all:", "--no-deps",
                        "--platform", PLAT[target], "--python-version", "38", "--implementation", "cp",
                        "-d", d] + WHEELS, check=True)
        files = glob.glob(os.path.join(d, "*.whl"))
    if not any(os.path.basename(f).lower().startswith("pefile") for f in files):
        d = os.path.join(work, "wheels-pure")
        subprocess.run([sys.executable, "-m", "pip", "download", "-q", "--no-deps", "-d", d, "pefile"], check=True)
        files += glob.glob(os.path.join(d, "*.whl"))
    return files


def trim_qt(site, web=False):
    q = os.path.join(site, "PyQt5")
    keep = PYQT_KEEP + (PYQT_WEB_KEEP if web else ())
    for f in os.listdir(q):                              # the bindings of the dropped libraries
        if f.endswith((".pyd", ".pyi")) and not f.split(".")[0] in keep:
            os.remove(os.path.join(q, f))
    for sub in ("uic", "bindings", "lupdate", "pylupdate", "pyrcc"):
        shutil.rmtree(os.path.join(q, sub), ignore_errors=True)
    for f in glob.glob(os.path.join(q, "pylupdate*")) + glob.glob(os.path.join(q, "pyrcc*")):
        os.remove(f) if os.path.isfile(f) else shutil.rmtree(f)
    qt = os.path.join(q, "Qt5") if os.path.isdir(os.path.join(q, "Qt5")) else os.path.join(q, "Qt")
    b = os.path.join(qt, "bin")
    for f in os.listdir(b):
        if f.startswith(QT_DROP) and not (web and f in QT_WEB_KEEP):
            os.remove(os.path.join(b, f))
    pl = os.path.join(qt, "plugins")
    for d in os.listdir(pl):
        if d not in PLUGINS_KEEP:
            shutil.rmtree(os.path.join(pl, d))
    for f in glob.glob(os.path.join(pl, "imageformats", "*")):
        if not os.path.basename(f).startswith(("qgif", "qico", "qjpeg")):
            os.remove(f)
    for d in ("qml", "translations", "resources", "qsci"):
        p = os.path.join(qt, d)
        if d == "translations" and os.path.isdir(p):
            for f in os.listdir(p):                       # Qt's own texts in Greek and English stay
                if not f.startswith(("qtbase_el", "qtbase_en", "qt_el", "qt_en")):
                    os.remove(os.path.join(p, f))
        elif d != "translations":
            shutil.rmtree(p, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("target", choices=["win32", "win64"])
    ap.add_argument("python_zip")
    ap.add_argument("out")
    ap.add_argument("--wheels")
    ap.add_argument("--version", default=version())
    ap.add_argument("--webengine", default=None,
                    help="the cache of packaging/fetch-webengine.sh (default: ~/.cache/linbasic-studio/wheels)")
    ap.add_argument("--no-webengine", action="store_true",
                    help="without Qt WebEngine: the DHTML Page Designer edits the HTML text")
    a = ap.parse_args()
    t = a.target
    web = None if a.no_webengine else webengine_wheels(t, a.webengine or webengine_cache())
    rt = os.path.join(SRC, "runtime", t)
    for need in ("dll/vbrt.dll", "dll/vbrt.def", "dll/lbsrv.o", "dll/lbsrv-exe.o", "dll/lbsrv-ocx.o", "tcc/tcc.exe",
                 "qt/bin", "lbdbinfo.exe"):
        if not os.path.exists(os.path.join(rt, need)):
            raise SystemExit(f"runtime/{t}/{need} is missing (packaging/build-tcc.sh, runtime/build-dll-win.sh {t}, "
                             f"runtime/db/build-win.sh {t})")
    name = f"LinBASIC-Studio-{a.version}-{t}"
    dest = os.path.join(os.path.abspath(a.out), name)
    if os.path.exists(dest):
        shutil.rmtree(dest)
    os.makedirs(dest)
    with tempfile.TemporaryDirectory() as work:
        # Python
        py = os.path.join(dest, "python")
        with zipfile.ZipFile(a.python_zip) as z:
            z.extractall(py)
        pth = glob.glob(os.path.join(py, "python3*._pth"))
        if not pth:
            raise SystemExit("not an embeddable Python zip (no python3*._pth)")
        zipname = os.path.basename(pth[0])[:-5] + ".zip"
        with open(pth[0], "w", newline="\r\n") as f:
            f.write(f"{zipname}\n.\nLib\\site-packages\n..\\ide\n..\\compiler\nimport site\n")
        site = os.path.join(py, "Lib", "site-packages")
        os.makedirs(site)
        for w in wheels(t, a.wheels, work):
            with zipfile.ZipFile(w) as z:
                z.extractall(site)
        trim_qt(site, web=bool(web))
        web_lic = add_webengine(site, web) if web else None
        # the IDE, the compiler, the data of VB6
        copytree(os.path.join(SRC, "ide", "lbstudio"), os.path.join(dest, "ide", "lbstudio"))
        for f in ("Icon.png", "logo.png"):                 # (the pictures of the icon / README: res/appicon)
            p = os.path.join(dest, "ide", "lbstudio", "res", f)
            if os.path.exists(p):
                os.remove(p)
        copytree(os.path.join(SRC, "compiler", "lbvc"), os.path.join(dest, "compiler", "lbvc"))
        shutil.copy(os.path.join(SRC, "compiler", "lbvc.py"), os.path.join(dest, "compiler"))
        copytree(os.path.join(SRC, "data", "vb6"), os.path.join(dest, "data", "vb6"))
        # the runtime: what tcc builds the programs with
        r = os.path.join(dest, "runtime")
        os.makedirs(os.path.join(r, t))
        shutil.copy(os.path.join(SRC, "runtime", "vbrt.h"), r)
        shutil.copy(os.path.join(rt, "lbdbinfo.exe"), os.path.join(r, t))
        os.makedirs(os.path.join(r, t, "dll"))
        # (lbsrv*.o: the COM servers of Phase 21 - ActiveX DLL / EXE / Control - are linked with them)
        for f in glob.glob(os.path.join(rt, "dll", "*.dll")) + glob.glob(os.path.join(rt, "dll", "*.def")) + \
                glob.glob(os.path.join(rt, "dll", "lbsrv*.o")):
            shutil.copy(f, os.path.join(r, t, "dll"))
        shutil.copytree(os.path.join(rt, "tcc"), os.path.join(r, t, "tcc"), ignore=shutil.ignore_patterns("cross-tcc"))
        for sub in ("bin", "plugins"):
            shutil.copytree(os.path.join(rt, "qt", sub), os.path.join(r, t, "qt", sub))
        # the helper of the designer for ActiveX controls (Phase 15.4): 32-bit, as the .ocx of VB6
        ax = os.path.join(SRC, "runtime", "win32", "lbaxhost.exe")
        if os.path.exists(ax):
            os.makedirs(os.path.join(r, "win32"), exist_ok=True)
            shutil.copy(ax, os.path.join(r, "win32"))
        # the T-SQL Debugger's object called back by SQL Server (Phase 64 part 3): the 32-bit one, to register on the
        # SQL Server machine (or here)
        sd = os.path.join(SRC, "runtime", "win32", "lbsdicli.exe")
        if os.path.exists(sd):
            os.makedirs(os.path.join(r, "win32"), exist_ok=True)
            shutil.copy(sd, os.path.join(r, "win32"))
        # the Automation Manager (Phase 65 part 2, Tools > Automation Manager...): the 32-bit one, as AUTMGR32
        am = os.path.join(SRC, "runtime", "win32", "lbautmgr.exe")
        if os.path.exists(am):
            os.makedirs(os.path.join(r, "win32"), exist_ok=True)
            shutil.copy(am, os.path.join(r, "win32"))
        # the host of the add-ins compiled by VB6 (Phase 63): the package's own bitness, and the 32-bit one for the
        # 32-bit add-ins (all VB6 ones) in the 64-bit package
        for b in dict.fromkeys((t, "win32")):
            ah = os.path.join(SRC, "runtime", b, "lbaddinhost.exe")
            if os.path.exists(ah):
                os.makedirs(os.path.join(r, b), exist_ok=True)
                shutil.copy(ah, os.path.join(r, b))
        # the launcher, the command line, the settings
        cc = shutil.which(MINGW[t] + "-gcc")
        if cc is None:
            raise SystemExit(f"{MINGW[t]}-gcc not found (sudo apt install mingw-w64)")
        res = os.path.join(work, "launcher-res.o")         # the icon of the .exe
        subprocess.run([MINGW[t] + "-windres", os.path.join(HERE, "win", "launcher.rc"), "-o", res],
                       cwd=os.path.join(HERE, "win"), check=True)
        subprocess.run([cc, "-municode", "-mwindows", "-Os", "-s", os.path.join(HERE, "win", "launcher.c"), res,
                        "-o", os.path.join(dest, "LinBASIC Studio.exe")], check=True)
        with open(os.path.join(dest, "lbvc.cmd"), "w", newline="\r\n") as f:
            f.write('@"%~dp0python\\python.exe" "%~dp0compiler\\lbvc.py" %*\n')
        with open(os.path.join(dest, "portable.ini"), "w", newline="\r\n") as f:
            f.write("[LinBASIC Studio]\n; this file makes the folder portable: the settings are kept in settings\\\n"
                    "; (without it: %APPDATA%\\linbasic-studio)\n")
        for f in ("README.md", "LICENSE", "RUNTIME-EXCEPTION"):
            if os.path.exists(os.path.join(SRC, f)):
                shutil.copy(os.path.join(SRC, f), dest)
        shutil.copytree(os.path.join(SRC, "licenses"), os.path.join(dest, "licenses"))   # the third parties
        if web_lic:
            with open(os.path.join(dest, "licenses", "QtWebEngine-of-PyQt5-LICENSE.txt"), "wb") as f:
                f.write(web_lic)
    size = sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(dest) for f in fs)
    print(f"{dest}  ({size / 1048576:.0f} MB)")


if __name__ == "__main__":
    main()
