"""The T-SQL Debugger of LinBASIC Studio (Phase 64): stepping through the stored procedures of Microsoft SQL Server.

VB6's T-SQL Debugger turns debugging on in the server (exec sp_sdidebug 'on', 'SDI', <client machine>, ...) and SQL
Server's SDI.DLL then calls the client back by DCOM / Remote Automation for every statement. That needs SDI.DLL on the
server, the server running under a user account and DCOM rights on the client (TCP 135 there, which a Linux user
cannot listen on). LinBASIC Studio's debugger needs none of it: it steps the procedure itself, on its own connection
(tdsclient, or ADO for a Windows login):

  - the text of the procedure (syscomments) is parsed into statements and its IF / WHILE / BEGIN..END / GOTO / BREAK /
    CONTINUE / RETURN into jumps;
  - each statement runs as a batch of its own; the procedure's parameters and variables live in a temporary table of
    the session (#lbtsql_<level>), loaded into DECLAREd variables before the statement and written back after it,
    with @@ROWCOUNT / @@ERROR of the statement;
  - EXEC of another procedure is stepped into (its own frame, its parameters bound, its OUTPUT parameters and return
    status copied back), or run as it is when its text cannot be read (system procedures);
  - Safe Mode as VB6: SET IMPLICIT_TRANSACTIONS ON, and IF @@TRANCOUNT > 0 ROLLBACK TRAN at the end.

The engine has no user interface (tsqlwin.py is its window): Session(executor, ...).start(...), then step_into /
step_over / go / run_to_cursor / stop; .frames, .output, .state tell where it is."""
import re

STMT_KW = {"select", "insert", "update", "delete", "declare", "set", "if", "else", "while", "begin", "end", "exec",
           "execute", "return", "print", "raiserror", "goto", "break", "continue", "open", "fetch", "close",
           "deallocate", "create", "drop", "alter", "truncate", "commit", "rollback", "save", "waitfor", "grant",
           "revoke", "deny", "use", "dbcc", "readtext", "writetext", "updatetext", "kill", "checkpoint", "backup",
           "restore", "bulk", "setuser", "reconfigure", "shutdown", "dump", "load"}


class ParseError(Exception):
    def __init__(self, text, line=0):
        super().__init__(text)
        self.line = line


# ---------------------------------------------------------------------------------------------------- tokens
class Tok:
    __slots__ = ("kind", "val", "low", "start", "end", "line")

    def __init__(self, kind, val, start, end, line):
        self.kind, self.val, self.low, self.start, self.end, self.line = kind, val, val.lower(), start, end, line

    def __repr__(self):
        return f"{self.kind}:{self.val}@{self.line}"


_RE_WORD = re.compile(r"[A-Za-z_#\x80-\uffff][A-Za-z0-9_#$@\x80-\uffff]*")
_RE_NUM = re.compile(r"(0x[0-9A-Fa-f]*|\$?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?)")
_OPS = ("<>", "!=", "<=", ">=", "!<", "!>", "*=", "=*", "+=", "-=")


def tokenize(text):
    toks = []
    i, n, line = 0, len(text), 1
    while i < n:
        c = text[i]
        if c == "\n":
            line += 1
            i += 1
        elif c in " \t\r\f\v":
            i += 1
        elif text.startswith("--", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            depth, j = 1, i + 2                 # (T-SQL block comments nest)
            while j < n and depth:
                if text.startswith("/*", j):
                    depth, j = depth + 1, j + 2
                elif text.startswith("*/", j):
                    depth, j = depth - 1, j + 2
                else:
                    j += 1
            line += text.count("\n", i, j)
            i = j
        elif c == "'" or (c in "Nn" and text.startswith("'", i + 1)):
            j = i + (2 if c != "'" else 1)
            while j < n:
                if text[j] == "'":
                    if text.startswith("''", j):
                        j += 2
                        continue
                    j += 1
                    break
                j += 1
            toks.append(Tok("s", text[i:j], i, j, line))
            line += text.count("\n", i, j)
            i = j
        elif c in "[\"":
            close = "]" if c == "[" else '"'
            j = i + 1
            while j < n:
                if text[j] == close:
                    if text.startswith(close * 2, j):
                        j += 2
                        continue
                    j += 1
                    break
                j += 1
            toks.append(Tok("q", text[i:j], i, j, line))
            line += text.count("\n", i, j)
            i = j
        elif c == "@":
            m = _RE_WORD.match(text, i + (2 if text.startswith("@@", i) else 1))
            j = m.end() if m else i + 1
            toks.append(Tok("g" if text.startswith("@@", i) else "v", text[i:j], i, j, line))
            i = j
        elif c.isdigit() or (c == "." and i + 1 < n and text[i + 1].isdigit()) or (c == "$" and i + 1 < n and text[i + 1].isdigit()):
            m = _RE_NUM.match(text, i)
            toks.append(Tok("n", m.group(0), i, m.end(), line))
            i = m.end()
        else:
            m = _RE_WORD.match(text, i)
            if m:
                toks.append(Tok("w", m.group(0), i, m.end(), line))
                i = m.end()
                continue
            op = next((o for o in _OPS if text.startswith(o, i)), c)
            toks.append(Tok("p", op, i, i + len(op), line))
            i += len(op)
    return toks


# ---------------------------------------------------------------------------------------------------- the tree
class Node:
    def __init__(self, kind, line=0, **kw):
        self.kind, self.line = kind, line
        self.__dict__.update(kw)

    def __repr__(self):
        return f"<{self.kind} {self.line} {getattr(self, 'sql', '')[:40]!r}>"


class Parser:
    def __init__(self, text, toks=None):
        self.text = text
        self.t = toks if toks is not None else tokenize(text)
        self.i = 0

    def peek(self, k=0):
        j = self.i + k
        return self.t[j] if j < len(self.t) else None

    def low(self, k=0):
        p = self.peek(k)
        return p.low if p is not None and p.kind == "w" else None

    def src(self, a, b):
        """the text of tokens a..b-1"""
        return self.text[self.t[a].start:self.t[b - 1].end] if b > a else ""

    def is_start(self, k=0):
        """a token that begins a statement (at depth 0, where a statement may begin)"""
        p = self.peek(k)
        if p is None:
            return False
        if p.kind == "w" and p.low in STMT_KW:
            if p.low == "update" and self.peek(k + 1) is not None and self.peek(k + 1).val == "(":
                return False                    # UPDATE(column) of a trigger
            return True
        # a label: name:
        return p.kind == "w" and self.peek(k + 1) is not None and self.peek(k + 1).val == ":"

    def statements(self, until_end=False):
        out = []
        while self.peek() is not None:
            if until_end and self.low() == "end":
                return out
            if self.low() == "else":
                raise ParseError("ELSE without IF", self.peek().line)
            if self.peek().val == ";":
                self.i += 1
                continue
            out.append(self.statement())
        if until_end:
            raise ParseError("BEGIN without END", self.t[-1].line if self.t else 0)
        return out

    def statement(self):
        p = self.peek()
        lw = self.low()
        if p.kind == "w" and self.peek(1) is not None and self.peek(1).val == ":" and lw not in STMT_KW:
            self.i += 2
            return Node("label", p.line, name=p.low)
        if lw == "begin":
            nx = self.low(1)
            if nx in ("tran", "transaction", "distributed"):
                return self.simple()
            self.i += 1
            body = self.statements(until_end=True)
            self.i += 1                         # END
            return Node("block", p.line, body=body)
        if lw == "if":
            self.i += 1
            a = self.i
            cond_end = self.expr_end()
            cond = self.src(a, cond_end)
            if not cond:
                raise ParseError("IF without a condition", p.line)
            self.i = cond_end
            then = self.statement()
            els = None
            if self.low() == "else":
                el = self.peek()
                self.i += 1
                els = self.statement()
                els.else_line = el.line
            return Node("if", p.line, cond=cond, then=then, els=els)
        if lw == "while":
            self.i += 1
            a = self.i
            e = self.expr_end()
            cond = self.src(a, e)
            self.i = e
            return Node("while", p.line, cond=cond, body=self.statement())
        if lw == "return":
            self.i += 1
            a = self.i
            e = self.expr_end() if self.peek() is not None and not self.is_start() else a
            self.i = e
            return Node("return", p.line, expr=self.src(a, e) or None, sql=self.src(a - 1, e))
        if lw in ("break", "continue"):
            self.i += 1
            return Node(lw, p.line, sql=p.val)
        if lw == "goto":
            self.i += 2
            return Node("goto", p.line, name=self.t[self.i - 1].low, sql=self.src(self.i - 2, self.i))
        if lw == "print":
            a = self.i
            self.i += 1
            e = self.expr_end()
            self.i = e
            return Node("print", p.line, expr=self.src(a + 1, e), sql=self.src(a, e))
        if lw in ("exec", "execute") and not (self.peek(1) is not None and self.peek(1).val == "("):
            return self.exec_stmt()
        if lw == "declare":
            return self.declare()
        return self.simple()

    def expr_end(self):
        """the end of an expression / condition: the next start of a statement at depth 0"""
        depth, case = 0, 0
        j = self.i
        save = self.i
        while j < len(self.t):
            tk = self.t[j]
            if tk.val == "(":
                depth += 1
            elif tk.val == ")":
                depth -= 1
            elif depth == 0 and tk.kind == "w":
                if tk.low == "case":
                    case += 1
                elif tk.low == "end" and case:
                    case -= 1
                elif case == 0 and j > save:
                    self.i = j
                    st = self.is_start()
                    self.i = save
                    if st:
                        return j
            j += 1
        return j

    def simple(self):
        """a statement that runs as it is: up to the next start of a statement, with what continues it"""
        a = self.i
        first = self.low()
        self.i += 1
        depth, case = 0, 0
        cont = set()
        if first == "insert":
            cont = {"select", "exec", "execute"}
        elif first == "update":
            cont = {"set"}
        elif first in ("grant", "revoke", "deny"):
            cont = set(STMT_KW)
        elif first == "declare":                # DECLARE c CURSOR ... FOR SELECT ... [FOR UPDATE [OF ...]]
            cont = {"select", "update"}
        elif first in ("open", "close", "deallocate", "fetch"):
            cont = set()
        union = False
        while self.peek() is not None:
            tk = self.peek()
            if tk.val == "(":
                depth += 1
            elif tk.val == ")":
                depth -= 1
            elif tk.val == ";" and depth == 0:
                break
            elif depth == 0 and tk.kind == "w":
                lw = tk.low
                if lw == "case":
                    case += 1
                elif lw == "end" and case:
                    case -= 1
                elif case == 0:
                    if lw == "union":
                        union = True
                    elif lw == "select" and union:
                        union = False
                    elif first in ("grant", "revoke", "deny") and lw in ("on", "to", "from"):
                        if lw in ("to", "from"):
                            cont = set()
                    elif lw in cont:
                        if first in ("insert", "update"):
                            cont = set()
                        elif first == "declare" and lw == "update":
                            prev = self.t[self.i - 1].low
                            if prev != "for":
                                break
                    elif self.is_start():
                        break
            self.i += 1
        p = self.t[a]
        return Node("stmt", p.line, sql=self.src(a, self.i), first=first)

    def declare(self):
        a = self.i
        p = self.peek()
        # DECLARE name CURSOR ...: a statement that runs
        if self.peek(1) is not None and self.peek(1).kind != "v":
            return self.simple()
        self.i += 1
        vars_ = []
        while self.peek() is not None and self.peek().kind == "v":
            name = self.peek().val
            self.i += 1
            if self.low() == "as":
                self.i += 1
            ta = self.i
            if self.peek() is None:
                break
            self.i += 1
            if self.peek() is not None and self.peek().val == "(":
                while self.peek() is not None and self.peek().val != ")":
                    self.i += 1
                self.i += 1
            typ = self.src(ta, self.i)
            if typ.lower() == "cursor":
                raise ParseError(f"The cursor variable {name} cannot be debugged.", p.line)
            vars_.append((name, typ))
            if self.peek() is not None and self.peek().val == ",":
                self.i += 1
            else:
                break
        return Node("declare", p.line, vars=vars_, sql=self.src(a, self.i))

    def exec_stmt(self):
        a = self.i
        p = self.peek()
        self.i += 1
        ret = None
        if self.peek() is not None and self.peek().kind == "v" and self.peek(1) is not None and self.peek(1).val == "=":
            ret = self.peek().val
            self.i += 2
        # the procedure name: parts with dots
        na = self.i
        while self.peek() is not None and (self.peek().kind in ("w", "q") or self.peek().val in (".", ";")):
            if self.i > na and self.t[self.i - 1].val not in (".", ";") and self.peek().val not in (".", ";"):
                break
            if self.peek().val == ";":          # proc;2
                self.i += 2
                continue
            self.i += 1
        proc = self.src(na, self.i)
        args = []
        while self.peek() is not None and not (self.is_start() and (not args or self.t[self.i - 1].val != ",")):
            if self.peek().val == ";":
                break
            # one argument: [@p =] value [OUTPUT]
            pname = None
            if self.peek().kind == "v" and self.peek(1) is not None and self.peek(1).val == "=":
                pname = self.peek().val
                self.i += 2
            va = self.i
            while self.peek() is not None and self.peek().val != "," and not self.low() in ("output", "out") \
                    and not (self.i > va and self.is_start()):
                self.i += 1
            value = self.src(va, self.i)
            out = False
            if self.low() in ("output", "out"):
                out = True
                self.i += 1
            args.append((pname, value, out))
            if self.peek() is not None and self.peek().val == ",":
                self.i += 1
                continue
            break
        if self.low() == "with":                # WITH RECOMPILE
            self.i += 2
        return Node("exec", p.line, ret=ret, proc=proc, args=args, sql=self.src(a, self.i))


# ---------------------------------------------------------------------------------------------------- procedures
class Proc:
    """a parsed procedure (or a batch): its parameters, variables, instructions, lines"""

    def __init__(self, name, text, params, body_toks_start, is_batch=False):
        self.name, self.text, self.params, self.is_batch = name, text, params, is_batch
        self.code = []          # instructions
        self.vars = []          # [(name, type)] of the DECLAREs
        self.labels = {}
        self.temp_tables = set()
        self.cursors = set()
        self.ansi_nulls = True
        self.quoted_ident = True

    def stop_lines(self):
        return sorted({ins.line for ins in self.code if ins.stop})


class Ins:
    __slots__ = ("op", "line", "sql", "expr", "target", "node", "stop")

    def __init__(self, op, line=0, sql=None, expr=None, target=None, node=None, stop=True):
        self.op, self.line, self.sql, self.expr, self.target, self.node, self.stop = op, line, sql, expr, target, node, stop

    def __repr__(self):
        return f"{self.op}@{self.line}{'*' if self.stop else ''} {self.sql or self.expr or self.target or ''}"


def parse_header(text):
    """CREATE PROC[EDURE] name [;n] [(] @p type [VARYING] [= default] [OUTPUT] , ... [)] [WITH ...] [FOR REPLICATION] AS
    -> (name, [(param, type, default text or None, output)], index of the first token of the body, tokens)"""
    toks = tokenize(text)
    i = 0
    while i < len(toks) and toks[i].low not in ("create", "alter"):
        i += 1
    if i + 1 >= len(toks) or toks[i + 1].low not in ("proc", "procedure"):
        raise ParseError("This is not a stored procedure.")
    i += 2
    a = i
    i += 1
    while i + 1 < len(toks) and toks[i].val == "." and toks[i + 1].kind in ("w", "q"):
        i += 2
    name = text[toks[a].start:toks[i - 1].end]
    if i < len(toks) and toks[i].val == ";":
        i += 2
    if i < len(toks) and toks[i].val == "(":
        i += 1
    params = []
    while i < len(toks) and toks[i].kind == "v":
        pn = toks[i].val
        i += 1
        if i < len(toks) and toks[i].low == "as":
            i += 1
        ta = i
        i += 1
        if i < len(toks) and toks[i].val == "(":
            while toks[i].val != ")":
                i += 1
            i += 1
        typ = text[toks[ta].start:toks[i - 1].end]
        if i < len(toks) and toks[i].low == "varying":
            i += 1
        default = None
        if i < len(toks) and toks[i].val == "=":
            i += 1
            da = i
            if toks[i].val in ("-", "+"):
                i += 1
            i += 1
            default = text[toks[da].start:toks[i - 1].end]
        out = False
        if i < len(toks) and toks[i].low in ("output", "out"):
            out = True
            i += 1
        params.append((pn, typ, default, out))
        if i < len(toks) and toks[i].val == ",":
            i += 1
    if i < len(toks) and toks[i].val == ")":
        i += 1
    while i < len(toks) and toks[i].low != "as":
        i += 1
    if i >= len(toks):
        raise ParseError("AS is missing in the procedure.")
    return name, params, i + 1, toks


def compile_proc(text, name=None, is_batch=False):
    """a procedure's text (or a batch's) -> Proc with its instructions"""
    if is_batch:
        toks = tokenize(text)
        pname, params, start = name or "(batch)", [], 0
    else:
        pname, params, start, toks = parse_header(text)
    pr = Proc(name or pname, text, params, start, is_batch)
    ps = Parser(text, toks)
    ps.i = start
    body = ps.statements()
    loops = []

    def emit(ins):
        pr.code.append(ins)
        return len(pr.code) - 1

    def walk(n):
        k = n.kind
        if k == "block":
            for s in n.body:
                walk(s)
        elif k == "label":
            pr.labels[n.name] = len(pr.code)
            emit(Ins("label", n.line, stop=False))
        elif k == "declare":
            pr.vars.extend(v for v in n.vars if v[0].lower() not in {x[0].lower() for x in pr.vars})
            emit(Ins("declare", n.line, sql=n.sql, node=n, stop=False))
        elif k == "if":
            j = emit(Ins("cond", n.line, expr=n.cond, sql="IF " + n.cond))
            walk(n.then)
            if n.els is not None:
                jmp = emit(Ins("jmp", stop=False))
                pr.code[j].target = len(pr.code)
                walk(n.els)
                pr.code[jmp].target = len(pr.code)
            else:
                pr.code[j].target = len(pr.code)
        elif k == "while":
            top = emit(Ins("cond", n.line, expr=n.cond, sql="WHILE " + n.cond))
            loops.append((top, []))
            walk(n.body)
            emit(Ins("jmp", target=top, stop=False))
            _t, breaks = loops.pop()
            pr.code[top].target = len(pr.code)
            for b in breaks:
                pr.code[b].target = len(pr.code)
        elif k == "break":
            if not loops:
                raise ParseError("BREAK outside a WHILE loop", n.line)
            loops[-1][1].append(emit(Ins("jmp", n.line, sql="BREAK")))
        elif k == "continue":
            if not loops:
                raise ParseError("CONTINUE outside a WHILE loop", n.line)
            emit(Ins("jmp", n.line, sql="CONTINUE", target=loops[-1][0]))
        elif k == "goto":
            emit(Ins("goto", n.line, sql=n.sql, expr=n.name))
        elif k == "return":
            emit(Ins("ret", n.line, sql=n.sql, expr=n.expr))
        elif k == "print":
            emit(Ins("print", n.line, sql=n.sql, expr=n.expr))
        elif k == "exec":
            emit(Ins("exec", n.line, sql=n.sql, node=n))
        else:
            sql = n.sql
            f = n.first
            if f == "create":
                m = re.match(r"(?is)create\s+table\s+(#[^\s(]+)", sql)
                if m:
                    pr.temp_tables.add(m.group(1))
            if f == "declare":                  # a cursor: global, so that it lives from batch to batch
                m = re.match(r"(?is)declare\s+(\S+)\s+cursor\b(.*)", sql)
                if m:
                    pr.cursors.add(m.group(1))
                    if not re.match(r"(?is)\s*(local|global)\b", m.group(2)):
                        sql = sql[:m.start(2)] + " GLOBAL" + sql[m.start(2):]
                    else:
                        sql = re.sub(r"(?is)(cursor\s+)local\b", r"\1GLOBAL", sql, count=1)
            emit(Ins("stmt", n.line, sql=sql, node=n))

    for s in body:
        walk(s)
    for ins in pr.code:
        if ins.op == "goto":
            if ins.expr not in pr.labels:
                raise ParseError(f"The label {ins.expr} is not in the procedure.", ins.line)
            ins.target = pr.labels[ins.expr]
    return pr


# ---------------------------------------------------------------------------------------------------- connections
class DebugError(Exception):
    pass


class TdsExecutor:
    """the debugger's connection through tdsclient (SQL Server logins)"""
    messages = True
    partial = False                 # (all the results of a batch, also after an error)

    def __init__(self, connect, timeout=15):
        from . import tdsclient as T
        host, port, user, pwd, db, integ = T.parse_connect(connect)
        if integ:
            raise DebugError("Windows authentication: use the ADO connection.")
        if not host:
            raise DebugError("The connection names no server.")
        try:
            self.c = T.TdsConnection(host, port, user, pwd, db, timeout=timeout)
        except T.TdsError as e:
            raise DebugError(str(e))
        self.server = host
        self.database = self.c.database

    def batch(self, sql):
        from . import tdsclient as T
        try:
            return self.c.batch(sql)
        except (T.TdsError, OSError) as e:
            raise DebugError(str(e))

    def close(self):
        self.c.close()


class AdoExecutor:
    """the debugger's connection through the runtime's ADO (a Windows login): every result set of a batch through
    Recordset.NextRecordset, the PRINT / RAISERROR messages from Connection.Errors after Execute and after each
    NextRecordset, as VB6's ADO gives them (Phase 64 part 2). As with VB6's ADO the results after an error are lost
    (partial): the engine reads the frame again (Session._run_in)."""
    messages = True
    partial = True

    def __init__(self, connect):
        from . import rtobj
        from .tdsclient import Result
        self.R, self.Result = rtobj, Result
        try:
            self.srv = rtobj.Server()
            self.cn = self.srv.create("ADODB.Connection")
            self.cn.call("Open", connect)
        except (rtobj.RtError, OSError) as e:
            raise DebugError(getattr(e, "description", str(e)))
        self.server = ""
        self.database = ""

    @staticmethod
    def _text(s):
        """a message without the prefixes of the ODBC driver ([Microsoft][ODBC SQL Server Driver][SQL Server])"""
        s = str(s or "")
        while s.startswith("["):
            j = s.find("]")
            if j < 0:
                break
            s = s[j + 1:]
        return s

    def _errors(self, out, failed=None):
        """Connection.Errors after a call: its messages (and the error of a call that failed) into out"""
        R, Result = self.R, self.Result
        got = False
        try:
            for e in self.cn.each("Errors"):
                try:
                    num, native = e.get("Number"), e.get("NativeError")
                    state, text = str(e.get("SQLState") or ""), self._text(e.get("Description"))
                finally:
                    e.release()
                if num == 265929:           # DB_S_NORESULT: "No more results." after the last one
                    continue
                if state.startswith("01"):
                    out.append(Result("msg", number=native or 0, severity=10 if native else 0, state=1, text=text, line=0,
                                      proc=""))
                else:
                    out.append(Result("msg", number=native or 0, severity=16, state=1, text=text, line=0, proc=""))
                    got = True
        except R.RtError:
            pass
        if failed is not None and not got:
            out.append(Result("msg", number=0, severity=16, state=1, text=self._text(failed.description), line=0, proc=""))

    def _rows(self, rs, out):
        R, Result = self.R, self.Result
        f = rs.get("Fields")
        n = f.get("Count")
        items = [f.call("Item", i) for i in range(n)]
        rows = []
        while not rs.get("EOF"):
            rows.append([None if v is R.EMPTY else v for v in (x.get("Value") for x in items)])
            rs.call("MoveNext")
        out.append(Result("rows", cols=[x.get("Name") for x in items], types=["?"] * n, rows=rows,
                          sizes=[self._size(x) for x in items]))
        for x in items:
            x.release()
        f.release()

    def _size(self, fld):
        """the ODBC column size of an ADO Field (the width of its column in the output)"""
        try:
            t = fld.get("Type")
            fixed = {3: 10, 2: 5, 16: 3, 17: 3, 11: 1, 20: 19, 4: 7, 5: 15, 72: 36}
            if t in fixed:
                return fixed[t]
            if t == 6:
                return 10 if fld.get("DefinedSize") == 4 else 19
            if t in (14, 131):
                return fld.get("Precision") or 18
            if t in (7, 133, 134, 135):
                return 16 if fld.get("DefinedSize") == 4 or fld.get("Precision") == 16 else 23
            return min(int(fld.get("DefinedSize") or 0), 8000)
        except (self.R.RtError, TypeError, ValueError):
            return 0

    def batch(self, sql):
        R = self.R
        out = []
        try:
            rs = self.cn.call("Execute", sql)
        except R.RtError as e:
            self._errors(out, e)
            return out
        self._errors(out)
        while rs is not None:
            try:
                if rs.get("State"):
                    self._rows(rs, out)
                nxt = rs.call("NextRecordset")
            except R.RtError as e:
                self._errors(out, e)
                rs.release()
                break
            rs.release()
            self._errors(out)
            rs = nxt
        return out

    def close(self):
        try:
            self.cn.call("Close")
            self.srv.close()
        except Exception:
            pass


def open_executor(connect, timeout=15):
    """tdsclient for a SQL Server login (timeout: of the login, seconds), ADO otherwise"""
    from . import tdsclient as T
    try:
        integ = T.parse_connect(connect)[5]
    except Exception:
        integ = False
    if not integ:
        return TdsExecutor(connect, timeout=timeout)
    return AdoExecutor(connect)


# ---------------------------------------------------------------------------------------------------- the session
def q_ident(name):
    return "[" + name.lstrip("@").replace("]", "]]") + "]"


def literal(value, typ=None):
    """a value the user typed, as T-SQL"""
    if value is None:
        return "NULL"
    v = str(value)
    if v.strip().upper() == "NULL":
        return "NULL"
    lit = "N'" + v.replace("'", "''") + "'"
    return f"CONVERT({typ}, {lit})" if typ else lit


def vb_str(n):
    """VB's Str(): a leading space for a number that is not negative (VB6: "Return Value =  6")"""
    s = str(n)
    return s if s.startswith("-") else " " + s


def show_value(v):
    if v is None:
        return "NULL"
    if isinstance(v, bool):
        return "1" if v else "0"
    if isinstance(v, (bytes, bytearray)):
        return "0x" + bytes(v).hex().upper()
    if hasattr(v, "strftime"):
        s = v.strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]
        return s
    if isinstance(v, float):
        r = repr(v)
        return r[:-2] if r.endswith(".0") else r
    return str(v)


# ---------------------------------------------------------------------------------------------------- the output
# as VB6's T-SQL Debugger writes it (Phase 64 part 3, VB6 on XP with the debugger working): "Executing Query: {?= CALL
# p (3, 'Fig', 0)}", the messages as "<SQLSTATE>: text", a result set as columns of their ODBC size (int 10,
# varchar(30) 30) one space apart with a line of dashes under the names, an empty line before each result set and
# before "Return Value =  6"; the OUTPUT parameters are not written.
_STATES = {8134: "22012", 515: "23000", 547: "23000", 2627: "23000", 2601: "23000", 245: "22018", 8115: "22003",
           220: "22003", 232: "22003", 241: "22007", 242: "22008", 295: "22007", 296: "22008"}


def msg_line(r):
    """a message of the server as VB6's debugger shows it (the ODBC SQLSTATE before the text)"""
    if (r.severity or 0) <= 10:
        state = "01000"
    else:
        state = _STATES.get(r.number or 0, "42000")
    return f"{state}: {r.text}"


def rows_lines(r, max_rows=500):
    """the lines of a result set (the empty line before it included)"""
    sizes = getattr(r, "sizes", None) or [len(show_value(v)) for v in (r.rows[0] if r.rows else [""] * len(r.cols))]
    widths = [max(len(c or ""), min(int(s or 0), 255)) for c, s in zip(r.cols, sizes)]
    out = ["", " ".join((c or "").ljust(w) for c, w in zip(r.cols, widths)).rstrip(),
           " ".join("-" * w for w in widths)]
    for row in r.rows[:max_rows]:
        out.append(" ".join(show_value(v).ljust(w) for v, w in zip(row, widths)).rstrip())
    if len(r.rows) > max_rows:
        out.append("Resultset is too large and has been truncated.")
    return out


def call_text(name, params, values):
    """the query of the Stored Procedure tab: {?= CALL p (3, 'Fig', 0)} (VB6), {?= CALL p } without parameters"""
    if not params:
        return f"{{?= CALL {name} }}"
    vals = values or {}
    if isinstance(vals, (list, tuple)):
        vals = {p[0].lower(): v for p, v in zip(params, vals)}
    else:
        vals = {(k if k.startswith("@") else "@" + k).lower(): v for k, v in vals.items()}
    out = []
    for pn, typ, default, _o in params:
        v = vals.get(pn.lower())
        t = (typ or "").lower()
        num = t.split("(")[0] in ("int", "smallint", "tinyint", "bigint", "bit", "real", "float", "money",
                                  "smallmoney", "decimal", "numeric")
        if v is None or v == "":
            out.append("0" if num else "''")
        elif num:
            out.append(str(v))
        else:
            out.append("'" + str(v).replace("'", "''") + "'")
    return f"{{?= CALL {name} ({', '.join(out)})}}"


_DECL_MAP = {"text": "varchar(8000)", "ntext": "nvarchar(4000)", "image": "varbinary(8000)"}


class Frame:
    def __init__(self, proc, level):
        self.proc, self.level = proc, level
        self.pc = 0
        self.table = f"#lbtsql_{level}"
        self.values = {}            # lower name -> value
        self.declared = set()
        self.rc = 0
        self.er = 0
        self.caller_exec = None     # the EXEC instruction of the caller that made this frame
        self.outputs = []           # [(callee column, caller variable)]
        self.seq = 0                # lb__seq of the frame row last read (the statements the frame ran)
        self.ret_var = None
        self.c = self.ret = None

    @property
    def all_vars(self):
        """[(name, type)]: parameters, then the variables"""
        return [(p[0], p[1]) for p in self.proc.params] + list(self.proc.vars)

    @property
    def line(self):
        code = self.proc.code
        return code[self.pc].line if self.pc < len(code) else 0


class Session:
    """one debugging session: a procedure (or a batch) stepped on one connection"""

    def __init__(self, executor, safe=True, max_rows=500, on_output=None):
        self.ex = executor
        self.safe = safe
        self.max_rows = max_rows
        self.on_output = on_output
        self.frames = []
        self.output = []
        self.state = "idle"         # idle | break | done | error
        self.breakpoints = {}       # proc name (lower) -> set of lines
        self.procs = {}             # proc name (lower) -> Proc (loaded texts)
        self.ret_value = None
        self.top_outputs = []
        self.ansi = None            # (ansi_nulls, quoted_identifier) of the session
        self.error = None
        self.batches = []           # the batches sent (the tests read them)
        self.kind = None            # "proc" | "batch"
        self.runtime = False        # 64d: the program's own call (VB6: "Runtime Mode", no output of its own)
        self.mode_name = "client"   # (the server mode is tsqlsdi.ServerSession)

    # ------------------------------------------------------------------ output
    def out(self, text):
        for line in str(text).split("\n"):
            self.output.append(line)
            if self.on_output:
                self.on_output(line)

    def _results(self, res, frame=None):
        """the results of a batch: rows to the output (not the frame's own), messages; -> the frame row or None"""
        frow = None
        for r in res:
            if r.kind == "rows":
                if r.cols and r.cols[0] == "lb__frame":
                    frow = dict(zip([c.lower() for c in r.cols], r.rows[0])) if r.rows else None
                    continue
                if r.cols and r.cols[0] == "lb__print":
                    for row in r.rows:
                        self.out(show_value(row[0]))
                    continue
                if not self.runtime:            # (64d, VB6's "Runtime Mode": the program reads the results)
                    for ln in rows_lines(r, self.max_rows):
                        self.out(ln)
            elif r.kind == "msg" and not self.runtime:
                self.out(msg_line(r))
        return frow

    def _batch(self, sql):
        self.batches.append(sql)
        return self.ex.batch(sql)

    def _errors(self, res):
        return [r for r in res if r.kind == "msg" and r.severity > 10]

    # ------------------------------------------------------------------ loading procedures
    def load(self, name):
        """the Proc of a stored procedure of the database (None: its text cannot be read)"""
        key = self.norm(name)
        if key in self.procs:
            return self.procs[key]
        n = key.replace("'", "''")
        res = self._batch("SELECT c.text, OBJECTPROPERTY(o.id, 'ExecIsAnsiNullsOn'), OBJECTPROPERTY(o.id, "
                          "'ExecIsQuotedIdentOn'), c.encrypted, o.id FROM sysobjects o, syscomments c WHERE c.id = o.id AND "
                          f"o.id = OBJECT_ID(N'{n}') AND o.type = 'P' ORDER BY c.number, c.colid")
        rows = next((r.rows for r in res if r.kind == "rows"), [])
        if not rows or any(r[3] for r in rows):
            self.procs[key] = None
            return None
        text = "".join(r[0] or "" for r in rows)
        try:
            pr = compile_proc(text, name=key)
        except ParseError as e:
            raise DebugError(f"{key}: {e} (line {e.line})")
        pr.ansi_nulls, pr.quoted_ident = bool(rows[0][1]), bool(rows[0][2])
        pr.procid = rows[0][4]
        self.procs[key] = pr
        return pr

    @staticmethod
    def norm(name):
        """a procedure's name without its owner / database and brackets"""
        parts = [p.strip("[]\"") for p in re.split(r"\.", name.strip())]
        n = parts[-1] if parts[-1] else (parts[-2] if len(parts) > 1 else "")
        return n.split(";")[0].lower()

    def dependencies(self, name):
        """the procedures a procedure calls (sysdepends, as VB6's debugger lists them in its combo box)"""
        out, todo, seen = [], [self.norm(name)], set()
        while todo:
            n = todo.pop(0)
            if n in seen:
                continue
            seen.add(n)
            res = self._batch("SELECT B.name FROM sysdepends A, sysobjects B WHERE A.id = OBJECT_ID(N'"
                              + n.replace("'", "''") + "') AND A.depid = B.id AND B.type = 'P'")
            for r in res:
                if r.kind == "rows":
                    for (d,) in r.rows:
                        d = d.lower()
                        if d not in seen and d not in out:
                            out.append(d)
                            todo.append(d)
        return out

    # ------------------------------------------------------------------ frames
    def _create_frame(self, proc):
        f = Frame(proc, len(self.frames) + 1)
        cols = []
        for name, typ in f.all_vars:
            cols.append(f"{q_ident(name)} {typ} NULL")
        cols += ["lb__rc int NULL", "lb__er int NULL", "lb__c int NULL", "lb__ret int NULL", "lb__seq int NULL"]
        sql = (f"IF OBJECT_ID('tempdb..{f.table}') IS NOT NULL DROP TABLE {f.table}\n"
               f"CREATE TABLE {f.table} ({', '.join(cols)})\n"
               f"INSERT {f.table} (lb__rc, lb__er, lb__c, lb__ret, lb__seq) VALUES (0, 0, 0, 0, 0)")
        errs = self._errors(self._batch(sql))
        if errs:
            raise DebugError(errs[0].text)
        for p in proc.params:
            f.declared.add(p[0].lower())
        return f

    def _declares(self, f, extra=""):
        names = []
        for name, typ in f.all_vars:
            names.append(f"{name} {_DECL_MAP.get(typ.lower(), typ)}")
        names += ["@lb__rc0 int", "@lb__er0 int", "@lb__c int", "@lb__ret int"]
        load = ", ".join([f"{n} = {q_ident(n)}" for n, _t in f.all_vars] +
                         ["@lb__rc0 = lb__rc", "@lb__er0 = lb__er", "@lb__c = lb__c", "@lb__ret = lb__ret"])
        return f"DECLARE {', '.join(names)}\nSELECT {load} FROM {f.table}\n"

    def _subst(self, f, sql):
        """@@ROWCOUNT / @@ERROR of the statement before, @@NESTLEVEL / @@PROCID of the frame"""
        toks = [t for t in tokenize(sql) if t.kind == "g" and t.low in ("@@rowcount", "@@error", "@@nestlevel", "@@procid")]
        out, last = [], 0
        for t in toks:
            out.append(sql[last:t.start])
            out.append({"@@rowcount": "@lb__rc0", "@@error": "@lb__er0", "@@nestlevel": str(f.level),
                        "@@procid": f"OBJECT_ID(N'{f.proc.name}')"}[t.low])
            last = t.end
        out.append(sql[last:])
        return "".join(out)

    def _wrapped(self, f, user_sql, keep_rc=False):
        """a statement of the frame as a batch: the variables loaded, the statement, the variables written back"""
        sets = [f"{q_ident(n)} = {n}" for n, _t in f.all_vars]
        sets += ["lb__c = @lb__c", "lb__ret = @lb__ret", "lb__seq = lb__seq + 1", "lb__er = @lb__er0"]
        if not keep_rc:
            sets.append("lb__rc = @lb__rc0")
        return (self._declares(f) + self._subst(f, user_sql) + "\n"
                "SELECT @lb__rc0 = @@ROWCOUNT, @lb__er0 = @@ERROR\n"
                f"UPDATE {f.table} SET {', '.join(sets)}\n"
                f"SELECT 'lb__frame' lb__frame, * FROM {f.table}")

    def _run_in(self, f, user_sql, keep_rc=False):
        """run a statement in the frame; -> True when the batch ran to its end"""
        self._ansi_for(f.proc)
        res = self._batch(self._wrapped(f, user_sql, keep_rc))
        frow = self._results(res, f)
        if frow is None and getattr(self.ex, "partial", False):
            # ADO gives no results after an error (Phase 64 part 2): the frame again - written by the batch when the
            # error did not abort it (its lb__seq one more)
            again = self._results(self._batch(f"SELECT 'lb__frame' lb__frame, * FROM {f.table}"), f)
            if again is not None and (again.get("lb__seq") or 0) > f.seq:
                frow = again
        if frow is None:                        # the batch was aborted by an error
            errs = self._errors(res)
            f.er = errs[0].number if errs else 0
            f.rc = 0
            return False
        self._take(f, frow)
        return True

    def _take(self, f, frow):
        for name, _t in f.all_vars:
            f.values[name.lower()] = frow.get(name.lstrip("@").lower())
        f.rc, f.er = frow.get("lb__rc") or 0, frow.get("lb__er") or 0
        f.c, f.ret = frow.get("lb__c"), frow.get("lb__ret")
        f.seq = frow.get("lb__seq") or 0

    def _ansi_for(self, proc):
        want = (proc.ansi_nulls, proc.quoted_ident)
        if self.ansi != want:
            self._batch(f"SET ANSI_NULLS {'ON' if want[0] else 'OFF'}")
            self._batch(f"SET QUOTED_IDENTIFIER {'ON' if want[1] else 'OFF'}")
            self.ansi = want

    def _refresh(self, f):
        res = self._batch(f"SELECT 'lb__frame' lb__frame, * FROM {f.table}")
        frow = self._results(res, f)
        if frow is not None:
            self._take(f, frow)

    # ------------------------------------------------------------------ starting
    def start_proc(self, name, values=None):
        """a stored procedure with the values of its parameters ({param: text} or [text ...] in order; missing ones:
        their defaults)"""
        pr = self.load(name)
        if pr is None:
            raise DebugError("We could not get the stored procedure text from SQL Server.")
        self.kind = "proc"
        if not self.runtime:
            self.out("Executing Query: " + call_text(pr.name, pr.params, values))
        self._begin()
        f = self._create_frame(pr)
        self.frames.append(f)
        vals = values or {}
        if isinstance(vals, (list, tuple)):
            vals = {p[0].lower(): v for p, v in zip(pr.params, vals)}
        else:
            vals = {k.lower() if k.startswith("@") else "@" + k.lower(): v for k, v in vals.items()}
        sets = []
        for pn, typ, default, out in pr.params:
            v = vals.get(pn.lower())
            if v is None or v == "":
                if default is None:
                    continue
                expr = default
            else:
                expr = literal(v, typ)
            sets.append(f"{q_ident(pn)} = {expr}")
        if sets:
            errs = self._errors(self._batch(f"UPDATE {f.table} SET {', '.join(sets)}"))
            if errs:
                raise DebugError(errs[0].text)
        self._refresh(f)
        self._settle()
        return self

    def start_batch(self, text):
        """a batch of T-SQL (the Batch Query of VB6's debugger)"""
        try:
            pr = compile_proc(text, name="(batch)", is_batch=True)
        except ParseError as e:
            raise DebugError(f"{e} (line {e.line})")
        self.procs["(batch)"] = pr
        self.kind = "batch"
        self._begin()
        self.frames.append(self._create_frame(pr))
        self._settle()
        return self

    def _begin(self):
        self.state = "break"
        if self.safe:
            self._batch("SET IMPLICIT_TRANSACTIONS ON")

    # ------------------------------------------------------------------ where it is
    @property
    def current(self):
        """(procedure name, line) of the statement that runs next"""
        if not self.frames:
            return None, 0
        f = self.frames[-1]
        return f.proc.name, f.line

    def call_stack(self):
        return [(f.proc.name, f.line) for f in reversed(self.frames)]

    def locals(self, level=None):
        """[(name, type, value)] of the top frame (or of a level): its parameters, then its declared variables"""
        if not self.frames:
            return []
        f = self.frames[-1] if level is None else self.frames[level - 1]
        out = []
        # (VB6 / SQL Server's SDI: the parameters in order, then the variables in the reverse order of their DECLAREs)
        for name, typ in [(p[0], p[1]) for p in f.proc.params] + list(reversed(f.proc.vars)):
            if name.lower() in f.declared:
                out.append((name, typ, f.values.get(name.lower())))
        return out

    # ------------------------------------------------------------------ the commands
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

    def _go(self, mode, target=None):
        if self.state != "break":
            return self
        depth0 = len(self.frames)
        first = True
        try:
            while self.state == "break":
                f = self.frames[-1]
                ins = f.proc.code[f.pc]
                if not first:
                    if ins.line in self.breakpoints.get(f.proc.name, ()):
                        break
                    if mode == "into":
                        break
                    if mode == "over" and len(self.frames) <= depth0:
                        break
                    if mode == "cursor" and (f.proc.name, ins.line) == target:
                        break
                first = False
                self._exec(f, ins)
                if self.state == "break":
                    self._settle()
        except DebugError as e:
            self.state = "error"
            self.error = str(e)
            self.out(str(e))
        return self

    def stop(self):
        """Stop Debugging: the frames dropped, Safe Mode's transaction rolled back"""
        if self.state in ("break", "error"):
            self.out("Debugging session canceled.")
            self._finish(canceled=True)
        return self

    # ------------------------------------------------------------------ one instruction
    def _exec(self, f, ins):
        op = ins.op
        if op == "stmt":
            self._run_in(f, ins.sql)
            f.pc += 1
        elif op == "cond":
            ok = self._run_in(f, f"IF {ins.expr}\n\tSELECT @lb__c = 1\nELSE\n\tSELECT @lb__c = 0", keep_rc=True)
            f.pc = f.pc + 1 if ok and f.c == 1 else ins.target
        elif op in ("jmp", "goto"):
            f.pc = ins.target
        elif op == "print":
            if self.ex.messages:
                self._run_in(f, ins.sql)
            else:
                self._run_in(f, f"SELECT CONVERT(varchar(8000), {ins.expr}) AS lb__print")
            f.pc += 1
        elif op == "ret":
            ret = 0
            if ins.expr:
                if self._run_in(f, f"SELECT @lb__ret = {ins.expr}"):
                    ret = f.ret
            self._end_frame(f, ret if ret is not None else 0)
        elif op == "exec":
            callee = None
            n = ins.node
            if not self.norm(n.proc).startswith(("sp_", "xp_")) and n.proc.count(".") < 2:
                callee = self.load(n.proc)
            if callee is None:
                self._run_in(f, ins.sql)
                f.pc += 1
            else:
                self._push(f, ins, callee)
        else:
            f.pc += 1

    def _settle(self):
        """move on over what is not a statement (jumps, labels, DECLAREs) and over the ends of the procedures"""
        while self.state == "break":
            f = self.frames[-1]
            if f.pc >= len(f.proc.code):
                self._end_frame(f, 0)
                continue
            ins = f.proc.code[f.pc]
            if ins.stop:
                return
            if ins.op == "declare":
                for name, _t in ins.node.vars:
                    f.declared.add(name.lower())
                f.pc += 1
            elif ins.op == "jmp":
                f.pc = ins.target
            else:
                f.pc += 1

    def _push(self, caller, ins, proc):
        n = ins.node
        f = self._create_frame(proc)
        f.caller_exec = ins
        f.ret_var = n.ret
        byname = {a[0].lower(): a for a in n.args if a[0]}
        pos = [a for a in n.args if not a[0]]
        sets = []
        for k, (pn, typ, default, out) in enumerate(proc.params):
            a = byname.get(pn.lower()) or (pos[k] if k < len(pos) else None)
            value = a[1] if a is not None else None
            if value is None or value.strip().lower() == "default":
                if default is None:
                    continue
                value = default
            sets.append(f"{q_ident(pn)} = {value}")
            if a is not None and a[2] and a[1].strip().startswith("@"):
                f.outputs.append((pn, a[1].strip()))
        if sets:
            sql = self._declares(caller) + self._subst(caller, f"UPDATE {f.table} SET {', '.join(sets)}")
            errs = self._errors(self._batch(sql))
            if errs:
                self._batch(f"DROP TABLE {f.table}")
                raise DebugError(errs[0].text)
        self.frames.append(f)
        self._refresh(f)

    def _end_frame(self, f, ret):
        """the end of a procedure: its OUTPUT parameters and return status to the caller (or the end of the session)"""
        self._cleanup(f)
        if len(self.frames) == 1:
            self.ret_value = ret
            self.top_outputs = [(p[0], f.values.get(p[0].lower())) for p in f.proc.params if p[3]]
            self.frames.pop()
            self._finish()
            return
        caller = self.frames[-2]
        sets = [f"{q_ident(cv)} = (SELECT {q_ident(pn)} FROM {f.table})" for pn, cv in f.outputs
                if cv.lower() in {v[0].lower() for v in caller.all_vars}]
        if f.ret_var and f.ret_var.lower() in {v[0].lower() for v in caller.all_vars}:
            sets.append(f"{q_ident(f.ret_var)} = {int(ret)}")
        sets += [f"lb__rc = {int(f.rc or 0)}", "lb__er = 0"]
        self._batch(f"UPDATE {caller.table} SET {', '.join(sets)}\nDROP TABLE {f.table}")
        self.frames.pop()
        caller.pc += 1
        self._refresh(caller)

    def _cleanup(self, f):
        """what the procedure made that ends with it: its #tables and its cursors"""
        sql = []
        for t in sorted(f.proc.temp_tables):
            sql.append(f"IF OBJECT_ID('tempdb..{t}') IS NOT NULL DROP TABLE {t}")
        for c in sorted(f.proc.cursors):
            if c.startswith("@"):
                continue
            sql.append(f"IF CURSOR_STATUS('global', '{c}') >= -1 DEALLOCATE {c}")
        if sql:
            self._batch("\n".join(sql))

    def _finish(self, canceled=False):
        for f in reversed(self.frames):
            try:
                self._cleanup(f)
                self._batch(f"IF OBJECT_ID('tempdb..{f.table}') IS NOT NULL DROP TABLE {f.table}")
            except DebugError:
                pass
        if not canceled:
            try:
                self._batch("IF OBJECT_ID('tempdb..#lbtsql_1') IS NOT NULL DROP TABLE #lbtsql_1")
            except DebugError:
                pass
        self.frames = []
        if self.safe:
            try:
                self._batch("IF @@TRANCOUNT > 0 ROLLBACK TRAN")
                self._batch("SET IMPLICIT_TRANSACTIONS OFF")
            except DebugError:
                pass
        if not canceled and self.kind == "proc" and self.ret_value is not None and not self.runtime:
            self.out("")
            self.out(f"Return Value = {vb_str(self.ret_value)}")
        self.state = "done"

    # ------------------------------------------------------------------ values
    def set_local(self, name, text, level=None):
        """a variable changed in the Locals window"""
        f = self.frames[-1] if level is None else self.frames[level - 1]
        typ = next((t for n, t in f.all_vars if n.lower() == name.lower()), None)
        if typ is None:
            raise DebugError(f"{name} is not a variable of {f.proc.name}.")
        res = self._batch(f"UPDATE {f.table} SET {q_ident(name)} = {literal(text, typ)}")
        errs = self._errors(res)
        if errs:
            raise DebugError(errs[0].text)
        self._refresh(f)

    def global_value(self, name):
        """the value of @@NAME in the Global Variables window"""
        n = name.strip()
        if not re.match(r"^@@\w+$", n):
            raise DebugError("Invalid value or not debugging")
        f = self.frames[-1] if self.frames else None
        low = n.lower()
        if f is not None and low in ("@@rowcount", "@@error", "@@nestlevel"):
            return {"@@rowcount": f.rc, "@@error": f.er, "@@nestlevel": f.level}[low]
        res = self._batch(f"SELECT {n}")
        errs = self._errors(res)
        if errs:
            raise DebugError(errs[0].text)
        rows = next((r.rows for r in res if r.kind == "rows"), [[None]])
        return rows[0][0] if rows else None

    def watch(self, expr):
        """the value of an expression in the top frame (Add Watch)"""
        if not self.frames:
            raise DebugError("Invalid value or not debugging")
        f = self.frames[-1]
        res = self._batch(self._declares(f) + self._subst(f, f"SELECT {expr}"))
        errs = self._errors(res)
        if errs:
            raise DebugError(errs[0].text)
        rows = [r for r in res if r.kind == "rows"]
        return rows[-1].rows[0][0] if rows and rows[-1].rows else None

    def temp_table_dump(self, name):
        """View > Temp Table Dump: the rows of a temporary table to the output"""
        n = name.strip()
        if not re.match(r"^#{1,2}[\w@$#]+$", n):
            raise DebugError("Invalid value or not debugging")
        self._results(self._batch(f"SELECT * FROM {n}"))

    def close(self):
        if self.state == "break":
            self.stop()
        try:
            self.ex.close()
        except Exception:
            pass
