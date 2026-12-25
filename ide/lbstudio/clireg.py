# LinBASIC Studio - Client Registration of a remote server (Phase 65), as CLIREG32 of VB6 Enterprise
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Client Registration: registers on a client computer the classes of an ActiveX component that runs on another
computer, from the .VBR its Remote Server Files wrote (Project Properties -> Component), as CLIREG32 does (oracle
VB-TESTS/DEV-65/reg: the registry before and after each switch).

    python3 -m lbstudio.clireg <VBRFile> [-s address] [-p protocol] [-a 0..6] [-t typelib] [-d] [-u] [-q] [-l]
                                         [-nologo] [-h | -?]

-s the network address of the server, -p its RPC protocol (ncacn_ip_tcp ...), -a the authentication level, -t the
type library to register (the .TLB beside the .VBR), -d DCOM instead of Remote Automation, -u uninstall, -q no
dialogs, -l the error into CLIREG.LOG (the current folder), -nologo no copyright box; switches start with - or /.
Without -q the Remote Transport dialog asks for the transport, the address and the protocol.

What it writes (as CLIREG32): the lines of the .VBR, except the Typelib keys (a type library is registered only with
-t, as RegisterTypeLib registers it: TypeLib, HELPDIR, the interfaces with their names and marshallers) and the
names of the interfaces; the LocalServer32 of a class becomes, for Remote Automation, InprocServer32 = the
Automation proxy (<system>\\autprx32.dll, ThreadingModel Apartment) with NetworkAddress, ProtocolSequence and
AuthenticationLevel (with -a only), a LocalServer32 already there kept as _LocalServer32; for DCOM, AppID = the CLSID
with HKCR\\AppID\\{CLSID} RemoteServerName. -u deletes the ProgIDs and the classes that have a LocalServer32 line
(the interfaces, the AppID keys and the classes that cannot be created stay, as CLIREG32 leaves them).

On Linux the keys go to the registry file of LinBASIC Studio (regstore.py), where the runtime finds a class
registered for Remote Automation. The texts of the messages are our own."""
import os
import sys

from . import regstore

TITLE = "Client Registration"
VERSION = "1.0"
LOGO = ("LinBASIC Studio Client Registration of remote servers, version %s.\n"
        "Registers the classes of a .VBR file for Remote Automation or DCOM." % VERSION)
USAGE = ("Usage: clireg <VBRFile> [options]\n"
         "Options:\n"
         "-s <s>\tThe network address of the server.\n"
         "-p <p>\tThe network protocol.\n"
         "-a <a>\tThe authentication level (0 to 6).\n"
         "-t <t>\tThe type library file to register.\n"
         "-d\tDCOM (instead of Remote Automation).\n"
         "-u\tUninstall the .VBR file.\n"
         "-q\tQuiet: no dialogs.\n"
         "-l\tWrite an error into the file CLIREG.LOG.\n"
         "-nologo\tNo copyright box.\n"
         "-h, -?\tThis text.")
# the messages (CLIREG32's cases, our words)
E_PROTOCOL = "A network protocol is needed (-p)."
E_ADDRESS = "A network address is needed (-s)."
E_NOT_VBR = "This is not a remote server file of Visual Basic 4 or 5 (.VBR)."
E_NO_VBR = "No .VBR file was given on the command line."
E_SWITCH = "Invalid -%s switch."
E_UNKNOWN = "Unknown switch."
E_TOO_MANY = "More than one .VBR file was given on the command line."
E_OPEN = "The .VBR file could not be opened."
E_AUTH = "Invalid authentication level on the command line (0 to 6)."
E_TLB_LOAD = 'The type library file could not be loaded: "%s"'
E_TLB_FIND = 'Type library file not found: "%s"'
E_REGISTRY = "Registry error: %s"
E_DIALOG = "Fill in all the fields of the dialog."
AUTOMATION_PROXY = "autprx32.dll"
HEADERS = ('VB5SERVERINFO', 'VB4SERVERINFO')
EXIT_ARGS, EXIT_OK = 1, 0                       # (CLIREG32: 1 for the errors of the command line, else 0)


class Options:
    def __init__(self):
        self.vbr = None
        self.server = None
        self.protocol = None
        self.auth = None
        self.typelib = None
        self.dcom = False
        self.uninstall = False
        self.quiet = False
        self.log = False
        self.nologo = False
        self.help = False


class CliregError(Exception):
    def __init__(self, msg, code=EXIT_OK):
        super().__init__(msg)
        self.msg, self.code = msg, code


def parse_args(argv):
    """the command line of CLIREG32 (oracle: -sSRV joined is an invalid -s switch, a second file an error, -a outside 0..6
    an error; all with the exit code 1)"""
    o = Options()
    i = 0
    while i < len(argv):
        a = argv[i]
        # (a switch: -x, or /x as on Windows - a path of Linux that begins with / is a file)
        if len(a) > 1 and (a[0] == '-' or (a[0] == '/' and '/' not in a[1:] and len(a) <= 8 and not os.path.exists(a))):
            sw = a[1:].lower()
            if sw in ('s', 'p', 'a', 't'):
                if i + 1 >= len(argv):
                    raise CliregError(E_SWITCH % sw, EXIT_ARGS)
                v = argv[i + 1]
                i += 1
                if sw == 's':
                    o.server = v
                elif sw == 'p':
                    o.protocol = v
                elif sw == 't':
                    o.typelib = v
                else:
                    if not v.isdigit() or not 0 <= int(v) <= 6:
                        raise CliregError(E_AUTH, EXIT_ARGS)
                    o.auth = int(v)
            elif sw == 'd':
                o.dcom = True
            elif sw == 'u':
                o.uninstall = True
            elif sw == 'q':
                o.quiet = True
            elif sw == 'l':
                o.log = True
            elif sw == 'nologo':
                o.nologo = True
            elif sw in ('h', '?'):
                o.help = True
            elif sw[:1] in ('s', 'p', 'a', 't'):
                raise CliregError(E_SWITCH % sw[0], EXIT_ARGS)
            else:
                raise CliregError(E_UNKNOWN, EXIT_ARGS)
        else:
            if o.vbr is not None:
                raise CliregError(E_TOO_MANY, EXIT_ARGS)
            o.vbr = a
        i += 1
    return o


# ---------------------------------------------------------------- the .VBR
def read_vbr(path):
    """[(key path below HKEY_CLASSES_ROOT, value name or '', value)] of a .VBR; the header lines (VERSION=,
    APPDESCRIPTION=) apart: {'VERSION': ..., 'APPDESCRIPTION': ...}"""
    try:
        data = open(path, 'rb').read()
    except OSError:
        raise CliregError(E_OPEN)
    lines = data.decode('cp1252', 'replace').splitlines()
    if not lines or lines[0].strip().upper() not in HEADERS:
        raise CliregError(E_NOT_VBR)
    head, entries = {}, []
    for ln in lines[1:]:
        ln = ln.strip()
        if not ln:
            continue
        if ln.upper().startswith('HKEY_CLASSES_ROOT\\') and ' = ' in ln:
            key, _, value = ln.partition(' = ')
            key = key[len('HKEY_CLASSES_ROOT\\'):]
            name = ''
            if key.endswith('"') and '\\"' in key:          # ...\Typelib\"version" = 1.0: a named value
                key, _, name = key[:-1].rpartition('\\"')
            entries.append((key, name, value))
        elif '=' in ln and not ln.upper().startswith('HKEY_'):
            k, _, v = ln.partition('=')
            head[k.strip().upper()] = v
        # (another line: ignored, as CLIREG32 does)
    return head, entries


def system_dir():
    if os.name == 'nt':
        return os.path.join(os.environ.get('SystemRoot', r'C:\Windows'), 'system32')
    return r'C:\Windows\system32'           # (Linux: the registry file keeps the path the proxy has on Windows)


# ---------------------------------------------------------------- registration
def _k(rest):
    return 'HKEY_CLASSES_ROOT\\' + rest


def register(entries, opts, reg):
    """the keys of the .VBR for Remote Automation (default) or DCOM (opts.dcom)"""
    for key, name, value in entries:
        parts = key.split('\\')
        top = parts[0].lower()
        if top == 'typelib':
            continue                            # (a type library: with -t only)
        if top == 'interface' and len(parts) == 2 and not name:
            continue                            # (the names of the interfaces: CLIREG32 does not write them)
        if top == 'clsid' and len(parts) == 3 and parts[2].lower() in ('localserver32', 'localserver') and not name:
            clsid = '\\'.join(parts[:2])
            if opts.dcom:
                reg.set(_k(clsid), 'AppID', parts[1])
                reg.set(_k('AppID\\' + parts[1]), 'RemoteServerName', opts.server or '')
            else:
                old = _k(clsid + '\\LocalServer32')
                if reg.exists(old):                 # (the server registered on this computer too: kept aside)
                    for vn, vv in reg.values(old):
                        reg.set(_k(clsid + '\\_LocalServer32'), vn, vv)
                    reg.delete_key(old)
                ip = _k(clsid + '\\InprocServer32')
                reg.set(ip, '', system_dir() + '\\' + AUTOMATION_PROXY)
                reg.set(ip, 'ThreadingModel', 'Apartment')
                reg.set(_k(clsid + '\\NetworkAddress'), '', opts.server or '')
                reg.set(_k(clsid + '\\ProtocolSequence'), '', opts.protocol or '')
                if opts.auth is not None:
                    reg.set(_k(clsid + '\\AuthenticationLevel'), '', str(opts.auth))
            continue
        reg.set(_k(key), name, value)


def unregister(entries, opts, reg):
    """-u: the ProgIDs and the classes that have a LocalServer32 line, as CLIREG32 removes them"""
    for key, name, value in entries:
        parts = key.split('\\')
        top = parts[0].lower()
        if top in ('typelib', 'interface', 'appid'):
            continue
        if top == 'clsid':
            if len(parts) == 3 and parts[2].lower() in ('localserver32', 'localserver'):
                reg.delete_key(_k('CLSID\\' + parts[1]))
            continue
        reg.delete_key(_k(parts[0]))           # (a ProgID)


# ---------------------------------------------------------------- the type library (-t), as RegisterTypeLib
def _tlb(path):
    import importlib
    try:
        typelib = importlib.import_module('lbvc.typelib')
    except ImportError:
        here = os.path.dirname(os.path.abspath(__file__))
        sys.path.insert(0, os.path.join(here, '..', '..', 'compiler'))
        typelib = importlib.import_module('lbvc.typelib')
    if not os.path.isfile(path):
        raise CliregError(E_TLB_FIND % path)
    try:
        data = open(path, 'rb').read()
        if data[:2] == b'MZ':
            data = typelib.extract_typelib_resource(data, 1)
        return typelib.TypeLib(data)
    except Exception:                           # noqa: BLE001 - not a type library
        raise CliregError(E_TLB_LOAD % path)


PS_DISPATCH = '{00020420-0000-0000-C000-000000000046}'
PS_OLEAUT = '{00020424-0000-0000-C000-000000000046}'


def register_typelib(path, reg):
    """TypeLib\\{guid}\\{version} = its description, \\{lcid}\\win32 = the file, FLAGS, HELPDIR (empty); the interfaces:
    their names, marshallers (PSOAInterface for a dual / oleautomation one, PSDispatch for a dispinterface) and
    library - what RegisterTypeLib writes (oracle DEV-65/reg/06)"""
    _register_typelib_as(path, os.path.abspath(path) if os.name == 'nt' else path, reg)


def unregister_typelib(path, reg):
    """UnRegisterTypeLib: the library's version key and its interfaces (oracle DEV-65/reg/07)"""
    lib = _tlb(path)
    ver = '%x.%x' % tuple(lib.version)
    reg.delete_key(_k(f'TypeLib\\{lib.guid}\\{ver}'))
    if not reg.subkeys(_k(f'TypeLib\\{lib.guid}')):
        reg.delete_key(_k(f'TypeLib\\{lib.guid}'))
    for t in lib.types:
        if t.kind in ('dispatch', 'interface') and t.guid:
            reg.delete_key(_k(f'Interface\\{t.guid}'))


# ---------------------------------------------------------------- the whole run
def protocols():
    """the RPC protocols of this computer for the dialog (CLIREG32 lists HKLM\\...\\Rpc\\ClientProtocols, sorted)"""
    names = []
    if os.name == 'nt':
        try:
            import winreg
            k = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'SOFTWARE\Microsoft\Rpc\ClientProtocols')
            i = 0
            while True:
                try:
                    names.append(winreg.EnumValue(k, i)[0])
                except OSError:
                    break
                i += 1
        except OSError:
            pass
    return sorted(set(names or ['ncacn_ip_tcp', 'ncacn_np', 'ncacn_http', 'ncadg_ip_udp']))


def run(opts, reg=None, ui=None):
    """carries out the options (the dialog of ui first, without -q): (exit code, message or None)"""
    if opts.vbr is None:
        raise CliregError(E_NO_VBR)
    head, entries = read_vbr(opts.vbr)
    reg = reg or regstore.open_registry()
    try:
        if opts.uninstall:
            unregister(entries, opts, reg)
            if opts.typelib:
                unregister_typelib(opts.typelib, reg)
            reg.flush()
            return EXIT_OK
        if not opts.quiet and ui is not None:
            r = ui(opts)
            if r is None:                       # (Cancel)
                return EXIT_OK
        if not opts.dcom and not opts.server:
            raise CliregError(E_ADDRESS, EXIT_ARGS)
        if not opts.dcom and not opts.protocol:
            raise CliregError(E_PROTOCOL, EXIT_ARGS)
        if opts.dcom and not opts.server:
            raise CliregError(E_ADDRESS, EXIT_ARGS)
        register(entries, opts, reg)
        if opts.typelib:
            register_typelib(opts.typelib, reg)
        reg.flush()
    except regstore.RegError as e:
        raise CliregError(E_REGISTRY % e)
    return EXIT_OK


# ---------------------------------------------------------------- the same as commands of cmd.exe (the packages)
class CmdRecorder:
    """a registry that writes nothing: it turns what clireg does into lines of reg.exe for the register.cmd /
    unregister.cmd of a portable package (the Package and Deployment Wizard, Phase 65: VB6's setup runs CLIREG32
    /s /p /a /nologo /t X.TLB [/d] X.VBR for each remote server of the package; a portable package has no setup
    program and no CLIREG32: its register.cmd does the same with reg.exe). Values may hold the variables of the
    script (%SRV1%, %~dp0) - written as they are; other % doubled. %R32% selects the 32-bit registry on Windows of
    64 bits, where the Remote Automation proxy and VB6's programs are"""

    def __init__(self, raw=()):
        self.lines = []
        self.raw = set(raw)                     # (values that carry variables of the script)

    @staticmethod
    def _key(path):
        root, rest = regstore.split(path)
        short = {'HKEY_CLASSES_ROOT': 'HKCR', 'HKEY_LOCAL_MACHINE': 'HKLM', 'HKEY_CURRENT_USER': 'HKCU'}[root]
        return f'{short}\\{rest}'.replace('%', '%%')

    def _val(self, v):
        s = str(v)
        if s in self.raw:
            return s.replace('"', '\\"')
        return s.replace('%', '%%').replace('"', '\\"')

    def exists(self, path):
        return False

    def values(self, path):
        return []

    def subkeys(self, path):
        return []

    def get(self, path, name=''):
        return None

    def set(self, path, name, value):
        v = f'/ve' if not name else f'/v "{name}"'
        t = ' /t REG_DWORD' if isinstance(value, int) else ''
        self.lines.append(f'reg add "{self._key(path)}" {v}{t} /d "{self._val(value)}" /f %R32% >nul')

    def create(self, path):
        self.lines.append(f'reg add "{self._key(path)}" /f %R32% >nul')

    def delete_value(self, path, name):
        v = '/va' if not name else f'/v "{name}"'
        self.lines.append(f'reg delete "{self._key(path)}" {v} /f %R32% >nul 2>&1')

    def delete_key(self, path):
        self.lines.append(f'reg delete "{self._key(path)}" /f %R32% >nul 2>&1')

    def flush(self):
        pass


def cmd_lines(vbr, tlb, transport, server, protocol, auth, n=1, uninstall=False):
    """the lines of register.cmd (or unregister.cmd) for one remote server of a package: vbr, tlb the files (in the
    package folder: %~dp0<name>); server '' asks for it when the script runs (set /p), as VB6's setup asks"""
    head, entries = read_vbr(vbr)
    o = Options()
    o.dcom = transport.lower() == 'dcom'
    o.server = f'%SRV{n}%'
    o.protocol = protocol or 'ncacn_ip_tcp'
    o.auth = auth
    tname = os.path.basename(tlb) if tlb else None
    tpath = f'%~dp0{tname}' if tname else None
    rec = CmdRecorder(raw={o.server, tpath})
    lines = [f'rem {os.path.basename(vbr)}: ' + ('removed' if uninstall else
                                                ('DCOM' if o.dcom else 'Remote Automation (' + o.protocol + ')'))]
    if uninstall:
        unregister(entries, o, rec)
        if tlb:
            _typelib_lines(tlb, tpath, rec, remove=True)
        return lines + rec.lines
    lines.append(f'set SRV{n}={server or ""}')
    lines.append(f'if "%SRV{n}%"=="" set /p SRV{n}=The network address of the server of {os.path.basename(vbr)}: ')
    for key, name, value in entries:            # (a class registered here too: its LocalServer32 kept aside)
        parts = key.split('\\')
        if not o.dcom and parts[0].lower() == 'clsid' and len(parts) == 3 and parts[2].lower() == 'localserver32':
            k = rec._key(_k('CLSID\\' + parts[1]))
            lines.append(f'for /f "tokens=2,*" %%a in (\'reg query "{k}\\LocalServer32" /ve %R32% 2^>nul ^| '
                         f'find "REG_"\') do reg add "{k}\\_LocalServer32" /ve /d "%%b" /f %R32% >nul')
            lines.append(f'reg delete "{k}\\LocalServer32" /f %R32% >nul 2>&1')
    register(entries, o, rec)
    if tlb:
        _typelib_lines(tlb, tpath, rec)
    return lines + [l.replace('C:\\Windows\\system32\\' + AUTOMATION_PROXY, '%SystemRoot%\\system32\\' + AUTOMATION_PROXY)
                    for l in rec.lines]


def _typelib_lines(tlb, tpath, rec, remove=False):
    lib = _tlb(tlb)
    if remove:
        ver = '%x.%x' % tuple(lib.version)
        rec.delete_key(_k(f'TypeLib\\{lib.guid}\\{ver}'))
        for t in lib.types:
            if t.kind in ('dispatch', 'interface') and t.guid:
                rec.delete_key(_k(f'Interface\\{t.guid}'))
        return
    _register_typelib_as(tlb, tpath, rec)


def _register_typelib_as(real, shown, reg):
    lib = _tlb(real)
    ver = '%x.%x' % tuple(lib.version)
    base = _k(f'TypeLib\\{lib.guid}\\{ver}')
    reg.set(base, '', lib.helpstring or '')
    syskind = {0: 'win16', 1: 'win32', 2: 'mac', 3: 'win64'}.get(getattr(lib, 'syskind', 1), 'win32')
    lcid2 = int.from_bytes(lib.d[16:20], 'little') if len(getattr(lib, 'd', b'')) >= 20 else 0
    reg.set(base + f'\\{lcid2:x}\\{syskind}', '', shown)
    reg.set(base + '\\FLAGS', '', str(getattr(lib, 'libflags', 0) or 0))
    reg.set(base + '\\HELPDIR', '', '')
    for t in lib.types:
        if t.kind not in ('dispatch', 'interface') or not t.guid:
            continue
        ik = _k(f'Interface\\{t.guid}')
        reg.set(ik, '', t.name)
        ps = PS_OLEAUT if (t.kind == 'interface' or (t.flags & 0x140)) else PS_DISPATCH
        reg.set(ik + '\\ProxyStubClsid', '', ps)
        reg.set(ik + '\\ProxyStubClsid32', '', ps)
        tk = ik + '\\TypeLib'
        reg.set(tk, '', lib.guid)
        vname = next((n for n, _v in reg.values(tk) if n.lower() == 'version'), 'Version')   # (the VBR's spelling)
        reg.set(tk, vname, ver)


def write_log(msg):
    try:
        with open('CLIREG.LOG', 'w', encoding='cp1252', errors='replace', newline='') as f:
            f.write(msg + '\r\n')
    except OSError:
        pass


def main(argv=None, reg=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    gui = None
    try:
        opts = parse_args(argv)
    except CliregError as e:
        opts = None
        err = e
    else:
        err = None
    quiet = opts.quiet if opts else any(a.lower() in ('-q', '/q') for a in argv)
    log = opts.log if opts else any(a.lower() in ('-l', '/l') for a in argv)
    if not quiet:
        gui = _Gui()
    if opts is not None and not opts.nologo and gui is not None:
        gui.info(LOGO)
    if err is None and opts.help:
        if gui is not None:
            gui.info(USAGE)
        else:
            print(USAGE)
        return EXIT_OK
    code = EXIT_OK
    if err is None:
        try:
            code = run(opts, reg, gui.transport if gui is not None else None)
        except CliregError as e:
            err = e
    if err is not None:
        code = err.code
        if log:
            write_log(err.msg)
        if gui is not None:
            gui.error(err.msg)
        else:
            sys.stderr.write(err.msg + '\n')
    return code


class _Gui:
    """the boxes and the Remote Transport dialog (Qt)"""

    def __init__(self):
        from PyQt6.QtWidgets import QApplication
        self.app = QApplication.instance() or QApplication(sys.argv[:1])

    def info(self, text):
        from PyQt6.QtWidgets import QMessageBox
        QMessageBox.information(None, TITLE, text)

    def error(self, text):
        from PyQt6.QtWidgets import QMessageBox
        QMessageBox.critical(None, TITLE, text)

    def transport(self, opts):
        d = TransportDialog(opts)
        if d.exec():
            d.apply(opts)
            return opts
        return None


def TransportDialog(opts, parent=None):
    """Remote Transport: Distributed COM / Remote Automation (the default), Network Address, Protocol - CLIREG32's
    dialog (shots p65_clireg2..5); its title is the name of the .VBR"""
    from PyQt6.QtWidgets import (QDialog, QGridLayout, QGroupBox, QVBoxLayout, QRadioButton, QLabel, QLineEdit,
                                 QComboBox, QPushButton, QMessageBox)

    class _D(QDialog):
        def __init__(self):
            super().__init__(parent)
            self.setWindowTitle(os.path.basename(opts.vbr or TITLE))
            g = QGridLayout(self)
            box = QGroupBox("Remote Transport")
            bl = QVBoxLayout(box)
            self.dcom = QRadioButton("&Distributed COM")
            self.ra = QRadioButton("&Remote Automation")
            bl.addWidget(self.dcom)
            bl.addWidget(self.ra)
            (self.dcom if opts.dcom else self.ra).setChecked(True)
            g.addWidget(box, 0, 0, 2, 1)
            self.ok = QPushButton("&OK")
            self.cancel = QPushButton("&Cancel")
            self.ok.setDefault(True)
            g.addWidget(self.ok, 0, 1)
            g.addWidget(self.cancel, 1, 1)
            g.addWidget(QLabel("&Network Address:"), 2, 0)
            self.addr = QLineEdit(opts.server or '')
            g.addWidget(self.addr, 3, 0)
            self.plabel = QLabel("&Protocol:")
            g.addWidget(self.plabel, 4, 0)
            self.proto = QComboBox()
            self.proto.addItems(protocols())
            if opts.protocol:
                i = self.proto.findText(opts.protocol)
                if i < 0:
                    self.proto.addItem(opts.protocol)
                    i = self.proto.count() - 1
                self.proto.setCurrentIndex(i)
            g.addWidget(self.proto, 5, 0)
            self.ok.clicked.connect(self._ok)
            self.cancel.clicked.connect(self.reject)
            self.dcom.toggled.connect(self._mode)
            self._mode()

        def _mode(self):
            ra = self.ra.isChecked()
            self.proto.setEnabled(ra)
            self.plabel.setEnabled(ra)

        def _ok(self):
            if not self.addr.text().strip():
                QMessageBox.warning(self, TITLE, E_DIALOG)
                return
            self.accept()

        def apply(self, o):
            o.dcom = self.dcom.isChecked()
            o.server = self.addr.text().strip()
            o.protocol = self.proto.currentText() if not o.dcom else o.protocol

    return _D()


if __name__ == '__main__':
    sys.exit(main())
