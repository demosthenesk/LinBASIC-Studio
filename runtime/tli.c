/* tli.c - TLI (TypeLib Information, TLBINF32.DLL of VB6) of the runtime: TLI.TLIApplication for the objects of the
 * program, whose members COM cannot see (they are no COM objects): InvokeHook / InvokeHookSub / InvokeHookArray /
 * InvokeHookArraySub, InterfaceInfoFromObject (Members, MemberInfo, Parameters, VarTypeInfo), ClassInfoFromObject.
 * The rest of TLBINF32 (TypeLibInfoFromFile ...) goes to the real one by COM when there is one (Windows; Wine).
 * SimplyVBUnit of wqweto's VbYoga tests runs its test methods so (SimpleTestMethod: TLI.InvokeHookSub).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

vb_i32 vb_disp_id(const char *name);            /* object.c: the DISPIDs of the members of the program's objects */
const char *vb_disp_name(vb_i32 id);
vbobj vb_com_create(const char *progid, vbvar server, int *found);

enum { INVOKE_FUNC = 1, INVOKE_PROPERTYGET = 2, INVOKE_PROPERTYPUT = 4, INVOKE_PROPERTYPUTREF = 8 };

/* ---------------------------------------------------------------- the objects */
typedef struct { vbobjh h; vbobj real; } tliapp;                         /* TLIApplication (real: TLBINF32 by COM) */
typedef struct { vbobjh h; const vb_class *cls; int coclass; } tliinfo;   /* InterfaceInfo / TypeInfo */
typedef struct { vbobjh h; char *name; } tlilib;                         /* TypeLibInfo (its Name) */
typedef struct { vbobjh h; vbobj *items; vb_i32 n; } tlilist;            /* Members / Parameters */
typedef struct { vbobjh h; const vb_class *cls; const vb_member *m; vb_i32 kind; } tlimember;   /* MemberInfo */
typedef struct { vbobjh h; vb_i32 i; int optional; vb_i32 vt; } tliparam;                      /* ParameterInfo */
typedef struct { vbobjh h; vb_i32 vt; } tlivti;                                                  /* VarTypeInfo */

static vbvar app_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static vbvar info_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static vbvar lib_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static vbvar list_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static vbvar member_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static vbvar param_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static vbvar vti_member(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *);
static void app_clear(vbobj o) { vb_ofree(&((tliapp *)o)->real); }
static void lib_clear(vbobj o) { free(((tlilib *)o)->name); ((tlilib *)o)->name = 0; }
static void list_clear(vbobj o)
{
    tlilist *l = (tlilist *)o;
    for (vb_i32 i = 0; i < l->n; i++) vb_ofree(&l->items[i]);
    free(l->items); l->items = 0; l->n = 0;
}
static vb_i32 list_count(vbobj o) { return ((tlilist *)o)->n; }
static vbvar list_item(vbobj o, vb_i32 i) { tlilist *l = (tlilist *)o; return i >= 0 && i < l->n ? vb_v_obj(l->items[i]) : vb_v_empty(); }

#define FB(f) 0, 0, 0, f
static const vb_class CLS_TLIAPP = { "TLIApplication", sizeof(tliapp), 0, 0, app_clear, 0, 0, 0, FB(app_member) };
static const vb_class CLS_IINFO = { "InterfaceInfo", sizeof(tliinfo), 0, 0, 0, 0, 0, "name", FB(info_member) };
static const vb_class CLS_TINFO = { "TypeInfo", sizeof(tliinfo), 0, 0, 0, 0, 0, "name", FB(info_member) };
static const vb_class CLS_TLIB = { "TypeLibInfo", sizeof(tlilib), 0, 0, lib_clear, 0, 0, "name", FB(lib_member) };
static const vb_class CLS_MEMBERS = { "Members", sizeof(tlilist), 0, 0, list_clear, 0, 0, "item", list_count, list_item, 0, list_member };
static const vb_class CLS_PARAMS = { "Parameters", sizeof(tlilist), 0, 0, list_clear, 0, 0, "item", list_count, list_item, 0, list_member };
static const vb_class CLS_MEMBER = { "MemberInfo", sizeof(tlimember), 0, 0, 0, 0, 0, "name", FB(member_member) };
static const vb_class CLS_PARAM = { "ParameterInfo", sizeof(tliparam), 0, 0, 0, 0, 0, "name", FB(param_member) };
static const vb_class CLS_VTI = { "VarTypeInfo", sizeof(tlivti), 0, 0, 0, 0, 0, "vartype", FB(vti_member) };

const vb_class *vb_tli_progid(const char *low)   /* (vb_createobject: "tli.tliapplication") */
{
    return !strcmp(low, "tli.tliapplication") ? &CLS_TLIAPP : 0;
}
/* TypeOf x Is InterfaceInfo, the As of TLBINF32's interfaces (vb_com_as): its interfaces {8B2177xx-717D-...} */
int vb_tli_iid(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o || !iid || strncasecmp(iid, "{8B2177", 7) || strcasecmp(iid + 9, "-717D-11CE-AB5B-D41203C10000}")) return 0;
    const vb_class *c = o->cls;
    return c == &CLS_TLIAPP || c == &CLS_IINFO || c == &CLS_TINFO || c == &CLS_TLIB || c == &CLS_MEMBERS ||
           c == &CLS_PARAMS || c == &CLS_MEMBER || c == &CLS_PARAM || c == &CLS_VTI;
}

/* ---------------------------------------------------------------- the members of a class of the program */
/* a member TLI shows: not an implementation of an interface ("iface.member"), not the runtime's own ("lb_...") */
static int shown(const vb_member *m)
{
    return m->name && m->kind && !strchr(m->name, '.') && strncmp(m->name, "lb_", 3);
}
static vb_i32 member_id(const vb_class *c, const char *name)
{
    if (c->defmember && !strcmp(c->defmember, name)) return 0;            /* DISPID_VALUE */
    if (c->enummember && !strcmp(c->enummember, name)) return -4;          /* DISPID_NEWENUM */
    return vb_disp_id(name);                    /* (as IDispatch of the program's objects: &H68030000 + n) */
}
static vbobj new_vti(vb_i32 vt) { tlivti *v = (tlivti *)vb_onew(&CLS_VTI); if (v) v->vt = vt; return (vbobj)v; }
static vbobj new_info(const vb_class *c, int coclass)
{
    tliinfo *i = (tliinfo *)vb_onew(coclass ? &CLS_TINFO : &CLS_IINFO);
    if (i) { i->cls = c; i->coclass = coclass; }
    return (vbobj)i;
}
static vbobj list_of(const vb_class *lc, vbobj *items, vb_i32 n)
{
    tlilist *l = (tlilist *)vb_onew(lc);
    if (!l) { for (vb_i32 i = 0; i < n; i++) vb_ofree(&items[i]); free(items); return 0; }
    l->items = items; l->n = n;
    return (vbobj)l;
}
static vbobj members_of(const vb_class *c)
{
    vbobj *items = (vbobj *)calloc((size_t)(c->nmembers > 0 ? c->nmembers : 1), sizeof(vbobj));
    vb_i32 n = 0;
    for (vb_i32 i = 0; items && i < c->nmembers; i++) {
        const vb_member *m = &c->members[i];
        if (!shown(m)) continue;
        tlimember *mi = (tlimember *)vb_onew(&CLS_MEMBER);
        if (!mi) break;
        mi->cls = c; mi->m = m; mi->kind = m->kind;
        vb_oset(&items[n++], (vbobj)mi);
    }
    return list_of(&CLS_MEMBERS, items, n);
}
static const char *proj_name(const vb_class *c, char *buf, size_t n)
{
    if (c->progid && strchr(c->progid, '.')) {   /* an exposed class: "project.class" */
        size_t k = (size_t)(strchr(c->progid, '.') - c->progid);
        if (k >= n) k = n - 1;
        memcpy(buf, c->progid, k); buf[k] = 0;
        return buf;
    }
    extern const char *vb_project_title;        /* (core.c: the name of the project) */
    if (vb_project_title && *vb_project_title) { snprintf(buf, n, "%s", vb_project_title); return buf; }
    vb_i32 m = vb_mark();
    snprintf(buf, n, "%s", vb_stoutf8(vb_app_exename()));
    vb_release(m);
    return buf;
}

/* ---------------------------------------------------------------- InvokeHook */
/* the member of NameOrID: a name, or a DISPID of InterfaceInfoFromObject (0 the default, -4 NewEnum) */
static int member_name(vbobj o, vbvar id, char *buf, size_t n)
{
    if (vb_vartype(id) == VT_BSTR) {
        vb_i32 m = vb_mark();
        const char *s = vb_stoutf8(vb_v2s(id));
        size_t k = 0;
        for (; s[k] && k + 1 < n; k++) buf[k] = (char)tolower((unsigned char)s[k]);
        buf[k] = 0;
        vb_release(m);
        return 1;
    }
    vb_i32 d = vb_v2l(id);
    const vb_class *c = vb_oid(o)->cls;
    if (d == -4) {
        if (!c->enummember) return 0;
        snprintf(buf, n, "%s", c->enummember);
        return 1;
    }
    const char *nm = vb_disp_name(d);
    if (!nm) return 0;
    snprintf(buf, n, "%s", nm);
    return 1;
}
static vb_i32 vbm_kind(vb_i32 k)
{
    return k & INVOKE_PROPERTYPUTREF ? VBM_SET : k & INVOKE_PROPERTYPUT ? VBM_LET : k & INVOKE_PROPERTYGET ? VBM_GET : VBM_METHOD;
}
static vbvar invoke(vbobj o, vbvar id, vb_i32 kind, vb_i32 argc, vbvar *rev)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return vb_v_empty(); }
    if (vb_vartype(id) != VT_BSTR && vb_v2l(id) == -4 && !o->cls->enummember && o->cls->each_count)
        return vb_v_obj(o);                     /* NewEnum of a collection of the runtime (For Each): itself */
    char name[256];
    if (!member_name(o, id, name, sizeof name)) {
        vb_raise_full(-2147352573, vb_sascii("TLI"), vb_sascii("Member not found."));   /* DISP_E_MEMBERNOTFOUND */
        return vb_v_empty();
    }
    vbvar *args = argc > 0 ? (vbvar *)calloc((size_t)argc, sizeof(vbvar)) : 0;
    for (vb_i32 i = 0; i < argc; i++) args[i] = rev[argc - 1 - i];   /* (ReverseArgList: the last argument first) */
    vbvar r = vb_late_o(o, name, vbm_kind(kind), argc, args);
    free(args);
    return r;
}
/* the elements of an array in a Variant (InvokeHookArray's ReverseArgList()) */
static vb_i32 array_args(vbvar a, vbvar **out)
{
    *out = 0;
    if (!(a.vt & VT_ARRAY) || !a.u.a) return 0;
    const struct vbarr *ar = a.u.a;
    if (ar->nd != 1 || ar->n <= 0) return 0;
    vbvar *v = (vbvar *)calloc((size_t)ar->n, sizeof(vbvar));
    if (!v) return 0;
    vb_i32 et = a.vt & ~VT_ARRAY;
    for (vb_i32 i = 0; i < ar->n; i++) {
        const char *p = ar->data + (size_t)i * (size_t)ar->esz;
        switch (et) {
        case VT_VARIANT: v[i] = *(const vbvar *)p; break;
        case VT_I2: v[i] = vb_v_i(*(const vb_i16 *)p); break;
        case VT_I4: v[i] = vb_v_l(*(const vb_i32 *)p); break;
        case VT_R8: v[i] = vb_v_d(*(const double *)p); break;
        case VT_BSTR: v[i] = vb_v_s(*(const vbs *)p); break;
        case VT_DISPATCH: v[i] = vb_v_obj(*(const vbobj *)p); break;
        default: v[i] = vb_v_empty(); break;
        }
    }
    *out = v;
    return ar->n;
}

/* ---------------------------------------------------------------- TLIApplication */
static vbvar to_real(tliapp *a, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    if (!a->real) {                             /* the rest of TLBINF32: the real one, by COM */
        int found = 0;
        vbobj r = vb_com_create("TLI.TLIApplication", vb_v_missing(), &found);
        if (vb_errpend) return vb_v_empty();
        if (!r) { vb_raise(429); return vb_v_empty(); }
        vb_oset(&a->real, r);
    }
    return vb_late_o(a->real, name, kind, argc, argv);
}
static vbvar app_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    tliapp *a = (tliapp *)vb_oid(o);
    *found = 1;
    if (!strcmp(name, "interfaceinfofromobject") || !strcmp(name, "classinfofromobject")) {
        if (argc < 1) { vb_raise(449); return vb_v_empty(); }
        vbobj x = vb_oid(vb_v2obj(argv[0]));
        if (vb_errpend) return vb_v_empty();
        if (!x) { vb_raise(91); return vb_v_empty(); }
        if (vb_is_com(x)) return to_real(a, name, kind, argc, argv);   /* (an object of COM: TLBINF32 itself) */
        return vb_v_obj(new_info(x->cls, name[0] == 'c'));
    }
    if (!strcmp(name, "invokehook") || !strcmp(name, "invokehooksub")) {
        if (argc < 3) { vb_raise(449); return vb_v_empty(); }
        vbobj x = vb_v2obj(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (x && vb_is_com(vb_oid(x))) return to_real(a, name, kind, argc, argv);
        vbvar r = invoke(x, argv[1], vb_v2l(argv[2]), argc - 3, argv + 3);
        return name[10] ? vb_v_empty() : r;
    }
    if (!strcmp(name, "invokehookarray") || !strcmp(name, "invokehookarraysub")) {
        if (argc < 3) { vb_raise(449); return vb_v_empty(); }
        vbobj x = vb_v2obj(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (x && vb_is_com(vb_oid(x))) return to_real(a, name, kind, argc, argv);
        vbvar *args; vb_i32 n = argc > 3 ? array_args(argv[3], &args) : (args = 0, 0);
        vbvar r = invoke(x, argv[1], vb_v2l(argv[2]), n, args);
        free(args);
        return name[15] ? vb_v_empty() : r;
    }
    if (!strcmp(name, "invokeid")) {            /* InvokeID(Object, Name): the DISPID */
        if (argc < 2) { vb_raise(449); return vb_v_empty(); }
        vbobj x = vb_oid(vb_v2obj(argv[0]));
        if (vb_errpend) return vb_v_empty();
        if (!x) { vb_raise(91); return vb_v_empty(); }
        if (vb_is_com(x)) return to_real(a, name, kind, argc, argv);
        char nm[256];
        member_name(x, argv[1], nm, sizeof nm);
        return vb_v_l(member_id(x->cls, nm));
    }
    if (!strcmp(name, "invokelcid") && kind != VBM_LET) return vb_v_l(0);
    if (!strcmp(name, "invokelcid")) return vb_v_empty();
    return to_real(a, name, kind, argc, argv);
}

/* ---------------------------------------------------------------- InterfaceInfo / TypeInfo */
static vbvar info_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    tliinfo *i = (tliinfo *)vb_oid(o);
    const vb_class *c = i->cls;
    *found = 1;
    (void)kind;
    if (!strcmp(name, "name")) {
        if (!i->coclass) {                      /* the default interface of a class of VB6: _Class */
            char buf[256];
            snprintf(buf, sizeof buf, "_%s", c->name ? c->name : "");
            return vb_v_s(vb_sfromutf8(buf));
        }
        return vb_v_s(vb_sfromutf8(c->name ? c->name : ""));
    }
    if (!strcmp(name, "members")) return vb_v_obj(members_of(c));
    if (!strcmp(name, "vtableinterface") || !strcmp(name, "defaultinterface") || !strcmp(name, "resolvedtype"))
        return vb_v_obj(new_info(c, 0));
    if (!strcmp(name, "parent")) {
        tlilib *l = (tlilib *)vb_onew(&CLS_TLIB);
        char buf[256];
        if (l) l->name = strdup(proj_name(c, buf, sizeof buf));
        return vb_v_obj((vbobj)l);
    }
    if (!strcmp(name, "typekind")) return vb_v_l(i->coclass ? 5 : 4);   /* TKIND_COCLASS / TKIND_DISPATCH */
    if (!strcmp(name, "typekindstring")) return vb_v_s(vb_sascii(i->coclass ? "coclass" : "dispinterface"));
    if (!strcmp(name, "getmember")) {           /* GetMember(Index): a name or a DISPID */
        if (argc < 1) { vb_raise(449); return vb_v_empty(); }
        char nm[256] = "";
        if (vb_vartype(argv[0]) == VT_BSTR) {
            vb_i32 m = vb_mark();
            const char *s = vb_stoutf8(vb_v2s(argv[0]));
            size_t k = 0;
            for (; s[k] && k + 1 < sizeof nm; k++) nm[k] = (char)tolower((unsigned char)s[k]);
            nm[k] = 0;
            vb_release(m);
        }
        vb_i32 id = vb_vartype(argv[0]) == VT_BSTR ? 0 : vb_v2l(argv[0]);
        for (vb_i32 k = 0; k < c->nmembers; k++) {
            const vb_member *m = &c->members[k];
            if (!shown(m)) continue;
            if (*nm ? strcmp(m->name, nm) : member_id(c, m->name) != id) continue;
            tlimember *mi = (tlimember *)vb_onew(&CLS_MEMBER);
            if (mi) { mi->cls = c; mi->m = m; mi->kind = m->kind; }
            return vb_v_obj((vbobj)mi);
        }
        vb_raise(5);
        return vb_v_empty();
    }
    if (!strcmp(name, "guid")) return vb_v_s(vb_sascii("{00000000-0000-0000-0000-000000000000}"));
    if (!strcmp(name, "attributemask") || !strcmp(name, "helpcontext") || !strcmp(name, "typeinfonumber") ||
        !strcmp(name, "majorversion") || !strcmp(name, "minorversion")) return vb_v_l(0);
    if (!strcmp(name, "helpstring") || !strcmp(name, "helpfile")) return vb_v_s(vb_stmp(0));
    *found = 0;
    return vb_v_empty();
}
static vbvar lib_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    tlilib *l = (tlilib *)vb_oid(o);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "name")) return vb_v_s(vb_sfromutf8(l->name ? l->name : ""));
    *found = 0;
    return vb_v_empty();
}
static vbvar list_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    tlilist *l = (tlilist *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (!strcmp(name, "count")) return vb_v_l(l->n);
    if (!strcmp(name, "item")) {                /* 1 ... Count */
        if (argc < 1) { vb_raise(449); return vb_v_empty(); }
        vb_i32 i = vb_v2l(argv[0]);
        if (i < 1 || i > l->n) { vb_raise(9); return vb_v_empty(); }
        return vb_v_obj(l->items[i - 1]);
    }
    if (o->cls == &CLS_PARAMS && (!strcmp(name, "optionalcount") || !strcmp(name, "defaultcount"))) {
        vb_i32 n = 0;
        for (vb_i32 i = 0; i < l->n; i++) n += ((tliparam *)l->items[i])->optional;
        return vb_v_l(name[0] == 'o' ? n : 0);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- MemberInfo */
static vbvar member_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    tlimember *mi = (tlimember *)vb_oid(o);
    const vb_member *m = mi->m;
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "name")) return vb_v_s(vb_sfromutf8(m->pname ? m->pname : m->name));
    if (!strcmp(name, "memberid")) return vb_v_l(member_id(mi->cls, m->name));
    if (!strcmp(name, "invokekind")) return vb_v_l(mi->kind);   /* (VBM_ and INVOKE_ are the same bits) */
    if (!strcmp(name, "desckind")) return vb_v_l(1);             /* DESCKIND_FUNCDESC */
    if (!strcmp(name, "callconv")) return vb_v_l(4);             /* CC_STDCALL */
    if (!strcmp(name, "parameters")) {
        vb_i32 n = m->nparams;
        vbobj *items = (vbobj *)calloc((size_t)(n > 0 ? n : 1), sizeof(vbobj));
        for (vb_i32 i = 0; items && i < n; i++) {
            tliparam *p = (tliparam *)vb_onew(&CLS_PARAM);
            if (!p) break;
            p->i = i; p->optional = i >= n - m->nopt; p->vt = VT_VARIANT;
            vb_oset(&items[i], (vbobj)p);
        }
        return vb_v_obj(list_of(&CLS_PARAMS, items, n));
    }
    if (!strcmp(name, "returntype")) return vb_v_obj(new_vti(m->pname ? m->rvt : VT_VARIANT));
    if (!strcmp(name, "vtableoffset")) {
        for (vb_i32 i = 0; i < mi->cls->nmembers; i++) if (&mi->cls->members[i] == m) return vb_v_l(28 + 4 * i);
        return vb_v_l(0);
    }
    if (!strcmp(name, "attributemask") || !strcmp(name, "helpcontext")) return vb_v_l(0);
    if (!strcmp(name, "helpstring") || !strcmp(name, "helpfile")) return vb_v_s(vb_stmp(0));
    if (!strcmp(name, "value")) return vb_v_empty();
    *found = 0;
    return vb_v_empty();
}
static vbvar param_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    tliparam *p = (tliparam *)vb_oid(o);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "name")) {
        char buf[32];
        snprintf(buf, sizeof buf, "Param%d", (int)p->i + 1);
        return vb_v_s(vb_sascii(buf));
    }
    if (!strcmp(name, "optional")) return vb_v_bool(p->optional ? -1 : 0);
    if (!strcmp(name, "default")) return vb_v_bool(0);
    if (!strcmp(name, "flags")) return vb_v_l(p->optional ? 0x10 : 0);    /* PARAMFLAG_FOPT */
    if (!strcmp(name, "vartypeinfo")) return vb_v_obj(new_vti(p->vt));
    if (!strcmp(name, "defaultvalue")) return vb_v_empty();
    *found = 0;
    return vb_v_empty();
}
static vbvar vti_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    tlivti *v = (tlivti *)vb_oid(o);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "vartype")) return vb_v_l(v->vt);
    if (!strcmp(name, "pointerlevel") || !strcmp(name, "elementpointerlevel")) return vb_v_l(0);
    if (!strcmp(name, "isexternaltype")) return vb_v_bool(0);
    if (!strcmp(name, "typeinfo")) return vb_v_obj(0);
    *found = 0;
    return vb_v_empty();
}
