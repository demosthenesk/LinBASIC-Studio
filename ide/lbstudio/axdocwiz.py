"""Add-Ins > ActiveX Document Migration Wizard... (Phase 56): the VB 6 ActiveX Document Migration Wizard - the forms
of a project made user documents (.dob), the project an ActiveX DLL or EXE - when the add-in is loaded (Add-In
Manager: "VB 6 ActiveX Doc Migration Wizard"; VB6 oracle VB-TESTS/DEV-56 mw, mw2).

The pages of VB6's: Introduction (Skip this screen in the future), Form Selection (the forms with check boxes),
Options (Comment out invalid code?, Remove original forms after conversion?, and for a Standard EXE "Your Project
Type is invalid": Convert to an ActiveX EXE? / DLL?), Finished! (a Summary Report: Yes / No, Save current settings
as default); then a message for each form whose code was flagged, "ActiveX Document(s) Created" (Don't show this
dialog in the future) and the Summary Report (Close / Save). What it makes is axdocwizgen's; the texts are VB6's (Phase
56b: VB-TESTS/DEV-56 shots mw6..mw9, AXDocWiz.txt), the pictures our own.
"""
import os

from PyQt6.QtCore import Qt
from PyQt6.QtGui import QIcon
from PyQt6.QtWidgets import (QDialog, QVBoxLayout, QHBoxLayout, QLabel, QPushButton, QListWidget, QListWidgetItem,
                             QStackedWidget, QFrame, QCheckBox, QRadioButton, QMessageBox, QButtonGroup, QGroupBox,
                             QFileDialog, QPlainTextEdit)

from . import axdocwizgen as G
from .appwizard import wizard_picture

TITLE = G.TITLE
ADDIN = "VB 6 ActiveX Doc Migration Wizard"
PAGE_TITLES = {"intro": "Introduction", "forms": "Form Selection", "options": "Options", "finished": "Finished!"}


def axdocwiz_icon(size=16):
    pm = wizard_picture("sdi").copy(14, 12, 104, 96).scaled(size, size, Qt.AspectRatioMode.KeepAspectRatio,
                                                             Qt.TransformationMode.SmoothTransformation)
    return QIcon(pm)


class CreatedDialog(QDialog):
    """after Finish: "ActiveX Document(s) Created" (VB6 DEV-56 mw12)"""

    def __init__(self, parent):
        super().__init__(parent)
        self.setWindowTitle("ActiveX Document(s) Created")
        lay = QVBoxLayout(self)
        lay.addWidget(QLabel("The ActiveX Document(s) have been created."))
        self.dont_show = QCheckBox("Don't show this dialog in the future.")
        lay.addWidget(self.dont_show)
        ok = QPushButton("&OK")
        ok.setDefault(True)
        ok.clicked.connect(self.accept)
        lay.addWidget(ok, 0, Qt.AlignmentFlag.AlignHCenter)


class SummaryDialog(QDialog):
    """the Summary Report: Close / Save (Save Summary Report, AXDocWiz.txt - DEV-56 mw13)"""

    def __init__(self, parent, text):
        super().__init__(parent)
        self.setWindowTitle(TITLE + " Summary Report")
        lay = QVBoxLayout(self)
        self.text = QPlainTextEdit(text.replace("\r\n", "\n"))
        self.text.setReadOnly(True)
        lay.addWidget(self.text, 1)
        row = QHBoxLayout()
        row.addStretch(1)
        c = QPushButton("&Close")
        c.clicked.connect(self.accept)
        s = QPushButton("&Save")
        s.clicked.connect(lambda: self.save())
        row.addWidget(c)
        row.addWidget(s)
        lay.addLayout(row)
        self.resize(560, 360)

    def save(self, path=None):
        if path is None:
            path, _ = QFileDialog.getSaveFileName(self, "Save Summary Report", "AXDocWiz.txt", "Text Files (*.txt)")
        if path:
            with open(path, "wb") as f:
                f.write(self.text.toPlainText().replace("\n", "\r\n").encode("cp1252", "replace"))
        return path


class AxDocWizard(QDialog):
    """the pages of the wizard and Finish"""

    def __init__(self, main, project=None, quiet=False):
        super().__init__(main)
        self.main = main
        self.project = project if project is not None else getattr(main, "project", None)
        self.quiet = quiet
        self.messages = []
        self.made = []
        self.created_dialog = None
        self.summary_dialog = None
        self.forms = [m for m in (self.project.modules if self.project else [])
                      if m.kind == "Form" and getattr(m, "display_kind", "Form") != "MDIForm"]
        S = getattr(main, "S", None)
        outer = QVBoxLayout(self)
        body = QHBoxLayout()
        self.picture = QLabel()
        self.picture.setFixedSize(150, 120)
        body.addWidget(self.picture, 0, Qt.AlignmentFlag.AlignTop)
        self.stack = QStackedWidget()
        body.addWidget(self.stack, 1)
        outer.addLayout(body, 1)
        line = QFrame()
        line.setFrameShape(QFrame.Shape.HLine)
        outer.addWidget(line)
        row = QHBoxLayout()
        b = QPushButton("Help")
        b.setToolTip("Get Help on the ActiveX Document Migration Wizard")
        b.clicked.connect(self.help)
        row.addWidget(b)
        row.addStretch(1)
        self.b_cancel = QPushButton("Cancel")
        self.b_cancel.setToolTip("Close the Wizard without building anything")
        self.b_back = QPushButton("< &Back")
        self.b_next = QPushButton("&Next >")
        self.b_finish = QPushButton("&Finish")
        self.b_finish.setToolTip("Migrate the Selected Form(s)")
        for b in (self.b_cancel, self.b_back, self.b_next, self.b_finish):
            row.addWidget(b)
        self.b_cancel.clicked.connect(self.reject)
        self.b_back.clicked.connect(lambda: self.step(-1))
        self.b_next.clicked.connect(lambda: self.step(1))
        self.b_finish.clicked.connect(self.finish)
        outer.addLayout(row)
        self.pages = {}
        for key, build in (("intro", self._intro_page), ("forms", self._forms_page),
                           ("options", self._options_page), ("finished", self._finished_page)):
            w = QFrame()
            lay = QVBoxLayout(w)
            lay.setContentsMargins(6, 0, 0, 0)
            build(lay)
            self.pages[key] = self.stack.addWidget(w)
        self.setFixedSize(600, 400)
        if S is not None:                       # (Save current settings as default)
            self.cb_comment.setChecked(bool(S["axdocwiz_comment"]))
            self.cb_remove.setChecked(bool(S["axdocwiz_remove"]))
            (self.rb_dll if S["axdocwiz_dll"] else self.rb_exe).setChecked(True)
            (self.rb_no if S["axdocwiz_no_summary"] else self.rb_yes).setChecked(True)
        skip = bool(S["axdocwiz_skip_intro"]) if S is not None else False
        self.key = "intro"
        self.show_page("forms" if skip else "intro")

    # ------------------------------------------------------------ pages
    @staticmethod
    def _text(lay, text):
        t = QLabel(text)
        t.setWordWrap(True)
        lay.addWidget(t)
        return t

    def _intro_page(self, lay):
        self._text(lay, "The ActiveX Document Migration Wizard helps you convert forms in your current project into "
                        "ActiveX documents.\n\nNote: The wizard converts only forms in a project. It does not create "
                        "an ActiveX document project from your form-based project.")
        lay.addStretch(1)
        self.cb_skip = QCheckBox("&Skip this screen in the future.")
        lay.addWidget(self.cb_skip)

    def _forms_page(self, lay):
        self._text(lay, "Select the project forms that you wish to migrate into ActiveX documents.")
        self.form_list = QListWidget()
        for m in self.forms:
            it = QListWidgetItem(m.name)
            it.setFlags(it.flags() | Qt.ItemFlag.ItemIsUserCheckable)
            it.setCheckState(Qt.CheckState.Unchecked)
            self.form_list.addItem(it)
        self.form_list.setCurrentRow(0)
        lay.addWidget(self.form_list, 1)

    def _options_page(self, lay):
        self._text(lay, "Select the options you would like to use.")
        lay.addStretch(1)
        self.cb_comment = QCheckBox("&Comment out invalid code?")
        self.cb_remove = QCheckBox("&Remove original forms after conversion?")
        lay.addWidget(self.cb_comment)
        lay.addWidget(self.cb_remove)
        self.type_group = QGroupBox("Your Project Type is invalid")
        g = QVBoxLayout(self.type_group)
        self.rb_exe = QRadioButton("Convert to an ActiveX &EXE?")
        self.rb_dll = QRadioButton("Convert to an ActiveX &DLL?")
        self.rb_exe.setChecked(True)
        grp = QButtonGroup(self)
        grp.addButton(self.rb_exe)
        grp.addButton(self.rb_dll)
        g.addWidget(self.rb_exe)
        g.addWidget(self.rb_dll)
        lay.addWidget(self.type_group)
        self.type_group.setVisible(self.project is not None and self.project.ptype not in ("OleExe", "OleDll"))

    def _finished_page(self, lay):
        self._text(lay, "The ActiveX Document Migration Wizard is finished collecting information.\n\n"
                        "Would you like to see a Summary Report with instructions on what to do after the wizard is "
                        "done?")
        self.rb_yes = QRadioButton("&Yes")
        self.rb_no = QRadioButton("&No")
        self.rb_yes.setChecked(True)
        grp = QButtonGroup(self)
        grp.addButton(self.rb_yes)
        grp.addButton(self.rb_no)
        lay.addWidget(self.rb_yes)
        lay.addWidget(self.rb_no)
        self._text(lay, "To convert your form(s), press Finish!")
        lay.addStretch(1)
        self.cb_default = QCheckBox("&Save current settings as default")
        lay.addWidget(self.cb_default)

    # ------------------------------------------------------------ the order of the pages
    KEYS = ["intro", "forms", "options", "finished"]

    def show_page(self, key):
        self.key = key
        self.stack.setCurrentIndex(self.pages[key])
        self.setWindowTitle(f"{TITLE} - {PAGE_TITLES[key]}")
        self.picture.setPixmap(wizard_picture("finished" if key == "finished" else "sdi"))
        i = self.KEYS.index(key)
        self.b_back.setEnabled(i > 0)
        self.b_next.setEnabled(i < len(self.KEYS) - 1)
        self.b_finish.setEnabled(key in ("options", "finished"))    # VB6 (mw8): from Options on
        (self.b_finish if key == "finished" else self.b_next).setDefault(True)
        if key == "intro":
            S = getattr(self.main, "S", None)
            self.cb_skip.setChecked(bool(S["axdocwiz_skip_intro"]) if S is not None else False)

    def step(self, d):
        self.read_page(self.key)
        if d > 0 and self.key == "forms" and not self.chosen():
            self.message(G.NO_FORM, G.NO_FORM_TITLE)
            return
        i = self.KEYS.index(self.key)
        self.show_page(self.KEYS[max(0, min(len(self.KEYS) - 1, i + d))])

    def go_to(self, key):
        """the tests: straight to a page"""
        self.read_page(self.key)
        self.show_page(key)

    def read_page(self, key):
        S = getattr(self.main, "S", None)
        if key == "intro" and S is not None and S["axdocwiz_skip_intro"] != self.cb_skip.isChecked():
            S["axdocwiz_skip_intro"] = self.cb_skip.isChecked()
            S.save()

    def message(self, text, title=G.MSG_TITLE, info=False):
        self.messages.append(text)
        if not self.quiet:
            (QMessageBox.information if info else QMessageBox.warning)(self, title, text)

    def help(self):
        if hasattr(self.main, "help_keyword"):
            self.main.help_keyword("ActiveX Document Migration Wizard")

    def check(self, name, on=True):
        """the tests: the check box of a form"""
        for i in range(self.form_list.count()):
            if self.form_list.item(i).text().lower() == name.lower():
                self.form_list.item(i).setCheckState(Qt.CheckState.Checked if on else Qt.CheckState.Unchecked)

    def chosen(self):
        names = {self.form_list.item(i).text().lower() for i in range(self.form_list.count())
                 if self.form_list.item(i).checkState() == Qt.CheckState.Checked}
        return [m for m in self.forms if m.name.lower() in names]

    # ------------------------------------------------------------ Finish
    def finish(self):
        self.read_page(self.key)
        forms = self.chosen()
        if not forms:
            self.message(G.NO_FORM, G.NO_FORM_TITLE)
            return None
        main, p = self.main, self.project
        if hasattr(main, "_sync_editors"):
            main._sync_editors()
        S = getattr(main, "S", None)
        if self.cb_default.isChecked() and S is not None:
            S["axdocwiz_comment"] = self.cb_comment.isChecked()
            S["axdocwiz_remove"] = self.cb_remove.isChecked()
            S["axdocwiz_dll"] = self.rb_dll.isChecked()
            S["axdocwiz_no_summary"] = self.rb_no.isChecked()
            S.save()
        for m in list(forms):                   # VB6: a form never saved is saved first (or left out)
            if not getattr(m, "never_saved", False) and os.path.exists(m.path):
                continue
            ask = QMessageBox.StandardButton.Yes if self.quiet else QMessageBox.question(
                self, G.MSG_TITLE, G.MUST_SAVE.format(m.name),
                QMessageBox.StandardButton.Yes | QMessageBox.StandardButton.No)
            self.messages.append(G.MUST_SAVE.format(m.name))
            if ask != QMessageBox.StandardButton.Yes or not (main.save_project() if hasattr(main, "save_project")
                                                             else p.save()):
                forms.remove(m)
        made = convert_project(p, forms, self.cb_comment.isChecked(), self.cb_remove.isChecked(),
                               "OleDll" if self.rb_dll.isChecked() else "OleExe", main=main)
        self.made = made
        for c in made:
            for r in c.removed:
                self.message(G.OLE_REMOVED.format(r).replace("\r\n", "\n"), info=True)
            if c.flagged:
                self.message(G.FLAGGED.format(c.form), info=True)
        for f in ("fill_tree", "update_title"):
            if hasattr(main, f):
                getattr(main, f)()
        if S is None or not S["axdocwiz_no_created"]:
            cd = CreatedDialog(self)
            self.created_dialog = cd
            if not self.quiet:
                cd.exec()
            if S is not None and cd.dont_show.isChecked():
                S["axdocwiz_no_created"] = True
                S.save()
        if self.rb_yes.isChecked():
            sd = SummaryDialog(self, G.summary())
            self.summary_dialog = sd
            if not self.quiet:
                sd.exec()
        self.accept()
        return made


def convert_project(p, forms, comment=True, remove=False, ptype="OleExe", main=None):
    """the forms made user documents in the project p (not saved: the project and its new modules are changed);
    the Converted of each (with .form, its form's name, and .module)"""
    from .vbmodel import Module, parse_source, FrxRef, FrxData
    made = []
    for m in forms:
        m.sync()
        src = m.sf.dumps()
        new = G.doc_name(m.name, remove)
        if not remove and p.module(new) is not None:
            new = p.unique_name(new)
        c = G.convert_form(src, m.name, new, comment)
        c.form = m.name
        sf = parse_source(c.text, None, "UserDocument", True, p.encoding)
        sf.encoding = p.encoding
        holder = Module(p, "UserDocument", new, os.path.abspath(m.path), sf)   # (the data of its .frx)
        for q in holder.frx_props():
            if isinstance(q.value, FrxRef):
                d = holder.frx_data(q)
                q.value = d if d is not None else FrxData("raw", b"")
        folder = os.path.dirname(m.rel.replace("\\", "/"))
        rel = (folder + "/" if folder else "") + new + ".dob"
        if remove:
            if main is not None:
                for wins in (getattr(main, "code_windows", {}), getattr(main, "design_windows", {})):
                    sw = wins.get(m)
                    if sw is not None:
                        sw.close()
            p.remove_module(m)
        um = Module(p, "UserDocument", new, rel.replace("/", "\\") if "\\" in m.rel else rel, sf)
        um.dirty = True
        p.modules.append(um)
        p._vbp_add(um)
        if p.path:                              # VB6's add-in writes the .dob next to the form and adds that file
            um.save()
        c.module = um
        made.append(c)
    if made:
        if p.ptype not in ("OleExe", "OleDll"):
            p.vbp.set("Type", ptype)
        p.vbp.set("Startup", "(None)", quote=True)
        p.vbp.set("CompatibleMode", "1", quote=True)
        p.vbp.set("StartMode", "1")
        p.dirty = True
    return made


def open_wizard(main):
    """Add-Ins > ActiveX Document Migration Wizard..."""
    p = getattr(main, "project", None)
    if p is None:
        QMessageBox.warning(main, G.MSG_TITLE, G.NO_PROJECT)
        return None
    if p.ptype == "Control":
        QMessageBox.warning(main, G.MSG_TITLE, G.NO_CONTROL)
        return None
    if hasattr(main, "_sync_editors"):
        main._sync_editors()
    dlg = AxDocWizard(main)
    main._axdocwizard = dlg
    dlg.exec()
    return dlg


__all__ = ["AxDocWizard", "open_wizard", "convert_project", "axdocwiz_icon", "ADDIN", "CreatedDialog",
           "SummaryDialog"]
