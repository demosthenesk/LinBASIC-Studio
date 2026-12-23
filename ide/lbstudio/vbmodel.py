"""The open project: the .vbp and its modules, read and written with the project readers
of lbvc (compiler/lbvc/project), so that an untouched file is saved byte for byte."""
import locale
import os
import re
import shutil
import sys

from . import paths

if paths.COMPILER not in sys.path:
    sys.path.insert(0, paths.COMPILER)
from lbvc.project import load_project, load_source  # noqa: E402
from lbvc.project.vbp import Project  # noqa: E402
from lbvc.project.source import parse_source, Property, PropertyBlock, FrxRef  # noqa: E402
from lbvc.project.frx import FrxStore, FrxData, FrxWriter  # noqa: E402

KIND_OF_EXT = {".frm": "Form", ".bas": "Module", ".cls": "Class", ".ctl": "UserControl",
               ".pag": "PropertyPage", ".dob": "UserDocument", ".dsr": "Designer"}
# the add-ins of the user (phase 12.5): FILE_HOOK("before" / "after", project, module or None, path) - their
# FileControlEvents around the writing of a file (addinhost._file_hook)
FILE_HOOK = None
# the files the IDE itself wrote: WRITTEN callbacks get their path (filewatch.DiskWatcher: not a change from outside)
WRITTEN = []


def _written(path):
    for f in list(WRITTEN):
        try:
            f(path)
        except Exception:                       # noqa: BLE001 - a watcher's problem never stops a save
            pass
FOLDER_OF_KIND = {"Form": "Forms", "MDIForm": "Forms", "Module": "Modules", "Class": "Class Modules",
                  "UserControl": "User Controls", "PropertyPage": "Property Pages",
                  "UserDocument": "User Documents", "Designer": "Designers"}


def default_codepage():
    """VB6 wrote the files in the ANSI code page of Windows: Greek -> cp1253 ..."""
    lang = (os.environ.get("LC_ALL") or os.environ.get("LC_CTYPE") or os.environ.get("LANG")
            or locale.getlocale()[0] or "")
    table = {"el": "cp1253", "ru": "cp1251", "uk": "cp1251", "bg": "cp1251", "sr": "cp1251",
             "pl": "cp1250", "cs": "cp1250", "sk": "cp1250", "hu": "cp1250", "ro": "cp1250",
             "hr": "cp1250", "sl": "cp1250", "tr": "cp1254", "he": "cp1255", "ar": "cp1256",
             "et": "cp1257", "lv": "cp1257", "lt": "cp1257", "vi": "cp1258", "th": "cp874",
             "ja": "cp932", "zh_CN": "cp936", "ko": "cp949", "zh_TW": "cp950"}
    for key in (lang[:5], lang[:2]):
        if key in table:
            return table[key]
    return "cp1252"


ADDIN_GUID = "{AC0714F6-3D04-11D1-AE7D-00A0C90F26F4}"   # the Add-In designer of an add-in project (12.5)

# ------------------------------------------------------------ the code page of a project
# VB6 keeps its files in one ANSI code page. When the code has characters the project's code page has not, the
# IDE offers the code page that has them all and keeps it in the .vbp ([LinBASIC] CodePage=cp1253); the compiler
# reads the files with it, and the program uses it as its ANSI code page on Linux.
CODEPAGE_NAMES = {"cp1252": "Western European", "cp1253": "Greek", "cp1250": "Central European",
                  "cp1251": "Cyrillic", "cp1254": "Turkish", "cp1255": "Hebrew", "cp1256": "Arabic",
                  "cp1257": "Baltic", "cp1258": "Vietnamese", "cp874": "Thai", "cp932": "Japanese",
                  "cp936": "Chinese Simplified", "cp949": "Korean", "cp950": "Chinese Traditional"}
CODEPAGE_ASK = None     # (project, old, new, chars) -> bool: the question to the user (None: a message box)


class CodePageError(OSError):
    """the project was not written: characters its code page has not (shown like other errors of a save)"""


# the questions of opening a project of VB3 / VB4 (phase 43, vb3conv.py): (kind, **kw) -> the answer; None: the
# answers of nobody (continue, OK, no DAO reference); the main window asks them with VB6's dialogs
LOAD_ASK = None


class ProjectLoadCancelled(Exception):
    """the user answered No / Cancel Load to a question of the load (VB6 closes the project)"""


def codepage_label(cp):
    return f"{cp} ({CODEPAGE_NAMES[cp]})" if cp in CODEPAGE_NAMES else cp


def _ask_codepage(project, old, new, chars):
    """the question of a save (or F5 / Make) when the code has characters the code page has not"""
    try:
        from PyQt6.QtWidgets import QApplication, QMessageBox
    except ImportError:
        return True
    app = QApplication.instance()
    if app is None:
        return True
    sample = " ".join(chars[:16]) + (" …" if len(chars) > 16 else "")
    r = QMessageBox.question(
        app.activeWindow(), "LinBASIC Studio",
        f"The code has characters that the code page of the project, {codepage_label(old)}, does not have:\n\n"
        f"{sample}\n\nVB6 keeps the files of a project in one ANSI code page. Use {codepage_label(new)} for "
        f"this project?\n\n(It is kept in the .vbp as [LinBASIC] CodePage={new}. Tools > Options > Environment "
        f"sets the code page of new projects.)",
        QMessageBox.StandardButton.Yes | QMessageBox.StandardButton.No, QMessageBox.StandardButton.Yes)
    return r == QMessageBox.StandardButton.Yes


def _bad_chars(text, cp):
    """the characters of text that the code page cp has not (in their order, once each)"""
    try:
        text.encode(cp, errors="surrogateescape")
        return []
    except UnicodeEncodeError:
        pass
    out = []
    for ch in dict.fromkeys(text):
        try:
            ch.encode(cp, errors="surrogateescape")
        except UnicodeEncodeError:
            out.append(ch)
    return out


class Module:
    """One source file of the project (form, module, class ...)."""

    def __init__(self, project, kind, name, rel, sf=None):
        self.project = project
        self.kind = kind                    # Form, Module, Class ...
        self.name = name
        self.rel = rel                      # as the .vbp has it (Form1.frm, Module1.bas)
        self.sf = sf
        self.dirty = False
        self.editor_text = None             # the text of an open code window (newer than sf.code)
        self.dsx_data = None                # a DataReport its designer changed: the .dsx to write
        self.dhtml_external = None          # a DHTML page kept in a file of its own: (path, bytes) to write

    @property
    def path(self):
        return self.project.resolve(self.rel)

    @property
    def is_form(self):
        return self.kind == "Form"

    @property
    def has_designer(self):
        """a form, a user control, a designer (.dsr): it opens in the designer"""
        return self.kind in ("Form", "UserControl", "PropertyPage", "UserDocument", "Designer") and self.sf is not None and \
            self.sf.root is not None

    @property
    def designer_kind(self):
        """DataEnvironment / DataReport for a .dsr"""
        if self.kind != "Designer":
            return None
        from .dsrmodel import kind_of
        return kind_of(self.sf)

    # ------------------------------------------------------------ Instancing (class modules)
    INSTANCING = {1: "1 - Private", 2: "2 - PublicNotCreatable", 3: "3 - SingleUse", 4: "4 - GlobalSingleUse",
                  5: "5 - MultiUse", 6: "6 - GlobalMultiUse"}

    def _attr_true(self, name, default=False):
        v = self.sf.attribute(name) if self.sf is not None else None
        return default if v is None else str(v).strip().lower() == "true"

    def instancing(self):
        """VB6's Instancing of a class (or user control): from its attributes"""
        if self.sf is None:
            return 1
        if not self._attr_true("VB_Exposed"):
            return 1
        if not self._attr_true("VB_Creatable", True):
            return 2
        multi = True
        for p in self.sf.class_props or []:
            if p.name.lower() == "multiuse":
                multi = p.value not in (0, "0", False)
        glob = self._attr_true("VB_GlobalNameSpace")
        return (6 if glob else 5) if multi else (4 if glob else 3)

    def _set_attr(self, name, value):
        for i, (n, v, raw) in enumerate(self.sf.attributes):
            if n.lower() == name.lower():
                self.sf.attributes[i] = (n, value, f"Attribute {n} = {value}")
                return
        self.sf.attributes.append((name, value, f"Attribute {name} = {value}"))

    def class_prop(self, name, default=0):
        """a number of the header of a class (Persistable, DataBindingBehavior ...)"""
        for p in (self.sf.class_props or []) if self.sf is not None else []:
            if p.name.lower() == name.lower():
                try:
                    return int(str(p.value).strip())
                except ValueError:
                    return default
        return default

    def set_class_prop(self, name, n):
        """a number of the header of a class, with VB6's comment (Persistable = 1  'Persistable)"""
        from .vbprops import ENUMS
        if self.sf is None or self.sf.class_props is None:
            return
        com = dict(ENUMS.get(name.lower(), [])).get(n, "")
        raw = f"  {name} = {n}" + (f"  '{com}" if com else "")
        for i, p in enumerate(self.sf.class_props):
            if p.name.lower() == name.lower():
                if self.class_prop(name) != n:
                    self.sf.class_props[i] = Property(p.name, n, str(n), com, raw=raw)
                    self.dirty = True
                return
        at = next((i + 1 for i, p in enumerate(self.sf.class_props) if p.name.lower() == "multiuse"), 0)
        self.sf.class_props.insert(at, Property(name, n, str(n), com, raw=raw))
        self.dirty = True

    def set_instancing(self, n):
        exposed, creatable = n != 1, n not in (2,)
        if n == 1 and self.kind == "Class":
            creatable = True                    # a private class: VB_Creatable = True, as VB6 writes it
        glob = n in (4, 6)
        self._set_attr("VB_GlobalNameSpace", "True" if glob else "False")
        self._set_attr("VB_Creatable", "True" if creatable else "False")
        self._set_attr("VB_Exposed", "True" if exposed else "False")
        if n == 2 and self.class_prop("Persistable"):
            self.set_class_prop("Persistable", 0)   # (VB6: a PublicNotCreatable class is not Persistable, DEV-24)
        if self.sf.class_props is not None:
            multi = -1 if n in (1, 2, 5, 6) else 0
            for i, p in enumerate(self.sf.class_props):
                if p.name.lower() == "multiuse" and p.value != multi:
                    self.sf.class_props[i] = Property("MultiUse", multi, str(multi), "True" if multi else "False",
                                                      raw=f"  MultiUse = {multi}  '{'True' if multi else 'False'}")
        self.dirty = True

    @property
    def display_kind(self):
        if self.is_form and self.sf is not None and self.sf.root is not None and self.sf.root.type_name == "MDIForm":
            return "MDIForm"
        return self.kind

    def code_offset(self):
        """lines of the file before the code (VERSION, the designer section, Attribute lines)"""
        if self.sf is None:
            return 0
        return len(list(self.sf.lines())) - len(self.sf.code)

    def code_text(self):
        if self.editor_text is not None:
            return self.editor_text
        return "\n".join(self.sf.code) if self.sf is not None else ""

    def set_code(self, text):
        self.editor_text = text

    def sync(self):
        """the editor text into the source file"""
        if self.editor_text is not None and self.sf is not None:
            lines = self.editor_text.replace("\r\n", "\n").split("\n")
            if lines and lines[-1] == "":
                lines.pop()
            self.sf.code = lines

    def save(self, path=None):
        self.sync()
        target = path or self.path
        if self.kind == "Module" and self.sf is not None and self.sf.attribute("VB_Name") is None:
            # (a .bas that was empty or lost its header: VB6 needs its name, and writes CR LF)
            self.sf.attributes.insert(0, ("VB_Name", f'"{self.name}"', f'Attribute VB_Name = "{self.name}"'))
            self.sf.crlf = self.sf.trailing_newline = True
        old_cp = self.project.encoding
        self.project.check_codepage([self])     # (a code page it needs: asked, or CodePageError)
        if FILE_HOOK is not None and not FILE_HOOK("before", self.project, self, target):
            return False                        # (an add-in cancelled it: RequestWriteFile)
        os.makedirs(os.path.dirname(target) or ".", exist_ok=True)
        self.write_form(target, permanent=True)
        _written(target)
        if self.project.encoding != old_cp and self.project.path and path is None:
            self.project.vbp.save(self.project.path)   # the .vbp says the new code page of the file at once
            _written(self.project.path)
            for m in self.project.modules:      # and the other files with letters outside ASCII are written in it
                if m is not self and m.dirty and m.sf is not None and os.path.exists(m.path):
                    m.save()
        self.dirty = False
        if FILE_HOOK is not None:
            FILE_HOOK("after", self.project, self, target)
        self.never_saved = False
        return True

    # ------------------------------------------------------------ the .frx
    def frx_props(self, owners=None):
        """the properties whose data is in the .frx (or will be), in the order of the .frm; owners: a dict
        that gets id(property) -> the type of its control ("VB.Form", "MSComctlLib.ImageList" ...)"""
        out = []

        def items(seq):
            for it in seq:
                if isinstance(it, PropertyBlock):
                    yield from items(it.items)
                elif isinstance(it, Property):
                    yield it

        def walk(c):
            for kind, it in c.order:
                if kind == "c":
                    walk(it)
                else:
                    for p in items([it]):
                        if isinstance(p.value, (FrxRef, FrxData)):
                            out.append(p)
                            if owners is not None:
                                owners[id(p)] = c.cls
        if self.sf is not None and self.sf.root is not None:
            walk(self.sf.root)
        return out

    def frx_store(self, ref):
        """the .frx a reference points to (read once)"""
        from lbvc.project.fsutil import ci_path
        path = ci_path(os.path.join(os.path.dirname(self.path), ref.file))
        cache = self.__dict__.setdefault("_frx", {})
        st = cache.get(path)
        if st is None:
            offs = [p.value.offset for p in self.frx_props() if isinstance(p.value, FrxRef) and p.value.file == ref.file]
            st = cache[path] = FrxStore.load(path, offs, self.sf.encoding) if os.path.exists(path) else None
        return st

    def frx_data(self, prop):
        """FrxData of a property (from the designer, or read from the .frx), or None"""
        v = prop.value
        if isinstance(v, FrxData):
            return v
        if isinstance(v, FrxRef):
            st = self.frx_store(v)
            return st.data_of(prop.name, v) if st is not None else None
        return None

    def frx_value(self, ctl, name):
        """the value of a .frx property for the designer: bytes of a picture, a list, a string"""
        p = ctl.prop(name)
        if p is None:
            return None
        if not isinstance(p.value, (FrxRef, FrxData)):
            return p.value
        d = self.frx_data(p)
        return d.data if d is not None else None

    def sync_ole_blobs(self):
        """the controls that keep their state in an OleObjectBlob of the .frx: their place and size in it too,
        and no _ExtentX / _ExtentY in the .frm (VB6 writes none for them). An MSChart without a blob gets
        one: VB6 cannot load it without it (lbvc/project/chartblob.py). A blob that does not change stays
        as it is (a form VB6 saved is saved byte for byte)."""
        if self.sf is None or self.sf.root is None:
            return
        for c in self.sf.root.walk():
            t = c.type_name
            if t not in ("MSChart", "DBGrid"):
                continue
            ext = [p for p in c.items if isinstance(p, Property) and p.name in ("_ExtentX", "_ExtentY", "_Version")]
            for p in ext:
                c.items.remove(p)
                c.order = [(k, it) for k, it in c.order if it is not p]
            geo = []
            for k, dflt in (("Left", 0), ("Top", 0), ("Width", 4095), ("Height", 3015)):
                try:
                    geo.append(int(float(c.get(k, dflt))))
                except (TypeError, ValueError):
                    geo.append(dflt)
            p = c.prop("OleObjectBlob")
            d = self.frx_data(p) if p is not None else None
            old = bytes(d.data) if d is not None and isinstance(d.data, (bytes, bytearray)) else b""
            if t == "MSChart":
                from lbvc.project.chartblob import set_geometry
                new = set_geometry(old, *geo)
            else:                               # a DBGrid: its blob comes from the designer (oleblob.py)
                import struct
                from lbvc.project import oleblob
                if len(old) < 24 or old[:4] != oleblob.MAGIC or list(struct.unpack_from("<4i", old, 8)) == geo:
                    new = old
                else:
                    try:
                        new = old
                        for k, v in zip(("Left", "Top", "Width", "Height"), geo):
                            new = oleblob.set_prop(new, k, v)
                    except (ValueError, IndexError, KeyError, struct.error):
                        new = old
            if new == old:
                continue
            if p is None:
                from .designer import set_prop
                set_prop(c, "OleObjectBlob", FrxData("raw", new))
            else:
                p.value = FrxData("raw", new)

    def _dhtml_files(self, target, permanent):
        """a DHTML page (Phase 61): HTMLDocument names the .dsx next to the .Dsr written (VB6: <file>.dsx); the page's
        HTML written there when the file is new, and to the SourceFile the designer changed"""
        from . import dhtmlmodel
        from lbvc.designers import dsx_bytes
        pm = dhtmlmodel.PageModel(self.sf)
        dsx = os.path.splitext(os.path.basename(target))[0] + ".dsx"
        if self.dsx_data is None and (not self.path or os.path.abspath(self.path) != os.path.abspath(target)):
            self.dsx_data = dsx_bytes(dhtmlmodel.read_html(self))
        if pm.dsx != dsx:
            pm.dsx = dsx
            pm.apply()
        ext = self.dhtml_external
        src = pm.props["SourceFile"]
        if ext is not None and src:
            rel = not os.path.isabs(src.replace("\\", "/")) and not re.match(r"^[A-Za-z]:", src)
            path = ext[0] if permanent or not rel else os.path.join(os.path.dirname(target), src.replace("\\", "/"))
            if path:
                os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
                with open(path, "wb") as f:
                    f.write(ext[1])

    def _dhtml_source(self):
        from . import dhtmlmodel
        return dhtmlmodel.PageModel(self.sf).props["SourceFile"]

    def write_form(self, target, permanent):
        """the .frm (and its .frx when the designer changed what is in it) at target; permanent:
        the properties keep their new offsets (a save), else they come back (a copy for F5)"""
        if self.kind == "Designer":
            if self.designer_kind == "DHTMLPage":
                self._dhtml_files(target, permanent)
            self.sf.save(target)
            from lbvc.project.fsutil import ci_path
            dsx = ci_path(os.path.splitext(target)[0] + ".dsx")
            if self.designer_kind == "DHTMLPage" and self._dhtml_source():
                # (VB6, VB-TESTS/DEV-61b s3: the page saved in its SourceFile, the .dsx deleted)
                if permanent and os.path.isfile(dsx):
                    try:
                        os.remove(dsx)
                    except OSError:
                        pass
                return
            if self.dsx_data is not None:
                with open(dsx, "wb") as f:
                    f.write(self.dsx_data)
            return
        self.sync_ole_blobs()
        owners = {}
        props = self.frx_props(owners)
        # VB6: Form1.frx, UserControl1.ctx, PropertyPage1.pgx (DEV-9/pp1: PropertyPages = "UserControl1.ctx":0000)
        ext = {"UserControl": ".ctx", "PropertyPage": ".pgx", "UserDocument": ".dox"}.get(self.kind, ".frx")
        frx_name = os.path.splitext(os.path.basename(target))[0] + ext
        need = any(isinstance(p.value, FrxData) or p.value.file.lower() != frx_name.lower() for p in props)
        if not need:
            self.sf.save(target)
            return
        w = FrxWriter(self.sf.encoding)
        old = []
        for p in props:
            d = self.frx_data(p) or FrxData("raw", b"")
            # the pictures of an ActiveX control (ListImages of an ImageList ...) as VB6 writes them: StdPicture
            # with its CLSID; VB6 reads no other form there (DEV-9 AW32)
            owner = owners.get(id(p)) or ""
            off, dollar = w.write(d, ole=not owner.lower().startswith("vb."))
            old.append((p, p.value))
            p.value = FrxRef(frx_name, off, dollar)
        with open(os.path.join(os.path.dirname(target), frx_name), "wb") as f:
            f.write(w.bytes())
        self.sf.save(target)
        if permanent:
            self.__dict__.pop("_frx", None)
        else:
            for p, v in old:
                p.value = v

    def controls(self):
        """[(name, type, is_array)] of a form, the form itself first"""
        if self.sf is None or self.sf.root is None:
            return []
        out, seen = [], set()
        for c in self.sf.root.walk():
            if c is self.sf.root:
                continue
            key = c.name.lower()
            if key in seen:
                continue
            seen.add(key)
            out.append((c.name, c.type_name, c.index is not None))
        return out


class VBProject:
    def __init__(self):
        self.group = None                       # the project group it is in (VBGroup), or None
        self.vbp = None
        self.path = None
        self.modules = []
        self.encoding = default_codepage()
        self.dirty = False

    # ------------------------------------------------------------------ files
    @classmethod
    def open(cls, path, encoding=None):
        from lbvc.project import vb3
        if vb3.is_vb3_mak(path):                # a project of VB3 (phase 43)
            return cls.open_mak(path, encoding)
        from . import vb3conv
        ask = LOAD_ASK or vb3conv._ask_default
        p = cls()
        p.encoding = encoding or p.encoding
        p.path = os.path.abspath(path)
        p.vbp = load_project(p.path, p.encoding)
        if p.vbp.codepage and p.vbp.codepage != p.encoding:   # its own code page ([LinBASIC] CodePage)
            p.encoding = p.vbp.codepage
            p.vbp = load_project(p.path, p.encoding)
        before = [list(e) for e in p.vbp.entries]
        if not vb3conv.vb4_vbp(p.vbp, p.encoding, ask):   # a project of VB4: its keys as VB6 reads them
            raise ProjectLoadCancelled()
        p.dirty = p.vbp.entries != before
        p.load_ext_components()
        all_ok, logs = False, []
        for kind, name, rel in p.vbp.members():
            full = p.vbp.resolve(rel)
            sf = load_source(full, encoding=p.encoding) if os.path.exists(full) else None
            m = Module(p, kind, sf.name if sf is not None and sf.name else name, rel, sf)
            if sf is not None and kind == "Form" and vb3conv.is_old_form(sf):   # a form of VB4 (VERSION 4.00)
                if not all_ok:
                    all_ok = ask("oldform", path=full) == "all"
                lines = vb3conv.upgrade_vb4_form(sf, p.encoding)
                m.dirty = p.dirty = True
                if lines:
                    log = os.path.splitext(full)[0] + ".log"
                    try:
                        with open(log, "wb") as f:
                            f.write(("\r\n".join(lines) + "\r\n").encode(p.encoding, errors="replace"))
                        logs.append(log)
                    except OSError:
                        pass
            p.modules.append(m)
        for log in logs:
            ask("loaderr", path=log)
        return p

    @classmethod
    def open_mak(cls, path, encoding=None):
        """a .MAK of VB3: the questions of VB6, then a project of VB6 under the name of the .MAK (its forms
        converted, not saved yet: Save writes them in the format of VB6, as VB6 does)"""
        from . import vb3conv
        ask = LOAD_ASK or vb3conv._ask_default
        p = cls()
        p.encoding = encoding or p.encoding
        p.path = os.path.abspath(path)
        res = vb3conv.convert_mak(p.path, p.encoding, ask)
        if res is None:
            raise ProjectLoadCancelled()
        text = "\n".join(f"{k}={v}" for k, v in res.vbp_lines) + "\n"
        p.vbp = Project.parse(text, p.path, True, p.encoding)
        p.load_ext_components()
        for kind, name, rel, sf, dirty in res.members:
            if sf is None:
                from lbvc.project.fsutil import ci_path
                full = ci_path(p.vbp.resolve(rel))
                sf = load_source(full, encoding=p.encoding) if os.path.isfile(full) else None
            if sf is not None:
                sf.encoding = p.encoding
            m = Module(p, kind, name, rel, sf)
            m.dirty = dirty
            p.modules.append(m)
        p.dirty = True
        for log, _lines in res.logs:
            ask("loaderr", path=log)
        return p

    @classmethod
    def new(cls, encoding=None, ptype="Exe", name="Project1"):
        """a new project, not saved yet: a Standard EXE with Form1, an ActiveX EXE or DLL with Class1,
        an ActiveX Control with UserControl1 (what VB6's New Project makes)"""
        p = cls()
        p.encoding = encoding or p.encoding
        p.vbp = Project.parse(new_vbp_text(ptype, name), None, True, p.encoding)
        p.vbp.encoding = p.encoding
        first = {"Exe": ("Form", "Form1"), "OleExe": ("Class", "Class1"), "OleDll": ("Class", "Class1"),
                 "Control": ("UserControl", "UserControl1")}[ptype]
        p.add_module(first[0], first[1], add_to_vbp=ptype != "Exe")
        # VB6's new project: the line of its first module right after Type=, before the Reference
        # (DEV-8/me2 Project1.vbp, pp1: Form=Form1.frm / Class=Class1; ... / UserControl=...)
        ents = p.vbp.entries
        i = next((i for i, (k, v) in enumerate(ents) if v is not None and k.strip() == p.modules[0].kind), None)
        if i is not None and i > 1:
            ents.insert(1, ents.pop(i))
        p.dirty = False
        for m in p.modules:                     # untouched: closing it asks nothing (Save As writes it)
            m.dirty = False
        return p

    @property
    def ptype(self):
        """Exe, OleExe, OleDll, Control"""
        t = (self.vbp.type if self.vbp else "Exe") or "Exe"
        return {"exe": "Exe", "oleexe": "OleExe", "oledll": "OleDll", "control": "Control"}.get(t.lower(), t)

    @property
    def is_component(self):
        return self.ptype in ("OleExe", "OleDll", "Control") and not self.is_addin

    @property
    def is_addin(self):
        """an add-in project (phase 12.5): an ActiveX DLL with the Add-In designer (Connect); made as a program"""
        return self.ptype == "OleDll" and self.addin_designer() is not None

    def addin_designer(self):
        for m in self.modules:
            if m.kind == "Designer" and m.sf is not None and m.sf.root is not None and \
                    (m.sf.root.type_name or "").upper() == ADDIN_GUID:
                return m
        return None

    def resolve(self, rel):
        base = os.path.dirname(self.path) if self.path else os.getcwd()
        return os.path.normpath(os.path.join(base, rel.replace("\\", "/")))

    @property
    def name(self):
        return self.vbp.name if self.vbp else "Project1"

    @property
    def startup(self):
        return self.vbp.startup if self.vbp else ""

    @property
    def untitled(self):
        return self.path is None

    def any_dirty(self):
        return self.dirty or any(m.dirty for m in self.modules)

    # ------------------------------------------------------------------ the code page
    def check_codepage(self, modules=None):
        """before the files are written (Save, F5, Make): when the code of modules (default: all) has characters
        the project's code page has not, the code page that has them all is offered (and kept in the .vbp);
        CodePageError when there is none or the user says No (nothing is written then)"""
        mods = [m for m in (self.modules if modules is None else modules) if m.sf is not None]
        texts = []
        for m in mods:
            m.sync()
            texts.append(m.sf.dumps())
        if modules is None and self.vbp is not None:
            texts.append(self.vbp.dumps())      # (its Title, its version texts ...)
        bad = []
        for t in texts:
            bad += [c for c in _bad_chars(t, self.encoding) if c not in bad]
        if not bad:
            return
        every = "".join(texts) + "".join(m.sf.dumps() for m in self.modules if m.sf is not None and m not in mods)
        from . import settings
        pref = [(settings.S["codepage"] if settings.S is not None else "") or "", default_codepage()]
        new = next((cp for cp in dict.fromkeys([c for c in pref if c] + list(CODEPAGE_NAMES))
                    if cp != self.encoding and not _bad_chars(every, cp)), None)
        sample = " ".join(bad[:16])
        if new is None:
            raise CodePageError(f"Not saved: the code has characters that no single ANSI code page has ({sample}); "
                                f"VB6 keeps the files of a project in one code page")
        ask = CODEPAGE_ASK or _ask_codepage
        if not ask(self, self.encoding, new, bad):
            raise CodePageError(f"Not saved: the code has characters that the code page of the project, "
                                f"{codepage_label(self.encoding)}, does not have ({sample})")
        self.set_codepage(new)

    def set_codepage(self, cp):
        """the code page of the project's files from now on: kept in the .vbp ([LinBASIC] CodePage); the files
        with letters outside ASCII are to be written again in it"""
        self.encoding = cp
        self.vbp.encoding = cp
        self.vbp.section_set("LinBASIC", "CodePage", cp)
        self.dirty = True
        for m in self.modules:
            if m.sf is not None:
                m.sf.encoding = cp
                if any(ord(c) > 127 for c in m.sf.dumps()):
                    m.dirty = True

    def save(self, path=None):
        self.check_codepage()                   # (before anything is written)
        if self.path is None:
            self.never_saved = True             # (the add-ins: DoGetNewFileName for the .vbp)
        if path:
            old_dir = os.path.dirname(self.path) if self.path else None
            self.path = os.path.abspath(path)
            self.vbp.path = self.path
            if old_dir and old_dir != os.path.dirname(self.path):
                for m in self.modules:          # the .frx files go along
                    self._copy_frx(m, old_dir, os.path.dirname(self.path))
                self._copy_res(old_dir, os.path.dirname(self.path))
        for m in self.modules:
            if m.dirty or not os.path.exists(m.path):
                m.save()
        if FILE_HOOK is not None and not FILE_HOOK("before", self, None, self.path):
            return
        self.vbp.save(self.path)
        _written(self.path)
        self.dirty = False
        if FILE_HOOK is not None:
            FILE_HOOK("after", self, None, self.path)
        self.never_saved = False

    def _copy_res(self, old_dir, new_dir):
        """the resource file of the project (ResFile32=, for LoadResString ...) goes along"""
        from lbvc.project.fsutil import ci_path
        res = (self.vbp.get("ResFile32") or "").strip('"').replace("\\", "/")
        if not res or os.path.isabs(res) or re.match(r"^[A-Za-z]:", res):
            return
        src = ci_path(os.path.join(old_dir, res))
        dst = os.path.join(new_dir, res)
        if os.path.isfile(src) and os.path.abspath(src) != os.path.abspath(dst):
            os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
            shutil.copyfile(src, dst)

    def _copy_frx(self, m, old_dir, new_dir):
        """the .frx of a module goes along, under the names its .frm uses ("BUTTON.frx")"""
        from lbvc.project.fsutil import ci_path
        rel_dir = os.path.dirname(m.rel.replace("\\", "/"))
        base = os.path.splitext(m.rel.replace("\\", "/"))[0]
        names = {base + ext for ext in (".frx", ".ctx", ".pgx", ".dsx")}
        for p in m.frx_props():
            if isinstance(p.value, FrxRef):
                names.add(os.path.join(rel_dir, p.value.file))
        for name in names:
            src = ci_path(os.path.join(old_dir, name))
            if os.path.exists(src):
                dst = os.path.join(new_dir, name)
                os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
                if os.path.abspath(src) != os.path.abspath(dst):
                    shutil.copyfile(src, dst)

    def write_copy(self, folder):
        """the project as it is in the editors (not saved yet) into folder: what F5 compiles"""
        self.check_codepage()                   # (the copy is written in the project's code page too)
        os.makedirs(folder, exist_ok=True)
        src_dir = os.path.dirname(self.path) if self.path else None
        for m in self.modules:
            m.sync()
            target = os.path.join(folder, m.rel.replace("\\", "/"))
            os.makedirs(os.path.dirname(target), exist_ok=True)
            if src_dir:
                self._copy_frx(m, src_dir, folder)
            m.write_form(target, permanent=False)
        if src_dir:
            self._copy_res(src_dir, folder)
        doc = self.vbp
        data = getattr(self, "res_unsaved", None)
        if data is not None:                    # the resource file as it is in the Resource Editor (not saved)
            import copy
            from . import projprops as P
            rel = (doc.get("ResFile32") or "").strip('"').replace("\\", "/")
            if not rel or os.path.isabs(rel) or re.match(r"^[A-Za-z]:", rel) or rel.startswith(".."):
                rel = os.path.basename(rel) or self.name + ".RES"
            target = os.path.join(folder, rel)
            os.makedirs(os.path.dirname(target) or ".", exist_ok=True)
            with open(target, "wb") as f:
                f.write(data)
            doc = copy.deepcopy(self.vbp)
            P.put(doc, "ResFile32", rel.replace("/", "\\"), quote=True)
        vbp = os.path.join(folder, os.path.basename(self.path) if self.path else self.name + ".vbp")
        with open(vbp, "wb") as f:
            f.write(doc.dumps().encode(self.encoding, errors="surrogateescape"))
        return vbp

    # ---------------------------------------------------------------- members
    def mdi_form(self):
        """the MDI form of the project (VB6: one at most; Project > Add MDI Form is grey then)"""
        return next((m for m in self.modules if m.display_kind == "MDIForm"), None)

    def unique_name(self, base):
        names = {m.name.lower() for m in self.modules}
        i = 1
        while f"{base}{i}".lower() in names:
            i += 1
        return f"{base}{i}"

    def add_designer(self, kind, name=None):
        """Project > Add Data Environment / Add Data Report: a .dsr as VB6's templates make it, and the
        references it needs"""
        from . import dsrmodel
        name = name or self.unique_name(kind)
        text = dsrmodel.new_dataenv_text(name) if kind == "DataEnvironment" else dsrmodel.new_report_text(name)
        sf = parse_source(text.replace("\n", "\r\n"), None, "Designer", True, self.encoding)
        m = Module(self, "Designer", name, name + ".Dsr", sf)
        m.dirty = True
        self.modules.append(m)
        self._vbp_add(m)
        self.add_references(dsrmodel.REFERENCES[kind])
        self.dirty = True
        return m

    def add_references(self, lines):
        """Reference= lines the project does not have yet (by their GUID), after its last one"""
        entries = self.vbp.entries
        have = {(v or "").split("#")[0].strip().lower() for k, v in entries if v is not None and k.strip() == "Reference"}
        for line in lines:
            if line.split("#")[0].lower() in have:
                continue
            last = max([i for i, (k, v) in enumerate(entries) if v is not None and k.strip() == "Reference"] or [-1])
            entries.insert(last + 1, ["Reference", line])
            self.dirty = True

    def add_userconnection(self, name=None):
        """Project > More ActiveX Designers > Microsoft UserConnection: a .dsr as VB6 makes it, the run mode of the
        designer referenced before it and RDO 2.0 after it (VB6 oracle DEV-31 d1/UC1.vbp)"""
        from . import connmodel
        name = name or self.unique_name("UserConnection")
        text = connmodel.new_uc_text(name)
        sf = parse_source(text.replace("\n", "\r\n"), None, "Designer", True, self.encoding)
        m = Module(self, "Designer", name, name + ".Dsr", sf)
        m.dirty = True
        self.modules.append(m)
        self.add_references([connmodel.REF_RUNMODE])
        self._vbp_add(m)
        entries = self.vbp.entries
        have = {(v or "").split("#")[0].strip().lower() for k, v in entries if v is not None and k.strip() == "Reference"}
        if connmodel.REF_RDO.split("#")[0].lower() not in have:
            at = next((i for i, (k, v) in enumerate(entries) if v is not None and k.strip() == "Designer"
                       and v.strip().lower() == m.rel.lower()), len(entries) - 1)
            entries.insert(at + 1, ["Reference", connmodel.REF_RDO])
        self.dirty = True
        return m

    def add_webclass(self, name=None):
        """Project > Add WebClass (Phase 57): a .Dsr as VB6 makes it (its Start writes a page; DEV-57 snap/fresh),
        the WebClass library referenced before it and ASP's after it, as in VB6's IIS Application"""
        from . import wcmodel
        name = name or self.unique_name("WebClass")
        text = wcmodel.new_webclass_text(name, new_interfaces=any(
            m.designer_kind == "WebClass" for m in self.modules if m.kind == "Designer"))
        sf = parse_source(text.replace("\n", "\r\n"), None, "Designer", True, self.encoding)
        m = Module(self, "Designer", name, name + ".Dsr", sf)
        m.dirty = True
        self.modules.append(m)
        self.add_references([wcmodel.REF_WCLIB])
        self._vbp_add(m)
        entries = self.vbp.entries
        have = {(v or "").split("#")[0].strip().lower() for k, v in entries if v is not None and k.strip() == "Reference"}
        if wcmodel.REF_ASP.split("#")[0].lower() not in have:   # (after the Designer= line: DEV-57 snap/fresh)
            at = next((i for i, (k, v) in enumerate(entries) if v is not None and k.strip() == "Designer"
                       and v.strip().lower() == m.rel.lower()), len(entries) - 1)
            entries.insert(at + 1, ["Reference", wcmodel.REF_ASP])
        self.dirty = True
        return m

    def add_dhtml_page(self, name=None):
        """Project > Add DHTML Page (Phase 61, an ActiveX DLL): a .Dsr as VB6 makes it and the .dsx of a new page
        (VB-TESTS/DEV-61 a1), MSHTML and the designer's library referenced"""
        from . import dhtmlmodel
        from lbvc.designers import dsx_bytes
        name = name or self.unique_name("DHTMLPage")
        text = dhtmlmodel.new_page_text(name)
        sf = parse_source(text.replace("\n", "\r\n"), None, "Designer", True, self.encoding)
        m = Module(self, "Designer", name, name + ".Dsr", sf)
        m.dsx_data = dsx_bytes(dhtmlmodel.NEW_HTML)
        m.dirty = True
        m.never_saved = True
        self.modules.append(m)
        self.add_references(dhtmlmodel.REFERENCES)
        self._vbp_add(m)
        self.dirty = True
        return m

    def add_module(self, kind, name=None, add_to_vbp=True):
        if kind == "DHTMLPage":
            return self.add_dhtml_page(name)
        if kind in ("DataEnvironment", "DataReport"):
            return self.add_designer(kind, name)
        if kind == "UserConnection":
            return self.add_userconnection(name)
        if kind == "WebClass":
            return self.add_webclass(name)
        template = kind
        if kind == "MDIForm":                   # an MDI form is a form (Form= in the .vbp, .frm)
            kind = "Form"
        base = {"Form": "Form", "MDIForm": "MDIForm", "Module": "Module", "Class": "Class",
                "UserControl": "UserControl", "PropertyPage": "PropertyPage", "UserDocument": "UserDocument"}[template]
        name = name or self.unique_name(base)
        ext = {"Form": ".frm", "Module": ".bas", "Class": ".cls", "UserControl": ".ctl", "PropertyPage": ".pag",
               "UserDocument": ".dob"}[kind]
        text = {"Form": NEW_FORM, "MDIForm": NEW_MDIFORM, "Module": NEW_MODULE, "Class": NEW_CLASS,
                "UserControl": NEW_UCTL, "PropertyPage": NEW_PAG, "UserDocument": NEW_UDOC}[template].replace("{name}", name)
        # ActiveX projects: their classes are MultiUse, their user controls public (VB6's defaults)
        exposed = (kind == "Class" and self.ptype in ("OleExe", "OleDll")) or \
            (kind in ("UserControl", "PropertyPage") and self.ptype == "Control")
        text = text.replace("{exposed}", "True" if exposed else "False")
        sf = parse_source(text.replace("\n", "\r\n"), None, kind, True, self.encoding)
        sf.encoding = self.encoding
        m = Module(self, kind, name, name + ext, sf)
        m.dirty = True
        m.never_saved = True                    # (the add-ins: DoGetNewFileName when it is written first)
        self.modules.append(m)
        self._vbp_add(m)
        if kind == "Form" and not (self.vbp.get("Startup") or "").strip('"'):
            self.vbp.set("Startup", name, quote=True)
        self.dirty = True
        return m

    # ------------------------------------------------------------------ templates (phase 25)
    def add_from_template(self, path, kind):
        """Project > Add Form ... > a template: its module under its own name (frmAbout, then frmAbout1 ..., as VB6:
        oracle DEV-25), not saved yet; the data of its .frx in memory; the controls of COM it has (its Object lines)
        into the project"""
        mk = "Form" if kind == "MDIForm" else kind
        sf = load_source(path, encoding=self.encoding)
        base = sf.name or os.path.splitext(os.path.basename(path))[0]
        names = {m.name.lower() for m in self.modules}
        name = base
        i = 0
        while name.lower() in names:
            i += 1
            name = f"{base}{i}"
        holder = Module(self, mk, base, os.path.abspath(path), sf)   # (its .frx next to the template)
        for p in holder.frx_props():
            if isinstance(p.value, FrxRef):
                d = holder.frx_data(p)
                p.value = d if d is not None else FrxData("raw", b"")
        sf.encoding = self.encoding
        if name != base:
            sf.attributes = [(n, f'"{name}"', f'Attribute VB_Name = "{name}"') if n == "VB_Name" else (n, v, raw)
                             for n, v, raw in sf.attributes]
            if sf.root is not None:
                sf.root.name = name
                sf.root.raw_begin = None
        ext = {"Form": ".frm", "Module": ".bas", "Class": ".cls", "UserControl": ".ctl", "PropertyPage": ".pag",
               "UserDocument": ".dob"}[mk]
        m = Module(self, mk, name, name + ext, sf)
        m.dirty = True
        m.never_saved = True
        self.modules.append(m)
        self._vbp_add(m)
        import re as _re
        have = {(v or "").split("#")[0].strip().lower() for k, v in self.vbp.entries
                if v is not None and k.strip() == "Object"}
        for o in list(getattr(sf, "objects", []) or []):
            mo = _re.match(r'\s*Object\s*=\s*"(\{[^}]+\})#([^"]*)"\s*;\s*"([^"]+)"', o)
            if mo and mo.group(1).lower() not in have:
                entries = self.vbp.entries
                last = max([j for j, (k, v) in enumerate(entries) if v is not None and k.strip() in ("Reference",
                                                                                                    "Object")] or [0])
                entries.insert(last + 1, ["Object", f"{mo.group(1)}#{mo.group(2)}; {mo.group(3)}"])
                have.add(mo.group(1).lower())
        if mk == "Form" and not (self.vbp.get("Startup") or "").strip('"'):
            self.vbp.set("Startup", name, quote=True)
        m.made_private = False
        if mk in ("Class", "UserControl") and self.ptype not in ("OleExe", "OleDll", "Control") \
                and m.instancing() != 1:
            m.set_instancing(1)                 # VB6 (DEV-25 p25-c4, p25-c7): "'X' can not be public in this type of
            m.made_private = True               # project.  The item has been changed to private."
        self.dirty = True
        return m

    @classmethod
    def from_template(cls, path, encoding=None):
        """File > New Project > a template (.vbp of Projects): a new project from it, not saved yet (Save asks
        where), its modules and the data of their .frx / .dsx in memory"""
        p = cls.open(path, encoding)
        for m in p.modules:
            # (a DHTML page's HTMLDocument names its .dsx, read below - Phase 61)
            for q in (m.frx_props() if m.designer_kind != "DHTMLPage" else []):
                if isinstance(q.value, FrxRef):
                    d = m.frx_data(q)
                    q.value = d if d is not None else FrxData("raw", b"")
            if m.kind == "Designer":
                dsx = os.path.splitext(m.path)[0] + ".dsx"
                if os.path.exists(dsx):
                    with open(dsx, "rb") as f:
                        m.dsx_data = f.read()
            m.never_saved = True
            m.dirty = False
        p.path = None
        p.vbp.path = None
        p.template_path = path                  # (the add-ins: ItemRenamed "" as for a project opened from a file)
        p.never_saved = True
        p.dirty = False
        return p

    # ------------------------------------------------------------------ components (.ocx)
    def load_ext_components(self):
        """the .ocx of COM of the Object= lines (ocxlib.ext_lib: their type libraries), before the forms are read"""
        from . import ocxlib
        try:
            from .references import ide_folders
            folders = ide_folders()
        except Exception:                       # noqa: BLE001 - no settings (tests): config.json
            folders = None
        ocxlib.set_search(self.path, folders)
        for k, v in self.vbp.entries if self.vbp else []:
            if v is not None and k.strip() == "Object":
                ocxlib.ext_of_object_line(v)

    def components(self):
        """the keys of the control libraries of the project (Object= lines it has and LinBASIC knows)"""
        from .ocxlib import ext_of_object_line as lib_of_object_line
        out = []
        for k, v in self.vbp.entries if self.vbp else []:
            if v is not None and k.strip() == "Object":
                lib = lib_of_object_line(v)
                if lib is not None and lib.key not in out:
                    out.append(lib.key)
        return out

    def used_components(self):
        """the libraries whose controls are on some form"""
        from .ocxlib import control_of
        used = set()
        for m in self.modules:
            if m.sf is None or m.sf.root is None:
                continue
            for c in m.sf.root.walk():
                lc = control_of(c.cls)
                if lc:
                    used.add(lc[0].key)
        return used

    def set_components(self, keys):
        """the Object= lines of the project for these libraries (others it has stay)"""
        from .ocxlib import ext_of_object_line as lib_of_object_line, LIB_BY_KEY
        keys = list(keys)
        entries, have = [], set()
        for k, v in self.vbp.entries:
            if v is not None and k.strip() == "Object":
                lib = lib_of_object_line(v)
                if lib is not None:
                    if lib.key not in keys:
                        continue
                    have.add(lib.key)
            entries.append([k, v])
        last = -1
        for i, (k, v) in enumerate(entries):
            if v is not None and k.strip() in ("Reference", "Object"):
                last = i
        for key in keys:
            if key not in have:
                lib = LIB_BY_KEY[key.lower()]
                last += 1
                entries.insert(last, ["Object", lib.vbp_line])
        if entries != self.vbp.entries:
            self.vbp.entries = entries
            self.dirty = True

    def _vbp_add(self, m):
        entries = self.vbp.entries
        if any(k.strip() == m.kind and v is not None and m.rel.lower() in v.lower() for k, v in entries):
            return
        value = m.rel if m.kind in ("Form", "UserControl", "PropertyPage", "UserDocument", "Designer") else f"{m.name}; {m.rel}"
        # after the last member line, as VB6 writes them (and after a RelatedDoc: VB-TESTS/DEV-60 gc1, Phase 60)
        last = -1
        for i, (k, v) in enumerate(entries):
            if v is not None and k.strip() in ("Reference", "Object", "Form", "Module", "Class", "UserControl",
                                                "PropertyPage", "UserDocument", "Designer", "RelatedDoc"):
                last = i
        entries.insert(last + 1, [m.kind, value])

    def remove_module(self, m):
        self.modules.remove(m)
        self.vbp.entries = [[k, v] for k, v in self.vbp.entries
                            if not (v is not None and k.strip() == m.kind and
                                    (v.strip() == m.rel or v.split(";")[-1].strip() == m.rel))]
        if (self.vbp.get("Startup") or "").strip('"').lower() == m.name.lower():
            self.vbp.set("Startup", "Sub Main", quote=True)
        self.dirty = True

    def module(self, name):
        for m in self.modules:
            if m.name.lower() == name.lower():
                return m
        return None

    def module_by_path(self, path):
        rp = os.path.realpath(path)
        for m in self.modules:
            if os.path.realpath(m.path) == rp:
                return m
        return None


# procedures of a module: Sub / Function / Property, for the Procedure box of the code window
PROC_RE = re.compile(r"^\s*(?:(?:Public|Private|Friend|Static)\s+)*(Sub|Function|Property\s+(?:Get|Let|Set))\s+([A-Za-z_][A-Za-z0-9_]*)",
                     re.IGNORECASE)


def procedures(text):
    """[(name, kind, line)] in the order of the text"""
    out = []
    for i, line in enumerate(text.split("\n")):
        m = PROC_RE.match(line)
        if m:
            out.append((m.group(2), " ".join(m.group(1).split()).title(), i))
    return out


NEW_VBP = """Type=Exe
Reference=*\\G{00020430-0000-0000-C000-000000000046}#2.0#0#C:\\Windows\\system32\\stdole2.tlb#OLE Automation
Startup="Form1"
Command32=""
Name="Project1"
HelpContextID="0"
CompatibleMode="0"
MajorVer=1
MinorVer=0
RevisionVer=0
AutoIncrementVer=0
ServerSupportFiles=0
CompilationType=0
OptimizationType=0
FavorPentiumPro(tm)=0
CodeViewDebugInfo=0
NoAliasing=0
BoundsCheck=0
OverflowCheck=0
FlPointCheck=0
FDIVCheck=0
UnroundedFP=0
StartMode=0
Unattended=0
Retained=0
ThreadPerObject=0
MaxNumberOfThreads=1
"""

# a new form as VB6 writes it on Windows 7 (DEV-8/me2 Form1.frm): 4800 x 3600 outside, the frame of Windows 7
NEW_FORM = """VERSION 5.00
Begin VB.Form {name} 
   Caption         =   "{name}"
   ClientHeight    =   3030
   ClientLeft      =   120
   ClientTop       =   450
   ClientWidth     =   4560
   LinkTopic       =   "{name}"
   ScaleHeight     =   3030
   ScaleWidth      =   4560
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
"""

# Project > Add MDI Form, as VB6 writes it (DEV-8/me2 MDIForm1.frm): AppWorkspace, no ScaleWidth / ScaleHeight
NEW_MDIFORM = """VERSION 5.00
Begin VB.MDIForm {name} 
   BackColor       =   &H8000000C&
   Caption         =   "{name}"
   ClientHeight    =   3030
   ClientLeft      =   120
   ClientTop       =   450
   ClientWidth     =   4560
   LinkTopic       =   "{name}"
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
"""

NEW_MODULE = """Attribute VB_Name = "{name}"
"""

NEW_CLASS = """VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = {exposed}
"""

NEW_UCTL = """VERSION 5.00
Begin VB.UserControl {name} 
   ClientHeight    =   3600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   4800
   ScaleHeight     =   3600
   ScaleWidth      =   4800
End
Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = {exposed}
"""

# a user document (Phase 56): what VB6's Project > Add User Document saves (its template ActvDoc1.dob as VB6 saves it:
# VB-TESTS/DEV-56 mw/after, the ActXDoc sample)
NEW_UDOC = """VERSION 5.00
Begin VB.UserDocument {name} 
   ClientHeight    =   3600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   4800
   HScrollSmallChange=   225
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   VScrollSmallChange=   225
End
Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
"""

NEW_PAG = """VERSION 5.00
Begin VB.PropertyPage {name} 
   Caption         =   "{name}"
   ClientHeight    =   3600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   4800
   PaletteMode     =   0  'Halftone
   ScaleHeight     =   3600
   ScaleWidth      =   4800
End
Attribute VB_Name = "{name}"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = {exposed}
"""

PROJECT_TYPES = [("Exe", "Standard EXE"), ("OleExe", "ActiveX EXE"), ("OleDll", "ActiveX DLL"),
                 ("Control", "ActiveX Control")]
# (ActiveX Document Dll / Exe: the templates of Projects, as VB6's New Project has them - Phase 56)


def new_vbp_text(ptype, name="Project1"):
    """the .vbp VB6 writes for a new project of this type (its member lines come with the modules)"""
    lines = NEW_VBP.replace('Name="Project1"', f'Name="{name}"').split("\n")
    lines[0] = f"Type={ptype}"
    if ptype != "Exe":
        lines = [l for l in lines if not l.startswith("Startup=")]
        lines.insert(2, 'Startup="(None)"')
        lines = [('CompatibleMode="1"' if l.startswith("CompatibleMode=") else
                  "StartMode=1" if l.startswith("StartMode=") else l) for l in lines]   # DEV-8/pp1: ax1, dll1, ocx1
    if ptype in ("OleDll", "Control"):
        lines.insert(len(lines) - 1, "ThreadingModel=1")
    return "\n".join(lines)


# ---------------------------------------------------------------- File > New Project > Addin (phase 12.5)
# an add-in project as VB6's template makes it (oracles 12.5): MyAddIn, the form frmAddIn ("My Add In", OK / Cancel)
# and the designer Connect; the code is our own, doing what the template does: a command "My AddIn" at the end of
# the Add-Ins menu that shows the form, the form shown again on the next start when it was open
ADDIN_REFERENCES = [
    r"*\G{EF404E00-EDA6-101A-8DAF-00DD010F7EBB}#5.3#0#VB6EXT.OLB#Microsoft Visual Basic 6.0 Extensibility",
    r"*\G{2DF8D04C-5BFA-101B-BDE5-00AA0044DE52}#2.0#0#MSO97RT.DLL#Microsoft Office 8.0 Object Library",
    r"*\G{AC0714F2-3D04-11D1-AE7D-00A0C90F26F4}#1.0#0#MSADDNDR.TLB#Add-In Designer/Instance Control Library",
]

ADDIN_FORM = """VERSION 5.00
Begin VB.Form frmAddIn
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "My Add In"
   ClientHeight    =   3195
   ClientLeft      =   2175
   ClientTop       =   1935
   ClientWidth     =   6030
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   3195
   ScaleWidth      =   6030
   ShowInTaskbar   =   0   'False
   StartUpPosition =   2  'CenterScreen
   Begin VB.CommandButton CancelButton
      Caption         =   "Cancel"
      Height          =   375
      Left            =   4680
      TabIndex        =   1
      Top             =   600
      Width           =   1215
   End
   Begin VB.CommandButton OKButton
      Caption         =   "OK"
      Height          =   375
      Left            =   4680
      TabIndex        =   0
      Top             =   120
      Width           =   1215
   End
End
Attribute VB_Name = "frmAddIn"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Public VBInstance As VBIDE.VBE
Public Connect As Connect

Option Explicit

Private Sub CancelButton_Click()
    Connect.Hide
End Sub

Private Sub OKButton_Click()
    MsgBox "AddIn operation on: " & VBInstance.FullName
End Sub
"""

ADDIN_CONNECT = """VERSION 5.00
Begin {AC0714F6-3D04-11D1-AE7D-00A0C90F26F4} Connect
   ClientHeight    =   9945
   ClientLeft      =   1740
   ClientTop       =   1545
   ClientWidth     =   6585
   _ExtentX        =   11615
   _ExtentY        =   17542
   _Version        =   393216
   Description     =   "Add-In Project Template"
   DisplayName     =   "My Add-In"
   AppName         =   "Visual Basic"
   AppVer          =   "Visual Basic 98 (ver 6.0)"
   LoadName        =   "Command Line / Startup"
   LoadBehavior    =   5
   RegLocation     =   "HKEY_CURRENT_USER\\Software\\Microsoft\\Visual Basic\\6.0"
   CmdLineSupport  =   -1  'True
End
Attribute VB_Name = "Connect"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit

Public FormDisplayed          As Boolean
Public VBInstance             As VBIDE.VBE
Dim mcbMenuCommandBar         As Office.CommandBarControl
Dim mfrmAddIn                 As New frmAddIn
Public WithEvents MenuHandler As CommandBarEvents          ' the Click of the command of the add-in

Sub Hide()
    On Error Resume Next
    FormDisplayed = False
    mfrmAddIn.Hide
End Sub

Sub Show()
    On Error Resume Next
    If mfrmAddIn Is Nothing Then
        Set mfrmAddIn = New frmAddIn
    End If
    Set mfrmAddIn.VBInstance = VBInstance
    Set mfrmAddIn.Connect = Me
    FormDisplayed = True
    mfrmAddIn.Show
End Sub

'------------------------------------------------------
' the IDE loads the add-in
'------------------------------------------------------
Private Sub AddinInstance_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    On Error GoTo error_handler
    ' the IDE, for the whole time the add-in is loaded
    Set VBInstance = Application
    If ConnectMode = ext_cm_External Then
        ' started from outside (a toolbar of wizards): the form at once
        Me.Show
    Else
        Set mcbMenuCommandBar = AddToAddInCommandBar("My AddIn")
        ' its clicks come to MenuHandler_Click
        Set Me.MenuHandler = VBInstance.Events.CommandBarEvents(mcbMenuCommandBar)
    End If
    If ConnectMode = ext_cm_AfterStartup Then
        If GetSetting(App.Title, "Settings", "DisplayOnConnect", "0") = "1" Then
            ' the form was open when the add-in was unloaded
            Me.Show
        End If
    End If
    Exit Sub
error_handler:
    MsgBox Err.Description
End Sub

'------------------------------------------------------
' the IDE unloads the add-in
'------------------------------------------------------
Private Sub AddinInstance_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    On Error Resume Next
    ' its command goes from the menu
    mcbMenuCommandBar.Delete
    ' remember whether the form was open
    If FormDisplayed Then
        SaveSetting App.Title, "Settings", "DisplayOnConnect", "1"
        FormDisplayed = False
    Else
        SaveSetting App.Title, "Settings", "DisplayOnConnect", "0"
    End If
    Unload mfrmAddIn
    Set mfrmAddIn = Nothing
End Sub

Private Sub IDTExtensibility_OnStartupComplete(custom() As Variant)
    If GetSetting(App.Title, "Settings", "DisplayOnConnect", "0") = "1" Then
        Me.Show
    End If
End Sub

' a click on the command of the add-in in the IDE
Private Sub MenuHandler_Click(ByVal CommandBarControl As Object, handled As Boolean, CancelDefault As Boolean)
    Me.Show
End Sub

Function AddToAddInCommandBar(sCaption As String) As Office.CommandBarControl
    Dim cbMenuCommandBar As Office.CommandBarControl
    Dim cbMenu As Object
    On Error GoTo AddToAddInCommandBarErr
    ' the Add-Ins menu of the IDE
    Set cbMenu = VBInstance.CommandBars("Add-Ins")
    If cbMenu Is Nothing Then
        Exit Function
    End If
    ' a command at its end, with the caption
    Set cbMenuCommandBar = cbMenu.Controls.Add(1)
    cbMenuCommandBar.Caption = sCaption
    Set AddToAddInCommandBar = cbMenuCommandBar
    Exit Function
AddToAddInCommandBarErr:
End Function
"""


def new_addin_project(encoding=None):
    """File > New Project > Addin: MyAddIn with frmAddIn and Connect, the references of an add-in"""
    p = VBProject()
    p.encoding = encoding or p.encoding
    text = new_vbp_text("OleDll", "MyAddIn").replace('Description="', 'Description="')
    p.vbp = Project.parse(text, None, True, p.encoding)
    p.vbp.encoding = p.encoding
    p.vbp.set("Description", "Sample AddIn Project", quote=True)
    p.add_references(ADDIN_REFERENCES)
    for kind, name, rel, body in (("Form", "frmAddIn", "frmAddIn.frm", ADDIN_FORM),
                                  ("Designer", "Connect", "Connect.Dsr", ADDIN_CONNECT)):
        sf = parse_source(body.replace("\n", "\r\n"), None, kind, True, p.encoding)
        sf.encoding = p.encoding
        m = Module(p, kind, name, rel, sf)
        p.modules.append(m)
        p._vbp_add(m)
    p.dirty = False
    for m in p.modules:
        m.dirty = False
    return p


class VBGroup:
    """a project group (.vbg): projects edited and run together; the startup project runs on F5,
    the others are its components (ActiveX DLL / EXE / Control)"""

    def __init__(self):
        self.path = None
        self.projects = []
        self.startup = None
        self.dirty = False

    @property
    def name(self):
        return os.path.splitext(os.path.basename(self.path))[0] if self.path else "Group1"

    @property
    def untitled(self):
        return self.path is None

    @classmethod
    def open(cls, path, encoding=None):
        """VBGROUP 5.0, StartupProject=..., Project=... (paths relative to the .vbg)"""
        g = cls()
        g.path = os.path.abspath(path)
        with open(g.path, "rb") as f:
            text = f.read().decode(encoding or default_codepage(), errors="replace")
        from lbvc.project.fsutil import ci_path
        for line in text.splitlines():
            key, sep, val = line.partition("=")
            if not sep or key.strip() not in ("StartupProject", "Project"):
                continue
            p = VBProject.open(ci_path(os.path.join(os.path.dirname(g.path), val.strip().replace("\\", "/"))), encoding)
            g.add(p)
            if key.strip() == "StartupProject":
                g.startup = p
        if g.startup is None and g.projects:
            g.startup = g.projects[0]
        g.dirty = False
        return g

    def add(self, p):
        p.group = self
        self.projects.append(p)
        if self.startup is None and p.ptype in ("Exe", "OleExe"):
            self.startup = p
        self.dirty = True

    def remove(self, p):
        self.projects.remove(p)
        p.group = None
        if self.startup is p:
            self.startup = next((q for q in self.projects if q.ptype in ("Exe", "OleExe")),
                                self.projects[0] if self.projects else None)
        self.dirty = True

    def any_dirty(self):
        return self.dirty or any(p.any_dirty() for p in self.projects)

    def _rel(self, p):
        return os.path.relpath(p.path, os.path.dirname(self.path)).replace("/", "\\")

    def save(self, path=None):
        """the .vbg (the projects save themselves): the startup project as StartupProject="""
        if path:
            self.path = os.path.abspath(path)
        lines = ["VBGROUP 5.0"]
        for p in self.projects:
            lines.append(f"{'StartupProject' if p is self.startup else 'Project'}={self._rel(p)}")
        enc = self.startup.encoding if self.startup is not None else default_codepage()
        with open(self.path, "wb") as f:
            f.write(("\r\n".join(lines) + "\r\n").encode(enc, errors="replace"))
        _written(self.path)
        self.dirty = False

    def write_copy(self, folder, project):
        """every project as it is in the editors into folder, in the same places relative to each other
        (the references *\\A..\\Lib\\Lib.vbp of the startup project find its components); the .vbp of project"""
        saved = [p for p in self.projects if p.path]
        base = os.path.commonpath([os.path.dirname(p.path) for p in saved]) if saved else folder
        out = None
        for p in self.projects:
            sub = os.path.relpath(os.path.dirname(p.path), base) if p.path else p.name
            vbp = p.write_copy(os.path.normpath(os.path.join(folder, sub)))
            if p is project:
                out = vbp
        return out

    def references(self, p):
        """the projects of the group that p refers to (Reference=*\\A / Object=*\\A of its .vbp)"""
        out = []
        for k, v in p.vbp.entries:
            if v is None or k.strip() not in ("Reference", "Object") or not v.strip().startswith("*\\A"):
                continue
            target = os.path.normpath(p.resolve(v.strip()[3:]))
            for q in self.projects:
                if q.path and os.path.normcase(os.path.normpath(q.path)) == os.path.normcase(target):
                    out.append(q)
        return out

    def set_reference(self, p, q, on):
        """Project > References: p refers to the project q of the group (or not any more)"""
        rel = os.path.relpath(q.path, os.path.dirname(p.path)).replace("/", "\\")
        line = "*\\A" + rel
        entries = [e for e in p.vbp.entries
                   if not (e[1] is not None and e[0].strip() == "Reference" and e[1].strip().lower() == line.lower())]
        if on:
            last = max([i for i, (k, v) in enumerate(entries) if v is not None and k.strip() == "Reference"] or [0])
            entries.insert(last + 1, ["Reference", line])
        if entries != p.vbp.entries:
            p.vbp.entries = entries
            p.dirty = True
