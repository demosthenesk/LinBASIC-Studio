/* mts.c - MTS / COM+ (Phase 40): the context of COM+ for the classes of an ActiveX DLL compiled into a program
 * (MTSTransactionMode), as a library application of COM+ gives it - ObjectContext, ObjectControl, Just-In-Time
 * activation, the transactions as votes (no real transactions: no resource manager takes part), SafeRef, the Shared
 * Property Manager, TransactionContext - and, on Windows, the context of COM+ itself for a COM server of LinBASIC
 * Studio that COM+ runs (GetObjectContext gives the ObjectContext of COM+ when the program has none of its own).
 *
 * What VB6 does under COM+ (oracle VB-TESTS/DEV-40, Win7, a library application):
 *   - every creatable class of the DLL is a configured component (MTSTransactionMode 0 and 1: NotSupported, 2:
 *     Required, 3: Supported, 4: RequiresNew), with Just-In-Time activation;
 *   - an object made from outside (CreateObject, New Lib.Class, ObjectContext.CreateInstance) has a context of its
 *     own: Class_Initialize runs in it, ObjectControl_Activate before its first call; SetComplete / SetAbort
 *     deactivate it when the call returns (ObjectControl_Deactivate, Class_Terminate) and the next call makes it
 *     again (Class_Initialize, Activate) - the variable of the client keeps the same object;
 *   - an object made inside the DLL with New shares the context of the code that made it;
 *   - the transaction belongs to its root: the root's deactivation ends it; a vote to abort of another object of it
 *     (SetAbort, or DisableCommit when it goes) dooms it, and the root's SetComplete then fails with
 *     mtsErrCtxAborted; when the client lets the root go, Deactivate runs in its transaction and Terminate in a new one;
 *   - IsSecurityEnabled is False, IsCallerInRole True, Count 0, Item error 5, CanBePooled is not called.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include <time.h>
#include <ctype.h>
#ifndef _WIN32
#include <unistd.h>
#include <pwd.h>
#endif

int vb_mts_count;                               /* objects with a context (object.c looks at it first) */

#define IID_OBJECTCONTROL "{7DC41850-0C31-11D0-8B79-00AA00B8A790}"
enum { E_CTX_ABORTED = (vb_i32)0x8004E002, E_CTX_NOTRANSACTION = (vb_i32)0x8004E027 };

/* ---------------------------------------------------------------- the model */
typedef struct mtx { int refs; char id[40]; int doomed, ended; } mtx;          /* a transaction */
typedef struct mact { int refs; char id[40]; } mact;                           /* an activity */
typedef struct mobj mobj;
typedef struct mctx { int refs; char id[40]; mact *act; mtx *tx; mobj *owner; } mctx;
struct mobj {
    vbobj o; int attr;                          /* 1 NotSupported, 2 Supported, 3 Required, 4 RequiresNew */
    mctx *ctx;
    int active, destroyed, done, consistent, root, ctl;
};

static unsigned long long rnd_state;
static void new_guid(char *out)
{
    if (!rnd_state) rnd_state = (unsigned long long)time(0) * 0x9E3779B97F4A7C15ull ^ (unsigned long long)(size_t)out;
    unsigned char b[16];
    for (int i = 0; i < 16; i++) {
        rnd_state ^= rnd_state << 13; rnd_state ^= rnd_state >> 7; rnd_state ^= rnd_state << 17;
        b[i] = (unsigned char)(rnd_state >> 24);
    }
    b[6] = (unsigned char)((b[6] & 0x0F) | 0x40); b[8] = (unsigned char)((b[8] & 0x3F) | 0x80);
    sprintf(out, "{%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X}", b[0], b[1], b[2], b[3],
            b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
}
static mtx *tx_new(void) { mtx *t = calloc(1, sizeof *t); t->refs = 1; new_guid(t->id); return t; }
static mtx *tx_ref(mtx *t) { if (t) t->refs++; return t; }
static void tx_unref(mtx *t) { if (t && --t->refs <= 0) free(t); }
static mact *act_new(void) { mact *a = calloc(1, sizeof *a); a->refs = 1; new_guid(a->id); return a; }
static mact *act_ref(mact *a) { if (a) a->refs++; return a; }
static void act_unref(mact *a) { if (a && --a->refs <= 0) free(a); }
static mctx *ctx_ref(mctx *c) { if (c) c->refs++; return c; }
static void ctx_unref(mctx *c)
{
    if (c && --c->refs <= 0) { tx_unref(c->tx); act_unref(c->act); free(c); }
}
static void ctx_settx(mctx *c, mtx *t) { mtx *old = c->tx; c->tx = tx_ref(t); tx_unref(old); }
static int tx_live(mctx *c) { return c && c->tx && !c->tx->ended; }

/* the objects with a context, and the contexts the calls are in */
static mobj **objs;
static int nobjs, capobjs;
static mctx *stack[256];
static int depth;
static mctx *cur(void) { return depth ? stack[(depth > 256 ? 256 : depth) - 1] : 0; }
static void push(mctx *c) { if (depth < 256) stack[depth] = c; depth++; }
static void pop(void) { if (depth > 0) depth--; }
static mobj *find(vbobj o)
{
    o = vb_oid(o);
    for (int i = 0; i < nobjs; i++) if (objs[i]->o == o) return objs[i];
    return 0;
}

/* ObjectControl of the object (Implements ObjectControl): its Activate / Deactivate */
static void control(mobj *m, const char *what)
{
    vb_mts_trace("control %s", what);
    if (!m->ctl) return;
    const vb_comvt *cv = vb_comvt_find(m->o, IID_OBJECTCONTROL);
    if (!cv) return;
    for (vb_i32 k = 0; k < cv->nslots; k++)
        if (cv->slots[k].fn && !strcmp(cv->slots[k].name, what)) {
            void *st = vb_err_stash();
            vb_i32 mk = vb_mark();
            cv->slots[k].fn(m->o, 0, 0);
            vb_release(mk);
            vb_errpend = 0;                     /* (an error there does not reach the caller) */
            vb_err_unstash(st);
            return;
        }
}

/* the transaction of a context made by a creator (attr: the component's) */
static void ctx_tx(mobj *m, mctx *creator)
{
    mtx *t = 0;
    m->root = 0;
    switch (m->attr) {
    case 3: if (tx_live(creator)) t = creator->tx; else { t = tx_new(); m->root = 1; } break;
    case 4: t = tx_new(); m->root = 1; break;
    case 2: if (tx_live(creator)) t = creator->tx; break;
    default: break;
    }
    if (m->root) { ctx_settx(m->ctx, t); tx_unref(t); }
    else ctx_settx(m->ctx, t);
}

/* Class_Initialize again in place: the object the client keeps is made anew (Just-In-Time activation) */
static void reinit(mobj *m)
{
    if (!m->destroyed) return;
    if (!tx_live(m->ctx)) {                     /* its transaction ended: a new one where the component needs one */
        mtx *t = 0;
        m->root = 0;
        if (m->attr == 3 || m->attr == 4) { t = tx_new(); m->root = 1; }
        ctx_settx(m->ctx, t);
        tx_unref(t);
    }
    m->destroyed = 0; m->active = 0;
    push(m->ctx);
    void *st = vb_err_stash();
    vb_i32 mk = vb_mark();
    if (m->o->cls->init) m->o->cls->init(m->o);
    vb_release(mk);
    vb_errpend = 0;
    vb_err_unstash(st);
    pop();
}

/* the end of a transaction whose root goes (ok: its root voted to commit) */
static int tx_end(mobj *m)
{
    mctx *c = m->ctx;
    if (!c->tx || c->tx->ended) return 0;
    if (!m->root) {                             /* a vote of another object of the transaction */
        if (!m->consistent) c->tx->doomed = 1;
        return 0;
    }
    c->tx->ended = 1;
    return m->consistent && c->tx->doomed;      /* the root wanted to commit, the transaction aborted */
}

/* Deactivate, Class_Terminate, the fields: the object waits for its next call */
static void deactivate(mobj *m)
{
    push(m->ctx);
    if (m->active) control(m, "deactivate");
    m->active = 0;
    void *st = vb_err_stash();
    vb_i32 mk = vb_mark();
    vbobj o = m->o;
    o->refs++;
    if (o->cls->term) o->cls->term(o);
    if (o->cls->clear) o->cls->clear(o);
    memset((char *)o + sizeof(vbobjh), 0, (size_t)o->cls->size - sizeof(vbobjh));
    o->refs--;
    vb_release(mk);
    vb_errpend = 0;
    vb_err_unstash(st);
    m->destroyed = 1;
    pop();
}

/* ---------------------------------------------------------------- what object.c and component.c call */
/* New of a configured class (component.c): its context, Class_Initialize in it */
vbobj vb_mts_new(const vb_class *cls, int attr)
{
    mctx *creator = cur();
    mobj *m = calloc(1, sizeof *m);
    m->attr = attr;
    m->ctx = calloc(1, sizeof *m->ctx);
    m->ctx->refs = 1;
    new_guid(m->ctx->id);
    m->ctx->act = creator && creator->act ? act_ref(creator->act) : act_new();
    m->ctx->owner = m;
    m->consistent = 1;
    ctx_tx(m, creator);
    if (nobjs == capobjs) { capobjs = capobjs ? 2 * capobjs : 16; objs = realloc(objs, sizeof *objs * (size_t)capobjs); }
    objs[nobjs++] = m;
    vb_mts_count = nobjs;
    push(m->ctx);
    vbobj o = (vbobj)calloc(1, (size_t)cls->size);
    if (!o) { pop(); vb_raise(7); return 0; }
    o->cls = cls; o->refs = 1;
    m->o = o;
    vb_otmp(o);
    m->ctl = vb_comvt_find(o, IID_OBJECTCONTROL) != 0;
    if (cls->init) cls->init(o);
    pop();
    return o;
}

/* a call into an object (late binding, object.c): through its context */
vbvar vb_mts_call(vbobj o, vb_thunk fn, vb_i32 argc, vbvar *argv)
{
    mobj *m = find(o);
    if (!m || cur() == m->ctx) return fn(o, argc, argv);
    if (m->destroyed) reinit(m);
    push(m->ctx);
    if (!m->active) {
        m->active = 1; m->done = 0; m->consistent = 1;
        control(m, "activate");
    }
    vbvar r = vb_v_empty();
    if (!vb_errpend) r = fn(o, argc, argv);
    int failed = vb_errpend;
    if (m->done && !m->destroyed) {
        pop();
        int aborted;
        {
            void *st = vb_err_stash();
            deactivate(m);
            aborted = tx_end(m);
            vb_err_unstash(st);
        }
        if (aborted && !failed) {
            /* mtsErrCtxAborted, without a description of its own: VB6's client asks the object for one, which makes
               the object again (its Class_Initialize before the error comes back) */
            reinit(m);
            vb_raise_full(E_CTX_ABORTED, vb_stmp(0), vb_sfromutf8("Method '~' of object '~' failed"));
            return vb_v_empty();
        }
        return r;
    }
    pop();
    return r;
}

/* the last reference goes (object.c): 2 nothing left to do (deactivated), 1 Terminate done here, 0 not ours */
int vb_mts_release(vbobj o)
{
    mobj *m = find(o);
    if (!m) return 0;
    int i = 0;
    while (i < nobjs && objs[i] != m) i++;
    memmove(objs + i, objs + i + 1, sizeof *objs * (size_t)(nobjs - i - 1));
    nobjs--;
    vb_mts_count = nobjs;
    int rc = 2;
    if (!m->destroyed) {
        push(m->ctx);
        if (m->active) control(m, "deactivate");
        m->active = 0;
        pop();
        tx_end(m);
        if (m->root && (m->attr == 3 || m->attr == 4)) {   /* Terminate in a transaction of its own */
            mtx *t = tx_new();
            ctx_settx(m->ctx, t);
            tx_unref(t);
        }
        push(m->ctx);
        void *st = vb_err_stash();
        if (o->cls->term) o->cls->term(o);
        vb_errpend = 0;
        vb_err_unstash(st);
        pop();
        rc = 1;
    }
    m->ctx->owner = 0;
    ctx_unref(m->ctx);
    free(m);
    return rc;
}

/* ---------------------------------------------------------------- the objects of the library */
typedef struct octx { vbobjh h; mctx *c; } octx;      /* ObjectContext, ContextInfo, SecurityProperty ... */
static void octx_clear(vbobj o) { octx *x = (octx *)o; ctx_unref(x->c); x->c = 0; }
static vbvar retobj(vbobj o) { return vb_vtmp(vb_v_obj(o)); }
static vbvar ret_new(const vb_class *cls, mctx *c)
{
    vbobj o = vb_onew(cls);
    if (!o) return vb_v_empty();
    ((octx *)o)->c = ctx_ref(c);
    return retobj(o);
}
static void raise_hr(vb_i32 hr) { vb_raise_full(hr, vb_stmp(0), vb_sfromutf8("Method '~' of object '~' failed")); }

static const char *user_name(void)
{
    static char buf[1024];
#ifdef _WIN32
    const char *d = getenv("USERDOMAIN"), *u = getenv("USERNAME");
    snprintf(buf, sizeof buf, "%s\\%s", d ? d : "", u ? u : "");
#else
    char host[256] = "";
    gethostname(host, sizeof host - 1);
    char *dot = strchr(host, '.');
    if (dot) *dot = 0;
    const char *u = getenv("USER");
    if (!u || !*u) { struct passwd *pw = getpwuid(getuid()); u = pw ? pw->pw_name : ""; }
    snprintf(buf, sizeof buf, "%s\\%s", host, u);
#endif
    return buf;
}

extern const vb_class vb_cls_mts_context, vb_cls_mts_info, vb_cls_mts_security, vb_cls_mts_callctx;
static vbobj ctx_object(mctx *c)
{
    vbobj o = vb_onew(&vb_cls_mts_context);
    if (o) ((octx *)o)->c = ctx_ref(c);
    return o;
}

/* ObjectContext.CreateInstance, TransactionContext.CreateInstance: CreateObject in that context */
static vbvar create_in(mctx *c, vbvar progid)
{
    vb_mts_trace("CreateInstance (own context)");
    vbs id = vb_v2s(progid);
    if (vb_errpend) return vb_v_empty();
    push(c);
    vbobj o = vb_createobject(id, vb_v_missing());
    pop();
    if (vb_errpend || !o) return vb_v_empty();
    return retobj(o);
}

static vbvar context_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    mctx *c = ((octx *)vb_oid(o))->c;
    mobj *m = c ? c->owner : 0;
    (void)kind;
    *found = 1;
    if (!strcmp(name, "createinstance")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return create_in(c, argv[0]);
    }
    if (!strcmp(name, "setcomplete")) { if (m) { m->done = 1; m->consistent = 1; } return vb_v_empty(); }
    if (!strcmp(name, "setabort")) { if (m) { m->done = 1; m->consistent = 0; } return vb_v_empty(); }
    if (!strcmp(name, "enablecommit")) { if (m) { m->done = 0; m->consistent = 1; } return vb_v_empty(); }
    if (!strcmp(name, "disablecommit")) { if (m) { m->done = 0; m->consistent = 0; } return vb_v_empty(); }
    if (!strcmp(name, "isintransaction")) return vb_v_bool(tx_live(c) ? -1 : 0);
    if (!strcmp(name, "issecurityenabled")) return vb_v_bool(0);
    if (!strcmp(name, "iscallerinrole")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return vb_v_bool(-1);                   /* (security is not enabled: always True) */
    }
    if (!strcmp(name, "count")) return vb_v_l(0);
    if (!strcmp(name, "item")) { vb_raise(5); return vb_v_empty(); }
    if (!strcmp(name, "_newenum")) return retobj(vb_onew(&vb_cls_mts_callctx));
    if (!strcmp(name, "security")) return ret_new(&vb_cls_mts_security, c);
    if (!strcmp(name, "contextinfo")) return ret_new(&vb_cls_mts_info, c);
    /* IContextState */
    if (!strcmp(name, "setdeactivateonreturn")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (m) m->done = vb_v2bool(argv[0]) != 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "getdeactivateonreturn")) {
        if (argc >= 1) vb_vset(&argv[0], vb_v_bool(m && m->done ? -1 : 0));
        return vb_v_empty();
    }
    if (!strcmp(name, "setmytransactionvote")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (m) m->consistent = vb_v2l(argv[0]) == 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "getmytransactionvote")) {
        if (argc >= 1) vb_vset(&argv[0], vb_v_l(m && !m->consistent ? 1 : 0));
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

static vbvar info_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    mctx *c = ((octx *)vb_oid(o))->c;
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "isintransaction")) return vb_v_bool(tx_live(c) ? -1 : 0);
    if (!strcmp(name, "gettransactionid")) {
        if (!tx_live(c)) { raise_hr(E_CTX_NOTRANSACTION); return vb_v_empty(); }
        return vb_v_s(vb_sfromutf8(c->tx->id));
    }
    if (!strcmp(name, "gettransaction")) {
        if (!tx_live(c)) { raise_hr(E_CTX_NOTRANSACTION); return vb_v_empty(); }
        return vb_v_obj(0);                     /* (no ITransaction: there is no transaction manager) */
    }
    if (!strcmp(name, "getactivityid")) return vb_v_s(vb_sfromutf8(c->act ? c->act->id : ""));
    if (!strcmp(name, "getcontextid")) return vb_v_s(vb_sfromutf8(c->id));
    if (!strcmp(name, "getpartitionid")) return vb_v_s(vb_sfromutf8("{41E90F3E-56C1-4633-81C3-6E8BAC8BDD70}"));
    if (!strcmp(name, "getapplicationid") || !strcmp(name, "getapplicationinstanceid")) {
        static char app[40], inst[40];
        if (!app[0]) { new_guid(app); new_guid(inst); }
        return vb_v_s(vb_sfromutf8(name[14] ? inst : app));
    }
    *found = 0;
    return vb_v_empty();
}

static vbvar security_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "getdirectcallername") || !strcmp(name, "getdirectcreatorname") ||
        !strcmp(name, "getoriginalcallername") || !strcmp(name, "getoriginalcreatorname"))
        return vb_v_s(vb_sfromutf8(user_name()));
    *found = 0;
    return vb_v_empty();
}

/* SecurityCallContext (and the empty enumeration of ObjectContext) */
static vb_i32 none_count(vbobj o) { (void)o; return 0; }
static vbvar none_item(vbobj o, vb_i32 i) { (void)o; (void)i; return vb_v_empty(); }
static vbvar callctx_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "count")) return vb_v_l(0);
    if (!strcmp(name, "item")) { vb_raise(5); return vb_v_empty(); }
    if (!strcmp(name, "iscallerinrole") || !strcmp(name, "isuserinrole")) return vb_v_bool(-1);
    if (!strcmp(name, "issecurityenabled")) return vb_v_bool(0);
    if (!strcmp(name, "_newenum")) return retobj(o);
    *found = 0;
    return vb_v_empty();
}

#define FB(f) 0, 0, 0, f
const vb_class vb_cls_mts_context = { "ObjectContext", sizeof(octx), 0, 0, octx_clear, 0, 0, "item", FB(context_member) };
const vb_class vb_cls_mts_info = { "ContextInfo", sizeof(octx), 0, 0, octx_clear, 0, 0, 0, FB(info_member) };
const vb_class vb_cls_mts_security = { "SecurityProperty", sizeof(octx), 0, 0, octx_clear, 0, 0, 0, FB(security_member) };
const vb_class vb_cls_mts_callctx = { "ISecurityCallContext", sizeof(octx), 0, 0, octx_clear, 0, 0, "item",
                                      none_count, none_item, 0, callctx_member };

/* ---------------------------------------------------------------- AppServer: GetObjectContext, SafeRef */
/* LINBASIC_MTS_TRACE=<file>: what the context of COM+ does, for the developers of LinBASIC Studio */
void vb_mts_trace(const char *fmt, ...)
{
    static int on = -1;
    static const char *path;
    if (on < 0) { path = getenv("LINBASIC_MTS_TRACE"); on = path && *path; }
    if (!on) return;
    FILE *f = fopen(path, "a");
    if (!f) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

#ifdef _WIN32
/* the ObjectContext of COM+ itself (a COM server of LinBASIC Studio that COM+ runs), or Nothing */
static vbobj real_context(void)
{
    static vbobj as;
    static int tried;
    vb_mts_trace("real_context: begin (AppServer %s)", as ? "kept" : "new");
    if (!as && !tried) {
        tried = 1;
        vb_i32 mk = vb_mark();
        int found = 0;
        vbobj o = vb_com_create("MTxAS.AppServer.1", vb_v_missing(), &found);
        if (vb_errpend) vb_errpend = 0;
        else if (o) { vb_oaddref(o); as = o; }
        vb_release(mk);
    }
    if (!as) return 0;
    vbvar r = vb_late_o(as, "getobjectcontext", VBM_METHOD, 0, 0);
    if (vb_errpend) { vb_errpend = 0; vb_mts_trace("real_context: error"); return 0; }
    vbobj c = r.vt == VT_DISPATCH ? r.u.o : 0;
    if (c) {
        vbvar ci = vb_late_o(c, "contextinfo", VBM_GET, 0, 0);
        vbvar id = vb_errpend || ci.vt != VT_DISPATCH ? vb_v_empty() : vb_late_o(ci.u.o, "getcontextid", VBM_METHOD, 0, 0);
        vb_errpend = 0;
        vb_mts_trace("real_context: %s", id.vt == VT_BSTR ? vb_stoutf8(id.u.s) : "?");
    } else vb_mts_trace("real_context: Nothing");
    return c;
}
#endif

/* (Windows) the code runs in a context of COM+ itself: CreateObject of the server's own classes goes through COM, so
   that COM+ gives the new object its context (scripting.c) */
int vb_mts_real(void)
{
#ifdef _WIN32
    if (cur()) return 0;
    vbobj c = real_context();
    return c != 0;
#else
    return 0;
#endif
}

vbobj vb_mts_getobjectcontext(void)
{
    mctx *c = cur();
    if (c) return ctx_object(c);
#ifdef _WIN32
    return real_context();
#else
    return 0;
#endif
}

static vbvar appserver_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind;
    *found = 1;
    if (!strcmp(name, "getobjectcontext")) {
        vbobj c = vb_mts_getobjectcontext();
        return c ? retobj(c) : vb_v_obj(0);
    }
    if (!strcmp(name, "saferef")) {             /* (VB6's own objects: the same reference) */
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        return vb_vtmp(argv[0]);
    }
    if (!strcmp(name, "recyclesurrogate")) return vb_v_empty();
    if (!strcmp(name, "getsecuritycallcontext")) {   /* GetSecurityCallContextAppObject */
        if (!cur()) return vb_v_obj(0);
        return ret_new(&vb_cls_mts_callctx, cur());
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class cls_appserver = { "IMTxAS", sizeof(vbobjh), 0, 0, 0, 0, 0, 0, FB(appserver_member) };
static const vb_class cls_secappobj = { "IGetSecurityCallContext", sizeof(vbobjh), 0, 0, 0, 0, 0, 0,
                                        FB(appserver_member) };
const vb_class *vb_mts_appserver_class(void) { return &cls_appserver; }
const vb_class *vb_mts_secappobj_class(void) { return &cls_secappobj; }

/* ---------------------------------------------------------------- TransactionContext */
typedef struct otxc { vbobjh h; mctx *c; vbobj real; } otxc;
static void txc_init(vbobj o)
{
    otxc *t = (otxc *)o;
    t->c = calloc(1, sizeof *t->c);
    t->c->refs = 1;
    new_guid(t->c->id);
    t->c->act = act_new();
    t->c->tx = tx_new();
}
static void txc_clear(vbobj o)
{
    otxc *t = (otxc *)o;
    ctx_unref(t->c); t->c = 0;
    vb_ofree(&t->real);
}
/* Commit / Abort: the objects of its transaction are deactivated, the transaction ends */
static int txc_end(otxc *t)
{
    mtx *tx = t->c->tx;
    if (!tx || tx->ended) return 0;
    for (int i = 0; i < nobjs; i++) {
        mobj *m = objs[i];
        if (m->ctx->tx == tx && !m->destroyed) {
            if (!m->consistent) tx->doomed = 1;
            deactivate(m);
        }
    }
    tx->ended = 1;
    return tx->doomed;
}
static vbvar txc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    otxc *t = (otxc *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (!strcmp(name, "createinstance")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
#ifdef _WIN32
        /* a class that is no component of the program: the TransactionContext of COM+ makes it */
        {
            vbs id = vb_v2s(argv[0]);
            char *u = vb_stoutf8(id), low[256];
            int k = 0, f = 0;
            for (; u && u[k] && k < 255; k++) low[k] = (char)tolower((unsigned char)u[k]);
            low[k] = 0;
            extern int vb_component_has(const char *low);
            f = vb_component_has(low);
            if (!f) {
                if (!t->real) {
                    int fd = 0;
                    vbobj r = vb_com_create("TxCtx.TransactionContext", vb_v_missing(), &fd);
                    if (vb_errpend) return vb_v_empty();
                    if (!r) { vb_raise(429); return vb_v_empty(); }
                    vb_oset(&t->real, r);
                }
                return vb_late_o(t->real, "createinstance", VBM_METHOD, argc, argv);
            }
        }
#endif
        return create_in(t->c, argv[0]);
    }
    if (!strcmp(name, "commit") || !strcmp(name, "abort")) {
        if (t->real) {
            vbvar r = vb_late_o(t->real, name, VBM_METHOD, 0, 0);
            if (vb_errpend) return vb_v_empty();
            (void)r;
        }
        int doomed = txc_end(t);
        if (doomed && name[0] == 'c') raise_hr(E_CTX_ABORTED);
        /* a new transaction for what it makes next */
        mtx *n = tx_new();
        ctx_settx(t->c, n);
        tx_unref(n);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class cls_txctx = { "ITransactionContext", sizeof(otxc), txc_init, 0, txc_clear, 0, 0, 0,
                                    FB(txc_member) };
const vb_class *vb_mts_txctx_class(void) { return &cls_txctx; }

/* ---------------------------------------------------------------- the Shared Property Manager (process-wide) */
typedef struct sprop { char *name; vbvar v; } sprop;
typedef struct sgroup { char *name; vb_i32 iso, rel; sprop *p; int n; } sgroup;
static sgroup *groups;
static int ngroups;
typedef struct ospm { vbobjh h; int g, p; } ospm;   /* the manager (g -1), a group (p -1), a property */
static const vb_class cls_spm_mgr, cls_spm_group, cls_spm_prop;
static int name_eq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}
static vbvar spm_obj(const vb_class *cls, int g, int p)
{
    vbobj o = vb_onew(cls);
    if (!o) return vb_v_empty();
    ((ospm *)o)->g = g; ((ospm *)o)->p = p;
    return retobj(o);
}
static int group_find(const char *n) { for (int i = 0; i < ngroups; i++) if (name_eq(groups[i].name, n)) return i; return -1; }
static int prop_find(sgroup *g, const char *n) { for (int i = 0; i < g->n; i++) if (name_eq(g->p[i].name, n)) return i; return -1; }
static int prop_add(sgroup *g, const char *n)
{
    g->p = realloc(g->p, sizeof *g->p * (size_t)(g->n + 1));
    g->p[g->n].name = strdup(n);
    g->p[g->n].v = vb_v_empty();
    return g->n++;
}
static vbvar spm_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    ospm *s = (ospm *)vb_oid(o);
    *found = 1;
    if (o->cls == &cls_spm_mgr) {
        if (!strcmp(name, "createpropertygroup")) {
            if (argc < 4) { vb_raise(450); return vb_v_empty(); }
            char *n = strdup(vb_stoutf8(vb_v2s(argv[0])));
            if (vb_errpend) { free(n); return vb_v_empty(); }
            int g = group_find(n), ex = g >= 0;
            if (!ex) {
                groups = realloc(groups, sizeof *groups * (size_t)(ngroups + 1));
                g = ngroups++;
                memset(&groups[g], 0, sizeof groups[g]);
                groups[g].name = n;
                groups[g].iso = vb_v2l(argv[1]); groups[g].rel = vb_v2l(argv[2]);
            } else free(n);
            vb_vset(&argv[1], vb_v_l(groups[g].iso));
            vb_vset(&argv[2], vb_v_l(groups[g].rel));
            vb_vset(&argv[3], vb_v_bool(ex ? -1 : 0));
            return spm_obj(&cls_spm_group, g, -1);
        }
        if (!strcmp(name, "group")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            int g = group_find(vb_stoutf8(vb_v2s(argv[0])));
            if (g < 0) { vb_raise(5); return vb_v_empty(); }
            return spm_obj(&cls_spm_group, g, -1);
        }
        if (!strcmp(name, "_newenum")) return retobj(vb_onew(&vb_cls_mts_callctx));
    } else if (o->cls == &cls_spm_group) {
        sgroup *g = &groups[s->g];
        int bypos = !strcmp(name, "createpropertybyposition") || !strcmp(name, "propertybyposition");
        if (!strcmp(name, "createproperty") || !strcmp(name, "createpropertybyposition")) {
            if (argc < 2) { vb_raise(450); return vb_v_empty(); }
            char n[64];
            if (bypos) snprintf(n, sizeof n, "\001%d", (int)vb_v2l(argv[0]));
            else snprintf(n, sizeof n, "%s", vb_stoutf8(vb_v2s(argv[0])));
            if (vb_errpend) return vb_v_empty();
            int p = prop_find(g, n), ex = p >= 0;
            if (!ex) p = prop_add(g, n);
            vb_vset(&argv[1], vb_v_bool(ex ? -1 : 0));
            return spm_obj(&cls_spm_prop, s->g, p);
        }
        if (!strcmp(name, "property") || !strcmp(name, "propertybyposition")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            char n[64];
            if (bypos) snprintf(n, sizeof n, "\001%d", (int)vb_v2l(argv[0]));
            else snprintf(n, sizeof n, "%s", vb_stoutf8(vb_v2s(argv[0])));
            int p = prop_find(g, n);
            if (p < 0) { vb_raise(5); return vb_v_empty(); }
            return spm_obj(&cls_spm_prop, s->g, p);
        }
    } else {
        if (!strcmp(name, "value")) {
            sprop *p = &groups[s->g].p[s->p];
            if (kind == VBM_LET || kind == VBM_SET) {
                if (argc < 1) { vb_raise(450); return vb_v_empty(); }
                vb_vset(&p->v, argv[argc - 1]);
                return vb_v_empty();
            }
            return vb_vtmp(p->v);
        }
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class cls_spm_mgr = { "ISharedPropertyGroupManager", sizeof(ospm), 0, 0, 0, 0, 0, 0, FB(spm_member) };
static const vb_class cls_spm_group = { "ISharedPropertyGroup", sizeof(ospm), 0, 0, 0, 0, 0, 0, FB(spm_member) };
static const vb_class cls_spm_prop = { "ISharedProperty", sizeof(ospm), 0, 0, 0, 0, 0, "value", FB(spm_member) };
const vb_class *vb_mts_spm_class(void) { return &cls_spm_mgr; }

/* TypeOf x Is / Set x = o with x As ObjectContext, ContextInfo ...: the interfaces of the objects above (com.c) */
int vb_mts_iid(vbobj o, const char *iid)
{
    static const struct { const vb_class *cls; const char *iid; } t[] = {
        { &vb_cls_mts_context, "{74C08646-CEDB-11CF-8B49-00AA00B8A790}" },   /* ObjectContext */
        { &vb_cls_mts_context, "{51372AE0-CAE7-11CF-BE81-00AA00A2FA25}" },   /* IObjectContext */
        { &vb_cls_mts_context, "{3C05E54B-A42A-11D2-AFC4-00C04F8EE1C4}" },   /* IContextState */
        { &vb_cls_mts_context, "{75B52DDB-E8ED-11D1-93AD-00AA00BA3258}" },   /* IObjectContextInfo */
        { &vb_cls_mts_info, "{19A5A02C-0AC8-11D2-B286-00C04F8EF934}" },      /* ContextInfo */
        { &vb_cls_mts_info, "{C99D6E75-2375-11D4-8331-00C04F605588}" },      /* ContextInfo2 */
        { &vb_cls_mts_security, "{E74A7215-014D-11D1-A63C-00A0C911B4E0}" },  /* SecurityProperty */
        { &vb_cls_mts_callctx, "{CAFC823E-B441-11D1-B82B-0000F8757E2A}" },   /* ISecurityCallContext */
        { &cls_appserver, "{74C08641-CEDB-11CF-8B49-00AA00B8A790}" },        /* IMTxAS */
        { &cls_secappobj, "{CAFC823F-B441-11D1-B82B-0000F8757E2A}" },        /* IGetSecurityCallContext */
        { &cls_txctx, "{7999FC21-D3C6-11CF-ACAB-00A024A55AEF}" },            /* ITransactionContext */
        { &cls_txctx, "{7999FC22-D3C6-11CF-ACAB-00A024A55AEF}" },            /* ITransactionContextEx */
        { &cls_spm_mgr, "{2A005C0D-A5DE-11CF-9E66-00AA00A3F464}" },          /* ISharedPropertyGroupManager */
        { &cls_spm_group, "{2A005C07-A5DE-11CF-9E66-00AA00A3F464}" },        /* ISharedPropertyGroup */
        { &cls_spm_prop, "{2A005C01-A5DE-11CF-9E66-00AA00A3F464}" },         /* ISharedProperty */
    };
    o = vb_oid(o);
    if (!o || !iid) return 0;
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++) {
        if (o->cls != t[i].cls) continue;
        const char *a = t[i].iid, *b = iid;
        while (*a && *b && toupper((unsigned char)*a) == toupper((unsigned char)*b)) { a++; b++; }
        if (!*a && !*b) return 1;
    }
    return 0;
}

/* CreateObject("TxCtx.TransactionContext") ... (scripting.c): the classes of the library by their ProgIDs */
const vb_class *vb_mts_progid(const char *low)
{
    if (!strcmp(low, "txctx.transactioncontext") || !strcmp(low, "txctx.transactioncontextex")) return &cls_txctx;
    if (!strcmp(low, "mtxspm.sharedpropertygroupmanager")) return &cls_spm_mgr;
    if (!strcmp(low, "mtxas.appserver")) return &cls_appserver;
    return 0;
}
