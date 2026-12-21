/* component.c - the ActiveX components (ActiveX DLL / EXE projects) compiled into a program:
 * each registers its public classes; CreateObject("Proj.Class") and New Proj.Class find them here.
 * The component's Sub Main runs once, before its first object is made (as in VB6).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

typedef struct comp {
    char *name;                         /* the project name, lower case */
    const vb_progclass *classes;
    vb_i32 n;
    void (*init)(void);
    int started;
    vbobj *globals;                     /* GlobalMultiUse: the one instance of each class */
} comp;
static comp *comps;
static int ncomps;

void vb_register_component(const char *proj, const vb_progclass *classes, vb_i32 n, void (*init)(void))
{
    comps = realloc(comps, (size_t)(ncomps + 1) * sizeof *comps);
    comp *c = &comps[ncomps++];
    size_t k = strlen(proj);
    c->name = malloc(k + 1);
    for (size_t i = 0; i <= k; i++) c->name[i] = (char)tolower((unsigned char)proj[i]);
    c->classes = classes; c->n = n; c->init = init; c->started = 0;
    c->globals = calloc((size_t)(n ? n : 1), sizeof(vbobj));
}

/* "proj.class" (lower case) -> the component and the index of the class; a bare "class" too */
static int find0(const char *low, comp **out)
{
    const char *dot = strchr(low, '.');
    for (int i = 0; i < ncomps; i++) {
        comp *c = &comps[i];
        size_t pl = strlen(c->name);
        const char *cls = low;
        if (dot) {
            if ((size_t)(dot - low) != pl || strncmp(low, c->name, pl)) continue;
            cls = dot + 1;
        }
        for (int j = 0; j < c->n; j++)
            if (!strcmp(c->classes[j].name, cls)) { *out = c; return j; }
    }
    return -1;
}

/* ---------------------------------------------------------------- plug-ins (Linux; probe.c)
 * An ActiveX DLL / control project built with lbvc --plugin: <Project>.so in a folder of components. A class
 * "proj.class" that no component of the program has: the first <proj>.so of the folders is loaded (once) and its
 * lb_plugin_register registers its components as the program registers its own; then the class is looked for
 * again. The program is built for plug-ins (lbvc --plugin-host, [LinBASIC] PluginHost=1): its runtime exported. */
#ifndef _WIN32
#include <dlfcn.h>
#include <unistd.h>
#include "vbos.h"
static struct { char *proj; char *path; } *plugs;  /* the projects asked for: path 0 when none was found */
static int nplugs;
static const char *plugin_path(const char *proj, int load)
{
    for (int i = 0; i < nplugs; i++) if (!strcmp(plugs[i].proj, proj)) return plugs[i].path;
    char *found = 0;
    int nf = vb_probe_count();
    for (int i = 0; i < nf && !found; i++) {
        char p[8192];
        snprintf(p, sizeof p, "%s/%s.so", vb_probe_folder(i), proj);
        vbos_ci_path(p);
        if (access(p, R_OK) == 0) found = strdup(p);
    }
    if (!load) return found;                    /* (Find: not remembered, not loaded) */
    void *np = realloc(plugs, sizeof *plugs * (size_t)(nplugs + 1));
    if (!np) { free(found); return 0; }
    plugs = np;
    plugs[nplugs].proj = strdup(proj); plugs[nplugs].path = found; nplugs++;
    if (!found) { vb_probe_trace("no plug-in %s.so in the folders", proj); return 0; }
    void *h = dlopen(found, RTLD_NOW | RTLD_LOCAL);
    if (!h) { vb_probe_trace("cannot load %s: %s", found, dlerror()); return 0; }
    void (*reg)(void) = 0;
    void *f = dlsym(h, "lb_plugin_register");
    memcpy(&reg, &f, sizeof f);
    if (!reg) { vb_probe_trace("%s: not a plug-in of LinBASIC Studio (no lb_plugin_register)", found); return 0; }
    vb_probe_trace("loaded plug-in %s", found);
    reg();
    return found;
}
#endif
const char *vb_probe_plugin_find(const char *progid)
{
#ifndef _WIN32
    char all[256], low[256]; int k = 0;
    for (; progid[k] && k < 255; k++) all[k] = (char)tolower((unsigned char)progid[k]);
    all[k] = 0;
    char *dot = strchr(all, '.');
    if (!dot) return 0;
    memcpy(low, all, (size_t)(dot - all)); low[dot - all] = 0;
    comp *c;
    for (int i = 0; i < nplugs; i++) if (!strcmp(plugs[i].proj, low) && plugs[i].path) return plugs[i].path;
    if (find0(all, &c) >= 0) return 0;         /* compiled into the program */
    static char *last;
    free(last); last = (char *)plugin_path(low, 0);
    return last;
#else
    (void)progid;
    return 0;
#endif
}
/* a plug-in of the project of "proj.class" not loaded yet: load it (the user controls of the forms runtime, uctl.inc);
   1 if one was loaded now */
int vb_probe_plugin_load(const char *progid)
{
#ifndef _WIN32
    char proj[256]; int k = 0;
    for (; progid && progid[k] && progid[k] != '.' && k < 255; k++) proj[k] = (char)tolower((unsigned char)progid[k]);
    proj[k] = 0;
    if (!progid || progid[k] != '.') return 0;
    for (int i = 0; i < nplugs; i++) if (!strcmp(plugs[i].proj, proj)) return 0;
    return plugin_path(proj, 1) != 0;
#else
    (void)progid;
    return 0;
#endif
}
static int find(const char *low, comp **out)
{
    int j = find0(low, out);
#ifndef _WIN32
    const char *dot = strchr(low, '.');
    if (j < 0 && dot && dot - low < 250) {
        char proj[256];
        memcpy(proj, low, (size_t)(dot - low)); proj[dot - low] = 0;
        int had = 0;
        for (int i = 0; i < nplugs; i++) if (!strcmp(plugs[i].proj, proj)) had = 1;
        if (!had && plugin_path(proj, 1)) j = find0(low, out);
    }
#endif
    return j;
}
static void start(comp *c)
{
    if (c->started) return;
    c->started = 1;
    if (c->init) c->init();                     /* Sub Main of the component */
}

/* CreateObject: a creatable class of a component, or 0 if no component has the name */
vbobj vb_component_create(const char *low, int *found)
{
    comp *c; int j = find(low, &c);
    *found = j >= 0;
    if (j < 0) return 0;
    if (!(c->classes[j].flags & VBC_CREATABLE)) { vb_raise(429); return 0; }
    if (!(c->classes[j].flags & VBC_SINGLE)) start(c);   /* SingleUse: a copy of the server of its own */
    if (vb_errpend) return 0;
    int attr = (c->classes[j].flags >> VBC_MTSSHIFT) & 7;
    if (attr) return vb_mts_new2(c->classes[j].cls, attr, low);   /* a configured class of COM+ (mts.c, Phase 40) */
    return vb_onew(c->classes[j].cls);
}
int vb_component_has(const char *low) { comp *c; return find(low, &c) >= 0; }
/* Phase 54 (mts.c: the object pools of a COM+ application): the class of "proj.class", 0 if none */
const vb_class *vb_component_cls(const char *low, int *attr)
{
    comp *c; int j = find(low, &c);
    if (j < 0) return 0;
    if (attr) *attr = (c->classes[j].flags >> VBC_MTSSHIFT) & 7;
    return c->classes[j].cls;
}
/* Dim x As New Proj.Class: made on first use (as vb_oauto), in a context of COM+ for a configured class */
vbobj vb_oauto_comp(vbobj *v, const char *progid)
{
    if (*v) return *v;
    char low[256]; int k = 0;
    for (; progid[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)progid[k]);
    low[k] = 0;
    comp *c; int j = find(low, &c);
    if (j < 0) { vb_raise(429); return 0; }
    if (!(c->classes[j].flags & VBC_SINGLE)) start(c);
    if (vb_errpend) return 0;
    int attr = (c->classes[j].flags >> VBC_MTSSHIFT) & 7;
    if (!attr) return vb_oauto(v, c->classes[j].cls);
    vbobj o = vb_mts_new2(c->classes[j].cls, attr, low);
    if (o) vb_oset(v, o);
    return *v;
}
/* an appobject of a type library the runtime has itself (AppServer of COM+: GetObjectContext): one object */
vbobj vb_own_appobject(const vb_class *cls)
{
    static struct { const vb_class *c; vbobj o; } t[8];
    static int n;
    for (int i = 0; i < n; i++) if (t[i].c == cls) return t[i].o;
    vbobj o = vb_onew(cls);
    if (!o || vb_errpend) return 0;
    vb_oaddref(o);                              /* (its reference: it lives to the end) */
    if (n < 8) { t[n].c = cls; t[n].o = o; n++; }
    return o;
}
/* New Proj.Class in a program that uses the component */
vbobj vb_component_new(const char *progid)
{
    char low[256]; int k = 0;
    for (; progid[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)progid[k]);
    low[k] = 0;
    int found;
    vbobj o = vb_component_create(low, &found);
    if (!found && !vb_errpend) vb_raise(429);
    return o;
}
/* the members of a GlobalMultiUse class used without an object: its one instance */
vbobj vb_component_global(const char *progid)
{
    char low[256]; int k = 0;
    for (; progid[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)progid[k]);
    low[k] = 0;
    comp *c; int j = find(low, &c);
    if (j < 0) { vb_raise(429); return 0; }
    if (!c->globals[j]) {
        if (!(c->classes[j].flags & VBC_SINGLE)) start(c);
        if (vb_errpend) return 0;
        c->globals[j] = vb_onew(c->classes[j].cls);
        vb_oaddref(c->globals[j]);              /* its own reference: it lives to the end */
    }
    return c->globals[j];
}
/* the appobject of a referenced type library (TYPEFLAG_FAPPOBJECT: TLBINF32's TLI.TLIApplication): its members used
   without an object (TypeLibInfoFromFile, TLI.TypeLibInfoFromFile) - one object, made by CreateObject on first use */
vbobj vb_appobject(const char *progid)
{
    static struct { char *id; vbobj o; } t[16];
    static int n;
    for (int i = 0; i < n; i++) if (!strcmp(t[i].id, progid)) return t[i].o;
    vb_i32 m = vb_mark();
    vbobj o = vb_createobject(vb_sfromutf8(progid), vb_v_missing());
    if (o && !vb_errpend) vb_oaddref(o);        /* (a temporary reference of the statement - New of the runtime's
                                                   own, TLI of tli.c: freed at vb_release - the table keeps one) */
    vb_release(m);
    if (!o || vb_errpend) return 0;
    if (n < 16) { t[n].id = strdup(progid); t[n].o = o; n++; }   /* (its reference: it lives to the end) */
    return o;
}
/* Dim x As New Proj.Class: the class, made on first use */
const vb_class *vb_component_class(const char *progid)
{
    char low[256]; int k = 0;
    for (; progid[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)progid[k]);
    low[k] = 0;
    comp *c; int j = find(low, &c);
    if (j < 0) { vb_raise(429); return 0; }
    if (!(c->classes[j].flags & VBC_SINGLE)) start(c);
    return vb_errpend ? 0 : c->classes[j].cls;
}

/* ---------------------------------------------------------------- the copies of an ActiveX EXE
 * A SingleUse object that a client makes starts a copy of the server: the module variables of the
 * server are swapped with a buffer of its own while its code runs. The objects made inside a copy
 * belong to it (o->ext, 0 for the first copy); the first copy is that of the MultiUse objects. */
/* VB6 (oracle c_single): every running copy of the server registers its classes; the class of a
 * SingleUse object serves one object in each copy, so a client's request goes to the first copy
 * whose class has served none yet, and a new copy starts only when every copy has served one.
 * MultiUse objects come from the first copy. A copy's Sub Main runs when it starts. */
typedef struct ctxcopy { void *buf; int started; const vb_class **used; int nused; } ctxcopy;
typedef struct ctxlist { ctxcopy *v; int n; } ctxlist;

static ctxlist *copies(vb_ctxdef *d)
{
    if (!d->priv) {
        ctxlist *l = calloc(1, sizeof *l);
        l->v = calloc(1, sizeof *l->v);         /* the first copy: the globals in place (buf 0) */
        l->n = 1;
        d->priv = l;
    }
    return (ctxlist *)d->priv;
}
static void ctx_switch(vb_ctxdef *d, void *to)
{
    if (d->cur == to) return;
    if (d->cur) d->swap(d->cur);                /* the first copy's globals back in place */
    if (to) d->swap(to);                        /* then those of the other copy */
    d->cur = to;
}
static int used_in(ctxcopy *c, const vb_class *cls)
{
    for (int i = 0; i < c->nused; i++) if (c->used[i] == cls) return 1;
    return 0;
}
void *vb_ctx_begin(vbobj o, vb_ctxdef *d, int single)
{
    void *prev = d->cur;
    if (d->depth > 0) {                         /* New inside the server: the object is of the same copy */
        o->ext = d->cur;
        d->depth++;
        return prev;
    }
    ctxlist *l = copies(d);
    int k = 0;
    if (single) {
        while (k < l->n && used_in(&l->v[k], o->cls)) k++;
        if (k == l->n) {                        /* every copy served one: a new copy of the server */
            l->v = realloc(l->v, (size_t)(l->n + 1) * sizeof *l->v);
            memset(&l->v[l->n], 0, sizeof *l->v);
            l->v[l->n].buf = calloc(1, d->size() ? d->size() : 1);
            l->n++;
        }
        ctxcopy *c = &l->v[k];
        c->used = realloc(c->used, (size_t)(c->nused + 1) * sizeof *c->used);
        c->used[c->nused++] = o->cls;
    }
    ctxcopy *c = &l->v[k];
    o->ext = c->buf;
    ctx_switch(d, c->buf);
    d->depth++;
    if (!c->started) {                          /* the copy starts: its globals, then its Sub Main */
        c->started = 1;
        if (k > 0 && d->init) d->init();        /* (the first copy's were made when the program started) */
        if (d->main && !vb_errpend) d->main();
    }
    return prev;
}
/* an ActiveX EXE started by its user (Phase 21.6): the first copy starts now (its Sub Main) */
void vb_ctx_start0(vb_ctxdef *d)
{
    ctxlist *l = copies(d);
    if (l->v[0].started) return;
    l->v[0].started = 1;
    if (d->main) d->main();
}
/* the same without SingleUse classes: the component's Sub Main now (it runs once) */
void vb_component_start(const char *proj)
{
    char low[256]; int k = 0;
    for (; proj[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)proj[k]);
    low[k] = 0;
    for (int i = 0; i < ncomps; i++) if (!strcmp(comps[i].name, low)) { start(&comps[i]); return; }
}
/* Phase 56b: an ActiveX Document server that its container unloaded (VB6 in Internet Explorer, VB-TESTS/DEV-56/b t5):
   its next object runs Sub Main again; the one instances of its GlobalMultiUse classes go */
void vb_component_restart(const char *proj)
{
    char low[256]; int k = 0;
    for (; proj[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)proj[k]);
    low[k] = 0;
    for (int i = 0; i < ncomps; i++) {
        comp *c = &comps[i];
        if (strcmp(c->name, low)) continue;
        c->started = 0;
        for (int j = 0; j < c->n; j++) if (c->globals[j]) vb_ofree(&c->globals[j]);
    }
}
void *vb_ctx_enter(vbobj o, vb_ctxdef *d)
{
    void *prev = d->cur;
    o = vb_oid(o);
    ctx_switch(d, o ? o->ext : 0);
    d->depth++;
    return prev;
}
void vb_ctx_end(vb_ctxdef *d, void *prev)
{
    if (d->depth > 0) d->depth--;
    ctx_switch(d, prev);
}

/* AddressOf: a procedure stands for a number (it fits in a Long); SetTimer and the others call it back */
#define AO_BASE 0x7E000000
static vb_cbfn *aofns;
static int naofns;
#ifdef _WIN32
/* Windows: AddressOf gives a real procedure (__stdcall, nargs 32-bit arguments; winui.c makes its code, in the low
 * 2 GB on 64-bit Windows so that it fits in a Long), which RegisterClassEx, SetWindowLong, SetTimer, EnumWindows ...
 * of Windows call themselves (issue #10: a window procedure in a WNDCLASSEX) */
void *vb_win_thunk(vb_cbfn f, int nargs);
static struct { vb_cbfn f; vb_i32 addr; } *aoreal;
static int naoreal;
#endif
vb_i32 vb_addressof(vb_cbfn f)
{
    for (int i = 0; i < naofns; i++) if (aofns[i] == f) return AO_BASE + i;
    aofns = realloc(aofns, (size_t)(naofns + 1) * sizeof *aofns);
    aofns[naofns] = f;
    return AO_BASE + naofns++;
}
/* (Phase 37) a trampoline the program wrote at the number of AddressOf (wqweto's mdTlsThunks: "pop eax; pop ecx;
   push eax; jmp ecx" - the procedure then calls its first argument): the compiled procedure looks here (cgen
   tramp_prologue) and calls vb_tramp_call */
/* (mode 2: "mov eax, [esp+4]; mov eax, [eax]; jmp [eax + idx*4]" of pvPatchMethodTrampoline - the procedure calls the
   method idx of the vtable of its first argument, an object: vb_tramp_method) */
static unsigned char *aotramp;
static vb_i32 *aomidx;
static int naotramp;
#ifdef _WIN32
int vb_ao_ntramp = 1;                           /* (Windows: the real thunk is patched by the program itself - vb_ao_tramped looks at its bytes) */
#else
int vb_ao_ntramp;
#endif
void vb_ao_tramp_mode(vb_i32 num, int mode, vb_i32 midx)
{
    int i = num - AO_BASE;
    if (i < 0 || i >= naofns) return;
    if (i >= naotramp) {
        aotramp = realloc(aotramp, (size_t)naofns); memset(aotramp + naotramp, 0, (size_t)(naofns - naotramp));
        aomidx = realloc(aomidx, (size_t)naofns * sizeof *aomidx);
        memset(aomidx + naotramp, 0, (size_t)(naofns - naotramp) * sizeof *aomidx);
        naotramp = naofns;
    }
    if (mode && !aotramp[i]) vb_ao_ntramp++;
    if (mode) aotramp[i] = (unsigned char)mode;
    if (midx >= 0) aomidx[i] = midx;
}
void vb_ao_tramp_set(vb_i32 num) { vb_ao_tramp_mode(num, 1, -1); }
static vb_i32 ao_midx(vb_cbfn f)
{
    for (int i = 0; i < naotramp; i++) if (aofns[i] == f) return aomidx[i];
    return 0;
}
/* the method of the vtable a method trampoline calls: Collection's (_Collection: Item 7, Add 8, Count 9, Remove 10,
   _NewEnum 11, after IUnknown and IDispatch) - wqweto's pvCallCollectionItem / pvCallCollectionRemove; its HRESULT */
vb_i32 vb_tramp_method(vb_cbfn f, vbobj o, vb_i32 argc, vbvar **argv)
{
    vb_i32 idx = ao_midx(f);
    static const char *const coll[] = { "item", "add", "count", "remove", "_newenum" };
    if (!o) return (vb_i32)0x80004003;           /* E_POINTER */
    if (!vb_typeof(o, &vb_cls_collection) || idx < 7 || idx > 11) return (vb_i32)0x80004001;   /* E_NOTIMPL */
    vbvar args[8];
    int n = 0;
    if (idx == 7 || idx == 10) { if (argc < 1 || !argv[0]) return (vb_i32)0x80070057; args[n++] = *argv[0]; }
    else if (idx == 8) for (int k = 0; k < argc && k < 4; k++) { if (!argv[k]) break; args[n++] = *argv[k]; }
    vbvar r = vb_late_o(o, coll[idx - 7], idx == 9 || idx == 11 ? VBM_GET : VBM_METHOD | VBM_GET, n, args);
    if (vb_errpend) {
        vb_i32 e = vb_err_number_pending();
        vb_err_clear_pending();
        return (vb_i32)(0x800A0000u | (vb_u32)(e & 0xFFFF));
    }
    vb_i32 out = idx == 7 ? 1 : idx == 9 || idx == 11 ? 0 : -1;    /* (the argument the value goes to) */
    if (out >= 0 && out < argc && argv[out]) vb_vset(argv[out], r);
    return 0;
}
#if defined(_WIN32)
/* Windows: the procedure the trampoline calls is real code (32-bit: the thunk of the program, __stdcall) */
vb_i64 vb_tramp_call(vb_i32 pfn, int n, const vb_i64 *a, const char *kinds)
{
    (void)kinds;
#if defined(_WIN64)
    /* (64-bit: no x86 code runs - wqweto's mdTlsThunks done by dll.c with tlsown.inc, Phase 50) */
    extern vb_i64 vb_tramp_win64(vb_i32 pfn, int n, const vb_i64 *a, const char *kinds);
    return vb_tramp_win64(pfn, n, a, kinds);
#else
    int v[12] = { 0 };
    for (int i = 0; i < n && i < 12; i++) v[i] = (int)a[i];
    typedef int (__stdcall *F)(int, int, int, int, int, int, int, int, int, int, int, int);
    typedef int (__stdcall *F1)(int); typedef int (__stdcall *F2)(int, int); typedef int (__stdcall *F3)(int, int, int);
    typedef int (__stdcall *F4)(int, int, int, int); typedef int (__stdcall *F5)(int, int, int, int, int);
    typedef int (__stdcall *F6)(int, int, int, int, int, int); typedef int (__stdcall *F7)(int, int, int, int, int, int, int);
    typedef int (__stdcall *F8)(int, int, int, int, int, int, int, int); typedef int (__stdcall *F9)(int, int, int, int, int, int, int, int, int);
    void *f = (void *)(intptr_t)pfn;
    switch (n) {
    case 1: return ((F1)f)(v[0]);
    case 2: return ((F2)f)(v[0], v[1]);
    case 3: return ((F3)f)(v[0], v[1], v[2]);
    case 4: return ((F4)f)(v[0], v[1], v[2], v[3]);
    case 5: return ((F5)f)(v[0], v[1], v[2], v[3], v[4]);
    case 6: return ((F6)f)(v[0], v[1], v[2], v[3], v[4], v[5]);
    case 7: return ((F7)f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6]);
    case 8: return ((F8)f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
    case 9: return ((F9)f)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8]);
    }
    (void)(F)0;
    return 0;
#endif
}
#endif
int vb_ao_is_number(vb_i64 v) { return v >= AO_BASE && v < AO_BASE + naofns; }
int vb_ao_tramped(vb_cbfn f)
{
#ifdef _WIN32
    for (int i = 0; i < naoreal; i++) if (aoreal[i].f == f) {     /* (the real thunk: its first bytes) */
        static const unsigned char tr[5] = { 0x58, 0x59, 0x50, 0xFF, 0xE1 }, mt[8] = { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x00, 0xFF, 0xA0 };
        const unsigned char *t = (const unsigned char *)(intptr_t)aoreal[i].addr;
        if (!t) return 0;
        if (!memcmp(t, tr, 5)) return 1;
        if (!memcmp(t, mt, 8)) {
            vb_i32 off; memcpy(&off, t + 8, 4);
            vb_ao_tramp_mode(vb_addressof(f), 0, off / 4);
            return 2;
        }
        return 0;
    }
    return 0;
#else
    for (int i = 0; i < naotramp; i++) if (aofns[i] == f) return aotramp[i];
    return 0;
#endif
}

vb_i32 vb_addressof_n(vb_cbfn f, vb_i32 nargs)
{
#ifdef _WIN32
    for (int i = 0; i < naoreal; i++) if (aoreal[i].f == f) return aoreal[i].addr;
    void *t = vb_win_thunk(f, nargs);
    if (t) {
        aoreal = realloc(aoreal, (size_t)(naoreal + 1) * sizeof *aoreal);
        aoreal[naoreal].f = f; aoreal[naoreal].addr = (vb_i32)(intptr_t)t;
        return aoreal[naoreal++].addr;
    }
#else
    (void)nargs;
#endif
    return vb_addressof(f);
}
/* Linux: a procedure of the program with the C signature of its parameters (cgen x_addressof: NA_ - ByVal Long /
   Single / Double ..., a flat Type as its value), for a shared object of Linux that calls it itself (wqweto's VbYoga:
   YGNodeSetMeasureFunc of libyoga.so) - the number of AddressOf goes to such a library as this address (dll.c) */
static void **aonat;
static int naonat;
vb_i32 vb_addressof_nat(vb_cbfn f, vb_i32 nargs, void *native)
{
    vb_i32 h = vb_addressof_n(f, nargs);
#ifndef _WIN32
    vb_i32 k = h - AO_BASE;
    if (native && k >= 0 && k < naofns) {
        if (k >= naonat) {
            void **nn = realloc(aonat, (size_t)(k + 1) * sizeof *aonat);
            if (!nn) return h;
            for (int i = naonat; i <= k; i++) nn[i] = 0;
            aonat = nn; naonat = k + 1;
        }
        aonat[k] = native;
    }
#else
    (void)native;
#endif
    return h;
}
void *vb_callback_native(vb_i64 h)
{
    vb_i64 k = h - AO_BASE;
    return k >= 0 && k < naonat ? aonat[k] : 0;
}
vb_cbfn vb_callback_fn(vb_i64 h)
{
    if (h >= AO_BASE && h < (vb_i64)AO_BASE + naofns) return aofns[h - AO_BASE];
#ifdef _WIN32
    for (int i = 0; i < naoreal; i++) if (aoreal[i].addr == (vb_i32)h) return aoreal[i].f;
#endif
    return 0;
}
#if defined(_WIN32) && defined(__i386__)
/* 32-bit Windows: a procedure of machine code the program made itself (the thunk of Paul Caton / LaVolpe's ssc_Subclass
   that SetWindowLong GWL_WNDPROC gets): executable memory (Phase 20.17; winui.c) */
int lbw_native_proc(long long h);
#define native_proc(h) lbw_native_proc(h)
#endif
#ifndef _WIN32
/* Linux (Phase 20.19.3): the thunk of Paul Caton / LaVolpe in memory of VirtualAlloc, done by dll.c */
int vb_thunk_is(vb_i64 h);
vb_i32 vb_thunk_call(vb_i64 h, vb_i32 argc, vb_i32 *argv);
#endif
/* the address of a member of an object (wqweto's InitAddressOfMethod, Phase 36): a number that calls that member of
   that object with Long arguments - the object is not held (the MST's are not either) */
#define MO_BASE 0x7D000000
static struct { vbobj o; vb_thunk fn; vb_i32 stub; } *mos;
static int nmos;
/* 32-bit Windows (Phase 49: wqweto's PrintersCombo on Win7 - its InitSubclassingThunk, InitHookingThunk and
   InitFireOnceTimerThunk are the real x86 code, and they call that number: 0x7D000000, an access violation): the number
   is the address of code that calls the member as VB6's vtable does - HRESULT __stdcall (this, the nparams arguments
   [, the address of the Function's value]) - winui.c lbw_method_stub */
#if defined(_WIN32) && defined(__i386__)
void *lbw_method_stub(int slot, int code, int pop, void *fn);
static int __cdecl mo_native(int slot, int code, int *argv);
#endif
vb_i32 vb_addressof_method_n(vbobj o, vb_thunk fn, vb_i32 nparams, vb_i32 isfunc)
{
    for (int i = 0; i < nmos; i++)
        if (mos[i].o == o && mos[i].fn == fn) return mos[i].stub ? mos[i].stub : MO_BASE + i;
    void *n = realloc(mos, (size_t)(nmos + 1) * sizeof *mos);
    if (!n) return 0;
    mos = n;
    mos[nmos].o = o; mos[nmos].fn = fn; mos[nmos].stub = 0;
#if defined(_WIN32) && defined(__i386__)
    if (nparams >= 0 && nparams < 16)
        mos[nmos].stub = (vb_i32)(intptr_t)lbw_method_stub(nmos, nparams | (isfunc ? 0x100 : 0),
                                                           (1 + nparams + (isfunc ? 1 : 0)) * 4, (void *)mo_native);
#else
    (void)nparams; (void)isfunc;
#endif
    nmos++;
    return mos[nmos - 1].stub ? mos[nmos - 1].stub : MO_BASE + nmos - 1;
}
vb_i32 vb_addressof_method(vbobj o, vb_thunk fn) { return vb_addressof_method_n(o, fn, -1, 0); }
static int mo_slot(vb_i64 h)
{
    if (h >= MO_BASE && h < (vb_i64)MO_BASE + nmos && mos[h - MO_BASE].fn) return (int)(h - MO_BASE);
    for (int i = 0; i < nmos; i++) if (mos[i].stub && mos[i].stub == h) return i;
    return -1;
}
static int mo_is(vb_i64 h) { return mo_slot(h) >= 0; }
static vb_i32 mo_call(vb_i64 h, vb_i32 argc, vb_i32 *argv)
{
    h = MO_BASE + mo_slot(h);
    vbvar a[16];
    if (argc > 16) argc = 16;
    for (int i = 0; i < argc; i++) a[i] = vb_v_l(argv[i]);
    vb_i32 m = vb_mark();
    vbvar r = mos[h - MO_BASE].fn(mos[h - MO_BASE].o, argc, a);
    vb_i32 x = (r.vt == VT_I4 || r.vt == VT_I2 || r.vt == VT_BOOL || r.vt == VT_UI1) && !vb_errpend ? vb_v2l(r) : 0;
    vb_vfree(&r);
    vb_release(m);
    return x;
}
#if defined(_WIN32) && defined(__i386__)
static int __cdecl mo_native(int slot, int code, int *argv)
{
    int n = code & 0xFF;                        /* argv[0]: this (the object of the thunk's call) */
    vb_i32 r = mo_call(MO_BASE + slot, n, argv + 1);
    if ((code & 0x100) && argv[n + 1]) *(vb_i32 *)(intptr_t)argv[n + 1] = r;
    return 0;                                   /* S_OK */
}
#endif
int vb_callback_ok(vb_i64 h)
{
    if (vb_callback_fn(h)) return 1;
    if (mo_is(h)) return 1;
#if defined(_WIN32) && defined(__i386__)
    return native_proc(h);
#elif !defined(_WIN32)
    return vb_thunk_is(h);
#else
    return 0;
#endif
}
vb_i32 vb_callback(vb_i64 h, vb_i32 argc, vb_i32 *argv)
{
    vb_cbfn f = vb_callback_fn(h);
    if (f) return f(argc, argv);
    if (mo_is(h)) return mo_call(h, argc, argv);
#ifndef _WIN32
    if (vb_thunk_is(h)) return vb_thunk_call(h, argc, argv);
#endif
#if defined(_WIN32) && defined(__i386__)
    if (getenv("VBRT_TRACE")) fprintf(stderr, "callback %08x argc %d native %d\n", (unsigned)h, argc, native_proc(h));
    if (native_proc(h)) {                       /* __stdcall, argc 32-bit arguments */
        typedef int (__stdcall *P2)(int, int); typedef int (__stdcall *P3)(int, int, int);
        typedef int (__stdcall *P4)(int, int, int, int); typedef int (__stdcall *P5)(int, int, int, int, int);
        typedef int (__stdcall *P6)(int, int, int, int, int, int);
        void *q = (void *)(intptr_t)h;
        switch (argc) {
        case 2: return ((P2)q)(argv[0], argv[1]);
        case 3: return ((P3)q)(argv[0], argv[1], argv[2]);
        case 4: return ((P4)q)(argv[0], argv[1], argv[2], argv[3]);
        case 5: return ((P5)q)(argv[0], argv[1], argv[2], argv[3], argv[4]);
        case 6: return ((P6)q)(argv[0], argv[1], argv[2], argv[3], argv[4], argv[5]);
        }
    }
#endif
    return 0;
}
