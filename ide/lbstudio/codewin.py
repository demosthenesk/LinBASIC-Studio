"""The code window of a module: the Object and Procedure boxes of VB6 above the editor of
Linpad++ (Scintilla with the VB lexer)."""

import re

from PyQt6.QtCore import Qt, pyqtSignal
from PyQt6.QtGui import QFont
from PyQt6.QtWidgets import QWidget, QVBoxLayout, QHBoxLayout, QComboBox, QSplitter
from PyQt6 import sip
from PyQt6.Qsci import QsciScintilla as S

from PyQt6.QtCore import QTimer

from .editor import Editor
from . import vbmodel, vbtypes, attrlines

GENERAL = "(General)"
DECLARATIONS = "(Declarations)"
IMPL = "Implements:"     # the data of an interface the module Implements in the Object box (Phase 66)
_IMPL_RE = re.compile(r"^[ \t]*Implements[ \t]+([A-Za-z_][\w.]*)[ \t]*(?:'.*)?$", re.I | re.M)
_VB_PLAIN = {"Long", "Integer", "String", "Variant", "Boolean", "Byte", "Single", "Double", "Currency", "Date",
             "Object", "Decimal", "LongLong"}


def implemented(text):
    """the interfaces a module Implements (Implements Name / Lib.Name lines), as written"""
    return [m.group(1) for m in _IMPL_RE.finditer(text)]


def _tl_type(doc, t):
    if not t or t in ("HRESULT", "void"):
        return None
    if t in _VB_PLAIN:
        return t
    if t == "IDispatch":
        return "Object"
    if t == "IUnknown":
        return "stdole.IUnknown"
    return t if "." in t else f"{doc.get('library', '')}.{t}"


def implements_members(project, name):
    """[(label, header, end)] of the members of an interface a module Implements, as VB6 writes the procedures that
    implement them: a class of the project (its Public procedures) or an interface of a referenced type library
    (Phase 66: MSDAOSP.OLEDBSimpleProvider - Private Function OLEDBSimpleProvider_getRowCount() As Long ...)"""
    short = name.split(".")[-1]
    out = []
    mod = project.module(short) if project is not None and "." not in name else None
    if mod is not None and getattr(mod, "kind", "") == "Class":
        rx = re.compile(r"^[ \t]*(?:(Public|Private|Friend)[ \t]+)?(Sub|Function|Property[ \t]+(?:Get|Let|Set))[ \t]+"
                        r"(\w+)[ \t]*\(([^)]*)\)(?:[ \t]+As[ \t]+([\w.]+))?", re.I | re.M)
        for m in rx.finditer(mod.code_text()):
            if (m.group(1) or "Public").lower() != "public":
                continue
            kind = " ".join(m.group(2).split())
            k = kind.split()[-1].capitalize() if kind.lower().startswith("property") else kind.capitalize()
            label = m.group(3) + (f" [Property{k}]" if kind.lower().startswith("property") else "")
            head = f"Private {kind.title()} {short}_{m.group(3)}({m.group(4).strip()})" + \
                (f" As {m.group(5)}" if m.group(5) else "")
            out.append((label, head, "Property" if kind.lower().startswith("property") else kind.title()))
        return out
    try:
        from .references import project_references
        docs = [doc for _r, _s, doc in project_references(project) if doc is not None]
    except Exception:                           # noqa: BLE001 - no references: nothing to implement
        docs = []
    lib = name.split(".")[0].lower() if "." in name else None
    for doc in docs:
        if lib and doc.get("library", "").lower() != lib:
            continue
        t = next((t for t in doc.get("types", []) if t.get("name", "").lower() == short.lower() and
                  t.get("kind") in ("interface", "dispatch")), None)
        if t is None:
            continue
        for mem in t.get("members", []):
            if mem.get("kind") != "func" or "restricted" in (mem.get("flags") or []):
                continue
            inv = mem.get("invoke", "func")
            params, ret = [], None
            for prm in mem.get("params", []):
                fl = prm.get("flags") or []
                ty = _tl_type(doc, prm.get("type")) or "Variant"
                if "retval" in fl:
                    ret = ty
                    continue
                tn = prm.get("type")              # (an [in] interface pointer: ByVal, as VB6 writes it)
                obj = tn in ("IUnknown", "IDispatch") or any(x.get("name") == tn and x.get("kind") in (
                    "interface", "dispatch", "coclass") for x in doc.get("types", []))
                byref = prm.get("byref") and not (obj and not prm.get("byref2"))
                params.append(("Optional " if "optional" in fl else "") + ("" if byref else "ByVal ") +
                              f"{prm.get('name') or 'p'} As {ty}")
            if ret is None and mem.get("returns") not in (None, "HRESULT", "void"):
                ret = _tl_type(doc, mem.get("returns"))
            if inv == "func":
                kind, label = ("Function" if ret else "Sub"), mem["name"]
            else:
                kind = "Property " + inv.capitalize()
                label = f"{mem['name']} [Property{inv.capitalize()}]"
            head = f"Private {kind} {short}_{mem['name']}({', '.join(params)})" + (f" As {ret}" if ret else "")
            out.append((label, head, "Property" if inv != "func" else kind))
        break
    return out
WEV = "\x01wev:"      # (the data of an object of the Object box that is a WithEvents variable, Phase 67)


def withevents_vars(text):
    """[(name, type)] of the WithEvents variables of a module's declarations (VB6 lists them in the Object box)"""
    out = []
    rx = re.compile(r"^[ \t]*(?:Private|Public|Dim)[ \t]+WithEvents[ \t]+(\w+)[ \t]+As[ \t]+(?:New[ \t]+)?([\w.]+)", re.I | re.M)
    for m in rx.finditer(text):
        out.append((m.group(1), m.group(2)))
    return out


def typelib_events(project, name):
    """[(event, parameters)] of a class of a referenced type library (its source interface), as VB6 writes the event
    procedures: Private Sub qevent_Arrived(ByVal Queue As Object, ByVal Cursor As Long) of MSMQEvent (Phase 67)"""
    short = name.split(".")[-1].lower()
    lib = name.split(".")[0].lower() if "." in name else None
    try:
        from .references import project_references
        docs = [doc for _r, _s, doc in project_references(project) if doc is not None]
    except Exception:                           # noqa: BLE001 - no references: no events
        return []
    for doc in docs:
        if lib and doc.get("library", "").lower() != lib:
            continue
        types = doc.get("types", [])
        co = next((t for t in types if t.get("name", "").lower() == short and t.get("kind") == "coclass"), None)
        if co is None:
            continue
        src = next((i["name"] for i in co.get("implements", []) if i.get("source") and i.get("default")), None) or \
            next((i["name"] for i in co.get("implements", []) if i.get("source")), None)
        if not src:
            return []
        src = src.split(".")[-1].lower()
        it = next((t for t in types if t.get("name", "").lower() == src), None)
        if it is None:
            return []
        evs = []
        for mem in it.get("members", []):
            if mem.get("kind") != "func" or "restricted" in (mem.get("flags") or []):
                continue
            params = []
            for prm in mem.get("params", []):
                ty = _tl_type(doc, prm.get("type")) or "Variant"
                tn = prm.get("type")
                obj = tn in ("IUnknown", "IDispatch", "Object") or any(x.get("name") == tn and x.get("kind") in (
                    "interface", "dispatch", "coclass") for x in types)
                byref = prm.get("byref") and not (obj and not prm.get("byref2"))
                params.append(("" if byref else "ByVal ") + f"{prm.get('name') or 'p'} As {ty}")
            evs.append((mem["name"], ", ".join(params)))
        return evs
    return []


MARK_ATTR = 14          # the line a group of hidden member Attribute lines follows (no margin shows it, Phase 63c)

# ------------------------------------------------------------ file numbers in the colours of the code
# Scintilla's VB lexer takes "#" followed by a letter for the start of a date literal (#January 1, 2000#): in
# Close #fi, #fo it colours "#fi, #" as a date, and in Print #f, "x" the rest of the line. A file number is a
# variable (VB6 writes dates as #1/1/2000#, digits first): the rest of such a line is coloured again here.
B_DEFAULT, B_COMMENT, B_NUMBER, B_KEYWORD, B_STRING, B_OPERATOR, B_IDENTIFIER, B_DATE, B_STRINGEOL = \
    0, 1, 2, 3, 4, 6, 7, 8, 9
# (the keywords: those the VB lexer colours, Settings > Style Configurator / langs.xml: keyword_lists)


def _alnum(c):
    return c < 0x80 and chr(c).isalnum()


def _style_rest(data, keywords=frozenset()):
    """the styles of the bytes of a line from a file number on (the VB lexer's style numbers); keywords: lower case"""
    out = bytearray(len(data))
    i, n = 0, len(data)
    while i < n:
        c = data[i]
        if c in b" \t\r\n":
            out[i] = B_DEFAULT
            i += 1
        elif c == 0x22:                                         # "...", "" inside
            j = i + 1
            while j < n:
                if data[j] == 0x22:
                    if j + 1 < n and data[j + 1] == 0x22:
                        j += 2
                        continue
                    j += 1
                    break
                if data[j] in b"\r\n":
                    break
                j += 1
            out[i:j] = bytes([B_STRING]) * (j - i)
            i = j
        elif c == 0x27:                                         # ' a comment
            j = i
            while j < n and data[j] not in b"\r\n":
                j += 1
            out[i:j] = bytes([B_COMMENT]) * (j - i)
            i = j
        elif 0x30 <= c <= 0x39 or (c == 0x26 and i + 1 < n and data[i + 1] in b"HhOo"):   # 12, &HFF
            j = i + 1
            while j < n and (_alnum(data[j]) or data[j] in b".&!#@%"):
                j += 1
            out[i:j] = bytes([B_NUMBER]) * (j - i)
            i = j
        elif _alnum(c) or c == 0x5F or c >= 0x80:               # a name (letters of any language: UTF-8)
            j = i + 1
            while j < n and (_alnum(data[j]) or data[j] == 0x5F or data[j] >= 0x80):
                j += 1
            if j < n and data[j] in b"$%&!#@" and not (j + 1 < n and _alnum(data[j + 1])):
                j += 1                                          # Left$, n%
            word = data[i:j].decode("utf-8", "replace").rstrip("$%&!#@").lower()
            if word == "rem":
                j = i
                while j < n and data[j] not in b"\r\n":
                    j += 1
                out[i:j] = bytes([B_COMMENT]) * (j - i)
            else:
                out[i:j] = bytes([B_KEYWORD if word in keywords else B_IDENTIFIER]) * (j - i)
            i = j
        else:
            out[i] = B_OPERATOR
            i += 1
    return bytes(out)


def fix_file_numbers(ed, keywords=frozenset()):
    """the lines on screen with "#name" that the lexer took for a date: their rest coloured again (_style_rest)"""
    if sip.isdeleted(ed):
        return
    snd = ed.SendScintilla
    top = snd(S.SCI_DOCLINEFROMVISIBLE, snd(S.SCI_GETFIRSTVISIBLELINE))
    start = snd(S.SCI_POSITIONFROMLINE, top)
    end = min(snd(S.SCI_GETENDSTYLED), snd(S.SCI_GETLINEENDPOSITION, top + snd(S.SCI_LINESONSCREEN) + 1))
    if end <= start:
        return
    data = bytes(ed.bytes(start, end))[:end - start]
    i = data.find(b"#")
    while i >= 0:
        pos = start + i
        nxt = data[i + 1:i + 2]
        if nxt and (nxt.isalpha() or nxt == b"_" or nxt[0] >= 0x80) and \
                snd(S.SCI_GETSTYLEAT, pos) in (B_DATE, B_STRINGEOL):
            line = snd(S.SCI_LINEFROMPOSITION, pos)
            le = snd(S.SCI_POSITIONFROMLINE, line + 1)          # (with the end of the line: the next one is
            if le <= pos:                                       # lexed from its own start)
                le = snd(S.SCI_GETLENGTH)
            styles = _style_rest(bytes(ed.bytes(pos, le))[:le - pos], keywords)   # (bytes() adds the 0 at the end)
            snd(S.SCI_STARTSTYLING, pos, 0)
            snd(S.SCI_SETSTYLINGEX, len(styles), styles)
            if le - start >= len(data):
                return
            i = data.find(b"#", le - start)
            continue
        i = data.find(b"#", i + 1)


class CodeWindow(QWidget):
    modified_changed = pyqtSignal(object, bool)

    def __init__(self, main, module):
        super().__init__()
        self.main = main
        self.module = module
        self._filling = False
        self._groups = {}               # marker handle -> [the member Attribute lines under its line] (Phase 63c)
        self._pending = None            # the line of an edit of that line alone, not committed yet
        self._edited = None             # the line of the last edit of several lines (committed after it)
        self._gone = set()              # (marker handle, member) whose member an edit deleted: their lines go
        self._commit_due = False
        self._quiet = False
        lay = QVBoxLayout(self)
        lay.setContentsMargins(0, 0, 0, 0)
        lay.setSpacing(2)
        top = QHBoxLayout()
        top.setContentsMargins(2, 2, 2, 0)
        self.obj_box = QComboBox()
        self.proc_box = QComboBox()
        for b in (self.obj_box, self.proc_box):
            b.setMinimumWidth(180)
            b.setMaxVisibleItems(24)
            top.addWidget(b, 1)
        lay.addLayout(top)
        # Window > Split: two panes of the same text, one over the other (DEV-8/me2 pictures 5, 6)
        self.splitter = QSplitter(Qt.Orientation.Vertical)
        self.splitter.setHandleWidth(5)
        self.splitter.splitterMoved.connect(self._splitter_moved)
        lay.addWidget(self.splitter, 1)
        self.editor = Editor(main, 0, self.splitter)          # the pane with the caret (the one in use)
        self.first = self.editor                               # the pane that stays when the split goes
        self.second = None
        self.splitter.addWidget(self.editor)
        main.setup_code_editor(self.editor)
        self.set_text(module.code_text())
        self.obj_box.activated.connect(self._object_chosen)
        self.proc_box.activated.connect(self._proc_chosen)
        self._hook_pane(self.editor)
        self.fill_objects()
        self.assist = CodeAssist(self)

    # ---------------------------------------------------------------- Split
    def panes(self):
        return [e for e in (self.first, self.second) if e is not None]

    def _hook_pane(self, ed):
        ed.cursorPositionChanged.connect(lambda *_, e=ed: self._follow_caret() if e is self.editor else None)
        ed.focused.connect(self._pane_focused)

    def _pane_focused(self, ed):
        if ed is not self.editor and ed in self.panes():
            self.editor = ed
            self._follow_caret()

    def is_split(self):
        return self.second is not None

    def set_split(self, on):
        """Window > Split: the window in two panes of the same text; again, back to one pane"""
        if on == self.is_split():
            return
        if on:
            ed = Editor(self.main, 1, self.splitter)
            ed.setDocument(self.first.document())              # the same document: one text, one Undo
            self.main.setup_code_editor(ed)
            self.assist.setup_view(ed)
            self.splitter.insertWidget(0, ed)
            self.second = ed
            self._hook_pane(ed)
            h = max(2, self.splitter.height())
            self.splitter.setSizes([h // 2, h - h // 2])
            line = self.first.SendScintilla(S.SCI_GETFIRSTVISIBLELINE)
            ed.SendScintilla(S.SCI_SETFIRSTVISIBLELINE, line)
            ed.SendScintilla(S.SCI_GOTOPOS, self.first.pos())
            self.first.ensureCursorVisible()
        else:
            gone = self.second
            if self.editor is gone:                   # the place of the pane in use goes to the one that stays
                self.first.SendScintilla(S.SCI_SETFIRSTVISIBLELINE, gone.SendScintilla(S.SCI_GETFIRSTVISIBLELINE))
                self.first.set_sel(gone.SendScintilla(S.SCI_GETANCHOR), gone.pos())
            self.editor = self.first
            self.second = None
            # deleted now: with deleteLater the pane would wait (without a parent) for the event loop, and its
            # timer could still call a main window that is gone (the crash of t_theme)
            gone._ui_timer.stop()
            gone.hide()
            sip.delete(gone)
            self.first.setFocus()

    def _splitter_moved(self, pos, index):
        """the bar dragged to the top or the bottom: one pane again, as in VB6"""
        if self.second is not None and 0 in self.splitter.sizes():
            if self.splitter.sizes()[1] == 0:          # the first pane is gone from sight: keep the second's place
                self.first.SendScintilla(S.SCI_SETFIRSTVISIBLELINE,
                                         self.second.SendScintilla(S.SCI_GETFIRSTVISIBLELINE))
                self.first.set_sel(self.second.SendScintilla(S.SCI_GETANCHOR), self.second.pos())
            self.editor = self.first
            self.set_split(False)
            self.splitter.setSizes([max(1, self.splitter.height())])

    # ----------------------------------------------------------------- text
    def set_text(self, text, literal=None):
        """the module's text (with the member Attribute lines) into the window: the code shown, the attribute lines
        kept aside (attrlines); literal: Attribute lines that stay code (an add-in's, default the module's)"""
        ed = self.editor
        if literal is None:
            literal = getattr(self.module, "_lb_literal_attrs", None) or ()
        shown, groups = attrlines.split(text.replace("\r\n", "\n"), literal)
        data = "\n".join(shown).encode("utf-8")
        self._quiet = True
        # a code window opened while the program runs or waits in break mode is read-only (Edit and Continue): the
        # text goes in all the same (it was empty, and the "reset your project" question came, DEV-9 df3)
        ro = ed.SendScintilla(S.SCI_GETREADONLY)
        if ro:
            ed.SendScintilla(S.SCI_SETREADONLY, False)
        ed.SendScintilla(S.SCI_SETUNDOCOLLECTION, False)
        ed.SendScintilla(S.SCI_CLEARALL)
        if data:
            ed.SendScintilla(S.SCI_APPENDTEXT, len(data), data)
        if ro:
            ed.SendScintilla(S.SCI_SETREADONLY, True)
        ed.SendScintilla(S.SCI_SETUNDOCOLLECTION, True)
        ed.SendScintilla(S.SCI_EMPTYUNDOBUFFER)
        ed.SendScintilla(S.SCI_SETSAVEPOINT)
        ed.SendScintilla(S.SCI_GOTOPOS, 0)
        self._set_groups(groups)
        self._pending = None
        self._quiet = False

    def text(self):
        """the module's text: the code of the window with the member Attribute lines in their places"""
        if not self._groups:
            return self.editor.all_text()
        return "\n".join(attrlines.compose(self.editor.all_text().split("\n"), self.groups()))

    def shown_text(self):
        """the code as the window shows it (without the member Attribute lines)"""
        return self.editor.all_text()

    # ------------------------------------------------- the member Attribute lines kept aside (Phase 63c)
    # VB6's code window does not show them (VB6 oracle DEV-63b / DEV-63c cw1). Each group follows its line with a
    # marker (Scintilla moves it with the text); an edit of several lines is committed at once, an edit of one line
    # when the caret leaves it (as VB6 checks a line): then each group goes under a line that declares its member, or
    # goes (attrlines.normalize). As in VB6: a member whose lines an edit deletes loses its attributes at once - cut and
    # pasted, dragged to another place, deleted and brought back by Undo, it comes back without them; a Property Get
    # deleted: they go under its Let; a header typed over with another name: the member keeps them under the new name.
    # full_line / shown_line: the line map between the window and the module's text.
    def _set_groups(self, groups):
        ed = self.first
        ed.SendScintilla(S.SCI_MARKERDELETEALL, MARK_ATTR)
        self._groups = {}
        self._gone = set()
        n = ed.line_count()
        for line in sorted(groups):
            if groups[line]:
                h = ed.SendScintilla(S.SCI_MARKERADD, min(line, n - 1), MARK_ATTR)
                self._groups[h] = list(groups[line])

    def groups(self, live=False):
        """{shown line: [its attribute lines]} (live: without those of the members an edit deleted)"""
        out = {}
        ed = self.first
        for h, attrs in self._groups.items():
            ln = ed.SendScintilla(S.SCI_MARKERLINEFROMHANDLE, h)
            if ln >= 0:
                if live and self._gone:
                    attrs = [a for a in attrs if (h, (attrlines.attr_name(a) or "").lower()) not in self._gone]
                out.setdefault(ln, []).extend(attrs)
        return out

    def full_line(self, line):
        """the line (from 0) of the module's text of the window's line (from 0)"""
        return attrlines.full_index(self.groups(), line) if self._groups else line

    def shown_line(self, line):
        """the window's line (from 0) of the line (from 0) of the module's text"""
        return attrlines.shown_index(self.groups(), line) if self._groups else line

    def text_modified(self, pos, mtype, added):
        """an edit of the code (Editor SCN_MODIFIED): several lines - committed at once (after the edit); one line -
        when the caret leaves it. Lines deleted: the members no longer declared lose their attributes (even if the
        same edit puts them back: a drag and drop is a deletion then an insertion - VB6 oracle DEV-63c cw1)"""
        if self._quiet or not self._groups:
            return
        if added < 0 and mtype & S.SC_MOD_DELETETEXT:
            dec = attrlines.declared(self.first.all_text().split("\n"))
            for h, attrs in self._groups.items():
                for a in attrs:
                    n = (attrlines.attr_name(a) or "").lower()
                    if n not in dec:
                        self._gone.add((h, n))
        if added:
            self._edited = self.first.line_from_pos(pos)
            if not self._commit_due:
                self._commit_due = True
                QTimer.singleShot(0, self._commit_later)
        else:
            self._pending = self.first.line_from_pos(pos)

    def _commit_later(self):
        self._commit_due = False
        if not sip.isdeleted(self):
            self.commit(self._edited)

    def commit(self, edited=None):
        """the attribute lines follow their members again (VB6: after the line is checked); edited: the line typed in
        (a member renamed there keeps its attributes)"""
        if edited is None:
            edited = self._pending
        self._pending = self._edited = None
        if not self._groups:
            return False
        gone = bool(self._gone)
        g, changed = attrlines.normalize(self.editor.all_text().split("\n"), self.groups(live=True), edited)
        if changed or gone:
            self._set_groups(g)
            self.module.dirty = True
        return changed or gone

    def replace_shown(self, text):
        """the whole code replaced by the IDE (Extract Procedure): one undo; the attribute lines go under their
        members again by name (not an edit that deletes them)"""
        ed = self.editor
        allg = [a for v in self.groups().values() for a in v]
        self._quiet = True
        try:
            ed.beginUndoAction()
            ed.replace_range(0, ed.length(), text)
            ed.endUndoAction()
        finally:
            self._quiet = False
        if allg:
            self._set_groups({0: allg})
            self.commit()

    def rename_attrs(self, old, new):
        """Rename Symbol: the member's attribute lines go with its new name"""
        if self._groups:
            self._set_groups(attrlines.rename(self.groups(), old, new))

    def mark_saved(self):
        self.editor.SendScintilla(S.SCI_SETSAVEPOINT)

    def goto_full_line(self, line, col=0):
        """line: 0-based line of the module's text (with the member Attribute lines)"""
        return self.goto_line(self.shown_line(line), col)

    def goto_line(self, line, col=0):
        """line: 0-based line of the code as the window shows it (not of the file)"""
        ed = self.editor
        line = max(0, min(line, ed.line_count() - 1))
        ed.goto_line(line)
        p = ed.line_start(line) + max(0, col)
        e = ed.line_end(line)
        ed.set_sel(ed.line_start(line), e)     # VB6 selects the line with the error
        ed.setFocus()
        return p

    # -------------------------------------------------------------- the boxes
    def fill_objects(self):
        self._filling = True
        self.obj_box.clear()
        self.obj_box.addItem(GENERAL)
        m = self.module
        if m.is_form or m.kind in ("UserControl", "PropertyPage"):
            self.obj_box.addItem(m.kind if m.kind in ("UserControl", "PropertyPage") else
                                 "MDIForm" if m.display_kind == "MDIForm" else "Form")
            for name, tname, arr in m.controls():
                self.obj_box.addItem(name, (tname, arr))
        elif m.kind == "Class":
            self.obj_box.addItem("Class")
        if m.kind in ("Class", "Form", "UserControl", "PropertyPage") or m.is_form:
            for name, tname in withevents_vars(self.shown_text()):   # WithEvents x As T: x and T's events (VB6)
                if self.obj_box.findText(name) < 0:
                    self.obj_box.addItem(name, (WEV + tname, False))
            for name in implemented(self.shown_text()):   # Implements X: X and its members (VB6)
                self.obj_box.addItem(name.split(".")[-1], (IMPL + name, False))
        elif m.kind == "Designer" and m.sf is not None and m.sf.root is not None:
            from . import dsrmodel
            k = dsrmodel.kind_of(m.sf)
            if k == "DataEnvironment":
                de = dsrmodel.DataEnvModel(m.sf)
                self.obj_box.addItem("DataEnvironment", ("DataEnvironment", False))
                for c in de.conns:
                    self.obj_box.addItem(c.name, ("ADODB.ConnectionEvents", False))
                for c in de.top():
                    self.obj_box.addItem("rs" + c.member, ("ADODB.RecordsetEvents", False))
            elif k == "DataReport":
                self.obj_box.addItem("DataReport", ("DataReport", False))
            elif k == "UserConnection":
                self.obj_box.addItem("UserConnection", ("UserConnection", False))
            elif k == "WebClass":                 # the WebClass and its WebItems (Phase 57)
                from . import wcmodel
                wm = wcmodel.WcModel(m.sf)
                self.obj_box.addItem("WebClass", ("WebClass", False))
                for it in sorted(wm.items, key=lambda i: i.name.lower()):
                    self.obj_box.addItem(it.name, ("WebItem:" + it.name, False))
            elif k == "DHTMLPage":                # a page of a DHTML Application and its elements (Phase 61)
                from . import dhtmlmodel
                for name, kind, tag in dhtmlmodel.code_objects(m):
                    self.obj_box.addItem(name, (f"DHTML:{kind}:{tag or ''}", False))
        self._filling = False
        self._fill_procs(GENERAL)
        self._follow_caret()

    def _object_type(self, obj):
        if obj in ("Form", "MDIForm", "UserControl", "PropertyPage"):
            return obj, False
        if obj == "Class":
            return "Class", False
        i = self.obj_box.findText(obj)
        d = self.obj_box.itemData(i) if i >= 0 else None
        return d if d else (None, False)

    def _existing(self):
        return {name.lower(): line for name, kind, line in vbmodel.procedures(self.shown_text())}

    def _fill_procs(self, obj):
        self._filling = True
        self.proc_box.clear()
        have = self._existing()
        bold = QFont(self.proc_box.font())
        bold.setBold(True)
        if obj == GENERAL:
            self.proc_box.addItem(DECLARATIONS)
            objs = {self.obj_box.itemText(i).lower() for i in range(1, self.obj_box.count())}
            for name, kind, line in vbmodel.procedures(self.shown_text()):
                head = name.split("_", 1)[0].lower()
                if "_" in name and head in objs:
                    continue                    # event procedures are under their object
                self.proc_box.addItem(name)
        elif (self._object_type(obj)[0] or "").startswith(IMPL):   # an interface it Implements (Phase 66)
            tname = self._object_type(obj)[0]
            for label, head, end in sorted(implements_members(getattr(self.main, "project", None), tname[len(IMPL):]),
                                           key=lambda x: x[0].lower()):
                self.proc_box.addItem(label, (IMPL, head, end))
                pname = head.split("(")[0].split()[-1].lower()
                if pname in have:
                    self.proc_box.setItemData(self.proc_box.count() - 1, bold, Qt.ItemDataRole.FontRole)
        else:
            tname, _ = self._object_type(obj)
            evs = [("Initialize", ""), ("Terminate", "")] if tname == "Class" else vbtypes.events(tname or "")
            if tname and tname.startswith("WebItem:"):   # a WebItem: its events and its custom events (Phase 57)
                from . import wcmodel
                wi = wcmodel.WcModel(self.module.sf).item(tname[8:])
                evs = vbtypes.events("WebItem") + ([(e.name, "") for e in wi.events] if wi is not None else [])
            if tname and tname.startswith("DHTML:"):     # the objects of a DHTML page (Phase 61)
                from . import dhtmlmodel
                _, kind, tag = tname.split(":", 2)
                evs = dhtmlmodel.events(kind, tag)
            if tname and tname.startswith(WEV):         # a WithEvents variable (Phase 67)
                t = tname[len(WEV):]
                evs = vbtypes.events(t) or vbtypes.events(t.split(".")[-1]) or \
                    typelib_events(getattr(self.main, "project", None), t)
            if not evs and tname:
                evs = uctl_events(tname)
            for ev, params in sorted(evs, key=lambda e: e[0].lower()):
                self.proc_box.addItem(ev, params)
                key = f"{('Class' if tname == 'Class' else obj)}_{ev}".lower()
                if key in have:
                    self.proc_box.setItemData(self.proc_box.count() - 1, bold, Qt.ItemDataRole.FontRole)
        self._filling = False

    def _object_chosen(self, i):
        obj = self.obj_box.itemText(i)
        self._fill_procs(obj)
        if obj == GENERAL:
            self.editor.goto_line(0)
            self.editor.setFocus()
            return
        # VB6: choosing an object opens its default event (Click, Load ...)
        tname, _ = self._object_type(obj)
        default = {"Form": "Load", "MDIForm": "Load", "Class": "Initialize", "UserControl": "Initialize", "PropertyPage": "SelectionChanged", "Timer": "Timer",
                   "TextBox": "Change", "HScrollBar": "Change", "VScrollBar": "Change",
                   "DirListBox": "Change", "DriveListBox": "Change", "Image": "Click",
                   "UserConnection": "Connect", "WebClass": "Start"}.get(tname, "Respond" if (tname or "").startswith(
                       "WebItem:") else "Click")
        if (tname or "").startswith("DHTML:"):
            default = {"page": "Load", "window": "onload"}.get(tname.split(":")[1], "onclick")
        if (tname or "").startswith(WEV) and self.proc_box.findText(default) < 0:   # (its first event)
            default = self.proc_box.itemText(0) if self.proc_box.count() else ""
        if (tname or "").startswith(IMPL):      # an interface it Implements: its first member (VB6)
            default = self.proc_box.itemText(0) if self.proc_box.count() else ""
        j = self.proc_box.findText(default)
        if j >= 0:
            self.proc_box.setCurrentIndex(j)
            self._proc_chosen(j)

    def _proc_chosen(self, i):
        if self._filling:
            return
        obj = self.obj_box.currentText()
        proc = self.proc_box.itemText(i)
        if obj == GENERAL:
            if proc == DECLARATIONS:
                self.editor.goto_line(0)
            else:
                line = self._existing().get(proc.lower())
                if line is not None:
                    self._goto_body(line)
            self.editor.setFocus()
            return
        tname, arr = self._object_type(obj)
        data = self.proc_box.itemData(i)
        if (tname or "").startswith(IMPL) and isinstance(data, tuple) and data and data[0] == IMPL:
            _, head, end = data
            line = self._existing().get(head.split("(")[0].split()[-1].lower())
            if line is None:
                line = self._insert_proc(head, end)
            self._goto_body(line)
            self.editor.setFocus()
            return
        prefix = "Class" if tname == "Class" else obj
        name = f"{prefix}_{proc}"
        line = self._existing().get(name.lower())
        if line is None:
            params = self.proc_box.itemData(i) or ""
            params, _, ret = params.partition("\x00")   # (an event that returns a value: a Function, Phase 61)
            if arr:
                params = "Index As Integer" + (", " + params if params else "")
            line = self._insert_proc(f"Private Function {name}({params}) As {ret}" if ret else
                                     f"Private Sub {name}({params})", "Function" if ret else "Sub")
        self._goto_body(line)
        self.editor.setFocus()

    def _insert_proc(self, header, end="Sub"):
        """a new event procedure at the end of the module, as VB6 adds it"""
        ed = self.editor
        text = self.shown_text()
        add = ("" if text.endswith("\n") or not text else "\n") + ("\n" if text.strip() else "") + header + \
            f"\n\nEnd {end}\n"
        ed.SendScintilla(S.SCI_APPENDTEXT, len(add.encode("utf-8")), add.encode("utf-8"))
        return ed.line_count() - 4 if ed.line_count() >= 4 else 0

    def _goto_body(self, header_line):
        ed = self.editor
        line = min(header_line + 1, ed.line_count() - 1)
        ed.goto_line(line)
        p = ed.line_end(line)
        ed.set_sel(p, p)

    def _follow_caret(self):
        """the boxes show the procedure that has the caret"""
        line = self.editor.line_from_pos(self.editor.pos())
        if self._pending is not None and line != self._pending:
            self.commit()               # (the caret left the line that was edited: VB6 checks it now)
        if self._filling:
            return
        cur = None
        procs = vbmodel.procedures(self.shown_text())
        for name, kind, l0 in procs:
            if l0 <= line:
                cur = name
        if cur is None:
            obj, proc = GENERAL, DECLARATIONS
        else:
            head, _, rest = cur.partition("_")
            i = self.obj_box.findText(head, Qt.MatchFlag.MatchFixedString)
            if rest and i > 0:
                obj, proc = self.obj_box.itemText(i), rest
            elif rest and head.lower() in ("form", "mdiform", "class") and self.obj_box.findText(head, Qt.MatchFlag.MatchFixedString) > 0:
                obj, proc = head, rest
            else:
                obj, proc = GENERAL, cur
        if self.obj_box.currentText() != obj:
            self.obj_box.setCurrentIndex(max(0, self.obj_box.findText(obj, Qt.MatchFlag.MatchFixedString)))
            self._fill_procs(self.obj_box.currentText())
        j = self.proc_box.findText(proc, Qt.MatchFlag.MatchFixedString)
        self._filling = True
        if j >= 0:
            self.proc_box.setCurrentIndex(j)
        self._filling = False


# ---------------------------------------------------------------- IntelliSense in the code window
from PyQt6.QtGui import QPixmap, QPainter, QColor, QPolygon  # noqa: E402
from PyQt6.QtCore import QPoint  # noqa: E402
from . import intellisense as IS  # noqa: E402

IMG = {"prop": 1, "method": 2, "event": 3, "const": 4, "enum": 5, "module": 6, "control": 7, "type": 8, "keyword": 9}


def _icon(kind):
    """small pictures of the lists, in the spirit of VB6 (they are drawn, not copied)"""
    pm = QPixmap(14, 14)
    pm.fill(QColor(0, 0, 0, 0))
    p = QPainter(pm)
    if kind == "prop":
        p.fillRect(3, 2, 8, 10, QColor("#FFFFFF"))
        p.setPen(QColor("#404040"))
        p.drawRect(3, 2, 8, 10)
        p.drawLine(5, 5, 9, 5)
        p.drawLine(5, 8, 9, 8)
    elif kind == "method":
        p.setBrush(QColor("#7A2E9A"))
        p.setPen(QColor("#4A1060"))
        p.drawPolygon(QPolygon([QPoint(7, 1), QPoint(13, 5), QPoint(7, 9), QPoint(1, 5)]))
        p.drawRect(1, 6, 0, 0)
    elif kind == "event":
        p.setBrush(QColor("#F0C000"))
        p.setPen(QColor("#806000"))
        p.drawPolygon(QPolygon([QPoint(8, 0), QPoint(3, 8), QPoint(7, 8), QPoint(5, 13), QPoint(11, 5), QPoint(7, 5)]))
    elif kind in ("const", "enum"):
        p.setBrush(QColor("#808080") if kind == "const" else QColor("#D0A000"))
        p.setPen(QColor("#404040"))
        p.drawRect(2, 4, 9, 6)
    elif kind in ("module", "type"):
        p.setBrush(QColor("#4070C0"))
        p.setPen(QColor("#203060"))
        p.drawRect(2, 2, 10, 10)
    elif kind == "control":
        p.setBrush(QColor("#E0E0E0"))
        p.setPen(QColor("#404040"))
        p.drawRect(1, 3, 12, 8)
    p.end()
    return pm


class CodeAssist:
    """IntelliSense of one code window"""

    def __init__(self, cw):
        self.cw = cw
        self.setup_view(cw.editor)
        self.tip = None                                            # the Member of the call tip

    def setup_view(self, ed):
        """the pictures and the list settings of a pane (each pane of a split window has its own)"""
        for kind, n in IMG.items():
            ed.registerImage(n, _icon(kind))
        ed.SendScintilla(S.SCI_AUTOCSETIGNORECASE, True)
        ed.SendScintilla(S.SCI_AUTOCSETCASEINSENSITIVEBEHAVIOUR, 1)
        ed.SendScintilla(S.SCI_AUTOCSETORDER, 1)                   # Scintilla sorts the list
        ed.SendScintilla(S.SCI_AUTOCSETFILLUPS, 0, b" .(=,)")
        ed.SendScintilla(S.SCI_AUTOCSETMAXHEIGHT, 9)
        ed.SendScintilla(S.SCI_AUTOCSETAUTOHIDE, False)
        try:
            main = self.cw.main
            kw = frozenset(main.langdb.keyword_lists("vb", main.styles).get(0, "").lower().split())
        except Exception:                       # noqa: BLE001 - (no keywords: the names stay black)
            kw = frozenset()
        ed.SCN_UPDATEUI.connect(lambda *a, e=ed, k=kw: fix_file_numbers(e, k))   # (Close #fi, #fo: not a date)

    @property
    def engine(self):
        return self.cw.main.intellisense()

    def _where(self):
        ed = self.cw.editor
        p = ed.pos()
        line = ed.line_from_pos(p)
        before = ed.get_range(ed.line_start(line), p)
        return ed, p, line, before

    def _show(self, items, typed=""):
        ed = self.cw.editor
        if not items:
            return False
        words = " ".join(f"{m.name}?{IMG.get(m.kind, 9)}" for m in items if " " not in m.name)
        data = words.encode("utf-8")
        ed.SendScintilla(S.SCI_AUTOCSHOW, len(typed.encode("utf-8")), data)
        return True

    # ------------------------------------------------------------ the commands of VB6
    def list_members(self, typed_only=False):
        """after a dot (or Ctrl+J): the properties and methods of the object"""
        ed, p, line, before = self._where()
        got = IS.chain_before(before)
        text = ed.all_text()
        if got is None:
            if typed_only:
                return False
            return self.complete_word(insert_single=False)
        chain, typed = got
        if chain == ["<with>"]:
            w = IS.with_object(text, line)
            if not w:
                return False
            chain = IS.split_chain(w)
        items = self.engine.list_members(chain, self.cw.module, line, text)
        return self._show(items, typed)

    def complete_word(self, insert_single=True):
        """Ctrl+Space: the names that begin with what is typed (one name is written at once)"""
        ed, p, line, before = self._where()
        m = re.search(r"[A-Za-z_][A-Za-z0-9_]*$", before)
        typed = m.group(0) if m else ""
        items = self.engine.complete_words(self.cw.module, line, ed.all_text())
        if typed:
            hits = [x for x in items if x.name.lower().startswith(typed.lower())]
            if len(hits) == 1 and insert_single:
                ed.replace_range(p - len(typed.encode("utf-8")), p, hits[0].name)
                ed.goto_pos(p - len(typed.encode("utf-8")) + len(hits[0].name.encode("utf-8")))
                return True
        return self._show(items, typed)

    def list_types(self):
        ed, p, line, before = self._where()
        m = re.search(r"[A-Za-z_][A-Za-z0-9_.]*$", before)
        typed = m.group(0) if m else ""
        return self._show(self.engine.type_list(), typed.split(".")[-1])

    def list_constants(self):
        """Ctrl+Shift+J, or by itself after "x = " and in an argument of an enumerated type"""
        ed, p, line, before = self._where()
        text = ed.all_text()
        m = re.search(r"[A-Za-z_][A-Za-z0-9_]*$", before)
        typed = m.group(0) if m else ""
        head = before[:len(before) - len(typed)]
        am = re.search(r"((?:[A-Za-z_][A-Za-z0-9_]*(?:\([^()]*\))?\.)*[A-Za-z_][A-Za-z0-9_]*)\s*(?:=|<>)\s*$", head)
        items = []
        if am:
            chain = IS.split_chain(am.group(1))
            eng = self.engine
            if len(chain) >= 2:
                typ = eng.resolve(chain[:-1], self.cw.module, line, text)
                items = eng.property_constants(typ, chain[-1])
                if not items:
                    t = eng.member_type(typ, chain[-1], self.cw.module) if typ else None
                    items = eng.constants_for(t[1] if t and t[0] == "lib" else None)
            else:
                loc = IS.local_vars(text, line)
                ci = eng.info(self.cw.module)
                tn = loc.get(chain[0].lower(), (None, None))[1] or (ci.vars.get(chain[0].lower()) or (None, None))[1]
                items = eng.constants_for(tn)
        else:
            ctx = IS.call_context(head)
            if ctx is not None:
                mem = self.engine.callable(ctx[0], self.cw.module, line, text)
                if mem is not None and ctx[1] < len(mem.params):
                    items = self.engine.constants_for(mem.params[ctx[1]].get("type"))
        return self._show(items, typed)

    def quick_info(self):
        """Ctrl+I: the declaration of the name at the caret"""
        ed, p, line, before = self._where()
        a, b = ed.word_at(p)
        word = ed.get_range(a, b)
        if not word:
            return False
        lb = ed.get_range(ed.line_start(line), a)
        got = IS.chain_before(lb + word)
        text = ed.all_text()
        chain = (got[0] + [word]) if got else [word]
        if chain and chain[0] == "<with>":
            w = IS.with_object(text, line)
            chain = (IS.split_chain(w) if w else []) + [word]
        mem = self.engine.callable(chain, self.cw.module, line, text)
        if mem is None:
            g = self.engine.globals().get(word.lower())
            mem = g
        if mem is None:
            return False
        self._calltip(a, mem.signature(), None)
        return True

    def parameter_info(self, quiet=False):
        """Ctrl+Shift+I, and by itself after ( , and a space after a procedure name"""
        ed, p, line, before = self._where()
        ctx = IS.call_context(before)
        if ctx is None:
            if not quiet:
                self.cancel_tip()
            return False
        chain, argi = ctx
        text = ed.all_text()
        if chain and chain[0] == "":
            return False
        mem = self.engine.callable(chain, self.cw.module, line, text)
        if mem is None or (not mem.params and mem.kind != "method"):
            self.cancel_tip()
            return False
        self.tip = mem
        sig = mem.signature()
        hl = None
        if argi < len(mem.params):
            ptxt = IS.p_text(mem.params[argi])
            start = sig.find(ptxt, len(mem.name))
            if start >= 0:
                hl = (start, start + len(ptxt))
        elif mem.params and mem.params[-1]["name"].lower() in ("outputlist", "paramarray"):
            hl = None
        self._calltip(p, sig, hl)
        return True

    def _calltip(self, pos, text, hl):
        ed = self.cw.editor
        data = text.encode("utf-8")
        same = ed.SendScintilla(S.SCI_CALLTIPACTIVE) and getattr(self, "_tip_text", None) == text
        if not same:
            if ed.SendScintilla(S.SCI_AUTOCACTIVE):
                return                      # a call tip would close the list of constants
            ed.SendScintilla(S.SCI_CALLTIPSHOW, pos, data)
            self._tip_text = text
        if not hl:
            ed.SendScintilla(S.SCI_CALLTIPSETHLT, 0, 0)
        if hl:
            a = len(text[:hl[0]].encode("utf-8"))
            b = len(text[:hl[1]].encode("utf-8"))
            ed.SendScintilla(S.SCI_CALLTIPSETHLT, a, b)

    def cancel_tip(self):
        self.tip = None
        self.cw.editor.SendScintilla(S.SCI_CALLTIPCANCEL)

    # ------------------------------------------------------------ typing
    def char_added(self, ch):
        """after Scintilla has finished with the key (a list shown inside the notification of
        a fill-up character would be completed by that same character)"""
        from PyQt6.QtCore import QTimer
        QTimer.singleShot(0, lambda: self._char_added(ch))

    def _char_added(self, ch):
        S_ = self.cw.main.S
        c = chr(ch) if isinstance(ch, int) else ch
        if not S_["auto_list_members"] and c in ". =":
            return
        if not S_["auto_quick_info"] and c in "(,)":
            return
        ed, p, line, before = self._where()
        if self._in_string_or_comment(before):
            return
        if c == ".":
            self.list_members(typed_only=True)
            return
        if c in "(,":
            self.parameter_info()
            return
        if c == ")":
            self.parameter_info(quiet=True) or self.cancel_tip()
            return
        if c == " ":
            low = before.lower()
            if re.search(r"\b(as|new)\s$", low) and not re.search(r"\bnew\s+as\s$", low):
                self.list_types()
                return
            if re.search(r"(=|<>)\s$", before):
                if self.list_constants():
                    return
            if self.parameter_info(quiet=True):
                ctx = IS.call_context(before)
                if ctx is not None:
                    self.list_constants()
            return

    def _in_string_or_comment(self, before):
        q = False
        for i, ch in enumerate(before):
            if ch == '"':
                q = not q
            elif ch == "'" and not q:
                return True
        return q or bool(re.match(r"^\s*Rem\s", before, re.I))

    def caret_moved(self):
        if self.tip is not None:
            ed, p, line, before = self._where()
            if IS.call_context(before) is None:
                self.cancel_tip()
            else:
                self.parameter_info(quiet=True)


def uctl_events(type_name):
    """the events of a user control on a form: its own (Event lines of the .ctl) and its Extender's"""
    import re
    from .designer import USER_CONTROLS
    m = next((e[4] for e in USER_CONTROLS.values() if e[1].lower() == type_name.lower()), None)
    if m is None:
        return []
    out = [("DragDrop", "Source As Control, X As Single, Y As Single"),
           ("DragOver", "Source As Control, X As Single, Y As Single, State As Integer"),
           ("GotFocus", ""), ("LostFocus", ""), ("Validate", "Cancel As Boolean")]
    for line in m.code_text().splitlines():
        ev = re.match(r"^\s*(?:Public\s+)?Event\s+([A-Za-z_]\w*)\s*(?:\((.*)\))?", line, re.IGNORECASE)
        if ev:
            out = [e for e in out if e[0].lower() != ev.group(1).lower()] + [(ev.group(1), (ev.group(2) or "").strip())]
    return out

