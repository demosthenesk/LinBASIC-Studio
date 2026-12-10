"""The schema of a table for the Visual Database Tools (phase 32): its columns, keys, indexes, relationships, CHECK
constraints and triggers, read from the database and written back as the DDL of that database - SQL Server (as the
VDT of VB6 write it: VB-TESTS/DEV-32/scripts), Jet, SQLite, MySQL / MariaDB and PostgreSQL.

A change is a list of statements; the change script (File > Save Change Script) is their text with the header of
VB6. The database is reached through a callable run(sql) -> [[value]] (rows; dbinfo / a connection of the runtime)."""
import copy
import datetime
import re

DIALECTS = ("mssql", "jet", "sqlite", "mysql", "pg")
NAMES = {"mssql": "SQL Server", "jet": "Microsoft Jet", "sqlite": "SQLite", "mysql": "MySQL", "pg": "PostgreSQL"}


def dialect_of(connect):
    """the database of a connection string (None: one the designers do not know)"""
    s = (connect or "").lower().replace(" ", "")
    if "microsoft.jet" in s or "microsoft.ace" in s or "{microsoftaccessdriver" in s or s.endswith(".mdb") or ".mdb;" in s:
        return "jet"
    if any(k in s for k in ("sqloledb", "sqlncli", "msoledbsql", "driver={sqlserver", "sqlserver}", "freetds",
                            "odbcdriver17forsqlserver", "odbcdriver18forsqlserver")):
        return "mssql"
    if "sqlite" in s:
        return "sqlite"
    if "mysql" in s or "mariadb" in s:
        return "mysql"
    if "postgres" in s or "psqlodbc" in s or "pgsql" in s:
        return "pg"
    return None


# ---------------------------------------------------------------- the model
class Column:
    def __init__(self, name="", type="char", length=10, precision=0, scale=0, nullable=True, default="",
                 identity=False, seed=1, incr=1, rowguid=False, orig=None):
        self.name, self.type, self.length, self.precision, self.scale = name, type, length, precision, scale
        self.nullable, self.default, self.identity, self.seed, self.incr = nullable, default, identity, seed, incr
        self.rowguid = rowguid
        self.orig = orig                        # the name it has in the database (None: a new column)

    def key(self):
        return (self.type.lower(), self.length, self.precision, self.scale, self.nullable, self.identity,
                self.seed if self.identity else 0, self.incr if self.identity else 0, self.rowguid)

    def __repr__(self):
        return f"Column({self.name!r}, {self.type!r}, {self.length}, {self.precision}, {self.scale}, {self.nullable})"


class Index:
    """a primary key, a unique constraint or an index"""

    def __init__(self, name, columns, primary=False, unique=False, clustered=False, constraint=None, ignore_dup=False,
                 fill=0):
        self.name, self.columns = name, list(columns)     # [(column, desc)]
        self.primary, self.unique, self.clustered = primary, unique or primary, clustered
        self.constraint = primary if constraint is None else constraint   # a constraint (PK, UNIQUE) or an index
        self.ignore_dup, self.fill = ignore_dup, fill

    def key(self):
        return (self.name.lower(), tuple((c.lower(), d) for c, d in self.columns), self.primary, self.unique,
                self.clustered, self.constraint)


class ForeignKey:
    def __init__(self, name, columns, ref_table, ref_columns, check_existing=True, enforce=True, replication=True):
        self.name, self.columns, self.ref_table, self.ref_columns = name, list(columns), ref_table, list(ref_columns)
        self.check_existing, self.enforce, self.replication = check_existing, enforce, replication

    def key(self):
        return (self.name.lower(), tuple(c.lower() for c in self.columns), self.ref_table.lower(),
                tuple(c.lower() for c in self.ref_columns), self.enforce, self.replication)


class Check:
    def __init__(self, name, expr, check_existing=True, enforce=True, replication=True):
        self.name, self.expr = name, expr
        self.check_existing, self.enforce, self.replication = check_existing, enforce, replication

    def key(self):
        return (self.name.lower(), self.expr.strip(), self.enforce, self.replication)


class Table:
    def __init__(self, name, owner="", columns=(), indexes=(), fkeys=(), checks=(), triggers=(), new=False):
        self.name, self.owner = name, owner
        self.columns = list(columns)
        self.indexes = list(indexes)
        self.fkeys = list(fkeys)
        self.checks = list(checks)
        self.triggers = list(triggers)          # [(name, text)]
        self.new = new
        self.orig_name = None if new else name

    def column(self, name):
        return next((c for c in self.columns if c.name.lower() == (name or "").lower()), None)

    def primary(self):
        return next((i for i in self.indexes if i.primary), None)

    def key_columns(self):
        p = self.primary()
        return [c for c, _d in p.columns] if p else []

    def copy(self):
        return copy.deepcopy(self)


# ---------------------------------------------------------------- the types of each database
# name: (length, precision, scale, what can be changed: L length, P precision, S scale, its largest length)
TYPES = {
    "mssql": {"binary": (10, 0, 0, "L", 8000), "bit": (1, 1, 0, "", 0), "char": (10, 0, 0, "L", 8000),
              "datetime": (8, 0, 0, "", 0), "decimal": (9, 18, 0, "PS", 0), "float": (8, 53, 0, "", 0),
              "image": (16, 0, 0, "", 0), "int": (4, 10, 0, "", 0), "money": (8, 19, 4, "", 0),
              "nchar": (10, 0, 0, "L", 4000), "ntext": (16, 0, 0, "", 0), "numeric": (9, 18, 0, "PS", 0),
              "nvarchar": (50, 0, 0, "L", 4000), "real": (4, 24, 0, "", 0), "smalldatetime": (4, 0, 0, "", 0),
              "smallint": (2, 5, 0, "", 0), "smallmoney": (4, 10, 4, "", 0), "text": (16, 0, 0, "", 0),
              "timestamp": (8, 0, 0, "", 0), "tinyint": (1, 3, 0, "", 0), "uniqueidentifier": (16, 0, 0, "", 0),
              "varbinary": (50, 0, 0, "L", 8000), "varchar": (50, 0, 0, "L", 8000)},
    "jet": {"TEXT": (50, 0, 0, "L", 255), "MEMO": (0, 0, 0, "", 0), "BYTE": (1, 3, 0, "", 0),
            "SMALLINT": (2, 5, 0, "", 0), "INTEGER": (4, 10, 0, "", 0), "REAL": (4, 7, 0, "", 0),
            "FLOAT": (8, 15, 0, "", 0), "CURRENCY": (8, 19, 4, "", 0), "DECIMAL": (16, 18, 0, "PS", 0),
            "DATETIME": (8, 0, 0, "", 0), "BIT": (1, 1, 0, "", 0), "GUID": (16, 0, 0, "", 0),
            "BINARY": (50, 0, 0, "L", 255), "LONGBINARY": (0, 0, 0, "", 0)},
    "sqlite": {"INTEGER": (8, 19, 0, "", 0), "TEXT": (0, 0, 0, "", 0), "REAL": (8, 15, 0, "", 0),
               "NUMERIC": (8, 15, 0, "", 0), "BLOB": (0, 0, 0, "", 0), "VARCHAR": (50, 0, 0, "L", 1000000000),
               "CHAR": (10, 0, 0, "L", 1000000000), "DECIMAL": (9, 18, 0, "PS", 0), "BOOLEAN": (1, 1, 0, "", 0),
               "DATE": (8, 0, 0, "", 0), "DATETIME": (8, 0, 0, "", 0)},
    "mysql": {"int": (4, 10, 0, "", 0), "smallint": (2, 5, 0, "", 0), "tinyint": (1, 3, 0, "", 0),
              "bigint": (8, 19, 0, "", 0), "decimal": (9, 18, 0, "PS", 0), "float": (4, 7, 0, "", 0),
              "double": (8, 15, 0, "", 0), "char": (10, 0, 0, "L", 255), "varchar": (50, 0, 0, "L", 65535),
              "text": (0, 0, 0, "", 0), "mediumtext": (0, 0, 0, "", 0), "longtext": (0, 0, 0, "", 0),
              "date": (3, 0, 0, "", 0), "datetime": (8, 0, 0, "", 0), "timestamp": (4, 0, 0, "", 0),
              "time": (3, 0, 0, "", 0), "binary": (10, 0, 0, "L", 255), "varbinary": (50, 0, 0, "L", 65535),
              "blob": (0, 0, 0, "", 0), "longblob": (0, 0, 0, "", 0), "bit": (1, 1, 0, "", 0)},
    "pg": {"integer": (4, 10, 0, "", 0), "smallint": (2, 5, 0, "", 0), "bigint": (8, 19, 0, "", 0),
           "numeric": (9, 18, 0, "PS", 0), "real": (4, 7, 0, "", 0), "double precision": (8, 15, 0, "", 0),
           "char": (10, 0, 0, "L", 10485760), "varchar": (50, 0, 0, "L", 10485760), "text": (0, 0, 0, "", 0),
           "date": (4, 0, 0, "", 0), "timestamp": (8, 0, 0, "", 0), "time": (8, 0, 0, "", 0),
           "boolean": (1, 1, 0, "", 0), "bytea": (0, 0, 0, "", 0), "uuid": (16, 0, 0, "", 0),
           "money": (8, 19, 2, "", 0)},
}
NEW_COLUMN_TYPE = {"mssql": "char", "jet": "TEXT", "sqlite": "TEXT", "mysql": "char", "pg": "varchar"}
IDENTITY_TYPES = {"mssql": {"int", "smallint", "tinyint", "decimal", "numeric"}, "jet": {"INTEGER"},
                  "sqlite": {"INTEGER"}, "mysql": {"int", "smallint", "tinyint", "bigint"},
                  "pg": {"integer", "smallint", "bigint"}}
CHECKS = {"mssql": True, "jet": False, "sqlite": True, "mysql": True, "pg": True}
TRIGGERS = {"mssql": True, "jet": False, "sqlite": True, "mysql": True, "pg": True}
PROCEDURES = {"mssql": True, "jet": True, "sqlite": False, "mysql": True, "pg": True}


def type_info(dialect, tname):
    t = TYPES.get(dialect, {})
    for k, v in t.items():
        if k.lower() == (tname or "").lower():
            return k, v
    return tname, (0, 0, 0, "L" if dialect == "sqlite" else "", 0)


def set_type(col, dialect, tname):
    """a new Datatype in the grid: its Length, Precision and Scale (a length of the same kind is kept: VB6)"""
    name, (ln, pr, sc, flags, mx) = type_info(dialect, tname)
    old_flags = type_info(dialect, col.type)[1][3]
    col.type = name
    if not ("L" in flags and "L" in old_flags and 0 < col.length <= (mx or col.length)):
        col.length = ln
    col.precision, col.scale = pr, sc
    if col.identity and name not in IDENTITY_TYPES.get(dialect, ()):
        col.identity = False


def length_error(dialect, col):
    """the message of VB6 for a Length out of its range (None: it is right)"""
    _n, (_l, _p, _s, flags, mx) = type_info(dialect, col.type)
    if "L" in flags and mx and not 1 <= col.length <= mx:
        return f"The setting for Length must be from 1 to {mx}."
    return None


# ---------------------------------------------------------------- names
_PLAIN = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
RESERVED = {"select", "from", "where", "table", "order", "group", "by", "key", "index", "user", "default", "check",
            "primary", "foreign", "references", "constraint", "column", "values", "insert", "update", "delete",
            "create", "drop", "alter", "add", "and", "or", "not", "null", "as", "on", "in", "is", "to", "desc",
            "asc", "unique", "view", "procedure", "set", "into", "join", "union", "all", "distinct", "having",
            "between", "like", "case", "when", "then", "else", "end", "exists", "grant", "with", "trigger"}
# the reserved words of Transact-SQL (SQL Server 7): those names get [ ] (the others stay plain, as VB6 writes them)
RESERVED_TSQL = set("""add all alter and any as asc authorization avg backup begin between break browse bulk by cascade
case check checkpoint close clustered coalesce column commit committed compute confirm constraint contains
containstable continue controlrow convert count create cross current current_date current_time current_timestamp
current_user cursor database dbcc deallocate declare default delete deny desc disk distinct distributed double drop
dummy dump else end errlvl errorexit escape except exec execute exists exit fetch file fillfactor floppy for foreign
freetext freetexttable from full function goto grant group having holdlock identity identity_insert identitycol if
in index inner insert intersect into is isolation join key kill left level like lineno load max min mirrorexit
national nocheck nonclustered not null nullif of off offsets on once only open opendatasource openquery openrowset
option or order outer over percent perm permanent pipe plan precision prepare primary print privileges proc
procedure processexit public raiserror read readtext reconfigure references repeatable replication restore restrict
return revoke right rollback rowcount rowguidcol rule save schema select serializable session_user set setuser
shutdown some statistics sum system_user table tape temp temporary textsize then to top tran transaction trigger
truncate tsequal uncommitted union unique update updatetext use user values varying view waitfor when where while
with work writetext""".split())


def q(dialect, name):
    """a name as the SQL of a database has it: plain when it can be (VB6), else quoted"""
    plain = _PLAIN.match(name or "") and name.lower() not in (RESERVED_TSQL if dialect == "mssql" else RESERVED)
    if dialect == "pg" and name != name.lower():
        plain = False
    if plain:
        return name
    if dialect in ("mssql", "jet"):
        return "[" + name.replace("]", "]]") + "]"
    if dialect == "mysql":
        return "`" + name.replace("`", "``") + "`"
    return '"' + name.replace('"', '""') + '"'


def tq(dialect, table):
    """a table with its owner (SQL Server: dbo.Books)"""
    if dialect == "mssql":
        return f"{q(dialect, table.owner or 'dbo')}.{q(dialect, table.name)}"
    return q(dialect, table.name)


def tq_name(dialect, name, owner="dbo"):
    return f"{q(dialect, owner)}.{q(dialect, name)}" if dialect == "mssql" else q(dialect, name)


def sql_str(s):
    return "'" + (s or "").replace("'", "''") + "'"


# ---------------------------------------------------------------- the type of a column as DDL
def type_sql(dialect, col):
    name, (_l, _p, _s, flags, _m) = type_info(dialect, col.type)
    if "PS" in flags:
        return f"{name}({col.precision}, {col.scale})"
    if "L" in flags and (dialect != "sqlite" or col.length):
        return f"{name}({col.length})"
    return name


def default_sql(dialect, text):
    """the value of Default Value as the database wants it: SQL Server in brackets (VB6: (0))"""
    t = (text or "").strip()
    if not t:
        return ""
    if dialect == "mssql":
        return t if t.startswith("(") and t.endswith(")") and _balanced(t[1:-1]) else f"({t})"
    if dialect in ("sqlite", "mysql") and not (re.match(r"^[-+]?\d+(\.\d+)?$", t) or t.startswith("'") or
                                               t.startswith("(")):
        return f"({t})" if dialect == "sqlite" else t
    return t


def _balanced(s):
    d = 0
    for ch in s:
        d += ch == "("
        d -= ch == ")"
        if d < 0:
            return False
    return d == 0


def column_sql(dialect, table, col, inline_default=True, inline_pk=False, tmp_name=None):
    """a column of CREATE TABLE / ADD"""
    t = type_sql(dialect, col)
    parts = [q(dialect, col.name), t]
    if dialect == "mssql":
        parts.append("NULL" if col.nullable else "NOT NULL")
        if col.identity:
            parts.append(f"IDENTITY ({col.seed}, {col.incr})")
        if col.rowguid:
            parts.append("ROWGUIDCOL")
        if inline_default and col.default.strip():
            parts.append(f"CONSTRAINT {q(dialect, default_name(table, col))} DEFAULT {default_sql(dialect, col.default)}")
        return " ".join(parts)
    if dialect == "jet":
        if col.identity:
            parts[1] = f"COUNTER({col.seed}, {col.incr})"
        if not col.nullable:
            parts.append("NOT NULL")
        if inline_default and col.default.strip():
            parts.append(f"DEFAULT {col.default.strip()}")
        return " ".join(parts)
    if dialect == "sqlite":
        if col.identity:
            return f"{q(dialect, col.name)} INTEGER PRIMARY KEY AUTOINCREMENT"
        if not col.nullable:
            parts.append("NOT NULL")
        if inline_default and col.default.strip():
            parts.append(f"DEFAULT {default_sql(dialect, col.default)}")
        return " ".join(parts)
    if dialect == "mysql":
        parts.append("NULL" if col.nullable else "NOT NULL")
        if inline_default and col.default.strip():
            parts.append(f"DEFAULT {default_sql(dialect, col.default)}")
        if col.identity:
            parts.append("AUTO_INCREMENT")
            if inline_pk:
                parts.append("PRIMARY KEY")
        return " ".join(parts)
    # pg
    if col.identity:
        parts.append(f"GENERATED BY DEFAULT AS IDENTITY (START WITH {col.seed} INCREMENT BY {col.incr})")
    parts.append("NULL" if col.nullable else "NOT NULL")
    if inline_default and col.default.strip():
        parts.append(f"DEFAULT {default_sql(dialect, col.default)}")
    return " ".join(parts)


def default_name(table, col):
    return f"DF_{table.name}_{col.name}"


# ---------------------------------------------------------------- the statements of a change
class Change:
    """the statements of a change: [(table, statement)]; table None: the lines of the script around them"""

    def __init__(self, dialect):
        self.dialect = dialect
        self.blocks = []                        # [(table name, [statement])]

    def block(self, name):
        self.blocks.append((name, []))
        return self.blocks[-1][1]

    def statements(self):
        return [s for _n, b in self.blocks for s in b]

    def tables(self):
        return [n for n, b in self.blocks if b]

    def empty(self):
        return not self.statements()


def _cols_list(dialect, cols, sep=", "):
    return sep.join(q(dialect, c) for c in cols)


def _block_cols(dialect, cols, desc=None):
    """the columns of a key as VB6 writes them: (\\n\\tA,\\n\\tB\\n\\t)"""
    items = []
    for i, c in enumerate(cols):
        items.append(q(dialect, c) + (" DESC" if desc and desc[i] else ""))
    return "\t(\n\t" + ",\n\t".join(items) + "\n\t)"


def pk_sql(dialect, table, ix, new_table=False):
    cols = [c for c, _d in ix.columns]
    name = q(dialect, ix.name)
    if dialect == "mssql":
        kind = "PRIMARY KEY" if ix.primary else "UNIQUE"
        cl = "CLUSTERED" if ix.clustered else "NONCLUSTERED"
        return (f"ALTER TABLE {tq(dialect, table)} ADD CONSTRAINT\n\t{name} {kind} {cl} \n"
                f"{_block_cols(dialect, cols)} ON [PRIMARY]")
    kind = "PRIMARY KEY" if ix.primary else "UNIQUE"
    return f"ALTER TABLE {tq(dialect, table)} ADD CONSTRAINT {name} {kind} ({_cols_list(dialect, cols)})"


def index_sql(dialect, table, ix):
    cols = [c for c, _d in ix.columns]
    desc = [d for _c, d in ix.columns]
    u = "UNIQUE " if ix.unique else ""
    if dialect == "mssql":
        cl = "CLUSTERED" if ix.clustered else "NONCLUSTERED"
        return (f"CREATE {u}{cl} INDEX {q(dialect, ix.name)} ON {tq(dialect, table)}\n"
                f"{_block_cols(dialect, cols, desc)} ON [PRIMARY]")
    items = ", ".join(q(dialect, c) + (" DESC" if d else "") for c, d in ix.columns)
    return f"CREATE {u}INDEX {q(dialect, ix.name)} ON {tq(dialect, table)} ({items})"


def check_sql(dialect, table, ck, nocheck=False):
    expr = ck.expr.strip()
    if dialect == "mssql":
        w = " WITH NOCHECK" if nocheck or not ck.check_existing else ""
        nfr = " NOT FOR REPLICATION" if not ck.replication else ""
        return f"ALTER TABLE {tq(dialect, table)}{w} ADD CONSTRAINT\n\t{q(dialect, ck.name)} CHECK{nfr} ({expr})"
    return f"ALTER TABLE {tq(dialect, table)} ADD CONSTRAINT {q(dialect, ck.name)} CHECK ({expr})"


def fk_sql(dialect, table, fk, nocheck=False, owner="dbo"):
    if dialect == "mssql":
        w = " WITH NOCHECK" if nocheck or not fk.check_existing else ""
        nfr = " NOT FOR REPLICATION" if not fk.replication else ""
        return (f"ALTER TABLE {tq(dialect, table)}{w} ADD CONSTRAINT\n\t{q(dialect, fk.name)} FOREIGN KEY\n"
                f"{_block_cols(dialect, fk.columns)} REFERENCES {tq_name(dialect, fk.ref_table, owner)}\n"
                f"{_block_cols(dialect, fk.ref_columns)}{nfr}")
    return (f"ALTER TABLE {tq(dialect, table)} ADD CONSTRAINT {q(dialect, fk.name)} FOREIGN KEY "
            f"({_cols_list(dialect, fk.columns)}) REFERENCES {q(dialect, fk.ref_table)} "
            f"({_cols_list(dialect, fk.ref_columns)})")


def fk_disable_sql(dialect, table, fk):
    """Enable relationship for INSERT and UPDATE cleared (SQL Server: NOCHECK CONSTRAINT)"""
    if dialect == "mssql" and not fk.enforce:
        return f"ALTER TABLE {tq(dialect, table)} NOCHECK CONSTRAINT {q(dialect, fk.name)}"
    return None


def drop_constraint_sql(dialect, table, name, kind="constraint"):
    if dialect == "mssql":
        return f"ALTER TABLE {tq(dialect, table)}\n\tDROP CONSTRAINT {q(dialect, name)}"
    if dialect == "mysql":
        word = {"primary": "PRIMARY KEY", "fk": f"FOREIGN KEY {q(dialect, name)}", "unique": f"INDEX {q(dialect, name)}",
                "check": f"CHECK {q(dialect, name)}"}.get(kind, f"CONSTRAINT {q(dialect, name)}")
        return f"ALTER TABLE {tq(dialect, table)} DROP {word}"
    return f"ALTER TABLE {tq(dialect, table)} DROP CONSTRAINT {q(dialect, name)}"


def drop_index_sql(dialect, table, ix):
    if dialect == "mssql":
        return f"DROP INDEX {tq(dialect, table)}.{q(dialect, ix.name)}"
    if dialect in ("jet", "mysql"):
        return f"DROP INDEX {q(dialect, ix.name)} ON {tq(dialect, table)}"
    return f"DROP INDEX {q(dialect, ix.name)}"


def drop_table_sql(dialect, table):
    return f"DROP TABLE {tq(dialect, table)}"


def trigger_drop_sql(dialect, table, name):
    if dialect == "mssql":
        return f"DROP TRIGGER {tq_name(dialect, name, table.owner or 'dbo')}"
    if dialect == "pg":
        return f"DROP TRIGGER IF EXISTS {q(dialect, name)} ON {tq(dialect, table)}"
    return f"DROP TRIGGER IF EXISTS {q(dialect, name)}"


# ---------------------------------------------------------------- what changed
def _structural(old, new, dialect):
    """does the table have to be made again (Tmp_<table>)? a column changed, dropped or put among the others, or
    (SQLite) any constraint changed"""
    olds = [c for c in old.columns]
    kept = [c for c in new.columns if c.orig is not None]
    if len(kept) != len(olds):
        return True                             # a column dropped
    for a, b in zip(olds, kept):
        if b.orig.lower() != a.name.lower() or b.name != a.name or b.key() != a.key():
            return True                         # changed, renamed or moved
        if dialect in ("sqlite",) and (b.default or "").strip() != (a.default or "").strip():
            return True
    seen_new = False
    for c in new.columns:                       # new columns only at the end
        if c.orig is None:
            seen_new = True
        elif seen_new:
            return True
    if dialect == "sqlite":
        k = lambda t: ([i.key() for i in t.indexes if i.constraint], [f.key() for f in t.fkeys],
                       [c.key() for c in t.checks])
        if k(old) != k(new):
            return True
    if dialect == "jet":
        if any(c.orig is None and c.identity for c in new.columns):
            return False
    return False


def _by_name(items):
    return {i.name.lower(): i for i in items}


def table_change(dialect, old, new, inbound=(), owner="dbo"):
    """the statements that make table new of table old (None: a new table): Change.blocks of one table, as VB6
    writes them; inbound: [(table, ForeignKey)] of the other tables that point at it (dropped and made again when the
    table is made again)"""
    ch = Change(dialect)
    b = ch.block(new.name)
    if old is None:
        _create(dialect, new, b, owner)
        return ch
    if new.name != old.name and dialect != "sqlite":
        pass                                    # (a rename is made with the table made again)
    if _structural(old, new, dialect) or new.name != old.name:
        _rebuild(dialect, old, new, b, inbound, owner)
        return ch
    # in place: what is dropped first, then the columns, the defaults, keys, indexes, checks, relationships
    od, nd = {c.name.lower(): c for c in old.columns}, {c.name.lower(): c for c in new.columns}
    oi, ni = _by_name(old.indexes), _by_name(new.indexes)
    of, nf = _by_name(old.fkeys), _by_name(new.fkeys)
    oc, nc = _by_name(old.checks), _by_name(new.checks)
    for n, f in of.items():
        if n not in nf or nf[n].key() != f.key():
            b.append(drop_constraint_sql(dialect, old, f.name, "fk"))
    for n, c in oc.items():
        if n not in nc or nc[n].key() != c.key():
            b.append(drop_constraint_sql(dialect, old, c.name, "check"))
    for n, i in oi.items():
        if n not in ni or ni[n].key() != i.key():
            if i.constraint:
                b.append(drop_constraint_sql(dialect, old, i.name, "primary" if i.primary else "unique"))
            else:
                b.append(drop_index_sql(dialect, old, i))
    for n, c in od.items():                     # defaults changed or removed
        m = nd.get(n)
        if c.default.strip() and (m is None or m.default.strip() != c.default.strip()):
            b.extend(_drop_default(dialect, new, c))
    added = [c for c in new.columns if c.orig is None]
    if added:
        if dialect == "mssql":
            b.append(f"ALTER TABLE {tq(dialect, new)} ADD\n\t" +
                     ",\n\t".join(column_sql(dialect, new, c, inline_default=False) for c in added))
        else:
            for c in added:
                after = ""
                if dialect == "mysql":
                    i = new.columns.index(c)
                    after = f" AFTER {q(dialect, new.columns[i - 1].name)}" if i else " FIRST"
                word = "ADD" if dialect == "jet" else "ADD COLUMN"
                inline = dialect in ("jet", "sqlite", "mysql", "pg")
                b.append(f"ALTER TABLE {tq(dialect, new)} {word} {column_sql(dialect, new, c, inline_default=inline)}{after}")
    for c in new.columns:                       # defaults set
        o = od.get((c.orig or "").lower()) if c.orig else None
        if c.default.strip() and (o is None and dialect == "mssql" or o is not None and o.default.strip() != c.default.strip()):
            b.extend(_set_default(dialect, new, c))
    for n, i in ni.items():
        if n not in oi or oi[n].key() != i.key():
            b.append(pk_sql(dialect, new, i) if i.constraint else index_sql(dialect, new, i))
    for n, c in nc.items():
        if n not in oc or oc[n].key() != c.key():
            b.append(check_sql(dialect, new, c))
    for n, f in nf.items():
        if n not in of or of[n].key() != f.key():
            b.append(fk_sql(dialect, new, f, owner=owner))
            d = fk_disable_sql(dialect, new, f)
            if d:
                b.append(d)
    ot, nt = dict((n.lower(), (n, t)) for n, t in old.triggers), dict((n.lower(), (n, t)) for n, t in new.triggers)
    for n, (name, text) in ot.items():
        if n not in nt:
            b.append(trigger_drop_sql(dialect, new, name))
    return ch


def _drop_default(dialect, table, col):
    if dialect == "mssql":
        return [drop_constraint_sql(dialect, table, default_name(table, col) if not getattr(col, "default_name", "")
                                    else col.default_name)]
    if dialect == "jet":
        return [f"ALTER TABLE {tq(dialect, table)} ALTER COLUMN {q(dialect, col.name)} DROP DEFAULT"]
    return [f"ALTER TABLE {tq(dialect, table)} ALTER COLUMN {q(dialect, col.name)} DROP DEFAULT"]


def _set_default(dialect, table, col):
    if dialect == "mssql":
        return [f"ALTER TABLE {tq(dialect, table)} ADD CONSTRAINT\n\t{q(dialect, default_name(table, col))} DEFAULT "
                f"{default_sql(dialect, col.default)} FOR {q(dialect, col.name)}"]
    return [f"ALTER TABLE {tq(dialect, table)} ALTER COLUMN {q(dialect, col.name)} SET DEFAULT "
            f"{default_sql(dialect, col.default)}"]


def _create(dialect, t, b, owner):
    """CREATE TABLE (a new table): the columns, then its primary key (NONCLUSTERED: VB6), indexes, checks and
    relationships"""
    cols = t.columns
    pk = t.primary()
    if dialect == "mssql":
        b.append(f"CREATE TABLE {tq(dialect, t)}\n\t(\n \t" +
                 ",\n\t".join(column_sql(dialect, t, c, inline_default=False) for c in cols) + "\n\t) ON [PRIMARY]")
        for c in cols:
            if c.default.strip():
                b.extend(_set_default(dialect, t, c))
        rest = [i for i in t.indexes]
    elif dialect == "sqlite":
        lines = [column_sql(dialect, t, c) for c in cols]
        ident = any(c.identity for c in cols)
        lines += _inline_constraints(dialect, t, skip_pk=ident)
        b.append(f"CREATE TABLE {tq(dialect, t)} (\n\t" + ",\n\t".join(lines) + "\n)")
        rest = [i for i in t.indexes if not i.constraint]
    else:
        lines = [column_sql(dialect, t, c, inline_pk=False) for c in cols]
        if pk:
            lines.append(f"CONSTRAINT {q(dialect, pk.name)} PRIMARY KEY ({_cols_list(dialect, [c for c, _d in pk.columns])})")
        b.append(f"CREATE TABLE {tq(dialect, t)} (\n\t" + ",\n\t".join(lines) + "\n)")
        rest = [i for i in t.indexes if not i.primary]
    for i in rest:
        if dialect == "mssql" or dialect not in ("sqlite",):
            b.append(pk_sql(dialect, t, i) if i.constraint else index_sql(dialect, t, i))
        else:
            b.append(index_sql(dialect, t, i))
    if dialect != "sqlite":
        for c in t.checks:
            b.append(check_sql(dialect, t, c))
        for f in t.fkeys:
            b.append(fk_sql(dialect, t, f, owner=owner))
            d = fk_disable_sql(dialect, t, f)
            if d:
                b.append(d)
    for _n, text in t.triggers:
        b.append(text.strip())


def _inline_constraints(dialect, t, skip_pk=False):
    out = []
    for i in t.indexes:
        if i.constraint and not (i.primary and skip_pk):
            kind = "PRIMARY KEY" if i.primary else "UNIQUE"
            out.append(f"CONSTRAINT {q(dialect, i.name)} {kind} ({_cols_list(dialect, [c for c, _d in i.columns])})")
    for c in t.checks:
        out.append(f"CONSTRAINT {q(dialect, c.name)} CHECK ({c.expr.strip()})")
    for f in t.fkeys:
        out.append(f"CONSTRAINT {q(dialect, f.name)} FOREIGN KEY ({_cols_list(dialect, f.columns)}) REFERENCES "
                   f"{q(dialect, f.ref_table)} ({_cols_list(dialect, f.ref_columns)})")
    return out


def _copy_list(dialect, old, new):
    """the columns copied into the new table: (the new name, the expression of the old)"""
    out = []
    for c in new.columns:
        if c.orig is None:
            continue
        o = old.column(c.orig)
        if o is None:
            continue
        src = q(dialect, o.name)
        if o.type.lower() != c.type.lower():
            if dialect == "mssql":
                src = f"CONVERT({type_sql(dialect, c)}, {src})"
            elif dialect in ("pg", "mysql"):
                src = f"CAST({src} AS {type_sql(dialect, c) if dialect == 'pg' else _mysql_cast(c)})"
        out.append((c.name, src))
    return out


def _mysql_cast(c):
    t = c.type.lower()
    if t in ("int", "smallint", "tinyint", "bigint", "bit"):
        return "SIGNED"
    if t in ("decimal",):
        return f"DECIMAL({c.precision}, {c.scale})"
    if t in ("float", "double"):
        return "DOUBLE"
    if t in ("date", "datetime", "timestamp", "time"):
        return t.upper() if t != "timestamp" else "DATETIME"
    if t in ("binary", "varbinary", "blob", "longblob"):
        return "BINARY"
    return "CHAR"


def _rebuild(dialect, old, new, b, inbound, owner):
    """the table made again (VB6, DbDgm2): its defaults dropped, Tmp_<table> made, the rows copied, the old table
    dropped, the new one renamed, then its key, indexes, checks, relationships and triggers"""
    tmp = Table("Tmp_" + new.name, new.owner)
    tmp.columns = new.columns
    for t, f in inbound:                        # the relationships of other tables to it: dropped first
        b.append(drop_constraint_sql(dialect, t, f.name, "fk"))
    if dialect == "mssql":
        for c in old.columns:
            if c.default.strip():
                b.extend(_drop_default(dialect, old, c))
        b.append(f"CREATE TABLE {tq(dialect, tmp)}\n\t(\n \t" +
                 ",\n\t".join(column_sql(dialect, new, c) for c in new.columns) + "\n\t) ON [PRIMARY]")
    elif dialect == "sqlite":
        lines = [column_sql(dialect, new, c) for c in new.columns]
        lines += _inline_constraints(dialect, new, skip_pk=any(c.identity for c in new.columns))
        b.append(f"CREATE TABLE {tq(dialect, tmp)} (\n\t" + ",\n\t".join(lines) + "\n)")
    else:
        lines = [column_sql(dialect, new, c) for c in new.columns]
        pk = new.primary()
        if dialect == "mysql" and pk is not None:   # (MySQL: AUTO_INCREMENT needs its key in CREATE TABLE)
            lines.append(f"CONSTRAINT {q(dialect, pk.name)} PRIMARY KEY ({_cols_list(dialect, [c for c, _d in pk.columns])})")
        b.append(f"CREATE TABLE {tq(dialect, tmp)} (\n\t" + ",\n\t".join(lines) + "\n)")
    cp = _copy_list(dialect, old, new)
    ident = any(c.identity for c in new.columns)
    if cp:
        into = ", ".join(q(dialect, n) for n, _s in cp)
        sel = ", ".join(s for _n, s in cp)
        if dialect == "mssql":
            if ident:
                b.append(f"SET IDENTITY_INSERT {tq(dialect, tmp)} ON")
            b.append(f"IF EXISTS(SELECT * FROM {tq(dialect, old)})\n\t EXEC('INSERT INTO {tq(dialect, tmp)}({into})\n"
                     f"\t\tSELECT {sel.replace(chr(39), chr(39) * 2)} FROM {tq(dialect, old)} TABLOCKX')")
            if ident:
                b.append(f"SET IDENTITY_INSERT {tq(dialect, tmp)} OFF")
        else:
            b.append(f"INSERT INTO {tq(dialect, tmp)} ({into}) SELECT {sel} FROM {tq(dialect, old)}")
    b.append(drop_table_sql(dialect, old))
    if dialect == "mssql":
        b.append(f"EXECUTE sp_rename {sql_str(tq(dialect, tmp))}, {sql_str(new.name)}")
    elif dialect == "jet":                      # (Jet's SQL has no rename: the table is made once more)
        final = Table(new.name, new.owner)
        final.columns = new.columns
        b.append(f"CREATE TABLE {tq(dialect, final)} (\n\t" +
                 ",\n\t".join(column_sql(dialect, new, c) for c in new.columns) + "\n)")
        names = ", ".join(q(dialect, c.name) for c in new.columns)
        b.append(f"INSERT INTO {tq(dialect, final)} ({names}) SELECT {names} FROM {tq(dialect, tmp)}")
        b.append(drop_table_sql(dialect, tmp))
    elif dialect == "mysql":
        b.append(f"RENAME TABLE {tq(dialect, tmp)} TO {tq(dialect, new)}")
    else:
        b.append(f"ALTER TABLE {tq(dialect, tmp)} RENAME TO {q(dialect, new.name)}")
    if dialect == "pg" and ident:
        for c in new.columns:
            if c.identity:
                b.append(f"SELECT setval(pg_get_serial_sequence({sql_str(q(dialect, new.name))}, "
                         f"{sql_str(c.name)}), COALESCE(MAX({q(dialect, c.name)}), 1)) FROM {tq(dialect, new)}")
    if dialect != "sqlite":
        for i in new.indexes:
            if i.constraint and not (dialect == "mysql" and i.primary):
                b.append(pk_sql(dialect, new, i))
    for i in new.indexes:
        if not i.constraint:
            b.append(index_sql(dialect, new, i))
    if dialect != "sqlite":
        for c in new.checks:
            b.append(check_sql(dialect, new, c, nocheck=dialect == "mssql"))
        for f in new.fkeys:
            b.append(fk_sql(dialect, new, f, nocheck=dialect == "mssql", owner=owner))
            d = fk_disable_sql(dialect, new, f)
            if d:
                b.append(d)
    for _n, text in new.triggers:
        b.append(trigger_text(dialect, new, text))
    for t, f in inbound:
        if dialect != "sqlite":
            b.append(fk_sql(dialect, t, f, nocheck=dialect == "mssql", owner=owner))


def trigger_text(dialect, table, text):
    """a trigger made again with its table: SQL Server puts the owner before the table (VB6: ON dbo.Books)"""
    text = text.strip()
    if dialect == "mssql":
        text = re.sub(r"(?is)^(\s*create\s+trigger\s+\S+\s+on\s+)((?:\[[^\]]+\]|[\w#@$]+)(?:\s*\.\s*(?:\[[^\]]+\]|[\w#@$]+))?)",
                      lambda m: m.group(1) + (tq(dialect, table) if "." not in m.group(2) else m.group(2)), text, count=1)
    return text


def drop_table_change(dialect, table, inbound=()):
    ch = Change(dialect)
    b = ch.block(table.name)
    for t, f in inbound:
        b.append(drop_constraint_sql(dialect, t, f.name, "fk"))
    b.append(drop_table_sql(dialect, table))
    return ch


def merge(dialect, changes):
    out = Change(dialect)
    for c in changes:
        out.blocks.extend(c.blocks)
    return out


# ---------------------------------------------------------------- the change script (File > Save Change Script)
def script_header(server="", database="", user="", app="", when=None):
    """the comment VB6 puts first (its lines end CR CR LF)"""
    when = when or datetime.datetime.now()
    stamp = long_date(when)
    lines = ["/*", f"   {stamp}", f"   User: {user}", f"   Server: {server}", f"   Database: {database}",
             f"   Application: {app}", "*/", ""]
    return "".join(ln + "\r\r\n" for ln in lines)


def long_date(when):
    """the long date and time of the locale, as Windows writes them (English: Thursday, December 10, 2026 2:08:31 PM)"""
    h = when.hour % 12 or 12
    return (f"{when.strftime('%A')}, {when.strftime('%B')} {when.day}, {when.year} "
            f"{h}:{when.minute:02d}:{when.second:02d} {'AM' if when.hour < 12 else 'PM'}")


def script_text(change, header=""):
    """the text of a change script: SQL Server as VB6 (BEGIN TRANSACTION, the statements each followed by GO,
    COMMIT); the others with ; at the end of each statement"""
    d = change.dialect
    out = [header]
    if d == "mssql":
        out.append("BEGIN TRANSACTION\nSET QUOTED_IDENTIFIER ON\nGO\nSET TRANSACTION ISOLATION LEVEL SERIALIZABLE\n"
                   "GO\nCOMMIT\n")
        for _n, b in change.blocks:
            if not b:
                continue
            out.append("BEGIN TRANSACTION\n")
            for s in b:
                out.append(s + "\nGO\n")
            out.append("COMMIT\n")
    else:
        begin = {"sqlite": "BEGIN TRANSACTION;", "mysql": "START TRANSACTION;", "pg": "BEGIN;", "jet": ""}[d]
        for _n, b in change.blocks:
            if not b:
                continue
            if begin:
                out.append(begin + "\n")
            for s in b:
                out.append(s + (";" if not s.rstrip().endswith(";") or d != "mysql" else "") + "\n")
            if begin:
                out.append("COMMIT;\n")
    body = "".join(out[1:]).replace("\r\n", "\n").replace("\n", "\r\n")
    return out[0] + body


def run_statements(change):
    """what is run, in order: [(sql, is a transaction statement)]"""
    d = change.dialect
    out = []
    if d == "mssql":
        out += [("SET QUOTED_IDENTIFIER ON", True)]
    for _n, b in change.blocks:
        if not b:
            continue
        if d in ("mssql", "sqlite", "pg"):
            out.append(("BEGIN TRANSACTION" if d != "pg" else "BEGIN", True))
        for s in b:
            out.append((s, False))
        if d in ("mssql", "sqlite", "pg"):
            out.append(("COMMIT", True))
    return out


# ---------------------------------------------------------------- reading a table from the database
def _v(x):
    return "" if x is None else str(x)


def _i(x, d=0):
    try:
        return int(float(x))
    except (TypeError, ValueError):
        return d


def _b(x):
    return str(x).strip().lower() in ("1", "-1", "true", "yes", "y")


def read_table(run, dialect, name):
    """a table of the database as a Table (run(sql) -> rows)"""
    return {"mssql": _read_mssql, "jet": _read_jet, "sqlite": _read_sqlite, "mysql": _read_mysql,
            "pg": _read_pg}[dialect](run, name)


MSSQL_QUERIES = {
    "columns": "SELECT c.name, t.name, c.length, c.xprec, c.xscale, c.isnullable, "
               "COLUMNPROPERTY(c.id, c.name, 'IsIdentity'), IDENT_SEED(o.name), IDENT_INCR(o.name), "
               "COLUMNPROPERTY(c.id, c.name, 'IsRowGuidCol'), d.name, m.text, u.name "
               "FROM syscolumns c JOIN sysobjects o ON o.id = c.id JOIN systypes t ON t.xusertype = c.xusertype "
               "JOIN sysusers u ON u.uid = o.uid LEFT JOIN sysobjects d ON d.id = c.cdefault "
               "LEFT JOIN syscomments m ON m.id = c.cdefault WHERE o.name = {t} AND o.xtype = 'U' ORDER BY c.colid",
    "indexes": "SELECT i.name, i.indid, i.status, {desc}, "
               "c.name, k.keyno, i.OrigFillFactor FROM sysindexes i JOIN sysindexkeys k ON k.id = i.id AND "
               "k.indid = i.indid JOIN syscolumns c ON c.id = k.id AND c.colid = k.colid "
               "WHERE i.id = OBJECT_ID({t}) AND i.indid BETWEEN 1 AND 254 AND (i.status & 64) = 0 "
               "ORDER BY i.name, k.keyno",
    "fkeys": "SELECT o.name, r.name, fc.name, rc.name, f.keyno, OBJECTPROPERTY(f.constid, 'CnstIsDisabled'), "
             "OBJECTPROPERTY(f.constid, 'CnstIsNotRepl') FROM sysforeignkeys f JOIN sysobjects o ON o.id = f.constid "
             "JOIN sysobjects r ON r.id = f.rkeyid JOIN syscolumns fc ON fc.id = f.fkeyid AND fc.colid = f.fkey "
             "JOIN syscolumns rc ON rc.id = f.rkeyid AND rc.colid = f.rkey WHERE f.fkeyid = OBJECT_ID({t}) "
             "ORDER BY o.name, f.keyno",
    "checks": "SELECT o.name, m.text, OBJECTPROPERTY(o.id, 'CnstIsDisabled'), OBJECTPROPERTY(o.id, 'CnstIsNotRepl') "
              "FROM sysobjects o JOIN syscomments m ON m.id = o.id WHERE o.parent_obj = OBJECT_ID({t}) AND "
              "o.xtype = 'C' ORDER BY o.name, m.colid",
    "triggers": "SELECT o.name, m.text FROM sysobjects o JOIN syscomments m ON m.id = o.id "
                "WHERE o.parent_obj = OBJECT_ID({t}) AND o.xtype = 'TR' ORDER BY o.name, m.colid",
}


def mssql_queries(name, version=8):
    """the catalog queries of SQL Server (7.0: no descending keys, no INDEXKEY_PROPERTY)"""
    desc = "INDEXKEY_PROPERTY(i.id, i.indid, k.keyno, 'IsDescending')" if version >= 8 else "0"
    return {k: v.format(t=sql_str(name), desc=desc) for k, v in MSSQL_QUERIES.items()}


def mssql_version(run):
    try:
        m = re.search(r"SQL Server\s+(?:\d{4}\s+)?\D*(\d+)\.", S_v(run("SELECT @@VERSION")[0][0]))
        return int(m.group(1)) if m else 8
    except Exception:                           # noqa: BLE001
        return 8


def S_v(x):
    return "" if x is None else str(x)


def _read_mssql(run, name):
    qs = mssql_queries(name, mssql_version(run))
    rows = run(qs["columns"])
    t = Table(name)
    for r in rows:
        tname = _v(r[1])
        ln = _i(r[2])
        if tname.lower() in ("nchar", "nvarchar"):
            ln //= 2
        c = Column(_v(r[0]), tname, ln, _i(r[3]), _i(r[4]), _b(r[5]), "", _b(r[6]), _i(r[7], 1), _i(r[8], 1),
                   _b(r[9]), orig=_v(r[0]))
        if tname.lower() in ("char", "varchar", "nchar", "nvarchar", "binary", "varbinary", "text", "ntext", "image",
                             "datetime", "smalldatetime", "timestamp", "uniqueidentifier"):
            c.precision = c.scale = 0
        if r[10]:
            c.default_name = _v(r[10])
            c.default = _v(r[11]).strip()
        t.columns.append(c)
        t.owner = _v(r[12]) or "dbo"
    ix = {}
    for r in run(qs["indexes"]):
        n = _v(r[0])
        st = _i(r[2])
        if n not in ix:
            primary = bool(st & 2048)
            unique_c = bool(st & 4096)
            ix[n] = Index(n, [], primary=primary, unique=bool(st & 2), clustered=_i(r[1]) == 1,
                          constraint=primary or unique_c, ignore_dup=bool(st & 1), fill=_i(r[6]))
        ix[n].columns.append((_v(r[4]), _b(r[3])))
    t.indexes = list(ix.values())
    fk = {}
    for r in run(qs["fkeys"]):
        n = _v(r[0])
        if n not in fk:
            fk[n] = ForeignKey(n, [], _v(r[1]), [], True, not _b(r[5]), not _b(r[6]))
        fk[n].columns.append(_v(r[2]))
        fk[n].ref_columns.append(_v(r[3]))
    t.fkeys = list(fk.values())
    ck = {}
    for r in run(qs["checks"]):
        n = _v(r[0])
        if n not in ck:
            ck[n] = Check(n, "", True, not _b(r[2]), not _b(r[3]))
        ck[n].expr += _v(r[1])
    t.checks = list(ck.values())
    tr = {}
    for r in run(qs["triggers"]):
        tr[_v(r[0])] = tr.get(_v(r[0]), "") + _v(r[1])
    t.triggers = list(tr.items())
    return t


JET_TYPES = {1: "BIT", 2: "BYTE", 3: "SMALLINT", 4: "INTEGER", 5: "CURRENCY", 6: "REAL", 7: "FLOAT", 8: "DATETIME",
             9: "BINARY", 10: "TEXT", 11: "LONGBINARY", 12: "MEMO", 15: "GUID", 20: "DECIMAL"}


def _read_jet(run, name):
    t = Table(name)
    rows = run("SELECT name, type, size, attrs, required, defval, misc FROM MSysLB_Fields WHERE tbl = "
               f"{sql_str(name)} ORDER BY ord")
    for r in rows:
        ty = JET_TYPES.get(_i(r[1]), "TEXT")
        info = TYPES["jet"].get(ty, (0, 0, 0, "", 0))
        c = Column(_v(r[0]), ty, _i(r[2]) if "L" in info[3] else info[0], info[1], info[2], not _b(r[4]),
                   _v(r[5]), bool(_i(r[3]) & 16), 1, 1, orig=_v(r[0]))
        if ty == "DECIMAL":
            m = _i(r[6])
            c.precision, c.scale = (m & 0xFF) or 18, (m >> 8) & 0xFF
        if c.identity:
            c.nullable = False
        t.columns.append(c)
    for r in run("SELECT name, fields, isprimary, isunique, isforeign FROM MSysLB_Indexes WHERE tbl = "
                 f"{sql_str(name)} ORDER BY ord"):
        if _b(r[4]):
            continue                            # (the index of a relationship)
        cols = [(f.lstrip("+-").strip(), f.strip().startswith("-")) for f in _v(r[1]).split(";") if f.strip()]
        t.indexes.append(Index(_v(r[0]), cols, primary=_b(r[2]), unique=_b(r[3]), constraint=_b(r[2])))
    for r in run("SELECT name, tbl, fields, attrs FROM MSysLB_Relations WHERE ftbl = " + sql_str(name)):
        pairs = [p.split("=", 1) for p in _v(r[2]).split(";") if "=" in p]
        t.fkeys.append(ForeignKey(_v(r[0]), [b for _a, b in pairs], _v(r[1]), [a for a, _b in pairs],
                                  True, not (_i(r[3]) & 2), True))
    return t


def _parse_decl(decl):
    m = re.match(r"^\s*([A-Za-z ]+?)\s*(?:\(\s*(\d+)\s*(?:,\s*(\d+)\s*)?\))?\s*$", decl or "")
    if not m:
        return (decl or "").strip(), 0, 0
    return m.group(1).strip(), _i(m.group(2)), _i(m.group(3))


def _read_sqlite(run, name):
    t = Table(name)
    sqltext = ""
    rows = run(f"SELECT sql FROM sqlite_master WHERE type = 'table' AND name = {sql_str(name)}")
    if rows:
        sqltext = _v(rows[0][0])
    autoinc = "autoincrement" in sqltext.lower()
    pkcols = []
    for r in run(f"SELECT name, type, \"notnull\", dflt_value, pk FROM pragma_table_info({sql_str(name)})"):
        tn, a, b = _parse_decl(_v(r[1]))
        ty, info = type_info("sqlite", tn or "TEXT")
        flags = info[3]
        if "PS" in flags:
            c = Column(_v(r[0]), ty, info[0], a or info[1], b, not _b(r[2]), _v(r[3]), orig=_v(r[0]))
        else:
            c = Column(_v(r[0]), ty, a if ("L" in flags or a) else info[0], info[1], info[2], not _b(r[2]), _v(r[3]),
                       orig=_v(r[0]))
        if _i(r[4]):
            pkcols.append((_i(r[4]), c.name))
            c.nullable = False if ty.upper() == "INTEGER" else c.nullable
        t.columns.append(c)
    pkcols = [n for _k, n in sorted(pkcols)]
    if len(pkcols) == 1 and autoinc:
        col = t.column(pkcols[0])
        if col and col.type.upper() == "INTEGER":
            col.identity = True
    names = _constraint_names(sqltext)
    if pkcols:
        t.indexes.append(Index(names.get("primary", f"PK_{name}"), [(c, False) for c in pkcols], primary=True))
    for r in run(f"SELECT name, \"unique\", origin FROM pragma_index_list({sql_str(name)})"):
        iname, origin = _v(r[0]), _v(r[2])
        if origin == "pk":
            continue
        cols = [(_v(x[0]), _b(x[1])) for x in run(f"SELECT name, \"desc\" FROM pragma_index_xinfo({sql_str(iname)}) "
                                                  "WHERE key = 1 ORDER BY seqno")]
        if origin == "u":
            un = names.get("unique:" + ",".join(c.lower() for c, _d in cols), f"UQ_{name}")
            t.indexes.append(Index(un, cols, unique=True, constraint=True))
        else:
            t.indexes.append(Index(iname, cols, unique=_b(r[1])))
    fk = {}
    for r in run(f"SELECT id, seq, \"table\", \"from\", \"to\" FROM pragma_foreign_key_list({sql_str(name)}) "
                 "ORDER BY id, seq"):
        k = _i(r[0])
        if k not in fk:
            fk[k] = ForeignKey("", [], _v(r[2]), [])
        fk[k].columns.append(_v(r[3]))
        fk[k].ref_columns.append(_v(r[4]))
    for f in fk.values():
        f.name = names.get("fk:" + ",".join(c.lower() for c in f.columns), f"FK_{name}_{f.ref_table}")
        if not f.ref_columns or not f.ref_columns[0]:
            f.ref_columns = list(f.columns)
    t.fkeys = list(fk.values())
    t.checks = [Check(n, e) for n, e in _sqlite_checks(sqltext)]
    for r in run(f"SELECT name, sql FROM sqlite_master WHERE type = 'trigger' AND tbl_name = {sql_str(name)} "
                 "ORDER BY name"):
        t.triggers.append((_v(r[0]), _v(r[1])))
    return t


def _split_top(body):
    """the parts of a CREATE TABLE's brackets at the top level"""
    parts, depth, cur, quote = [], 0, [], None
    for ch in body:
        if quote:
            cur.append(ch)
            if ch == quote:
                quote = None
            continue
        if ch in "'\"`[":
            quote = "]" if ch == "[" else ch
        elif ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        elif ch == "," and depth == 0:
            parts.append("".join(cur).strip())
            cur = []
            continue
        cur.append(ch)
    if "".join(cur).strip():
        parts.append("".join(cur).strip())
    return parts


def _table_body(sqltext):
    i = sqltext.find("(")
    j = sqltext.rfind(")")
    return sqltext[i + 1:j] if 0 <= i < j else ""


def _unq(n):
    n = n.strip()
    if len(n) >= 2 and n[0] in "\"`[" and n[-1] in "\"`]":
        return n[1:-1]
    return n


def _constraint_names(sqltext):
    """the names of the table constraints of SQLite (CONSTRAINT x PRIMARY KEY / UNIQUE / FOREIGN KEY)"""
    out = {}
    for p in _split_top(_table_body(sqltext)):
        m = re.match(r"(?is)^constraint\s+(\S+)\s+(primary\s+key|unique|foreign\s+key)\s*\(([^)]*)\)", p)
        if not m:
            continue
        name, kind, cols = _unq(m.group(1)), m.group(2).lower().split()[0], m.group(3)
        cl = ",".join(_unq(c).lower() for c in cols.split(","))
        out[{"primary": "primary", "unique": "unique:" + cl, "foreign": "fk:" + cl}[kind]] = name
    return out


def _sqlite_checks(sqltext):
    out = []
    n = 0
    for p in _split_top(_table_body(sqltext)):
        m = re.match(r"(?is)^(?:constraint\s+(\S+)\s+)?check\s*\((.*)\)\s*$", p)
        if m:
            n += 1
            out.append((_unq(m.group(1)) if m.group(1) else f"CK_{n}", m.group(2).strip()))
    return out


def _read_mysql(run, name):
    t = Table(name)
    for r in run("SELECT COLUMN_NAME, DATA_TYPE, CHARACTER_MAXIMUM_LENGTH, NUMERIC_PRECISION, NUMERIC_SCALE, "
                 "IS_NULLABLE, COLUMN_DEFAULT, EXTRA FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE() "
                 f"AND TABLE_NAME = {sql_str(name)} ORDER BY ORDINAL_POSITION"):
        ty, info = type_info("mysql", _v(r[1]))
        ln = _i(r[2]) if "L" in info[3] else info[0]
        c = Column(_v(r[0]), ty, ln, _i(r[3]) if "P" in info[3] else info[1], _i(r[4]) if "S" in info[3] else info[2],
                   _v(r[5]).upper() == "YES", _v(r[6]) if r[6] is not None else "",
                   "auto_increment" in _v(r[7]).lower(), orig=_v(r[0]))
        if c.default and c.type in ("char", "varchar", "text") and not c.default.startswith("'"):
            c.default = sql_str(c.default)
        t.columns.append(c)
    ix = {}
    for r in run("SELECT INDEX_NAME, NON_UNIQUE, COLUMN_NAME, COLLATION FROM INFORMATION_SCHEMA.STATISTICS "
                 f"WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = {sql_str(name)} ORDER BY INDEX_NAME, SEQ_IN_INDEX"):
        n = _v(r[0])
        if n not in ix:
            ix[n] = Index(n, [], primary=n == "PRIMARY", unique=not _b(r[1]), constraint=n == "PRIMARY")
        ix[n].columns.append((_v(r[2]), _v(r[3]) == "D"))
    fk = {}
    for r in run("SELECT CONSTRAINT_NAME, COLUMN_NAME, REFERENCED_TABLE_NAME, REFERENCED_COLUMN_NAME FROM "
                 "INFORMATION_SCHEMA.KEY_COLUMN_USAGE WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = "
                 f"{sql_str(name)} AND REFERENCED_TABLE_NAME IS NOT NULL ORDER BY CONSTRAINT_NAME, ORDINAL_POSITION"):
        n = _v(r[0])
        if n not in fk:
            fk[n] = ForeignKey(n, [], _v(r[2]), [])
        fk[n].columns.append(_v(r[1]))
        fk[n].ref_columns.append(_v(r[3]))
    t.fkeys = list(fk.values())
    fkidx = {n.lower() for n in fk}
    t.indexes = [i for i in ix.values() if i.name.lower() not in fkidx]
    pk = next((i for i in t.indexes if i.primary), None)
    if pk is not None:
        pk.name = f"PK_{name}"
    try:
        for r in run("SELECT c.CONSTRAINT_NAME, c.CHECK_CLAUSE FROM INFORMATION_SCHEMA.CHECK_CONSTRAINTS c JOIN "
                     "INFORMATION_SCHEMA.TABLE_CONSTRAINTS t ON t.CONSTRAINT_SCHEMA = c.CONSTRAINT_SCHEMA AND "
                     "t.CONSTRAINT_NAME = c.CONSTRAINT_NAME WHERE t.TABLE_SCHEMA = DATABASE() AND t.TABLE_NAME = "
                     f"{sql_str(name)} AND t.CONSTRAINT_TYPE = 'CHECK'"):
            t.checks.append(Check(_v(r[0]), _v(r[1])))
    except Exception:                           # (MySQL before 8.0.16: no CHECK_CONSTRAINTS)
        pass
    for r in run("SELECT TRIGGER_NAME, ACTION_TIMING, EVENT_MANIPULATION, ACTION_STATEMENT FROM "
                 "INFORMATION_SCHEMA.TRIGGERS WHERE EVENT_OBJECT_SCHEMA = DATABASE() AND EVENT_OBJECT_TABLE = "
                 f"{sql_str(name)} ORDER BY TRIGGER_NAME"):
        t.triggers.append((_v(r[0]), f"CREATE TRIGGER {q('mysql', _v(r[0]))} {_v(r[1])} {_v(r[2])} ON "
                                     f"{q('mysql', name)} FOR EACH ROW {_v(r[3])}"))
    for c in t.columns:
        if c.identity:
            c.seed = 1
    return t


PG_TYPES = {"character varying": "varchar", "character": "char", "timestamp without time zone": "timestamp",
            "time without time zone": "time", "double precision": "double precision"}


def _read_pg(run, name):
    t = Table(name)
    for r in run("SELECT column_name, data_type, character_maximum_length, numeric_precision, numeric_scale, "
                 "is_nullable, column_default, is_identity, identity_start, identity_increment FROM "
                 f"information_schema.columns WHERE table_schema = current_schema() AND table_name = {sql_str(name)} "
                 "ORDER BY ordinal_position"):
        ty, info = type_info("pg", PG_TYPES.get(_v(r[1]), _v(r[1])))
        c = Column(_v(r[0]), ty, _i(r[2]) if "L" in info[3] else info[0], _i(r[3]) if "P" in info[3] else info[1],
                   _i(r[4]) if "S" in info[3] else info[2], _v(r[5]).upper() == "YES", _v(r[6]),
                   _v(r[7]).upper() == "YES", _i(r[8], 1), _i(r[9], 1), orig=_v(r[0]))
        if c.default.startswith("nextval("):
            c.default, c.identity = "", True
        t.columns.append(c)
    for r in run("SELECT c.conname, c.contype, pg_get_constraintdef(c.oid), "
                 "(SELECT string_agg(a.attname, ',' ORDER BY k.n) FROM unnest(c.conkey) WITH ORDINALITY k(a, n) "
                 "JOIN pg_attribute a ON a.attrelid = c.conrelid AND a.attnum = k.a), "
                 "(SELECT relname FROM pg_class WHERE oid = c.confrelid), "
                 "(SELECT string_agg(a.attname, ',' ORDER BY k.n) FROM unnest(c.confkey) WITH ORDINALITY k(a, n) "
                 "JOIN pg_attribute a ON a.attrelid = c.confrelid AND a.attnum = k.a) "
                 f"FROM pg_constraint c WHERE c.conrelid = {sql_str(name)}::regclass ORDER BY c.conname"):
        n, k = _v(r[0]), _v(r[1])
        cols = [x for x in _v(r[3]).split(",") if x]
        if k in ("p", "u"):
            t.indexes.append(Index(n, [(c, False) for c in cols], primary=k == "p", unique=True, constraint=True))
        elif k == "f":
            t.fkeys.append(ForeignKey(n, cols, _v(r[4]), [x for x in _v(r[5]).split(",") if x]))
        elif k == "c":
            e = _v(r[2])
            e = e[len("CHECK "):] if e.upper().startswith("CHECK ") else e
            t.checks.append(Check(n, e[1:-1] if e.startswith("(") and e.endswith(")") else e))
    cons = {i.name.lower() for i in t.indexes}
    for r in run("SELECT indexname, indexdef FROM pg_indexes WHERE schemaname = current_schema() AND tablename = "
                 f"{sql_str(name)} ORDER BY indexname"):
        if _v(r[0]).lower() in cons:
            continue
        m = re.search(r"\((.*)\)\s*$", _v(r[1]))
        cols = []
        for part in (m.group(1).split(",") if m else []):
            bits = part.strip().split()
            cols.append((_unq(bits[0]), len(bits) > 1 and bits[1].upper() == "DESC"))
        t.indexes.append(Index(_v(r[0]), cols, unique=" UNIQUE " in _v(r[1]).upper()))
    for r in run("SELECT tgname, pg_get_triggerdef(oid) FROM pg_trigger WHERE tgrelid = "
                 f"{sql_str(name)}::regclass AND NOT tgisinternal ORDER BY tgname"):
        t.triggers.append((_v(r[0]), _v(r[1])))
    return t


def inbound_keys(run, dialect, name, tables):
    """the relationships of the other tables to table name: [(Table, ForeignKey)]"""
    out = []
    for other in tables:
        if other.lower() == name.lower():
            continue
        try:
            t = read_table(run, dialect, other)
        except Exception:
            continue
        for f in t.fkeys:
            if f.ref_table.lower() == name.lower():
                out.append((t, f))
    return out


# ---------------------------------------------------------------- the stored procedures and triggers (32d)
SP_TEMPLATE = {
    "mssql": "Create Procedure {name}\n/*\n\t(\n\t\t@parameter1 datatype = default value,\n\t\t@parameter2 datatype "
             "OUTPUT\n\t)\n*/\nAs\n\t/* set nocount on */\n\treturn",
    "mysql": "CREATE PROCEDURE {name} (\n\t/* IN parameter1 datatype, OUT parameter2 datatype */\n)\nBEGIN\n"
             "\t/* ... */\nEND",
    "pg": "CREATE FUNCTION {name} (\n\t/* parameter1 datatype */\n) RETURNS void AS $$\nBEGIN\n\t/* ... */\nEND;\n"
          "$$ LANGUAGE plpgsql",
    "jet": "PARAMETERS /* parameter1 datatype */;\nSELECT *\nFROM table1",
}
TRIGGER_TEMPLATE = {
    "mssql": "Create Trigger {name}\nOn {table}\nFor /* Insert, Update, Delete */\nAs\n\t/* If Update (column_name) "
             "...*/",
    "sqlite": "CREATE TRIGGER {name}\nAFTER INSERT ON {table}\nFOR EACH ROW\nBEGIN\n\t/* ... */\nEND",
    "mysql": "CREATE TRIGGER {name}\nAFTER INSERT ON {table}\nFOR EACH ROW\nBEGIN\n\t/* ... */\nEND",
    "pg": "CREATE TRIGGER {name}\nAFTER INSERT ON {table}\nFOR EACH ROW EXECUTE PROCEDURE function_name()",
}


def sp_template(dialect, name):
    return SP_TEMPLATE[dialect].format(name=name)


def trigger_template(dialect, name, table, owner="dbo"):
    t = tq_name(dialect, table, owner) if dialect == "mssql" else q(dialect, table)
    return TRIGGER_TEMPLATE[dialect].format(name=name, table=t)


def as_alter(text):
    """Design of a procedure or a trigger of SQL Server: its CREATE becomes Alter (VB6: "Alter PROCEDURE ...")"""
    return re.sub(r"(?is)^(\s*(?:--[^\n]*\n\s*|/\*.*?\*/\s*)*)create\b", r"\1Alter", text, count=1)


def object_name(text):
    """the name in CREATE / ALTER PROCEDURE|FUNCTION|TRIGGER name"""
    m = re.search(r"(?is)\b(?:create|alter)\s+(?:or\s+replace\s+)?(?:procedure|proc|function|trigger)\s+"
                  r"((?:\[[^\]]+\]|\"[^\"]+\"|`[^`]+`|[\w$#@]+)(?:\.(?:\[[^\]]+\]|\"[^\"]+\"|`[^`]+`|[\w$#@]+))?)", text)
    if not m:
        return None
    return _unq(m.group(1).split(".")[-1])


def procedure_params(dialect, text):
    """the parameters of a procedure from its text: [(name, type, output)]"""
    out = []
    if dialect == "mssql":
        m = re.search(r"(?is)\b(?:procedure|proc)\s+[^\s(]+\s*(.*?)\bas\b", re.sub(r"(?s)/\*.*?\*/", " ", text))
        if m:
            for p in _split_top(m.group(1).strip().strip("()")):
                mm = re.match(r"(?is)^(@\w+)\s+([\w]+(?:\s*\([^)]*\))?)(.*)$", p.strip())
                if mm:
                    out.append((mm.group(1), mm.group(2), bool(re.search(r"(?i)\bout(put)?\b", mm.group(3)))))
    elif dialect in ("mysql", "pg"):
        m = re.search(r"(?is)\b(?:procedure|function)\s+[^\s(]+\s*\((.*?)\)\s*(?:returns|begin|language|as|$)",
                      re.sub(r"(?s)/\*.*?\*/", " ", text))
        if m:
            for p in _split_top(m.group(1)):
                bits = p.split()
                if not bits:
                    continue
                mode = "IN"
                if bits[0].upper() in ("IN", "OUT", "INOUT"):
                    mode = bits.pop(0).upper()
                if len(bits) >= 2:
                    out.append((bits[0], " ".join(bits[1:]), mode != "IN"))
    elif dialect == "jet":
        m = re.match(r"(?is)^\s*parameters\s+(.*?);", re.sub(r"(?s)/\*.*?\*/", " ", text))
        if m:
            for p in _split_top(m.group(1)):
                bits = p.rsplit(None, 1)
                if len(bits) == 2:
                    out.append((_unq(bits[0]), bits[1], False))
    return out


def call_sql(dialect, name, params, values, owner="dbo"):
    """Run of a procedure with its parameters (the values as typed: literals)"""
    def lit(v):
        v = (v or "").strip()
        if v == "" or v.upper() == "NULL":
            return "NULL"
        if re.match(r"^[-+]?\d+(\.\d+)?$", v) or v.startswith("'"):
            return v
        return sql_str(v)
    if dialect == "mssql":
        args = ", ".join(f"{p[0]} = {lit(v)}" + (" OUTPUT" if p[2] else "") for p, v in zip(params, values)
                         if not p[2])
        return f"EXEC {tq_name(dialect, name, owner)}" + (f" {args}" if args else "")
    vals = ", ".join(lit(v) for p, v in zip(params, values))
    if dialect == "mysql":
        return f"CALL {q(dialect, name)}({vals})"
    if dialect == "pg":
        return f"SELECT * FROM {q(dialect, name)}({vals})"
    return f"EXECUTE {q(dialect, name)} {vals}".rstrip()
