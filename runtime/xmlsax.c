/* xmlsax.c - SAX of MSXML (msxml3.dll: SAXXMLReader, MXXMLWriter, SAXAttributes) written again for LinBASIC Studio:
 * the reader calls the handlers of the program (Implements IVBSAXContentHandler, IVBSAXErrorHandler,
 * IVBSAXLexicalHandler, IVBSAXDTDHandler: the procedures of their vtables, vb_comvt) or a writer of its own, with
 * the events, arguments, attributes and locator positions msxml3.dll gives them (where a text is cut, which column
 * an event is at), namespaces, entities of the internal subset, CDATA, comments, the errors (fatalError, the
 * HRESULTs and texts, an error of a handler); parse of a String, a DOMDocument or bytes, parseURL of a file.
 * MXXMLWriter writes what it gets (indent, omitXMLDeclaration, standalone). VB6 oracle tests/dx/r_msxsax (Win7 VM).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#ifndef _WIN32
#include <iconv.h>
#endif

void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);   /* (core.c) */
extern const vb_class vb_cls_xml_saxreader, vb_cls_xml_mxwriter, vb_cls_xml_saxattributes, vb_cls_xml_saxattrs_ev,
    vb_cls_xml_saxlocator;

/* ---------------------------------------------------------------- strings */
typedef struct { char *p; int n, cap; } sb;
static void sb_addn(sb *b, const char *s, int k)
{
    if (b->n + k + 1 > b->cap) { b->cap = (b->n + k + 1) * 2 + 32; b->p = realloc(b->p, (size_t)b->cap); }
    memcpy(b->p + b->n, s, (size_t)k); b->n += k; b->p[b->n] = 0;
}
static void sb_add(sb *b, const char *s) { if (s) sb_addn(b, s, (int)strlen(s)); }
static void sb_addc(sb *b, char c) { sb_addn(b, &c, 1); }
static void sb_free(sb *b) { free(b->p); b->p = 0; b->n = b->cap = 0; }
static const char *sb_str(const sb *b) { return b->p ? b->p : ""; }
static void sb_utf8(sb *b, unsigned c)
{
    char t[4]; int k;
    if (c < 0x80) { t[0] = (char)c; k = 1; }
    else if (c < 0x800) { t[0] = (char)(0xC0 | c >> 6); t[1] = (char)(0x80 | (c & 63)); k = 2; }
    else if (c < 0x10000) { t[0] = (char)(0xE0 | c >> 12); t[1] = (char)(0x80 | (c >> 6 & 63)); t[2] = (char)(0x80 | (c & 63)); k = 3; }
    else { t[0] = (char)(0xF0 | c >> 18); t[1] = (char)(0x80 | (c >> 12 & 63)); t[2] = (char)(0x80 | (c >> 6 & 63)); t[3] = (char)(0x80 | (c & 63)); k = 4; }
    sb_addn(b, t, k);
}
static char *sdup(const char *s) { if (!s) return 0; size_t n = strlen(s); char *r = malloc(n + 1); memcpy(r, s, n + 1); return r; }
static char *sdupn(const char *s, int n) { char *r = malloc((size_t)n + 1); memcpy(r, s, (size_t)n); r[n] = 0; return r; }
static char *argstr(vbvar v) { vbs s = vb_v2s(v); return vb_errpend ? sdup("") : sdup(vb_stoutf8(s)); }
static vbvar vstr(const char *s) { return vb_v_s(vb_sfromutf8(s ? s : "")); }
static vbvar retobj(vbobj o) { return o ? vb_vtmp(vb_v_obj(o)) : vb_v_obj(0); }

#define H_FAIL ((vb_i32)0x80004005u)
#define H_INVALIDARG ((vb_i32)0x80070057u)
#define H_NOTFOUND ((vb_i32)0x800C0006u)
static void xerr(vb_i32 hr, const char *text)
{
    sb b = { 0 };
    sb_add(&b, text);
    if (*text) sb_add(&b, "\r\n");
    vb_raise_srv(hr, vb_sfromutf8("msxml3.dll"), vb_sfromutf8(sb_str(&b)), 0);
    sb_free(&b);
}
static void herr(vb_i32 hr)
{
    xerr(hr, hr == H_FAIL ? "Unspecified error" : hr == H_INVALIDARG ? "The parameter is incorrect." :
             hr == H_NOTFOUND ? "The system cannot locate the object specified." : "");
}

/* ---------------------------------------------------------------- the attributes (IVBSAXAttributes, IMXAttributes) */
typedef struct { char *uri, *local, *qname, *type, *value; } xattr;
typedef struct { vbobjh h; xattr *a; int n, cap; } xattrs;
static void attrs_clear(xattrs *A)
{
    for (int i = 0; i < A->n; i++) { free(A->a[i].uri); free(A->a[i].local); free(A->a[i].qname); free(A->a[i].type); free(A->a[i].value); }
    free(A->a); A->a = 0; A->n = A->cap = 0;
}
static void attrs_add(xattrs *A, const char *uri, const char *local, const char *qname, const char *type, const char *value)
{
    if (A->n == A->cap) { A->cap = A->cap * 2 + 8; A->a = realloc(A->a, sizeof(xattr) * (size_t)A->cap); }
    xattr *x = &A->a[A->n++];
    x->uri = sdup(uri); x->local = sdup(local); x->qname = sdup(qname); x->type = sdup(type ? type : "CDATA"); x->value = sdup(value);
}
static void attrs_free_obj(vbobj o) { attrs_clear((xattrs *)o); }
static int attr_index(xattrs *A, vbvar v)
{
    vb_i32 i = vb_v2l(v);
    if (vb_errpend) return -1;
    if (i < 0 || i >= A->n) { herr(H_INVALIDARG); return -1; }
    return i;
}
static vbvar attrs_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xattrs *A = (xattrs *)o;
    (void)kind;
    *found = 1;
    if (!strcmp(name, "length")) return vb_v_l(A->n);
    int field = !strcmp(name, "geturi") ? 0 : !strcmp(name, "getlocalname") ? 1 : !strcmp(name, "getqname") ? 2 :
                !strcmp(name, "gettype") ? 3 : !strcmp(name, "getvalue") ? 4 : -1;
    if (field >= 0) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int i = attr_index(A, argv[0]);
        if (i < 0) return vb_v_empty();
        xattr *x = &A->a[i];
        return vstr(field == 0 ? x->uri : field == 1 ? x->local : field == 2 ? x->qname : field == 3 ? x->type : x->value);
    }
    /* by a name: getIndexFromName(uri, local), getIndexFromQName(qname), getValueFrom..., getTypeFrom... */
    int byq = !strcmp(name, "getindexfromqname") || !strcmp(name, "getvaluefromqname") || !strcmp(name, "gettypefromqname");
    int byn = !strcmp(name, "getindexfromname") || !strcmp(name, "getvaluefromname") || !strcmp(name, "gettypefromname");
    if (byq || byn) {
        if (argc < (byn ? 2 : 1)) { vb_raise(450); return vb_v_empty(); }
        char *a = argstr(argv[0]), *b = byn ? argstr(argv[1]) : 0;
        int k = -1;
        for (int i = 0; i < A->n && k < 0; i++)
            if (byq ? !strcmp(A->a[i].qname, a) : (!strcmp(A->a[i].uri, a) && !strcmp(A->a[i].local, b))) k = i;
        free(a); free(b);
        if (k < 0) { herr(H_INVALIDARG); return vb_v_empty(); }
        if (strstr(name, "index")) return vb_v_l(k);
        return vstr(strstr(name, "value") ? A->a[k].value : A->a[k].type);
    }
    /* IMXAttributes */
    if (!strcmp(name, "addattribute")) {
        if (argc < 5) { vb_raise(450); return vb_v_empty(); }
        char *s[5];
        for (int i = 0; i < 5; i++) s[i] = argstr(argv[i]);
        attrs_add(A, s[0], s[1], s[2], s[3], s[4]);
        for (int i = 0; i < 5; i++) free(s[i]);
        return vb_v_empty();
    }
    if (!strcmp(name, "clear")) { attrs_clear(A); return vb_v_empty(); }
    if (!strcmp(name, "removeattribute")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int i = attr_index(A, argv[0]);
        if (i < 0) return vb_v_empty();
        xattr x = A->a[i];
        free(x.uri); free(x.local); free(x.qname); free(x.type); free(x.value);
        memmove(&A->a[i], &A->a[i + 1], sizeof(xattr) * (size_t)(A->n - i - 1));
        A->n--;
        return vb_v_empty();
    }
    if (!strcmp(name, "setattribute") || !strncmp(name, "set", 3)) {
        int f = !strcmp(name, "seturi") ? 0 : !strcmp(name, "setlocalname") ? 1 : !strcmp(name, "setqname") ? 2 :
                !strcmp(name, "settype") ? 3 : !strcmp(name, "setvalue") ? 4 : !strcmp(name, "setattribute") ? 5 : -1;
        if (f >= 0) {
            if (argc < (f == 5 ? 6 : 2)) { vb_raise(450); return vb_v_empty(); }
            int i = attr_index(A, argv[0]);
            if (i < 0) return vb_v_empty();
            xattr *x = &A->a[i];
            char **fs[5] = { &x->uri, &x->local, &x->qname, &x->type, &x->value };
            if (f == 5) for (int k = 0; k < 5; k++) { free(*fs[k]); *fs[k] = argstr(argv[k + 1]); }
            else { free(*fs[f]); *fs[f] = argstr(argv[1]); }
            return vb_v_empty();
        }
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the locator */
typedef struct { vbobjh h; vb_i32 line, col; } xloc;
static vbvar loc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xloc *L = (xloc *)o;
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "linenumber")) return vb_v_l(L->line);
    if (!strcmp(name, "columnnumber")) return vb_v_l(L->col);
    if (!strcmp(name, "publicid") || !strcmp(name, "systemid")) return vstr("");
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the writer (MXXMLWriter) */
typedef struct {
    vbobjh h;
    sb out;
    int indent, omit, standalone, bom, noesc;
    char *encoding, *version;
    int open;                                   /* a start tag not closed yet (">" or "/>") */
    int depth, last;                            /* last: 0 nothing, 1 a start, 2 an end, 3 text */
    int incdata;
} mxw;
static void w_init(vbobj o)
{
    mxw *w = (mxw *)o;
    w->bom = 1; w->encoding = sdup("UTF-16"); w->version = sdup("1.0");
}
static void w_clear(vbobj o) { mxw *w = (mxw *)o; sb_free(&w->out); free(w->encoding); free(w->version); w->encoding = w->version = 0; }
static void w_esc(mxw *w, const char *s, int attr)
{
    for (; *s; s++) {
        if (w->noesc && !attr) { sb_addc(&w->out, *s); continue; }
        switch (*s) {
        case '&': sb_add(&w->out, "&amp;"); break;
        case '<': sb_add(&w->out, "&lt;"); break;
        case '>': sb_add(&w->out, "&gt;"); break;
        case '"': if (attr) { sb_add(&w->out, "&quot;"); break; } /* fall through */
        default: sb_addc(&w->out, *s);
        }
    }
}
static void w_close(mxw *w) { if (w->open) { sb_addc(&w->out, '>'); w->open = 0; } }
static void w_nl(mxw *w, int d) { sb_add(&w->out, "\r\n"); for (int i = 0; i < d; i++) sb_addc(&w->out, '\t'); }
static void w_startdoc(mxw *w)
{
    if (w->omit) return;
    sb_add(&w->out, "<?xml version=\""); sb_add(&w->out, w->version);
    sb_add(&w->out, "\" encoding=\"UTF-16\" standalone=\""); sb_add(&w->out, w->standalone ? "yes" : "no"); sb_add(&w->out, "\"?>\r\n");
}
static void w_start(mxw *w, const char *qname, xattrs *A, vbobj other)
{
    w_close(w);
    if (w->indent && w->depth > 0 && w->last != 3) w_nl(w, w->depth);
    sb_addc(&w->out, '<'); sb_add(&w->out, qname);
    if (A) for (int i = 0; i < A->n; i++) {
        sb_addc(&w->out, ' '); sb_add(&w->out, A->a[i].qname); sb_add(&w->out, "=\""); w_esc(w, A->a[i].value, 1); sb_addc(&w->out, '"');
    } else if (other) {                         /* attributes of an object of another kind: by its members */
        vb_i32 n = vb_v2l(vb_late_o(other, "length", VBM_GET, 0, 0));
        for (vb_i32 i = 0; i < n && !vb_errpend; i++) {
            vbvar ix = vb_v_l(i);
            char *q = argstr(vb_late_o(other, "getqname", VBM_METHOD, 1, &ix));
            char *v = argstr(vb_late_o(other, "getvalue", VBM_METHOD, 1, &ix));
            sb_addc(&w->out, ' '); sb_add(&w->out, q); sb_add(&w->out, "=\""); w_esc(w, v, 1); sb_addc(&w->out, '"');
            free(q); free(v);
        }
    }
    w->open = 1; w->depth++; w->last = 1;
}
static void w_end(mxw *w, const char *qname)
{
    if (w->depth > 0) w->depth--;
    if (w->open && w->last == 1) { sb_add(&w->out, "/>"); w->open = 0; w->last = 2; return; }
    w_close(w);
    if (w->indent && w->last == 2) w_nl(w, w->depth);
    sb_add(&w->out, "</"); sb_add(&w->out, qname); sb_addc(&w->out, '>');
    w->last = 2;
}
static void w_chars(mxw *w, const char *s)
{
    w_close(w);
    if (w->incdata) sb_add(&w->out, s); else w_esc(w, s, 0);
    w->last = 3;
}
static void w_pi(mxw *w, const char *t, const char *d)
{
    w_close(w);
    sb_add(&w->out, "<?"); sb_add(&w->out, t);
    if (d && *d) { sb_addc(&w->out, ' '); sb_add(&w->out, d); }
    sb_add(&w->out, "?>");
}
static void w_comment(mxw *w, const char *s) { w_close(w); sb_add(&w->out, "<!--"); sb_add(&w->out, s); sb_add(&w->out, "-->"); }
static void w_cdata(mxw *w, int start) { w_close(w); sb_add(&w->out, start ? "<![CDATA[" : "]]>"); w->incdata = start; if (start) w->last = 3; }

static vbvar w_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    mxw *w = (mxw *)o;
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    int *flag = !strcmp(name, "indent") ? &w->indent : !strcmp(name, "omitxmldeclaration") ? &w->omit :
                !strcmp(name, "standalone") ? &w->standalone : !strcmp(name, "byteordermark") ? &w->bom :
                !strcmp(name, "disableoutputescaping") ? &w->noesc : 0;
    if (flag) {
        if (set) { *flag = vb_v2bool(argv[argc - 1]) != 0; return vb_v_empty(); }
        return vb_v_bool(*flag ? -1 : 0);
    }
    char **str = !strcmp(name, "encoding") ? &w->encoding : !strcmp(name, "version") ? &w->version : 0;
    if (str) {
        if (set) { char *s = argstr(argv[argc - 1]); free(*str); *str = s; return vb_v_empty(); }
        return vstr(*str);
    }
    if (!strcmp(name, "output")) {
        if (set) {
            vbvar v = argv[argc - 1];
            if (v.vt == VT_DISPATCH) { herr(H_INVALIDARG); return vb_v_empty(); }
            char *s = argstr(v);
            sb_free(&w->out); sb_add(&w->out, s); free(s);
            w->open = 0; w->depth = 0; w->last = 0; w->incdata = 0;
            return vb_v_empty();
        }
        return vstr(sb_str(&w->out));
    }
    if (!strcmp(name, "flush")) return vb_v_empty();
    /* IVBSAXContentHandler, IVBSAXLexicalHandler, IVBSAXDeclHandler, IVBSAXDTDHandler, IVBSAXErrorHandler */
    if (!strcmp(name, "documentlocator")) return vb_v_empty();
    if (!strcmp(name, "startdocument")) { w_startdoc(w); return vb_v_empty(); }
    if (!strcmp(name, "enddocument")) { w_close(w); return vb_v_empty(); }
    if (!strcmp(name, "startprefixmapping") || !strcmp(name, "endprefixmapping") || !strcmp(name, "skippedentity") ||
        !strcmp(name, "startdtd") || !strcmp(name, "enddtd") || !strcmp(name, "startentity") || !strcmp(name, "endentity") ||
        !strcmp(name, "notationdecl") || !strcmp(name, "unparsedentitydecl") || !strcmp(name, "elementdecl") ||
        !strcmp(name, "attributedecl") || !strcmp(name, "internalentitydecl") || !strcmp(name, "externalentitydecl") ||
        !strcmp(name, "error") || !strcmp(name, "fatalerror") || !strcmp(name, "ignorablewarning")) return vb_v_empty();
    if (!strcmp(name, "startelement")) {
        if (argc < 3) { vb_raise(450); return vb_v_empty(); }
        char *q = argstr(argv[2]);
        vbobj a = argc > 3 && argv[3].vt == VT_DISPATCH ? vb_oid(argv[3].u.o) : 0;
        int ours = a && (a->cls == &vb_cls_xml_saxattributes || a->cls == &vb_cls_xml_saxattrs_ev);
        w_start(w, q, ours ? (xattrs *)a : 0, ours ? 0 : a);
        free(q);
        return vb_v_empty();
    }
    if (!strcmp(name, "endelement")) {
        if (argc < 3) { vb_raise(450); return vb_v_empty(); }
        char *q = argstr(argv[2]); w_end(w, q); free(q);
        return vb_v_empty();
    }
    if (!strcmp(name, "characters") || !strcmp(name, "ignorablewhitespace")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *s = argstr(argv[0]); w_chars(w, s); free(s);
        return vb_v_empty();
    }
    if (!strcmp(name, "processinginstruction")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *t = argstr(argv[0]), *d = argstr(argv[1]); w_pi(w, t, d); free(t); free(d);
        return vb_v_empty();
    }
    if (!strcmp(name, "comment")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *s = argstr(argv[0]); w_comment(w, s); free(s);
        return vb_v_empty();
    }
    if (!strcmp(name, "startcdata")) { w_cdata(w, 1); return vb_v_empty(); }
    if (!strcmp(name, "endcdata")) { w_cdata(w, 0); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the reader */
typedef struct { char *name; int set; } xfeat;
typedef struct {
    vbobjh h;
    vbobj content, error, dtd, resolver, lexical, decl;
    int noprefixes;                             /* namespace-prefixes False: no xmlns attributes */
    char *baseurl, *securebaseurl;
} xreader;
static void r_clear(vbobj o)
{
    xreader *R = (xreader *)o;
    vbobj *hs[6] = { &R->content, &R->error, &R->dtd, &R->resolver, &R->lexical, &R->decl };
    for (int i = 0; i < 6; i++) if (*hs[i]) { vb_orelease(*hs[i]); *hs[i] = 0; }
    free(R->baseurl); free(R->securebaseurl); R->baseurl = R->securebaseurl = 0;
}
static void set_handler(vbobj *slot, vbvar v)
{
    vbobj o = v.vt == VT_DISPATCH ? v.u.o : 0;
    if (v.vt != VT_DISPATCH && v.vt != VT_EMPTY && v.vt != VT_NULL) { herr(H_INVALIDARG); return; }
    if (o) vb_oaddref(o);
    if (*slot) vb_orelease(*slot);
    *slot = o;
}

#define IID_CONTENT "{2ED7290A-4DD5-4B46-BB26-4E4155E77FAA}"
#define IID_ERROR "{D963D3FE-173C-4862-9095-B92F66995F52}"
#define IID_LEXICAL "{032AAC35-8C0E-4D9D-979F-E3B702935576}"
#define IID_DTD "{24FB3297-302D-4620-BA39-3A732D850558}"

/* a parse */
typedef struct {
    xreader *R;
    const char *s; int n, i;
    int line, col, nlpend;
    xloc *loc;
    int depth, root_done;
    char **stack; int *nsdecl; int ns, cs;      /* the open elements: their qnames, how many prefixes each declared */
    char **pfx, **uri; int np, cp;              /* the namespaces in scope */
    char **ename, **evalue; int ne, ce;         /* the general entities of the internal subset */
    vb_i32 code; char *msg; int eline, ecol, edepth;
    int herrnum; char *herrdesc;                /* an error of a handler */
} xsp;

/* the handler's procedure for an event: the program's class (its vtable of that interface), a writer of ours, or
   an object by its members */
static void call(xsp *P, vbobj h, const char *iid, const char *member, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    if (!h || P->code || P->herrnum) return;
    vbobj o = vb_oid(h);
    vbvar r = vb_v_empty();
    if (o->cls == &vb_cls_xml_mxwriter) {
        int found;
        char low[64]; snprintf(low, sizeof low, "%s", member);
        for (char *c = low; *c; c++) *c = (char)tolower((unsigned char)*c);
        r = w_member(o, low, kind, argc, argv, &found);
    } else {
        const vb_comvt *cv = vb_comvt_find(o, iid);
        const vb_comslot *sl = 0;
        for (vb_i32 k = 0; cv && k < cv->nslots; k++)
            if (!strcasecmp(cv->slots[k].name, member) && ((cv->slots[k].kind & (VBM_LET | VBM_SET)) != 0) == (kind == VBM_SET)) { sl = &cv->slots[k]; break; }
        vb_oaddref(o);
        if (sl) r = sl->fn(o, argc, argv);
        else {
            char low[64]; snprintf(low, sizeof low, "%s", member);
            for (char *c = low; *c; c++) *c = (char)tolower((unsigned char)*c);
            r = vb_late_o(o, low, kind == VBM_SET ? VBM_SET : VBM_METHOD, argc, argv);
        }
        vb_orelease(o);
    }
    vb_vfree(&r);
    if (vb_errpend) {                           /* the handler's error stops the parse (as msxml3.dll) */
        vb_i32 num; vbs src = { 0, 0, 0 }, desc = { 0, 0, 0 };
        vb_err_pending_parts(&num, &src, &desc);
        vb_err_clear_pending();
        P->herrnum = num ? num : 5;
        (void)src; (void)desc;
    }
}
static vbvar vs(const char *s) { return vb_v_s(vb_sfromutf8(s ? s : "")); }
static void at(xsp *P, int line, int col) { if (P->loc) { P->loc->line = line; P->loc->col = col; } }

/* ---- reading: characters, the position (msxml3: a line counts from the character after its LF) */
static unsigned u8at(const char *s, int n, int i, int *len)
{
    unsigned c = (unsigned char)s[i];
    int k = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
    if (i + k > n) k = 1;
    if (k == 2) c = (c & 0x1F) << 6 | ((unsigned char)s[i + 1] & 0x3F);
    else if (k == 3) c = (c & 0x0F) << 12 | ((unsigned char)s[i + 1] & 0x3F) << 6 | ((unsigned char)s[i + 2] & 0x3F);
    else if (k == 4) c = (c & 0x07) << 18 | ((unsigned char)s[i + 1] & 0x3F) << 12 | ((unsigned char)s[i + 2] & 0x3F) << 6 | ((unsigned char)s[i + 3] & 0x3F);
    *len = k;
    return c;
}
static int eof(xsp *P) { return P->i >= P->n; }
static int cur(xsp *P) { if (eof(P)) return -1; int k; return (int)u8at(P->s, P->n, P->i, &k); }
static void adv(xsp *P)
{
    if (eof(P)) return;
    int k; unsigned c = u8at(P->s, P->n, P->i, &k);
    if (P->nlpend) { P->line++; P->col = 1; P->nlpend = 0; }
    P->i += k;
    P->col++;
    if (c == '\n') P->nlpend = 1;
}
static int starts(xsp *P, const char *t) { size_t k = strlen(t); return (size_t)(P->n - P->i) >= k && !memcmp(P->s + P->i, t, k); }
static void advn(xsp *P, int k) { while (k-- > 0) adv(P); }
static int is_ws(int c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
static void skip_ws(xsp *P) { while (is_ws(cur(P))) adv(P); }
static int name_start(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c == ':' || c >= 0xC0; }
static int name_char(int c) { return name_start(c) || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == 0xB7; }

static int fail(xsp *P, vb_i32 code, const char *msg, int line, int col)
{
    if (P->code) return 0;
    P->code = code; P->msg = sdup(msg); P->eline = line; P->ecol = col; P->edepth = P->depth;
    return 0;
}
static int failhere(xsp *P, vb_i32 code, const char *msg) { return fail(P, code, msg, P->line + P->nlpend * 0, P->col); }
static char *read_name(xsp *P)
{
    if (!name_start(cur(P))) { failhere(P, (vb_i32)0xC00CE504u, "A name contained an invalid character."); return 0; }
    int b = P->i;
    while (!eof(P) && name_char(cur(P))) adv(P);
    return sdupn(P->s + b, P->i - b);
}

/* ---- namespaces */
static const char *ns_find(xsp *P, const char *p)
{
    if (!strcmp(p, "xml")) return "http://www.w3.org/XML/1998/namespace";
    for (int k = P->np - 1; k >= 0; k--) if (!strcmp(P->pfx[k], p)) return P->uri[k];
    return "";
}
static void ns_push(xsp *P, const char *p, const char *u)
{
    if (P->np == P->cp) { P->cp = P->cp * 2 + 8; P->pfx = realloc(P->pfx, sizeof(char *) * (size_t)P->cp); P->uri = realloc(P->uri, sizeof(char *) * (size_t)P->cp); }
    P->pfx[P->np] = sdup(p); P->uri[P->np] = sdup(u); P->np++;
}

/* ---- references: &name; &#n; &#xh; (into b; 1: done) */
static const char *entity_value(xsp *P, const char *name)
{
    for (int k = 0; k < P->ne; k++) if (!strcmp(P->ename[k], name)) return P->evalue[k];
    return 0;
}
static int read_ref(xsp *P, sb *b, int *line, int *col, char **ename)
{
    adv(P);                                      /* & */
    *ename = 0;
    if (cur(P) == '#') {
        adv(P);
        int hex = 0;
        if (cur(P) == 'x') { adv(P); hex = 1; }
        *line = P->line; *col = P->col;
        unsigned v = 0; int any = 0;
        for (;;) {
            int c = cur(P);
            int d = c >= '0' && c <= '9' ? c - '0' : hex && c >= 'a' && c <= 'f' ? c - 'a' + 10 : hex && c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) break;
            v = v * (hex ? 16 : 10) + (unsigned)d; any = 1; adv(P);
        }
        if (!any || cur(P) != ';' || v == 0 || v > 0x10FFFF) return failhere(P, (vb_i32)0xC00CE50Cu, "Invalid character in character entity reference");
        adv(P);
        sb_utf8(b, v);
        return 1;
    }
    *line = P->line; *col = P->col;
    char *n = read_name(P);
    if (!n) return 0;
    if (cur(P) != ';') { free(n); return failhere(P, (vb_i32)0xC00CE50Au, "Expecting ';'."); }
    adv(P);
    const char *v = !strcmp(n, "lt") ? "<" : !strcmp(n, "gt") ? ">" : !strcmp(n, "amp") ? "&" : !strcmp(n, "quot") ? "\"" :
                    !strcmp(n, "apos") ? "'" : 0;
    if (v) { sb_add(b, v); free(n); return 1; }
    v = entity_value(P, n);
    if (!v) {
        char m[300]; snprintf(m, sizeof m, "Reference to undefined entity '%s'.", n);
        free(n);
        return fail(P, (vb_i32)0xC00CE002u, m, *line, *col);
    }
    sb_add(b, v);
    *ename = n;
    return 1;
}

/* ---- the events */
static void ev_chars(xsp *P, const char *s, int line, int col)
{
    if (!*s) return;
    at(P, line, col);
    vbvar a[1] = { vs(s) };
    call(P, P->R->content, IID_CONTENT, "characters", VBM_METHOD, 1, a);
}

/* text up to < or &: cut after each CR LF (and a lone CR), as msxml3 gives it */
static void text_run(xsp *P)
{
    sb b = { 0 };
    int line = P->line, col = P->col;
    while (!eof(P) && !P->code && !P->herrnum) {
        int c = cur(P);
        if (c == '<' || c == '&') break;
        if (c == '\r') {
            adv(P);
            if (cur(P) == '\n') adv(P);
            sb_addc(&b, '\n');
            ev_chars(P, sb_str(&b), line, col);
            b.n = 0; if (b.p) b.p[0] = 0;
            line = P->line; col = P->col;
            continue;
        }
        int k; u8at(P->s, P->n, P->i, &k);
        sb_addn(&b, P->s + P->i, k);
        adv(P);
    }
    ev_chars(P, sb_str(&b), line, col);
    sb_free(&b);
}

/* an attribute's value: references expanded, white space as spaces */
static char *attr_value(xsp *P)
{
    int q = cur(P);
    if (q != '"' && q != '\'') { failhere(P, (vb_i32)0xC00CE502u, "A string literal was expected, but no opening quote character was found."); return 0; }
    adv(P);
    sb b = { 0 }; sb_add(&b, "");
    while (!P->code) {
        int c = cur(P);
        if (c < 0) { failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); break; }
        if (c == q) { adv(P); break; }
        if (c == '<') { failhere(P, (vb_i32)0xC00CE51Cu, "The character '<' cannot be used in an attribute value."); break; }
        if (c == '&') {
            int l, k; char *en;
            if (!read_ref(P, &b, &l, &k, &en)) break;
            free(en);
            continue;
        }
        if (c == '\r') { adv(P); if (cur(P) == '\n') adv(P); sb_addc(&b, ' '); continue; }
        if (c == '\n' || c == '\t') { adv(P); sb_addc(&b, ' '); continue; }
        int k; u8at(P->s, P->n, P->i, &k);
        sb_addn(&b, P->s + P->i, k);
        adv(P);
    }
    if (P->code) { sb_free(&b); return 0; }
    return b.p;
}

static int element_start(xsp *P)
{
    adv(P);                                      /* < */
    if (P->depth == 0 && P->root_done) return fail(P, (vb_i32)0xC00CE555u, "Only one top level element is allowed in an XML document.", P->line, P->col);
    char *qn = read_name(P);
    if (!qn) return 0;
    char **an = 0, **av = 0; int na = 0, ca = 0;
    int empty = 0;
    for (;;) {
        int had_ws = is_ws(cur(P));
        skip_ws(P);
        int c = cur(P);
        if (c == '>') { adv(P); break; }
        if (c == '/') { adv(P); if (cur(P) != '>') { failhere(P, (vb_i32)0xC00CE506u, "Expecting '>'."); break; } adv(P); empty = 1; break; }
        if (c < 0) { failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); break; }
        if (!had_ws) { failhere(P, (vb_i32)0xC00CE513u, "Missing whitespace."); break; }
        char *a = read_name(P);
        if (!a) break;
        skip_ws(P);
        if (cur(P) != '=') { free(a); failhere(P, (vb_i32)0xC00CE513u, "Missing equals sign between attribute and attribute value."); break; }
        adv(P);
        skip_ws(P);
        char *v = attr_value(P);
        if (!v) { free(a); break; }
        for (int k = 0; k < na; k++) if (!strcmp(an[k], a)) { failhere(P, (vb_i32)0xC00CE554u, "Duplicate attribute."); break; }
        if (P->code) { free(a); free(v); break; }
        if (na == ca) { ca = ca * 2 + 4; an = realloc(an, sizeof(char *) * (size_t)ca); av = realloc(av, sizeof(char *) * (size_t)ca); }
        an[na] = a; av[na] = v; na++;
    }
    int line = P->line, col = P->col;
    int ok = !P->code;
    /* the namespaces it declares: startPrefixMapping each, in order */
    int decl = 0;
    if (ok) {
        for (int k = 0; k < na; k++) {
            if (strcmp(an[k], "xmlns") && strncmp(an[k], "xmlns:", 6)) continue;
            const char *p = an[k][5] == ':' ? an[k] + 6 : "";
            ns_push(P, p, av[k]);
            decl++;
            at(P, line, col);
            vbvar a2[2] = { vs(p), vs(av[k]) };
            call(P, P->R->content, IID_CONTENT, "startPrefixMapping", VBM_METHOD, 2, a2);
        }
    }
    if (ok && !P->code && !P->herrnum) {
        xattrs *A = (xattrs *)vb_onew(&vb_cls_xml_saxattrs_ev);
        vb_oaddref((vbobj)A);
        for (int k = 0; k < na; k++) {
            if (!strcmp(an[k], "xmlns") || !strncmp(an[k], "xmlns:", 6)) {
                if (!P->R->noprefixes) attrs_add(A, "", "", an[k], "CDATA", av[k]);
                continue;
            }
            const char *c = strchr(an[k], ':');
            if (c) { char *p = sdupn(an[k], (int)(c - an[k])); attrs_add(A, ns_find(P, p), c + 1, an[k], "CDATA", av[k]); free(p); }
            else attrs_add(A, "", an[k], an[k], "CDATA", av[k]);
        }
        const char *c = strchr(qn, ':');
        char *p = c ? sdupn(qn, (int)(c - qn)) : sdup("");
        const char *u = ns_find(P, p);
        const char *local = c ? c + 1 : qn;
        at(P, line, col);
        vbvar a4[4] = { vs(u), vs(local), vs(qn), vb_v_obj((vbobj)A) };
        call(P, P->R->content, IID_CONTENT, "startElement", VBM_METHOD, 4, a4);
        vb_orelease((vbobj)A);
        if (P->ns == P->cs) { P->cs = P->cs * 2 + 8; P->stack = realloc(P->stack, sizeof(char *) * (size_t)P->cs); P->nsdecl = realloc(P->nsdecl, sizeof(int) * (size_t)P->cs); }
        P->stack[P->ns] = qn; P->nsdecl[P->ns] = decl; P->ns++;
        qn = 0;
        P->depth++;
        if (empty && !P->code && !P->herrnum) {
            P->depth--; P->ns--;
            char *q = P->stack[P->ns];
            at(P, line, col);
            vbvar a3[3] = { vs(u), vs(local), vs(q) };
            call(P, P->R->content, IID_CONTENT, "endElement", VBM_METHOD, 3, a3);
            for (int k = 0; k < decl && !P->code && !P->herrnum; k++) {
                P->np--;
                at(P, line, col);
                vbvar a1[1] = { vs(P->pfx[P->np]) };
                call(P, P->R->content, IID_CONTENT, "endPrefixMapping", VBM_METHOD, 1, a1);
                free(P->pfx[P->np]); free(P->uri[P->np]);
            }
            free(q);
            if (P->depth == 0) P->root_done = 1;
        }
        free(p);
    }
    free(qn);
    for (int k = 0; k < na; k++) { free(an[k]); free(av[k]); }
    free(an); free(av);
    return !P->code && !P->herrnum;
}

static int element_end(xsp *P)
{
    advn(P, 2);                                  /* </ */
    int line = P->line, col = P->col;
    char *qn = read_name(P);
    if (!qn) return 0;
    skip_ws(P);
    if (cur(P) != '>') { free(qn); return failhere(P, (vb_i32)0xC00CE506u, "Expecting '>'."); }
    adv(P);
    if (P->ns == 0 || strcmp(P->stack[P->ns - 1], qn)) {
        char m[600]; snprintf(m, sizeof m, "End tag '%s' does not match the start tag '%s'.", qn, P->ns ? P->stack[P->ns - 1] : "");
        free(qn);
        return fail(P, (vb_i32)0xC00CE56Du, m, line, col);
    }
    P->ns--;
    int decl = P->nsdecl[P->ns];
    free(P->stack[P->ns]);
    const char *c = strchr(qn, ':');
    char *p = c ? sdupn(qn, (int)(c - qn)) : sdup("");
    char *u = sdup(ns_find(P, p));
    at(P, line, col);
    vbvar a3[3] = { vs(u), vs(c ? c + 1 : qn), vs(qn) };
    call(P, P->R->content, IID_CONTENT, "endElement", VBM_METHOD, 3, a3);
    for (int k = 0; k < decl; k++) {
        P->np--;
        if (!P->code && !P->herrnum) {
            at(P, line, col);
            vbvar a1[1] = { vs(P->pfx[P->np]) };
            call(P, P->R->content, IID_CONTENT, "endPrefixMapping", VBM_METHOD, 1, a1);
        }
        free(P->pfx[P->np]); free(P->uri[P->np]);
    }
    free(p); free(u); free(qn);
    P->depth--;
    if (P->depth == 0) P->root_done = 1;
    return !P->code && !P->herrnum;
}

static int comment(xsp *P)
{
    advn(P, 4);
    int line = P->line, col = P->col;
    sb b = { 0 }; sb_add(&b, "");
    while (!starts(P, "-->")) {
        if (eof(P)) { sb_free(&b); return failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); }
        int c = cur(P);
        if (c == '\r') { adv(P); if (cur(P) == '\n') adv(P); sb_addc(&b, '\n'); continue; }
        int k; u8at(P->s, P->n, P->i, &k); sb_addn(&b, P->s + P->i, k); adv(P);
    }
    advn(P, 3);
    at(P, line, col);
    vbvar a[1] = { vs(sb_str(&b)) };
    call(P, P->R->lexical, IID_LEXICAL, "comment", VBM_METHOD, 1, a);
    sb_free(&b);
    return !P->code && !P->herrnum;
}
static int cdata(xsp *P)
{
    advn(P, 9);
    int line = P->line, col = P->col;
    sb b = { 0 }; sb_add(&b, "");
    while (!starts(P, "]]>")) {
        if (eof(P)) { sb_free(&b); return failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); }
        int c = cur(P);
        if (c == '\r') { adv(P); if (cur(P) == '\n') adv(P); sb_addc(&b, '\n'); continue; }
        int k; u8at(P->s, P->n, P->i, &k); sb_addn(&b, P->s + P->i, k); adv(P);
    }
    advn(P, 3);
    at(P, line, col);
    call(P, P->R->lexical, IID_LEXICAL, "startCDATA", VBM_METHOD, 0, 0);
    ev_chars(P, sb_str(&b), line, col);
    at(P, line, col);
    call(P, P->R->lexical, IID_LEXICAL, "endCDATA", VBM_METHOD, 0, 0);
    sb_free(&b);
    return !P->code && !P->herrnum;
}
static int pi(xsp *P, int first)
{
    advn(P, 2);
    char *t = read_name(P);
    if (!t) return 0;
    if (!strcasecmp(t, "xml")) {                 /* the declaration: only first, no event */
        if (!first || strcmp(t, "xml")) { free(t); return failhere(P, (vb_i32)0xC00CE509u, "Invalid xml declaration."); }
        free(t);
        while (!starts(P, "?>")) { if (eof(P)) return failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); adv(P); }
        advn(P, 2);
        return 1;
    }
    skip_ws(P);
    int line = P->line, col = P->col;
    int b = P->i;
    while (!starts(P, "?>")) { if (eof(P)) { free(t); return failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); } adv(P); }
    char *d = sdupn(P->s + b, P->i - b);
    advn(P, 2);
    at(P, line, col);
    vbvar a[2] = { vs(t), vs(d) };
    call(P, P->R->content, IID_CONTENT, "processingInstruction", VBM_METHOD, 2, a);
    free(t); free(d);
    return !P->code && !P->herrnum;
}
static char *quoted(xsp *P)
{
    int q = cur(P);
    if (q != '"' && q != '\'') { failhere(P, (vb_i32)0xC00CE502u, "A string literal was expected, but no opening quote character was found."); return 0; }
    adv(P);
    int b = P->i;
    while (!eof(P) && cur(P) != q) adv(P);
    if (eof(P)) { failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); return 0; }
    char *r = sdupn(P->s + b, P->i - b);
    adv(P);
    return r;
}
static int doctype(xsp *P)
{
    advn(P, 9);                                  /* <!DOCTYPE */
    skip_ws(P);
    char *name = read_name(P);
    if (!name) return 0;
    skip_ws(P);
    char *pub = sdup(""), *sys = sdup("");
    if (starts(P, "SYSTEM")) { advn(P, 6); skip_ws(P); free(sys); sys = quoted(P); }
    else if (starts(P, "PUBLIC")) { advn(P, 6); skip_ws(P); free(pub); pub = quoted(P); skip_ws(P); free(sys); sys = quoted(P); }
    if (P->code) { free(name); free(pub); free(sys); return 0; }
    vbvar a[3] = { vs(name), vs(pub), vs(sys) };
    call(P, P->R->lexical, IID_LEXICAL, "startDTD", VBM_METHOD, 3, a);
    skip_ws(P);
    if (cur(P) == '[') {
        adv(P);
        for (;;) {
            skip_ws(P);
            if (P->code || P->herrnum) break;
            if (cur(P) == ']') { adv(P); break; }
            if (eof(P)) { failhere(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input."); break; }
            if (starts(P, "<!--")) { while (!eof(P) && !starts(P, "-->")) adv(P); advn(P, 3); continue; }
            if (starts(P, "<?")) { while (!eof(P) && !starts(P, "?>")) adv(P); advn(P, 2); continue; }
            if (starts(P, "<!ENTITY")) {
                advn(P, 8); skip_ws(P);
                int param = 0;
                if (cur(P) == '%') { param = 1; adv(P); skip_ws(P); }
                char *en = read_name(P);
                if (!en) break;
                skip_ws(P);
                char *v = 0;
                if (cur(P) == '"' || cur(P) == '\'') v = quoted(P);
                while (!eof(P) && cur(P) != '>') { int q = cur(P); if (q == '"' || q == '\'') { char *x = quoted(P); free(x); } else adv(P); }
                adv(P);
                if (v && !param && !entity_value(P, en)) {
                    if (P->ne == P->ce) { P->ce = P->ce * 2 + 4; P->ename = realloc(P->ename, sizeof(char *) * (size_t)P->ce); P->evalue = realloc(P->evalue, sizeof(char *) * (size_t)P->ce); }
                    P->ename[P->ne] = en; P->evalue[P->ne] = v; P->ne++;
                } else { free(en); free(v); }
                continue;
            }
            if (starts(P, "<!")) { while (!eof(P) && cur(P) != '>') { int q = cur(P); if (q == '"' || q == '\'') { char *x = quoted(P); free(x); } else adv(P); } adv(P); continue; }
            if (cur(P) == '%') { while (!eof(P) && cur(P) != ';') adv(P); adv(P); continue; }
            failhere(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document.");
            break;
        }
        skip_ws(P);
    }
    if (!P->code && cur(P) != '>') failhere(P, (vb_i32)0xC00CE506u, "Expecting '>'.");
    else adv(P);
    if (!P->code) call(P, P->R->lexical, IID_LEXICAL, "endDTD", VBM_METHOD, 0, 0);
    free(name); free(pub); free(sys);
    return !P->code && !P->herrnum;
}

static void content_ref(xsp *P)
{
    sb b = { 0 }; sb_add(&b, "");
    int line, col; char *en;
    if (read_ref(P, &b, &line, &col, &en)) {
        if (en) { vbvar a[1] = { vs(en) }; call(P, P->R->lexical, IID_LEXICAL, "startEntity", VBM_METHOD, 1, a); }
        ev_chars(P, sb_str(&b), line, col);
        if (en) { vbvar a[1] = { vs(en) }; call(P, P->R->lexical, IID_LEXICAL, "endEntity", VBM_METHOD, 1, a); }
    }
    free(en);
    sb_free(&b);
}

static void parse_doc(xsp *P)
{
    int first = 1;
    for (;;) {
        if (P->code || P->herrnum) return;
        if (P->depth == 0) skip_ws(P);
        if (eof(P)) {
            if (P->depth > 0) {
                sb m = { 0 }; sb_add(&m, "The following tags were not closed: ");
                for (int k = 0; k < P->ns; k++) { if (k) sb_add(&m, ", "); sb_add(&m, P->stack[k]); }
                sb_add(&m, ".");
                failhere(P, (vb_i32)0xC00CE553u, sb_str(&m));
                sb_free(&m);
            } else if (!P->root_done) fail(P, (vb_i32)0xC00CE558u, "XML document must have a top level element.", 0, 0);
            return;
        }
        int c = cur(P);
        if (c == '<') {
            if (starts(P, "</")) { if (P->depth == 0) { failhere(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document."); return; } element_end(P); }
            else if (starts(P, "<!--")) comment(P);
            else if (starts(P, "<![CDATA[")) { if (P->depth == 0) { failhere(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document."); return; } cdata(P); }
            else if (starts(P, "<?")) pi(P, first);
            else if (starts(P, "<!DOCTYPE")) { if (P->depth > 0 || P->root_done) { failhere(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document."); return; } doctype(P); }
            else if (starts(P, "<!")) { failhere(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document."); return; }
            else element_start(P);
        } else if (P->depth == 0) {
            failhere(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document.");
            return;
        } else if (c == '&') content_ref(P);
        else text_run(P);
        first = 0;
    }
}

/* the bytes of a document as UTF-8 (a BOM, else the encoding of its declaration; UTF-8 by default) */
static char *bytes_utf8(const unsigned char *p, long n, int *outn)
{
    sb b = { 0 }; sb_add(&b, "");
    if (n >= 2 && ((p[0] == 0xFF && p[1] == 0xFE) || (p[0] == 0xFE && p[1] == 0xFF))) {
        int le = p[0] == 0xFF;
        for (long i = 2; i + 1 < n; i += 2) {
            unsigned c = le ? (unsigned)(p[i] | p[i + 1] << 8) : (unsigned)(p[i] << 8 | p[i + 1]);
            if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) {
                unsigned d = le ? (unsigned)(p[i + 2] | p[i + 3] << 8) : (unsigned)(p[i + 2] << 8 | p[i + 3]);
                c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00); i += 2;
            }
            sb_utf8(&b, c);
        }
        *outn = b.n; return b.p;
    }
    long s = n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF ? 3 : 0;
    char enc[64] = "";
    if (!s && n > 5 && !memcmp(p, "<?xml", 5)) {
        const unsigned char *end = memchr(p, '>', (size_t)n);
        long dl = end ? end - p : 0;
        char decl[256]; if (dl > 255) dl = 255;
        memcpy(decl, p, (size_t)dl); decl[dl] = 0;
        char *e = strstr(decl, "encoding");
        if (e) {
            e = strpbrk(e, "\"'");
            if (e) { char q = *e++; int k = 0; while (e[k] && e[k] != q && k < 63) { enc[k] = e[k]; k++; } enc[k] = 0; }
        }
    }
    if (enc[0] && strcasecmp(enc, "utf-8") && strcasecmp(enc, "utf8")) {
        { char *out = vbos_enc_utf8(enc, p, n, outn); if (out) { sb_free(&b); return out; } }
        for (long i = 0; i < n; i++) { if (p[i] >= 0x80) sb_utf8(&b, p[i]); else sb_addc(&b, (char)p[i]); }   /* (Latin-1) */
        *outn = b.n; return b.p;
    }
    sb_addn(&b, (const char *)p + s, (int)(n - s));
    *outn = b.n;
    return b.p;
}

/* a parse of UTF-8 text: the events, then the error (fatalError and Err) */
static void run(xreader *R, const char *s, int n)
{
    xsp P; memset(&P, 0, sizeof P);
    P.R = R; P.s = s; P.n = n; P.line = 1; P.col = 1;
    xloc *loc = (xloc *)vb_onew(&vb_cls_xml_saxlocator);
    vb_oaddref((vbobj)loc);
    P.loc = loc;
    vb_oaddref((vbobj)R);
    if (R->content) {
        vbvar a[1] = { vb_v_obj((vbobj)loc) };
        call(&P, R->content, IID_CONTENT, "documentLocator", VBM_SET, 1, a);
    }
    at(&P, 0, 0);
    call(&P, R->content, IID_CONTENT, "startDocument", VBM_METHOD, 0, 0);
    if (!P.herrnum) parse_doc(&P);
    if (!P.code && !P.herrnum) { at(&P, 0, 0); call(&P, R->content, IID_CONTENT, "endDocument", VBM_METHOD, 0, 0); }
    if (P.herrnum) {                             /* an error of a handler: fatalError with its HRESULT, then Err */
        vb_i32 hr = P.herrnum > 0 && P.herrnum < 65536 ? (vb_i32)(0x800A0000u | (vb_u32)P.herrnum) : P.herrnum;
        char m[80]; snprintf(m, sizeof m, "System error: %d.\r\n", (int)hr);
        int num = P.herrnum;
        P.herrnum = 0;
        if (R->error) {
            vbvar a[3] = { vb_v_obj((vbobj)loc), vs(m), vb_v_l(hr) };
            call(&P, R->error, IID_ERROR, "fatalError", VBM_METHOD, 3, a);
            P.herrnum = 0;
        }
        vb_raise_srv(num, vb_sfromutf8("msxml3.dll"), vb_sfromutf8(m), 0);
    } else if (P.code) {
        char *m = malloc(strlen(P.msg) + 3); strcpy(m, P.msg); strcat(m, "\r\n");
        if (R->error) {
            at(&P, P.eline, P.ecol);
            vb_i32 code = P.code; P.code = 0;    /* (call does nothing while an error is there) */
            vbvar a[3] = { vb_v_obj((vbobj)loc), vs(m), vb_v_l(code) };
            call(&P, R->error, IID_ERROR, "fatalError", VBM_METHOD, 3, a);
            P.code = code; P.herrnum = 0;
        }
        /* (msxml3.dll leaves the description out when the error is inside an element) */
        vb_raise_srv(P.code, vb_sfromutf8("msxml3.dll"), vb_sfromutf8(P.edepth > 0 ? "" : m), 1);
        free(m);
    }
    for (int k = 0; k < P.ns; k++) free(P.stack[k]);
    free(P.stack); free(P.nsdecl);
    for (int k = 0; k < P.np; k++) { free(P.pfx[k]); free(P.uri[k]); }
    free(P.pfx); free(P.uri);
    for (int k = 0; k < P.ne; k++) { free(P.ename[k]); free(P.evalue[k]); }
    free(P.ename); free(P.evalue);
    free(P.msg);
    vb_orelease((vbobj)loc);
    vb_orelease((vbobj)R);
}

static vbvar r_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xreader *R = (xreader *)o;
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    vbobj *slot = !strcmp(name, "contenthandler") ? &R->content : !strcmp(name, "errorhandler") ? &R->error :
                  !strcmp(name, "dtdhandler") ? &R->dtd : !strcmp(name, "entityresolver") ? &R->resolver : 0;
    if (slot) {
        if (set) { set_handler(slot, argv[argc - 1]); return vb_v_empty(); }
        return retobj(*slot);
    }
    char **str = !strcmp(name, "baseurl") ? &R->baseurl : !strcmp(name, "securebaseurl") ? &R->securebaseurl : 0;
    if (str) {
        if (set) { char *s = argstr(argv[argc - 1]); free(*str); *str = s; return vb_v_empty(); }
        return vstr(*str ? *str : "");
    }
    if (!strcmp(name, "getfeature") || !strcmp(name, "putfeature")) {
        if (argc < (name[0] == 'p' ? 2 : 1)) { vb_raise(450); return vb_v_empty(); }
        char *f = argstr(argv[0]);
        int known = !strcmp(f, "http://xml.org/sax/features/namespaces") || !strcmp(f, "http://xml.org/sax/features/namespace-prefixes") ||
                    !strcmp(f, "exhaustive-errors") || !strcmp(f, "schema-validation") || !strcmp(f, "server-http-request") ||
                    !strcmp(f, "http://xml.org/sax/features/external-general-entities") ||
                    !strcmp(f, "http://xml.org/sax/features/external-parameter-entities") || !strcmp(f, "prohibit-dtd") ||
                    !strcmp(f, "use-schema-location") || !strcmp(f, "use-inline-schema") || !strcmp(f, "schema-declaration-handler") ||
                    !strcmp(f, "preserve-system-identifiers") || !strcmp(f, "normalize-line-breaks") || !strcmp(f, "ignore-duplicate-xmlns");
        int ns = !strcmp(f, "http://xml.org/sax/features/namespaces"), nsp = !strcmp(f, "http://xml.org/sax/features/namespace-prefixes");
        free(f);
        if (!known) { herr(H_INVALIDARG); return vb_v_empty(); }
        if (name[0] == 'g') return vb_v_bool(ns || (nsp && !R->noprefixes) ? -1 : 0);
        int v = vb_v2bool(argv[1]) != 0;
        if (vb_errpend) return vb_v_empty();
        if (nsp && v) { vb_raise(5); return vb_v_empty(); }      /* (what VB6 got from msxml3.dll there) */
        if (ns && !v) { herr(H_FAIL); return vb_v_empty(); }
        if (nsp) R->noprefixes = 1;
        return vb_v_empty();
    }
    if (!strcmp(name, "getproperty") || !strcmp(name, "putproperty")) {
        if (argc < (name[0] == 'p' ? 2 : 1)) { vb_raise(450); return vb_v_empty(); }
        char *p = argstr(argv[0]);
        vbobj *ps = !strcmp(p, "http://xml.org/sax/properties/lexical-handler") ? &R->lexical :
                    !strcmp(p, "http://xml.org/sax/properties/declaration-handler") ? &R->decl : 0;
        int other = !strcmp(p, "max-xml-size") || !strcmp(p, "max-element-depth") || !strcmp(p, "charset") ||
                    !strcmp(p, "xmldecl-encoding") || !strcmp(p, "xmldecl-standalone") || !strcmp(p, "xmldecl-version") ||
                    !strcmp(p, "schema-declaration-handler") || !strcmp(p, "http://xml.org/sax/properties/xml-string");
        free(p);
        if (ps) {
            if (name[0] == 'p') { set_handler(ps, argv[1]); return vb_v_empty(); }
            return retobj(*ps);
        }
        if (!other) { herr(H_INVALIDARG); return vb_v_empty(); }
        return vb_v_empty();
    }
    if (!strcmp(name, "parse")) {
        vbvar v = argc > 0 ? argv[0] : vb_v_missing();
        if (v.vt == VT_BSTR || v.vt == VT_EMPTY || vb_ismissing(v)) {
            const char *s = v.vt == VT_BSTR ? vb_stoutf8(v.u.s) : "";
            char *c = sdup(s);
            run(R, c, (int)strlen(c));
            free(c);
            return vb_v_empty();
        }
        if (v.vt == (VT_ARRAY | VT_UI1)) {
            vbarr *a = vb_v_arrptr(v);
            if (vb_errpend) return vb_v_empty();
            int n; char *u = bytes_utf8(a && a->nd ? (const unsigned char *)a->data : (const unsigned char *)"", a && a->nd ? a->n : 0, &n);
            run(R, u, n);
            free(u);
            return vb_v_empty();
        }
        if (v.vt == VT_DISPATCH && v.u.o) {     /* a DOMDocument (or a node): its xml */
            char *x = argstr(vb_late_o(v.u.o, "xml", VBM_GET, 0, 0));
            if (!vb_errpend) run(R, x, (int)strlen(x));
            free(x);
            return vb_v_empty();
        }
        herr(H_INVALIDARG);
        return vb_v_empty();
    }
    if (!strcmp(name, "parseurl")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *u = argstr(argv[0]);
        const char *p = u;
        if (!strncasecmp(p, "file:///", 8)) p += 8;
        else if (!strncasecmp(p, "file://", 7)) p += 7;
        char *path = sdup(p);
#ifndef _WIN32
        for (char *q = path; *q; q++) if (*q == '\\') *q = '/';
        vbos_ci_path(path);
#endif
        FILE *f = fopen(path, "rb");
        free(path); free(u);
        if (!f) { herr(H_NOTFOUND); return vb_v_empty(); }
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        unsigned char *buf = malloc((size_t)n + 1);
        n = (long)fread(buf, 1, (size_t)n, f);
        fclose(f);
        int un; char *t = bytes_utf8(buf, n, &un);
        free(buf);
        run(R, t, un);
        free(t);
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}

const vb_class vb_cls_xml_saxreader = { "IVBSAXXMLReader", sizeof(xreader), 0, 0, r_clear, 0, 0, 0, 0, 0, 0, r_member };
const vb_class vb_cls_xml_mxwriter = { "IMXWriter", sizeof(mxw), w_init, 0, w_clear, 0, 0, "output", 0, 0, 0, w_member };
const vb_class vb_cls_xml_saxattributes = { "IMXAttributes", sizeof(xattrs), 0, 0, attrs_free_obj, 0, 0, 0, 0, 0, 0, attrs_member };
const vb_class vb_cls_xml_saxattrs_ev = { "IVBSAXAttributes", sizeof(xattrs), 0, 0, attrs_free_obj, 0, 0, 0, 0, 0, 0, attrs_member };
const vb_class vb_cls_xml_saxlocator = { "IVBSAXLocator", sizeof(xloc), 0, 0, 0, 0, 0, 0, 0, 0, 0, loc_member };

/* CreateObject("MSXML2.SAXXMLReader.3.0", "MSXML2.MXXMLWriter" ...): the class, or 0 (low: lower case) */
const vb_class *vb_xmlsax_progid(const char *low)
{
    char p[128]; snprintf(p, sizeof p, "%s", low);
    for (int k = 0; k < 2; k++) {
        size_t n = strlen(p);
        if (n > 2 && p[n - 2] == '.' && isdigit((unsigned char)p[n - 1])) p[n - 2] = 0;
    }
    if (!strcmp(p, "msxml2.saxxmlreader")) return &vb_cls_xml_saxreader;
    if (!strcmp(p, "msxml2.mxxmlwriter")) return &vb_cls_xml_mxwriter;
    if (!strcmp(p, "msxml2.saxattributes")) return &vb_cls_xml_saxattributes;
    return 0;
}
int vb_xmlsax_obj(vbobj o)
{
    const vb_class *c = o ? o->cls : 0;
    return c == &vb_cls_xml_saxreader || c == &vb_cls_xml_mxwriter || c == &vb_cls_xml_saxattributes ||
           c == &vb_cls_xml_saxattrs_ev || c == &vb_cls_xml_saxlocator;
}

/* the interfaces (IIDs) the runtime's objects of MSXML answer (TypeOf, Set x As Lib.IFace: vb_typeof_iid) */
int vb_xml_iid(vbobj o, const char *iid)
{
    static const struct { const vb_class *c; const char *iid; } t[] = {
        { &vb_cls_xml_saxreader, "{8C033CAA-6CD6-4F73-B728-4531AF74945F}" },      /* IVBSAXXMLReader */
        { &vb_cls_xml_saxreader, "{A4F96ED0-F829-476E-81C0-CDC7BD2A0802}" },      /* ISAXXMLReader */
        { &vb_cls_xml_saxlocator, "{796E7AC5-5AA2-4EFF-ACAD-3FAAF01A3288}" },     /* IVBSAXLocator */
        { &vb_cls_xml_saxattrs_ev, "{10DC0586-132B-4CAC-8BB3-DB00AC8B7EE0}" },    /* IVBSAXAttributes */
        { &vb_cls_xml_saxattributes, "{10DC0586-132B-4CAC-8BB3-DB00AC8B7EE0}" },
        { &vb_cls_xml_saxattributes, "{F10D27CC-3EC0-415C-8ED8-77AB1C5E7262}" },  /* IMXAttributes */
        { &vb_cls_xml_mxwriter, "{4D7FF4BA-1565-4EA8-94E1-6E724A46F98D}" },       /* IMXWriter */
        { &vb_cls_xml_mxwriter, IID_CONTENT }, { &vb_cls_xml_mxwriter, IID_LEXICAL }, { &vb_cls_xml_mxwriter, IID_DTD },
        { &vb_cls_xml_mxwriter, IID_ERROR }, { &vb_cls_xml_mxwriter, "{E8917260-7579-4BE1-B5DD-7AFBFA6F077B}" },
        { &vb_cls_xml_xmlhttp, "{ED8C108D-4349-11D2-91A4-00C04F7969E8}" },        /* IXMLHTTPRequest */
        { &vb_cls_xml_serverxmlhttp, "{ED8C108D-4349-11D2-91A4-00C04F7969E8}" },
        { &vb_cls_xml_serverxmlhttp, "{2E9196BF-13BA-4DD4-91CA-6C571F281495}" },  /* IServerXMLHTTPRequest */
        { &vb_cls_xml_serverxmlhttp, "{2E01311B-C322-4B0A-BD77-B90CFDC8DCE7}" } };
    o = vb_oid(o);
    if (!o || !iid) return 0;
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) if (o->cls == t[i].c && !strcasecmp(t[i].iid, iid)) return 1;
    extern int vb_xml_iid_more(vbobj o, const char *iid);   /* (xml.c: XSLTemplate, IXSLProcessor ...) */
    return vb_xml_iid_more(o, iid);
}
