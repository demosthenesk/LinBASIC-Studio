"""Utility > Groups/Users..., Utility > SYSTEM.MD?... (phase 39) and Utility > Workgroup Administrator... (phase 52) of
the Visual Data Manager: the users, groups and
permissions of the Jet workgroup that the runtime's DAO keeps (runtime/db/daosec.inc), as VisData of VB6 shows them:
the groups and users with their PIDs and passwords, which groups a user is in, and the permissions and owners of the
tables and queries of the open database."""
from PyQt6.QtWidgets import (QDialog, QTabWidget, QWidget, QListWidget, QPushButton, QLabel, QCheckBox, QRadioButton,
                             QComboBox, QGridLayout, QHBoxLayout, QVBoxLayout, QGroupBox, QButtonGroup)

from ..rtobj import RtError

# DAO's permissions (PermissionEnum)
dbSecReadDef, dbSecWriteDef, dbSecFullAccess = 4, 65548, 1048575
dbSecRetrieveData, dbSecInsertData, dbSecReplaceData, dbSecDeleteData = 20, 32, 64, 128
dbSecDBOpen, dbSecDBExclusive, dbSecDBAdmin = 2, 4, 8
TABLE_PERMS = (("Read Design", dbSecReadDef), ("Modify Design", dbSecWriteDef), ("Administer", dbSecFullAccess),
               ("Read Data", dbSecRetrieveData), ("Update Data", dbSecReplaceData), ("Insert Data", dbSecInsertData),
               ("Delete Data", dbSecDeleteData))
DB_PERMS = (("Open/Run", dbSecDBOpen), ("Open Exclusive", dbSecDBExclusive), ("Administer", dbSecDBAdmin))
NEW_TABLES = "<New Tables/Queries>"
DATABASE = "<Current Database>"


class GroupsUsersDialog(QDialog):
    def __init__(self, vd):
        super().__init__(vd)
        self.vd = vd
        self.setWindowTitle("Groups/Users/Permissions")
        self.resize(560, 420)
        tabs = QTabWidget(self)
        lay = QVBoxLayout(self)
        lay.addWidget(tabs)
        close = QPushButton("&Close")
        close.clicked.connect(self.accept)
        row = QHBoxLayout()
        row.addStretch(1)
        row.addWidget(close)
        lay.addLayout(row)
        # ---- the accounts
        acc = QWidget()
        g = QGridLayout(acc)
        self.groups = QListWidget()
        self.users = QListWidget()
        g.addWidget(QLabel("Groups:"), 0, 0)
        g.addWidget(QLabel("Users:"), 0, 1)
        g.addWidget(self.groups, 1, 0)
        g.addWidget(self.users, 1, 1)
        bg, bu = QHBoxLayout(), QHBoxLayout()
        for text, fn in (("&New...", self.ui_new_group), ("&Delete", self.ui_delete_group)):
            b = QPushButton(text)
            b.clicked.connect(lambda _c=False, f=fn: f())
            bg.addWidget(b)
        for text, fn in (("Ne&w...", self.ui_new_user), ("D&elete", self.ui_delete_user), ("&Password...", self.ui_password)):
            b = QPushButton(text)
            b.clicked.connect(lambda _c=False, f=fn: f())
            bu.addWidget(b)
        g.addLayout(bg, 2, 0)
        g.addLayout(bu, 2, 1)
        mem = QGroupBox("Group Membership of the user")
        mg = QGridLayout(mem)
        self.available = QListWidget()
        self.member_of = QListWidget()
        mg.addWidget(QLabel("Available Groups:"), 0, 0)
        mg.addWidget(QLabel("Member Of:"), 0, 2)
        mg.addWidget(self.available, 1, 0, 2, 1)
        mg.addWidget(self.member_of, 1, 2, 2, 1)
        b_add, b_rem = QPushButton(">"), QPushButton("<")
        b_add.clicked.connect(lambda _c=False: self.ui_member(True))
        b_rem.clicked.connect(lambda _c=False: self.ui_member(False))
        mg.addWidget(b_add, 1, 1)
        mg.addWidget(b_rem, 2, 1)
        g.addWidget(mem, 3, 0, 1, 2)
        self.users.currentTextChanged.connect(lambda _t: self.fill_membership())
        tabs.addTab(acc, "Groups/Users")
        # ---- the permissions
        per = QWidget()
        p = QGridLayout(per)
        self.objects = QListWidget()
        self.names = QListWidget()
        self.kind = QButtonGroup(self)
        r_u, r_g = QRadioButton("&Users"), QRadioButton("&Groups")
        r_u.setChecked(True)
        self.kind.addButton(r_u, 0)
        self.kind.addButton(r_g, 1)
        kr = QHBoxLayout()
        kr.addWidget(r_u)
        kr.addWidget(r_g)
        p.addWidget(QLabel("Object Name:"), 0, 0)
        p.addWidget(self.objects, 1, 0, 3, 1)
        p.addLayout(kr, 0, 1)
        p.addWidget(self.names, 1, 1)
        self.owner = QLabel("Current Owner:")
        p.addWidget(self.owner, 2, 1)
        orow = QHBoxLayout()
        self.new_owner = QComboBox()
        b_own = QPushButton("Change &Owner")
        b_own.clicked.connect(lambda _c=False: self.ui_owner())
        orow.addWidget(self.new_owner, 1)
        orow.addWidget(b_own)
        p.addLayout(orow, 3, 1)
        box = QGroupBox("Permissions")
        bl = QVBoxLayout(box)
        self.checks = []
        for text, mask in TABLE_PERMS:
            c = QCheckBox(text)
            self.checks.append((c, mask))
            bl.addWidget(c)
        b_assign = QPushButton("&Assign")
        b_assign.clicked.connect(lambda _c=False: self.ui_assign())
        bl.addWidget(b_assign)
        p.addWidget(box, 0, 2, 4, 1)
        r_u.toggled.connect(lambda _on: self.fill_names())
        self.objects.currentTextChanged.connect(lambda _t: self.fill_perms())
        self.names.currentTextChanged.connect(lambda _t: self.fill_perms())
        tabs.addTab(per, "Permissions")
        self.refresh()

    # ---------------------------------------------------------------- what the workgroup and the database have
    @property
    def ws(self):
        return self.vd.s.ws

    def group_names(self):
        return [x.get("Name") for x in self.ws.each("Groups")]

    def user_names(self):
        return [x.get("Name") for x in self.ws.each("Users")]

    def groups_of(self, user):
        return [x.get("Name") for x in self.ws.get("Users", user).each("Groups")]

    def object_names(self):
        out = [DATABASE, NEW_TABLES]
        db = self.vd.s.db
        if db is not None:
            for d in db.get("Containers", "Tables").each("Documents"):
                n = d.get("Name")
                if not n.lower().startswith("msys"):
                    out.append(n)
        return out

    def _doc(self, obj):
        db = self.vd.s.db
        if obj == DATABASE:
            return db.get("Containers", "Databases").get("Documents", "MSysDb")
        if obj == NEW_TABLES:
            return db.get("Containers", "Tables")
        return db.get("Containers", "Tables").get("Documents", obj)

    def perms(self, obj, who):
        d = self._doc(obj)
        d.let("UserName", who)
        return d.get("Permissions")

    def owner_of(self, obj):
        return self._doc(obj).get("Owner")

    # ---------------------------------------------------------------- the changes (the buttons call them)
    def new_group(self, name, pid):
        self.ws.get("Groups").call("Append", self.ws.call("CreateGroup", name, pid))
        self.refresh()

    def delete_group(self, name):
        self.ws.get("Groups").call("Delete", name)
        self.refresh()

    def new_user(self, name, pid, pwd=""):
        self.ws.get("Users").call("Append", self.ws.call("CreateUser", name, pid, pwd))
        u = self.ws.get("Users", name)          # (VisData puts a new user in the Users group)
        u.get("Groups").call("Append", u.call("CreateGroup", "Users"))
        self.refresh()

    def delete_user(self, name):
        self.ws.get("Users").call("Delete", name)
        self.refresh()

    def set_password(self, user, old, new):
        self.ws.get("Users", user).call("NewPassword", old, new)

    def add_member(self, user, group):
        u = self.ws.get("Users", user)
        u.get("Groups").call("Append", u.call("CreateGroup", group))
        self.fill_membership()

    def remove_member(self, user, group):
        self.ws.get("Users", user).get("Groups").call("Delete", group)
        self.fill_membership()

    def set_perms(self, obj, who, mask):
        d = self._doc(obj)
        d.let("UserName", who)
        d.let("Permissions", mask)
        self.fill_perms()

    def set_owner(self, obj, who):
        self._doc(obj).let("Owner", who)
        self.fill_perms()

    # ---------------------------------------------------------------- the lists
    def refresh(self):
        try:
            self.groups.clear()
            self.groups.addItems(self.group_names())
            self.users.clear()
            self.users.addItems(self.user_names())
            cur = self.objects.currentItem().text() if self.objects.currentItem() else None
            self.objects.clear()
            self.objects.addItems(self.object_names())
            if cur:
                for i in range(self.objects.count()):
                    if self.objects.item(i).text() == cur:
                        self.objects.setCurrentRow(i)
            self.new_owner.clear()
            self.new_owner.addItems(self.user_names() + self.group_names())
            self.fill_names()
            self.fill_membership()
        except RtError as e:
            self.vd.show_error(e)

    def fill_membership(self):
        self.available.clear()
        self.member_of.clear()
        u = self.users.currentItem().text() if self.users.currentItem() else None
        if not u:
            return
        try:
            mine = self.groups_of(u)
        except RtError as e:
            self.vd.show_error(e)
            return
        self.member_of.addItems(mine)
        self.available.addItems([g for g in self.group_names() if g not in mine])

    def fill_names(self):
        self.names.clear()
        try:
            self.names.addItems(self.user_names() if self.kind.checkedId() == 0 else self.group_names())
        except RtError as e:
            self.vd.show_error(e)

    def fill_perms(self):
        obj = self.objects.currentItem().text() if self.objects.currentItem() else None
        who = self.names.currentItem().text() if self.names.currentItem() else None
        if not obj:
            return
        labels = DB_PERMS if obj == DATABASE else TABLE_PERMS
        for i, (c, _m) in enumerate(self.checks):
            c.setVisible(i < len(labels))
            if i < len(labels):
                c.setText(labels[i][0])
                self.checks[i] = (c, labels[i][1])
        try:
            self.owner.setText("Current Owner: " + self.owner_of(obj))
            p = self.perms(obj, who) if who else 0
        except RtError as e:
            self.vd.show_error(e)
            return
        for c, m in self.checks:
            c.setChecked(bool(who) and (p & m) == m)

    # ---------------------------------------------------------------- the buttons
    def _sel(self, lst):
        return lst.currentItem().text() if lst.currentItem() else None

    def ui_new_group(self):
        name = self.vd.ask_text("Enter the name of the new group:", "New Group")
        if not name.strip():
            return
        pid = self.vd.ask_text("Enter its PID (4 to 20 characters):", "New Group")
        try:
            self.new_group(name.strip(), pid)
        except RtError as e:
            self.vd.show_error(e)

    def ui_delete_group(self):
        g = self._sel(self.groups)
        if g and self.vd.ask(f"Delete the group '{g}'?"):
            try:
                self.delete_group(g)
            except RtError as e:
                self.vd.show_error(e)

    def ui_new_user(self):
        name = self.vd.ask_text("Enter the name of the new user:", "New User")
        if not name.strip():
            return
        pid = self.vd.ask_text("Enter its PID (4 to 20 characters):", "New User")
        pwd = self.vd.ask_text("Enter its password (empty for none):", "New User")
        try:
            self.new_user(name.strip(), pid, pwd)
        except RtError as e:
            self.vd.show_error(e)

    def ui_delete_user(self):
        u = self._sel(self.users)
        if u and self.vd.ask(f"Delete the user '{u}'?"):
            try:
                self.delete_user(u)
            except RtError as e:
                self.vd.show_error(e)

    def ui_password(self):
        u = self._sel(self.users)
        if not u:
            return
        old = self.vd.ask_text(f"The old password of '{u}':", "Password")
        new = self.vd.ask_text(f"The new password of '{u}':", "Password")
        try:
            self.set_password(u, old, new)
        except RtError as e:
            self.vd.show_error(e)

    def ui_member(self, add):
        u = self._sel(self.users)
        g = self._sel(self.available if add else self.member_of)
        if not u or not g:
            return
        try:
            (self.add_member if add else self.remove_member)(u, g)
        except RtError as e:
            self.vd.show_error(e)

    def ui_assign(self):
        obj, who = self._sel(self.objects), self._sel(self.names)
        if not obj or not who:
            return
        mask = 0
        for c, m in self.checks:
            if c.isVisible() and c.isChecked():
                mask |= m
        try:
            self.set_perms(obj, who, mask)
        except RtError as e:
            self.vd.show_error(e)

    def ui_owner(self):
        obj, who = self._sel(self.objects), self.new_owner.currentText()
        if not obj or not who or obj == NEW_TABLES:
            return
        try:
            self.set_owner(obj, who)
        except RtError as e:
            self.vd.show_error(e)


class WorkgroupAdminDialog(QDialog):
    """Utility > Workgroup Administrator (phase 52): the workgroup file of the next logins; Create... makes a new one as
    Jet 4 makes it through ADOX (Catalog.Create with "Jet OLEDB:Create System Database=True": the accounts admin,
    Creator and Engine, the groups Admins and Users, admin with no password), Join... uses one that is there"""

    def __init__(self, vd):
        super().__init__(vd)
        self.vd = vd
        self.setWindowTitle("Workgroup Administrator")
        lay = QVBoxLayout(self)
        lay.addWidget(QLabel("The workgroup information file the next logins use:"))
        self.current = QLabel()
        lay.addWidget(self.current)
        row = QHBoxLayout()
        for text, fn in (("&Create...", self.ui_create), ("&Join...", self.ui_join), ("E&xit", self.accept)):
            b = QPushButton(text)
            b.clicked.connect(lambda _c=False, f=fn: f())
            row.addWidget(b)
        lay.addLayout(row)
        self.refresh()

    def refresh(self):
        self.current.setText(f"Workgroup: {self.vd.s.systemdb or '(none)'}")

    def create(self, path):
        """a new workgroup file at path (Jet: 3204 when it is there), then joined"""
        self.vd.s.start()
        cat = self.vd.s.srv.create("ADOX.Catalog")
        cat.call("Create", f"Provider=Microsoft.Jet.OLEDB.4.0;Data Source={path};Jet OLEDB:Create System Database=True")
        try:
            cat.get("ActiveConnection").call("Close")
        except (RtError, AttributeError):
            pass
        return self.join(path)

    def join(self, path):
        ok = self.vd.join_workgroup(path)
        self.refresh()
        return ok

    def _path(self, save):
        from PyQt6.QtWidgets import QFileDialog
        if self.vd.quiet:
            return self.vd.answers.pop(0) if self.vd.answers else ""
        f = "Workgroup Files (*.mdw);;All Files (*.*)"
        if save:
            return QFileDialog.getSaveFileName(self, "New Workgroup Information File", "System.mdw", f)[0]
        return QFileDialog.getOpenFileName(self, "Select Workgroup Information File", self.vd.s.systemdb or "", f)[0]

    def ui_create(self):
        path = self._path(True)
        if not path:
            return False
        try:
            return self.create(path)
        except RtError as e:
            self.vd.show_error(e)
            return False

    def ui_join(self):
        path = self._path(False)
        if not path:
            return False
        return self.join(path)
