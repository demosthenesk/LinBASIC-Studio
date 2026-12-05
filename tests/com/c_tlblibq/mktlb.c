/* mktlb.c - makes LbApi.tlb, the type library of the test c_tlbapi (Phase 15.3): records (Type) and modules whose
 * functions are entries of DLLs (as Declare), the kind of type library VB6 programs reference for the API (win.tlb,
 * olelib.tlb). Built with MinGW, run in Wine or Windows (ICreateTypeLib2 of oleaut32):
 *   i686-w64-mingw32-gcc -O2 mktlb.c -loleaut32 -luuid -o mktlb.exe && wine mktlb.exe LbApi.tlb
 *   mktlb.exe /register LbApi.tlb      (the VM: VB6 finds the library in the registry)
 *   mktlb.exe /impl LbImpl.tlb         (an interface whose members return no HRESULT / take an lcid: Implements)
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#define COBJMACROS
#include <windows.h>
#include <oleauto.h>
#include <stdio.h>

static const GUID LIBID = { 0x6a1e2f30, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID G_RECT = { 0x6a1e2f31, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID G_TIME = { 0x6a1e2f32, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID G_NAMED = { 0x6a1e2f33, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };

#define CHK(x) do { HRESULT hr_ = (x); if (FAILED(hr_)) { printf("%s: %08lx (line %d)\n", #x, (unsigned long)hr_, __LINE__); exit(1); } } while (0)

static ICreateTypeLib2 *tl;

static ICreateTypeInfo *record(const WCHAR *name, const GUID *g, int n, const WCHAR *const *fields, const TYPEDESC *types, const int *sizes)
{
    ICreateTypeInfo *ti;
    CHK(ICreateTypeLib2_CreateTypeInfo(tl, (LPOLESTR)name, TKIND_RECORD, &ti));
    CHK(ICreateTypeInfo_SetGuid(ti, g));
    int off = 0;
    for (int i = 0; i < n; i++) {
        VARDESC vd; memset(&vd, 0, sizeof vd);
        vd.memid = 0x40000000 + i;
        vd.varkind = VAR_PERINSTANCE;
        vd.oInst = off;
        vd.elemdescVar.tdesc = types[i];
        off += sizes[i];
        CHK(ICreateTypeInfo_AddVarDesc(ti, i, &vd));
        CHK(ICreateTypeInfo_SetVarName(ti, i, (LPOLESTR)fields[i]));
    }
    CHK(ICreateTypeInfo_SetAlignment(ti, 4));
    return ti;
}

/* a function of a module: params (n, their TYPEDESCs and flags), ret, the DLL and its entry */
static void func(ICreateTypeInfo *m, int idx, const WCHAR *name, const WCHAR *dll, const WCHAR *entry, VARTYPE ret,
                 int n, TYPEDESC *pt, const USHORT *pf, const WCHAR *const *pn)
{
    FUNCDESC fd; memset(&fd, 0, sizeof fd);
    ELEMDESC ed[8]; memset(ed, 0, sizeof ed);
    for (int i = 0; i < n; i++) { ed[i].tdesc = pt[i]; ed[i].paramdesc.wParamFlags = pf[i]; }
    fd.memid = 0x60000000 + idx;
    fd.funckind = FUNC_STATIC;
    fd.invkind = INVOKE_FUNC;
    fd.callconv = CC_STDCALL;
    fd.cParams = (SHORT)n;
    fd.lprgelemdescParam = ed;
    fd.elemdescFunc.tdesc.vt = ret;
    CHK(ICreateTypeInfo_AddFuncDesc(m, idx, &fd));
    const WCHAR *names[9]; names[0] = name;
    for (int i = 0; i < n; i++) names[i + 1] = pn[i];
    CHK(ICreateTypeInfo_SetFuncAndParamNames(m, idx, (LPOLESTR *)names, n + 1));
    CHK(ICreateTypeInfo_DefineFuncAsDllEntry(m, idx, (LPOLESTR)dll, (LPOLESTR)entry));
}

/* LbImpl.tlb: interfaces ILbNoHr (members that return a long / nothing, not an HRESULT) and ILbLcid (an [lcid]
   parameter), for what VB6 says of Implements of them */
static const GUID LIBID2 = { 0x6a1e2f40, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID IID_NOHR = { 0x6a1e2f41, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID IID_LCID = { 0x6a1e2f42, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static void vfunc(ICreateTypeInfo *ti, int idx, const WCHAR *name, VARTYPE ret, int n, TYPEDESC *pt, const USHORT *pf,
                  const WCHAR *const *pn)
{
    FUNCDESC fd; memset(&fd, 0, sizeof fd);
    ELEMDESC ed[8]; memset(ed, 0, sizeof ed);
    for (int i = 0; i < n; i++) { ed[i].tdesc = pt[i]; ed[i].paramdesc.wParamFlags = pf[i]; }
    fd.memid = 0x60020000 + idx; fd.funckind = FUNC_PUREVIRTUAL; fd.invkind = INVOKE_FUNC; fd.callconv = CC_STDCALL;
    fd.cParams = (SHORT)n; fd.lprgelemdescParam = ed; fd.elemdescFunc.tdesc.vt = ret;
    CHK(ICreateTypeInfo_AddFuncDesc(ti, idx, &fd));
    const WCHAR *names[9]; names[0] = name;
    for (int i = 0; i < n; i++) names[i + 1] = pn[i];
    CHK(ICreateTypeInfo_SetFuncAndParamNames(ti, idx, (LPOLESTR *)names, n + 1));
}
static ICreateTypeInfo *iface(const WCHAR *name, const GUID *g, ITypeInfo *unk)
{
    ICreateTypeInfo *ti; HREFTYPE h;
    CHK(ICreateTypeLib2_CreateTypeInfo(tl, (LPOLESTR)name, TKIND_INTERFACE, &ti));
    CHK(ICreateTypeInfo_SetGuid(ti, g));
    CHK(ICreateTypeInfo_SetTypeFlags(ti, TYPEFLAG_FOLEAUTOMATION));
    CHK(ICreateTypeInfo_AddRefTypeInfo(ti, unk, &h));
    CHK(ICreateTypeInfo_AddImplType(ti, 0, h));
    return ti;
}
static int impl(const char *file)
{
    WCHAR out[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, file, -1, out, MAX_PATH);
    ITypeLib *std; ITypeInfo *unk;
    CHK(LoadTypeLib(L"stdole2.tlb", &std));
    CHK(ITypeLib_GetTypeInfoOfGuid(std, &IID_IUnknown, &unk));
    CHK(CreateTypeLib2(SYS_WIN32, out, &tl));
    CHK(ICreateTypeLib2_SetName(tl, L"LbImpl"));
    CHK(ICreateTypeLib2_SetGuid(tl, &LIBID2));
    CHK(ICreateTypeLib2_SetVersion(tl, 1, 0));
    CHK(ICreateTypeLib2_SetLcid(tl, 0));
    TYPEDESC L = { .vt = VT_I4 }, PL; PL.vt = VT_PTR; PL.lptdesc = &L;
    USHORT in1[] = { PARAMFLAG_FIN }, lc[] = { PARAMFLAG_FIN | PARAMFLAG_FLCID, PARAMFLAG_FOUT | PARAMFLAG_FRETVAL };
    static const WCHAR *pv[] = { L"Value" }, *pl[] = { L"lcid", L"Result" };
    ICreateTypeInfo *a = iface(L"ILbNoHr", &IID_NOHR, unk);
    vfunc(a, 0, L"Count", VT_I4, 0, 0, 0, 0);
    vfunc(a, 1, L"Reset", VT_VOID, 0, 0, 0, 0);
    vfunc(a, 2, L"Add", VT_HRESULT, 1, &L, in1, pv);
    ICreateTypeInfo *b = iface(L"ILbLcid", &IID_LCID, unk);
    TYPEDESC two[] = { L, PL };
    vfunc(b, 0, L"Locale", VT_HRESULT, 2, two, lc, pl);
    vfunc(b, 1, L"Add", VT_HRESULT, 1, &L, in1, pv);
    CHK(ICreateTypeInfo_LayOut(a)); CHK(ICreateTypeInfo_LayOut(b));
    CHK(ICreateTypeLib2_SaveAllChanges(tl));
    printf("written\n");
    return 0;
}

/* LbVt.tlb (issue #2): interfaces of COM whose members only a Declare can call (void *, records, BSTR *, [out,
   retval] records and BSTRs, IFoo **, a result that is no HRESULT), with the IIDs of IDispatch, ITypeInfo, ITypeLib
   and IPersistStream, so that any automation object of Windows or Wine answers them (test c_vtbl) */
static const GUID LIBID3 = { 0x6a1e2f50, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID G_GUID = { 0x6a1e2f51, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID G_GUIDA = { 0x6a1e2f52, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID IID_D2 = { 0x6a1e2f54, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID IID_PSA = { 0x6a1e2f53, 0x1b2c, 0x4d5e, { 0x8f, 0x90, 0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6 } };
static const GUID IID_TL = { 0x00020402, 0, 0, { 0xc0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID IID_PS = { 0x00000109, 0, 0, { 0xc0, 0, 0, 0, 0, 0, 0, 0x46 } };
static void dummies(ICreateTypeInfo *ti, int from, int to)      /* the slots a test does not call */
{
    static WCHAR nm[32][16];
    for (int i = from; i < to; i++) { swprintf(nm[i], 16, L"Slot%d", i + 3); vfunc(ti, i, nm[i], VT_HRESULT, 0, 0, 0, 0); }
}
static int vtbl(const char *file)
{
    WCHAR out[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, file, -1, out, MAX_PATH);
    ITypeLib *std; ITypeInfo *unk;
    CHK(LoadTypeLib(L"stdole2.tlb", &std));
    CHK(ITypeLib_GetTypeInfoOfGuid(std, &IID_IUnknown, &unk));
    CHK(CreateTypeLib2(SYS_WIN32, out, &tl));
    CHK(ICreateTypeLib2_SetName(tl, L"LbVt"));
    CHK(ICreateTypeLib2_SetGuid(tl, &LIBID3));
    CHK(ICreateTypeLib2_SetVersion(tl, 1, 0));
    CHK(ICreateTypeLib2_SetLcid(tl, 0));
    CHK(ICreateTypeLib2_SetDocString(tl, L"LinBASIC Studio test: vtable calls as a Declare"));
    TYPEDESC L = { .vt = VT_I4 }, I = { .vt = VT_I2 }, B = { .vt = VT_UI1 }, S = { .vt = VT_BSTR }, V = { .vt = VT_VOID };
    TYPEDESC PL; PL.vt = VT_PTR; PL.lptdesc = &L;
    TYPEDESC PS; PS.vt = VT_PTR; PS.lptdesc = &S;
    TYPEDESC PV; PV.vt = VT_PTR; PV.lptdesc = &V;
    TYPEDESC PPV; PPV.vt = VT_PTR; PPV.lptdesc = &PV;
    ARRAYDESC *ad = (ARRAYDESC *)calloc(1, sizeof(ARRAYDESC));
    ad->tdescElem = B; ad->cDims = 1; ad->rgbounds[0].cElements = 8; ad->rgbounds[0].lLbound = 0;
    TYPEDESC carr; carr.vt = VT_CARRAY; carr.lpadesc = ad;
    static const WCHAR *gf[] = { L"Data1", L"Data2", L"Data3", L"Data4" };
    TYPEDESC gt[] = { L, I, I, carr }; int gs[] = { 4, 2, 2, 8 };
    ICreateTypeInfo *guida = record(L"LBGUIDA", &G_GUIDA, 4, gf, gt, gs);     /* Data4(0 To 7): a C array */
    ITypeInfo *guida_i; HREFTYPE h;
    CHK(ICreateTypeInfo_QueryInterface(guida, &IID_ITypeInfo, (void **)&guida_i));
    static const WCHAR *gf2[] = { L"Data1", L"Data2", L"Data3", L"Data4a", L"Data4b" };
    TYPEDESC gt2[] = { L, I, I, L, L }; int gs2[] = { 4, 2, 2, 4, 4 };
    ICreateTypeInfo *guid = record(L"LBGUID", &G_GUID, 5, gf2, gt2, gs2);       /* the same 16 bytes */
    ITypeInfo *guid_i;
    CHK(ICreateTypeInfo_QueryInterface(guid, &IID_ITypeInfo, (void **)&guid_i));
    USHORT in1[] = { PARAMFLAG_FIN }, o1[] = { PARAMFLAG_FOUT }, rv[] = { PARAMFLAG_FOUT | PARAMFLAG_FRETVAL };
    USHORT gti[] = { PARAMFLAG_FIN, PARAMFLAG_FIN, PARAMFLAG_FOUT };
    USHORT doc[] = { PARAMFLAG_FIN, PARAMFLAG_FOUT, PARAMFLAG_FOUT, PARAMFLAG_FOUT, PARAMFLAG_FOUT };
    USHORT mops[] = { PARAMFLAG_FIN, PARAMFLAG_FOUT | PARAMFLAG_FRETVAL }, oo[] = { PARAMFLAG_FOUT, PARAMFLAG_FOUT };
    USHORT byg[] = { PARAMFLAG_FIN, PARAMFLAG_FOUT };
    static const WCHAR *pc[] = { L"pctinfo" }, *pg[] = { L"iTInfo", L"lcid", L"ppTInfo" };
    static const WCHAR *pd[] = { L"memid", L"pBstrName", L"pBstrDocString", L"pdwHelpContext", L"pBstrHelpFile" };
    static const WCHAR *pm[] = { L"memid", L"pBstrMops" }, *pl[] = { L"ppTLib", L"pIndex" };
    static const WCHAR *pb[] = { L"guid", L"ppTInfo" }, *pi[] = { L"pClassID" };

    ICreateTypeInfo *lib = iface(L"ILbTypeLib", &IID_TL, unk);        /* ITypeLib */
    vfunc(lib, 0, L"GetTypeInfoCount", VT_I4, 0, 0, 0, 0);          /* (UINT: no HRESULT) */
    dummies(lib, 1, 3);
    CHK(ICreateTypeInfo_AddRefTypeInfo(lib, guid_i, &h));
    TYPEDESC ug = { .vt = VT_USERDEFINED }; ug.hreftype = h;
    TYPEDESC pug; pug.vt = VT_PTR; pug.lptdesc = &ug;
    TYPEDESC bg[] = { pug, PV };
    vfunc(lib, 3, L"GetTypeInfoOfGuid", VT_HRESULT, 2, bg, byg, pb);   /* a record in, void * (As Any) */
    ITypeInfo *lib_i;
    CHK(ICreateTypeInfo_LayOut(lib));
    CHK(ICreateTypeInfo_QueryInterface(lib, &IID_ITypeInfo, (void **)&lib_i));

    ICreateTypeInfo *ti = iface(L"ILbTypeInfo", &IID_ITypeInfo, unk);  /* ITypeInfo */
    dummies(ti, 0, 9);
    TYPEDESC dd[] = { L, PS, PS, PL, PS };
    vfunc(ti, 9, L"GetDocumentation", VT_HRESULT, 5, dd, doc, pd);      /* slot 12: BSTR * out */
    dummies(ti, 10, 14);
    TYPEDESC md[] = { L, PS };
    vfunc(ti, 14, L"GetMops", VT_HRESULT, 2, md, mops, pm);             /* slot 17: [out, retval] BSTR */
    CHK(ICreateTypeInfo_AddRefTypeInfo(ti, lib_i, &h));
    TYPEDESC ul = { .vt = VT_USERDEFINED }; ul.hreftype = h;
    TYPEDESC pul; pul.vt = VT_PTR; pul.lptdesc = &ul;
    TYPEDESC ppul; ppul.vt = VT_PTR; ppul.lptdesc = &pul;
    TYPEDESC cl[] = { ppul, PL };
    vfunc(ti, 15, L"GetContainingTypeLib", VT_HRESULT, 2, cl, oo, pl);  /* slot 18: ILbTypeLib ** */

    ICreateTypeInfo *di = iface(L"ILbDispatch", &IID_IDispatch, unk);  /* IDispatch */
    vfunc(di, 0, L"TypeInfoCount", VT_HRESULT, 1, &PL, o1, pc);       /* (other names than IDispatch's) */
    TYPEDESC gt3[] = { L, L, PV }, gpp[] = { L, L, PPV };
    vfunc(di, 1, L"TypeInfo", VT_HRESULT, 3, gt3, gti, pg);             /* void * (As Any) */

    /* the names of IDispatch with another IID are callable; a void ** is not (VB6: "Function or interface marked as
       restricted, or the function uses an Automation type not supported in Visual Basic") */
    ICreateTypeInfo *d2 = iface(L"ILbDispatch2", &IID_D2, unk);
    vfunc(d2, 0, L"GetTypeInfoCount", VT_HRESULT, 1, &PL, o1, pc);
    vfunc(d2, 1, L"Pp", VT_HRESULT, 3, gpp, gti, pg);                   /* void **: VB6 refuses a call of it */

    ICreateTypeInfo *ps = iface(L"ILbPersist", &IID_PS, unk);         /* IPersistStream: GetClassID */
    CHK(ICreateTypeInfo_AddRefTypeInfo(ps, guid_i, &h));
    TYPEDESC ug2 = { .vt = VT_USERDEFINED }; ug2.hreftype = h;
    TYPEDESC pug2; pug2.vt = VT_PTR; pug2.lptdesc = &ug2;
    vfunc(ps, 0, L"GetClassID", VT_HRESULT, 1, &pug2, rv, pi);          /* [out, retval] a record */

    ICreateTypeInfo *pa = iface(L"ILbPersistA", &IID_PSA, unk);      /* a record with an array: [out, retval], ByRef */
    CHK(ICreateTypeInfo_AddRefTypeInfo(pa, guida_i, &h));
    TYPEDESC ua = { .vt = VT_USERDEFINED }; ua.hreftype = h;
    TYPEDESC pua; pua.vt = VT_PTR; pua.lptdesc = &ua;
    vfunc(pa, 0, L"GetClassID", VT_HRESULT, 1, &pua, rv, pi);
    USHORT inout[] = { PARAMFLAG_FIN | PARAMFLAG_FOUT };
    vfunc(pa, 1, L"SetClassID", VT_HRESULT, 1, &pua, inout, pi);

    ICreateTypeInfo *om;                                             /* a module: a BSTR parameter of a DLL entry */
    CHK(ICreateTypeLib2_CreateTypeInfo(tl, L"LbOle", TKIND_MODULE, &om));
    CHK(ICreateTypeInfo_AddRefTypeInfo(om, guid_i, &h));
    TYPEDESC ug3 = { .vt = VT_USERDEFINED }; ug3.hreftype = h;
    TYPEDESC pug3; pug3.vt = VT_PTR; pug3.lptdesc = &ug3;
    TYPEDESC cs[] = { S, pug3 };
    USHORT csf[] = { PARAMFLAG_FIN, PARAMFLAG_FIN | PARAMFLAG_FOUT };
    static const WCHAR *csn[] = { L"lpsz", L"pclsid" };
    func(om, 0, L"CLSIDFromString", L"ole32", L"CLSIDFromString", VT_I4, 2, cs, csf, csn);

    CHK(ICreateTypeInfo_LayOut(guida)); CHK(ICreateTypeInfo_LayOut(pa)); CHK(ICreateTypeInfo_LayOut(d2));
    CHK(ICreateTypeInfo_LayOut(guid)); CHK(ICreateTypeInfo_LayOut(ti));
    CHK(ICreateTypeInfo_LayOut(di)); CHK(ICreateTypeInfo_LayOut(ps)); CHK(ICreateTypeInfo_LayOut(om));
    CHK(ICreateTypeLib2_SaveAllChanges(tl));
    printf("written\n");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "/vtbl")) return vtbl(argv[2]);
    if (argc == 3 && !strcmp(argv[1], "/register")) {
        WCHAR w[MAX_PATH]; ITypeLib *t;
        MultiByteToWideChar(CP_ACP, 0, argv[2], -1, w, MAX_PATH);
        CHK(LoadTypeLibEx(w, REGKIND_REGISTER, &t));
        printf("registered\n");
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "/impl")) return impl(argv[2]);
    if (argc != 2) { printf("usage: mktlb out.tlb | /register file.tlb | /impl out.tlb\n"); return 2; }
    WCHAR out[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, argv[1], -1, out, MAX_PATH);
    CHK(CreateTypeLib2(SYS_WIN32, out, &tl));
    CHK(ICreateTypeLib2_SetName(tl, L"LbApi"));
    CHK(ICreateTypeLib2_SetGuid(tl, &LIBID));
    CHK(ICreateTypeLib2_SetVersion(tl, 1, 0));
    CHK(ICreateTypeLib2_SetLcid(tl, 0));
    CHK(ICreateTypeLib2_SetDocString(tl, L"LinBASIC Studio test: API by type library"));

    TYPEDESC L = { .vt = VT_I4 }, I = { .vt = VT_I2 }, B = { .vt = VT_UI1 };
    static const WCHAR *rf[] = { L"Left", L"Top", L"Right", L"Bottom" };
    TYPEDESC rt[] = { L, L, L, L }; int rs[] = { 4, 4, 4, 4 };
    ICreateTypeInfo *rect = record(L"LBRECT", &G_RECT, 4, rf, rt, rs);
    static const WCHAR *tf[] = { L"wYear", L"wMonth", L"wDayOfWeek", L"wDay", L"wHour", L"wMinute", L"wSecond", L"wMilliseconds" };
    TYPEDESC tt[] = { I, I, I, I, I, I, I, I }; int ts[] = { 2, 2, 2, 2, 2, 2, 2, 2 };
    ICreateTypeInfo *stime = record(L"LBSYSTIME", &G_TIME, 8, tf, tt, ts);
    ARRAYDESC *ad = (ARRAYDESC *)calloc(1, sizeof(ARRAYDESC));
    ad->tdescElem = B; ad->cDims = 1; ad->rgbounds[0].cElements = 16; ad->rgbounds[0].lLbound = 0;
    TYPEDESC carr; carr.vt = VT_CARRAY; carr.lpadesc = ad;
    static const WCHAR *nf[] = { L"Size", L"Name" };
    TYPEDESC nt[] = { L, carr }; int ns[] = { 4, 16 };
    ICreateTypeInfo *named = record(L"LBNAMED", &G_NAMED, 2, nf, nt, ns);

    ITypeInfo *rect_i, *stime_i;
    CHK(ICreateTypeInfo_QueryInterface(rect, &IID_ITypeInfo, (void **)&rect_i));
    CHK(ICreateTypeInfo_QueryInterface(stime, &IID_ITypeInfo, (void **)&stime_i));

    ICreateTypeInfo *k, *u;
    CHK(ICreateTypeLib2_CreateTypeInfo(tl, L"Kernel", TKIND_MODULE, &k));
    HREFTYPE href_time, href_rect;
    CHK(ICreateTypeInfo_AddRefTypeInfo(k, stime_i, &href_time));
    TYPEDESC lpstr = { .vt = VT_LPSTR }, lpwstr = { .vt = VT_LPWSTR };
    TYPEDESC udt_time = { .vt = VT_USERDEFINED }; udt_time.hreftype = href_time;
    TYPEDESC p_time; p_time.vt = VT_PTR; p_time.lptdesc = &udt_time;
    USHORT in1[] = { PARAMFLAG_FIN }, in3[] = { PARAMFLAG_FIN, PARAMFLAG_FIN, PARAMFLAG_FIN }, out1[] = { PARAMFLAG_FOUT };
    static const WCHAR *ps[] = { L"lpString" }, *pm[] = { L"nNumber", L"nNumerator", L"nDenominator" }, *pt[] = { L"lpSystemTime" };
    func(k, 0, L"GetTickCount", L"kernel32", L"GetTickCount", VT_I4, 0, 0, 0, 0);
    func(k, 1, L"lstrlenA", L"kernel32", L"lstrlenA", VT_I4, 1, &lpstr, in1, ps);
    func(k, 2, L"lstrlenW", L"kernel32", L"lstrlenW", VT_I4, 1, &lpwstr, in1, ps);
    TYPEDESC three[] = { L, L, L };
    func(k, 3, L"MulDiv", L"kernel32", L"MulDiv", VT_I4, 3, three, in3, pm);
    func(k, 4, L"GetSystemTime", L"kernel32", L"GetSystemTime", VT_VOID, 1, &p_time, out1, pt);
    func(k, 5, L"StrLenA", L"kernel32", L"lstrlenA", VT_I4, 1, &lpstr, in1, ps);   /* another name for an entry */
    {                                           /* a constant of the module */
        VARDESC vd; memset(&vd, 0, sizeof vd);
        VARIANT v; VariantInit(&v); v.vt = VT_I4; v.lVal = 7;
        vd.memid = 0x40000100; vd.varkind = VAR_CONST; vd.lpvarValue = &v; vd.elemdescVar.tdesc = L;
        CHK(ICreateTypeInfo_AddVarDesc(k, 0, &vd));
        CHK(ICreateTypeInfo_SetVarName(k, 0, L"LBAPI_VERSION"));
    }
    CHK(ICreateTypeLib2_CreateTypeInfo(tl, L"User", TKIND_MODULE, &u));
    CHK(ICreateTypeInfo_AddRefTypeInfo(u, rect_i, &href_rect));
    TYPEDESC udt_rect = { .vt = VT_USERDEFINED }; udt_rect.hreftype = href_rect;
    TYPEDESC p_rect; p_rect.vt = VT_PTR; p_rect.lptdesc = &udt_rect;
    TYPEDESC sr[] = { p_rect, L, L, L, L };
    USHORT srf[] = { PARAMFLAG_FIN | PARAMFLAG_FOUT, PARAMFLAG_FIN, PARAMFLAG_FIN, PARAMFLAG_FIN, PARAMFLAG_FIN };
    static const WCHAR *srn[] = { L"lpRect", L"xLeft", L"yTop", L"xRight", L"yBottom" };
    func(u, 0, L"SetRect", L"user32", L"SetRect", VT_I4, 5, sr, srf, srn);
    TYPEDESC orr[] = { p_rect, L, L };
    static const WCHAR *orn[] = { L"lpRect", L"dx", L"dy" };
    func(u, 1, L"OffsetRect", L"user32", L"OffsetRect", VT_I4, 3, orr, srf, orn);
    func(u, 2, L"IsRectEmpty", L"user32", L"IsRectEmpty", VT_I4, 1, sr, srf, srn);

    CHK(ICreateTypeInfo_LayOut(rect)); CHK(ICreateTypeInfo_LayOut(stime)); CHK(ICreateTypeInfo_LayOut(named));
    CHK(ICreateTypeInfo_LayOut(k)); CHK(ICreateTypeInfo_LayOut(u));
    CHK(ICreateTypeLib2_SaveAllChanges(tl));
    printf("written\n");
    return 0;
}
