/* dhtmlsrv.c - the pages of a DHTML Application made by LinBASIC Studio, in Internet Explorer (Phase 61, Windows).
 *
 * A DHTML Application is an ActiveX DLL (comserver.c); each DHTML Page designer is a class of it whose object the
 * page names: <object id="DHTMLPage1" classid="clsid:..." width=0 height=0> right after <BODY>, as VB6's Make
 * writes it (lbvc write_dhtml_pages). Internet Explorer makes that object while it reads the page and gives it its
 * client site (IOleObject::SetClientSite; IObjectWithSite::SetSite for a container that knows only that): the site's
 * container is the document (IHTMLDocument2), its parentWindow the window. What VB6's DHTMLPage runtime
 * (MSHtmPgr.dll) does then, this does (oracle VB-TESTS/DEV-61, IE 11, Win7-32): the class gets Load at once (the
 * elements after the object are not there yet: 424), the document's and the window's events are connected at once,
 * those of the elements when the document is complete; an event comes from the element's own connection point (its
 * default source interface, as WithEvents connects - the names of its events from its type information) into the
 * class's procedure (dhtml.c vb_dhtml_fire); a Function that returns False answers VARIANT_FALSE, which cancels what
 * IE does then. IOleObject::Close or a site of 0: Unload, the connections let go; IE lets the object go: Terminate.
 * IObjectSafety says the object is safe (no question of IE's "ActiveX controls ... not marked as safe").
 * The objects are the wrappers of com.c (vb_com_qi_hook gives these interfaces).
 * VBRT_DHTML_LOG=<file>: what Internet Explorer asks (dhtml.c's trace).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception. */
#ifdef _WIN32
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <olectl.h>
#include <ocidl.h>
#include <objsafe.h>
#include <mshtml.h>
#include <stddef.h>
#define VB_WINDOWS_VT
#include "vbrt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const vb_comsrv vb_comsrv_def;
extern VB_IMPORT vb_i32 (*vb_com_qi_hook)(vbobj o, void *identity, const void *riid, void **pv);
extern VB_IMPORT void (*vb_com_ccw_gone_hook)(vbobj o);
void vb_err_clear_pending(void);
char *vb_com_stack_enter(unsigned long *tid);
void vb_com_stack_leave(char *old, unsigned long tid);

static const IID DH_IID_IHTMLDocument2 = { 0x332C4425, 0x26CB, 0x11D0, { 0xB4, 0x83, 0x00, 0xC0, 0x4F, 0xD9, 0x01, 0x19 } };
static const IID DH_IID_IHTMLWindow2 = { 0x332C4427, 0x26CB, 0x11D0, { 0xB4, 0x83, 0x00, 0xC0, 0x4F, 0xD9, 0x01, 0x19 } };
static const IID DH_IID_IHTMLDocument3 = { 0x3050F485, 0x98B5, 0x11CF, { 0xBB, 0x82, 0x00, 0xAA, 0x00, 0xBD, 0xCE, 0x0B } };
static const IID DH_DIID_HTMLElementEvents2 = { 0x3050F60F, 0x98B5, 0x11CF, { 0xBB, 0x82, 0x00, 0xAA, 0x00, 0xBD, 0xCE, 0x0B } };
static const IID DH_DIID_HTMLDocumentEvents2 = { 0x3050F613, 0x98B5, 0x11CF, { 0xBB, 0x82, 0x00, 0xAA, 0x00, 0xBD, 0xCE, 0x0B } };
static const IID DH_DIID_HTMLWindowEvents2 = { 0x3050F625, 0x98B5, 0x11CF, { 0xBB, 0x82, 0x00, 0xAA, 0x00, 0xBD, 0xCE, 0x0B } };
static const IID DH_IID_IObjectSafety = { 0xCB5BDC81, 0x93C1, 0x11CF, { 0x8F, 0x20, 0x00, 0x80, 0x5F, 0x2C, 0xD0, 0x64 } };

static void T(const char *fmt, ...)
{
    char b[1024];
    va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    vb_dhtml_trace(b);
}

/* ---------------------------------------------------------------- an event connection (a sink) */
typedef struct dhpage dhpage;
typedef struct dhsink {
    const IDispatchVtbl *vt;
    LONG refs;
    dhpage *pg;                                 /* (0 when the page has gone) */
    char target[128];                           /* the element's ID, "document", "basewindow" */
    char *events;                               /* ",onclick,onmouseover," (lower case) */
    IConnectionPoint *cp;
    DWORD cookie;
    ITypeInfo *ti;                              /* the source interface: the names of its DISPIDs */
    IID iid;
    int internal;                               /* the runtime's own (the document's readyState: Load, the elements) */
    struct dhsink *next;
} dhsink;

struct dhpage {
    const IOleObjectVtbl *oo;
    const IObjectWithSiteVtbl *ows;
    const void *os;                             /* IObjectSafety */
    IUnknown *outer;
    vbobj obj;
    vbobj rt;                                   /* the class's runtime object (dhtml.c) */
    IOleClientSite *site;
    IUnknown *wsite;                            /* IObjectWithSite's */
    IHTMLDocument2 *doc;
    IDispatch *win;
    dhsink *sinks;
    char *pending;                              /* the handlers of elements not there yet ("t|e|f\n") */
    int attached, closed, loaded;
    struct dhpage *next;
};
static dhpage *pages;
static void bind_pending(dhpage *pg);
static void dh_state(dhpage *pg);
#define DH_OF(p, f) ((dhpage *)((char *)(p) - offsetof(dhpage, f)))

static HRESULT STDMETHODCALLTYPE sk_qi(IDispatch *This, REFIID r, void **pv)
{
    dhsink *s = (dhsink *)This;
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IDispatch) || IsEqualGUID(r, &s->iid)) {
        *pv = This; InterlockedIncrement(&s->refs); return S_OK;
    }
    *pv = 0;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE sk_addref(IDispatch *This) { return (ULONG)InterlockedIncrement(&((dhsink *)This)->refs); }
static ULONG STDMETHODCALLTYPE sk_release(IDispatch *This)
{
    dhsink *s = (dhsink *)This;
    LONG n = InterlockedDecrement(&s->refs);
    if (!n) { if (s->ti) ITypeInfo_Release(s->ti); free(s->events); free(s); }
    return (ULONG)n;
}
static HRESULT STDMETHODCALLTYPE sk_gtic(IDispatch *This, UINT *n) { (void)This; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE sk_gti(IDispatch *This, UINT i, LCID l, ITypeInfo **t) { (void)This; (void)i; (void)l; *t = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE sk_gidn(IDispatch *This, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *d)
{ (void)This; (void)r; (void)n; (void)c; (void)l; (void)d; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE sk_invoke(IDispatch *This, DISPID id, REFIID r, LCID l, WORD f, DISPPARAMS *p,
                                           VARIANT *res, EXCEPINFO *ei, UINT *ae)
{
    (void)r; (void)l; (void)f; (void)p; (void)ei; (void)ae;
    dhsink *s = (dhsink *)This;
    if (!s->pg || !s->pg->rt || s->pg->closed || !s->ti) return S_OK;
    BSTR nm = 0; UINT got = 0;
    if (FAILED(ITypeInfo_GetNames(s->ti, id, &nm, 1, &got)) || !got || !nm) return S_OK;
    char ev[128];
    WideCharToMultiByte(CP_UTF8, 0, nm, -1, ev, sizeof ev, 0, 0);
    SysFreeString(nm);
    for (char *q = ev; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
    char key[140];
    snprintf(key, sizeof key, ",%s,", ev);
    dhpage *pg = s->pg;
    if (s->internal || !strstr(s->events, key)) {  /* the document's readyState: Load, the elements when complete */
        if (s->internal && !strcmp(ev, "onreadystatechange")) {
            unsigned long st0; char *sl0 = vb_com_stack_enter(&st0);
            IUnknown_AddRef(pg->outer);
            dh_state(pg);
            IUnknown_Release(pg->outer);
            vb_com_stack_leave(sl0, st0);
        }
        return S_OK;
    }
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_i32 m = vb_mark();
    IUnknown_AddRef(pg->outer);
    T("event %s.%s", s->target, ev);
    vbobj eo = 0;                               /* the window's event (IHTMLWindow2::get_event, not by IDispatch: IE 11
                                                   gives the procedures its CEventObj then - TypeName DispCEventObj) */
    IHTMLWindow2 *w2 = 0;
    if (pg->win && SUCCEEDED(IDispatch_QueryInterface(pg->win, &DH_IID_IHTMLWindow2, (void **)&w2)) && w2) {
        IHTMLEventObj *e = 0;
        if (SUCCEEDED(IHTMLWindow2_get_event(w2, &e)) && e) eo = vb_com_from_unk(e);
        IHTMLWindow2_Release(w2);
    }
    vb_dhtml_event(pg->rt, eo, 1);
    vbvar v = vb_dhtml_fire(pg->rt, s->target, ev);
    vb_dhtml_event(pg->rt, eo, 0);
    if (v.vt == VT_BOOL && res) { VariantInit(res); res->vt = VT_BOOL; res->boolVal = v.u.i ? VARIANT_TRUE : VARIANT_FALSE; }
    vb_err_clear_pending();
    vb_release(m);
    IUnknown_Release(pg->outer);
    vb_com_stack_leave(slim, stid);
    return S_OK;
}
static const IDispatchVtbl sk_vtbl = { sk_qi, sk_addref, sk_release, sk_gtic, sk_gti, sk_gidn, sk_invoke };

/* the default source interface of an object (IProvideClassInfo, as WithEvents) and its type information */
static int source_of(IUnknown *o, IID *iid, ITypeInfo **ti, const IID *fallback)
{
    *ti = 0;
    IProvideClassInfo2 *pci2 = 0;
    IProvideClassInfo *pci = 0;
    ITypeInfo *ct = 0;
    *iid = *fallback;
    if (SUCCEEDED(IUnknown_QueryInterface(o, &IID_IProvideClassInfo2, (void **)&pci2)) && pci2) {
        IID g;
        if (SUCCEEDED(IProvideClassInfo2_GetGUID(pci2, GUIDKIND_DEFAULT_SOURCE_DISP_IID, &g))) *iid = g;
        IProvideClassInfo2_GetClassInfo(pci2, &ct);
        IProvideClassInfo2_Release(pci2);
    } else if (SUCCEEDED(IUnknown_QueryInterface(o, &IID_IProvideClassInfo, (void **)&pci)) && pci) {
        IProvideClassInfo_GetClassInfo(pci, &ct);
        IProvideClassInfo_Release(pci);
    }
    if (ct) {                                   /* the coclass: its [default, source] interface */
        TYPEATTR *ta = 0;
        if (SUCCEEDED(ITypeInfo_GetTypeAttr(ct, &ta)) && ta) {
            for (UINT i = 0; i < ta->cImplTypes && !*ti; i++) {
                INT fl = 0; HREFTYPE h; ITypeInfo *it = 0;
                if (FAILED(ITypeInfo_GetImplTypeFlags(ct, i, &fl))) continue;
                if ((fl & (IMPLTYPEFLAG_FDEFAULT | IMPLTYPEFLAG_FSOURCE)) != (IMPLTYPEFLAG_FDEFAULT | IMPLTYPEFLAG_FSOURCE)) continue;
                if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(ct, i, &h)) && SUCCEEDED(ITypeInfo_GetRefTypeInfo(ct, h, &it)) && it) {
                    TYPEATTR *a2 = 0;
                    if (SUCCEEDED(ITypeInfo_GetTypeAttr(it, &a2)) && a2) { *iid = a2->guid; ITypeInfo_ReleaseTypeAttr(it, a2); }
                    *ti = it;
                }
            }
            ITypeInfo_ReleaseTypeAttr(ct, ta);
        }
        ITypeInfo_Release(ct);
    }
    if (!*ti) {                                 /* the fallback interface's information, from MSHTML's type library */
        ITypeLib *tl = 0;
        static const GUID LIBID_MSHTML_ = { 0x3050F1C5, 0x98B5, 0x11CF, { 0xBB, 0x82, 0x00, 0xAA, 0x00, 0xBD, 0xCE, 0x0B } };
        if (SUCCEEDED(LoadRegTypeLib(&LIBID_MSHTML_, 4, 0, 0, &tl)) && tl) {
            *iid = *fallback;
            ITypeLib_GetTypeInfoOfGuid(tl, fallback, ti);
            ITypeLib_Release(tl);
        }
    }
    return *ti != 0;
}

static dhsink *connect(dhpage *pg, IUnknown *o, const char *target, const char *events, const IID *fallback)
{
    IConnectionPointContainer *cpc = 0;
    dhsink *s = (dhsink *)calloc(1, sizeof *s);
    if (!s) return 0;
    s->vt = &sk_vtbl; s->refs = 1; s->pg = pg;
    snprintf(s->target, sizeof s->target, "%s", target);
    s->events = _strdup(events);
    source_of(o, &s->iid, &s->ti, fallback);
    HRESULT hr = IUnknown_QueryInterface(o, &IID_IConnectionPointContainer, (void **)&cpc);
    if (SUCCEEDED(hr) && cpc) {
        hr = IConnectionPointContainer_FindConnectionPoint(cpc, &s->iid, &s->cp);
        if (FAILED(hr) && !IsEqualGUID(&s->iid, fallback)) {
            s->iid = *fallback;
            if (s->ti) { ITypeInfo_Release(s->ti); s->ti = 0; }
            source_of(o, &s->iid, &s->ti, fallback);
            s->iid = *fallback;
            hr = IConnectionPointContainer_FindConnectionPoint(cpc, &s->iid, &s->cp);
        }
        if (SUCCEEDED(hr) && s->cp) hr = IConnectionPoint_Advise(s->cp, (IUnknown *)s, &s->cookie);
        IConnectionPointContainer_Release(cpc);
    }
    T("connect %s (%s): %08lx", target, events, (unsigned long)hr);
    if (FAILED(hr) || !s->cp) { if (s->cp) IConnectionPoint_Release(s->cp); s->pg = 0; sk_release((IDispatch *)s); return 0; }
    s->next = pg->sinks; pg->sinks = s;
    return s;
}

/* the element of an ID (IHTMLDocument3::getElementById), or 0 */
static IUnknown *element(dhpage *pg, const char *id)
{
    IHTMLDocument3 *d3 = 0;
    IHTMLElement *e = 0;
    if (!pg->doc || FAILED(IHTMLDocument2_QueryInterface(pg->doc, &DH_IID_IHTMLDocument3, (void **)&d3)) || !d3) return 0;
    WCHAR w[256];
    MultiByteToWideChar(CP_UTF8, 0, id, -1, w, 256);
    BSTR b = SysAllocString(w);
    IHTMLDocument3_getElementById(d3, b, &e);
    SysFreeString(b);
    IHTMLDocument3_Release(d3);
    return (IUnknown *)e;
}

/* the handlers "t|e|f\n" of one target together: ",e1,e2," */
static void bind_list(dhpage *pg, const char *defs, int now)
{
    char *copy = _strdup(defs ? defs : ""), *rest = 0;
    size_t rl = 0;
    enum { DONE_N = 4096, EVS_N = 2048 };       /* (on the heap: no stack probe, which tcc does not link) */
    char *done = (char *)calloc(DONE_N, 1), *evs = (char *)calloc(EVS_N, 1);
    if (!done || !evs) { free(done); free(evs); free(copy); return; }
    strcpy(done, ",");
    for (char *line = strtok(copy, "\n"); line; line = strtok(0, "\n")) {
        char t[128] = { 0 };
        const char *bar = strchr(line, '|');
        if (!bar) continue;
        snprintf(t, sizeof t, "%.*s", (int)(bar - line), line);
        char key[140];
        snprintf(key, sizeof key, ",%s,", t);
        if (strstr(done, key)) continue;            /* (this target: done with its first line) */
        if (strlen(done) + strlen(t) + 2 < DONE_N) { strcat(done, t); strcat(done, ","); }
        strcpy(evs, ",");
        /* the events of this target */
        const char *p = defs;
        while (p && *p) {
            const char *e = strchr(p, '\n');
            size_t n = e ? (size_t)(e - p) : strlen(p);
            if (n > strlen(t) + 1 && !strncmp(p, t, strlen(t)) && p[strlen(t)] == '|') {
                const char *ev = p + strlen(t) + 1, *b2 = memchr(ev, '|', n - strlen(t) - 1);
                size_t en = b2 ? (size_t)(b2 - ev) : n - strlen(t) - 1;
                if (strlen(evs) + en + 2 < EVS_N) { strncat(evs, ev, en); strcat(evs, ","); }
            }
            p = e ? e + 1 : 0;
        }
        IUnknown *o = 0;
        const IID *fb = &DH_DIID_HTMLElementEvents2;
        if (!strcmp(t, "document")) { if (pg->doc) { o = (IUnknown *)pg->doc; IUnknown_AddRef(o); } fb = &DH_DIID_HTMLDocumentEvents2; }
        else if (!strcmp(t, "basewindow")) { if (pg->win) { o = (IUnknown *)pg->win; IUnknown_AddRef(o); } fb = &DH_DIID_HTMLWindowEvents2; }
        else o = element(pg, t);
        if (o) { connect(pg, o, t, evs, fb); IUnknown_Release(o); continue; }
        if (!now) { T("no element %s", t); continue; }
        /* not there yet: its lines wait for the document */
        const char *q = defs;
        while (q && *q) {
            const char *e = strchr(q, '\n');
            size_t n = e ? (size_t)(e - q) : strlen(q);
            if (n > strlen(t) && !strncmp(q, t, strlen(t)) && q[strlen(t)] == '|') {
                rest = (char *)realloc(rest, rl + n + 2);
                memcpy(rest + rl, q, n); rl += n; rest[rl++] = '\n'; rest[rl] = 0;
            }
            q = e ? e + 1 : 0;
        }
    }
    free(copy);
    free(done);
    free(evs);
    if (now) { free(pg->pending); pg->pending = rest; }
    else free(rest);
}
/* the document's readyState: Load when it is no longer "loading" (VB6's runtime in IE 11: readyState "interactive",
   the object in the page and nothing after it, oracle DEV-61 t1), then the procedures' connections; the elements not
   there yet when it is complete */
static int ready_state(dhpage *pg, const char *what)
{
    if (!pg->rt) return 0;
    char rs[32];
    vb_dhtml_ready(pg->rt, rs, sizeof rs);
    T("readyState %s", rs);
    return !strcmp(rs, what);
}
static void load_now(dhpage *pg)
{
    if (pg->loaded || !pg->rt) return;
    pg->loaded = 1;
    vb_i32 m = vb_mark();
    vbvar r = vb_dhtml_fire(pg->rt, "", "load");
    vb_vfree(&r);
    vb_err_clear_pending();
    if (pg->rt && !pg->closed) bind_list(pg, vb_dhtml_handlers(pg->rt), 1);
    vb_release(m);
}
static void dh_state(dhpage *pg)
{
    if (pg->closed) return;
    if (!pg->loaded && !ready_state(pg, "loading")) load_now(pg);
    bind_pending(pg);
}
static void bind_pending(dhpage *pg)
{
    if (!pg->pending || !ready_state(pg, "complete")) return;
    char *p = pg->pending;
    pg->pending = 0;
    bind_list(pg, p, 0);
    free(p);
}

/* the site: the document, the window, Load, the connections */
static void attach(dhpage *pg, IUnknown *site)
{
    if (pg->attached || !site) return;
    IOleClientSite *cs = 0;
    IOleContainer *ct = 0;
    if (FAILED(IUnknown_QueryInterface(site, &IID_IOleClientSite, (void **)&cs)) || !cs) return;
    HRESULT hr = IOleClientSite_GetContainer(cs, &ct);
    IOleClientSite_Release(cs);
    if (FAILED(hr) || !ct) { T("no container: %08lx", (unsigned long)hr); return; }
    hr = IOleContainer_QueryInterface(ct, &DH_IID_IHTMLDocument2, (void **)&pg->doc);
    IOleContainer_Release(ct);
    if (FAILED(hr) || !pg->doc) { T("no document: %08lx", (unsigned long)hr); return; }
    IHTMLWindow2 *w = 0;
    if (SUCCEEDED(IHTMLDocument2_get_parentWindow(pg->doc, &w)) && w) pg->win = (IDispatch *)w;
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_i32 m = vb_mark();                       /* (the temporaries of the calls into the class: given back here) */
    pg->rt = vb_dhtml_page(pg->obj);
    if (!pg->rt) { T("no page object"); vb_release(m); vb_com_stack_leave(slim, stid); return; }
    vb_oaddref(pg->rt);
    pg->attached = 1;
    IHTMLDocument2_AddRef(pg->doc);
    vbobj d = vb_com_from_unk(pg->doc);
    vbobj wo = 0;
    if (pg->win) { IDispatch_AddRef(pg->win); wo = vb_com_from_unk(pg->win); }
    vb_dhtml_attach(pg->rt, d, wo);            /* (d, wo: temporaries of this statement - vb_release) */
    dhsink *in = connect(pg, (IUnknown *)pg->doc, "document", ",", &DH_DIID_HTMLDocumentEvents2);
    if (in) in->internal = 1;
    dh_state(pg);
    vb_release(m);
    vb_com_stack_leave(slim, stid);
}
static void detach(dhpage *pg)
{
    if (!pg->attached || pg->closed) return;
    pg->closed = 1;
    unsigned long stid; char *slim = vb_com_stack_enter(&stid);
    vb_i32 m = vb_mark();
    if (pg->rt) vb_dhtml_detach(pg->rt);
    vb_err_clear_pending();
    vb_release(m);
    vb_com_stack_leave(slim, stid);
    for (dhsink *s = pg->sinks, *nx; s; s = nx) {
        nx = s->next;
        if (s->cp) { IConnectionPoint_Unadvise(s->cp, s->cookie); IConnectionPoint_Release(s->cp); s->cp = 0; }
        s->pg = 0;
        sk_release((IDispatch *)s);
    }
    pg->sinks = 0;
    free(pg->pending); pg->pending = 0;
    if (pg->doc) { IHTMLDocument2_Release(pg->doc); pg->doc = 0; }
    if (pg->win) { IDispatch_Release(pg->win); pg->win = 0; }
    if (pg->rt) { vb_orelease(pg->rt); pg->rt = 0; }
    T("detached");
}

/* ---------------------------------------------------------------- IOleObject */
static HRESULT STDMETHODCALLTYPE oo_qi(IOleObject *This, REFIID r, void **pv) { return IUnknown_QueryInterface(DH_OF(This, oo)->outer, r, pv); }
static ULONG STDMETHODCALLTYPE oo_addref(IOleObject *This) { return IUnknown_AddRef(DH_OF(This, oo)->outer); }
static ULONG STDMETHODCALLTYPE oo_release(IOleObject *This) { return IUnknown_Release(DH_OF(This, oo)->outer); }
static HRESULT STDMETHODCALLTYPE oo_SetClientSite(IOleObject *This, IOleClientSite *s)
{
    dhpage *pg = DH_OF(This, oo);
    T("SetClientSite %p", (void *)s);
    if (!s) { detach(pg); if (pg->site) { IOleClientSite_Release(pg->site); pg->site = 0; } return S_OK; }
    if (pg->site) IOleClientSite_Release(pg->site);
    pg->site = s; IOleClientSite_AddRef(s);
    attach(pg, (IUnknown *)s);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_GetClientSite(IOleObject *This, IOleClientSite **s)
{
    dhpage *pg = DH_OF(This, oo);
    if (!s) return E_POINTER;
    *s = pg->site; if (*s) IOleClientSite_AddRef(*s);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_SetHostNames(IOleObject *This, LPCOLESTR a, LPCOLESTR b) { (void)This; (void)a; (void)b; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_Close(IOleObject *This, DWORD save) { (void)save; T("Close"); detach(DH_OF(This, oo)); return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_SetMoniker(IOleObject *This, DWORD w, IMoniker *m) { (void)This; (void)w; (void)m; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_GetMoniker(IOleObject *This, DWORD a, DWORD w, IMoniker **m) { (void)This; (void)a; (void)w; if (m) *m = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_InitFromData(IOleObject *This, IDataObject *d, BOOL c, DWORD r) { (void)This; (void)d; (void)c; (void)r; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_GetClipboardData(IOleObject *This, DWORD r, IDataObject **d) { (void)This; (void)r; if (d) *d = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_DoVerb(IOleObject *This, LONG verb, LPMSG msg, IOleClientSite *as, LONG li, HWND parent, LPCRECT rect)
{ (void)This; (void)msg; (void)as; (void)li; (void)parent; (void)rect; T("DoVerb %ld", (long)verb); return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_EnumVerbs(IOleObject *This, IEnumOLEVERB **e) { (void)This; if (e) *e = 0; return OLE_S_USEREG; }
static HRESULT STDMETHODCALLTYPE oo_Update(IOleObject *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_IsUpToDate(IOleObject *This) { (void)This; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_GetUserClassID(IOleObject *This, CLSID *c)
{
    dhpage *pg = DH_OF(This, oo);
    if (!c) return E_POINTER;
    memset(c, 0, sizeof *c);
    vbobj o = vb_oid(pg->obj);
    for (int i = 0; o && o->cls && i < vb_comsrv_def.n; i++)
        if (!_stricmp(o->cls->name, vb_comsrv_def.classes[i].name)) {
            WCHAR w[64];
            if (MultiByteToWideChar(CP_UTF8, 0, vb_comsrv_def.classes[i].clsid, -1, w, 64) > 0) CLSIDFromString(w, c);
        }
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_GetUserType(IOleObject *This, DWORD form, LPOLESTR *s) { (void)This; (void)form; if (s) *s = 0; return OLE_S_USEREG; }
static HRESULT STDMETHODCALLTYPE oo_SetExtent(IOleObject *This, DWORD aspect, SIZEL *s) { (void)This; (void)aspect; (void)s; return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_GetExtent(IOleObject *This, DWORD aspect, SIZEL *s) { (void)This; (void)aspect; if (s) { s->cx = 0; s->cy = 0; } return S_OK; }
static HRESULT STDMETHODCALLTYPE oo_Advise(IOleObject *This, IAdviseSink *s, DWORD *c) { (void)This; (void)s; if (c) *c = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_Unadvise(IOleObject *This, DWORD c) { (void)This; (void)c; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_EnumAdvise(IOleObject *This, IEnumSTATDATA **e) { (void)This; if (e) *e = 0; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE oo_GetMiscStatus(IOleObject *This, DWORD aspect, DWORD *st)
{
    (void)This; (void)aspect;
    if (!st) return E_POINTER;
    *st = OLEMISC_SETCLIENTSITEFIRST | OLEMISC_INVISIBLEATRUNTIME | OLEMISC_NOUIACTIVATE | OLEMISC_INSIDEOUT;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE oo_SetColorScheme(IOleObject *This, LOGPALETTE *p) { (void)This; (void)p; return E_NOTIMPL; }
static const IOleObjectVtbl oo_vtbl = {
    oo_qi, oo_addref, oo_release, oo_SetClientSite, oo_GetClientSite, oo_SetHostNames, oo_Close, oo_SetMoniker,
    oo_GetMoniker, oo_InitFromData, oo_GetClipboardData, oo_DoVerb, oo_EnumVerbs, oo_Update, oo_IsUpToDate,
    oo_GetUserClassID, oo_GetUserType, oo_SetExtent, oo_GetExtent, oo_Advise, oo_Unadvise, oo_EnumAdvise,
    oo_GetMiscStatus, oo_SetColorScheme
};

/* ---------------------------------------------------------------- IObjectWithSite */
static HRESULT STDMETHODCALLTYPE ows_qi(IObjectWithSite *This, REFIID r, void **pv) { return IUnknown_QueryInterface(DH_OF(This, ows)->outer, r, pv); }
static ULONG STDMETHODCALLTYPE ows_addref(IObjectWithSite *This) { return IUnknown_AddRef(DH_OF(This, ows)->outer); }
static ULONG STDMETHODCALLTYPE ows_release(IObjectWithSite *This) { return IUnknown_Release(DH_OF(This, ows)->outer); }
static HRESULT STDMETHODCALLTYPE ows_SetSite(IObjectWithSite *This, IUnknown *s)
{
    dhpage *pg = DH_OF(This, ows);
    T("SetSite %p", (void *)s);
    if (pg->wsite) { IUnknown_Release(pg->wsite); pg->wsite = 0; }
    if (!s) { detach(pg); return S_OK; }
    pg->wsite = s; IUnknown_AddRef(s);
    attach(pg, s);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ows_GetSite(IObjectWithSite *This, REFIID r, void **pv)
{
    dhpage *pg = DH_OF(This, ows);
    if (!pg->wsite) { *pv = 0; return E_FAIL; }
    return IUnknown_QueryInterface(pg->wsite, r, pv);
}
static const IObjectWithSiteVtbl ows_vtbl = { ows_qi, ows_addref, ows_release, ows_SetSite, ows_GetSite };

/* ---------------------------------------------------------------- IObjectSafety */
typedef struct os_vtbl_t {
    HRESULT (STDMETHODCALLTYPE *qi)(void *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *addref)(void *);
    ULONG (STDMETHODCALLTYPE *release)(void *);
    HRESULT (STDMETHODCALLTYPE *get)(void *, REFIID, DWORD *, DWORD *);
    HRESULT (STDMETHODCALLTYPE *set)(void *, REFIID, DWORD, DWORD);
} os_vtbl_t;
static HRESULT STDMETHODCALLTYPE os_qi(void *This, REFIID r, void **pv) { return IUnknown_QueryInterface(DH_OF(This, os)->outer, r, pv); }
static ULONG STDMETHODCALLTYPE os_addref(void *This) { return IUnknown_AddRef(DH_OF(This, os)->outer); }
static ULONG STDMETHODCALLTYPE os_release(void *This) { return IUnknown_Release(DH_OF(This, os)->outer); }
static HRESULT STDMETHODCALLTYPE os_get(void *This, REFIID r, DWORD *sup, DWORD *en)
{
    (void)This; (void)r;
    if (sup) *sup = INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA;
    if (en) *en = INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE os_set(void *This, REFIID r, DWORD mask, DWORD en) { (void)This; (void)r; (void)mask; (void)en; return S_OK; }
static const os_vtbl_t os_vtbl = { os_qi, os_addref, os_release, os_get, os_set };

/* ---------------------------------------------------------------- the hooks of com.c */
static vb_i32 (*prev_qi)(vbobj o, void *identity, const void *riid, void **pv);
static void (*prev_gone)(vbobj o);
static const vb_comsrv_class *class_of(vbobj o)
{
    o = vb_oid(o);
    if (!o || !o->cls || !o->cls->name) return 0;
    for (int i = 0; i < vb_comsrv_def.n; i++)
        if (!_stricmp(o->cls->name, vb_comsrv_def.classes[i].name)) return &vb_comsrv_def.classes[i];
    return 0;
}
static dhpage *dh_find(vbobj o)
{
    for (dhpage *x = pages; x; x = x->next) if (x->obj == o) return x;
    return 0;
}
static vb_i32 dh_qi(vbobj o, void *identity, const void *riid, void **pv)
{
    REFIID r = (REFIID)riid;
    const vb_comsrv_class *c = class_of(o);
    if (!c || !(c->flags & VBC_DHTML)) return prev_qi ? prev_qi(o, identity, riid, pv) : E_NOINTERFACE;
    size_t at;
    if (IsEqualGUID(r, &IID_IOleObject)) at = offsetof(dhpage, oo);
    else if (IsEqualGUID(r, &IID_IObjectWithSite)) at = offsetof(dhpage, ows);
    else if (IsEqualGUID(r, &DH_IID_IObjectSafety)) at = offsetof(dhpage, os);
    else return prev_qi ? prev_qi(o, identity, riid, pv) : E_NOINTERFACE;
    dhpage *x = dh_find(o);
    if (!x) {
        x = (dhpage *)calloc(1, sizeof *x);
        if (!x) return E_OUTOFMEMORY;
        x->oo = &oo_vtbl; x->ows = &ows_vtbl; x->os = &os_vtbl;
        x->outer = (IUnknown *)identity; x->obj = o;
        x->next = pages; pages = x;
        T("object %s", c->name);
    }
    *pv = (char *)x + at;
    IUnknown_AddRef(x->outer);
    return S_OK;
}
static void dh_gone(vbobj o)
{
    dhpage *x = dh_find(o);
    if (!x) { if (prev_gone) prev_gone(o); return; }
    T("gone (refs %d)", vb_oid(o) ? (int)vb_oid(o)->refs : -1);
    for (dhpage **pp = &pages; *pp; pp = &(*pp)->next) if (*pp == x) { *pp = x->next; break; }
    detach(x);
    if (x->site) IOleClientSite_Release(x->site);
    if (x->wsite) IUnknown_Release(x->wsite);
    free(x);
    if (prev_gone) prev_gone(o);
}
void vb_dhtmlsrv_start(void)
{
    prev_qi = vb_com_qi_hook; prev_gone = vb_com_ccw_gone_hook;
    vb_com_qi_hook = dh_qi;
    vb_com_ccw_gone_hook = dh_gone;
}
#endif
