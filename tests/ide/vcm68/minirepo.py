# LinBASIC Studio - tests of Phase 68: a small repository of our own in the shape of VB6's VCM.MDB
# Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
"""make(path): a Jet 3 database made by the runtime's DAO (lbdbinfo -server) with the tables of a Microsoft
Repository 2.0 database the Visual Component Manager uses (their columns, types and indexes as VCM.MDB has them) and
a few rows of our own: the root object, three top folders, Visual Basic > Projects, the folder of the keywords with two
keywords. Nothing of Microsoft's file: only its shape, for the tests of the writer (vcmmdb.py)."""
import os
import struct

# dbBinary, dbLong, dbInteger, dbByte, dbDate, dbText, dbMemo, dbLongBinary
B, L, I, Y, D, T, M, X = 9, 4, 3, 2, 8, 10, 12, 11
STD = [("IntID", B, 8), ("Z_BranchID_Z", L, 0), ("Z_VS_Z", L, 0), ("Z_VE_Z", L, 0)]
PK3 = ["IntID", "Z_BranchID_Z", "Z_VS_Z"]
TABLES = {
    "RTblNamedObj": (STD + [("Name", T, 200)],
                     [("RDexRTblNamedObj", PK3, True), ("RTblNamedObj_VcmNameIdx", ["Name"], False)]),
    "RTblVersions": ([("IntID", B, 8), ("Z_BranchID_Z", L, 0), ("Z_VS_Z", L, 0), ("Z_PredBrID_Z", L, 0),
                      ("Z_PredVer_Z", L, 0), ("TypeID", B, 8), ("VerIntID", B, 8), ("Z_VState_Z", I, 0),
                      ("Z_PredFlags_Z", I, 0), ("Z_SuccInc_Z", I, 0), ("Z_LClock_Z", L, 0)],
                     [("RDexVersions", ["IntID", "Z_BranchID_Z", "Z_VS_Z", "Z_PredBrID_Z", "Z_PredVer_Z"], True),
                      ("RTblVersions_VcmTypeIdx", ["TypeID"], False)]),
    "RTblRelships": ([("OrgID", B, 8), ("Z_OrgBrID_Z", L, 0), ("Z_OrgVS_Z", L, 0), ("Z_OrgVE_Z", L, 0),
                      ("Z_OrgLClock_Z", L, 0), ("DstID", B, 8), ("Z_DstBrID_Z", L, 0), ("Z_DstVS_Z", L, 0),
                      ("Z_DstVE_Z", L, 0), ("Z_DstLClock_Z", L, 0), ("OrgTypeID", B, 8), ("RelTypeID", B, 8),
                      ("DstTypeID", B, 8), ("PrevDstID", B, 8), ("DstName", T, 200), ("DstNameLong", M, 0),
                      ("Z_RelFlags_Z", I, 0)],
                     [("RDexRelships", ["OrgID", "RelTypeID", "Z_OrgBrID_Z", "Z_OrgVS_Z", "DstID", "Z_DstBrID_Z",
                                        "Z_DstVS_Z", "Z_RelFlags_Z"], True),
                      ("RDexRelshipsDst", ["DstID", "RelTypeID", "Z_DstBrID_Z", "OrgID", "Z_DstVS_Z"], False),
                      ("RTblRelships_VcmRelTypeIdx", ["RelTypeID"], False)]),
    "RTblSites": ([("SiteID", L, 0), ("SiteGuid", B, 16)],
                  [("RDexSites", ["SiteID"], True), ("RDexSitesGuid", ["SiteGuid"], "u")]),
    "RTblSumInfo": (STD + [("Comments", M, 0), ("ShortDesc", T, 255), ("HelpContext", T, 255),
                           ("DescriptionContext", T, 255), ("OwnerInformation", T, 255), ("Status", T, 255),
                           ("Author", T, 255), ("Caption", T, 255)],
                    [("RDexRTblSumInfo", PK3, True), ("RTblSumInfo_VcmAuthorIdx", ["Author"], False)]),
    "VcmPublish": (STD + [("DatePublished", D, 0), ("DateLastRepublished", D, 0), ("RepublishedByAuthor", T, 255),
                          ("UsageCount", L, 0), ("UserAnnotations", M, 0), ("HasSourceCode", Y, 0),
                          ("HasDocumentation", Y, 0), ("HasHelpFile", Y, 0), ("HasSampleCode", Y, 0),
                          ("StartupItem", T, 255), ("SystemDependencies", T, 255)],
                   [("RDexVcmPublish", PK3, True), ("VcmPublish_VcmDatePubIdx", ["DatePublished"], False),
                    ("VcmPublish_VcmDateRePubIdx", ["DateLastRepublished"], False)]),
    "GenSurrogate": (STD + [("URL", T, 255), ("SourceCreated", D, 0), ("SourceLastChanged", D, 0),
                            ("RepositoryUpdated", D, 0), ("RepositoryUpdatedBy", T, 255)],
                     [("GenSurrogate_VcmUrlIdx", ["URL"], False), ("RDexGenSurrogate", PK3, True)]),
    "VcmComponentContainerFile": (STD + [("InstallationType", T, 255), ("SourcePath", T, 255),
                                         ("SourceFileName", T, 255), ("TargetPath", T, 255),
                                         ("TargetFileName", T, 255)],
                                  [("RDexVcmComponentContainerFile", PK3, True)]),
    "VcmComponentContainer": (STD + [("Busy", Y, 0), ("Cabinet", X, 0)], [("RDexVcmComponentContainer", PK3, True)]),
}
# the tables of the Type Information Model (a published COM component, Phase 68 part 2) and of a registered library
_TIM = {
    "GenNamedVersion": [("MajorVersion", T, 255), ("MinorVersion", T, 255), ("Revision", T, 255)],
    "VcmClassVersionPair": [("ClassId", T, 255), ("Version", T, 255)],
    "CdeTypeLibrary": [("TypeLibID", T, 255), ("LocaleID", L, 0), ("IsControl", Y, 0)],
    "CdeInterface": [("IsDual", Y, 0), ("InterfaceID", T, 255), ("IsAutomationCompatible", Y, 0), ("IsExtensible", Y, 0)],
    "CdeInterfaceSupport": [("IsDefault", Y, 0), ("IsAlwaysSupported", Y, 0)],
    "CdeModelElement": [("IsHidden", Y, 0), ("IsRestricted", Y, 0), ("IsExpert", Y, 0)],
    "CdeSourcedEvent": [("IsDefault", Y, 0), ("EventModel", L, 0), ("IsDefaultVTBL", Y, 0)],
    "DtmCollectionType": [("LowerBound", L, 0), ("UpperBound", L, 0), ("IsSequenced", Y, 0), ("IsNamed", Y, 0)],
    "DtmFloat": [("FloatPrecision", I, 0)],
    "DtmNumeric": [("NumericScale", I, 0), ("NumericPrecision", I, 0), ("IsSigned", Y, 0)],
    "DtmString": [("IsVariable", Y, 0), ("Length", L, 0), ("IsCaseSensitive", Y, 0), ("CharacterType", L, 0)],
    "UmlAttribute": [("InitialValue", T, 255), ("TypeExpression", T, 255), ("IsNullable", Y, 0), ("IsReadOnly", Y, 0),
                     ("IsConstant", Y, 0), ("AverageLength", L, 0), ("MinimumLength", L, 0), ("Offset", L, 0),
                     ("MemberCase", T, 255), ("IsDefault", Y, 0), ("IsBrowsable", Y, 0), ("IsDefaultCollElem", Y, 0),
                     ("IsBindable", Y, 0), ("IsDisplayBind", Y, 0), ("SupportsOnRequestEdit", Y, 0),
                     ("IsDefaultBind", Y, 0), ("SupportsImmediateBind", Y, 0)],
    "UmlComponent": [("InstallationDetails", M, 0), ("ResourcesNeeded", M, 0), ("IsLicensed", Y, 0),
                     ("ClassID", T, 255), ("ProgID", T, 255)],
    "UmlMember": [("IsTypeScope", Y, 0), ("Visibility", T, 25), ("Direction", T, 25), ("IsUIDefault", Y, 0),
                  ("ExecutionPerformance", M, 0), ("ResourcesNeeded", M, 0), ("ExecutionDetails", M, 0),
                  ("IsEventSource", Y, 0), ("IsReplaceable", Y, 0), ("MemberID", L, 0)],
    "UmlOperation": [("Concurrency", T, 25), ("IsPolymorphic", Y, 0), ("IsQuery", Y, 0), ("IsAbstract", Y, 0),
                     ("Body", M, 0), ("EntryIDString", T, 255), ("EntryIDOrdinal", L, 0), ("IsAccessor", Y, 0),
                     ("AccessorKind", L, 0), ("Signature", M, 0), ("IsVarArg", Y, 0), ("IsIdempotent", Y, 0),
                     ("CallingConvention", L, 0), ("VTBLOffset", L, 0)],
    "UmlParameter": [("DefaultValue", T, 255), ("Kind", T, 25), ("TypeExpression", T, 255), ("IsOptional", Y, 0),
                     ("IsReturnValue", Y, 0), ("IsLocaleID", Y, 0)],
    "UmlType": [("IsTemplate", Y, 0), ("Visibility", T, 255), ("Multiplicity", T, 255), ("Details", T, 255),
                ("IsIndependentlyCreatable", Y, 0), ("IsInterfaceSetOpen", Y, 0), ("IsAggregatable", Y, 0),
                ("ThreadingModel", L, 0), ("TypeID", T, 255)],
}
for _n, _cols in _TIM.items():
    TABLES[_n] = (STD + _cols, [("RDex" + _n, PK3, True)])
FOLDER, KEYWORD, ROOTCLS = "05000000c10f0000", "05000000bf0f0000", "0100000002000000"
TOP, CONTAINS = "010000001e000000", "0100000022000000"


def make(path):
    """the database (made again if it is there): {name: object id hex} of its objects"""
    from lbstudio import rtobj
    if os.path.exists(path):
        os.remove(path)
    srv = rtobj.Server()
    try:
        dbe = srv.create("DAO.DBEngine.36")
        db = dbe.call("CreateDatabase", path, ";LANGID=0x0409;CP=1252;COUNTRY=0", 32)     # dbVersion30
        for name, (cols, idx) in TABLES.items():
            td = db.call("CreateTableDef", name)
            for c, typ, size in cols:
                f = td.call("CreateField", c, typ, size) if size else td.call("CreateField", c, typ)
                if typ in (T, M):
                    f.let("AllowZeroLength", True)
                td.get("Fields").call("Append", f)
            for iname, fields, kind in idx:
                ix = td.call("CreateIndex", iname)
                for c in fields:
                    ix.get("Fields").call("Append", ix.call("CreateField", c))
                if kind is True:
                    ix.let("Primary", True)
                    ix.let("Unique", True)
                elif kind == "u":
                    ix.let("Unique", True)
                td.get("Indexes").call("Append", ix)
            db.get("TableDefs").call("Append", td)
        ids = {}
        site = 0x10
        rows = {"RTblNamedObj": [], "RTblVersions": [], "RTblRelships": []}

        def new(n, cls, name):
            i = struct.pack("<II", site, n)
            rows["RTblVersions"].append(dict(IntID=i, Z_BranchID_Z=0, Z_VS_Z=0, Z_PredBrID_Z=-0x80000000,
                                             Z_PredVer_Z=-0x80000000, TypeID=bytes.fromhex(cls),
                                             VerIntID=struct.pack("<II", site, n + 1), Z_VState_Z=0x80,
                                             Z_PredFlags_Z=0, Z_SuccInc_Z=0, Z_LClock_Z=0))
            rows["RTblNamedObj"].append(dict(IntID=i, Z_BranchID_Z=0, Z_VS_Z=0, Z_VE_Z=0x7FFFFFFF, Name=name))
            ids[name] = i.hex()
            return i

        def rel(org, otype, rtype, dst, dtype, name):
            rows["RTblRelships"].append(dict(OrgID=org, Z_OrgBrID_Z=0, Z_OrgVS_Z=0, Z_OrgVE_Z=0x7FFFFFFF, DstID=dst,
                                             Z_DstBrID_Z=0, Z_DstVS_Z=0, Z_DstVE_Z=0, Z_DstLClock_Z=0,
                                             OrgTypeID=bytes.fromhex(otype), RelTypeID=bytes.fromhex(rtype),
                                             DstTypeID=bytes.fromhex(dtype), DstName=name, Z_RelFlags_Z=2))
        root = new(3, ROOTCLS, "VisualComponentManager98")     # (the root of the VCM: object 10000000 03000000)
        holder = new(5, ROOTCLS, "Keywords holder")
        kwf = new(7, FOLDER, "VCMKeywords")
        rel(holder, ROOTCLS, TOP, kwf, FOLDER, "VCMKeywords")
        n = 9
        for k in ("Basic", "Project"):
            rel(kwf, FOLDER, CONTAINS, new(n, KEYWORD, k), KEYWORD, k)
            n += 2
        for top in ("COM Servers", "HTML", "Visual Basic"):
            rel(root, ROOTCLS, TOP, new(n, FOLDER, top), FOLDER, top)
            n += 2
        rel(bytes.fromhex(ids["Visual Basic"]), FOLDER, CONTAINS, new(n, FOLDER, "Projects"), FOLDER, "Projects")
        rows["RTblSites"] = [dict(SiteID=s, SiteGuid=bytes([s + 1] * 16)) for s in range(0, 0x11)]
        for table, rs in rows.items():
            r = db.call("OpenRecordset", table, 1)
            for d in rs:
                r.call("AddNew")
                for k, v in d.items():
                    r.get("Fields").call("Item", k).let("Value", v)
                r.call("Update")
            r.call("Close")
        db.call("Close")
        return ids
    finally:
        srv.close()
