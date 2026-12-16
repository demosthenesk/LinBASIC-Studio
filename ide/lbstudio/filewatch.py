"""The files of the projects on the disk (MR on Discord, 15/12/2026, as Visual Studio, Notepad++, VS Code do):

- DiskWatcher: a file of an open project (.vbp, .vbg, .frm, .bas, .cls, .ctl ...) changed or deleted by another
  program: the IDE asks whether to reload it or keep its own text (Tools > Options > Environment: Detect files changed
  outside LinBASIC Studio). The IDE's own saves are not changes from outside: vbmodel.WRITTEN tells the watcher.
- reveal(): Open Containing Folder, the file selected in the file manager where the system can.
- PathField: a Location with the full path, Copy and Open Containing Folder (Project > References, Components)."""
import os
import shutil
import subprocess
import sys

from PyQt6.QtCore import QObject, Qt, QTimer, QUrl, QFileSystemWatcher
from PyQt6.QtWidgets import QApplication, QHBoxLayout, QLabel, QMenu, QMessageBox, QToolButton, QWidget

REVEAL_LOG = None           # tests: a list that gets what reveal() would open, instead of opening it
ASK = None                  # tests: ASK(kind, path, dirty, many) -> "yes" / "no" / "yes_all" / "no_all"


def file_stamp(path):
    """what tells a change of a file: (modification time in ns, size), None when there is no file"""
    try:
        st = os.stat(path)
    except (OSError, TypeError, ValueError):
        return None
    return st.st_mtime_ns, st.st_size


def file_hash(path):
    """the content of a file (a time changed with the same bytes - a copy, a checkout, touch - is not a change)"""
    import hashlib
    try:
        with open(path, "rb") as f:
            return hashlib.sha1(f.read()).hexdigest()
    except (OSError, TypeError, ValueError):
        return None


def norm(path):
    return os.path.normcase(os.path.abspath(path))


def copy_text(text):
    QApplication.clipboard().setText(text or "")


def reveal(path):
    """Open Containing Folder: the folder of path in the file manager, the file selected (Windows Explorer, the file
    managers of Linux that have org.freedesktop.FileManager1: Nautilus, Dolphin, Nemo, Caja, Thunar ...), else the
    folder opened by the system"""
    path = os.path.abspath(path)
    is_file = os.path.isfile(path)
    folder = path if os.path.isdir(path) else os.path.dirname(path)
    if REVEAL_LOG is not None:
        REVEAL_LOG.append(path if is_file else folder)
        return True
    if not os.path.isdir(folder):
        return False
    try:
        if os.name == "nt":
            if is_file:
                subprocess.Popen(f'explorer /select,"{path}"')
            else:
                subprocess.Popen(["explorer", folder])
            return True
        if sys.platform == "darwin":
            subprocess.Popen(["open", "-R", path] if is_file else ["open", folder])
            return True
        if is_file and shutil.which("dbus-send"):
            r = subprocess.run(["dbus-send", "--session", "--print-reply", "--dest=org.freedesktop.FileManager1",
                                "--type=method_call", "/org/freedesktop/FileManager1",
                                "org.freedesktop.FileManager1.ShowItems",
                                "array:string:" + QUrl.fromLocalFile(path).toString(), "string:"],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=5)
            if r.returncode == 0:
                return True
    except (OSError, subprocess.SubprocessError):
        pass
    from PyQt6.QtGui import QDesktopServices
    return QDesktopServices.openUrl(QUrl.fromLocalFile(folder))


class PathField(QWidget):
    """a Location line: the text (it can be selected), Copy (the full path to the clipboard) and Open Containing
    Folder; the same two in the menu of the text"""

    def __init__(self, parent=None):
        super().__init__(parent)
        lay = QHBoxLayout(self)
        lay.setContentsMargins(0, 0, 0, 0)
        self.label = QLabel()
        self.label.setWordWrap(True)
        self.label.setTextInteractionFlags(Qt.TextInteractionFlag.TextSelectableByMouse)
        self.label.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.label.customContextMenuRequested.connect(self._menu)
        lay.addWidget(self.label, 1)
        self.copy_btn = QToolButton()
        self.copy_btn.setText("Copy")
        self.copy_btn.setToolTip("Copy the full path")
        self.copy_btn.clicked.connect(self.copy_path)
        self.folder_btn = QToolButton()
        self.folder_btn.setText("Open Folder")
        self.folder_btn.setToolTip("Open Containing Folder")
        self.folder_btn.clicked.connect(self.open_folder)
        lay.addWidget(self.copy_btn, 0, Qt.AlignmentFlag.AlignTop)
        lay.addWidget(self.folder_btn, 0, Qt.AlignmentFlag.AlignTop)
        self.path = ""
        self.set("")

    def set(self, text, path=None):
        """text shown; path: the full path Copy gives (text when None)"""
        self.label.setText(text)
        self.path = text if path is None else (path or "")
        self.copy_btn.setEnabled(bool(self.path))
        self.folder_btn.setEnabled(bool(self.path) and os.path.exists(self.path))

    def text(self):
        return self.label.text()

    def copy_path(self):
        copy_text(self.path)

    def open_folder(self):
        if self.path and os.path.exists(self.path):
            reveal(self.path)

    def _menu(self, pos):
        menu = QMenu(self)
        menu.addAction("&Copy Full Path", self.copy_path).setEnabled(bool(self.path))
        menu.addAction("Open Containing &Folder", self.open_folder).setEnabled(
            bool(self.path) and os.path.exists(self.path))
        if self.label.hasSelectedText():
            menu.addAction("Copy &Selection", lambda: copy_text(self.label.selectedText()))
        self.last_menu = menu
        menu.exec(self.label.mapToGlobal(pos))


class DiskWatcher(QObject):
    """the files of the open projects: changed outside the IDE, the IDE asks (VS / Notepad++ / VS Code). A file is
    looked at when QFileSystemWatcher says it changed and when the IDE becomes the active application again (an editor
    that writes a new file and renames it, a network folder)."""

    def __init__(self, main):
        super().__init__(main)
        self.main = main
        self.known = {}                         # norm(path) -> file_stamp the IDE knows (loaded / saved / answered)
        self.hashes = {}                        # norm(path) -> file_hash of that content
        self.files = {}                         # norm(path) -> ("module", module) / ("project", project) / ("group", g)
        self.fsw = QFileSystemWatcher(self)
        self.fsw.fileChanged.connect(lambda _p: self.check_soon())
        self.timer = QTimer(self)
        self.timer.setSingleShot(True)
        self.timer.setInterval(300)             # (an editor writes a file in several steps: one question)
        self.timer.timeout.connect(self.check)
        self.busy = False
        self.last_box = None
        from . import vbmodel
        if self.note not in vbmodel.WRITTEN:
            vbmodel.WRITTEN.append(self.note)
        app = QApplication.instance()
        if app is not None:
            app.applicationStateChanged.connect(self._app_state)

    def enabled(self):
        S = getattr(self.main, "S", None)
        try:
            return bool(S["watch_files"]) if S is not None else True
        except (KeyError, TypeError):
            return True

    def _app_state(self, state):
        if state == Qt.ApplicationState.ApplicationActive:
            self.check_soon()

    def note(self, path):
        """the IDE wrote path itself (vbmodel.WRITTEN): its new stamp is the known one"""
        if path:
            key = norm(path)
            self.known[key] = file_stamp(path)
            self.hashes[key] = file_hash(path)

    def refresh(self):
        """the files of the open projects (after Open, Add, Remove, Save As ...): watched; a new one: its stamp now"""
        m = self.main
        files = {}
        projects = m.group.projects if getattr(m, "group", None) is not None else \
            ([m.project] if getattr(m, "project", None) is not None else [])
        g = getattr(m, "group", None)
        if g is not None and getattr(g, "path", None):
            files[norm(g.path)] = ("group", g)
        for q in projects:
            if q.path:
                files[norm(q.path)] = ("project", q)
            for mod in q.modules:
                try:
                    p = mod.path
                except Exception:               # noqa: BLE001 - a module without a project path yet
                    p = None
                if p and q.path:
                    files[norm(p)] = ("module", mod)
        for key in files:
            if key not in self.known:
                self.known[key] = file_stamp(key)
                self.hashes[key] = file_hash(key)
        for key in list(self.known):
            if key not in files:
                del self.known[key]
                self.hashes.pop(key, None)
        self.files = files
        self._watch()

    def _watch(self):
        want = {k for k in self.files if os.path.exists(k)}
        have = {norm(p) for p in self.fsw.files()}
        gone = [p for p in self.fsw.files() if norm(p) not in want]
        if gone:
            self.fsw.removePaths(gone)
        new = [k for k in want if k not in have]
        if new:
            self.fsw.addPaths(new)

    def check_soon(self):
        self.timer.start()

    def changed(self):
        """[(key, what, obj, new stamp)] of the files whose stamp is not the known one"""
        out = []
        for key, (what, obj) in self.files.items():
            now = file_stamp(key)
            if now != self.known.get(key):
                if now is not None and self.known.get(key) is not None and file_hash(key) == self.hashes.get(key):
                    self.known[key] = now           # (the same bytes: only its time changed)
                    continue
                out.append((key, what, obj, now))
        return out

    def check(self):
        m = self.main
        if self.busy or not self.files or not self.enabled() or not m.isVisible():
            return                              # (an IDE window that was closed: nothing)
        if QApplication.activeModalWidget() is not None or getattr(m.runner, "state", "design") != "design":
            self.timer.start(1000)              # (a dialog is open, the program runs: later)
            return
        todo = self.changed()
        self._watch()                           # (an editor that renamed a new file over it: watched again)
        if not todo:
            return
        self.busy = True
        try:
            self._ask_all(todo)
        finally:
            self.busy = False
            self.refresh()

    def _ask(self, kind, path, dirty, many):
        if ASK is not None:
            return ASK(kind, path, dirty, many)
        from . import APP_NAME
        name = os.path.basename(path)
        if kind == "deleted":
            text = (f"{path}\n\nThis file has been deleted or moved outside {APP_NAME}.\n\n"
                    f"Its text stays in {APP_NAME}; Save writes the file again.")
            QMessageBox.information(self.main, APP_NAME, text)
            return "no"
        if kind in ("project", "group"):
            what = "project group" if kind == "group" else "project"
            text = (f"{path}\n\nThe {what} file has been changed outside {APP_NAME}.\n\n"
                    f"Reload the {what}?" + ("  The changes not saved in the IDE will be lost." if dirty else ""))
        else:
            text = (f"{path}\n\n{name} has been changed outside {APP_NAME}.\n\n"
                    + (f"It also has changes in {APP_NAME} that are not saved; reloading it loses them.\n\n"
                       if dirty else "") + "Reload it?")
        box = QMessageBox(QMessageBox.Icon.Question, APP_NAME, text, parent=self.main)
        yes = box.addButton("&Reload", QMessageBox.ButtonRole.YesRole)
        yes_all = box.addButton("Reload &All", QMessageBox.ButtonRole.YesRole) if many else None
        no = box.addButton("&Ignore", QMessageBox.ButtonRole.NoRole)
        no_all = box.addButton("Ig&nore All", QMessageBox.ButtonRole.NoRole) if many else None
        box.setDefaultButton(no if dirty else yes)
        box.setEscapeButton(no)
        self.last_box = box
        box.exec()
        b = box.clickedButton()
        return {id(yes): "yes", id(no): "no", id(yes_all): "yes_all", id(no_all): "no_all"}.get(id(b), "no") \
            if b is not None else "no"

    def _ask_all(self, todo):
        m = self.main
        m._sync_editors()
        # a changed .vbg / .vbp: the whole project again (its modules with it)
        for key, what, obj, now in todo:
            if what in ("group", "project") and now is not None:
                self.known[key] = now
                self.hashes[key] = file_hash(key)
                dirty = obj.any_dirty() if hasattr(obj, "any_dirty") else False
                if self._ask(what, key, dirty, False) in ("yes", "yes_all"):
                    self.reload_projects()
                    return
        mods = [(key, obj, now) for key, what, obj, now in todo if what == "module"]
        answer_all = None
        for i, (key, mod, now) in enumerate(mods):
            self.known[key] = now
            self.hashes[key] = file_hash(key)
            if now is None:
                self._ask("deleted", key, mod.dirty, False)
                mod.dirty = True
                continue
            a = answer_all or self._ask("module", key, mod.dirty, len(mods) - i > 1)
            if a in ("yes_all", "no_all"):
                answer_all = a
            if a in ("yes", "yes_all"):
                self.reload_module(mod)
            else:
                mod.dirty = True                # (the IDE's text is not the file's: Save writes it)
        for key, what, obj, now in todo:        # (a deleted .vbp / .vbg: Save writes it again)
            if what in ("group", "project") and now is None:
                self.known[key] = None
                obj.dirty = True
        self._after()

    def _after(self):
        m = self.main
        m.update_tree_marks()
        for sw in list(m.code_windows.values()):
            m.update_tab_title(sw.widget())
        m.update_title()

    def reload_projects(self):
        """the project (or the group) as it is on the disk now; what was not saved is lost (the user said so)"""
        m = self.main
        g = m.group
        path = g.path if g is not None and getattr(g, "path", None) else (m.project.path if m.project else None)
        if not path:
            return
        for q in (g.projects if g is not None else [m.project]):
            q.dirty = False
            for mod in q.modules:
                mod.dirty = False
        if g is not None:
            g.dirty = False
        m.open_project(path)

    def reload_module(self, mod):
        """a module as its file is now: its windows close and open again (the bookmarks and breakpoints find their
        lines by their text, as those of the .lbw), the caret stays on its line"""
        from lbvc.project import load_source
        m = self.main
        path = mod.path
        q = mod.project
        old_lines = m._code_lines(mod)
        csw, dsw = m.code_windows.get(mod), m.design_windows.get(mod)
        front = m.mdi.activeSubWindow()
        line = None
        if csw is not None:
            ed = csw.widget().editor
            line = ed.line_from_pos(ed.pos())
        try:
            sf = load_source(path, encoding=q.encoding)
        except Exception as e:                  # noqa: BLE001 - shown to the user
            m.message(f"Can't reload {path}: {e}", "error", show=True)
            mod.dirty = True
            return False
        for sw in (csw, dsw):
            if sw is not None:
                sw.close()
        m.code_windows.pop(mod, None)
        m.design_windows.pop(mod, None)
        marks = {k: sorted(getattr(mod, k, set()) or ()) for k in ("bookmarks", "breakpoints")}
        mod.sf = sf
        mod.editor_text = None
        mod.dirty = False
        new_lines = m._code_lines(mod)
        for k, old in marks.items():
            got = set()
            for ln in old:
                n = m._mark_line(new_lines, ln, old_lines[ln] if ln < len(old_lines) else None)
                if n is not None and (k == "bookmarks" or m._bp_line_ok(new_lines[n])):
                    got.add(n)
            setattr(mod, k, got)
        m._intellisense = None
        if dsw is not None and mod.has_designer:
            m.open_designer(mod)
        if csw is not None:
            cw = m.open_code(mod)
            if line is not None:
                cw.editor.goto_line(min(line, max(0, len(new_lines) - 1)))
        if front is not None and front not in (csw, dsw):
            try:
                m.mdi.setActiveSubWindow(front)
            except RuntimeError:                # (a window that closed meanwhile)
                pass
        m.fill_tree()
        m.statusBar().showMessage(f"Reloaded {path}", 4000)
        return True
