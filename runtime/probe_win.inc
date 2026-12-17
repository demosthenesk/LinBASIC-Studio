/* probe_win.inc - (com.c, Windows) the classes of the DLL / OCX files in the folders of components (probe.c):
 * made without registration. The type library inside each file names its creatable classes ("Library.Class", the
 * ProgID VB6 gives them) and their CLSIDs; the file is loaded when one of them is first made (LoadLibraryEx with
 * its own folder for its DLLs) and DllGetClassObject gives the class object. CLSIDFromProgID, CoCreateInstance and
 * CoGetClassObject of com.c go through here: with "files first" a class of the folders wins over the registry,
 * else the folders are asked only when the registry has no class (or its file is missing). */
int vb_probe_count(void);
const char *vb_probe_folder(int i);
int vb_probe_files_first(void);
unsigned vb_probe_gen(void);
void vb_probe_trace(const char *fmt, ...);
extern const char *(*vb_probe_find_hook_win)(const char *progid);
typedef struct { char *low; CLSID clsid; int file; } pr_cls;        /* "library.class" in lower case */
typedef struct {
    WCHAR *path; char *u8; HMODULE mod;
    HRESULT (WINAPI *gco)(REFCLSID, REFIID, LPVOID *);
} pr_file;
static struct { unsigned gen; int built; pr_cls *c; int nc; pr_file *f; int nf; } pr;
static HRESULT (WINAPI *real_CoCreateInstance)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
static HRESULT (WINAPI *real_CLSIDFromProgID)(LPCOLESTR, LPCLSID);
static HRESULT (WINAPI *real_CoGetClassObject)(REFCLSID, DWORD, COSERVERINFO *, REFIID, LPVOID *);
static HRESULT (WINAPI *pr_LoadTypeLibEx)(LPCOLESTR, REGKIND, ITypeLib **);
static const GUID pr_IID_IClassFactory = { 0x00000001, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };

static void pr_lower(char *s) { for (; *s; s++) *s = (char)tolower((unsigned char)*s); }
static char *pr_u8(const WCHAR *w)
{
    char b[2048];
    if (WideCharToMultiByte(CP_UTF8, 0, w ? w : L"", -1, b, sizeof b, 0, 0) <= 0) b[0] = 0;
    return strdup(b);
}
static void pr_guid(const GUID *g, char *out)
{
    sprintf(out, "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", (unsigned long)g->Data1, g->Data2, g->Data3,
            g->Data4[0], g->Data4[1], g->Data4[2], g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
}
static int pr_file_of(const WCHAR *path)
{
    for (int i = 0; i < pr.nf; i++) if (!_wcsicmp(pr.f[i].path, path)) return i;
    pr_file *nf = (pr_file *)realloc(pr.f, sizeof *nf * (size_t)(pr.nf + 1));
    if (!nf) return -1;
    pr.f = nf;
    memset(&pr.f[pr.nf], 0, sizeof *nf);
    pr.f[pr.nf].path = _wcsdup(path);
    pr.f[pr.nf].u8 = pr_u8(path);
    return pr.nf++;
}
static void pr_scan_file(const WCHAR *path)
{
    ITypeLib *tl = 0;
    if (FAILED(pr_LoadTypeLibEx(path, REGKIND_NONE, &tl)) || !tl) return;
    BSTR lib = 0;
    ITypeLib_GetDocumentation(tl, -1, &lib, 0, 0, 0);
    char *libu = pr_u8(lib);
    int fi = -1;
    UINT n = ITypeLib_GetTypeInfoCount(tl);
    for (UINT i = 0; i < n; i++) {
        TYPEKIND k;
        if (FAILED(ITypeLib_GetTypeInfoType(tl, i, &k)) || k != TKIND_COCLASS) continue;
        ITypeInfo *ti = 0;
        if (FAILED(ITypeLib_GetTypeInfo(tl, i, &ti)) || !ti) continue;
        TYPEATTR *ta = 0;
        if (SUCCEEDED(ITypeInfo_GetTypeAttr(ti, &ta)) && ta) {
            if (ta->wTypeFlags & (TYPEFLAG_FCANCREATE | TYPEFLAG_FCONTROL)) {   /* (a control: FCONTROL only) */
                BSTR cn = 0;
                ITypeLib_GetDocumentation(tl, (INT)i, &cn, 0, 0, 0);
                char *cu = pr_u8(cn);
                if (fi < 0) fi = pr_file_of(path);
                pr_cls *nc = fi < 0 ? 0 : (pr_cls *)realloc(pr.c, sizeof *nc * (size_t)(pr.nc + 1));
                if (nc && libu && cu) {
                    pr.c = nc;
                    size_t L = strlen(libu) + strlen(cu) + 2;
                    char *low = (char *)malloc(L);
                    if (low) {
                        snprintf(low, L, "%s.%s", libu, cu);
                        char g[64]; pr_guid(&ta->guid, g);
                        vb_probe_trace("  %s %s in %s", low, g, pr.f[fi].u8);
                        pr_lower(low);
                        pr.c[pr.nc].low = low; pr.c[pr.nc].clsid = ta->guid; pr.c[pr.nc].file = fi; pr.nc++;
                    }
                }
                free(cu);
                if (cn) ole.SysFreeString(cn);
            }
            ITypeInfo_ReleaseTypeAttr(ti, ta);
        }
        ITypeInfo_Release(ti);
    }
    free(libu);
    if (lib) ole.SysFreeString(lib);
    ITypeLib_Release(tl);
}
static int pr_skip(const WCHAR *name)
{
    /* (the DLLs of the program's runtime and of Qt: no classes, not worth opening) */
    static const WCHAR *const pre[] = { L"qt5", L"qt6", L"libgcc_", L"libstdc++", L"libwinpthread", L"vbrt.", L"vbdb.",
                                        L"vbforms.", L"vbweb.", L"msvbvm", L"api-ms-", L"icu", L"d3dcompiler", 0 };
    for (int i = 0; pre[i]; i++) if (!_wcsnicmp(name, pre[i], wcslen(pre[i]))) return 1;
    return 0;
}
static void pr_build(void)
{
    if (pr.built && pr.gen == vb_probe_gen()) return;
    for (int i = 0; i < pr.nc; i++) free(pr.c[i].low);
    free(pr.c); pr.c = 0; pr.nc = 0;
    pr.built = 1; pr.gen = vb_probe_gen();
    if (!pr_LoadTypeLibEx) {
        FARPROC fp = GetProcAddress(GetModuleHandleA("oleaut32.dll"), "LoadTypeLibEx");
        memcpy(&pr_LoadTypeLibEx, &fp, sizeof fp);
        if (!pr_LoadTypeLibEx) return;
    }
    int nfo = vb_probe_count();
    for (int i = 0; i < nfo; i++) {
        WCHAR dir[1024], pat[1100];
        if (MultiByteToWideChar(CP_UTF8, 0, vb_probe_folder(i), -1, dir, 1024) <= 0) continue;
        _snwprintf(pat, 1100, L"%ls\\*", dir); pat[1099] = 0;
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(pat, &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        vb_probe_trace("scan %s", vb_probe_folder(i));
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            size_t L = wcslen(fd.cFileName);
            if (L < 5 || (_wcsicmp(fd.cFileName + L - 4, L".dll") && _wcsicmp(fd.cFileName + L - 4, L".ocx"))) continue;
            if (pr_skip(fd.cFileName)) continue;
            WCHAR full[1400];
            _snwprintf(full, 1400, L"%ls\\%ls", dir, fd.cFileName); full[1399] = 0;
            pr_scan_file(full);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
}
static const pr_cls *pr_by_progid(const WCHAR *w)
{
    pr_build();
    char b[512];
    if (!pr.nc || WideCharToMultiByte(CP_UTF8, 0, w, -1, b, sizeof b, 0, 0) <= 0) return 0;
    pr_lower(b);
    char *d1 = strchr(b, '.'), *d2 = strrchr(b, '.');     /* "Lib.Class.1": the version does not matter */
    if (d1 && d2 != d1 && isdigit((unsigned char)d2[1])) *d2 = 0;
    for (int i = 0; i < pr.nc; i++) if (!strcmp(pr.c[i].low, b)) return &pr.c[i];
    return 0;
}
static const pr_cls *pr_by_clsid(REFCLSID cl)
{
    pr_build();
    for (int i = 0; i < pr.nc; i++) if (IsEqualGUID(&pr.c[i].clsid, cl)) return &pr.c[i];
    return 0;
}
static HRESULT pr_classobj(const pr_cls *c, REFIID iid, void **pv)
{
    pr_file *f = &pr.f[c->file];
    if (!f->mod) {
        f->mod = LoadLibraryExW(f->path, 0, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!f->mod) {
            DWORD e = GetLastError();
            vb_probe_trace("cannot load %s (error %lu)", f->u8, (unsigned long)e);
            return HRESULT_FROM_WIN32(e);
        }
        FARPROC fp = GetProcAddress(f->mod, "DllGetClassObject");
        memcpy(&f->gco, &fp, sizeof fp);
        vb_probe_trace("loaded %s", f->u8);
    }
    if (!f->gco) return REGDB_E_CLASSNOTREG;
    return f->gco(&c->clsid, iid, pv);
}
static HRESULT pr_create(const pr_cls *c, LPUNKNOWN outer, REFIID iid, void **pv)
{
    IClassFactory *cf = 0;
    HRESULT hr = pr_classobj(c, &pr_IID_IClassFactory, (void **)&cf);
    if (FAILED(hr) || !cf) return FAILED(hr) ? hr : E_FAIL;
    hr = IClassFactory_CreateInstance(cf, outer, iid, pv);
    IClassFactory_Release(cf);
    vb_probe_trace("%s from %s: %08lX", c->low, pr.f[c->file].u8, (unsigned long)hr);
    return hr;
}
/* a class the registry cannot make: not registered, or its file missing */
static int pr_regmiss(HRESULT hr)
{
    return hr == REGDB_E_CLASSNOTREG || hr == (HRESULT)0x800401F3 || hr == (HRESULT)0x8007007E ||
           hr == (HRESULT)0x80070002 || hr == (HRESULT)0x80070003 || hr == CO_E_DLLNOTFOUND;
}
static HRESULT WINAPI pr_CLSIDFromProgID(LPCOLESTR w, LPCLSID cl)
{
    const pr_cls *c;
    if (vb_probe_files_first() && (c = pr_by_progid(w)) != 0) { *cl = c->clsid; return S_OK; }
    HRESULT hr = real_CLSIDFromProgID(w, cl);
    if (SUCCEEDED(hr)) return hr;
    if ((c = pr_by_progid(w)) != 0) { *cl = c->clsid; return S_OK; }
    return hr;
}
static HRESULT WINAPI pr_CoGetClassObject(REFCLSID cl, DWORD ctx, COSERVERINFO *si, REFIID iid, LPVOID *pv)
{
    const pr_cls *c;
    if (si || !(ctx & CLSCTX_INPROC_SERVER)) return real_CoGetClassObject(cl, ctx, si, iid, pv);
    if (vb_probe_files_first() && (c = pr_by_clsid(cl)) != 0) return pr_classobj(c, iid, pv);
    HRESULT hr = real_CoGetClassObject(cl, ctx, si, iid, pv);
    if (FAILED(hr) && pr_regmiss(hr) && (c = pr_by_clsid(cl)) != 0) return pr_classobj(c, iid, pv);
    return hr;
}
static HRESULT WINAPI pr_CoCreateInstance(REFCLSID cl, LPUNKNOWN outer, DWORD ctx, REFIID iid, LPVOID *pv)
{
    const pr_cls *c;
    if (!(ctx & CLSCTX_INPROC_SERVER)) return real_CoCreateInstance(cl, outer, ctx, iid, pv);
    if (vb_probe_files_first() && (c = pr_by_clsid(cl)) != 0) return pr_create(c, outer, iid, pv);
    HRESULT hr = real_CoCreateInstance(cl, outer, ctx, iid, pv);
    if (FAILED(hr) && pr_regmiss(hr) && (c = pr_by_clsid(cl)) != 0) return pr_create(c, outer, iid, pv);
    return hr;
}
/* LinBASIC.Components.Find on Windows: the file of a ProgID of the folders */
static const char *pr_find(const char *progid)
{
    WCHAR w[512];
    if (MultiByteToWideChar(CP_UTF8, 0, progid, -1, w, 512) <= 0) return 0;
    const pr_cls *c = pr_by_progid(w);
    return c ? pr.f[c->file].u8 : 0;
}
static void pr_hook(void)                       /* (ole_load) */
{
    real_CoCreateInstance = ole.CoCreateInstance; ole.CoCreateInstance = pr_CoCreateInstance;
    real_CLSIDFromProgID = ole.CLSIDFromProgID; ole.CLSIDFromProgID = pr_CLSIDFromProgID;
    real_CoGetClassObject = ole.CoGetClassObject; ole.CoGetClassObject = pr_CoGetClassObject;
    vb_probe_find_hook_win = pr_find;
}
