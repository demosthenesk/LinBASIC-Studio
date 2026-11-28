# LinBASIC Studio - lbvc: which Wine (Phase 15.6; decision 28/11/2026: a global setting and a file of the program)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The Wine of LinBASIC Studio on Linux: the one the COM host of the programs runs in (runtime/comhost.c), the one
whose registry gives the type libraries (reflibs) and that runs the helper of the ActiveX controls of the designer.

The global setting is Tools > Options of the IDE: $XDG_CONFIG_HOME/linbasic-studio/comhost.conf, lines key=value:
    wine=<the program of Wine>    (empty: "wine" of the PATH)
    prefix=<WINEPREFIX>           (empty: WINEPREFIX, else ~/.wine)
A made program reads the same file, after a file <program>.wine next to it (the same keys; a relative path is
relative to the program's folder): a program can carry its own prefix (comhost.c)."""
import os


def conf_path():
    base = os.environ.get('XDG_CONFIG_HOME') or os.path.join(os.path.expanduser('~'), '.config')
    return os.path.join(base, 'linbasic-studio', 'comhost.conf')


def read_conf(path=None):
    """{'wine': ..., 'prefix': ...} of a file of settings (what it has)"""
    out = {}
    try:
        with open(path or conf_path(), encoding='utf-8') as f:
            for line in f:
                line = line.strip()
                if not line or line[0] in '#;[' or '=' not in line:
                    continue
                k, _, v = line.partition('=')
                v = v.strip().strip('"')
                if v:
                    out[k.strip().lower()] = os.path.expanduser(v)
    except OSError:
        pass
    return out


def write_conf(wine, prefix):
    """the global setting (Tools > Options); both empty: no file (the defaults)"""
    p = conf_path()
    if not wine and not prefix:
        try:
            os.remove(p)
        except OSError:
            pass
        return
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, 'w', encoding='utf-8') as f:
        f.write('# LinBASIC Studio: the Wine of the objects of COM of the programs on Linux (Tools > Options)\n')
        if wine:
            f.write(f'wine={wine}\n')
        if prefix:
            f.write(f'prefix={prefix}\n')


def default_prefix():
    return os.environ.get('WINEPREFIX') or os.path.join(os.path.expanduser('~'), '.wine')


def prefix():
    """the prefix of the global setting, else WINEPREFIX, else ~/.wine"""
    return read_conf().get('prefix') or default_prefix()


def program():
    """the program of Wine of the global setting, else LBVC_WINE, else wine"""
    return read_conf().get('wine') or os.environ.get('LBVC_WINE') or 'wine'


def env(base=None):
    """an environment for a program of Wine: the prefix, and no debug output"""
    e = dict(os.environ if base is None else base)
    e['WINEPREFIX'] = prefix()
    e.setdefault('WINEDEBUG', '-all')
    return e
