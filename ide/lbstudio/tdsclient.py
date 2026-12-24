"""A small TDS 7.0 client (Phase 64): the T-SQL Debugger's own connection to Microsoft SQL Server 7.0 and later, written
from the public Tabular Data Stream specification. Unlike ADO it gives every result set of a batch, the PRINT and
RAISERROR messages with their line numbers, the row counts and the return status of a procedure - what the debugger
shows in its Output window. SQL Server logins only (a Windows login goes through ADO instead: tsqldbg.AdoExecutor).

    c = TdsConnection("myserver", 1433, "user", "password", "pubs")
    for r in c.batch("select * from authors print 'done'"):
        r.kind: "rows" (r.cols, r.rows) | "msg" (r.number, r.severity, r.state, r.text, r.line, r.proc) |
                "done" (r.count, r.status) | "status" (r.value)
"""
import datetime
import decimal
import os
import socket
import struct

TDS70 = 0x70000000
PKT_BATCH, PKT_RPC, PKT_REPLY, PKT_ATTN, PKT_LOGIN7 = 0x01, 0x03, 0x04, 0x06, 0x10


class TdsError(Exception):
    """a failure of the connection or of the login (the server's message when it sent one)"""

    def __init__(self, text, number=0):
        super().__init__(text)
        self.number = number


class Result:
    __slots__ = ("kind", "cols", "types", "rows", "number", "severity", "state", "text", "line", "proc", "count",
                 "status", "value", "sizes")

    def __init__(self, kind, **kw):
        self.kind = kind
        for k in self.__slots__[1:]:
            setattr(self, k, kw.get(k))

    def __repr__(self):
        if self.kind == "rows":
            return f"<rows {self.cols} {len(self.rows)}>"
        if self.kind == "msg":
            return f"<msg {self.number} sev {self.severity} line {self.line}: {self.text}>"
        if self.kind == "done":
            return f"<done {self.count} st {self.status:x}>"
        return f"<status {self.value}>"


def _ucs2(s):
    return (s or "").encode("utf-16-le")


def _pwd(s):
    """the password of LOGIN7: each byte with its nibbles swapped, then XOR 0xA5"""
    return bytes((((b << 4) & 0xF0) | (b >> 4)) ^ 0xA5 for b in _ucs2(s))


class _Reader:
    def __init__(self, data):
        self.d, self.i = data, 0

    def take(self, n):
        b = self.d[self.i:self.i + n]
        if len(b) < n:
            raise TdsError("The data stream has been cut short.")
        self.i += n
        return b

    def u8(self):
        return self.take(1)[0]

    def u16(self):
        return struct.unpack("<H", self.take(2))[0]

    def i32(self):
        return struct.unpack("<i", self.take(4))[0]

    def u32(self):
        return struct.unpack("<I", self.take(4))[0]

    def bvar(self):                 # B_VARCHAR: 1-byte length in characters
        return self.take(self.u8() * 2).decode("utf-16-le")

    def usvar(self):                # US_VARCHAR: 2-byte length in characters
        return self.take(self.u16() * 2).decode("utf-16-le")

    def more(self):
        return self.i < len(self.d)


# the data types of TDS 7.0 (fixed: their size; the others read their length)
FIXED = {0x1F: 0, 0x30: 1, 0x32: 1, 0x34: 2, 0x38: 4, 0x3A: 4, 0x3B: 4, 0x3C: 8, 0x3D: 8, 0x3E: 8, 0x7A: 4, 0x7F: 8}
BYTELEN = {0x24, 0x26, 0x68, 0x6A, 0x6C, 0x6D, 0x6E, 0x6F, 0x2F, 0x27, 0x2D, 0x25, 0x37, 0x2E}
USHORTLEN = {0xA5, 0xA7, 0xAD, 0xAF, 0xE7, 0xEF}
LONGLEN = {0x22, 0x23, 0x63}
TYPE_NAMES = {0x30: "tinyint", 0x32: "bit", 0x34: "smallint", 0x38: "int", 0x3A: "smalldatetime", 0x3B: "real",
              0x3C: "money", 0x3D: "datetime", 0x3E: "float", 0x7A: "smallmoney", 0x7F: "bigint", 0x24: "uniqueidentifier",
              0x26: "int", 0x68: "bit", 0x6A: "decimal", 0x6C: "numeric", 0x6D: "float", 0x6E: "money", 0x6F: "datetime",
              0x2F: "char", 0x27: "varchar", 0x2D: "binary", 0x25: "varbinary", 0xA5: "varbinary", 0xA7: "varchar",
              0xAD: "binary", 0xAF: "char", 0xE7: "nvarchar", 0xEF: "nchar", 0x22: "image", 0x23: "text", 0x63: "ntext"}
_EPOCH = datetime.datetime(1900, 1, 1)


class _Col:
    __slots__ = ("name", "type", "size", "prec", "scale")


# the column size of ODBC (SQL_DESC_LENGTH: the characters of a string, the digits of a number) - the width of a
# column in the output of VB6's T-SQL Debugger (Phase 64 part 3: int 10, varchar(30) 30)
_SIZES = {"tinyint": 3, "smallint": 5, "int": 10, "bigint": 19, "bit": 1, "real": 7, "float": 15, "money": 19,
          "smallmoney": 10, "datetime": 23, "smalldatetime": 16, "uniqueidentifier": 36}


def col_size(c):
    name = TYPE_NAMES.get(c.type, "?")
    if name in ("decimal", "numeric"):
        return c.prec or 18
    if name == "int" and c.type == 0x26:
        return {1: 3, 2: 5, 4: 10, 8: 19}.get(c.size, 10)
    if name in ("float", "money", "datetime") and c.type in (0x6D, 0x6E, 0x6F):
        return {"float": {4: 7}, "money": {4: 10}, "datetime": {4: 16}}[name].get(c.size, _SIZES[name])
    if name in _SIZES:
        return _SIZES[name]
    if name in ("nchar", "nvarchar", "ntext"):
        return min(c.size // 2, 4000)
    return min(c.size, 8000)


class TdsConnection:
    def __init__(self, host, port=1433, user="", password="", database="", app="LinBASIC Studio", timeout=15):
        self.packet = 4096
        self.spid = 0
        try:
            self.sock = socket.create_connection((host, int(port or 1433)), timeout=timeout)
        except OSError as e:
            raise TdsError(f"Cannot connect to {host}:{port or 1433} ({e.strerror or e}).")
        self.sock.settimeout(None)
        self.database = database
        self.env = {}
        self._login(user, password, database, app, host)

    # ------------------------------------------------------------------ packets
    def _send(self, ptype, payload):
        n = self.packet - 8
        chunks = [payload[i:i + n] for i in range(0, len(payload), n)] or [b""]
        for k, ch in enumerate(chunks):
            st = 1 if k == len(chunks) - 1 else 0
            self.sock.sendall(struct.pack(">BBHHBB", ptype, st, len(ch) + 8, 0, (k + 1) & 0xFF, 0) + ch)

    def _recv_exact(self, n):
        b = b""
        while len(b) < n:
            x = self.sock.recv(n - len(b))
            if not x:
                raise TdsError("The server closed the connection.")
            b += x
        return b

    def _recv(self):
        out = b""
        while True:
            h = self._recv_exact(8)
            ptype, st, ln, spid = struct.unpack(">BBHH", h[:6])
            self.spid = spid or self.spid
            out += self._recv_exact(ln - 8)
            if st & 1:
                return out

    # ------------------------------------------------------------------ login
    def _login(self, user, password, database, app, server):
        host = socket.gethostname()[:30]
        fields = [_ucs2(host), _ucs2(user), _pwd(password), _ucs2(app), _ucs2(server), b"", _ucs2("LinBASIC"),
                  b"", _ucs2(database)]
        lens = [len(host), len(user or ""), len(password or ""), len(app), len(server), 0, 8, 0, len(database or "")]
        off = 86
        offs = b""
        data = b""
        for f, n in zip(fields, lens):
            offs += struct.pack("<HH", off + len(data), n)
            data += f
        offs += b"\0" * 6                                            # ClientID
        offs += struct.pack("<HH", off + len(data), 0)               # SSPI
        offs += struct.pack("<HH", off + len(data), 0)               # AtchDBFile
        fixed = struct.pack("<IIIIIIBBBBiI", 0, TDS70, self.packet, 7, os.getpid() & 0xFFFFFFFF, 0,
                            0xE0, 0x03, 0, 0, 0, 0x409)
        rec = fixed + offs + data
        rec = struct.pack("<I", len(rec)) + rec[4:]
        self._send(PKT_LOGIN7, rec)
        res = self._parse(self._recv())
        errs = [r for r in res if r.kind == "msg" and r.severity > 10]
        if errs or not getattr(self, "_acked", False):
            raise TdsError(errs[0].text if errs else "The login was refused.", errs[0].number if errs else 0)

    # ------------------------------------------------------------------ batches
    def batch(self, sql):
        """the results of a batch (a list of Result)"""
        self._send(PKT_BATCH, _ucs2(sql))
        return self._parse(self._recv())

    def close(self):
        try:
            self.sock.close()
        except OSError:
            pass

    # ------------------------------------------------------------------ the token stream
    def _typeinfo(self, r, c):
        t = r.u8()
        c.type, c.size, c.prec, c.scale = t, FIXED.get(t, 0), 0, 0
        if t in FIXED:
            return
        if t in BYTELEN:
            c.size = r.u8()
            if t in (0x6A, 0x6C):
                c.prec, c.scale = r.u8(), r.u8()
        elif t in USHORTLEN:
            c.size = r.u16()
        elif t in LONGLEN:
            c.size = r.u32()
            r.usvar()                       # the table name
        else:
            raise TdsError(f"Unsupported data type 0x{t:02X}.")

    def _value(self, r, c):
        t = c.type
        if t in FIXED:
            n = FIXED[t]
            return self._decode(t, r.take(n), c) if n else None
        if t in BYTELEN:
            n = r.u8()
            return None if n == 0 else self._decode(t, r.take(n), c)
        if t in USHORTLEN:
            n = r.u16()
            return None if n == 0xFFFF else self._decode(t, r.take(n), c)
        if t in LONGLEN:
            p = r.u8()
            if p == 0:
                return None
            r.take(p + 8)                   # the text pointer and its timestamp
            return self._decode(t, r.take(r.u32()), c)
        raise TdsError(f"Unsupported data type 0x{t:02X}.")

    def _decode(self, t, b, c):
        n = len(b)
        if t in (0x30, 0x34, 0x38, 0x7F) or (t == 0x26):
            return int.from_bytes(b, "little", signed=(t != 0x30 and not (t == 0x26 and n == 1)))
        if t in (0x32, 0x68):
            return bool(b[0])
        if t == 0x3B or (t == 0x6D and n == 4):
            return struct.unpack("<f", b)[0]
        if t == 0x3E or (t == 0x6D and n == 8):
            return struct.unpack("<d", b)[0]
        if t == 0x7A or (t == 0x6E and n == 4):
            return decimal.Decimal(struct.unpack("<i", b)[0]) / 10000
        if t == 0x3C or (t == 0x6E and n == 8):
            hi, lo = struct.unpack("<iI", b)
            return decimal.Decimal((hi << 32) | lo) / 10000
        if t == 0x3D or (t == 0x6F and n == 8):
            days, ticks = struct.unpack("<iI", b)
            return _EPOCH + datetime.timedelta(days=days, milliseconds=round(ticks * 10 / 3))
        if t == 0x3A or (t == 0x6F and n == 4):
            days, mins = struct.unpack("<HH", b)
            return _EPOCH + datetime.timedelta(days=days, minutes=mins)
        if t in (0x6A, 0x6C):
            v = int.from_bytes(b[1:], "little")
            d = decimal.Decimal(v).scaleb(-c.scale)
            return d if b[0] else -d
        if t == 0x24:
            import uuid
            return "{" + str(uuid.UUID(bytes_le=bytes(b))).upper() + "}"
        if t in (0xE7, 0xEF, 0x63):
            return b.decode("utf-16-le")
        if t in (0x2F, 0x27, 0xA7, 0xAF, 0x23):
            return b.decode("cp1252", "replace")
        return bytes(b)

    def _parse(self, data):
        r = _Reader(data)
        out = []
        cols = None
        cur = None
        while r.more():
            tok = r.u8()
            if tok == 0x81:                 # COLMETADATA
                n = r.u16()
                cols = []
                if n != 0xFFFF:
                    for _ in range(n):
                        c = _Col()
                        r.u16()             # user type
                        r.u16()             # flags
                        self._typeinfo(r, c)
                        c.name = r.bvar()
                        cols.append(c)
                cur = Result("rows", cols=[c.name for c in cols], types=[TYPE_NAMES.get(c.type, "?") for c in cols],
                             rows=[], sizes=[col_size(c) for c in cols])
                out.append(cur)
            elif tok == 0xD1:               # ROW
                cur.rows.append([self._value(r, c) for c in cols])
            elif tok in (0xFD, 0xFE, 0xFF):
                st, cmd, cnt = r.u16(), r.u16(), r.u32()
                out.append(Result("done", status=st, count=cnt if st & 0x10 else None, value=tok))
            elif tok == 0x79:
                out.append(Result("status", value=r.i32()))
            elif tok in (0xAA, 0xAB):
                ln = r.u16()
                s = _Reader(r.take(ln))
                num, state, cls = s.i32(), s.u8(), s.u8()
                text = s.usvar()
                srv = s.bvar()
                proc = s.bvar()
                line = s.u16() if s.i + 2 <= len(s.d) else 0
                out.append(Result("msg", number=num, state=state, severity=cls, text=text, line=line, proc=proc))
            elif tok == 0xAD:               # LOGINACK
                r.take(r.u16())
                self._acked = True
            elif tok == 0xE3:               # ENVCHANGE
                s = _Reader(r.take(r.u16()))
                kind = s.u8()
                if kind in (1, 2, 3, 4):
                    new = s.bvar()
                    self.env[kind] = new
                    if kind == 1:
                        self.database = new
                    if kind == 4:
                        try:
                            self.packet = int(new)
                        except ValueError:
                            pass
            elif tok == 0xAC:               # RETURNVALUE (an RPC's output parameter)
                r.take(r.u16())
            elif tok in (0xA9, 0xA5, 0xA4, 0xED, 0xAE):   # ORDER, COLINFO, TABNAME, SSPI, CONTROL
                r.take(r.u16())
            elif tok in (0x88, 0xD3):
                raise TdsError("COMPUTE results are not supported by the T-SQL Debugger.")
            else:
                raise TdsError(f"Unexpected token 0x{tok:02X} in the data stream.")
        return out


def parse_connect(cs):
    """the server, port, user, password and database of a connection string (OLE DB or ODBC; a DSN through the
    ODBC configuration of this computer): (host, port, user, password, database, integrated)"""
    kv = {}
    for part in (cs or "").split(";"):
        if "=" in part:
            k, v = part.split("=", 1)
            kv[k.strip().lower()] = v.strip().strip("{}")
    if "dsn" in kv and kv["dsn"]:
        for k, v in dsn_settings(kv["dsn"]).items():
            kv.setdefault(k, v)
    host = kv.get("data source") or kv.get("server") or kv.get("address") or kv.get("servername") or ""
    port = kv.get("port") or ""
    if host.lower().startswith("tcp:"):
        host = host[4:]
    if "," in host:
        host, port = host.split(",", 1)
    if host in ("(local)", ".", "(LOCAL)", ""):
        host = "localhost" if host != "" else host
    if "\\" in host:
        host = host.split("\\", 1)[0]
    user = kv.get("user id") or kv.get("uid") or kv.get("user") or kv.get("lastuser") or ""
    pwd = kv.get("password") or kv.get("pwd") or ""
    db = kv.get("initial catalog") or kv.get("database") or ""
    integ = kv.get("integrated security", "").lower() == "sspi" or kv.get("trusted_connection", "").lower() in ("yes", "true")
    return host, int(port) if str(port).isdigit() else 1433, user, pwd, db, integ


def dsn_settings(dsn):
    """the settings of an ODBC data source: the registry on Windows, odbc.ini (+ freetds.conf) elsewhere"""
    out = {}
    if os.name == "nt":
        import winreg
        for root in (winreg.HKEY_CURRENT_USER, winreg.HKEY_LOCAL_MACHINE):
            try:
                with winreg.OpenKey(root, "Software\\ODBC\\ODBC.INI\\" + dsn) as k:
                    i = 0
                    while True:
                        try:
                            n, v, _t = winreg.EnumValue(k, i)
                        except OSError:
                            break
                        out.setdefault(n.lower(), str(v))
                        i += 1
            except OSError:
                pass
        return out
    import configparser
    for p in (os.environ.get("ODBCINI"), os.path.expanduser("~/.odbc.ini"), "/etc/odbc.ini"):
        if not p or not os.path.isfile(p):
            continue
        cp = configparser.RawConfigParser(strict=False)
        try:
            cp.read(p)
        except configparser.Error:
            continue
        for sec in cp.sections():
            if sec.lower() == dsn.lower():
                for k, v in cp.items(sec):
                    out.setdefault(k.lower(), v)
    if "servername" in out and "server" not in out:       # FreeTDS: a server of freetds.conf
        host, port = _freetds_server(out["servername"])
        out["server"] = host or out["servername"]
        if port:
            out.setdefault("port", port)
    return out


def _freetds_server(name):
    import configparser
    for p in (os.environ.get("FREETDSCONF"), os.path.expanduser("~/.freetds.conf"), "/etc/freetds/freetds.conf",
              "/etc/freetds.conf"):
        if not p or not os.path.isfile(p):
            continue
        cp = configparser.RawConfigParser(strict=False)
        try:
            cp.read(p)
        except configparser.Error:
            continue
        for sec in cp.sections():
            if sec.lower() == name.lower():
                return cp.get(sec, "host", fallback=None), cp.get(sec, "port", fallback=None)
    return None, None
