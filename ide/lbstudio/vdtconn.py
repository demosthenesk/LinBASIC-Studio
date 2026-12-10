"""The connection of the Visual Database Tools (phase 32): an ADODB.Connection of the runtime (lbdbinfo -server, as
the programs reach the database), kept open while a designer is - so a change script runs in one transaction."""
from . import rtobj
from . import dbschema as S


class DbError(Exception):
    pass


class Connection:
    def __init__(self, connect, base_dir=None):
        from .dsrdesign import design_cs
        self.connect = design_cs(connect or "", base_dir) if base_dir else (connect or "")
        self.dialect = S.dialect_of(self.connect)
        self.srv = None
        self.cn = None

    def open(self):
        if self.cn is not None:
            return self
        try:
            self.srv = rtobj.Server()
            self.cn = self.srv.create("ADODB.Connection")
            self.cn.call("Open", self.connect)
        except (rtobj.RtError, OSError) as e:
            self.close()
            raise DbError(str(e))
        return self

    def close(self):
        try:
            if self.cn is not None:
                self.cn.call("Close")
        except Exception:
            pass
        self.cn = None
        if self.srv is not None:
            try:
                self.srv.close()
            except Exception:
                pass
        self.srv = None

    def run(self, sql):
        """the rows of a statement"""
        self.open()
        try:
            rs = self.cn.call("Execute", sql)
        except rtobj.RtError as e:
            raise DbError(e.description)
        rows = []
        try:
            if rs is None or not rs.get("State"):
                return rows
            flds = rs.get("Fields")
            n = flds.get("Count")
            items = [flds.call("Item", i) for i in range(n)]
            while not rs.get("EOF"):
                rows.append([None if v is rtobj.EMPTY else v for v in (f.get("Value") for f in items)])
                rs.call("MoveNext")
            rs.call("Close")
        except rtobj.RtError as e:
            raise DbError(e.description)
        return rows

    def execute(self, sql):
        self.open()
        try:
            self.cn.call("Execute", sql)
        except rtobj.RtError as e:
            raise DbError(e.description)

    def run_change(self, change):
        """the statements of a change: each table's in one transaction of the connection (ADO BeginTrans /
        CommitTrans; Jet's DDL without one); an error: RollbackTrans and DbError"""
        self.open()
        if self.dialect == "mssql":
            self.execute("SET QUOTED_IDENTIFIER ON")
        for _name, block in change.blocks:
            if not block:
                continue
            tx = self.dialect != "jet"
            try:
                if tx:
                    self.cn.call("BeginTrans")
                for sql in block:
                    self.cn.call("Execute", sql)
                if tx:
                    self.cn.call("CommitTrans")
            except rtobj.RtError as e:
                if tx:
                    try:
                        self.cn.call("RollbackTrans")
                    except rtobj.RtError:
                        pass
                raise DbError(e.description)

    def table(self, name):
        try:
            return S.read_table(self.run, self.dialect, name)
        except DbError:
            raise
        except Exception as e:                  # (a catalog the database does not have)
            raise DbError(str(e))

    def table_names(self):
        from . import dbinfo
        try:
            return sorted([n for k, n in dbinfo.ado_objects(self.connect) if k == "T"], key=str.lower)
        except dbinfo.AdoError:
            return []
