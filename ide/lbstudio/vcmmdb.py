# LinBASIC Studio - writing VB6's VCM.MDB (Phase 68)
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""The Visual Component Manager writing VB6's own repository, VCM.MDB (a Microsoft Repository 2.0 database on Jet 3),
as VB6's VCM writes it (VB-TESTS/DEV-68: the rows of every table before and after each action of VB6's VCM).

The rows are computed here and written by the runtime's Jet engine in C (lbdbinfo -jet-edit, runtime/db/jetedit.c):
every action is one transaction - the file is read whole, changed, written as a new file, read back and checked, and
only then put in the place of the old one; the file is held against Jet / VB6 meanwhile (Windows) and against the
programs of LinBASIC Studio (the .ldb of jetlock.c). Before the first write of a session the file is copied to the
backups folder. Writing happens only when Tools > Options enables it ("vcm_mdb_write"); otherwise VCM.MDB stays
read-only as before.

The Repository's model as VB6's VCM uses it:
  - an object: RTblVersions (IntID, its class, VerIntID = IntID + 1), named objects in RTblNamedObj. An IntID is the
    site (4 bytes) and a number of the site (4 bytes): every session that writes gets a new site (RTblSites: a number
    and a GUID) and numbers its objects 1, 3, 5 ...
  - folders: class VcmFolder (05000000c10f0000); the top folders hang from the root object VisualComponentManager98
    (relationship 010000001e000000), the others from their folder (Contains, 0100000022000000), the keywords from
    the folder VCMKeywords
  - an item: its class by its type (VcmVBModuleTemplate ...), RTblNamedObj, RTblSumInfo (ShortDesc, Author),
    VcmPublish; a type object of its own named as the type (05000000ce0f0000); its keywords (05000000c80f0000); its
    files (GenSurrogate + VcmComponentContainerFile, an ordered relationship 0d00000057270000: two rows each, one
    with the previous file); a link (VcmComponentContainerDependency) between the item and its container
    (VcmComponentContainer: the cabinet of the files, MSZIP)
  - delete: the rows of the item and every relationship of it (VB6 leaves its type object, container, files and link
    in the file); a keyword no item uses any longer is deleted with it; Cut / Paste of an item: a copy, then the delete;
    Copy: the files without SourcePath / SourceFileName, RepublishedByAuthor "" (as VB6).
  - a COM component (part 2, VB-TESTS/DEV-68 b01..b06): the type library of its primary file in the Type Information
    Model (vcmtim.py), the item's GenSurrogate (the library's GUID) and GenNamedVersion (its version, when the file is
    registered), a VcmClassVersionPair for a registered file; Republish: the item's relationships to its library,
    files and link deleted, its container and link deleted, a new import and new files; Cut / Paste of a folder: a new
    folder with copies of its items (without the model), then the old folder deleted with its items."""
import datetime
import os
import struct
import subprocess
import tempfile
import uuid
import zlib

from . import vcmtim as TIM

ROOT = "1000000003000000"               # VisualComponentManager98: the top folders hang from it
ROOT_CLASS = "0100000002000000"
FOLDER = "05000000c10f0000"             # VcmFolder
KEYWORD = "05000000bf0f0000"
TYPEOBJ = "05000000c00f0000"            # the type of an item (a named object of each item)
CONTAINER = "0f00000065000000"          # VcmComponentContainer
FILE = "0d00000017270000"               # VcmComponentContainerFile (+ GenSurrogate)
LINK = "0d00000044270000"               # VcmComponentContainerDependency
R_TOP = "010000001e000000"
R_CONTAINS = "0100000022000000"
R_TYPE = "05000000ce0f0000"
R_KEYWORD = "05000000c80f0000"
R_FILE = "0d00000057270000"
R_LINK = "0100000038000000"
R_CONTLINK = "010000003b000000"
NONE8 = "ffffffffffffffff"
VE = 0x7FFFFFFF

# the class of an item by its type (VCM.MDB: the classes Vcm...; VcmVBProject, VcmVBModuleTemplate, VcmHTMLPage,
# VcmVidActiveServerPage seen with their items)
TYPE_CLASS = {
    "Active Document": "0d00000079270000",          # VcmDocumentLibrary
    "Active Server Page": "0d00000085270000",       # VcmVidActiveServerPage
    "ActiveX Control": "0d0000005f270000",          # (VB6's publish of an .ocx, DEV-68 b03)
    "COM Server Application": "0d00000053270000",   # VcmServerApplication
    "COM Server Library": "0d00000054270000",       # VcmServerLibrary
    "Design-Time Control": "0d00000084270000",      # VcmVidDesignTimeControl
    "Document/File": "0d00000021270000",            # VcmDocument
    "HTML Page": "0d0000006c270000",                # VcmHTMLPage
    "Java Class": "0d00000077270000",               # VcmJavaClass
    "Java Project": "0d00000076270000",             # VcmJavaProject
    "Java Source": "0d00000021270000",              # (a document)
    "Standard Binary": "0d0000006b270000",          # VcmApplication
    "VB ActiveX Designer Template": "0d00000021270000",   # (no class of its own in VCM.MDB: a document)
    "VB Class Template": "0d00000037270000",
    "VB Code Procedure Template": "0d00000038270000",
    "VB Control Set Template": "0d00000039270000",
    "VB Form Template": "0d0000003b270000",
    "VB MDI Form Template": "0d0000003a270000",
    "VB Menu Template": "0d0000003c270000",
    "VB Module Template": "0d0000003d270000",
    "VB Project": "0d0000001b270000",
    "VB Project Template": "0d0000003e270000",
    "VB Property Page Template": "0d0000003f270000",
    "VB Sample": "0d00000036270000",
    "VB User Control Template": "0d00000040270000",
    "VB User Document Template": "0d00000041270000",
    "Visual Model": "0d00000042270000",
}
DOCUMENT_CLASS = "0d00000021270000"


class MdbError(Exception):
    pass


def tool():
    from . import dbinfo
    return dbinfo.tool()


def ole_date(d=None):
    """the date (VB6's VCM keeps Date Published without the time) as an OLE date"""
    d = d or datetime.date.today()
    return float((datetime.date(d.year, d.month, d.day) - datetime.date(1899, 12, 30)).days)


# ---------------------------------------------------------------------------------------------------- cabinets
def _csum(data, seed=0):
    """the checksum of a CFDATA block (MS-CAB)"""
    c = seed
    n4 = len(data) // 4
    if n4:
        for (v,) in struct.iter_unpack("<I", data[:n4 * 4]):
            c ^= v
    ul = 0
    rest = data[n4 * 4:]
    if len(rest) == 3:
        ul = rest[0] << 16 | rest[1] << 8 | rest[2]
    elif len(rest) == 2:
        ul = rest[0] << 8 | rest[1]
    elif len(rest) == 1:
        ul = rest[0]
    return (c ^ ul) & 0xFFFFFFFF


def dos_datetime(t):
    lt = datetime.datetime.fromtimestamp(t)
    if lt.year < 1980:
        lt = datetime.datetime(1980, 1, 1)
    return ((lt.year - 1980) << 9 | lt.month << 5 | lt.day, lt.hour << 11 | lt.minute << 5 | lt.second // 2)


def cabinet(files, set_id=0x07D0):
    """a Microsoft cabinet (one folder, MSZIP) of [(name, bytes, mtime)] as VB6's VCM makes it (set 2000, the files
    with the archive attribute and 0x80)"""
    stream = b"".join(d for _, d, _ in files)
    blocks = []
    prev = b""
    for i in range(0, max(len(stream), 1), 32768):
        chunk = stream[i:i + 32768]
        if not chunk and stream:
            break
        co = zlib.compressobj(9, zlib.DEFLATED, -15, 9, zlib.Z_DEFAULT_STRATEGY, prev[-32768:]) if prev else \
            zlib.compressobj(9, zlib.DEFLATED, -15, 9)
        comp = b"CK" + co.compress(chunk) + co.flush(zlib.Z_FINISH)
        blocks.append((comp, len(chunk)))
        prev = chunk
    names = [n.encode("cp1252", "replace") + b"\0" for n, _, _ in files]
    hdr_len, folder_len = 36, 8
    files_len = sum(16 + len(n) for n in names)
    coff_files = hdr_len + folder_len
    coff_data = coff_files + files_len
    total = coff_data + sum(8 + len(c) for c, _ in blocks)
    out = bytearray()
    out += b"MSCF" + struct.pack("<IIIIIBBHHHHH", 0, total, 0, coff_files, 0, 3, 1, 1, len(files), 0, set_id, 0)
    out += struct.pack("<IHH", coff_data, len(blocks), 1)
    off = 0
    for (name, data, mtime), nb in zip(files, names):
        d, t = dos_datetime(mtime or 0)
        out += struct.pack("<IIHHHH", len(data), off, 0, d, t, 0xA0) + nb
        off += len(data)
    for comp, ulen in blocks:
        head = struct.pack("<HH", len(comp), ulen)
        out += struct.pack("<I", _csum(head, _csum(comp))) + head + comp
    return bytes(out)


# ---------------------------------------------------------------------------------------------------- the operations
# the kinds of the columns: b binary (an id, hex), l Long, i Integer, y Byte, d Date / Double, t text, x long binary
_STD = {"IntID": "b", "Z_BranchID_Z": "l", "Z_VS_Z": "l", "Z_VE_Z": "l"}
COLS = {
    "RTblNamedObj": dict(_STD, Name="t"),
    "RTblVersions": {"IntID": "b", "Z_BranchID_Z": "l", "Z_VS_Z": "l", "Z_PredBrID_Z": "l", "Z_PredVer_Z": "l",
                     "TypeID": "b", "VerIntID": "b", "Z_VState_Z": "i", "Z_PredFlags_Z": "i", "Z_SuccInc_Z": "i",
                     "Z_LClock_Z": "l"},
    "RTblRelships": {"OrgID": "b", "Z_OrgBrID_Z": "l", "Z_OrgVS_Z": "l", "Z_OrgVE_Z": "l", "Z_OrgLClock_Z": "l",
                     "DstID": "b", "Z_DstBrID_Z": "l", "Z_DstVS_Z": "l", "Z_DstVE_Z": "l", "Z_DstLClock_Z": "l",
                     "OrgTypeID": "b", "RelTypeID": "b", "DstTypeID": "b", "PrevDstID": "b", "DstName": "t",
                     "DstNameLong": "t", "Z_RelFlags_Z": "i"},
    "RTblSites": {"SiteID": "l", "SiteGuid": "b"},
    "RTblSumInfo": dict(_STD, Comments="t", ShortDesc="t", HelpContext="t", DescriptionContext="t",
                        OwnerInformation="t", Status="t", Author="t", Caption="t"),
    "VcmPublish": dict(_STD, DatePublished="d", DateLastRepublished="d", RepublishedByAuthor="t", UsageCount="l",
                       UserAnnotations="t", HasSourceCode="y", HasDocumentation="y", HasHelpFile="y",
                       HasSampleCode="y", StartupItem="t", SystemDependencies="t"),
    "GenSurrogate": dict(_STD, URL="t", SourceCreated="d", SourceLastChanged="d", RepositoryUpdated="d",
                         RepositoryUpdatedBy="t"),
    "VcmComponentContainerFile": dict(_STD, InstallationType="t", SourcePath="t", SourceFileName="t", TargetPath="t",
                                      TargetFileName="t"),
    "VcmComponentContainer": dict(_STD, Busy="y", Cabinet="x"),
    # the Type Information Model of a COM component (vcmtim.py) and the files of a registered library
    "GenNamedVersion": dict(_STD, MajorVersion="t", MinorVersion="t", Revision="t"),
    "VcmClassVersionPair": dict(_STD, ClassId="t", Version="t"),
    "CdeTypeLibrary": dict(_STD, TypeLibID="t", LocaleID="l", IsControl="y"),
    "CdeInterface": dict(_STD, IsDual="y", InterfaceID="t", IsAutomationCompatible="y", IsExtensible="y"),
    "CdeInterfaceSupport": dict(_STD, IsDefault="y", IsAlwaysSupported="y"),
    "CdeModelElement": dict(_STD, IsHidden="y", IsRestricted="y", IsExpert="y"),
    "CdeSourcedEvent": dict(_STD, IsDefault="y", EventModel="l", IsDefaultVTBL="y"),
    "DtmCollectionType": dict(_STD, LowerBound="l", UpperBound="l", IsSequenced="y", IsNamed="y"),
    "DtmFloat": dict(_STD, FloatPrecision="i"),
    "DtmNumeric": dict(_STD, NumericScale="i", NumericPrecision="i", IsSigned="y"),
    "DtmString": dict(_STD, IsVariable="y", Length="l", IsCaseSensitive="y", CharacterType="l"),
    "UmlAttribute": dict(_STD, InitialValue="t", TypeExpression="t", IsNullable="y", IsReadOnly="y", IsConstant="y",
                         AverageLength="l", MinimumLength="l", Offset="l", MemberCase="t", IsDefault="y",
                         IsBrowsable="y", IsDefaultCollElem="y", IsBindable="y", IsDisplayBind="y",
                         SupportsOnRequestEdit="y", IsDefaultBind="y", SupportsImmediateBind="y"),
    "UmlComponent": dict(_STD, InstallationDetails="t", ResourcesNeeded="t", IsLicensed="y", ClassID="t", ProgID="t"),
    "UmlMember": dict(_STD, IsTypeScope="y", Visibility="t", Direction="t", IsUIDefault="y", ExecutionPerformance="t",
                      ResourcesNeeded="t", ExecutionDetails="t", IsEventSource="y", IsReplaceable="y", MemberID="l"),
    "UmlOperation": dict(_STD, Concurrency="t", IsPolymorphic="y", IsQuery="y", IsAbstract="y", Body="t",
                         EntryIDString="t", EntryIDOrdinal="l", IsAccessor="y", AccessorKind="l", Signature="t",
                         IsVarArg="y", IsIdempotent="y", CallingConvention="l", VTBLOffset="l"),
    "UmlParameter": dict(_STD, DefaultValue="t", Kind="t", TypeExpression="t", IsOptional="y", IsReturnValue="y",
                         IsLocaleID="y"),
    "UmlType": dict(_STD, IsTemplate="y", Visibility="t", Multiplicity="t", Details="t", IsIndependentlyCreatable="y",
                    IsInterfaceSetOpen="y", IsAggregatable="y", ThreadingModel="l", TypeID="t"),
}
TEXT_MAX = {"Name": 200, "DstName": 200}


def _val(kind, v, col):
    if v is None:
        return "-"
    if kind in ("b", "x"):
        b = bytes.fromhex(v) if isinstance(v, str) else bytes(v)
        return "x" + b.hex()
    if kind == "l":
        return "x" + struct.pack("<I", int(v) & 0xFFFFFFFF).hex()
    if kind == "i":
        return "x" + struct.pack("<H", int(v) & 0xFFFF).hex()
    if kind == "y":
        return "x" + struct.pack("<B", int(v) & 0xFF).hex()
    if kind == "d":
        return "x" + struct.pack("<d", float(v)).hex()
    s = str(v)
    if len(s) > TEXT_MAX.get(col, 255) and col not in ("UserAnnotations", "Comments", "DstNameLong"):
        raise MdbError(f"'{s[:40]}...' is longer than {TEXT_MAX.get(col, 255)} characters.")
    return "t" + s.encode("utf-8").hex()


class Ops:
    """the lines of lbdbinfo -jet-edit"""

    def __init__(self):
        self.lines = []
        self._table = None

    def _t(self, table):
        if table != self._table:
            self.lines.append("T " + table)
            self._table = table

    def _cv(self, table, d):
        kinds = COLS[table]
        return " ".join(f"{k}={_val(kinds[k], v, k)}" for k, v in d.items())

    def insert(self, table, **d):
        self._t(table)
        self.lines.append("I " + self._cv(table, d))

    def update(self, table, where, count=None, **d):
        self._t(table)
        self.lines.append("U " + (f"#{count} " if count is not None else "") + self._cv(table, where) + " | " +
                          self._cv(table, d))

    def delete(self, table, count=None, **where):
        self._t(table)
        self.lines.append("D " + (f"#{count} " if count is not None else "") + self._cv(table, where))

    def text(self):
        return "\n".join(self.lines) + "\n"


def _h(b):
    return bytes(b).hex() if isinstance(b, (bytes, bytearray)) else b


class VcmMdb:
    """VB6's VCM.MDB, written one action (transaction) at a time"""

    def __init__(self, path, backup_dir=None, author=None):
        self.path = path
        self.backup_dir = backup_dir
        self.backed_up = None                   # the backup of this session (made before its first write)
        self.site = None                        # the site of this session (made with its first write)
        self.author = author
        self.today = None                       # (the tests: the day of Date Published)

    # ------------------------------------------------------------ reading
    def load(self):
        from .jetlite import JetFile, JetError
        try:
            db = JetFile(self.path)
        except (OSError, JetError) as e:
            raise MdbError(f"'{self.path}' is not a valid Repository Database!") from e
        if not db.has_table("VcmPublish") or not db.has_table("RTblRelships"):
            raise MdbError(f"'{os.path.basename(self.path)}' is not a valid Repository Database!")
        self.db = db
        self.names = {_h(r["IntID"]): r["Name"] for r in db.rows("RTblNamedObj")}
        self.types = {}
        self.maxid = {}
        for r in db.rows("RTblVersions"):
            i = _h(r["IntID"])
            self.types[i] = _h(r["TypeID"])
            for x in (r["IntID"], r["VerIntID"]):
                if x:
                    s, n = struct.unpack("<II", bytes(x))
                    self.maxid[s] = max(self.maxid.get(s, 0), n)
        self.rels = [{k: (_h(v) if isinstance(v, (bytes, bytearray)) else v) for k, v in r.items()}
                     for r in db.rows("RTblRelships")]
        self.sites = {r["SiteID"] & 0xFFFFFFFF: bytes(r["SiteGuid"]) for r in db.rows("RTblSites")}
        return self

    def row(self, table, oid):
        for r in self.db.rows(table):
            if _h(r.get("IntID")) == oid:
                return r
        return None

    def out(self, oid, rel):
        """the destinations of an object's relationships of a type (an ordered collection in its order)"""
        rows = [r for r in self.rels if r["OrgID"] == oid and r["RelTypeID"] == rel]
        chain = [r for r in rows if (r["Z_RelFlags_Z"] or 0) & 1]
        if chain:
            prev = {r["PrevDstID"]: r["DstID"] for r in chain}
            out, cur = [], prev.get(NONE8)
            while cur is not None and cur not in out:
                out.append(cur)
                cur = prev.get(cur)
            return out
        seen = []
        for r in rows:
            if r["DstID"] not in seen:
                seen.append(r["DstID"])
        return seen

    def parent_of(self, oid):
        for r in self.rels:
            if r["DstID"] == oid and r["RelTypeID"] in (R_CONTAINS, R_TOP) and r["Z_RelFlags_Z"] == 2:
                return r["OrgID"]
        return None

    def keyword_folder(self):
        return next((o for o, n in self.names.items() if n == "VCMKeywords"), None)

    def keyword_id(self, name):
        kf = self.keyword_folder()
        for d in self.out(kf, R_CONTAINS):
            if (self.names.get(d) or "").lower() == name.lower():
                return d
        return None

    # ------------------------------------------------------------ writing
    def _begin(self):
        self.load()
        self.ops = Ops()
        self._new_site = False
        if self.site is None or self.site not in self.sites:
            self.site = max(self.sites) + 1 if self.sites else 1
            self.ops.insert("RTblSites", SiteID=self.site, SiteGuid=uuid.uuid4().bytes_le)
            self.maxid[self.site] = 0
            self._new_site = True
        self.next = self.maxid.get(self.site, 0) + 1
        if self.next % 2 == 0:
            self.next += 1
        return self.ops

    def _new(self, cls):
        oid = struct.pack("<II", self.site, self.next).hex()
        ver = struct.pack("<II", self.site, self.next + 1).hex()
        self.next += 2
        self.ops.insert("RTblVersions", IntID=oid, Z_BranchID_Z=0, Z_VS_Z=0, Z_PredBrID_Z=0x80000000,
                        Z_PredVer_Z=0x80000000, TypeID=cls, VerIntID=ver, Z_VState_Z=0x80, Z_PredFlags_Z=0,
                        Z_SuccInc_Z=0, Z_LClock_Z=0)
        self.types[oid] = cls
        return oid

    def _named(self, cls, name):
        oid = self._new(cls)
        self.ops.insert("RTblNamedObj", IntID=oid, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE, Name=name)
        self.names[oid] = name
        return oid

    def _rel(self, org, rel, dst, name="", prev=None, order=False):
        d = dict(OrgID=org, Z_OrgBrID_Z=0, Z_OrgVS_Z=0, Z_OrgVE_Z=VE, Z_OrgLClock_Z=None, DstID=dst)
        if order:
            d.update(Z_DstBrID_Z=0xFFFFFFFF, Z_DstVS_Z=0xFFFFFFFF, Z_DstVE_Z=0xFFFFFFFF, Z_DstLClock_Z=None)
        else:
            d.update(Z_DstBrID_Z=0, Z_DstVS_Z=0, Z_DstVE_Z=0, Z_DstLClock_Z=0)
        d.update(OrgTypeID=self.types.get(org, ROOT_CLASS if org == ROOT else FOLDER), RelTypeID=rel,
                 DstTypeID=self.types.get(dst, ""), PrevDstID=(prev or NONE8) if order else None, DstName=name,
                 DstNameLong=None, Z_RelFlags_Z=1 if order else 2)
        self.ops.insert("RTblRelships", **d)
        self.rels.append({"OrgID": org, "RelTypeID": rel, "DstID": dst, "DstName": name,
                          "Z_RelFlags_Z": d["Z_RelFlags_Z"], "PrevDstID": d["PrevDstID"]})

    def _insert(self, table, oid, **d):
        self.ops.insert(table, IntID=oid, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE, **d)

    def _container_of(self, link):
        for r in self.rels:
            if r["DstID"] == link and r["RelTypeID"] == R_CONTLINK:
                return r["OrgID"]
        return None

    def _commit(self):
        t = tool()
        if t is None:
            raise MdbError("lbdbinfo is not built (runtime/db/build.sh): VCM.MDB cannot be written")
        if len(self.ops.lines) <= (2 if self._new_site else 0):     # (nothing to write but the site)
            if self._new_site:
                self.site = None
            return
        fd, ops = tempfile.mkstemp(prefix="lbvcm-", suffix=".ops")
        with os.fdopen(fd, "w", encoding="utf-8", newline="\n") as f:
            f.write(self.ops.text())
        args = [t, "-jet-edit", self.path, ops]
        backup = None
        if self.backed_up is None and self.backup_dir:
            os.makedirs(self.backup_dir, exist_ok=True)
            stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
            base = os.path.splitext(os.path.basename(self.path))[0]
            backup = os.path.join(self.backup_dir, f"{base}-{stamp}.MDB")
            n = 1
            while os.path.exists(backup):
                backup = os.path.join(self.backup_dir, f"{base}-{stamp}-{n}.MDB")
                n += 1
            args.append(backup)
        try:
            from . import paths
            nowin = paths.NO_WINDOW
        except Exception:                       # noqa: BLE001 - (the tests of the model, without the IDE)
            nowin = {}
        try:
            r = subprocess.run(args, capture_output=True, text=True, timeout=120, **nowin)
        except (OSError, subprocess.TimeoutExpired) as e:
            raise MdbError(f"VCM.MDB was not written: {e}") from e
        finally:
            if not os.environ.get("LBVCM_KEEP_OPS"):
                try:
                    os.remove(ops)
                except OSError:
                    pass
        if r.returncode != 0:
            msg = (r.stderr or r.stdout).strip()
            code, _, text = msg.partition(" ")
            if backup and os.path.exists(backup) and self.backed_up is None:
                self.backed_up = backup         # (made: the file itself was not changed)
            raise MdbError(text or msg or "VCM.MDB was not written")
        if backup:
            self.backed_up = backup

    # ------------------------------------------------------------ folders
    def new_folder(self, parent, name):
        """a folder in a folder (parent ROOT: under Local Database): its id"""
        self._begin()
        oid = self._named(FOLDER, name)
        self._rel(parent, R_TOP if parent == ROOT else R_CONTAINS, oid, name)
        self._commit()
        return oid

    def rename(self, oid, name):
        """a folder or an item: its name and the name of the relationships that name it"""
        self._begin()
        old = self.names.get(oid)
        self.ops.update("RTblNamedObj", {"IntID": oid}, 1, Name=name)
        for r in self.rels:
            if r["DstID"] == oid and r["DstName"] and r["DstName"] == old:
                self.ops.update("RTblRelships", {"OrgID": r["OrgID"], "RelTypeID": r["RelTypeID"], "DstID": oid,
                                                 "Z_RelFlags_Z": r["Z_RelFlags_Z"]}, None, DstName=name)
        self._commit()

    def _delete_object(self, oid, item=True):
        ops = self.ops
        for t in ("RTblNamedObj",) + (("RTblSumInfo", "VcmPublish", "GenSurrogate", "GenNamedVersion") if item else ()):
            if t in ("GenSurrogate", "GenNamedVersion") and self.row(t, oid) is None:
                continue
            ops.delete(t, None, IntID=oid)
        ops.delete("RTblVersions", 1, IntID=oid)
        gone_kw = []
        for r in self.rels:
            if r["OrgID"] == oid and r["RelTypeID"] == R_KEYWORD:
                kw = r["DstID"]
                if not any(x["DstID"] == kw and x["RelTypeID"] == R_KEYWORD and x["OrgID"] != oid
                           for x in self.rels) and kw not in gone_kw:
                    gone_kw.append(kw)
        ops.delete("RTblRelships", None, OrgID=oid)
        ops.delete("RTblRelships", None, DstID=oid)
        self.rels = [r for r in self.rels if r["OrgID"] != oid and r["DstID"] != oid]
        for kw in gone_kw:                      # (a keyword no other item has: deleted, as VB6's VCM)
            self._delete_keyword(kw)

    def _delete_keyword(self, kw):
        self.ops.delete("RTblNamedObj", 1, IntID=kw)
        self.ops.delete("RTblVersions", 1, IntID=kw)
        self.ops.delete("RTblRelships", None, DstID=kw)
        self.rels = [r for r in self.rels if r["DstID"] != kw]

    def _delete_tree(self, oid):
        for d in self.out(oid, R_CONTAINS):
            cls = self.types.get(d)
            if cls == FOLDER:
                self._delete_tree(d)
            elif cls is not None:
                self._delete_object(d)
        self._delete_object(oid, item=False)

    def delete_folder(self, oid):
        self._begin()
        self._delete_tree(oid)
        self._commit()

    def _copy_folder(self, oid, parent, mapping):
        name = self.names.get(oid) or ""
        new = self._named(FOLDER, name)
        self._rel(parent, R_TOP if parent == ROOT else R_CONTAINS, new, name)
        mapping[oid] = new
        kids = self.out(oid, R_CONTAINS)
        key = (lambda k: (self.names.get(k) or "").lower())
        for f in sorted((k for k in kids if self.types.get(k) == FOLDER), key=key):
            self._copy_folder(f, new, mapping)
        for i in sorted((k for k in kids if self.types.get(k) not in (FOLDER, None)), key=key):
            mapping[i] = self._copy(i, new, None)
        return new

    def move_folder(self, oid, parent):
        """Cut / Paste of a folder, as VB6's VCM (DEV-68 b06): a new folder in the folder, a copy of every item of it
        (by name; its subfolders first, decided) and the folder deleted with its items. {old id: new id}"""
        self._begin()
        mapping = {}
        self._copy_folder(oid, parent, mapping)
        self._delete_tree(oid)
        self._commit()
        return mapping

    # ------------------------------------------------------------ items
    def _keywords(self, item, keywords):
        kf = self.keyword_folder()
        for k in keywords:
            kid = self.keyword_id(k)
            if kid is None:
                kid = self._named(KEYWORD, k)
                self._rel(kf, R_CONTAINS, kid, k)
            self._rel(item, R_KEYWORD, kid, self.names.get(kid, k))

    def _files(self, item, files, cab):
        """the container (its cabinet), the files [(name, source path or None, install type, (class id, version)
        of a registered library or None)], the link"""
        cont = self._new(CONTAINER)
        self.ops.insert("VcmComponentContainer", IntID=cont, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE, Busy=0,
                        Cabinet=cab)
        prev = None
        for name, src, inst, *pair in files:
            fid = self._new(FILE)
            self.ops.insert("GenSurrogate", IntID=fid, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE, URL=name)
            self.ops.insert("VcmComponentContainerFile", IntID=fid, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE,
                            InstallationType=inst, SourcePath=src, SourceFileName=name if src is not None else None)
            if pair and pair[0]:                # a registered library: the class id and version of its type library
                po = self._new(TIM.PAIR)
                self._insert("VcmClassVersionPair", po, ClassId=pair[0][0], Version=pair[0][1])
                self._rel(fid, TIM.R_FILE_PAIR, po)
            self._rel(item, R_FILE, fid, "", prev, order=True)
            self._rel(item, R_FILE, fid, "")
            prev = fid
        link = self._new(LINK)
        self._rel(item, R_LINK, link)
        self._rel(cont, R_CONTLINK, link)

    def _com(self, type_, files, registered, src):
        """the type library of a COM component's primary file (or None) and the (class id, version) of each
        registered file that has a type library"""
        lib = None
        if type_ in TIM.COM_TYPES and files:
            lib = TIM.load_typelib(files[0][1])
        pairs = {}
        for i, (n, data, _) in enumerate(files):
            if n.lower() in registered:
                fl = lib if i == 0 and lib is not None else TIM.load_typelib(data)
                if fl is not None:
                    pairs[n] = (fl.guid, TIM.tlb_version(fl))
        return lib, pairs

    def _import(self, item, lib, files, src, pairs, had=None):
        """the type library imported (TIM, vcmtim.py) and the rows of the item VB6 writes with it: GenSurrogate (the
        library's GUID) and, when its file is registered, GenNamedVersion (the library's version)"""
        if lib is None:
            return
        primary = files[0][0]
        TIM.TimWriter(self, lib, src.get(primary, primary)).run(item)
        had = had or {}
        if had.get("GenSurrogate") is None:
            self._insert("GenSurrogate", item, URL=lib.guid)
        elif had["GenSurrogate"].get("URL") != lib.guid:
            self.ops.update("GenSurrogate", {"IntID": item}, 1, URL=lib.guid)
        if primary in pairs:
            ver = dict(MajorVersion=str(lib.version[0]), MinorVersion=str(lib.version[1]))
            g = had.get("GenNamedVersion")
            if g is None:
                self._insert("GenNamedVersion", item, Revision=None, **ver)
            elif (g.get("MajorVersion"), g.get("MinorVersion")) != (ver["MajorVersion"], ver["MinorVersion"]):
                self.ops.update("GenNamedVersion", {"IntID": item}, 1, **ver)

    def publish(self, folder, name, type_, files, author="", description="", keywords=(), annotations="",
                has_source=False, has_doc=False, has_help=False, has_sample=False, registered=(), source_paths=None):
        """a new item in a folder; files [(name, bytes, mtime)] the primary first: its id. A COM component (ActiveX
        Control, COM Server Library / Application): its type library imported as VB6 imports it (vcmtim.py)"""
        if folder == ROOT:
            raise MdbError("Components cannot be published to the top of the repository: select a folder.")
        reg = {r.lower() for r in registered}
        src = source_paths or {}
        lib, pairs = self._com(type_, files, reg, src)
        self._begin()
        cls = TYPE_CLASS.get(type_, DOCUMENT_CLASS)
        item = self._named(cls, name)
        self._import(item, lib, files, src, pairs)
        tobj = self._named(TYPEOBJ, type_)
        self._rel(item, R_TYPE, tobj)
        self._rel(folder, R_CONTAINS, item, name)
        self._keywords(item, list(keywords))
        self._files(item, [(n, src.get(n, n), "Register" if n.lower() in reg else "", pairs.get(n))
                           for n, _, _ in files], cabinet(files))
        self.ops.insert("RTblSumInfo", IntID=item, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE, ShortDesc=description,
                        Author=author)
        self.ops.insert("VcmPublish", IntID=item, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE,
                        DatePublished=ole_date(self.today), UsageCount=0, UserAnnotations=annotations or None,
                        HasSourceCode=int(bool(has_source)),
                        HasDocumentation=int(bool(has_doc)), HasHelpFile=int(bool(has_help)),
                        HasSampleCode=int(bool(has_sample)))
        self._commit()
        return item

    def republish(self, item, name, type_, files, author="", description="", keywords=(), annotations="",
                  has_source=False, has_doc=False, has_help=False, has_sample=False, registered=(), source_paths=None):
        """Republish, as VB6's VCM (DEV-68 b05): the name stays; the item's relationships to its type library, files
        and link deleted, its old container and link deleted (the old files stay, without their relationships), a new
        import of the type library of a COM component, new files, Description, Date Last Republished and Republished
        by Author (the Author stays)"""
        reg = {r.lower() for r in registered}
        src = source_paths or {}
        lib, pairs = self._com(type_, files, reg, src)
        self._begin()
        old_files = self.out(item, R_FILE)
        links = self.out(item, R_LINK)
        conts = [c for c in (self._container_of(l) for l in links) if c]
        self.ops.delete("RTblRelships", None, OrgID=item, RelTypeID=TIM.R_ITEM_TLB)
        for rel in (R_FILE, R_LINK):
            self.ops.delete("RTblRelships", None, OrgID=item, RelTypeID=rel)
        for f in old_files:
            if any(r["OrgID"] == f for r in self.rels):
                self.ops.delete("RTblRelships", None, OrgID=f)
        for c in conts:
            self.ops.delete("RTblRelships", None, OrgID=c, RelTypeID=R_CONTLINK)
            self.ops.delete("VcmComponentContainer", None, IntID=c)
            self.ops.delete("RTblVersions", 1, IntID=c)
        for l in links:
            self.ops.delete("RTblVersions", 1, IntID=l)
        gone = set(old_files) | set(conts)
        self.rels = [r for r in self.rels if not ((r["OrgID"] == item and r["RelTypeID"] in
                                                   (TIM.R_ITEM_TLB, R_FILE, R_LINK)) or r["OrgID"] in gone)]
        tnames = [self.names.get(t) for t in self.out(item, R_TYPE)]
        if type_ not in tnames:
            for t in self.out(item, R_TYPE):
                self.ops.delete("RTblRelships", None, OrgID=item, RelTypeID=R_TYPE, DstID=t)
            self.rels = [r for r in self.rels if not (r["OrgID"] == item and r["RelTypeID"] == R_TYPE)]
        had = {t: self.row(t, item) for t in ("GenSurrogate", "GenNamedVersion")}
        self._import(item, lib, files, src, pairs, had)
        if type_ not in tnames:
            self._rel(item, R_TYPE, self._named(TYPEOBJ, type_))
        have = {(self.names.get(k) or "").lower(): k for k in self.out(item, R_KEYWORD)}
        want = {w.lower() for w in keywords}
        for low, kid in have.items():
            if low not in want:
                self.ops.delete("RTblRelships", 1, OrgID=item, RelTypeID=R_KEYWORD, DstID=kid)
                self.rels = [r for r in self.rels if not (r["OrgID"] == item and r["RelTypeID"] == R_KEYWORD and
                                                          r["DstID"] == kid)]
                if not any(r["DstID"] == kid and r["RelTypeID"] == R_KEYWORD for r in self.rels):
                    self._delete_keyword(kid)
        self._keywords(item, [w for w in keywords if w.lower() not in have])
        self._files(item, [(n, src.get(n, n), "Register" if n.lower() in reg else "", pairs.get(n))
                           for n, _, _ in files], cabinet(files))
        self.ops.update("RTblSumInfo", {"IntID": item}, None, ShortDesc=description)
        self.ops.update("VcmPublish", {"IntID": item}, 1, DateLastRepublished=ole_date(self.today),
                        RepublishedByAuthor=author, HasSourceCode=int(bool(has_source)),
                        HasDocumentation=int(bool(has_doc)), HasHelpFile=int(bool(has_help)),
                        HasSampleCode=int(bool(has_sample)))
        self._commit()

    def update_item(self, item, description=None, keywords=None, annotations=None, name=None):
        """the Properties dialog: Description, Keywords, User Annotations (and Rename)"""
        if name is not None and name != self.load().names.get(item):
            self.rename(item, name)
        self._begin()
        if description is not None:
            self.ops.update("RTblSumInfo", {"IntID": item}, 1, ShortDesc=description)
        if annotations is not None:
            self.ops.update("VcmPublish", {"IntID": item}, 1, UserAnnotations=annotations or None)
        if keywords is not None:
            have = {(self.names.get(k) or "").lower(): k for k in self.out(item, R_KEYWORD)}
            want = [k for k in keywords]
            for low, kid in have.items():
                if low not in {w.lower() for w in want}:
                    self.ops.delete("RTblRelships", 1, OrgID=item, RelTypeID=R_KEYWORD, DstID=kid)
                    self.rels = [r for r in self.rels if not (r["OrgID"] == item and r["RelTypeID"] == R_KEYWORD and
                                                              r["DstID"] == kid)]
                    if not any(r["DstID"] == kid and r["RelTypeID"] == R_KEYWORD for r in self.rels):
                        self._delete_keyword(kid)
            self._keywords(item, [w for w in want if w.lower() not in have])
        self._commit()

    def used(self, item):
        """Add to project: Usage Count + 1"""
        self._begin()
        r = self.row("VcmPublish", item)
        if r is not None:
            self.ops.update("VcmPublish", {"IntID": item}, 1, UsageCount=(r.get("UsageCount") or 0) + 1)
        self._commit()

    def delete_item(self, item):
        self._begin()
        self._delete_object(item)
        self._commit()

    def _copy(self, item, folder, name):
        old_name = self.names.get(item)
        name = name or old_name
        cls = self.types.get(item, DOCUMENT_CLASS)
        new = self._named(cls, name)
        for t in self.out(item, R_TYPE):
            self._rel(new, R_TYPE, self._named(TYPEOBJ, self.names.get(t) or ""))
        self._rel(folder, R_CONTAINS, new, name)
        for k in self.out(item, R_KEYWORD):
            self._rel(new, R_KEYWORD, k, self.names.get(k) or "")
        files = []
        for f in self.out(item, R_FILE):
            g = self.row("GenSurrogate", f) or {}
            c = self.row("VcmComponentContainerFile", f) or {}
            pair = None
            for po in self.out(f, TIM.R_FILE_PAIR):
                pr = self.row("VcmClassVersionPair", po)
                if pr is not None:
                    pair = (pr.get("ClassId"), pr.get("Version"))
            files.append((g.get("URL") or c.get("SourceFileName") or "", None, c.get("InstallationType"), pair))
        cab = b""
        for link in self.out(item, R_LINK):
            for r in self.rels:
                if r["DstID"] == link and r["RelTypeID"] == R_CONTLINK:
                    row = self.row("VcmComponentContainer", r["OrgID"])
                    if row is not None and row.get("Cabinet"):
                        cab = bytes(row["Cabinet"])
        self._files(new, files, cab)
        for t in ("GenSurrogate", "GenNamedVersion"):          # (a COM component: its library's GUID, version)
            g = self.row(t, item)
            if g is not None:
                cols = [c for c in COLS[t] if c not in ("IntID", "Z_BranchID_Z", "Z_VS_Z", "Z_VE_Z")]
                self._insert(t, new, **{c: g.get(c) for c in cols})
        s = self.row("RTblSumInfo", item) or {}
        self.ops.insert("RTblSumInfo", IntID=new, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE, Comments=s.get("Comments"),
                        ShortDesc=s.get("ShortDesc"), HelpContext=s.get("HelpContext"),
                        DescriptionContext=s.get("DescriptionContext"), OwnerInformation=s.get("OwnerInformation"),
                        Status=s.get("Status"), Author=s.get("Author"), Caption=s.get("Caption"))
        p = self.row("VcmPublish", item) or {}
        self.ops.insert("VcmPublish", IntID=new, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=VE,
                        DatePublished=p.get("DatePublished"), DateLastRepublished=p.get("DateLastRepublished"),
                        RepublishedByAuthor=p.get("RepublishedByAuthor") or "", UsageCount=p.get("UsageCount") or 0,
                        UserAnnotations=p.get("UserAnnotations") or "", HasSourceCode=p.get("HasSourceCode") or 0,
                        HasDocumentation=p.get("HasDocumentation") or 0, HasHelpFile=p.get("HasHelpFile") or 0,
                        HasSampleCode=p.get("HasSampleCode") or 0, StartupItem=p.get("StartupItem") or "",
                        SystemDependencies=p.get("SystemDependencies") or "")
        return new

    def copy_item(self, item, folder, name=None):
        """Copy / Paste: the new item's id"""
        self._begin()
        new = self._copy(item, folder, name)
        self._commit()
        return new

    def move_item(self, item, folder):
        """Cut / Paste: a copy in the folder, then the item deleted (VB6's VCM): the new id"""
        self._begin()
        new = self._copy(item, folder, None)
        self._delete_object(item)
        self._commit()
        return new
