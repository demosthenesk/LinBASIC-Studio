#!/usr/bin/env python3
# LinBASIC Studio - database tests (DAO, ADO, the Data control): each folder tests/db/<name>/ is a
# VB6 project whose program writes expected\<name>.txt; lbvc compiles it, runs it, and the output is
# compared with the one VB6 wrote (<name>/expected/). A test that reads BIBLIO.MDB or NWIND.MDB gets
# a copy of the user's own (the VB98 folder of VB6: $VB98_DIR); the
# Microsoft files are never part of LinBASIC Studio.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/db/run_tests.py [names...]
import glob, os, re, shutil, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
VB98 = os.environ.get('VB98_DIR', '')
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
sys.path.insert(0, os.path.join(HERE, '..'))
from progrun import run_prog   # noqa: E402  (tests/progrun.py: a program that does not end, with its Wine)
from lbvc.driver import compile_project, build_exe, find_runtime   # noqa: E402


# in Wine (LBVC_TARGET win32/win64) these differ from VB6 because of Wine, not of LinBASIC: reported as KNOWN
WINE_KNOWN = {
    'd_odbc1': "Wine's odbc32 gives the SQLite ODBC driver of Linux, whose text columns are narrow (adVarChar 200 / "
               "adLongVarChar 201, SQL_VARCHAR 129); the driver of Windows gives them wide (202 / 203 / 130) as VB6 "
               "shows (on Linux LinBASIC makes them wide: odbc_wide)",
    'd_dao7': "RegisterDatabase writes the data source where Windows keeps it (odbccp32: the registry, without a "
              "Driver of Windows there); Wine's odbc32 gives the connections to unixODBC of Linux, which reads its own "
              "odbc.ini, so the data source is not found (on Linux LinBASIC writes it to unixODBC's odbc.ini)",
}

# in Wine Dir$ gives the files of a folder sorted (Wine's FindFirstFile), Windows and Linux in the order of the folder:
# the "files:" lines of these tests are compared as sets there (on Windows 7 the order is VB6's, VM run of phase 28)
WINE_DIR_ORDER = {'d_isamdbf', 'd_isamdbf35'}


def files_sorted(b):
    out = []
    for line in b.split(b'\r\n'):
        if line.startswith(b'  files:'):
            line = b'  files:' + b' '.join(sorted(re.findall(rb'[^ =][^=]*?=\d+', line[8:])))
        out.append(line)
    return b'\r\n'.join(out)


def oracle_env():
    rt = os.path.join(HERE, 'work', '.xdg')
    os.makedirs(rt, mode=0o700, exist_ok=True)
    os.chmod(rt, 0o700)
    env = dict(os.environ, QT_QPA_PLATFORM='offscreen', XDG_RUNTIME_DIR=rt, VBRT_NO_ERRBOX='1')
    env.setdefault('VBRT_PRINTERS', 'pdf')      # never a printer of the system (Phase 23)
    p = os.path.join(HERE, '..', 'lang', 'expected', 'LOCALE.txt')
    if os.path.exists(p):
        lcid, cp = open(p).read().split()[:2]
        env['VBRT_LCID'], env['VBRT_CODEPAGE'] = lcid, cp
    return env


def rpt_normalize(data, drop=()):
    """the lines of a DataReport export ("  |..." in the output) as their visible text: VB6 lays the
    pages out with the metrics of the fonts of Windows (columns, rows, where the pages break), LinBASIC
    Studio with its own; what the report says and in what order must be the same"""
    out = []
    for ln in data.split(b'\r\n'):
        if ln.startswith(b'  bytes='):
            continue
        if ln.startswith(b'  |'):
            t = re.sub(rb'<cr>$', b'', ln[3:])
            t = re.sub(rb'<HR>', b' --- ', t)
            t = re.sub(rb'<[^>]*>', b' ', t)
            t = re.sub(rb'-{3,}', b'---', t)
            t = re.sub(rb'(Header|Page) \d+ of \d+', b'', t)
            t = b' '.join(t.split())
            if t and not any(d.fullmatch(t) for d in drop):
                out.append(b'  |' + t)
            continue
        out.append(ln)
    return b'\r\n'.join(out)


ODBC32 = os.path.join(HERE, 'sqliteodbc', 'i386')       # the 32-bit SQLite ODBC driver (sqliteodbc/build32.sh)


def sqlite_odbc():
    """the ADO tests over ODBC (d_odbc*) need unixODBC with the SQLite ODBC driver"""
    try:
        r = subprocess.run(['odbcinst', '-q', '-d'], capture_output=True, text=True, timeout=20)
    except OSError:
        return False
    names = [l.strip().strip('[]').lower() for l in r.stdout.splitlines()]
    if os.environ.get('LBVC_TARGET', 'linux') == 'win32':
        # 32-bit Wine: its odbc32 needs the 32-bit unixODBC and a 32-bit SQLite ODBC driver (sqliteodbc/build32.sh)
        return os.path.exists(os.path.join(ODBC32, 'odbcinst.ini'))
    if os.environ.get('LBVC_TARGET', 'linux') != 'linux':
        # Wine: its odbc32 goes to the unixODBC of the computer with the name of the Windows driver,
        # so unixODBC needs that name too (~/.odbcinst.ini: [SQLite3 ODBC Driver] Driver=libsqlite3odbc.so)
        return 'sqlite3 odbc driver' in names
    return any('sqlite3' in n for n in names)


def free_port():
    import socket
    sk = socket.socket(); sk.bind(('127.0.0.1', 0)); port = sk.getsockname()[1]; sk.close()
    return port


def rds_server(n, rdsf, work, rt, env):
    """the server of RDS of a test (rds.txt): its first line the variable of its http:// URL; then KEY=VALUE lines
    (Phase 51) - https=VAR: https too (a certificate of 127.0.0.1 made by openssl), badname=VAR: https://localhost
    (a name the certificate has not), ini=1: the customization files of the handler in the test's folder (-i),
    map=C:\\FOLDER: that folder of the clients is the test's (-m), biz=PROJECT.vbp: the server with the business
    objects of that ActiveX DLL (lbvc --rdsd), args=...: more of lbrdsd's options (-S). The process, or None"""
    import time
    lines = [ln.strip() for ln in open(rdsf).read().splitlines() if ln.strip()]
    var, opts = lines[0], dict(ln.split('=', 1) for ln in lines[1:] if '=' in ln)
    tool = os.environ.get('LBRDSD') or os.path.join(rt, 'db', 'lbrdsd')   # (Wine: the native tool, LBRDSD)
    if not os.path.exists(tool):
        print(f"---- {n}: needs the server of RDS runtime/db/lbrdsd (sh runtime/db/build.sh; for Wine: LBRDSD=...)")
        return None
    if 'biz' in opts:                           # lbvc --rdsd: a server of its own with the business objects
        tool = os.path.join(work, 'rdsd')
        r = subprocess.run([sys.executable, os.path.join(HERE, '..', '..', 'compiler', 'lbvc.py'), '--rdsd',
                            os.path.join(work, opts['biz']), '-o', tool], capture_output=True, text=True, env=oracle_env())
        if r.returncode or not os.path.exists(tool):
            print(f"---- {n}: lbvc --rdsd failed: {r.stderr[-800:]}")
            return None
    port = free_port()
    args = [tool, '-a', '127.0.0.1', '-p', str(port), '-q']
    env[var] = f'http://127.0.0.1:{port}'
    if 'https' in opts:
        if not shutil.which('openssl'):
            print(f"---- {n}: needs openssl (the certificate of the https server of the test)")
            return None
        cert, key = os.path.join(work, 'cert.pem'), os.path.join(work, 'key.pem')
        subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '2', '-subj', '/CN=127.0.0.1',
                        '-addext', 'subjectAltName=DNS:127.0.0.1,IP:127.0.0.1', '-keyout', key, '-out', cert],
                       capture_output=True, check=True)
        sport = free_port()
        args += ['-s', str(sport), '-c', cert, '-k', key]
        env[opts['https']] = f'https://127.0.0.1:{sport}'
        env['SSL_CERT_FILE'] = cert             # (the program trusts it, as Windows trusts IIS's certificate)
        if 'badname' in opts:
            env[opts['badname']] = f'https://localhost:{sport}'
    if opts.get('ini'):
        args += ['-i', work]
    if 'map' in opts:
        args += ['-m', f"{opts['map']}={work}"]
    args += opts.get('args', '').split()
    p = subprocess.Popen(args, cwd=work, env=oracle_env())
    time.sleep(0.5)
    return p


def sync_servers(n, syncf, work, rt, env):
    """the Synchronizers of a test of indirect / Internet exchanges (sync.txt, Phase 53 part 3): lbrdsd -Y for each
    server=NAME|GUID|DROPBOX|REPLICA[|inet] line (inet: also the Internet Synchronizer, -w on a free port of this
    computer); copy=SRC>DST copies a file of the test (a replica the Synchronizer manages), file=NAME|LINE|LINE...
    writes a file the program reads (CRLF lines), uncmap=\\\\SERVER\\SHARE=FOLDER;... the dropboxes (folders of the
    test), env=KEY=VALUE the program's environment. In the lines {work} is the test's folder, {port} the port of the
    Internet Synchronizer. The processes, or None"""
    import time
    tool = os.environ.get('LBRDSD') or os.path.join(rt, 'db', 'lbrdsd')
    if not os.path.exists(tool):
        print(f"---- {n}: needs the Synchronizer runtime/db/lbrdsd (sh runtime/db/build.sh; for Wine: LBRDSD=...)")
        return None
    port = free_port()
    lines = [ln.rstrip('\r\n') for ln in open(syncf, encoding='latin-1') if ln.strip() and not ln.startswith('#')]
    sub = lambda s: s.replace('{work}', work).replace('{port}', str(port))
    umap, servers = [], []
    for ln in lines:
        k, v = ln.split('=', 1)
        if k == 'copy':
            a, b = v.split('>')
            os.makedirs(os.path.dirname(os.path.join(work, b)) or work, exist_ok=True)
            shutil.copy(os.path.join(work, a), os.path.join(work, b))
        elif k == 'file':
            parts = sub(v).split('|')
            with open(os.path.join(work, parts[0]), 'w', newline='', encoding='latin-1') as f:
                f.write(''.join(x + '\r\n' for x in parts[1:]))
        elif k == 'uncmap':
            for m in v.split(';'):
                unc, d = m.split('=', 1)
                os.makedirs(os.path.join(work, d), exist_ok=True)
                umap.append(f"{unc}={os.path.join(work, d)}")
        elif k == 'env':
            a, b = v.split('=', 1)
            env[a] = sub(b)
        elif k == 'server':
            servers.append(v.split('|'))
    env['LINBASIC_UNCMAP'] = ';'.join(umap)
    env.setdefault('LINBASIC_SYNC_TIMEOUT', '30')
    procs = []
    for s in servers:
        senv = dict(oracle_env(), LINBASIC_SYNCHRONIZER=s[0], LINBASIC_SYNCHRONIZER_ID=s[1], LINBASIC_DROPBOX=s[2],
                    LINBASIC_UNCMAP=env['LINBASIC_UNCMAP'], LINBASIC_SYNC_TIMEOUT=env['LINBASIC_SYNC_TIMEOUT'])
        args = [tool, '-Y']
        if len(s) > 4 and s[4] == 'inet':
            senv['LINBASIC_INET_ADDRESS'] = f'127.0.0.1:{port}'
            args += ['-w', str(port), '-a', '127.0.0.1']
        args.append(os.path.join(work, s[3]))
        procs.append(subprocess.Popen(args, cwd=work, env=senv, stderr=subprocess.DEVNULL))
        if '-w' in args:
            import socket
            for _ in range(50):
                try:
                    socket.create_connection(('127.0.0.1', port), 0.2).close()
                    break
                except OSError:
                    time.sleep(0.2)
    time.sleep(0.5)
    return procs


def main():
    names = sys.argv[1:] or sorted(os.path.basename(d) for d in glob.glob(os.path.join(HERE, '*')) if os.path.isdir(d)
                                   and glob.glob(os.path.join(d, '*.vbp')))
    rt = find_runtime()
    passed = failed = pending = known = 0
    for n in names:
        src = os.path.join(HERE, n)
        vbps = sorted(glob.glob(os.path.join(src, '*.vbp')))
        # several projects (an ActiveX DLL and its client, Phase 66 d_osp2): the program is the Standard EXE
        vbp = next((v for v in vbps if re.search(r'(?im)^Type=Exe\s*$', open(v, encoding='latin-1').read())), vbps[0])
        work = os.path.join(HERE, 'work', n)
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(os.path.join(work, 'expected'))
        missing = False
        text = ''.join(open(p, 'rb').read().decode('cp1252', 'replace') for p in glob.glob(os.path.join(src, '*.bas')) + glob.glob(os.path.join(src, '*.frm')))
        for mdb in ('BIBLIO.MDB', 'NWIND.MDB'):
            if mdb.lower() in text.lower():
                p = os.path.join(VB98, mdb) if VB98 else ''
                if p and os.path.exists(p):
                    shutil.copy(p, work)
                else:
                    missing = True
        if ('sqlite3 odbc driver' in text.lower() or os.path.exists(os.path.join(src, 'odbc.ini'))) and not sqlite_odbc():
            print(f"---- {n}: needs unixODBC and the SQLite ODBC driver (sudo apt install unixodbc libsqliteodbc)"
                  + ("; in Wine registered as [SQLite3 ODBC Driver] too" if os.environ.get('LBVC_TARGET', 'linux') != 'linux' else "")
                  + ("; for win32 the 32-bit driver: sh tests/db/sqliteodbc/build32.sh" if os.environ.get('LBVC_TARGET') == 'win32' else ""))
            pending += 1
            continue
        winonly = os.path.join(src, 'windows-only.txt')   # what only the Windows build can give (Phase 64 part 2:
        if os.path.exists(winonly) and os.environ.get('LBVC_TARGET', 'linux') == 'linux':   # d_nextrsw64), the reason
            print(f"---- {n}: Windows only - {open(winonly, encoding='utf-8').read().strip()}")
            pending += 1
            continue
        if 'server.txt' in text.lower():          # a test against a real SQL Server (d_udlsql): its Data Source, user, password
            sv = os.environ.get('LBVC_SQLSERVER', '')
            if not sv:
                print(f"---- {n}: needs a SQL Server (LBVC_SQLSERVER=\"<Data Source>;<user>;<password>\", see {n}/ODHGIES.txt)")
                pending += 1
                continue
            with open(os.path.join(work, 'server.txt'), 'w', newline='') as f:
                f.write(''.join(x + '\r\n' for x in (sv.split(';') + ['', ''])[:3]))
        if missing:
            print(f"---- {n}: needs BIBLIO.MDB / NWIND.MDB of VB6 (set VB98_DIR)")
            pending += 1
            continue
        for f in os.listdir(src):               # data files of the test (pictures ...)
            fp = os.path.join(src, f)
            if os.path.isfile(fp) and os.path.splitext(f)[1].lower() not in ('.frm', '.frx', '.bas', '.cls', '.vbp', '.txt'):
                shutil.copy(fp, work)
            elif os.path.isdir(fp) and f != 'expected':     # (folders of data files: d_isamxlsrd)
                shutil.copytree(fp, os.path.join(work, f))
        keepreg = os.environ.get('LBVC_REGISTRY')
        rdsf = os.path.join(src, 'rds.txt')
        biz = [ln.split('=', 1)[1].strip() for ln in (open(rdsf).read().splitlines() if os.path.exists(rdsf) else [])
               if ln.startswith('biz=')]
        if biz:                                 # the business objects in the program too (DataSpace.CreateObject(.., ""):
            from lbvc.driver import register_component      # an ActiveX DLL registered on the client, as on Windows)
            os.environ['LBVC_REGISTRY'] = os.path.join(work, 'components.json')
            register_component(os.path.join(work, biz[0]))
        try:
            csrc, _ = compile_project([vbp])
        except Exception as e:
            print(f"FAIL {n} (compile): {e}")
            failed += 1
            continue
        finally:
            if biz:
                if keepreg is None:
                    os.environ.pop('LBVC_REGISTRY', None)
                else:
                    os.environ['LBVC_REGISTRY'] = keepreg
        # the program has the name VB6 gives it (ExeName32): a test that starts itself (Shell App.EXEName: d_lock27)
        exen = 'prog'
        for ln in open(vbp, encoding='latin-1').read().splitlines():
            if ln.startswith('ExeName32='):
                exen = os.path.splitext(ln.split('=', 1)[1].strip().strip('"'))[0] or 'prog'
        exe = os.path.join(work, exen)
        target = os.environ.get('LBVC_TARGET', 'linux')   # win32 / win64: the .exe runs in Wine
        exe = build_exe(csrc, exe, rt, target=target) or exe
        env = oracle_env()
        envf = os.path.join(src, 'env.txt')     # the environment of the test: KEY=VALUE lines (VBRT_PRINTERS=fake ...)
        if os.path.exists(envf):
            for ln in open(envf).read().splitlines():
                if '=' in ln:
                    k, v = ln.split('=', 1)
                    env[k.strip()] = v.strip()
        if os.path.exists(os.path.join(work, 'odbc.ini')):   # the data sources of ODBC the test names (user DSNs)
            env['ODBCINI'] = os.path.join(work, 'odbc.ini')
        if target == 'win32' and os.path.exists(os.path.join(ODBC32, 'odbcinst.ini')):
            env['ODBCSYSINI'] = ODBC32                     # 32-bit Wine: the 32-bit SQLite ODBC driver
        rdsd = None
        rdsf = os.path.join(src, 'rds.txt')     # a server of RDS for the test (Phase 41): lbrdsd on a free port of this
        if os.path.exists(rdsf):                # computer, its URL in the variable rds.txt names
            rds = rds_server(n, rdsf, work, rt, env)
            if rds is None:
                pending += 1
                continue
            rdsd = rds
        syncs = []
        syncf = os.path.join(src, 'sync.txt')   # the Synchronizers of the test (Phase 53 part 3): lbrdsd -Y
        if os.path.exists(syncf):
            syncs = sync_servers(n, syncf, work, rt, env)
            if syncs is None:
                pending += 1
                continue
        cmd = [exe]
        if target != 'linux':                             # Wine on a virtual X screen (Xvfb)
            cmd = ['xvfb-run', '-a', '-s', '-screen 0 1024x768x24', 'wine', exe]
            env.pop('QT_QPA_PLATFORM', None)
            env.setdefault('WINEDEBUG', '-all')
        r = run_prog(cmd, 180, cwd=work, capture_output=True, text=True, env=env)
        for p in ([rdsd] if rdsd else []) + syncs:
            p.terminate()
            try:
                p.wait(10)
            except subprocess.TimeoutExpired:
                p.kill()
        out = os.path.join(work, 'expected', n + '.txt')
        got = open(out, 'rb').read() if os.path.exists(out) else b''
        if r.returncode != 0:
            got += f"[exit {r.returncode}] {r.stderr}".encode()
        exp_path = os.path.join(src, 'expected', n + '.txt')
        if not os.path.exists(exp_path):
            print(f"---- {n}: no VB6 output yet; lbvc wrote work/{n}/expected/{n}.txt")
            pending += 1
            continue
        exp = open(exp_path, 'rb').read()
        # App.Path in the output: the shared folder of the VM there, the work folder here
        exp = re.sub(rb'\\\\VBoxSvr\\VMShared\\[A-Za-z0-9_]+\\' + re.escape(n.encode()), b'<App.Path>', exp)
        exp = re.sub(rb'C:\\p64[cd]\\' + re.escape(n.encode()), b'<App.Path>', exp)   # (or a folder of its disk: d_save64)
        got = got.replace(work.encode(), b'<App.Path>')
        got = got.replace(('Z:' + work.replace('/', '\\')).encode(), b'<App.Path>')   # in Wine
        got = got.replace(b'<App.Path>/', b'<App.Path>\\')     # (a path in a message of Jet: d_adox)
        if n.startswith('d_rpt') or n == 'd_de2':               # the files a DataReport exported: their text, not their layout
            drop = os.path.join(src, 'normalize.txt')   # what is where the pages break (page header / footer)
            drop = [re.compile(l.strip().encode()) for l in open(drop, encoding='utf-8') if l.strip() and not l.startswith('#')] \
                if os.path.exists(drop) else []
            exp, got = rpt_normalize(exp, drop), rpt_normalize(got, drop)
        if target != 'linux' and n in WINE_DIR_ORDER:
            exp, got = files_sorted(exp), files_sorted(got)
        if got == exp:
            print(f"ok   {n}")
            passed += 1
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
    print(f"passed {passed}, failed {failed}, without VB6 output {pending}" + (f", known (Wine) {known}" if known else ""))


if __name__ == '__main__':
    main()
