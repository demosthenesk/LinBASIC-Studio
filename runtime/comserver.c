/* comserver.c - the COM server of an ActiveX DLL made by LinBASIC Studio (Phase 21, Windows only).
 *
 * The compiler describes the server (vb_comsrv_def: the public classes, their CLSIDs and the IIDs of their dual
 * interfaces, the type library, which is the resource TYPELIB 1 of the DLL) and makes the vtables of the interfaces
 * (cgen own_vtable -> com.c vb_comvt_call). Here:
 *   - DllGetClassObject: a class factory for each creatable class; CreateInstance makes the object as
 *     CreateObject of the program would (component.c: Sub Main of the project before its first object), and gives
 *     the interface the client asks for (com.c: the CCW of the object and its tear-offs);
 *   - DllRegisterServer / DllUnregisterServer: the keys VB6 writes (oracle DEV-21/axdll reg1.txt): ProgID, CLSID with
 *     InprocServer32 (ThreadingModel Apartment), ProgID, VERSION, TypeLib, Programmable, Implemented Categories; the type
 *     library by RegisterTypeLib. In HKEY_CLASSES_ROOT, or for the user alone (HKCU\Software\Classes) when that is not
 *     allowed or asked for (DllInstall with "user": regsvr32 /n /i:user);
 *   - DllCanUnloadNow: S_FALSE (the runtime stays loaded with the process, as the objects of a client may outlive
 *     any count of ours).
 * The runtime starts on the first call (vb_init with the path of the DLL: App.Path, App.EXEName).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception. */
#ifdef _WIN32
/* LB_SRV_STUB: the object of build-dll-win.sh for the servers that tcc links (the Windows IDE): the entries of the DLL
   are then lb_srv_*, which the stub the compiler writes exports under their names (tcc exports only its own) */
#ifdef LB_SRV_STUB
#define DllGetClassObject lb_impl_DllGetClassObject
#define DllCanUnloadNow lb_impl_DllCanUnloadNow
#define DllRegisterServer lb_impl_DllRegisterServer
#define DllUnregisterServer lb_impl_DllUnregisterServer
#define DllInstall lb_impl_DllInstall
#define DllMain lb_impl_DllMain
#endif
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <olectl.h>
#define VB_WINDOWS_VT
#include "vbrt.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#ifdef LB_SRV_STUB
#define SRV_ERR ((FILE *)0)                     /* (a server of tcc: msvcrt's stderr is not mingw's; no traces there) */
#else
#define SRV_ERR stderr
#endif

extern const vb_comsrv vb_comsrv_def;          /* the compiler's */
extern VB_IMPORT int vb_com_own_default;        /* com.c (VB_IMPORT: in vbrt.dll for a server of tcc) */
vb_i32 vb_com_server_qi(vbobj o, const void *riid, void **pv);
vbobj vb_component_create(const char *low, int *found);
void vb_err_clear_pending(void);
vb_i32 vb_com_error_out(void);   /* com.c: the pending error as the HRESULT and IErrorInfo of a call */
char *vb_com_stack_enter(unsigned long *tid);   /* com.c: the stack of the client's thread, one call at a time */
void vb_com_stack_leave(char *old, unsigned long tid);

static HMODULE self_module;
static char self_path[MAX_PATH];
static int started;
static LONG locks;
static int is_exe;                              /* an ActiveX EXE (vb_comsrv_exe_main) */
static int exe_argc; static char **exe_argv;
static LONG exe_objects;                        /* the objects of the program the clients have (CCWs) */
static int exe_served;
extern VB_IMPORT void (*vb_com_ccw_count_hook)(int delta);
#ifdef VB_UDOC
static LONG dll_objects;                        /* an ActiveX Document DLL: the objects the clients have (CCWs) */
static int dll_unloaded;                        /* its module state reset since (its last object went, Phase 56b) */
static DWORD dll_thread;                        /* the thread of the runtime (the container's STA) */
static void dll_count(int delta)
{
    if (delta > 0) { InterlockedIncrement(&dll_objects); dll_unloaded = 0; return; }
    /* the last object of the project goes: VB6's runtime ends the project's data then (its module variables, the
       objects they hold - their Class_Terminate -, Sub Main again before the next object): VB-TESTS/DEV-56/b t5 in
       IE 11, which asks DllCanUnloadNow only when it ends (our trace, b/ll32) */
    if (InterlockedDecrement(&dll_objects) <= 0 && !dll_unloaded && GetCurrentThreadId() == dll_thread) {
        dll_unloaded = 1;
        vbf_udoc_unload();
        vb_err_clear_pending();
    }
}
#endif

#ifdef VB_APT_COPIES
static int apt_copy;                            /* this image is the copy of one thread (apt_for) */
static void apt_thread_gone(DWORD tid);
#endif
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID res)
{
    (void)res;
    if (reason == DLL_PROCESS_ATTACH) {
        self_module = h;
        GetModuleFileNameA(h, self_path, sizeof self_path);
#ifdef VB_APT_COPIES
        char orig[MAX_PATH];                    /* (a copy: App.Path, the registry ... are those of the DLL itself) */
        DWORD n = GetEnvironmentVariableA("LINBASIC_APT_COPY", orig, sizeof orig);
        if (n && n < sizeof orig) { apt_copy = 1; lstrcpynA(self_path, orig, sizeof self_path); }
        if (apt_copy) DisableThreadLibraryCalls(h);
#else
        DisableThreadLibraryCalls(h);
#endif
    }
#ifdef VB_APT_COPIES
    else if (reason == DLL_THREAD_DETACH && !apt_copy) apt_thread_gone(GetCurrentThreadId());
#endif
    return TRUE;
}

#ifdef LB_SRV_STUB
/* a server of tcc (its stub's constructor, lbvc SERVER_STUB): it stays loaded once loaded - its classes are in vbrt.dll,
   which a LinBASIC program that loads it shares, and FreeLibrary would leave them there without their code (FtaGuy's
   LayeredImageSDK: a host of LinBASIC that rejected a plugin of LinBASIC and freed it crashed later) */
void lb_srv_pin(void)
{
    HMODULE h = 0;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCSTR)(void *)&lb_srv_pin, &h);
}
#endif
/* the server's own file (DllMain may not have run: a server linked by tcc) */
static void self_init(void)
{
    if (self_module) return;
    HMODULE h = 0;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)(void *)&self_init, &h) && h) {
        self_module = h;
        GetModuleFileNameA(h, self_path, sizeof self_path);
    }
}
/* the type library: in the file (a resource, as VB6's), or a .tlb of the same name next to it (a server made by
   tcc, which links no resources) */
static HRESULT own_typelib(ITypeLib **tl, WCHAR *used, int n)
{
    WCHAR wpath[MAX_PATH];
    self_init();
    GetModuleFileNameW(self_module, wpath, MAX_PATH);
    HRESULT hr = LoadTypeLibEx(wpath, REGKIND_NONE, tl);
    if (SUCCEEDED(hr)) { if (used) lstrcpynW(used, wpath, n); return hr; }
    WCHAR *dot = wcsrchr(wpath, L'.'), *sl = wcsrchr(wpath, L'\\');
    if (dot && (!sl || dot > sl)) lstrcpyW(dot, L".tlb"); else lstrcatW(wpath, L".tlb");
    hr = LoadTypeLibEx(wpath, REGKIND_NONE, tl);
    if (SUCCEEDED(hr) && used) lstrcpynW(used, wpath, n);
    return hr;
}

static int guid_of(const char *s, GUID *g)
{
    WCHAR w[64];
    return s && MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 64) > 0 && SUCCEEDED(CLSIDFromString(w, g));
}

/* IDispatch::GetTypeInfo of the objects (com.c): the interface in the DLL's own type library */
extern VB_IMPORT void *(*vb_com_typeinfo_hook)(const char *iid);
static ITypeLib *own_lib;
static void *own_typeinfo(const char *iid)
{
    GUID g;
    if (!own_lib && FAILED(own_typelib(&own_lib, 0, 0))) own_lib = 0;
    ITypeInfo *ti = 0;
    if (!own_lib || !guid_of(iid, &g) || FAILED(ITypeLib_GetTypeInfoOfGuid(own_lib, &g, &ti))) return 0;
    TYPEATTR *ta = 0;                           /* an earlier IID (Class___v0, an alias): the interface it names */
    if (SUCCEEDED(ITypeInfo_GetTypeAttr(ti, &ta)) && ta) {
        ITypeInfo *to = 0;
        if (ta->typekind == TKIND_ALIAS && ta->tdescAlias.vt == VT_USERDEFINED &&
            SUCCEEDED(ITypeInfo_GetRefTypeInfo(ti, ta->tdescAlias.hreftype, &to)) && to) {
            ITypeInfo_ReleaseTypeAttr(ti, ta);
            ITypeInfo_Release(ti);
            return to;
        }
        ITypeInfo_ReleaseTypeAttr(ti, ta);
    }
    return ti;
}

/* the IID of the events (__Class) of a class of the server (com.c: its connection point) */
extern VB_IMPORT const char *(*vb_com_evt_iid_hook)(const vb_class *cls);
static const char *own_evt_iid(const vb_class *cls)
{
    for (int i = 0; i < vb_comsrv_def.n; i++)
        if (cls && cls->name && !_stricmp(cls->name, vb_comsrv_def.classes[i].name)) return vb_comsrv_def.classes[i].evt_iid;
    return 0;
}

extern VB_IMPORT int (*vb_com_evt_old_hook)(const vb_class *cls, const void *iid);
static int own_evt_old(const vb_class *cls, const void *riid)
{
    for (int i = 0; i < vb_comsrv_def.n; i++) {
        const vb_comsrv_class *c = &vb_comsrv_def.classes[i];
        if (!cls || !cls->name || _stricmp(cls->name, c->name) || !c->evt_old) continue;
        for (const char *p = c->evt_old; *p; ) {
            char one[64]; int k = 0;
            while (*p && *p != ';' && k < 63) one[k++] = *p++;
            one[k] = 0;
            if (*p == ';') p++;
            GUID g;
            if (guid_of(one, &g) && IsEqualGUID((const GUID *)riid, &g)) return 1;
        }
    }
    return 0;
}

/* IProvideClassInfo of an object (com.c): the coclass of its class */
extern VB_IMPORT void *(*vb_com_classinfo_hook)(const vb_class *cls);
static void *own_classinfo(const vb_class *cls)
{
    for (int i = 0; i < vb_comsrv_def.n; i++)
        if (cls && cls->name && !_stricmp(cls->name, vb_comsrv_def.classes[i].name))
            return own_typeinfo(vb_comsrv_def.classes[i].clsid);
    return 0;
}

/* a run of the IDE (F5 of the ActiveX project): the IDE writes the name of its pipe into <server>.dbg next to the
   server it made with the hooks of its debugger; the server's code then breaks in the IDE, in whatever program
   calls it (vb_dbg_init of the registration, VBRT_DEBUG) */
static void debugger(void)
{
    char p[MAX_PATH + 8], line[512];
    if (is_exe && getenv("VBRT_DEBUG")) return;
    snprintf(p, sizeof p, "%s.dbg", self_path);
    FILE *f = fopen(p, "r");
    if (!f) return;
    if (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (*line) {
            static char env[600];
            snprintf(env, sizeof env, "VBRT_DEBUG=%s", line);
            _putenv(env);
            vb_dbg_server = 1;
            self_init();
            vb_ec_home = (void *)self_module;    /* (Edit and Continue: the functions of a change are its own) */
        }
    }
    fclose(f);
}

/* ---------------------------------------------------------------- the WebClasses of an IIS Application (Phase 57)
 * VB6's .asp gives the request to the WebClassManager of mswcrun.dll (ProcessNoStateWebClass /
 * ProcessRetainInstanceWebClass), which makes the WebClass (CreateObject of its ProgID) and calls its
 * IProcessWebClass::Process(Server, Application, Session, Request, Response) - the interface of mswcrun's type library
 * VB6's WebClass objects have. Here it is a tear-off of the object; the request runs in webclass.c with IIS's objects.
 * wc-trace.txt next to the DLL (when it is there): what the manager asks. */
typedef struct pwcvt {
    HRESULT (STDMETHODCALLTYPE *qi)(void *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *addref)(void *);
    ULONG (STDMETHODCALLTYPE *release)(void *);
    HRESULT (STDMETHODCALLTYPE *process)(void *, IDispatch *, IDispatch *, IDispatch *, IDispatch *, IDispatch *);
} pwcvt;
typedef struct pwc { const pwcvt *vtbl; IUnknown *outer; vbobj obj; LONG refs; } pwc;
static const IID IID_IProcessWebClass_ = { 0xB0CC5081, 0xBE92, 0x11D1, { 0x8D, 0x11, 0x00, 0x00, 0xF8, 0x75, 0x6A, 0x3E } };
static vb_i32 (*wc_prev_qi)(vbobj o, void *identity, const void *riid, void **pv);
extern VB_IMPORT vb_i32 (*vb_com_qi_hook)(vbobj o, void *identity, const void *riid, void **pv);
static void wc_trace(const char *fmt, ...)
{
    char p[MAX_PATH + 32];
    snprintf(p, sizeof p, "%s", self_path);
    char *sl = strrchr(p, '\\');
    if (!sl) return;
    strcpy(sl + 1, "wc-trace.txt");
    if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES) return;
    FILE *f = fopen(p, "a");
    if (!f) return;
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fputc('\n', f); fclose(f);
}
static HRESULT STDMETHODCALLTYPE pwc_qi(void *This, REFIID riid, void **pv)
{
    pwc *t = (pwc *)This;
    if (IsEqualGUID(riid, &IID_IProcessWebClass_)) { *pv = This; InterlockedIncrement(&t->refs); return S_OK; }
    return IUnknown_QueryInterface(t->outer, riid, pv);
}
static ULONG STDMETHODCALLTYPE pwc_addref(void *This) { return (ULONG)InterlockedIncrement(&((pwc *)This)->refs); }
static ULONG STDMETHODCALLTYPE pwc_release(void *This)
{
    pwc *t = (pwc *)This;
    LONG n = InterlockedDecrement(&t->refs);
    if (!n) { IUnknown *o = t->outer; free(t); IUnknown_Release(o); }
    return (ULONG)n;
}
static vbobj pwc_wrap(IDispatch *d) { if (!d) return 0; IDispatch_AddRef(d); return vb_com_from_unk(d); }
static HRESULT STDMETHODCALLTYPE pwc_process(void *This, IDispatch *srv, IDispatch *app, IDispatch *ses, IDispatch *req, IDispatch *resp)
{
    pwc *t = (pwc *)This;
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);   /* (a thread of ASP's pool: com.c) */
    vb_i32 m = vb_mark();
    vbs src = { 0, 0, 0 }, desc = { 0, 0, 0 };
    int info = 0, leak = 0;
    wc_trace("Process (%s)", t->obj && t->obj->cls ? t->obj->cls->name : "?");
    vb_i32 hr = vb_wc_process_com(t->obj, pwc_wrap(srv), pwc_wrap(app), pwc_wrap(ses), pwc_wrap(req), pwc_wrap(resp),
                                  &src, &desc, &info, &leak);
    if (hr && info) {                           /* (an error of EndRequest: ASP shows its source and text) */
        ICreateErrorInfo *ce = 0;
        if (SUCCEEDED(CreateErrorInfo(&ce)) && ce) {
            BSTR bs = SysAllocStringLen((const OLECHAR *)src.p, (UINT)src.len), bd = SysAllocStringLen((const OLECHAR *)desc.p, (UINT)desc.len);
            ICreateErrorInfo_SetSource(ce, bs); ICreateErrorInfo_SetDescription(ce, bd);
            IErrorInfo *ei = 0;
            if (SUCCEEDED(ICreateErrorInfo_QueryInterface(ce, &IID_IErrorInfo, (void **)&ei)) && ei) { SetErrorInfo(0, ei); IErrorInfo_Release(ei); }
            ICreateErrorInfo_Release(ce); SysFreeString(bs); SysFreeString(bd);
        }
    } else SetErrorInfo(0, 0);
    vb_err_clear_pending();
    vb_release(m);
    if (leak) IUnknown_AddRef(t->outer);       /* (VB6's runtime never releases such a WebClass: no Terminate) */
    wc_trace("Process -> %08lx", (unsigned long)hr);
    vb_com_stack_leave(slim, stid);
    return (HRESULT)hr;
}
static const pwcvt pwc_vtbl = { pwc_qi, pwc_addref, pwc_release, pwc_process };
static const vb_comsrv_class *wc_class_of(vbobj o)
{
    o = vb_oid(o);
    if (!o || !o->cls || !o->cls->name) return 0;
    for (int i = 0; i < vb_comsrv_def.n; i++)
        if (!_stricmp(o->cls->name, vb_comsrv_def.classes[i].name)) return &vb_comsrv_def.classes[i];
    return 0;
}
static vb_i32 wc_qi(vbobj o, void *identity, const void *riid, void **pv)
{
    const vb_comsrv_class *c = wc_class_of(o);
    if (c && (c->flags & VBC_WEBCLASS)) {
        if (IsEqualGUID((REFIID)riid, &IID_IProcessWebClass_)) {
            pwc *t = (pwc *)calloc(1, sizeof *t);
            if (!t) return E_OUTOFMEMORY;
            t->vtbl = &pwc_vtbl; t->outer = (IUnknown *)identity; t->obj = o; t->refs = 1;
            IUnknown_AddRef(t->outer);
            *pv = t;
            return S_OK;
        }
        const GUID *g = (const GUID *)riid;
        wc_trace("QueryInterface {%08lX-%04X-%04X-...} of %s", (unsigned long)g->Data1, g->Data2, g->Data3, c->name);
    }
    return wc_prev_qi ? wc_prev_qi(o, identity, riid, pv) : E_NOINTERFACE;
}

static void start(void)
{
    if (started) return;
    started = 1;
    static char *argv[2];
    argv[0] = self_path;
    if (!is_exe && !getenv("QT_PLUGIN_PATH")) {  /* a DLL with forms: the plugins of Qt next to it, not the client's */
        static char env[MAX_PATH + 32];
        snprintf(env, sizeof env, "QT_PLUGIN_PATH=%s", self_path);
        char *sl = strrchr(env, '\\');
        if (sl) { *sl = 0; _putenv(env); }
    }
    if (is_exe) vb_init(exe_argc, exe_argv); else vb_init(1, argv);
    if (!is_exe) vb_app_in_dll = 1;   /* App.Path: the DLL's folder, as VB6 */
    /* App.NonModalAllowed: a DLL / .ocx shows a modeless form only in a host that has VB's runtime (VB6: error 406
       in cscript, oracle DEV-21/frmsrv) */
    if (!is_exe) vb_nonmodal_allowed = GetModuleHandleA("msvbvm60.dll") || GetModuleHandleA("msvbvm50.dll");
    vb_com_own_default = 1;
    vb_com_typeinfo_hook = own_typeinfo;
    vb_com_evt_iid_hook = own_evt_iid;
    vb_com_evt_old_hook = own_evt_old;
    vb_com_classinfo_hook = own_classinfo;
#ifdef VB_OCX
    { void vb_ocxsrv_start(void); vb_ocxsrv_start(); }   /* an .ocx: the OLE interfaces of its user controls */
#endif
#ifdef VB_UDOC
    { void vb_udocsrv_start(void); vb_udocsrv_start(); }   /* an ActiveX Document DLL / EXE: IOleDocument ... (Phase 56) */
    if (!is_exe) {                              /* (Phase 56b: the objects of the clients - the last one ends the project data) */
        dll_thread = GetCurrentThreadId();
        vb_com_ccw_count_hook = dll_count;
    }
#endif
#ifdef VB_DHTML
    { void vb_dhtmlsrv_start(void); vb_dhtmlsrv_start(); }   /* a DHTML Application: its pages' objects in IE (Phase 61) */
#endif
    for (int i = 0; i < vb_comsrv_def.n; i++)  /* the WebClasses of an IIS Application (Phase 57): IProcessWebClass */
        if (vb_comsrv_def.classes[i].flags & VBC_WEBCLASS) { wc_prev_qi = vb_com_qi_hook; vb_com_qi_hook = wc_qi; break; }
    debugger();
    if (vb_comsrv_def.reg) vb_comsrv_def.reg();
}

/* ---------------------------------------------------------------- one apartment per thread (Phase 57b)
 * VB6's ActiveX DLL is apartment-threaded: every thread that makes its objects (ASP's threads under IIS) has its own
 * copy of the project's data - its module variables, Sub Main again in each thread (oracle VB-TESTS/DEV-57/thr: the
 * module counter of Thr57.dll counts per thread) -, and the threads run at the same time. The runtime of LinBASIC is
 * not thread-safe; its DLL gives each thread a whole image of its own instead: the first thread that makes an object
 * keeps this image, another thread gets a copy of the DLL file (%TEMP%\LinBASIC-apt\<name>-<pid>-<n>.dll), loaded
 * for it alone, whose DllGetClassObject makes the objects of that thread. Objects are called on their own thread
 * (ThreadingModel Apartment: COM and ASP see to it), so each image runs on one thread; a client that calls across
 * threads anyway waits for the image's lock (com.c vb_com_stack_enter). A thread that ends gives up its copy (a new
 * thread starts with new data, as in VB6). LINBASIC_APT_COPIES=0: one image for all threads, one call at a time. */
#ifdef VB_APT_COPIES
typedef struct aptc { DWORD tid; HMODULE h; HRESULT (WINAPI *gco)(REFCLSID, REFIID, void **); } aptc;
static aptc *apts; static int napts, capts;
static volatile LONG apt_home;                  /* the thread of this image (0: none yet; -1: it ended) */
static volatile LONG apt_seq;
static CRITICAL_SECTION apt_cs; static volatile LONG apt_cs_state;
static void apt_lock(int on)
{
    if (apt_cs_state != 2) {
        if (InterlockedCompareExchange(&apt_cs_state, 1, 0) == 0) { InitializeCriticalSection(&apt_cs); InterlockedExchange(&apt_cs_state, 2); }
        else while (apt_cs_state != 2) Sleep(0);
    }
    if (on) EnterCriticalSection(&apt_cs); else LeaveCriticalSection(&apt_cs);
}
static int apt_enabled(void)
{
    static int on = -1;
    if (on < 0) { char v[8]; DWORD n = GetEnvironmentVariableA("LINBASIC_APT_COPIES", v, sizeof v); on = !(n && v[0] == '0'); }
    return on;
}
static void apt_thread_gone(DWORD tid)
{
    if (apt_cs_state != 2) return;
    if ((DWORD)apt_home == tid) { InterlockedExchange(&apt_home, -1); return; }
    apt_lock(1);
    for (int i = 0; i < napts; i++) if (apts[i].tid == tid) { apts[i].tid = 0; break; }   /* (its library stays: objects may live on) */
    apt_lock(0);
}
/* the folder of the copies: the temporary folder, else next to the DLL; the copies an ended process left are removed
   (a copy that a process still has loaded cannot be deleted) */
static int apt_dir(char *dir, size_t cap, const char *base)
{
    char t[MAX_PATH];
    DWORD n = GetTempPathA(sizeof t, t);
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 0 && (!n || n >= sizeof t)) continue;
        if (pass == 0) snprintf(dir, cap, "%sLinBASIC-apt", t);
        else { snprintf(dir, cap, "%s", self_path); char *sl = strrchr(dir, '\\'); if (!sl) continue; snprintf(sl, cap - (size_t)(sl - dir), "\\LinBASIC-apt"); }
        CreateDirectoryA(dir, 0);
        DWORD a = GetFileAttributesA(dir);
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) continue;
        char probe[MAX_PATH + 64];
        snprintf(probe, sizeof probe, "%s\\%s-%lu-probe.tmp", dir, base, (unsigned long)GetCurrentProcessId());
        HANDLE h = CreateFileA(probe, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, 0);
        if (h == INVALID_HANDLE_VALUE) continue;
        CloseHandle(h);
        static int swept;
        if (!swept) {
            swept = 1;
            char pat[MAX_PATH + 64]; WIN32_FIND_DATAA fd;
            snprintf(pat, sizeof pat, "%s\\%s-*.dll", dir, base);
            HANDLE fh = FindFirstFileA(pat, &fd);
            if (fh != INVALID_HANDLE_VALUE) {
                do { char f[MAX_PATH + 300]; snprintf(f, sizeof f, "%s\\%s", dir, fd.cFileName); DeleteFileA(f); } while (FindNextFileA(fh, &fd));
                FindClose(fh);
            }
        }
        return 1;
    }
    return 0;
}
static aptc *apt_for(DWORD tid)
{
    aptc *r = 0;
    apt_lock(1);
    for (int i = 0; i < napts; i++) if (apts[i].tid == tid) { r = &apts[i]; break; }
    if (!r) {
        char own[MAX_PATH], base[MAX_PATH], dir[MAX_PATH], copy[MAX_PATH + 64];
        GetModuleFileNameA(self_module, own, sizeof own);
        const char *sl = strrchr(own, '\\');
        snprintf(base, sizeof base, "%s", sl ? sl + 1 : own);
        char *dot = strrchr(base, '.'); if (dot) *dot = 0;
        if (apt_dir(dir, sizeof dir, base)) {
            snprintf(copy, sizeof copy, "%s\\%s-%lu-%ld.dll", dir, base, (unsigned long)GetCurrentProcessId(), (long)InterlockedIncrement(&apt_seq));
            if (CopyFileA(own, copy, FALSE)) {
                SetEnvironmentVariableA("LINBASIC_APT_COPY", self_path);
                HMODULE h = LoadLibraryA(copy);
                SetEnvironmentVariableA("LINBASIC_APT_COPY", 0);
                FARPROC f = h ? GetProcAddress(h, "DllGetClassObject") : 0;
                if (f) {
                    if (napts == capts) { capts = capts ? capts * 2 : 8; apts = (aptc *)realloc(apts, sizeof *apts * (size_t)capts); }
                    r = &apts[napts++];
                    r->tid = tid; r->h = h;
                    memcpy(&r->gco, &f, sizeof f);
                    wc_trace("apartment of thread %lu: %s", (unsigned long)tid, copy);
                } else {
                    if (h) FreeLibrary(h);
                    DeleteFileA(copy);
                }
            }
        }
    }
    apt_lock(0);
    return r;
}
#endif

/* ---------------------------------------------------------------- WebClassRuntime.WebClassManager (Phase 57b)
 * VB6's .asp asks Server.CreateObject("WebClassRuntime.WebClassManager") - mswcrun.dll, which is 32-bit only: a 64-bit
 * IIS application pool (the win64 DLL of LinBASIC) has none. A DLL of LinBASIC with WebClasses brings its own manager
 * under mswcrun's CLSID, registered only where none is (the 64-bit registry of 64-bit Windows; a machine without VB6's
 * runtime): ProcessNoStateWebClass(ProgID, Server, Application, Session, Request, Response) makes the WebClass and
 * calls its IProcessWebClass::Process; ProcessRetainInstanceWebClass(ProgID, SessionName, ...) first takes the
 * WebClass the Session keeps under SessionName (the WebClass puts itself there, webclass.c). The manager lives in the
 * Application (ASP keeps only agile objects there): ThreadingModel Both, the free-threaded marshaler; it keeps no
 * state and does not touch the runtime, so any image (apartment) may serve it on any thread. */
static const CLSID CLSID_WCManager_ = { 0x198887E6, 0xAC76, 0x11D0, { 0xA7, 0x7C, 0x00, 0xA0, 0x24, 0xA5, 0x5A, 0xB0 } };
#define WCM_CLSID "{198887E6-AC76-11D0-A77C-00A024A55AB0}"
typedef struct wcm { const IDispatchVtbl *vtbl; const ISupportErrorInfoVtbl *sei; volatile LONG refs; IUnknown *ftm; } wcm;
static HRESULT STDMETHODCALLTYPE wcm_qi(IDispatch *This, REFIID riid, void **pv)
{
    wcm *m = (wcm *)This;
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IDispatch)) { *pv = This; InterlockedIncrement(&m->refs); return S_OK; }
    if (IsEqualGUID(riid, &IID_ISupportErrorInfo)) { *pv = &m->sei; InterlockedIncrement(&m->refs); return S_OK; }
    if (IsEqualGUID(riid, &IID_IMarshal) && m->ftm) return IUnknown_QueryInterface(m->ftm, riid, pv);
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE wcm_addref(IDispatch *This) { return (ULONG)InterlockedIncrement(&((wcm *)This)->refs); }
static ULONG STDMETHODCALLTYPE wcm_release(IDispatch *This)
{
    wcm *m = (wcm *)This;
    LONG n = InterlockedDecrement(&m->refs);
    if (!n) { if (m->ftm) IUnknown_Release(m->ftm); free(m); }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE wcm_tcount(IDispatch *This, UINT *n) { (void)This; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE wcm_tinfo(IDispatch *This, UINT i, LCID l, ITypeInfo **ti) { (void)This; (void)i; (void)l; *ti = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE wcm_ids(IDispatch *This, REFIID riid, LPOLESTR *names, UINT n, LCID l, DISPID *ids)
{
    (void)This; (void)riid; (void)l;
    HRESULT hr = S_OK;
    for (UINT i = 0; i < n; i++) {
        ids[i] = i == 0 && !_wcsicmp(names[0], L"ProcessNoStateWebClass") ? 1 : i == 0 && !_wcsicmp(names[0], L"ProcessRetainInstanceWebClass") ? 2 : DISPID_UNKNOWN;
        if (ids[i] == DISPID_UNKNOWN) hr = DISP_E_UNKNOWNNAME;
    }
    return hr;
}
static IUnknown *wcm_arg_unk(VARIANT *v)
{
    VARIANT x; VariantInit(&x);
    if (FAILED(VariantCopyInd(&x, v))) return 0;
    IUnknown *u = 0;
    if ((x.vt == VT_DISPATCH || x.vt == VT_UNKNOWN) && x.punkVal) { u = x.punkVal; IUnknown_AddRef(u); }
    VariantClear(&x);
    return u;
}
static BSTR wcm_arg_str(VARIANT *v)
{
    VARIANT x; VariantInit(&x);
    if (FAILED(VariantChangeType(&x, v, 0, VT_BSTR))) return 0;
    return x.bstrVal;                           /* (the caller frees it) */
}
static HRESULT STDMETHODCALLTYPE wcm_invoke(IDispatch *This, DISPID id, REFIID riid, LCID lcid, WORD flags,
                                            DISPPARAMS *dp, VARIANT *res, EXCEPINFO *ei, UINT *argerr)
{
    (void)This; (void)riid; (void)lcid; (void)flags; (void)ei; (void)argerr;
    if (id != 1 && id != 2) return DISP_E_MEMBERNOTFOUND;
    UINT need = id == 1 ? 6 : 7;
    if (!dp || dp->cArgs != need) return DISP_E_BADPARAMCOUNT;
    if (res) VariantInit(res);
    VARIANT *a = dp->rgvarg;                    /* (the arguments are in reverse order) */
    BSTR progid = wcm_arg_str(&a[need - 1]), sname = id == 2 ? wcm_arg_str(&a[need - 2]) : 0;
    IDispatch *o[5] = { 0, 0, 0, 0, 0 };        /* Server, Application, Session, Request, Response */
    for (int i = 0; i < 5; i++) {
        IUnknown *u = wcm_arg_unk(&a[4 - i]);
        if (u) { IUnknown_QueryInterface(u, &IID_IDispatch, (void **)&o[i]); IUnknown_Release(u); }
    }
    HRESULT hr = S_OK;
    IUnknown *wc = 0;
    if (id == 2 && o[2] && sname) {             /* the WebClass the Session keeps */
        VARIANT k, r; VariantInit(&r);
        k.vt = VT_BSTR; k.bstrVal = sname;
        DISPPARAMS p = { &k, 0, 1, 0 };
        if (SUCCEEDED(IDispatch_Invoke(o[2], DISPID_VALUE, &IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET, &p, &r, 0, 0)))
            wc = wcm_arg_unk(&r);
        VariantClear(&r);
    }
    if (!wc) {
        CLSID c;
        hr = progid ? CLSIDFromProgID(progid, &c) : E_INVALIDARG;
        if (SUCCEEDED(hr)) hr = CoCreateInstance(&c, 0, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER, &IID_IUnknown, (void **)&wc);
    }
    if (SUCCEEDED(hr) && wc) {
        pwc *p = 0;
        hr = IUnknown_QueryInterface(wc, &IID_IProcessWebClass_, (void **)&p);
        if (SUCCEEDED(hr) && p) {
            hr = p->vtbl->process(p, o[0], o[1], o[2], o[3], o[4]);   /* (its error info stays for the script) */
            p->vtbl->release(p);
        }
    }
    if (wc) IUnknown_Release(wc);
    for (int i = 0; i < 5; i++) if (o[i]) IDispatch_Release(o[i]);
    SysFreeString(progid); SysFreeString(sname);
    if (FAILED(hr) && ei) {                     /* (as mswcrun: an exception of the call with the source and text of
                                                   the WebClass's error object; without one, none: the script's error page
                                                   has VBScript's own text of the number then) */
        memset(ei, 0, sizeof *ei);
        ei->scode = hr;
        IErrorInfo *e = 0;
        if (GetErrorInfo(0, &e) == S_OK && e) {
            IErrorInfo_GetSource(e, &ei->bstrSource);
            IErrorInfo_GetDescription(e, &ei->bstrDescription);
            IErrorInfo_Release(e);
        }
        return DISP_E_EXCEPTION;
    }
    return hr;
}
static const IDispatchVtbl wcm_vtbl = { wcm_qi, wcm_addref, wcm_release, wcm_tcount, wcm_tinfo, wcm_ids, wcm_invoke };
#define WCM_OF_SEI(p) ((IDispatch *)((char *)(p) - sizeof(void *)))
static HRESULT STDMETHODCALLTYPE wcms_qi(ISupportErrorInfo *This, REFIID riid, void **pv) { return wcm_qi(WCM_OF_SEI(This), riid, pv); }
static ULONG STDMETHODCALLTYPE wcms_addref(ISupportErrorInfo *This) { return wcm_addref(WCM_OF_SEI(This)); }
static ULONG STDMETHODCALLTYPE wcms_release(ISupportErrorInfo *This) { return wcm_release(WCM_OF_SEI(This)); }
static HRESULT STDMETHODCALLTYPE wcms_supports(ISupportErrorInfo *This, REFIID riid) { (void)This; return IsEqualGUID(riid, &IID_IDispatch) ? S_OK : S_FALSE; }
static const ISupportErrorInfoVtbl wcm_sei_vtbl = { wcms_qi, wcms_addref, wcms_release, wcms_supports };
static HRESULT STDMETHODCALLTYPE wcmf_qi(IClassFactory *This, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IClassFactory)) { *pv = This; return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE wcmf_addref(IClassFactory *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE wcmf_release(IClassFactory *This) { (void)This; return 1; }
static HRESULT STDMETHODCALLTYPE wcmf_create(IClassFactory *This, IUnknown *outer, REFIID riid, void **pv)
{
    (void)This;
    *pv = 0;
    if (outer) return CLASS_E_NOAGGREGATION;
    wcm *m = (wcm *)calloc(1, sizeof *m);
    if (!m) return E_OUTOFMEMORY;
    m->vtbl = &wcm_vtbl; m->sei = &wcm_sei_vtbl; m->refs = 1;
    CoCreateFreeThreadedMarshaler((IUnknown *)m, &m->ftm);
    HRESULT hr = wcm_qi((IDispatch *)m, riid, pv);
    wcm_release((IDispatch *)m);
    return hr;
}
static HRESULT STDMETHODCALLTYPE wcmf_lock(IClassFactory *This, BOOL lock) { (void)This; (void)lock; return S_OK; }
static const IClassFactoryVtbl wcmf_vtbl = { wcmf_qi, wcmf_addref, wcmf_release, wcmf_create, wcmf_lock };
static const struct { const IClassFactoryVtbl *vtbl; } wcm_factory = { &wcmf_vtbl };
static int has_webclass(void)
{
    for (int i = 0; i < vb_comsrv_def.n; i++) if (vb_comsrv_def.classes[i].flags & VBC_WEBCLASS) return 1;
    return 0;
}

/* ---------------------------------------------------------------- the class factory */
typedef struct factory { const IClassFactoryVtbl *vtbl; const vb_comsrv_class *cls; } factory;

/* (the factories are static: their references are not counted; locks: IClassFactory::LockServer only) */
static HRESULT STDMETHODCALLTYPE cf_qi(IClassFactory *This, REFIID riid, void **pv)
{
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IClassFactory)) { *pv = This; return S_OK; }
    *pv = 0; return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE cf_addref(IClassFactory *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE cf_release(IClassFactory *This) { (void)This; return 1; }
static HRESULT cf_make(factory *f, REFIID riid, void **pv);
static HRESULT STDMETHODCALLTYPE cf_create(IClassFactory *This, IUnknown *outer, REFIID riid, void **pv)
{
    factory *f = (factory *)This;
    *pv = 0;
    if (outer) return CLASS_E_NOAGGREGATION;
    start();
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);   /* (the client's thread: com.c) */
    HRESULT hr = cf_make(f, riid, pv);
    vb_com_stack_leave(slim, stid);
    return hr;
}
static HRESULT cf_make(factory *f, REFIID riid, void **pv)
{
    char low[512];
    snprintf(low, sizeof low, "%s.%s", vb_comsrv_def.name, f->cls->name);
    for (char *p = low; *p; p++) *p = (char)tolower((unsigned char)*p);
    int found = 0;
    /* (the new object is a temporary of its own statement: given back here, not to the statement of whatever code
       made it - COM+ makes an object from the server's own call, ObjectContext.CreateInstance, Phase 40) */
    vb_i32 mk = vb_mark();
    vb_persist_defer(f->cls->name);             /* (Phase 67 part 2: its Class_InitProperties on its first call) */
    vbobj o = vb_component_create(low, &found);
    vb_persist_defer(0);
    if (vb_errpend) {                           /* Class_Initialize or Sub Main failed: the error is the client's */
        HRESULT hr = vb_com_error_out();
        vb_release(mk);
        return FAILED(hr) ? hr : E_FAIL;
    }
    if (!o) { vb_release(mk); return found ? E_FAIL : CLASS_E_CLASSNOTAVAILABLE; }
    HRESULT hr = vb_com_server_qi(o, riid, pv);
    if (SUCCEEDED(hr) && o->cls->persist) vb_com_persist_pending(o);
    vb_release(mk);
    return hr;
}
static HRESULT STDMETHODCALLTYPE cf_lock(IClassFactory *This, BOOL lock)
{
    (void)This;
    if (lock) InterlockedIncrement(&locks);
    else if (InterlockedDecrement(&locks) <= 0 && is_exe && exe_served && exe_objects <= 0) PostQuitMessage(0);
    return S_OK;
}
static const IClassFactoryVtbl cf_vtbl = { cf_qi, cf_addref, cf_release, cf_create, cf_lock };
static factory *factories;

HRESULT WINAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void **pv)
{
    self_init();
    *pv = 0;
    if (IsEqualGUID(rclsid, &CLSID_WCManager_) && has_webclass())   /* (Phase 57b: where mswcrun.dll is not) */
        return wcmf_qi((IClassFactory *)&wcm_factory, riid, pv);
#ifdef VB_APT_COPIES
    if (!apt_copy && !is_exe && apt_enabled()) {   /* (Phase 57b: one image for each thread) */
        DWORD me = GetCurrentThreadId();
        InterlockedCompareExchange(&apt_home, (LONG)me, 0);
        if ((DWORD)apt_home != me) {
            aptc *c = apt_for(me);
            if (c && c->gco) return c->gco(rclsid, riid, pv);
        }
    }
#endif
    if (!factories) {
        factories = (factory *)calloc((size_t)(vb_comsrv_def.n ? vb_comsrv_def.n : 1), sizeof *factories);
        if (!factories) return E_OUTOFMEMORY;
        for (int i = 0; i < vb_comsrv_def.n; i++) { factories[i].vtbl = &cf_vtbl; factories[i].cls = &vb_comsrv_def.classes[i]; }
    }
    for (int i = 0; i < vb_comsrv_def.n; i++) {
        GUID g;
        if (!(vb_comsrv_def.classes[i].flags & VBC_CREATABLE) || !guid_of(vb_comsrv_def.classes[i].clsid, &g) ||
            !IsEqualGUID(rclsid, &g))
            continue;
        return cf_qi((IClassFactory *)&factories[i], riid, pv);
    }
    return CLASS_E_CLASSNOTAVAILABLE;
}

#ifdef VB_UDOC
/* Phase 56b: an ActiveX Document DLL. VB6's project data ends with the last object of the project (dll_count); the
   DLL itself stays loaded here (Qt with it): S_FALSE. (IE 11 asks only when it ends: the trace says so.) */
HRESULT WINAPI DllCanUnloadNow(void)
{
    void vb_udocsrv_log(const char *s);
    char t[128];
    snprintf(t, sizeof t, "DllCanUnloadNow: objects %ld, locks %ld", (long)dll_objects, (long)locks);
    vb_udocsrv_log(t);
    return S_FALSE;
}
#else
HRESULT WINAPI DllCanUnloadNow(void) { return S_FALSE; }
#endif

/* ---------------------------------------------------------------- registration */
static HKEY reg_root;                           /* HKEY_CLASSES_ROOT, or HKCU\Software\Classes */

static LONG set_value(const char *key, const char *name, const char *val)
{
    HKEY k;
    LONG r = RegCreateKeyExA(reg_root, key, 0, 0, 0, KEY_WRITE, 0, &k, 0);
    if (r == ERROR_SUCCESS) {
        r = RegSetValueExA(k, name, 0, REG_SZ, (const BYTE *)val, (DWORD)strlen(val) + 1);
        RegCloseKey(k);
    }
    if (r != ERROR_SUCCESS && getenv("VBRT_TRACE") && SRV_ERR) fprintf(SRV_ERR, "comserver: %s [%s]: error %ld\n", key, name, (long)r);
    return r;
}
/* a value of UTF-8 (the description of a class, which the compiler gives in UTF-8) */
static LONG set_value_u8(const char *key, const char *name, const char *val)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, val, -1, 0, 0);
    wchar_t *w = n > 0 ? (wchar_t *)malloc((size_t)n * sizeof *w) : 0;
    if (!w) return set_value(key, name, val);
    MultiByteToWideChar(CP_UTF8, 0, val, -1, w, n);
    HKEY k;
    LONG r = RegCreateKeyExA(reg_root, key, 0, 0, 0, KEY_WRITE, 0, &k, 0);
    if (r == ERROR_SUCCESS) {
        r = RegSetValueExW(k, 0, 0, REG_SZ, (const BYTE *)w, (DWORD)(n * sizeof *w));
        RegCloseKey(k);
    }
    (void)name;
    free(w);
    return r;
}
static LONG make_key(const char *key)
{
    HKEY k;
    LONG r = RegCreateKeyExA(reg_root, key, 0, 0, 0, KEY_WRITE, 0, &k, 0);
    if (r == ERROR_SUCCESS) RegCloseKey(k);
    return r;
}
static void delete_tree(const char *key)
{
    HMODULE adv = GetModuleHandleA("advapi32.dll");
    LONG (WINAPI *del)(HKEY, LPCSTR) = 0;
    FARPROC f = adv ? GetProcAddress(adv, "RegDeleteTreeA") : 0;
    memcpy(&del, &f, sizeof f);
    if (del) { del(reg_root, key); RegDeleteKeyA(reg_root, key); return; }
    /* (no RegDeleteTree: the subkeys one by one) */
    HKEY k;
    if (RegOpenKeyExA(reg_root, key, 0, KEY_READ | KEY_WRITE, &k) != ERROR_SUCCESS) return;
    char sub[512]; DWORD n;
    while (n = sizeof sub, RegEnumKeyExA(k, 0, sub, &n, 0, 0, 0, 0) == ERROR_SUCCESS) {
        char full[1024];
        snprintf(full, sizeof full, "%s\\%s", key, sub);
        delete_tree(full);
    }
    RegCloseKey(k);
    RegDeleteKeyA(reg_root, key);
}

static HRESULT register_classes(void)
{
    const vb_comsrv *s = &vb_comsrv_def;
    char key[512], val[1024], ver[32];
    snprintf(ver, sizeof ver, "%d.%d", (int)s->major, (int)s->minor);
    for (int i = 0; i < s->n; i++) {
        const vb_comsrv_class *c = &s->classes[i];
        char progid[300];
        snprintf(progid, sizeof progid, "%s.%s", s->name, c->name);
        if (c->flags & VBC_PAGE) {              /* a property page: its CLSID only, no ProgID (oracle DEV-21/axocx2 reg2.txt) */
            snprintf(key, sizeof key, "CLSID\\%s", c->clsid);
            LONG r = set_value(key, "", progid);
            if (r != ERROR_SUCCESS) return HRESULT_FROM_WIN32(r);
            snprintf(key, sizeof key, "CLSID\\%s\\InprocServer32", c->clsid);
            set_value(key, "", self_path);
            set_value(key, "ThreadingModel", "Apartment");
            continue;
        }
        /* the default value of the ProgID and of the CLSID: the class's description (VB_Description), else the
           ProgID (oracle DEV-21/axdll reg1.txt, DEV-65/reg/10-regserver.txt) */
        const char *dv = c->desc && *c->desc ? c->desc : progid;
        LONG r = set_value_u8(progid, "", dv);
        if (r != ERROR_SUCCESS) return HRESULT_FROM_WIN32(r);
        snprintf(key, sizeof key, "%s\\Clsid", progid);
        set_value(key, "", c->clsid);
        snprintf(key, sizeof key, "CLSID\\%s", c->clsid);
        set_value_u8(key, "", dv);
        if (!is_exe && !(c->flags & VBC_DOCUMENT)) set_value(key, "AppID", c->clsid);   /* (an ActiveX EXE, a document:
                                                   none, oracle DEV-21/axexe reg2.txt, DEV-56 regq.txt) */
        if (c->flags & VBC_DOCUMENT) {          /* a user document (Phase 56, oracle VB-TESTS/DEV-56 regq.txt) */
            static const char *const cats[] = { "{0DE86A52-2BAA-11CF-A229-00AA003D7352}", "{0DE86A53-2BAA-11CF-A229-00AA003D7352}",
                                                "{0DE86A56-2BAA-11CF-A229-00AA003D7352}", "{0DE86A57-2BAA-11CF-A229-00AA003D7352}",
                                                "{40FC6ED8-2438-11CF-A3DB-080036F12502}" };
            static const BYTE editflags[4] = { 0, 0, 1, 0 }, browserflags[4] = { 0, 0x10, 0, 0 };
            HKEY k;
            if (RegCreateKeyExA(reg_root, progid, 0, 0, 0, KEY_WRITE, 0, &k, 0) == ERROR_SUCCESS) {
                RegSetValueExA(k, "EditFlags", 0, REG_BINARY, editflags, 4);
                RegSetValueExA(k, "BrowserFlags", 0, REG_BINARY, browserflags, 4);
                RegCloseKey(k);
            }
            snprintf(key, sizeof key, "%s\\DocObject", progid);
            set_value(key, "", "8");
            snprintf(key, sizeof key, "CLSID\\%s\\DocObject", c->clsid);
            set_value(key, "", "4");
            snprintf(key, sizeof key, "CLSID\\%s\\DefaultIcon", c->clsid);
            snprintf(val, sizeof val, "%s, 0", self_path);
            set_value(key, "", val);
            for (int k2 = 0; k2 < 5; k2++) {
                snprintf(key, sizeof key, "CLSID\\%s\\Implemented Categories\\%s", c->clsid, cats[k2]);
                make_key(key);
            }
            snprintf(key, sizeof key, "CLSID\\%s\\MiscStatus", c->clsid);
            set_value(key, "", "0");
            snprintf(key, sizeof key, "CLSID\\%s\\MiscStatus\\1", c->clsid);
            set_value(key, "", "131473");
        } else if (c->flags & VBC_CONTROL) {    /* a user control of an .ocx (oracle DEV-21/axocx reg2.txt) */
            static const char *const cats[] = { "{0DE86A52-2BAA-11CF-A229-00AA003D7352}", "{0DE86A53-2BAA-11CF-A229-00AA003D7352}",
                                                "{0DE86A57-2BAA-11CF-A229-00AA003D7352}", "{40FC6ED4-2438-11CF-A3DB-080036F12502}" };
            snprintf(key, sizeof key, "CLSID\\%s\\Control", c->clsid);
            set_value(key, "", "");
            for (int k = 0; k < 4; k++) {
                snprintf(key, sizeof key, "CLSID\\%s\\Implemented Categories\\%s", c->clsid, cats[k]);
                make_key(key);
            }
            snprintf(key, sizeof key, "CLSID\\%s\\MiscStatus", c->clsid);
            set_value(key, "", "0");
            snprintf(key, sizeof key, "CLSID\\%s\\MiscStatus\\1", c->clsid);
            set_value(key, "", "131473");
            snprintf(key, sizeof key, "CLSID\\%s\\ToolboxBitmap32", c->clsid);
            snprintf(val, sizeof val, "%s, %d", self_path, (int)(c->bmp ? c->bmp : 30000));
            set_value(key, "", val);
        } else {
            snprintf(key, sizeof key, "CLSID\\%s\\Implemented Categories\\{40FC6ED5-2438-11CF-A3DB-080036F12502}", c->clsid);
            make_key(key);
            snprintf(key, sizeof key, "CLSID\\%s\\Programmable", c->clsid);
            make_key(key);
        }
        if ((c->flags & VBC_CREATABLE) && is_exe) {   /* an ActiveX EXE: the program, started by COM */
            snprintf(key, sizeof key, "CLSID\\%s\\LocalServer32", c->clsid);
            set_value(key, "", self_path);
        } else if (c->flags & VBC_CREATABLE) {  /* (PublicNotCreatable: no InprocServer32, as VB6) */
            snprintf(key, sizeof key, "CLSID\\%s\\InprocServer32", c->clsid);
            set_value(key, "", self_path);
            set_value(key, "ThreadingModel", "Apartment");
        }
        snprintf(key, sizeof key, "CLSID\\%s\\ProgID", c->clsid);
        set_value(key, "", progid);
        snprintf(key, sizeof key, "CLSID\\%s\\TypeLib", c->clsid);
        set_value(key, "", s->lib_guid);
        snprintf(key, sizeof key, "CLSID\\%s\\VERSION", c->clsid);
        set_value(key, "", ver);
        (void)val;
    }
    return S_OK;
}

/* the type library: RegisterTypeLib (HKCR) or RegisterTypeLibForUser; its interfaces, ProxyStubClsid32 the universal
   marshaler (oleaut32 writes them) */
static HRESULT register_typelib(int user)
{
    WCHAR wpath[MAX_PATH];
    ITypeLib *tl = 0;
    HRESULT hr = own_typelib(&tl, wpath, MAX_PATH);   /* (its path in the registry: the DLL, or the .tlb next to it) */
    if (FAILED(hr)) return hr;
    if (user) {
        HRESULT (WINAPI *rfu)(ITypeLib *, OLECHAR *, OLECHAR *) = 0;
        FARPROC f = GetProcAddress(GetModuleHandleA("oleaut32.dll"), "RegisterTypeLibForUser");
        memcpy(&rfu, &f, sizeof f);
        hr = rfu ? rfu(tl, wpath, 0) : E_NOTIMPL;
    } else hr = RegisterTypeLib(tl, wpath, 0);
    ITypeLib_Release(tl);
    return hr;
}
static void unregister_typelib(int user)
{
    GUID g;
    if (!guid_of(vb_comsrv_def.lib_guid, &g)) return;
    SYSKIND sk = sizeof(void *) == 8 ? SYS_WIN64 : SYS_WIN32;
    if (user) {
        HRESULT (WINAPI *ufu)(REFGUID, WORD, WORD, LCID, SYSKIND) = 0;
        FARPROC f = GetProcAddress(GetModuleHandleA("oleaut32.dll"), "UnRegisterTypeLibForUser");
        memcpy(&ufu, &f, sizeof f);
        if (ufu) ufu(&g, (WORD)vb_comsrv_def.major, (WORD)vb_comsrv_def.minor, 0, sk);
    } else UnRegisterTypeLib(&g, (WORD)vb_comsrv_def.major, (WORD)vb_comsrv_def.minor, 0, sk);
}

/* Interface\{IID}: the name of the class, as VB6 writes it (RegisterTypeLib writes "_CTime") */
static void name_interfaces(void)
{
    for (int i = 0; i < vb_comsrv_def.n; i++) {
        const vb_comsrv_class *c = &vb_comsrv_def.classes[i];
        char key[128];
        snprintf(key, sizeof key, "Interface\\%s", c->iid);
        set_value(key, "", c->name);
        if (c->evt_iid) { snprintf(key, sizeof key, "Interface\\%s", c->evt_iid); set_value(key, "", c->name); }
    }
}

/* WebClassRuntime.WebClassManager (Phase 57b): ours where this registry has no manager (or one of LinBASIC whose file
   is gone); the keys of mswcrun's registration (VB-TESTS/DEV-57 probe2.txt), "LinBASIC" = our file to know it again */
static int get_value(HKEY root, const char *key, const char *name, char *out, DWORD cap)
{
    HKEY k;
    if (RegOpenKeyExA(root, key, 0, KEY_READ, &k) != ERROR_SUCCESS) return 0;
    DWORD t = 0, n = cap - 1;
    LONG r = RegQueryValueExA(k, name, 0, &t, (BYTE *)out, &n);
    RegCloseKey(k);
    if (r != ERROR_SUCCESS || t != REG_SZ) return 0;
    out[n < cap ? n : cap - 1] = 0;
    return 1;
}
static void register_manager(void)
{
    char v[MAX_PATH + 8];
    if (get_value(HKEY_CLASSES_ROOT, "CLSID\\" WCM_CLSID "\\InprocServer32", "", v, sizeof v) && _stricmp(v, self_path)) {
        char mine[MAX_PATH + 8];                /* (HKEY_CLASSES_ROOT: the machine's and the user's, as COM sees them) */
        int ours = get_value(HKEY_CLASSES_ROOT, "CLSID\\" WCM_CLSID, "LinBASIC", mine, sizeof mine);
        if (!ours || GetFileAttributesA(v) != INVALID_FILE_ATTRIBUTES) return;   /* (mswcrun's, or another DLL's that is there) */
    }
    set_value("CLSID\\" WCM_CLSID, "", "WebClassManager");
    set_value("CLSID\\" WCM_CLSID, "LinBASIC", self_path);
    set_value("CLSID\\" WCM_CLSID "\\InprocServer32", "", self_path);
    set_value("CLSID\\" WCM_CLSID "\\InprocServer32", "ThreadingModel", "Both");
    set_value("CLSID\\" WCM_CLSID "\\ProgID", "", "WebClassRuntime.WebClassManager.1");
    set_value("CLSID\\" WCM_CLSID "\\VersionIndependentProgID", "", "WebClassRuntime.WebClassManager");
    make_key("CLSID\\" WCM_CLSID "\\Programmable");
    if (!get_value(HKEY_CLASSES_ROOT, "WebClassRuntime.WebClassManager\\CLSID", "", v, sizeof v)) {   /* (64-bit Windows: the
                                                   ProgID of the 32-bit mswcrun is shared; else ours) */
        set_value("WebClassRuntime.WebClassManager", "", "WebClassManager");
        set_value("WebClassRuntime.WebClassManager", "LinBASIC", self_path);
        set_value("WebClassRuntime.WebClassManager\\CLSID", "", WCM_CLSID);
        set_value("WebClassRuntime.WebClassManager\\CurVer", "", "WebClassRuntime.WebClassManager.1");
        set_value("WebClassRuntime.WebClassManager.1", "", "WebClassManager");
        set_value("WebClassRuntime.WebClassManager.1", "LinBASIC", self_path);
        set_value("WebClassRuntime.WebClassManager.1\\CLSID", "", WCM_CLSID);
    }
}
static void unregister_manager(void)
{
    char v[MAX_PATH + 8];
    if (get_value(reg_root, "CLSID\\" WCM_CLSID, "LinBASIC", v, sizeof v) && !_stricmp(v, self_path)) delete_tree("CLSID\\" WCM_CLSID);
    if (get_value(reg_root, "WebClassRuntime.WebClassManager", "LinBASIC", v, sizeof v) && !_stricmp(v, self_path)) {
        delete_tree("WebClassRuntime.WebClassManager");
        delete_tree("WebClassRuntime.WebClassManager.1");
    }
}

static HKEY user_classes(void)
{
    HKEY k = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\Classes", 0, 0, 0, KEY_ALL_ACCESS, 0, &k, 0) != ERROR_SUCCESS) return 0;
    return k;
}

static HRESULT do_register(int user)
{
    self_init();
    HRESULT hr = E_ACCESSDENIED;
    if (!user) {
        reg_root = HKEY_CLASSES_ROOT;
        hr = register_classes();
        if (SUCCEEDED(hr)) hr = register_typelib(0);
        if (SUCCEEDED(hr)) name_interfaces();
        if (SUCCEEDED(hr) && has_webclass()) register_manager();
        if (getenv("VBRT_TRACE") && SRV_ERR) fprintf(SRV_ERR, "comserver: register (HKCR): 0x%08lx\n", (unsigned long)hr);
        if (SUCCEEDED(hr)) return hr;
    }
    /* for the user alone: asked for, or HKEY_CLASSES_ROOT was not allowed (no administrator) */
    HKEY uk = user_classes();
    if (!uk) return hr;
    reg_root = uk;
    hr = register_classes();
    if (SUCCEEDED(hr)) hr = register_typelib(1);
    if (SUCCEEDED(hr)) name_interfaces();
    if (SUCCEEDED(hr) && has_webclass()) register_manager();
    RegCloseKey(uk);
    return hr;
}

static HRESULT do_unregister(int user)
{
    self_init();
    const vb_comsrv *s = &vb_comsrv_def;
    HKEY uk = user ? user_classes() : 0;
    reg_root = user ? uk : HKEY_CLASSES_ROOT;
    if (!reg_root) return E_FAIL;
    for (int i = 0; i < s->n; i++) {
        char key[512];
        snprintf(key, sizeof key, "%s.%s", s->name, s->classes[i].name);
        delete_tree(key);
        snprintf(key, sizeof key, "CLSID\\%s", s->classes[i].clsid);
        delete_tree(key);
    }
    unregister_typelib(user);
    if (has_webclass()) unregister_manager();
    if (uk) RegCloseKey(uk);
    return S_OK;
}

HRESULT WINAPI DllRegisterServer(void) { return do_register(0); }
HRESULT WINAPI DllUnregisterServer(void)
{
    do_unregister(1);                           /* (both: wherever it was registered) */
    return do_unregister(0);
}
/* ---------------------------------------------------------------- the ActiveX EXE (Phase 21.6)
 * Started by COM (-Embedding / -Automation): the class objects of the creatable classes (CoRegisterClassObject:
 * MultiUse REGCLS_MULTIPLEUSE, SingleUse REGCLS_SINGLEUSE, so the next object of a SingleUse class starts another
 * copy of the program), messages until the last object of a client is gone; /regserver, /unregserver: the registry
 * (as regsvr32 for a DLL); started by the user: its Sub Main / startup form, then on while objects or forms are there.
 * (Oracle DEV-21/axexe: one process for MultiUse objects, which also serves the first SingleUse one; Command$ is
 * "-Embedding"; the process ends with its last object.) */
/* (Phase 62c) while the program started by the user runs its Sub Main / forms (exe_user), the objects it gave to COM
   going to 0 do not end it: SimplyVBUnit's UIRunner (an .ocx made with VB6) releases the program's test objects while
   the form is open - the PostQuitMessage ended the forms' loop, and the program with it (VB6 goes on) */
static volatile LONG exe_user;
static void exe_count(int delta)                /* com.c: a CCW made (+1) or gone (-1) */
{
    if (delta > 0) { InterlockedIncrement(&exe_objects); exe_served = 1; return; }
    if (InterlockedDecrement(&exe_objects) <= 0 && locks <= 0 && exe_served && !exe_user) PostQuitMessage(0);
}
extern VB_IMPORT void (*vb_com_ccw_count_hook)(int delta);

static int arg_is(const char *a, const char *name)
{
    if (*a != '/' && *a != '-') return 0;
    return !_stricmp(a + 1, name);
}

int vb_comsrv_exe_main(int argc, char **argv, void (*standalone)(void))
{
    is_exe = 1;
    self_module = GetModuleHandleA(0);
    GetModuleFileNameA(0, self_path, sizeof self_path);
    exe_argc = argc; exe_argv = argv;
    int embedding = 0;
    for (int i = 1; i < argc; i++) {
        if (arg_is(argv[i], "regserver") || arg_is(argv[i], "unregserver")) {
            CoInitialize(0);
            HRESULT hr = arg_is(argv[i], "regserver") ? do_register(0) : (do_unregister(1), do_unregister(0));
            CoUninitialize();
            return SUCCEEDED(hr) ? 0 : 1;
        }
        if (arg_is(argv[i], "embedding") || arg_is(argv[i], "automation")) embedding = 1;
    }
    start();
    vb_com_ccw_count_hook = exe_count;
    int n = vb_comsrv_def.n;
    DWORD *cookies = (DWORD *)calloc((size_t)(n ? n : 1), sizeof *cookies);
    static factory *fs;
    fs = (factory *)calloc((size_t)(n ? n : 1), sizeof *fs);
    for (int i = 0; cookies && fs && i < n; i++) {
        const vb_comsrv_class *c = &vb_comsrv_def.classes[i];
        GUID g;
        fs[i].vtbl = &cf_vtbl; fs[i].cls = c;
        if (!(c->flags & VBC_CREATABLE) || !guid_of(c->clsid, &g)) continue;
        CoRegisterClassObject(&g, (IUnknown *)&fs[i], CLSCTX_LOCAL_SERVER,
                              (c->flags & VBC_SINGLE) ? REGCLS_SINGLEUSE : REGCLS_MULTIPLEUSE, &cookies[i]);
    }
    if (!embedding && standalone) {             /* (started by the user: Sub Main, the startup form) */
        exe_user = 1;
        standalone();
        exe_user = 0;
    }
    if (embedding || exe_objects > 0) {
        MSG m;
        while (GetMessageA(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageA(&m); }
    }
    for (int i = 0; cookies && i < n; i++) if (cookies[i]) CoRevokeClassObject(cookies[i]);
#ifdef VB_UDOC
    vbf_udoc_unload();                          /* (an ActiveX Document EXE ends: the objects its modules held go, as
                                                   VB6's - VB-TESTS/DEV-56/b p5, Phase 56b) */
#endif
    vb_end();
    return 0;
}

/* regsvr32 /i:user [/n]: for the user alone */
HRESULT WINAPI DllInstall(BOOL install, LPCWSTR cmd)
{
    int user = cmd && (cmd[0] == 'u' || cmd[0] == 'U');
    return install ? do_register(user) : do_unregister(user);
}
#ifdef LB_SRV_STUB
/* (cdecl, plain names: what the stub of tcc calls) */
HRESULT lb_srv_getclassobject(REFCLSID c, REFIID i, void **pv) { return DllGetClassObject(c, i, pv); }
HRESULT lb_srv_canunloadnow(void) { return DllCanUnloadNow(); }
HRESULT lb_srv_registerserver(void) { return DllRegisterServer(); }
HRESULT lb_srv_unregisterserver(void) { return DllUnregisterServer(); }
HRESULT lb_srv_install(BOOL install, LPCWSTR cmd) { return DllInstall(install, cmd); }
#endif
#endif
