# LinBASIC Studio - lbvc: the spelling VB6 gives a name (its case) for the whole project
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#
# VB6 keeps one spelling of each name for the whole project (its editor recases every occurrence), and a late-bound
# call gives IDispatch::GetIDsOfNames that spelling: a server that tells names apart by their case (the objects of
# JScript: sc.CodeObject.Fact) sees what VB6 would give it. The rules, from the oracle VB-TESTS/DEV-COM438/c_case
# (tests/com/c_case: the names LbDispErr.Probe received from VB6 on Win7-32):
#   - the files load in the order of the .vbp (Form=, Module=, Class= ... as they are listed), each from its top: the
#     controls of its designer, its VB_Name, then its code; the Name of the project before them
#   - a declaration sets the spelling: Dim / Private / Public / Global / Static / Const (WithEvents) items, Sub /
#     Function / Property / Declare / Event names and their parameters, Type and its fields, Enum and its members,
#     line labels, controls, module names, the project's Name; the last declaration wins (ReDim is no declaration)
#   - a name without any declaration takes the spelling of its last occurrence: a member after '.', a call of a
#     function of VBA (trim$ stays "trim"), a keyword too (o.end is "End" after an End Sub), anything that is not in
#     a comment or a string
#   - the properties of a designer (Caption = ...) and the Attribute lines are not names
import os
import re

from .lexer import tokenize, VBError

_MODS = {'PRIVATE', 'PUBLIC', 'FRIEND', 'GLOBAL', 'STATIC'}
_DECL_LIST = {'DIM', 'CONST'}
_PARAM_MODS = {'OPTIONAL', 'BYVAL', 'BYREF', 'PARAMARRAY'}


class CaseTable:
    """lower-case name -> the spelling VB6 gives it"""

    def __init__(self):
        self.names = {}                         # lower -> (spelling, declared)

    def use(self, word):
        k = word.lower()
        old = self.names.get(k)
        if old is None or not old[1]:
            self.names[k] = (word, False)

    def decl(self, word):
        if word:
            self.names[word.lower()] = (word, True)

    def get(self, name, default=None):
        v = self.names.get(name.lower())
        return v[0] if v else default

    # -- the code of a module ------------------------------------------------------------------------------------
    def code(self, lines, filename=None):
        lines = ['' if re.match(r'\s*attribute\b', l, re.I) else l for l in lines]
        try:
            toks = tokenize('\n'.join(lines), filename)
        except VBError:
            toks = []
            for i, l in enumerate(lines):     # (a line the lexer does not take: left out)
                try:
                    toks.extend(t for t in tokenize(l, filename) if t.kind != 'eof')
                except VBError:
                    continue
            toks.append(None)
        self._tokens([t for t in toks if t is not None and t.kind != 'eof'])

    def _tokens(self, toks):
        stmt, first = [], True
        self.block = None                       # 'TYPE' / 'ENUM'
        for t in toks:
            if t.kind == 'nl' or t.is_op(':'):
                if stmt:
                    if first and t.is_op(':') and len(stmt) == 1 and stmt[0].kind == 'id':
                        self.decl(stmt[0].text)   # a line label
                    else:
                        self._stmt(stmt)
                stmt = []
                first = t.kind == 'nl'
                continue
            stmt.append(t)
        if stmt:
            self._stmt(stmt)

    def _word(self, t):
        """an identifier (or a keyword used as a member name) as written"""
        return t.text or (t.value if isinstance(t.value, str) else None)

    def _uses(self, toks):
        for t in toks:
            if t.kind in ('id', 'kw') and t.text:
                self.use(self._word(t))

    def _items(self, toks, skip=()):
        """a list of declarations (a, b(1 To 2) As T, Optional c = 5): the first name of each item is declared"""
        depth, start = 0, True
        for t in toks:
            if t.is_op('('):
                depth += 1
            elif t.is_op(')'):
                depth -= 1
            elif t.is_op(',') and depth == 0:
                start = True
                continue
            if start and t.kind == 'kw' and t.value in skip:
                continue
            if start and t.kind == 'id':
                self.decl(self._word(t))
                start = False
                continue
            start = False
            if t.kind in ('id', 'kw') and t.text:
                self.use(self._word(t))

    def _params(self, toks):
        """the name of a procedure, then (its parameters), then the rest"""
        i = 0
        while i < len(toks) and not toks[i].is_op('('):
            if toks[i].kind in ('id', 'kw') and toks[i].text:
                self.use(self._word(toks[i]))
            i += 1
        if i >= len(toks):
            return
        depth, j = 0, i
        while j < len(toks):
            if toks[j].is_op('('):
                depth += 1
            elif toks[j].is_op(')'):
                depth -= 1
                if depth == 0:
                    break
            j += 1
        self._items(toks[i + 1:j], _PARAM_MODS)
        self._uses(toks[j + 1:])

    def _stmt(self, s):
        for t in s:                             # (the keywords: names of the table too, never declared)
            if t.kind == 'kw' and t.text:
                self.use(t.text)
        if self.block:
            if s[0].is_kw('END') and len(s) > 1 and s[1].kind == 'kw' and s[1].value == self.block:
                self.block = None
                return
            if s[0].kind == 'id':               # a field of a Type, a member of an Enum
                self.decl(self._word(s[0]))
                self._uses(s[1:])
                return
            self._uses(s)
            return
        i, mods = 0, False
        while i < len(s) and s[i].kind == 'kw' and s[i].value in _MODS:
            i += 1
            mods = True
        if i >= len(s):
            return
        h = s[i]
        if h.kind == 'kw' and h.value in ('TYPE', 'ENUM') and i + 1 < len(s) and s[i + 1].kind == 'id':
            self.decl(self._word(s[i + 1]))
            self.block = h.value
            return
        if h.kind == 'kw' and h.value in ('SUB', 'FUNCTION', 'EVENT'):
            if i + 1 < len(s) and s[i + 1].kind == 'id':
                self.decl(self._word(s[i + 1]))
            self._params(s[i + 2:])
            return
        if h.kind == 'kw' and h.value == 'PROPERTY' and i + 2 < len(s):
            if s[i + 2].kind == 'id':
                self.decl(self._word(s[i + 2]))
            self._params(s[i + 3:])
            return
        if h.kind == 'kw' and h.value == 'DECLARE':
            j = i + 1
            while j < len(s) and not (s[j].kind == 'kw' and s[j].value in ('SUB', 'FUNCTION')):
                j += 1
            if j + 1 < len(s) and s[j + 1].kind == 'id':
                self.decl(self._word(s[j + 1]))
            self._params(s[j + 2:])
            return
        if h.kind == 'kw' and h.value in _DECL_LIST:
            self._uses(s[:i + 1])
            j = i + 1
            if h.value != 'CONST' and j < len(s) and s[j].is_kw('CONST'):
                self.use(self._word(s[j]))
                j += 1
            self._items(s[j:], {'WITHEVENTS'})
            return
        if mods and (h.kind == 'id' or h.is_kw('WITHEVENTS', 'CONST')):   # Private x As Long, Public Const ...
            self._items(s[i + (1 if h.is_kw('CONST') else 0):], {'WITHEVENTS'})
            return
        self._uses(s)


def build(files, project_name=None, encoding='cp1252'):
    """files: the source files of the project in the order of its .vbp -> CaseTable"""
    from .project.source import load_source
    tab = CaseTable()
    if project_name:
        tab.decl(project_name)
    for path in files:
        if not path or not os.path.isfile(path):
            continue
        try:
            sf = load_source(path, encoding=encoding)
        except Exception:
            continue
        if sf.root is not None:
            for c in sf.root.walk():
                tab.decl(c.name)
        nm = sf.name
        if nm:
            tab.decl(nm)
        tab.code(sf.code, path)
    return tab
