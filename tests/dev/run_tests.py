#!/usr/bin/env python3
# LinBASIC Studio - device tests (MCI, the Multimedia control, MSComm): each folder tests/dev/<name>/
# is a VB6 project whose program writes expected\<name>.txt; lbvc compiles it, runs it, and the output
# is compared with the one VB6 wrote (<name>/expected/). The sound goes to a GStreamer fakesink
# (VBRT_MCI_SINK); the serial ports COM1 and COM2 are a pair of pseudo terminals made by socat; the Inet
# tests (f_inet*) talk to inet_server.py (HTTP 47120, FTP 47121) on this computer; the MAPI tests (f_mapi*) have
# LinBASIC's provider of Simple MAPI with a store of their own (work/.mapi/<name>: LBMAPI_DIR), f_mapi1 none at all
# (LBMAPI_NONE: VB6 without a mail program); f_web34, f_web34b (the WebBrowser, Phase 34) talk to web34_server.py (HTTP 47130). w_* tests (a program's own window classes): Linux (winapi_wnd.inc), win32, win64 (winui.c). f_xwin (the windows of other programs, Phase 38) runs on an X screen of its own with a window manager (xwin_server).
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/dev/run_tests.py [names...]
import glob, os, shutil, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
sys.path.insert(0, os.path.join(HERE, '..'))
from progrun import run_prog, WINE_D3D   # noqa: E402  (tests/progrun.py: a program that does not end, with its Wine)
from lbvc.driver import compile_project, build_exe, find_runtime   # noqa: E402


# in Wine (LBVC_TARGET win32/win64) these differ from VB6 because of Wine, not of LinBASIC: reported as KNOWN
# tests of what only a 32-bit program of Windows can do (machine code of the program calling into ours): not on Linux
WIN32_ONLY = {
    'w_vt6': "the vtable of VB6 at ObjPtr (cgen vt6_code): real procedures that machine code calls",
}   # (w_ssc runs on Linux too, Phase 20.19.3: dll.c does the thunk of Paul Caton / LaVolpe itself)
# 64-bit Windows: the Types of 32-bit Windows a program has (VB6's) given to 64-bit DLLs (winui.c lbw_x64 converts
# the ones of user32's windows and messages, the winmm mixer, GetObject of gdi32, ICONINFO, GDI+'s ImageCodecInfo;
# the windows of comctl32's classes are the runtime's on win64, winapi_ctl.inc: w_sysctl)
WIN64_SKIP = {
    'w_wsock1': "VB6's Types of 32-bit Winsock (FD_SET of 32-bit SOCKETs, WSADATA, HOSTENT, ADDRINFO with 4-byte "
                "pointers) given to the 64-bit ws2_32 as they are: not converted (Phase 36: Winsock is a 32-bit API "
                "for a VB6 program; on Linux the runtime's ws2_32 is the one of 32-bit Windows)",
    'w_wsock2': "the Types of 32-bit Winsock to the 64-bit ws2_32 (see w_wsock1)",
    # (Phase 37) the cryptography of Windows: the pointers of VB6's Types (CRYPT_DATA_BLOB, CERT_CONTEXT, the padding
    # and cipher-mode informations of bcrypt ...) are Longs, 8 bytes in 64-bit Windows (Win7-64: w_crypt2 = VB6,
    # w_crypt1 / w_crypt3 / w_crypt4 not)
    'w_crypt1': "the 32-bit Types and handles of CryptoAPI (HCRYPTPROV ... in VB6's Longs) to the 64-bit advapi32",
    'w_crypt3': "the 32-bit Types of crypt32 (CERT_CONTEXT, CRYPT_DATA_BLOB with 4-byte pointers) to the 64-bit crypt32",
    'w_crypt4': "the 64-bit handles of bcrypt and the 4-byte pointers of BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO",
    'w_lasterr': "the handles of CryptoAPI in VB6's Longs to the 64-bit advapi32 (see w_crypt1)",
}
WIN64_KNOWN = {
}
WINE_KNOWN = {
    # (Phase 37: a Windows program calls Windows' own cryptography; Wine's rsaenh / crypt32 / bcrypt are not it. On
    # Linux the runtime's, = VB6; on Windows 7: tools/vmtest.sh win32 dev/w_crypt1 ... = VB6)
    'w_crypt1': "Wine's rsaenh: the list of providers, the errors of CryptSetKeyParam / CryptImportKey and others",
    'w_crypt2': "Wine's rsaenh: CryptDeriveKey without Microsoft's key derivation and salt of the Base provider",
    'w_crypt3': "Wine's crypt32: the encoded structures, properties and chains are not Windows' own",
    'w_crypt4': "Wine's bcrypt: error codes (STATUS_NOT_FOUND), the size of an ECDSA signature, the PSS padding",
    'w_lasterr': "Wine: lstrlenA(NULL) sets 87, and rsaenh's own errors of CryptImportKey / CryptSetKeyParam "
                 "(Windows 7: tools/vmtest.sh win32 dev/w_lasterr = VB6, 2026-12-13)",
    'd_mci': "Wine's MCI (winmm) is not the one of Windows: error numbers and texts, the sequencer, the AVI window",
    'd_mci2': "Wine's MCI (winmm): error texts and numbers, the notify codes",
    'f_mci': "Wine's MCI (winmm): error texts and numbers, the notify codes, the device of a sound file",
    'f_comm': "Wine: COM1/COM2 are the serial ports of the Wine prefix, not the socat pair of the test",
    # (Phase 20.13 d: what Windows' own DLLs do, which the program calls as they are: Wine's differ)
    'd_mixer': "Wine's winmm: mixerGetLineControls wants cbmxctrl = 148 exactly (the program's MIXERCONTROL is 152, "
               "Windows takes it), mixerClose of a closed mixer gives 0 (Windows 5)",
    'f_inetapi': "Wine's WinINet: HttpQueryInfo with HTTP_QUERY_FLAG_NUMBER sets the length to 4 (Windows leaves it), "
                 "the order of the request headers, FtpGetCurrentDirectory counts the NUL, a bad FTP password 12015 "
                 "(Windows 12014)",
    'f_xmlhttp': "Wine's msxml3 (XMLHTTP of Windows on Windows): no texts of its errors, the state before open / send, "
                 "the header of a name sent twice, responseBody of no body, the charset of responseText",
    'f_xmlhttp2': "Wine's msxml3: responseText of an XML reply without a charset is empty",
    'w_gdip': "Wine's gdiplus: the size of its encoder list is only the 76-byte ImageCodecInfos (Windows adds the "
              "strings and signatures after them), GdipLoadImageFromFile of a missing file gives 1 GenericError "
              "(Windows 3 OutOfMemory)",
    'w_sysctl': "Wine's edit control: no EN_UPDATE / EN_CHANGE when CreateWindowEx gives it its text (Windows sends them)",
    'w_ssc': "Wine's IsBadCodePtr returns with flags the thunk of Paul Caton / LaVolpe does not expect (it tests ZF after "
             "the call, as Windows' leaves it): the thunk takes the callback for a bad one and passes every message on "
             "(the same exe on Windows 7: as VB6, DEV-20/w_ssc_lb)",
    'f_web': "the WebBrowser of a Windows program is Internet Explorer's control (Phase 34): in Wine Wine's mshtml "
             "(Gecko), which is not IE (on Windows: tools/vmtest.sh win32 dev/f_web)",
    'f_objev': "Controls.Add(\"Shell.Explorer.2\") of a Windows program is Internet Explorer's control: in Wine Wine's "
               "mshtml (Gecko), which is not IE (on Windows: tools/vmtest.sh win32 dev/f_objev)",
    'f_web34b': "Wine's WebBrowser is Wine's mshtml (Gecko), not Internet Explorer (see f_web34)",
    'f_web34': "Wine's WebBrowser is Wine's mshtml (Gecko), not Internet Explorer: its events, DOM and error pages "
               "differ (on Windows the program has IE's own control, the VM: VB-TESTS/DEV-34)",
    'w_wsock1': "Wine's ws2_32 (Phase 36; the same exe on Windows 7: as VB6, VB-TESTS/LBVM): gethostbyaddr with a "
                "short length 10047, getaddrinfo of a bad name 11001 (Windows 11004), send unconnected 10054, "
                "SO_BROADCAST on TCP accepted, recvfrom unbound 10060, WSACancelBlockingCall 0, WSARecvEx of a "
                "short buffer -1 10040 (Windows the part and MSG_PARTIAL)",
    'w_wsock2': "Wine's ws2_32 (Phase 36; the same exe on Windows 7: as VB6): FD_WRITE of an accepted socket before its "
                "FD_READ, WSACancelAsyncRequest of a finished request 0 (Windows -1, 10022)",
    'w_winmsg': "Wine's user32: CreateWindowEx of an unknown class sets 1411 (Windows 1407), a window whose WM_CREATE "
                "gives -1 gets no WM_DESTROY (only WM_NCDESTROY)",
}


def wine_trust(on, keys=None):
    """Wine: WinINet trusts only the store of Windows, so the certificates of ca.pem (made by inet_server.py) are
    put in the Root store of the Wine prefix (HKCU and HKLM ...\\SystemCertificates\\Root\\Certificates\\<SHA-1>,
    the value Blob: the serialized certificate) while the tests run, and taken out after them"""
    import base64, hashlib, struct
    env = dict(os.environ, WINEDEBUG='-all')
    roots = ('HKEY_CURRENT_USER', 'HKEY_LOCAL_MACHINE')
    if not on:
        for k in keys or []:
            for r in roots:
                subprocess.run(['wine', 'reg', 'delete', f'{r}\\Software\\Microsoft\\SystemCertificates\\Root\\Certificates\\{k}',
                                '/f'], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        return []
    tls = os.path.join(HERE, 'work', '.tls')
    subprocess.run([sys.executable, os.path.join(HERE, 'inet_server.py'), '--tls-dir', tls, '--certs-only'],
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ca = os.path.join(tls, 'ca.pem')
    if not os.path.exists(ca):
        return []
    text, keys, lines = open(ca).read(), [], ['REGEDIT4', '']
    for part in text.split('-----BEGIN CERTIFICATE-----')[1:]:
        der = base64.b64decode(part.split('-----END CERTIFICATE-----')[0])
        k = hashlib.sha1(der).hexdigest().upper()
        keys.append(k)
        blob = struct.pack('<III', 32, 1, len(der)) + der        # CERT_CERT_PROP_ID, X509_ASN_ENCODING, size
        hx = ','.join(f'{b:02x}' for b in blob)
        rows = [hx[i:i + 75] for i in range(0, len(hx), 75)]
        value = '\\\n  '.join(rows)
        for r in roots:
            lines += [f'[{r}\\Software\\Microsoft\\SystemCertificates\\Root\\Certificates\\{k}]',
                      f'"Blob"=hex:{value}', '']
    reg = os.path.join(tls, 'wine-root.reg')
    with open(reg, 'w', newline='\r\n') as f:
        f.write('\n'.join(lines) + '\n')
    subprocess.run(['wine', 'reg', 'import', 'Z:' + reg.replace('/', '\\')], env=env,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return keys


def oracle_env():
    rt = os.path.join(HERE, 'work', '.xdg')
    os.makedirs(rt, mode=0o700, exist_ok=True)
    os.chmod(rt, 0o700)
    env = dict(os.environ, QT_QPA_PLATFORM='offscreen', XDG_RUNTIME_DIR=rt, VBRT_NO_ERRBOX='1', VBRT_NO_BROWSER='1')
    env.setdefault('VBRT_MCI_SINK', 'fakesink')
    p = os.path.join(HERE, '..', 'lang', 'expected', 'LOCALE.txt')
    if os.path.exists(p):
        lcid, cp = open(p).read().split()[:2]
        env['VBRT_LCID'], env['VBRT_CODEPAGE'] = lcid, cp
    return env


def sqlite_odbc(target):
    """the RDO tests (f_rdo*) need unixODBC with the SQLite ODBC driver (in Wine registered as
    [SQLite3 ODBC Driver] too: ~/.odbcinst.ini), as tests/db/d_odbc*"""
    try:
        r = subprocess.run(['odbcinst', '-q', '-d'], capture_output=True, text=True, timeout=20)
    except OSError:
        return False
    names = [l.strip().strip('[]').lower() for l in r.stdout.splitlines()]
    if target == 'win32' and not glob.glob('/usr/lib/i386-linux-gnu/odbc/libsqlite3odbc*.so'):
        return False                            # 32-bit Wine: a 32-bit driver (none in Ubuntu 24)
    if target != 'linux':
        return 'sqlite3 odbc driver' in names
    return any('sqlite3' in n for n in names)


def port_pair(work):
    """COM1 <-> COM2: two pseudo terminals joined by socat (None if socat is missing)"""
    if not shutil.which('socat'):
        return None, {}
    a, b = os.path.join(work, 'ttyCOM1'), os.path.join(work, 'ttyCOM2')
    p = subprocess.Popen(['socat', f'pty,raw,echo=0,link={a}', f'pty,raw,echo=0,link={b}'],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(50):
        if os.path.exists(a) and os.path.exists(b):
            break
        time.sleep(0.05)
    return p, {'VBRT_COM1': a, 'VBRT_COM2': b}


def inet_server(work):
    """the HTTP and FTP servers of the Inet tests; server.txt tells the program where they are"""
    with open(os.path.join(work, 'server.txt'), 'w') as f:
        f.write('127.0.0.1\n')
    p = subprocess.Popen([sys.executable, os.path.join(HERE, 'inet_server.py'), '--root', os.path.join(work, 'ftproot'),
                          '--log', os.path.join(work, 'inetserver.log'), '--tls-dir', os.path.join(HERE, 'work', '.tls')],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    import socket
    for port in (47121, 47125):                 # the last server it starts (47125 when openssl is there)
        for _ in range(100):
            try:
                socket.create_connection(('127.0.0.1', port), timeout=0.2).close()
                break
            except OSError:
                time.sleep(0.05)
    return p


def web_server(work):
    """the HTTP server of the WebBrowser test (f_web34, f_web34b: /echo, /form, 404) on 127.0.0.1:47130; server.txt as inet_server"""
    with open(os.path.join(work, 'server.txt'), 'w') as f:
        f.write('127.0.0.1\n')
    p = subprocess.Popen([sys.executable, os.path.join(HERE, 'web34_server.py'), '--bind', '127.0.0.1', '--port', '47130'],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    import socket
    for _ in range(100):
        try:
            socket.create_connection(('127.0.0.1', 47130), timeout=0.2).close()
            break
        except OSError:
            time.sleep(0.05)
    return p


def xwin_server():
    """f_xwin (Phase 38: the windows of other programs): an X screen of its own (Xvfb) with a window manager of EWMH
    (xfwm4 or marco), on which the program and the second program it starts have their windows; None if there is
    none of them. The processes and the DISPLAY"""
    wm = shutil.which('xfwm4') or shutil.which('marco')
    if not shutil.which('Xvfb') or not wm:
        return None
    r, w = os.pipe()
    xv = subprocess.Popen(['Xvfb', '-displayfd', str(w), '-screen', '0', '1280x1024x24', '-nolisten', 'tcp'],
                          pass_fds=(w,), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.close(w)
    num = b''
    while not num.endswith(b'\n'):
        c = os.read(r, 1)
        if not c:
            break
        num += c
    os.close(r)
    if not num.strip():
        xv.kill()
        return None
    disp = ':' + num.decode().strip()
    env = dict(os.environ, DISPLAY=disp)
    env.pop('WAYLAND_DISPLAY', None)
    args = [wm, '--compositor=off'] if wm.endswith('xfwm4') else [wm, '--replace']
    wmp = subprocess.Popen(args, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(2)
    return [xv, wmp], disp


def main():
    names = sys.argv[1:] or sorted(os.path.basename(d) for d in glob.glob(os.path.join(HERE, '*')) if os.path.isdir(d)
                                   and (glob.glob(os.path.join(d, '*.vbp')) or glob.glob(os.path.join(d, '*.MAK')))
                                   and not os.path.exists(os.path.join(d, 'run_check.py')))
    names = [n for n in names if n != 'sysinfo']
    rt = find_runtime()
    passed = failed = pending = known = 0
    target = os.environ.get('LBVC_TARGET', 'linux')
    for n in [n for n in names if n in WIN64_SKIP and target == 'win64']:
        print(f"skip {n} ({target}): {WIN64_SKIP[n]}")
    names = [n for n in names if not (n in WIN64_SKIP and target == 'win64')]
    for n in [n for n in names if n in WIN32_ONLY and target != 'win32']:
        print(f"skip {n} ({target}): {WIN32_ONLY[n]}")
    names = [n for n in names if not (n in WIN32_ONLY and target != 'win32')]
    trusted = wine_trust(True) if target != 'linux' and any(n.startswith(('f_inet', 'f_xmlhttp')) for n in names) else []
    try:
        passed, failed, pending, known = run_all(names, rt, target)
    finally:
        if trusted:
            wine_trust(False, trusted)
    if not sys.argv[1:] or 'sysinfo' in sys.argv[1:]:   # SysInfo's events: a check of its own, no VB6
        r = subprocess.run([sys.executable, os.path.join(HERE, 'sysinfo', 'run_check.py')], capture_output=True, text=True)
        print(r.stdout.rstrip())
        if r.stdout.startswith('ok'):
            passed += 1
        elif r.stdout.startswith('FAIL'):
            failed += 1
    print(f"passed {passed}, failed {failed}, without VB6 output {pending}" + (f", known (Wine) {known}" if known else ''))


def mapi_store(n, target):
    """the store of the provider of Simple MAPI for a MAPI test (outside its folder: the test writes App.Path and
    the store as names); f_mapi1: no provider"""
    if n == 'f_mapi1':
        return {'LBMAPI_NONE': '1'}
    store = os.path.join(HERE, 'work', '.mapi', n)
    shutil.rmtree(store, ignore_errors=True)
    os.makedirs(store)
    return {'LBMAPI_DIR': store if target == 'linux' else 'Z:' + store.replace('/', '\\')}


def exe_vbp(src):
    """the project of the test: the Standard EXE one when the folder also has the ActiveX control project its form
    uses (f_drep*: RepCtl.vbp next to DRepTest.vbp)"""
    vbps = sorted(glob.glob(os.path.join(src, '*.vbp')))
    if not vbps:                                # a project of VB3 (f_vb343): its .MAK, converted by lbvc
        return sorted(glob.glob(os.path.join(src, '*.MAK')))[0]
    for v in vbps:
        for line in open(v, encoding='cp1252', errors='replace'):
            if line.strip().lower().replace(' ', '') == 'type=exe':
                return v
    return vbps[0]


def run_all(names, rt, target):
    passed = failed = pending = known = 0
    for n in names:
        src = os.path.join(HERE, n)
        vbp = exe_vbp(src)
        work = os.path.join(HERE, 'work', n)
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(os.path.join(work, 'expected'))
        for f in os.listdir(src):               # data files of the test (pictures ...)
            fp = os.path.join(src, f)
            if os.path.isfile(fp) and os.path.splitext(f)[1].lower() not in ('.frm', '.frx', '.bas', '.cls', '.vbp', '.txt'):
                shutil.copy(fp, work)
        if n.startswith(('f_rdo', 'f_drep', 'f_uc')) and not sqlite_odbc(target):
            print(f"---- {n}: needs unixODBC and the SQLite ODBC driver (sudo apt install unixodbc libsqliteodbc)"
                  + ("; in Wine registered as [SQLite3 ODBC Driver] too" if target != 'linux' else "")
                  + (" -- 32-bit Wine needs a 32-bit driver, which Ubuntu 24 does not have (a limit of the test"
                     " computer, not of LinBASIC Studio: on Windows the 32-bit driver is there)" if target == 'win32' else ""))
            pending += 1
            continue
        try:
            if vbp.lower().endswith('.mak'):
                from lbvc.driver import mak_input
                vbp = mak_input(vbp, 'cp1252')
            csrc, _ = compile_project([vbp])
        except Exception as e:
            print(f"FAIL {n} (compile): {e}")
            failed += 1
            continue
        exe = os.path.join(work, 'XWin' if n == 'f_xwin' else 'prog')   # (f_xwin starts itself again: App.EXEName)
        exe = build_exe(csrc, exe, rt, target=target) or exe
        env = oracle_env()
        sp, ports = port_pair(work) if n.endswith('comm') else (None, {})
        env.update(ports)
        if n.startswith('f_mapi'):
            env.update(mapi_store(n, target))
        if n.startswith('f_web34'):
            sp = web_server(work)
        xs = None
        if n.startswith('f_xwin'):
            xs = xwin_server()
            if not xs:
                print(f"---- {n}: needs Xvfb and a window manager of EWMH (xfwm4 or marco) for the windows of other programs")
                pending += 1
                continue
            env['DISPLAY'] = xs[1]
            env.pop('WAYLAND_DISPLAY', None)
            if target == 'linux':
                env['QT_QPA_PLATFORM'] = 'xcb'
        if n.startswith(('f_inet', 'f_xmlhttp')):
            sp = inet_server(work)
            ca = os.path.join(HERE, 'work', '.tls', 'ca.pem')    # HTTPS: the certificates the tests trust
            env['VBRT_CA_FILE'] = ca if target == 'linux' else 'Z:' + ca.replace('/', '\\')
        cmd = [exe]
        if target != 'linux' and xs:                      # Wine on the X screen of the test (f_xwin)
            cmd = ['wine', exe]
            env.pop('QT_QPA_PLATFORM', None)
            env.setdefault('WINEDEBUG', '-all')
            env.setdefault('WINEDLLOVERRIDES', WINE_D3D)
        elif target != 'linux':                           # Wine on a virtual X screen (Xvfb)
            cmd = ['xvfb-run', '-a', '-s', '-screen 0 1024x768x24', 'wine', exe]
            env.pop('QT_QPA_PLATFORM', None)
            env.setdefault('WINEDEBUG', '-all')
            # Wine's own Direct3D for Qt's windows (tests/progrun.py WINE_D3D: the "*" form, which undoes the
            # "*d3d9" = native of a DXVK in the prefix - the old 'd3d11,dxgi=b' did not, and DXVK went on running)
            env.setdefault('WINEDLLOVERRIDES', WINE_D3D)
        lim = None
        if n.startswith('f_web34'):             # Chromium (Qt WebEngine) reserves more address space than the
            import resource                     # ulimit -v of the suites (allsuites: a soft limit): not for this one
            lim = resource.getrlimit(resource.RLIMIT_AS)
            resource.setrlimit(resource.RLIMIT_AS, (lim[1], lim[1]))
        try:
            r = run_prog(cmd, 180, cwd=work, capture_output=True, text=True, env=env)
            if r.timed_out:                            # a program that does not end: a failure, the others go on
                print(f"FAIL {n}: it did not end in 180 seconds")
                failed += 1
                continue
        finally:
            if sp:
                sp.kill()
            for xp in (xs[0] if xs else [])[::-1]:      # (the window manager, then the X screen: by their pids)
                xp.kill()
                xp.wait()
            if lim:
                resource.setrlimit(resource.RLIMIT_AS, lim)
        out = os.path.join(work, 'expected', n + '.txt')
        got = open(out, 'rb').read() if os.path.exists(out) else b''
        if r.returncode != 0:
            got += f"[exit {r.returncode}] {r.stderr}".encode()
            # Wine through xvfb-run: the program's stderr (Wine's report of a crash, VBRT_TRACE) is in its stdout
            tail = [l for l in (r.stdout or '').splitlines() if l.strip() and 'fixme:' not in l][-15:]
            if target != 'linux' and tail:
                print(f"---- {n}: exit {r.returncode} (0x{r.returncode & 0xFF:02X}); the end of its output:")
                for l in tail:
                    print(f"     | {l}")
        exp_path = os.path.join(src, 'expected', n + '.txt')
        if not os.path.exists(exp_path):
            print(f"---- {n}: no VB6 output yet; lbvc wrote work/{n}/expected/{n}.txt")
            pending += 1
            continue
        exp = open(exp_path, 'rb').read()
        if got == exp:
            print(f"ok   {n}")
            passed += 1
            continue
        if target == 'win64' and n in WIN64_KNOWN:
            known += 1
            print(f"KNOWN {n} ({target}): {WIN64_KNOWN[n]}")
            continue
        if target != 'linux' and n in WINE_KNOWN:
            known += 1
            print(f"KNOWN {n} ({target}): {WINE_KNOWN[n]}")
            continue
        failed += 1
        print(f"FAIL {n}")
        el, gl = exp.decode('cp1253', 'replace').split('\r\n'), got.decode('cp1253', 'replace').split('\r\n')
        for i in range(max(len(el), len(gl))):
            a = el[i] if i < len(el) else '<none>'
            b = gl[i] if i < len(gl) else '<none>'
            if a != b:
                print(f"   line {i + 1}\n     VB6:  {a!r}\n     lbvc: {b!r}")
    return passed, failed, pending, known


if __name__ == '__main__':
    main()
