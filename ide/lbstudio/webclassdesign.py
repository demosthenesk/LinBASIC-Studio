"""The WebClass designer of an IIS Application, as VB6's (Phase 57, VB6 oracle VB-TESTS/DEV-57: the designer of
WebClass1 of the oracle project): the tree of the WebClass (HTML Template WebItems with the events of their tags,
Custom WebItems with their custom events) on the left; on the right what the selection has - the tags of a template
(Tag, Attribute, Target, HTML Context), the events of a custom WebItem (Event Name), the folders and items -, the
name of the selection under them. Its toolbar: Cut, Copy, Paste, Delete | Add HTML Template WebItem, Add Custom
WebItem, Add Custom Event, Edit HTML Template | Start, Stop (VB6: IIS's; here the server of F5). The menus of the
tree and of the tags are VB6's (Connect to Custom Event, Connect to WebItem, Disconnect, View Code). The model and
the .Dsr text: wcmodel.py. The Properties window shows the WebClass ((Name), NameInURL, Public, StateManagement) and
a WebItem ((Name), ReScanReplacements, TagPrefix) chosen here (props_provider)."""
import os
import subprocess

from PyQt6.QtCore import Qt, pyqtSignal
from PyQt6.QtWidgets import (QDialog, QDialogButtonBox, QFileDialog, QHBoxLayout, QLabel, QMenu, QMessageBox,
                             QSplitter, QStyle, QToolBar, QTreeWidget, QTreeWidgetItem, QVBoxLayout, QWidget)

from . import wcmodel as W

TITLE = "Microsoft Visual Basic"
MSG_BADNAME = "Invalid name"
MSG_SAMENAME = "The name is already in use"
MSG_SAVEFIRST = "You must save the designer before adding an HTML template."
MSG_NOTEMPLATE = "The HTML template file could not be found:"
MSG_DELETE = "Are you sure you want to delete '{name}'?"
FOLDER_TEMPLATES = "HTML Template WebItems"
FOLDER_CUSTOM = "Custom WebItems"
NONE = "<None>"


def ask(parent, text):
    """Yes / No of the designer (a test puts its own answer here)"""
    return QMessageBox.question(parent, TITLE, text) == QMessageBox.StandardButton.Yes


def tell(parent, text, title=TITLE):
    """a message of the designer (a test puts its own here)"""
    QMessageBox.warning(parent, title, text)


MSG_FORMPOST = ("The following FORM tag ({name}) in the HTML template\n{path} for {item}\ndoes not specify METHOD=POST. "
                "WebClasses require the POST method.\nThe tag will be changed to use METHOD=POST.\n\n{text}.")


def choose_template(parent, start):
    """Add HTML Template: the file (a test puts its own here)"""
    path, _ = QFileDialog.getOpenFileName(parent, "Add HTML Template", start,
                                          "HTML Files (*.htm *.html *.HTM *.HTML);;All Files (*)")
    return path


def edit_file(path):
    """Edit HTML Template: the template in the HTML editor of the user (LBSTUDIO_HTML_EDITOR, else the
    application of the desktop for .htm); a test sets LBSTUDIO_HTML_EDITOR"""
    cmd = os.environ.get("LBSTUDIO_HTML_EDITOR")
    if cmd:
        try:
            subprocess.Popen([cmd, path], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                             stderr=subprocess.DEVNULL, start_new_session=True)
        except OSError:
            return False
        return True
    from PyQt6.QtCore import QUrl
    from PyQt6.QtGui import QDesktopServices
    return QDesktopServices.openUrl(QUrl.fromLocalFile(path))


def _icon(w, sp):
    return w.style().standardIcon(sp)


ROLE = Qt.ItemDataRole.UserRole


class ConnectDialog(QDialog):
    """Connect to WebItem: the WebItems of the WebClass (VB6: "Connect To WebItem", "Select a WebItem to connect tag
    to...")"""

    def __init__(self, designer, current=None):
        super().__init__(designer)
        self.setWindowTitle("Connect To WebItem")
        v = QVBoxLayout(self)
        v.addWidget(QLabel("Select a WebItem to connect tag to..."))
        self.tree = QTreeWidget()
        self.tree.setHeaderHidden(True)
        m = designer.model
        root = QTreeWidgetItem([m.name])
        self.tree.addTopLevelItem(root)
        for title, items in (("HTML Template Resources", m.templates()), (FOLDER_CUSTOM, m.customs())):
            f = QTreeWidgetItem([title])
            f.setFlags(f.flags() & ~Qt.ItemFlag.ItemIsSelectable)
            root.addChild(f)
            for it in items:
                x = QTreeWidgetItem([it.name])
                x.setData(0, ROLE, it)
                f.addChild(x)
                if it is current:
                    self.tree.setCurrentItem(x)
            f.setExpanded(True)
        root.setExpanded(True)
        self.tree.itemDoubleClicked.connect(lambda it, c: self.accept() if it.data(0, ROLE) is not None else None)
        v.addWidget(self.tree)
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        bb.accepted.connect(self.accept)
        bb.rejected.connect(self.reject)
        v.addWidget(bb)
        self.resize(320, 360)

    def chosen(self):
        it = self.tree.currentItem()
        return it.data(0, ROLE) if it is not None else None

    def choose(self, name):
        """(the tests) the WebItem of that name"""
        it = self.tree.findItems(name, Qt.MatchFlag.MatchExactly | Qt.MatchFlag.MatchRecursive)
        if it:
            self.tree.setCurrentItem(it[0])


class WebClassDesigner(QWidget):
    modified = pyqtSignal(object)
    selection_changed = pyqtSignal(object, object)

    def __init__(self, main, module):
        super().__init__()
        self.main = main
        self.module = module
        self.model = W.WcModel(module.sf)
        self.dialog = None
        self.tags = []                          # the tags of the template shown on the right
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        v.setSpacing(0)
        tb = QToolBar()
        P = QStyle.StandardPixmap
        self.acts = {}
        for key, icon, tip, fn in (("cut", P.SP_DialogDiscardButton, "Cut", self.cut),
                                   ("copy", P.SP_FileDialogContentsView, "Copy", self.copy),
                                   ("paste", P.SP_DialogSaveButton, "Paste", self.paste),
                                   ("delete", P.SP_DialogCloseButton, "Delete", self.delete),
                                   ("-", None, None, None),
                                   ("addtemplate", P.SP_FileIcon, "Add HTML Template WebItem", self.add_template),
                                   ("addcustom", P.SP_FileDialogDetailedView, "Add Custom WebItem", self.add_custom),
                                   ("addevent", P.SP_ArrowRight, "Add Custom Event", self.add_event),
                                   ("-", None, None, None),
                                   ("edit", P.SP_DialogOpenButton, "Edit HTML Template", self.edit_template),
                                   ("-", None, None, None),
                                   ("start", P.SP_MediaPlay, "Start", self.start),
                                   ("stop", P.SP_MediaStop, "Stop", self.stop)):
            if key == "-":
                tb.addSeparator()
                continue
            a = tb.addAction(_icon(self, icon), "", fn if fn is not None else (lambda: None))
            a.setToolTip(tip)
            self.acts[key] = a
        v.addWidget(tb)
        from PyQt6.QtGui import QKeySequence, QShortcut
        for keys, fn in (("Ctrl+X", self.cut), ("Ctrl+C", self.copy), ("Ctrl+V", self.paste)):
            sc = QShortcut(QKeySequence(keys), self)
            sc.setContext(Qt.ShortcutContext.WidgetWithChildrenShortcut)
            sc.activated.connect(fn)
        sp = QSplitter(Qt.Orientation.Horizontal)
        self.tree = QTreeWidget()
        self.tree.setHeaderHidden(True)
        self.tree.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.tree.customContextMenuRequested.connect(self._tree_menu)
        self.tree.currentItemChanged.connect(lambda *a: self._selected())
        self.tree.itemChanged.connect(self._renamed)
        self.tree.itemDoubleClicked.connect(lambda it, c: self.view_code())
        sp.addWidget(self.tree)
        self.list = QTreeWidget()
        self.list.setRootIsDecorated(False)
        self.list.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.list.customContextMenuRequested.connect(self._list_menu)
        self.list.itemDoubleClicked.connect(self._list_double)
        sp.addWidget(self.list)
        sp.setSizes([220, 560])
        v.addWidget(sp, 1)
        st = QHBoxLayout()
        st.setContentsMargins(4, 2, 4, 2)
        self.status = QLabel("")
        st.addWidget(self.status)
        st.addStretch(1)
        v.addLayout(st)
        self.surface = self.tree
        self.fill_tree()

    # ------------------------------------------------------------ the model
    def changed(self):
        self.model.name = self.module.name
        self.model.apply()
        self.module.dirty = True
        from .connmodel import drop_cache
        drop_cache(getattr(self.module, "path", None))
        self.modified.emit(self.module)

    def project_dir(self):
        p = getattr(self.module, "path", None) or getattr(self.module.project, "path", None)
        return os.path.dirname(p) if p else os.getcwd()

    def template_file(self, item):
        t = item.template.replace("\\", "/")
        return t if os.path.isabs(t) else os.path.join(self.project_dir(), t)

    def template_tags(self, item):
        text = W.read_template(self.template_file(item))
        return W.parse_tags(text) if text is not None else []

    # ------------------------------------------------------------ the tree
    def fill_tree(self, select=None):
        self.model.name = self.module.name
        self.tree.blockSignals(True)
        self.tree.clear()
        root = QTreeWidgetItem([self.model.name])
        root.setIcon(0, _icon(self, QStyle.StandardPixmap.SP_ComputerIcon))
        root.setData(0, ROLE, ("webclass", None))
        self.tree.addTopLevelItem(root)
        sel = root
        for title, items, icon in ((FOLDER_TEMPLATES, self.model.templates(), QStyle.StandardPixmap.SP_FileIcon),
                                   (FOLDER_CUSTOM, self.model.customs(), QStyle.StandardPixmap.SP_FileDialogDetailedView)):
            f = QTreeWidgetItem([title])
            f.setIcon(0, _icon(self, QStyle.StandardPixmap.SP_DirIcon))
            f.setData(0, ROLE, ("folder", title))
            root.addChild(f)
            if select == ("folder", title):
                sel = f
            for it in items:
                x = QTreeWidgetItem([it.name])
                x.setIcon(0, _icon(self, icon))
                x.setData(0, ROLE, ("item", it))
                x.setFlags(x.flags() | Qt.ItemFlag.ItemIsEditable)
                f.addChild(x)
                if select is it:
                    sel = x
                for e in sorted(it.events, key=lambda e: e.name.lower()):
                    y = QTreeWidgetItem([e.name])
                    y.setIcon(0, _icon(self, QStyle.StandardPixmap.SP_ArrowRight))
                    y.setData(0, ROLE, ("event", (it, e)))
                    y.setFlags(y.flags() | Qt.ItemFlag.ItemIsEditable)
                    x.addChild(y)
                    if select is e:
                        sel = y
                x.setExpanded(True)
            f.setExpanded(True)
        root.setExpanded(True)
        self.tree.setCurrentItem(sel)
        self.tree.blockSignals(False)
        self._selected()

    def selection(self):
        """("webclass", None) / ("folder", title) / ("item", WcItem) / ("event", (WcItem, WcEvent))"""
        it = self.tree.currentItem()
        return it.data(0, ROLE) if it is not None else ("webclass", None)

    def selected_item(self):
        k, v = self.selection()
        return v if k == "item" else v[0] if k == "event" else None

    def select(self, name):
        """(the tests) the item or event of that name, the folder of that title, or the WebClass"""
        found = self.tree.findItems(name, Qt.MatchFlag.MatchExactly | Qt.MatchFlag.MatchRecursive)
        self.tree.setCurrentItem(found[0] if found else self.tree.topLevelItem(0))

    def _selected(self):
        k, v = self.selection()
        self.status.setText(self.tree.currentItem().text(0) if self.tree.currentItem() is not None else "")
        self._fill_list()
        item = self.selected_item()
        self.acts["delete"].setEnabled(k in ("item", "event"))
        # (VB6 tpl57b: Cut / Copy of a Custom WebItem only - grey for a template, an event, a folder; Paste once a
        # WebItem was copied)
        custom = k == "item" and not v.is_template
        self.acts["cut"].setEnabled(custom)
        self.acts["copy"].setEnabled(custom)
        self.acts["paste"].setEnabled(self.can_paste())
        self.acts["addevent"].setEnabled(item is not None)
        self.acts["edit"].setEnabled(item is not None and item.is_template)
        self.acts["start"].setEnabled(True)
        runner = getattr(self.main, "runner", None)
        self.acts["stop"].setEnabled(runner is not None and runner.state != "design")
        self.selection_changed.emit(self, v)
        props = getattr(self.main, "props", None)
        if props is not None and hasattr(props, "show_provider"):
            props.show_provider(self.module, self.props_provider())

    def _fill_list(self):
        k, v = self.selection()
        L = self.list
        L.clear()
        self.tags = []
        if k == "item" and v.is_template:
            L.setHeaderLabels(["Tag", "Attribute", "Target", "HTML Context"])
            self.tags = self.template_tags(v)
            for t in self.tags:
                c = self.model.connection(v, t)
                target = NONE if c is None else c[1].name
                r = QTreeWidgetItem([t.name, t.attribute, target, t.context])
                r.setData(0, ROLE, t)
                L.addTopLevelItem(r)
        elif k == "item":
            L.setHeaderLabels(["Event Name"])
            for e in sorted(v.events, key=lambda e: e.name.lower()):
                r = QTreeWidgetItem([e.name])
                r.setData(0, ROLE, e)
                L.addTopLevelItem(r)
        else:
            L.setHeaderLabels(["Name"])
            if k == "webclass":
                names = [FOLDER_TEMPLATES, FOLDER_CUSTOM]
            elif k == "folder":
                names = [i.name for i in (self.model.templates() if v == FOLDER_TEMPLATES else self.model.customs())]
            else:
                names = []
            for n in names:
                L.addTopLevelItem(QTreeWidgetItem([n]))
        for c in range(L.columnCount()):
            L.resizeColumnToContents(c)

    def _renamed(self, x, col):
        data = x.data(0, ROLE)
        if not data or data[0] not in ("item", "event"):
            return
        new = x.text(0).strip()
        obj = data[1] if data[0] == "item" else data[1][1]
        if new == obj.name:
            return
        err = self.rename(obj, new)
        if err:
            tell(self, err)
        self.fill_tree(obj)

    def rename(self, obj, new):
        """Rename of a WebItem or an event; the error text, or None"""
        if not W.NAME_RE.match(new or ""):
            return MSG_BADNAME
        if isinstance(obj, W.WcItem):
            if new.lower() != obj.name.lower() and new.lower() in self.model.names_taken():
                return MSG_SAMENAME
            self.model.rename(obj, new)
            for t in self.model.templates():    # (the URLs of the tags connected to it, of its own events)
                self._rewrite(t)
        else:
            item = next(i for i in self.model.items if obj in i.events)
            if any(e is not obj and e.name.lower() == new.lower() for e in item.events):
                return MSG_SAMENAME
            obj.name = new
            for a in obj.bound:
                a.bound_event = new
            self._rewrite(item)
        self.changed()
        return None

    # ------------------------------------------------------------ the menus
    def _tree_menu(self, pos):
        x = self.tree.itemAt(pos)
        if x is not None:
            self.tree.setCurrentItem(x)
        k, v = self.selection()
        m = QMenu(self)
        custom = k == "item" and not v.is_template
        for t, sc, fn, on in (("Cu&t", "Ctrl+X", self.cut, custom), ("&Copy", "Ctrl+C", self.copy, custom),
                              ("&Paste", "Ctrl+V", self.paste, self.can_paste())):
            a = m.addAction(t + "\t" + sc, fn)
            a.setEnabled(on)
        if k in ("item", "event"):
            m.addAction("&Delete\tDel", self.delete)
            m.addSeparator()
            m.addAction("Re&name", lambda: self.tree.editItem(self.tree.currentItem(), 0))
            m.addSeparator()
            m.addAction("Add Custom &Event", self.add_event)
            m.addSeparator()
            item = self.selected_item()
            a = m.addAction("&Refresh HTML Template", self.refresh_template)
            a.setEnabled(item.is_template)
            a = m.addAction("&Edit HTML Template...", self.edit_template)
            a.setEnabled(item.is_template)
        else:
            m.addSeparator()
            m.addAction("Add &HTML Template...", self.add_template)
            m.addAction("Add C&ustom WebItem", self.add_custom)
            m.addSeparator()
            # (VB6: IIS / Personal Web Server started or stopped; here the web server of LinBASIC for the project)
            running = self.iis_running()
            a = m.addAction("&Start IIS", self.start_iis)
            a.setEnabled(not running)
            a = m.addAction("St&op IIS", self.stop_iis)
            a.setEnabled(running)
        m.addSeparator()
        m.addAction("&View Code\tEnter", self.view_code)
        m.popup(self.tree.viewport().mapToGlobal(pos))
        return m

    def selected_tag(self):
        r = self.list.currentItem()
        d = r.data(0, ROLE) if r is not None else None
        return d if isinstance(d, W.WcTag) else None

    def select_tag(self, name, attribute=None):
        """(the tests) the row of a tag of the template shown"""
        for i in range(self.list.topLevelItemCount()):
            r = self.list.topLevelItem(i)
            t = r.data(0, ROLE)
            if isinstance(t, W.WcTag) and t.name.lower() == name.lower() and \
                    (attribute is None or t.attribute == attribute.upper()):
                self.list.setCurrentItem(r)
                return t
        return None

    def _list_menu(self, pos):
        r = self.list.itemAt(pos)
        if r is not None:
            self.list.setCurrentItem(r)
        t = self.selected_tag()
        item = self.selected_item()
        m = QMenu(self)
        if t is not None:
            m.addAction("Connect to Custom &Event", self.connect_event)
            m.addAction("Connect to &WebItem", lambda: self.connect_item())
            a = m.addAction("&Disconnect", self.disconnect)
            a.setEnabled(self.model.connection(item, t) is not None)
            m.addSeparator()
        m.addAction("&View Code\tEnter", self.view_code)
        m.popup(self.list.viewport().mapToGlobal(pos))
        return m

    def _list_double(self, r, col):
        d = r.data(0, ROLE)
        if isinstance(d, W.WcTag):
            c = self.model.connection(self.selected_item(), d)
            if c is not None and c[0] == "event":
                self.view_code(c[1].name)
            elif c is None:
                self.connect_event()
        elif isinstance(d, W.WcEvent):
            self.view_code(d.name)

    # ------------------------------------------------------------ the commands
    def add_template(self, path=None, rename=None):
        """Add HTML Template WebItem: the .htm copied into the folder of the project, an item named after it"""
        if not getattr(self.module, "path", None) and not getattr(self.module.project, "path", None):
            tell(self, MSG_SAVEFIRST)
            save = getattr(self.main, "save_project", None)
            if save is None or not save() or not (self.module.project.path or getattr(self.module, "path", None)):
                return None
        if path is None:
            path = choose_template(self, self.project_dir())
            if not path:
                return None
            rename = True if rename is None else rename
        taken = [os.path.basename(self.template_file(i)) for i in self.model.templates()]
        try:
            copy = W.copy_template(path, self.project_dir(), taken)
        except OSError as e:
            tell(self, str(e))
            return None
        it = W.WcItem(self.model.unique("Template1"), self.model.next_dispid(), copy, os.path.abspath(path))
        # (VB6: each form without METHOD=POST told, then the copy as MSHTML writes it - tpl57b add1)
        for name, text in W.format_file(os.path.join(self.project_dir(), copy)):
            tell(self, MSG_FORMPOST.format(name=name, path=os.path.abspath(path), item=it.name,
                                           text=" ".join(text.split())), "WebClass Designer")
        self.model.items.append(it)
        self.changed()
        self.fill_tree(it)
        if rename:                              # (VB6: the new item named Template<n>, its name in edit)
            self.tree.editItem(self.tree.currentItem(), 0)
        return it

    def add_custom(self, name=None):
        it = self.model.add_custom(name)
        self.changed()
        self.fill_tree(it)
        if name is None:
            self.tree.editItem(self.tree.currentItem(), 0)
        return it

    def add_event(self, name=None):
        item = self.selected_item()
        if item is None:
            return None
        e = self.model.add_event(item, name)
        self.changed()
        self.fill_tree(e)
        if name is None:
            self.tree.editItem(self.tree.currentItem(), 0)
        return e

    def delete(self):
        k, v = self.selection()
        if k == "item":
            if not ask(self, MSG_DELETE.format(name=v.name)):
                return False
            self.model.remove(v)
            for other in self.model.templates():
                self._rewrite(other)
            self.changed()
            self.fill_tree(("folder", FOLDER_TEMPLATES if v.is_template else FOLDER_CUSTOM))
            return True
        if k == "event":
            item, e = v
            if not ask(self, MSG_DELETE.format(name=e.name)):
                return False
            gone = [a for a in e.bound]
            item.events.remove(e)
            for a in gone:
                self.model.restore[(item.name.lower(), a.tagname.lower(), a.attribute.upper())] = a.original
            self._rewrite(item)
            self.changed()
            self.fill_tree(item)
            return True
        return False

    def _rewrite(self, item):
        if item is not None and item.is_template:
            W.rewrite_template(self.model, item, self.template_file(item))

    def connect_event(self, name=None):
        """Connect to Custom Event: the tag's event in the item (its name the tag's), the URL of it in the template"""
        item, t = self.selected_item(), self.selected_tag()
        if item is None or t is None:
            return None
        e = self.model.connect_event(item, t, name)
        self._rewrite(item)
        self.changed()
        self.fill_tree(item)
        self.select_tag(t.name, t.attribute)
        return e

    def connect_item(self, target=None):
        """Connect to WebItem: the dialog of the WebItems (target: the tests' choice, by name)"""
        item, t = self.selected_item(), self.selected_tag()
        if item is None or t is None:
            return None
        if target is None:
            c = self.model.connection(item, t)
            self.dialog = dlg = ConnectDialog(self, c[1] if c and c[0] == "item" else None)
            if dlg.exec() != QDialog.DialogCode.Accepted:
                return None
            target = dlg.chosen()
        elif isinstance(target, str):
            target = self.model.item(target)
        if target is None:
            return None
        self.model.connect_item(item, t, target)
        self._rewrite(item)
        self.changed()
        self.fill_tree(item)
        self.select_tag(t.name, t.attribute)
        return target

    def disconnect(self):
        item, t = self.selected_item(), self.selected_tag()
        if item is None or t is None or self.model.connection(item, t) is None:
            return False
        self.model.disconnect(item, t)
        self._rewrite(item)
        self.changed()
        self.fill_tree(item)
        self.select_tag(t.name, t.attribute)
        return True

    def edit_template(self):
        item = self.selected_item()
        if item is None or not item.is_template:
            return False
        path = self.template_file(item)
        if not os.path.exists(path):
            tell(self, f"{MSG_NOTEMPLATE}\n{path}")
            return False
        return edit_file(path)

    def refresh_template(self):
        """Refresh HTML Template: the tags of the file again (changed outside), the connected URLs written in it"""
        item = self.selected_item()
        if item is None or not item.is_template:
            return False
        self._rewrite(item)
        self.fill_tree(item)
        return True

    def view_code(self, event=None):
        """View Code: the code window; on an event or a connected tag, its procedure (made when it is not there)"""
        cw = self.main.open_code(self.module)
        k, v = self.selection()
        proc = None
        if event:
            proc = f"{self.selected_item().name}_{event}"
        elif k == "event":
            proc = f"{v[0].name}_{v[1].name}"
        elif k == "item":
            t = self.selected_tag()
            c = self.model.connection(v, t) if t is not None else None
            if c is not None and c[0] == "event":
                proc = f"{v.name}_{c[1].name}"
        if proc and cw is not None and hasattr(cw, "obj_box"):
            obj, _, ev = proc.partition("_")
            cw.fill_objects()
            i = cw.obj_box.findText(obj, Qt.MatchFlag.MatchFixedString)
            if i >= 0:
                cw.obj_box.setCurrentIndex(i)
                cw._fill_procs(cw.obj_box.itemText(i))
                j = cw.proc_box.findText(ev, Qt.MatchFlag.MatchFixedString)
                if j >= 0:
                    cw.proc_box.setCurrentIndex(j)
                    cw._proc_chosen(j)
        return cw

    # ------------------------------------------------------------ Cut / Copy / Paste of a Custom WebItem
    clip = None                                 # (one clipboard of WebItems for the designers of the IDE)

    def can_paste(self):
        k, v = self.selection()
        return WebClassDesigner.clip is not None and (k in ("webclass", "folder") or (k == "item" and not v.is_template))

    def copy(self):
        """Copy of a Custom WebItem (with its custom events)"""
        k, v = self.selection()
        if k != "item" or v.is_template:
            return None
        import copy as _copy
        c = _copy.deepcopy(v)
        c.bound = []
        c.events = [e for e in c.events if e.custom]
        WebClassDesigner.clip = c
        self._selected()
        return c

    def cut(self):
        k, v = self.selection()
        c = self.copy()
        if c is None:
            return None
        self.model.remove(v)
        for other in self.model.templates():
            self._rewrite(other)
        self.changed()
        self.fill_tree(("folder", FOLDER_CUSTOM))
        return c

    def paste(self, name=None):
        """Paste: a new Custom WebItem like the one copied, its name the next WebItemN (VB6: WebItem2), in rename"""
        if not self.can_paste():
            return None
        import copy as _copy
        c = _copy.deepcopy(WebClassDesigner.clip)
        c.name = name or self.model.unique("WebItem1")
        c.dispid = self.model.next_dispid()
        c.diid = W.new_guid()
        self.model.items.append(c)
        self.changed()
        self.fill_tree(c)
        if name is None:
            self.tree.editItem(self.tree.currentItem(), 0)
        return c

    # ------------------------------------------------------------ Start IIS / Stop IIS
    def iis_running(self):
        r = getattr(self.main, "runner", None)
        return r is not None and r.state != "design" and getattr(r, "webclass_start", None) is not None

    def start_iis(self):
        """Start IIS (VB6: the web server of the machine): the web server of LinBASIC with the project's WebClasses,
        without a browser"""
        old = os.environ.get("LBSTUDIO_BROWSER")
        os.environ["LBSTUDIO_BROWSER"] = "none"
        try:
            self.start()
        finally:
            from PyQt6.QtCore import QTimer
            QTimer.singleShot(15000, lambda: os.environ.__setitem__("LBSTUDIO_BROWSER", old) if old is not None
                              else os.environ.pop("LBSTUDIO_BROWSER", None))

    def stop_iis(self):
        if self.iis_running():
            self.stop()

    def start(self):
        run = getattr(self.main, "run_start", None)
        if run is not None:
            run()

    def stop(self):
        end = getattr(self.main, "run_end", None)
        if end is not None:
            end()

    # ------------------------------------------------------------ the Properties window
    def props_provider(self):
        return WcProps(self)


class WcProps:
    """the properties of the WebClass or of a WebItem for the Properties window (VB6 DEV-57: "WebClass1 IWebClass":
    (Name), NameInURL, Public, StateManagement; "Page1 IWebItem": (Name), ReScanReplacements, TagPrefix)"""

    def __init__(self, designer):
        self.d = designer
        k, v = designer.selection()
        self.item = designer.selected_item() if k in ("item", "event") else None
        from . import vbprops as V
        V.ENUMS.setdefault("wcstate", [(n, t) for n, t in W.STATES])
        if self.item is None:
            self.rows = [V.P("(Name)", "name"), V.P("NameInURL", "string", ""), V.P("Public", "bool", True),
                         V.P("StateManagement", "enum", 1, "wcstate")]
        else:
            self.rows = [V.P("(Name)", "name"), V.P("ReScanReplacements", "bool", False), V.P("TagPrefix", "string", "WC@")]

    def label(self):
        return f"{self.item.name} IWebItem" if self.item is not None else f"{self.d.model.name} IWebClass"

    def title(self):
        return self.item.name if self.item is not None else self.d.model.name

    def editable(self, p):
        return p.name != "Public"

    def value(self, p):
        m, it = self.d.model, self.item
        if it is None:
            return {"(Name)": self.d.module.name, "NameInURL": m.nameinurl, "Public": True,
                    "StateManagement": m.state}.get(p.name)
        return {"(Name)": it.name, "ReScanReplacements": it.rescan, "TagPrefix": it.token}.get(p.name)

    def set(self, p, value):
        """a value typed in the Properties window: the error text, or None"""
        m, it, d = self.d.model, self.item, self.d
        if it is None:
            if p.name == "(Name)":
                return d.main.rename_module(d.module, value) if hasattr(d.main, "rename_module") else None
            if p.name == "NameInURL":
                v = str(value).strip()
                if not v:
                    return "Invalid property value"
                m.nameinurl = v
                for t in m.templates():         # (the URLs of the connected tags have it)
                    d._rewrite(t)
            elif p.name == "StateManagement":
                m.state = int(value)
            d.changed()
            return None
        if p.name == "(Name)":
            err = d.rename(it, str(value).strip())
            if not err:
                d.fill_tree(it)
            return err
        if p.name == "ReScanReplacements":
            it.rescan = bool(value)
        elif p.name == "TagPrefix":
            v = str(value)
            if not v:
                return "Invalid property value"
            it.token = v
        d.changed()
        return None
