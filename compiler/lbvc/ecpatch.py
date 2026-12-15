"""Edit and Continue (Phase 46): the C of a run of the IDE, and the patch of a change made in break mode.

A run of the IDE that can change (lbvc --debug --ec): every name of the program's C has external linkage (the
"static" of its top level goes, but for the string literals Sn), the program is linked with -rdynamic, and the C is
kept next to it (<program>.ec.c).

A change (lbvc --debug --ec-patch <old .ec.c>): the C of the project as it is now is compared with the old one, item
by item of its top level. A function whose text differs is compiled again (renamed <name>__ec<gen>); a function or
variable the old program does not have is new, and is defined in the patch; everything else is only declared, so the
patch uses the program's own (the variables keep their values). The runtime (debug.c, "ec") loads the library and
puts a jump to the new version at the start of the old one; a call that runs goes on in the new version.

Some changes the patch cannot make: a function whose parameters changed, a type, or a table of the program (a class,
a form ...) that changed. Then the program has to start again (VB6: "This action will reset your project")."""

import re

_SLIT = re.compile(r'^static const vb_wchar (S\d+)\[\] = \{([^}]*)\};$')
_IDENT = re.compile(r'[A-Za-z_]\w*')


def externalize(text):
    """the C of the program with external linkage: "static " goes from the lines of its top level (not from the
    string literals, which each version has its own of)"""
    out = []
    for ln in text.split('\n'):
        if ln.startswith('static ') and not ln.startswith('static const vb_wchar S'):
            ln = re.sub(r'(^|;\s+)static ', r'\1', ln)   # (several prototypes on a line: U_<type>_init ...)
        out.append(ln)
    return '\n'.join(out)


UNIT = '/* lbvc:ec-unit '


def unit_tag(cname):
    """the suffix of the names of a component's unit (Phase 49)"""
    return '__u_' + re.sub(r'\W', '_', cname.lower())


def externalize_unit(text, cname):
    """the C of a component compiled into the program (a unit: a project of the group, Phase 49) with external
    linkage too: its names - static in a unit, and the program and the units have names in common (P_module1_main,
    vb_mbase ...) - get the component's own suffix"""
    names = set()
    for k, nm, txt in items(text):
        t = txt.lstrip()
        if k in ('func', 'var', 'proto') and nm and t.startswith('static ') and not t.startswith('static const vb_wchar S'):
            names.add(nm)
            for m in re.finditer(r'(?:^|;)\s*static\s+[^;{=]*?\b([A-Za-z_]\w*)\s*\(', _uncomment(t)):
                names.add(m.group(1))
    text = externalize(text)
    if names:
        tag = unit_tag(cname)
        rx = re.compile(r'\b(' + '|'.join(sorted(map(re.escape, names), key=len, reverse=True)) + r')\b')
        text = rx.sub(lambda m: m.group(1) + tag, text)
    return text


def join_units(prog, units):
    """the .ec.c of a program with the units of its components: the program's C, then each unit after its mark"""
    return prog + ''.join(f'\n{UNIT}{cn} */\n{u}' for cn, u in units)


def split_units(text):
    """{'': the program's C, component: its unit's C} of an .ec.c"""
    parts = re.split(r'\n/\* lbvc:ec-unit (.*?) \*/\n', text)
    out = {'': parts[0]}
    for i in range(1, len(parts) - 1, 2):
        out[parts[i]] = parts[i + 1]
    return out


def _scan(s, depth, state):
    """the depth of braces after the text s (strings, characters and comments skipped); state: None, '/*' """
    i, n = 0, len(s)
    while i < n:
        c = s[i]
        if state == '/*':
            j = s.find('*/', i)
            if j < 0:
                return depth, state
            i, state = j + 2, None
            continue
        if c == '/' and s.startswith('/*', i):
            state = '/*'
            i += 2
            continue
        if c == '/' and s.startswith('//', i):
            break
        if c in '"\'':
            j = i + 1
            while j < n and s[j] != c:
                j += 2 if s[j] == '\\' else 1
            i = j + 1
            continue
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
        i += 1
    return depth, state


def _top_split(s, ch):
    """the index of the first ch of s outside braces, brackets, parentheses, strings (or -1)"""
    d, i, n = 0, 0, len(s)
    while i < n:
        c = s[i]
        if s.startswith('/*', i):
            j = s.find('*/', i + 2)
            i = n if j < 0 else j + 2
            continue
        if s.startswith('//', i):
            j = s.find('\n', i)
            i = n if j < 0 else j
            continue
        if c in '"\'':
            j = i + 1
            while j < n and s[j] != c:
                j += 2 if s[j] == '\\' else 1
            i = j + 1
            continue
        if c == ch and d == 0:
            return i
        if c in '({[':
            d += 1
        elif c in ')}]':
            d -= 1
        i += 1
    return -1


def items(text):
    """the items of the top level: (kind, name, text) - kind raw, type, func, proto, var, slit"""
    lines = text.split('\n')
    out, i, n = [], 0, len(lines)
    while i < n:
        ln = lines[i]
        st = ln.strip()
        if not st or ln.startswith('#') or ln[0] in ' \t':
            out.append(('raw', None, ln))
            i += 1
            continue
        if st.startswith('/*') or st.startswith('//'):
            j = i
            if st.startswith('/*'):
                while '*/' not in lines[j]:
                    j += 1
            out.append(('raw', None, '\n'.join(lines[i:j + 1])))
            i = j + 1
            continue
        m = _SLIT.match(ln)
        if m:
            out.append(('slit', m.group(1), ln))
            i += 1
            continue
        depth, state, j = 0, None, i
        while True:
            depth, state = _scan(lines[j], depth, state)
            t = re.sub(r'/\*.*?\*/\s*$|//.*$', '', lines[j]).rstrip()   # (a comment after the ; of a declaration)
            if depth <= 0 and state is None and (t.endswith(';') or t.endswith('}')):
                break
            j += 1
            if j >= n:
                j = n - 1
                break
        body = '\n'.join(lines[i:j + 1])
        out.append(_classify(body))
        i = j + 1
    return out


def _uncomment(s):
    return re.sub(r'/\*.*?\*/', '', s, flags=re.S)


def _classify(full):
    body = _uncomment(full).rstrip()
    head = body.lstrip()
    eq = _top_split(body, '=')
    if re.match(r'typedef\b', head):
        fp = re.search(r'\(\s*\*\s*([A-Za-z_]\w*)\s*\)', body)
        ids = _IDENT.findall(re.sub(r'\[[^\]]*\]', '', body[body.rfind('}') + 1:] if '}' in body else body))
        return ('type', fp.group(1) if fp and '}' not in body else (ids[-1] if ids else None), full)
    tag = re.match(r'(struct|union|enum)\s+(\w+)\s*(\{|;)', head)
    if tag and eq < 0 and (tag.group(3) == ';' or body.rstrip().endswith('};')
                           and not _IDENT.search(body[body.rfind('}') + 1:])):
        return ('type', tag.group(1) + ' ' + tag.group(2), full)
    br = _top_split(body, '{')
    if eq < 0 and br >= 0 and '(' in body[:br] and body[:br].rstrip().endswith(')'):
        m = re.search(r'([A-Za-z_]\w*)\s*\(', re.sub(r'__attribute__\s*\(\([^)]*\)\)', '', body[:br]))
        return ('func', m.group(1) if m else None, full)
    decl = body[:eq] if eq >= 0 else body.rstrip().rstrip(';')
    if eq < 0 and '(' in decl and not re.search(r'\(\s*\*', decl):
        m = re.search(r'([A-Za-z_]\w*)\s*\(', decl)
        return ('proto', m.group(1) if m else None, full)
    fp = re.search(r'\(\s*\*\s*([A-Za-z_]\w*)\s*\)', decl)
    if fp:
        return ('var', fp.group(1), full)
    d = re.sub(r'\[[^\]]*\]', '', decl).strip()
    ids = _IDENT.findall(d)
    return ('var', ids[-1] if ids else None, full)


def _strings(its):
    return {name: txt.split('=', 1)[1] for kind, name, txt in its if kind == 'slit'}


def _norm(txt, strs):
    """the text with the names of its string literals replaced by the literals (a new string before them renumbers
    them, the code stays the same)"""
    return re.sub(r'(?<!goto )\bS\d+\b(?!:)', lambda m: strs.get(m.group(0), m.group(0)), txt)   # (S<n>: statements)


def _header(txt):
    br = _top_split(txt, '{')
    return re.sub(r'\s+', ' ', txt[:br]).strip()


_CSTRUCT = re.compile(r'typedef struct (C_\w+) \{ vbobjh h;\n(.*?)\n\} \1;', re.S)


def _fields(txt):
    """the member variables of a class's struct: [(name, declaration)]"""
    m = _CSTRUCT.match(_uncomment(txt).strip())
    if not m:
        return None
    out = []
    for d in m.group(2).split(';'):
        d = ' '.join(d.split())
        if d:
            n = _IDENT.findall(re.sub(r'\[[^\]]*\]', '', d))
            out.append((n[-1] if n else d, d))
    return out


def _ext_fields(otxt, ntxt):
    """the new member variables of a class (VB6 takes a new Private one in break mode, oracle DEV-49 g03), when that
    is all that changed in its struct: [(name, declaration)]; None: another change"""
    of, nf = _fields(otxt), _fields(ntxt)
    if of is None or nf is None:
        return None
    if [f for f in nf if f[0] in dict(of)] != of:
        return None
    return [f for f in nf if f[0] not in dict(of)]


def keep_types(old_text, new_text):
    """the C of the program after a change that added member variables to a class: its struct as the program has it
    (the objects made before keep that size; the new members are beside them, vb_ec_ext), so that the next change
    knows them as new too"""
    ot = {nm: txt for k, nm, txt in items(old_text) if k == 'type' and nm and nm.startswith('C_')}
    if not ot:
        return new_text
    for k, nm, txt in items(new_text):
        if k == 'type' and nm in ot and ot[nm] != txt and _ext_fields(ot[nm], txt):
            new_text = new_text.replace(txt, ot[nm], 1)
    return new_text


def _ext_access(text, ext):
    """((C_x *)o)->f_new -> the member beside the object (vb_ec_ext)"""
    for st, flds in ext.items():
        for fn, _ in flds:
            t = f'ECT_{st}__{fn}'
            text = re.sub(r'\(\(' + st + r' \*\)\s*((?:[^()]|\([^()]*\))+?)\)->' + fn + r'\b',
                          lambda m: f'(*({t} *)vb_ec_ext((void *)({m.group(1)}), "{st}.{fn}", (vb_i32)sizeof({t})))', text)
    return text


_GUID = re.compile(r'\{[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}\}')


def same_guids(old_text, new_text):
    """the C of a COM server compiled again for a change (Run of an ActiveX DLL on Windows, Phase 49): its type
    library has new GUIDs each time (no Binary Compatibility), the program keeps those it was made with - the same
    ones, place by place (a change that adds or removes one is a Public one: a reset)"""
    og, ng = _GUID.findall(old_text), _GUID.findall(new_text)
    if len(og) != len(ng) or og == ng:
        return new_text
    it = iter(og)
    return _GUID.sub(lambda m: next(it), new_text)


def make_patch(old_text, new_text, gen, windows=False):
    """(patch C, [(function, new name)], reason it cannot be made or None)"""
    old, new = items(old_text), items(new_text)
    os_, ns = _strings(old), _strings(new)
    ofunc = {nm: txt for k, nm, txt in old if k == 'func'}
    ovar = {}
    for k, nm, txt in old:
        if k == 'var':
            ovar.setdefault(nm, []).append(_norm(txt, os_))
    otype = {nm: _norm(txt, os_) for k, nm, txt in old if k == 'type' and nm}
    out, pairs, reason, ext = [], [], None, {}
    for k, nm, txt in new:
        if k in ('raw', 'slit', 'proto'):
            out.append(txt)
        elif k == 'type':
            if nm in otype and otype[nm] != _norm(txt, ns):
                x = _ext_fields(otype[nm], _norm(txt, ns)) if nm.startswith('C_') else None
                if x:                               # (new member variables of a class: beside its objects)
                    ext[nm] = x
                    o = next(t for kk, n2, t in old if kk == 'type' and n2 == nm)
                    out.append(o)
                    for f, d in x:
                        out.append('typedef ' + re.sub(r'\b' + f + r'\b', 'ECT_' + nm + '__' + f, d) + ';')
                    continue
                if not reason:
                    reason = f"the type {nm} changed"
            out.append(txt)
        elif k == 'func':
            if nm == 'main':
                continue
            if txt.startswith('__attribute__((constructor))'):   # (the tables of a class, filled at the start:
                if nm in ofunc and _norm(ofunc[nm], os_) != _norm(txt, ns) and not reason:   # never again)
                    reason = f"the class tables changed ({nm})"
                elif nm not in ofunc and not reason:
                    reason = f"a new class table ({nm})"
                continue
            if nm not in ofunc:
                out.append(txt)                     # a new function (a Private Sub ...): the patch's
                continue
            if _norm(ofunc[nm], os_) == _norm(txt, ns):
                out.append(_header(txt) + ';')       # the same: the program's
                continue
            if _header(ofunc[nm]) != _header(txt) and not reason:
                reason = f"the parameters of {nm} changed"
            nn = f"{nm}__ec{gen}"
            br = _top_split(txt, '{')
            out.append(('__declspec(dllexport) ' if windows else '') +   # (a DLL: what GetProcAddress finds)
                       re.sub(r'\b' + re.escape(nm) + r'\s*\(', nn + '(', txt[:br], count=1) + txt[br:])
            pairs.append((nm, nn))
        elif k == 'var':
            if nm not in ovar:
                out.append(txt)                     # a new variable (a Private one of a module): the patch's
                continue
            # (the COM tables of a server - its slots, DISPIDs and vtables: a new Private procedure renumbers the
            # DISPIDs, as VB6 does; the program goes on with its own, as the type library it registered; a Public change
            # is a reset of the IDE's rules: ecrules)
            if _norm(txt, ns) not in ovar[nm] and not reason and not re.match(r'(CS|CVT|CV)_', nm):
                reason = f"{nm} changed"
            code = _uncomment(txt).rstrip()
            eq = _top_split(code, '=')
            decl = (code[:eq] if eq >= 0 else code.rstrip(';')).rstrip()
            out.append(f"extern {'__declspec(dllimport) ' if windows else ''}{decl};")   # (Windows: data of the program)
    text = '\n'.join(out) + '\n'
    return (_ext_access(text, ext) if ext else text), pairs, reason
