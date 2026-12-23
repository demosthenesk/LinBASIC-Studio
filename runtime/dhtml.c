/* dhtml.c - DHTML Applications (the DHTML Page designer of VB6) for LinBASIC Studio, Phase 61: the runtime object
 * of a page (what VB6's MSHtmPgr.dll, the DHTMLPage runtime, is to the class of a designer).
 *
 * The class lbvc makes of a DHTML Page designer (compiler/lbvc/designers.py dhtml_source) holds one of these
 * (lb_dhtml_new(Me, definition)): Document, BaseWindow and DHTMLEvent of the page, its elements by their ID
 * (lb_el), and the page's life. Its host - Internet Explorer on Windows (dhtmlsrv.c: the DLL's object in the page)
 * or LinBASIC Studio's own on Linux (forms/dhtml.inc: the page on Qt WebEngine) - gives it the document and the
 * window (vb_dhtml_attach), fires its events into the class (vb_dhtml_fire: Load, Unload, the events of the
 * elements, of the document and of the window, by the class's lb_dhevent) and takes them back (vb_dhtml_detach).
 * As VB6 in Internet Explorer 11 (oracle VB-TESTS/DEV-61, t1 - t4):
 *   - Load comes when the page makes the object (the elements after it are not there yet: error 424);
 *   - an element that is not (yet) in the page: error 424 "Object required"; DHTMLEvent outside an event: 13;
 *   - an event procedure that is a Function and returns False cancels what the browser does then (any of them on
 *     the way up: the element's, its parents', the document's);
 *   - an error the procedure does not handle: VB6's box "Run-time error" (App.Title), and the project's pages get
 *     no more events (the browser goes on).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifdef _WIN32
#include <windows.h>
#define VB_WINDOWS_VT
#endif
#include "vbrt_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);   /* core.c */
void vb_err_clear_pending(void);

vb_dhtml_backend vb_dhtml_be;                           /* the host's: the box of an error (forms runtime) */
static int dh_dead;                                     /* an error was not handled: no more events */
static int dh_tokens;

typedef struct dhobj {
    vbobjh h;
    vbobj owner;                                        /* the class of the designer (weak: it holds this) */
    vbobj doc, win;
    char *id, *name, *handlers;                         /* handlers: "target|event|f\n" lines (f: a Function) */
    int async, token, loaded, closed, inev;
    vbobj ev[16];                                       /* the event objects of the events now (dhtmlsrv.c) */
    int nev;
} dhobj;
extern const vb_class vb_cls_dhtmlpage;

static FILE *dh_fp;
static void dht(const char *fmt, ...)
{
    static int checked;
    if (!checked) { checked = 1; const char *e = getenv("VBRT_DHTML_LOG"); if (e && *e) dh_fp = fopen(e, "a"); }
    if (!dh_fp) return;
    va_list ap; va_start(ap, fmt); vfprintf(dh_fp, fmt, ap); va_end(ap);
    fputc('\n', dh_fp); fflush(dh_fp);
}
void vb_dhtml_trace(const char *s) { dht("%s", s); }

static vbvar ret_obj(vbobj o) { if (o) vb_oaddref(o); return vb_vtmp(vb_v_obj(o)); }

/* lb_dhtml_new(Me, definition): "P|name|id|async" then "H|target|event|f" lines (\n between them) */
vbobj vb_dhtml_new(vbobj owner, vbs def)
{
    vbobj o = vb_onew(&vb_cls_dhtmlpage);
    dhobj *d = (dhobj *)o;
    d->owner = owner;
    d->token = ++dh_tokens;
    char *s = strdup(vb_stoutf8(def));
    size_t hl = 0, hcap = 256;
    d->handlers = (char *)calloc(1, hcap);
    for (char *line = strtok(s, "\n"); line; line = strtok(0, "\n")) {
        char *f[5] = { 0 }; int nf = 0;
        for (char *p = line; nf < 5;) {
            f[nf++] = p;
            char *bar = strchr(p, '|');
            if (!bar) break;
            *bar = 0; p = bar + 1;
        }
        if (f[0][0] == 'P' && nf >= 4) {
            d->name = strdup(f[1]); d->id = strdup(f[2]); d->async = atoi(f[3]);
        } else if (f[0][0] == 'H' && nf >= 4) {
            size_t n = strlen(f[1]) + strlen(f[2]) + strlen(f[3]) + 4;
            while (hl + n + 1 > hcap) { hcap *= 2; d->handlers = (char *)realloc(d->handlers, hcap); }
            hl += (size_t)sprintf(d->handlers + hl, "%s|%s|%s\n", f[1], f[2], f[3]);
        }
    }
    free(s);
    if (!d->name) d->name = strdup("");
    if (!d->id) d->id = strdup("");
    dht("new page %s (id %s, token %d)", d->name, d->id, d->token);
    return o;
}

static dhobj *dh_of(vbobj o)
{
    o = vb_oid(o);
    return o && o->cls == &vb_cls_dhtmlpage ? (dhobj *)o : 0;
}
/* the runtime object of a designer class (its lb_inner) or of the runtime object itself */
vbobj vb_dhtml_page(vbobj inst)
{
    if (!inst) return 0;
    if (dh_of(inst)) return vb_oid(inst);
    vbvar r = vb_late_o(inst, "lb_inner", VBM_GET, 0, 0);
    if (vb_errpend) { vb_err_clear_pending(); return 0; }
    vbobj p = r.vt == VT_DISPATCH ? r.u.o : 0;
    return dh_of(p) ? vb_oid(p) : 0;
}
const char *vb_dhtml_handlers(vbobj page) { dhobj *d = dh_of(page); return d ? d->handlers : ""; }
const char *vb_dhtml_name(vbobj page) { dhobj *d = dh_of(page); return d ? d->name : ""; }
int vb_dhtml_token(vbobj page) { dhobj *d = dh_of(page); return d ? d->token : 0; }
int vb_dhtml_async(vbobj page) { dhobj *d = dh_of(page); return d ? d->async : 0; }

/* the host: the document and the window of the page (no Load yet: vb_dhtml_fire(page, "", "load")) */
void vb_dhtml_attach(vbobj page, vbobj doc, vbobj win)
{
    dhobj *d = dh_of(page);
    if (!d) return;
    vb_oset(&d->doc, doc);
    vb_oset(&d->win, win);
    d->closed = 0;
    dht("attach %s", d->name);
}

/* VB6's box of an error no procedure handled; the pages get no more events (the browser goes on) */
static void dh_error(void)
{
    vb_i32 num = 0; vbs src, desc;
    vb_i32 m = vb_mark();
    vb_err_pending_parts(&num, &src, &desc);
    vb_err_clear_pending();
    const char *t = desc.len ? vb_stoutf8(desc) : vb_errtext(num);
    char *text = strdup(t ? t : "");
    fprintf(stderr, "Run-time error '%d':\n\n%s\n", (int)num, text);
    fflush(stderr);
    dht("error %d %s", (int)num, text);
    dh_dead = 1;
    if (!getenv("VBRT_NO_ERRBOX")) {
        if (vb_dhtml_be.error_box) vb_dhtml_be.error_box(num, text);
#ifdef _WIN32
        else {
            char msg[2048];
            snprintf(msg, sizeof msg, "Run-time error '%d':\n\n%s", (int)num, text);
            wchar_t wm[2048], wt[512];
            MultiByteToWideChar(CP_UTF8, 0, msg, -1, wm, 2048);
            MultiByteToWideChar(CP_UTF8, 0, vb_stoutf8(vb_app_title()), -1, wt, 512);
            MessageBoxW(0, wm, wt, MB_OK | MB_ICONEXCLAMATION | MB_TASKMODAL);
        }
#endif
    }
    free(text);
    vb_release(m);
}

/* an event of the page into its class: "" + "load" / "unload", or an element (its ID), "document", "basewindow"
   and the event ("onclick"); the result: the Boolean of a Function (VT_BOOL), else Empty */
vbvar vb_dhtml_fire(vbobj page, const char *target, const char *ev)
{
    dhobj *d = dh_of(page);
    if (!d || !d->owner || dh_dead) return vb_v_empty();
    if (!strcmp(ev, "load")) { if (d->loaded) return vb_v_empty(); d->loaded = 1; }
    if (!strcmp(ev, "unload")) { if (!d->loaded || d->closed) return vb_v_empty(); d->closed = 1; }
    vb_i32 m = vb_mark();
    vbvar a[2] = { vb_vtmp(vb_v_s(vb_sfromutf8(target))), vb_vtmp(vb_v_s(vb_sfromutf8(ev))) };
    dht("fire %s %s.%s", d->name, target, ev);
    vb_oaddref(d->owner);
    vbobj own = d->owner;
    d->inev++;
    vbvar r = vb_late_o(own, "lb_dhevent", VBM_METHOD, 2, a);
    d->inev--;
    if (vb_errpend) { dh_error(); r = vb_v_empty(); }
    vbvar out = r.vt == VT_BOOL ? vb_v_bool(r.u.i != 0) : vb_v_empty();
    vb_vfree(&r);
    vb_orelease(own);
    vb_release(m);
    return out;
}

/* the page goes (another page, the window closes): Unload, then the document and the window are let go */
void vb_dhtml_detach(vbobj page)
{
    dhobj *d = dh_of(page);
    if (!d) return;
    vbvar r = vb_dhtml_fire(page, "", "unload");
    vb_vfree(&r);
    d->closed = 1;
    vb_ofree(&d->doc);
    vb_ofree(&d->win);
    dht("detach %s", d->name);
}
int vb_dhtml_dead(void) { return dh_dead; }
/* the event object of the event that comes now (on 1) / that has been (on 0): DHTMLEvent gives it (Windows: the
   IHTMLEventObj IE gives the connection, as VB6's runtime) */
void vb_dhtml_event(vbobj page, vbobj ev, int on)
{
    dhobj *d = dh_of(page);
    if (!d) return;
    if (on) { if (d->nev < 16) { d->ev[d->nev] = 0; vb_oset(&d->ev[d->nev], ev); } d->nev++; }
    else if (d->nev > 0) { d->nev--; if (d->nev < 16) vb_ofree(&d->ev[d->nev]); }
}
/* the document's readyState (Windows: when Load comes) */
void vb_dhtml_ready(vbobj page, char *out, int n)
{
    dhobj *d = dh_of(page);
    *out = 0;
    if (!d || !d->doc) return;
    vb_i32 m = vb_mark();
    vbvar r = vb_late_o(d->doc, "readystate", VBM_GET, 0, 0);
    if (vb_errpend) vb_err_clear_pending();
    else snprintf(out, (size_t)n, "%s", vb_stoutf8(vb_v2s(r)));
    vb_vfree(&r);
    vb_release(m);
}

static void dh_clear(vbobj o)
{
    dhobj *d = (dhobj *)o;
    dht("page object %s freed", d->name ? d->name : "");
    for (int i = 0; i < d->nev && i < 16; i++) vb_ofree(&d->ev[i]);
    vb_ofree(&d->doc);
    vb_ofree(&d->win);
    free(d->id); free(d->name); free(d->handlers);
    d->id = d->name = d->handlers = 0;
}

static vbvar dh_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    dhobj *d = (dhobj *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "document") || !strcmp(name, "basewindow")) {
        vbobj x = name[0] == 'd' ? d->doc : d->win;
        if (set) { vb_raise(383); return vb_v_empty(); }
        if (!x) { vb_raise(91); return vb_v_empty(); }
        if (argc) return vb_late_o(x, "", kind, argc, argv);
        return ret_obj(x);
    }
    if (!strcmp(name, "dhtmlevent")) {          /* window.event: outside an event, VB6's 13 (oracle t2) */
        if (d->nev > 0 && d->nev <= 16 && d->ev[d->nev - 1]) return ret_obj(d->ev[d->nev - 1]);
        if (!d->win) { vb_raise(91); return vb_v_empty(); }
        vbvar e = vb_late_o(d->win, "event", VBM_GET, 0, 0);
        if (vb_errpend) return vb_v_empty();
        if (e.vt != VT_DISPATCH || !e.u.o) { vb_vfree(&e); vb_raise(13); return vb_v_empty(); }
        return e;
    }
    if (!strcmp(name, "lb_el")) {               /* an element by its ID: 424 when the page does not have it (yet) */
        if (!d->doc) { vb_raise(424); return vb_v_empty(); }
        if (argc < 1) { vb_raise(449); return vb_v_empty(); }
        vbvar e = vb_late_o(d->doc, "getelementbyid", VBM_METHOD, 1, argv);
        if (vb_errpend) { vb_err_clear_pending(); vb_raise(424); return vb_v_empty(); }
        if (e.vt != VT_DISPATCH || !e.u.o) { vb_vfree(&e); vb_raise(424); return vb_v_empty(); }
        return e;
    }
    if (!strcmp(name, "lb_close")) { if (d->doc) vb_dhtml_detach(o); d->owner = 0; return vb_v_empty(); }
    if (!strcmp(name, "lb_handlers")) return vb_vtmp(vb_v_s(vb_sfromutf8(d->handlers ? d->handlers : "")));
    if (!strcmp(name, "lb_token")) return vb_v_l(d->token);
    if (!strcmp(name, "id")) return vb_vtmp(vb_v_s(vb_sfromutf8(d->id ? d->id : "")));
    if (!strcmp(name, "asyncload")) return vb_v_bool(d->async != 0);
    *found = 0;
    return vb_v_empty();
}

const vb_class vb_cls_dhtmlpage = { "DHTMLPage", sizeof(dhobj), 0, 0, dh_clear, 0, 0, 0, 0, 0, 0, dh_member };
