"""LinBASIC Studio - the T-SQL Debugger's server mode (Phase 64 part 3).

SQL Server steps the procedure itself, as for VB6's T-SQL Debugger: "sp_sdidebug 'on', 'SDI', '<machine>', n, n,
<blob>" on the debugged connection makes SQL Server's debugging interface (SDI.DLL in its Binn folder; the server must
run under a user account, not LocalSystem) create a COM object of the class named in the blob on <machine> and send
it the events of the connection. That object is our own lbsdicli.exe (runtime/lbsdicli.c), registered either on the
SQL Server machine itself (the "relay": the call stays on that machine, so no client has to accept SQL Server's
anonymous DCOM call, and the IDE may run on Linux) or on this Windows machine (as VB6's vbsdicli.exe; the machine
must then give ANONYMOUS LOGON the DCOM launch and access rights, as VB6's documentation asks). The IDE talks to
lbsdicli.exe over TCP (port 47164): the events come as JSON lines, the commands go back (Continue, SetLocalsAndParams,
GetGlobal of SDI's command object).

What we learned of SDI (Phase 64 part 3, VB6's own debugger logged on WinXP DEV): every event is a notification; after
SingleStep(spid, 0, 0, procid, line, 0) the server waits for Continue (dispid 1, with the two numbers of sp_sdidebug);
SetParams / SetLocals (the variables of a level, as bytes) come before each SingleStep; NewSP(spid, procid, database,
cb, level) when a procedure or a trigger starts, PopLvl(spid, 0, 0, level) when a level ends; breakpoints, Step Over,
Go and Run to Cursor are the client's own: it continues at once a SingleStep where it does not want to stop. An ad hoc
batch is not stepped (only the procedures and triggers it runs)."""
import datetime
import decimal
import json
import queue
import socket
import struct
import threading
import time
import uuid

from . import tdsclient as T
from . import tsqldbg as D

CLSID = "{12182DA2-3BE7-44FE-8858-CAEE309F3822}"
PROGID = "LinBASIC.SDIEvent"
DEFAULT_PORT = 47164
CONTINUE, CLOSE, SETVARS, GETGLOBAL = 1, 2, 3, 4
TAG = 4242                                      # the two numbers of sp_sdidebug (VB6 passes its process id)

TYPES = {1: "bit", 3: "tinyint", 4: "smallint", 5: "int", 6: "real", 7: "float", 8: "numeric", 9: "decimal",
         10: "char", 11: "varchar", 12: "binary", 13: "varbinary", 14: "smallmoney", 20: "uniqueidentifier",
         22: "nchar", 23: "nvarchar", 25: "money", 26: "smalldatetime", 27: "datetime"}
_EPOCH = datetime.datetime(1900, 1, 1)


class SdiUnavailable(D.DebugError):
    """the server mode cannot start (no SDI.DLL, the server runs as LocalSystem, no lbsdicli.exe on the machine...)"""


def sdi_blob():
    """the last argument of sp_sdidebug: CLSID, ProgID, protocol sequence, "1", "1", "" (VB6's layout)"""
    return (CLSID + "\0" + PROGID + "\0ncacn_ip_tcp\0" "1\0" "1\0" "\0").encode("ascii").hex()


# ---------------------------------------------------------------------------------------------------- variables
class Var:
    __slots__ = ("name", "code", "value", "x", "kind")

    def __init__(self, name, code, value, x, kind):
        self.name, self.code, self.value, self.x, self.kind = name, code, value, x, kind

    @property
    def type(self):
        return TYPES.get(self.code, f"type {self.code}")


def _decode_value(code, b, x):
    if not b:
        return None
    if code == 1:
        return 1 if b[0] else 0
    if code in (3, 4, 5):
        return int.from_bytes(b, "little", signed=code != 3)
    if code == 6:
        return struct.unpack("<f", b[:4])[0]
    if code == 7:
        return struct.unpack("<d", b[:8])[0]
    if code in (8, 9):
        v = decimal.Decimal(int.from_bytes(b[1:], "little")).scaleb(-((x >> 8) & 0xFF))
        return v if b[0] else -v
    if code in (10, 11):
        return b.decode("cp1252", "replace")
    if code in (22, 23):
        return b.decode("utf-16-le", "replace")
    if code in (12, 13):
        return bytes(b)
    if code == 14:
        return decimal.Decimal(struct.unpack("<i", b[:4])[0]) / 10000
    if code == 25:
        return decimal.Decimal(struct.unpack("<q", b[:8])[0]) / 10000
    if code == 20:
        return "{" + str(uuid.UUID(bytes_le=bytes(b[:16]))).upper() + "}"
    if code == 26:
        mins, days = struct.unpack("<HH", b[:4])
        return _EPOCH + datetime.timedelta(days=days, minutes=mins)
    if code == 27:
        ticks, days = struct.unpack("<ii", b[:8])
        return _EPOCH + datetime.timedelta(days=days, milliseconds=round(ticks * 10 / 3))
    return bytes(b)


def decode_vars(data):
    """the bytes of SetParams / SetLocals / GetGlobal: int32 count; per variable int16 name length, name, int32 type,
    int16 data length (0: NULL), data, int16 precision, int32 kind (2 parameter, 1 local)"""
    b = bytes(data or b"")
    out = []
    if len(b) < 4:
        return out
    n, p = struct.unpack_from("<i", b, 0)[0], 4
    for _ in range(max(0, n)):
        try:
            ln = struct.unpack_from("<h", b, p)[0]
            p += 2
            name = b[p:p + ln].decode("cp1252", "replace").rstrip("\0")
            p += ln
            code = struct.unpack_from("<i", b, p)[0]
            dl = struct.unpack_from("<h", b, p + 4)[0]
            p += 6
            d = b[p:p + dl]
            p += dl
            x, kind = struct.unpack_from("<hi", b, p)
            p += 6
        except struct.error:
            break
        out.append(Var(name, code, _decode_value(code, d, x), x, kind))
    return out


def _encode_value(code, text, x):
    """the bytes of a value typed in the Locals window (b"" = NULL)"""
    if text is None or str(text).strip().upper() == "NULL":
        return b""
    t = str(text).strip()
    if code == 1:
        return bytes([1 if t not in ("0", "false", "False") else 0])
    if code in (3, 4, 5):
        v = int(decimal.Decimal(t))
        return v.to_bytes({3: 1, 4: 2, 5: 4}[code], "little", signed=code != 3)
    if code == 6:
        return struct.pack("<f", float(t))
    if code == 7:
        return struct.pack("<d", float(t))
    if code in (8, 9):
        prec, scale = x & 0xFF, (x >> 8) & 0xFF
        v = decimal.Decimal(t).scaleb(scale).to_integral_value()
        size = 5 if prec <= 9 else 9 if prec <= 19 else 13 if prec <= 28 else 17
        return bytes([0 if v < 0 else 1]) + int(abs(v)).to_bytes(size - 1, "little")
    if code in (10, 11):
        return t.encode("cp1252", "replace") if code == 11 else str(text).encode("cp1252", "replace")
    if code in (22, 23):
        return str(text).encode("utf-16-le")
    if code in (12, 13):
        h = t[2:] if t.lower().startswith("0x") else t
        return bytes.fromhex(h)
    if code == 14:
        return struct.pack("<i", int((decimal.Decimal(t) * 10000).to_integral_value()))
    if code == 25:
        return struct.pack("<q", int((decimal.Decimal(t) * 10000).to_integral_value()))
    if code == 20:
        return uuid.UUID(t.strip("{}")).bytes_le
    if code in (26, 27):
        for fmt in ("%Y-%m-%d %H:%M:%S.%f", "%Y-%m-%d %H:%M:%S", "%Y-%m-%d %H:%M", "%Y-%m-%d"):
            try:
                d = datetime.datetime.strptime(t, fmt)
                break
            except ValueError:
                d = None
        if d is None:
            raise ValueError(t)
        days = (d - _EPOCH).days
        if code == 26:
            return struct.pack("<HH", d.hour * 60 + d.minute, days)
        ms = (d - _EPOCH - datetime.timedelta(days=days)) / datetime.timedelta(milliseconds=1)
        return struct.pack("<ii", round(ms * 3 / 10), days)
    raise ValueError(t)


def encode_var(v, text):
    """SetLocalsAndParams' bytes for one variable with a new value"""
    name = v.name.encode("cp1252", "replace")
    d = _encode_value(v.code, text, v.x)
    return (struct.pack("<i", 1) + struct.pack("<h", len(name)) + name + struct.pack("<ih", v.code, len(d)) + d +
            struct.pack("<hi", v.x, v.kind))


# ---------------------------------------------------------------------------------------------------- the session
class SProc:
    """a procedure or trigger shown by the server mode (its text as SQL Server keeps it)"""

    def __init__(self, name, text, procid=0, params=None):
        self.name, self.text, self.procid = name, text, procid
        self.params = params or []
        self.is_batch = False


class SFrame:
    def __init__(self, proc, level):
        self.proc, self.level = proc, level
        self.line = 0
        self.params, self.locals = [], []

    @property
    def vars(self):
        return self.params + self.locals


class ServerSession:
    """a debugging session stepped by SQL Server (the same members as tsqldbg.Session, which DebuggerWindow uses)"""
    mode_name = "server"

    def __init__(self, connect, safe=True, max_rows=500, on_output=None, where="server", port=DEFAULT_PORT,
                 machine="", timeout=15, pump=None, attach=None):
        """attach (Phase 64 part 4): a call of the program (64d) - a function that runs a statement on the PROGRAM's
        own connection (the runtime's "sqlexec") and gives its first row: SQL Server then debugs the program's call
        itself, as VB6's VBSDIDB does it (select @@SPID, select @@SERVERNAME, sp_sdidebug 'on' on that connection;
        the runtime runs sp_sdidebug 'off' after the call); no connection of our own is debugged"""
        host, tport, user, pwd, db, integ = T.parse_connect(connect)
        if integ:
            raise SdiUnavailable("The server mode needs a SQL Server login.")
        if not host:
            raise SdiUnavailable("The connection names no server.")
        self.host, self.port, self.where, self.machine = host, int(port or DEFAULT_PORT), where, machine
        self.safe, self.max_rows, self.on_output, self.pump = safe, max_rows, on_output, pump
        self.frames, self.output, self.breakpoints, self.procs = [], [], {}, {}
        self.state, self.error, self.kind, self.ret_value, self.runtime = "idle", None, None, None, False
        self.ex = self
        self.messages = True
        self.sock = None
        self.q = queue.Queue()
        self.backlog = []
        self.done = threading.Event()
        self.results = []
        self.mode, self.depth0, self.target = "start", 0, None
        self.callid = 0
        self.attach_fn = attach
        self.top, self._seen_top, self.servername = None, False, ""
        self.c = None
        try:
            if attach is None:
                self.c = T.TdsConnection(host, tport, user, pwd, db, timeout=timeout)     # the debugged connection
            self.r = T.TdsConnection(host, tport, user, pwd, db, timeout=timeout)     # texts, globals, temp tables
        except T.TdsError as e:
            raise SdiUnavailable(str(e))
        if attach is None:
            self.database = self.c.database
            self.spid = self.c.batch("SELECT @@SPID")[0].rows[0][0]
        else:
            self.runtime = True
            try:
                row = attach("select @@SPID, @@SERVERNAME")         # (VB6: the two statements on the program's
            except D.DebugError as e:                               # connection)
                self.r.close()
                raise SdiUnavailable(str(e))
            try:
                self.spid = int(row[0])
            except (ValueError, IndexError, TypeError):
                self.r.close()
                raise SdiUnavailable("The program's connection gave no SPID.")
            self.servername = row[1] if len(row) > 1 else ""
            self.database = self.r.database

    # ------------------------------------------------------------------ as tsqldbg.Session
    def out(self, text):
        for line in str(text).split("\n"):
            self.output.append(line)
            if self.on_output:
                self.on_output(line)

    norm = staticmethod(D.Session.norm)

    def _rbatch(self, sql):
        try:
            return self.r.batch(sql)
        except (T.TdsError, OSError) as e:
            raise D.DebugError(str(e))

    def _proc_from_rows(self, name, rows, procid):
        text = "".join(r[0] or "" for r in rows)
        params = []
        try:
            params = D.compile_proc(text, name=name).params
        except D.ParseError:
            pass
        pr = SProc(name, text, procid, params)
        self.procs[name] = pr
        return pr

    def load(self, name):
        key = self.norm(name)
        if key in self.procs:
            return self.procs[key]
        n = key.replace("'", "''")
        res = self._rbatch("SELECT c.text, o.id FROM sysobjects o, syscomments c WHERE c.id = o.id AND "
                           f"o.id = OBJECT_ID(N'{n}') ORDER BY c.number, c.colid")
        rows = next((r.rows for r in res if r.kind == "rows"), [])
        if not rows:
            self.procs[key] = None
            return None
        return self._proc_from_rows(key, rows, rows[0][1])

    def _load_id(self, procid, db):
        for pr in self.procs.values():
            if pr is not None and pr.procid == procid:
                return pr
        d = "[" + (db or self.database).replace("]", "]]") + "]"
        res = self._rbatch(f"SELECT c.text, o.name FROM {d}..sysobjects o, {d}..syscomments c WHERE c.id = o.id AND "
                           f"o.id = {int(procid)} ORDER BY c.number, c.colid")
        rows = next((r.rows for r in res if r.kind == "rows"), [])
        if not rows:
            pr = SProc(f"({procid})", "", procid)
            return pr
        return self._proc_from_rows(rows[0][1].lower(), [(r[0],) for r in rows], procid)

    def dependencies(self, name):
        out, todo, seen = [], [self.norm(name)], set()
        while todo:
            n = todo.pop(0)
            if n in seen:
                continue
            seen.add(n)
            res = self._rbatch("SELECT B.name FROM sysdepends A, sysobjects B WHERE A.id = OBJECT_ID(N'"
                               + n.replace("'", "''") + "') AND A.depid = B.id AND B.type = 'P'")
            for r in res:
                if r.kind == "rows":
                    for (d,) in r.rows:
                        d = d.lower()
                        if d not in seen and d not in out:
                            out.append(d)
                            todo.append(d)
        return out

    # ------------------------------------------------------------------ starting
    def _attach(self):
        """sp_sdidebug 'on' and the connection to lbsdicli.exe (SdiUnavailable when one of them fails)"""
        machine = self.machine
        if not machine:
            if self.where == "client":
                machine = socket.gethostname().split(".")[0].upper()
            elif self.attach_fn is not None:
                machine = (self.servername or "").split("\\")[0]
            else:
                rows = self.c.batch("SELECT @@SERVERNAME")[0].rows
                machine = (rows[0][0] or "").split("\\")[0] if rows else ""
        relay = "127.0.0.1" if self.where == "client" else self.host
        on = f"sp_sdidebug 'on', 'SDI', '{machine.replace(chr(39), '')}', {TAG}, {TAG}, 0x{sdi_blob()}"
        if self.attach_fn is not None:              # (the program's connection; VB6 runs no 'off' first there)
            try:
                self.attach_fn(on)
            except D.DebugError as e:
                raise SdiUnavailable(str(e))
        else:
            self.c.batch("EXEC sp_sdidebug 'off'")
            res = self.c.batch("EXEC " + on)
            errs = [r.text for r in res if r.kind == "msg" and (r.severity or 0) > 10]    # (its return status is 1
            if errs:                                                                       # both when SDI works and
                raise SdiUnavailable(errs[0])                                              # when not)
        try:
            s = socket.create_connection((relay, self.port), timeout=5)
            s.settimeout(10)
            s.sendall((json.dumps({"spid": self.spid}) + "\n").encode())
            f = s.makefile("r", encoding="utf-8", newline="\n")
            hello = json.loads(f.readline() or "{}")
        except (OSError, ValueError) as e:
            self._off()
            raise SdiUnavailable(f"The debugger's events do not come ({machine}:{self.port}: {e}).")
        if not hello.get("hello"):
            s.close()
            self._off()
            raise SdiUnavailable("SQL Server did not call the debugger's object (the server's service account, "
                                 "SDI.DLL, lbsdicli.exe on " + machine + ").")
        s.settimeout(None)
        self.sock, self.f = s, f
        threading.Thread(target=self._reader, daemon=True).start()

    def _off(self):
        try:
            if self.attach_fn is not None:
                self.attach_fn("EXEC sp_sdidebug 'off'")
            elif self.c is not None:
                self.c.batch("EXEC sp_sdidebug 'off'")
        except (T.TdsError, OSError, D.DebugError):
            pass

    def _reader(self):
        try:
            for line in self.f:
                try:
                    self.q.put(json.loads(line))
                except ValueError:
                    pass
        except (OSError, ValueError):
            pass
        self.q.put({"ev": "(closed)", "args": []})

    def start_proc(self, name, values=None):
        pr = self.load(name)
        if pr is None:
            raise D.DebugError("We could not get the stored procedure text from SQL Server.")
        self.kind = "proc"
        self.top = pr
        self._attach()
        if not self.runtime:
            self.out("Executing Query: " + D.call_text(pr.name, pr.params, values))
        vals = values or {}
        if isinstance(vals, (list, tuple)):
            vals = {p[0].lower(): v for p, v in zip(pr.params, vals)}
        else:
            vals = {(k if k.startswith("@") else "@" + k).lower(): v for k, v in vals.items()}
        decl, args, outs = ["@lb__rv int"], [], []         # (EXEC takes constants or variables: one each)
        for k, (pn, typ, default, out) in enumerate(pr.params):
            v = vals.get(pn.lower())
            if v in (None, "") and not out:
                continue
            var = f"@lb__p{k}"
            decl.append(f"{var} {D._DECL_MAP.get(typ.lower(), typ)}")
            outs.append(f"SELECT {var} = {D.literal(v, typ) if v not in (None, '') else 'NULL'}")
            args.append(f"{pn} = {var}" + (" OUTPUT" if out else ""))
        sql = (f"DECLARE {', '.join(decl)}\n" + "".join(o + "\n" for o in outs) +
               f"EXEC @lb__rv = {pr.name} {', '.join(args)}\nSELECT @lb__rv AS lb__ret")
        threading.Thread(target=self._run, args=(sql,), daemon=True).start()
        self.state = "running"
        self._wait()
        return self

    def prepare_attached(self, name):
        """64d (Phase 64 part 4): the program's own call of the procedure name, debugged by SQL Server -
        sp_sdidebug 'on' on the program's connection and the relay (SdiUnavailable when they fail: nothing has run)"""
        pr = self.load(name)
        self.kind = "proc"
        self.top = pr if pr is not None else SProc(self.norm(name), "", 0)
        self._attach()
        return self

    def run_attached(self, go):
        """... then go() lets the program run its call (the runtime's "sqlgo sdi"); -> at the first statement (as
        VB6's Runtime Mode) or at the end. The program's results are its own (no rehearsal, no rollback); the runtime
        runs sp_sdidebug 'off' after the call and says so (end)"""
        self.state = "running"
        if go is not None:
            go()
        self._wait()
        return self

    def start_attached(self, name, go):
        return self.prepare_attached(name).run_attached(go)

    def end(self):
        """the program's call has ended (the runtime's "sqlend", or the program ended)"""
        self.done.set()
        self.q.put({"ev": "(done)", "args": []})

    def _drain(self):
        """the window has closed at the end of the program's procedure: what may still come of its call (a trigger
        of a later statement, another procedure ...) is continued at once until the call ends"""
        def run():
            while True:
                m = self.backlog.pop(0) if self.backlog else self.q.get()
                ev = m.get("ev")
                if ev == "SingleStep":
                    self._continue()
                elif ev in ("(done)", "(closed)"):
                    break
            if self.sock is not None:
                try:
                    self.sock.close()
                except OSError:
                    pass
                self.sock = None
        threading.Thread(target=run, daemon=True).start()

    def start_batch(self, text):
        raise SdiUnavailable("SQL Server does not step an ad hoc batch (only its procedures).")

    def _run(self, sql):
        """the debugged batch (it waits in the server while we step); then Safe Mode's rollback"""
        res = []
        try:
            if self.safe:
                self.c.batch("SET IMPLICIT_TRANSACTIONS ON")
            res = self.c.batch(sql)
            if self.safe:
                self.c.batch("IF @@TRANCOUNT > 0 ROLLBACK TRAN")
                self.c.batch("SET IMPLICIT_TRANSACTIONS OFF")
        except (T.TdsError, OSError) as e:
            res.append(T.Result("msg", number=0, severity=16, state=1, text=str(e), line=0, proc=""))
        self.results = res
        self._off()
        self.done.set()
        self.q.put({"ev": "(done)", "args": []})

    # ------------------------------------------------------------------ the events
    def _send(self, obj):
        if self.sock is not None:
            try:
                self.sock.sendall((json.dumps(obj) + "\n").encode())
            except OSError:
                pass

    def _continue(self):
        self.callid += 1
        self._send({"call": CONTINUE, "args": [self.spid, TAG, TAG], "id": self.callid})

    def _call(self, dispid, args, timeout=10):
        """a call of SDI's command object; -> its result (the events that come meanwhile are kept)"""
        self.callid += 1
        cid = self.callid
        self._send({"call": dispid, "args": args, "id": cid})
        end = time.time() + timeout
        while time.time() < end:
            try:
                m = self.q.get(timeout=0.1)
            except queue.Empty:
                continue
            if m.get("id") == cid:
                if (m.get("hr") or 0) < 0:
                    raise D.DebugError(f"The server refused the request (0x{m['hr'] & 0xFFFFFFFF:08X}).")
                return m.get("res")
            self.backlog.append(m)
        raise D.DebugError("The server does not answer.")

    def _frame(self, level):
        for f in self.frames:
            if f.level == level:
                return f
        return None

    def _wait(self):
        """the events until the debugger stops on a statement (state "break") or the batch ends ("done")"""
        while True:
            if self.backlog:
                m = self.backlog.pop(0)
            else:
                try:
                    m = self.q.get(timeout=0.05)
                except queue.Empty:
                    if self.pump:
                        self.pump()
                    continue
            ev, a = m.get("ev"), m.get("args") or []
            if ev is None:
                continue                                    # (the answer of a Continue)
            if ev == "NewSP":
                level = int(a[4])
                self.frames = [f for f in self.frames if f.level < level]
                self.frames.append(SFrame(self._load_id(a[1], a[2]), level))
                self._seen_top = True
            elif ev == "PopLvl":
                level = int(a[3])
                self.frames = [f for f in self.frames if f.level < level]
                if level == 1 and self.attach_fn is not None and self.top is not None and self.frames == [] \
                        and getattr(self, "_seen_top", False):
                    self._finish()                  # (VB6, Runtime Mode: the window closes at the end of the
                    self._drain()                   # procedure; the rest of the program's call goes on by itself)
                    return
            elif ev in ("SetParams", "SetLocals"):
                f = self._frame(int(a[1]))
                if f is not None:
                    vs = decode_vars((a[0] or {}).get("a") or [])
                    if ev == "SetParams":
                        f.params = vs
                    else:
                        f.locals = vs
            elif ev == "SingleStep":
                if not self.frames:
                    self._continue()
                    continue
                f = self.frames[-1]
                f.line = int(a[4])
                if self._stops(f):
                    self.state = "break"
                    return
                self._continue()
            elif ev == "Error":
                self.out(f"{a[7]}: {a[8]}")
            elif ev in ("(done)", "(closed)"):
                if ev == "(closed)" and not self.done.is_set() and self.attach_fn is None:
                    self.done.wait(30)
                self._finish()
                return

    def _stops(self, f):
        bp = f.line in self.breakpoints.get(f.proc.name, ())
        m = self.mode
        if m == "detach":
            return False
        if m in ("start", "into"):
            return True
        if m == "over":
            return bp or len(self.frames) <= self.depth0
        if m == "cursor":
            return bp or (f.proc.name, f.line) == self.target
        return bp                                           # go

    def _finish(self):
        self.frames = []
        canceled = self.mode == "detach"
        for r in self.results:
            if r.kind == "rows":
                if r.cols and r.cols[0] == "lb__ret":
                    self.ret_value = r.rows[0][0] if r.rows else None
                    continue
                if not self.runtime:
                    for ln in D.rows_lines(r, self.max_rows):
                        self.out(ln)
            elif r.kind == "msg" and not self.runtime:
                self.out(D.msg_line(r))
        if not canceled and not self.runtime and self.ret_value is not None:
            self.out("")
            self.out(f"Return Value = {D.vb_str(self.ret_value)}")
        self.state = "done"
        if self.sock is not None and (self.attach_fn is None or self.done.is_set()):
            try:
                self.sock.close()
            except OSError:
                pass
            self.sock = None

    # ------------------------------------------------------------------ where it is
    @property
    def current(self):
        if not self.frames:
            return None, 0
        return self.frames[-1].proc.name, self.frames[-1].line

    def call_stack(self):
        return [(f.proc.name, f.line) for f in reversed(self.frames)]

    def locals(self, level=None):
        if not self.frames:
            return []
        f = self.frames[-1] if level is None else self.frames[level - 1]
        return [(v.name, v.type, v.value) for v in f.vars]

    # ------------------------------------------------------------------ the commands
    def _go(self, mode, target=None):
        if self.state != "break":
            return self
        self.mode, self.depth0, self.target = mode, len(self.frames), target
        self.state = "running"
        self._continue()
        self._wait()
        return self

    def step_into(self):
        return self._go("into")

    def step_over(self):
        return self._go("over")

    def go(self):
        return self._go("go")

    def run_to_cursor(self, proc, line):
        return self._go("cursor", (self.norm(proc), line))

    def toggle_breakpoint(self, proc, line):
        s = self.breakpoints.setdefault(self.norm(proc), set())
        if line in s:
            s.discard(line)
            return False
        s.add(line)
        return True

    def clear_breakpoints(self):
        self.breakpoints.clear()

    def stop(self):
        """Stop Debugging: the procedure runs to its end without stopping, Safe Mode rolls it back"""
        if self.state == "break":
            self.out("Debugging session canceled.")
            self._go("detach")
        return self

    # ------------------------------------------------------------------ values
    def set_local(self, name, text, level=None):
        f = self.frames[-1] if level is None else self.frames[level - 1]
        v = next((x for x in f.vars if x.name.lower() == name.lower()), None)
        if v is None:
            raise D.DebugError(f"{name} is not a variable of {f.proc.name}.")
        try:
            data = encode_var(v, text)
        except (ValueError, decimal.InvalidOperation, OverflowError):
            raise D.DebugError("Invalid value or not debugging")
        self._call(SETVARS, [self.spid, {"t": 2, "v": f.level}, {"t": 8209, "a": list(data)}])
        v.value = decode_vars(data)[0].value

    def global_value(self, name):
        if self.state != "break":
            raise D.DebugError("Invalid value or not debugging")
        res = self._call(GETGLOBAL, [self.spid, name.strip()])
        vs = decode_vars((res or {}).get("a") or [])
        return vs[0].value if vs else None

    watch = global_value                                    # (VB6: Add Watch adds a row to the Global Variables)

    def temp_table_dump(self, name):
        """the rows of a GLOBAL temporary table (the debugged connection waits in the server: another connection)"""
        n = name.strip()
        if not n.startswith("##"):
            raise D.DebugError("Invalid value or not debugging")
        for r in self._rbatch(f"SELECT * FROM {n}"):
            if r.kind == "rows":
                for ln in D.rows_lines(r, self.max_rows):
                    self.out(ln)
            elif r.kind == "msg":
                self.out(D.msg_line(r))

    def close(self):
        if self.state == "break":
            self.stop()
        if self.state == "running" and not self.done.is_set():
            self.mode = "detach"
            self._wait()
        for c in (getattr(self, "c", None), getattr(self, "r", None)):
            if c is not None:
                c.close()
        if self.sock is not None and (self.attach_fn is None or self.done.is_set()):   # (a program's call: _drain
            self.sock.close()                                                         # closes it at its end)
            self.sock = None
