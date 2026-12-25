/* lbautmgr.c - the Automation Manager of LinBASIC Studio (Phase 65 part 2): the server of Remote Automation, what
 * VB6 Enterprise's AUTMGR32 is. Clients of Remote Automation (VB6's AUTPRX32 and the Linux runtime's racli.c) make
 * objects of the classes of this computer through it and call their members, over DCE/RPC (the interface
 * fa4febc0-4591-11ce-95e5-00aa0051e510 v4.0 and the packing of the values decoded from captures of VB6's client and
 * AUTMGR32: notes linbasic-studio-65b-notes.md).
 *
 * Windows (lbautmgr.exe): the RPC of Windows (rpcrt4: the protocol sequences the Automation Manager key enables, the
 * endpoint mapper, NTLM; unauthenticated clients refused as Windows 7 refuses them), the classes of COM; the policy
 * of RACMGR32's Client Access (HKLM\SOFTWARE\Microsoft\Automation Manager\RemoteActivationPolicy: 0 Disallow All,
 * 1 Allow All, 2 by Key - the class's AllowRemoteActivation key "Y" -, 3 by ACL - the client may open the class's
 * key); a small window as AUTMGR32's (minimized with /min), /log:FILE.
 *
 * Linux (lbautmgr): our own DCE/RPC and NTLM (rpcnt.c), the components of LinBASIC (plug-ins of the folders of
 * components; the class of a CLSID from the registry file or the .VBR beside the plug-in), the policy from the
 * registry file (by ACL as by Key), the accounts that may connect from a file of their own; a port of its own
 * (clients name it: NetworkAddress "host[port]"), the endpoint mapper's port 135 too when it may listen there.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */

#ifdef _WIN32
/* ================================================================================================ Windows */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <winsock2.h>
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <rpc.h>
#include <rpcndr.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

static FILE *logf;
static void LOG(const char *fmt, ...)
{
    if (!logf) return;
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(logf, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond);
    va_list a; va_start(a, fmt); vfprintf(logf, fmt, a); va_end(a);
    fputc('\n', logf); fflush(logf);
}

/* ---------------------------------------------------------------- buffers */
typedef struct { unsigned char *p; size_t n, cap; } wb;
static void put(wb *b, const void *d, size_t n)
{
    if (b->n + n > b->cap) {
        size_t c = b->cap ? b->cap * 2 : 256;
        while (c < b->n + n) c *= 2;
        unsigned char *np = (unsigned char *)realloc(b->p, c);
        if (!np) return;
        b->p = np; b->cap = c;
    }
    if (d) memcpy(b->p + b->n, d, n); else memset(b->p + b->n, 0, n);
    b->n += n;
}
static void p8(wb *b, unsigned v) { unsigned char x = (unsigned char)v; put(b, &x, 1); }
static void p16(wb *b, unsigned v) { unsigned char x[2] = { (unsigned char)v, (unsigned char)(v >> 8) }; put(b, x, 2); }
static void p32(wb *b, DWORD v) { unsigned char x[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24) }; put(b, x, 4); }
typedef struct { const unsigned char *p; size_t n, pos; int bad; } rd;
static unsigned g8(rd *r) { if (r->pos + 1 > r->n) { r->bad = 1; return 0; } return r->p[r->pos++]; }
static unsigned g16(rd *r) { if (r->pos + 2 > r->n) { r->bad = 1; r->pos = r->n; return 0; } unsigned v = r->p[r->pos] | r->p[r->pos + 1] << 8; r->pos += 2; return v; }
static DWORD g32(rd *r) { if (r->pos + 4 > r->n) { r->bad = 1; r->pos = r->n; return 0; } const unsigned char *q = r->p + r->pos; r->pos += 4; return q[0] | q[1] << 8 | (DWORD)q[2] << 16 | (DWORD)q[3] << 24; }
static const unsigned char *gp(rd *r, size_t n) { if (n > r->n - r->pos) { r->bad = 1; r->pos = r->n; return 0; } const unsigned char *q = r->p + r->pos; r->pos += n; return q; }

/* ---------------------------------------------------------------- the objects */
typedef struct entry {
    GUID client, id;
    IUnknown *unk;                              /* the object (an ITypeInfo of GetTypeInfo: unk only) */
    IDispatch *disp;
    LONG refs;                                  /* the contexts of clients on it, and the calls in progress */
    int contexts;                               /* contexts ever made on it (0: an object given back, not taken) */
    DWORD made;                                 /* (GetTickCount) */
    struct entry *next;
} entry;
static CRITICAL_SECTION cs;
static entry *table;
static LONG nobjects, ncalls;
static HWND mainwnd;
static char hostname[256] = "localhost";
static void status(void) { if (mainwnd) PostMessageA(mainwnd, WM_USER + 1, 0, 0); }

static entry *find(const GUID *id)
{
    for (entry *e = table; e; e = e->next) if (!memcmp(&e->id, id, 16)) return e;
    return 0;
}
static entry *add(const GUID *client, IUnknown *unk)
{
    entry *e = (entry *)calloc(1, sizeof *e);
    if (!e) return 0;
    e->client = *client; CoCreateGuid(&e->id);
    e->unk = unk; IUnknown_AddRef(unk);
    e->refs = 1; e->made = GetTickCount();
    EnterCriticalSection(&cs); e->next = table; table = e; nobjects++; LeaveCriticalSection(&cs);
    status();
    return e;
}
static void drop(entry *e)
{
    EnterCriticalSection(&cs);
    if (--e->refs > 0) { LeaveCriticalSection(&cs); return; }
    for (entry **pp = &table; *pp; pp = &(*pp)->next) if (*pp == e) { *pp = e->next; break; }
    nobjects--;
    LeaveCriticalSection(&cs);
    if (e->disp) IDispatch_Release(e->disp);
    if (e->unk) IUnknown_Release(e->unk);
    LOG("object released");
    free(e);
    status();
}
static void __RPC_USER rundown(void *ctx) { if (ctx) { LOG("client gone: its object released"); drop((entry *)ctx); } }
/* the objects given to clients that never took them (results of methods, GetTypeInfo) go after
   DisconnectedObjectCleanupAge seconds (checked every DisconnectedObjectCleanupPeriod: the Automation Manager key) */
static DWORD cleanup_age = 600, cleanup_period = 3600;
static void sweep(void)
{
    DWORD now = GetTickCount();
    for (;;) {
        entry *victim = 0;
        EnterCriticalSection(&cs);
        for (entry *e = table; e; e = e->next)
            if (!e->contexts && e->refs == 1 && now - e->made > cleanup_age * 1000) { victim = e; break; }
        LeaveCriticalSection(&cs);
        if (!victim) break;
        victim->contexts = -1;
        drop(victim);
    }
}

/* ---------------------------------------------------------------- the policy (RACMGR32's Client Access) */
static int allowed(const GUID *clsid)
{
    WCHAR cl[64], key[128];
    StringFromGUID2(clsid, cl, 64);
    DWORD pol = 2, sz = sizeof pol, ty = 0;
    HKEY k;
    if (!RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Automation Manager", 0, KEY_READ | KEY_WOW64_32KEY, &k)) {
        if (RegQueryValueExW(k, L"RemoteActivationPolicy", 0, &ty, (BYTE *)&pol, &sz) || ty != REG_DWORD) pol = 2;
        RegCloseKey(k);
    }
    if (pol == 0) return 0;
    if (pol == 1) return 1;
    if (pol == 3) {                             /* by ACL: the client may read the class's key */
        swprintf(key, 128, L"SOFTWARE\\Classes\\CLSID\\%ls", cl);
        int ok = 0;
        if (RpcImpersonateClient(0) == RPC_S_OK) {
            if (!RegOpenKeyExW(HKEY_LOCAL_MACHINE, key, 0, KEY_QUERY_VALUE | KEY_WOW64_32KEY, &k)) { ok = 1; RegCloseKey(k); }
            RpcRevertToSelf();
        }
        return ok;
    }
    swprintf(key, 128, L"CLSID\\%ls\\AllowRemoteActivation", cl);   /* by Key */
    WCHAR v[16] = L""; sz = sizeof v;
    int ok = 0;
    if (!RegOpenKeyExW(HKEY_CLASSES_ROOT, key, 0, KEY_READ | KEY_WOW64_32KEY, &k)) {
        if (!RegQueryValueExW(k, 0, 0, &ty, (BYTE *)v, &sz) && (v[0] == L'Y' || v[0] == L'y')) ok = 1;
        RegCloseKey(k);
    }
    return ok;
}

/* ---------------------------------------------------------------- the packing of the values */
static void put_bstr(wb *b, BSTR s)
{
    UINT n = s ? SysStringLen(s) : 0;
    p32(b, n * 2);
    if (n) put(b, s, n * 2); else p8(b, s ? 0 : 1);
}
static BSTR get_bstr(rd *r, int *isnull)
{
    DWORD n = g32(r);
    if (isnull) *isnull = 0;
    if (!n) { unsigned f = g8(r); if (f == 1) { if (isnull) *isnull = 1; return 0; } return SysAllocStringLen(L"", 0); }
    const unsigned char *p = gp(r, n);
    return p ? SysAllocStringLen((const OLECHAR *)p, n / 2) : 0;
}
static int vt_size(VARTYPE vt)
{
    switch (vt & VT_TYPEMASK) {
    case VT_I2: case VT_BOOL: case VT_UI2: return 2;
    case VT_I4: case VT_R4: case VT_ERROR: case VT_UI4: case VT_INT: case VT_UINT: return 4;
    case VT_R8: case VT_CY: case VT_DATE: case VT_I8: case VT_UI8: return 8;
    case VT_UI1: case VT_I1: return 1;
    case VT_DECIMAL: return 16;
    }
    return 0;
}
static const GUID *cur_client;                  /* (the client of the call: objects in results) */
static wchar_t cur_protseq[32] = L"ncacn_ip_tcp";
static void put_objref(wb *b, IUnknown *u)
{
    entry *e = cur_client ? add(cur_client, u) : 0;
    if (!e) { p8(b, 1); return; }
    IUnknown_QueryInterface(u, &IID_IDispatch, (void **)&e->disp);
    p8(b, 0); put(b, &e->id, 16);
    char ps[32]; WideCharToMultiByte(CP_ACP, 0, cur_protseq, -1, ps, 32, 0, 0);
    p32(b, (DWORD)strlen(ps) + 1); put(b, ps, strlen(ps) + 1);
    p32(b, (DWORD)strlen(hostname) + 1); put(b, hostname, strlen(hostname) + 1);
    LOG("an object given to the client");
}
static void put_value(wb *b, VARIANT *v);
static void put_raw(wb *b, VARTYPE vt, const void *p)
{
    switch (vt) {
    case VT_DECIMAL: { DECIMAL d = *(const DECIMAL *)p; d.wReserved = VT_DECIMAL; put(b, &d, 16); break; }
    default: put(b, p, (size_t)vt_size(vt));
    }
}
static int ff_override = -1;                    /* (a ByRef array goes back with the features it came with) */
static void put_array(wb *b, SAFEARRAY *sa, VARTYPE et)
{
    if (!sa) { p8(b, 1); ff_override = -1; return; }
    UINT nd = SafeArrayGetDim(sa);
    unsigned ff = ff_override >= 0 ? (unsigned)ff_override : sa->fFeatures;
    ff_override = -1;
    p8(b, 0); p16(b, nd); p16(b, ff); p32(b, sa->cbElements);
    LONG cells = 1;
    for (UINT d = 0; d < nd; d++) { p32(b, sa->rgsabound[d].cElements); p32(b, (DWORD)sa->rgsabound[d].lLbound); cells *= (LONG)sa->rgsabound[d].cElements; }
    void *data = 0;
    if (FAILED(SafeArrayAccessData(sa, &data))) return;
    for (LONG i = 0; i < cells; i++) {
        unsigned char *e = (unsigned char *)data + (size_t)i * sa->cbElements;
        if (et == VT_BSTR) put_bstr(b, *(BSTR *)e);
        else if (et == VT_VARIANT) put_value(b, (VARIANT *)e);
        else if (et == VT_DISPATCH || et == VT_UNKNOWN) { IUnknown *u = *(IUnknown **)e; if (u) put_objref(b, u); else p8(b, 1); }
        else put_raw(b, et, e);
    }
    SafeArrayUnaccessData(sa);
}
static void put_value(wb *b, VARIANT *v)
{
    VARTYPE vt = V_VT(v);
    if (vt == (VT_BYREF | VT_VARIANT)) { p16(b, vt); put_value(b, V_VARIANTREF(v)); return; }
    p16(b, vt);
    VARTYPE base = vt & VT_TYPEMASK;
    if (vt & VT_ARRAY) { put_array(b, (vt & VT_BYREF) ? *V_ARRAYREF(v) : V_ARRAY(v), base); return; }
    const void *p = (vt & VT_BYREF) ? V_BYREF(v) : (const void *)&V_UI1(v);
    if (base == VT_DECIMAL && !(vt & VT_BYREF)) p = &V_DECIMAL(v);
    switch (base) {
    case VT_EMPTY: case VT_NULL: return;
    case VT_BSTR: put_bstr(b, *(const BSTR *)p); return;
    case VT_DISPATCH: case VT_UNKNOWN: { IUnknown *u = *(IUnknown *const *)p; if (u) put_objref(b, u); else p8(b, 1); return; }
    }
    put_raw(b, base, p);
}
/* a value from the wire into v (an owned VARIANT); store: where a VT_BYREF argument's value lives */
static int get_into(rd *r, VARIANT *v, VARTYPE vt);
static unsigned last_ff;
static int get_array(rd *r, SAFEARRAY **out, VARTYPE et)
{
    *out = 0;
    if (g8(r)) return 1;
    unsigned nd = g16(r); last_ff = g16(r); g32(r);
    if (nd < 1 || nd > 60) { r->bad = 1; return 0; }
    SAFEARRAYBOUND bd[64];
    for (unsigned d = 0; d < nd; d++) { bd[nd - 1 - d].cElements = g32(r); bd[nd - 1 - d].lLbound = (LONG)g32(r); }
    if (r->bad) return 0;
    SAFEARRAY *sa = SafeArrayCreate(et, nd, bd);
    if (!sa) { r->bad = 1; return 0; }
    LONG cells = 1;
    for (unsigned d = 0; d < nd; d++) cells *= (LONG)bd[d].cElements;
    void *data;
    if (FAILED(SafeArrayAccessData(sa, &data))) { SafeArrayDestroy(sa); r->bad = 1; return 0; }
    for (LONG i = 0; i < cells && !r->bad; i++) {
        unsigned char *e = (unsigned char *)data + (size_t)i * sa->cbElements;
        if (et == VT_BSTR) *(BSTR *)e = get_bstr(r, 0);
        else if (et == VT_VARIANT) { VARTYPE t = (VARTYPE)g16(r); get_into(r, (VARIANT *)e, t); }
        else if (et == VT_DISPATCH || et == VT_UNKNOWN) {
            if (!g8(r)) {                       /* an object of ours given back */
                const unsigned char *g = gp(r, 16); DWORD n = g32(r); gp(r, n); n = g32(r); gp(r, n);
                EnterCriticalSection(&cs); entry *x = g ? find((const GUID *)g) : 0;
                if (x && x->disp) { IDispatch_AddRef(x->disp); *(IDispatch **)e = x->disp; }
                LeaveCriticalSection(&cs);
            }
        } else { const unsigned char *p = gp(r, (size_t)vt_size(et)); if (p) memcpy(e, p, (size_t)vt_size(et)); }
    }
    SafeArrayUnaccessData(sa);
    *out = sa;
    return !r->bad;
}
static int get_into(rd *r, VARIANT *v, VARTYPE vt)
{
    VariantInit(v);
    VARTYPE base = vt & VT_TYPEMASK;
    if (vt & VT_ARRAY) { SAFEARRAY *sa; if (!get_array(r, &sa, base)) return 0; V_VT(v) = VT_ARRAY | base; V_ARRAY(v) = sa; return 1; }
    switch (base) {
    case VT_EMPTY: case VT_NULL: V_VT(v) = base; return 1;
    case VT_BSTR: V_VT(v) = VT_BSTR; V_BSTR(v) = get_bstr(r, 0); return !r->bad;
    case VT_VARIANT: { VARTYPE t = (VARTYPE)g16(r); return get_into(r, v, t); }
    case VT_DISPATCH: case VT_UNKNOWN:
        V_VT(v) = base; V_DISPATCH(v) = 0;
        if (!g8(r)) {
            const unsigned char *g = gp(r, 16); DWORD n = g32(r); gp(r, n); n = g32(r); gp(r, n);
            EnterCriticalSection(&cs); entry *x = g ? find((const GUID *)g) : 0;
            if (x && x->disp) { IDispatch_AddRef(x->disp); V_DISPATCH(v) = x->disp; }
            LeaveCriticalSection(&cs);
        }
        return !r->bad;
    case VT_DECIMAL: { const unsigned char *p = gp(r, 16); if (!p) return 0; memcpy(&V_DECIMAL(v), p, 16); V_VT(v) = VT_DECIMAL; return 1; }
    }
    int sz = vt_size(base);
    if (!sz) { r->bad = 1; return 0; }
    const unsigned char *p = gp(r, (size_t)sz);
    if (!p) return 0;
    V_VT(v) = base; memcpy(&V_UI1(v), p, (size_t)sz);
    return 1;
}

/* ---------------------------------------------------------------- the calls of IDispatch through the tunnel */
static void ids_of(entry *e, rd *r, wb *o)
{
    g32(r); gp(r, 16); LCID lcid = g32(r); DWORD n = g32(r); g32(r);
    if (n > 64) n = 64;
    LPOLESTR names[64]; DISPID ids[64];
    for (DWORD i = 0; i < n; i++) { DWORD l = g32(r); const unsigned char *p = gp(r, l); names[i] = p ? SysAllocStringLen((const OLECHAR *)p, l / 2) : SysAllocString(L""); ids[i] = DISPID_UNKNOWN; }
    HRESULT hr = r->bad ? E_INVALIDARG : e->disp ? IDispatch_GetIDsOfNames(e->disp, &IID_NULL, names, n, lcid, ids) : E_NOINTERFACE;
    for (DWORD i = 0; i < n; i++) SysFreeString(names[i]);
    p32(o, (DWORD)hr);
    for (DWORD i = 0; i < n; i++) p32(o, (DWORD)ids[i]);
    while (o->n < 16) p8(o, 0);                 /* (as AUTMGR32: at least 16 bytes) */
}
static void invoke(entry *e, rd *r, wb *o)
{
    g32(r);
    DISPID id = (DISPID)g32(r); LCID lcid = g32(r); DWORD argc = g32(r), named = g32(r);
    WORD flags = (WORD)g16(r), mask = (WORD)g16(r); gp(r, 16);
    if (argc > 64 || named > argc) { p32(o, (DWORD)E_INVALIDARG); return; }
    VARIANT args[64], store[64];
    VARTYPE sent[64];
    int ffs[64];
    DISPID ids[64];
    memset(args, 0, sizeof args); memset(store, 0, sizeof store);
    for (DWORD i = 0; i < argc && !r->bad; i++) {
        VARTYPE vt = (VARTYPE)g16(r);
        sent[i] = vt; ffs[i] = -1;
        if (vt & VT_BYREF) {
            if (vt & VT_ARRAY) {                /* (an array: its features as they came) */
                size_t at = r->pos;
                if (at + 5 <= r->n && !r->p[at]) ffs[i] = r->p[at + 3] | r->p[at + 4] << 8;
            }                    /* the value in store[i], the argument a reference to it */
            VARTYPE base = vt & ~VT_BYREF;
            if (base == VT_VARIANT) { VARTYPE t = (VARTYPE)g16(r); get_into(r, &store[i], t); V_VT(&args[i]) = VT_BYREF | VT_VARIANT; V_VARIANTREF(&args[i]) = &store[i]; }
            else {
                get_into(r, &store[i], base);
                V_VT(&args[i]) = vt;
                if (base & VT_ARRAY) V_ARRAYREF(&args[i]) = &V_ARRAY(&store[i]);
                else if (base == VT_DECIMAL) V_DECIMALREF(&args[i]) = &V_DECIMAL(&store[i]);
                else V_BYREF(&args[i]) = &V_UI1(&store[i]);
            }
        } else get_into(r, &args[i], vt);
    }
    for (DWORD j = 0; j < named; j++) ids[j] = (DISPID)g32(r);
    if (mask & 2) g16(r);                       /* (the result's slot, Empty) */
    if (r->bad) { p32(o, (DWORD)E_INVALIDARG); goto out; }
    DISPPARAMS dp = { args, named ? ids : 0, argc, named };
    VARIANT res; VariantInit(&res);
    EXCEPINFO ei; memset(&ei, 0, sizeof ei);
    UINT argerr = 0;
    HRESULT hr = e->disp ? IDispatch_Invoke(e->disp, id, &IID_NULL, lcid, flags, &dp, (mask & 2) ? &res : 0, &ei, &argerr) : E_NOINTERFACE;
    if (hr == DISP_E_EXCEPTION && ei.pfnDeferredFillIn) ei.pfnDeferredFillIn(&ei);
    p32(o, (DWORD)hr);
    for (DWORD i = 0; i < argc; i++)            /* the ByRef arguments back, as they are now */
        if (sent[i] & VT_BYREF) { ff_override = ffs[i]; put_value(o, &args[i]); ff_override = -1; }
    if (mask & 2) put_value(o, &res);
    p16(o, ei.wCode); p16(o, 0);
    p32(o, ei.bstrSource ? 0x00010000 : 0); p32(o, ei.bstrDescription ? 0x00010004 : 0); p32(o, ei.bstrHelpFile ? 0x00010008 : 0);
    p32(o, ei.dwHelpContext); p32(o, 0); p32(o, 0); p32(o, (DWORD)ei.scode);
    put_bstr(o, ei.bstrSource); put_bstr(o, ei.bstrDescription); put_bstr(o, ei.bstrHelpFile);
    p32(o, argerr);
    SysFreeString(ei.bstrSource); SysFreeString(ei.bstrDescription); SysFreeString(ei.bstrHelpFile);
    VariantClear(&res);
    if (FAILED(hr)) LOG("call of %ld: %08lx", (long)id, (unsigned long)hr);
out:
    for (DWORD i = 0; i < argc; i++) { if (!(sent[i] & VT_BYREF)) VariantClear(&args[i]); VariantClear(&store[i]); }
}
static void type_info(entry *e, rd *r, wb *o)
{
    UINT it = g32(r); LCID lcid = g32(r);
    ITypeInfo *ti = 0;
    HRESULT hr = e->disp ? IDispatch_GetTypeInfo(e->disp, it, lcid, &ti) : E_NOINTERFACE;
    p32(o, (DWORD)hr);
    if (SUCCEEDED(hr) && ti) { put_objref(o, (IUnknown *)ti); ITypeInfo_Release(ti); }
    else p8(o, 1);
}

/* ---------------------------------------------------------------- the procedures of the interface */
static const GUID IIDDISP = { 0x00020400, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static void reply(PRPC_MESSAGE m, wb *o)
{
    m->BufferLength = (unsigned int)o->n;
    RPC_STATUS s = I_RpcGetBuffer(m);
    if (s) { free(o->p); RpcRaiseException(s); }
    if (o->n) memcpy(m->Buffer, o->p, o->n);
    free(o->p);
}
static entry *of_call(const unsigned char *client, const unsigned char *id)
{
    EnterCriticalSection(&cs);
    entry *e = find((const GUID *)id);
    if (e) e->refs++;
    LeaveCriticalSection(&cs);
    (void)client;
    return e;
}
static void prot_of(PRPC_MESSAGE m)
{
    RPC_WSTR sb = 0, ps = 0;
    if (!RpcBindingToStringBindingW(m->Handle, &sb)) {
        if (!RpcStringBindingParseW(sb, 0, &ps, 0, 0, 0) && ps) { lstrcpynW(cur_protseq, (const wchar_t *)ps, 32); RpcStringFreeW(&ps); }
        RpcStringFreeW(&sb);
    }
}
/* opnum 0: an object of a CLSID (flags 0x40000000) or a connection to an object by its id (0x80000000) */
static void __RPC_STUB op_create(PRPC_MESSAGE m)
{
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (m->BufferLength < 52) RpcRaiseException(RPC_X_BAD_STUB_DATA);
    unsigned char in[52]; memcpy(in, m->Buffer, 52);
    DWORD flags = in[48] | in[49] << 8 | (DWORD)in[50] << 16 | (DWORD)in[51] << 24;
    HRESULT hr = S_OK;
    entry *e = 0;
    InterlockedIncrement(&ncalls); status();
    if (flags & 0x80000000u) {
        EnterCriticalSection(&cs); e = find((const GUID *)(in + 16)); if (e) { e->refs++; e->contexts++; } LeaveCriticalSection(&cs);
        if (!e) hr = (HRESULT)0x800401FDu;      /* CO_E_OBJNOTCONNECTED */
        LOG("a client connects to an object: %s", e ? "done" : "no such object");
    } else {
        const GUID *clsid = (const GUID *)(in + 32);
        WCHAR cl[64]; StringFromGUID2(clsid, cl, 64);
        char cla[64]; WideCharToMultiByte(CP_ACP, 0, cl, -1, cla, 64, 0, 0);
        if (!allowed(clsid)) { hr = E_ACCESSDENIED; LOG("remote creation of %s refused (the policy)", cla); }
        else {
            IUnknown *u = 0;
            hr = CoCreateInstance(clsid, 0, CLSCTX_LOCAL_SERVER | CLSCTX_INPROC_SERVER, &IID_IUnknown, (void **)&u);
            if (SUCCEEDED(hr) && u) {
                e = add((const GUID *)in, u);
                IUnknown_Release(u);
                if (e) { EnterCriticalSection(&cs); memcpy(&e->id, in + 16, 16); e->contexts = 1; LeaveCriticalSection(&cs); }   /* (the id the client chose) */
                LOG("object of %s made", cla);
            } else LOG("object of %s: %08lx", cla, (unsigned long)hr);
        }
    }
    NDR_SCONTEXT ctx = NDRSContextUnmarshall2(m->Handle, 0, m->DataRepresentation, 0, RPC_CONTEXT_HANDLE_DEFAULT_FLAGS);
    ctx->userContext = e;
    m->BufferLength = 24;
    RPC_STATUS s = I_RpcGetBuffer(m);
    if (s) RpcRaiseException(s);
    NDRSContextMarshall2(m->Handle, ctx, m->Buffer, rundown, 0, RPC_CONTEXT_HANDLE_DEFAULT_FLAGS);
    memcpy((unsigned char *)m->Buffer + 20, &hr, 4);
    InterlockedDecrement(&ncalls); status();
}
/* opnum 1: (not seen from VB6's client) */
static void __RPC_STUB op_unused(PRPC_MESSAGE m) { (void)m; RpcRaiseException(RPC_S_PROCNUM_OUT_OF_RANGE); }
/* opnum 2: QueryInterface */
static void __RPC_STUB op_qi(PRPC_MESSAGE m)
{
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (m->BufferLength < 48) RpcRaiseException(RPC_X_BAD_STUB_DATA);
    unsigned char in[48]; memcpy(in, m->Buffer, 48);
    entry *e = of_call(in, in + 16);
    HRESULT hr = (HRESULT)0x800401FDu;
    if (e) {
        void *pv = 0;
        hr = IUnknown_QueryInterface(e->unk, (const GUID *)(in + 32), &pv);
        if (SUCCEEDED(hr) && !memcmp(in + 32, &IIDDISP, 16)) {
            EnterCriticalSection(&cs);
            if (!e->disp) { e->disp = (IDispatch *)pv; pv = 0; }
            LeaveCriticalSection(&cs);
        }
        if (pv) IUnknown_Release((IUnknown *)pv);
        drop(e);
    }
    wb o = { 0 }; p32(&o, (DWORD)hr);
    reply(m, &o);
}
/* opnum 3: a call of a method of IDispatch (4 GetTypeInfo, 5 GetIDsOfNames, 6 Invoke, 7 the handshake) */
static void __RPC_STUB op_call(PRPC_MESSAGE m)
{
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (m->BufferLength < 64) RpcRaiseException(RPC_X_BAD_STUB_DATA);
    size_t n = m->BufferLength;
    unsigned char *in = (unsigned char *)malloc(n);
    if (!in) RpcRaiseException(RPC_S_OUT_OF_MEMORY);
    memcpy(in, m->Buffer, n);
    rd hdr = { in, n, 0, 0 };
    const unsigned char *client = gp(&hdr, 16), *id = gp(&hdr, 16), *iid = gp(&hdr, 16);
    DWORD meth = g32(&hdr); g32(&hdr); DWORD sz = g32(&hdr); g32(&hdr);
    const unsigned char *pay = gp(&hdr, sz);
    wb pl = { 0 };
    InterlockedIncrement(&ncalls); status();
    entry *e = hdr.bad ? 0 : of_call(client, id);
    prot_of(m);
    cur_client = (const GUID *)client;
    if (!e) p32(&pl, 0x800401FDu);
    else if (memcmp(iid, &IIDDISP, 16)) p32(&pl, (DWORD)E_NOINTERFACE);
    else {
        rd r = { pay, sz, 0, 0 };
        if (meth == 7) { p32(&pl, 1); put(&pl, 0, 12); }
        else if (meth == 5) ids_of(e, &r, &pl);
        else if (meth == 6) invoke(e, &r, &pl);
        else if (meth == 4) type_info(e, &r, &pl);
        else p32(&pl, (DWORD)E_NOTIMPL);
    }
    cur_client = 0;
    if (e) drop(e);
    free(in);
    wb o = { 0 };
    p32(&o, (DWORD)pl.n); p32(&o, 0x00020000u); p32(&o, (DWORD)pl.n); p32(&o, 0); p32(&o, (DWORD)pl.n);
    put(&o, pl.p, pl.n);
    while (o.n % 4) p8(&o, 0);
    p32(&o, 0);
    free(pl.p);
    InterlockedDecrement(&ncalls); status();
    reply(m, &o);
}
/* opnum 4: release (the context handle) */
static void __RPC_STUB op_release(PRPC_MESSAGE m)
{
    if (m->BufferLength < 36) RpcRaiseException(RPC_X_BAD_STUB_DATA);
    unsigned char in[36]; memcpy(in, m->Buffer, 36);
    NDR_SCONTEXT ctx = NDRSContextUnmarshall2(m->Handle, in + 16, m->DataRepresentation, 0, RPC_CONTEXT_HANDLE_DEFAULT_FLAGS);
    entry *e = ctx ? (entry *)ctx->userContext : 0;
    if (ctx) ctx->userContext = 0;
    if (e) { CoInitializeEx(0, COINIT_MULTITHREADED); drop(e); }
    m->BufferLength = 20;
    RPC_STATUS s = I_RpcGetBuffer(m);
    if (s) RpcRaiseException(s);
    if (ctx) NDRSContextMarshall2(m->Handle, ctx, m->Buffer, rundown, 0, RPC_CONTEXT_HANDLE_DEFAULT_FLAGS);
    else memset(m->Buffer, 0, 20);
}

static RPC_DISPATCH_FUNCTION dispatch_fns[5] = { op_create, op_unused, op_qi, op_call, op_release };
static RPC_DISPATCH_TABLE dispatch_tab = { 5, dispatch_fns, 0 };
static RPC_SERVER_INTERFACE ra_if = {
    sizeof(RPC_SERVER_INTERFACE),
    { { 0xfa4febc0, 0x4591, 0x11ce, { 0x95, 0xe5, 0x00, 0xaa, 0x00, 0x51, 0xe5, 0x10 } }, { 4, 0 } },
    { { 0x8a885d04, 0x1ceb, 0x11c9, { 0x9f, 0xe8, 0x08, 0x00, 0x2b, 0x10, 0x48, 0x60 } }, { 2, 0 } },
    &dispatch_tab, 0, 0, 0, 0, 0 };

/* ---------------------------------------------------------------- the window */
static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg) {
    case WM_USER + 1: InvalidateRect(h, 0, TRUE); return 0;
    case WM_TIMER: sweep(); return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        char t[256];
        snprintf(t, sizeof t, "LinBASIC Automation Manager: active. Objects: %ld, calls in progress: %ld", (long)nobjects, (long)ncalls);
        SetBkMode(dc, TRANSPARENT);
        TextOutA(dc, 12, 12, t, (int)strlen(t));
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(h, msg, w, l);
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    (void)prev;
    int minimized = strstr(cmd, "/min") || strstr(cmd, "-min");
    const char *lg = strstr(cmd, "/log:");
    if (lg) {
        char path[MAX_PATH]; size_t k = 0; lg += 5;
        if (*lg == '"') { lg++; while (*lg && *lg != '"' && k < MAX_PATH - 1) path[k++] = *lg++; }
        else while (*lg && *lg != ' ' && k < MAX_PATH - 1) path[k++] = *lg++;
        path[k] = 0;
        logf = fopen(path, "a");
    }
    InitializeCriticalSection(&cs);
    WSADATA wsa; if (!WSAStartup(MAKEWORD(2, 2), &wsa)) { gethostname(hostname, sizeof hostname); }
    CoInitializeEx(0, COINIT_MULTITHREADED);
    CoInitializeSecurity(0, -1, 0, 0, RPC_C_AUTHN_LEVEL_CONNECT, RPC_C_IMP_LEVEL_IDENTIFY, 0, EOAC_NONE, 0);
    /* the protocol sequences the Automation Manager key enables (as AUTMGR32: ncacn_ip_tcp, ncacn_np ...) */
    static const wchar_t *seqs[] = { L"ncacn_ip_tcp", L"ncacn_np", L"ncadg_ip_udp", L"ncacn_http", L"ncalrpc" };
    int nseq = 0;
    HKEY k = 0;
    RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Automation Manager", 0, KEY_READ | KEY_WOW64_32KEY, &k);
    for (size_t i = 0; i < sizeof seqs / sizeof *seqs; i++) {
        DWORD v = 1, sz = sizeof v, ty;
        if (k && RegQueryValueExW(k, seqs[i], 0, &ty, (BYTE *)&v, &sz)) v = i == 0;   /* (no key: TCP/IP alone) */
        if (!k) v = i == 0;
        if (v && RpcServerUseProtseqW((RPC_WSTR)seqs[i], RPC_C_PROTSEQ_MAX_REQS_DEFAULT, 0) == RPC_S_OK) { nseq++; LOG("listening on %ls", seqs[i]); }
    }
    if (k) {
        DWORD v, sz = sizeof v, ty;
        if (!RegQueryValueExW(k, L"DisconnectedObjectCleanupAge", 0, &ty, (BYTE *)&v, &sz) && ty == REG_DWORD && v) cleanup_age = v;
        sz = sizeof v;
        if (!RegQueryValueExW(k, L"DisconectedObjectCleanupPeriod", 0, &ty, (BYTE *)&v, &sz) && ty == REG_DWORD && v) cleanup_period = v;
        RegCloseKey(k);
    }
    RPC_STATUS s = RpcServerRegisterAuthInfoW(0, RPC_C_AUTHN_WINNT, 0, 0);
    if (!s) s = RpcServerRegisterIfEx((RPC_IF_HANDLE)&ra_if, 0, 0, 0, RPC_C_LISTEN_MAX_CALLS_DEFAULT, 0);
    RPC_BINDING_VECTOR *bv = 0;
    if (!s) s = RpcServerInqBindings(&bv);
    if (!s) s = RpcEpRegisterW((RPC_IF_HANDLE)&ra_if, bv, 0, (RPC_WSTR)L"LinBASIC Automation Manager");
    if (!s) s = RpcServerListen(1, RPC_C_LISTEN_MAX_CALLS_DEFAULT, TRUE);
    if (s || !nseq) {
        char t[160]; snprintf(t, sizeof t, "The Automation Manager could not start (RPC error %lu).", (unsigned long)s);
        LOG("%s", t);
        MessageBoxA(0, t, "LinBASIC Automation Manager", MB_ICONERROR);
        return 1;
    }
    LOG("started");
    WNDCLASSA wc; memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = wndproc; wc.hInstance = inst; wc.lpszClassName = "LbAutMgr";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    mainwnd = CreateWindowA("LbAutMgr", "Automation Manager", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                            CW_USEDEFAULT, CW_USEDEFAULT, 560, 90, 0, 0, inst, 0);
    ShowWindow(mainwnd, minimized ? SW_SHOWMINNOACTIVE : show);
    SetTimer(mainwnd, 1, (cleanup_period < 60 ? 60 : cleanup_period) * 1000, 0);
    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    RpcEpUnregister((RPC_IF_HANDLE)&ra_if, bv, 0);
    RpcMgmtStopServerListening(0);
    RpcServerUnregisterIf((RPC_IF_HANDLE)&ra_if, 0, 0);
    if (bv) RpcBindingVectorFree(&bv);
    LOG("stopped");
    if (logf) fclose(logf);
    return 0;
}

#else
/* ================================================================================================ Linux */
#include "vbrt.h"
#include "rpcnt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

static FILE *logf;
static void LOG(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void LOG(const char *fmt, ...)
{
    FILE *f = logf ? logf : stderr;
    time_t t = time(0); struct tm tm; localtime_r(&t, &tm);
    fprintf(f, "%02d:%02d:%02d ", tm.tm_hour, tm.tm_min, tm.tm_sec);
    va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a);
    fputc('\n', f); fflush(f);
}

/* the runtime's: the registry file (racli.c), the packing (racli.c), the pending error (core.c) */
const char *vb_reg_value(const char *key, const char *name);
int vb_ra_put_value(rn_buf *b, vbvar v);
vbvar vb_ra_get_value(rn_rd *r);
void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);
void vb_err_pending_helpinfo(vbs *hfile, vb_i32 *ctx);
void vb_err_clear_pending(void);
int vb_probe_count(void);
const char *vb_probe_folder(int i);
void vb_probe_add(const char *dir, int first);

/* ---------------------------------------------------------------- the objects */
typedef struct entry {
    uint8_t id[16];
    vbobj o;
    int contexts;                               /* the contexts on it (0: an object given back, not taken yet) */
    time_t made;
    rn_conn *conn;                              /* the connection whose contexts hold it (its rundown) */
    char **names; int nnames;                   /* DISPIDs: 0x60030000 + the index of a name */
    struct entry *next;
} entry;
static entry *table;
static long nobjects;
static char hostname[256] = "localhost";
static int cleanup_age = 600;
static entry *find(const uint8_t id[16]) { for (entry *e = table; e; e = e->next) if (!memcmp(e->id, id, 16)) return e; return 0; }
static entry *add(vbobj o, const uint8_t *id)
{
    entry *e = (entry *)calloc(1, sizeof *e);
    if (!e) return 0;
    if (id) memcpy(e->id, id, 16); else rn_random(e->id, 16);
    e->o = 0; vb_oset(&e->o, o);
    e->made = time(0);
    e->next = table; table = e; nobjects++;
    return e;
}
static void drop(entry *e)
{
    for (entry **pp = &table; *pp; pp = &(*pp)->next) if (*pp == e) { *pp = e->next; break; }
    nobjects--;
    vb_ofree(&e->o);
    for (int i = 0; i < e->nnames; i++) free(e->names[i]);
    free(e->names);
    free(e);
    LOG("object released (%ld left)", nobjects);
}
static vb_i32 dispid_of(entry *e, const char *name)
{
    char low[256]; size_t k = 0;
    for (; name[k] && k < sizeof low - 1; k++) low[k] = (char)tolower((unsigned char)name[k]);
    low[k] = 0;
    if (!*low) return 0;
    for (int i = 0; i < e->nnames; i++) if (!strcmp(e->names[i], low)) return 0x60030000 + i;
    void *nn = realloc(e->names, sizeof *e->names * (size_t)(e->nnames + 1));
    if (!nn) return -1;
    e->names = (char **)nn; e->names[e->nnames] = strdup(low);
    return 0x60030000 + e->nnames++;
}
static const char *name_of(entry *e, vb_i32 id)
{
    if (id == 0) return "";
    int i = id - 0x60030000;
    return i >= 0 && i < e->nnames ? e->names[i] : 0;
}
/* does the object have the member (a class of the program: its table; else what its runtime class knows) */
static int has_member(vbobj o, const char *low)
{
    const vb_class *c = vb_oid(o) ? vb_oid(o)->cls : 0;
    if (!c) return 0;
    for (vb_i32 i = 0; i < c->nmembers; i++) if (!strcmp(c->members[i].name, low)) return 1;
    return c->fallback != 0;
}

/* ---------------------------------------------------------------- the class of a CLSID */
static int progid_from_vbr(const char *clsid, char *out, size_t n)
{
    for (int f = 0; f < vb_probe_count(); f++) {
        DIR *d = opendir(vb_probe_folder(f));
        if (!d) continue;
        struct dirent *de;
        while ((de = readdir(d))) {
            size_t l = strlen(de->d_name);
            if (l < 5 || strcasecmp(de->d_name + l - 4, ".vbr")) continue;
            char p[8192]; snprintf(p, sizeof p, "%s/%s", vb_probe_folder(f), de->d_name);
            FILE *fp = fopen(p, "r");
            if (!fp) continue;
            char line[1024], want[64];
            snprintf(want, sizeof want, "CLSID\\%s\\ProgID", clsid);
            while (fgets(line, sizeof line, fp)) {
                if (strncasecmp(line, "HKEY_CLASSES_ROOT\\", 18) == 0) memmove(line, line + 18, strlen(line + 18) + 1);
                if (strncasecmp(line, want, strlen(want))) continue;
                char *eq = strchr(line, '=');
                if (!eq) continue;
                eq++; while (*eq == ' ') eq++;
                size_t k = strlen(eq); while (k && (eq[k - 1] == '\n' || eq[k - 1] == '\r' || eq[k - 1] == ' ')) eq[--k] = 0;
                snprintf(out, n, "%s", eq);
                fclose(fp); closedir(d);
                return 1;
            }
            fclose(fp);
        }
        closedir(d);
    }
    return 0;
}
static int progid_of(const char *clsid, char *out, size_t n)
{
    char k[128]; snprintf(k, sizeof k, "HKCR\\CLSID\\%s\\ProgID", clsid);
    const char *v = vb_reg_value(k, "");
    if (v && *v) { snprintf(out, n, "%s", v); return 1; }
    return progid_from_vbr(clsid, out, n);
}
/* the policy of RACMGR's Client Access in the registry file (by ACL: as by Key - Linux has no ACL of a class) */
static int allowed(const char *clsid)
{
    const char *p = vb_reg_value("HKLM\\SOFTWARE\\Microsoft\\Automation Manager", "RemoteActivationPolicy");
    int pol = p && *p ? atoi(p) : 2;
    if (pol == 0) return 0;
    if (pol == 1) return 1;
    char k[128]; snprintf(k, sizeof k, "HKCR\\CLSID\\%s\\AllowRemoteActivation", clsid);
    const char *v = vb_reg_value(k, "");
    return v && (v[0] == 'Y' || v[0] == 'y');
}

/* ---------------------------------------------------------------- the accounts */
static char users_path[4096];
static int anonymous;
static char pwbuf[256];
static const char *lookup(const char *user, const char *domain, void *ctx)
{
    (void)ctx; (void)domain;
    int fd = open(users_path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    struct stat st;
    if (fstat(fd, &st) || (st.st_mode & 077)) { close(fd); LOG("%s is readable by others (chmod 600): not used", users_path); return 0; }
    char buf[8192]; ssize_t n = read(fd, buf, sizeof buf - 1); close(fd);
    if (n <= 0) return 0;
    buf[n] = 0;
    const char *r = 0;
    for (char *line = strtok(buf, "\r\n"); line && !r; line = strtok(0, "\r\n")) {
        while (*line == ' ' || *line == '\t') line++;
        if (!*line || *line == '#') continue;
        char *c = strchr(line, ':');            /* user:password */
        if (!c) continue;
        *c = 0;
        char *bs = strchr(line, '\\'); const char *u = bs ? bs + 1 : line;
        if (!strcasecmp(u, user)) { snprintf(pwbuf, sizeof pwbuf, "%s", c + 1); r = pwbuf; }
    }
    memset(buf, 0, sizeof buf);
    return r;
}

/* ---------------------------------------------------------------- the calls */
static uint32_t u32(const uint8_t *p) { return p[0] | p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void put_objref(rn_buf *b, vbobj o, rn_conn *c)
{
    entry *e = add(o, 0);
    if (!e) { rn_put8(b, 1); return; }
    e->conn = c;
    rn_put8(b, 0); rn_put(b, e->id, 16);
    rn_put32(b, 13); rn_put(b, "ncacn_ip_tcp", 13);
    rn_put32(b, (uint32_t)strlen(hostname) + 1); rn_put(b, hostname, strlen(hostname) + 1);
}
static rn_conn *cur_conn;
/* a value for the client: objects as references of ours */
static void put_val(rn_buf *b, vbvar v)
{
    if (v.vt == VT_DISPATCH && v.u.o) { rn_put16(b, VT_DISPATCH); put_objref(b, v.u.o, cur_conn); return; }
    if (!vb_ra_put_value(b, v)) { vb_err_clear_pending(); rn_put16(b, VT_EMPTY); }
}
static vbvar as_type(vbvar v, unsigned vt)       /* a ByRef value back in the type it came as */
{
    switch (vt) {
    case VT_I2: return vb_v_i(vb_v2i(v));
    case VT_I4: return vb_v_l(vb_v2l(v));
    case VT_R4: return vb_v_f((float)vb_v2d(v));
    case VT_R8: return vb_v_d(vb_v2d(v));
    case VT_CY: return vb_v_c(vb_v2c(v));
    case VT_DATE: return vb_v_date(vb_v2date(v));
    case VT_BOOL: return vb_v_bool(vb_v2bool(v));
    case VT_UI1: return vb_v_byte(vb_v2byte(v));
    case VT_BSTR: return vb_v_s(vb_v2s(v));
    }
    return v;
}
static void put_bstr_s(rn_buf *b, vbs s, int null)
{
    rn_put32(b, (uint32_t)s.len * 2);
    if (s.len) rn_put(b, s.p, (size_t)s.len * 2); else rn_put8(b, null ? 1 : 0);
}
static void ids_of(entry *e, rn_rd *r, rn_buf *o)
{
    rn_get32(r); rn_getp(r, 16); rn_get32(r);
    uint32_t n = rn_get32(r); rn_get32(r);
    if (n > 64) n = 64;
    vb_i32 ids[64]; uint32_t hr = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t l = rn_get32(r); const uint8_t *p = rn_getp(r, l);
        char *nm = p ? rn_utf8(p, l) : strdup("");
        size_t k = strlen(nm); while (k && nm[k - 1] == 0) k--;
        ids[i] = -1;
        if (i == 0) {
            char low[256]; size_t j = 0;
            for (; nm[j] && j < sizeof low - 1; j++) low[j] = (char)tolower((unsigned char)nm[j]);
            low[j] = 0;
            if (has_member(e->o, low)) ids[i] = dispid_of(e, low); else hr = 0x80020006u;   /* DISP_E_UNKNOWNNAME */
        } else ids[i] = dispid_of(e, nm);      /* (named arguments: their names, given to the member by name) */
        free(nm);
    }
    if (r->bad) hr = 0x80070057u;
    rn_put32(o, hr);
    for (uint32_t i = 0; i < n; i++) rn_put32(o, (uint32_t)ids[i]);
    while (o->n < 16) rn_put8(o, 0);
}
static void invoke(entry *e, rn_rd *r, rn_buf *o)
{
    vb_i32 m = vb_mark();
    rn_get32(r);
    vb_i32 id = (vb_i32)rn_get32(r); rn_get32(r);
    uint32_t argc = rn_get32(r), named = rn_get32(r);
    unsigned flags = rn_get16(r), mask = rn_get16(r); rn_getp(r, 16);
    if (argc > 64 || named > argc) { rn_put32(o, 0x80070057u); vb_release(m); return; }
    vbvar wire[64]; unsigned sent[64]; int ffs[64];
    for (uint32_t i = 0; i < argc && !r->bad; i++) {
        sent[i] = r->pos + 2 <= r->n ? (unsigned)(r->p[r->pos] | r->p[r->pos + 1] << 8) : 0;
        ffs[i] = (sent[i] & 0x6000) == 0x6000 && r->pos + 7 <= r->n && !r->p[r->pos + 2] ? r->p[r->pos + 5] | r->p[r->pos + 6] << 8 : -1;
        wire[i] = vb_ra_get_value(r);
    }
    vb_i32 nid[64];
    for (uint32_t j = 0; j < named; j++) nid[j] = (vb_i32)rn_get32(r);
    if (mask & 2) rn_get16(r);
    const char *name = name_of(e, id);
    uint32_t hr = 0;
    vbvar res = vb_v_empty();
    int put = flags & 12;
    vbvar argv[64]; vb_i32 n = 0;
    const char *names[64]; vb_i32 nn = 0;
    if (r->bad || !name) hr = r->bad ? 0x80070057u : 0x80020003u;   /* DISP_E_MEMBERNOTFOUND */
    else {
        /* the arguments in the program's order: the positional ones from the last of rgvarg, the named last */
        /* (Phase 65 part 3) the arguments the client sent by reference (VT_BYREF: its variables; of a Variant:
           VT_BYREF | VT_VARIANT) - a member of a class of the program applies VB6's rules to them (a ByRef parameter
           of another type: 13 - VB6's server, "Twice v", oracle VB-TESTS/DEV-65B out-ra2) */
        vb_u32 lrefs = 0, lvars = 0;
        for (uint32_t k = argc; k-- > (put ? 1u : named);) {
            if (n < 32 && (sent[k] & 0x4000)) { lrefs |= 1u << n; if ((sent[k] & 0xFFF) == VT_VARIANT) lvars |= 1u << n; }
            argv[n++] = wire[k];
        }
        if (!put) for (uint32_t k = named; k-- > 0;) { argv[n++] = wire[k]; names[nn++] = name_of(e, nid[k]) ? name_of(e, nid[k]) : ""; }
        if (put) argv[n++] = wire[0];
        if (!nn) vb_lateref_set(n ? argv : 0, lrefs, lvars, 0);
        vb_i32 kind = (flags & 8) ? VBM_SET : (flags & 4) ? VBM_LET : (flags & 2) ? VBM_GET : VBM_METHOD;
        /* the number of arguments, as the IDispatch of VB6's server checks it (a member of a class of the program:
           its parameters): too few 449 (DISP_E_PARAMNOTOPTIONAL), arguments to a property without parameters 451
           (DISP_E_NOTACOLLECTION), too many 450 (DISP_E_BADPARAMCOUNT) - errors of the call, not of the member */
        const vb_class *cl = vb_oid(e->o) ? vb_oid(e->o)->cls : 0;
        vb_i32 want = kind == VBM_GET ? (VBM_GET | VBM_METHOD) : kind == VBM_METHOD ? (VBM_METHOD | VBM_GET) : kind;
        for (vb_i32 i = 0; cl && *name && i < cl->nmembers; i++) {
            const vb_member *mb = &cl->members[i];
            if (!(mb->kind & want) || strcmp(mb->name, name) || !mb->pname) continue;
            vb_i32 given = n, need = mb->nparams - mb->nopt;   /* (a Let / Set: the value is a parameter too) */
            if (given < need && !nn) hr = 0x8002000Fu;
            else if (given > 0 && mb->nparams == 0 && (mb->kind & VBM_GET)) hr = 0x80020011u;
            else if (given > mb->nparams && mb->nopt == 0) hr = 0x8002000Eu;
            break;
        }
        if (!hr) {
            cur_conn = e->conn;
            vb_lateref_failed = 0;
            res = nn ? vb_late_on(e->o, name, kind, n, argv, nn, names) : vb_late_o(e->o, name, kind, n, argv);
            if (vb_errpend && vb_lateref_failed) {  /* (an argument refused: DispInvoke's HRESULT, as VB6's server) */
                hr = vb_lateref_failed == 6 ? 0x8002000Au : 0x80020005u;
                vb_err_clear_pending(); res = vb_v_empty();
            } else if (vb_errpend) hr = 0x80020009u;
            vb_lateref_failed = 0;
        }
        vb_lateref_set(0, 0, 0, 0);
    }
    /* the EXCEPINFO of the error the member raised */
    vbs src = { 0, 0, 0 }, desc = { 0, 0, 0 }, hf = { 0, 0, 0 }; vb_i32 num = 0, ctx = 0;
    int has = 0;
    if (hr == 0x80020009u) {
        vb_err_pending_parts(&num, &src, &desc);
        vb_err_pending_helpinfo(&hf, &ctx);
        vb_err_leave_pending();                 /* (it stays in the server's Err, as VB6's: Err.Raise keeps it) */
        has = 1;
        res = vb_v_empty();
    }
    rn_put32(o, hr);
    /* ByRef arguments back (rgvarg order), in the type they came as */
    for (uint32_t i = 0; i < argc; i++) {
        if (!(sent[i] & 0x4000)) continue;
        vb_i32 at = put ? (i == 0 ? n - 1 : (vb_i32)(argc - 1 - i)) : (i < named ? (vb_i32)(argc - named + (named - 1 - i)) : (vb_i32)(argc - 1 - i));
        vbvar v = (hr == 0 || hr == 0x80020009u) && at >= 0 && at < n ? argv[at] : wire[i];
        unsigned base = sent[i] & ~0x4000u;
        size_t wat = o->n;
        rn_put16(o, sent[i]);
        if (base == VT_VARIANT) put_val(o, v);
        else if (base & VT_ARRAY) {             /* (an array goes back with the features it came with: a fixed one) */
            rn_buf t = { 0 };
            put_val(&t, v);
            if (t.n >= 2) rn_put(o, t.p + 2, t.n - 2);
            rn_free(&t);
            if (ffs[i] >= 0 && o->n >= wat + 7 && !o->p[wat + 2]) { o->p[wat + 5] = (uint8_t)ffs[i]; o->p[wat + 6] = (uint8_t)(ffs[i] >> 8); }
        }
        else {
            rn_buf t = { 0 };
            put_val(&t, as_type(v, base));
            if (vb_errpend) vb_err_clear_pending();
            if (t.n >= 2) rn_put(o, t.p + 2, t.n - 2);   /* (the value without its VARTYPE: the one sent goes) */
            rn_free(&t);
        }
    }
    if (mask & 2) put_val(o, res);
    vb_u32 sc = (vb_u32)num;
    if (has && num > 0 && num <= 65535) sc = 0x800A0000u | (vb_u32)num;
    rn_put16(o, 0); rn_put16(o, 0);
    rn_put32(o, has ? 0x00010000u : 0); rn_put32(o, has ? 0x00010004u : 0); rn_put32(o, has && hf.len ? 0x00010008u : 0);
    rn_put32(o, has ? (uint32_t)ctx : 0); rn_put32(o, 0); rn_put32(o, 0); rn_put32(o, has ? sc : 0);
    put_bstr_s(o, src, !has); put_bstr_s(o, desc, !has); put_bstr_s(o, hf, !has || !hf.len);
    rn_put32(o, 0);
    if (has) LOG("a call raised error %d", (int)num);
    vb_sfree(&src); vb_sfree(&desc); vb_sfree(&hf);
    vb_release(m);
}
static uint32_t request(rn_srv *s, rn_conn *c, unsigned opnum, const uint8_t *object, const uint8_t *in, size_t n, rn_buf *out)
{
    (void)s; (void)object;
    if (opnum == 0) {
        if (n < 52) return 0x6f7;
        uint32_t flags = u32(in + 48);
        uint32_t hr = 0;
        entry *e = 0;
        char clsid[39]; rn_guid_text(in + 32, clsid);
        if (flags & 0x80000000u) {
            e = find(in + 16);
            if (!e) hr = 0x800401FDu;
        } else if (!allowed(clsid)) { hr = 0x80070005u; LOG("remote creation of %s refused (the policy)", clsid); }
        else {
            char progid[256];
            if (!progid_of(clsid, progid, sizeof progid)) { hr = 0x80040154u; LOG("%s: no class of a component", clsid); }
            else {
                vb_i32 m = vb_mark();
                vbobj o = vb_createobject(vb_sfromutf8(progid), vb_v_missing());
                if (vb_errpend || !o) { vb_i32 num = 0; vbs a, b; vb_err_pending_parts(&num, &a, &b); vb_sfree(&a); vb_sfree(&b);
                                        vb_err_clear_pending(); hr = num == 429 ? 0x80040154u : 0x80004005u; LOG("%s: error %d", progid, (int)num); }
                else { e = add(o, in + 16); LOG("object of %s made for %s", progid, c->authed ? c->ntlm.user : "(anonymous)"); }
                vb_release(m);
            }
        }
        if (e) { e->contexts++; e->conn = c; }
        rn_put32(out, 0);
        if (e) rn_put(out, e->id, 16); else rn_zero(out, 16);
        rn_put32(out, hr);
        return 0;
    }
    if (opnum == 2) {
        if (n < 48) return 0x6f7;
        entry *e = find(in + 16);
        static const uint8_t IIDD[16] = { 0x00, 0x04, 0x02, 0x00, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46 };
        static const uint8_t IIDU[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46 };
        rn_put32(out, !e ? 0x800401FDu : (!memcmp(in + 32, IIDD, 16) || !memcmp(in + 32, IIDU, 16)) ? 0 : 0x80004002u);
        return 0;
    }
    if (opnum == 3) {
        if (n < 64) return 0x6f7;
        rn_rd h = { in, n, 0, 0 };
        const uint8_t *id = (rn_getp(&h, 16), rn_getp(&h, 16)); rn_getp(&h, 16);
        uint32_t meth = rn_get32(&h); rn_get32(&h); uint32_t sz = rn_get32(&h); rn_get32(&h);
        const uint8_t *pay = rn_getp(&h, sz);
        entry *e = id ? find(id) : 0;
        rn_buf pl = { 0 };
        if (!e || !pay) rn_put32(&pl, 0x800401FDu);
        else {
            rn_rd r = { pay, sz, 0, 0 };
            if (meth == 7) { rn_put32(&pl, 1); rn_zero(&pl, 12); }
            else if (meth == 5) ids_of(e, &r, &pl);
            else if (meth == 6) invoke(e, &r, &pl);
            else if (meth == 4) { rn_put32(&pl, 0x80004001u); rn_put8(&pl, 1); }   /* (no type information here) */
            else rn_put32(&pl, 0x80004001u);
        }
        rn_put32(out, (uint32_t)pl.n); rn_put32(out, 0x00020000u); rn_put32(out, (uint32_t)pl.n); rn_put32(out, 0);
        rn_put32(out, (uint32_t)pl.n); rn_put(out, pl.p, pl.n);
        rn_align(out, 4); rn_put32(out, 0);
        rn_free(&pl);
        return 0;
    }
    if (opnum == 4) {
        if (n < 36) return 0x6f7;
        entry *e = find(in + 20);
        if (e && --e->contexts <= 0) drop(e);
        rn_zero(out, 20);
        return 0;
    }
    return 0x1c010002u;                         /* nca_s_op_rng_error */
}
static void closed(rn_srv *s, rn_conn *c)       /* the rundown of the connection's contexts */
{
    (void)s;
    for (;;) {
        entry *v = 0;
        for (entry *e = table; e; e = e->next) if (e->conn == c) { v = e; break; }
        if (!v) break;
        LOG("client gone: its object released");
        drop(v);
    }
}

/* ---------------------------------------------------------------- the endpoint mapper (port 135, when it may) */
static int ra_port;
static void epmap_answer(int fd)
{
    /* one bind and one ept_map: the tower of the interface with our port */
    uint8_t buf[2048]; ssize_t n = recv(fd, buf, sizeof buf, 0);
    if (n < 24 || buf[2] != 11) return;
    uint32_t call = u32(buf + 12);
    uint8_t ack[] = { 5, 0, 12, 3, 0x10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                      0xd0, 0x16, 0xd0, 0x16, 0x45, 0x23, 0, 0, 4, 0, '1', '3', '5', 0, 0, 0,
                      1, 0, 0, 0, 0, 0, 0, 0, 0x04, 0x5d, 0x88, 0x8a, 0xeb, 0x1c, 0xc9, 0x11, 0x9f, 0xe8, 0x08, 0x00, 0x2b, 0x10, 0x48, 0x60, 2, 0, 0, 0 };
    ack[8] = sizeof ack; memcpy(ack + 12, &call, 4);
    if (send(fd, ack, sizeof ack, MSG_NOSIGNAL) < 0) return;
    n = recv(fd, buf, sizeof buf, 0);
    if (n < 24 || buf[2] != 0) return;
    call = u32(buf + 12);
    const uint8_t *st = buf + 24; size_t sn = (size_t)n - 24;
    if (sn < 44) return;
    rn_rd r = { st, sn, 0, 0 };
    rn_get32(&r); rn_getp(&r, 16); rn_get32(&r); uint32_t tl = rn_get32(&r); rn_get32(&r);
    const uint8_t *tw = rn_getp(&r, tl);
    static const uint8_t RAIID[16] = { 0xc0, 0xeb, 0x4f, 0xfa, 0x91, 0x45, 0xce, 0x11, 0x95, 0xe5, 0x00, 0xaa, 0x00, 0x51, 0xe5, 0x10 };
    int ours = tw && tl > 20 && !memcmp(tw + 5, RAIID, 16);
    rn_buf o = { 0 };
    rn_zero(&o, 20);
    if (ours) {
        rn_buf t = { 0 };
        rn_put(&t, tw, tl);
        for (size_t i = 0; i + 4 < t.n; i++)    /* the port of floor 4 (lhs 0x07) */
            if (t.p[i] == 1 && t.p[i + 1] == 0 && t.p[i + 2] == 7 && t.p[i + 3] == 2 && t.p[i + 4] == 0) { t.p[i + 5] = (uint8_t)(ra_port >> 8); t.p[i + 6] = (uint8_t)ra_port; break; }
        rn_put32(&o, 1); rn_put32(&o, 4); rn_put32(&o, 0); rn_put32(&o, 1); rn_put32(&o, 3);
        rn_put32(&o, (uint32_t)t.n); rn_put32(&o, (uint32_t)t.n); rn_put(&o, t.p, t.n); rn_align(&o, 4);
        rn_put32(&o, 0);
        rn_free(&t);
    } else { rn_put32(&o, 0); rn_put32(&o, 4); rn_put32(&o, 0); rn_put32(&o, 0); rn_put32(&o, 0x16c9a0d6u); }
    rn_buf p = { 0 };
    uint8_t h[24] = { 5, 0, 2, 3, 0x10, 0, 0, 0 };
    rn_put(&p, h, 24); rn_put(&p, o.p, o.n);
    p.p[8] = (uint8_t)p.n; p.p[9] = (uint8_t)(p.n >> 8); memcpy(p.p + 12, &call, 4);
    p.p[16] = (uint8_t)o.n; p.p[17] = (uint8_t)(o.n >> 8);
    if (send(fd, p.p, p.n, MSG_NOSIGNAL) < 0) { }
    rn_free(&p); rn_free(&o);
}

/* ---------------------------------------------------------------- main */
static int listen_on(int port)
{
    int s = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) return -1;
    int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 16)) { close(s); return -1; }
    return s;
}
static volatile sig_atomic_t stop;
static void on_sig(int s) { (void)s; stop = 1; }
extern int vb_remote_off;
int main(int argc, char **argv)
{
    vb_init(argc, argv);
    vb_command_override = "-Embedding";       /* (Command$ of the components: as COM starts VB6's ActiveX EXE) */
    vb_remote_off = 1;
    int port = 0, epmap = 0, epmap_port = 135;
    const char *portfile = 0;
    const char *x = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    if (x && *x) snprintf(users_path, sizeof users_path, "%s/linbasic-studio/automation-manager-users", x);
    else snprintf(users_path, sizeof users_path, "%s/.config/linbasic-studio/automation-manager-users", h ? h : ".");
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--port-file") && i + 1 < argc) portfile = argv[++i];
        else if (!strcmp(argv[i], "--epmap")) epmap = 1;
        else if (!strcmp(argv[i], "--epmap-port") && i + 1 < argc) { epmap = 1; epmap_port = atoi(argv[++i]); }
        else if (!strcmp(argv[i], "--anonymous")) anonymous = 1;
        else if (!strcmp(argv[i], "--users") && i + 1 < argc) snprintf(users_path, sizeof users_path, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--log") && i + 1 < argc) logf = fopen(argv[++i], "a");
        else if (!strcmp(argv[i], "--cleanup-age") && i + 1 < argc) cleanup_age = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--path") && i + 1 < argc) vb_probe_add(argv[++i], 0);
        else {
            printf("lbautmgr - the Automation Manager of LinBASIC Studio (Remote Automation server)\n"
                   "  --port N         the TCP port (clients: NetworkAddress host[N]); 0: a free one\n"
                   "  --port-file F    write the port into F\n"
                   "  --epmap          answer the endpoint mapper's port 135 too (it needs the right to listen there)\n"
                   "  --epmap-port N   answer the endpoint mapper on port N (port 135 redirected to it)\n"
                   "  --users F        the accounts that may connect (lines user:password, chmod 600)\n"
                   "  --anonymous      clients without authentication too (AuthenticationLevel 1)\n"
                   "  --path DIR       a folder of components (plug-ins) more\n"
                   "  --log F          the log\n");
            return 2;
        }
    }
    gethostname(hostname, sizeof hostname - 1);
    signal(SIGPIPE, SIG_IGN); signal(SIGTERM, on_sig); signal(SIGINT, on_sig);
    int ls = listen_on(port);
    if (ls < 0) { LOG("cannot listen on port %d: %s", port, strerror(errno)); return 1; }
    struct sockaddr_in a; socklen_t al = sizeof a;
    getsockname(ls, (struct sockaddr *)&a, &al);
    ra_port = ntohs(a.sin_port);
    int es = epmap ? listen_on(epmap_port) : -1;
    if (epmap && es < 0) LOG("the endpoint mapper's port %d: %s (clients must name the port)", epmap_port, strerror(errno));
    if (es >= 0) { struct sockaddr_in ea; socklen_t eal = sizeof ea; if (!getsockname(es, (struct sockaddr *)&ea, &eal)) epmap_port = ntohs(ea.sin_port); }
    if (portfile) { FILE *f = fopen(portfile, "w"); if (f) { fprintf(f, "%d\n", ra_port); fclose(f); } }
    char eps[40] = "";
    if (es >= 0) snprintf(eps, sizeof eps, ", the endpoint mapper on %d", epmap_port);
    LOG("started on port %d%s%s", ra_port, eps, anonymous ? ", clients without authentication too" : "");
    static const uint8_t RAIID[16] = { 0xc0, 0xeb, 0x4f, 0xfa, 0x91, 0x45, 0xce, 0x11, 0x95, 0xe5, 0x00, 0xaa, 0x00, 0x51, 0xe5, 0x10 };
    rn_srv srv; memset(&srv, 0, sizeof srv);
    srv.iid = RAIID; srv.vmaj = 4; srv.vmin = 0; srv.allow_noauth = anonymous; srv.look = lookup;
    srv.computer = hostname; srv.request = request; srv.closed = closed;
    rn_sconn *conns[256]; int nc = 0;
    time_t last_sweep = time(0);
    while (!stop) {
        struct pollfd pf[260]; int np = 0;
        pf[np].fd = ls; pf[np++].events = POLLIN;
        if (es >= 0) { pf[np].fd = es; pf[np++].events = POLLIN; }
        for (int i = 0; i < nc; i++) { pf[np].fd = rn_sconn_conn(conns[i])->fd; pf[np++].events = POLLIN; }
        int r = poll(pf, (nfds_t)np, 1000);
        if (r < 0 && errno != EINTR) break;
        if (time(0) - last_sweep > 60) {        /* objects given back that no client took */
            last_sweep = time(0);
            for (entry *e = table, *nx; e; e = nx) { nx = e->next; if (!e->contexts && time(0) - e->made > cleanup_age) drop(e); }
        }
        if (r <= 0) continue;
        int k = 0;
        if (pf[k++].revents & POLLIN) {
            int fd = accept4(ls, 0, 0, SOCK_CLOEXEC);
            if (fd >= 0 && nc < 256) {
                struct timeval tv = { 30, 0 };   /* (one server for all: a PDU that stops halfway drops its client) */
                setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
                conns[nc++] = rn_sconn_new(fd); LOG("a client connected (%d)", nc);
            }
            else if (fd >= 0) close(fd);
        }
        if (es >= 0 && (pf[k++].revents & POLLIN)) {
            int fd = accept4(es, 0, 0, SOCK_CLOEXEC);
            if (fd >= 0) {                      /* (a client that says nothing does not hold the others up) */
                struct timeval tv = { 5, 0 };
                setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
                epmap_answer(fd); close(fd);
            }
        }
        for (int i = 0; i < nc;) {
            short re = pf[k++].revents;
            if (re & (POLLIN | POLLHUP | POLLERR)) {
                if (!rn_sconn_step(&srv, conns[i])) {
                    rn_sconn_free(&srv, conns[i]);
                    conns[i] = conns[--nc];
                    /* (the poll entries after this one were for the shifted connections: next round) */
                    break;
                }
            }
            i++;
        }
    }
    for (int i = 0; i < nc; i++) rn_sconn_free(&srv, conns[i]);
    while (table) drop(table);
    LOG("stopped");
    return 0;
}
#endif
