"""The dialogs of opening a project of VB3 / VB4 (phase 43), as the VB6 IDE shows them (VB6 oracle DEV-43):

    a binary form / a .VBX not there / an invalid key of the .vbp   Yes / No ("--Continue Loading Project?")
    Custom Control Upgrade      the .VBX upgraded to their .OCX, the ones without an upgrade key; OK / Cancel Load
    a form of an older version  "This file was saved in a previous version of Visual Basic ..."; OK / Ok For All
    the DAO 2.5 reference       Add / Don't Add, "Don't display this dialog in the future."
    the errors of a form        "Errors during load. Refer to '<form>.log' for details"
"""
from PyQt6.QtWidgets import (QCheckBox, QDialog, QHBoxLayout, QLabel, QListWidget, QMessageBox, QPushButton,
                             QVBoxLayout)

from . import APP_NAME

DAO_TEXT = ("This project was developed in a previous version of Visual Basic.  If the code in this project declares "
            "variables of data access objects, such as Database or Dynaset, the project must now reference to the "
            "Microsoft DAO 2.5 Object Library.\n\nChoose Add to add this library reference now.  If you choose Don't "
            "Add, you can use the References dialog box to add or remove the library reference later.")
OLD_TEXT = ("This file was saved in a previous version of Visual Basic.  When saved, it will be saved in the Visual "
            "Basic 6.0 format.")


class UpgradeDialog(QDialog):
    """Custom Control Upgrade"""

    def __init__(self, parent, upgrade, nokey):
        super().__init__(parent)
        self.setWindowTitle("Custom Control Upgrade")
        lay = QHBoxLayout(self)
        left = QVBoxLayout()
        left.addWidget(QLabel("The following custom controls will be upgraded to their newer version."))
        self.up = QListWidget()
        self.up.addItems(upgrade)
        left.addWidget(self.up)
        left.addWidget(QLabel("The following controls have no upgrade keys.  Any instances will be converted to "
                              "PictureBoxes."))
        self.nokey = QListWidget()
        self.nokey.addItems(nokey)
        left.addWidget(self.nokey)
        lay.addLayout(left)
        right = QVBoxLayout()
        ok = QPushButton("OK")
        ok.setDefault(True)
        ok.clicked.connect(self.accept)
        cancel = QPushButton("Cancel Load")
        cancel.clicked.connect(self.reject)
        right.addWidget(ok)
        right.addWidget(cancel)
        right.addStretch(1)
        lay.addLayout(right)


class DaoDialog(QDialog):
    """the reference to the DAO 2.5 library of a project of VB3"""

    def __init__(self, parent):
        super().__init__(parent)
        self.setWindowTitle(APP_NAME)
        lay = QVBoxLayout(self)
        t = QLabel(DAO_TEXT)
        t.setWordWrap(True)
        lay.addWidget(t)
        self.dont = QCheckBox("Don't display this dialog in the future.")
        lay.addWidget(self.dont)
        row = QHBoxLayout()
        row.addStretch(1)
        self.choice = "dont"
        add = QPushButton("&Add")
        add.setDefault(True)
        add.clicked.connect(lambda: self._done("add"))
        no = QPushButton("&Don't Add")
        no.clicked.connect(lambda: self._done("dont"))
        row.addWidget(add)
        row.addWidget(no)
        row.addStretch(1)
        lay.addLayout(row)

    def _done(self, c):
        self.choice = c
        self.accept()


class Asker:
    """vbmodel.LOAD_ASK of the main window"""

    def __init__(self, parent):
        self.parent = parent

    def __call__(self, kind, **kw):
        p = self.parent
        if kind in ("missing", "binary", "invalidkey"):
            r = QMessageBox.question(p, APP_NAME, kw.get("message", ""),
                                     QMessageBox.StandardButton.Yes | QMessageBox.StandardButton.No,
                                     QMessageBox.StandardButton.Yes)
            return r == QMessageBox.StandardButton.Yes
        if kind == "upgrade":
            return UpgradeDialog(p, kw.get("upgrade", []), kw.get("nokey", [])).exec() == QDialog.DialogCode.Accepted
        if kind == "oldform":
            box = QMessageBox(QMessageBox.Icon.Warning, APP_NAME, f"{kw.get('path', '')}\n\n{OLD_TEXT}", parent=p)
            ok = box.addButton("OK", QMessageBox.ButtonRole.AcceptRole)
            box.addButton("Ok For All", QMessageBox.ButtonRole.YesRole)
            box.setDefaultButton(ok)
            box.exec()
            return "ok" if box.clickedButton() is ok else "all"
        if kind == "dao":
            from . import settings
            S = settings.S
            saved = (S.get("vb3_dao") if S is not None else "") or ""
            if saved:
                return (saved, True)
            d = DaoDialog(p)
            d.exec()
            if d.dont.isChecked() and S is not None:
                S["vb3_dao"] = d.choice
                S.save()
            return (d.choice, d.dont.isChecked())
        if kind == "loaderr":
            QMessageBox.warning(p, APP_NAME, f"Errors during load. Refer to\n'{kw.get('path', '')}' for details")
            return True
        return True
