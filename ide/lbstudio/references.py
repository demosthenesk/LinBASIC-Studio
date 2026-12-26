"""Project > References (VB6's dialog) and the type libraries a project references (Phase 15.1).

The libraries are found by compiler/lbvc/reflibs.py, as the compiler finds them: the registry (Windows) or the Wine
registry (Linux), the path the .vbp gives, the folder of the project, the folders of the project
(<project>.lbproj) and the folders of Tools > Options (setting "typelib_folders": the user's decision of
28/11/2026, both). A library LinBASIC Studio carries (data/vb6/typelibs) is known without its file."""
import json
import os
import sys

from . import paths

FIXED = [("Visual Basic For Applications", "VBA", "msvbvm60.dll"),
         ("Visual Basic runtime objects and procedures", "VBRUN", "msvbvm60.dll\\3"),
         ("Visual Basic objects and procedures", "VB", "VB6.OLB")]


# the type libraries the runtime of LinBASIC Studio has itself (compiler/lbvc/driver.py OWN_TYPELIBS): listed in the
# dialog on every system, though no file of theirs is on the computer
OWN_LIBS = [("{2A005C00-A5DE-11CF-9E66-00AA00A3F464}", "1.0", "comsvcs.dll", "COM+ Services Type Library"),
            ("{E1211242-8E94-11D1-8808-00C04FC2C602}", "1.0", "dx7vb.dll", "DirectX 7 for Visual Basic Type Library"),
            ("{E1211242-8E94-11D1-8808-00C04FC2C603}", "1.0", "dx8vb.dll", "DirectX 8 for Visual Basic Type Library"),
            # Phase 66: OLEDBSimpleProvider for Implements, the provider MSDAOSP of the runtime's ADO
            ("{E0E270C2-C0BE-11D0-8FE4-00A0C90A6341}", "1.5", "simpdata.tlb", "Microsoft OLE DB Simple Provider 1.5 Library"),
            ("{C8B522D5-5CF3-11CE-ADE5-00AA0044773D}", "1.0", "oledb32.dll", "OLE DB Errors Type Library"),
            # Phase 67: the Message Queue Object Library - the runtime's queues on Linux, Windows' MSMQ by COM (the
            # file Windows 7 registers for version 4.0)
            ("{D7D6E071-DCCD-11D0-AA4B-0060970DEBAE}", "4.0", "mqoa.tlb", "Microsoft Message Queue 4.0 Object Library")]
OWN_LCID = {"{E0E270C2-C0BE-11D0-8FE4-00A0C90A6341}": "409"}   # (the lcid VB6 writes in the Reference line)

OWN_GUIDS = {g for g, _v, _f, _d in OWN_LIBS} | {"{74C08640-CEDB-11CF-8B49-00AA00B8A790}",
                                                  "{7999FC20-D3C6-11CF-ACAB-00A024A55AEF}"}   # (MTS, TxCtx: comsvcs)


def lbvc():
    if paths.COMPILER not in sys.path:
        sys.path.insert(0, paths.COMPILER)
    from lbvc import reflibs
    from lbvc.project.vbp import Reference
    return reflibs, Reference


def ide_folders():
    """the folders of Tools > Options (None: the IDE has no settings: reflibs reads config.json)"""
    from . import settings
    S = settings.S
    return list(S["typelib_folders"] or []) if S is not None else None


def known_index():
    """{GUID upper: entry of data/vb6/typelibs/index.json}"""
    try:
        with open(os.path.join(paths.VB6_DATA, "typelibs", "index.json"), encoding="utf-8") as f:
            return {(e.get("guid") or "").upper(): e for e in json.load(f)}
    except (OSError, ValueError):
        return {}


def project_references(project):
    """[(Reference, known short name or None, doc or None)] of the *\\G lines of a project, in order"""
    if project is None or project.vbp is None:
        return []
    reflibs, Reference = lbvc()
    known = known_index()
    out = []
    vbp = project.path
    pdir = os.path.dirname(vbp) if vbp else None
    for k, v in project.vbp.entries:
        if v is None or k.strip() != "Reference" or not v.strip().startswith("*\\G"):
            continue
        r = Reference(v.strip())
        e = known.get(r.guid.upper())
        if e is not None:
            out.append((r, e["short"], None))
            continue
        try:
            from lbvc.driver import OWN_TYPELIBS, own_typelib_doc
            own = OWN_TYPELIBS.get(r.guid.lower())
            doc = own_typelib_doc(own[1]) if own else reflibs.load_reference(r, pdir, vbp, ide_folders())
        except Exception:                       # noqa: BLE001 - a library that cannot be read: MISSING
            doc = None
        out.append((r, None, doc))
    return out


def _real_file(loc, pdir):
    """the file a Location names when it is on this computer (absolute, or from the folder of the project; a path of
    Windows on Linux: its letters' case as the disk has them), else None"""
    if not loc:
        return None
    raw = loc.split("\\")[0] if loc.lower().endswith(("\\2", "\\3")) else loc   # (msvbvm60.dll\3: a resource)
    cands = [raw]
    if os.name != "nt":
        cands.append(raw.replace("\\", "/"))
    try:
        from lbvc.project.fsutil import ci_path
    except Exception:                           # noqa: BLE001
        def ci_path(p):
            return p
    for c in cands:
        for p in ([c] if os.path.isabs(c) else []) + ([os.path.join(pdir, c)] if pdir else []):
            q = ci_path(p)
            if os.path.isfile(q):
                return os.path.abspath(q)
    return None


def location_of(x, pdir):
    """(the text of Location, the full path Copy gives) of a row of the dialog (MR on Discord, 15/12/2026: the full
    path, and copy it). A library the runtime has itself, or one whose description LinBASIC Studio carries, says so"""
    loc = x.get("location", "") or ""
    if x["kind"] == "fixed":
        rt = paths.runtime_file("forms" if x.get("desc", "").startswith("Visual Basic objects") else "vbrt")
        return f"{loc}  (in the runtime of LinBASIC Studio: {rt})", rt
    real = _real_file(loc, pdir)
    if real:
        return real, real
    g = x.get("guid")
    if g in OWN_GUIDS:
        rt = paths.runtime_file("vbrt")
        return f"{loc}  (the runtime of LinBASIC Studio has it: {rt})", rt
    e = known_index().get(g) if g else None
    if e is not None:
        doc = os.path.join(paths.VB6_DATA, "typelibs", e.get("short", "") + ".json")
        note = f"its description is carried by LinBASIC Studio: {doc}" if os.path.isfile(doc) else \
            "LinBASIC Studio carries its description"
        return f"{loc or e.get('file', '')}  (not on this computer; {note})", loc or e.get("file", "")
    return loc, loc


# ---------------------------------------------------------------- the dialog
def _dialog_base():
    from PyQt6.QtWidgets import QDialog
    return QDialog


class ReferencesDialog(_dialog_base()):
    """Project > References of VB6: Available References (the checked ones first, in priority order), OK, Cancel,
    Browse..., Priority up / down, Help, and under the list the name, Location and Language of the selected one.
    LinBASIC Studio adds Folders...: the folders of type libraries of this project."""

    def __init__(self, main, project, group):
        from PyQt6.QtWidgets import (QListWidget, QVBoxLayout, QHBoxLayout, QPushButton, QLabel, QGroupBox,
                                     QFormLayout, QToolButton)
        from PyQt6.QtCore import Qt
        super().__init__(main)
        self.main, self.p, self.g = main, project, group
        self.setWindowTitle(f"References - {project.name}")
        outer = QVBoxLayout(self)
        top = QHBoxLayout()
        left = QVBoxLayout()
        left.addWidget(QLabel("Available References:"))
        self.list = QListWidget()
        self.list.setMinimumSize(420, 280)
        left.addWidget(self.list)
        top.addLayout(left, 1)
        col = QVBoxLayout()
        col.addSpacing(18)
        self.ok = QPushButton("OK")
        self.ok.setDefault(True)
        self.ok.clicked.connect(self._ok)
        cancel = QPushButton("Cancel")
        cancel.clicked.connect(self.reject)
        browse = QPushButton("&Browse...")
        browse.clicked.connect(self._browse)
        folders = QPushButton("&Folders...")
        folders.setToolTip("The folders of type libraries of this project (LinBASIC Studio)")
        folders.clicked.connect(self._folders)
        for b in (self.ok, cancel, browse):
            col.addWidget(b)
        col.addSpacing(16)
        pr = QHBoxLayout()
        self.up, self.down = QToolButton(), QToolButton()
        self.up.setArrowType(Qt.ArrowType.UpArrow)
        self.down.setArrowType(Qt.ArrowType.DownArrow)
        self.up.clicked.connect(lambda: self._move(-1))
        self.down.clicked.connect(lambda: self._move(1))
        pl = QVBoxLayout()
        pl.addWidget(self.up)
        pl.addWidget(QLabel("Priority"))
        pl.addWidget(self.down)
        pr.addStretch()
        pr.addLayout(pl)
        pr.addStretch()
        col.addLayout(pr)
        col.addSpacing(16)
        hb = QPushButton("&Help")
        hb.clicked.connect(lambda: main.help_keyword("References dialog box") if hasattr(main, "help_keyword")
                           else None)
        col.addWidget(hb)
        col.addWidget(folders)
        col.addStretch()
        top.addLayout(col)
        outer.addLayout(top)
        self.info = QGroupBox(" ")
        fl = QFormLayout(self.info)
        from .filewatch import PathField
        self.loc, self.lang = PathField(), QLabel("")
        fl.addRow("Location:", self.loc)
        fl.addRow("Language:", self.lang)
        outer.addWidget(self.info)
        self.items = []                         # dicts, in the order of the list
        self._fill()
        self.list.currentRowChanged.connect(self._show)
        self.list.itemChanged.connect(self._changed)
        if self.list.count():
            self.list.setCurrentRow(0)

    # ------------------------------------------------------------ the list
    def _fill(self, keep=None):
        reflibs, Reference = lbvc()
        p = self.p
        known = known_index()
        checked = []
        for title, short, f in FIXED:
            checked.append({"kind": "fixed", "desc": title, "location": f, "checked": True})
        vbp = p.path
        pdir = os.path.dirname(vbp) if vbp else None
        for k, v in p.vbp.entries:
            if v is None or k.strip() != "Reference":
                continue
            raw = v.strip()
            if raw.startswith("*\\A"):
                path = p.resolve(raw[3:])
                checked.append({"kind": "A", "raw": raw, "path": path, "checked": True,
                                "desc": os.path.splitext(os.path.basename(path))[0], "location": path})
                continue
            r = Reference(raw)
            it = {"kind": "G", "raw": raw, "guid": r.guid.upper(), "version": r.version, "lcid": r.lcid,
                  "path": r.path, "desc": r.description or r.path, "checked": True}
            e = known.get(it["guid"])
            if e is not None or it["guid"] in OWN_GUIDS:
                it["location"] = r.path or (e or {}).get("file", "")
            else:
                try:
                    hit = reflibs.find_typelib(r, pdir, vbp, ide_folders())
                except Exception:               # noqa: BLE001
                    hit = None
                if hit is None:
                    it["missing"] = True
                    it["location"] = r.path
                else:
                    it["location"] = hit[0]
            checked.append(it)
        if keep is not None:                    # Folders... / Browse: what the user has checked so far stays
            checked = [x for x in keep if x.get("checked")]
        have = {x.get("guid") for x in checked if x.get("guid")}
        have_a = {os.path.normcase(os.path.normpath(x["path"])) for x in checked if x["kind"] == "A"}
        avail = {}
        for e in reflibs.registered_typelibs() + reflibs.folder_typelibs(
                reflibs.extra_dirs(vbp, ide_folders())):
            g = e["guid"]
            if g in have or g in avail:
                continue
            avail[g] = {"kind": "G", "guid": g, "version": e["version"], "lcid": e["lcid"], "path": e["path"],
                        "desc": e["description"] or e.get("name") or e["path"], "checked": False,
                        "location": e["path"]}
        for g, e in known.items():              # the libraries LinBASIC Studio carries
            if g and g not in have and g not in avail and e["short"] not in ("VB", "VBA", "VBRUN", "VBInternal"):
                avail[g] = {"kind": "G", "guid": g, "version": e.get("version", "1.0"), "lcid": "0",
                            "path": e.get("file", ""), "desc": f"{e['library']} ({e.get('file', '')})",
                            "checked": False, "location": e.get("file", "")}
        for g, ver, f, desc in OWN_LIBS:        # the libraries the runtime has itself (lbvc's OWN_TYPELIBS)
            if g not in have and g not in avail:
                avail[g] = {"kind": "G", "guid": g, "version": ver, "lcid": OWN_LCID.get(g, "0"), "path": f, "desc": desc,
                            "checked": False, "location": f}
        rest = sorted(avail.values(), key=lambda x: x["desc"].lower())
        # the ActiveX projects of the group and those Make registered: Reference=*\A<the .vbp>
        cands = []
        for q in (self.g.projects if self.g is not None else []):
            if q is not p and q.path and q.ptype in ("OleDll", "OleExe", "Control"):
                cands.append((q.name, q.path, "group"))
        try:
            from lbvc.driver import load_registry
            for e in load_registry().values():
                if e.get("vbp") and os.path.exists(e["vbp"]):
                    cands.append((e.get("name", "?"), e["vbp"], "registered"))
        except Exception:                       # noqa: BLE001 - no registry: the group only
            pass
        for name, path, where in cands:
            key = os.path.normcase(os.path.normpath(path))
            if key in have_a or (p.path and key == os.path.normcase(os.path.normpath(p.path))):
                continue
            have_a.add(key)
            rest.append({"kind": "A", "path": path, "desc": name, "location": path, "checked": False,
                         "where": where})
        self.items = checked + rest
        self._render()

    def _render(self, row=None):
        from PyQt6.QtWidgets import QListWidgetItem
        from PyQt6.QtCore import Qt
        self.list.blockSignals(True)
        self.list.clear()
        for x in self.items:
            text = ("MISSING:  " if x.get("missing") else "") + x["desc"]
            it = QListWidgetItem(text)
            it.setFlags(it.flags() | Qt.ItemFlag.ItemIsUserCheckable)
            it.setCheckState(Qt.CheckState.Checked if x["checked"] else Qt.CheckState.Unchecked)
            self.list.addItem(it)
        self.list.blockSignals(False)
        if row is not None and 0 <= row < self.list.count():
            self.list.setCurrentRow(row)

    def _show(self, row):
        if not 0 <= row < len(self.items):
            return
        x = self.items[row]
        self.info.setTitle(x["desc"])
        self.loc.set(*location_of(x, os.path.dirname(self.p.path) if self.p.path else None))
        self.lang.setText("Standard")
        movable = x["checked"] and x["kind"] != "fixed"
        self.up.setEnabled(movable)
        self.down.setEnabled(movable)

    def _changed(self, item):
        from PyQt6.QtCore import Qt
        from PyQt6.QtWidgets import QMessageBox
        row = self.list.row(item)
        x = self.items[row]
        on = item.checkState() == Qt.CheckState.Checked
        if x["kind"] == "fixed" and not on:
            QMessageBox.warning(self, "References", "Can't remove control or reference; in use")
            self.list.blockSignals(True)
            item.setCheckState(Qt.CheckState.Checked)
            self.list.blockSignals(False)
            return
        x["checked"] = on
        # a checked one goes after the checked ones, an unchecked one among the others (VB6 does so on OK; here
        # at once, so that Priority works on what the user sees)
        self.items.pop(row)
        n = sum(1 for y in self.items if y["checked"])
        if on:
            self.items.insert(n, x)
            new = n
        else:
            rest = self.items[n:]
            pos = n + sum(1 for y in rest if y["desc"].lower() < x["desc"].lower() and y["kind"] == "G")
            self.items.insert(pos, x)
            new = pos
        self._render(new)

    def _move(self, d):
        row = self.list.currentRow()
        if not 0 <= row < len(self.items):
            return
        x = self.items[row]
        to = row + d
        if not x["checked"] or x["kind"] == "fixed" or not 0 <= to < len(self.items):
            return
        y = self.items[to]
        if not y["checked"] or y["kind"] == "fixed":
            return
        self.items[row], self.items[to] = y, x
        self._render(to)

    # ------------------------------------------------------------ Browse..., Folders...
    def _browse(self):
        from PyQt6.QtWidgets import QFileDialog, QMessageBox
        reflibs, _ = lbvc()
        path, _ = QFileDialog.getOpenFileName(
            self, "Add Reference", os.path.dirname(self.p.path) if self.p.path else os.path.expanduser("~"),
            "Type Libraries (*.olb *.tlb *.dll);;Executable Files (*.exe *.dll);;ActiveX Controls (*.ocx);;"
            "All Files (*)")
        if not path:
            return
        try:
            if paths.COMPILER not in sys.path:
                sys.path.insert(0, paths.COMPILER)
            from lbvc.typelib import TypeLib
            lib = TypeLib.load(path)
        except Exception:                       # noqa: BLE001 - VB6's message
            QMessageBox.warning(self, "References", "Can't add a reference to the specified file.")
            return
        g = (lib.guid or "").upper()
        for i, x in enumerate(self.items):
            if x.get("guid") == g:
                if not x["checked"]:
                    self.list.item(i).setCheckState(self._checked_state())
                else:
                    self.list.setCurrentRow(i)
                return
        x = {"kind": "G", "guid": g, "version": "%x.%x" % lib.version, "lcid": "0", "path": path,
             "desc": lib.helpstring or lib.name, "location": path, "checked": True}
        n = sum(1 for y in self.items if y["checked"])
        self.items.insert(n, x)
        self._render(n)

    @staticmethod
    def _checked_state():
        from PyQt6.QtCore import Qt
        return Qt.CheckState.Checked

    def _folders(self):
        reflibs, _ = lbvc()
        if not self.p.path:
            return
        dlg = FoldersDialog(self, "Type library folders of " + self.p.name, reflibs.project_folders(self.p.path),
                            "The folders where LinBASIC Studio looks for the type libraries of this project, after "
                            "the registry, the path of the reference and the folder of the project.\n"
                            f"They are kept in {os.path.basename(reflibs.settings_path(self.p.path))} next to the "
                            ".vbp (the .vbp stays as VB6 writes it).")
        if dlg.exec():
            reflibs.save_project_folders(self.p.path, dlg.folders())
            self._fill(keep=self.items)

    # ------------------------------------------------------------ OK
    def _ok(self):
        reflibs, _ = lbvc()
        p = self.p
        lines = []
        for x in self.items:
            if not x["checked"] or x["kind"] == "fixed":
                continue
            if x.get("raw"):
                lines.append(x["raw"])
            elif x["kind"] == "A":
                rel = os.path.relpath(x["path"], os.path.dirname(p.path)).replace("/", "\\")
                lines.append("*\\A" + rel)
            else:
                lines.append(reflibs.reference_line(x["guid"], x["version"], x["lcid"], x["path"], x["desc"]))
        old = p.vbp.entries
        pos = next((i for i, (k, v) in enumerate(old) if v is not None and k.strip() == "Reference"), None)
        if pos is None:
            pos = next((i + 1 for i, (k, v) in enumerate(old) if v is not None and k.strip() == "Type"), 0)
        keep = [e for e in old if not (e[1] is not None and e[0].strip() == "Reference")]
        before = sum(1 for e in old[:pos] if not (e[1] is not None and e[0].strip() == "Reference"))
        entries = keep[:before] + [["Reference", ln] for ln in lines] + keep[before:]
        if entries != old:
            p.vbp.entries = entries
            p.dirty = True
        self.accept()


class FoldersDialog(_dialog_base()):
    """a list of folders with Add... and Remove (Tools > Options and References > Folders...)"""

    def __init__(self, parent, title, folders, text=""):
        from PyQt6.QtWidgets import QVBoxLayout, QLabel, QDialogButtonBox
        super().__init__(parent)
        self.setWindowTitle(title)
        lay = QVBoxLayout(self)
        if text:
            lab = QLabel(text)
            lab.setWordWrap(True)
            lay.addWidget(lab)
        self.edit = FolderList(folders)
        lay.addWidget(self.edit)
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        bb.accepted.connect(self.accept)
        bb.rejected.connect(self.reject)
        lay.addWidget(bb)

    def folders(self):
        return self.edit.folders()


def FolderList(folders):
    """a QWidget: the folders, Add... and Remove; .folders() gives them"""
    from PyQt6.QtWidgets import QWidget, QHBoxLayout, QVBoxLayout, QListWidget, QPushButton, QFileDialog

    class _W(QWidget):
        def __init__(self):
            super().__init__()
            lay = QHBoxLayout(self)
            lay.setContentsMargins(0, 0, 0, 0)
            self.list = QListWidget()
            self.list.addItems([f for f in folders if f])
            self.list.setMinimumHeight(90)
            lay.addWidget(self.list, 1)
            col = QVBoxLayout()
            add = QPushButton("&Add...")
            rem = QPushButton("&Remove")
            add.clicked.connect(self._add)
            rem.clicked.connect(lambda: [self.list.takeItem(self.list.row(i)) for i in self.list.selectedItems()])
            col.addWidget(add)
            col.addWidget(rem)
            col.addStretch()
            lay.addLayout(col)

        def _add(self):
            d = QFileDialog.getExistingDirectory(self, "Folder of type libraries", os.path.expanduser("~"))
            if d and d not in self.folders():
                self.list.addItem(d)

        def folders(self):
            return [self.list.item(i).text() for i in range(self.list.count())]
    return _W()
