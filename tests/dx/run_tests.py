#!/usr/bin/env python3
# LinBASIC Studio - tests of DirectX 7 for VB (Phase 18): each folder tests/dx/<name>/ is a VB6 project with
# DxVBLib whose program writes out.txt; VB6 made expected/<name>.txt in the VM with dx7vb.dll (VB-TESTS/DEV-18).
# lbvc compiles it, it runs on a screen of Xvfb as big as the VM's (1920 x 946, the forms where VB6 had them), and
# out.txt is compared with VB6's. test.txt of a test:
#   shot X Y W H     a part of the screen (VB6: expected/<name>.png, the same part of the VM's screen) compared pixel
#                    for pixel once the program wrote ready.txt (wait MS first)
#   at X Y           where that part is on our screen (default: X Y of shot)
#   mask X Y W H     a part of that picture not compared (text: the fonts of the systems differ)
#   keys K ...       xdotool keys pressed once ready.txt is there (DirectInput)
#   env NAME=VALUE   for the program
#   serial null|modem COM1 and COM2 of the program joined (serialpair.py: two ptys, VBRT_COM1 / VBRT_COM2) by a null
#                    modem cable, or by a Hayes modem on each and a telephone line between them (Phase 55)
#   dumptol CH PCT   the lines of hex pixels (64 RRGGBB a line, a picture after each "== name" line) compared with a
#                    tolerance: a pixel is alike when no channel is more than CH apart, and up to PCT percent of the
#                    pixels of a picture may be unlike (the Direct3D IM oracles: the RGB device's own rounding)
#   d3d11            Direct3D 11 (Phase 58): the libraries of packaging/build-d3d11.sh (LINBASIC_D3D11_CACHE or
#                    ~/.cache/linbasic-studio/d3d11: LINBASIC_D3D11=its lib/) on the Vulkan of the software rasterizer
#                    (lavapipe, VK_ICD_FILENAMES); without them the test is skipped. The program (d3d11t.bas, D3T_HOLD)
#                    waits after its last Present: the picture of its window - the X11 window of the swap chain - is
#                    taken and must be the picture it read back (bmptol's NAME.bmp). Then the same again on Wayland:
#                    wlhead.c (a compositor without a screen, built here) and Qt's wayland platform, the picture the
#                    compositor got for the subsurface of the swap chain against the readback, and out.txt and the
#                    readback against VB6's as on X11
#   input X Y KEY    (with d3d11) once the program wrote waiting.txt: a click at X, Y of its window and the key KEY
#                    (X11: xdotool; Wayland: wlhead's pointer and keyboard - cmd.txt, the key's code of evdev - and
#                    the click must reach the window, not the swap chain's subsurface over it: its empty input region)
#   bmptol NAME CH PCT  the picture NAME.bmp the program wrote (a readback of the render target) against VB6's
#                    expected/NAME.png: a pixel is alike when no channel is more than CH apart, up to PCT percent of
#                    the pixels may be unlike (the rasterizers of WARP and lavapipe: README, Direct3D 11)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/dx/run_tests.py [names...]
# LBVC_TARGET=win64|win32: the programs for Windows, in Wine on the same Xvfb (out.txt compared; the screenshots
# not: Wine draws the frames of the windows itself)
import glob, os, re, shutil, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))
sys.path.insert(0, os.path.join(HERE, '..'))
from progrun import kill_group   # noqa: E402  (tests/progrun.py)
from lbvc.driver import compile_project, build_exe, find_runtime   # noqa: E402

# what differs by nature (the timing of a run ...): masked on both sides
KNOWN = {
    # (D3DReflect of the shaders the program compiles itself - lines "rt": vkd3d's bytecode is not d3dcompiler_47's -
    # its creator, instruction counts and statistics, the StartTexture / StartSampler of a variable (0 there, -1 in
    # d3dcompiler_47's RDEF), the name of uint (uint, dword), the comparison flag of a comparison sampler, the used
    # components of SV_Position; the layouts, bindings and signatures are the same - README, Direct3D 11)
    'd11_refl': [(r'^rt desc .*$', 'rt desc <the compiler>'), (r'^rt counts .*$', 'rt counts <the compiler>'),
                 (r'^rt gsin \d+ ', 'rt gsin <the compiler> '),
                 (r'^(rt .*) tex -?\d+ (\d+) samp -?\d+ (\d+)$', r'\1 tex <start> \2 samp <start> \3'),
                 (r'^(rt .*name) (?:uint|dword)$', r'\1 <uint>'),
                 (r'^(rt bind \d+ \w+ type 3 point \d+ count \d+ flags) [13] ', r'\1 <sampler> '),
                 (r'^(rt in \d+ SV_[Pp][Oo][Ss][Ii][Tt][Ii][Oo][Nn] .* rw) \d+ ', r'\1 <used> ')],
    'd_sound1': [(r'^(fromfile .* w: \S+ \S+ \S+ \S+ \S+ \S+ )-?\d+$', r'\1<cbSize: not set by dx7vb>'),
                 # (WriteBuffer past the end of the buffer: dx7vb writes bytes of its own stack at 0)
                 (r'^read wrap \d+ \d+', r'read wrap <bytes of the stack of dx7vb>'),
                 (r'^dup read \d+', r'dup read <a byte of the stack of dx7vb>')],
    # (CreateSurfaceFromFile stretching into a size of its desc: the HALFTONE of GDI, colors 1 less)
    'd_draw1': [(r'^(fromfile scaled .* px=)\S+ \S+$', r'\1<HALFTONE>')],
    # (WriteBuffer past the end of the buffer: dx7vb writes bytes of its own stack at 0)
    'd_sound2': [(r'^entire2( \d+){8}', r'entire2 <8 bytes of the stack of dx7vb>')],
    # (a pixel on the edge of two texels: which one, the steps of the RGB device decide)
    'r_tex': [(r'^(grad amb=1\.00 c=)\S+', r'\1<the texel at the edge>')],
    # (Format in the VM's Greek locale: a decimal comma)
    'r_im3': [(r'(\d),(\d{4})', r'\1.\2')],
    # (msxsl:format-date without a locale: the names of the user's locale, Greek in the VM)
    # (the path of the program in the text of msxml6.dll: VB-TESTS in the VM)
    'r_xmlval': [(r"While loading schema '[^']*' following", r"While loading schema '<the path>' following")],
    'r_xslt': [(r'len=\d+ \[3\|6\|123\|2004 \S+ 05\|-1\]', 'len=<n> [3|6|123|2004 <MMM of the locale> 05|-1]'),
               (r'len=\d+ (\[abc\|.*\|05/03/2004 )[^|]+(\|3/5/2004)', r'len=<n> \1<dddd of the locale>\2'),
               # (msxsl:script in VBScript: the VBScript of Wine on Linux - UCase of Greek - and CDbl("10.50") of the
               # VM's Greek locale)
               (r'len=\d+ \[(ALPHA & OMEGA!13;)\\u0392\S*?!4(;GAMMA!5;DELTA!5;)[0-9.]+\]', r'len=<n> [\1<B upper case>!4\2<CDbl of the locale>]')],
    # (the caps of the VM's card with 3D acceleration, VBoxSVGA: textures of 16384, point sizes in the FVF, vs.3.0;
    # ours: the software device, vs.1.1; and the tan of D3DX8, a last digit)
    'r_d8obj': [(r'^(caps hal 0 type=1) maxtex=\d+ (lights=8) fvf=\w+ vs=\w+$', r'\1 maxtex=<the card> \2 fvf=<the card> vs=<the card>'),
                (r'^(persp \d\.\d{3})\d', r'\1<the tan of D3DX8>')],
    # (the pixel shaders of the VM's card: ps.1.4; ours ps.1.1)
    'r_d8shade': [(r'^caps vs=FFFE0101 ps=\w+ ', r'caps vs=FFFE0101 ps=<the card> ')],
    # (the ErrLog of D3DX: our own words for what is wrong in the source, its length)
    'r_d8asm': [(r' 88760B59 \(\d+\)', r' 88760B59 (<the message>)')],
    # (the decimal comma of the VM; a time of the clock in whole milliseconds back to music time: 1535 or 1536)
    'r_dmusic': [(r'(\d),(\d)', r'\1.\2'), (r'^c2m 153[456] ', r'c2m <1536> ')],
    # (the timing of a secondary segment of a wave and of the stops just after a start; the folder of the file)
    'r_dmusic8': [(r'^(wavstopped|wav:|stops:).*$', r'\1 <the timing of DirectMusic>'),
                  (r'^name 0 \[.*[\\/]', r'name 0 [<folder>\\')],
    # (the decimal comma of the VM; an Ω of a String in the ANSI of the Greek VM)
    'r_dplay': [(r'(\d),(\d)', r'\1.\2'), (r'^getsbad \[A.B\]', r'getsbad [A?B]')],
    # DirectPlay (rd42, rd43, rd55): the address of the VM's network card and its device URL (the keys of dpnet's NAT
    # traversal: of the VM, not of the program)
    'r_dplay2': [(r'hostname=[0-9.]+', r'hostname=<ip>'), (r'^(.:  device ).*$', r'\1<device>')],
    # (and B's two queries (lEnumCount 2): A's log has one of them in rd42, both in rd55 — the messages run at once on
    # dpnet's threads, and VB6's Log = Log & ... of the one keeps or loses the other's)
    'r_dplay4': [(r'hostname=[0-9.]+', r'hostname=<ip>'), (r'^(.:  device ).*$', r'\1<device>'),
                 (r'^(A:EnumHostsQuery .*\n)(?=A:EnumHostsQuery)', r'')],
    'r_dplay3': [(r'hostname=[0-9.]+', r'hostname=<ip>'), (r'^(.:  device ).*$', r'\1<device>')],
    # DirectPlay Voice (rd64, Windows XP): GetCompressionType(0) gives what was on dpvoice's stack in two fields
    # MSXML (rd65): the decimal comma of the VM
    'r_msxml': [(r'(\d),(\d)', r'\1.\2')],
    'r_dvoice': [(r'^(ct 0 0 \{0{8}-0{4}-0{4}-0{4}-0{12}\} \[\] \[\]) -?\d+ -?\d+$', r'\1 <the stack of dpvoice>')],
    # DirectPlay 4 (VB6 oracle DEV-35 d1, Windows XP): the names of the connections in the language of Windows (Greek);
    # the modems of the computer; an Ω in the ANSI of the Greek VM; the decimal comma; what dx7vb's memory held in
    # the room WriteString leaves, past the end of a message, after the length of an empty String; the pointers of
    # the system messages (addresses of dx7vb, offsets in the message ours) and what dplayx makes up (the instance's
    # GUID, Reserved1); GetDPEnumConnections with DPCONNECTION_DIRECTPLAYLOBBY: error 5 and, in dx7vb, an empty
    # enumeration in the variable all the same
    'r_dp4a': [(r'^(conn \d \[)[^\]]*(\])', r'\1<the name in the language of Windows>\2'),
               (r'^modems \d+', r'modems <of the computer>'),
               (r'(LB35 |Hi|chat )[\xd9O?]', r'\1<Omega>'),
               (r'^(r[fd] -?\d+),(\d+)', r'\1.\2'),
               (r'(0600000048006900A9030000)\w{8}', r'\1<the room of WriteString>'),
               (r'^rstr0 \[.*\] \d+ 0$', r'rstr0 <what follows the length of an empty String, up to a 0>'),
               (r'^rl past -?\d+', r'rl past <past the end>'),
               (r'^lobby connections 5 5 \d+', r'lobby connections 5 5 <an empty enumeration in dx7vb>'),
               (r'^((?:H|C) msg from=\S+ to=\S+ size \d+ \d+ w) .*?( read=)', r'\1 <the room of WriteString>\2'),
               (r'^(peek 0 size \d+ \d+ w) .*$', r'\1 <the room of WriteString>'),
               (r'^(\S+ sys )(\d+)( to=\S+ size \d+ \d+ w)(.*)$', lambda m: dp4_sysmask(m))],
}

# DirectPlay 4 over the serial link (Phase 55, VB6 oracle DEV-55 r_dpser, Windows XP): the same as r_dp4a
KNOWN['r_dpser'] = KNOWN['r_dp4a']
# ... over modems (DEV-55 r_dpmdm, Windows XP)
KNOWN['r_dpmdm'] = KNOWN['r_dp4a']
# DirectPlay 8 over modems (DEV-55 r_dpmdm8, Windows XP): the names of the service providers in the language of Windows
# (Greek), the threads of dpnet's provider (by the processors of the computer: 4 in the VM)
KNOWN['r_dpmdm8'] = [(r'^(sp\d) .*? (\{[0-9A-F-]{36}\} \d+ \d+)$', r'\1 <the name in the language of Windows> \2'),
                     (r'^(spcaps \w+ 0 36 32) \d+ ', r'\1 <threads> ')]


def dp4_sysmask(m):
    """(r_dp4a: the pointers of a DirectPlay 4 system message, the GUID of the instance and Reserved1)"""
    w = m.group(4).split(' ')
    pos = {'3': (4, 8, 9), '5': (3, 5, 9, 10), '258': (3,), '259': (4, 5, 6), '260': (3, 4, 5, 6, 13, 14, 15),
           '265': (5, 8)}.get(m.group(2), ())
    w = [t for t in w if t != ''] if m.group(4).startswith(' ') else w
    for i in pos:
        if i < len(w):
            w[i] = '<p>'
    return m.group(1) + m.group(2) + m.group(3) + ' ' + ' '.join(w) + (' ' if m.group(4).endswith(' ') else '')


# in Wine (LBVC_TARGET win64/win32), because of Wine, not of LinBASIC: the texts of the system for the HRESULTs
# (FormatMessage: Wine's "Call failed." for Windows' "Unspecified error" ...) and where the windows are (Wine draws
# their frames itself, without a window manager)
WINE_KNOWN = [(r'(Automation error\|)(.*?)(  src=\S+)?$', r'\1<the text of the system>\3'),
              (r'^pic rect .*$', r'pic rect <Wine: the frames of the windows>')]


def norm(name, text):
    text = text.replace('\r\n', '\n')
    if os.environ.get('LBVC_TARGET', 'linux') != 'linux':
        for pat, rep in WINE_KNOWN:
            text = re.sub(pat, rep, text, flags=re.M)
    for pat, rep in KNOWN.get(name, []):
        text = re.sub(pat, rep, text, flags=re.M)
    return text


def spec(d):
    s = {'shot': None, 'at': None, 'mask': [], 'keys': [], 'env': {}, 'wait': 1000, 'dumptol': None, 'serial': None,
         'd3d11': False, 'bmptol': [], 'input': None}
    p = os.path.join(d, 'test.txt')
    if os.path.exists(p):
        for ln in open(p):
            w = ln.split()
            if not w or w[0].startswith('#'):
                continue
            if w[0] == 'shot':
                s['shot'] = tuple(int(x) for x in w[1:5])
            elif w[0] == 'at':
                s['at'] = (int(w[1]), int(w[2]))
            elif w[0] == 'mask':
                s['mask'].append(tuple(int(x) for x in w[1:5]))
            elif w[0] == 'keys':
                s['keys'] += w[1:]
            elif w[0] == 'dumptol':
                s['dumptol'] = (int(w[1]), float(w[2]))
            elif w[0] == 'd3d11':
                s['d3d11'] = True
            elif w[0] == 'input':
                s['input'] = (int(w[1]), int(w[2]), w[3])
            elif w[0] == 'bmptol':
                s['bmptol'].append((w[1], int(w[2]), float(w[3])))
            elif w[0] == 'wait':
                s['wait'] = int(w[1])
            elif w[0] == 'serial':
                s['serial'] = w[1]
            elif w[0] == 'env':
                k, _, v = w[1].partition('=')
                s['env'][k] = v
    return s


HEXLINE = re.compile(r'^[0-9A-F]{6}( [0-9A-F]{6})* ?$')


def compare_dumps(exp, got, tol):
    """the texts with the pictures compared within a tolerance (dumptol); None when alike"""
    ch, pct = tol
    el, gl = exp.splitlines(), got.splitlines()
    if len(el) != len(gl):
        return f"{len(gl)} lines for {len(el)}"
    name, bad, tot, probs = '', 0, 0, []

    def close():
        if tot and bad * 100.0 / tot > pct:
            probs.append(f"{name}: {bad} of {tot} pixels apart")
    for a, b in zip(el, gl):
        if a.startswith('== '):
            close()
            name, bad, tot = a[3:], 0, 0
        if HEXLINE.match(a) and HEXLINE.match(b):
            ta, tb = a.split(), b.split()
            if len(ta) != len(tb):
                return f"{name}: a line of {len(tb)} pixels for {len(ta)}"
            for x, y in zip(ta, tb):
                u, v = int(x, 16), int(y, 16)
                tot += 1
                if any(abs(((u >> s) & 255) - ((v >> s) & 255)) > ch for s in (0, 8, 16)):
                    bad += 1
        elif a != b:
            return f"line differs: VB6 {a!r} LinBASIC {b!r}"
    close()
    return '; '.join(probs) or None


def compare_shot(got_png, exp_png, sp):
    from PIL import Image, ImageChops
    _, _, w, h = sp['shot']
    x, y = sp['at'] or sp['shot'][:2]
    a = Image.open(exp_png).convert('RGB')
    b = Image.open(got_png).convert('RGB').crop((x, y, x + w, y + h))
    if a.size != b.size:
        return f"picture {b.size} vs {a.size}"
    for mx, my, mw, mh in sp['mask']:
        blank = Image.new('RGB', (mw, mh))
        a.paste(blank, (mx, my)); b.paste(blank, (mx, my))
    d = ImageChops.difference(a, b)
    bb = d.getbbox()
    if not bb:
        return None
    n = sum(1 for p in d.getdata() if p != (0, 0, 0))
    return f"{n} pixels differ in {bb}"


def d3d11_env():
    """the environment of a Direct3D 11 test, or None when the libraries are not built (build-d3d11.sh)"""
    cache = os.environ.get('LINBASIC_D3D11_CACHE') or os.path.join(
        os.environ.get('XDG_CACHE_HOME') or os.path.expanduser('~/.cache'), 'linbasic-studio', 'd3d11')
    lib = os.environ.get('LINBASIC_D3D11') or os.path.join(cache, 'lib')
    if not os.path.exists(os.path.join(lib, 'libdxvk_d3d11.so.0')):
        return None
    env = {'LINBASIC_D3D11': lib}
    for icd in ('/usr/share/vulkan/icd.d/lvp_icd.json', '/usr/share/vulkan/icd.d/lvp_icd.x86_64.json'):
        if os.path.exists(icd):
            env['VK_ICD_FILENAMES'] = icd
            break
    return env


def compare_bmp(got, exp_png, ch, pct):
    """a readback (bmptol) against VB6's picture; None when alike"""
    from PIL import Image
    if not os.path.exists(got):
        return f"no {os.path.basename(got)}"
    a = Image.open(exp_png).convert('RGB')
    b = Image.open(got).convert('RGB')
    if a.size != b.size:
        return f"picture {b.size} vs {a.size}"
    bad = worst = 0
    for u, v in zip(a.getdata(), b.getdata()):
        d = max(abs(u[0] - v[0]), abs(u[1] - v[1]), abs(u[2] - v[2]))
        worst = max(worst, d)
        bad += d > ch
    tot = a.size[0] * a.size[1]
    if bad * 100.0 / tot > pct:
        return f"{os.path.basename(got)}: {bad} of {tot} pixels more than {ch} apart (at most {worst})"
    return None


class Skip(Exception):
    pass


def wait_file(path, proc, secs):
    t = time.time()
    while not os.path.exists(path) and time.time() - t < secs and proc.poll() is None:
        time.sleep(0.1)
    return os.path.exists(path)


def x11_window_shot(env, w, h, out):
    """the picture of the deepest X window of w x h (the swap chain's, inside the form's) into out"""
    r = subprocess.run(['xwininfo', '-root', '-tree'], env=env, capture_output=True, text=True)
    wid = None
    for ln in r.stdout.splitlines():
        m = re.match(r'\s*(0x[0-9a-f]+) .*?\s(\d+)x(\d+)[+-]', ln)
        if m and int(m.group(2)) == w and int(m.group(3)) == h:
            wid = m.group(1)
    if not wid:
        return False
    subprocess.run(['import', '-window', wid, out], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return os.path.exists(out)


def bmp_size(path):
    from PIL import Image
    with Image.open(path) as im:
        return im.size


_WLHEAD = []


def wlhead():
    """the compositor of the Wayland pass (tests/dx/wlhead.c), built once; None without libwayland-server"""
    if not _WLHEAD:
        exe = os.path.join(HERE, 'work', 'wlhead')
        os.makedirs(os.path.dirname(exe), exist_ok=True)
        try:
            fl = subprocess.run(['pkg-config', '--cflags', '--libs', 'wayland-server'], capture_output=True, text=True)
            r = subprocess.run(['gcc', '-O2', '-o', exe, os.path.join(HERE, 'wlhead.c')] + fl.stdout.split(),
                               capture_output=True, text=True) if fl.returncode == 0 else fl
            _WLHEAD.append(exe if r.returncode == 0 else None)
        except OSError:
            _WLHEAD.append(None)
    return _WLHEAD[0]


# xdotool's names of the keys of the tests -> the codes of evdev (wlhead's keyboard)
EVDEV = dict(zip('qwertyuiop', range(16, 26)), **dict(zip('asdfghjkl', range(30, 39))), **dict(zip('zxcvbnm', range(44, 51))))


def d3d11_wayland(n, src, work, exe, sp, env0):
    """the Wayland pass of a Direct3D 11 test: None when alike"""
    wl = wlhead()
    if not wl:
        return None
    for f in ('out.txt', 'ready.txt', 'go.txt', 'waiting.txt') + tuple(b + '.bmp' for b, _, _ in sp['bmptol']):
        if os.path.exists(os.path.join(work, f)):
            os.remove(os.path.join(work, f))
    rt = os.path.join(HERE, 'work', '.wlrt')
    os.makedirs(rt, mode=0o700, exist_ok=True)
    os.chmod(rt, 0o700)
    dump = os.path.join(work, 'wayland')
    shutil.rmtree(dump, ignore_errors=True)
    os.makedirs(dump)
    sock = 'wl%d' % os.getpid()
    if os.path.exists(os.path.join(rt, sock)):
        os.remove(os.path.join(rt, sock))
    comp = subprocess.Popen([wl, sock, dump], env=dict(os.environ, XDG_RUNTIME_DIR=rt), stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL)
    try:
        t = time.time()
        while not os.path.exists(os.path.join(rt, sock)) and time.time() - t < 10:
            time.sleep(0.05)
        env = dict(env0, XDG_RUNTIME_DIR=rt, WAYLAND_DISPLAY=sock, QT_QPA_PLATFORM='wayland',
                   QT_WAYLAND_SHELL_INTEGRATION='wl-shell', QT_WAYLAND_DISABLE_WINDOWDECORATION='1', D3T_HOLD='1')
        env.pop('DISPLAY', None)
        p = subprocess.Popen([exe], cwd=work, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                             start_new_session=True)
        shot = None
        if sp['input'] and wait_file(os.path.join(work, 'waiting.txt'), p, 60):
            time.sleep(0.5)                     # (wlhead's pointer and keyboard: the click and the key, Phase 58b)
            x, y, key = sp['input']
            with open(os.path.join(dump, 'cmd.tmp'), 'w') as f:
                f.write(f'click {x} {y}\nkey {EVDEV[key]}\n')
            os.rename(os.path.join(dump, 'cmd.tmp'), os.path.join(dump, 'cmd.txt'))
        if wait_file(os.path.join(work, 'ready.txt'), p, 90):
            time.sleep(1.0)
            for b, _, _ in sp['bmptol'][:1]:
                size = bmp_size(os.path.join(work, b + '.bmp'))
                from PIL import Image
                for f in sorted(glob.glob(os.path.join(dump, 'sub*.ppm'))):
                    with Image.open(f) as im:
                        if im.size == size:
                            shot = os.path.join(work, 'wayland.png')
                            im.convert('RGB').save(shot)
            open(os.path.join(work, 'go.txt'), 'w').close()
        try:
            _, err = p.communicate(timeout=60)
        except subprocess.TimeoutExpired:
            kill_group(p)
            return 'Wayland: timeout'
        if p.returncode != 0:
            return f'Wayland: exit {p.returncode}: {err.decode(errors="replace")[-500:]}'
    finally:
        comp.terminate()
    out = os.path.join(work, 'out.txt')
    got = norm(n, open(out, encoding='latin-1').read()) if os.path.exists(out) else ''
    exp = norm(n, open(os.path.join(src, 'expected', n + '.txt'), encoding='latin-1').read())
    if got != exp:
        return 'Wayland: output differs: ' + got[:300]
    if sp['input']:                             # (the click went to the window under the picture)
        log = open(os.path.join(dump, 'input.log')).read() if os.path.exists(os.path.join(dump, 'input.log')) else ''
        if not re.search(r'^click \d+ \d+: top\d+ ', log, re.M):
            return 'Wayland: the click did not reach the window: ' + log[:300]
    for name, ch, pct in sp['bmptol']:
        r = compare_bmp(os.path.join(work, name + '.bmp'), os.path.join(src, 'expected', name + '.png'), ch, pct)
        if r:
            return 'Wayland: picture differs: ' + r
        if not shot:
            return 'Wayland: no picture of the swap chain from the compositor'
        r = compare_bmp(shot, os.path.join(work, name + '.bmp'), 2, 0)
        if r:
            return 'Wayland: the picture presented is not the one read back: ' + r
    return None


def run(n):
    src = os.path.join(HERE, n)
    vbp = glob.glob(os.path.join(src, '*.vbp'))[0]
    work = os.path.join(HERE, 'work', n)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    for f in os.listdir(src):
        fp = os.path.join(src, f)
        if os.path.isfile(fp) and os.path.splitext(f)[1].lower() not in ('.frm', '.frx', '.bas', '.cls', '.vbp', '.txt'):
            shutil.copy(fp, work)
        elif os.path.isdir(fp) and f != 'expected':  # (the data of a test: cases/ of r_xslt, r_xmlval)
            shutil.copytree(fp, os.path.join(work, f))
    sp = spec(src)
    if sp['d3d11']:
        e = d3d11_env()
        if e is None:
            raise Skip('the libraries of Direct3D 11 are not built (packaging/build-d3d11.sh)')
        if os.environ.get('LBVC_TARGET', 'linux') != 'linux':
            raise Skip('Direct3D 11 in Wine: not a test of LinBASIC')
        sp['env'].update(e)
    csrc, _ = compile_project([vbp])
    target = os.environ.get('LBVC_TARGET', 'linux')
    exe = build_exe(csrc, os.path.join(work, 'prog'), find_runtime(), target=target) or os.path.join(work, 'prog')
    xdg = os.path.join(HERE, 'work', '.xdg')
    os.makedirs(xdg, mode=0o700, exist_ok=True)
    os.chmod(xdg, 0o700)
    disp = ':%d' % (60 + os.getpid() % 30)
    xv = subprocess.Popen(['Xvfb', disp, '-screen', '0', '1920x946x24', '-nolisten', 'tcp'],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    sp_pair = None
    try:
        if sp['serial']:                         # (COM1 and COM2 joined: a null modem or two modems, Phase 55)
            sp_pair = subprocess.Popen([sys.executable, os.path.join(HERE, 'serialpair.py'), sp['serial'], 'pty', 'pty',
                                        os.path.join(work, 'line.log')], stdout=subprocess.PIPE, text=True)
            w = sp_pair.stdout.readline().split()
            sp['env'].update(VBRT_COM1=w[1], VBRT_COM2=w[2])
        time.sleep(1)
        env = dict(os.environ, DISPLAY=disp, QT_QPA_PLATFORM='xcb', XDG_RUNTIME_DIR=xdg, VBRT_NO_ERRBOX='1',
                   LBVC_THEME='light', LINBASIC_DX_WINDOWED='1', LINBASIC_DX_SOUND='none')
        if sp['d3d11']:
            env['D3T_HOLD'] = '1'
        env.pop('WAYLAND_DISPLAY', None)
        env.update(sp['env'])
        cmd = [exe]
        if target != 'linux':
            cmd = ['wine', exe]
            env.pop('QT_QPA_PLATFORM', None)
            env.setdefault('WINEDEBUG', '-all')
        p = subprocess.Popen(cmd, cwd=work, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                             start_new_session=os.name != 'nt')   # (kill_group: Wine with it)
        ready = os.path.join(work, 'ready.txt')
        presented = None
        if sp['input'] and target == 'linux' and wait_file(os.path.join(work, 'waiting.txt'), p, 60):
            time.sleep(0.5)                     # (a click into the picture of Direct3D, a key: the form gets them)
            ids = subprocess.run(['xdotool', 'search', '--onlyvisible', '--pid', str(p.pid)], env=env,
                                 capture_output=True, text=True).stdout.split()
            if ids:
                x, y, key = sp['input']
                subprocess.run(['xdotool', 'mousemove', '--window', ids[0], str(x), str(y), 'click', '1'], env=env)
                time.sleep(0.3)
                subprocess.run(['xdotool', 'windowfocus', '--sync', ids[0]], env=env, stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL, timeout=10)
                subprocess.run(['xdotool', 'key', key], env=env)
        if sp['d3d11'] and target == 'linux':   # (the window's picture after the last Present: D3T_HOLD)
            if wait_file(ready, p, 90):
                time.sleep(1.0)
                for b, _, _ in sp['bmptol'][:1]:
                    presented = os.path.join(work, 'x11.png')
                    if not x11_window_shot(env, *bmp_size(os.path.join(work, b + '.bmp')), presented):
                        presented = ''
                open(os.path.join(work, 'go.txt'), 'w').close()
        if sp['shot'] or sp['keys']:
            t = time.time()
            while not os.path.exists(ready) and time.time() - t < 60 and p.poll() is None:
                time.sleep(0.1)
            time.sleep(0.3)
            if sp['keys'] and target != 'linux':    # Wine: the keys go to the window that has the X focus (no WM)
                subprocess.run(['xdotool', 'search', '--onlyvisible', '--class', 'prog.exe', 'windowfocus', '--sync'],
                               env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=10)
                time.sleep(0.3)
            for k in sp['keys']:
                subprocess.run(['xdotool', 'key', '--delay', '80', k], env=env)
                time.sleep(0.25)
            if sp['shot']:
                time.sleep(sp['wait'] / 1000)
                subprocess.run(['import', '-window', 'root', os.path.join(work, 'shot.png')], env=env)
        try:
            p.wait(timeout=90 if not sp['shot'] else 3)
        except subprocess.TimeoutExpired:
            kill_group(p)
            if not sp['shot']:
                return "timeout"
        if sp['d3d11'] and target == 'linux' and p.returncode != 0:
            return f"exit {p.returncode}"
    finally:
        xv.terminate()
        if sp_pair:
            sp_pair.terminate()
    out = os.path.join(work, 'out.txt')
    got = norm(n, open(out, encoding='latin-1').read()) if os.path.exists(out) else ''
    exp = norm(n, open(os.path.join(src, 'expected', n + '.txt'), encoding='latin-1').read())
    if sp['dumptol']:
        r = compare_dumps(exp, got, sp['dumptol'])
        if r:
            return 'output differs: ' + r
    elif got != exp:
        import difflib
        return 'output differs:\n' + ''.join(difflib.unified_diff(exp.splitlines(True), got.splitlines(True), 'VB6', 'LinBASIC', n=0))
    for name, ch, pct in sp['bmptol']:
        r = compare_bmp(os.path.join(work, name + '.bmp'), os.path.join(src, 'expected', name + '.png'), ch, pct)
        if r:
            return 'picture differs: ' + r
        if presented is not None and target == 'linux':
            if not presented:
                return 'no X11 window of the swap chain'
            r = compare_bmp(presented, os.path.join(work, name + '.bmp'), 2, 0)
            if r:
                return 'the picture presented is not the one read back: ' + r
    if sp['d3d11'] and target == 'linux':
        r = d3d11_wayland(n, src, work, exe, sp, env)
        if r:
            return r
    if sp['shot'] and target == 'linux':
        r = compare_shot(os.path.join(work, 'shot.png'), os.path.join(src, 'expected', n + '.png'), sp)
        if r:
            return 'picture differs: ' + r
    return None


def run_fxdmo():
    """the effects of DirectSound 8 as dsdmo.dll makes them (runtime/forms/dx8_dmo.inc, Phase 20.10): fxdmo.cpp built
    and run, the hashes of its outputs against expected.txt (made from the DMOs of Windows 7 in the VM)"""
    d = os.path.join(HERE, 'fxdmo')
    work = os.path.join(d, 'work')
    os.makedirs(work, exist_ok=True)
    exe = os.path.join(work, 'fxdmo')
    r = subprocess.run(['g++', '-O2', '-o', exe, os.path.join(d, 'fxdmo.cpp')], capture_output=True, text=True)
    if r.returncode:
        return 'build: ' + r.stderr[-2000:]
    r = subprocess.run([exe, os.path.join(d, 'expected.txt')], capture_output=True, text=True, timeout=600)
    bad = [ln for ln in r.stdout.splitlines() if ln.startswith('FAIL')]
    return '\n'.join(bad) if bad else None


def run_compose():
    """the composer of DirectMusic as dmcompos.dll makes it (runtime/forms/dx_compose.inc, Phase 20.10): compose.cpp
    built and run on the chord maps and style of mkdm.py, the hashes of its dumps of cases.txt against expected.txt
    (made by dmcompos of Windows 7 in the VM, VB-TESTS/DEV-20/comp2)"""
    d = os.path.join(HERE, 'compose')
    work = os.path.join(d, 'work')
    os.makedirs(work, exist_ok=True)
    r = subprocess.run([sys.executable, os.path.join(d, 'mkdm.py'), work], capture_output=True, text=True)
    if r.returncode:
        return 'mkdm: ' + r.stderr[-2000:]
    exe = os.path.join(work, 'compose')
    r = subprocess.run(['g++', '-O2', '-o', exe, os.path.join(d, 'compose.cpp')], capture_output=True, text=True)
    if r.returncode:
        return 'build: ' + r.stderr[-2000:]
    r = subprocess.run([exe, work, os.path.join(d, 'cases.txt'), os.path.join(d, 'expected.txt'),
                        os.path.join(d, 'scases.txt'), os.path.join(d, 'sexpected.txt')], capture_output=True,
                       text=True, timeout=600)
    return None if r.returncode == 0 else r.stdout[-3000:] + r.stderr[-1000:]


def main():
    names = sys.argv[1:] or sorted(os.path.basename(d) for d in glob.glob(os.path.join(HERE, '*'))
                                   if os.path.isdir(d) and glob.glob(os.path.join(d, '*.vbp'))) + ['fxdmo', 'compose']
    bad = skip = 0
    for n in names:
        try:
            r = run_fxdmo() if n == 'fxdmo' else run_compose() if n == 'compose' else run(n)
        except Skip as e:
            print(f"SKIP {n} ({e})")
            skip += 1
            continue
        except Exception as e:                  # noqa: BLE001
            r = f"error: {e}"
        print(('OK   ' if r is None else 'FAIL ') + n + ('' if r is None else '\n' + r))
        bad += r is not None
    print(f"{len(names) - bad - skip}/{len(names)} OK" + (f", {skip} skipped" if skip else ''))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
