/* racli.c - Remote Automation on Linux (Phase 65 part 2): the client of VB6's Remote Automation (what AUTPRX32 is
 * on Windows), our own code over rpcnt.c (DCE/RPC + NTLMSSP), and the reader of the registry file of the Remote
 * Automation tools (regstore.py's REGEDIT4 file). CreateObject of a class that the file registers for Remote
 * Automation (InprocServer32 = autprx32.dll, NetworkAddress, ProtocolSequence, AuthenticationLevel: what CLIREG32 /
 * RACMGR32 write, clireg.py / racmgr.py here) makes an object of the Automation Manager of that computer; its members
 * are late bound through the tunnel of the Automation Manager.
 *
 * The protocol, as decoded from captures of VB6's client and AUTMGR32 (notes: linbasic-studio-65b-notes.md): the
 * endpoint mapper (ept_map of fa4febc0-4591-11ce-95e5-00aa0051e510 v4.0), a bind with NTLM at the class's
 * AuthenticationLevel, then the procedures 0 (make an object of a CLSID / connect to an object by its id), 2
 * (QueryInterface), 3 (a call of a method of an interface: IDispatch's GetIDsOfNames 5, Invoke 6, the handshake 7),
 * 4 (release). The arguments of Invoke travel in a packing of their own: a VARTYPE, then the value (strings counted,
 * SAFEARRAYs with their bounds, ByRef values given back after the call, the EXCEPINFO of an error).
 *
 * As VB6's client: TypeName "Object"; an object a method returns comes back Nothing (VB6's client connects to it
 * without authentication and the Automation Manager refuses: error 91 when it is used); Err.Raise of the server
 * reaches the program (number, source, description, help file and context); the errors 70 (Permission denied),
 * 462, 800706D9, 800706A7 of the oracle.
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
#include <sys/stat.h>
#include <time.h>
#include "rpcnt.h"

static int ratrace = -1;
#define TR(...) do { if (ratrace < 0) { const char *e_ = getenv("LBVC_RA_TRACE"); ratrace = e_ && *e_ && *e_ != '0'; } \
                     if (ratrace) { fprintf(stderr, "ra: " __VA_ARGS__); fputc('\n', stderr); } } while (0)

/* ================================================================ the registry file */
typedef struct { char *key, *name, *val; } regval;    /* key, name: lower case; name "" = the default value */
static regval *rvs; static int nrv;
static char rpath_loaded[4096]; static time_t rmtime; static off_t rsize;

static void reg_path(char *p, size_t n)
{
    const char *e = getenv("LBVC_REMOTE_REGISTRY");
    if (e && *e) { snprintf(p, n, "%s", e); return; }
    const char *x = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    if (x && *x) snprintf(p, n, "%s/linbasic-studio/registry.reg", x);
    else snprintf(p, n, "%s/.config/linbasic-studio/registry.reg", h ? h : ".");
}
static void lower(char *s) { for (; *s; s++) *s = (char)tolower((unsigned char)*s); }
static char *root_norm(const char *k)            /* HKCR\x -> hkey_classes_root\x (lower case) */
{
    static const struct { const char *a, *b; } r[] = { { "hkcr", "hkey_classes_root" }, { "hklm", "hkey_local_machine" },
                                                       { "hkcu", "hkey_current_user" } };
    size_t n = strlen(k);
    char *o = (char *)malloc(n + 32);
    if (!o) return 0;
    const char *bs = strchr(k, '\\');
    size_t rl = bs ? (size_t)(bs - k) : n;
    for (size_t i = 0; i < sizeof r / sizeof *r; i++)
        if (rl == strlen(r[i].a) && !strncasecmp(k, r[i].a, rl)) { sprintf(o, "%s%s", r[i].b, k + rl); lower(o); return o; }
    strcpy(o, k); lower(o);
    while (n && o[n - 1] == '\\') o[--n] = 0;
    return o;
}
static void reg_load(void)
{
    char p[4096];
    reg_path(p, sizeof p);
    struct stat st;
    if (stat(p, &st)) { st.st_mtime = 0; st.st_size = -1; }
    if (!strcmp(p, rpath_loaded) && st.st_mtime == rmtime && st.st_size == rsize) return;
    for (int i = 0; i < nrv; i++) { free(rvs[i].key); free(rvs[i].name); free(rvs[i].val); }
    free(rvs); rvs = 0; nrv = 0;
    snprintf(rpath_loaded, sizeof rpath_loaded, "%s", p); rmtime = st.st_mtime; rsize = st.st_size;
    FILE *f = fopen(p, "r");
    if (!f) return;
    char line[8192], *key = 0;
    while (fgets(line, sizeof line, f)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        char *s = line; while (*s == ' ' || *s == '\t') s++;
        if (*s == '[') {
            char *e = strrchr(s, ']'); if (e) *e = 0;
            free(key); key = root_norm(s + 1);
            continue;
        }
        if (!key || (*s != '@' && *s != '"')) continue;
        char name[1024] = "", val[8192] = "";
        size_t k = 0;
        if (*s == '@') s++;
        else {
            s++;
            while (*s && *s != '"' && k < sizeof name - 1) { if (*s == '\\' && s[1]) s++; name[k++] = *s++; }
            name[k] = 0;
            if (*s == '"') s++;
        }
        if (*s != '=') continue;
        s++;
        if (!strncmp(s, "dword:", 6)) snprintf(val, sizeof val, "%lu", strtoul(s + 6, 0, 16));
        else if (*s == '"') {
            s++; k = 0;
            while (*s && !(*s == '"' && s[1] == 0) && k < sizeof val - 1) { if (*s == '\\' && s[1]) s++; val[k++] = *s++; }
            val[k] = 0;
        } else snprintf(val, sizeof val, "%s", s);
        void *nr = realloc(rvs, sizeof *rvs * (size_t)(nrv + 1));
        if (!nr) break;
        rvs = (regval *)nr;
        lower(name);
        rvs[nrv].key = strdup(key); rvs[nrv].name = strdup(name); rvs[nrv].val = strdup(val);
        nrv++;
    }
    free(key);
    fclose(f);
    TR("registry %s: %d values", p, nrv);
}
/* a value of the file: key "HKCR\\CLSID\\{...}\\NetworkAddress", name "" for the default; 0 when it is not there */
const char *vb_reg_value(const char *key, const char *name)
{
    reg_load();
    char *k = root_norm(key);
    char nm[1024]; snprintf(nm, sizeof nm, "%s", name ? name : ""); lower(nm);
    const char *r = 0;
    for (int i = 0; k && i < nrv && !r; i++) if (!strcmp(rvs[i].key, k) && !strcmp(rvs[i].name, nm)) r = rvs[i].val;
    free(k);
    return r;
}
int vb_reg_haskey(const char *key)
{
    reg_load();
    char *k = root_norm(key);
    size_t n = k ? strlen(k) : 0;
    int r = 0;
    for (int i = 0; k && i < nrv && !r; i++) if (!strncmp(rvs[i].key, k, n) && (!rvs[i].key[n] || rvs[i].key[n] == '\\')) r = 1;
    free(k);
    return r;
}

/* what the file says of a class: Remote Automation (1) or DCOM (2), 0: nothing remote */
typedef struct { int kind; uint8_t clsid[16]; char clsid_s[40]; char host[256]; char protseq[64]; int level; } vb_remote_info;
static int clsid_of(const char *progid, char *out)
{
    char k[1100];
    if (progid[0] == '{') { snprintf(out, 40, "%s", progid); return 1; }
    snprintf(k, sizeof k, "HKCR\\%s\\CLSID", progid);
    const char *v = vb_reg_value(k, "");
    if (!v) {                                   /* a version-independent ProgID: its CurVer */
        snprintf(k, sizeof k, "HKCR\\%s\\CurVer", progid);
        const char *cv = vb_reg_value(k, "");
        if (cv) { snprintf(k, sizeof k, "HKCR\\%s\\CLSID", cv); v = vb_reg_value(k, ""); }
    }
    if (!v) return 0;
    snprintf(out, 40, "%s", v);
    return 1;
}
int vb_remote_lookup(const char *progid, vb_remote_info *ri)
{
    memset(ri, 0, sizeof *ri);
    if (!clsid_of(progid, ri->clsid_s) || !rn_guid_parse(ri->clsid_s, ri->clsid)) return 0;
    char k[256];
    snprintf(k, sizeof k, "HKCR\\CLSID\\%s\\InprocServer32", ri->clsid_s);
    const char *ip = vb_reg_value(k, "");
    if (ip && strcasestr(ip, "autprx32")) {
        snprintf(k, sizeof k, "HKCR\\CLSID\\%s\\NetworkAddress", ri->clsid_s);
        const char *na = vb_reg_value(k, "");
        snprintf(k, sizeof k, "HKCR\\CLSID\\%s\\ProtocolSequence", ri->clsid_s);
        const char *ps = vb_reg_value(k, "");
        snprintf(k, sizeof k, "HKCR\\CLSID\\%s\\AuthenticationLevel", ri->clsid_s);
        const char *al = vb_reg_value(k, "");
        ri->kind = 1;
        snprintf(ri->host, sizeof ri->host, "%s", na ? na : "");
        snprintf(ri->protseq, sizeof ri->protseq, "%s", ps ? ps : "ncacn_ip_tcp");
        ri->level = al && *al ? atoi(al) : 0;
        return 1;
    }
    snprintf(k, sizeof k, "HKCR\\CLSID\\%s", ri->clsid_s);
    const char *appid = vb_reg_value(k, "AppID");
    if (appid) {
        snprintf(k, sizeof k, "HKCR\\AppID\\%s", appid);
        const char *rs = vb_reg_value(k, "RemoteServerName");
        if (rs && *rs) { ri->kind = 2; snprintf(ri->host, sizeof ri->host, "%s", rs); return 1; }
    }
    return 0;
}
int vb_remote_clsid(const char *progid, uint8_t clsid[16])
{
    char s[40];
    return clsid_of(progid, s) && rn_guid_parse(s, clsid);
}

/* ================================================================ errors */
const char *vb_hr_systext(vb_u32 hr);           /* com.c */
void vb_com_raise_disp(int kind, vb_i32 num, vbs src, vbs desc, vbs sys, vbs hfile, int has_hfile, vb_i32 ctx);
void vb_com_raise_hr(vb_i32 hr);
static long hrnum(vb_u32 hr)                    /* (comerr.inc: VB6's number for an HRESULT) */
{
    extern vb_i32 vb_com_err_of_hr(vb_i32 hr);
    return vb_com_err_of_hr((vb_i32)hr);
}
typedef struct { unsigned wcode; vb_u32 scode, ctx; vbs src, desc, hfile; int has_src, has_desc, has_hfile; } raexc;
enum { VE_NONE, VE_VBTEXT, VE_SERVER, VE_AUTO, VE_AUTO_SYS, VE_METHOD };
/* the error of a late-bound call through IDispatch, as VB6 makes it (comerr.inc; no type information here) */
void vb_ra_raise_disp(vb_u32 hr, const raexc *ei)
{
    if (vb_errpend) return;
    vb_i32 m = vb_mark();
    int kind; long num;
    vbs src = vb_stmp(0), desc = vb_stmp(0), hf = vb_stmp(0);
    int has_hf = 0; vb_u32 ctx = 0;
    if (hr == 0x80020009u && !ei) { kind = VE_AUTO; num = 440; }
    else {
        vb_u32 c = hr;
        kind = VE_NONE; num = 0;
        if (hr == 0x80020009u) {
            c = ei->scode ? ei->scode : ei->wcode ? 0x800A0000u | ei->wcode : 0;
            if ((vb_i32)c >= 0) { kind = VE_AUTO; num = 440; goto out; }
            if (ei->has_hfile) { hf = ei->hfile; has_hf = 1; }
            ctx = ei->ctx;
            if (ei->has_src) src = ei->src;
            if (ei->has_desc) {
                kind = VE_SERVER; desc = ei->desc;
                num = (c & 0xFFFF0000u) == 0x800A0000u ? (long)(c & 0xFFFF) : (long)(vb_i32)c;
                goto out;
            }
        }
        long n = hrnum(c);
        if (!n) { if (hr == 0x80020009u) { kind = VE_AUTO; num = 440; } goto out; }
        num = n;
        kind = n != (long)(vb_i32)c ? VE_VBTEXT : VE_AUTO_SYS;
    }
out:
    if (kind != VE_NONE) {
        const char *st = kind == VE_AUTO_SYS ? vb_hr_systext((vb_u32)num) : 0;
        vb_com_raise_disp(kind, (vb_i32)num, src, desc, vb_sfromutf8(st ? st : ""), hf, has_hf, (vb_i32)ctx);
    }
    vb_release(m);
}
/* an RPC failure (create, connect) */
static void raise_hr(vb_u32 hr)
{
    if (vb_errpend) return;
    if (hr == RN_SERVER_UNAVAILABLE) { vb_raise(462); return; }
    vb_com_raise_hr((vb_i32)hr);
}

/* ================================================================ the packing of the values (AUTPRX32's) */
static int vt_size(unsigned vt)                 /* the bytes of a value of vt (scalars) */
{
    switch (vt & 0xFFF) {
    case VT_I2: case VT_BOOL: return 2;
    case VT_I4: case VT_R4: case VT_ERROR: return 4;
    case VT_R8: case VT_CY: case VT_DATE: case VT_I8: return 8;
    case VT_UI1: return 1;
    case VT_DECIMAL: return 16;
    }
    return 0;
}
static void put_bstr(rn_buf *b, vbs s)
{
    rn_put32(b, (uint32_t)s.len * 2);
    if (s.len) rn_put(b, s.p, (size_t)s.len * 2);
    else rn_put8(b, s.p ? 0 : 1);               /* "" / a null string (vbNullString) */
}
static vbs get_bstr(rn_rd *r, int *isnull)
{
    uint32_t n = rn_get32(r);
    if (isnull) *isnull = 0;
    if (!n) { unsigned f = rn_get8(r); if (isnull) *isnull = f == 1; return vb_stmp(0); }
    const uint8_t *p = rn_getp(r, n);
    if (!p) return vb_stmp(0);
    vbs s = vb_stmp((vb_i32)(n / 2));
    memcpy(s.p, p, (n / 2) * 2);
    return s;
}
static void put_scalar(rn_buf *b, vbvar v)
{
    switch (v.vt) {
    case VT_I2: case VT_BOOL: rn_put16(b, (uint16_t)v.u.i); break;
    case VT_I4: case VT_ERROR: rn_put32(b, (uint32_t)v.u.l); break;
    case VT_R4: rn_put(b, &v.u.f, 4); break;
    case VT_R8: case VT_DATE: rn_put(b, &v.u.d, 8); break;
    case VT_CY: case VT_I8: rn_put64(b, (uint64_t)v.u.ll); break;
    case VT_UI1: rn_put8(b, v.u.b); break;
    case VT_DECIMAL:                            /* DECIMAL as in a VARIANT: its first word is the VARTYPE */
        rn_put16(b, VT_DECIMAL); rn_put8(b, v.pad & 0xFF); rn_put8(b, (v.pad & 0x8000) ? 0x80 : 0);
        rn_put32(b, v.u.dec.hi); rn_put32(b, v.u.dec.lo); rn_put32(b, v.u.dec.mid);
        break;
    }
}
static int put_value(rn_buf *b, vbvar v);
static int put_array(rn_buf *b, vbvar v)
{
    vbarr *a = v.u.a;
    unsigned et = v.vt & 0xFFF;
    if (!a || a->nd == 0) { rn_put8(b, 1); return 1; }                /* not dimensioned: a null SAFEARRAY */
    int esz = et == VT_BSTR || et == VT_DISPATCH || et == 13 ? 4 : et == VT_VARIANT ? 16 : vt_size(et);
    if (!esz) { vb_raise(458); return 0; }
    unsigned ff = 0x80 | (et == VT_BSTR ? 0x100 : et == VT_VARIANT ? 0x800 : et == VT_DISPATCH ? 0x400 : et == 13 ? 0x200 : 0);
    if (a->fixed == 1) ff |= 0x12;
    rn_put8(b, 0); rn_put16(b, (unsigned)a->nd); rn_put16(b, ff); rn_put32(b, (uint32_t)esz);
    for (int d = a->nd - 1; d >= 0; d--) { rn_put32(b, (uint32_t)(a->ub[d] - a->lb[d] + 1)); rn_put32(b, (uint32_t)a->lb[d]); }
    for (vb_i32 i = 0; i < a->n && !vb_errpend; i++) {
        void *e = vb_aelem_lin(a, i);
        if (et == VT_BSTR) put_bstr(b, *(vbs *)e);
        else if (et == VT_VARIANT) { if (!put_value(b, *(vbvar *)e)) return 0; }
        else if (et == VT_DISPATCH || et == 13) {
            if (*(vbobj *)e) { vb_raise(429); return 0; }
            rn_put8(b, 1);
        } else {
            vbvar x; memset(&x, 0, sizeof x); x.vt = (vb_u16)et;
            memcpy(&x.u, e, (size_t)(et == VT_DECIMAL ? 12 : vt_size(et)));
            if (et == VT_DECIMAL) x = *(vbvar *)e;
            put_scalar(b, x);
        }
    }
    return 1;
}
/* a value: VARTYPE + its packing */
static int put_value(rn_buf *b, vbvar v)
{
    if (v.vt == VT_RECORD || vb_vt_raw(v.vt)) { vb_raise(458); return 0; }   /* (a Type: Variant uses an Automation type not supported) */
    if (v.vt == VT_DISPATCH) {
        rn_put16(b, VT_DISPATCH);
        if (v.u.o) { vb_raise(429); return 0; } /* (VB6's client: an object of the program cannot go: 429) */
        rn_put8(b, 1);
        return 1;
    }
    rn_put16(b, v.vt);
    if (v.vt & VT_ARRAY) return put_array(b, v);
    if (v.vt == VT_BSTR) { put_bstr(b, v.u.s); return 1; }
    put_scalar(b, v);
    return 1;
}
/* an argument a variable gives: VT_BYREF of its type (a Variant: VT_BYREF | VT_VARIANT and the value) */
int vb_ra_put_arg(rn_buf *b, vbvar v, int ref, int variant)
{
    if (ref && variant) { rn_put16(b, VT_VARIANT | 0x4000); return put_value(b, v); }   /* (an Empty one too, as VB6) */
    if (!ref || v.vt == VT_EMPTY || v.vt == VT_NULL || v.vt == VT_ERROR) return put_value(b, v);
    if (v.vt == VT_DISPATCH) { rn_put16(b, VT_DISPATCH | 0x4000); if (v.u.o) { vb_raise(429); return 0; } rn_put8(b, 1); return 1; }
    if (v.vt == VT_RECORD) { vb_raise(458); return 0; }
    rn_put16(b, v.vt | 0x4000);
    if (v.vt & VT_ARRAY) return put_array(b, v);
    if (v.vt == VT_BSTR) { put_bstr(b, v.u.s); return 1; }
    put_scalar(b, v);
    return 1;
}
int vb_ra_put_value(rn_buf *b, vbvar v) { return put_value(b, v); }

static vbvar get_scalar(rn_rd *r, unsigned vt)
{
    vbvar v; memset(&v, 0, sizeof v);
    v.vt = (vb_u16)vt;
    switch (vt) {
    case VT_I2: case VT_BOOL: v.u.i = (vb_i16)rn_get16(r); break;
    case VT_I4: case VT_ERROR: v.u.l = (vb_i32)rn_get32(r); break;
    case VT_R4: { uint32_t x = rn_get32(r); memcpy(&v.u.f, &x, 4); break; }
    case VT_R8: case VT_DATE: { uint64_t x = rn_get64(r); memcpy(&v.u.d, &x, 8); break; }
    case VT_CY: case VT_I8: v.u.ll = (vb_i64)rn_get64(r); break;
    case VT_UI1: v.u.b = (vb_u8)rn_get8(r); break;
    case VT_DECIMAL: {
        rn_get16(r); unsigned sc = rn_get8(r), sg = rn_get8(r);
        v.u.dec.hi = rn_get32(r); v.u.dec.lo = rn_get32(r); v.u.dec.mid = rn_get32(r);
        v.pad = (vb_u16)(sc | (sg & 0x80 ? 0x8000 : 0));
        break;
    }
    default: r->bad = 1;
    }
    return v;
}
static int get_objref(rn_rd *r);
vbvar vb_ra_get_value(rn_rd *r);
static vbvar get_array(rn_rd *r, unsigned vt)
{
    vbvar v = vb_v_empty();
    unsigned et = vt & 0xFFF;
    if (rn_get8(r)) {                           /* a null SAFEARRAY: an array not dimensioned */
        vbarr *a = vb_atmp();
        v.vt = (vb_u16)(VT_ARRAY | et); v.u.a = a;
        return v;
    }
    unsigned nd = rn_get16(r); rn_get16(r); rn_get32(r);
    if (nd < 1 || nd > 8) { r->bad = 1; return v; }
    vb_i32 lb[8], ub[8];
    for (int d = (int)nd - 1; d >= 0 && !r->bad; d--) {
        uint32_t n = rn_get32(r); vb_i32 l = (vb_i32)rn_get32(r);
        lb[d] = l; ub[d] = l + (vb_i32)n - 1;
    }
    if (r->bad) return v;
    vbarr *a = vb_atmp();
    int kind = et == VT_BSTR ? VBA_STR : et == VT_VARIANT ? VBA_VAR : (et == VT_DISPATCH || et == 13) ? VBA_OBJ : VBA_PLAIN;
    int esz = kind == VBA_STR ? (int)sizeof(vbs) : kind == VBA_VAR ? (int)sizeof(vbvar) : kind == VBA_OBJ ? (int)sizeof(vbobj)
            : et == VT_DECIMAL ? (int)sizeof(vbvar) : vt_size(et);
    if (et == VT_DECIMAL) kind = VBA_VAR;
    if (!esz) { r->bad = 1; return v; }
    if (nd == 1 && ub[0] < lb[0]) {             /* no elements: LBound l, UBound l - 1 (Split("")) */
        vb_aempty(a, esz, kind);
        a->lb[0] = lb[0]; a->ub[0] = lb[0] - 1;
        v.vt = (vb_u16)(VT_ARRAY | et); v.u.a = a;
        return v;
    }
    switch (nd) {
    case 1: vb_adim(a, esz, kind, 0, 1, lb[0], ub[0]); break;
    case 2: vb_adim(a, esz, kind, 0, 2, lb[0], ub[0], lb[1], ub[1]); break;
    case 3: vb_adim(a, esz, kind, 0, 3, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2]); break;
    case 4: vb_adim(a, esz, kind, 0, 4, lb[0], ub[0], lb[1], ub[1], lb[2], ub[2], lb[3], ub[3]); break;
    default: r->bad = 1; return v;
    }
    for (vb_i32 i = 0; i < a->n && !r->bad; i++) {
        void *e = vb_aelem_lin(a, i);
        if (kind == VBA_STR) { vbs s = get_bstr(r, 0); vb_sset((vbs *)e, s); }
        else if (et == VT_VARIANT) vb_vset((vbvar *)e, vb_ra_get_value(r));
        else if (kind == VBA_OBJ) { if (!rn_get8(r)) get_objref(r); }
        else if (et == VT_DECIMAL) vb_vset((vbvar *)e, get_scalar(r, VT_DECIMAL));
        else { vbvar x = get_scalar(r, et); memcpy(e, &x.u, (size_t)esz); }
    }
    v.vt = (vb_u16)(VT_ARRAY | et); v.u.a = a;
    return v;
}
/* an object reference of the Automation Manager: (flag 0) GUID, protocol sequence, computer */
static uint8_t last_ref[16]; static char last_ref_host[256];
static int get_objref(rn_rd *r)
{
    const uint8_t *g = rn_getp(r, 16);
    uint32_t n = rn_get32(r); rn_getp(r, n);
    uint32_t m = rn_get32(r); const uint8_t *h = rn_getp(r, m);
    if (g) memcpy(last_ref, g, 16);
    if (h && m) snprintf(last_ref_host, sizeof last_ref_host, "%.*s", (int)m, (const char *)h);
    return !r->bad;
}
vbvar vb_ra_get_value(rn_rd *r)
{
    unsigned vt = rn_get16(r);
    if (r->bad) return vb_v_empty();
    if (vt & VT_ARRAY) return get_array(r, vt & ~0x4000u);
    unsigned base = vt & 0xFFF;
    if ((vt & 0x4000) && base == VT_VARIANT) return vb_ra_get_value(r);
    switch (base) {
    case VT_EMPTY: return vb_v_empty();
    case VT_NULL: return vb_v_null();
    case VT_BSTR: { vbvar v = vb_v_empty(); v.vt = VT_BSTR; v.u.s = get_bstr(r, 0); return v; }
    case VT_DISPATCH: case 13: {
        /* an object the server gives: VB6's client connects to it without authentication, which the Automation
           Manager of Windows refuses, so the program gets Nothing (oracle: error 91 when it is used) */
        extern vbobj (*vb_ra_ref_hook)(const uint8_t id[16], const char *host);
        if (rn_get8(r) || !get_objref(r)) return vb_v_obj(0);
        vbobj o = vb_ra_ref_hook ? vb_ra_ref_hook(last_ref, last_ref_host) : 0;
        return vb_v_obj(o);
    }
    }
    return get_scalar(r, base);
}
vbobj (*vb_ra_ref_hook)(const uint8_t id[16], const char *host);

/* ================================================================ sessions and objects */
static const uint8_t RA_IID[16] = { 0xc0, 0xeb, 0x4f, 0xfa, 0x91, 0x45, 0xce, 0x11, 0x95, 0xe5, 0x00, 0xaa, 0x00, 0x51, 0xe5, 0x10 };
static const uint8_t IID_DISP[16] = { 0x00, 0x04, 0x02, 0x00, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46 };
typedef struct rasess { int refs; rn_conn c; char host[256]; int port, level; } rasess;
static uint8_t client_id[16]; static int have_client;
static rasess **sessions; static int nsessions;

typedef struct raobj { vbobjh h; rasess *s; uint8_t id[16]; uint8_t ctx[20]; } raobj;
static vbvar ra_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static void ra_clear(vbobj o);
static const vb_class ra_class = { "Object", sizeof(raobj), 0, 0, ra_clear, 0, 0, 0, 0, 0, 0, ra_member };
int vb_is_ra(vbobj o) { o = vb_oid(o); return o && o->cls == &ra_class; }

static void sess_drop(rasess *s)
{
    if (--s->refs > 0) return;
    rn_close(&s->c);
    for (int i = 0; i < nsessions; i++) if (sessions[i] == s) { sessions[i] = sessions[--nsessions]; break; }
    free(s);
}
/* the request header of the tunnel: the client's id and the object's */
static void hdr2(rn_buf *b, const uint8_t id[16]) { rn_put(b, client_id, 16); rn_put(b, id, 16); }
/* a call of a method of an interface of the object (opnum 3): payload in, payload out */
static int tunnel(raobj *o, unsigned method, const uint8_t *pay, size_t n, rn_buf *out, uint32_t *hr)
{
    rn_buf b = { 0 }, res = { 0 };
    hdr2(&b, o->id); rn_put(&b, IID_DISP, 16); rn_put32(&b, method); rn_put32(&b, 0x40000000u);
    rn_put32(&b, (uint32_t)n); rn_put32(&b, (uint32_t)n); rn_put(&b, pay, n);
    int ok = rn_call(&o->s->c, 0, 3, 0, b.p, b.n, &res, hr);
    rn_free(&b);
    if (!ok) { rn_free(&res); return 0; }
    rn_rd r = { res.p, res.n, 0, 0 };
    uint32_t sz = rn_get32(&r); uint32_t ptr = rn_get32(&r);
    if (ptr) { rn_get32(&r); rn_get32(&r); sz = rn_get32(&r); }
    const uint8_t *p = rn_getp(&r, sz);
    if (p) rn_put(out, p, sz);
    *hr = res.n >= 4 ? (uint32_t)(res.p[res.n - 4] | res.p[res.n - 3] << 8 | (uint32_t)res.p[res.n - 2] << 16 | (uint32_t)res.p[res.n - 1] << 24) : RN_CALL_FAILED;
    rn_free(&res);
    return p != 0 && *hr == 0;
}

static rasess *sess_get(const char *host, int port, int level, uint32_t *hr)
{
    for (int i = 0; i < nsessions; i++)
        if (!strcasecmp(sessions[i]->host, host) && sessions[i]->port == port && sessions[i]->level == level) {
            sessions[i]->refs++; return sessions[i];
        }
    rasess *s = (rasess *)calloc(1, sizeof *s);
    if (!s) { *hr = 0x8007000Eu; return 0; }
    snprintf(s->host, sizeof s->host, "%s", host); s->port = port; s->level = level;
    rn_cred cred;
    rn_cred_load(&cred, host);
    if (level >= 2 && !cred.ok) {
        static int told;
        if (!told++) fprintf(stderr, "linbasic: no credentials for %s (Remote Automation / DCOM): see the README, "
                                     "\"Credentials on Linux\"\n", host);
    }
    int ok = rn_connect(&s->c, host, port, hr) && rn_bind(&s->c, RA_IID, 4, 0, level, &cred, hr);
    rn_cred_clear(&cred);
    if (!ok) { rn_close(&s->c); free(s); return 0; }
    void *ns = realloc(sessions, sizeof *sessions * (size_t)(nsessions + 1));
    if (!ns) { rn_close(&s->c); free(s); *hr = 0x8007000Eu; return 0; }
    sessions = (rasess **)ns; sessions[nsessions++] = s;
    s->refs = 1;
    return s;
}

/* CreateObject of a class the registry file registers for Remote Automation */
vbobj vb_ra_create(const vb_remote_info *ri)
{
    if (strcasecmp(ri->protseq, "ncacn_ip_tcp")) { TR("protocol %s: not supported", ri->protseq); raise_hr(RN_PROTSEQ_NOT_SUPPORTED); return 0; }
    if (!ri->host[0]) { raise_hr(RN_SERVER_UNAVAILABLE); return 0; }
    char host[256]; snprintf(host, sizeof host, "%s", ri->host);
    int port = 0;
    char *br = strchr(host, '[');                /* "host[port]": the endpoint given (no endpoint mapper) */
    if (br) { port = atoi(br + 1); *br = 0; }
    int level = ri->level <= 0 ? 2 : ri->level; /* (0: Default = Connect, as Windows) */
    if (level > 6) level = 6;
    uint32_t hr = 0;
    if (!have_client) { rn_random(client_id, 16); have_client = 1; }
    if (!port && !rn_epmap(host, RA_IID, 4, 0, &port, &hr)) { raise_hr(hr); return 0; }
    rasess *s = sess_get(host, port, level, &hr);
    if (!s) { raise_hr(hr); return 0; }
    raobj *o = (raobj *)vb_onew(&ra_class);
    if (!o) { sess_drop(s); vb_raise(7); return 0; }
    o->s = s;
    rn_random(o->id, 16);
    rn_buf b = { 0 }, res = { 0 };
    hdr2(&b, o->id); rn_put(&b, ri->clsid, 16); rn_put32(&b, 0x40000000u);
    int ok = rn_call(&s->c, 0, 0, 0, b.p, b.n, &res, &hr);
    rn_free(&b);
    if (ok) {
        if (res.n >= 24) {
            memcpy(o->ctx, res.p, 20);
            hr = (uint32_t)(res.p[20] | res.p[21] << 8 | (uint32_t)res.p[22] << 16 | (uint32_t)res.p[23] << 24);
        } else hr = RN_PROTOCOL_ERROR;
    }
    rn_free(&res);
    if (!ok || hr) { TR("create %s: %#x", ri->clsid_s, hr); memset(o->ctx, 0, 20); raise_hr(hr); return 0; }
    /* QueryInterface(IDispatch), then the handshake (method 7) as VB6's client does */
    hdr2(&b, o->id); rn_put(&b, IID_DISP, 16);
    ok = rn_call(&s->c, 0, 2, 0, b.p, b.n, &res, &hr);
    if (ok) hr = res.n >= 4 ? (uint32_t)(res.p[0] | res.p[1] << 8 | (uint32_t)res.p[2] << 16 | (uint32_t)res.p[3] << 24) : RN_PROTOCOL_ERROR;
    rn_free(&b); rn_free(&res);
    if (!ok || hr) { raise_hr(hr ? hr : RN_CALL_FAILED); return 0; }
    uint8_t hs[16] = { 0x77 };
    rn_buf out = { 0 };
    tunnel(o, 7, hs, 16, &out, &hr);
    rn_free(&out);
    TR("object of %s on %s:%d (level %d)", ri->clsid_s, host, port, level);
    return &o->h;
}
/* an object reference in a result: connect to it as VB6's client does - without authentication (opnum 0 with the
   flag 0x80000000 and the object's id); the Automation Manager of Windows refuses it (fault 5): Nothing */
static rasess *cur_sess;
static vbobj ra_connect_ref(const uint8_t id[16], const char *host)
{
    if (!cur_sess) return 0;
    uint8_t ip[4];
    const char *h = host && *host && rn_resolve4(host, ip) ? host : cur_sess->host;
    int port = 0;
    uint32_t hr = 0;
    if (!strcasecmp(h, cur_sess->host)) port = cur_sess->port;
    else if (!rn_epmap(h, RA_IID, 4, 0, &port, &hr)) return 0;
    rasess *s = sess_get(h, port, 1, &hr);
    if (!s) return 0;
    raobj *o = (raobj *)vb_onew(&ra_class);
    if (!o) { sess_drop(s); return 0; }
    o->s = s; memcpy(o->id, id, 16);
    rn_buf b = { 0 }, res = { 0 };
    static const uint8_t z[16];
    hdr2(&b, o->id); rn_put(&b, z, 16); rn_put32(&b, 0x80000000u);
    int ok = rn_call(&s->c, 0, 0, 0, b.p, b.n, &res, &hr);
    rn_free(&b);
    if (ok && res.n >= 24) {
        memcpy(o->ctx, res.p, 20);
        hr = (uint32_t)(res.p[20] | res.p[21] << 8 | (uint32_t)res.p[22] << 16 | (uint32_t)res.p[23] << 24);
    } else if (ok) hr = RN_PROTOCOL_ERROR;
    rn_free(&res);
    if (!ok || hr) { TR("object reference: %#x (Nothing)", hr); memset(o->ctx, 0, 20); return 0; }
    hdr2(&b, o->id); rn_put(&b, IID_DISP, 16);
    rn_call(&s->c, 0, 2, 0, b.p, b.n, &res, &hr);
    rn_free(&b); rn_free(&res);
    return &o->h;
}
static void ra_clear(vbobj ob)
{
    raobj *o = (raobj *)ob;
    if (!o->s) return;
    static const uint8_t z[20];
    if (memcmp(o->ctx, z, 20) && o->s->c.fd >= 0) {     /* release (opnum 4): the client's id, the context handle */
        rn_buf b = { 0 }, res = { 0 };
        uint32_t hr;
        rn_put(&b, client_id, 16); rn_put(&b, o->ctx, 20);
        rn_call(&o->s->c, 0, 4, 0, b.p, b.n, &res, &hr);
        rn_free(&b); rn_free(&res);
    }
    sess_drop(o->s);
    o->s = 0;
}

/* ================================================================ the members (IDispatch through the tunnel) */
extern vb_u32 vb_late_refmask, vb_late_varmask;  /* object.c: which arguments are variables (ByRef), Variants */
static int ids_of(raobj *o, const char *const *names, int n, vb_i32 *ids, uint32_t *hr)
{
    rn_buf p = { 0 }, nm = { 0 }, out = { 0 };
    rn_put32(&p, 1); rn_zero(&p, 16); rn_put32(&p, 0x409); rn_put32(&p, (uint32_t)n);
    for (int i = 0; i < n; i++) {
        rn_buf u = { 0 }; rn_utf16(&u, names[i], 0); rn_put16(&u, 0);
        rn_put32(&nm, (uint32_t)u.n); rn_put(&nm, u.p, u.n);
        rn_free(&u);
    }
    rn_put32(&p, (uint32_t)(nm.n - 4u * (size_t)n));
    rn_put(&p, nm.p, nm.n);
    rn_free(&nm);
    int ok = tunnel(o, 5, p.p, p.n, &out, hr);
    rn_free(&p);
    if (!ok && *hr != 0) { rn_free(&out); return 0; }
    rn_rd r = { out.p, out.n, 0, 0 };
    uint32_t h = rn_get32(&r);
    for (int i = 0; i < n; i++) ids[i] = (vb_i32)rn_get32(&r);
    rn_free(&out);
    *hr = h;
    return !r.bad && !h;
}
static vbvar ra_invoke(raobj *o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn, const char *const *names)
{
    vb_u32 refs = vb_late_refmask, vars = vb_late_varmask;
    vb_late_refmask = vb_late_varmask = 0;
    if (!o->s || o->s->c.fd < 0) { vb_raise(462); return vb_v_empty(); }
    uint32_t hr = 0;
    vb_i32 ids[34];
    if (nn > 32) nn = 32;
    if (*name || nn) {                          /* the DISPIDs: the member, then the named arguments (last first) */
        const char *nl[33]; nl[0] = *name ? name : "";
        for (vb_i32 j = 0; j < nn; j++) nl[1 + j] = names[nn - 1 - j];
        if (!ids_of(o, nl, 1 + nn, ids, &hr)) {
            if (vb_errpend) return vb_v_empty();
            vb_ra_raise_disp(hr ? hr : RN_CALL_FAILED, 0);
            return vb_v_empty();
        }
        if (!*name) ids[0] = 0;
    } else ids[0] = 0;                          /* the default member: DISPID_VALUE, no GetIDsOfNames (as VB6) */
    unsigned flags = kind == VBM_LET ? 4 : kind == VBM_SET ? 8 : kind == VBM_METHOD ? 1 : 3;
    int want_res = flags == 3;
    int put = flags == 4 || flags == 8;
    vb_i32 named = put ? 1 : nn;
    vb_i32 m = vb_mark();
    rn_buf p = { 0 };
    rn_put32(&p, 1); rn_put32(&p, (uint32_t)ids[0]); rn_put32(&p, 0x409);
    rn_put32(&p, (uint32_t)argc); rn_put32(&p, (uint32_t)named);
    rn_put16(&p, flags); rn_put16(&p, want_res ? 0x0e : 0x0c);
    rn_zero(&p, 16);
    char sent_ref[64] = { 0 };
    for (vb_i32 k = 0; k < argc && !vb_errpend; k++) {   /* rgvarg: the last argument first */
        vb_i32 i = argc - 1 - k;
        int isval = put && i == argc - 1;
        int ref = !isval && i < 32 && ((refs >> i) & 1);
        int var = ref && ((vars >> i) & 1);
        size_t at = p.n;
        if (!vb_ra_put_arg(&p, argv[i], ref, var)) break;
        if (k < 64) sent_ref[k] = (p.n - at >= 2) && (p.p[at + 1] & 0x40) ? 1 : 0;
    }
    if (vb_errpend) { rn_free(&p); vb_release(m); return vb_v_empty(); }
    if (put) rn_put32(&p, (uint32_t)-3);         /* DISPID_PROPERTYPUT */
    else for (vb_i32 j = 0; j < nn; j++) rn_put32(&p, (uint32_t)ids[1 + j]);
    if (want_res) rn_put16(&p, VT_EMPTY);
    rn_zero(&p, 32);                            /* the EXCEPINFO */
    for (int j = 0; j < 3; j++) { rn_put32(&p, 0); rn_put8(&p, 1); }
    rn_put32(&p, 0);                            /* puArgErr */
    rn_buf out = { 0 };
    int ok = tunnel(o, 6, p.p, p.n, &out, &hr);
    rn_free(&p);
    if (!ok && (out.n < 4)) { rn_free(&out); vb_release(m); raise_hr(hr ? hr : RN_CALL_FAILED); return vb_v_empty(); }
    rn_rd r = { out.p, out.n, 0, 0 };
    uint32_t ih = rn_get32(&r);
    vbvar res = vb_v_empty();
    vbvar back[64]; int nback = 0;
    cur_sess = o->s;
    for (vb_i32 k = 0; k < argc && k < 64 && !r.bad; k++)
        if (sent_ref[k]) { back[nback++] = vb_ra_get_value(&r); }
    if (want_res && !r.bad) res = vb_ra_get_value(&r);
    cur_sess = 0;
    raexc ei; memset(&ei, 0, sizeof ei);
    ei.wcode = rn_get16(&r); rn_get16(&r);
    rn_get32(&r); rn_get32(&r); rn_get32(&r);
    ei.ctx = rn_get32(&r); rn_get32(&r); rn_get32(&r);
    ei.scode = rn_get32(&r);
    int nul;
    ei.src = get_bstr(&r, &nul); ei.has_src = !nul && !r.bad;
    ei.desc = get_bstr(&r, &nul); ei.has_desc = !nul && !r.bad;
    ei.hfile = get_bstr(&r, &nul); ei.has_hfile = !nul && !r.bad;
    if (r.bad) { rn_free(&out); vb_release(m); vb_raise(440); return vb_v_empty(); }
    /* ByRef: what the server left in each argument a variable gave goes back (the caller copies it into it) */
    int bi = 0;
    for (vb_i32 k = 0; k < argc && k < 64; k++)
        if (sent_ref[k] && bi < nback) { vb_vset(&argv[argc - 1 - k], back[bi]); bi++; }
    rn_free(&out);
    if (ih) { vb_ra_raise_disp(ih, ih == 0x80020009u ? &ei : 0); vb_release(m); return vb_v_empty(); }
    vbvar keep; memset(&keep, 0, sizeof keep);
    vb_vset(&keep, res);                        /* (an owned copy across the release of the temporaries) */
    vb_release(m);
    vbvar ret = vb_vtmp(keep);
    vb_vfree(&keep);
    return ret;
}
static vbvar ra_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    return ra_invoke((raobj *)o, name, kind, argc, argv, 0, 0);
}
vbvar vb_ra_named(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn, const char *const *names)
{
    if (kind == VBM_LET || kind == VBM_SET || nn > argc || nn < 1) { vb_raise(446); return vb_v_empty(); }
    return ra_invoke((raobj *)vb_oid(o), name, kind, argc, argv, nn, names);
}
extern vbvar (*vb_remote_named)(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn,
                                const char *const *names, int *done);
vbvar vb_dcom_named(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn, const char *const *names, int *done);
static vbvar remote_named(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn,
                          const char *const *names, int *done)
{
    if (vb_is_ra(o)) { *done = 1; return vb_ra_named(o, name, kind, argc, argv, nn, names); }
    return vb_dcom_named(o, name, kind, argc, argv, nn, names, done);
}
void vb_dcom_init(void);
void vb_ra_init(void)
{
    static int done;
    if (done++) return;
    vb_late_keepcase(ra_member);
    vb_ra_ref_hook = ra_connect_ref;
    vb_remote_named = remote_named;
    vb_dcom_init();
}

/* CreateObject: Remote Automation / DCOM by the registry file, or (class, "SERVER") by DCOM */
vbobj vb_dcom_create(const uint8_t clsid[16], const char *host);
int vb_remote_off;                              /* (the Automation Manager: its own objects are never remote) */
vbobj vb_remote_create(const char *progid, vbvar server, int *found)
{
    *found = 0;
    if (vb_remote_off) return 0;
    if (server.vt == VT_BSTR && server.u.s.len) {
        uint8_t clsid[16];
        if (!vb_remote_clsid(progid, clsid)) return 0;      /* (not registered here: COM's way, else 429) */
        vb_ra_init();
        *found = 1;
        char *h = vb_stoutf8(server.u.s);
        return vb_dcom_create(clsid, h);
    }
    vb_remote_info ri;
    if (!vb_remote_lookup(progid, &ri)) return 0;
    vb_ra_init();
    *found = 1;
    TR("%s: %s %s", progid, ri.kind == 1 ? "Remote Automation on" : "DCOM on", ri.host);
    if (ri.kind == 1) return vb_ra_create(&ri);
    return vb_dcom_create(ri.clsid, ri.host);
}
#else
void vb_ra_init(void) { }
#endif
