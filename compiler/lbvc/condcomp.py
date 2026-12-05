
# LinBASIC Studio - conditional compilation of VB6 (#Const, #If ... #End If)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""#If / #ElseIf / #Else / #End If and #Const, before the parser.  The constants are those of the .vbp
(CondComp="DEBUGMODE = 1 : TRACE = 0"), of #Const lines, and Win16 = 0, Win32 = 1 as in VB6.  The lines that are
left out (and the # lines) become empty lines, so the line numbers of the file stay the same.

What VB6 does (each point checked on VB6 itself, VB-TESTS/DEV-22 accept*, val*):
  * the functions Int, Fix, Abs, Sgn, Len, LenB, CBool, CByte, CCur, CDate, CDbl, CInt, CLng, CSng, CStr, CVar;
    any other name with ( ) is "Variable not defined"; all the operators but Is (Like too); no date literals;
  * literals and function results are typed: Integer + Integer out of range is Overflow, "a" + 1 Type mismatch;
  * a name (a #Const, Win32, a name never defined = 0, CondComp) and CVar(x) are Variants: Variant arithmetic
    grows into Long / Double, and a comparison follows VB6's table (a String with a Variant number compares the
    texts, a Variant String with a number the numbers, two Variants: a number is less than a String);
  * texts compare without case (Option Compare Text), Like too;
  * every #Const counts wherever it is, also inside a #If that is left out (a second #Const of the same name in
    the module is "Duplicate definition"), and every expression is checked, also those of #If / #ElseIf / #Const
    lines that are left out.
A value is a pair (type, value); a Variant is ('V', (type, value))."""
import math
import os
import re
import struct

from .lexer import VBError

_TOK = re.compile(r'\s*(?:(?P<hex>&[Hh][0-9A-Fa-f]+[%&]?|&[Oo][0-7]+[%&]?)|'
                  r'(?P<num>(?:\d+\.?\d*|\.\d+)(?:[eEdD][-+]?\d+)?[%&!#@]?)|'
                  r'(?P<str>"(?:[^"]|"")*")|'
                  r'(?P<id>[A-Za-z_][A-Za-z0-9_]*)|(?P<op><>|<=|>=|=<|=>|><|[-+*/\\^&=<>(),]))')

FUNCS = ('int', 'fix', 'abs', 'sgn', 'len', 'lenb', 'cbool', 'cbyte', 'ccur', 'cdate', 'cdbl', 'cint', 'clng',
         'csng', 'cstr', 'cvar')
_TYPES = ('empty', 'null', 'nothing', 'bool', 'byte', 'int', 'long', 'cur', 'single', 'double', 'date', 'string')
_LIM = {'byte': (0, 255), 'int': (-32768, 32767), 'long': (-2147483648, 2147483647),
        'cur': (-922337203685477.5808, 922337203685477.5807)}
_RANK = {'byte': 1, 'int': 2, 'long': 3, 'cur': 4, 'single': 5, 'double': 6, 'date': 7}
_GROW = {'byte': 'int', 'int': 'long', 'long': 'double', 'single': 'double'}
EMPTY = ('empty', None)
NULL = ('null', None)


class _Err(Exception):
    """an error of VB6 in a #If / #Const expression (its message as VB6 gives it)"""


def _seps():
    try:
        from .cgen import locale_numsep
        return locale_numsep()
    except Exception:                            # noqa: BLE001
        return '.', ','


def _ampm():
    """the AM / PM symbols of the regional settings (VBRT_LCID, else LC_ALL / LC_TIME / LANG)"""
    try:
        greek = int(os.environ.get('VBRT_LCID', '0')) == 1032
    except ValueError:
        greek = False
    if not os.environ.get('VBRT_LCID'):
        loc = os.environ.get('LC_ALL') or os.environ.get('LC_TIME') or os.environ.get('LANG') or ''
        greek = loc.startswith('el')
    return ('πμ', 'μμ') if greek else ('AM', 'PM')


def parse_condcomp(text):
    """CondComp of a .vbp -> {name lower: value}"""
    out = {}
    for part in (text or "").split(":"):
        if "=" in part:
            k, v = part.split("=", 1)
            try:
                out[k.strip().lower()] = evaluate(v, {})
            except VBError:
                pass
    return out


# ------------------------------------------------------------------ values
def _var(x):
    return x if x[0] == 'V' else ('V', x)


def _unv(x):
    """(is a Variant, the typed value)"""
    return (True, x[1]) if x[0] == 'V' else (False, x)


def _plain(x):
    return x[1] if x[0] == 'V' else x


def _wrap(v):
    """a value of the caller (a number, a str, a typed pair) -> a typed value"""
    if isinstance(v, tuple) and len(v) == 2 and v[0] in _TYPES + ('V',):
        return v
    if v is None:
        return EMPTY
    if isinstance(v, bool):
        return ('bool', -1 if v else 0)
    if isinstance(v, int):
        return _fit_int(v)
    if isinstance(v, float):
        return ('double', v)
    return ('string', str(v))


def _fit_int(n):
    if -32768 <= n <= 32767:
        return ('int', n)
    if -2147483648 <= n <= 2147483647:
        return ('long', n)
    return ('double', float(n))


def _single(x):
    if math.isinf(x) or abs(x) > 3.4028234663852886e38:
        raise _Err("Overflow")
    return struct.unpack('f', struct.pack('f', x))[0]


def _check(t, v):
    """v in the range of type t (Overflow), kept as t keeps it"""
    if t in ('byte', 'int', 'long'):
        if not _LIM[t][0] <= v <= _LIM[t][1]:
            raise _Err("Overflow")
        return int(v)
    if t == 'cur':
        if not _LIM['cur'][0] <= v <= _LIM['cur'][1]:
            raise _Err("Overflow")
        return round(v, 4)
    if t == 'single':
        return _single(v)
    if t in ('double', 'date'):
        if math.isinf(v) or math.isnan(v):
            raise _Err("Overflow")
        return float(v)
    return v


def _fits(t, v):
    try:
        _check(t, v)
        return True
    except _Err:
        return False


def _hexstr(t):
    """&H / &O in a String: its number (unsigned), or None"""
    if t[:2].upper() not in ('&H', '&O'):
        return None
    try:
        n = int(t[2:], 16 if t[1] in 'hH' else 8)    # (VB6: "&HFFFF&" is a Type mismatch)
    except ValueError:
        raise _Err("Type mismatch")
    if n > 0xFFFFFFFF:
        raise _Err("Overflow")
    return n


def _str2num(s):
    """a String in a number expression (VB6: the regional decimal separator, &H / &O as a Long) -> a number"""
    t = s.strip()
    n = _hexstr(t)
    if n is not None:
        return float(n - (1 << 32) if n >= 1 << 31 else n)
    dec, grp = _seps()
    if grp != dec:
        t = t.replace(grp, '').replace(dec, '.')
    try:
        return float(t)
    except ValueError:
        raise _Err("Type mismatch")


def _str2date(s):
    """CDate of a String: a date (the regional order of day and month, or yyyy-mm-dd) and / or a time -> serial"""
    import datetime
    t = s.strip()
    m = re.fullmatch(r'(?:(\d{1,4})[/.-](\d{1,2})[/.-](\d{1,4}))?\s*'
                     r'(?:(\d{1,2}):(\d{2})(?::(\d{2}))?\s*([AaPp][Mm])?)?', t)
    if not t or not m:
        return _str2num(s)
    v = 0.0
    if m.group(1):
        a, b, c = int(m.group(1)), int(m.group(2)), int(m.group(3))
        if len(m.group(1)) == 4:
            y, mo, d = a, b, c
        elif _seps()[0] == ',':
            d, mo, y = a, b, c
        else:
            mo, d, y = a, b, c
        if y < 100:
            y += 2000 if y < 30 else 1900
        try:
            v = float((datetime.date(y, mo, d) - datetime.date(1899, 12, 30)).days)
        except ValueError:
            raise _Err("Type mismatch")
    if m.group(4):
        h, mi, se = int(m.group(4)), int(m.group(5)), int(m.group(6) or 0)
        if m.group(7):
            h = h % 12 + (12 if m.group(7).lower() == 'pm' else 0)
        if h > 23 or mi > 59 or se > 59:
            raise _Err("Type mismatch")
        fr = (h * 3600 + mi * 60 + se) / 86400
        v = v + fr if v >= 0 else v - fr
    return v


def _num(x):
    """a value in arithmetic -> a numeric typed value (Empty: Integer 0, Boolean: Integer, String: Double)"""
    t, v = _plain(x)
    if t == 'empty':
        return ('int', 0)
    if t == 'bool':
        return ('int', v)
    if t == 'string':
        return ('double', _str2num(v))
    if t == 'nothing':
        raise _Err("Invalid use of object")
    return (t, v)


def _whole(v):
    """VB6's rounding to a whole number (half to even)"""
    return int(round(v)) if isinstance(v, float) else int(v)


def _to(x, t):
    """the conversion of VB6 (CInt, CLng ...) of a value to type t (typed)"""
    x = _plain(x)
    if x[0] == 'null':
        raise _Err("Invalid use of Null")
    if x[0] == 'nothing':
        raise _Err("Invalid use of object")
    if t == 'string':
        return ('string', _cstr(x))
    if x[0] == 'string':
        if t == 'date':
            return ('date', _str2date(x[1]))
        if t == 'bool':
            s = x[1].lower()                     # (VB6: "True " is a Type mismatch)
            if s in ('true', 'false'):
                return ('bool', -1 if s == 'true' else 0)
        n = _hexstr(x[1].strip())
        if n is not None and t in ('int', 'byte') and n <= 0xFFFF:
            n = n - (1 << 16) if n >= 1 << 15 else n         # CInt("&HFFFF") = -1, CLng("&HFFFF") = 65535
            return (t, _check(t, n))
    if t == 'bool':
        return ('bool', -1 if _num(x)[1] != 0 else 0)
    v = _num(x)[1]
    if t in ('byte', 'int', 'long'):
        return (t, _check(t, _whole(v)))
    if t == 'cur':
        return ('cur', _check('cur', round(float(v), 4)))
    if t == 'single':
        return ('single', _single(float(v)))
    return (t, _check(t, float(v)))             # double, date


def _fmt_g(v, digits):
    """VB6's text of a Double (15 digits) / Single (7): fixed while the digits it needs fit, else 1,5E-07"""
    if v == 0:
        return '0'
    s = '%.*E' % (digits - 1, v)
    mant, e = s.split('E')
    e = int(e)
    sig = mant.replace('-', '').replace('.', '').rstrip('0') or '0'
    neg = v < 0
    if e >= digits or (e < 0 and (-e - 1) + len(sig) > digits):
        m = sig[0] + ('.' + sig[1:] if len(sig) > 1 else '')
        out = f"{m}E{'-' if e < 0 else '+'}{abs(e):02d}"
    elif e < 0:
        out = '0.' + '0' * (-e - 1) + sig
    else:
        ip = sig[:e + 1].ljust(e + 1, '0')
        fp = sig[e + 1:]
        out = ip + ('.' + fp if fp else '')
    return ('-' if neg else '') + out


def _cstr(x):
    """CStr of VB6 (the regional decimal separator)"""
    t, v = _plain(x)
    if t == 'empty':
        return ''
    if t == 'string':
        return v
    if t == 'nothing':
        raise _Err("Invalid use of object")
    if t == 'null':
        raise _Err("Invalid use of Null")
    if t == 'bool':
        return 'True' if v else 'False'
    if t in ('byte', 'int', 'long'):
        return str(int(v))
    if t == 'date':
        return _date_str(v)
    if t == 'cur':
        s = ('%.4f' % v).rstrip('0').rstrip('.')
    else:
        s = _fmt_g(v, 7 if t == 'single' else 15)
    if s == '-0':
        s = '0'
    return s.replace('.', _seps()[0])


def _date_str(v):
    import datetime
    days = math.floor(v) if v >= 0 else math.ceil(v)
    frac = abs(v - days)
    d = datetime.date(1899, 12, 30) + datetime.timedelta(days=int(days))
    secs = int(round(frac * 86400))
    h, m, s = secs // 3600, secs // 60 % 60, secs % 60
    ds = f"{d.day}/{d.month}/{d.year}" if _seps()[0] == ',' else f"{d.month}/{d.day}/{d.year}"
    am, pm = _ampm()
    ts = f"{(h % 12) or 12}:{m:02d}:{s:02d} {pm if h >= 12 else am}"
    if days == 0:
        return ts                                # CDate(0): 12:00:00 AM
    return ds if secs == 0 else f"{ds} {ts}"


def _truth(x):
    t, v = _plain(x)
    if t == 'null':
        raise _Err("Invalid use of Null")
    if t == 'empty':
        return False
    if t == 'string':
        return _to((t, v), 'bool')[1] != 0
    return _num((t, v))[1] != 0


# ------------------------------------------------------------------ operators
def _arith(op, a, b):
    va, a = _unv(a)
    vb, b = _unv(b)
    isv = va or vb
    if a[0] == 'null' or b[0] == 'null':
        return NULL
    if op == '+' and a[0] in ('string', 'empty') and b[0] in ('string', 'empty') and 'string' in (a[0], b[0]):
        r = ('string', (a[1] or '') + (b[1] or ''))
        return _var(r) if isv else r
    a, b = _num(a), _num(b)
    ta, tb = a[0], b[0]
    if op == '/':
        t = 'single' if {ta, tb} <= {'byte', 'int', 'single'} and 'single' in (ta, tb) else 'double'
        if b[1] == 0:
            raise _Err("Division by zero" if a[1] != 0 else "Overflow")
        r = (t, _check(t, float(a[1]) / float(b[1])))
        return _var(r) if isv else r
    if 'date' in (ta, tb):
        t = 'double' if op == '-' and ta == tb == 'date' else 'date'
    elif 'cur' in (ta, tb) and ({ta, tb} & {'single', 'double'}):
        t = 'double'
    else:
        t = max(ta, tb, key=lambda k: _RANK[k])
    x, y = a[1], b[1]
    if t in ('byte', 'int', 'long'):
        x, y = int(x), int(y)
    v = x + y if op == '+' else x - y if op == '-' else x * y
    if isv:                                      # a Variant grows instead of the Overflow
        while not _fits(t, v) and t in _GROW:
            t = _GROW[t]
            v = float(v) if t == 'double' else v
        return _var((t, _check(t, v)))
    return (t, _check(t, v))


def _intop(a, b):
    """the type of \\, Mod and the logical operators on numbers, and the two operands made whole"""
    a, b = _num(a), _num(b)
    ta, tb = a[0], b[0]
    t = 'byte' if ta == tb == 'byte' else 'int' if {ta, tb} <= {'byte', 'int'} else 'long'
    return t, _check('long', _whole(a[1])), _check('long', _whole(b[1]))


def _idiv(op, a, b):
    isv = a[0] == 'V' or b[0] == 'V'
    a, b = _plain(a), _plain(b)
    if a[0] == 'null' or b[0] == 'null':
        return NULL
    t, x, y = _intop(a, b)
    if y == 0:
        raise _Err("Division by zero")
    q = abs(x) // abs(y)
    if (x < 0) != (y < 0):
        q = -q
    v = q if op == '\\' else x - q * y
    if isv:
        while not _fits(t, v) and t in ('byte', 'int'):
            t = _GROW[t]
        return _var((t, _check(t, v)))
    return (t, _check(t, v))


def _logic(op, a, b):
    isv = a[0] == 'V' or b[0] == 'V'
    a, b = _plain(a), _plain(b)
    if a[0] == 'null' or b[0] == 'null':
        other = b if a[0] == 'null' else a
        if other[0] == 'null':
            return NULL
        if op == 'and' and other[0] != 'string' and not _truth(other):
            return other if other[0] != 'empty' else ('int', 0)
        if op == 'or' and other[0] == 'bool' and other[1]:
            return other
        return NULL
    if a[0] == b[0] == 'bool':
        t, x, y = 'bool', a[1], b[1]
    else:
        t, x, y = _intop(a, b)
    v = {'and': x & y, 'or': x | y, 'xor': x ^ y, 'eqv': ~(x ^ y), 'imp': (~x) | y}[op]
    r = (t, v & 0xFF if t == 'byte' else v)
    return _var(r) if isv else r


def _text_key(s):
    return s.casefold()


def _compare(op, a, b):
    """VB6's comparison: two texts (without case), two numbers, or by its table of Variants and Strings"""
    va, a = _unv(a)
    vb, b = _unv(b)
    if a[0] == 'null' or b[0] == 'null':
        return NULL
    if 'nothing' in (a[0], b[0]):
        raise _Err("Invalid use of object")
    sa, sb = a[0] == 'string', b[0] == 'string'
    if sa and sb:
        x, y = _text_key(a[1]), _text_key(b[1])
    elif not sa and not sb:
        x, y = _num(a)[1], _num(b)[1]
    else:
        s, o, vs, vo = (a, b, va, vb) if sa else (b, a, vb, va)
        if o[0] == 'empty':                      # Empty and a text: the text and ""
            x, y = _text_key(a[1] or ''), _text_key(b[1] or '')
        elif vs and vo:                          # two Variants: a number is less than a String
            x, y = (1, 0) if sa else (0, 1)
        elif vo and not vs:                      # a String and a Variant number: the texts
            x, y = (_text_key(s[1]), _text_key(_cstr(o))) if sa else (_text_key(_cstr(o)), _text_key(s[1]))
        else:                                    # a number and a String: the numbers (Type mismatch if not one)
            x, y = _num(a)[1], _num(b)[1]
    r = {'=': x == y, '<>': x != y, '<': x < y, '>': x > y, '<=': x <= y, '>=': x >= y}[op]
    return ('bool', -1 if r else 0)


def _like(a, b):
    a, b = _plain(a), _plain(b)
    if a[0] == 'null' or b[0] == 'null':
        return NULL
    s, p = _cstr(a), _cstr(b)
    rx, i = '', 0
    while i < len(p):
        c = p[i]
        if c == '*':
            rx += '.*'
        elif c == '?':
            rx += '.'
        elif c == '#':
            rx += '[0-9]'
        elif c == '[':
            j = p.find(']', i + 1)
            if j < 0:
                raise _Err("Invalid pattern string")
            body = p[i + 1:j]
            neg = body.startswith('!')
            if neg:
                body = body[1:]
            if body:
                rx += '[' + ('^' if neg else '') + ''.join('\\' + ch if ch in '\\^[]' else ch for ch in body) + ']'
            elif neg:
                rx += '!'
            i = j
        else:
            rx += re.escape(c)
        i += 1
    return ('bool', -1 if re.fullmatch(rx, s, re.S | re.I) else 0)


def _neg(x):
    isv, x = _unv(x)
    if x[0] == 'null':
        return NULL
    t, v = _num(x)
    if t == 'byte':
        t = 'int'
    if isv:
        while not _fits(t, -v) and t in _GROW:
            t = _GROW[t]
        return _var((t, _check(t, -v)))
    return (t, _check(t, -v))


def _not(x):
    isv, x = _unv(x)
    if x[0] == 'null':
        return NULL
    if x[0] == 'bool':
        r = ('bool', ~x[1])
    else:
        n = _num(x)
        if n[0] == 'byte':
            r = ('byte', ~int(n[1]) & 0xFF)
        else:
            t, v, _ = _intop(n, ('int', 0))
            r = (t, ~v)
    return _var(r) if isv else r


def _call(f, x):
    isv, p = _unv(x)
    if f in ('int', 'fix', 'abs', 'sgn'):
        if p[0] == 'null':
            return NULL
        t, v = _num(p)
        if f == 'sgn':
            return ('int', (v > 0) - (v < 0))
        if f == 'abs':
            while isv and not _fits(t, abs(v)) and t in _GROW:
                t = _GROW[t]                     # Abs of a Variant Integer -32768: a Long
            r = (t, _check(t, abs(v)))
        else:
            r0 = math.floor(v) if f == 'int' else math.trunc(v)
            r = (t, float(r0) if isinstance(v, float) else int(r0))
        return _var(r) if isv else r
    if f in ('len', 'lenb'):
        if p[0] == 'null':
            return NULL
        n = len(_cstr(p))
        return ('long', n * 2 if f == 'lenb' else n)
    if f == 'cvar':
        return _var(p)
    return _to(p, {'cbool': 'bool', 'cbyte': 'byte', 'ccur': 'cur', 'cdate': 'date', 'cdbl': 'double',
                   'cint': 'int', 'clng': 'long', 'csng': 'single', 'cstr': 'string'}[f])


# ------------------------------------------------------------------ the expression
def _literal(t):
    """a number of the source; one VB6 cannot read (40000%, 1.5%, &H100000000) is "Expected: expression" there"""
    u = t.upper()
    if u.startswith('&H') or u.startswith('&O'):
        suf = u[-1] if u[-1] in '%&' else ''
        n = int(u[2:len(u) - len(suf)], 16 if u[1] == 'H' else 8)
        if suf == '&' or n > 0xFFFF:
            if n > 0xFFFFFFFF or suf == '%':
                raise _Err("Expected: expression")
            return ('long', n - (1 << 32) if n >= 1 << 31 else n)
        return ('int', n - (1 << 16) if n >= 1 << 15 else n)
    suf = u[-1] if u[-1] in '%&!#@' else ''
    body = u[:len(u) - len(suf)].replace('D', 'E')
    isfloat = any(c in body for c in '.E')
    if not suf:
        if isfloat:
            v = float(body)
            if math.isinf(v):
                raise _Err("Overflow")
            return ('double', v)
        return _fit_int(int(body))
    t = {'%': 'int', '&': 'long', '!': 'single', '#': 'double', '@': 'cur'}[suf]
    if t in ('int', 'long'):
        if isfloat or not _LIM[t][0] <= int(body) <= _LIM[t][1]:
            raise _Err("Expected: expression")
        return (t, int(body))
    return (t, _check(t, float(body)))


def evaluate(expr, consts):
    """the value of a #If / #Const expression as VB6 works it out: a typed value (type, value)"""
    try:
        return _evaluate(expr, consts)
    except _Err as e:
        raise VBError(f"{e}: {expr.strip()}", 0, 0, "")
    except (ZeroDivisionError, OverflowError):
        raise VBError(f"Overflow: {expr.strip()}", 0, 0, "")


def _evaluate(expr, consts):
    toks = []
    pos = 0
    expr = expr.strip()
    if not expr:
        raise _Err("Expected: expression")
    while pos < len(expr):
        m = _TOK.match(expr, pos)
        if not m or m.end() == pos:
            if expr[pos:].strip() == "":
                break
            raise _Err("Expected: end of statement")
        pos = m.end()
        if m.group('hex') or m.group('num'):
            toks.append(('v', _literal(m.group('hex') or m.group('num'))))
        elif m.group('str'):
            toks.append(('v', ('string', m.group('str')[1:-1].replace('""', '"'))))
        elif m.group('id'):
            w = m.group('id').lower()
            if w in ('and', 'or', 'xor', 'not', 'mod', 'eqv', 'imp', 'like', 'is'):
                toks.append(('op', w))
            elif w in ('true', 'false'):
                toks.append(('v', ('bool', -1 if w == 'true' else 0)))
            elif w in ('null', 'empty', 'nothing'):
                toks.append(('v', _var(('null', None)) if w == 'null' else _var(EMPTY) if w == 'empty'
                             else ('nothing', None)))
            else:
                toks.append(('id', w))
        else:
            o = m.group('op')
            toks.append(('op', {'=<': '<=', '=>': '>=', '><': '<>'}.get(o, o)))
    p = [0]

    def peek(k=0):
        return toks[p[0] + k] if p[0] + k < len(toks) else ('end', None)

    def take(*ops):
        t = peek()
        if t[0] == 'op' and t[1] in ops:
            p[0] += 1
            return t[1]
        return None

    def level(sub, ops, fn):
        def parse():
            v = sub()
            while True:
                op = take(*ops)
                if not op:
                    return v
                v = fn(op, v, sub())
        return parse

    def not_():
        if take('not'):
            return _not(not_())
        return cmp_()

    def cmp_():
        v = cat()
        while True:
            op = take('=', '<>', '<', '>', '<=', '>=', 'like', 'is')
            if not op:
                return v
            w = cat()
            if op == 'is':
                raise _Err("Type mismatch")
            v = _like(v, w) if op == 'like' else _compare(op, v, w)

    def cat():
        v = add()
        while take('&'):
            w = add()
            a, b = _plain(v), _plain(w)
            v = NULL if a[0] == 'null' and b[0] == 'null' else \
                ('string', (_cstr(a) if a[0] != 'null' else '') + (_cstr(b) if b[0] != 'null' else ''))
        return v

    def unary():
        if take('-'):
            return _neg(unary())
        if take('+'):
            return unary()
        return power()

    def power_rhs():                             # 2 ^ -1: a sign is allowed after ^
        if take('-'):
            return _neg(power_rhs())
        if take('+'):
            return power_rhs()
        return atom()

    def power():
        v = atom()
        while take('^'):
            w = power_rhs()
            isv = v[0] == 'V' or w[0] == 'V'
            if _plain(v)[0] == 'null' or _plain(w)[0] == 'null':
                v = NULL
                continue
            x, y = float(_num(v)[1]), float(_num(w)[1])
            if x == 0 and y < 0:
                raise _Err("Invalid procedure call or argument")
            if x < 0 and y != int(y):
                raise _Err("Invalid procedure call or argument")
            v = ('double', _check('double', x ** y))
            if isv:
                v = _var(v)
        return v

    def atom():
        t = peek()
        if t[0] == 'v':
            p[0] += 1
            return t[1]
        if t[0] == 'id':
            p[0] += 1
            name = t[1]
            if peek() == ('op', '('):
                if name not in FUNCS:            # VB6: a variable (an array), never defined here
                    raise VBError(f"Variable not defined: {name}", 0, 0, "")
                p[0] += 1
                bare = peek()[0] == 'id' and peek(1) == ('op', ')')
                if peek() == ('op', ')'):
                    raise _Err("Expected: expression")
                arg = imp_()
                if not take(')'):                # (CLng(1, 2) too: one argument)
                    raise _Err("Expected: )")
                if name in ('len', 'lenb') and not bare and arg[0] != 'V' and arg[0] not in ('string', 'null'):
                    raise _Err("Variable required - can't assign to this expression")
                return _call(name, arg)
            v = consts.get(name)                 # a name: a Variant, 0 when it is not defined
            return _var(_wrap(v) if v is not None else ('int', 0))
        if take('('):
            v = imp_()
            if not take(')'):
                raise _Err("Expected: )")
            return v
        raise _Err("Expected: expression")

    # the precedence of VB: ^, unary -, * /, \, Mod, + -, &, comparisons and Like, Not, And, Or, Xor, Eqv, Imp
    mul = level(unary, ('*', '/'), _arith)
    idiv = level(mul, ('\\',), _idiv)
    mod = level(idiv, ('mod',), _idiv)
    add = level(mod, ('+', '-'), _arith)
    and_ = level(not_, ('and',), _logic)
    or_ = level(and_, ('or',), _logic)
    xor_ = level(or_, ('xor',), _logic)
    eqv_ = level(xor_, ('eqv',), _logic)
    imp_ = level(eqv_, ('imp',), _logic)

    v = imp_()
    if p[0] != len(toks):
        raise _Err("Expected: end of statement")
    return v


def value_text(v):
    """the text of a value, as (v) & "" gives it in VB6 (Null: "Null") - for tools and tests"""
    p = _plain(v)
    return 'Null' if p[0] == 'null' else 'Nothing' if p[0] == 'nothing' else _cstr(p)


# ------------------------------------------------------------------ the lines
def _eval(expr, consts, ln, filename):
    try:
        return evaluate(expr, consts)
    except VBError as e:
        raise VBError(e.msg, ln, 1, filename)


def _cond(cond, consts, ln, filename):
    v = _eval(cond, consts, ln, filename)
    try:
        return _truth(v)
    except _Err as e:
        raise VBError(f"{e}: {cond.strip()}", ln, 1, filename)


_NO_IF = "An # ElseIf, # Else, or # EndIf must be preceded by an # If clause"


def preprocess(lines, consts, first_line, filename):
    """lines of code -> the same number of lines, the left out ones empty"""
    consts = {'win16': ('int', 0), 'win32': ('int', 1), **{k.lower(): _wrap(v) for k, v in consts.items()}}
    mine = set()                   # the #Const names of this module (a second one: Duplicate definition)
    out = []
    stack = []                     # [active of the parent, a branch taken, #Else seen]
    active = True
    skip = 0
    for i, line in enumerate(lines):
        if skip:                   # the continuation lines of a #If (kept empty: the line numbers stay)
            skip -= 1
            out.append("")
            continue
        s = line.strip()
        ln = first_line + i
        if not s.startswith('#'):
            out.append(line if active else "")
            continue
        j = i                      # #If a Or _ / b Then: one directive over several lines
        while re.search(r'\s_\s*$', s) and j + 1 < len(lines):
            j += 1
            s = re.sub(r'\s_\s*$', ' ', s) + lines[j].strip()
        skip = j - i
        out.append("")
        body = _no_comment(s[1:]).strip()
        lb = body.lower()
        word = re.match(r'[a-z]*', lb).group(0)
        if word == 'const':
            m = re.match(r'^const\s+([A-Za-z][A-Za-z0-9_]*)\s*(=\s*(.*))?$', body, re.I)
            if not m:
                raise VBError("Expected: identifier", ln, 1, filename)
            if m.group(2) is None:
                raise VBError("Expected: =", ln, 1, filename)
            name = m.group(1).lower()
            if name in mine:
                raise VBError(f"Duplicate definition: {m.group(1)}", ln, 1, filename)
            mine.add(name)         # VB6: a #Const counts also inside a #If that is left out
            consts[name] = _eval(m.group(3), consts, ln, filename)
        elif word == 'if':
            m = re.match(r'^if\b(.*?)\bthen$', body, re.I | re.S)
            if not m:
                raise VBError("Expected: Then", ln, 1, filename)
            take = _cond(m.group(1), consts, ln, filename) and active
            stack.append([active, take, False])
            active = take
        elif word == 'elseif':
            if not stack or stack[-1][2]:
                raise VBError("An # ElseIf must be preceded by an # If or # ElseIf and followed by an # Else or "
                              "# EndIf", ln, 1, filename)
            m = re.match(r'^elseif\b(.*?)\bthen$', body, re.I | re.S)
            if not m:
                raise VBError("Expected: Then", ln, 1, filename)
            parent, taken, _ = stack[-1]
            take = _cond(m.group(1), consts, ln, filename) and parent and not taken
            stack[-1][1] = taken or take
            active = take
        elif word == 'else':
            if not stack or stack[-1][2]:
                raise VBError("An # Else clause must be preceded by an # If", ln, 1, filename)
            parent, taken, _ = stack[-1]
            active = parent and not taken
            stack[-1][1:] = [True, True]
        elif word in ('endif', 'end') and re.match(r'^end\s*if$', lb):
            if not stack:
                raise VBError(_NO_IF, ln, 1, filename)
            active = stack.pop()[0]
        elif active:                # (VB6 lets an unknown # line be in a #If left out)
            raise VBError("Expected: If or Else or ElseIf or End or EndIf or Const", ln, 1, filename)
    if stack:
        raise VBError("You must terminate the # If block with an # EndIf", first_line + len(lines) - 1, 1, filename)
    return out


def _no_comment(t):
    q = False
    for i, ch in enumerate(t):
        if ch == '"':
            q = not q
        elif ch == "'" and not q:
            return t[:i]
    return t
