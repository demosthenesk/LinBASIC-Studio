"""The properties of the user controls on the forms as VB6's Make and Run give them to the program.

VB6 does not give a program the properties of a user control as its .frm has them: when it makes the program (and
when the IDE runs it) it asks each control on a form for them - Initialize, ReadProperties of the .frm's properties
with Ambient.UserMode False, WriteProperties, Terminate - and the program's ReadProperties reads what WriteProperties
wrote. A property equal to the default WriteProperty gives is not written, so ReadProperty gives the program the
default of ReadProperty (oracle VB-TESTS/AXIS-TB2: axisdj's vbButton reads ThemeColor with the default 1000 and writes
it with defaultThemeColor, 4210752; the .frm's 4210752 is not written and VB6's "Locate Fixture" is red).

The compiler asks the project's own program for them, as the IDE's designer does (runtime/forms/ucdesign.inc,
LBVC_UC_MAKE): the project is compiled once more as a program of this computer, which makes each control of the
request and says what its WriteProperties wrote. The control's own properties of the .frm are then those; the ones
of its Extender (Left, Top, TabIndex ...) and _ExtentX / _ExtentY stay as the .frm has them, as VB6 writes a .frm.
A control whose code fails there keeps the .frm's properties (a warning). The answers are kept (by the code of the
project and the control's properties), so another build of the same code asks nothing.

LBVC_MAKE_BAGS=0 leaves it out (the properties of the .frm, as before)."""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

VERSION = 1
_ACTIVE = [False]                               # (the program compiled for it does not ask again)

# the properties VB6 writes for a user control's Extender (and the extent), not its WriteProperties: they stay
KEEP = {'index', 'left', 'top', 'width', 'height', 'visible', 'enabled', 'tabindex', 'tabstop', 'tag',
        'tooltiptext', 'helpcontextid', 'whatsthishelpid', 'dragicon', 'dragmode', 'causesvalidation', 'default',
        'cancel', 'datafield', 'datamember', 'datasource', 'dataformat', 'align', 'negotiate', '_extentx',
        '_extenty', '_version'}


def _frx_value(it, form_dir, enc, root):
    """a property of a user control whose value is in the .frx: a Byte array VB6 wrote (its bytes: 'b' + hex), else
    a String / a list / a picture, as cgen.frm_props gives them to the program (vbAccelerator's ImageList: Images =
    "fTest.frx":014A - ReadProperty("Images") was Empty at Make, error 13)"""
    from .project.source import Property, FrxRef
    from .project.frx import FrxStore
    from .project.fsutil import ci_path
    v = it.value
    path = ci_path(os.path.join(form_dir or '.', v.file))
    if not os.path.exists(path):
        return None
    offs = [x.value.offset for c in (root.walk() if root is not None else ()) for x in c.items
            if isinstance(x, Property) and isinstance(x.value, FrxRef) and x.value.file == v.file]
    try:
        st = FrxStore.load(path, offs or [v.offset], encoding=enc or 'cp1252')
        d = bytes(st.raw(v.offset))
    except Exception:                           # noqa: BLE001 - an .frx that cannot be read: the .frm's stands
        return None
    if len(d) >= 32 and d[4:20] == bytes.fromhex('0074e8b1f901d011b3de00a0c90f2731') and d[20:22] == b'\x11\x00' \
            and d[22:24] == b'\x01\x00':
        n = int.from_bytes(d[24:28], 'little')
        if 32 + n <= len(d):
            return 'b' + d[32:32 + n].hex()
    try:
        x = st.decode(it.name, v)
    except Exception:                           # noqa: BLE001
        return None
    if isinstance(x, list):
        return 'l' + '\037'.join(str(y) for y in x)
    if isinstance(x, str):
        return 's' + x.replace("\t", " ").replace("\r", " ").replace("\n", " ")
    if isinstance(x, tuple) and len(x) == 2 and x[1]:
        return 'x' + x[1].hex()
    return None


def typed_items(ctl, form_dir=None, enc=None, root=None):
    """the properties of a control as the runtime takes them ("name", "typed value"), as the IDE gives them to its
    designer (axhost.typed_items); with form_dir, the ones of the .frx too"""
    from .project.source import Property, PropertyBlock, FrxRef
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
                if t is None and form_dir is not None and not prefix and isinstance(it.value, FrxRef):
                    t = _frx_value(it, form_dir, enc, root)
                if t is not None:
                    out.append((prefix + it.name, t))
    walk(ctl.items, "")
    return out


def _twips(v, default):
    try:
        return float(v)
    except (TypeError, ValueError):
        return default


_WP = None


def _writes(path):
    """the user control has a WriteProperties: without one VB6 keeps the .frm's properties (oracle f_uctl2: Edit)"""
    global _WP
    if _WP is None:
        import re
        _WP = re.compile(r'(?im)^[ \t]*(?:(?:private|public|friend)[ \t]+)?sub[ \t]+usercontrol_writeproperties\b')
    try:
        with open(path, 'rb') as f:
            return bool(_WP.search(f.read().decode('latin-1')))
    except (OSError, TypeError):
        return False


def instances(modules, pname, comps=()):
    """[(module, control, "lib.control")] of the user controls on the forms (of this project and of the components
    compiled into it) that have a WriteProperties"""
    ucs = {(pname.lower(), m.lower()) for m, a in modules
           if getattr(a, 'is_uctl', False) and _writes(getattr(a, 'file', None))}
    for ci in comps or ():
        for k in (getattr(ci, 'classes', None) or {}).values():
            if getattr(k, 'is_uctl', False) and _writes(getattr(k, 'src_file', None)):
                ucs.add((ci.name.lower(), k.name.lower()))
    out = []
    for m, a in modules:
        root = getattr(a, 'form_root', None)
        if root is None:
            continue
        for c in root.walk():
            if c is root:
                continue
            key = (c.library.lower(), c.type_name.lower())
            if key in ucs:
                out.append((m, c, f"{key[0]}.{key[1]}"))
    return out


def _code_hash(modules, comps):
    """the code that decides what the controls write: the project's files but its forms (their properties are in
    the key of each control)"""
    h = hashlib.sha1(f"makebags{VERSION}".encode())
    files = set()
    for _m, a in modules:
        f = getattr(a, 'file', None)
        if f and os.path.splitext(f)[1].lower() not in ('.frm', '.frx'):
            files.add(os.path.abspath(f))
            ctx = os.path.splitext(f)[0] + '.ctx'
            if os.path.exists(ctx):
                files.add(os.path.abspath(ctx))
    for ci in comps or ():
        for k in (getattr(ci, 'classes', None) or {}).values():
            f = getattr(k, 'src_file', None)
            if f:
                files.add(os.path.abspath(f))
    # the runtime too: a control whose Make failed in one runtime may write its properties in a newer one
    try:
        from .driver import find_runtime
        rt = find_runtime()
        for f in ('libvbrt.a', os.path.join('forms', 'libvbforms.so'), os.path.join('forms', 'libvbforms.a'),
                  os.path.join('win32', 'dll', 'vbrt.dll'), os.path.join('win32', 'dll', 'vbforms.dll'),
                  os.path.join('win64', 'dll', 'vbrt.dll'), os.path.join('win64', 'dll', 'vbforms.dll')):
            p = os.path.join(rt, f)
            if os.path.exists(p):
                h.update(f"{f}:{os.path.getmtime(p)}".encode())
    except (SystemExit, OSError):
        pass
    for f in sorted(files):
        h.update(f.encode('utf-8', 'surrogateescape'))
        try:
            with open(f, 'rb') as fh:
                h.update(fh.read())
        except OSError:
            pass
    return h.hexdigest()


def _cache_dir():
    base = os.environ.get('LBVC_MAKEBAGS_CACHE')
    if not base:
        if os.name == 'nt':
            base = os.path.join(os.environ.get('LOCALAPPDATA') or tempfile.gettempdir(), 'linbasic-studio', 'makebags')
        else:
            base = os.path.join(os.environ.get('XDG_CACHE_HOME') or os.path.join(os.path.expanduser('~'), '.cache'),
                                'linbasic-studio', 'makebags')
    try:
        os.makedirs(base, exist_ok=True)
    except OSError:
        base = os.path.join(tempfile.gettempdir(), 'lbvc-makebags')
        os.makedirs(base, exist_ok=True)
    return base


def _host_target():
    if os.name != 'nt':
        return 'linux'
    t = os.environ.get('LBVC_TARGET')
    if t in ('win32', 'win64'):
        return t
    return 'win64' if sys.maxsize > 2 ** 32 else 'win32'


def _ask(vbp, encoding, reqs, warn):
    """the answers of the project's program for the controls of reqs [(key, request lines)]: {key: [(name, tv)] or
    an error text}"""
    from .driver import compile_project, build_exe, find_runtime, VBError, comhost_exe
    tmp = tempfile.mkdtemp(prefix='lbvc-makebags-')
    try:
        _ACTIVE[0] = True
        try:
            csrc, _ = compile_project([vbp], encoding, ide=True)
            exe = os.path.join(tmp, 'makebags-host' + ('.exe' if os.name == 'nt' else ''))
            rt = find_runtime()
            # (not optimized: a program run once, for its answers - gcc -O1 of fafalone's ucShellBrowse demos, 100 MB
            # of C, took more than 40 minutes; Phase 49)
            build_exe(csrc, exe, rt, optimize=False, target=_host_target())
        except (VBError, SystemExit, OSError, subprocess.SubprocessError) as e:
            warn(f"{vbp}:0:0: warning: the properties of its user controls are the .frm's: the project could not be "
                 f"made to ask them ({str(e).strip() or type(e).__name__})")
            return {}
        finally:
            _ACTIVE[0] = False
        if not os.path.exists(exe):
            return {}
        req = os.path.join(tmp, 'request.txt')
        with open(req, 'w', encoding='utf-8') as f:
            for i, (_key, lines) in enumerate(reqs):
                if i:
                    f.write('next\n')
                f.write(''.join(l + '\n' for l in lines))
        env = dict(os.environ)
        env['LBVC_UC_MAKE'] = req
        env.pop('LBVC_UC_DESIGN', None)
        if os.name != 'nt':
            env['QT_QPA_PLATFORM'] = 'offscreen'
            host = comhost_exe(rt)
            if host and not env.get('LBVC_COMHOST'):
                env['LBVC_COMHOST'] = host
        work = os.path.join(tmp, 'run')
        os.makedirs(work, exist_ok=True)
        try:
            r = subprocess.run([exe], cwd=work, env=env, capture_output=True, timeout=120 + 10 * len(reqs))
            text = r.stdout.decode('utf-8', 'replace')
        except (OSError, subprocess.SubprocessError) as e:
            warn(f"{vbp}:0:0: warning: the properties of its user controls are the .frm's: the program that asks them "
                 f"did not answer ({type(e).__name__})")
            return {}
        out, cur, saved = {}, None, []
        for line in text.splitlines():
            p = line.rstrip('\r').split('\t')
            if p[0] == 'begin' and len(p) > 1:
                cur, saved = int(p[1]), []
            elif cur is None or cur >= len(reqs):
                continue
            elif p[0] == 'saved' and len(p) > 2:
                saved.append((p[1], '\t'.join(p[2:])))
            elif p[0] == 'ok':
                out[reqs[cur][0]] = saved
                cur = None
            elif p[0] == 'error':
                out[reqs[cur][0]] = f"error {p[1] if len(p) > 1 else ''}: {p[2] if len(p) > 2 else ''}".strip()
                cur = None
        return out
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _items_of(ctl, saved):
    """the control's properties: the Extender's of the .frm, then what WriteProperties wrote (VB6's order)"""
    from .project.source import Property, PropertyBlock
    keep = [it for it in ctl.items if it.name.lower() in KEEP]
    objs = {n.lower() for n, tv in saved if tv == 'o'}
    out, blocks = [], {}
    for name, tv in saved:
        tag, body = tv[:1], tv[1:]
        head, _, last = name.rpartition('.')
        parent = blocks.get(head.lower()) if head else None
        if head and parent is None:
            continue
        if tag == 'o':
            if not head:                        # an object or bytes: the .frm's (its .frx)
                out.extend(it for it in ctl.items if it.name.lower() == name.lower() and it.name.lower() not in KEEP)
            continue
        if tag == 'c':
            blk = PropertyBlock(last, body.upper())
            blocks[name.lower()] = blk
            (parent.items if parent is not None else out).append(blk)
            continue
        if tag == 'n':
            try:
                v = int(body)
            except ValueError:
                try:
                    v = float(body)
                except ValueError:
                    continue
        elif tag == 's':
            v = body
        else:
            continue
        if not head and name.lower() in KEEP:
            continue                            # (the Extender's stays)
        (parent.items if parent is not None else out).append(Property(last, v))
    del objs
    return keep + out


def make_bags(vbp, modules, pname, comps, encoding, warn):
    """the properties of the user controls on the forms of the project vbp, as VB6's Make gives them (see above)"""
    if _ACTIVE[0] or os.environ.get('LBVC_MAKE_BAGS', '1') == '0':
        return
    found = instances(modules, pname, comps)
    if not found:
        return
    code = _code_hash(modules, comps)
    cache = _cache_dir()
    want, reqs, answers = [], [], {}
    asts = {m: a for m, a in modules}
    for m, c, cls in found:
        a = asts.get(m)
        items = typed_items(c, getattr(a, 'form_dir', None) or (os.path.dirname(getattr(a, 'file', '') or '') or None),
                            getattr(a, 'form_enc', None) or encoding, getattr(a, 'form_root', None))
        w, h = _twips(c.get('Width'), 2400.0), _twips(c.get('Height'), 1200.0)
        x, y = _twips(c.get('Left'), 0.0), _twips(c.get('Top'), 0.0)
        lines = [f"class\t{cls}", f"name\t{c.name}", f"size\t{w:g}\t{h:g}", f"pos\t{x:g}\t{y:g}"] + \
                [f"prop\t{k}\t{v}" for k, v in items]
        key = hashlib.sha1(repr((code, lines)).encode('utf-8', 'surrogateescape')).hexdigest()
        want.append((m, c, key))
        f = os.path.join(cache, key + '.json')
        try:
            with open(f, encoding='utf-8') as fh:
                answers[key] = json.load(fh)
            continue
        except (OSError, ValueError):
            pass
        if all(k != key for k, _ in reqs):
            reqs.append((key, lines))
    if reqs:
        got = _ask(vbp, encoding, reqs, warn)
        for key, ans in got.items():
            answers[key] = ans if isinstance(ans, str) else [list(x) for x in ans]
            try:
                with open(os.path.join(cache, key + '.json'), 'w', encoding='utf-8') as fh:
                    json.dump(answers[key], fh)
            except OSError:
                pass
    for m, c, key in want:
        ans = answers.get(key)
        if ans is None:
            continue
        if isinstance(ans, str):
            warn(f"{vbp}:0:0: warning: {m}.{c.name} keeps the properties of the .frm: its WriteProperties at Make "
                 f"failed ({ans})")
            continue
        items = _items_of(c, [tuple(x) for x in ans])
        c.items = items
        c.order = [('p', it) for it in items] + [x for x in c.order if x[0] == 'c']
