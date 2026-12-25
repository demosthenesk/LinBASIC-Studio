/* dcomcli.c - DCOM on Linux (Phase 65 part 2, the user's decision of 25/12/2026): a client of DCOM of our own over
 * rpcnt.c (DCE/RPC + NTLMSSP), for CreateObject(class, "SERVER") and the classes the registry file of the Remote
 * Automation tools registers for DCOM (AppID\{}\RemoteServerName, what CLIREG32 -d / RACMGR32 write).
 *
 * What it does (MS-DCOM, MS-OAUT; checked against a capture of VB6's DCOM client, VB-TESTS/DEV-65B/pcap/dcom2.pcap):
 *   - activation: ISystemActivator::RemoteCreateInstance (port 135, NTLM at Connect) with the activation properties
 *     VB6's client sends (special system properties, instantiation, activation context, security info with the
 *     server's name, location, SCM request: ncacn_ip_tcp), IUnknown and IDispatch asked for;
 *   - the reply: the object exporter's OXID, its bindings ("host[port]"), the IPID of IRemUnknown, the standard
 *     object references of the interfaces;
 *   - the calls: ORPC (ORPCTHIS / ORPCTHAT) on the object exporter's port, Packet Integrity (or the server's hint),
 *     IDispatch::GetIDsOfNames / RemoteInvoke with MS-OAUT's NDR (VARIANT, BSTR, SAFEARRAY, DISPPARAMS, EXCEPINFO,
 *     ByRef arguments as rgVarRef), objects a method returns (an OBJREF: an object of its own, its exporter resolved
 *     by IObjectExporter::ResolveOxid2 when it is another one);
 *   - TypeName: IProvideClassInfo::GetClassInfo, then ITypeInfo::GetDocumentation (as VB6), else
 *     IDispatch::GetTypeInfo;
 *   - IRemUnknown::RemQueryInterface / RemRelease, the pinging of the objects (ComplexPing / SimplePing every two
 *     minutes, a thread of its own).
 * Not done: events and connection points, and objects of the program given to the server (Linux would have to be a
 * DCOM server: error 70, as VB6 gets when the server cannot call the client back).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "vbrt.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <ctype.h>

#ifndef _WIN32
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include "rpcnt.h"

static int dctrace = -1;
#define TR(...) do { if (dctrace < 0) { const char *e_ = getenv("LBVC_RA_TRACE"); dctrace = e_ && *e_ && *e_ != '0'; } \
                     if (dctrace) { fprintf(stderr, "dcom: " __VA_ARGS__); fputc('\n', stderr); } } while (0)

#define G(a, b, c, d0, d1, d2, d3, d4, d5, d6, d7) { (a) & 0xFF, ((a) >> 8) & 0xFF, ((a) >> 16) & 0xFF, ((a) >> 24) & 0xFF, \
    (b) & 0xFF, ((b) >> 8) & 0xFF, (c) & 0xFF, ((c) >> 8) & 0xFF, d0, d1, d2, d3, d4, d5, d6, d7 }
static const uint8_t IID_ISystemActivator[16] = G(0x000001A0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t IID_IRemUnknown2[16] = G(0x00000143, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t IID_IUnknown[16] = G(0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t IID_IDispatch[16] = G(0x00020400, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t IID_ITypeInfo[16] = G(0x00020401, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t IID_IProvideClassInfo[16] = G(0xB196B283, 0xBAB4, 0x101A, 0xB6, 0x9C, 0x00, 0xAA, 0x00, 0x34, 0x1D, 0x07);
static const uint8_t IID_IObjectExporter[16] = G(0x99FCFEC4, 0x5260, 0x101B, 0xBB, 0xCB, 0x00, 0xAA, 0x00, 0x21, 0x34, 0x7A);
static const uint8_t IID_IActPropsIn[16] = G(0x000001A2, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t CLSID_ActPropsIn[16] = G(0x00000338, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t IID_IContext[16] = G(0x000001C0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint8_t CLSID_ContextMarshaler[16] = G(0x0000033B, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46);
static const uint32_t PROP_CLSID[6] = { 0x000001B9, 0x000001AB, 0x000001A5, 0x000001A6, 0x000001A4, 0x000001AA };
static const uint8_t GUID_NULL16[16];
#define USER_MARKER 0x72657355u                 /* ("User": what the NDR of a VARIANT pointer carries) */

/* ================================================================ NDR helpers (alignment from the stub's start) */
static void a_(rn_buf *b, size_t n) { rn_align(b, n); }
static void w32(rn_buf *b, uint32_t v) { a_(b, 4); rn_put32(b, v); }
static void w16(rn_buf *b, unsigned v) { a_(b, 2); rn_put16(b, v); }
static void w64(rn_buf *b, uint64_t v) { a_(b, 8); rn_put64(b, v); }
static void wguid(rn_buf *b, const uint8_t g[16]) { a_(b, 4); rn_put(b, g, 16); }
static void wstr_conf(rn_buf *b, const char *s)  /* [string] wchar_t*: max, offset, actual, the chars with NUL */
{
    rn_buf u = { 0 }; rn_utf16(&u, s, 0); rn_put16(&u, 0);
    uint32_t n = (uint32_t)(u.n / 2);
    w32(b, n); w32(b, 0); w32(b, n); rn_put(b, u.p, u.n);
    rn_free(&u);
}
static uint32_t r32(rn_rd *r) { rn_ralign(r, 4); return rn_get32(r); }
static unsigned r16(rn_rd *r) { rn_ralign(r, 2); return rn_get16(r); }
static uint64_t r64(rn_rd *r) { rn_ralign(r, 8); return rn_get64(r); }
static const uint8_t *rguid(rn_rd *r) { rn_ralign(r, 4); return rn_getp(r, 16); }

/* ================================================================ exporters (OXIDs) and their connections */
typedef struct oxid_t {
    int refs;
    uint8_t oxid[8];
    char host[256]; int port;
    uint8_t ipid_remunk[16];
    int level;
    rn_conn c;
    int connected;
    int ctx_disp, ctx_remunk, ctx_pci, ctx_ti;
} oxid_t;
static oxid_t **oxids; static int noxids;

typedef struct dcobj {
    vbobjh h;
    oxid_t *x;
    uint8_t ipid[16]; uint32_t refs;            /* IDispatch */
    uint8_t ipid_unk[16]; uint32_t refs_unk;    /* IUnknown (activation), else zero */
    uint8_t oid[8]; int ping;
} dcobj;

/* ---------------------------------------------------------------- the pings (a thread: ComplexPing / SimplePing) */
typedef struct { char host[256]; uint8_t oid[8]; int live; } pingent;
static pthread_mutex_t pmu = PTHREAD_MUTEX_INITIALIZER;
static pingent *pings; static int npings; static int pchanged; static int pthread_started;
static void ping_add(const char *host, const uint8_t oid[8])
{
    pthread_mutex_lock(&pmu);
    void *np = realloc(pings, sizeof *pings * (size_t)(npings + 1));
    if (np) {
        pings = (pingent *)np;
        snprintf(pings[npings].host, sizeof pings[npings].host, "%s", host);
        memcpy(pings[npings].oid, oid, 8); pings[npings].live = 1; npings++; pchanged = 1;
    }
    pthread_mutex_unlock(&pmu);
}
static void ping_del(const uint8_t oid[8])
{
    pthread_mutex_lock(&pmu);
    for (int i = 0; i < npings; i++) if (pings[i].live && !memcmp(pings[i].oid, oid, 8)) { pings[i].live = 0; pchanged = 1; break; }
    pthread_mutex_unlock(&pmu);
}
static void *pinger(void *arg)
{
    (void)arg;
    char host[256] = ""; uint64_t setid = 0; uint16_t seq = 0;
    for (;;) {
        for (int i = 0; i < 120; i++) sleep(1);
        pthread_mutex_lock(&pmu);
        int n = 0, changed = pchanged;
        uint8_t (*oids)[8] = (uint8_t (*)[8])malloc(8 * (size_t)(npings + 1));
        for (int i = 0; i < npings && oids; i++) if (pings[i].live) { memcpy(oids[n++], pings[i].oid, 8); snprintf(host, sizeof host, "%s", pings[i].host); }
        pchanged = 0;
        pthread_mutex_unlock(&pmu);
        if (!n || !oids) { free(oids); continue; }
        rn_conn c; uint32_t hr; rn_cred cred;
        rn_cred_load(&cred, host);
        int ok = rn_connect(&c, host, rn_epmap_port(), &hr) && rn_bind(&c, IID_IObjectExporter, 0, 0, 2, &cred, &hr);
        rn_cred_clear(&cred);
        if (ok) {
            rn_buf b = { 0 }, o = { 0 };
            if (!setid || changed) {            /* ComplexPing (opnum 2): the whole set again */
                w64(&b, setid); w16(&b, ++seq); w16(&b, (unsigned)n); w16(&b, 0);
                w32(&b, 0x00020000u); w32(&b, (uint32_t)n);
                for (int i = 0; i < n; i++) { a_(&b, 8); rn_put(&b, oids[i], 8); }
                w32(&b, 0);
                if (rn_call(&c, 0, 2, 0, b.p, b.n, &o, &hr) && o.n >= 8) {
                    rn_rd r = { o.p, o.n, 0, 0 }; setid = r64(&r);
                }
            } else {                            /* SimplePing (opnum 1) */
                w64(&b, setid);
                rn_call(&c, 0, 1, 0, b.p, b.n, &o, &hr);
            }
            rn_free(&b); rn_free(&o);
        }
        rn_close(&c);
        free(oids);
    }
    return 0;
}
static void ping_start(void)
{
    if (pthread_started) return;
    pthread_t t; pthread_attr_t at;
    pthread_attr_init(&at); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if (!pthread_create(&t, &at, pinger, 0)) pthread_started = 1;
    pthread_attr_destroy(&at);
}

/* ---------------------------------------------------------------- ORPC */
static void orpcthis(rn_buf *b)
{
    uint8_t cid[16]; rn_random(cid, 16);
    w16(b, 5); w16(b, 7); w32(b, 0); w32(b, 0); wguid(b, cid); w32(b, 0);
}
/* skip ORPCTHAT (flags, extensions) */
static int skip_orpcthat(rn_rd *r)
{
    r32(r);
    if (!r32(r)) return !r->bad;
    uint32_t size = r32(r); r32(r);             /* ORPC_EXTENT_ARRAY: size, reserved, extent** */
    uint32_t p = r32(r);
    if (p) {
        uint32_t m = r32(r);
        uint32_t *ptrs = (uint32_t *)calloc(m ? m : 1, 4);
        for (uint32_t i = 0; i < m; i++) { uint32_t v = r32(r); if (ptrs) ptrs[i] = v; }
        for (uint32_t i = 0; i < m && !r->bad; i++) {
            if (ptrs && !ptrs[i]) continue;
            uint32_t mc = r32(r); rguid(r); r32(r); rn_getp(r, mc);
        }
        free(ptrs);
    }
    (void)size;
    return !r->bad;
}
static int ensure_conn(oxid_t *x, uint32_t *hr)
{
    if (x->connected) return 1;
    rn_cred cred;
    rn_cred_load(&cred, x->host);
    int ok = rn_connect(&x->c, x->host, x->port, hr) && rn_bind(&x->c, IID_IDispatch, 0, 0, x->level, &cred, hr);
    rn_cred_clear(&cred);
    if (!ok) { rn_close(&x->c); return 0; }
    x->connected = 1; x->ctx_disp = 0; x->ctx_remunk = x->ctx_pci = x->ctx_ti = -1;
    return 1;
}
/* an ORPC call: the interface (its presentation context), opnum, the IPID; args after ORPCTHIS (built by fill) */
static int orpc(oxid_t *x, const uint8_t *iid, int *ctx, unsigned opnum, const uint8_t ipid[16], rn_buf *in, rn_buf *out,
                uint32_t *hr)
{
    if (!ensure_conn(x, hr)) return 0;
    if (*ctx < 0 && !rn_alter(&x->c, iid, 0, 0, ctx, hr)) return 0;
    return rn_call(&x->c, *ctx, opnum, ipid, in->p, in->n, out, hr);
}
static oxid_t *oxid_find(const uint8_t oxid[8])
{
    for (int i = 0; i < noxids; i++) if (!memcmp(oxids[i]->oxid, oxid, 8)) return oxids[i];
    return 0;
}
static void oxid_drop(oxid_t *x)
{
    if (--x->refs > 0) return;
    if (x->connected) rn_close(&x->c);
    for (int i = 0; i < noxids; i++) if (oxids[i] == x) { oxids[i] = oxids[--noxids]; break; }
    free(x);
}

/* a DUALSTRINGARRAY: the string binding of ncacn_ip_tcp (tower 7) for our host, "host[port]" */
static int pick_binding(const uint16_t *a, unsigned n, const char *want, char *host, size_t hn, int *port)
{
    char first[256] = ""; int fport = 0, found = 0, anyport = 0;
    unsigned i = 0;
    while (i < n && a[i]) {
        unsigned tower = a[i++];
        char s[256]; size_t k = 0;
        while (i < n && a[i] && k < sizeof s - 1) s[k++] = (char)(a[i] < 128 ? a[i] : '?'), i++;
        s[k] = 0; i++;
        if (tower != 7) continue;
        char *br = strchr(s, '[');
        int p = br ? atoi(br + 1) : rn_epmap_port();
        if (br) *br = 0;
        if (!anyport) anyport = p;
        if (!strcasecmp(s, want)) { snprintf(host, hn, "%s", s); *port = p; return 1; }
        uint8_t ip[4];
        if (!found && rn_resolve4(s, ip)) { snprintf(first, sizeof first, "%s", s); fport = p; found = 1; }
    }
    /* (the exporter's names may not resolve here: then the address the program gave, with the exporter's port) */
    if (!found && !anyport) return 0;
    if (found) { snprintf(host, hn, "%s", first); *port = fport; }
    else { snprintf(host, hn, "%s", want); *port = anyport; }
    return 1;
}

/* ================================================================ objects: classes by TypeName */
static vbvar dc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static void dc_clear(vbobj o);
static const vb_class dc_class0 = { "Object", sizeof(dcobj), 0, 0, dc_clear, 0, 0, 0, 0, 0, 0, dc_member };
static const vb_class *dc_class_named(const char *name)
{
    static struct { char *name; vb_class *cls; } *tab; static int n;
    if (!name || !*name) return &dc_class0;
    for (int i = 0; i < n; i++) if (!strcmp(tab[i].name, name)) return tab[i].cls;
    void *nt = realloc(tab, sizeof *tab * (size_t)(n + 1));
    vb_class *c = (vb_class *)malloc(sizeof *c);
    char *nm = strdup(name);
    if (!nt || !c || !nm) { free(c); free(nm); if (nt) tab = nt; return &dc_class0; }
    tab = nt;
    *c = dc_class0; c->name = nm;
    tab[n].name = nm; tab[n].cls = c; n++;
    return c;
}
int vb_is_dcom(vbobj o) { o = vb_oid(o); return o && o->cls->fallback == dc_member; }

static void rem_release(oxid_t *x, const uint8_t ipid[16], uint32_t refs)
{
    if (!refs || !x->connected) return;
    rn_buf b = { 0 }, o = { 0 };
    uint32_t hr;
    orpcthis(&b);
    w16(&b, 1); w32(&b, 1); wguid(&b, ipid); w32(&b, refs); w32(&b, 0);
    orpc(x, IID_IRemUnknown2, &x->ctx_remunk, 5, x->ipid_remunk, &b, &o, &hr);
    rn_free(&b); rn_free(&o);
}
static void dc_clear(vbobj ob)
{
    dcobj *o = (dcobj *)ob;
    if (!o->x) return;
    rem_release(o->x, o->ipid, o->refs);
    rem_release(o->x, o->ipid_unk, o->refs_unk);
    if (o->ping) ping_del(o->oid);
    oxid_drop(o->x);
    o->x = 0;
}

/* an OBJREF_STANDARD: STDOBJREF (flags, cPublicRefs, OXID, OID, IPID) and the resolver's bindings */
typedef struct { uint32_t flags, refs; uint8_t oxid[8], oid[8], ipid[16]; } stdref;
static int parse_objref(const uint8_t *p, size_t n, stdref *s)
{
    rn_rd r = { p, n, 0, 0 };
    if (rn_get32(&r) != 0x574f454du) return 0;  /* "MEOW" */
    uint32_t fl = rn_get32(&r);
    rn_getp(&r, 16);
    if (fl != 1) return 0;                      /* (OBJREF_STANDARD only) */
    s->flags = rn_get32(&r); s->refs = rn_get32(&r);
    const uint8_t *ox = rn_getp(&r, 8), *oi = rn_getp(&r, 8), *ip = rn_getp(&r, 16);
    if (!ox || !oi || !ip) return 0;
    memcpy(s->oxid, ox, 8); memcpy(s->oid, oi, 8); memcpy(s->ipid, ip, 16);
    return 1;
}
static char *type_name_of(oxid_t *x, const uint8_t ipid_qi[16], const uint8_t ipid_disp[16]);
/* an object reference in a result (VT_DISPATCH): its exporter (the same, or resolved by ResolveOxid2) */
static int resolve_oxid(const char *host, const uint8_t oxid[8], oxid_t *x, uint32_t *hr);
static vbobj obj_of_ref(oxid_t *near, const uint8_t *p, size_t n)
{
    stdref s;
    if (!parse_objref(p, n, &s)) return 0;
    oxid_t *x = oxid_find(s.oxid);
    if (!x) {
        x = (oxid_t *)calloc(1, sizeof *x);
        uint32_t hr;
        if (!x || !resolve_oxid(near->host, s.oxid, x, &hr)) { free(x); return 0; }
        memcpy(x->oxid, s.oxid, 8);
        void *nx = realloc(oxids, sizeof *oxids * (size_t)(noxids + 1));
        if (!nx) { free(x); return 0; }
        oxids = (oxid_t **)nx; oxids[noxids++] = x;
    }
    x->refs++;
    char *tn = type_name_of(x, s.ipid, s.ipid);
    dcobj *o = (dcobj *)vb_onew(dc_class_named(tn));
    free(tn);
    if (!o) { oxid_drop(x); return 0; }
    o->x = x; memcpy(o->ipid, s.ipid, 16); o->refs = s.refs; memcpy(o->oid, s.oid, 8);
    if (!(s.flags & 0x1000)) { o->ping = 1; ping_add(x->host, s.oid); ping_start(); }   /* (SORF_NOPING) */
    return &o->h;
}

/* ================================================================ MS-OAUT: VARIANT, BSTR, SAFEARRAY */
static void w_bstr_blob(rn_buf *b, vbs s)       /* FLAGGED_WORD_BLOB: max, byte length, chars, the chars */
{
    w32(b, (uint32_t)s.len); w32(b, (uint32_t)s.len * 2); w32(b, (uint32_t)s.len);
    if (s.len) rn_put(b, s.p, (size_t)s.len * 2);
}
static int sf_type(unsigned vt)
{
    switch (vt) {
    case VT_UI1: return 0x10;
    case VT_I2: case VT_BOOL: return 2;
    case VT_I4: case VT_R4: return 3;
    case VT_ERROR: return 0x0A;
    case VT_R8: case VT_CY: case VT_DATE: case VT_I8: return 0x14;
    case VT_BSTR: return 8;
    case VT_VARIANT: return 0x0C;
    case VT_DISPATCH: return 9;
    case 13: return 0x0D;
    }
    return 0;
}
static int esize(unsigned vt) { return vt == VT_UI1 ? 1 : vt == VT_I2 || vt == VT_BOOL ? 2 : vt == VT_R8 || vt == VT_CY || vt == VT_DATE || vt == VT_I8 ? 8 : vt == VT_VARIANT || vt == VT_DECIMAL ? 16 : 4; }
static int w_variant(rn_buf *b, vbvar v, int byref, int isvar);
static int w_array(rn_buf *b, vbvar v)         /* LPSAFEARRAY: a marker, then the SAFEARRAY */
{
    vbarr *a = v.u.a;
    unsigned et = v.vt & 0xFFF;
    if (!a || a->nd == 0) { w32(b, 0); return 1; }
    int sf = sf_type(et);
    if (!sf) { vb_raise(458); return 0; }
    unsigned ff = 0x80 | (et == VT_BSTR ? 0x100 : et == VT_VARIANT ? 0x800 : et == VT_DISPATCH ? 0x400 : et == 13 ? 0x200 : 0);
    if (a->fixed == 1) ff |= 0x12;
    w32(b, 0x00020000u);                        /* (non-null) */
    w32(b, (uint32_t)a->nd);                    /* conformance of rgsabound */
    w16(b, (unsigned)a->nd); w16(b, ff); w32(b, (uint32_t)esize(et)); w32(b, (uint32_t)et << 16);
    w32(b, (uint32_t)sf); w32(b, (uint32_t)a->n); w32(b, 0x00020004u);
    /* (the bounds: the first dimension first, as Windows marshals a SAFEARRAY - not the order of its memory) */
    for (int d = 0; d < a->nd; d++) { w32(b, (uint32_t)(a->ub[d] - a->lb[d] + 1)); w32(b, (uint32_t)a->lb[d]); }
    w32(b, (uint32_t)a->n);
    if (sf == 8) {                              /* BSTRs: pointers, then the blobs */
        for (vb_i32 i = 0; i < a->n; i++) { vbs *s = (vbs *)vb_aelem_lin(a, i); w32(b, s->p ? 0x00020008u + 4u * (uint32_t)i : 0); }
        for (vb_i32 i = 0; i < a->n; i++) { vbs *s = (vbs *)vb_aelem_lin(a, i); if (s->p) w_bstr_blob(b, *s); }
        return 1;
    }
    if (sf == 0x0C) {
        for (vb_i32 i = 0; i < a->n; i++) w32(b, USER_MARKER);
        for (vb_i32 i = 0; i < a->n && !vb_errpend; i++) if (!w_variant(b, *(vbvar *)vb_aelem_lin(a, i), 0, 0)) return 0;
        return 1;
    }
    if (sf == 9 || sf == 0x0D) {
        for (vb_i32 i = 0; i < a->n; i++) { if (*(vbobj *)vb_aelem_lin(a, i)) { vb_raise(70); return 0; } w32(b, 0); }
        return 1;
    }
    int es = esize(et);
    for (vb_i32 i = 0; i < a->n; i++) {
        void *e = vb_aelem_lin(a, i);
        if (es == 8) { a_(b, 8); rn_put(b, e, 8); }
        else if (es == 4) w32(b, *(uint32_t *)e);
        else if (es == 2) w16(b, *(uint16_t *)e);
        else rn_put8(b, *(uint8_t *)e);
    }
    return 1;
}
static void w_scalar(rn_buf *b, vbvar v)
{
    switch (v.vt) {
    case VT_I2: case VT_BOOL: w16(b, (uint16_t)v.u.i); break;
    case VT_I4: case VT_ERROR: w32(b, (uint32_t)v.u.l); break;
    case VT_R4: { uint32_t x; memcpy(&x, &v.u.f, 4); w32(b, x); break; }
    case VT_R8: case VT_DATE: { uint64_t x; memcpy(&x, &v.u.d, 8); w64(b, x); break; }
    case VT_CY: case VT_I8: w64(b, (uint64_t)v.u.ll); break;
    case VT_UI1: rn_put8(b, v.u.b); break;
    case VT_DECIMAL:
        a_(b, 8); rn_put16(b, VT_DECIMAL); rn_put8(b, v.pad & 0xFF); rn_put8(b, (v.pad & 0x8000) ? 0x80 : 0);
        rn_put32(b, v.u.dec.hi); rn_put32(b, v.u.dec.lo); rn_put32(b, v.u.dec.mid);
        break;
    }
}
/* wireVARIANT (aligned 8; clSize = its size in 8-byte units, patched at the end) */
static int w_variant(rn_buf *b, vbvar v, int byref, int isvar)
{
    if (v.vt == VT_RECORD || vb_vt_raw(v.vt)) { vb_raise(458); return 0; }
    if (v.vt == VT_DISPATCH && v.u.o) { vb_raise(70); return 0; }   /* (Linux is no DCOM server: no callbacks) */
    if (byref && !isvar && (v.vt == VT_EMPTY || v.vt == VT_NULL || v.vt == VT_ERROR)) byref = 0;
    unsigned vt = isvar && byref ? (VT_VARIANT | 0x4000) : (unsigned)v.vt | (byref ? 0x4000u : 0);
    a_(b, 8);
    size_t start = b->n;
    w32(b, 0); w32(b, 0);
    w16(b, vt); w16(b, 0); w16(b, 0); w16(b, 0);
    w32(b, (vt & VT_ARRAY) ? (vt & 0x6000) : vt);
    int ok = 1;
    if (vt & 0x4000) {
        unsigned base = vt & ~0x4000u;
        if (base == VT_VARIANT) { w32(b, 16); w32(b, USER_MARKER); ok = w_variant(b, v, 0, 0); }
        else if (base & VT_ARRAY) { w32(b, 4); if (v.u.a && v.u.a->nd) { w32(b, 0x00020000u); ok = w_array(b, v); } else w32(b, 0); }
        else if (base == VT_BSTR) { w32(b, 4); w32(b, 0x00020000u); w_bstr_blob(b, v.u.s); }
        else if (base == VT_DISPATCH) { w32(b, 4); w32(b, 0); }
        else {
            int sz = esize(base);
            w32(b, (uint32_t)(sz < 4 ? 4 : sz));
            if (sz == 8 || base == VT_DECIMAL) w_scalar(b, v);
            else { size_t at = b->n; w_scalar(b, v); while (b->n - at < 4) rn_put8(b, 0); }
        }
    } else if (vt & VT_ARRAY) {                 /* (wirePSAFEARRAY: a pointer to the pointer of the SAFEARRAY) */
        if (v.u.a && v.u.a->nd) { w32(b, 0x00020000u); ok = w_array(b, v); } else w32(b, 0);
    } else if (vt == VT_BSTR) { if (v.u.s.p) { w32(b, 0x00020000u); w_bstr_blob(b, v.u.s); } else w32(b, 0); }
    else if (vt == VT_DISPATCH || vt == 13) w32(b, 0);
    else w_scalar(b, v);
    size_t len = b->n - start;
    uint32_t cl = (uint32_t)((len + 7) / 8);
    if (!b->err) { b->p[start] = (uint8_t)cl; b->p[start + 1] = (uint8_t)(cl >> 8); b->p[start + 2] = (uint8_t)(cl >> 16); b->p[start + 3] = (uint8_t)(cl >> 24); }
    return ok;
}

static vbs r_bstr_blob(rn_rd *r, int *isnull)
{
    uint32_t mx = r32(r), fl = r32(r), cl = r32(r);
    (void)mx;
    if (isnull) *isnull = fl == 0xFFFFFFFFu;
    if (fl == 0xFFFFFFFFu || !cl) return vb_stmp(0);
    const uint8_t *p = rn_getp(r, (size_t)cl * 2);
    if (!p) return vb_stmp(0);
    vbs s = vb_stmp((vb_i32)(fl / 2 < cl ? fl / 2 : cl));
    memcpy(s.p, p, (size_t)s.len * 2);
    return s;
}
static oxid_t *cur_x;                           /* (the exporter of the call: objects in results) */
static vbvar r_variant(rn_rd *r);
static vbvar r_scalar(rn_rd *r, unsigned vt)
{
    vbvar v; memset(&v, 0, sizeof v); v.vt = (vb_u16)vt;
    switch (vt) {
    case VT_I2: case VT_BOOL: v.u.i = (vb_i16)r16(r); break;
    case VT_I4: case VT_ERROR: v.u.l = (vb_i32)r32(r); break;
    case VT_R4: { uint32_t x = r32(r); memcpy(&v.u.f, &x, 4); break; }
    case VT_R8: case VT_DATE: { uint64_t x = r64(r); memcpy(&v.u.d, &x, 8); break; }
    case VT_CY: case VT_I8: v.u.ll = (vb_i64)r64(r); break;
    case VT_UI1: v.u.b = (vb_u8)rn_get8(r); break;
    case VT_DECIMAL: {
        rn_ralign(r, 8); rn_get16(r); unsigned sc = rn_get8(r), sg = rn_get8(r);
        v.u.dec.hi = rn_get32(r); v.u.dec.lo = rn_get32(r); v.u.dec.mid = rn_get32(r);
        v.pad = (vb_u16)(sc | (sg & 0x80 ? 0x8000 : 0));
        break;
    }
    default: r->bad = 1;
    }
    return v;
}
static vbvar r_iface(rn_rd *r)                  /* MInterfacePointer (after its pointer) */
{
    uint32_t n = r32(r); r32(r);
    const uint8_t *p = rn_getp(r, n);
    vbobj o = p && cur_x ? obj_of_ref(cur_x, p, n) : 0;
    return vb_v_obj(o);
}
static vbvar r_array(rn_rd *r, unsigned vt)    /* after the marker */
{
    vbvar v = vb_v_empty();
    unsigned et = vt & 0xFFF;
    r32(r);                                     /* conformance */
    unsigned nd = r16(r); r16(r); r32(r); r32(r);
    unsigned sf = r32(r); uint32_t cells = r32(r); r32(r);
    if (sf == 0x800D) rguid(r);
    if (nd < 1 || nd > 4) { r->bad = 1; return v; }
    vb_i32 lb[4], ub[4];
    for (int d = 0; d < (int)nd; d++) { uint32_t n = r32(r); vb_i32 l = (vb_i32)r32(r); lb[d] = l; ub[d] = l + (vb_i32)n - 1; }
    r32(r);
    if (r->bad) return v;
    vbarr *a = vb_atmp();
    int kind = et == VT_BSTR ? VBA_STR : et == VT_VARIANT || et == VT_DECIMAL ? VBA_VAR : (et == VT_DISPATCH || et == 13) ? VBA_OBJ : VBA_PLAIN;
    int es = kind == VBA_STR ? (int)sizeof(vbs) : kind == VBA_VAR ? (int)sizeof(vbvar) : kind == VBA_OBJ ? (int)sizeof(vbobj) : esize(et);
    if (nd == 1 && ub[0] < lb[0]) {             /* no elements (Split("")) */
        vb_aempty(a, es, kind); a->lb[0] = lb[0]; a->ub[0] = lb[0] - 1;
        if (cells) r->bad = 1;
        v.vt = (vb_u16)(VT_ARRAY | et); v.u.a = a;
        return v;
    }
    switch (nd) {
    case 1: vb_adim(a, es, kind, 0, 1, lb[0], ub[0]); break;
    case 2: vb_adim(a, es, kind, 0, 2, lb[0], ub[0], lb[1], ub[1]); break;
    case 3: vb_adim(a, es, kind, 0, 3, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2]); break;
    default: vb_adim(a, es, kind, 0, 4, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2], lb[3], ub[3]); break;
    }
    if ((uint32_t)a->n != cells) { r->bad = 1; return v; }
    if (!cells && nd == 1) { vb_aempty(a, es, kind); a->lb[0] = lb[0]; a->ub[0] = lb[0] - 1; }
    if (sf == 8) {
        uint32_t *ptr = (uint32_t *)calloc(cells ? cells : 1, 4);
        for (uint32_t i = 0; i < cells; i++) { uint32_t p = r32(r); if (ptr) ptr[i] = p; }
        for (uint32_t i = 0; i < cells && !r->bad; i++) if (ptr && ptr[i]) vb_sset((vbs *)vb_aelem_lin(a, (vb_i32)i), r_bstr_blob(r, 0));
        free(ptr);
    } else if (sf == 0x0C) {
        uint32_t *ptr = (uint32_t *)calloc(cells ? cells : 1, 4);
        for (uint32_t i = 0; i < cells; i++) { uint32_t p = r32(r); if (ptr) ptr[i] = p; }
        for (uint32_t i = 0; i < cells && !r->bad; i++) if (ptr && ptr[i]) vb_vset((vbvar *)vb_aelem_lin(a, (vb_i32)i), r_variant(r));
        free(ptr);
    } else if (sf == 9 || sf == 0x0D || sf == 0x800D) {
        uint32_t *ptr = (uint32_t *)calloc(cells ? cells : 1, 4);
        for (uint32_t i = 0; i < cells; i++) { uint32_t p = r32(r); if (ptr) ptr[i] = p; }
        for (uint32_t i = 0; i < cells && !r->bad; i++)
            if (ptr && ptr[i]) { vbvar o = r_iface(r); vb_oset((vbobj *)vb_aelem_lin(a, (vb_i32)i), o.u.o); }
        free(ptr);
    } else {
        int sz = sf == 0x10 ? 1 : sf == 2 ? 2 : sf == 0x14 ? 8 : 4;
        for (uint32_t i = 0; i < cells && !r->bad; i++) {
            void *e = vb_aelem_lin(a, (vb_i32)i);
            if (sz == 8) { uint64_t x = r64(r); memcpy(e, &x, 8); }
            else if (sz == 4) { uint32_t x = r32(r); memcpy(e, &x, 4); }
            else if (sz == 2) { uint16_t x = (uint16_t)r16(r); memcpy(e, &x, 2); }
            else *(uint8_t *)e = (uint8_t)rn_get8(r);
        }
    }
    v.vt = (vb_u16)(VT_ARRAY | et); v.u.a = a;
    return v;
}
static vbvar r_variant(rn_rd *r)
{
    rn_ralign(r, 8);
    r32(r); r32(r);
    unsigned vt = r16(r); r16(r); r16(r); r16(r);
    r32(r);                                     /* the switch */
    if (r->bad) return vb_v_empty();
    if (vt & 0x4000) {
        unsigned base = vt & ~0x4000u;
        r32(r);                                 /* (the size of the referent) */
        if (base == VT_VARIANT) { r32(r); return r_variant(r); }
        if (base & VT_ARRAY) {
            if (!r32(r) || !r32(r)) { vbvar v = vb_v_empty(); v.vt = (vb_u16)base; v.u.a = vb_atmp(); return v; }
            return r_array(r, base);
        }
        if (base == VT_BSTR) { vbvar v = vb_v_empty(); v.vt = VT_BSTR; if (r32(r)) v.u.s = r_bstr_blob(r, 0); else v.u.s = vb_stmp(0); return v; }
        if (base == VT_DISPATCH || base == 13) { if (r32(r)) { r32(r); return r_iface(r); } return vb_v_obj(0); }
        vbvar v = r_scalar(r, base);
        if (esize(base) < 4) rn_ralign(r, 4);
        return v;
    }
    if (vt & VT_ARRAY) {                        /* (wirePSAFEARRAY: two pointers) */
        if (!r32(r) || !r32(r)) { vbvar v = vb_v_empty(); v.vt = (vb_u16)vt; v.u.a = vb_atmp(); return v; }
        return r_array(r, vt);
    }
    switch (vt) {
    case VT_EMPTY: return vb_v_empty();
    case VT_NULL: return vb_v_null();
    case VT_BSTR: { vbvar v = vb_v_empty(); v.vt = VT_BSTR; v.u.s = r32(r) ? r_bstr_blob(r, 0) : vb_stmp(0); return v; }
    case VT_DISPATCH: case 13: if (r32(r)) return r_iface(r); return vb_v_obj(0);
    }
    return r_scalar(r, vt);
}

/* ================================================================ activation */
static void props_hdr(rn_buf *b, size_t len) { rn_put32(b, 0x00081001u); rn_put32(b, 0xCCCCCCCCu); rn_put32(b, (uint32_t)len); rn_put32(b, 0); }
static void prop_done(rn_buf *all, rn_buf *body, uint32_t *size)
{
    rn_align(body, 8);
    props_hdr(all, body->n);
    rn_put(all, body->p, body->n);
    *size = (uint32_t)(16 + body->n);
    rn_free(body);
}
/* the blob of the activation properties (in), as VB6's client sends them */
static void act_props(rn_buf *out, const uint8_t clsid[16], const char *server)
{
    rn_buf props = { 0 }, b = { 0 };
    uint32_t sizes[6];
    /* SpecialPropertiesData */
    rn_put32(&b, 0xFFFFFFFFu); rn_put32(&b, 0); rn_put32(&b, 0); rn_put32(&b, 0); rn_put32(&b, 2);
    rn_zero(&b, 16); rn_put32(&b, 0); rn_put32(&b, 0x10); rn_put32(&b, 2); rn_put32(&b, 0);
    rn_align(&b, 8); rn_put64(&b, 0); rn_zero(&b, 20);
    prop_done(&props, &b, &sizes[0]);
    /* InstantiationInfoData: IUnknown, IDispatch */
    rn_put(&b, clsid, 16); rn_put32(&b, 0x10); rn_put32(&b, 0); rn_put32(&b, 0); rn_put32(&b, 2); rn_put32(&b, 0);
    rn_put32(&b, 0x00020000u);
    size_t thissz = b.n; rn_put32(&b, 0);
    rn_put16(&b, 5); rn_put16(&b, 7);
    rn_put32(&b, 2); rn_put(&b, IID_IUnknown, 16); rn_put(&b, IID_IDispatch, 16);
    rn_align(&b, 8);
    { uint32_t ts = (uint32_t)(16 + b.n); b.p[thissz] = (uint8_t)ts; b.p[thissz + 1] = (uint8_t)(ts >> 8); }
    prop_done(&props, &b, &sizes[1]);
    /* ActivationContextInfoData: the client's context, as VB6's (a context of its own) */
    rn_put32(&b, 0); rn_put32(&b, 0); rn_put32(&b, 0); rn_put32(&b, 0);
    rn_put32(&b, 0x00020000u); rn_put32(&b, 0);
    {
        rn_buf ctx = { 0 };
        uint8_t cg[16]; rn_random(cg, 16);
        rn_put32(&ctx, 0x574f454du); rn_put32(&ctx, 4); rn_put(&ctx, IID_IContext, 16); rn_put(&ctx, CLSID_ContextMarshaler, 16);
        rn_put32(&ctx, 0); rn_put32(&ctx, 48);
        rn_put16(&ctx, 1); rn_put16(&ctx, 1); rn_put(&ctx, cg, 16); rn_put32(&ctx, 2); rn_zero(&ctx, 20); rn_put32(&ctx, 1);
        rn_put32(&b, (uint32_t)ctx.n); rn_put32(&b, (uint32_t)ctx.n); rn_put(&b, ctx.p, ctx.n);
        rn_free(&ctx);
    }
    prop_done(&props, &b, &sizes[2]);
    /* SecurityInfoData: COSERVERINFO with the server's name */
    rn_put32(&b, 0); rn_put32(&b, 0x00020000u); rn_put32(&b, 0);
    rn_put32(&b, 0); rn_put32(&b, 0x00020004u); rn_put32(&b, 0); rn_put32(&b, 0);
    wstr_conf(&b, server);
    prop_done(&props, &b, &sizes[3]);
    /* LocationInfoData */
    rn_zero(&b, 16);
    prop_done(&props, &b, &sizes[4]);
    /* ScmRequestInfoData: impersonation level identify, ncacn_ip_tcp */
    rn_put32(&b, 0); rn_put32(&b, 0x00020000u); rn_put32(&b, 2); rn_put16(&b, 1); rn_put16(&b, 0); rn_put32(&b, 0x00020004u);
    rn_put32(&b, 1); rn_put16(&b, 7); rn_align(&b, 8);
    prop_done(&props, &b, &sizes[5]);
    /* the CustomHeader */
    rn_buf h = { 0 };
    size_t hsz = 16 + 176;
    rn_put32(&h, (uint32_t)(hsz + props.n)); rn_put32(&h, (uint32_t)hsz); rn_put32(&h, 0); rn_put32(&h, 2); rn_put32(&h, 6);
    rn_zero(&h, 16); rn_put32(&h, 0x00020000u); rn_put32(&h, 0x00020004u); rn_put32(&h, 0);
    rn_put32(&h, 6);
    for (int i = 0; i < 6; i++) { uint8_t g[16]; memcpy(g, IID_IUnknown, 16); g[0] = (uint8_t)PROP_CLSID[i]; g[1] = (uint8_t)(PROP_CLSID[i] >> 8); rn_put(&h, g, 16); }
    rn_put32(&h, 6);
    for (int i = 0; i < 6; i++) rn_put32(&h, sizes[i]);
    rn_align(&h, 8);
    rn_put32(out, (uint32_t)(16 + h.n + props.n)); rn_put32(out, 0);
    props_hdr(out, h.n); rn_put(out, h.p, h.n); rn_put(out, props.p, props.n);
    rn_free(&h); rn_free(&props);
}
typedef struct { uint8_t oxid[8]; uint8_t ipid_remunk[16]; uint32_t hint; char host[256]; int port;
                 uint32_t hr[2]; stdref ref[2]; int have[2]; } actres;
static int parse_bindings(rn_rd *r, const char *want, char *host, size_t hn, int *port)
{
    uint32_t mx = r32(r); unsigned ne = r16(r); r16(r);
    (void)mx;
    uint16_t *a = (uint16_t *)calloc(ne ? ne : 1, 2);
    for (unsigned i = 0; i < ne; i++) { unsigned v = rn_get16(r); if (a) a[i] = (uint16_t)v; }
    int ok = a && pick_binding(a, ne, want, host, hn, port);
    free(a);
    return ok;
}
static int parse_act(const uint8_t *p, size_t n, const char *server, actres *ar)
{
    rn_rd r = { p, n, 0, 0 };
    if (rn_get32(&r) != 0x574f454du || rn_get32(&r) != 4) return 0;
    rn_getp(&r, 32); rn_get32(&r);
    uint32_t sz = rn_get32(&r);
    if (sz > r.n - r.pos) sz = (uint32_t)(r.n - r.pos);    /* (the size counts 8 bytes more than the blob) */
    const uint8_t *blob = rn_getp(&r, sz);
    if (!blob) return 0;
    rn_rd b = { blob, sz, 0, 0 };
    rn_get32(&b); rn_get32(&b);
    rn_get32(&b); rn_get32(&b); uint32_t hl = rn_get32(&b); rn_get32(&b);
    size_t hstart = b.pos;
    rn_get32(&b); rn_get32(&b); rn_get32(&b); rn_get32(&b);
    uint32_t nifs = rn_get32(&b);
    rn_getp(&b, 16); rn_get32(&b); rn_get32(&b); rn_get32(&b);
    uint32_t m = rn_get32(&b);
    uint8_t ids[8][16]; uint32_t sizes[8];
    if (nifs > 8 || m != nifs) return 0;
    for (uint32_t i = 0; i < nifs; i++) { const uint8_t *g = rn_getp(&b, 16); if (g) memcpy(ids[i], g, 16); }
    rn_get32(&b);
    for (uint32_t i = 0; i < nifs; i++) sizes[i] = rn_get32(&b);
    size_t pos = hstart + hl;
    for (uint32_t i = 0; i < nifs && pos <= sz; i++) {
        if (pos + sizes[i] > sz || sizes[i] < 16) return 0;
        rn_rd q = { blob + pos + 16, sizes[i] - 16, 0, 0 };
        uint32_t id = ids[i][0] | ids[i][1] << 8;
        if (id == 0x339) {                      /* PropsOutInfo */
            uint32_t cifs = r32(&q); r32(&q); r32(&q); r32(&q);
            if (cifs > 2) cifs = 2;
            uint32_t mm = r32(&q);
            for (uint32_t k = 0; k < mm; k++) rguid(&q);
            mm = r32(&q);
            for (uint32_t k = 0; k < mm; k++) { uint32_t h = r32(&q); if (k < 2) ar->hr[k] = h; }
            mm = r32(&q);
            uint32_t ptr[8] = { 0 };
            for (uint32_t k = 0; k < mm; k++) { uint32_t v = r32(&q); if (k < 8) ptr[k] = v; }
            for (uint32_t k = 0; k < mm && k < 8 && !q.bad; k++) {
                if (!ptr[k]) continue;
                uint32_t cn = r32(&q); r32(&q);
                const uint8_t *ob = rn_getp(&q, cn);
                if (k < 2 && ob && parse_objref(ob, cn, &ar->ref[k])) ar->have[k] = 1;
            }
        } else if (id == 0x1B6) {               /* ScmReplyInfo */
            r32(&q); r32(&q);
            uint64_t ox = r64(&q); memcpy(ar->oxid, &ox, 8);
            uint32_t bp = r32(&q);
            const uint8_t *ip = rn_getp(&q, 16); if (ip) memcpy(ar->ipid_remunk, ip, 16);
            ar->hint = r32(&q); r16(&q); r16(&q);
            if (bp && !parse_bindings(&q, server, ar->host, sizeof ar->host, &ar->port)) return 0;
        }
        pos += sizes[i];
    }
    return !b.bad;
}
static int resolve_oxid(const char *host, const uint8_t oxid[8], oxid_t *x, uint32_t *hr)
{
    rn_conn c; rn_cred cred;
    rn_cred_load(&cred, host);
    int ok = rn_connect(&c, host, rn_epmap_port(), hr) && rn_bind(&c, IID_IObjectExporter, 0, 0, 2, &cred, hr);
    rn_cred_clear(&cred);
    if (!ok) { rn_close(&c); return 0; }
    rn_buf b = { 0 }, o = { 0 };
    a_(&b, 8); rn_put(&b, oxid, 8); w16(&b, 1); w32(&b, 1); w16(&b, 7);
    ok = rn_call(&c, 0, 4, 0, b.p, b.n, &o, hr);       /* ResolveOxid2 */
    rn_close(&c); rn_free(&b);
    if (!ok) { rn_free(&o); return 0; }
    rn_rd r = { o.p, o.n, 0, 0 };
    uint32_t bp = r32(&r);
    if (!bp || !parse_bindings(&r, host, x->host, sizeof x->host, &x->port)) { rn_free(&o); *hr = RN_CALL_FAILED; return 0; }
    const uint8_t *ip = rguid(&r); if (ip) memcpy(x->ipid_remunk, ip, 16);
    uint32_t hint = r32(&r);
    rn_free(&o);
    x->level = hint >= 2 && hint <= 6 ? (int)hint : 2;
    return 1;
}

/* TypeName: IProvideClassInfo::GetClassInfo -> ITypeInfo::GetDocumentation(MEMBERID_NIL), else IDispatch::GetTypeInfo */
static int qi(oxid_t *x, const uint8_t ipid[16], const uint8_t iid[16], stdref *out)
{
    rn_buf b = { 0 }, o = { 0 };
    uint32_t hr;
    orpcthis(&b);
    wguid(&b, ipid); w32(&b, 5); w16(&b, 1); w32(&b, 1); wguid(&b, iid);
    int ok = orpc(x, IID_IRemUnknown2, &x->ctx_remunk, 3, x->ipid_remunk, &b, &o, &hr);
    rn_free(&b);
    if (!ok) { rn_free(&o); return 0; }
    rn_rd r = { o.p, o.n, 0, 0 };
    skip_orpcthat(&r);
    if (!r32(&r)) { rn_free(&o); return 0; }
    r32(&r);
    uint32_t h = r32(&r);
    rn_ralign(&r, 8);                           /* (STDOBJREF: a struct with hypers, aligned 8) */
    out->flags = r32(&r); out->refs = r32(&r);
    const uint8_t *ox = rn_getp(&r, 8), *oi = rn_getp(&r, 8), *ip = rn_getp(&r, 16);
    if (ox) memcpy(out->oxid, ox, 8);
    if (oi) memcpy(out->oid, oi, 8);
    if (ip) memcpy(out->ipid, ip, 16);
    rn_free(&o);
    return !r.bad && !h;
}
static char *ti_name(oxid_t *x, const uint8_t *objref, size_t n)
{
    stdref s;
    if (!parse_objref(objref, n, &s) || memcmp(s.oxid, x->oxid, 8)) return 0;
    rn_buf b = { 0 }, o = { 0 };
    uint32_t hr;
    orpcthis(&b); w32(&b, 0xFFFFFFFFu); w32(&b, 1);
    int ok = orpc(x, IID_ITypeInfo, &x->ctx_ti, 12, s.ipid, &b, &o, &hr);
    rn_free(&b);
    char *name = 0;
    if (ok) {
        rn_rd r = { o.p, o.n, 0, 0 };
        skip_orpcthat(&r);
        if (r32(&r)) {
            vb_i32 m = vb_mark();
            vbs v = r_bstr_blob(&r, 0);
            if (!r.bad && v.len) name = strdup(vb_stoutf8(v));
            vb_release(m);
        }
    }
    rn_free(&o);
    rem_release(x, s.ipid, s.refs);
    return name;
}
static char *type_name_of(oxid_t *x, const uint8_t ipid_qi[16], const uint8_t ipid_disp[16])
{
    stdref pci;
    char *name = 0;
    if (qi(x, ipid_qi, IID_IProvideClassInfo, &pci)) {
        rn_buf b = { 0 }, o = { 0 };
        uint32_t hr;
        orpcthis(&b);
        if (orpc(x, IID_IProvideClassInfo, &x->ctx_pci, 3, pci.ipid, &b, &o, &hr)) {
            rn_rd r = { o.p, o.n, 0, 0 };
            skip_orpcthat(&r);
            if (r32(&r)) { uint32_t cn = r32(&r); r32(&r); const uint8_t *ob = rn_getp(&r, cn); if (ob) name = ti_name(x, ob, cn); }
        }
        rn_free(&b); rn_free(&o);
        rem_release(x, pci.ipid, pci.refs);
    }
    if (!name) {                                /* IDispatch::GetTypeInfo: the interface's name without its "_" */
        rn_buf b = { 0 }, o = { 0 };
        uint32_t hr;
        orpcthis(&b); w32(&b, 0); w32(&b, 0x409);
        if (orpc(x, IID_IDispatch, &x->ctx_disp, 4, ipid_disp, &b, &o, &hr)) {
            rn_rd r = { o.p, o.n, 0, 0 };
            skip_orpcthat(&r);
            if (r32(&r)) { uint32_t cn = r32(&r); r32(&r); const uint8_t *ob = rn_getp(&r, cn); if (ob) name = ti_name(x, ob, cn); }
            if (name && name[0] == '_' && name[1]) memmove(name, name + 1, strlen(name));
        }
        rn_free(&b); rn_free(&o);
    }
    return name;
}

static void raise_hr(uint32_t hr)
{
    if (vb_errpend) return;
    extern void vb_com_raise_hr(vb_i32 hr);
    if (hr == RN_SERVER_UNAVAILABLE) { vb_raise(462); return; }
    vb_com_raise_hr((vb_i32)hr);
}
vbobj vb_dcom_create(const uint8_t clsid[16], const char *server)
{
    uint32_t hr = 0;
    rn_conn c; rn_cred cred;
    rn_cred_load(&cred, server);
    if (!cred.ok) {
        static int told;
        if (!told++) fprintf(stderr, "linbasic: no credentials for %s (DCOM): see the README, \"Credentials on Linux\"\n", server);
    }
    int ok = rn_connect(&c, server, rn_epmap_port(), &hr) && rn_bind(&c, IID_ISystemActivator, 0, 0, 2, &cred, &hr);
    rn_cred_clear(&cred);
    if (!ok) { rn_close(&c); raise_hr(hr); return 0; }
    rn_buf blob = { 0 }, ob = { 0 }, b = { 0 }, o = { 0 };
    act_props(&blob, clsid, server);
    rn_put32(&ob, 0x574f454du); rn_put32(&ob, 4); rn_put(&ob, IID_IActPropsIn, 16); rn_put(&ob, CLSID_ActPropsIn, 16);
    rn_put32(&ob, 0); rn_put32(&ob, (uint32_t)blob.n + 8); rn_put(&ob, blob.p, blob.n);   /* (size: + 8, as Windows) */
    rn_free(&blob);
    orpcthis(&b);
    b.p[4] = 1;                                 /* (flags: ORPCF_LOCAL, as Windows' activation request) */
    w32(&b, 0); w32(&b, 0x00020000u); w32(&b, (uint32_t)ob.n); w32(&b, (uint32_t)ob.n); rn_put(&b, ob.p, ob.n);
    rn_free(&ob);
    ok = rn_call(&c, 0, 4, 0, b.p, b.n, &o, &hr);
    rn_close(&c); rn_free(&b);
    if (!ok) { TR("RemoteCreateInstance: %#x", hr); rn_free(&o); raise_hr(hr); return 0; }
    rn_rd r = { o.p, o.n, 0, 0 };
    skip_orpcthat(&r);
    actres ar; memset(&ar, 0, sizeof ar);
    uint32_t p = r32(&r);
    const uint8_t *mip = 0; uint32_t mn = 0;
    if (p) { mn = r32(&r); r32(&r); mip = rn_getp(&r, mn); }
    r.pos = o.n >= 4 ? o.n - 4 : 0;
    uint32_t chr = rn_get32(&r);
    if (chr) { TR("activation: %#x", chr); rn_free(&o); raise_hr(chr); return 0; }
    char hostbuf[256]; snprintf(hostbuf, sizeof hostbuf, "%s", server);
    if (!mip || !parse_act(mip, mn, hostbuf, &ar) || !ar.port) { rn_free(&o); raise_hr(RN_CALL_FAILED); return 0; }
    rn_free(&o);
    if (!ar.have[1] || ar.hr[1]) { raise_hr(ar.hr[1] ? ar.hr[1] : 0x80004002u); return 0; }
    /* the exporter: the address the program gave and the exporter's port */
    oxid_t *x = oxid_find(ar.oxid);
    if (!x) {
        x = (oxid_t *)calloc(1, sizeof *x);
        if (!x) { vb_raise(7); return 0; }
        memcpy(x->oxid, ar.oxid, 8);
        uint8_t ip[4];
        snprintf(x->host, sizeof x->host, "%s", rn_resolve4(ar.host, ip) && strcasecmp(ar.host, server) ? ar.host : server);
        x->port = ar.port;
        memcpy(x->ipid_remunk, ar.ipid_remunk, 16);
        x->level = ar.hint >= 2 && ar.hint <= 6 ? (int)ar.hint : 2;
        void *nx = realloc(oxids, sizeof *oxids * (size_t)(noxids + 1));
        if (!nx) { free(x); vb_raise(7); return 0; }
        oxids = (oxid_t **)nx; oxids[noxids++] = x;
    }
    x->refs++;
    TR("object exporter %s:%d level %d", x->host, x->port, x->level);
    char *tn = type_name_of(x, ar.have[0] ? ar.ref[0].ipid : ar.ref[1].ipid, ar.ref[1].ipid);
    dcobj *d = (dcobj *)vb_onew(dc_class_named(tn));
    free(tn);
    if (!d) { oxid_drop(x); vb_raise(7); return 0; }
    d->x = x;
    memcpy(d->ipid, ar.ref[1].ipid, 16); d->refs = ar.ref[1].refs;
    if (ar.have[0]) { memcpy(d->ipid_unk, ar.ref[0].ipid, 16); d->refs_unk = ar.ref[0].refs; }
    memcpy(d->oid, ar.ref[1].oid, 8);
    if (!(ar.ref[1].flags & 0x1000)) { d->ping = 1; ping_add(x->host, d->oid); ping_start(); }
    return &d->h;
}

/* ================================================================ the members */
extern vb_u32 vb_late_refmask, vb_late_varmask;
typedef struct { unsigned wcode; vb_u32 scode, ctx; vbs src, desc, hfile; int has_src, has_desc, has_hfile; } raexc;
void vb_ra_raise_disp(vb_u32 hr, const raexc *ei);
static vbvar dc_invoke(dcobj *o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn, const char *const *names)
{
    vb_u32 refs = vb_late_refmask, vars = vb_late_varmask;
    vb_late_refmask = vb_late_varmask = 0;
    if (!o->x) { vb_raise(462); return vb_v_empty(); }
    oxid_t *x = o->x;
    uint32_t hr = 0;
    vb_i32 ids[34]; ids[0] = 0;
    if (nn > 32) nn = 32;
    vb_i32 m = vb_mark();
    if (*name || nn) {                          /* GetIDsOfNames: the member, the named arguments (last first) */
        const char *nl[33]; nl[0] = name;
        for (vb_i32 j = 0; j < nn; j++) nl[1 + j] = names[nn - 1 - j];
        rn_buf b = { 0 }, out = { 0 };
        orpcthis(&b); wguid(&b, GUID_NULL16);
        w32(&b, (uint32_t)(1 + nn));
        for (vb_i32 j = 0; j <= nn; j++) w32(&b, 0x00020000u + 4u * (uint32_t)j);
        for (vb_i32 j = 0; j <= nn; j++) wstr_conf(&b, nl[j]);
        w32(&b, (uint32_t)(1 + nn)); w32(&b, 0x409);
        int ok = orpc(x, IID_IDispatch, &x->ctx_disp, 5, o->ipid, &b, &out, &hr);
        rn_free(&b);
        if (!ok) { rn_free(&out); vb_release(m); raise_hr(hr); return vb_v_empty(); }
        rn_rd r = { out.p, out.n, 0, 0 };
        skip_orpcthat(&r);
        uint32_t cnt = r32(&r);
        for (uint32_t j = 0; j < cnt; j++) { vb_i32 v = (vb_i32)r32(&r); if (j < 34) ids[j] = v; }
        uint32_t h = r32(&r);
        rn_free(&out);
        if (r.bad) { vb_release(m); raise_hr(RN_CALL_FAILED); return vb_v_empty(); }
        if (h) { vb_ra_raise_disp(h, 0); vb_release(m); return vb_v_empty(); }
        if (!*name) ids[0] = 0;
    }
    unsigned flags = kind == VBM_LET ? 4 : kind == VBM_SET ? 8 : kind == VBM_METHOD ? 1 : 3;
    int put = flags == 4 || flags == 8, want_res = flags == 3;
    vb_i32 named = put ? 1 : nn;
    rn_buf b = { 0 }, out = { 0 };
    orpcthis(&b);
    w32(&b, (uint32_t)ids[0]); wguid(&b, GUID_NULL16); w32(&b, 0x409);
    w32(&b, flags | (want_res ? 0 : 0x20000u));
    w32(&b, argc ? 0x00020000u : 0); w32(&b, named ? 0x00020004u : 0); w32(&b, (uint32_t)argc); w32(&b, (uint32_t)named);
    int isref[64] = { 0 }, nref = 0;
    for (vb_i32 k = 0; k < argc && k < 64; k++) {
        vb_i32 i = argc - 1 - k;
        int isval = put && i == argc - 1;
        vbvar v = argv[i];
        isref[k] = !isval && i < 32 && ((refs >> i) & 1) && (((vars >> i) & 1) || !(v.vt == VT_EMPTY || v.vt == VT_NULL || v.vt == VT_ERROR));
        if (isref[k]) nref++;
    }
    if (argc) {                                 /* rgvarg: the ByRef ones Empty (they go in rgVarRef) */
        w32(&b, (uint32_t)argc);
        for (vb_i32 k = 0; k < argc; k++) w32(&b, USER_MARKER);
        for (vb_i32 k = 0; k < argc && !vb_errpend; k++) {
            vb_i32 i = argc - 1 - k;
            if (k < 64 && isref[k]) w_variant(&b, vb_v_empty(), 0, 0);
            else if (!w_variant(&b, argv[i], 0, 0)) break;
        }
    }
    if (named) {
        w32(&b, (uint32_t)named);
        if (put) w32(&b, (uint32_t)-3);
        else for (vb_i32 j = 0; j < nn; j++) w32(&b, (uint32_t)ids[1 + j]);
    }
    w32(&b, (uint32_t)nref);
    w32(&b, (uint32_t)nref);
    for (vb_i32 k = 0; k < argc && k < 64; k++) if (isref[k]) w32(&b, (uint32_t)k);
    w32(&b, (uint32_t)nref);
    for (int k = 0; k < nref; k++) w32(&b, USER_MARKER);
    for (vb_i32 k = 0; k < argc && k < 64 && !vb_errpend; k++) {
        if (!isref[k]) continue;
        vb_i32 i = argc - 1 - k;
        if (!w_variant(&b, argv[i], 1, i < 32 && ((vars >> i) & 1))) break;
    }
    if (vb_errpend) { rn_free(&b); vb_release(m); return vb_v_empty(); }
    int ok = orpc(x, IID_IDispatch, &x->ctx_disp, 6, o->ipid, &b, &out, &hr);
    rn_free(&b);
    if (!ok) { rn_free(&out); vb_release(m); raise_hr(hr); return vb_v_empty(); }
    rn_rd r = { out.p, out.n, 0, 0 };
    skip_orpcthat(&r);
    cur_x = x;
    vbvar res = vb_v_empty();
    if (r32(&r)) res = r_variant(&r);
    raexc ei; memset(&ei, 0, sizeof ei);
    ei.wcode = r16(&r); r16(&r);
    uint32_t ps = r32(&r), pd = r32(&r), ph = r32(&r);
    ei.ctx = r32(&r); r32(&r); r32(&r); ei.scode = r32(&r);
    int nul;
    if (ps) { ei.src = r_bstr_blob(&r, &nul); ei.has_src = !nul; }
    if (pd) { ei.desc = r_bstr_blob(&r, &nul); ei.has_desc = !nul; }
    if (ph) { ei.hfile = r_bstr_blob(&r, &nul); ei.has_hfile = !nul; }
    r32(&r);                                    /* puArgErr */
    uint32_t nb = r32(&r);
    uint32_t *bp = (uint32_t *)calloc(nb ? nb : 1, 4);
    for (uint32_t k = 0; k < nb; k++) { uint32_t v = r32(&r); if (bp) bp[k] = v; }
    vbvar back[64]; int nback = 0;
    for (uint32_t k = 0; k < nb && !r.bad; k++) if (bp && bp[k]) { vbvar v = r_variant(&r); if (nback < 64) back[nback++] = v; }
    free(bp);
    uint32_t ih = r32(&r);
    cur_x = 0;
    if (r.bad) { rn_free(&out); vb_release(m); vb_raise(440); return vb_v_empty(); }
    int bi = 0;                                 /* ByRef: the new values into the arguments (the caller copies them) */
    for (vb_i32 k = 0; k < argc && k < 64; k++) if (isref[k] && bi < nback) { vb_vset(&argv[argc - 1 - k], back[bi]); bi++; }
    rn_free(&out);
    if (ih) { vb_ra_raise_disp(ih, ih == 0x80020009u ? &ei : 0); vb_release(m); return vb_v_empty(); }
    vbvar keep; memset(&keep, 0, sizeof keep);
    vb_vset(&keep, res);
    vb_release(m);
    vbvar ret = vb_vtmp(keep);
    vb_vfree(&keep);
    return ret;
}
static vbvar dc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    return dc_invoke((dcobj *)o, name, kind, argc, argv, 0, 0);
}
vbvar vb_dcom_named(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn, const char *const *names, int *done)
{
    *done = 0;
    if (!vb_is_dcom(o)) return vb_v_empty();
    *done = 1;
    if (kind == VBM_LET || kind == VBM_SET || nn > argc || nn < 1) { vb_raise(446); return vb_v_empty(); }
    return dc_invoke((dcobj *)vb_oid(o), name, kind, argc, argv, nn, names);
}
void vb_dcom_init(void) { vb_late_keepcase(dc_member); }
#endif
