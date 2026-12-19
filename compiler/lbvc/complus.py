# LinBASIC Studio - the COM+ catalog of a component (Phase 54): <Component>.complus, the file the runtime reads
# (runtime/mts.c) for the components compiled into a program - the application, its roles and their members, the
# settings of each class (access checks and roles, Just-In-Time activation, object pooling, transaction) - edited as
# Component Services edits the catalog of COM+, and turned into the script of COMAdmin that makes the same
# application in COM+ itself on Windows (lbvc --complus APP).
#   lbvc --complus-admin FILE.complus [show]
#   lbvc --complus-admin FILE.complus new PROJECT.vbp          a catalog with the creatable classes of an ActiveX DLL
#   lbvc --complus-admin FILE.complus app KEY=VALUE ...         Name, Activation, AccessChecks, AccessChecksLevel
#   lbvc --complus-admin FILE.complus role add|remove NAME
#   lbvc --complus-admin FILE.complus member add|remove ROLE MEMBER
#   lbvc --complus-admin FILE.complus component PROGID KEY=VALUE ...
#   lbvc --complus-admin FILE.complus component-role PROGID add|remove ROLE
#   lbvc --complus-admin FILE.complus vbs DLL                   the script of COMAdmin (FILE.vbs)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
import os
import re
import sys

APP_KEYS = ('Name', 'Activation', 'AccessChecks', 'AccessChecksLevel')
COMP_KEYS = ('Application', 'AccessChecks', 'Roles', 'JustInTimeActivation', 'ObjectPooling', 'MinPoolSize',
             'MaxPoolSize', 'CreationTimeout', 'ThreadingModel', 'Transaction')
TX = {'notsupported': 1, 'disabled': 0, 'supported': 2, 'required': 3, 'requiresnew': 4}
TX_OF_MODE = {0: 'NotSupported', 1: 'NotSupported', 2: 'Required', 3: 'Supported', 4: 'RequiresNew'}
NO_POOL = ("0x8011043F: COM+ does not pool an apartment-threaded class (VB6's and LinBASIC's classes are "
           "Apartment); ThreadingModel = Both lets LinBASIC's runtime pool it")


class Catalog:
    """the sections of a .complus file, in their order: [Application], [Role NAME], [Component PROGID]"""

    def __init__(self, path):
        self.path = path
        self.sections = []                      # (header, [(key, value)])
        self.comments = []
        if os.path.exists(path):
            self.read()

    def read(self):
        cur = None
        with open(self.path, encoding='cp1252', errors='replace') as f:
            for line in f:
                s = line.strip()
                if not s or s[0] in ';#':
                    if cur is None and s:
                        self.comments.append(s)
                    continue
                if s.startswith('['):
                    cur = (s.strip('[]').strip(), [])
                    self.sections.append(cur)
                elif '=' in s and cur is not None:
                    k, v = s.split('=', 1)
                    cur[1].append((k.strip(), v.strip()))

    def write(self):
        out = list(self.comments) or ['; The COM+ catalog of a component (LinBASIC Studio): lbvc --complus-admin edits it']
        for h, kv in self.sections:
            out.append('')
            out.append(f'[{h}]')
            out += [f'{k} = {v}' for k, v in kv]
        with open(self.path, 'w', encoding='cp1252', newline='\r\n') as f:
            f.write('\n'.join(out) + '\n')

    def section(self, header, create=False):
        for h, kv in self.sections:
            if h.lower() == header.lower():
                return kv
        if not create:
            return None
        kv = []
        self.sections.append((header, kv))
        return kv

    @staticmethod
    def get(kv, key, default=''):
        for k, v in kv or []:
            if k.lower() == key.lower():
                return v
        return default

    @staticmethod
    def put(kv, key, value):
        for i, (k, v) in enumerate(kv):
            if k.lower() == key.lower():
                if value is None:
                    del kv[i]
                else:
                    kv[i] = (k, value)
                return
        if value is not None:
            kv.append((key, value))

    def roles(self):
        return [(h[5:].strip(), kv) for h, kv in self.sections if h.lower().startswith('role ')]

    def components(self):
        return [(h[10:].strip(), kv) for h, kv in self.sections if h.lower().startswith('component ')]


def _list(v):
    return [x.strip() for x in v.split(',') if x.strip()]


def _yes(v):
    return v.strip().lower() in ('1', 'true', 'yes', '-1')


def check(cat):
    """what the catalog of COM+ would refuse (as COMAdmin's SaveChanges)"""
    errs = []
    roles = {n.lower() for n, _ in cat.roles()}
    for pid, kv in cat.components():
        for r in _list(Catalog.get(kv, 'Roles')):
            if r.lower() not in roles:
                errs.append(f"{pid}: the role {r} is not a role of the application")
        if _yes(Catalog.get(kv, 'ObjectPooling', '0')):
            tm = Catalog.get(kv, 'ThreadingModel', 'Apartment').lower()
            if tm not in ('both', 'free', 'neutral'):
                errs.append(f"{pid}: ObjectPooling: {NO_POOL}")
            try:
                mn = int(Catalog.get(kv, 'MinPoolSize', '0'))
                mx = int(Catalog.get(kv, 'MaxPoolSize', '1048576'))
                to = int(Catalog.get(kv, 'CreationTimeout', '60000'))
                if mn < 0 or mx < 1 or mn > mx or to < 0:
                    errs.append(f"{pid}: MinPoolSize {mn} / MaxPoolSize {mx} / CreationTimeout {to} are not valid")
            except ValueError:
                errs.append(f"{pid}: the sizes of the pool are not numbers")
        t = Catalog.get(kv, 'Transaction')
        if t and t.lower() not in TX:
            errs.append(f"{pid}: Transaction {t}: NotSupported, Supported, Required or RequiresNew")
    return errs


def show(cat):
    app = cat.section('Application') or []
    name = Catalog.get(app, 'Name', os.path.splitext(os.path.basename(cat.path))[0])
    print(f"Application {name}: {Catalog.get(app, 'Activation', 'Library')} application, access checks "
          f"{'on' if _yes(Catalog.get(app, 'AccessChecks', '0')) else 'off'} (level "
          f"{Catalog.get(app, 'AccessChecksLevel', '1')}: {'process and component' if Catalog.get(app, 'AccessChecksLevel', '1') != '0' else 'process'})")
    for n, kv in cat.roles():
        print(f"  role {n}: {', '.join(_list(Catalog.get(kv, 'Users'))) or '(no members)'}")
    for pid, kv in cat.components():
        s = [f"{k}={v}" for k, v in kv]
        print(f"  component {pid}: {', '.join(s) or '(the defaults)'}")
    for e in check(cat):
        print(f"  ! {e}")


def new_from_vbp(cat, vbp):
    """the creatable classes of an ActiveX DLL (with their MTSTransactionMode)"""
    d = os.path.dirname(os.path.abspath(vbp))
    text = open(vbp, 'rb').read().decode('cp1252')
    name = re.search(r'(?im)^Name="?([^"\r\n]+)"?', text)
    proj = name.group(1) if name else os.path.splitext(os.path.basename(vbp))[0]
    app = cat.section('Application', True)
    if not Catalog.get(app, 'Name'):
        Catalog.put(app, 'Name', proj)
        Catalog.put(app, 'Activation', 'Library')
        Catalog.put(app, 'AccessChecks', '0')
        Catalog.put(app, 'AccessChecksLevel', '1')
    for m in re.finditer(r'(?im)^Class=([^;\r\n]+);\s*([^\r\n]+)', text):
        p = os.path.join(d, m.group(2).strip().replace('\\', os.sep))
        try:
            src = open(p, 'rb').read().decode('cp1252')
        except OSError:
            continue
        if not re.search(r'(?im)^Attribute VB_Creatable\s*=\s*True', src):
            continue
        mode = re.search(r'(?im)^\s*MTSTransactionMode\s*=\s*(\d)', src)
        kv = cat.section(f'Component {proj}.{m.group(1).strip()}', True)
        if not Catalog.get(kv, 'Transaction'):
            Catalog.put(kv, 'Transaction', TX_OF_MODE.get(int(mode.group(1)) if mode else 0, 'NotSupported'))


VBS_HEAD = r"""' {name}.vbs - LinBASIC Studio: the COM+ application of {catalog} in COM+ itself (COMAdmin), with its roles and
' the settings of its components; "cscript {name}.vbs /remove" removes it. It needs the rights of an administrator.
Option Explicit
Dim cat, apps, app, comps, c, roles, role, users, u, rc, i, fso, dll, remove, net
Set fso = CreateObject("Scripting.FileSystemObject")
Set net = CreateObject("WScript.Network")
dll = fso.BuildPath(fso.GetParentFolderName(WScript.ScriptFullName), "{dll}")
remove = WScript.Arguments.Count > 0
If remove Then remove = LCase(WScript.Arguments(0)) = "/remove"
Set cat = CreateObject("COMAdmin.COMAdminCatalog")
Set apps = cat.GetCollection("Applications")
apps.Populate
For i = apps.Count - 1 To 0 Step -1
    If LCase(apps.Item(i).Name) = LCase("{app}") Then
        On Error Resume Next
        cat.ShutdownApplication apps.Item(i).Name
        On Error GoTo 0
        apps.Remove i
    End If
Next
apps.SaveChanges
If remove Then
    WScript.Echo "COM+ application {app} removed"
    WScript.Quit 0
End If
Set app = apps.Add
app.Value("Name") = "{app}"
app.Value("Activation") = {activation}
app.Value("ApplicationAccessChecksEnabled") = {checks}
app.Value("AccessChecksLevel") = {level}
apps.SaveChanges
cat.InstallComponent app.Value("ID"), dll, "", ""
Set roles = apps.GetCollection("Roles", app.Key)
roles.Populate
"""


def _vbs_str(s):
    s = s.replace('"', '""')
    s = re.sub(r'(?i)%USERDOMAIN%', '" & net.UserDomain & "', s)
    s = re.sub(r'(?i)%COMPUTERNAME%', '" & net.ComputerName & "', s)
    s = re.sub(r'(?i)%USERNAME%', '" & net.UserName & "', s)
    return '"' + s + '"'


def vbs(cat, dll, path, app_name=None, server=None):
    app = cat.section('Application') or []
    name = app_name or Catalog.get(app, 'Name', os.path.splitext(os.path.basename(cat.path))[0])
    if server is not None:
        app = list(app)
        Catalog.put(app, 'Activation', 'Server' if server else 'Library')
    out = [VBS_HEAD.format(name=os.path.splitext(os.path.basename(path))[0], catalog=os.path.basename(cat.path),
                           dll=os.path.basename(dll), app=name.replace('"', ''),
                           activation=1 if Catalog.get(app, 'Activation', 'Library').lower() == 'server' else 0,
                           checks='True' if _yes(Catalog.get(app, 'AccessChecks', '0')) else 'False',
                           level=1 if Catalog.get(app, 'AccessChecksLevel', '1') != '0' else 0)]
    for n, kv in cat.roles():
        out.append(f'Set role = roles.Add\nrole.Value("Name") = {_vbs_str(n)}\nroles.SaveChanges')
        out.append('Set users = roles.GetCollection("UsersInRole", role.Key)\nusers.Populate')
        for u in _list(Catalog.get(kv, 'Users')):
            out.append(f'Set u = users.Add\nu.Value("User") = {_vbs_str(u)}')
        out.append('users.SaveChanges')
    out.append('Set comps = apps.GetCollection("Components", app.Key)\ncomps.Populate\nFor i = 0 To comps.Count - 1\n'
               '    Set c = comps.Item(i)\n    Select Case LCase(c.Name)')
    later = []
    for pid, kv in cat.components():
        sets = []
        for k, prop in (('AccessChecks', 'ComponentAccessChecksEnabled'), ('JustInTimeActivation', 'JustInTimeActivation')):
            v = Catalog.get(kv, k)
            if v:
                sets.append(f'c.Value("{prop}") = {"True" if _yes(v) else "False"}')
        if _yes(Catalog.get(kv, 'ObjectPooling', '0')):
            # (COM+ pools no class of an ActiveX DLL of VB6 or LinBASIC Studio - apartment threaded, no aggregation:
            #  its SaveChanges would refuse the whole collection, 0x8011043F)
            sets.append("' ObjectPooling: COM+ pools no apartment-threaded class (0x8011043F): the runtime's own pooling only")
        t = Catalog.get(kv, 'Transaction')
        if t:
            sets.append(f'c.Value("Transaction") = {TX[t.lower()]}')
        if sets:
            out.append(f'    Case {_vbs_str(pid.lower())}\n        ' + '\n        '.join(sets))
        if _list(Catalog.get(kv, 'Roles')):
            later.append((pid, _list(Catalog.get(kv, 'Roles'))))
    out.append('    End Select\nNext\ncomps.SaveChanges')
    if later:
        out.append('comps.Populate\nFor i = 0 To comps.Count - 1\n    Set c = comps.Item(i)\n'
                   '    Set rc = comps.GetCollection("RolesForComponent", c.Key)\n    rc.Populate\n    Select Case LCase(c.Name)')
        for pid, rs in later:
            out.append(f'    Case {_vbs_str(pid.lower())}\n' +
                       '\n'.join(f'        Set role = rc.Add: role.Value("Name") = {_vbs_str(r)}' for r in rs))
        out.append('    End Select\n    rc.SaveChanges\nNext')
    out.append(f'WScript.Echo "{os.path.basename(dll)} installed in the COM+ application {name.replace(chr(34), "")}"')
    with open(path, 'w', encoding='cp1252', newline='\r\n') as f:
        f.write('\n'.join(out) + '\n')
    return path


def main(args):
    """lbvc --complus-admin FILE [COMMAND ...]"""
    if not args:
        sys.stderr.write(__doc__ or '')
        return 2
    cat = Catalog(args[0])
    cmd = [a for a in args[1:]]
    if not cmd or cmd[0] == 'show':
        if not os.path.exists(cat.path):
            raise SystemExit(f"lbvc: {cat.path} does not exist (lbvc --complus-admin {cat.path} new PROJECT.vbp)")
        show(cat)
        return 1 if check(cat) else 0
    c = cmd[0]
    if c == 'new' and len(cmd) == 2:
        new_from_vbp(cat, cmd[1])
    elif c == 'app':
        kv = cat.section('Application', True)
        for a in cmd[1:]:
            k, _, v = a.partition('=')
            if k.strip() not in APP_KEYS:
                raise SystemExit(f"lbvc: app {k}: {', '.join(APP_KEYS)}")
            Catalog.put(kv, k.strip(), v.strip())
    elif c == 'role' and len(cmd) == 3 and cmd[1] in ('add', 'remove'):
        if cmd[1] == 'add':
            cat.section(f'Role {cmd[2]}', True)
        else:
            cat.sections = [(h, kv) for h, kv in cat.sections if h.lower() != f'role {cmd[2]}'.lower()]
            for _, kv in cat.components():
                rs = [r for r in _list(Catalog.get(kv, 'Roles')) if r.lower() != cmd[2].lower()]
                Catalog.put(kv, 'Roles', ', '.join(rs) if rs else None)
    elif c == 'member' and len(cmd) == 4 and cmd[1] in ('add', 'remove'):
        kv = cat.section(f'Role {cmd[2]}')
        if kv is None:
            raise SystemExit(f"lbvc: no role {cmd[2]}")
        us = _list(Catalog.get(kv, 'Users'))
        if cmd[1] == 'add' and cmd[3].lower() not in (u.lower() for u in us):
            us.append(cmd[3])
        elif cmd[1] == 'remove':
            us = [u for u in us if u.lower() != cmd[3].lower()]
        Catalog.put(kv, 'Users', ', '.join(us) if us else None)
    elif c == 'component' and len(cmd) >= 2:
        kv = cat.section(f'Component {cmd[1]}', True)
        for a in cmd[2:]:
            k, _, v = a.partition('=')
            k = next((x for x in COMP_KEYS if x.lower() == k.strip().lower()), None)
            if not k:
                raise SystemExit(f"lbvc: component {a}: {', '.join(COMP_KEYS)}")
            Catalog.put(kv, k, v.strip() if v.strip() else None)
    elif c == 'component-role' and len(cmd) == 4 and cmd[2] in ('add', 'remove'):
        kv = cat.section(f'Component {cmd[1]}', True)
        rs = _list(Catalog.get(kv, 'Roles'))
        if cmd[2] == 'add' and cmd[3].lower() not in (r.lower() for r in rs):
            rs.append(cmd[3])
        elif cmd[2] == 'remove':
            rs = [r for r in rs if r.lower() != cmd[3].lower()]
        Catalog.put(kv, 'Roles', ', '.join(rs) if rs else None)
    elif c == 'vbs' and len(cmd) == 2:
        p = vbs(cat, cmd[1], os.path.splitext(cat.path)[0] + '.vbs')
        print(f"lbvc: {p} written (cscript {os.path.basename(p)} on Windows, as an administrator)")
        return 0
    else:
        raise SystemExit("lbvc: --complus-admin FILE [show | new PROJECT.vbp | app KEY=VALUE... | role add|remove NAME | "
                         "member add|remove ROLE MEMBER | component PROGID KEY=VALUE... | "
                         "component-role PROGID add|remove ROLE | vbs DLL]")
    errs = check(cat)
    for e in errs:
        sys.stderr.write(f"lbvc: {e}\n")
    if any('0x8011043F' in e for e in errs) and c == 'component':
        raise SystemExit(1)                     # (as COMAdmin's SaveChanges: nothing written)
    cat.write()
    show(cat)
    return 0
