# LinBASIC Studio - lbvc --package: the Package and Deployment Wizard of VB6, for portable programs (phase 9.5)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#
# VB6 (VB-TESTS/DEV-9/pd1) asks to recompile when a source is newer than the .exe, assembles the package in
# <project folder>\Package (made when missing), lists the files of the package (the program, its runtime,
# the files the user adds; a checkbox each), builds it and shows a report; its settings are kept next to the
# .vbp (<project>.PDM). LinBASIC Studio makes portable packages only (no setup program, the user's decision):
# the folder <Package>/<program>-<target>/ with everything the program needs next to it, and the same in an
# archive: a .zip for Windows, a .tar.gz for Linux; or, for Linux, an AppImage (one file; App.Path is the folder
# of the .AppImage, the user's decision: the files the user adds go next to it). The settings: <project>.lbpkg
# next to the .vbp.
import os, shutil, tarfile, zipfile

from .project import load_project

FORMATS = ('folder', 'zip', 'tar.gz', 'appimage')
DEFAULT_SCRIPT = 'Portable Package 1'
LICENSE_NOTE = 'LICENSES.txt'


def default_format(target):
    return 'tar.gz' if target == 'linux' else 'zip'


def program_name(project):
    """the name of the made program without .exe: ExeName32 of the last Make, else the project's name"""
    exe = (project.get('ExeName32') or '').strip('"').replace('\\', '/')
    return os.path.splitext(os.path.basename(exe))[0] if exe else project.name


def program_target(path):
    """the system a made program is for, from its header: linux (ELF), win32 / win64 (PE i386 / x86-64);
    None when it cannot be told"""
    try:
        with open(path, 'rb') as f:
            head = f.read(4096)
    except OSError:
        return None
    if head[:4] == b'\x7fELF':
        return 'linux'
    if head[:2] == b'MZ' and len(head) >= 0x40:
        pe = int.from_bytes(head[0x3c:0x40], 'little')
        if head[pe:pe + 4] == b'PE\0\0':
            return {0x14c: 'win32', 0x8664: 'win64'}.get(int.from_bytes(head[pe + 4:pe + 6], 'little'))
    return None


def exe_path(vbp, target, project=None):
    """where Make puts the program (as the IDE: ExeName32 in the project folder when it is for this system,
    else <name> for Linux, <name>-<target>/<name>.exe for Windows). An ExeName32 that is there but made for
    the other Windows (win64 for win32, E8) is left alone: <name>-<target>/<name>.exe"""
    project = project or load_project(vbp)
    folder = os.path.dirname(os.path.abspath(vbp))
    ext = server_ext(project) if target != 'linux' else '.exe'   # (a COM server of Windows: .dll, .ocx, .exe)
    exe = (project.get('ExeName32') or '').strip('"').replace('\\', '/')
    if exe and (target == 'linux') == (not exe.lower().endswith(ext)):
        exe = os.path.normpath(exe if os.path.isabs(exe) else os.path.join(folder, exe))
        if program_target(exe) in (None, target):
            return exe
    name = program_name(project)
    if target == 'linux':
        return os.path.join(folder, name)
    return os.path.join(folder, f'{name}-{target}', name + ext)


def server_ext(project):
    """the file of a project made for Windows: .dll (ActiveX DLL), .ocx (ActiveX Control), else .exe"""
    return {'oledll': '.dll', 'control': '.ocx'}.get(project.type.lower(), '.exe')


def register_scripts(exe):
    """register.cmd and unregister.cmd of the package of a COM server (Phase 21): regsvr32 for a .dll / .ocx (for all
    users as administrator, else for the user alone), /regserver for an ActiveX EXE"""
    n = os.path.basename(exe)
    if n.lower().endswith('.exe'):
        reg, unreg = f'"{n}" /regserver', f'"{n}" /unregserver'
    else:
        reg, unreg = f'regsvr32 "{n}"', f'regsvr32 /u "{n}"'
    head = '@echo off\r\nrem {what} {n} for the programs of Windows (made with LinBASIC Studio)\r\ncd /d "%~dp0"\r\n'
    return [PackageFile(None, 'register.cmd', 'added', data=(head.format(what='Registers', n=n) + reg + '\r\n').encode()),
            PackageFile(None, 'unregister.cmd', 'added', data=(head.format(what='Unregisters', n=n) + unreg + '\r\n').encode())]


def project_sources(vbp, project=None):
    """the files the program is made of: the .vbp, its members with their .frx / .ctx, the resource file"""
    project = project or load_project(vbp)
    files = [os.path.abspath(vbp)]
    for kind, _, rel in project.members():
        p = project.resolve(rel)
        files.append(p)
        base = os.path.splitext(p)[0]
        for ext in ('.frx', '.FRX', '.ctx', '.CTX', '.dsx', '.DSX'):
            if os.path.exists(base + ext):
                files.append(base + ext)
                break
    res = project.get('ResFile32')
    if res:
        files.append(project.resolve(res.strip('"')))
    return files


def stale_sources(vbp, exe):
    """VB6 (pd1-05): "The following source files for this project are newer than the executable file":
    the sources newer than the program (all of them when there is no program)"""
    srcs = [s for s in project_sources(vbp) if os.path.exists(s)]
    if not os.path.exists(exe):
        return srcs
    t = os.path.getmtime(exe)
    return [s for s in srcs if os.path.getmtime(s) > t]


# ---------------------------------------------------------------- the settings (<project>.lbpkg)
class Settings:
    """the settings of the packages of a project, by script name (VB6: <project>.PDM, "Script name")"""

    def __init__(self, path):
        self.path = path
        self.recent = None
        self.scripts = {}               # name -> {'Target':.., 'Format':.., 'PackageFolder':.., 'added': [], 'removed': []}

    @classmethod
    def load(cls, vbp):
        s = cls(os.path.splitext(os.path.abspath(vbp))[0] + '.lbpkg')
        if not os.path.exists(s.path):
            return s
        cur = None
        for line in open(s.path, encoding='utf-8-sig').read().splitlines():
            line = line.strip()
            if not line or line.startswith(';'):
                continue
            if line.startswith('[') and line.endswith(']'):
                sec = line[1:-1]
                cur = s.scripts.setdefault(sec.split('|', 1)[1], {'added': [], 'removed': []}) \
                    if sec.startswith('Package|') else None
                continue
            k, _, v = line.partition('=')
            k, v = k.strip(), v.strip()
            if cur is None:
                if k == 'Most Recent Package':
                    s.recent = v
            elif k.startswith('Added') and k[5:].isdigit():
                cur['added'].append(v)
            elif k.startswith('Removed') and k[7:].isdigit():
                cur['removed'].append(v)
            elif k.startswith('Remote') and k[6:].isdigit():     # (Phase 65: a remote server's connection)
                cur.setdefault('remote', {})
                r = parse_remote(v)
                if r:
                    cur['remote'][r[0].lower()] = r
            else:
                cur[k] = v
        return s

    def get(self, name=None):
        return self.scripts.get(name or self.recent or DEFAULT_SCRIPT, {'added': [], 'removed': []})

    def put(self, name, values):
        self.scripts[name] = values
        self.recent = name

    def save(self):
        out = ['[Root]', f'Most Recent Package={self.recent or DEFAULT_SCRIPT}']
        for name, v in self.scripts.items():
            out += ['', f'[Package|{name}]']
            for k in ('Target', 'Format', 'PackageFolder'):
                if v.get(k):
                    out.append(f'{k}={v[k]}')
            out += [f'Added{i}={a}' for i, a in enumerate(v.get('added', []), 1)]
            out += [f'Removed{i}={r}' for i, r in enumerate(v.get('removed', []), 1)]
            out += [f'Remote{i}={format_remote(r)}' for i, r in enumerate(v.get('remote', {}).values(), 1)]
        with open(self.path, 'w', encoding='utf-8', newline='\r\n') as f:
            f.write('\n'.join(out) + '\n')


# ---------------------------------------------------------------- remote servers (Phase 65)
# the connection of a remote server of the package, as VB6's "Remote Servers" page asks it (Net Address, Connection
# Type RA / DCOM, Protocol, Authentication) and as its Setup.lst keeps it (RemoteN="address","protocol",level,RA|DCOM)
REMOTE_DEFAULT = ('', 'RA', 'ncacn_ip_tcp', 1)


def parse_remote(v):
    """'X.VBR|address|RA|ncacn_ip_tcp|1' -> (name, address, 'RA' | 'DCOM', protocol, level)"""
    p = (v.split('|') + [''] * 5)[:5]
    if not p[0]:
        return None
    try:
        level = int(p[4]) if p[4] != '' else 1
    except ValueError:
        level = 1
    return (p[0], p[1], 'DCOM' if p[2].upper() == 'DCOM' else 'RA', p[3] or 'ncacn_ip_tcp', level)


def format_remote(r):
    return '|'.join(str(x) for x in r)


def reference_vbrs(project):
    """the Remote Server Files of the components the project refers to: X.VBR beside a referenced X.exe / .dll /
    .tlb (Make wrote them there with Remote Server Files) -> [(path of the .VBR, path of the .TLB or None)]"""
    out = []
    for r in project.references():
        path = (getattr(r, 'path', '') or '').replace('\\', '/')
        if not path:
            continue
        full = project.resolve(path)
        base = os.path.splitext(full)[0]
        for ext in ('.VBR', '.vbr'):
            if os.path.exists(base + ext):
                tlb = next((base + e for e in ('.TLB', '.tlb') if os.path.exists(base + e)), None)
                out.append((base + ext, tlb))
                break
    return out


def remote_scripts(files, settings_remote, server_lines=None):
    """register.cmd / unregister.cmd of a package with remote servers: what VB6's setup does with CLIREG32
    (/s /p /a /nologo /t X.TLB [/d] X.VBR) as lines of reg.exe (clireg.cmd_lines); a server of the package first"""
    import sys as _sys
    from .driver import SRC_ROOT
    _sys.path.insert(0, os.path.join(SRC_ROOT, 'ide'))
    from lbstudio import clireg
    vbrs = [f for f in files if f.checked and f.kind in ('remote', 'added') and f.name.lower().endswith('.vbr')]
    tlbs = {os.path.splitext(f.name)[0].lower(): f for f in files if f.checked and f.name.lower().endswith('.tlb')}
    head = ('@echo off\r\nrem {what} the remote servers of this program for this computer (made with LinBASIC Studio),\r\n'
            'rem as VB6\'s setup registers them with CLIREG32\r\ncd /d "%~dp0"\r\nset R32=\r\n'
            'if defined ProgramFiles(x86) set R32=/reg:32\r\n')
    reg, unreg = [], []
    if server_lines:
        reg.append(server_lines[0])
        unreg.append(server_lines[1])
    for n, f in enumerate(vbrs, 1):
        name, addr, conn, proto, level = settings_remote.get(f.name.lower()) or ((f.name,) + REMOTE_DEFAULT)
        t = tlbs.get(os.path.splitext(f.name)[0].lower())
        tsrc = (t.source if t is not None else None)
        reg += clireg.cmd_lines(f.source, tsrc, conn, addr, proto, level, n)
        unreg += clireg.cmd_lines(f.source, tsrc, conn, addr, proto, level, n, uninstall=True)
    return [PackageFile(None, 'register.cmd', 'added', data=(head.format(what='Registers') + '\r\n'.join(reg) + '\r\n').encode('cp1252', 'replace')),
            PackageFile(None, 'unregister.cmd', 'added', data=(head.format(what='Unregisters') + '\r\n'.join(unreg) + '\r\n').encode('cp1252', 'replace'))]


def rel_to(path, folder):
    """a path in the settings: relative to the project folder when it is inside it"""
    p = os.path.abspath(path)
    try:
        r = os.path.relpath(p, folder)
    except ValueError:                  # another drive (Windows)
        return p
    return p if r.startswith('..') else r


# ---------------------------------------------------------------- the files of the package
class PackageFile:
    """a file of the package: a copy of source, or data (bytes) written by lbvc (qt.conf)"""

    def __init__(self, source, name, kind, checked=True, data=None):
        self.source, self.name, self.kind, self.checked, self.data = source, name, kind, checked, data

    def __repr__(self):
        return f'PackageFile({self.name!r}, {self.kind}, {self.source!r}, {self.checked})'


def license_files(csrc, target, icu=False, appimage=False):
    """[(text, name)]: the licenses that go with a made program (licenses/README.md, "The programs you make");
    icu: the package carries the ICU of Qt (Linux); appimage: the runtime of the AppImage (libfuse: LGPL-2.1)"""
    from .driver import SRC_ROOT, uses_forms, uses_db, TARGETS
    lic = os.path.join(SRC_ROOT, 'licenses')
    out = [(os.path.join(SRC_ROOT, 'RUNTIME-EXCEPTION'), 'RUNTIME-EXCEPTION.txt'),
           (os.path.join(SRC_ROOT, 'LICENSE'), 'GPL-3.0.txt')]
    if uses_forms(csrc, target):
        out.append((os.path.join(lic, 'LGPL-3.0.txt'), 'LGPL-3.0.txt'))
        out.append((os.path.join(lic, 'LGPL-2.1.txt'), 'LGPL-2.1.txt'))      # CHMLib (the .chm help), linked in
        if target in TARGETS:
            out += [(os.path.join(lic, 'GCC-Runtime-Library-Exception-3.1.txt'), 'GCC-Runtime-Library-Exception-3.1.txt'),
                    (os.path.join(lic, 'winpthreads-MIT.txt'), 'winpthreads-MIT.txt')]
    if icu:
        out.append((os.path.join(lic, 'ICU-Unicode.txt'), 'ICU-Unicode.txt'))
    if appimage:
        if not uses_forms(csrc, target):
            out.append((os.path.join(lic, 'LGPL-2.1.txt'), 'LGPL-2.1.txt'))
        _, rtf = appimage_tools()
        if rtf and os.path.exists(rtf + '.LICENSE'):
            out.append((rtf + '.LICENSE', 'AppImage-runtime-LICENSE.txt'))
    if uses_db(csrc):
        out += [(os.path.join(lic, 'SQLite-public-domain.txt'), 'SQLite-public-domain.txt')]
    from .driver import uses_openssl
    if target == 'linux' and uses_openssl(csrc):  # the cryptography of Windows on OpenSSL 3 (Phase 37)
        out += [(os.path.join(lic, 'OpenSSL-Apache-2.0.txt'), 'OpenSSL-Apache-2.0.txt')]
    from .driver import uses_web
    if target == 'linux' and uses_web(csrc) and uses_forms(csrc, target):    # Qt WebEngine: Chromium (Phase 34)
        out += [(os.path.join(lic, 'Chromium-BSD-3-Clause.txt'), 'Chromium-BSD-3-Clause.txt')]
    from .driver import uses_d3d11
    if target == 'linux' and uses_d3d11(csrc):  # Direct3D 11: DXVK, vkd3d (Phase 58)
        d = os.path.join(lic, 'd3d11')
        out += [(os.path.join(d, f), 'd3d11/' + f) for f in sorted(os.listdir(d)) if os.path.isfile(os.path.join(d, f))]
    for s, _ in out:
        if not os.path.exists(s):
            raise SystemExit(f"lbvc: {s} not found (the licenses that go with a program: LinBASIC Studio is "
                             f"not complete)")
    return [(s, 'licenses/' + n) for s, n in out]


def license_note(csrc, target, title, qt_libs=(), appimage=False):
    from .driver import uses_forms, uses_db, TARGETS
    lines = [f'{title}', '', 'This program was made with LinBASIC Studio. Its runtime (libvbrt, libvbforms, libvbdb) is',
             'GPL-3.0-or-later with the LinBASIC Studio Runtime Library Exception (licenses/RUNTIME-EXCEPTION.txt):',
             'the program may be given to others under terms of its author\'s choice.']
    if uses_forms(csrc, target):
        lines += ['', 'Forms: Qt (The Qt Company), LGPL-3.0 (licenses/LGPL-3.0.txt, licenses/GPL-3.0.txt), as shared',
                  'libraries that can be replaced. Source: https://download.qt.io/archive/qt/',
                  'The .chm help: CHMLib (Jed Wing), LGPL-2.1 (licenses/LGPL-2.1.txt), linked in.']
        if target in TARGETS:
            lines += ['The C++ runtime of mingw-w64 that Qt needs: libstdc++ / libgcc (GPL-3.0 with the GCC Runtime',
                      'Library Exception 3.1), winpthreads (MIT).']
        if qt_libs:
            lines += ['The libraries in lib/ (with the plugins of Qt in plugins/) are Qt 6 and the libraries it needs,',
                      'each under its own license: Qt LGPL-3.0, ICU the Unicode license (licenses/ICU-Unicode.txt), the',
                      'xcb / xkbcommon libraries MIT/X11, double-conversion and pcre2 BSD, md4c MIT, libb2 CC0:']
            lines += ['  ' + n for n in qt_libs]
    from .driver import uses_web
    if target == 'linux' and uses_web(csrc) and uses_forms(csrc, target):
        lines += ['', 'The WebBrowser: Qt WebEngine (LGPL-3.0, lib/libQt6WebEngine*, libexec/QtWebEngineProcess,',
                  'resources/, translations/qtwebengine_locales/), which is Chromium: BSD-3-Clause',
                  '(licenses/Chromium-BSD-3-Clause.txt) and the licenses of its parts',
                  '(https://chromium.googlesource.com/chromium/src/+/main/LICENSE, the credits: about:credits of Chromium);',
                  'NSS and NSPR (lib/libnss3, libnspr4 ...) MPL-2.0, source https://hg.mozilla.org/projects/nss;',
                  'libvpx, libwebp, snappy, re2, minizip, opus, lcms2, libxslt: BSD / MIT / zlib licenses.']
    if uses_db(csrc):
        lines += ['', 'DAO / ADO: SQLite (public domain), linked in.']
    from .driver import uses_openssl
    if target == 'linux' and uses_openssl(csrc):
        lines += ['', 'The cryptography of Windows (CryptoAPI, crypt32, bcrypt, ncrypt, SChannel): OpenSSL 3 (The OpenSSL',
                  'Project), Apache-2.0 (licenses/OpenSSL-Apache-2.0.txt), lib/libcrypto.so.3, lib/libssl.so.3 and',
                  'lib/ossl-modules/legacy.so, loaded as shared libraries. Source: https://github.com/openssl/openssl']
    from .driver import uses_d3d11
    if target == 'linux' and uses_d3d11(csrc):
        lines += ['', 'Direct3D 11: DXVK (Philip Rebohle and others), zlib license (licenses/d3d11/DXVK-zlib.txt, with the',
                  'MIT licenses of dxbc-spirv and libdisplay-info and the licenses of the headers of Vulkan, SPIR-V and',
                  'DirectX it was built with), lib/libdxvk_d3d11.so.0, lib/libdxvk_dxgi.so.0; vkd3d (the vkd3d project),',
                  'LGPL-2.1-or-later (licenses/d3d11/vkd3d-LICENSE.txt), lib/libvkd3d-utils.so.1, libvkd3d-shader.so.1,',
                  'libvkd3d.so.1, loaded as shared libraries that can be replaced. They need a Vulkan driver of the',
                  'computer. Source: https://github.com/doitsujin/dxvk, https://dl.winehq.org/vkd3d/source/',
                  '(the versions: LinBASIC Studio packaging/build-d3d11.sh).']
    if appimage:
        lines += ['', 'The AppImage: its runtime is of the AppImage project (https://github.com/AppImage/type2-runtime,',
                  'MIT; it contains libfuse, LGPL-2.1, licenses/LGPL-2.1.txt, squashfuse BSD-2-Clause and zstd BSD).']
    return '\n'.join(lines) + '\n'


def package_files(vbp, target, csrc, exe, added=(), removed=(), fmt=None):
    """VB6 "Included Files" (pd1-10, 11): the program, the files of its runtime (Linux: Qt too), the licenses,
    the files the user added; the ones the user unchecked (removed: their names) stay in the list, unchecked"""
    from .driver import find_runtime, runtime_files, uses_forms, uses_web
    files = [PackageFile(exe, os.path.basename(exe), 'program')]
    rt_files = runtime_files(csrc, find_runtime(), target, exe)
    for src, rel in rt_files:
        files.append(PackageFile(src, rel.replace(os.sep, '/'), 'runtime'))
    if target == 'linux' and uses_forms(csrc):
        qt = linux_qt_files([exe] + [s for s, _ in rt_files])
        for src, rel in qt:
            files.append(PackageFile(src, rel, 'qt'))
        files.append(PackageFile(None, 'qt.conf', 'qt', data=QT_CONF))
        if uses_web(csrc) and any(rel == 'lib/libvbweb.so' for _, rel in rt_files):
            for src, rel in linux_web_files(dict((os.path.basename(r), s) for s, r in qt)):
                files.append(PackageFile(src, rel, 'qt'))
    icu = any(f.kind == 'qt' and f.name.startswith('lib/libicu') for f in files)
    for src, rel in license_files(csrc, target, icu, fmt == 'appimage'):
        files.append(PackageFile(src, rel, 'license'))
    folder = os.path.dirname(os.path.abspath(vbp))
    for a in added:
        p = a if os.path.isabs(a) else os.path.join(folder, a)
        files.append(PackageFile(os.path.normpath(p), os.path.basename(p), 'added'))
    # Remote Server Files (Phase 65): the .VBR of a referenced component and its .TLB (VB6 puts both in the package
    # and registers them with CLIREG32 /t); an added .VBR brings its .TLB
    have = {f.name.lower() for f in files}
    pairs = []
    try:
        pairs = reference_vbrs(load_project(vbp))
    except Exception:                           # noqa: BLE001 - a project without references
        pairs = []
    for f in list(files):
        if f.kind == 'added' and f.name.lower().endswith('.vbr'):
            base = os.path.splitext(f.source)[0]
            pairs.append((None, next((base + e for e in ('.TLB', '.tlb') if os.path.exists(base + e)), None)))
    for vbr, tlb in pairs:
        for p in (vbr, tlb):
            if p and os.path.basename(p).lower() not in have:
                files.append(PackageFile(p, os.path.basename(p), 'remote'))
                have.add(os.path.basename(p).lower())
    gone = {r.lower() for r in removed}
    for f in files:
        if f.name.lower() in gone and f.kind != 'program':
            f.checked = False
    return files


# ---------------------------------------------------------------- Qt 6 for Linux
# qt.conf next to the program: Qt takes its plugins from plugins/ (the libraries: the DT_RPATH $ORIGIN/lib of the
# program, driver.PACKAGE_LIBDIR)
QT_CONF = b'[Paths]\nPrefix = .\nPlugins = plugins\n'
# the plugins a program of LinBASIC Studio needs: the window system (xcb; offscreen for tests and servers), OpenGL
# of xcb, the pictures it loads (LoadPicture: .gif, .ico, .jpg), the input of accented letters (compose, ibus)
QT_PLUGINS = ('platforms/libqxcb.so', 'platforms/libqoffscreen.so', 'xcbglintegrations/libqxcb-glx-integration.so',
              'xcbglintegrations/libqxcb-egl-integration.so', 'imageformats/libqgif.so', 'imageformats/libqico.so',
              'imageformats/libqjpeg.so', 'platforminputcontexts/libcomposeplatforminputcontextplugin.so',
              'platforminputcontexts/libibusplatforminputcontextplugin.so')
# the libraries that go with Qt: Qt itself, ICU, and the ones a computer without Qt may not have (Ubuntu:
# libxcb-cursor0 is missing on many); the C library, X11, OpenGL, fontconfig, glib ... are the system's
QT_DEPS = ('libQt6', 'libicu', 'libxcb-cursor', 'libxcb-icccm', 'libxcb-image', 'libxcb-keysyms', 'libxcb-render-util',
           'libxcb-util', 'libxcb-xkb', 'libxkbcommon', 'libdouble-conversion', 'libb2', 'libpcre2-16', 'libmd4c',
           'libts.so')


def ldd(path, siblings=False):
    """({name: file}, [names not found]) of the shared libraries of path, as the program would load them (the
    Qt of the AppImage of LinBASIC Studio when the IDE runs from it: LBVC_QT_LIBDIR); siblings: the libraries in
    the folder of path too (the ones that go into lib/ together: libdxvk_d3d11.so.0 needs libdxvk_dxgi.so.0)"""
    import subprocess
    env = dict(os.environ)
    qt = os.environ.get('LBVC_QT_LIBDIR')
    if qt:
        env['LD_LIBRARY_PATH'] = qt + (':' + env['LD_LIBRARY_PATH'] if env.get('LD_LIBRARY_PATH') else '')
    if siblings:
        d = os.path.dirname(os.path.abspath(path))
        env['LD_LIBRARY_PATH'] = env['LD_LIBRARY_PATH'] + ':' + d if env.get('LD_LIBRARY_PATH') else d
    r = subprocess.run(['ldd', path], capture_output=True, text=True, env=env)
    out, missing = {}, []
    for line in r.stdout.splitlines():
        name, sep, rest = line.strip().partition(' => ')
        if not sep:
            continue
        p = rest.rsplit(' (', 1)[0].strip()
        if p == 'not found':
            missing.append(name)
        else:
            out[name] = p
    return out, missing


def qt_plugin_dir(core):
    """the plugins of the Qt whose libQt6Core.so.6 is core"""
    import subprocess
    d = os.path.dirname(os.path.realpath(core))
    for c in (os.path.join(d, '..', 'plugins'), os.path.join(d, 'qt6', 'plugins')):
        if os.path.isdir(os.path.join(c, 'platforms')):
            return os.path.normpath(c)
    for cmd in (['qtpaths6', '--query', 'QT_INSTALL_PLUGINS'], ['qtpaths', '--plugin-dir']):
        try:
            p = subprocess.run(cmd, capture_output=True, text=True).stdout.strip()
        except OSError:
            continue
        if p and os.path.isdir(os.path.join(p, 'platforms')):
            return p
    raise SystemExit(f"lbvc: the plugins of the Qt 6 of {core} not found")


def linux_qt_files(objs):
    """[(file, name in the package)]: the Qt 6 a program with forms uses (lib/, plugins/), so that its package
    runs on a Linux without Qt"""
    libs = {}
    for o in objs:
        if o.endswith('.so') or os.access(o, os.X_OK):
            found, missing = ldd(o, siblings=True)
            if missing:
                raise SystemExit(f"lbvc: {os.path.basename(o)} needs {', '.join(missing)}, not found on this computer")
            libs.update(found)
    core = libs.get('libQt6Core.so.6')
    if not core:
        raise SystemExit("lbvc: the program does not use Qt 6 (libQt6Core.so.6): made without forms?")
    pdir = qt_plugin_dir(core)
    plugins = []
    for rel in QT_PLUGINS:
        p = os.path.join(pdir, rel)
        found, missing = ldd(p) if os.path.exists(p) else ({}, ['the file'])
        if not missing:
            plugins.append((p, 'plugins/' + rel))
            libs.update(found)
        elif rel == 'platforms/libqxcb.so':           # without it no window opens
            raise SystemExit(f"lbvc: {p}: {', '.join(missing)} not found (the X11 plugin of Qt 6)")
    out = [(p, 'lib/' + n) for n, p in sorted(libs.items()) if n.startswith(QT_DEPS)]
    return out + plugins


# the WebBrowser (Phase 34, runtime/forms/libvbweb.so): Qt WebEngine is Chromium - its process, its data, its
# locales, in the layout of a Qt prefix (vbweb.cpp web_env finds them next to the program), and the libraries of
# Chromium a Linux without it may not have (NSS, libvpx, libwebp, ...)
WEB_DEPS = ('libnss3', 'libnssutil3', 'libsmime3', 'libnspr4', 'libplc4', 'libplds4', 'libxkbfile', 'libevent-2',
            'libminizip', 'libopus', 'libvpx', 'libwebp', 'libwebpdemux', 'libwebpmux', 'libsharpyuv', 'libsnappy',
            'liblcms2', 'libxslt', 'libharfbuzz-subset', 'libduktape', 'libre2', 'libjsoncpp', 'libopenjp2',
            'libxshmfence', 'libXcomposite', 'libXdamage', 'libXtst', 'libXrandr')
NSS_MODULES = ('libsoftokn3.so', 'libfreebl3.so', 'libfreeblpriv3.so')   # NSS opens them from its own folder


def qt_query(name):
    import subprocess
    for cmd in (['qtpaths6', '--query', name], ['qmake6', '-query', name]):
        try:
            p = subprocess.run(cmd, capture_output=True, text=True).stdout.strip()
        except OSError:
            continue
        if p:
            return p
    return None


def linux_web_files(qt):
    """[(file, name in the package)]: Qt WebEngine for the WebBrowser of a program; qt: {library: file} of the
    Qt files of the package (libQt6WebEngineCore.so.6 among them)"""
    core = qt.get('libQt6WebEngineCore.so.6')
    if not core:
        raise SystemExit("lbvc: libvbweb.so does not use Qt WebEngine (libQt6WebEngineCore.so.6)")
    prefix = os.path.normpath(os.path.join(os.path.dirname(os.path.realpath(core)), '..'))
    if os.path.exists(os.path.join(prefix, 'libexec', 'QtWebEngineProcess')):      # a Qt of its own (the AppImage's)
        libexec, data, trans = os.path.join(prefix, 'libexec'), prefix, os.path.join(prefix, 'translations')
    else:                                                                            # the system's (qt6-webengine)
        libexec = qt_query('QT_INSTALL_LIBEXECS') or '/usr/lib/qt6/libexec'
        data = qt_query('QT_INSTALL_DATA') or '/usr/share/qt6'
        trans = qt_query('QT_INSTALL_TRANSLATIONS') or os.path.join(data, 'translations')
    proc = os.path.join(libexec, 'QtWebEngineProcess')
    if not os.path.exists(proc):
        raise SystemExit(f"lbvc: {proc} not found (the process of Qt WebEngine: sudo apt install qt6-webengine-dev)")
    out = [(proc, 'libexec/QtWebEngineProcess')]
    for sub, dest in ((os.path.join(data, 'resources'), 'resources'),
                      (os.path.join(trans, 'qtwebengine_locales'), 'translations/qtwebengine_locales')):
        if not os.path.isdir(sub):
            raise SystemExit(f"lbvc: {sub} not found (the data of Qt WebEngine)")
        for n in sorted(os.listdir(sub)):
            if os.path.isfile(os.path.join(sub, n)):
                out.append((os.path.join(sub, n), dest + '/' + n))
    found, missing = ldd(core)
    if missing:
        raise SystemExit(f"lbvc: {os.path.basename(core)} needs {', '.join(missing)}, not found on this computer")
    have = {os.path.basename(r) for r in qt}
    for n, p in sorted(found.items()):
        if n.startswith(WEB_DEPS) and n not in have:
            out.append((p, 'lib/' + n))
    nss = found.get('libnss3.so')
    if nss:
        d = os.path.dirname(os.path.realpath(nss))
        for m in NSS_MODULES:
            for c in (os.path.join(d, m), os.path.join(d, 'nss', m)):
                if os.path.exists(c):
                    out.append((c, 'lib/' + m))
                    break
    return out


# ---------------------------------------------------------------- AppImage (Linux)
PNG_SIG = b'\x89PNG\r\n\x1a\n'


def ico_to_png(data):
    """the largest picture of an .ico as a .png (an AppImage wants .png / .svg): the .ico of a form (Icon), with
    1, 4, 8, 24 or 32 bits a pixel and its AND mask, or a .png inside it"""
    import struct, zlib
    if data[:8] == PNG_SIG:
        return data
    best = None
    for i in range(struct.unpack_from('<H', data, 4)[0]):
        w, h, _, _, _, bpp, size, off = struct.unpack_from('<BBBBHHII', data, 6 + 16 * i)
        key = ((w or 256) * (h or 256), bpp)
        if best is None or key > best[0]:
            best = (key, size, off)
    img = data[best[2]:best[2] + best[1]]
    if img[:8] == PNG_SIG:
        return img
    hsz, w, bh, _, bpp = struct.unpack_from('<IiiHH', img, 0)
    used = struct.unpack_from('<I', img, 32)[0]
    h = abs(bh) // 2
    p, pal = hsz, []
    if bpp <= 8:
        for k in range(used or (1 << bpp)):
            b, g, r = img[p + 4 * k:p + 4 * k + 3]
            pal.append((r, g, b))
        p += 4 * (used or (1 << bpp))
    stride, mstride = ((w * bpp + 31) // 32) * 4, ((w + 31) // 32) * 4
    xor, mask = img[p:p + stride * h], img[p + stride * h:p + stride * h + mstride * h]
    alpha = bpp == 32 and any(xor[i + 3] for i in range(0, len(xor), 4))
    raw = bytearray()
    for y in range(h):
        src = h - 1 - y                         # a DIB is bottom-up
        raw.append(0)
        for x in range(w):
            if bpp == 32:
                b, g, r, a = xor[src * stride + 4 * x:src * stride + 4 * x + 4]
            elif bpp == 24:
                b, g, r = xor[src * stride + 3 * x:src * stride + 3 * x + 3]
                a = 255
            else:
                byte = xor[src * stride + (x * bpp) // 8]
                idx = (byte >> (8 - bpp - (x * bpp) % 8)) & ((1 << bpp) - 1)
                r, g, b = pal[idx] if idx < len(pal) else (0, 0, 0)
                a = 255
            if not alpha:
                a = 255
                if mask and (mask[src * mstride + x // 8] >> (7 - x % 8)) & 1:
                    a = 0
            raw += bytes((r, g, b, a))

    def chunk(kind, d):
        return struct.pack('>I', len(d)) + kind + d + struct.pack('>I', zlib.crc32(kind + d) & 0xffffffff)
    return PNG_SIG + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + \
        chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b'')


def project_icon(vbp, project=None):
    """the icon of the program as a .png: the Icon of the IconForm of the .vbp (VB6's Make: "Icon"), else of
    the startup form; without one the icon of LinBASIC Studio"""
    import struct
    from .driver import SRC_ROOT
    from .project import load_source
    from .project.source import FrxRef
    from .project.frx import FrxStore
    from .project.fsutil import ci_path
    project = project or load_project(vbp)
    want = (project.get('IconForm') or project.startup or '').strip('"').lower()
    for kind, _, rel in project.members():
        if kind != 'Form':
            continue
        path = project.resolve(rel)
        try:
            sf = load_source(path)
        except (OSError, ValueError):
            continue
        if not sf.root or (sf.name or '').lower() != want:
            continue
        v = sf.root.get('Icon')
        if isinstance(v, FrxRef):
            try:
                fmt, img = FrxStore.load(ci_path(os.path.join(os.path.dirname(path), v.file))).picture(v.offset)
                if fmt == 'ico' or img[:8] == PNG_SIG:
                    return ico_to_png(img)
            except (OSError, ValueError, IndexError, TypeError, struct.error):
                pass
        break
    with open(os.path.join(SRC_ROOT, 'ide', 'lbstudio', 'res', 'linbasic-studio-256.png'), 'rb') as f:
        return f.read()


def appimage_tools():
    """(appimagetool, the type2 runtime or None): LBVC_APPIMAGETOOL / LBVC_APPIMAGE_RUNTIME, runtime/appimage (the
    AppImage of LinBASIC Studio carries them), build/tools (packaging/build-appimage.sh), appimagetool in PATH"""
    from .driver import SRC_ROOT, find_runtime
    tool = os.environ.get('LBVC_APPIMAGETOOL')
    rtf = os.environ.get('LBVC_APPIMAGE_RUNTIME')
    for d in (os.path.join(find_runtime(), 'appimage'), os.path.join(SRC_ROOT, 'build', 'tools')):
        if not tool and os.path.exists(os.path.join(d, 'appimagetool')):
            tool = os.path.join(d, 'appimagetool')
        if not rtf and os.path.exists(os.path.join(d, 'runtime-x86_64')):
            rtf = os.path.join(d, 'runtime-x86_64')
    return tool or shutil.which('appimagetool'), rtf


APPRUN = """#!/bin/sh
# the AppImage of a program made with LinBASIC Studio: App.Path is the folder of the .AppImage file
HERE="$(dirname "$(readlink -f "$0")")"
[ -n "$APPIMAGE" ] && export VBRT_APP_PATH="$(dirname "$APPIMAGE")"
exec "$HERE/usr/bin/{name}" "$@"
"""


def make_appimage(app_files, added, out_dir, name, title, icon, console):
    """an AppImage of the files of the program (app_files: the folder made as for a .tar.gz) -> its path"""
    import subprocess, tempfile
    tool, rtf = appimage_tools()
    if not tool:
        raise SystemExit("lbvc: appimagetool not found (LinBASIC Studio carries it in its AppImage; from the source: "
                         "packaging/build-appimage.sh fetches it into build/tools, or set LBVC_APPIMAGETOOL)")
    with tempfile.TemporaryDirectory(prefix='lbvc-') as td:
        appdir = os.path.join(td, 'AppDir')
        shutil.copytree(app_files, os.path.join(appdir, 'usr', 'bin'))
        for a in added:
            p = os.path.join(appdir, 'usr', 'bin', a)
            if os.path.exists(p):
                os.remove(p)                    # next to the .AppImage, where App.Path is
        with open(os.path.join(appdir, 'AppRun'), 'w') as f:
            f.write(APPRUN.format(name=name))
        os.chmod(os.path.join(appdir, 'AppRun'), 0o755)
        safe = title.replace('\n', ' ').strip() or name
        with open(os.path.join(appdir, name + '.desktop'), 'w') as f:
            f.write(f'[Desktop Entry]\nType=Application\nName={safe}\nExec={name}\nIcon={name}\n'
                    f'Terminal={"true" if console else "false"}\nCategories=Utility;\n')
        for n in (name + '.png', '.DirIcon'):
            with open(os.path.join(appdir, n), 'wb') as f:
                f.write(icon)
        out = os.path.join(out_dir, f'{name}-x86_64.AppImage')
        env = {k: v for k, v in os.environ.items() if k not in ('APPIMAGE', 'APPDIR', 'ARGV0', 'OWD')}
        env.update(ARCH='x86_64', APPIMAGE_EXTRACT_AND_RUN='1')
        if 'LD_LIBRARY_PATH_ORIG' in env:       # the IDE of the AppImage: not its Qt for the tools
            env['LD_LIBRARY_PATH'] = env['LD_LIBRARY_PATH_ORIG']
        else:
            env.pop('LD_LIBRARY_PATH', None)
        cmd = [tool, '--no-appstream'] + (['--runtime-file', rtf] if rtf else []) + [appdir, out]
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        if r.returncode != 0 or not os.path.exists(out):
            raise SystemExit(f"lbvc: appimagetool failed:\n{r.stdout}{r.stderr}")
    return out


# ---------------------------------------------------------------- building it
def build_package(vbp, target, folder, fmt, files, csrc, title):
    """the folder <folder>/<program>-<target>/ and its archive (an AppImage: the folder has the .AppImage, the
    files the user added and the licenses); -> (folder of the program, archive or None, report)"""
    exe = files[0].source
    name = os.path.splitext(os.path.basename(exe))[0]
    os.makedirs(folder, exist_ok=True)
    app = os.path.join(folder, f'{name}-{target}')
    shutil.rmtree(app, ignore_errors=True)
    os.makedirs(app)
    missing = [f for f in files if f.checked and f.data is None and not os.path.exists(f.source)]
    if missing:
        raise SystemExit('lbvc: not found: ' + ', '.join(f.source for f in missing))
    for f in files:
        if not f.checked:
            continue
        dst = os.path.join(app, f.name.replace('/', os.sep))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        if f.data is not None:
            with open(dst, 'wb') as o:
                o.write(f.data)
        else:
            shutil.copy2(f.source, dst)         # a symbolic link (libQt6Core.so.6): the file it names
    qt_libs = [f.name[4:] for f in files if f.checked and f.kind == 'qt' and f.name.startswith('lib/')]
    with open(os.path.join(app, 'licenses', LICENSE_NOTE), 'w', encoding='utf-8', newline='\r\n' if target != 'linux' else '\n') as f:
        f.write(license_note(csrc, target, title, qt_libs, fmt == 'appimage'))
    archive = None
    if fmt == 'appimage':
        from .driver import uses_forms
        added = [f.name for f in files if f.checked and f.kind == 'added']
        staged = app + '.files'
        shutil.rmtree(staged, ignore_errors=True)
        os.rename(app, staged)
        os.makedirs(app)
        try:
            for a in added:
                shutil.copy2(os.path.join(staged, a), os.path.join(app, a))
            shutil.copytree(os.path.join(staged, 'licenses'), os.path.join(app, 'licenses'))
            archive = make_appimage(staged, added, app, name, title,
                                    project_icon(vbp), not uses_forms(csrc))
        finally:
            shutil.rmtree(staged, ignore_errors=True)
    if fmt == 'zip':
        archive = os.path.join(folder, f'{name}-{target}.zip')
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
            for root, _, names in os.walk(app):
                for n in sorted(names):
                    p = os.path.join(root, n)
                    z.write(p, os.path.relpath(p, folder))
    elif fmt == 'tar.gz':
        archive = os.path.join(folder, f'{name}-{target}.tar.gz')
        with tarfile.open(archive, 'w:gz') as t:
            t.add(app, arcname=os.path.basename(app))
    return app, archive, report(vbp, target, app, archive, files, csrc)


def report(vbp, target, app, archive, files, csrc):
    """VB6 "Packaging Report" (pd1-21)"""
    from .driver import uses_forms
    exe = os.path.basename(files[0].source)
    lines = []
    if archive and archive.endswith('.AppImage'):
        lines.append(f"The AppImage of your application has been built as '{archive}'.")
        lines.append('')
        lines.append('Copy it, with the files next to it, anywhere on the other computer and run it; its App.Path is '
                     'the folder it is in.')
    elif archive:
        lines.append(f"The portable package of your application has been built as '{archive}'.")
        lines.append('')
        lines.append(f"The folder '{app}' has the same files, unpacked.")
    else:
        lines.append(f"The portable package of your application has been built in the folder '{app}'.")
    lines.append('')
    if archive and archive.endswith('.AppImage'):
        pass
    elif target == 'linux':
        lines.append(f'Copy the folder (or unpack the archive) anywhere on the other computer and run {exe} in it.')
        if uses_forms(csrc) and not any(f.checked and f.kind == 'qt' and f.name.startswith('lib/') for f in files):
            lines.append('The program needs Qt 6 on the computer that runs it (Ubuntu: sudo apt install libqt6widgets6).')
    elif exe.lower().endswith(('.dll', '.ocx')) or any(f.name == 'register.cmd' for f in files):
        lines.append(f'Copy the folder (or unpack the archive) anywhere on the other computer and run register.cmd in '
                     f'it: {exe} is a COM server, registered for all users when register.cmd runs as administrator, '
                     f'else for the user alone. unregister.cmd removes it again.')
    else:
        lines.append(f'Copy the folder (or unpack the archive) anywhere on the other computer and run {exe} in it; '
                     'nothing has to be installed.')
    n = sum(1 for f in files if f.checked)
    lines.append('')
    lines.append(f'Files: {n}')
    for f in files:
        if f.checked:
            lines.append(f'  {f.name}')
    skipped = [f for f in files if not f.checked]
    if skipped:
        lines.append('Left out:')
        lines += [f'  {f.name}' for f in skipped]
    return '\n'.join(lines) + '\n'


def run(vbp, target, folder=None, fmt=None, add=(), remove=(), recompile='auto', script=None, codepage='cp1252',
        log=print):
    """lbvc --package: -> the report. recompile: auto (VB6's question answered Yes when a source is newer than
    the program, or there is none), yes, no"""
    from .driver import compile_project, build_exe, find_runtime, COMPONENT_TYPES, build_server_windows
    vbp = os.path.abspath(vbp)
    project = load_project(vbp, codepage)
    # a COM server for Windows (Phase 21): the .dll / .ocx / .exe of an ActiveX project, with register.cmd
    server = target != 'linux' and project.type.lower() in COMPONENT_TYPES
    if project.type.lower() in ('oledll', 'control') and not server:
        raise SystemExit(f"lbvc: {COMPONENT_TYPES[project.type.lower()]} has no program of its own to package "
                         f"for Linux (its programs compile it into themselves); for Windows it is a COM server")
    pdir = os.path.dirname(vbp)
    settings = Settings.load(vbp)
    script = script or settings.recent or DEFAULT_SCRIPT
    old = settings.get(script)
    fmt = fmt or old.get('Format') or default_format(target)
    if fmt not in FORMATS:
        raise SystemExit(f"lbvc: --format {fmt}: folder, zip, tar.gz or appimage")
    if fmt == 'appimage' and target != 'linux':
        raise SystemExit("lbvc: --format appimage: a program for Linux (--target linux)")
    folder = folder or old.get('PackageFolder') or 'Package'
    folder = folder if os.path.isabs(folder) else os.path.join(pdir, folder)
    added = list(old.get('added', [])) + [rel_to(a, pdir) for a in add if rel_to(a, pdir) not in old.get('added', [])]
    removed = list(old.get('removed', [])) + [r for r in remove if r not in old.get('removed', [])]
    exe = exe_path(vbp, target, project)
    csrc, _ = compile_project([vbp], codepage, com_syskind=(3 if target == 'win64' else 1) if server else 0)
    stale = stale_sources(vbp, exe)
    made_for = program_target(exe)
    if made_for not in (None, target):          # a program for another system is never packaged (E8)
        if recompile == 'no':
            raise SystemExit(f"lbvc: {exe} is a program for {made_for}, not {target}; make it again "
                             f"(--recompile yes)")
        recompile = 'yes'
    if recompile == 'yes' or (recompile == 'auto' and stale):
        if stale and os.path.exists(exe):
            log("lbvc: newer than the program: " + ', '.join(os.path.relpath(s, pdir) for s in stale))
        log(f"lbvc: making {exe}")
        if server:
            build_server_windows(csrc, exe, find_runtime(), target)
        else:
            build_exe(csrc, exe, find_runtime(), target=target)
    elif not os.path.exists(exe):
        raise SystemExit(f"lbvc: {exe} not found (make the program first, or --recompile yes)")
    if target == 'linux':
        from .driver import uses_forms, PACKAGE_LIBDIR
        with open(exe, 'rb') as f:
            if uses_forms(csrc) and PACKAGE_LIBDIR.encode() not in f.read():
                raise SystemExit(f"lbvc: {exe} was made by an older LinBASIC Studio: it would not find the Qt of "
                                 f"its package; make it again (--recompile yes)")
    files = package_files(vbp, target, csrc, exe, added, removed, fmt)
    if server:                                  # (the runtime is linked into the server: no vbrt.dll ...)
        files = [f for f in files if not (f.kind == 'runtime' and f.name.lower() in ('vbrt.dll', 'vbdb.dll', 'vbforms.dll'))]
    vbrs = [f for f in files if f.checked and f.name.lower().endswith('.vbr')]
    if vbrs and target != 'linux':              # (Phase 65: the remote servers registered by register.cmd)
        srv = None
        if server:                              # (the server of the package registered first)
            r, u = register_scripts(exe)
            srv = (r.data.decode().split('\r\n')[3], u.data.decode().split('\r\n')[3])
        files += remote_scripts(files, dict(old.get('remote', {})), srv)
    elif server:
        files += register_scripts(exe)
    title = project.get('Title') or project.name
    app, archive, rep = build_package(vbp, target, folder, fmt, files, csrc, title)
    settings.put(script, {'Target': target, 'Format': fmt, 'PackageFolder': rel_to(folder, pdir),
                          'added': added, 'removed': removed, 'remote': dict(old.get('remote', {}))})
    settings.save()
    return rep

