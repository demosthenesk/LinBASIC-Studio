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

int main(int argc, char **argv)
{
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
