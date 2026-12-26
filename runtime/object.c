/* object.c - objects of class modules: reference counting, Class_Initialize /
 * Class_Terminate, late binding (Object and Variant), and the VBA Collection.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include <strings.h>
#include <ctype.h>
#include <stdint.h>

extern vb_i32 vb_errpend;

/* ---------------------------------------------------------------- lifetime */
vbobj vb_onew_bare(const vb_class *c)
{
    vbobj o = (vbobj)calloc(1, (size_t)c->size);
    if (!o) { vb_raise(7); return 0; }
    o->cls = c; o->refs = 1;
    vb_otmp(o);                                 /* the expression's reference */
    if (c->init) c->init(o);
    return o;
}
/* a Persistable class: Class_InitProperties after Class_Initialize (New, CreateObject; not ReadProperty), an error
   there ends the program as one in an event (VB6, oracle DEV-24/ps1) */
static void persist_init(vbobj o)
{
    const vb_persist *p = o ? o->cls->persist : 0;
    if (!p || !p->initp || vb_errpend) return;
    vb_oaddref(o);
    p->initp(o, 0, 0);
    if (vb_errpend) vb_unhandled();
    vb_orelease(o);
}
/* (Phase 67 part 2) a COM server's class factory makes the object without it: VB6 fires Class_InitProperties of an
   object made by COM on its first call (or IPersistStreamInit::InitNew), not before IPersistStream::Load (com.c) */
int (*vb_ps_save_hook)(vbobj o, unsigned char **bytes, int *n);   /* (set by the forms runtime: propstream.inc) */
int (*vb_ps_into_hook)(vbobj o, const unsigned char *bytes, int n);
static char persist_deferred[128];
void vb_persist_defer(const char *cls) { snprintf(persist_deferred, sizeof persist_deferred, "%s", cls ? cls : ""); }
void vb_persist_init(vbobj o) { persist_init(o); }
vbobj vb_onew(const vb_class *c)
{
    vbobj o = vb_onew_bare(c);
    if (o && c->persist) {
        if (persist_deferred[0] && c->name && !strcasecmp(c->name, persist_deferred)) persist_deferred[0] = 0;
        else persist_init(o);
    }
    return o;
}
/* the Persistable classes of the program, by their CLSIDs (PropertyBag.ReadProperty makes their objects) */
static const vb_class **pers_cls;
static int npers;
void vb_persist_register(const vb_class *c)
{
    const vb_class **n = (const vb_class **)realloc((void *)pers_cls, sizeof *pers_cls * (size_t)(npers + 1));
    if (!n) return;
    pers_cls = n; pers_cls[npers++] = c;
}
const vb_class *vb_persist_find(const unsigned char *clsid)
{
    for (int i = 0; i < npers; i++)
        if (!memcmp(pers_cls[i]->persist->clsid, clsid, 16)) return pers_cls[i];
    return 0;
}

vbobj vb_oid(vbobj o) { return o && o->main ? o->main : o; }
vb_bool vb_ois(vbobj a, vbobj b)
{
    a = vb_oid(a); b = vb_oid(b);
    if (a == b) return -1;
    return a && b && vb_com_same(a, b) ? -1 : 0;
}

/* the default instance of a class with VB_PredeclaredId (a DataEnvironment): made when first used */
vbobj vb_odefault(vbobj *slot, const vb_class *cls)
{
    if (!*slot) {                               /* the slot has it before its Class_Initialize runs: the */
        vbobj o = (vbobj)calloc(1, (size_t)cls->size);   /* code there can name the default instance */
        if (!o) { vb_raise(7); return 0; }
        o->cls = cls; o->refs = 1;
        vb_otmp(o);
        vb_oset(slot, o);
        if (cls->init) cls->init(o);
        if (cls->persist) persist_init(o);
    }
    return *slot;
}

vbobj vb_oview(vbobj o, const vb_class *iface)
{
    o = vb_oid(o);
    if (!o || !iface || o->cls == iface) return o;
    for (vbobj v = o->views; v; v = v->views)
        if (v->cls == iface) return v;
    vbobj v = (vbobj)calloc(1, sizeof(vbobjh));
    if (!v) { vb_raise(7); return o; }
    v->cls = iface; v->main = o;
    v->views = o->views; o->views = v;
    return v;
}

void vb_oaddref(vbobj o) { o = vb_oid(o); if (o) o->refs++; }

static void dsm_forget(vbobj o);              /* the DataMembers of a data source class (below) */
void vb_orelease(vbobj o)
{
    o = vb_oid(o);
    if (!o || --o->refs > 0) return;
    /* last reference: Class_Terminate, then the fields. The object is kept alive while
     * Terminate runs (it may pass Me around); an error pending in the caller is put
     * aside so that Terminate runs normally, as in VB6. */
    o->refs = 1; o->state = 1;
    int mts = vb_mts_count ? vb_mts_release(o) : 0;   /* an object with a context of COM+ (mts.c): its end there */
    if (mts == 2) goto fields_gone;
    if (mts == 1) goto terminated;
    if (o->cls->term) {
        vb_i32 save = vb_errpend;
        vb_errpend = 0;
        o->cls->term(o);
        vb_errpend = save;
    }
terminated:
    if (o->cls->clear) o->cls->clear(o);
fields_gone:
    dsm_forget(o);
    while (o->sinks) { vb_sink *k = o->sinks; o->sinks = k->next; free(k); }
    while (o->views) { vbobj v = o->views; o->views = v->views; free(v); }
    if (vb_ec_nx) vb_ec_ext_drop(o);           /* (members a change added: Edit and Continue) */
    if (vb_ogone_hook) vb_ogone_hook(o);       /* (com.c: the interface ObjPtr gave out goes with it) */
    free(o);
}
void (*vb_ogone_hook)(vbobj o);

void vb_oset(vbobj *dst, vbobj src)
{
    vbobj old = *dst;
    vb_oaddref(src);
    *dst = src;
    vb_orelease(old);                           /* last: may run Class_Terminate */
}

void vb_ofree(vbobj *v) { vbobj old = *v; *v = 0; vb_orelease(old); }

vbobj vb_oauto(vbobj *v, const vb_class *c)
{
    /* As New: the variable has the object before its Class_Initialize runs, as in VB6 - code there that names the
       variable (SimplyVBUnit: Public TestContextManager As New TestContextManager, whose mDefault As New TestContext
       calls TestContextManager.BeginContext Me) gets this one, not a new one each time (error 28; oracle DEV-22/asnew) */
    if (!*v && c) {
        vbobj o = (vbobj)calloc(1, (size_t)c->size);
        if (!o) { vb_raise(7); return 0; }
        o->cls = c; o->refs = 1;
        vb_otmp(o);
        vb_oset(v, o);
        if (c->init) c->init(o);
    }
    return *v;
}

/* the same class: one pointer, or the copies of one exposed class in two units (a component's
 * interface that the program implements too) */
static int same_class(const vb_class *a, const vb_class *b)
{
    return a == b || (a && b && a->progid && b->progid && !strcmp(a->progid, b->progid));
}

vb_bool vb_implements(const vb_class *cls, const vb_class *iface)
{
    if (same_class(cls, iface)) return -1;
    if (cls->ifaces)
        for (const vb_class *const *p = cls->ifaces; *p; p++) if (same_class(*p, iface)) return -1;
    return 0;
}

/* Set x = o for x As c (c = 0: As Object keeps the reference as it is) */
vbobj (*vb_obj_inner)(vbobj o);                 /* a control of a user control: its object (forms runtime) */
const vb_ownif_ops *vb_ownif;                  /* DirectX 7 for VB: the objects with vtables (forms runtime) */

vbobj vb_ocast(vbobj o, const vb_class *c)
{
    if (!o || !c) return o;
    vbobj m = vb_oid(o);
    if (same_class(m->cls, c)) return m;
    if (m->cls == &vb_cls_mstaddr) return m;   /* (InitAddressOfMethod's object: as the class of its object, Phase 36) */
    if (vb_implements(m->cls, c)) return vb_oview(m, c);
    if (vb_obj_inner) { vbobj in = vb_obj_inner(m); if (in && vb_implements(in->cls, c)) return vb_ocast(in, c); }
    vb_raise(13);
    return 0;
}

/* Set x = y with x As ADODB.Connection (a class of a library the runtime has itself): an object of COM of that library
   (MDAC's Connection given by a VB6 program through an interface) is used as it is, late bound, as VB6 has it */
vbobj vb_ocast_lib(vbobj o, const vb_class *c)
{
    if (o && vb_is_com(vb_oid(o))) return vb_oid(o);
    return vb_ocast(o, c);
}

void *vb_ofields(vbobj o, void *dummy)
{
    if (!o) { vb_raise(91); return dummy; }
    if (o->cls == &vb_cls_mstaddr) return vb_mst_fields(o, dummy);   /* (wqweto's InitAddressOfMethod: Phase 59) */
    return vb_oid(o);
}

/* TypeOf Nothing Is ...: error 91, whatever the type (VB6, oracle DEV-15/c_typeof) */
vb_bool vb_typeof_name(vbobj o, const char *name)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }
    if (!strcmp(name, "form")) return o->cls->form ? -1 : 0;
    if (!strcmp(name, "mdiform")) return o->cls->form && ((const vbf_formdef *)o->cls->form)->mdi ? -1 : 0;
    if (!strcmp(name, "control")) return !o->cls->form && o->cls->fallback && !vb_is_com(o) && strcmp(o->cls->name, "Object") && strcmp(o->cls->name, "Font") ? -1 : 0;
    /* (the runtime's Font and Picture: TypeName "Font", "Picture" as VB6, oracle DEV-21/tn; StdFont, StdPicture too) */
    if (!strcmp(name, "stdpicture")) name = "picture";
    if (!strcmp(name, "stdfont")) name = "font";
    return strcasecmp(o->cls->name, name) == 0 ? -1 : 0;
}
vb_bool vb_typeof(vbobj o, const vb_class *c)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }
    if (!c || vb_implements(o->cls, c)) return -1;
    vbobj in = vb_obj_inner ? vb_obj_inner(o) : 0;
    return in && vb_implements(in->cls, c) ? -1 : 0;
}

/* ---------------------------------------------------------------- events */

void vb_wev_set(vbobj listener, vbobj *field, vbobj src, const vb_fn *handlers)
{
    src = vb_oid(src);
    vbobj old = *field;
    vb_oaddref(src);
    if (old) {                                  /* disconnect from the old source */
        for (vb_sink **pp = &old->sinks; *pp; pp = &(*pp)->next)
            if ((*pp)->listener == listener && (*pp)->field == field) {
                vb_sink *k = *pp; *pp = k->next; free(k); break;
            }
    }
    *field = src;
    if (src && handlers) {                      /* connect: new listeners go last */
        vb_sink *k = (vb_sink *)calloc(1, sizeof *k);
        if (!k) vb_raise(7);
        else {
            k->listener = listener; k->field = field; k->handlers = handlers;
            vb_sink **pp = &src->sinks;
            while (*pp) pp = &(*pp)->next;
            *pp = k;
        }
    }
    if (old && old != src && vb_is_com(old)) vb_com_wev(old);   /* an object of COM: its connection point */
    if (src && vb_is_com(src)) vb_com_wev(src);
    vb_orelease(old);                           /* last: may run Class_Terminate */
}

vb_i32 vb_sinks_begin(vbobj src, vbobj **listeners, const vb_fn ***tables)
{
    vb_i32 n = 0;
    for (vb_sink *k = src ? src->sinks : 0; k; k = k->next) n++;
    *listeners = 0; *tables = 0;
    if (!n) return 0;
    *listeners = (vbobj *)malloc(sizeof(vbobj) * n);
    *tables = (const vb_fn **)malloc(sizeof(vb_fn *) * n);
    if (!*listeners || !*tables) { free(*listeners); free((void *)*tables); vb_raise(7); return 0; }
    vb_i32 i = 0;
    for (vb_sink *k = src->sinks; k; k = k->next, i++) {
        (*listeners)[i] = k->listener; (*tables)[i] = k->handlers;
        vb_oaddref(k->listener);                /* alive while its handler runs */
    }
    return n;
}

void vb_sinks_end(vbobj *listeners, const vb_fn **tables, vb_i32 n)
{
    for (vb_i32 i = 0; i < n; i++) vb_orelease(listeners[i]);
    free(listeners); free((void *)tables);
}

/* RaiseEvent of a form: its listeners (WithEvents f As Form1) have tables of handlers by name ("loaded"), as for
 * the events of controls; an error of a handler stops it and goes back to RaiseEvent */
void vb_fire_named(vbobj src, const char *event, vb_i32 argc, vbvar *argv)
{
    vbobj *ls; const vb_fn **ts;
    vb_i32 n = vb_sinks_begin(vb_oid(src), &ls, &ts);
    for (vb_i32 k = 0; k < n && !vb_errpend; k++)
        for (const vb_member *m = (const vb_member *)ts[k]; m->name; m++)
            if (!strcmp(m->name, event)) {
                vbvar r = m->fn(ls[k], argc, argv);
                vb_vfree(&r);
                break;
            }
    vb_sinks_end(ls, ts, n);
}

const char *(*vb_otypename_hook)(vbobj o);   /* the name of an object whose class has several (DAO's collections) */
vbs vb_otypename(vbobj o)
{
    o = vb_oid(o);
    const char *n = o && vb_otypename_hook ? vb_otypename_hook(o) : 0;
    return vb_sascii(n ? n : o ? o->cls->name : "Nothing");
}

/* ---------------------------------------------------------------- Variant */
vbvar vb_v_obj(vbobj o) { vbvar v = vb_v_empty(); v.vt = VT_DISPATCH; v.u.o = o; return v; }

vbobj vb_v2obj(vbvar v)
{
    if (v.vt == VT_DISPATCH) return v.u.o;
    vb_raise(424);                              /* Object required */
    return 0;
}

vb_bool vb_isobject(vbvar v) { return v.vt == VT_DISPATCH ? -1 : 0; }
/* v = w without Set: an object in w gives the value of its default property (VB6) */
vbvar vb_v_letval(vbvar v)
{
    if (v.vt != VT_DISPATCH) return v;
    if (!v.u.o) { vb_raise(91); return vb_v_empty(); }
    vbvar r = vb_late_o(v.u.o, "", VBM_GET, 0, 0);
    if (vb_errpend) return vb_v_empty();        /* (438: the Variant keeps no object - VB6, DEV-24/ps1) */
    return r;
}
vb_bool vb_ismissing(vbvar v) { return v.vt == VT_ERROR && v.u.l == (vb_i32)0x80020004 ? -1 : 0; }

/* ---------------------------------------------------------------- late binding */
/* IDispatch of an object of the program, called through an interface of a type library (Krool's VBCCR: GetDispId,
 * CallByDispId of VTableHandle.bas - PropDispatch.GetIDsOfNames / .Invoke on Me, on a control's Object): the names
 * get numbers of their own (as VB6's, &H68030000 + n), Invoke calls the member by its name (DISPID_VALUE: the
 * default member, DISPID_HWND -515: hWnd); its DISPPARAMS and VARIANTs are the program's own (VarPtr) */
static char **disp_names;
static vb_i32 disp_count;
static const char *disp_name(vb_i32 id)
{
    if (id == -515) return "hwnd";
    if (id == 0) return "";
    vb_i32 k = id - 0x68030000;
    return k >= 0 && k < disp_count ? disp_names[k] : 0;
}
static vb_i32 disp_id(const char *name)
{
    for (vb_i32 i = 0; i < disp_count; i++) if (!strcmp(disp_names[i], name)) return 0x68030000 + i;
    char **nn = (char **)realloc(disp_names, sizeof(char *) * (size_t)(disp_count + 1));
    char *d = strdup(name);
    if (!nn || !d) { free(d); return -1; }
    disp_names = nn; disp_names[disp_count] = d;
    return 0x68030000 + disp_count++;
}
vb_i32 vb_disp_id(const char *name) { return disp_id(name); }        /* (tli.c: TLI's MemberId, InvokeHook) */
const char *vb_disp_name(vb_i32 id) { return disp_name(id); }
static void *disp_ptr(vb_i64 a, vb_i32 n)     /* an address of the program (VarPtr, StrPtr) */
{
    void *p = vb_ptr_try(a, n);
#ifdef _WIN32
    if (!p && a) p = (void *)(intptr_t)a;      /* (Windows: the addresses are real) */
#endif
    return p;
}
static vbvar own_dispatch(vbobj o, const char *name, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    if (!strcmp(name, "getidsofnames") && argc >= 5) {          /* (riid, rgszNames, cNames, lcid, rgDispId) */
        vb_i64 p = vb_v2ll(argv[1]);
        char buf[256]; int n = 0;
        for (; n < 255; n++) {                  /* the name: UTF-16 (StrPtr) */
            const unsigned short *ch = (const unsigned short *)disp_ptr(p + 2 * n, 2);
            if (!ch || !*ch) break;
            buf[n] = (char)tolower(*ch < 128 ? *ch : '?');
        }
        buf[n] = 0;
        if (vb_errpend) return vb_v_empty();
        vb_i32 id = -1;
        const vb_class *c = vb_oid(o)->cls;
        int known = 0;
        for (vb_i32 i = 0; i < c->nmembers && !known; i++) if (!strcasecmp(c->members[i].name, buf)) known = 1;
        if (known || c->fallback) id = disp_id(buf);     /* (a form's, a control's members: the runtime's) */
        vb_vfree(&argv[4]);
        argv[4] = vb_v_l(id);
        if (id == -1) vb_raise_full(-2147352570, vb_sascii(""), vb_sascii("Unknown name."));
        return vb_v_l(0);
    }
    if (!strcmp(name, "invoke") && argc >= 6) {   /* (dispid, riid, lcid, wFlags, pDispParams, pVarResult ...) */
        const char *m = disp_name(vb_v2l(argv[0]));
        if (!m) { vb_raise_full(-2147352573, vb_sascii(""), vb_sascii("Member not found.")); return vb_v_empty(); }
        vb_i32 fl = vb_v2l(argv[3]);
        vb_i32 kind = (fl & 8) ? VBM_SET : (fl & 4) ? VBM_LET : (fl & 2) ? VBM_GET : VBM_METHOD;
        const vb_i32 *dp = (const vb_i32 *)disp_ptr(vb_v2ll(argv[4]), 16);   /* rgvarg, rgdispidNamedArgs, cArgs, cNamed */
        vb_i32 n = dp ? dp[2] : 0;
        vbvar *args = 0;
        if (n > 0) {
            vbvar *rg = (vbvar *)disp_ptr((vb_i64)(vb_u32)dp[0], (vb_i32)sizeof(vbvar) * n);
            args = (vbvar *)calloc((size_t)n, sizeof(vbvar));
            if (!rg || !args) { free(args); vb_raise(5); return vb_v_empty(); }
            for (vb_i32 i = 0; i < n; i++) args[i] = rg[n - 1 - i];   /* (rgvarg: the last first) */
        }
        if (vb_errpend) { free(args); return vb_v_empty(); }
        vbvar r = vb_late_o(o, m, kind, n, args);
        free(args);
        vb_i64 pr = vb_v2ll(argv[5]);
        if (!vb_errpend && pr) {
            vbvar *dst = (vbvar *)disp_ptr(pr, (vb_i32)sizeof(vbvar));
            if (dst) vb_vset(dst, r);
        }
        return vb_v_l(0);
    }
    if (!strcmp(name, "gettypeinfocount") && argc >= 1) { vb_vfree(&argv[0]); argv[0] = vb_v_l(0); return vb_v_l(0); }
    *found = 0;
    return vb_v_empty();
}

/* the private classes of the program (cgen): VB6 does not marshal their objects - RegisterActiveObject of one gives
   0x800A0062 (oracle DEV-22/apis) */
static const vb_class **priv_cls; static int npriv;
void vb_class_private(const vb_class *c)
{
    const vb_class **n = (const vb_class **)realloc((void *)priv_cls, sizeof *priv_cls * (size_t)(npriv + 1));
    if (!n) return;
    priv_cls = n; priv_cls[npriv++] = c;
}
int vb_obj_private(vbobj o)
{
    o = vb_oid(o);
    if (!o) return 0;
    for (int i = 0; i < npriv; i++) if (priv_cls[i] == o->cls) return 1;
    return 0;
}

/* the name of a late-bound call: the compiler gives the members of the program lower case, as it finds them; a name
   VB6 spells otherwise (its spelling in the project: casing.py) comes as "\1Spelling\0spelling" - the spelling for
   IDispatch (COM servers such as JScript tell names apart by their case: VB6 gives GetIDsOfNames the name so) and
   the lower case for the members of the program and of the runtime. vb_late_name: the lower case; *orig: the
   spelling */
const char *vb_late_name(const char *name, const char **orig)
{
    if (name[0] != '\1') { if (orig) *orig = name; return name; }
    if (orig) *orig = name + 1;
    return name + 1 + strlen(name + 1) + 1;
}
/* the members of these objects get the name as the program spells it (besides COM objects, vb_is_com: the objects
   of the runtime's JScript, jscript.inc, case-sensitive as Microsoft's) */
static vbvar (*keepcase_fb[4])(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static int nkeepcase;
void vb_late_keepcase(vbvar (*fb)(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *))
{
    for (int i = 0; i < nkeepcase; i++) if (keepcase_fb[i] == fb) return;
    if (nkeepcase < 4) keepcase_fb[nkeepcase++] = fb;
}
static int keepcase(const vb_class *c)
{
    for (int i = 0; i < nkeepcase; i++) if (keepcase_fb[i] == c->fallback) return 1;
    return 0;
}

vbvar vb_late_o(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    if (vb_errpend) return vb_v_empty();
    if (!o) { vb_raise(91); return vb_v_empty(); }
    const char *orig;
    name = vb_late_name(name, &orig);
    const vb_class *c = o->cls;
    if (!*name && c->defmember) name = c->defmember;
    else if (!*name && !c->fallback) { vb_raise(438); return vb_v_empty(); }
    /* else: the default member of a form or control (Form!Text1 = Form.Controls("Text1")) is the runtime's */
    vb_i32 want = kind == VBM_GET ? (VBM_GET | VBM_METHOD) : kind == VBM_METHOD ? (VBM_METHOD | VBM_GET) : kind;
    for (vb_i32 i = 0; i < c->nmembers; i++) {
        const vb_member *m = &c->members[i];
        if ((m->kind & want) && strcmp(m->name, name) == 0) {
            vb_oaddref(o); vb_otmp(o);          /* keep the object alive during the call */
            if (vb_mts_count) return vb_mts_call(o, m->fn, argc, argv);   /* (a context of COM+: mts.c) */
            return m->fn(o, argc, argv);
        }
    }
    if (c->fallback) {                          /* forms and controls: members of the runtime */
        int found = 0;
        vb_oaddref(o); vb_otmp(o);
        vbvar r = c->fallback(o, orig != name && (vb_is_com(o) || keepcase(c)) ? orig : name, kind, argc, argv, &found);
        if (found || vb_errpend) return r;
    }
    if (!vb_is_com(o)) {                        /* IDispatch of an object of the program (x As IDispatchUnrestricted) */
        int found = 0;
        vbvar r = own_dispatch(o, name, argc, argv, &found);
        if (found || vb_errpend) return r;
    }
    /* (Phase 62c) a member of a dual interface of a type library the class Implements (IzStatic: Implements
       SimplyVBUnitType.IzSyntaxHelper, Private Function IzSyntaxHelper_EqualTo): in VB6 the object reference a program
       got As IzSyntaxHelper is that interface, whose IDispatch knows EqualTo - a late-bound Iz.EqualTo(2) of a test
       class over a component's global (SimplyVBUnit built from source into the program) was error 438 */
    for (int k = 0; c->comvts && c->comvts[k]; k++) {
        const vb_comvt *cv = c->comvts[k];
        if (!cv->dual) continue;
        for (vb_i32 i = 0; i < cv->nslots; i++) {
            const vb_comslot *s = &cv->slots[i];
            if (s->fn && s->name && (s->kind & want) && strcmp(s->name, name) == 0) {
                vb_oaddref(o); vb_otmp(o);
                return s->fn(o, argc, argv);
            }
        }
    }
    static int trace = -1;
    if (trace < 0) trace = getenv("VBRT_MONKEY") || getenv("VBRT_TRACE");
    if (trace) fprintf(stderr, "monkey: 438 member %s.%s (%s)\n", c->name ? c->name : "?", name,
                       kind == VBM_LET ? "let" : kind == VBM_SET ? "set" : kind == VBM_METHOD ? "call" : "get");
    vb_raise(438);                              /* Object doesn't support this property or method */
    return vb_v_empty();
}

/* (Phase 65 part 2) a late-bound call whose arguments include variables of the program (cgen: vb_late_or / vb_late_r):
   bit i of refs - argument i is a variable (VB6 passes it by reference, VT_BYREF of its type), of vars - a Variant
   variable (VT_BYREF | VT_VARIANT). Only the objects of other computers look at them (Remote Automation, DCOM on
   Linux: racli.c, dcomcli.c); every other member takes the values as before (the caller copies changed values back) */
vb_u32 vb_late_refmask, vb_late_varmask;
vbvar vb_late_or(vb_u32 refs, vb_u32 vars, vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    vb_late_refmask = refs; vb_late_varmask = vars;
    vbvar r = vb_late_o(o, name, kind, argc, argv);
    vb_late_refmask = vb_late_varmask = 0;
    return r;
}
vbvar vb_late_r(vb_u32 refs, vb_u32 vars, vbvar target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    vb_late_refmask = refs; vb_late_varmask = vars;
    vbvar r = vb_late(target, name, kind, argc, argv);
    vb_late_refmask = vb_late_varmask = 0;
    return r;
}
/* (Phase 65 part 3) VB6 passes a variable to a late-bound call by reference (VT_BYREF of its own type, a Variant's
   VT_BYREF | VT_VARIANT, an element of an array and a field of a Type too): the member of a class of VB6 writes into
   the variable itself - at once, the same variable twice is one, and what it wrote stays there when it fails (oracle
   VB-TESTS/DEV-65C o1). A ByRef parameter of another type than the variable's, or any typed one given a Variant
   variable, is error 13. The entry point of a member of a class of the program (cgen ThunkGen) takes what the call
   says about argv here (vb_lateref_take), once: the addresses of the variables (ptrs: the program's own calls; 0 for a
   client of COM / of the Automation Manager, whose values come back in argv) */
static struct { vbvar *argv; vb_u32 refs, vars; void *const *ptrs; } lateref;
void vb_lateref_set(vbvar *argv, vb_u32 refs, vb_u32 vars, void *const *ptrs)
{
    lateref.argv = argv; lateref.refs = refs; lateref.vars = vars; lateref.ptrs = ptrs;
}
int vb_lateref_take(vbvar *argv, vb_u32 *refs, vb_u32 *vars, void *const **ptrs)
{
    if (!argv || lateref.argv != argv) { *refs = *vars = 0; *ptrs = 0; return 0; }
    *refs = lateref.refs; *vars = lateref.vars; *ptrs = lateref.ptrs;
    lateref.argv = 0;
    return 1;
}
/* a value given to a parameter of type vt by late binding (VB6's class: VariantChangeType): Null and an Error value
   are error 13 (not 94); 0: it can be converted as usual */
vb_i32 vb_lateref_vt(vbvar v, vb_i32 vt)
{
    if (vt == VT_VARIANT) return 0;
    if (v.vt == VT_NULL) return 13;
    if (v.vt == VT_ERROR && !vb_ismissing(v)) return 13;
    return 0;
}
/* an argument a member's entry point cannot take (the checks above, or its conversion failed): VB6's DispInvoke fails
   before the member runs - DISP_E_TYPEMISMATCH / DISP_E_OVERFLOW to a client of COM or of the Automation Manager, which
   raises the error itself (its own Source: VB6 RaCli65b "Twice v: 13 RaCli65b"); n 0: the error pending */
vb_i32 vb_lateref_failed;
vbvar vb_lateref_fail(vb_i32 n)
{
    if (n) vb_raise(n);
    vb_lateref_failed = vb_err_number_pending();
    return vb_v_empty();
}
vbvar vb_late_ox(vb_u32 refs, vb_u32 vars, vb_u32 xrefs, vb_u32 xvars, void *const *ptrs, vbobj o, const char *name,
                 vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    vb_lateref_set(argc > 0 ? argv : 0, xrefs, xvars, ptrs);
    vbvar r = vb_late_or(refs, vars, o, name, kind, argc, argv);
    lateref.argv = 0;
    return r;
}
vbvar vb_late_rx(vb_u32 refs, vb_u32 vars, vb_u32 xrefs, vb_u32 xvars, void *const *ptrs, vbvar target, const char *name,
                 vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    vb_lateref_set(argc > 0 ? argv : 0, xrefs, xvars, ptrs);
    vbvar r = vb_late_r(refs, vars, target, name, kind, argc, argv);
    lateref.argv = 0;
    return r;
}
/* named arguments of an object of another computer (racli.c, dcomcli.c on Linux) */
vbvar (*vb_remote_named)(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nn,
                         const char *const *names, int *done);

vbvar vb_late_as(vbobj o, const char *progid, const char *name0, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    const char *name = vb_late_name(name0, 0);
    vbobj m = o ? vb_oid(o) : 0;
    if (m && !vb_errpend && m->cls && m->cls->ifaces && *name && !vb_is_com(m) &&
        !(m->cls->progid && !strcmp(m->cls->progid, progid)))
        for (const vb_class *const *p = m->cls->ifaces; *p; p++)
            if ((*p)->progid && !strcmp((*p)->progid, progid)) {
                const char *dot = strrchr(progid, '.');
                char b[512];
                snprintf(b, sizeof b, "%s.%s", dot ? dot + 1 : progid, name);
                for (vb_i32 i = 0; i < m->cls->nmembers; i++)
                    if (!strcmp(m->cls->members[i].name, b)) return vb_late_o(m, b, kind, argc, argv);
                break;
            }
    return vb_late_o(o, name0, kind, argc, argv);
}

vbvar vb_late(vbvar target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    if (vb_errpend) return vb_v_empty();
    if (target.vt == VT_RECORD) return vb_rec_member(target, vb_late_name(name, 0), kind, argc, argv);   /* v.Qty: a Type */
    if (target.vt != VT_DISPATCH) { vb_raise(424); return vb_v_empty(); }
    return vb_late_o(target.u.o, name, kind, argc, argv);
}

vbvar vb_late_on(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nnamed, const char *const *names)
{
    if (vb_errpend) return vb_v_empty();
    o = vb_oid(o);
    if (!o) { vb_raise(91); return vb_v_empty(); }
    const char *orig;
    name = vb_late_name(name, &orig);
    if (vb_is_com(o)) return vb_com_named(o, orig, kind, argc, argv, nnamed, names);
    if (vb_remote_named) {                      /* (an object of Remote Automation / DCOM, Linux) */
        int done = 0;
        vbvar r = vb_remote_named(o, orig, kind, argc, argv, nnamed, names, &done);
        if (done) return r;
    }
    /* a member of a class of the program: the named arguments go to the places of their parameters, those not given
       are missing (the Optional ones take their defaults) */
    if (nnamed > 0 && nnamed <= argc && kind != VBM_LET && kind != VBM_SET) {
        const vb_class *c = o->cls;
        vb_i32 want = kind == VBM_GET ? (VBM_GET | VBM_METHOD) : (VBM_METHOD | VBM_GET);
        for (vb_i32 i = 0; i < c->nmembers; i++) {
            const vb_member *m = &c->members[i];
            if (!(m->kind & want) || strcmp(m->name, name) || !m->pname || !m->pnames) continue;
            vb_i32 npos = argc - nnamed, n = m->nparams > npos ? m->nparams : npos;
            vbvar *av = (vbvar *)calloc((size_t)(n > 0 ? n : 1), sizeof(vbvar));
            if (!av) { vb_raise(7); return vb_v_empty(); }
            for (vb_i32 k = 0; k < n; k++) av[k] = vb_v_missing();
            for (vb_i32 k = 0; k < npos; k++) av[k] = argv[k];
            vb_i32 top = npos;
            for (vb_i32 j = 0; j < nnamed; j++) {
                const char *want_n = names[j], *p = m->pnames;
                vb_i32 at = -1, k = 0;
                while (p && *p) {
                    const char *e = strchr(p, ',');
                    size_t len = e ? (size_t)(e - p) : strlen(p);
                    if (len == strlen(want_n) && !strncasecmp(p, want_n, len)) { at = k; break; }
                    if (!e) break;
                    p = e + 1; k++;
                }
                if (at < 0 || at < npos) { free(av); vb_raise(448); return vb_v_empty(); }   /* Named argument not found */
                av[at] = argv[npos + j];
                if (at + 1 > top) top = at + 1;
            }
            vb_oaddref(o); vb_otmp(o);
            vbvar r = vb_mts_count ? vb_mts_call(o, m->fn, top, av) : m->fn(o, top, av);
            for (vb_i32 k = 0; k < npos; k++) argv[k] = av[k];   /* (ByRef: what the member left there goes back) */
            for (vb_i32 j = 0; j < nnamed; j++) {
                const char *p = m->pnames; vb_i32 k = 0;
                while (p && *p) {
                    const char *e = strchr(p, ',');
                    size_t len = e ? (size_t)(e - p) : strlen(p);
                    if (len == strlen(names[j]) && !strncasecmp(p, names[j], len)) { argv[npos + j] = av[k]; break; }
                    if (!e) break;
                    p = e + 1; k++;
                }
            }
            free(av);
            return r;
        }
    }
    (void)names;
#ifndef _WIN32
    { extern int vb_xml_obj(vbobj o);            /* MSXML (runtime/xml.c): its IDispatch knows no names */
      if (vb_xml_obj(o)) { vb_raise(448); return vb_v_empty(); } }
#endif
    vb_raise(446);                              /* Object doesn't support named arguments */
    return vb_v_empty();
}
vbvar vb_late_n(vbvar target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nnamed, const char *const *names)
{
    if (vb_errpend) return vb_v_empty();
    if (target.vt != VT_DISPATCH) { vb_raise(424); return vb_v_empty(); }
    return vb_late_on(target.u.o, name, kind, argc, argv, nnamed, names);
}

/* For Each over an object (a Collection) */
vb_i32 vb_varr_count(vbvar v);
vbvar vb_varr_item(vbvar v, vb_i32 i);

/* For Each over an object of a class with NewEnum (VB_UserMemId = -4): the loop goes over what
 * NewEnum returns (mCol.[_NewEnum]: the Collection itself) */
void vb_each_begin(vbvar *v)
{
    for (int depth = 0; depth < 8 && !vb_errpend; depth++) {
        if (v->vt != VT_DISPATCH || !v->u.o) return;
        const vb_class *c = v->u.o->cls;
        if (c->each_count && !c->enummember) return;    /* (Form.Controls: a NewEnum of its own, a snapshot) */
        /* For Each c In Form1 / UserControl: its Controls (a form has no NewEnum of its own) */
        const char *en = c->enummember ? c->enummember : c->form ? "controls" : 0;
        if (!en) return;
        vbvar e = vb_late_o(v->u.o, en, VBM_GET, 0, 0);
        if (vb_errpend) return;
        vb_vset(v, e);
    }
}

vb_i32 vb_each_count(vbvar v)
{
    if (v.vt & VT_ARRAY) return vb_varr_count(v);
    if (v.vt != VT_DISPATCH) { vb_raise(424); return 0; }
    if (!v.u.o) { vb_raise(424); return 0; }   /* For Each x In Nothing: VB6 424 (t_ph68) */
    if (!v.u.o->cls->each_count) { vb_raise(438); return 0; }
    return v.u.o->cls->each_count(v.u.o);
}
vbvar vb_each_item(vbvar v, vb_i32 i) { return (v.vt & VT_ARRAY) ? vb_varr_item(v, i) : v.u.o->cls->each_item(v.u.o, i); }

/* ---------------------------------------------------------------- Collection
 * Items in order; keys are compared without regard to case (Option Compare Text). Errors as VB6:
 * 5 key not found, 9 index out of range, 457 duplicate key.
 * As in VB6 the items are a linked list with a hash of the keys, and Item(i) walks from the item reached last:
 * Add with a key, Item(key), Remove(1) and For Each take the same time however many items there are
 * (robot 6.8: 170,000 Add/Remove(1) took minutes when the items were an array searched for the key). */
typedef struct cnode { struct cnode *prev, *next, *hnext; vbvar val; vbs key; unsigned hash; int haskey; } cnode;
typedef struct { vbobjh h; vb_i32 n; cnode *head, *tail; cnode **tab; vb_i32 tcap, nkeys; cnode *cur; vb_i32 curi; } coll;

static unsigned key_hash(vbs k)
{
    if (k.flags & VBS_ODD) {                    /* a byte string: equal only to one with the same bytes, without case */
        unsigned h = 2166136261u;
        for (vb_i32 i = 0; i < k.len; i++) h = (h ^ vb_wlower(k.p[i])) * 16777619u;
        return (h ^ (unsigned)vb_sbyte(k, 2 * k.len) ^ 0x5bd1e995u) * 16777619u;
    }
    return vb_collate_hash(k);
}

static void coll_clear(vbobj o)
{
    coll *c = (coll *)o;
    cnode *x = c->head;
    c->head = c->tail = c->cur = 0; c->n = 0;
    free(c->tab); c->tab = 0; c->tcap = c->nkeys = 0;
    while (x) {
        cnode *nx = x->next;
        vb_vfree(&x->val);                      /* may run Class_Terminate */
        if (x->haskey) vb_sfree(&x->key);
        free(x);
        x = nx;
    }
}

static void tab_put(coll *c, cnode *x)
{
    unsigned i = x->hash & (unsigned)(c->tcap - 1);
    x->hnext = c->tab[i]; c->tab[i] = x;
}
static int tab_grow(coll *c)
{
    vb_i32 nc = c->tcap ? c->tcap * 2 : 64;
    cnode **t = (cnode **)calloc((size_t)nc, sizeof *t);
    if (!t) return -1;
    free(c->tab); c->tab = t; c->tcap = nc;
    for (cnode *x = c->head; x; x = x->next) if (x->haskey) tab_put(c, x);
    return 0;
}
static void tab_del(coll *c, cnode *x)
{
    if (!c->tcap) return;
    cnode **pp = &c->tab[x->hash & (unsigned)(c->tcap - 1)];
    while (*pp && *pp != x) pp = &(*pp)->hnext;
    if (*pp) *pp = x->hnext;
}

static cnode *coll_find(coll *c, vbs key)
{
    if (!c->tcap) return 0;
    unsigned h = key_hash(key);
    for (cnode *x = c->tab[h & (unsigned)(c->tcap - 1)]; x; x = x->hnext)
        if (x->hash == h && vb_scmp(x->key, key, 1) == 0) return x;
    return 0;
}

/* the item at 0-based position i (0 <= i < n): from the item reached last, the first or the last */
static cnode *node_at(coll *c, vb_i32 i)
{
    cnode *x; vb_i32 k;
    vb_i32 dc = c->cur ? (i > c->curi ? i - c->curi : c->curi - i) : 0x7FFFFFFF;
    if (dc <= i && dc <= c->n - 1 - i) { x = c->cur; k = c->curi; }
    else if (i <= c->n - 1 - i) { x = c->head; k = 0; }
    else { x = c->tail; k = c->n - 1; }
    while (k < i) { x = x->next; k++; }
    while (k > i) { x = x->prev; k--; }
    c->cur = x; c->curi = i;
    return x;
}

static int missing(vb_i32 argc, vbvar *argv, int i)
{
    return i >= argc || argv[i].vt == VT_EMPTY || vb_ismissing(argv[i]);
}

/* the item of an Index argument (a number 1..n or a key), or 0 after an error; *pos: its 0-based position,
 * -1 when it was found by its key */
static cnode *coll_node(coll *c, vbvar ix, vb_i32 *pos)
{
    *pos = -1;
    if (ix.vt == VT_DISPATCH) { ix = vb_late(ix, "", VBM_GET, 0, 0); if (vb_errpend) return 0; }
    if (ix.vt == VT_BSTR) {
        cnode *x = coll_find(c, ix.u.s);
        if (!x) vb_raise(5);
        return x;
    }
    vb_i32 i = vb_v2l(ix);
    if (vb_errpend) return 0;
    if (i < 1 || i > c->n) { vb_raise(9); return 0; }
    *pos = i - 1;
    return node_at(c, i - 1);
}

static vbvar coll_add(vbobj o, vb_i32 argc, vbvar *argv)
{
    coll *c = (coll *)o;
    if (argc < 1 || argc > 4) { vb_raise(450); return vb_v_empty(); }
    vbs key = { 0, 0, 0 };
    int haskey = 0;
    if (!missing(argc, argv, 1)) {
        switch (argv[1].vt) {                   /* a key is a String: a number is "Type mismatch" */
        case VT_I2: case VT_I4: case VT_R4: case VT_R8: case VT_CY: case VT_DATE: case VT_BOOL: case VT_UI1:
        case VT_DECIMAL: vb_raise(13); return vb_v_empty();
        }
        key = vb_v2s(argv[1]);
        if (vb_errpend) return vb_v_empty();
        if (coll_find(c, key)) { vb_raise(457); return vb_v_empty(); }
        haskey = 1;                             /* ("" is a key too) */
    }
    int has_before = !missing(argc, argv, 2), has_after = !missing(argc, argv, 3);
    if (has_before && has_after) { vb_raise(5); return vb_v_empty(); }
    cnode *ref = 0;
    vb_i32 refpos = -1;
    if (has_before) { ref = coll_node(c, argv[2], &refpos); if (!ref) return vb_v_empty(); }
    if (has_after) { ref = coll_node(c, argv[3], &refpos); if (!ref) return vb_v_empty(); }
    if (haskey && (c->nkeys + 1) * 2 > c->tcap && tab_grow(c) != 0) { vb_raise(7); return vb_v_empty(); }
    cnode *x = (cnode *)calloc(1, sizeof *x);
    if (!x) { vb_raise(7); return vb_v_empty(); }
    vbvar item = argv[0];
    if (item.vt == VT_ERROR && vb_ismissing(item)) item = vb_v_empty();
    vb_vset(&x->val, item);
    if (haskey) {
        vb_sset(&x->key, key);
        x->haskey = 1; x->hash = key_hash(key);
        tab_put(c, x); c->nkeys++;
    }
    if (!ref || (has_after && ref == c->tail)) {        /* at the end */
        x->prev = c->tail;
        if (c->tail) c->tail->next = x; else c->head = x;
        c->tail = x;
    } else if (has_before) {
        x->next = ref; x->prev = ref->prev;
        if (ref->prev) ref->prev->next = x; else c->head = x;
        ref->prev = x;
    } else {
        x->prev = ref; x->next = ref->next;
        ref->next->prev = x;
        ref->next = x;
    }
    if (ref && c->cur) {                         /* the items after it moved one place on */
        vb_i32 p = refpos < 0 ? -1 : has_before ? refpos : refpos + 1;
        if (p < 0) c->cur = 0;
        else if (c->curi >= p) c->curi++;
    }
    c->n++;
    return vb_v_empty();
}

static vbvar coll_item(vbobj o, vb_i32 argc, vbvar *argv)
{
    coll *c = (coll *)o;
    if (argc != 1) { vb_raise(450); return vb_v_empty(); }
    vb_i32 pos;
    cnode *x = coll_node(c, argv[0], &pos);
    if (!x) return vb_v_empty();
    return vb_vtmp(x->val);
}

static vbvar coll_count(vbobj o, vb_i32 argc, vbvar *argv)
{
    (void)argv;
    if (argc) { vb_raise(451); return vb_v_empty(); }   /* Count(1): a Long has no default member */
    return vb_v_l(((coll *)o)->n);
}

static vbvar coll_remove(vbobj o, vb_i32 argc, vbvar *argv)
{
    coll *c = (coll *)o;
    if (argc != 1) { vb_raise(450); return vb_v_empty(); }
    vb_i32 pos;
    cnode *x = coll_node(c, argv[0], &pos);
    if (!x) return vb_v_empty();
    if (x->prev) x->prev->next = x->next; else c->head = x->next;
    if (x->next) x->next->prev = x->prev; else c->tail = x->prev;
    if (x->haskey) { tab_del(c, x); c->nkeys--; }
    c->n--;
    if (c->cur) {
        if (c->cur == x || pos < 0) c->cur = 0;
        else if (c->curi > pos) c->curi--;
    }
    vbvar old = x->val;
    vbs oldk = x->key;
    int hk = x->haskey;
    free(x);
    vb_vfree(&old);                             /* last: may run Class_Terminate */
    if (hk) vb_sfree(&oldk);
    return vb_v_empty();
}

static vb_i32 coll_each_count(vbobj o) { return ((coll *)o)->n; }
static vbvar coll_each_item(vbobj o, vb_i32 i)
{
    coll *c = (coll *)o;
    if (i < 0 || i >= c->n) return vb_v_empty();
    return vb_vtmp(node_at(c, i)->val);
}

/* [_NewEnum]: the enumerator of a Collection is the Collection (For Each goes over it) */
static vbvar coll_newenum(vbobj o, vb_i32 argc, vbvar *argv)
{
    (void)argv;
    if (argc) { vb_raise(450); return vb_v_empty(); }
    return vb_vtmp(vb_v_obj(o));
}

static const vb_member coll_members[] = {
    { "add", VBM_METHOD, coll_add }, { "count", VBM_GET, coll_count },
    { "item", VBM_METHOD, coll_item }, { "remove", VBM_METHOD, coll_remove },
    { "_newenum", VBM_GET | VBM_METHOD, coll_newenum },
};
const vb_class vb_cls_collection = {
    "Collection", sizeof(coll), 0, 0, coll_clear, coll_members, 5, "item", coll_each_count, coll_each_item, 0
};

/* ---------------------------------------------------------------- DataMembers, DataMemberChanged
 * of a class that is a data source (the Data Form Wizard's class: DataMembers.Add "Primary" in Class_Initialize,
 * DataMemberChanged "Primary" after a Requery; DEV-9 df2 clsAuthors) */
void (*vb_ds_changed_hook)(vbobj source, const char *member);
void (*vb_ds_changed_ctls_hook)(vbobj source, const char *member);
static struct dsm { vbobj owner, coll; } *dsm_tab;
static int dsm_n, dsm_cap;

static void dsm_forget(vbobj o)                 /* the object has gone: its DataMembers too */
{
    for (int i = 0; i < dsm_n; i++)
        if (dsm_tab[i].owner == o) {
            vbobj c = dsm_tab[i].coll;
            dsm_tab[i] = dsm_tab[--dsm_n];
            vb_orelease(c);
            return;
        }
}

vbvar vb_ds_datamembers(vbobj self, vb_i32 argc, vbvar *argv)
{
    (void)argc; (void)argv;
    self = vb_oid(self);
    for (int i = 0; i < dsm_n; i++)
        if (dsm_tab[i].owner == self) return vb_vtmp(vb_v_obj(dsm_tab[i].coll));
    if (dsm_n == dsm_cap) {
        dsm_cap = dsm_cap ? dsm_cap * 2 : 8;
        dsm_tab = (struct dsm *)realloc(dsm_tab, (size_t)dsm_cap * sizeof *dsm_tab);
    }
    vbobj c = vb_onew(&vb_cls_collection);      /* kept for the object (its names stay while it lives) */
    vb_oaddref(c);                              /* the table's reference (vb_onew's is the expression's) */
    dsm_tab[dsm_n].owner = self;
    dsm_tab[dsm_n].coll = c;
    dsm_n++;
    return vb_vtmp(vb_v_obj(c));
}

vbvar vb_ds_datamemberchanged(vbobj self, vb_i32 argc, vbvar *argv)
{
    char name[256] = "";
    if (argc > 0) {
        const char *s = vb_stoutf8(vb_v2s(argv[0]));
        snprintf(name, sizeof name, "%s", s ? s : "");
    }
    if (vb_ds_changed_hook) vb_ds_changed_hook(vb_oid(self), name);            /* BindingCollections */
    if (vb_ds_changed_ctls_hook) vb_ds_changed_ctls_hook(vb_oid(self), name);  /* the controls of the forms */
    return vb_v_empty();
}
