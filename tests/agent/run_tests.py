#!/usr/bin/env python3
# LinBASIC Studio - Microsoft Agent (Phase 17). 17.2: the reader of the character files (runtime/forms/agent_acs.inc)
# through tests/agent/acsdump.cpp, on the characters of the user (LinBASIC ships none): LBVC_AGENT_CHARS is a folder
# with them (the Agent folder of Tools > Options). expected/acs-<name>-<md5 of the file>.txt is what acsdump gave for
# that very file (sizes, counts, hashes of the texts and of every frame drawn: nothing of the character itself);
# a character with no such file is only read (no errors). Merlin's numbers are those VB6 gave in the Win7 VM
# (ag1/expected/vb6-win7.txt: 73 animations, 128x128, Speed 156, Pitch 50, LanguageID 1033, balloon 2 x 32).
# Damaged files (cut, bytes changed) must give an error, never a crash.
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#   python3 tests/agent/run_tests.py [ag1 ag2 ...]
import hashlib, os, random, re, shutil, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
WORK = os.path.join(HERE, 'work')
sys.path.insert(0, os.path.join(HERE, '..', '..', 'compiler'))

# 17.3: VB6 programs with the Agent control (expected/vb6-win7.txt: VB6 in the Win7 VM, VB-TESTS/DEV-17); the
# characters they load come from LBVC_AGENT_CHARS (LINBASIC_AGENT_CHARS of the runtime)
# name: (project, the output, the files of LBVC_AGENT_CHARS it needs next to it: (from, to))
PROGRAMS = {
    'ag1': ('Ag1.vbp', 'ag1.txt', []),
    'ag2': ('Ag2.vbp', 'ag2.txt', []),
    'ag3': ('Ag3.vbp', 'ag3.txt', []),
    'ag15': ('Ag15.vbp', 'ag15.txt', [('merlin15.acs', 'merlin15.acs')]),
    'ag4': ('Ag4.vbp', 'ag4.txt', []),
    'ag5': ('Ag5.vbp', 'ag5.txt', []),
    'ag6': ('Ag6.vbp', 'ag6.txt', []),
    'ag7': ('Ag7.vbp', 'ag7.txt', []),
    'agf': ('Agf.vbp', 'agf.txt', [(f, '../acf/genie/' + f) for f in
                                   ('Genie.acf', 'RestPose.aca', 'Show.aca', 'Hide.aca', 'Greet.aca', 'Explain.aca')]),
}
# the texts of Windows in the VM are Greek; the runtime has the English ones of Windows
GREEK = {
    'Δεν είναι δυνατή η εύρεση του καθορισμένου αρχείου από το σύστημα.': 'The system cannot find the file specified.',
    'Η παράμετρος είναι εσφαλμένη.': 'The parameter is incorrect.',
}
# the voice is the system's (Windows: SAPI 5 "Microsoft Anna - ..."; Linux: eSpeak NG); voice input: 17.6
KNOWN = [
    (re.compile(r' TTS=.+$'), ' TTS=<the voice of the system>'),   # (empty: a character without a voice, agf)
    (re.compile(r'(TTS M|G)=\[[^]]*\]'), r'\1=[<the voice of the system>]'),
    (re.compile(r' SR=.+$'), ' SR=<the recognizer of the system>'),
    (re.compile(r'SRModeID=\[[^]]+\]'), 'SRModeID=[<the recognizer of the system>]'),
    # ag7: the confidence of what was heard (SAPI 5 gave 50 or 100 for the same phrase)
    (re.compile(r'Conf=\d+( Voice=\[[^]]+\])'), r'Conf=C\1'),
]


def norm(lines):
    out = []
    for l in lines:
        # ag6: the mouse agent of the VM puts the pointer 1 pixel off at times (464,369 for 465,370)
        if re.search(r'\b(Dbl)?Click \w+ b=', l):
            l = re.sub(r'\b([xy])=(\d+)', lambda m: f'{m.group(1)}={int(m.group(2)) + 2 - (int(m.group(2)) + 2) % 5}', l)
        # ag6: VB6 gave ActiveClientChange Genie True when Genie was loaded while Merlin had the input (one client:
        # not understood; ag2 loads the two in Form_Load and gets none)
        if re.search(r' ActiveClientChange \w+ True$', l):
            continue
        for g, e in GREEK.items():
            l = l.replace(g, e)
        l = re.sub(r'(^| )\d+[.,]\d( |$)', r'\1T\2', l)     # the times of ag2, ag4 (tenths of a second)
        for rx, rep in KNOWN:
            l = rx.sub(rep, l)
        out.append(l)
    return out


# two characters: their requests and events run side by side, so the order between them depends on the times of
# the animations and of the speech; each character's own order is compared (and what has no character, in order)
STREAMS = {'ag2', 'ag4', 'ag5'}
# what the voice decides: the times of the voice of the VM (SAPI 5 Anna: 0.6 s before its first word) and of the
# system here (eSpeak NG) differ, and in the VM a Speak failed when the speech of another character overlapped it
# ("The audio device cannot be accessed": Agent has one voice; ag5 shows it on purpose). LBVC_AGENT_STRICT=1: all
SPEECH = {
    'ag2': [re.compile(r'q1[36] |Genie$|BalloonShow Genie|BalloonHide Genie'), re.compile(r'^fin ')],
    'ag3': [re.compile(r'^RQ2 |^RequestComplete st=0 n=0 \[\]$')],
    # (ag4: Merlin's Speak overlapped Genie's in the VM and failed there: "The audio device cannot be accessed")
    'ag4': [re.compile(r'BalloonShow Genie|BalloonHide Genie|q3 |q8 |q11 |Hide Genie|^T fin |^Verify that the sound card')],
}


def streams(name, lines):
    if name not in STREAMS:
        return {'': lines}
    who, out = {}, {}
    for l in lines:
        m = re.match(r'^(?:T )?q(\d+) (G |M )?', l)
        if m and not l.startswith(('T RequestStart', 'T RequestComplete')):
            who[m.group(1)] = 'G' if m.group(2) == 'G ' else 'M'
    for l in lines:
        k = 'G' if 'Genie' in l else 'M' if 'Merlin' in l else ''
        m = re.search(r'\bq(\d+)\b', l)
        if not k and m:
            k = who.get(m.group(1), '')
        out.setdefault(k, []).append(l)
    return out


def speech_free(name, lines):
    rx = [] if os.environ.get('LBVC_AGENT_STRICT') else SPEECH.get(name, [])
    return [l for l in lines if not any(r.search(l) for r in rx)]


def run_program(name, chars):
    from lbvc.driver import compile_project, build_exe, find_runtime
    vbp, out, need = PROGRAMS[name]
    work = os.path.join(WORK, name)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(os.path.join(HERE, name), work, ignore=shutil.ignore_patterns('expected'))
    for src, dst in need:
        d = os.path.normpath(os.path.join(work, dst))
        os.makedirs(os.path.dirname(d), exist_ok=True)
        shutil.copy(os.path.join(chars, src), d)
    csrc, _ = compile_project([os.path.join(work, vbp)], 'cp1252')
    exe = os.path.join(work, name)
    build_exe(csrc, exe, find_runtime())
    env = dict(os.environ, QT_QPA_PLATFORM='offscreen', LINBASIC_AGENT_CHARS=chars, VBRT_MCI_SINK='none')
    env.setdefault('XDG_RUNTIME_DIR', tempfile.gettempdir())
    script = os.path.join(HERE, name, 'script.txt')
    if os.path.exists(script):                  # a user at the mouse and the keyboard: Xvfb and xdotool (17.5)
        rc = run_script(exe, work, env, script)
    else:
        rc = subprocess.run([exe], cwd=work, env=env, capture_output=True, timeout=120).returncode
    p = os.path.join(work, out)
    got = open(p, 'rb').read().decode('cp1252', 'replace').replace('\r', '').rstrip('\n').split('\n') if os.path.exists(p) else []
    return rc, got


# script.txt of a program: what the user does (the same script drives VB6 in the VM: tools/ag_vmdrive.py of the
# environment). Here: a screen of Xvfb as big as the work area of the VM (1920 x 906), xdotool on it, never the
# screen of the host
XKEYS = {'enter': 'Return', 'esc': 'Escape', 'tab': 'Tab', 'up': 'Up', 'down': 'Down', 'space': 'space'}


def run_script(exe, work, env, script):
    import time
    disp = None
    for n in range(91, 120):
        if not os.path.exists(f'/tmp/.X11-unix/X{n}') and not os.path.exists(f'/tmp/.X{n}-lock'):
            disp = f':{n}'
            break
    xv = subprocess.Popen(['Xvfb', disp, '-screen', '0', '1920x906x24', '-nolisten', 'tcp'],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        for _ in range(50):
            if os.path.exists(f'/tmp/.X11-unix/X{disp[1:]}'):
                break
            time.sleep(0.1)
        say = os.path.join(work, 'say.txt')
        e = dict(env, QT_QPA_PLATFORM='xcb', DISPLAY=disp, LBVC_SR_SAY=say,
                 LINBASIC_AGENT_SR=f'"{sys.executable}" "{os.path.join(HERE, "fake_sr.py")}"')
        xd = lambda *a: subprocess.run(['xdotool'] + list(a), env=e, capture_output=True)
        prog = subprocess.Popen([exe], cwd=work, env=e, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        step = os.path.join(work, 'step.txt')
        for line in open(script, encoding='utf-8'):
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            w, _, rest = line.partition(' ')
            if w == 'wait':
                time.sleep(float(rest))
            elif w == 'step':
                for _ in range(50):
                    if not os.path.exists(step):
                        break
                    time.sleep(0.1)
                with open(step, 'a', newline='') as f:
                    f.write(rest + '\r\n')
                time.sleep(0.4)
            elif w in ('click', 'rclick', 'dclick'):
                x, y = rest.split()
                xd('mousemove', x, y)
                time.sleep(0.1)
                if w == 'dclick':
                    xd('click', '--repeat', '2', '--delay', '80', '1')
                else:
                    xd('click', '3' if w == 'rclick' else '1')
            elif w == 'say':                    # a phrase spoken (the recognizer of the test hears it)
                with open(say + '.tmp', 'w', encoding='utf-8') as f:
                    f.write(rest)
                os.replace(say + '.tmp', say)
            elif w == 'hotkey':                 # the listening key held / let go
                xd('keydown' if rest == 'down' else 'keyup', 'Scroll_Lock')
            elif w == 'key':
                for k in rest.split():
                    xd('key', XKEYS.get(k, k))
                    time.sleep(0.3)
        try:
            return prog.wait(timeout=20)
        except subprocess.TimeoutExpired:
            prog.kill()
            return -9
    finally:
        xv.terminate()
        xv.wait()


def build():
    os.makedirs(WORK, exist_ok=True)
    exe = os.path.join(WORK, 'acsdump')
    src = [os.path.join(HERE, 'acsdump.cpp'), os.path.join(HERE, '..', '..', 'runtime', 'forms', 'agent_acs.inc')]
    if os.path.exists(exe) and os.path.getmtime(exe) >= max(os.path.getmtime(s) for s in src):
        return exe
    pkg = os.environ.get('LBVC_QT_PKG_GUI', 'Qt6Gui')
    flags = subprocess.run(['pkg-config', '--cflags', '--libs', pkg], capture_output=True, text=True).stdout.split()
    r = subprocess.run(['g++', '-O2', '-std=c++17', '-fPIC', src[0], '-o', exe] + flags, capture_output=True, text=True)
    if r.returncode:
        print(r.stderr[-3000:])
        sys.exit('acsdump: build failed')
    return exe


def dump(exe, path, *args):
    env = dict(os.environ, QT_QPA_PLATFORM='offscreen')
    env.setdefault('XDG_RUNTIME_DIR', tempfile.gettempdir())
    return subprocess.run([exe, path] + list(args), capture_output=True, env=env, timeout=120)


def chars():
    d = os.environ.get('LBVC_AGENT_CHARS', '')
    if not d or not os.path.isdir(d):
        return []
    return sorted(os.path.join(d, f) for f in os.listdir(d) if f.lower().endswith(('.acs', '.acf')))


def main():
    only = sys.argv[1:]                     # names of programs: only these
    exe = build()
    ok = total = 0
    files = chars()
    if not files:
        print('SKIP characters (set LBVC_AGENT_CHARS to a folder with .acs files)')
    for f in ([] if only else files):
        total += 1
        name = os.path.basename(f).lower().replace('.acs', '').replace('.acf', '-acf')
        md5 = hashlib.md5(open(f, 'rb').read()).hexdigest()[:8]
        r = dump(exe, f, '--all')
        out = r.stdout.decode('utf-8', 'replace')
        exp = os.path.join(HERE, 'expected', f'acs-{name}-{md5}.txt')
        if r.returncode:
            print(f'FAIL {name}: exit {r.returncode}\n' + out[-1500:])
        elif os.path.exists(exp):
            want = open(exp, encoding='utf-8').read()
            if want == out:
                ok += 1
                print(f'PASS {name} ({md5})')
            else:
                import difflib
                print(f'FAIL {name} ({md5})')
                print(''.join(list(difflib.unified_diff(want.splitlines(True), out.splitlines(True), 'expected', 'got'))[:40]))
        else:
            ok += 1
            print(f'PASS {name} ({md5}: read, no expected file)')
    # damaged files (an .acs; an .acf and its .aca files): an error, not a crash
    ole = lambda f: open(f, 'rb').read(4) == b'\xd0\xcf\x11\xe0'
    for kind in (() if only else ('.acs', '.acf', 'ole')):
        src = [f for f in files if f.lower().endswith(kind) and not ole(f)]
        if kind == 'ole':                               # an Agent 1.5 .acs (an OLE storage)
            src = [f for f in files if f.lower().endswith('.acs') and ole(f)]
            kind = '.acs'
        if not src:
            continue
        total += 1
        data = open(src[0], 'rb').read()
        acas = [os.path.join(os.path.dirname(src[0]), a) for a in os.listdir(os.path.dirname(src[0]))
                if a.lower().endswith('.aca')] if kind == '.acf' else []
        rnd = random.Random(17)
        crashes = []
        with tempfile.TemporaryDirectory() as td:
            cases = [(data[:n], None) for n in (0, 4, 12, 16, 40, 200, 1000, len(data) // 3, len(data) - 7)]
            cases.append((b'\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1' + b'\0' * 504, None))      # Agent 1.5: an OLE storage
            for _ in range(30):
                b = bytearray(data)
                for _ in range(rnd.randint(1, 20)):
                    b[rnd.randrange(len(b))] = rnd.randrange(256)
                cases.append((bytes(b), None))
            for _ in range(30 if acas else 0):          # the .acf as it is, one of its .aca files damaged
                a = rnd.choice(acas)
                b = bytearray(open(a, 'rb').read())
                if rnd.random() < 0.3:
                    b = b[:rnd.randrange(len(b))]
                else:
                    for _ in range(rnd.randint(1, 20)):
                        b[rnd.randrange(len(b))] = rnd.randrange(256)
                cases.append((data, (os.path.basename(a), bytes(b))))
            for i, (c, bad) in enumerate(cases):
                d = os.path.join(td, f'c{i}')
                os.makedirs(d)
                for a in acas:
                    open(os.path.join(d, os.path.basename(a)), 'wb').write(open(a, 'rb').read())
                if bad:
                    open(os.path.join(d, bad[0]), 'wb').write(bad[1])
                p = os.path.join(d, 'c' + kind)
                open(p, 'wb').write(c)
                r = dump(exe, p, '--all')
                if r.returncode < 0 or r.returncode > 1:
                    crashes.append((i, r.returncode))
        if crashes:
            print(f'FAIL damaged {os.path.basename(src[0])}: {crashes[:10]}')
        else:
            ok += 1
            print(f'PASS damaged {os.path.basename(src[0])} ({len(cases)}: errors, no crash)')
    if files:
        import difflib
        for name, (vbp, out, need) in PROGRAMS.items():
            if only and name not in only:
                continue
            total += 1
            exp = os.path.join(HERE, name, 'expected', 'vb6-win7.txt')
            want = norm(open(exp, encoding='utf-8').read().replace('\r', '').rstrip('\n').split('\n'))
            rc, got = run_program(name, os.environ['LBVC_AGENT_CHARS'])
            got = norm(got)
            if rc == 0 and streams(name, speech_free(name, got)) == streams(name, speech_free(name, want)):
                ok += 1
                print(f'PASS {name} (as VB6' + (', each character' if name in STREAMS else '') +
                      (', speech left out' if name in SPEECH else '') + ')')
            elif rc == 0 and got == want:
                ok += 1
                print(f'PASS {name} (as VB6)')
            else:
                print(f'FAIL {name} (exit {rc})')
                sw, sg = streams(name, speech_free(name, want)), streams(name, speech_free(name, got))
                for k in sorted(set(sw) | set(sg)):
                    if sw.get(k) != sg.get(k):
                        print(f'  [{k or "-"}]')
                        print(''.join(list(difflib.unified_diff([w + '\n' for w in sw.get(k, [])], [g + '\n' for g in sg.get(k, [])], 'VB6', 'LinBASIC'))[:40]))
        for rx, rep in KNOWN:
            print(f'    KNOWN {rep}')
        print('    KNOWN speech: the times of the voice (SAPI 5 in the VM, eSpeak NG here) decide some lines of ag2, ag3, ag4')
    print(f'agent: {ok}/{total}')
    return 0 if ok == total else 1


if __name__ == '__main__':
    sys.exit(main())
