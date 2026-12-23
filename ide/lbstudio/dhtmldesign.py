"""The DHTML Page designer of a DHTML Application, as VB6's (Phase 61; VB6 oracle VB-TESTS/DEV-61: the designer of a
new DHTML Application, a1 / a2s): two toolbars (Paragraph Style, Font, size, Bold / Italic / Underline, the
alignments; Properties, Launch Editor, Wrap selection in <SPAN> / <DIV>, Make selection into link, Table, Show
Details, Show Table Borders, Absolute Position, Absolute Position Mode, Order), the tools of the HTML tab (Button ...
List: VB6's 16, the HTML VB6's designer inserts, an ID of their own), the tree of the page's elements on the left and
the page on the right, edited where it is shown (WYSIWYG: Qt WebEngine with the page in design mode - Chromium, as
VB6's designer edits it in MSHTML; the AppImage and the IDE of Windows have it since Phase 61 part 3 - PyQt6-WebEngine,
PyQtWebEngine 5.15 under the names of PyQt6: lbstudio.qt5_webengine). Where Qt WebEngine is not there (a PyQt without
its module, LBSTUDIO_DHTML_ENGINE=source) the page is edited as HTML text, with the same tree, tools and properties.
The Properties window shows the page ((Name), AsyncLoad,
BuildFile, id, Public, SourceFile), the document (HTMLDocument) or the element chosen as VB6 shows it: "(Id)" and
the properties of its dispinterface in the Internet Explorer chosen in Tools > Options (Phase 61 part 2, DEV-61b:
the rule of VB6's list, observed on XP / IE 7 and Windows 7 / IE 11). SourceFile as VB6 SP6 handles it (New / Open,
BuildFile, no .dsx, "File Changed" when another program changes it). The .Dsr and the HTML (.dsx or the
SourceFile): dhtmlmodel.py."""
import json
import os

from PyQt6.QtCore import QPoint, QRectF, QSize, Qt, QTimer, pyqtSignal
from PyQt6.QtGui import QColor, QFont, QIcon, QPainter, QPen, QPixmap
from PyQt6.QtWidgets import (QButtonGroup, QCheckBox, QComboBox, QDialog, QDialogButtonBox, QFileDialog, QGridLayout,
                             QHBoxLayout, QLabel, QLineEdit, QMenu, QMessageBox, QPlainTextEdit, QPushButton,
                             QRadioButton, QSplitter, QStyle, QToolBar, QToolButton, QTreeWidget, QTreeWidgetItem,
                             QVBoxLayout, QWidget)

from . import dhtmlmodel as M

TITLE = "Microsoft DHTML Page Designer"
MSG_NOFILE = "You must enter a file name if you want to store your HTML in an external file."
MSG_NEEDFILE = ("You cannot launch an editor if your page is saved as part of the VB project.  Click  the DHTML Page "
                "Properties toolbar icon  to save your page to a new, external file.")
TITLE_NEEDFILE = "HTML File needed"
MSG_BADID = "Invalid property value"
MSG_SAMEID = "An element with this ID already exists"
# (VB6 SP6 on XP, VB-TESTS/DEV-61b: the designer asks this, titled "File Changed", when another program changed the
# SourceFile; Yes reloads it)
MSG_RELOAD = "Reload changed HTML file?"
TITLE_RELOAD = "File Changed"
ROLE = Qt.ItemDataRole.UserRole
PARAGRAPH = [("Normal", "P"), ("Formatted", "PRE"), ("Address", "ADDRESS"), ("Heading 1", "H1"), ("Heading 2", "H2"),
             ("Heading 3", "H3"), ("Heading 4", "H4"), ("Heading 5", "H5"), ("Heading 6", "H6"),
             ("Numbered List", "OL"), ("Bulleted List", "UL"), ("Directory List", "DIR"), ("Menu List", "MENU"),
             ("Definition Term", "DT"), ("Definition", "DD")]


def ask(parent, text, title=TITLE):
    """Yes / No of the designer (a test puts its own answer here)"""
    return QMessageBox.question(parent, title, text) == QMessageBox.StandardButton.Yes


def tell(parent, text):
    QMessageBox.warning(parent, TITLE, text)


def choose_file(parent, start, save=True):
    """the SourceFile (a test puts its own here)"""
    f = QFileDialog.getSaveFileName if save else QFileDialog.getOpenFileName
    path, _ = f(parent, "Create HTML file" if save else "Open", start, "HTML Files (*.htm *.html);;All Files (*)")
    return path


def web_engine():
    """Qt WebEngine's view when the IDE has it (LBSTUDIO_DHTML_ENGINE=source: the HTML text)"""
    if os.environ.get("LBSTUDIO_DHTML_ENGINE", "") == "source":
        return None
    try:
        from PyQt6 import QtWebEngineWidgets    # noqa: F401
        from PyQt6 import QtWebEngineCore
    except Exception:                           # noqa: BLE001 - no Qt WebEngine (a PyQt without its module)
        return None
    # (PyQt5: only as lbstudio.qt5_webengine loaded it, before the QApplication - the page in QtWebEngineCore)
    return True if hasattr(QtWebEngineCore, "QWebEnginePage") else None


# ---------------------------------------------------------------------------------------------------- the tools' pictures
def tool_icon(tool, size=24):
    """the picture of a tool of the HTML tab (our own drawings of what the tool inserts)"""
    pm = QPixmap(size, size)
    pm.fill(Qt.GlobalColor.transparent)
    p = QPainter(pm)
    p.scale(size / 24.0, size / 24.0)
    p.setPen(QPen(QColor("#303030"), 1))
    white, grey = QColor("#FFFFFF"), QColor("#D4D0C8")
    f = QFont()
    f.setPixelSize(8)
    p.setFont(f)
    if tool == "Pointer":
        from PyQt6.QtGui import QPolygonF
        from PyQt6.QtCore import QPointF
        p.setBrush(QColor("#000000"))
        p.drawPolygon(QPolygonF([QPointF(7, 3), QPointF(7, 19), QPointF(11, 15), QPointF(14, 21), QPointF(16, 20),
                                 QPointF(13, 14), QPointF(18, 14)]))
    elif tool in ("Button", "SubmitButton", "ResetButton"):
        p.setBrush(grey)
        p.drawRect(QRectF(2, 7, 20, 10))
        p.drawText(QRectF(2, 7, 20, 10), Qt.AlignmentFlag.AlignCenter, {"Button": "", "SubmitButton": "S",
                                                                         "ResetButton": "R"}[tool])
    elif tool in ("TextField", "PasswordField", "FileUpload"):
        p.setBrush(white)
        p.drawRect(QRectF(2, 7, 20 if tool != "FileUpload" else 13, 10))
        p.drawText(QRectF(3, 7, 14, 10), Qt.AlignmentFlag.AlignVCenter, "ab" if tool == "TextField" else "**"
                   if tool == "PasswordField" else "")
        if tool == "FileUpload":
            p.setBrush(grey)
            p.drawRect(QRectF(16, 7, 6, 10))
    elif tool in ("TextArea", "List"):
        p.setBrush(white)
        p.drawRect(QRectF(3, 3, 18, 18))
        for y in (7, 11, 15):
            p.drawLine(6, y, 15, y)
        p.setBrush(grey)
        p.drawRect(QRectF(17, 3, 4, 18))
    elif tool == "Option":
        p.setBrush(white)
        p.drawEllipse(QRectF(6, 6, 12, 12))
        p.setBrush(QColor("#000000"))
        p.drawEllipse(QRectF(10, 10, 4, 4))
    elif tool == "Checkbox":
        p.setBrush(white)
        p.drawRect(QRectF(6, 6, 12, 12))
        p.drawLine(8, 12, 11, 15)
        p.drawLine(11, 15, 16, 8)
    elif tool == "Select":
        p.setBrush(white)
        p.drawRect(QRectF(2, 7, 20, 10))
        p.setBrush(grey)
        p.drawRect(QRectF(15, 7, 7, 10))
    elif tool in ("Image", "InputImage"):
        p.setBrush(QColor("#80C0FF"))
        p.drawRect(QRectF(3, 4, 18, 16))
        p.setBrush(QColor("#30A030"))
        p.drawEllipse(QRectF(6, 8, 6, 6))
        if tool == "InputImage":
            p.setPen(QPen(QColor("#000000"), 2))
            p.drawRect(QRectF(3, 4, 18, 16))
    elif tool == "Hyperlink":
        p.setPen(QPen(QColor("#0000C0"), 1))
        f.setPixelSize(12)
        f.setUnderline(True)
        p.setFont(f)
        p.drawText(QRectF(0, 2, 24, 20), Qt.AlignmentFlag.AlignCenter, "A")
    elif tool == "HorizontalRule":
        p.setPen(QPen(QColor("#808080"), 2))
        p.drawLine(2, 12, 22, 12)
    elif tool == "HiddenField":
        p.setPen(QPen(QColor("#808080"), 1, Qt.PenStyle.DashLine))
        p.drawRect(QRectF(2, 7, 20, 10))
    p.end()
    return QIcon(pm)


class SaveModeDialog(QDialog):
    """Properties (the designer's): Save Mode - the HTML in the project (.dsx) or in an external file (SourceFile)"""

    def __init__(self, parent, source):
        super().__init__(parent)
        self.setWindowTitle("Properties")
        v = QVBoxLayout(self)
        v.addWidget(QLabel("Save Mode"))
        self.internal = QRadioButton("Save HTML as part of the VB project")
        self.external = QRadioButton("Save HTML in an external file:")
        v.addWidget(self.internal)
        v.addWidget(self.external)
        row = QHBoxLayout()
        self.path = QLineEdit(source)
        row.addWidget(self.path, 1)
        b = QPushButton("Open...")
        b.clicked.connect(lambda: self._pick(False))
        row.addWidget(b)
        b = QPushButton("New...")
        b.clicked.connect(lambda: self._pick(True))
        row.addWidget(b)
        v.addLayout(row)
        (self.external if source else self.internal).setChecked(True)
        self.new = None                         # (a path typed: the file's page when there is one)
        bb = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        bb.accepted.connect(self._ok)
        bb.rejected.connect(self.reject)
        v.addWidget(bb)

    def _pick(self, new):
        p = choose_file(self, os.path.dirname(self.path.text()) or os.getcwd(), save=new)
        if p:
            self.path.setText(p)
            self.external.setChecked(True)
            self.new = new                      # (New...: the page goes into the file; Open...: the file's page)

    def _ok(self):
        if self.external.isChecked() and not self.path.text().strip():
            tell(self, MSG_NOFILE)
            return
        self.accept()

    def source(self):
        return self.path.text().strip() if self.external.isChecked() else ""


# ---------------------------------------------------------------------------------------------------- Qt WebEngine
# the designer's script, in a world of its own (the page's own scripts do not run in the designer): design mode, the
# DOM sent to the IDE after each change (console messages "__lbd:" + JSON), the element clicked, the tools placed, the
# commands; the selection is drawn by a style sheet of the document (adoptedStyleSheets), not in the page's HTML
DESIGN_JS = r"""
(function () {
if (window.__lbd) { window.__lbd.base(); return; }
var D = window.__lbd = {tool: null};
document.designMode = 'on';
try { document.execCommand('defaultParagraphSeparator', false, 'p'); } catch (e) {}
function post(k, v) { console.log('__lbd:' + JSON.stringify([k, v])); }
function js(n) {
  if (n.nodeType == 1) {
    var a = [], k = [];
    for (var i = 0; i < n.attributes.length; i++) a.push([n.attributes[i].name, n.attributes[i].value]);
    for (var c = n.firstChild; c; c = c.nextSibling) { var j = js(c); if (j) k.push(j); }
    return ['e', n.tagName, a, k];
  }
  if (n.nodeType == 3) return ['t', n.data];
  if (n.nodeType == 8) return ['c', n.data];
  return null;
}
function path(el) {
  var p = [];
  while (el && el !== document.documentElement) {
    var par = el.parentElement;
    if (!par) return null;
    p.unshift(Array.prototype.indexOf.call(par.children, el));
    el = par;
  }
  return el ? p : null;
}
function at(p) { var el = document.documentElement; for (var i = 0; i < p.length && el; i++) el = el.children[p[i]]; return el; }
var pending = false;
function dom() { pending = false; post('dom', js(document.documentElement)); }
new MutationObserver(function () { if (!pending) { pending = true; setTimeout(dom, 0); } })
  .observe(document, {subtree: true, childList: true, attributes: true, characterData: true});
D.base = function () { post('base', js(document.documentElement)); };
D.flush = function (n) { if (pending) dom(); post('flushed', n); };
var sheet = new CSSStyleSheet(), bsheet = new CSSStyleSheet(), dsheet = new CSSStyleSheet();
document.adoptedStyleSheets = [sheet, bsheet, dsheet];
var G = 'font: 9px monospace; color: #000; background: #ffffc0; border: 1px solid #808080; padding: 0 2px; margin: 0 1px;';
var tags = ['div', 'span', 'table', 'form', 'a', 'b', 'i', 'u', 'font', 'strong', 'em', 'h1', 'h2', 'h3', 'h4', 'h5', 'h6',
            'ul', 'ol', 'li', 'pre', 'address', 'blockquote', 'center', 'label'], glyphs = '';
for (var i = 0; i < tags.length; i++)
  glyphs += tags[i] + '::before{content:"' + tags[i] + '";' + G + '} ' + tags[i] + '::after{content:"/' + tags[i] + '";' + G + '} ';
glyphs += 'p::before{content:"\\2759";' + G + '} p::after{content:"\\00b6";' + G + '}';
D.details = function (on) { dsheet.replaceSync(on ? glyphs : ''); };
function selector(p) { var s = 'html'; for (var i = 0; i < p.length; i++) s += ' > :nth-child(' + (p[i] + 1) + ')'; return s; }
D.show = function (p) { sheet.replaceSync(p && p.length > 1 ? selector(p) + '{outline: 1px dashed #0000c0 !important; outline-offset: 1px}' : ''); };
D.borders = function (on) { bsheet.replaceSync(on ? 'table, td, th {border: 1px dotted #808080}' : ''); };
function pick(el) {
  if (el && el.nodeType != 1) el = el.parentElement;
  if (!el || el === document.documentElement) el = document.body;
  var p = path(el);
  if (p) { D.show(p); post('sel', p); }
}
document.addEventListener('mousedown', function (e) {
  if (D.tool) {
    e.preventDefault(); e.stopPropagation();
    var t = D.tool; D.tool = null;
    post('place', [t, e.clientX, e.clientY, e.pageX, e.pageY]);
  }
}, true);
document.addEventListener('click', function (e) {
  pick(e.target);
  var t = e.target.nodeType == 1 ? e.target : e.target.parentElement;
  if (t && (t.closest('a') || t.type == 'submit' || t.type == 'image' || t.type == 'reset' || t.type == 'checkbox' || t.type == 'radio')) e.preventDefault();
}, true);
document.addEventListener('dblclick', function (e) { var t = e.target.nodeType == 1 ? e.target : e.target.parentElement; post('dbl', path(t)); }, true);
document.addEventListener('keyup', function (e) { var s = getSelection(); if (s.focusNode) pick(s.focusNode); }, true);
document.addEventListener('submit', function (e) { e.preventDefault(); }, true);
D.select = function (p) {
  var el = p ? at(p) : null;
  D.show(p);
  if (el && el !== document.body && document.body.contains(el)) {
    var r = document.createRange(); r.selectNode(el);
    var s = getSelection(); s.removeAllRanges(); s.addRange(r);
    if (el.scrollIntoViewIfNeeded) el.scrollIntoViewIfNeeded();
  }
};
D.insert = function (html, x, y) {
  var s = getSelection(), r = null;
  if (x !== null && x !== undefined) r = document.caretRangeFromPoint(x, y);
  if (!r && s.rangeCount && document.body.contains(s.getRangeAt(0).commonAncestorContainer)) r = s.getRangeAt(0);
  if (!r) { r = document.createRange(); r.selectNodeContents(document.body); r.collapse(false); }
  r = r.cloneRange(); r.collapse(false);
  var f = r.createContextualFragment(html), last = f.lastChild;
  r.insertNode(f);
  if (last) { var q = document.createRange(); q.setStartAfter(last); q.collapse(true); s.removeAllRanges(); s.addRange(q); }
};
D.setattr = function (p, k, v) { var el = at(p); if (!el) return; if (v === null) el.removeAttribute(k); else el.setAttribute(k, v); };
D.settext = function (p, t) { var el = at(p); if (el) el.textContent = t; };
D.remove = function (p) { var el = at(p); if (el && el !== document.body) el.parentNode.removeChild(el); };
D.cmd = function (c, a) { document.execCommand(c, false, a === undefined ? null : a); };
D.wrap = function (tag) {
  var s = getSelection(); if (!s.rangeCount || s.isCollapsed) return false;
  var r = s.getRangeAt(0), el = document.createElement(tag);
  el.appendChild(r.extractContents()); r.insertNode(el);
  pick(el); return true;
};
D.table = function (op) {
  var s = getSelection(), n = s.focusNode; if (n && n.nodeType != 1) n = n.parentElement;
  var cell = n ? n.closest('td,th') : null, row = cell ? cell.parentElement : null;
  if (op == 'row' && row) { var nr = row.cloneNode(true); for (var i = 0; i < nr.cells.length; i++) nr.cells[i].innerHTML = ''; row.parentNode.insertBefore(nr, row.nextSibling); }
  else if (op == 'col' && cell) { var idx = cell.cellIndex, t = cell.closest('table'); for (var i = 0; i < t.rows.length; i++) { var c = t.rows[i].insertCell(Math.min(idx + 1, t.rows[i].cells.length)); } }
  else if (op == 'cell' && row) row.insertCell(cell.cellIndex + 1);
  else if (op == 'delrow' && row) row.parentNode.removeChild(row);
  else if (op == 'delcol' && cell) { var idx = cell.cellIndex, t = cell.closest('table'); for (var i = 0; i < t.rows.length; i++) if (t.rows[i].cells[idx]) t.rows[i].deleteCell(idx); }
};
D.pos = function (p) { var el = at(p); if (!el) return null; var b = el.getBoundingClientRect(); return [Math.round(b.left + scrollX), Math.round(b.top + scrollY)]; };
D.base();
})();
"""


def _page_class():
    from PyQt6.QtWebEngineCore import QWebEnginePage

    class DesignPage(QWebEnginePage):
        def __init__(self, designer, parent=None):
            super().__init__(parent)
            self.d = designer
            self.loading = False

        def javaScriptConsoleMessage(self, level, msg, line, src):
            if msg.startswith("__lbd:"):
                try:
                    self.d._msg(json.loads(msg[6:]))
                except Exception:               # noqa: BLE001 - a message that does not parse: none
                    import traceback
                    traceback.print_exc()

        def acceptNavigationRequest(self, url, kind, main_frame):
            return self.loading or not main_frame   # (no link followed in the designer)

        def createWindow(self, kind):
            return None
    return DesignPage


class WebEngine:
    """the page shown and edited by Qt WebEngine"""

    def __init__(self, designer):
        from PyQt6.QtWebEngineCore import QWebEngineScript, QWebEngineSettings
        from PyQt6.QtWebEngineWidgets import QWebEngineView
        self.d = designer
        self.world = QWebEngineScript.ScriptWorldId.ApplicationWorld
        self.view = QWebEngineView()
        self.page = _page_class()(designer, self.view)
        self.view.setPage(self.page)
        s = self.page.settings()
        s.setAttribute(QWebEngineSettings.WebAttribute.JavascriptEnabled, False)
        s.setAttribute(QWebEngineSettings.WebAttribute.LocalContentCanAccessFileUrls, True)
        self.view.setContextMenuPolicy(Qt.ContextMenuPolicy.NoContextMenu)
        self.page.loadFinished.connect(self._loaded)
        self.widget = self.view

    def load(self, text, base):
        from PyQt6.QtCore import QUrl
        self.page.loading = True
        self.view.setHtml(text, QUrl.fromLocalFile(base.rstrip("/") + "/"))

    def _loaded(self, ok):
        self.page.loading = False
        self.run(DESIGN_JS)
        self.run(f"__lbd.borders({'true' if self.d.model.props['ShowBorder'] else 'false'})")
        self.run(f"__lbd.details({'true' if self.d.show_detail else 'false'})")

    def run(self, js, cb=None):
        if cb is None:
            self.page.runJavaScript(js, self.world)
        else:
            self.page.runJavaScript(js, self.world, cb)

    def call(self, fn, *args):
        self.run(f"__lbd.{fn}(" + ",".join(json.dumps(a) for a in args) + ")")

    def select(self, path):
        self.call("select", path)

    def insert(self, html, x=None, y=None):
        self.call("insert", html, x, y)

    def set_attr(self, path, name, value):
        self.call("setattr", path, name, value)

    def set_text(self, path, text):
        self.call("settext", path, text)

    def remove(self, path):
        self.call("remove", path)

    def command(self, name, arg=None):
        self.call("cmd", name, arg)

    def wrap(self, tag):
        self.call("wrap", tag)

    def table(self, op):
        self.call("table", op)

    def set_tool(self, tool):
        self.run(f"__lbd.tool = {json.dumps(tool)}")

    def borders(self, on):
        self.call("borders", bool(on))

    def details(self, on):
        self.call("details", bool(on))

    def flush(self, n):
        self.call("flush", n)

    def can_format(self):
        return True


class SourceEngine:
    """the page as HTML text (no Qt WebEngine): the text written as VB6's designer writes the page; a change in it
    read back; the tools insert their HTML at the caret"""

    def __init__(self, designer):
        self.d = designer
        self.view = QPlainTextEdit()
        self.view.setLineWrapMode(QPlainTextEdit.LineWrapMode.NoWrap)
        f = QFont("Courier New")
        f.setStyleHint(QFont.StyleHint.TypeWriter)
        self.view.setFont(f)
        self.timer = QTimer(self.view)
        self.timer.setSingleShot(True)
        self.timer.setInterval(400)
        self.timer.timeout.connect(self._read)
        self.view.textChanged.connect(lambda: None if self.busy else self.timer.start())
        self.busy = False
        self.widget = self.view

    def load(self, text, base):
        self.busy = True
        self.view.setPlainText(text.replace("\r\n", "\n"))
        self.busy = False
        QTimer.singleShot(0, lambda: self.d._msg(["base", None]))

    def _read(self):
        self.d._msg(["dom", None])

    def text(self):
        return self.view.toPlainText()

    def _rewrite(self):
        self.busy = True
        self.view.setPlainText(M.serialize(self.d.root).replace("\r\n", "\n"))
        self.busy = False
        self.d._msg(["dom", None])

    def select(self, path):
        n = M.at_path(self.d.root, path)
        if n is not None and n.id:
            c = self.view.document().find(f"id={n.id}")
            if c.isNull():
                c = self.view.document().find(f'id="{n.id}"')
            if not c.isNull():                  # (the caret after the element's tag: a tool inserts there)
                end = self.view.document().find(">", c.selectionEnd())
                if not end.isNull():
                    c = end
                c.clearSelection()
                self.view.setTextCursor(c)

    def insert(self, html, x=None, y=None):
        self.view.insertPlainText(html)
        self.timer.stop()
        self._read()

    def set_attr(self, path, name, value):
        n = M.at_path(self.d.root, path)
        if n is not None:
            n.set(name, value)
            self._rewrite()

    def set_text(self, path, text):
        n = M.at_path(self.d.root, path)
        if n is not None:
            n.children = []
            n.add(M.Node("text", text=text))
            self._rewrite()

    def remove(self, path):
        n = M.at_path(self.d.root, path)
        if n is not None and n.parent is not None and n.tag != "BODY":
            n.parent.children.remove(n)
            self._rewrite()

    def command(self, name, arg=None):
        pass

    def wrap(self, tag):
        c = self.view.textCursor()
        if c.hasSelection():
            t = c.selectedText().replace("\u2029", "\n")
            c.insertText(f"<{tag}>{t}</{tag}>")

    def table(self, op):
        pass

    def set_tool(self, tool):
        pass

    def details(self, on):
        pass

    def borders(self, on):
        pass

    def flush(self, n):
        self.timer.stop()
        self._read()
        self.d._msg(["flushed", n])

    def can_format(self):
        return False


# ---------------------------------------------------------------------------------------------------- the designer
class DhtmlDesigner(QWidget):
    modified = pyqtSignal(object)
    selection_changed = pyqtSignal(object, object)

    def __init__(self, main, module):
        super().__init__()
        self.main = main
        self.module = module
        self.model = M.PageModel(module.sf)
        S = getattr(main, "S", None)
        try:
            M.set_ie(S["dhtml_ie"] if S is not None else "11")
        except Exception:                       # noqa: BLE001 - settings without it: IE 11
            M.set_ie("11")
        cp = getattr(getattr(module, "project", None), "encoding", None) or "cp1252"
        M.CHARSET = "windows-" + cp[2:] if str(cp).lower().startswith("cp") and cp[2:].isdigit() else "windows-1252"
        self.pending_raw = {}                   # (Qt WebEngine) the start tags of the tools just inserted
        self.html0 = M.read_html(module)
        self.root = M.parse(self.html0)
        self.base_text = M.serialize(self.root)
        self.ready = False
        self.sel = None                         # the path of the element chosen (None: the page)
        self.flushed = set()
        self._n = 0
        self.show_detail = bool(self.model.props["ShowDetail"])
        self.watcher = None
        v = QVBoxLayout(self)
        v.setContentsMargins(0, 0, 0, 0)
        v.setSpacing(0)
        self.acts = {}
        v.addWidget(self._format_bar())
        v.addWidget(self._design_bar())
        sp = QSplitter(Qt.Orientation.Horizontal)
        sp.addWidget(self._toolbox())
        self.tree = QTreeWidget()
        self.tree.setHeaderHidden(True)
        self.tree.currentItemChanged.connect(lambda *a: self._tree_chosen())
        self.tree.itemDoubleClicked.connect(lambda it, c: self.view_code())
        self.tree.setContextMenuPolicy(Qt.ContextMenuPolicy.CustomContextMenu)
        self.tree.customContextMenuRequested.connect(self._tree_menu)
        sp.addWidget(self.tree)
        self.engine = WebEngine(self) if web_engine() else SourceEngine(self)
        sp.addWidget(self.engine.widget)
        sp.setSizes([56, 200, 620])
        sp.setStretchFactor(2, 1)
        v.addWidget(sp, 1)
        self.surface = self.engine.widget
        self.tree_timer = QTimer(self)
        self.tree_timer.setSingleShot(True)
        self.tree_timer.setInterval(150)
        self.tree_timer.timeout.connect(self.fill_tree)
        self.fill_tree()
        self._watch()
        self.engine.load(self.html0.decode("cp1252", "replace"), self.base_dir())

    # ------------------------------------------------------------ the bars
    def _btn(self, bar, key, tip, fn, text=None, icon=None, checkable=False):
        a = bar.addAction(tip if text is None else text, fn)
        a.setToolTip(tip)
        if icon is not None:
            a.setIcon(self.style().standardIcon(icon))
        a.setCheckable(checkable)
        self.acts[key] = a
        return a

    def _format_bar(self):
        tb = QToolBar()
        self.para = QComboBox()
        self.para.addItems([t for t, _ in PARAGRAPH])
        self.para.setToolTip("Paragraph Style")
        self.para.activated.connect(lambda i: self.paragraph(PARAGRAPH[i][0]))
        tb.addWidget(self.para)
        self.font_box = QComboBox()
        self.font_box.setEditable(True)
        self.font_box.addItems(["(Normal)", "Arial", "Courier New", "Times New Roman", "Verdana", "Tahoma", "Georgia"])
        self.font_box.setToolTip("Font")
        self.font_box.activated.connect(lambda i: self.font_name(self.font_box.itemText(i)))
        tb.addWidget(self.font_box)
        self.size_box = QComboBox()
        self.size_box.addItems(["", "1", "2", "3", "4", "5", "6", "7"])
        self.size_box.setToolTip("Font Size")
        self.size_box.activated.connect(lambda i: self.font_size(self.size_box.itemText(i)))
        tb.addWidget(self.size_box)
        tb.addSeparator()
        for key, tip, text in (("bold", "Bold", "B"), ("italic", "Italic", "I"), ("underline", "Underline", "U")):
            self._btn(tb, key, tip, lambda k=key: self.engine.command(k), text)
        tb.addSeparator()
        for key, tip, cmd in (("left", "Align Left", "justifyLeft"), ("center", "Center", "justifyCenter"),
                              ("right", "Align Right", "justifyRight")):
            self._btn(tb, key, tip, lambda c=cmd: self.engine.command(c), tip.split()[-1][0] if key != "center" else "C")
        return tb

    def _design_bar(self):
        tb = QToolBar()
        P = QStyle.StandardPixmap
        self._btn(tb, "props", "Properties", self.page_properties, icon=P.SP_FileDialogDetailedView)
        self._btn(tb, "editor", "Launch Editor", self.launch_editor, icon=P.SP_DialogOpenButton)
        tb.addSeparator()
        self._btn(tb, "span", "Wrap selection in <SPAN>...</SPAN>", lambda: self.engine.wrap("SPAN"), "SPAN")
        self._btn(tb, "div", "Wrap selection in <DIV>...</DIV>", lambda: self.engine.wrap("DIV"), "DIV")
        self._btn(tb, "link", "Make selection into link", self.make_link, "Link")
        tb.addSeparator()
        b = QToolButton()
        b.setText("Table")
        b.setToolTip("Table Operations")
        m = QMenu(b)
        for text, op in (("Insert Table", "table"), ("Insert Ro&w", "row"), ("Insert Colu&mn", "col"),
                         ("Insert Ce&ll", "cell"), ("Delete R&ow", "delrow"), ("Delete Col&umn", "delcol")):
            m.addAction(text, lambda o=op: self.table(o))
        b.setMenu(m)
        b.setPopupMode(QToolButton.ToolButtonPopupMode.InstantPopup)
        tb.addWidget(b)
        self.table_menu = m
        tb.addSeparator()
        a = self._btn(tb, "detail", "Show Details", self.toggle_detail, "Details", checkable=True)
        a.setChecked(self.show_detail)
        a = self._btn(tb, "borders", "Show Table Borders", self.toggle_borders, "Borders", checkable=True)
        a.setChecked(bool(self.model.props["ShowBorder"]))
        tb.addSeparator()
        self._btn(tb, "abs", "Absolute Position", self.absolute, "Abs")
        a = self._btn(tb, "absmode", "Absolute Position Mode", self.toggle_absmode, "Abs Mode", checkable=True)
        a.setChecked(bool(self.model.props["AbsPos"]))
        b = QToolButton()
        b.setText("Order")
        b.setToolTip("Order")
        m = QMenu(b)
        for text, op in (("Bring to &Front", "front"), ("Send to &Back", "back"), ("Bring Fo&rward", "forward"),
                         ("Send Back&ward", "backward")):
            m.addAction(text, lambda o=op: self.order(o))
        b.setMenu(m)
        b.setPopupMode(QToolButton.ToolButtonPopupMode.InstantPopup)
        tb.addWidget(b)
        return tb

    def _toolbox(self):
        """the HTML tab of the Toolbox (VB6: the Toolbox has it while the designer is in front)"""
        w = QWidget()
        g = QGridLayout(w)
        g.setContentsMargins(2, 2, 2, 2)
        g.setSpacing(1)
        lab = QLabel("HTML")
        lab.setAlignment(Qt.AlignmentFlag.AlignCenter)
        lab.setFrameShape(QLabel.Shape.Panel)
        g.addWidget(lab, 0, 0, 1, 2)
        self.tools = QButtonGroup(self)
        self.tools.setExclusive(True)
        self.tool_buttons = {}
        for i, (tool, _, _) in enumerate(M.TOOLS):
            b = QToolButton()
            b.setIcon(tool_icon(tool))
            b.setIconSize(QSize(22, 22))
            b.setToolTip(tool)
            b.setCheckable(True)
            b.setAutoRaise(True)
            self.tools.addButton(b, i)
            self.tool_buttons[tool] = b
            b.clicked.connect(lambda on, t=tool: self._tool_clicked(t))
            b.installEventFilter(self)
            g.addWidget(b, 1 + i // 2, i % 2)
        g.setRowStretch(2 + len(M.TOOLS) // 2, 1)
        self.tool_buttons["Pointer"].setChecked(True)
        return w

    def eventFilter(self, obj, ev):
        from PyQt6.QtCore import QEvent
        if ev.type() == QEvent.Type.MouseButtonDblClick:     # a tool double-clicked: inserted at the caret
            tool = next((t for t, b in self.tool_buttons.items() if b is obj), None)
            if tool and tool != "Pointer":
                self.insert_tool(tool)
                return True
        return super().eventFilter(obj, ev)

    def _tool_clicked(self, tool):
        self.engine.set_tool(None if tool == "Pointer" else tool)

    def current_tool(self):
        i = self.tools.checkedId()
        return M.TOOLS[i][0] if i > 0 else None

    # ------------------------------------------------------------ the page
    def base_dir(self):
        return M.module_dir(self.module) or os.getcwd()

    def _msg(self, m):
        kind, v = m[0], m[1]
        if kind in ("base", "dom"):
            root = M.from_json(v) if isinstance(self.engine, WebEngine) else M.parse(self.engine.text())
            if root is None:
                return
            if isinstance(self.engine, WebEngine):
                self._keep_raw(root)
            self.root = root
            text = M.serialize(root)
            if kind == "base":
                self.ready = True
                self.base_text = text
                self.fill_tree()
            elif text != self.base_text:
                self.base_text = text
                self._store(text)
                self.tree_timer.start()
            if kind == "dom" and getattr(self, "_pending_select", None):
                self._select_pending()
        elif kind == "sel":
            self.sel = v
            self._show_sel()
        elif kind == "place":
            tool, x, y, px, py = v
            self._reset_tool()
            self.insert_tool(tool, x, y, px, py)
        elif kind == "dbl":
            self.sel = v
            self._show_sel()
            self.view_code()
        elif kind == "flushed":
            self.flushed.add(v)

    def _keep_raw(self, new):
        """the start tags MSHTML keeps (those of the elements whose attributes did not change, VB-TESTS/DEV-61b) moved
        to the tree read from Chromium's page"""
        pool = {}
        for n in self.root.walk():
            if n.kind == "el" and n.raw is not None:
                pool.setdefault(M.raw_key(n), []).append((n.raw, n.end))
        for k, v in self.pending_raw.items():
            pool.setdefault(k, []).extend(v)
        self.pending_raw = {}
        for n in new.walk():
            if n.kind == "el":
                lst = pool.get(M.raw_key(n))
                if lst:
                    n.raw, n.end = lst.pop(0)
        if self.root.raw is not None and new.raw is not None:
            new.text = self.root.text           # (Chromium drops the white space before <HEAD>)
        ob, nb = M.body_of(self.root), M.body_of(new)
        if ob is not None and nb is not None and nb.children and nb.children[-1].kind == "text" and \
                not nb.children[-1].text.strip(M.WS) and not (ob.children and ob.children[-1].kind == "text"):
            nb.children.pop()                   # (Chromium puts the white space after </HTML> into the BODY)

    def _store(self, text):
        """the page changed: its .dsx (and the SourceFile) to write"""
        from lbvc.designers import dsx_bytes
        b = M.to_bytes(text)
        self.module.dsx_data = dsx_bytes(b)
        src = self.model.props["SourceFile"]
        self.module.dhtml_external = (M.source_path(self.module, src), b) if src else None
        self.changed()

    def changed(self):
        self.module.dirty = True
        self.modified.emit(self.module)

    def sync_html(self, timeout=10.0):
        """what the page is now, in the module (before a save, F5, a test)"""
        import time
        from PyQt6.QtWidgets import QApplication
        t0 = time.time()
        while not self.ready and time.time() - t0 < timeout:
            QApplication.processEvents()
            time.sleep(0.01)
        self._n += 1
        n = self._n
        self.engine.flush(n)
        while n not in self.flushed and time.time() - t0 < timeout:
            QApplication.processEvents()
            time.sleep(0.01)
        if self.tree_timer.isActive():          # (the tree too: a page that changes faster than the timer -
            self.tree_timer.stop()              #  Chromium 140 of Qt WebEngine 6.12 - had it waiting)
            self.fill_tree()
        return n in self.flushed

    def html(self):
        return self.base_text

    def reload(self, data):
        """the page from other bytes (the SourceFile chosen, changed in an editor)"""
        self.html0 = data
        self.root = M.parse(data)
        self.ready = False
        self.engine.load(data.decode("cp1252", "replace"), self.base_dir())

    # ------------------------------------------------------------ the tree
    def fill_tree(self):
        self.tree.blockSignals(True)
        self.tree.clear()
        top = QTreeWidgetItem(["Document"])
        top.setIcon(0, self.style().standardIcon(QStyle.StandardPixmap.SP_FileIcon))
        top.setData(0, ROLE, None)
        f = top.font(0)
        f.setBold(True)
        top.setFont(0, f)
        self.tree.addTopLevelItem(top)
        top.setData(0, ROLE, [])               # (the document: its properties, VB6's "HTMLDocument")
        cur = top
        body = M.body_of(self.root)
        if body is not None:
            cur = self._add_items(top, body, cur) or cur
        top.setExpanded(True)
        self.tree.setCurrentItem(self._item_of(self.sel) or top)
        self.tree.blockSignals(False)

    def _add_items(self, parent, n, cur):
        it = QTreeWidgetItem([M.label_of(n)])
        it.setData(0, ROLE, M.path_of(self.root, n))
        if n.id:                                # (VB6: an element with an ID in bold)
            f = it.font(0)
            f.setBold(True)
            it.setFont(0, f)
        parent.addChild(it)
        for c in n.children:
            if c.kind == "el" and c.tag not in M.NOT_IN_TREE:
                self._add_items(it, c, cur)
        it.setExpanded(True)
        return None

    def _item_of(self, path):
        if path is None:
            return None
        found = [None]

        def walk(x):
            if x.data(0, ROLE) == path and found[0] is None:
                found[0] = x
            for i in range(x.childCount()):
                walk(x.child(i))
        for i in range(self.tree.topLevelItemCount()):
            walk(self.tree.topLevelItem(i))
        return found[0]

    def tree_lines(self):
        """(the tests) the tree as text, two spaces a level"""
        out = []

        def walk(x, depth):
            out.append("  " * depth + x.text(0))
            for i in range(x.childCount()):
                walk(x.child(i), depth + 1)
        for i in range(self.tree.topLevelItemCount()):
            walk(self.tree.topLevelItem(i), 0)
        return out

    def _tree_chosen(self):
        it = self.tree.currentItem()
        self.sel = it.data(0, ROLE) if it is not None else None
        self.engine.select(self.sel)
        self._props()

    def _show_sel(self):
        self.tree.blockSignals(True)
        it = self._item_of(self.sel)
        if it is not None:
            self.tree.setCurrentItem(it)
        self.tree.blockSignals(False)
        self._props()

    def _props(self):
        self.selection_changed.emit(self, self.selected_node())
        props = getattr(self.main, "props", None)
        if props is not None and hasattr(props, "show_provider"):
            props.show_provider(self.module, self.props_provider())

    def selected_node(self):
        return M.at_path(self.root, self.sel) if self.sel is not None else None

    def select(self, what):
        """(the tests, the code) an element by its ID or path; None: the page"""
        self._pending_select = None
        if isinstance(what, str):
            n = next((x for x in self.root.walk() if x.kind == "el" and x.id.lower() == what.lower()), None)
            what = M.path_of(self.root, n) if n is not None else None
        self.sel = what
        self.engine.select(what)
        self._show_sel()
        return self.selected_node()

    def _tree_menu(self, pos):
        x = self.tree.itemAt(pos)
        if x is not None:
            self.tree.setCurrentItem(x)
        m = QMenu(self)
        n = self.selected_node()
        a = m.addAction("&Delete", self.delete)
        a.setEnabled(n is not None and n.tag not in ("BODY", "HTML", "HEAD"))
        m.addSeparator()
        m.addAction("&View Code", self.view_code)
        m.addAction("P&roperties", self.page_properties)
        m.popup(self.tree.viewport().mapToGlobal(pos))
        return m

    # ------------------------------------------------------------ the tools
    def _reset_tool(self):
        self.tool_buttons["Pointer"].setChecked(True)

    def insert_tool(self, tool, x=None, y=None, px=None, py=None):
        """the HTML of a tool with an ID of its own, where the page was clicked (x, y) or at the caret; in Absolute
        Position Mode at that place of the page (px, py)"""
        base, _ = M.TOOL_OF[tool]
        ident = M.unique_id(self.root, base)
        left = top = None
        if self.model.props["AbsPos"] and px is not None:
            left, top = px, py
        html = M.tool_html(tool, ident, left, top)
        if isinstance(self.engine, WebEngine):  # (the start tag kept as VB6's designer inserted it)
            for n in M.parse(html).walk():
                if n.kind == "el" and n.raw is not None and n.tag not in ("HTML", "HEAD", "BODY"):
                    probe = M.Node("el", n.tag, [[a, (M.ie_style(v) if a.lower() == "style" and v else v)]
                                                 for a, v in n.attrs])
                    self.pending_raw.setdefault(M.raw_key(probe), []).append((n.raw, n.end))
            html = M.dom_html(html)
        self.engine.insert(html, x, y)
        self._reset_tool()
        self.engine.set_tool(None)
        self._pending_select = ident            # (chosen once the page has it: the next DOM from the page)
        return ident

    def _select_pending(self):
        ident = getattr(self, "_pending_select", None)
        if ident and any(n.kind == "el" and n.id == ident for n in self.root.walk()):
            self.select(ident)

    def delete(self):
        n = self.selected_node()
        if n is None or n.tag in ("BODY", "HTML", "HEAD"):
            return False
        self.engine.remove(self.sel)
        self.sel = None
        return True

    # ------------------------------------------------------------ the commands
    def paragraph(self, name):
        tag = dict(PARAGRAPH).get(name, "P")
        if tag == "OL":
            self.engine.command("insertOrderedList")
        elif tag == "UL":
            self.engine.command("insertUnorderedList")
        else:
            self.engine.command("formatBlock", tag)

    def font_name(self, name):
        if name and name != "(Normal)":
            self.engine.command("fontName", name)

    def font_size(self, size):
        if size:
            self.engine.command("fontSize", size)

    def make_link(self, url=None):
        if url is None:
            from PyQt6.QtWidgets import QInputDialog
            url, ok = QInputDialog.getText(self, "Hyperlink", "URL:", text="http://")
            if not ok:
                return
        self.engine.command("createLink", url)

    def table(self, op):
        if op == "table":
            self.engine.insert('<TABLE border=1 id="{0}" name="{0}"><TR><TD>&nbsp;</TD><TD>&nbsp;</TD></TR>'
                               '<TR><TD>&nbsp;</TD><TD>&nbsp;</TD></TR></TABLE>'.format(M.unique_id(self.root, "Table")))
        else:
            self.engine.table(op)

    def toggle_detail(self):
        """Show Details: the tags of the page shown in it (VB6: MSHTML's glyphs - VB-TESTS/DEV-61b; not the tree)"""
        self.show_detail = self.acts["detail"].isChecked()
        self.set_page_prop("ShowDetail", self.show_detail, quiet=True)
        self.engine.details(self.show_detail)

    def toggle_borders(self):
        on = self.acts["borders"].isChecked()
        self.engine.borders(on)
        self.set_page_prop("ShowBorder", on, quiet=True)

    def toggle_absmode(self):
        self.set_page_prop("AbsPos", self.acts["absmode"].isChecked())

    def absolute(self):
        """Absolute Position: the element chosen positioned where it is (again: in the flow)"""
        n = self.selected_node()
        if n is None or n.tag in ("BODY", "HTML"):
            return False
        st = n.get("style") or ""
        if (M.style_get(st, "position") or "").lower() == "absolute":
            for k in ("position", "left", "top", "z-index"):
                st = M.style_set(st, k, None)
        else:
            st = M.style_set(st, "position", "absolute")
            st = M.style_set(st, "left", M.style_get(st, "left") or "10px")
            st = M.style_set(st, "top", M.style_get(st, "top") or "10px")
        self.set_attr("style", st or None)
        return True

    def order(self, how):
        n = self.selected_node()
        if n is None:
            return
        zs = [int(z) for z in (M.style_get(x.get("style") or "", "z-index") for x in self.root.walk() if x.kind == "el")
              if z and z.lstrip("-").isdigit()]
        cur = M.style_get(n.get("style") or "", "z-index")
        cur = int(cur) if cur and cur.lstrip("-").isdigit() else 0
        z = {"front": max(zs + [0]) + 1, "back": min(zs + [0]) - 1, "forward": cur + 1, "backward": cur - 1}[how]
        self.set_attr("style", M.style_set(n.get("style") or "", "z-index", str(z)))

    def set_attr(self, name, value):
        if self.sel is not None:
            self.change_attr(self.sel, name, value)

    def change_attr(self, path, name, value):
        """an attribute of an element: in the page, and at once in the tree the IDE has of it"""
        n = M.at_path(self.root, path)
        if isinstance(self.engine, WebEngine) and n is not None:
            n.set(name, value)
        self.engine.set_attr(path, name, value)
        if name.lower() == "id":
            self.tree_timer.start()

    def change_text(self, path, text):
        n = M.at_path(self.root, path)
        if isinstance(self.engine, WebEngine) and n is not None:
            n.children = []
            n.add(M.Node("text", text=text))
        self.engine.set_text(path, text)

    def set_page_prop(self, name, value, quiet=False):
        self.model.props[name] = value
        self.model.apply()
        self.changed()

    # ------------------------------------------------------------ Save Mode, Launch Editor
    def page_properties(self, source=None, new=None):
        """the designer's Properties: Save Mode (source: the tests' choice, "" for the project; new: New... / Open...)"""
        if source is None:
            dlg = SaveModeDialog(self, self.model.props["SourceFile"])
            if dlg.exec() != QDialog.DialogCode.Accepted:
                return None
            source, new = dlg.source(), dlg.new
        return self.set_source(source, new)

    def set_source(self, source, new=None):
        """Save Mode, as VB6's designer (VB-TESTS/DEV-61b s1..s4): an external file - SourceFile, and BuildFile the
        same file when it had none; New... keeps the page (written into the file when the project is saved: the .dsx
        then goes and the .Dsr names no HTMLDocument), Open... (or a file that is there) shows the file's page; back
        to "Save HTML as part of the VB project": SourceFile and BuildFile emptied, the page in the .dsx again (the
        file stays)"""
        source = (source or "").strip()
        from lbvc.designers import dsx_bytes
        if source:
            p = M.source_path(self.module, source)
            if not self.model.props["BuildFile"]:
                self.model.props["BuildFile"] = source
            self.model.props["SourceFile"] = source
            self.model.apply()
            if new is not True and p and os.path.isfile(p):
                with open(p, "rb") as f:
                    data = f.read()
                self.module.dhtml_external = (p, data)
                self.module.dsx_data = None
                self.reload(data)
            else:
                self.module.dhtml_external = (p, M.to_bytes(self.base_text))
                self.module.dsx_data = None
        else:
            self.model.props["SourceFile"] = ""
            self.model.props["BuildFile"] = ""
            self.model.apply()
            self.module.dhtml_external = None
            self.module.dsx_data = dsx_bytes(M.to_bytes(self.base_text))
        self._watch()
        self.changed()
        return source

    def _watch(self):
        """a SourceFile changed by another program: VB6 asks "Reload changed HTML file?" (File Changed)"""
        from PyQt6.QtCore import QFileSystemWatcher
        if self.watcher is not None:
            self.watcher.deleteLater()
            self.watcher = None
        src = self.model.props["SourceFile"]
        p = M.source_path(self.module, src) if src else None
        if p and os.path.isfile(p):
            self.watcher = QFileSystemWatcher([p], self)
            self.watcher.fileChanged.connect(self._source_changed)
        elif p and os.path.isdir(os.path.dirname(p) or "."):
            # (a new SourceFile: written when the project is saved - watched from then on)
            self.watcher = QFileSystemWatcher([os.path.dirname(p) or "."], self)
            self.watcher.directoryChanged.connect(lambda *_: os.path.isfile(p) and QTimer.singleShot(0, self._appeared))

    def _appeared(self):
        """the SourceFile is there now: watched; changed already by another program: asked at once"""
        self._watch()
        src = self.model.props["SourceFile"]
        p = M.source_path(self.module, src) if src else None
        if p and os.path.isfile(p):
            self._source_changed(p)

    def _source_changed(self, path):
        try:
            with open(path, "rb") as f:
                data = f.read()
        except OSError:
            return
        ext = getattr(self.module, "dhtml_external", None)
        if ext is not None and ext[1] == data:
            self._watch()
            return
        if ask(self, MSG_RELOAD, TITLE_RELOAD):
            self.module.dhtml_external = (path, data)
            self.reload(data)
            self.changed()
        self._watch()

    def launch_editor(self):
        """Launch Editor: the SourceFile in the HTML editor (LBSTUDIO_HTML_EDITOR, else the desktop's); a page kept in
        the project: VB6's message (MSHtmPgd.dll), no editor"""
        if not self.model.props["SourceFile"]:
            QMessageBox.information(self, TITLE_NEEDFILE, MSG_NEEDFILE) if not os.environ.get("LBSTUDIO_TEST_NOBOX") \
                else None
            return False
        self.sync_html()
        from .webclassdesign import edit_file
        p = M.source_path(self.module, self.model.props["SourceFile"])
        if p and not os.path.isfile(p):         # (a New... file not saved yet: written first)
            try:
                with open(p, "wb") as f:
                    f.write(M.to_bytes(self.base_text))
            except OSError as e:
                tell(self, str(e))
                return False
            self.module.dhtml_external = (p, M.to_bytes(self.base_text))
            self._watch()
        return edit_file(p)

    # ------------------------------------------------------------ the code
    def view_code(self, event=None):
        """View Code: the code window; on an element with an ID its event (onclick), on the page DHTMLPage_Load"""
        cw = self.main.open_code(self.module)
        n = self.selected_node()
        obj = n.id if n is not None and n.id and M.ID_RE.match(n.id) else "DHTMLPage"
        ev = event or ("Load" if obj == "DHTMLPage" else "onclick")
        if cw is not None and hasattr(cw, "obj_box"):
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

    # ------------------------------------------------------------ the Properties window
    def props_provider(self):
        return DhProps(self)


class DhProps:
    """the Properties window: the page ("DHTMLPage1 DHTMLPage": (Name), AsyncLoad, BuildFile, id, Public, SourceFile -
    VB6 DEV-61), the document (the tree's Document: "HTMLDocument") or the element chosen ("Button1
    DispHTMLInputElement": "(Id)", then the properties of the element's dispinterface as VB6 lists them with the
    Internet Explorer of Tools > Options - dhtmlmodel.element_props, VB-TESTS/DEV-61b); a change is the element's
    attribute, written into the page as MSHTML writes it"""
    # the document's properties that are attributes of the page's BODY (MSHTML)
    DOC_BODY = {"alinkColor": "alink", "bgColor": "bgcolor", "fgColor": "text", "linkColor": "link",
                "vlinkColor": "vlink"}

    def __init__(self, designer):
        from . import vbprops as V
        self.V = V
        self.d = designer
        self.node = designer.selected_node()
        self.doc = self.node is not None and self.node.tag == "HTML"
        self.types = {}
        self.defaults = {}
        if self.node is None:
            self.rows = [V.P("(Name)", "name"), V.P("AsyncLoad", "bool", False), V.P("BuildFile", "string", ""),
                         V.P("id", "string", ""), V.P("Public", "bool", True), V.P("SourceFile", "string", "")]
            return
        props = M.document_props() if self.doc else [("(Id)", 8, "")] + M.element_props(self.node)
        self.rows = []
        for name, vt, dflt in props:
            self.types[name] = vt
            self.defaults[name] = dflt
            self.rows.append(V.P(name, "bool" if vt == 11 else "string", dflt == "True" if vt == 11 else dflt))

    def label(self):
        if self.node is None:
            return f"{self.d.module.name} DHTMLPage"
        if self.doc:
            return "HTMLDocument"
        return (self.node.id + " " if self.node.id else "") + M.iface_of(self.node)

    def title(self):
        return self.d.module.name if self.node is None else "" if self.doc else self.node.id

    def _attr(self, p):
        if self.doc:
            return self.DOC_BODY.get(p.name)
        return "id" if p.name == "(Id)" else M.prop_attr(p.name)

    def _content(self, p):
        """a property that is the element's text, not an attribute (an A's or OPTION's text, a TEXTAREA's value)"""
        t = self.node.tag
        return ((p.name == "text" and t != "BODY") or p.name in ("textContent", "ie9_value")
                or (p.name == "value" and t in ("TEXTAREA", "BUTTON")))

    def editable(self, p):
        if self.node is None:
            return p.name != "Public"
        if self.doc:
            return p.name in self.DOC_BODY or p.name in ("title", "dir")
        if self._content(p):
            return p.name != "textContent"
        return self._attr(p) is not None

    def value(self, p):
        if self.node is None:
            pr = self.d.model.props
            return {"(Name)": self.d.module.name, "AsyncLoad": bool(pr["AsyncLoad"]), "BuildFile": pr["BuildFile"],
                    "id": pr["id"], "Public": True, "SourceFile": pr["SourceFile"]}.get(p.name)
        vt = self.types.get(p.name, 8)
        if self.doc:
            body = M.body_of(self.d.root)
            if p.name in self.DOC_BODY and body is not None and body.get(self.DOC_BODY[p.name]) is not None:
                return body.get(self.DOC_BODY[p.name])
            if p.name == "title":
                t = next((x for x in self.d.root.walk() if x.kind == "el" and x.tag == "TITLE"), None)
                return t.inner_text() if t is not None else ""
            if p.name == "dir":
                return self.d.root.get("dir") or ""
            if p.name == "defaultCharset":
                return M.CHARSET
            return self.defaults.get(p.name, "")
        if self._content(p):
            return self.node.inner_text()
        a = self._attr(p)
        v = self.node.get(a) if a else None
        if vt == 11:
            if a and v is not None:
                return v.lower() not in ("false", "0")
            return self.defaults.get(p.name) == "True"
        if v is not None:
            return v
        return self.defaults.get(p.name, "")

    def set(self, p, value):
        """a value typed in the Properties window: the error text, or None"""
        d = self.d
        if self.node is None:
            if p.name == "(Name)":
                return d.main.rename_module(d.module, value) if hasattr(d.main, "rename_module") else None
            if p.name == "SourceFile":
                d.set_source(str(value))
                return None
            if p.name == "id" and not M.ID_RE.match(str(value).strip()):
                return MSG_BADID
            d.set_page_prop(p.name, bool(value) if p.name == "AsyncLoad" else str(value).strip())
            return None
        if self.doc:
            body = M.body_of(d.root)
            if p.name in self.DOC_BODY and body is not None:
                d.change_attr(M.path_of(d.root, body), self.DOC_BODY[p.name], str(value) or None)
            elif p.name == "dir":
                d.change_attr([], "dir", str(value) or None)
            elif p.name == "title":
                t = next((x for x in d.root.walk() if x.kind == "el" and x.tag == "TITLE"), None)
                if t is not None:
                    d.change_text(M.path_of(d.root, t), str(value))
            return None
        vt = self.types.get(p.name, 8)
        if self._content(p):
            d.change_text(d.sel, str(value))
            return None
        a = self._attr(p)
        if a is None:
            return None
        if vt == 11:
            on = value if isinstance(value, bool) else str(value).strip().lower() in ("true", "-1", "1")
            d.change_attr(d.sel, a if a.lower() in M.BOOLEAN else p.name, ("" if a.lower() in M.BOOLEAN else "true")
                          if on else None)
            return None
        v = str(value)
        if p.name == "(Id)":
            v = v.strip()
            if v and not M.ID_RE.match(v):
                return MSG_BADID
            if v and v.lower() != self.node.id.lower() and v.lower() in {i.lower() for i in M.ids(d.root)}:
                return MSG_SAMEID
            d.change_attr(d.sel, "id", v or None)
            return None
        if vt in (2, 3) and v.strip() and not v.strip().lstrip("-").isdigit():
            return MSG_BADID
        name = a if a != p.name.lower() else p.name    # (MSHTML: the property's name - maxLength, tabIndex)
        d.change_attr(d.sel, name, v if v != "" or p.name in ("value", "href", "src") else None)
        return None
