"""Edit and Continue (Phase 46): which changes made in break mode VB6 takes without a reset.

The rules come from the oracle of VB6 (VB-TESTS/DEV-46: 43 changes made in break mode). VB6 asks "This action will
reset your project, proceed anyway?" when the line is left, for:
  - anything Public at the level of the module, new or changed: a variable, Const, Declare, Event, a Sub / Function /
    Property (one with no Private is Public), Implements; a Type or an Enum, even a Private one;
  - a changed or deleted declaration of the module (Dim / Private ...), Option lines;
  - the name or the parameters of a procedure changed, a procedure deleted;
  - a changed or deleted local declaration (Dim / Static / Const) of a procedure on the call stack (new ones are
    taken anywhere; a procedure not on the stack takes changes of its declarations too);
  - the statement of a calling procedure whose call is going on (a frame under the top one).
Statements may change everywhere else, the current line of the procedure that stopped too.

line_map() gives the lines of the running program in the lines of the code now (the runtime's "ec" maps)."""

import difflib
import re

_HEAD = re.compile(r'^((public|private|friend|static|global)\s+)*(sub|function|property\s+(get|let|set))\s+(\w+)', re.I)
_ENDP = re.compile(r'^end\s+(sub|function|property)\b', re.I)
_TYPE = re.compile(r'^((public|private)\s+)?(type|enum)\s+\w+', re.I)
_ENDT = re.compile(r'^end\s+(type|enum)\b', re.I)
_LOCAL = re.compile(r'^(dim|static|const)\b', re.I)
_PUBLIC = re.compile(r'^(public|global|friend)\b|^(event|implements|declare)\b', re.I)

RESET = "This action will reset your project, proceed anyway?"


def code_of(line):
    """the line without its comment ('... or Rem ...), stripped"""
    q = False
    for i, c in enumerate(line):
        if c == '"':
            q = not q
        elif c == "'" and not q:
            line = line[:i]
            break
    s = line.strip()
    if re.match(r'rem(\s|$)', s, re.I):
        return ''
    return s


def analyze(lines):
    """for each line: (kind, procedure) - kind blank, option, type, decl, head, end, local, stmt; procedure: the
    lower-case name of the procedure the line is in (None at the level of the module)"""
    out, proc, block, cont = [], None, False, None
    for raw in lines:
        if cont is not None:                    # a line continued with " _": the kind of its first line
            out.append(cont)
            if not raw.rstrip().endswith(' _'):
                cont = None
            continue
        s = code_of(raw)
        if not s:
            k = ('blank', proc)
        elif proc is None and block:
            k = ('type', None)
            if _ENDT.match(s):
                block = False
        elif proc is None and _TYPE.match(s):
            k = ('type', None)
            block = True
        elif _HEAD.match(s) and proc is None:
            proc = _HEAD.match(s).group(5).lower()
            pk = _HEAD.match(s).group(3).split()[-1].lower()
            proc = (proc + ' ' + pk) if pk in ('get', 'let', 'set') else proc
            k = ('head', proc)
        elif _ENDP.match(s) and proc is not None:
            k = ('end', proc)
            proc = None
        elif proc is None:
            k = ('option', None) if re.match(r'option\b', s, re.I) else ('decl', None)
        elif _LOCAL.match(s):
            k = ('local', proc)
        else:
            k = ('stmt', proc)
        out.append(k)
        if raw.rstrip().endswith(' _'):
            cont = k
    return out


def _public(s):
    return bool(_PUBLIC.match(s)) or (bool(_HEAD.match(s)) and not re.match(r'^private\b', s, re.I))


def check(base, now, stack=()):
    """None if VB6 goes on with the change from base (the code of the running program) to now, else the reason it
    resets. stack: (procedure, line of base (0-based) or None, top) of the frames of this module"""
    a, b = base.split('\n'), now.split('\n')
    ka, kb = analyze(a), analyze(b)
    onstack = {p for p, _, _ in stack}
    calling = {(p, ln) for p, ln, top in stack if not top and ln is not None}
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        for i in range(i1, i2):                 # the lines that changed or went
            k, p = ka[i]
            s = code_of(a[i])
            if k == 'blank':
                continue
            if k in ('option', 'type', 'decl', 'head', 'end'):
                if k == 'head' and tag == 'replace' and any(kb[j][0] == 'head' and code_of(b[j]).lower() == s.lower()
                                                           for j in range(j1, j2)):
                    continue
                return f"{k}: {s}"
            if k == 'local' and p in onstack:
                if tag == 'replace' and any(code_of(b[j]).lower() == s.lower() for j in range(j1, j2)):
                    continue
                return f"local: {s}"
            if k == 'stmt' and (p, i) in calling:
                return f"call in progress: {s}"
        for j in range(j1, j2):                 # the lines that are new or changed
            k, p = kb[j]
            s = code_of(b[j])
            if k in ('blank', 'stmt', 'local', 'end'):
                continue
            if k in ('option', 'type'):
                return f"{k}: {s}"
            if k == 'head':
                if any(ka[i][0] == 'head' and code_of(a[i]).lower() == s.lower() for i in range(i1, i2)):
                    continue
                if _public(s):
                    return f"public procedure: {s}"
            if k == 'decl' and _public(s):
                return f"public: {s}"
    return None


def line_map(base, now, first=1):
    """the lines of base in the lines of now, for the runtime: "old-new" pairs (numbered from first), "*" after one
    whose text changed; a line that went: the next one that is there"""
    a, b = base.split('\n'), now.split('\n')
    pairs = []
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        for i in range(i1, i2):
            j = j1 + (i - i1) if tag == 'equal' else j1 + min(i - i1, max(j2 - j1 - 1, 0))
            pairs.append(f"{i + first}-{j + first}" + ('' if tag == 'equal' else '*'))
    return ','.join(pairs)
