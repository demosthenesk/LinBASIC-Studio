# LinBASIC Studio - Error Lookup (Phase 45β), as ERRLOOK of the Visual Studio 6 CD
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Error Lookup (Tools > Error Lookup..., and on its own: python3 -m lbstudio.errlook [value ...], which prints the
texts of the values given and opens no window).

The window of ERRLOOK (VB-TESTS/DEV-45 el1-el6): Value, Error Message, Look Up, Close; "Invalid hexadecimal characters
found" and "Message not found" as its messages. A value is a number (5, -2147467259), hexadecimal with 0x or &H
(0x80004005, &H800A0009&) or hexadecimal digits alone (800A0009). ERRLOOK knows only the messages of Windows; this one
gives every text a number has in LinBASIC Studio's tables (data/errlook.json, tools/p45/mkerrlook.py): the errors of
Visual Basic, of Jet / DAO, of ADO, of Windows (Win32) and the HRESULTs; an HRESULT of FACILITY_WIN32 (0x8007xxxx) is
the Win32 error xxxx, one of FACILITY_CONTROL (0x800Axxxx) the Visual Basic / Jet / ADO error xxxx (Err.Number of a
COM object).
"""
import json
import os
import re
import sys

TITLE = "Error Lookup"
INVALID = "Invalid hexidecimal characters found"     # (ERRLOOK's own spelling, VB-TESTS/DEV-45 el1)
NOT_FOUND = "Message not found"
_TABLES = None
SOURCES = (("vb", "Visual Basic"), ("jet", "Jet (DAO)"), ("ado", "ADO"), ("win32", "Windows"))


def tables():
    global _TABLES
    if _TABLES is None:
        p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data", "errlook.json")
        with open(p, encoding="utf-8") as f:
            _TABLES = json.load(f)
    return _TABLES


def parse_value(s):
    """the number of a value, 0..0xFFFFFFFF; None: not a number"""
    s = s.strip().replace(" ", "")
    if not s:
        return None
    m = re.fullmatch(r"(?:0x|&h)([0-9a-f]{1,8})&?", s, re.I)
    if m:
        return int(m.group(1), 16)
    m = re.fullmatch(r"-?\d+", s)
    if m:
        v = int(s)
        if -0x80000000 <= v <= 0xFFFFFFFF:
            return v & 0xFFFFFFFF
        return None
    if re.fullmatch(r"[0-9a-f]{1,8}", s, re.I):
        return int(s, 16)
    return None


def lookup(v):
    """[(source, number as shown, text)] for a number"""
    t = tables()
    out = []
    if v < 0x80000000:
        for key, name in SOURCES:
            txt = t[key].get(str(v))
            if txt:
                out.append((name, str(v), txt))
        if "%08X" % v in t.get("msmq", {}):     # (MQ_INFORMATION_*: 0x400Exxxx)
            name, txt = t["msmq"]["%08X" % v]
            out.append(("MSMQ", "0x%08X (%s)" % (v, name), txt))
        return out
    h = "%08X" % v
    if h in t["hresult"]:
        out.append(("HRESULT", "0x" + h, t["hresult"][h]))
    if h in t.get("msmq", {}):                  # (Phase 67) MQ_ERROR_* of the Message Queue Object Library
        name, txt = t["msmq"][h]
        out.append(("MSMQ", "0x%s (%s)" % (h, name), txt))
    fac, code = (v >> 16) & 0x1FFF, v & 0xFFFF
    if fac == 7:
        txt = t["win32"].get(str(code))
        if txt:
            out.append(("Windows", "%d (FACILITY_WIN32)" % code, txt))
    elif fac == 10:
        for key, name in SOURCES[:3]:
            txt = t[key].get(str(code))
            if txt:
                out.append((name, "%d (FACILITY_CONTROL)" % code, txt))
    return out


def describe(value):
    """the text the Error Message box shows; None with the message of ERRLOOK"""
    v = parse_value(value)
    if v is None:
        return None, INVALID
    found = lookup(v)
    s = value.strip()
    if not found and re.fullmatch(r"\d{8}", s) and int(s) > 0xFFFF:
        found = lookup(int(s, 16))              # (80070005: the digits of an HRESULT without 0x)
    if not found:
        return None, NOT_FOUND
    return "\n".join("%s %s: %s" % (src, num, txt) for src, num, txt in found), None


def make_dialog(parent=None):
    from PyQt6.QtWidgets import (QDialog, QGridLayout, QLabel, QLineEdit, QPlainTextEdit, QPushButton, QMessageBox,
                                 QHBoxLayout)

    class ErrorLookup(QDialog):
        def __init__(self):
            super().__init__(parent)
            self.setWindowTitle(TITLE)
            g = QGridLayout(self)
            lab = QLabel("&Value:")
            self.value = QLineEdit()
            lab.setBuddy(self.value)
            g.addWidget(lab, 0, 0)
            g.addWidget(self.value, 0, 1)
            g.addWidget(QLabel("Error Message"), 1, 0, 1, 2)
            self.text = QPlainTextEdit()
            self.text.setReadOnly(True)
            g.addWidget(self.text, 2, 0, 1, 2)
            row = QHBoxLayout()
            self.look = QPushButton("&Look Up")
            self.look.setDefault(True)
            close = QPushButton("Cl&ose")
            row.addStretch()
            row.addWidget(self.look)
            row.addWidget(close)
            g.addLayout(row, 3, 0, 1, 2)
            self.look.clicked.connect(self.lookup)
            close.clicked.connect(self.close)
            self.resize(420, 220)

        def lookup(self):
            txt, err = describe(self.value.text())
            if err:
                QMessageBox.warning(self, "ERRLOOK", err)
                return
            self.text.setPlainText(txt)

    return ErrorLookup()


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv:                                    # the command line: the texts, no window
        rc = 0
        for a in argv:
            txt, err = describe(a)
            print("%s:\n%s" % (a, txt or err))
            rc |= 1 if err else 0
        return rc
    from PyQt6.QtWidgets import QApplication
    app = QApplication.instance() or QApplication(sys.argv[:1])
    from . import paths
    paths.set_app_icon(app)                     # (phase 47)
    d = make_dialog()
    d.show()
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
