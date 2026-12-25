# LinBASIC Studio - the registry of the Remote Automation tools (Phase 65)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The registry the Client Registration utility (clireg), the Remote Automation Connection Manager (racmgr) and the
Automation Manager (autmgr) read and write.

On Windows it is the registry of Windows (HKEY_CLASSES_ROOT, HKEY_LOCAL_MACHINE), as VB6's CLIREG32 and RACMGR32 use
it. On Linux there is no registry: the keys are kept in a text file in the format of REGEDIT4 (registry.reg beside
the components.json of LinBASIC Studio, or LBVC_REMOTE_REGISTRY), which the runtime reads to find the computer of a
class registered for Remote Automation (CreateObject).

Paths are given as "HKEY_CLASSES_ROOT\\CLSID\\{...}" (or HKCR\\..., HKLM\\...); values by name, '' (or None) being the
default value. Values are strings, or ints (REG_DWORD)."""
import os

ROOTS = {'hkcr': 'HKEY_CLASSES_ROOT', 'hkey_classes_root': 'HKEY_CLASSES_ROOT',
         'hklm': 'HKEY_LOCAL_MACHINE', 'hkey_local_machine': 'HKEY_LOCAL_MACHINE',
         'hkcu': 'HKEY_CURRENT_USER', 'hkey_current_user': 'HKEY_CURRENT_USER'}


class RegError(Exception):
    pass


def split(path):
    root, _, rest = path.replace('/', '\\').partition('\\')
    r = ROOTS.get(root.lower())
    if r is None:
        raise RegError(f"not a key of the registry: {path}")
    return r, rest.strip('\\')


def store_path():
    p = os.environ.get('LBVC_REMOTE_REGISTRY')
    if p:
        return p
    base = os.environ.get('XDG_CONFIG_HOME') or os.path.join(os.path.expanduser('~'), '.config')
    return os.path.join(base, 'linbasic-studio', 'registry.reg')


class FileRegistry:
    """the keys in a REGEDIT4 text file (Linux, or LBVC_REMOTE_REGISTRY on Windows for the tests)"""

    def __init__(self, path=None):
        self.path = path or store_path()
        self.keys = {}                          # lower full path -> (spelling, {lower name: (name, value)})
        self.load()

    # -- the file
    def load(self):
        self.keys = {}
        try:
            text = open(self.path, encoding='utf-8').read()
        except OSError:
            return
        cur = None
        for line in text.splitlines():
            line = line.strip()
            if line.startswith('[') and line.endswith(']'):
                cur = self._key(line[1:-1], create=True)
            elif cur is not None and '=' in line:
                name, value = _parse_value(line)
                cur[1][(name or '').lower()] = (name or '', value)

    def save(self):
        out = ['REGEDIT4', '']
        for low in sorted(self.keys):
            spell, vals = self.keys[low]
            out.append(f'[{spell}]')
            for vl in sorted(vals):
                name, value = vals[vl]
                out.append(_format_value(name, value))
            out.append('')
        os.makedirs(os.path.dirname(os.path.abspath(self.path)), exist_ok=True)
        with open(self.path, 'w', encoding='utf-8') as f:
            f.write('\n'.join(out))

    def _key(self, path, create=False):
        root, rest = split(path)
        full = root + ('\\' + rest if rest else '')
        k = self.keys.get(full.lower())
        if k is None and create:
            parts = full.split('\\')
            for i in range(1, len(parts) + 1):      # (the parents too, as the registry has them)
                p = '\\'.join(parts[:i])
                self.keys.setdefault(p.lower(), (p, {}))
            k = self.keys[full.lower()]
        return k

    # -- the operations
    def exists(self, path):
        return self._key(path) is not None

    def get(self, path, name=''):
        k = self._key(path)
        if k is None:
            return None
        v = k[1].get((name or '').lower())
        return v[1] if v else None

    def values(self, path):
        k = self._key(path)
        return [] if k is None else [v for v in k[1].values()]

    def set(self, path, name, value):
        k = self._key(path, create=True)
        k[1][(name or '').lower()] = (name or '', value)

    def create(self, path):
        self._key(path, create=True)

    def delete_value(self, path, name):
        k = self._key(path)
        if k is not None:
            k[1].pop((name or '').lower(), None)

    def delete_key(self, path):
        """the key and all its subkeys"""
        root, rest = split(path)
        full = (root + ('\\' + rest if rest else '')).lower()
        for low in [x for x in self.keys if x == full or x.startswith(full + '\\')]:
            del self.keys[low]

    def subkeys(self, path):
        root, rest = split(path)
        full = (root + ('\\' + rest if rest else '')).lower()
        n = full.count('\\') + 1
        return sorted({self.keys[x][0].split('\\')[n] for x in self.keys
                       if x.startswith(full + '\\') and x.count('\\') >= n}, key=str.lower)

    def flush(self):
        self.save()


def _parse_value(line):
    if line.startswith('@='):
        name, rest = '', line[2:]
    elif line.startswith('"'):
        i = 1
        name = ''
        while i < len(line) and line[i] != '"':
            if line[i] == '\\' and i + 1 < len(line):
                i += 1
            name += line[i]
            i += 1
        rest = line[i + 2:] if line[i + 1:i + 2] == '=' else ''
    else:
        return None, None
    if rest.startswith('dword:'):
        return name, int(rest[6:], 16)
    if rest.startswith('"') and rest.endswith('"'):
        return name, rest[1:-1].replace('\\"', '"').replace('\\\\', '\\')
    return name, rest


def _format_value(name, value):
    n = '@' if not name else '"' + name.replace('\\', '\\\\').replace('"', '\\"') + '"'
    if isinstance(value, int):
        return f'{n}=dword:{value & 0xFFFFFFFF:08x}'
    return n + '="' + str(value).replace('\\', '\\\\').replace('"', '\\"') + '"'


class WinRegistry:
    """the registry of Windows (winreg); flush() does nothing"""

    def __init__(self):
        import winreg
        self.w = winreg
        self.hives = {'HKEY_CLASSES_ROOT': winreg.HKEY_CLASSES_ROOT, 'HKEY_LOCAL_MACHINE': winreg.HKEY_LOCAL_MACHINE,
                      'HKEY_CURRENT_USER': winreg.HKEY_CURRENT_USER}

    def _open(self, path, write=False, create=False):
        root, rest = split(path)
        w = self.w
        access = (w.KEY_ALL_ACCESS if write else w.KEY_READ)
        try:
            if create:
                return w.CreateKeyEx(self.hives[root], rest, 0, access)
            return w.OpenKey(self.hives[root], rest, 0, access)
        except FileNotFoundError:
            return None
        except PermissionError as e:
            raise RegError(f"{path}: {e}")

    def exists(self, path):
        k = self._open(path)
        if k is None:
            return False
        k.Close()
        return True

    def get(self, path, name=''):
        k = self._open(path)
        if k is None:
            return None
        try:
            return self.w.QueryValueEx(k, name or '')[0]
        except FileNotFoundError:
            return None
        finally:
            k.Close()

    def values(self, path):
        k = self._open(path)
        if k is None:
            return []
        out, i = [], 0
        try:
            while True:
                try:
                    n, v, _t = self.w.EnumValue(k, i)
                except OSError:
                    break
                out.append((n, v))
                i += 1
        finally:
            k.Close()
        return out

    def set(self, path, name, value):
        k = self._open(path, write=True, create=True)
        try:
            if isinstance(value, int):
                self.w.SetValueEx(k, name or '', 0, self.w.REG_DWORD, value & 0xFFFFFFFF)
            else:
                self.w.SetValueEx(k, name or '', 0, self.w.REG_SZ, str(value))
        except PermissionError as e:
            raise RegError(f"{path}: {e}")
        finally:
            k.Close()

    def create(self, path):
        k = self._open(path, write=True, create=True)
        k.Close()

    def delete_value(self, path, name):
        k = self._open(path, write=True)
        if k is None:
            return
        try:
            self.w.DeleteValue(k, name or '')
        except FileNotFoundError:
            pass
        finally:
            k.Close()

    def delete_key(self, path):
        for sk in self.subkeys(path):
            self.delete_key(path + '\\' + sk)
        root, rest = split(path)
        try:
            self.w.DeleteKey(self.hives[root], rest)
        except FileNotFoundError:
            pass
        except PermissionError as e:
            raise RegError(f"{path}: {e}")

    def subkeys(self, path):
        k = self._open(path)
        if k is None:
            return []
        out, i = [], 0
        try:
            while True:
                try:
                    out.append(self.w.EnumKey(k, i))
                except OSError:
                    break
                i += 1
        finally:
            k.Close()
        return out

    def flush(self):
        pass


def open_registry():
    """the registry of this computer: Windows' own; on Linux (or with LBVC_REMOTE_REGISTRY) the file"""
    if os.name == 'nt' and not os.environ.get('LBVC_REMOTE_REGISTRY'):
        return WinRegistry()
    return FileRegistry()
