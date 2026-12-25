# LinBASIC Studio - Remote Automation Connection Manager (Phase 65), as RACMGR32 of VB6 Enterprise
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""Remote Automation Connection Manager (Tools > Remote Automation Connection Manager..., and on its own:
python3 -m lbstudio.racmgr): where each COM class of this computer runs - here (Local), on another computer through
Remote Automation, or through DCOM - and which classes other computers may create here.

The window of RACMGR32 (oracle VB-TESTS/DEV-65, shots p65_rac*, the registry before and after each step in
DEV-65/reg/20..26): COM Classes (the ProgIDs), the tabs Client Access and Server Connection; the menus File (Exit),
Register (Remote Ctrl+R, Local Ctrl+L, Refresh List F5, Show CLSID Ctrl+C) and Permissions (Allow / Disallow
Remote Activation, Edit ACL...).

Server Connection - what it writes in HKEY_CLASSES_ROOT\\CLSID\\{class}, as RACMGR32:
  * Apply while the class is Local keeps the settings aside: _NetworkAddress, _ProtocolSequence,
    _AuthenticationLevel (Remote Automation) or _RemoteServerName (DCOM)
  * Register > Remote: the settings become active; LocalServer32 is kept as _LocalServer32; Remote Automation gives
    InprocServer32 = the Automation proxy (<system>\\autprx32.dll), DCOM the value AppID = the CLSID and
    HKCR\\AppID\\{CLSID} RemoteServerName
  * Apply with the other transport moves the settings of the one to the other (the Remote Automation ones aside,
    InprocServer32 deleted, the AppID set)
  * Register > Local: _LocalServer32 back, the remote settings kept aside, the AppID key deleted
Client Access - the System Security Policy of the Automation Manager (HKLM\\SOFTWARE\\Microsoft\\Automation Manager,
RemoteActivationPolicy) and the class's Allow Remote Activation.

On Linux the keys are those of the registry file of LinBASIC Studio (regstore.py); the list has the classes
registered there (clireg) and the components of LinBASIC Studio. The texts, pictures and icons are our own."""
import os
import sys

from . import regstore

TITLE = "Remote Automation Connection Manager"
HKCR = 'HKEY_CLASSES_ROOT\\'
AM_KEY = 'HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Automation Manager'
PROTOCOLS = [("(None)", ""), ("TCP/IP", "ncacn_ip_tcp"), ("SPX", "ncacn_spx"), ("Named Pipes", "ncacn_np"),
             ("NetBIOS over NetBEUI", "ncacn_nb_nb"), ("NetBIOS over TCP", "ncacn_nb_tcp"),
             ("NetBIOS over IPX", "ncacn_nb_ipx"), ("Datagrams - IPX", "ncadg_ipx"), ("Datagrams - UDP", "ncadg_ip_udp")]
AUTH_LEVELS = [("(None)", None), ("Default", 0), ("No Authentication", 1), ("Connect", 2), ("Call", 3),
               ("Packet", 4), ("Packet Integrity", 5), ("Packet Privacy", 6)]
# the System Security Policy: the four choices and the values of RemoteActivationPolicy (RACMGR32's "Allow Remote
# Creates by Key" is 2, oracle DEV-65: Disallow 0, by Key 2, by ACL 3, Allow All 1)
POLICIES = ["&Disallow All Remote Creates", "Allow Remote Creates by &Key", "Allow Remote Creates by AC&L",
            "Allow &All Remote Creates"]
POLICY_VALUES = [0, 2, 3, 1]
PROXY = 'autprx32.dll'
LOCAL, REMOTE_RA, REMOTE_DCOM = 'local', 'ra', 'dcom'


def proxy_path():
    root = os.environ.get('SystemRoot', r'C:\Windows') if os.name == 'nt' else r'C:\Windows'
    return root + '\\System32\\' + PROXY


# ---------------------------------------------------------------- the model (no Qt)
class Manager:
    """the settings of the classes in a registry (regstore)"""

    def __init__(self, reg=None):
        self.reg = reg or regstore.open_registry()

    def classes(self):
        """[(ProgID, CLSID)] sorted: the keys of HKEY_CLASSES_ROOT with a CLSID (on Linux also LinBASIC's components)"""
        out = {}
        for k in self.reg.subkeys('HKEY_CLASSES_ROOT'):
            if k.startswith('.') or k.lower() in ('clsid', 'interface', 'typelib', 'appid'):
                continue
            c = self.reg.get(HKCR + k + '\\CLSID') or self.reg.get(HKCR + k + '\\Clsid')
            if c:
                out[k] = c
        if os.name != 'nt':
            for prog, clsid in _components():
                out.setdefault(prog, clsid)
        return sorted(out.items(), key=lambda x: x[0].lower())

    def key(self, clsid):
        return HKCR + 'CLSID\\' + clsid

    def state(self, clsid):
        k = self.key(clsid)
        ip = self.reg.get(k + '\\InprocServer32') or ''
        if ip.lower().endswith(PROXY):
            return REMOTE_RA
        appid = self.reg.get(k, 'AppID')
        if appid and self.reg.get(HKCR + 'AppID\\' + appid, 'RemoteServerName') is not None and \
                not self.reg.exists(k + '\\LocalServer32'):
            return REMOTE_DCOM
        return LOCAL

    def settings(self, clsid):
        """{'transport', 'address', 'protocol', 'auth'} as the tab shows them (the active ones, else those kept aside)"""
        k = self.key(clsid)
        st = self.state(clsid)
        g = self.reg.get
        ra_pfx = '' if st == REMOTE_RA else '_'
        s = {'state': st, 'address': g(k + '\\' + ra_pfx + 'NetworkAddress'),
             'protocol': g(k + '\\' + ra_pfx + 'ProtocolSequence'),
             'auth': g(k + '\\' + ra_pfx + 'AuthenticationLevel')}
        appid = g(k, 'AppID')
        dcom_addr = g(HKCR + 'AppID\\' + appid, 'RemoteServerName') if appid else None
        if st == REMOTE_DCOM:
            s['transport'], s['address'] = 'dcom', dcom_addr
        else:
            s['transport'] = 'ra'
            if s['address'] is None:
                s['address'] = g(k + '\\_RemoteServerName') or dcom_addr
        return s

    def _move(self, src, dst):
        if self.reg.exists(src):
            for n, v in self.reg.values(src):
                self.reg.set(dst, n, v)
            self.reg.delete_key(src)

    def _ra_set(self, clsid, address, protocol, auth, pfx):
        k = self.key(clsid)
        for n, v in (('NetworkAddress', address), ('ProtocolSequence', protocol), ('AuthenticationLevel', auth)):
            if v is None or v == '':
                self.reg.delete_key(k + '\\' + pfx + n)
            else:
                self.reg.set(k + '\\' + pfx + n, '', str(v))

    def _ra_aside(self, clsid):
        k = self.key(clsid)
        for n in ('NetworkAddress', 'ProtocolSequence', 'AuthenticationLevel'):
            self._move(k + '\\' + n, k + '\\_' + n)

    def _ra_active(self, clsid):
        k = self.key(clsid)
        for n in ('NetworkAddress', 'ProtocolSequence', 'AuthenticationLevel'):
            self._move(k + '\\_' + n, k + '\\' + n)

    def apply(self, clsid, transport, address, protocol, auth):
        """the Apply button"""
        k = self.key(clsid)
        st = self.state(clsid)
        if st == LOCAL:
            if transport == 'ra':
                self._ra_set(clsid, address, protocol, auth, '_')
            else:
                self.reg.set(k + '\\_RemoteServerName', '', address or '')
        elif transport == 'ra':
            if st == REMOTE_DCOM:               # (DCOM -> Remote Automation: the other way round)
                appid = self.reg.get(k, 'AppID')
                if appid:
                    self.reg.delete_key(HKCR + 'AppID\\' + appid)
                self.reg.set(k + '\\_RemoteServerName', '', address or '')
                self.reg.set(k + '\\InprocServer32', '', proxy_path())
            self._ra_set(clsid, address, protocol, auth, '')
        else:
            if st == REMOTE_RA:                 # (Remote Automation -> DCOM, oracle DEV-65/reg/25)
                self._ra_set(clsid, address, protocol, auth, '')
                self._ra_aside(clsid)
                self.reg.delete_key(k + '\\InprocServer32')
            clsid_v = clsid
            self.reg.set(k, 'AppID', clsid_v)
            self.reg.set(HKCR + 'AppID\\' + clsid_v, 'RemoteServerName', address or '')
        self.reg.flush()

    def set_remote(self, clsid, transport):
        """Register > Remote (oracle DEV-65/reg/23)"""
        k = self.key(clsid)
        if self.state(clsid) != LOCAL:
            return
        self._move(k + '\\LocalServer32', k + '\\_LocalServer32')
        if transport == 'ra':
            self._ra_active(clsid)
            self.reg.set(k + '\\InprocServer32', '', proxy_path())
        else:
            addr = self.reg.get(k + '\\_RemoteServerName') or ''
            self.reg.delete_key(k + '\\_RemoteServerName')
            self.reg.set(k, 'AppID', clsid)
            self.reg.set(HKCR + 'AppID\\' + clsid, 'RemoteServerName', addr)
        self.reg.flush()

    def set_local(self, clsid):
        """Register > Local (oracle DEV-65/reg/26)"""
        k = self.key(clsid)
        st = self.state(clsid)
        if st == LOCAL:
            return
        if st == REMOTE_RA:
            self._ra_aside(clsid)
            self.reg.delete_key(k + '\\InprocServer32')
        else:
            appid = self.reg.get(k, 'AppID') or clsid
            addr = self.reg.get(HKCR + 'AppID\\' + appid, 'RemoteServerName')
            if addr is not None:
                self.reg.set(k + '\\_RemoteServerName', '', addr)
            self.reg.delete_key(HKCR + 'AppID\\' + appid)
        self._move(k + '\\_LocalServer32', k + '\\LocalServer32')
        self.reg.flush()

    # -- Client Access
    def policy(self):
        v = self.reg.get(AM_KEY, 'RemoteActivationPolicy')
        return POLICY_VALUES.index(v) if v in POLICY_VALUES else 1

    def set_policy(self, index):
        self.reg.set(AM_KEY, 'RemoteActivationPolicy', POLICY_VALUES[index])
        self.reg.flush()

    def allowed(self, clsid):
        """Allow Remote Activation: the subkey AllowRemoteActivation = "Y" of the class (oracle DEV-65/reg/41;
        Disallow deletes it)"""
        return (self.reg.get(self.key(clsid) + '\\AllowRemoteActivation') or '').upper().startswith('Y')

    def set_allowed(self, clsid, on):
        if on:
            self.reg.set(self.key(clsid) + '\\AllowRemoteActivation', '', 'Y')
        else:
            self.reg.delete_key(self.key(clsid) + '\\AllowRemoteActivation')
        self.reg.flush()


def _components():
    """the classes of the components of LinBASIC Studio (Linux): (Project.Class, '') - they run here"""
    try:
        here = os.path.dirname(os.path.abspath(__file__))
        sys.path.insert(0, os.path.join(here, '..', '..', 'compiler'))
        from lbvc.driver import load_registry
        out = []
        for c in load_registry().values():
            for cl in c.get('classes', []):
                out.append((f"{c.get('name')}.{cl}", ''))
        return out
    except Exception:                           # noqa: BLE001
        return []


# ---------------------------------------------------------------- the window
def make_window(parent=None, reg=None):
    from PyQt6.QtCore import Qt
    from PyQt6.QtGui import QAction, QKeySequence, QPixmap, QPainter, QColor, QPen
    from PyQt6.QtWidgets import (QMainWindow, QWidget, QGridLayout, QVBoxLayout, QLabel, QListWidget, QTabWidget,
                                 QGroupBox, QRadioButton, QComboBox, QPushButton, QCheckBox, QMessageBox, QButtonGroup)

    def picture(state):
        pm = QPixmap(96, 36)
        pm.fill(QColor(0, 0, 0, 0))
        p = QPainter(pm)
        p.setPen(QPen(QColor(0, 0, 128)))

        def box(x):
            p.fillRect(x, 4, 28, 28, QColor(255, 255, 255))
            p.drawRect(x, 4, 28, 28)
            p.fillRect(x + 4, 8, 9, 9, QColor(0, 0, 220))
            p.fillRect(x + 15, 19, 9, 9, QColor(0, 0, 220))
        if state == LOCAL:
            box(34)
        else:
            box(4)
            box(64)
            p.drawLine(33, 18, 63, 18)
        p.end()
        return pm

    class RacMgr(QMainWindow):
        def __init__(self):
            super().__init__(parent)
            self.m = Manager(reg)
            self.setWindowTitle(TITLE)
            mb = self.menuBar()
            mf = mb.addMenu("&File")
            a = QAction("E&xit", self)
            a.triggered.connect(self.close)
            mf.addAction(a)
            mr = mb.addMenu("&Register")
            self.a_remote = QAction("&Remote", self, checkable=True)
            self.a_remote.setShortcut(QKeySequence("Ctrl+R"))
            self.a_remote.triggered.connect(self.do_remote)
            self.a_local = QAction("&Local", self, checkable=True)
            self.a_local.setShortcut(QKeySequence("Ctrl+L"))
            self.a_local.triggered.connect(self.do_local)
            mr.addAction(self.a_remote)
            mr.addAction(self.a_local)
            mr.addSeparator()
            a = QAction("Re&fresh List", self)
            a.setShortcut(QKeySequence("F5"))
            a.triggered.connect(self.refresh)
            mr.addAction(a)
            a = QAction("Show &CLSID", self)
            a.setShortcut(QKeySequence("Ctrl+C"))
            a.triggered.connect(self.show_clsid)
            mr.addAction(a)
            mp = mb.addMenu("&Permissions")
            self.a_allow = QAction("&Allow Remote Activation", self)
            self.a_allow.triggered.connect(lambda: self.set_allowed(True))
            self.a_disallow = QAction("&Disallow Remote Activation", self)
            self.a_disallow.triggered.connect(lambda: self.set_allowed(False))
            mp.addAction(self.a_allow)
            mp.addAction(self.a_disallow)
            mp.addSeparator()
            self.a_acl = QAction("&Edit ACL...", self)
            self.a_acl.triggered.connect(self.edit_acl)
            mp.addAction(self.a_acl)
            w = QWidget()
            self.setCentralWidget(w)
            g = QGridLayout(w)
            g.addWidget(QLabel("COM &Classes"), 0, 0)
            self.list = QListWidget()
            self.list.setMinimumWidth(190)
            g.addWidget(self.list, 1, 0)
            self.tabs = QTabWidget()
            g.addWidget(self.tabs, 1, 1)
            # Client Access
            ca = QWidget()
            cl = QVBoxLayout(ca)
            pol = QGroupBox("System Security Policy")
            pl = QVBoxLayout(pol)
            self.policy = QButtonGroup(self)
            for i, t in enumerate(POLICIES):
                rb = QRadioButton(t)
                self.policy.addButton(rb, i)
                pl.addWidget(rb)
            cl.addWidget(pol)
            cl.addStretch()
            self.acl_btn = QPushButton("&Edit ACL...")
            self.acl_btn.clicked.connect(self.edit_acl)
            cl.addWidget(self.acl_btn, 0, Qt.AlignmentFlag.AlignHCenter)
            self.allow = QCheckBox("Allow &Remote Activation")
            self.allow.clicked.connect(lambda on: self.set_allowed(on))
            cl.addWidget(self.allow)
            self.tabs.addTab(ca, "Client &Access")
            self.tabs.setTabToolTip(0, "Sets client access information on the server-side")
            # Server Connection
            sc = QWidget()
            sl = QVBoxLayout(sc)
            self.pic = QLabel()
            self.pic.setAlignment(Qt.AlignmentFlag.AlignHCenter)
            sl.addWidget(self.pic)
            self.state_label = QLabel("Local")
            self.state_label.setAlignment(Qt.AlignmentFlag.AlignHCenter)
            sl.addWidget(self.state_label)
            tr = QGroupBox("Remote Transport")
            tl = QVBoxLayout(tr)
            self.dcom = QRadioButton("Distributed C&OM")
            self.ra = QRadioButton("&Remote Automation")
            tl.addWidget(self.dcom)
            tl.addWidget(self.ra)
            sl.addWidget(tr)
            sl.addWidget(QLabel("&Network Address:"))
            self.addr = QComboBox()
            self.addr.setEditable(True)
            sl.addWidget(self.addr)
            self.plabel = QLabel("Network &Protocol:")
            sl.addWidget(self.plabel)
            self.proto = QComboBox()
            self.proto.addItems([p[0] for p in PROTOCOLS])
            sl.addWidget(self.proto)
            self.alabel = QLabel("&Authentication Level:")
            sl.addWidget(self.alabel)
            self.auth = QComboBox()
            self.auth.addItems([a[0] for a in AUTH_LEVELS])
            sl.addWidget(self.auth)
            self.apply_btn = QPushButton("Apply")
            self.apply_btn.clicked.connect(self.do_apply)
            sl.addWidget(self.apply_btn, 0, Qt.AlignmentFlag.AlignRight)
            self.tabs.addTab(sc, "&Server Connection")
            self.tabs.setTabToolTip(1, "Sets client-side information")
            self.tabs.setCurrentIndex(1)
            self.ra.toggled.connect(self._mode)
            self.list.currentRowChanged.connect(self.select)
            self.policy.idClicked.connect(self.set_policy)
            self.classes = []
            self.refresh()

        def clsid(self):
            r = self.list.currentRow()
            return self.classes[r][1] if 0 <= r < len(self.classes) else None

        def refresh(self):
            cur = self.list.currentItem().text() if self.list.currentItem() else None
            self.classes = self.m.classes()
            self.list.blockSignals(True)
            self.list.clear()
            self.list.addItems([p for p, _c in self.classes])
            self.list.blockSignals(False)
            names = [p for p, _c in self.classes]
            self.list.setCurrentRow(names.index(cur) if cur in names else 0 if names else -1)
            pb = self.policy.button(self.m.policy())
            if pb:
                pb.setChecked(True)
            self.select()

        def _mode(self):
            ra = self.ra.isChecked()
            for wdg in (self.proto, self.plabel, self.auth, self.alabel):
                wdg.setEnabled(ra)

        def select(self, *_):
            c = self.clsid()
            ok = bool(c)
            for wdg in (self.apply_btn, self.addr, self.dcom, self.ra, self.allow):
                wdg.setEnabled(ok)
            if not c:
                return
            s = self.m.settings(c)
            st = s['state']
            self.pic.setPixmap(picture(st))
            self.state_label.setText({LOCAL: "Local", REMOTE_RA: "Remote:  Remote Automation",
                                      REMOTE_DCOM: "Remote:  Distributed COM"}[st])
            (self.dcom if s['transport'] == 'dcom' else self.ra).setChecked(True)
            self.addr.clear()
            self.addr.addItem("(None)")
            if s['address']:
                self.addr.addItem(s['address'])
                self.addr.setCurrentIndex(1)
            prot = [p[1] for p in PROTOCOLS]
            self.proto.setCurrentIndex(prot.index(s['protocol']) if s['protocol'] in prot else 0)
            lv = [a[1] for a in AUTH_LEVELS]
            try:
                a = int(s['auth']) if s['auth'] is not None else None
            except ValueError:
                a = None
            self.auth.setCurrentIndex(lv.index(a) if a in lv else 0)
            self.a_remote.setChecked(st != LOCAL)
            self.a_local.setChecked(st == LOCAL)
            self.allow.setChecked(self.m.allowed(c))
            acl = self.policy.checkedId() == 2
            self.acl_btn.setEnabled(acl)
            self.a_acl.setEnabled(acl)
            self._mode()

        def values(self):
            addr = self.addr.currentText().strip()
            if addr == "(None)":
                addr = ''
            return ('ra' if self.ra.isChecked() else 'dcom', addr, PROTOCOLS[self.proto.currentIndex()][1],
                    AUTH_LEVELS[self.auth.currentIndex()][1])

        def _guard(self, f, *a):
            try:
                f(*a)
            except regstore.RegError as e:
                QMessageBox.critical(self, TITLE, f"The registry could not be changed: {e}")
            self.select()

        def do_apply(self):
            c = self.clsid()
            if c:
                self._guard(self.m.apply, c, *self.values())

        def do_remote(self):
            c = self.clsid()
            if c:
                self._guard(self.m.set_remote, c, 'ra' if self.ra.isChecked() else 'dcom')

        def do_local(self):
            c = self.clsid()
            if c:
                self._guard(self.m.set_local, c)

        def show_clsid(self):
            c = self.clsid()
            if c:
                QMessageBox.information(self, TITLE, f"{self.classes[self.list.currentRow()][0]}\n\nCLSID: {c}")

        def set_policy(self, i):
            self._guard(self.m.set_policy, i)

        def set_allowed(self, on):
            c = self.clsid()
            if c:
                self._guard(self.m.set_allowed, c, on)

        def edit_acl(self):
            """the permissions of the class's key: on Windows the Registry Editor at that key (Edit > Permissions)"""
            c = self.clsid()
            if not c:
                return
            if os.name != 'nt':
                QMessageBox.information(self, TITLE, "The permissions of a key are a matter of Windows.")
                return
            try:
                import winreg
                import subprocess
                k = winreg.CreateKey(winreg.HKEY_CURRENT_USER,
                                     r'Software\Microsoft\Windows\CurrentVersion\Applets\Regedit')
                winreg.SetValueEx(k, 'LastKey', 0, winreg.REG_SZ, 'Computer\\HKEY_CLASSES_ROOT\\CLSID\\' + c)
                subprocess.Popen(['regedit.exe', '-m'])
            except OSError as e:
                QMessageBox.critical(self, TITLE, str(e))

    return RacMgr()


def main(argv=None):
    from PyQt6.QtWidgets import QApplication
    app = QApplication.instance() or QApplication(sys.argv[:1])
    w = make_window()
    w.resize(520, 440)
    w.show()
    return app.exec()


if __name__ == '__main__':
    sys.exit(main())
