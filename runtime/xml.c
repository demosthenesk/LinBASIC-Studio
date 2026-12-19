/* xml.c - MSXML (msxml.dll 2.0, msxml3.dll: the libraries MSXML and MSXML2) written again for LinBASIC Studio:
 * DOMDocument and its nodes (IXMLDOMElement, IXMLDOMAttribute, IXMLDOMText ...), IXMLDOMNodeList /
 * IXMLDOMSelection, IXMLDOMNamedNodeMap, IXMLDOMParseError; loadXML / load / save, text / xml (with the line
 * breaks and tabs MSXML writes where it dropped white space), XSL patterns (the default of DOMDocument) and
 * XPath (setProperty "SelectionLanguage"), typed values of the urn:schemas-microsoft-com:datatypes; the errors
 * (HRESULTs, texts) of msxml3.dll (VB6 oracle rd65 in the Win7 VM). No COM and no Wine: Dim d As New DOMDocument,
 * CreateObject("MSXML2.DOMDocument") on Linux.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include "vbos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <math.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <iconv.h>
#endif

extern const vb_class vb_cls_xml_document, vb_cls_xml_document26, vb_cls_xml_document30, vb_cls_xml_document40,
    vb_cls_xml_document60, vb_cls_xml_ftdocument, vb_cls_xml_ftdocument60, vb_cls_xml_element, vb_cls_xml_attribute, vb_cls_xml_text,
    vb_cls_xml_cdata, vb_cls_xml_comment, vb_cls_xml_pi, vb_cls_xml_fragment, vb_cls_xml_entityref,
    vb_cls_xml_nodelist, vb_cls_xml_selection, vb_cls_xml_nodemap, vb_cls_xml_parseerror, vb_cls_xml_doctype, vb_cls_xml_impl;

enum { XN_ELEMENT = 1, XN_ATTRIBUTE, XN_TEXT, XN_CDATA, XN_ENTITYREF, XN_ENTITY, XN_PI, XN_COMMENT, XN_DOCUMENT,
       XN_DOCTYPE, XN_FRAGMENT, XN_NOTATION };
#define DT_NS "urn:schemas-microsoft-com:datatypes"
#define XMLNS_NS "http://www.w3.org/2000/xmlns/"
#define XML_NS "http://www.w3.org/XML/1998/namespace"

/* ---------------------------------------------------------------- growing strings (UTF-8) */
typedef struct { char *p; int n, cap; } sb;
static void sb_need(sb *b, int k) { if (b->n + k + 1 > b->cap) { b->cap = (b->n + k + 1) * 2 + 32; b->p = realloc(b->p, (size_t)b->cap); } }
static void sb_addn(sb *b, const char *s, int k) { sb_need(b, k); memcpy(b->p + b->n, s, (size_t)k); b->n += k; b->p[b->n] = 0; }
static void sb_add(sb *b, const char *s) { if (s) sb_addn(b, s, (int)strlen(s)); }
static void sb_addc(sb *b, char c) { sb_addn(b, &c, 1); }
static void sb_free(sb *b) { free(b->p); b->p = 0; b->n = b->cap = 0; }
static const char *sb_str(sb *b) { return b->p ? b->p : ""; }
static void sb_utf8(sb *b, unsigned c)
{
    char t[4]; int k = 0;
    if (c < 0x80) t[k++] = (char)c;
    else if (c < 0x800) { t[k++] = (char)(0xC0 | c >> 6); t[k++] = (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { t[k++] = (char)(0xE0 | c >> 12); t[k++] = (char)(0x80 | (c >> 6 & 63)); t[k++] = (char)(0x80 | (c & 63)); }
    else { t[k++] = (char)(0xF0 | c >> 18); t[k++] = (char)(0x80 | (c >> 12 & 63)); t[k++] = (char)(0x80 | (c >> 6 & 63)); t[k++] = (char)(0x80 | (c & 63)); }
    sb_addn(b, t, k);
}
static char *sdup(const char *s) { if (!s) return 0; size_t n = strlen(s); char *r = malloc(n + 1); memcpy(r, s, n + 1); return r; }
static char *sdupn(const char *s, int n) { char *r = malloc((size_t)n + 1); memcpy(r, s, (size_t)n); r[n] = 0; return r; }
static void sset(char **d, const char *s) { char *o = *d; *d = sdup(s); free(o); }
/* the next character of UTF-8 (a bad byte stands for itself) */
static unsigned u8next(const char *s, int *i)
{
    const unsigned char *p = (const unsigned char *)s + *i;
    unsigned c = p[0];
    if (c < 0x80) { (*i)++; return c; }
    if ((c & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { *i += 2; return (c & 31) << 6 | (p[1] & 63); }
    if ((c & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) { *i += 3; return (c & 15) << 12 | (p[1] & 63) << 6 | (p[2] & 63); }
    if ((c & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
        *i += 4; return (c & 7) << 18 | (p[1] & 63) << 12 | (p[2] & 63) << 6 | (p[3] & 63);
    }
    (*i)++; return c;
}
static int is_ws(unsigned c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
static int all_ws(const char *s) { for (; s && *s; s++) if (!is_ws((unsigned char)*s)) return 0; return 1; }
static int name_start(unsigned c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c == ':' || c >= 0xC0; }
static int name_char(unsigned c) { return name_start(c) || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == 0xB7; }

/* ---------------------------------------------------------------- the nodes */
typedef struct xn xn;
typedef struct xdoc {
    int async, vop, pws, resolve, xpath, ver;    /* ver: 20 26 30 40 60 */
    int ft, allowdoc, allowscript, prohibitdtd, multerr, inlineschema;   /* free threaded; the properties of 4.0 / 6.0 */
    char *selns, *url;
    vb_i32 ecode, eline, epos, efpos; char *ereason, *esrc, *eurl;
    char *dtraw, *expath;                        /* the DOCTYPE as written; errorXPath of the parse error (4.0 / 6.0) */
    struct gram *dtd;                            /* the DTD (xmlval.inc) */
    vbobj schemas, eall;                         /* the XMLSchemaCache of schemas; allErrors of the parse error */
} xdoc;
struct xn {
    vbobjh h;
    int type;
    char *name, *uri, *value;
    xn *parent;                                  /* (weak) */
    xn **kids; int nk, ck;                       /* (each holds a reference) */
    xn **attrs; int na, ca;
    xn *doc;                                     /* the owner document (weak; 0 when it is gone) */
    unsigned wsbefore : 1, wsend : 1;            /* white space was dropped before it / before the end tag */
    unsigned noesc : 1, isid : 1, dflt : 1;      /* text without escaping (XSLT); an attribute of type ID; a default of a DTD */
    unsigned full : 1;                           /* an element written <x></x>: so written again */
    unsigned vbad : 1;                           /* (validation: it failed) */
    int p0, p1;                                  /* (the parse: the end of its start tag / the name of its end tag, a text's start) */
    char *sdt;                                   /* the datatype a schema (XDR) gives it */
    xn *owner;                                   /* an attribute: its element (weak) */
    xdoc *d;                                     /* a document: its settings */
};
typedef struct gram gram;
static void gram_release(gram *g);                /* (xmlval.inc) */
static const vb_class *xn_class(int type)
{
    switch (type) {
    case XN_ELEMENT: return &vb_cls_xml_element;
    case XN_ATTRIBUTE: return &vb_cls_xml_attribute;
    case XN_TEXT: return &vb_cls_xml_text;
    case XN_CDATA: return &vb_cls_xml_cdata;
    case XN_COMMENT: return &vb_cls_xml_comment;
    case XN_PI: return &vb_cls_xml_pi;
    case XN_FRAGMENT: return &vb_cls_xml_fragment;
    case XN_ENTITYREF: return &vb_cls_xml_entityref;
    case XN_DOCTYPE: return &vb_cls_xml_doctype;
    default: return &vb_cls_xml_document;
    }
}
static xn *xn_new(xn *doc, int type, const char *name, const char *value)
{
    xn *n = (xn *)vb_onew(xn_class(type));      /* (a temporary reference: the caller keeps or gives it) */
    vb_oaddref((vbobj)n);
    n->type = type; n->name = sdup(name); n->value = sdup(value); n->doc = doc;
    return n;
}
static xn *xn_of(vbobj o) { return (xn *)vb_oid(o); }
static int is_node_class(const vb_class *c)
{
    return c == &vb_cls_xml_element || c == &vb_cls_xml_attribute || c == &vb_cls_xml_text || c == &vb_cls_xml_cdata ||
           c == &vb_cls_xml_comment || c == &vb_cls_xml_pi || c == &vb_cls_xml_fragment || c == &vb_cls_xml_entityref ||
           c == &vb_cls_xml_document || c == &vb_cls_xml_document26 || c == &vb_cls_xml_document30 ||
           c == &vb_cls_xml_document40 || c == &vb_cls_xml_document60 || c == &vb_cls_xml_ftdocument || c == &vb_cls_xml_ftdocument60 ||
           c == &vb_cls_xml_doctype;
}
static xn *vnode(vbvar v)                       /* a node in a Variant, or 0 */
{
    if (v.vt != VT_DISPATCH || !v.u.o) return 0;
    vbobj o = vb_oid(v.u.o);
    return o && is_node_class(o->cls) ? (xn *)o : 0;
}
static void kid_insert(xn *p, xn *c, int at)    /* (c gets a reference of p) */
{
    if (p->nk == p->ck) { p->ck = p->ck * 2 + 4; p->kids = realloc(p->kids, sizeof(xn *) * (size_t)p->ck); }
    if (at < 0 || at > p->nk) at = p->nk;
    memmove(p->kids + at + 1, p->kids + at, sizeof(xn *) * (size_t)(p->nk - at));
    p->kids[at] = c; p->nk++;
    vb_oaddref((vbobj)c);
    c->parent = p;
}
static int kid_index(xn *p, xn *c) { for (int i = 0; i < p->nk; i++) if (p->kids[i] == c) return i; return -1; }
static void kid_remove(xn *p, int i)            /* (the reference of p goes) */
{
    xn *c = p->kids[i];
    memmove(p->kids + i, p->kids + i + 1, sizeof(xn *) * (size_t)(p->nk - i - 1));
    p->nk--;
    c->parent = 0; c->wsbefore = 0;
    vb_orelease((vbobj)c);
}
static void attr_add(xn *e, xn *a)
{
    if (e->na == e->ca) { e->ca = e->ca * 2 + 4; e->attrs = realloc(e->attrs, sizeof(xn *) * (size_t)e->ca); }
    e->attrs[e->na++] = a;
    vb_oaddref((vbobj)a);
    a->parent = 0;                               /* (an attribute has no parentNode) */
    a->owner = e;
}
static void attr_remove(xn *e, int i)
{
    xn *a = e->attrs[i];
    memmove(e->attrs + i, e->attrs + i + 1, sizeof(xn *) * (size_t)(e->na - i - 1));
    e->na--;
    a->owner = 0;
    vb_orelease((vbobj)a);
}
static int attr_find(xn *e, const char *name) { for (int i = 0; i < e->na; i++) if (!strcmp(e->attrs[i]->name, name)) return i; return -1; }
static void xn_detach_tree(xn *n)               /* (a document that goes: its nodes forget it) */
{
    n->doc = 0;
    for (int i = 0; i < n->nk; i++) xn_detach_tree(n->kids[i]);
    for (int i = 0; i < n->na; i++) xn_detach_tree(n->attrs[i]);
}
static void xn_clear(vbobj o)
{
    xn *n = (xn *)o;
    if (n->type == XN_DOCUMENT) for (int i = 0; i < n->nk; i++) xn_detach_tree(n->kids[i]);
    for (int i = 0; i < n->nk; i++) { n->kids[i]->parent = 0; vb_orelease((vbobj)n->kids[i]); }
    for (int i = 0; i < n->na; i++) { n->attrs[i]->owner = 0; vb_orelease((vbobj)n->attrs[i]); }
    free(n->kids); free(n->attrs); n->kids = 0; n->attrs = 0; n->nk = n->na = 0;
    free(n->name); free(n->uri); free(n->value); free(n->sdt); n->name = n->uri = n->value = n->sdt = 0;
    if (n->d) {
        free(n->d->selns); free(n->d->url); free(n->d->ereason); free(n->d->esrc); free(n->d->eurl);
        free(n->d->dtraw); free(n->d->expath); gram_release(n->d->dtd);
        if (n->d->schemas) vb_orelease(n->d->schemas);
        if (n->d->eall) vb_orelease(n->d->eall);
        free(n->d); n->d = 0;
    }
}
static void doc_empty(xn *d)
{
    while (d->nk) { xn_detach_tree(d->kids[0]); kid_remove(d, 0); }
}
static xn *doc_root(xn *d) { for (int i = 0; i < d->nk; i++) if (d->kids[i]->type == XN_ELEMENT) return d->kids[i]; return 0; }
static xdoc *docset(xn *n)                      /* the settings of a node's document (defaults without one) */
{
    static xdoc none = { 1, 1, 0, 1, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    xn *d = n->type == XN_DOCUMENT ? n : n->doc;
    return d && d->d ? d->d : &none;
}
static const char *local_of(const char *q) { const char *c = q ? strchr(q, ':') : 0; return c ? c + 1 : (q ? q : ""); }
static char *prefix_of(const char *q) { const char *c = q ? strchr(q, ':') : 0; return c ? sdupn(q, (int)(c - q)) : sdup(""); }

/* ---------------------------------------------------------------- errors (as msxml3.dll / msxml6.dll give them) */
#define E_FAIL_ ((vb_i32)0x80004005u)
#define E_INVALIDARG_ ((vb_i32)0x80070057u)
static int xml_ver_now = 30;                    /* the version of the document of the call now (its texts, its DLL) */
static void xml_ver_of(xn *n) { xml_ver_now = docset(n)->ver; }
static const char *xml_dll(void) { return xml_ver_now >= 60 ? "msxml6.dll" : "msxml3.dll"; }
/* an error of MSXML with its text: HelpContext 1000440 (vb_raise_srv); msxml6.dll writes "node" where msxml3.dll
   writes "Node", and gives E_INVALIDARG for an operation a node of that type can not do (VB6 + MSXML, Win7-32:
   VB-TESTS/DEV-COM438b xmlerr) */
static void xerr(vb_i32 hr, const char *text)
{
    sb b = { 0 };
    if (xml_ver_now >= 60) {
        for (const char *p = text; *p; p++)
            if (!strncmp(p, "Node", 4) && (p == text || !isalpha((unsigned char)p[-1])) && !isalpha((unsigned char)p[4])) { sb_add(&b, "node"); p += 3; }
            else sb_addc(&b, *p);
        if (hr == E_FAIL_ && !strncmp(text, "This operation can not be performed with a ", 43)) hr = E_INVALIDARG_;
    } else sb_add(&b, text);
    sb_add(&b, "\r\n");
    vb_raise_srv(hr, vb_sfromutf8(xml_dll()), vb_sfromutf8(sb_str(&b)), 0);
    sb_free(&b);
}
static const char *type_upper(int t)
{
    static const char *n[] = { "", "ELEMENT", "ATTRIBUTE", "PCDATA", "CDATA", "ENTITYREFERENCE", "ENTITY", "PROCESSINGINSTRUCTION",
                               "COMMENT", "DOCUMENT", "DOCUMENTTYPE", "DOCUMENTFRAGMENT", "NOTATION" };
    return t >= 0 && t <= 12 ? n[t] : "";
}
static void err_type(int t)
{
    char m[128];
    snprintf(m, sizeof m, "This operation can not be performed with a Node of type %s.", type_upper(t));
    xerr(E_FAIL_, m);
}

/* ---------------------------------------------------------------- the parser */
typedef struct {
    const char *s; int n, i;                     /* UTF-8, its length, where */
    int line, lstart;                            /* the line (1 ...) and the byte its line starts at */
    xn *doc; int pws;
    vb_i32 code; char *reason; int eline, epos, efpos; char *esrc;
    char **nsp; char **nsu; int nns, cns;        /* the namespaces in scope: prefix, URI */
    char *expath; int xschema, tstart, edepth;   /* errorXPath of its error; an x-schema: namespace; a text's start; entities in entities */
    int tagat;                                   /* the name of the start tag being read (its error "Element was not closed.") */
} xparse;
static int parse_doctype(xparse *P);              /* (xmlval.inc) */
static int content_entity(xparse *P, xn *parent, sb *t, int *pws);
static int attr_entity(xparse *P, const char *nm, sb *b);
static char *ent_xpath(xn *parent);
static void dtd_defaults(xn *d);
static int val_load(xn *d, xparse *P);
static int cpos(xparse *P, int byte)            /* the column (1 ...) of a byte of the line, in characters */
{
    int k = 0;
    for (int j = P->lstart; j < byte && j < P->n;) { u8next(P->s, &j); k++; }
    return k + 1;
}
static int chars_to(xparse *P, int byte) { int k = 0; for (int j = 0; j < byte && j < P->n;) { u8next(P->s, &j); k++; } return k; }
static int perr(xparse *P, vb_i32 code, const char *reason, int at)
{
    if (P->code) return 0;
    P->code = code;
    P->reason = sdup(reason);
    if (at < 0) at = P->i;
    if (at > P->n) at = P->n;
    int ls = 0, ln = 1;
    for (int j = 0; j < at; j++) if (P->s[j] == '\n') { ln++; ls = j + 1; }
    P->lstart = ls; P->eline = ln;
    P->epos = cpos(P, at); P->efpos = chars_to(P, at);
    int le = ls;
    while (le < P->n && P->s[le] != '\n' && P->s[le] != '\r') le++;
    P->esrc = sdupn(P->s + ls, le - ls);
    return 0;
}
/* an error MSXML gives without a place (line, linepos, filepos 0, srcText ""): the end of the input with tags open,
   a document without an element (VB6 + MSXML: DEV-COM438b xmlq2) */
static int perr_nopos(xparse *P, vb_i32 code, const char *reason)
{
    if (P->code) return 0;
    P->code = code; P->reason = sdup(reason);
    P->eline = 0; P->epos = 0; P->efpos = 0; P->esrc = sdup("");
    return 0;
}
static int at_eof(xparse *P) { return P->i >= P->n; }
static int peek(xparse *P) { return P->i < P->n ? (unsigned char)P->s[P->i] : -1; }
static int starts(xparse *P, const char *t) { size_t k = strlen(t); return (size_t)(P->n - P->i) >= k && !memcmp(P->s + P->i, t, k); }
static void skip_ws(xparse *P) { while (P->i < P->n && is_ws((unsigned char)P->s[P->i])) P->i++; }
static char *read_name(xparse *P)
{
    int b = P->i, j = P->i;
    if (j >= P->n) return 0;
    unsigned c = u8next(P->s, &j);
    if (!name_start(c)) return 0;
    P->i = j;
    while (P->i < P->n) {
        j = P->i;
        c = u8next(P->s, &j);
        if (!name_char(c)) break;
        P->i = j;
    }
    return sdupn(P->s + b, P->i - b);
}
/* &...; at P->i (after '&'): its text into b */
static int read_ref(xparse *P, sb *b)
{
    int b0 = P->i - 1;
    if (peek(P) == '#') {
        P->i++;
        int hex = 0; unsigned long v = 0; int any = 0;
        if (peek(P) == 'x') { hex = 1; P->i++; }
        while (!at_eof(P) && peek(P) != ';') {
            int c = peek(P);
            if (hex && isxdigit(c)) v = v * 16 + (unsigned long)(isdigit(c) ? c - '0' : (tolower(c) - 'a' + 10));
            else if (!hex && isdigit(c)) v = v * 10 + (unsigned long)(c - '0');
            else return perr(P, (vb_i32)0xC00CE50Cu, "Invalid character in character entity reference", P->i) ;
            P->i++; any = 1;
        }
        if (!any || at_eof(P)) return perr(P, (vb_i32)0xC00CE50Cu, "Invalid character in character entity reference", P->i);
        P->i++;
        sb_utf8(b, (unsigned)v);
        return 1;
    }
    char *nm = read_name(P);
    if (!nm || peek(P) != ';') { free(nm); return perr(P, (vb_i32)0xC00CE50Bu, "Whitespace is not allowed at this location.", b0); }
    P->i++;
    const char *t = !strcmp(nm, "lt") ? "<" : !strcmp(nm, "gt") ? ">" : !strcmp(nm, "amp") ? "&" : !strcmp(nm, "quot") ? "\"" :
                    !strcmp(nm, "apos") ? "'" : 0;
    if (!t) {
        int r = attr_entity(P, nm, b);
        if (r >= 0) { free(nm); return r; }
        char m[300];
        snprintf(m, sizeof m, "Reference to undefined entity '%s'.", nm);
        free(nm);
        return perr(P, (vb_i32)0xC00CE002u, m, b0 + 1);
    }
    free(nm);
    sb_add(b, t);
    return 1;
}
static const char *ns_lookup(xparse *P, const char *pfx)
{
    if (!strcmp(pfx, "xml")) return XML_NS;
    if (!strcmp(pfx, "xmlns")) return XMLNS_NS;
    for (int k = P->nns - 1; k >= 0; k--) if (!strcmp(P->nsp[k], pfx)) return P->nsu[k];
    return 0;
}
static void ns_push(xparse *P, const char *p, const char *u)
{
    if (P->nns == P->cns) { P->cns = P->cns * 2 + 8; P->nsp = realloc(P->nsp, sizeof(char *) * (size_t)P->cns); P->nsu = realloc(P->nsu, sizeof(char *) * (size_t)P->cns); }
    P->nsp[P->nns] = sdup(p); P->nsu[P->nns] = sdup(u); P->nns++;
}
static void ns_pop(xparse *P, int to) { while (P->nns > to) { P->nns--; free(P->nsp[P->nns]); free(P->nsu[P->nns]); } }
static int parse_attrs(xparse *P, xn *e, int *empty)
{
    int dup = 0;                                 /* (MSXML: a duplicate attribute is an error at the end of the tag) */
    for (;;) {
        int had = P->i;
        skip_ws(P);
        if (at_eof(P)) {
            if (e->type == XN_ELEMENT) return perr(P, (vb_i32)0xC00CE55Eu, "Element was not closed.", P->tagat);
            return perr(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input.", P->i);
        }
        if (starts(P, "/>")) { P->i += 2; *empty = 1; return dup ? perr(P, (vb_i32)0xC00CE554u, "Duplicate attribute.", P->i) : 1; }
        if (peek(P) == '>') { P->i++; *empty = 0; return dup ? perr(P, (vb_i32)0xC00CE554u, "Duplicate attribute.", P->i) : 1; }
        if (e->type == XN_PI && starts(P, "?>")) { P->i += 2; return 1; }
        if (P->i == had && e->na) return perr(P, (vb_i32)0xC00CE513u, "Missing whitespace.", P->i);
        int ab = P->i;
        char *nm = read_name(P);
        if (!nm) return perr(P, (vb_i32)0xC00CE504u, "A name was started with an invalid character.", P->i);
        int afterws = P->i;
        skip_ws(P);
        if (peek(P) != '=' && P->i == afterws && (peek(P) == '>' || peek(P) == '/')) { free(nm); return perr(P, (vb_i32)0xC00CE505u, "A name contained an invalid character.", P->i); }
        if (peek(P) != '=') { free(nm); return perr(P, (vb_i32)0xC00CE513u, "Missing equals sign between attribute and attribute value.", P->i); }
        P->i++;
        skip_ws(P);
        int q = peek(P);
        if (q != '"' && q != '\'') { free(nm); return perr(P, (vb_i32)0xC00CE502u, "A string literal was expected, but no opening quote character was found.", P->i); }
        P->i++;
        sb v = { 0 };
        while (!at_eof(P) && peek(P) != q) {
            int c = peek(P);
            if (c == '<') { free(nm); sb_free(&v); return perr(P, (vb_i32)0xC00CE512u, "The character '<' cannot be used in an attribute value.", P->i); }
            if (c == '&') { P->i++; if (!read_ref(P, &v)) { free(nm); sb_free(&v); return 0; } continue; }
            if (c == '\r') { sb_addc(&v, ' '); P->i++; if (peek(P) == '\n') P->i++; continue; }
            if (c == '\n' || c == '\t') { sb_addc(&v, ' '); P->i++; continue; }
            sb_addc(&v, (char)c); P->i++;
        }
        if (at_eof(P)) { free(nm); sb_free(&v); return perr(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input.", P->i); }
        P->i++;
        if (attr_find(e, nm) >= 0) { free(nm); sb_free(&v); dup = 1; (void)ab; continue; }
        xn *a = xn_new(P->doc, XN_ATTRIBUTE, nm, sb_str(&v));
        attr_add(e, a);
        vb_orelease((vbobj)a);
        free(nm); sb_free(&v);
    }
}
static int parse_content(xparse *P, xn *parent, int depth);
static int text_node(xparse *P, xn *parent, sb *t, int *pending_ws)
{
    if (!t->n) return 1;
    int xsltext = parent->type == XN_ELEMENT && parent->uri && !strcmp(parent->uri, "http://www.w3.org/1999/XSL/Transform") &&
                  !strcmp(local_of(parent->name), "text");   /* (xsl:text keeps its white space) */
    if (!P->pws && !xsltext && all_ws(t->p)) { *pending_ws = 1; t->n = 0; t->p[0] = 0; return 1; }
    xn *x = xn_new(P->doc, XN_TEXT, 0, t->p);
    x->wsbefore = 0; x->p0 = P->tstart;
    kid_insert(parent, x, -1);
    vb_orelease((vbobj)x);
    t->n = 0; t->p[0] = 0;
    return 1;
}
static void add_kid(xparse *P, xn *parent, xn *k, int *pending_ws)
{
    (void)P;
    k->wsbefore = (unsigned)*pending_ws; *pending_ws = 0;
    kid_insert(parent, k, -1);
    vb_orelease((vbobj)k);
}
static int parse_pi(xparse *P, xn *parent, int *pending_ws, int top)
{
    int b0 = P->i;
    P->i += 2;
    char *nm = read_name(P);
    if (!nm) return perr(P, (vb_i32)0xC00CE504u, "A name was started with an invalid character.", P->i);
    if (!strcasecmp(nm, "xml")) {
        if (!top || b0 != 0 || parent->nk) { free(nm); return perr(P, (vb_i32)0xC00CE509u, "Invalid xml declaration.", P->i); }
        xn *pi = xn_new(P->doc, XN_PI, "xml", 0);
        int e = 0;
        if (!parse_attrs(P, pi, &e)) { vb_orelease((vbobj)pi); free(nm); return 0; }
        sb v = { 0 };                            /* (its data: the pseudo-attributes as written) */
        for (int k = 0; k < pi->na; k++) {
            if (k) sb_addc(&v, ' ');
            sb_add(&v, pi->attrs[k]->name); sb_add(&v, "=\""); sb_add(&v, pi->attrs[k]->value); sb_addc(&v, '"');
        }
        pi->value = sdup(sb_str(&v)); sb_free(&v);
        add_kid(P, parent, pi, pending_ws);
        free(nm);
        return 1;
    }
    skip_ws(P);
    int db = P->i;
    while (!at_eof(P) && !starts(P, "?>")) P->i++;
    if (at_eof(P)) { free(nm); return perr(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input.", P->i); }
    char *data = sdupn(P->s + db, P->i - db);
    P->i += 2;
    add_kid(P, parent, xn_new(P->doc, XN_PI, nm, data), pending_ws);
    free(nm); free(data);
    return 1;
}
static int parse_comment(xparse *P, xn *parent, int *pending_ws)
{
    P->i += 4;
    int db = P->i;
    while (!at_eof(P) && !starts(P, "-->")) P->i++;
    if (at_eof(P)) return perr(P, (vb_i32)0xC00CE561u, "A comment was not closed.", db);
    char *v = sdupn(P->s + db, P->i - db);
    P->i += 3;
    add_kid(P, parent, xn_new(P->doc, XN_COMMENT, 0, v), pending_ws);
    free(v);
    return 1;
}
static int parse_element(xparse *P, xn *parent, int depth, int *pending_ws)
{
    P->i++;
    if (P->i < P->n && is_ws((unsigned char)P->s[P->i])) return perr(P, (vb_i32)0xC00CE50Bu, "Whitespace is not allowed at this location.", P->i);
    P->tagat = P->i;
    char *nm = read_name(P);
    if (!nm) return perr(P, (vb_i32)0xC00CE504u, "A name was started with an invalid character.", P->i);
    xn *e = xn_new(P->doc, XN_ELEMENT, nm, 0);
    int empty = 0, nsmark = P->nns;
    if (!parse_attrs(P, e, &empty)) { vb_orelease((vbobj)e); free(nm); return 0; }
    e->p0 = e->p1 = P->i;
    for (int k = 0; k < e->na; k++) {           /* its namespace declarations */
        xn *a = e->attrs[k];
        if (!strcmp(a->name, "xmlns")) ns_push(P, "", a->value);
        else if (!strncmp(a->name, "xmlns:", 6)) ns_push(P, a->name + 6, a->value);
    }
    char *pf = prefix_of(nm);
    const char *u = ns_lookup(P, pf);
    if (*pf && !u) {
        char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", pf);
        free(pf); free(nm); vb_orelease((vbobj)e); ns_pop(P, nsmark);
        return perr(P, (vb_i32)0xC00CE01Du, m, P->i);
    }
    if (u && *u) e->uri = sdup(u);
    if (u && !strncmp(u, "x-schema:", 9)) P->xschema = 1;
    free(pf);
    for (int k = 0; k < e->na; k++) {
        xn *a = e->attrs[k];
        if (!strcmp(a->name, "xmlns") || !strncmp(a->name, "xmlns:", 6)) { a->uri = sdup(XMLNS_NS); continue; }
        char *ap = prefix_of(a->name);
        if (*ap) {
            const char *au = ns_lookup(P, ap);
            if (!au) {
                char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", ap);
                free(ap); free(nm); vb_orelease((vbobj)e); ns_pop(P, nsmark);
                return perr(P, (vb_i32)0xC00CE01Du, m, P->i);
            }
            a->uri = sdup(au);
        }
        free(ap);
    }
    add_kid(P, parent, e, pending_ws);
    if (!empty) {
        e->full = 1;
        int savepws = P->pws;
        int k = attr_find(e, "xml:space");
        if (k >= 0) P->pws = !strcmp(e->attrs[k]->value, "preserve") ? 1 : !strcmp(e->attrs[k]->value, "default") ? P->pws : P->pws;
        if (!parse_content(P, e, depth + 1)) { P->pws = savepws; free(nm); ns_pop(P, nsmark); return 0; }
        P->pws = savepws;
        /* </name> */
        P->i += 2;
        e->p1 = P->i;
        int nb = P->i;
        char *en = read_name(P);
        if (!en || strcmp(en, nm)) {
            char m[600];
            snprintf(m, sizeof m, "End tag '%s' does not match the start tag '%s'.", en ? en : "", nm);
            int at = P->i > nb ? P->i - 1 : P->i;
            free(en); free(nm); ns_pop(P, nsmark);
            return perr(P, (vb_i32)0xC00CE56Du, m, at);
        }
        free(en);
        skip_ws(P);
        if (peek(P) != '>') { free(nm); ns_pop(P, nsmark); return perr(P, (vb_i32)0xC00CE506u, "Expecting '>'.", P->i); }
        P->i++;
    }
    free(nm);
    ns_pop(P, nsmark);
    return 1;
}
/* the content of an element up to its end tag (P->i at "</"), or of a document fragment to the end */
static int parse_content(xparse *P, xn *parent, int depth)
{
    sb t = { 0 }; int pws = 0;
    sb_add(&t, "");
    for (;;) {
        if (at_eof(P)) {
            sb_free(&t);
            if (parent->type == XN_ELEMENT) {
                sb m = { 0 }; sb_add(&m, "The following tags were not closed: ");   /* (the outermost first) */
                int nq = 0;
                for (xn *q = parent; q && q->type == XN_ELEMENT; q = q->parent) nq++;
                for (int k = nq - 1; k >= 0; k--) {
                    xn *q = parent; for (int j = 0; j < k; j++) q = q->parent;
                    if (k != nq - 1) sb_add(&m, ", ");
                    sb_add(&m, q->name);
                }
                sb_addc(&m, '.');
                perr_nopos(P, (vb_i32)0xC00CE553u, sb_str(&m));
                sb_free(&m);
                return 0;
            }
            return 1;
        }
        int c = peek(P);
        if (c == '<') {
            if (!text_node(P, parent, &t, &pws)) { sb_free(&t); return 0; }
            int ok;
            if (starts(P, "</")) { parent->wsend = (unsigned)pws; sb_free(&t); return 1; }
            else if (starts(P, "<!--")) ok = parse_comment(P, parent, &pws);
            else if (starts(P, "<![CDATA[")) {
                int cb = P->i;
                P->i += 9;
                int db = P->i;
                while (!at_eof(P) && !starts(P, "]]>")) P->i++;
                if (at_eof(P)) { sb_free(&t); return perr(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input.", P->i); }
                char *v = sdupn(P->s + db, P->i - db);
                P->i += 3;
                xn *cd = xn_new(P->doc, XN_CDATA, 0, v); cd->p0 = cb;
                add_kid(P, parent, cd, &pws);
                free(v);
                ok = 1;
            } else if (starts(P, "<?")) ok = parse_pi(P, parent, &pws, 0);
            else ok = parse_element(P, parent, depth, &pws);
            if (!ok) { sb_free(&t); return 0; }
            continue;
        }
        if (!t.n) P->tstart = P->i;
        if (c == '&') {
            int r = content_entity(P, parent, &t, &pws);   /* (an entity of the DTD: an entity reference node) */
            if (!r) { sb_free(&t); return 0; }
            if (r == 1) continue;
            P->i++;
            if (!read_ref(P, &t)) {
                if (P->code == (vb_i32)0xC00CE002u && !P->expath) P->expath = ent_xpath(parent);
                sb_free(&t); return 0;
            }
            continue;
        }
        if (c == '\r') { sb_addc(&t, '\n'); P->i++; if (peek(P) == '\n') P->i++; continue; }
        if (c == '\n') P->line++;
        sb_addc(&t, (char)c); P->i++;
    }
}
static int parse_doc(xparse *P)
{
    xn *d = P->doc;
    int pws = 0, root = 0;
    if (P->n >= 3 && !memcmp(P->s, "\xEF\xBB\xBF", 3)) P->i = 3;
    for (;;) {
        skip_ws(P);
        if (at_eof(P)) break;
        int ok;
        if (starts(P, "<?")) ok = parse_pi(P, d, &pws, 1);
        else if (starts(P, "<!--")) ok = parse_comment(P, d, &pws);
        else if (starts(P, "<!DOCTYPE")) {
            if (root) return perr(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document.", P->i);
            ok = parse_doctype(P);
        } else if (peek(P) == '<' && !starts(P, "</")) {
            if (root) return perr(P, (vb_i32)0xC00CE555u, "Only one top level element is allowed in an XML document.", P->i + 1);
            ok = parse_element(P, d, 0, &pws);
            root = 1;
        } else return perr(P, (vb_i32)0xC00CE556u, "Invalid at the top level of the document.", P->i);
        if (!ok) return 0;
    }
    if (!root) return perr_nopos(P, (vb_i32)0xC00CE558u, "XML document must have a top level element.");
    for (int k = 0; k < d->nk; k++) d->kids[k]->wsbefore = 0;
    return 1;
}
static void doc_seterr(xn *d, vb_i32 code, const char *reason, int line, int pos, int fpos, const char *src)
{
    xdoc *x = d->d;
    x->ecode = code; x->eline = line; x->epos = pos; x->efpos = fpos;
    free(x->ereason); free(x->esrc); free(x->eurl);
    x->ereason = 0; x->esrc = 0; x->eurl = 0;
    if (reason) { sb b = { 0 }; sb_add(&b, reason); sb_add(&b, "\r\n"); x->ereason = sdup(sb_str(&b)); sb_free(&b); }
    x->esrc = sdup(src);
    x->eurl = sdup(x->url);
    free(x->expath); x->expath = 0;
    if (x->eall) { vb_orelease(x->eall); x->eall = 0; }
}
static void doc_nodtd(xn *d) { free(d->d->dtraw); d->d->dtraw = 0; gram_release(d->d->dtd); d->d->dtd = 0; }
static int doc_parse(xn *d, const char *s, int n)
{
    doc_empty(d);
    doc_nodtd(d);
    xparse P; memset(&P, 0, sizeof P);
    P.s = s; P.n = n; P.line = 1; P.doc = d; P.pws = d->d->pws;
    int ok = parse_doc(&P);
    ns_pop(&P, 0); free(P.nsp); free(P.nsu);
    if (!ok) {
        doc_empty(d); doc_nodtd(d);
        doc_seterr(d, P.code, P.reason, P.eline, P.epos, P.efpos, P.esrc);
        if (d->d->ver >= 40) { d->d->expath = P.expath; P.expath = 0; }
    } else {
        doc_seterr(d, 0, 0, 0, 0, 0, 0);
        dtd_defaults(d);
        if (d->d->vop && !val_load(d, &P)) { doc_empty(d); doc_nodtd(d); ok = 0; }   /* (val_load: the error) */
    }
    free(P.reason); free(P.esrc); free(P.expath);
    return ok;
}

/* ---------------------------------------------------------------- text, xml */
static int depth_of(xn *n) { int k = 0; for (xn *p = n->parent; p && p->type == XN_ELEMENT; p = p->parent) k++; return k; }
static void esc_text(sb *b, const char *s, int attr)
{
    for (; *s; s++) {
        char c = *s;
        if (c == '&') sb_add(b, "&amp;");
        else if (c == '<') sb_add(b, "&lt;");
        else if (c == '>' && !attr) sb_add(b, "&gt;");
        else if (c == '"' && attr) sb_add(b, "&quot;");
        else if (c == '\n') sb_add(b, attr ? "&#10;" : "\r\n");
        else if (c == '\r') sb_add(b, attr ? "&#13;" : "\r");
        else sb_addc(b, c);
    }
}
typedef struct { const char **p; const char **u; int n; } nsctx;
static const char *ctx_lookup(nsctx *c, const char *p) { for (int k = c->n - 1; k >= 0; k--) if (!strcmp(c->p[k], p)) return c->u[k]; return 0; }
static void ctx_push(nsctx *c, const char *p, const char *u)
{
    c->p = realloc(c->p, sizeof(char *) * (size_t)(c->n + 1)); c->u = realloc(c->u, sizeof(char *) * (size_t)(c->n + 1));
    c->p[c->n] = p; c->u[c->n] = u; c->n++;
}
static void ser_decl(sb *b, nsctx *c, const char *pfx, const char *uri)   /* a declaration it needs here */
{
    const char *has = ctx_lookup(c, pfx);
    if (!uri) uri = "";
    if (has ? !strcmp(has, uri) : !*uri) return;
    if (!strcmp(pfx, "xml") || !strcmp(pfx, "xmlns")) return;
    sb_add(b, *pfx ? " xmlns:" : " xmlns");
    sb_add(b, pfx);
    sb_add(b, "=\""); esc_text(b, uri, 1); sb_addc(b, '"');
    ctx_push(c, pfx, uri);
}
static void ser(xn *n, sb *b, nsctx *c, int forsave)
{
    switch (n->type) {
    case XN_TEXT: esc_text(b, n->value ? n->value : "", 0); return;
    case XN_CDATA: sb_add(b, "<![CDATA["); sb_add(b, n->value); sb_add(b, "]]>"); return;
    case XN_COMMENT: sb_add(b, "<!--"); sb_add(b, n->value); sb_add(b, "-->"); return;
    case XN_ENTITYREF: sb_addc(b, '&'); sb_add(b, n->name); sb_addc(b, ';'); return;
    case XN_DOCTYPE: {                           /* (as it was written) */
        const char *r = n->doc && n->doc->d && n->doc->d->dtraw ? n->doc->d->dtraw : 0;
        if (!r) { sb_add(b, "<!DOCTYPE "); sb_add(b, n->name); sb_addc(b, '>'); return; }
        for (; *r; r++) { if (*r == '\n') sb_add(b, "\r\n"); else sb_addc(b, *r); }
        return;
    }
    case XN_ATTRIBUTE: sb_add(b, n->name); sb_add(b, "=\""); esc_text(b, n->value ? n->value : "", 1); sb_addc(b, '"'); return;
    case XN_PI:
        sb_add(b, "<?"); sb_add(b, n->name);
        if (!strcmp(n->name, "xml") && n->na) {   /* (the declaration: its encoding only in a file) */
            for (int k = 0; k < n->na; k++) {
                if (!forsave && !strcmp(n->attrs[k]->name, "encoding") && strcasecmp(n->attrs[k]->value, "UTF-16")) continue;
                sb_addc(b, ' '); ser(n->attrs[k], b, c, forsave);
            }
        } else if (n->value && *n->value) { sb_addc(b, ' '); sb_add(b, n->value); }
        sb_add(b, "?>");
        return;
    case XN_DOCUMENT: case XN_FRAGMENT:
        for (int k = 0; k < n->nk; k++) {
            ser(n->kids[k], b, c, forsave);
            if (n->type == XN_DOCUMENT) sb_add(b, "\r\n");
        }
        return;
    default: break;
    }
    int mark = c->n;
    for (int k = 0; k < n->na; k++) {           /* (its own declarations are in scope for itself) */
        xn *a = n->attrs[k];
        if (!strcmp(a->name, "xmlns")) ctx_push(c, "", a->value);
        else if (!strncmp(a->name, "xmlns:", 6)) ctx_push(c, a->name + 6, a->value);
    }
    sb_addc(b, '<'); sb_add(b, n->name);
    char *pf = prefix_of(n->name);
    ser_decl(b, c, pf, n->uri);
    free(pf);
    for (int k = 0; k < n->na; k++) {
        xn *a = n->attrs[k];
        if (a->dflt) continue;                   /* (a default of the DTD / schema is not written) */
        if (strcmp(a->name, "xmlns") && strncmp(a->name, "xmlns:", 6)) {
            char *ap = prefix_of(a->name);
            if (*ap) ser_decl(b, c, ap, a->uri);
            free(ap);
        }
        sb_addc(b, ' '); ser(a, b, c, forsave);
    }
    if (!n->nk && !n->full) sb_add(b, "/>");
    else if (!n->nk) { sb_add(b, "></"); sb_add(b, n->name); sb_addc(b, '>'); }
    else {
        sb_addc(b, '>');
        int d = depth_of(n);
        for (int k = 0; k < n->nk; k++) {
            if (n->kids[k]->wsbefore) { sb_add(b, "\r\n"); for (int t = 0; t <= d; t++) sb_addc(b, '\t'); }
            ser(n->kids[k], b, c, forsave);
        }
        if (n->wsend) { sb_add(b, "\r\n"); for (int t = 0; t < d; t++) sb_addc(b, '\t'); }
        sb_add(b, "</"); sb_add(b, n->name); sb_addc(b, '>');
    }
    c->n = mark;
}
static char *xml_of(xn *n, int forsave)
{
    sb b = { 0 }; nsctx c = { 0 };
    sb_add(&b, "");
    /* the declarations of its ancestors are not written with a node: they come where it needs them */
    ser(n, &b, &c, forsave);
    free(c.p); free(c.u);
    return b.p;
}
static void gather(xn *n, sb *b)
{
    for (int k = 0; k < n->nk; k++) {
        xn *c = n->kids[k];
        if (c->wsbefore && b->n && !is_ws((unsigned char)b->p[b->n - 1])) sb_addc(b, ' ');
        if (c->type == XN_TEXT || c->type == XN_CDATA) sb_add(b, c->value);
        else if (c->type == XN_ELEMENT || c->type == XN_ENTITYREF) gather(c, b);
    }
    if (n->wsend && b->n && !is_ws((unsigned char)b->p[b->n - 1])) sb_addc(b, ' ');
}
static char *trim_dup(const char *s)
{
    int a = 0, z = (int)strlen(s);
    while (a < z && is_ws((unsigned char)s[a])) a++;
    while (z > a && is_ws((unsigned char)s[z - 1])) z--;
    return sdupn(s + a, z - a);
}
static char *text_of(xn *n)
{
    int pws = docset(n)->pws;
    switch (n->type) {
    case XN_ATTRIBUTE: case XN_COMMENT: case XN_PI: return sdup(n->value ? n->value : "");
    case XN_TEXT: case XN_CDATA: return pws ? sdup(n->value ? n->value : "") : trim_dup(n->value ? n->value : "");
    default: break;
    }
    sb b = { 0 };
    sb_add(&b, "");
    gather(n, &b);
    char *r = pws ? sdup(b.p) : trim_dup(b.p);
    sb_free(&b);
    return r;
}

/* ---------------------------------------------------------------- selectNodes: XSL patterns and XPath
 * One parser for both: XSL patterns (the default of DOMDocument / 2.6 / 3.0) count [n] from 0, have end() and
 * index() and no last() / position(); XPath (SelectionLanguage "XPath", DOMDocument40 / 60) counts from 1.
 * A name with a prefix: XSL patterns compare the name as written, XPath the namespace of SelectionNamespaces. */
typedef struct { xn **v; int n, c; } nset;
static void ns_add(nset *s, xn *x) { for (int k = 0; k < s->n; k++) if (s->v[k] == x) return; if (s->n == s->c) { s->c = s->c * 2 + 8; s->v = realloc(s->v, sizeof(xn *) * (size_t)s->c); } s->v[s->n++] = x; }
enum { XV_SET, XV_STR, XV_NUM, XV_BOOL };
typedef struct { int t; nset s; char *str; double num; } xval;
typedef struct {
    const char *q; int i, n;
    int xpath; xdoc *ds; xn *ctxdoc;
    int err; char *emsg; int eb, ee;             /* the error: its text, where (bytes of the query) */
} xq;
typedef struct xexpr xexpr;
struct xexpr {
    int op;                                      /* see below */
    xexpr *a, *b; xexpr **args; int nargs;
    char *s; double num;
    int axis; int test; char *name;              /* a step */
    xexpr **preds; int npreds;
    int qb, qe;                                  /* (where it is in the query) */
    int ci;                                      /* (XSL patterns: $ieq$ / $ine$ compare without regard to case) */
};
enum { X_OR = 1, X_AND, X_EQ, X_NE, X_LT, X_GT, X_LE, X_GE, X_ADD, X_SUB, X_MUL, X_DIV, X_MOD, X_NEG, X_UNION,
       X_PATH, X_ROOT, X_STEP, X_DSLASH, X_LIT, X_NUM, X_FUNC, X_FILTER, X_CONTEXT };
enum { AX_CHILD, AX_DESC, AX_DESCSELF, AX_SELF, AX_PARENT, AX_ATTR, AX_ANC, AX_ANCSELF, AX_FSIB, AX_PSIB, AX_FOLLOW, AX_PREC };
enum { T_NAME, T_ANY, T_NODE, T_TEXT, T_COMMENT, T_PI, T_PFXANY };
static void xe_free(xexpr *e)
{
    if (!e) return;
    xe_free(e->a); xe_free(e->b);
    for (int k = 0; k < e->nargs; k++) xe_free(e->args[k]);
    for (int k = 0; k < e->npreds; k++) xe_free(e->preds[k]);
    free(e->args); free(e->preds); free(e->s); free(e->name); free(e);
}
static xexpr *xe(int op, int qb) { xexpr *e = calloc(1, sizeof(xexpr)); e->op = op; e->qb = qb; return e; }
static void qerr(xq *Q, const char *msg, int b, int e)
{
    if (Q->err) return;
    Q->err = 1; Q->emsg = sdup(msg); Q->eb = b; Q->ee = e;
}
static void q_ws(xq *Q) { while (Q->i < Q->n && is_ws((unsigned char)Q->q[Q->i])) Q->i++; }
static int q_is(xq *Q, const char *t) { q_ws(Q); size_t k = strlen(t); return (size_t)(Q->n - Q->i) >= k && !memcmp(Q->q + Q->i, t, k); }
static int q_eat(xq *Q, const char *t) { if (q_is(Q, t)) { Q->i += (int)strlen(t); return 1; } return 0; }
static int q_word(xq *Q, const char *w)         /* an operator word (and, or, div, mod) */
{
    q_ws(Q);
    size_t k = strlen(w);
    if ((size_t)(Q->n - Q->i) < k || memcmp(Q->q + Q->i, w, k)) return 0;
    int j = Q->i + (int)k;
    if (j < Q->n && name_char((unsigned char)Q->q[j])) return 0;
    Q->i = j;
    return 1;
}
static char *q_name(xq *Q)                      /* NCName (letters, digits, - . _) */
{
    q_ws(Q);
    int b = Q->i, j = Q->i;
    if (j >= Q->n) return 0;
    unsigned c = u8next(Q->q, &j);
    if (!name_start(c) || c == ':') return 0;
    Q->i = j;
    while (Q->i < Q->n) { j = Q->i; c = u8next(Q->q, &j); if (!name_char(c) || c == ':') break; Q->i = j; }
    return sdupn(Q->q + b, Q->i - b);
}
static xexpr *q_expr(xq *Q);
static void unexpected(xq *Q)
{
    q_ws(Q);
    int b = Q->i, e = Q->i;
    if (b < Q->n) { e = b; u8next(Q->q, &e); }
    char m[200];
    if (b >= Q->n) snprintf(m, sizeof m, "Unexpected end of input.");
    else snprintf(m, sizeof m, "Unexpected token '%.*s'.", e - b, Q->q + b);
    qerr(Q, m, b, e);
}
static xexpr *q_step(xq *Q)
{
    q_ws(Q);
    int qb = Q->i;
    if (q_eat(Q, "..")) { xexpr *s = xe(X_STEP, qb); s->axis = AX_PARENT; s->test = T_NODE; return s; }
    if (q_is(Q, ".") && !(Q->i + 1 < Q->n && isdigit((unsigned char)Q->q[Q->i + 1]))) { Q->i++; xexpr *s = xe(X_STEP, qb); s->axis = AX_SELF; s->test = T_NODE; return s; }
    xexpr *s = xe(X_STEP, qb);
    s->axis = AX_CHILD;
    if (q_eat(Q, "@")) s->axis = AX_ATTR;
    else {
        int save = Q->i;
        char *ax = q_name(Q);
        if (ax && q_eat(Q, "::")) {
            static const struct { const char *n; int a; } axes[] = {
                { "child", AX_CHILD }, { "descendant", AX_DESC }, { "descendant-or-self", AX_DESCSELF }, { "self", AX_SELF },
                { "parent", AX_PARENT }, { "attribute", AX_ATTR }, { "ancestor", AX_ANC }, { "ancestor-or-self", AX_ANCSELF },
                { "following-sibling", AX_FSIB }, { "preceding-sibling", AX_PSIB }, { "following", AX_FOLLOW }, { "preceding", AX_PREC } };
            int found = 0;
            for (size_t k = 0; k < sizeof axes / sizeof *axes; k++) if (!strcmp(axes[k].n, ax)) { s->axis = axes[k].a; found = 1; }
            if (!found || !Q->xpath) { qerr(Q, "Unknown method.", save, Q->i); free(ax); return s; }
        } else Q->i = save;
        free(ax);
    }
    q_ws(Q);
    if (q_eat(Q, "*")) s->test = T_ANY;
    else {
        int nb = Q->i;
        char *nm = q_name(Q);
        if (!nm) { unexpected(Q); return s; }
        if (Q->i < Q->n && Q->q[Q->i] == ':' && !(Q->i + 1 < Q->n && Q->q[Q->i + 1] == ':')) {
            Q->i++;
            if (Q->i < Q->n && Q->q[Q->i] == '*') { Q->i++; s->test = T_PFXANY; s->name = nm; }
            else {
                char *l = q_name(Q);
                if (!l) { free(nm); unexpected(Q); return s; }
                sb b = { 0 }; sb_add(&b, nm); sb_addc(&b, ':'); sb_add(&b, l);
                s->name = sdup(b.p); sb_free(&b); free(nm); free(l);
                s->test = T_NAME;
            }
        } else if (q_is(Q, "(") && (!strcmp(nm, "node") || !strcmp(nm, "text") || !strcmp(nm, "comment") || !strcmp(nm, "processing-instruction") || !strcmp(nm, "pi"))) {
            q_eat(Q, "(");
            q_ws(Q);
            if ((!strcmp(nm, "processing-instruction") || !strcmp(nm, "pi")) && Q->i < Q->n && (Q->q[Q->i] == '\'' || Q->q[Q->i] == '"')) {
                char qc = Q->q[Q->i];               /* (its target: processing-instruction('p')) */
                int e = Q->i + 1;
                while (e < Q->n && Q->q[e] != qc) e++;
                if (e >= Q->n) { free(nm); unexpected(Q); return s; }
                s->name = sdupn(Q->q + Q->i + 1, e - Q->i - 1);
                Q->i = e + 1;
            }
            if (!q_eat(Q, ")")) { free(nm); unexpected(Q); return s; }
            s->test = !strcmp(nm, "node") ? T_NODE : !strcmp(nm, "text") ? T_TEXT : !strcmp(nm, "comment") ? T_COMMENT : T_PI;
            free(nm);
        } else if (q_is(Q, "(")) {               /* a function where a step is: an unknown method */
            int depth = 0, e = Q->i;
            for (; e < Q->n; e++) { if (Q->q[e] == '(') depth++; else if (Q->q[e] == ')' && --depth == 0) { e++; break; } }
            qerr(Q, "Unknown method.", nb, e);
            free(nm);
            return s;
        } else { s->test = T_NAME; s->name = nm; }
    }
    while (q_is(Q, "[")) {
        int pb = Q->i;
        Q->i++;
        xexpr *p = q_expr(Q);
        if (Q->err) { xe_free(p); return s; }
        if (!q_eat(Q, "]")) { xe_free(p); unexpected(Q); return s; }
        (void)pb;
        s->preds = realloc(s->preds, sizeof(xexpr *) * (size_t)(s->npreds + 1));
        s->preds[s->npreds++] = p;
    }
    return s;
}
static xexpr *q_relpath(xq *Q, xexpr *left)
{
    xexpr *cur = left;
    for (;;) {
        int b = Q->i;
        if (q_eat(Q, "//")) {
            xexpr *ds = xe(X_STEP, b); ds->axis = AX_DESCSELF; ds->test = T_NODE;
            xexpr *p = xe(X_PATH, b); p->a = cur; p->b = ds; cur = p;
        } else if (q_is(Q, "/")) Q->i++;
        else break;
        xexpr *st = q_step(Q);
        xexpr *p = xe(X_PATH, b); p->a = cur; p->b = st; cur = p;
        if (Q->err) break;
    }
    return cur;
}
static int at_step_start(xq *Q)
{
    q_ws(Q);
    if (Q->i >= Q->n) return 0;
    char c = Q->q[Q->i];
    return c == '@' || c == '*' || c == '.' || name_start((unsigned char)c) || (unsigned char)c >= 0x80;
}
static xexpr *q_primary(xq *Q)
{
    q_ws(Q);
    int b = Q->i;
    if (Q->i >= Q->n) { unexpected(Q); return xe(X_LIT, b); }
    char c = Q->q[Q->i];
    if (c == '(') {
        Q->i++;
        xexpr *e = q_expr(Q);
        if (!Q->err && !q_eat(Q, ")")) unexpected(Q);
        return e;
    }
    if (c == '\'' || c == '"') {
        int e = Q->i + 1;
        while (e < Q->n && Q->q[e] != c) e++;
        if (e >= Q->n) { qerr(Q, "Unterminated string literal.", b, Q->n); return xe(X_LIT, b); }
        xexpr *x = xe(X_LIT, b); x->s = sdupn(Q->q + Q->i + 1, e - Q->i - 1);
        Q->i = e + 1;
        return x;
    }
    if (isdigit((unsigned char)c) || (c == '.' && Q->i + 1 < Q->n && isdigit((unsigned char)Q->q[Q->i + 1]))) {
        char *end; double v = strtod(Q->q + Q->i, &end);
        Q->i = (int)(end - Q->q);
        xexpr *x = xe(X_NUM, b); x->num = v;
        return x;
    }
    /* a function call? name( but not a node test */
    int save = Q->i;
    char *nm = q_name(Q);
    if (nm && q_is(Q, "(") && strcmp(nm, "node") && strcmp(nm, "text") && strcmp(nm, "comment") && strcmp(nm, "processing-instruction") && strcmp(nm, "pi")) {
        Q->i++;
        xexpr *f = xe(X_FUNC, b); f->s = nm;
        if (!q_eat(Q, ")")) {
            for (;;) {
                xexpr *a = q_expr(Q);
                f->args = realloc(f->args, sizeof(xexpr *) * (size_t)(f->nargs + 1)); f->args[f->nargs++] = a;
                if (Q->err) return f;
                if (q_eat(Q, ",")) continue;
                if (q_eat(Q, ")")) break;
                unexpected(Q); return f;
            }
        }
        f->qe = Q->i;
        return f;
    }
    free(nm);
    Q->i = save;
    /* a location path */
    if (q_is(Q, "//")) {
        Q->i += 2;
        xexpr *r = xe(X_ROOT, b);
        xexpr *ds = xe(X_STEP, b); ds->axis = AX_DESCSELF; ds->test = T_NODE;
        xexpr *p = xe(X_PATH, b); p->a = r; p->b = ds;
        xexpr *st = q_step(Q);
        xexpr *p2 = xe(X_PATH, b); p2->a = p; p2->b = st;
        return Q->err ? p2 : q_relpath(Q, p2);
    }
    if (q_is(Q, "/")) {
        Q->i++;
        xexpr *r = xe(X_ROOT, b);
        if (!at_step_start(Q)) return r;
        xexpr *st = q_step(Q);
        xexpr *p = xe(X_PATH, b); p->a = r; p->b = st;
        return Q->err ? p : q_relpath(Q, p);
    }
    if (!at_step_start(Q)) { unexpected(Q); return xe(X_LIT, b); }
    xexpr *ctx = xe(X_CONTEXT, b);
    xexpr *st = q_step(Q);
    xexpr *p = xe(X_PATH, b); p->a = ctx; p->b = st;
    return Q->err ? p : q_relpath(Q, p);
}
static xexpr *q_filter(xq *Q)
{
    q_ws(Q);
    int paren = Q->i < Q->n && Q->q[Q->i] == '(';   /* ((b|c)[1]: predicates of a node set in parentheses) */
    xexpr *e = q_primary(Q);
    if (Q->err) return e;
    if (e->op == X_FUNC || e->op == X_LIT || e->op == X_NUM || paren) {
        while (q_is(Q, "[")) {
            int pb = Q->i; Q->i++;
            xexpr *p = q_expr(Q);
            if (Q->err) { xe_free(p); return e; }
            if (!q_eat(Q, "]")) { xe_free(p); unexpected(Q); return e; }
            (void)pb;
            xexpr *f = xe(X_FILTER, e->qb); f->a = e; f->preds = malloc(sizeof(xexpr *)); f->preds[0] = p; f->npreds = 1;
            e = f;
        }
        if (q_is(Q, "/")) e = q_relpath(Q, e);
    }
    return e;
}
static xexpr *q_union(xq *Q)
{
    xexpr *a = q_filter(Q);
    while (!Q->err && q_is(Q, "|") && !(Q->i + 1 < Q->n && Q->q[Q->i + 1] == '|')) {   /* ("||": or) */
        int b = Q->i; Q->i++; xexpr *u = xe(X_UNION, b); u->a = a; u->b = q_filter(Q); a = u;
    }
    return a;
}
static xexpr *q_unary(xq *Q)
{
    q_ws(Q);
    if (!Q->xpath && q_word(Q, "$not$")) {      /* (XSL patterns: $not$ x) */
        xexpr *f = xe(X_FUNC, Q->i); f->s = sdup("not");
        f->args = malloc(sizeof(xexpr *)); f->args[0] = q_unary(Q); f->nargs = 1; f->qe = Q->i;
        return f;
    }
    if (q_is(Q, "-")) { int b = Q->i; Q->i++; xexpr *u = xe(X_NEG, b); u->a = q_unary(Q); return u; }
    return q_union(Q);
}
static xexpr *q_mul(xq *Q)
{
    xexpr *a = q_unary(Q);
    for (;;) {
        if (Q->err) return a;
        int b = Q->i, op = 0;
        if (q_is(Q, "*")) { Q->i++; op = X_MUL; }
        else if (q_word(Q, "div")) op = X_DIV;
        else if (q_word(Q, "mod")) op = X_MOD;
        else return a;
        xexpr *e = xe(op, b); e->a = a; e->b = q_unary(Q); a = e;
    }
}
static xexpr *q_add(xq *Q)
{
    xexpr *a = q_mul(Q);
    for (;;) {
        if (Q->err) return a;
        int b = Q->i, op = 0;
        if (q_is(Q, "+")) { Q->i++; op = X_ADD; }
        else if (q_is(Q, "-")) { Q->i++; op = X_SUB; }
        else return a;
        xexpr *e = xe(op, b); e->a = a; e->b = q_mul(Q); a = e;
    }
}
static xexpr *q_rel(xq *Q)
{
    xexpr *a = q_add(Q);
    for (;;) {
        if (Q->err) return a;
        int b = Q->i, op = 0;
        if (q_eat(Q, "<=") || q_word(Q, "$le$")) op = X_LE;
        else if (q_eat(Q, ">=") || q_word(Q, "$ge$")) op = X_GE;
        else if (q_eat(Q, "<") || q_word(Q, "$lt$")) op = X_LT;
        else if (q_eat(Q, ">") || q_word(Q, "$gt$")) op = X_GT;
        else return a;
        xexpr *e = xe(op, b); e->a = a; e->b = q_add(Q); a = e;
    }
}
static xexpr *q_eq(xq *Q)
{
    xexpr *a = q_rel(Q);
    for (;;) {
        if (Q->err) return a;
        int b = Q->i, op = 0;
        int ci = 0;
        if (q_eat(Q, "!=") || q_word(Q, "$ne$")) op = X_NE;
        else if (q_eat(Q, "=") || q_word(Q, "$eq$")) op = X_EQ;
        else if (!Q->xpath && q_word(Q, "$ine$")) { op = X_NE; ci = 1; }
        else if (!Q->xpath && q_word(Q, "$ieq$")) { op = X_EQ; ci = 1; }
        else return a;
        xexpr *e = xe(op, b); e->a = a; e->ci = ci; e->b = q_rel(Q); a = e;
    }
}
static xexpr *q_and(xq *Q)
{
    xexpr *a = q_eq(Q);
    while (!Q->err && (q_word(Q, "and") || q_word(Q, "$and$") || q_eat(Q, "&&"))) { xexpr *e = xe(X_AND, Q->i); e->a = a; e->b = q_eq(Q); a = e; }
    return a;
}
static xexpr *q_expr(xq *Q)
{
    xexpr *a = q_and(Q);
    while (!Q->err && (q_word(Q, "or") || q_word(Q, "$or$") || q_eat(Q, "||"))) { xexpr *e = xe(X_OR, Q->i); e->a = a; e->b = q_and(Q); a = e; }
    return a;
}

/* ---- evaluation */
static void xv_free(xval *v) { free(v->s.v); free(v->str); v->s.v = 0; v->str = 0; }
static char *strval(xn *n)                      /* the string value of a node (XPath) */
{
    if (n->type == XN_ELEMENT || n->type == XN_DOCUMENT || n->type == XN_FRAGMENT) {
        sb b = { 0 }; sb_add(&b, "");
        for (int k = 0; k < n->nk; k++) {
            xn *c = n->kids[k];
            if (c->type == XN_TEXT || c->type == XN_CDATA) sb_add(&b, c->value);
            else if (c->type == XN_ELEMENT) { char *t = strval(c); sb_add(&b, t); free(t); }
        }
        return b.p;
    }
    return sdup(n->value ? n->value : "");
}
static char *xv_str(xval *v)
{
    char t[64];
    switch (v->t) {
    case XV_SET: return v->s.n ? strval(v->s.v[0]) : sdup("");
    case XV_STR: return sdup(v->str);
    case XV_BOOL: return sdup(v->num ? "true" : "false");
    default:
        if (isnan(v->num)) return sdup("NaN");
        if (v->num == floor(v->num) && fabs(v->num) < 1e15) snprintf(t, sizeof t, "%.0f", v->num);
        else snprintf(t, sizeof t, "%.15g", v->num);
        return sdup(t);
    }
}
static double str2num(const char *s)
{
    while (is_ws((unsigned char)*s)) s++;
    if (!*s) return NAN;
    char *e; double d = strtod(s, &e);
    while (is_ws((unsigned char)*e)) e++;
    return *e ? NAN : d;
}
static double xv_num(xval *v)
{
    if (v->t == XV_NUM || v->t == XV_BOOL) return v->num;
    char *s = xv_str(v); double d = str2num(s); free(s); return d;
}
static int xv_bool(xval *v)
{
    switch (v->t) {
    case XV_SET: return v->s.n > 0;
    case XV_STR: return v->str && *v->str;
    default: return v->num != 0 && !isnan(v->num);
    }
}
static int test_ok(xq *Q, xexpr *s, xn *n, int axis)
{
    switch (s->test) {
    case T_NODE: return n->type != XN_DOCTYPE;
    case T_TEXT: return n->type == XN_TEXT || n->type == XN_CDATA;
    case T_COMMENT: return n->type == XN_COMMENT;
    case T_PI: return n->type == XN_PI && (!s->name || (n->name && !strcmp(n->name, s->name)));
    case T_ANY: return axis == AX_ATTR ? n->type == XN_ATTRIBUTE : n->type == XN_ELEMENT;
    default: break;
    }
    if (axis == AX_ATTR ? n->type != XN_ATTRIBUTE : n->type != XN_ELEMENT) return 0;
    char *pf = prefix_of(s->name);
    int r;
    if (Q->xpath && (*pf || s->test == T_PFXANY)) {   /* XPath: the namespace of the prefix */
        const char *want = 0;
        const char *sel = Q->ds->selns ? Q->ds->selns : "";
        const char *key = s->test == T_PFXANY ? s->name : pf;
        char pat[300]; snprintf(pat, sizeof pat, "xmlns:%s=", key);
        const char *h = strstr(sel, pat);
        static char got[1024];
        if (h) {
            h += strlen(pat);
            char q = *h++;
            int k = 0;
            while (*h && *h != q && k < 1023) got[k++] = *h++;
            got[k] = 0; want = got;
        }
        if (!want) r = 0;
        else r = n->uri && !strcmp(n->uri, want) && (s->test == T_PFXANY || !strcmp(local_of(n->name), local_of(s->name)));
    } else if (s->test == T_PFXANY) {
        char *np = prefix_of(n->name); r = !strcmp(np, s->name); free(np);
    } else r = !strcmp(n->name, s->name);
    free(pf);
    return r;
}
static void desc_all(xn *n, nset *o)            /* the descendants in document order */
{
    for (int k = 0; k < n->nk; k++) { ns_add(o, n->kids[k]); desc_all(n->kids[k], o); }
}
static xval xeval(xq *Q, xexpr *e, xn *ctx, int pos, int size);
static int pred_keep(xq *Q, xexpr *p, xn *n, int pos, int size)   /* pos: 1 ... */
{
    xval v = xeval(Q, p, n, pos, size);
    int r;
    if (v.t == XV_NUM) r = Q->xpath ? v.num == pos : v.num == pos - 1;   /* (XSL patterns count from 0) */
    else r = xv_bool(&v);
    xv_free(&v);
    return r;
}
static void apply_preds(xq *Q, xexpr **preds, int np, nset *s)
{
    for (int k = 0; k < np && !Q->err; k++) {
        nset o = { 0 };
        for (int j = 0; j < s->n && !Q->err; j++) if (pred_keep(Q, preds[k], s->v[j], j + 1, s->n)) ns_add(&o, s->v[j]);
        free(s->v); *s = o;
    }
}
static void step_from(xq *Q, xexpr *s, xn *n, nset *out)
{
    nset c = { 0 };
    switch (s->axis) {
    case AX_CHILD: for (int k = 0; k < n->nk; k++) if (test_ok(Q, s, n->kids[k], AX_CHILD)) ns_add(&c, n->kids[k]); break;
    case AX_ATTR: for (int k = 0; k < n->na; k++) if (test_ok(Q, s, n->attrs[k], AX_ATTR) && strcmp(n->attrs[k]->name, "xmlns") && strncmp(n->attrs[k]->name, "xmlns:", 6)) ns_add(&c, n->attrs[k]); break;
    case AX_SELF: if (test_ok(Q, s, n, AX_SELF)) ns_add(&c, n); break;
    case AX_PARENT: if (n->parent && test_ok(Q, s, n->parent, AX_PARENT)) ns_add(&c, n->parent); break;
    case AX_DESC: case AX_DESCSELF: {
        nset all = { 0 };
        if (s->axis == AX_DESCSELF) ns_add(&all, n);
        desc_all(n, &all);
        for (int k = 0; k < all.n; k++) if (test_ok(Q, s, all.v[k], s->axis)) ns_add(&c, all.v[k]);
        free(all.v);
        break;
    }
    case AX_ANC: case AX_ANCSELF:
        for (xn *p = s->axis == AX_ANCSELF ? n : n->parent; p; p = p->parent) if (test_ok(Q, s, p, s->axis)) ns_add(&c, p);
        break;
    case AX_FSIB: case AX_PSIB: case AX_FOLLOW: case AX_PREC:
        if (n->parent) {
            int i = kid_index(n->parent, n);
            if (s->axis == AX_FSIB || s->axis == AX_FOLLOW) { for (int k = i + 1; k < n->parent->nk; k++) if (test_ok(Q, s, n->parent->kids[k], s->axis)) ns_add(&c, n->parent->kids[k]); }
            else for (int k = i - 1; k >= 0; k--) if (test_ok(Q, s, n->parent->kids[k], s->axis)) ns_add(&c, n->parent->kids[k]);
        }
        break;
    }
    apply_preds(Q, s->preds, s->npreds, &c);
    for (int k = 0; k < c.n; k++) ns_add(out, c.v[k]);
    free(c.v);
}
static int doc_order_cmp_root(xn *n, xn **path, int max) { int k = 0; for (xn *p = n; p && k < max; p = p->parent) path[k++] = p; return k; }
static int before(xn *a, xn *b)                 /* a before b in document order */
{
    xn *pa[256], *pb[256];
    int na = doc_order_cmp_root(a, pa, 256), nb = doc_order_cmp_root(b, pb, 256);
    int i = na - 1, j = nb - 1;
    while (i >= 0 && j >= 0 && pa[i] == pb[j]) { i--; j--; }
    if (i < 0) return 1;                         /* a is an ancestor of b */
    if (j < 0) return 0;
    xn *par = pa[i]->parent;
    if (!par) return 0;
    if (pa[i]->type == XN_ATTRIBUTE) return 1;
    if (pb[j]->type == XN_ATTRIBUTE) return 0;
    return kid_index(par, pa[i]) < kid_index(par, pb[j]);
}
static void sort_doc(nset *s)
{
    for (int i = 1; i < s->n; i++) { xn *x = s->v[i]; int j = i - 1; while (j >= 0 && before(x, s->v[j])) { s->v[j + 1] = s->v[j]; j--; } s->v[j + 1] = x; }
}
static xval mknum(double d) { xval v = { XV_NUM, { 0 }, 0, d }; return v; }
static xval mkbool(int b) { xval v = { XV_BOOL, { 0 }, 0, b ? 1 : 0 }; return v; }
static xval mkstr(char *s) { xval v = { XV_STR, { 0 }, s, 0 }; return v; }
static int cmp_ci;                              /* (cmp_vals: strings without regard to case) */
static int cmp_vals(int op, xval *a, xval *b)
{
    if (a->t == XV_SET || b->t == XV_SET) {     /* a node set: some node of it */
        xval *s = a->t == XV_SET ? a : b, *o = a->t == XV_SET ? b : a;
        int swap = a->t != XV_SET;
        for (int k = 0; k < s->s.n; k++) {
            char *sv = strval(s->s.v[k]);
            xval x = mkstr(sv);
            int r;
            if (o->t == XV_SET) {
                r = 0;
                for (int j = 0; j < o->s.n && !r; j++) { char *ov = strval(o->s.v[j]); xval y = mkstr(ov); r = cmp_vals(op, &x, &y); free(ov); }
            } else r = swap ? cmp_vals(op, o, &x) : cmp_vals(op, &x, o);
            free(sv);
            if (r) return 1;
        }
        return 0;
    }
    if (op == X_EQ || op == X_NE) {
        int eq;
        if (a->t == XV_BOOL || b->t == XV_BOOL) eq = xv_bool(a) == xv_bool(b);
        else if (a->t == XV_NUM || b->t == XV_NUM) eq = xv_num(a) == xv_num(b);
        else { char *x = xv_str(a), *y = xv_str(b); eq = cmp_ci ? !strcasecmp(x, y) : !strcmp(x, y); free(x); free(y); }
        return op == X_EQ ? eq : !eq;
    }
    double x = xv_num(a), y = xv_num(b);
    return op == X_LT ? x < y : op == X_GT ? x > y : op == X_LE ? x <= y : x >= y;
}
static xval call_func(xq *Q, xexpr *e, xn *ctx, int pos, int size)
{
    const char *f = e->s;
    xval a[4]; int n = e->nargs < 4 ? e->nargs : 4;
    for (int k = 0; k < n; k++) a[k] = xeval(Q, e->args[k], ctx, pos, size);
    xval r = mkbool(0);
    int known = 1;
    if (Q->xpath && !strcmp(f, "last")) r = mknum(size);
    else if (Q->xpath && !strcmp(f, "position")) r = mknum(pos);
    else if (!Q->xpath && !strcmp(f, "end")) r = mkbool(pos == size);
    else if (!Q->xpath && !strcmp(f, "index")) r = mknum(pos - 1);
    else if (!strcmp(f, "count") && n == 1 && a[0].t == XV_SET) r = mknum(a[0].s.n);
    else if (!strcmp(f, "not") && n == 1) r = mkbool(!xv_bool(&a[0]));
    else if (!strcmp(f, "true")) r = mkbool(1);
    else if (!strcmp(f, "false")) r = mkbool(0);
    else if (!strcmp(f, "boolean") && n == 1) r = mkbool(xv_bool(&a[0]));
    else if (!strcmp(f, "number")) { if (n) r = mknum(xv_num(&a[0])); else { char *s = strval(ctx); r = mknum(str2num(s)); free(s); } }
    else if (!strcmp(f, "string")) r = mkstr(n ? xv_str(&a[0]) : strval(ctx));
    else if (!strcmp(f, "concat")) { sb b = { 0 }; sb_add(&b, ""); for (int k = 0; k < n; k++) { char *s = xv_str(&a[k]); sb_add(&b, s); free(s); } r = mkstr(b.p); }
    else if (!strcmp(f, "contains") && n == 2) { char *x = xv_str(&a[0]), *y = xv_str(&a[1]); r = mkbool(strstr(x, y) != 0); free(x); free(y); }
    else if (!strcmp(f, "starts-with") && n == 2) { char *x = xv_str(&a[0]), *y = xv_str(&a[1]); r = mkbool(!strncmp(x, y, strlen(y))); free(x); free(y); }
    else if (!strcmp(f, "string-length")) { char *x = n ? xv_str(&a[0]) : strval(ctx); int k = 0; for (int j = 0; x[j];) { u8next(x, &j); k++; } r = mknum(k); free(x); }
    else if (!strcmp(f, "normalize-space")) {
        char *x = n ? xv_str(&a[0]) : strval(ctx); sb b = { 0 }; sb_add(&b, ""); int sp = 0;
        for (char *p = x; *p; p++) { if (is_ws((unsigned char)*p)) sp = 1; else { if (sp && b.n) sb_addc(&b, ' '); sp = 0; sb_addc(&b, *p); } }
        r = mkstr(b.p); free(x);
    } else if (!strcmp(f, "name") || !strcmp(f, "local-name") || !strcmp(f, "nodeName") || !strcmp(f, "namespace-uri")) {
        xn *t = n ? (a[0].t == XV_SET && a[0].s.n ? a[0].s.v[0] : 0) : ctx;
        const char *nm = !t ? "" : !strcmp(f, "namespace-uri") ? (t->uri ? t->uri : "") : t->name ? (!strcmp(f, "local-name") ? local_of(t->name) : t->name) : "";
        r = mkstr(sdup(nm));
    } else if (!strcmp(f, "sum") && n == 1 && a[0].t == XV_SET) { double s = 0; for (int k = 0; k < a[0].s.n; k++) { char *v = strval(a[0].s.v[k]); s += str2num(v); free(v); } r = mknum(s); }
    else if (!strcmp(f, "floor") && n == 1) r = mknum(floor(xv_num(&a[0])));
    else if (!strcmp(f, "ceiling") && n == 1) r = mknum(ceil(xv_num(&a[0])));
    else if (!strcmp(f, "round") && n == 1) r = mknum(floor(xv_num(&a[0]) + 0.5));
    else if (!Q->xpath && (!strcmp(f, "value") || !strcmp(f, "text"))) r = mkstr(text_of(ctx));
    else if (!strcmp(f, "id") && n == 1) {      /* the elements whose attribute of type ID (a DTD's) is one of the words */
        char *w;
        if (a[0].t == XV_SET) { sb b = { 0 }; sb_add(&b, ""); for (int k = 0; k < a[0].s.n; k++) { char *v = strval(a[0].s.v[k]); sb_add(&b, " "); sb_add(&b, v); free(v); } w = sdup(b.p); sb_free(&b); }
        else w = xv_str(&a[0]);
        xn *root = ctx; while (root->parent) root = root->parent;
        if (root->type != XN_DOCUMENT && root->doc) root = root->doc;
        nset all = { 0 }; desc_all(root, &all);
        r.t = XV_SET; r.s.v = 0; r.s.n = r.s.c = 0; r.str = 0;
        for (int k = 0; k < all.n; k++) {
            xn *el = all.v[k];
            if (el->type != XN_ELEMENT) continue;
            for (int j = 0; j < el->na; j++) {
                if (!el->attrs[j]->isid || !el->attrs[j]->value) continue;
                const char *v = el->attrs[j]->value; size_t vl = strlen(v);
                for (char *p = w; *p;) {
                    while (*p && is_ws((unsigned char)*p)) p++;
                    char *q = p; while (*q && !is_ws((unsigned char)*q)) q++;
                    if (q > p && (size_t)(q - p) == vl && !memcmp(p, v, vl)) { ns_add(&r.s, el); break; }
                    p = q;
                }
            }
        }
        free(all.v); free(w);
    }
    else if ((!strcmp(f, "substring-before") || !strcmp(f, "substring-after")) && n == 2) {
        char *x = xv_str(&a[0]), *y = xv_str(&a[1]); char *h = strstr(x, y);
        r = mkstr(!h ? sdup("") : f[10] == 'b' ? sdupn(x, (int)(h - x)) : sdup(h + strlen(y)));
        free(x); free(y);
    }
    else if (!strcmp(f, "substring") && (n == 2 || n == 3)) {   /* (XPath: positions from 1, rounded) */
        char *x = xv_str(&a[0]);
        double st = floor(xv_num(&a[1]) + 0.5), ln = n == 3 ? floor(xv_num(&a[2]) + 0.5) : INFINITY;
        sb b = { 0 }; sb_add(&b, "");
        int k = 1;
        for (int j = 0; x[j]; k++) {
            int j0 = j; u8next(x, &j);
            if (k >= st && (n == 2 || k < st + ln)) sb_addn(&b, x + j0, j - j0);
        }
        r = mkstr(sdup(b.p)); sb_free(&b); free(x);
    }
    else if (!strcmp(f, "translate") && n == 3) {
        char *x = xv_str(&a[0]), *fr = xv_str(&a[1]), *to = xv_str(&a[2]);
        sb b = { 0 }; sb_add(&b, "");
        for (int j = 0; x[j];) {
            int j0 = j; unsigned c = u8next(x, &j);
            int idx = -1, k = 0;
            for (int m = 0; fr[m]; k++) { unsigned d = u8next(fr, &m); if (d == c) { idx = k; break; } }
            if (idx < 0) { sb_addn(&b, x + j0, j - j0); continue; }
            int m = 0; k = 0; unsigned t = 0; int found = 0;
            while (to[m]) { int m0 = m; t = u8next(to, &m); if (k == idx) { sb_addn(&b, to + m0, m - m0); found = 1; break; } k++; }
            (void)t; (void)found;
        }
        r = mkstr(sdup(b.p)); sb_free(&b); free(x); free(fr); free(to);
    }
    else if (!strcmp(f, "lang") && n == 1) {    /* xml:lang of the node or its ancestors */
        char *want = xv_str(&a[0]); const char *have = 0;
        for (xn *t = ctx; t && !have; t = t->parent) if (t->type == XN_ELEMENT) { int k = attr_find(t, "xml:lang"); if (k >= 0) have = t->attrs[k]->value; }
        size_t wl = strlen(want);
        r = mkbool(have && !strncasecmp(have, want, wl) && (have[wl] == 0 || have[wl] == '-'));
        free(want);
    }
    else known = 0;
    for (int k = 0; k < n; k++) xv_free(&a[k]);
    if (!known) qerr(Q, "Unknown method.", e->qb, e->qe);
    return r;
}
static xval xeval(xq *Q, xexpr *e, xn *ctx, int pos, int size)
{
    xval r = mkbool(0);
    if (Q->err) return r;
    switch (e->op) {
    case X_LIT: return mkstr(sdup(e->s ? e->s : ""));
    case X_NUM: return mknum(e->num);
    case X_CONTEXT: r.t = XV_SET; ns_add(&r.s, ctx); return r;
    case X_ROOT: { r.t = XV_SET; xn *d = ctx; while (d->parent) d = d->parent; if (d->type != XN_DOCUMENT && d->doc) d = d->doc; ns_add(&r.s, d); return r; }
    case X_FUNC: return call_func(Q, e, ctx, pos, size);
    case X_PATH: {
        xval l = xeval(Q, e->a, ctx, pos, size);
        r.t = XV_SET;
        if (l.t != XV_SET) { xv_free(&l); return r; }
        for (int k = 0; k < l.s.n; k++) step_from(Q, e->b, l.s.v[k], &r.s);
        sort_doc(&r.s);
        xv_free(&l);
        return r;
    }
    case X_FILTER: {
        xval l = xeval(Q, e->a, ctx, pos, size);
        if (l.t == XV_SET) apply_preds(Q, e->preds, e->npreds, &l.s);
        return l;
    }
    case X_UNION: {
        xval a = xeval(Q, e->a, ctx, pos, size), b = xeval(Q, e->b, ctx, pos, size);
        r.t = XV_SET;
        if (a.t == XV_SET) for (int k = 0; k < a.s.n; k++) ns_add(&r.s, a.s.v[k]);
        if (b.t == XV_SET) for (int k = 0; k < b.s.n; k++) ns_add(&r.s, b.s.v[k]);
        sort_doc(&r.s);
        xv_free(&a); xv_free(&b);
        return r;
    }
    case X_OR: case X_AND: {                    /* (XSL patterns: a number there is an index: msxml3.dll) */
        xval a = xeval(Q, e->a, ctx, pos, size);
        int x = !Q->xpath && a.t == XV_NUM ? a.num == pos - 1 : xv_bool(&a); xv_free(&a);
        if (e->op == X_OR ? x : !x) return mkbool(x);
        xval b = xeval(Q, e->b, ctx, pos, size);
        int y = !Q->xpath && b.t == XV_NUM ? b.num == pos - 1 : xv_bool(&b); xv_free(&b);
        return mkbool(y);
    }
    case X_NEG: { xval a = xeval(Q, e->a, ctx, pos, size); double d = -xv_num(&a); xv_free(&a); return mknum(d); }
    default: {
        xval a = xeval(Q, e->a, ctx, pos, size), b = xeval(Q, e->b, ctx, pos, size);
        if (e->op >= X_EQ && e->op <= X_GE) { cmp_ci = e->ci; r = mkbool(cmp_vals(e->op, &a, &b)); cmp_ci = 0; }
        else {
            double x = xv_num(&a), y = xv_num(&b);
            r = mknum(e->op == X_ADD ? x + y : e->op == X_SUB ? x - y : e->op == X_MUL ? x * y : e->op == X_DIV ? x / y : fmod(x, y));
        }
        xv_free(&a); xv_free(&b);
        return r;
    }
    }
}
#include "xmlqchk.inc"
/* the nodes of a query from n, or 0 with the error raised as msxml3.dll / msxml6.dll do: first the syntax as MSXML
   checks it (xmlqchk.inc), then our evaluation */
static nset *select_nodes(xn *n, const char *query)
{
    xq Q; memset(&Q, 0, sizeof Q);
    Q.ds = docset(n); Q.xpath = Q.ds->xpath;
    xml_ver_now = Q.ds->ver;
    int dialect = !Q.xpath ? QC_XSL : Q.ds->ver >= 60 ? QC_X6 : QC_X3;
    char *qmsg = 0;
    if (qc_check(query, dialect, Q.ds->selns, &qmsg)) {
        vb_raise_srv(E_FAIL_, vb_sfromutf8(xml_dll()), vb_sfromutf8(qmsg), 0);   /* (no line break at its end) */
        free(qmsg);
        return 0;
    }
    char *q2 = 0;                               /* XSL patterns: a "//" at the end is "//node()" (msxml3.dll: "//", "a//") */
    if (dialect == QC_XSL) {
        size_t l = strlen(query);
        while (l && strchr(" \t\r\n", query[l - 1])) l--;
        if (l >= 2 && !memcmp(query + l - 2, "//", 2)) {
            q2 = malloc(l + 8); memcpy(q2, query, l); strcpy(q2 + l, "node()"); query = q2;
        }
    }
    Q.q = query; Q.n = (int)strlen(query);
    xexpr *e = q_expr(&Q);
    if (!Q.err) { q_ws(&Q); if (Q.i < Q.n) unexpected(&Q); }
    nset *res = 0;
    if (!Q.err) {
        xval v = xeval(&Q, e, n, 1, 1);
        if (!Q.err && v.t != XV_SET) qerr(&Q, "Expression does not return a DOM node.", 0, Q.n);
        if (!Q.err) { res = malloc(sizeof(nset)); *res = v.s; v.s.v = 0; }
        xv_free(&v);
    }
    xe_free(e);
    if (Q.err && dialect == QC_XSL) {           /* (a pattern msxml3.dll accepts that our engine can not evaluate: no
                                                   nodes, as msxml3.dll gives for string(a), id('x') ...) */
        free(Q.emsg); free(q2);
        res = calloc(1, sizeof(nset));
        return res;
    }
    if (Q.err) {
        sb b = { 0 };
        sb_add(&b, Q.emsg); sb_add(&b, "\r\n\n");
        sb_addn(&b, Q.q, Q.eb);
        if (Q.ee > Q.eb) { sb_add(&b, "-->"); sb_addn(&b, Q.q + Q.eb, Q.ee - Q.eb); }
        sb_add(&b, "<--"); sb_add(&b, Q.q + Q.ee);
        vb_raise_srv(E_FAIL_, vb_sfromutf8(xml_dll()), vb_sfromutf8(sb_str(&b)), 0);   /* (no line break at its end) */
        sb_free(&b); free(Q.emsg); free(q2);
        return 0;
    }
    free(q2);
    return res;
}

/* ---------------------------------------------------------------- lists, maps, the parse error */
typedef struct { vbobjh h; xn *owner; nset s; int live, at; } xlist;   /* live: the children of owner */
typedef struct { vbobjh h; xn *el; int at; } xmap;
typedef struct { vbobjh h; vb_i32 code, line, pos, fpos; char *reason, *src, *url, *xp; int ver; vbobj all; } xperr;
static vbvar retobj(vbobj o) { return o ? vb_vtmp(vb_v_obj(o)) : vb_v_obj(0); }
static vbvar retnode(xn *n) { return retobj((vbobj)n); }
static vbvar vstr(const char *s) { return vb_v_s(vb_sfromutf8(s ? s : "")); }
static vbvar vstr_free(char *s) { vbvar v = vstr(s); free(s); return v; }
static char *argstr(vbvar v)
{
    if ((v.vt & 0xFFF) == VT_DISPATCH && !(v.vt & VT_ARRAY) && !v.u.o) { vb_raise(13); return sdup(""); }   /* (Nothing for a
                                                   String of MSXML: DISP_E_TYPEMISMATCH, VB6's 13 - not 91) */
    vbs s = vb_v2s(v);
    return vb_errpend ? sdup("") : sdup(vb_stoutf8(s));
}
static int missing(vb_i32 argc, vbvar *argv, int i) { return i >= argc || vb_ismissing(argv[i]); }
static void xlist_clear(vbobj o) { xlist *l = (xlist *)o; if (l->owner) vb_orelease((vbobj)l->owner); for (int k = 0; k < l->s.n; k++) vb_orelease((vbobj)l->s.v[k]); free(l->s.v); l->s.v = 0; l->owner = 0; }
static int xlist_len(xlist *l) { return l->live ? (l->owner ? l->owner->nk : 0) : l->s.n; }
static xn *xlist_at(xlist *l, int i) { return i < 0 || i >= xlist_len(l) ? 0 : l->live ? l->owner->kids[i] : l->s.v[i]; }
static vbvar list_of_kids(xn *n)
{
    xlist *l = (xlist *)vb_onew(&vb_cls_xml_nodelist);
    l->live = 1; l->owner = n; vb_oaddref((vbobj)n);
    return retobj((vbobj)l);
}
static vbvar list_of_set(nset *s, int selection)
{
    xlist *l = (xlist *)vb_onew(selection ? &vb_cls_xml_selection : &vb_cls_xml_nodelist);
    l->s.n = l->s.c = s->n;                      /* (its own copy: the caller frees s) */
    l->s.v = malloc(sizeof(xn *) * (size_t)(s->n + 1));
    if (s->n) memcpy(l->s.v, s->v, sizeof(xn *) * (size_t)s->n);
    for (int k = 0; k < s->n; k++) vb_oaddref((vbobj)s->v[k]);
    return retobj((vbobj)l);
}
static vb_i32 xlist_each_count(vbobj o) { return xlist_len((xlist *)vb_oid(o)); }
static vbvar xlist_each_item(vbobj o, vb_i32 i) { return retnode(xlist_at((xlist *)vb_oid(o), i)); }
static vbvar xlist_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xlist *l = (xlist *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (!strcmp(name, "length")) return vb_v_l(xlist_len(l));
    if (!strcmp(name, "item")) { if (argc < 1) { vb_raise(450); return vb_v_empty(); } vb_i32 i = vb_v2l(argv[0]); return vb_errpend ? vb_v_empty() : retnode(xlist_at(l, i)); }
    if (!strcmp(name, "nextnode")) { xn *n = xlist_at(l, l->at); if (n) l->at++; return retnode(n); }
    if (!strcmp(name, "reset")) { l->at = 0; return vb_v_empty(); }
    if (!strcmp(name, "peeknode")) return retnode(xlist_at(l, l->at));
    if (!strcmp(name, "_newenum")) return retobj(o);
    *found = 0;
    return vb_v_empty();
}
static void xmap_clear(vbobj o) { xmap *m = (xmap *)o; if (m->el) vb_orelease((vbobj)m->el); m->el = 0; }
static vb_i32 xmap_each_count(vbobj o) { xmap *m = (xmap *)vb_oid(o); return m->el ? m->el->na : 0; }
static vbvar xmap_each_item(vbobj o, vb_i32 i) { xmap *m = (xmap *)vb_oid(o); return retnode(m->el && i >= 0 && i < m->el->na ? m->el->attrs[i] : 0); }
static vbvar map_of(xn *e)
{
    xmap *m = (xmap *)vb_onew(&vb_cls_xml_nodemap);
    m->el = e; vb_oaddref((vbobj)e);
    return retobj((vbobj)m);
}
static void set_attr_node(xn *e, xn *a)         /* (replaces the one of the same name) */
{
    int k = attr_find(e, a->name);
    vb_oaddref((vbobj)a);
    if (k >= 0) attr_remove(e, k);
    attr_add(e, a);
    vb_orelease((vbobj)a);
}
static vbvar xmap_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xmap *m = (xmap *)vb_oid(o);
    xn *e = m->el;
    (void)kind;
    *found = 1;
    if (!strcmp(name, "length")) return vb_v_l(e->na);
    if (!strcmp(name, "item")) { if (argc < 1) { vb_raise(450); return vb_v_empty(); } vb_i32 i = vb_v2l(argv[0]); return retnode(i >= 0 && i < e->na ? e->attrs[i] : 0); }
    if (!strcmp(name, "getnameditem") || !strcmp(name, "removenameditem")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *nm = argstr(argv[0]);
        int k = attr_find(e, nm); free(nm);
        if (k < 0) return retnode(0);
        xn *a = e->attrs[k];
        if (name[0] == 'g') return retnode(a);
        vbvar r = retnode(a);
        attr_remove(e, k);
        return r;
    }
    if (!strcmp(name, "getqualifieditem") || !strcmp(name, "removequalifieditem")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *bn = argstr(argv[0]), *u = argstr(argv[1]);
        int found_k = -1;
        for (int k = 0; k < e->na; k++)
            if (!strcmp(local_of(e->attrs[k]->name), bn) && !strcmp(e->attrs[k]->uri ? e->attrs[k]->uri : "", u)) { found_k = k; break; }
        free(bn); free(u);
        if (found_k < 0) return retnode(0);
        vbvar r = retnode(e->attrs[found_k]);
        if (name[0] == 'r') attr_remove(e, found_k);
        return r;
    }
    if (!strcmp(name, "setnameditem")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xn *a = vnode(argv[0]);
        if (!a) { vb_raise(5); return vb_v_empty(); }
        if (a->type != XN_ATTRIBUTE) { err_type(a->type); return vb_v_empty(); }
        set_attr_node(e, a);
        return retnode(a);
    }
    if (!strcmp(name, "nextnode")) { xn *a = m->at < e->na ? e->attrs[m->at++] : 0; return retnode(a); }
    if (!strcmp(name, "reset")) { m->at = 0; return vb_v_empty(); }
    if (!strcmp(name, "_newenum")) return retobj(o);
    *found = 0;
    return vb_v_empty();
}
static void xperr_clear(vbobj o)
{
    xperr *p = (xperr *)o;
    free(p->reason); free(p->src); free(p->url); free(p->xp); p->reason = p->src = p->url = p->xp = 0;
    if (p->all) vb_orelease(p->all);
    p->all = 0;
}
static vbvar xperr_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xperr *p = (xperr *)vb_oid(o);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (!strcmp(name, "errorcode")) return vb_v_l(p->code);
    if (!strcmp(name, "reason")) return vstr(p->reason);
    if (!strcmp(name, "srctext")) return vstr(p->src);
    if (!strcmp(name, "url")) return vstr(p->url);
    if (!strcmp(name, "line")) return vb_v_l(p->line);
    if (!strcmp(name, "linepos")) return vb_v_l(p->pos);
    if (!strcmp(name, "filepos")) return vb_v_l(p->fpos);
    if (p->ver >= 40 && !strcmp(name, "errorxpath")) return vstr(p->xp);
    if (p->ver >= 60 && !strcmp(name, "allerrors")) return retobj(p->all);
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- typed values (urn:schemas-microsoft-com:datatypes) */
static const char *dtype_of(xn *n)
{
    if (n->sdt) return n->sdt;
    if (n->type != XN_ELEMENT) return 0;
    for (int k = 0; k < n->na; k++)
        if (n->attrs[k]->uri && !strcmp(n->attrs[k]->uri, DT_NS) && !strcmp(local_of(n->attrs[k]->name), "dt")) return n->attrs[k]->value;
    return 0;
}
static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static vbvar bytes_var(const unsigned char *p, int n)
{
    vbarr a = { 0 };
    if (n > 0) { vb_adim(&a, 1, VBA_PLAIN, 0, 1, 0, n - 1); memcpy(a.data, p, (size_t)n); }
    else vb_aempty(&a, 1, VBA_PLAIN);
    vbvar v = vb_v_arr(&a, VT_UI1);
    vb_afree(&a);
    return v;
}
static vbvar typed_value(xn *n)
{
    const char *dt = dtype_of(n);
    char *t = text_of(n);
    vbvar r;
    if (!dt || !strcmp(dt, "string") || !strncmp(dt, "date", 4) || !strncmp(dt, "time", 4) || !strcmp(dt, "uuid") || !strcmp(dt, "uri") || !strcmp(dt, "char")) r = vstr(t);
    else if (!strcmp(dt, "int") || !strcmp(dt, "i4") || !strcmp(dt, "ui2")) r = vb_v_l((vb_i32)strtol(t, 0, 10));
    else if (!strcmp(dt, "i2") || !strcmp(dt, "i1") || !strcmp(dt, "ui1")) { vbvar v = vb_v_l((vb_i32)strtol(t, 0, 10)); v.vt = VT_I2; v.u.i = (vb_i16)v.u.l; r = v; }
    else if (!strcmp(dt, "float") || !strcmp(dt, "r8") || !strcmp(dt, "number") || !strcmp(dt, "fixed.14.4") || !strcmp(dt, "ui4") || !strcmp(dt, "i8") || !strcmp(dt, "ui8")) r = vb_v_d(strtod(t, 0));
    else if (!strcmp(dt, "r4")) { vbvar v = vb_v_d(strtod(t, 0)); v.vt = VT_R4; v.u.f = (float)v.u.d; r = v; }
    else if (!strcmp(dt, "boolean")) r = vb_v_bool(!strcmp(t, "1") || !strcasecmp(t, "true") ? -1 : 0);
    else if (!strcmp(dt, "bin.hex")) {
        int n2 = (int)strlen(t) / 2; unsigned char *p = malloc((size_t)n2 + 1);
        for (int k = 0; k < n2; k++) { unsigned v = 0; sscanf(t + 2 * k, "%2x", &v); p[k] = (unsigned char)v; }
        r = bytes_var(p, n2); free(p);
    } else if (!strcmp(dt, "bin.base64")) {
        int len = (int)strlen(t); unsigned char *p = malloc((size_t)len + 1); int o = 0, bits = 0; unsigned acc = 0;
        for (int k = 0; k < len; k++) {
            const char *q = strchr(b64, t[k]);
            if (!q || !t[k]) continue;
            acc = acc << 6 | (unsigned)(q - b64); bits += 6;
            if (bits >= 8) { bits -= 8; p[o++] = (unsigned char)(acc >> bits); }
        }
        r = bytes_var(p, o); free(p);
    } else r = vstr(t);
    free(t);
    return r;
}
/* the datatypes of urn:schemas-microsoft-com:datatypes (msxml3.dll refuses another name for dataType) */
static int dt_known(const char *dt)
{
    static const char *k[] = { "bin.base64", "bin.hex", "boolean", "char", "date", "dateTime", "dateTime.tz", "fixed.14.4", "float",
                                "int", "number", "time", "time.tz", "i1", "i2", "i4", "i8", "ui1", "ui2", "ui4", "ui8", "r4", "r8",
                                "uri", "uuid", "string", "entity", "entities", "enumeration", "id", "idref", "idrefs", "nmtoken",
                                "nmtokens", "notation" };
    for (size_t i = 0; i < sizeof k / sizeof *k; i++) if (!strcmp(dt, k[i])) return 1;
    return 0;
}
static void set_text(xn *n, const char *s);
static void set_typed(xn *n, vbvar v)
{
    const char *dt = dtype_of(n);
    if (xml_ver_now >= 60 && dt && (v.vt & 0xFFF) == VT_BSTR && (!strcmp(dt, "int") || !strcmp(dt, "i1") || !strcmp(dt, "i2") ||
        !strcmp(dt, "i4") || !strcmp(dt, "i8") || !strcmp(dt, "ui1") || !strcmp(dt, "ui2") || !strcmp(dt, "ui4") || !strcmp(dt, "ui8") ||
        !strcmp(dt, "r4") || !strcmp(dt, "r8") || !strcmp(dt, "float") || !strcmp(dt, "number") || !strcmp(dt, "fixed.14.4"))) {
        char *s = argstr(v), *end = 0;            /* (msxml6.dll parses the text as the type: "Error parsing 'abc' as int
                                                     datatype.") */
        int isint = dt[0] == 'i' || dt[0] == 'u';
        const char *p = s; while (*p == ' ') p++;
        if (isint) (void)strtoll(p, &end, 10); else (void)strtod(p, &end);
        while (end && *end == ' ') end++;
        if (!*p || !end || *end) {
            char m[400]; snprintf(m, sizeof m, "Error parsing '%.200s' as %s datatype.", s, dt);
            xerr(E_FAIL_, m); free(s); return;
        }
        free(s);
    }
    if (dt && (!strcmp(dt, "bin.hex") || !strcmp(dt, "bin.base64")) && (v.vt & VT_ARRAY)) {
        vbarr *a = vb_v_arrptr(v);
        if (vb_errpend) return;
        const unsigned char *p = (const unsigned char *)a->data; int len = a->n;
        sb b = { 0 }; sb_add(&b, "");
        if (!strcmp(dt, "bin.hex")) { char h[4]; for (int k = 0; k < len; k++) { snprintf(h, sizeof h, "%02x", p[k]); sb_add(&b, h); } }
        else for (int k = 0; k < len; k += 3) {
            unsigned x = p[k] << 16 | (k + 1 < len ? p[k + 1] << 8 : 0) | (k + 2 < len ? p[k + 2] : 0);
            sb_addc(&b, b64[x >> 18 & 63]); sb_addc(&b, b64[x >> 12 & 63]);
            sb_addc(&b, k + 1 < len ? b64[x >> 6 & 63] : '='); sb_addc(&b, k + 2 < len ? b64[x & 63] : '=');
        }
        set_text(n, b.p); sb_free(&b);
        return;
    }
    if (dt && !strcmp(dt, "boolean")) { set_text(n, vb_v2bool(v) ? "1" : "0"); return; }
    /* a Variant of a number or a Boolean: as msxml3.dll changes it (VariantChangeType, not the locale's: True "-1",
       1.5 "1.5"; rd65 "textnode") */
    int vt = v.vt & 0xFFF;
    if (vt == VT_BOOL) { set_text(n, v.u.i ? "-1" : "0"); return; }
    if (vt == VT_I2 || vt == VT_I4 || vt == VT_UI1 || vt == VT_R4 || vt == VT_R8 || vt == VT_CY || vt == VT_DECIMAL) {
        char t[64]; double d = vb_v2d(v);
        if (d == floor(d) && fabs(d) < 1e15) snprintf(t, sizeof t, "%.0f", d);
        else snprintf(t, sizeof t, "%.15g", d);
        set_text(n, t);
        return;
    }
    char *s = argstr(v);
    if (!vb_errpend) set_text(n, s);
    free(s);
}
static void set_dtype(xn *n, const char *dt)
{
    for (int k = 0; k < n->na; k++)
        if (n->attrs[k]->uri && !strcmp(n->attrs[k]->uri, DT_NS) && !strcmp(local_of(n->attrs[k]->name), "dt")) { sset(&n->attrs[k]->value, dt); return; }
    xn *a = xn_new(n->doc, XN_ATTRIBUTE, "dt:dt", dt);
    a->uri = sdup(DT_NS);
    attr_add(n, a);
    vb_orelease((vbobj)a);
}

/* ---------------------------------------------------------------- the members of the nodes */
static void set_text(xn *n, const char *s)
{
    switch (n->type) {
    case XN_ELEMENT: case XN_FRAGMENT: case XN_DOCUMENT: {
        while (n->nk) kid_remove(n, 0);
        n->wsend = 0;
        if (n->type == XN_DOCUMENT) return;
        if (*s) { xn *t = xn_new(n->doc, XN_TEXT, 0, s); kid_insert(n, t, -1); vb_orelease((vbobj)t); }
        return;
    }
    default: sset(&n->value, s);
    }
}
static int is_ancestor_or_self(xn *a, xn *n) { for (xn *p = n; p; p = p->parent) if (p == a) return 1; return 0; }
static int insert_child(xn *p, xn *c, int at)   /* the checks of appendChild / insertBefore; 0: raised */
{
    /* (VB6 + MSXML: the document of an element appended under it is "its ancestor"; under a text the type named is
       the one of the node inserted - DEV-COM438b xmlerr) */
    if (is_ancestor_or_self(c, p)) { xerr(E_FAIL_, "Inserting a Node or its ancestor under itself is not allowed."); return 0; }
    if (p->type != XN_ELEMENT && p->type != XN_DOCUMENT && p->type != XN_FRAGMENT && p->type != XN_ENTITYREF) { err_type(c->type); return 0; }
    if (c->type == XN_ATTRIBUTE || c->type == XN_DOCUMENT) { err_type(c->type); return 0; }
    if (c->type == XN_FRAGMENT) {
        vb_oaddref((vbobj)c);
        while (c->nk) {
            xn *k = c->kids[0];
            vb_oaddref((vbobj)k);
            kid_remove(c, 0);
            if (!insert_child(p, k, at)) { vb_orelease((vbobj)k); vb_orelease((vbobj)c); return 0; }
            if (at >= 0) at++;
            vb_orelease((vbobj)k);
        }
        vb_orelease((vbobj)c);
        return 1;
    }
    if (p->type == XN_DOCUMENT) {
        if (c->type == XN_ELEMENT && doc_root(p) && doc_root(p) != c) { xerr(E_FAIL_, "Only one top level element is allowed in an XML document."); return 0; }
        if (c->type == XN_TEXT || c->type == XN_CDATA) { err_type(c->type); return 0; }
    }
    vb_oaddref((vbobj)c);
    if (c->parent) {
        xn *op = c->parent; int i = kid_index(op, c);
        if (op == p && at > i) at--;
        kid_remove(op, i);
    }
    if (c->doc != (p->type == XN_DOCUMENT ? p : p->doc)) c->doc = p->type == XN_DOCUMENT ? p : p->doc;
    c->wsbefore = 0;
    kid_insert(p, c, at);
    vb_orelease((vbobj)c);
    return 1;
}
static xn *clone(xn *n, int deep, xn *doc)
{
    xn *c = xn_new(doc, n->type, n->name, n->value);
    c->uri = sdup(n->uri);
    if (n->type == XN_DOCUMENT) {
        if (!c->d) c->d = calloc(1, sizeof(xdoc));
        *c->d = *n->d;
        c->d->selns = sdup(n->d->selns); c->d->url = sdup(n->d->url); c->d->ereason = 0; c->d->esrc = 0; c->d->eurl = 0; c->d->ecode = 0;
        doc = c; c->doc = 0;
    }
    for (int k = 0; k < n->na; k++) { xn *a = clone(n->attrs[k], 1, doc); attr_add(c, a); vb_orelease((vbobj)a); }
    if (deep || n->type == XN_ATTRIBUTE)
        for (int k = 0; k < n->nk; k++) { xn *a = clone(n->kids[k], 1, doc); a->wsbefore = n->kids[k]->wsbefore; kid_insert(c, a, -1); vb_orelease((vbobj)a); }
    if (deep) c->wsend = n->wsend;
    return c;
}
static const char *type_string(int t)
{
    static const char *n[] = { "", "element", "attribute", "text", "cdatasection", "entityreference", "entity", "processinginstruction",
                               "comment", "document", "documenttype", "documentfragment", "notation" };
    return t >= 0 && t <= 12 ? n[t] : "";
}
static const char *node_name(xn *n)
{
    switch (n->type) {
    case XN_TEXT: return "#text";
    case XN_CDATA: return "#cdata-section";
    case XN_COMMENT: return "#comment";
    case XN_DOCUMENT: return "#document";
    case XN_FRAGMENT: return "#document-fragment";
    default: return n->name ? n->name : "";
    }
}
static void by_tag(xn *n, const char *name, nset *s)
{
    for (int k = 0; k < n->nk; k++) {
        xn *c = n->kids[k];
        if (c->type == XN_ELEMENT && (!strcmp(name, "*") || !strcmp(c->name, name))) ns_add(s, c);
        by_tag(c, name, s);
    }
}
static int bad_name(const char *nm, int kind)   /* the name of a new node; 1: raised */
{
    if (!nm || !*nm) {
        char m[200]; snprintf(m, sizeof m, "To create nodes of type '%s', a valid name must be specified.", type_upper(kind));
        xerr(E_FAIL_, m);
        return 1;
    }
    int i = 0;
    unsigned c = u8next(nm, &i);
    int first = 1, b = 0;
    for (;;) {
        if (!(first ? name_start(c) : name_char(c))) {
            char m[600];
            snprintf(m, sizeof m, "This name may not %s the '%.*s' character:\r\n\r\n%.*s-->%.*s<--%s", first ? "begin with" : "contain",
                     i - b, nm + b, b, nm, i - b, nm + b, nm + i);
            xerr(E_FAIL_, m);
            return 1;
        }
        if (!nm[i]) return 0;
        first = 0; b = i;
        c = u8next(nm, &i);
    }
}
static vbvar node_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vbvar doc_member(xn *d, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static vbvar xn_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xn *n = xn_of(o);
    xml_ver_of(n);
    if (n->type == XN_DOCUMENT) {
        vbvar r = doc_member(n, name, kind, argc, argv, found);
        if (*found || vb_errpend) return r;
    }
    return node_member(o, name, kind, argc, argv, found);
}
static vbvar node_member0(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
/* a property without arguments that gives a list, called with one: Item of the list (as VB6 late binding does) */
static vbvar node_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    int extra = 0;
    if (!strcmp(name, "childnodes") || !strcmp(name, "attributes")) extra = argc;
    else if (!strcmp(name, "selectnodes") || !strcmp(name, "getelementsbytagname")) extra = argc > 1 ? argc - 1 : 0;
    if (!extra || (kind & (VBM_LET | VBM_SET))) return node_member0(o, name, kind, argc, argv, found);
    vbvar l = node_member0(o, name, kind, argc - extra, argv, found);
    if (vb_errpend || !*found) return l;
    if (l.vt != VT_DISPATCH || !l.u.o) { vb_raise(91); return vb_v_empty(); }
    int f2 = 0;
    vbobj lo = vb_oid(l.u.o);
    return lo->cls->fallback(lo, "item", VBM_GET, extra, argv + argc - extra, &f2);
}
static vbvar node_member0(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xn *n = xn_of(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    /* IXMLDOMNode */
    if (!strcmp(name, "nodename")) return vstr(node_name(n));
    if (!strcmp(name, "nodetype")) return vb_v_l(n->type);
    if (!strcmp(name, "nodetypestring")) return vstr(type_string(n->type));
    if (!strcmp(name, "nodevalue")) {
        int novalue = n->type == XN_ELEMENT || n->type == XN_DOCUMENT || n->type == XN_FRAGMENT || n->type == XN_ENTITYREF;
        if (set) { if (novalue) { err_type(n->type); return vb_v_empty(); } char *s = argstr(argv[argc - 1]); if (vb_errpend) { free(s); return vb_v_empty(); } sset(&n->value, s); free(s); return vb_v_empty(); }
        return novalue ? vb_v_null() : vstr(n->value);
    }
    if (!strcmp(name, "parentnode")) return retnode(n->parent);
    if (!strcmp(name, "childnodes")) return list_of_kids(n);
    if (!strcmp(name, "firstchild")) return retnode(n->nk ? n->kids[0] : 0);
    if (!strcmp(name, "lastchild")) return retnode(n->nk ? n->kids[n->nk - 1] : 0);
    if (!strcmp(name, "previoussibling") || !strcmp(name, "nextsibling")) {
        if (!n->parent) return retnode(0);
        int i = kid_index(n->parent, n) + (name[0] == 'p' ? -1 : 1);
        return retnode(i >= 0 && i < n->parent->nk ? n->parent->kids[i] : 0);
    }
    if (!strcmp(name, "attributes")) return n->type == XN_ELEMENT || (n->type == XN_PI && n->na) ? map_of(n) : retnode(0);
    if (!strcmp(name, "insertbefore")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xn *c = vnode(argv[0]);
        if (!c) { vb_raise(5); return vb_v_empty(); }
        int at = -1;
        if (!missing(argc, argv, 1)) {
            xn *ref = vnode(argv[1]);
            if (ref) { at = kid_index(n, ref); if (at < 0) { xerr(E_INVALIDARG_, "Insert position Node must be a Child of the Node to insert under."); return vb_v_empty(); } }
        }
        if (!insert_child(n, c, at)) return vb_v_empty();
        return retnode(c);
    }
    if (!strcmp(name, "appendchild")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xn *c = vnode(argv[0]);
        if (!c) { vb_raise(5); return vb_v_empty(); }
        if (!insert_child(n, c, -1)) return vb_v_empty();
        return retnode(c);
    }
    if (!strcmp(name, "removechild")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xn *c = vnode(argv[0]);
        if (!c) { vb_raise(5); return vb_v_empty(); }
        int i = kid_index(n, c);
        if (i < 0) { xerr(E_INVALIDARG_, "The parameter Node is not a child of this Node."); return vb_v_empty(); }
        vbvar r = retnode(c);
        kid_remove(n, i);
        return r;
    }
    if (!strcmp(name, "replacechild")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        xn *c = vnode(argv[0]), *old = vnode(argv[1]);
        if (!c || !old) { vb_raise(5); return vb_v_empty(); }
        int i = kid_index(n, old);
        if (i < 0) { xerr(E_INVALIDARG_, "Insert position Node must be a Child of the Node to insert under."); return vb_v_empty(); }
        vbvar r = retnode(old);
        if (c == old) return r;
        vb_oaddref((vbobj)old);
        kid_remove(n, i);
        if (!insert_child(n, c, i)) { kid_insert(n, old, i); vb_orelease((vbobj)old); return vb_v_empty(); }
        vb_orelease((vbobj)old);
        return r;
    }
    if (!strcmp(name, "haschildnodes")) return vb_v_bool(n->nk ? -1 : 0);
    if (!strcmp(name, "ownerdocument")) return retnode(n->type == XN_DOCUMENT ? 0 : n->doc);
    if (!strcmp(name, "clonenode")) {
        int deep = argc >= 1 ? vb_v2bool(argv[0]) != 0 : 0;
        xn *c = clone(n, deep, n->type == XN_DOCUMENT ? 0 : n->doc);
        vbvar r = retnode(c);
        vb_orelease((vbobj)c);
        return r;
    }
    if (!strcmp(name, "text")) {
        if (set) { char *s = argstr(argv[argc - 1]); if (vb_errpend) { free(s); return vb_v_empty(); } set_text(n, s); free(s); return vb_v_empty(); }
        return vstr_free(text_of(n));
    }
    if (!strcmp(name, "xml")) return vstr_free(xml_of(n, 0));
    if (!strcmp(name, "specified")) return vb_v_bool(-1);
    if (!strcmp(name, "definition")) return retnode(0);
    if (!strcmp(name, "parsed")) return vb_v_bool(-1);
    if (!strcmp(name, "nodetypedvalue")) {
        if (set) { set_typed(n, argv[argc - 1]); return vb_v_empty(); }
        if (n->type == XN_ELEMENT) return typed_value(n);
        if (n->type == XN_DOCUMENT || n->type == XN_FRAGMENT) return vb_v_null();
        return vstr(n->value);
    }
    if (!strcmp(name, "datatype")) {
        if (set) {
            if (n->type != XN_ELEMENT && n->type != XN_ATTRIBUTE) { err_type(n->type); return vb_v_empty(); }
            char *s = argstr(argv[argc - 1]);
            if (vb_errpend) { free(s); return vb_v_empty(); }
            if (xml_ver_now < 60 && !dt_known(s)) {   /* (msxml3.dll checks it; msxml6.dll takes any) */
                char m[300]; snprintf(m, sizeof m, "Datatype '%.200s' is not supported.", s);
                xerr(E_FAIL_, m); free(s); return vb_v_empty();
            }
            if (xml_ver_now < 60 && n->type == XN_ELEMENT)   /* (a typed element has text only) */
                for (int k = 0; k < n->nk; k++)
                    if (n->kids[k]->type == XN_ELEMENT) {
                        char m[300]; snprintf(m, sizeof m, "Element \"%.200s\" is not allowed in this context.", n->kids[k]->name);
                        xerr(E_FAIL_, m); free(s); return vb_v_empty();
                    }
            set_dtype(n, s); free(s);
            return vb_v_empty();
        }
        const char *dt = dtype_of(n);
        return dt ? vstr(dt) : vb_v_null();
    }
    if (!strcmp(name, "namespaceuri")) return vstr(n->uri);
    if (!strcmp(name, "prefix")) { if (n->type != XN_ELEMENT && n->type != XN_ATTRIBUTE) return vstr(""); return vstr_free(prefix_of(n->name)); }
    if (!strcmp(name, "basename")) {
        if (n->type == XN_ELEMENT || n->type == XN_ATTRIBUTE || n->type == XN_PI || n->type == XN_ENTITYREF) return vstr(local_of(n->name));
        return vstr("");
    }
    if (!strcmp(name, "selectnodes") || !strcmp(name, "selectsinglenode")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *q = argstr(argv[0]);
        nset *s = select_nodes(n, q);
        free(q);
        if (!s) return vb_v_empty();
        vbvar r = name[6] == 'n' ? list_of_set(s, 1) : retnode(s->n ? s->v[0] : 0);
        free(s->v); free(s);
        return r;
    }
    if (!strcmp(name, "transformnode") || !strcmp(name, "transformnodetoobject")) {   /* (xmlxslt.inc) */
        extern vbvar vb_xml_transform(xn *n, vbvar sheet, int toobj, vbvar target);
        if (argc < (name[13] ? 2 : 1)) { vb_raise(450); return vb_v_empty(); }
        return vb_xml_transform(n, argv[0], name[13] != 0, name[13] ? argv[1] : vb_v_empty());
    }
    /* IXMLDOMElement */
    if (n->type == XN_ELEMENT) {
        if (!strcmp(name, "tagname")) return vstr(n->name);
        if (!strcmp(name, "getattribute")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            char *nm = argstr(argv[0]); int k = attr_find(n, nm); free(nm);
            return k < 0 ? vb_v_null() : vstr(n->attrs[k]->value);
        }
        if (!strcmp(name, "setattribute")) {
            if (argc < 2) { vb_raise(450); return vb_v_empty(); }
            char *nm = argstr(argv[0]), *v = argstr(argv[1]);
            if (vb_errpend) { free(nm); free(v); return vb_v_empty(); }
            if (!*nm) { xerr(E_FAIL_, "An empty string '' is not a valid name."); free(nm); free(v); return vb_v_empty(); }
            if (bad_name(nm, XN_ATTRIBUTE)) { free(nm); free(v); return vb_v_empty(); }
            int k = attr_find(n, nm);
            if (k >= 0) sset(&n->attrs[k]->value, v);
            else {
                xn *a = xn_new(n->doc, XN_ATTRIBUTE, nm, v);
                char *pf = prefix_of(nm);
                if (!strcmp(nm, "xmlns") || !strncmp(nm, "xmlns:", 6)) a->uri = sdup(XMLNS_NS);
                else if (*pf) for (xn *p = n; p && !a->uri; p = p->parent) {
                    char decl[300]; snprintf(decl, sizeof decl, "xmlns:%s", pf);
                    int j = p->type == XN_ELEMENT ? attr_find(p, decl) : -1;
                    if (j >= 0) a->uri = sdup(p->attrs[j]->value);
                }
                free(pf);
                attr_add(n, a); vb_orelease((vbobj)a);
            }
            free(nm); free(v);
            return vb_v_empty();
        }
        if (!strcmp(name, "removeattribute")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            char *nm = argstr(argv[0]); int k = attr_find(n, nm); free(nm);
            if (k >= 0) attr_remove(n, k);
            return vb_v_empty();
        }
        if (!strcmp(name, "getattributenode")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            char *nm = argstr(argv[0]); int k = attr_find(n, nm); free(nm);
            return retnode(k < 0 ? 0 : n->attrs[k]);
        }
        if (!strcmp(name, "setattributenode")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            xn *a = vnode(argv[0]);
            if (!a) { vb_raise(5); return vb_v_empty(); }
            if (a->type != XN_ATTRIBUTE) { err_type(a->type); return vb_v_empty(); }
            int k = attr_find(n, a->name);
            vbvar r = retnode(k >= 0 ? n->attrs[k] : 0);
            set_attr_node(n, a);
            return r;
        }
        if (!strcmp(name, "removeattributenode")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            xn *a = vnode(argv[0]);
            for (int k = 0; a && k < n->na; k++) if (n->attrs[k] == a) { vbvar r = retnode(a); attr_remove(n, k); return r; }
            xerr(E_INVALIDARG_, "The parameter Node is not a child of this Node.");
            return vb_v_empty();
        }
        if (!strcmp(name, "getelementsbytagname")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            char *nm = argstr(argv[0]); nset s = { 0 }; by_tag(n, nm, &s); free(nm);
            vbvar r = list_of_set(&s, 0); free(s.v); return r;
        }
        if (!strcmp(name, "normalize")) {
            for (int k = 0; k + 1 < n->nk;) {
                if (n->kids[k]->type == XN_TEXT && n->kids[k + 1]->type == XN_TEXT) {
                    sb b = { 0 }; sb_add(&b, n->kids[k]->value); sb_add(&b, n->kids[k + 1]->value);
                    sset(&n->kids[k]->value, b.p); sb_free(&b); kid_remove(n, k + 1);
                } else k++;
            }
            return vb_v_empty();
        }
    }
    /* IXMLDOMAttribute */
    if (n->type == XN_ATTRIBUTE) {
        if (!strcmp(name, "name")) return vstr(n->name);
        if (!strcmp(name, "value")) {
            if (set) { char *s = argstr(argv[argc - 1]); if (vb_errpend) { free(s); return vb_v_empty(); } sset(&n->value, s); free(s); return vb_v_empty(); }
            return vstr(n->value);
        }
    }
    /* IXMLDOMCharacterData, IXMLDOMProcessingInstruction */
    if (n->type == XN_TEXT || n->type == XN_CDATA || n->type == XN_COMMENT || n->type == XN_PI) {
        if (!strcmp(name, "data")) {
            if (set) { char *s = argstr(argv[argc - 1]); if (vb_errpend) { free(s); return vb_v_empty(); } sset(&n->value, s); free(s); return vb_v_empty(); }
            return vstr(n->value);
        }
        if (n->type == XN_PI && !strcmp(name, "target")) return vstr(n->name);
        if (!strcmp(name, "length")) { vbs s = vb_sfromutf8(n->value ? n->value : ""); return vb_v_l(s.len); }
        if (!strcmp(name, "appenddata")) {
            if (argc < 1) { vb_raise(450); return vb_v_empty(); }
            char *s = argstr(argv[0]); sb b = { 0 }; sb_add(&b, n->value); sb_add(&b, s); sset(&n->value, b.p); sb_free(&b); free(s);
            return vb_v_empty();
        }
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the document */
static char *apath(const char *p0)              /* a path or a file: URL of the program -> a path here */
{
    const char *p = p0;
    if (!strncasecmp(p, "file:///", 8)) p += 8;
    else if (!strncasecmp(p, "file://", 7)) p += 7;
    char *r = sdup(p);
#ifndef _WIN32
    for (char *q = r; *q; q++) if (*q == '\\') *q = '/';
    vbos_ci_path(r);
#endif
    return r;
}
/* a file's bytes as UTF-8: a BOM of UTF-16 / UTF-8, or the encoding of its declaration (ISO-8859-1, windows-125x
   as Latin-1) */
static char *to_utf8(const unsigned char *p, long n, int *outn)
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
    } else {
        long s = n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF ? 3 : 0;
        int latin = 0;
        if (n > 5 && !memcmp(p + s, "<?xml", 5)) {
            const char *end = memchr(p + s, '>', (size_t)(n - s));
            char decl[256]; int dl = end ? (int)((const unsigned char *)end - (p + s)) : 0;
            if (dl > 255) dl = 255;
            memcpy(decl, p + s, (size_t)dl); decl[dl] = 0;
            for (char *q = decl; *q; q++) *q = (char)tolower((unsigned char)*q);
            if (strstr(decl, "iso-8859") || strstr(decl, "windows-125") || strstr(decl, "latin")) latin = 1;
            /* the encoding of the declaration (windows-1253 ...: its own characters, not Latin-1's) */
            char *e = latin ? strstr(decl, "encoding") : 0;
            if (e) e = strpbrk(e, "\"'");
            if (e) {
                char enc[64]; int k = 0; char q = *e++;
                while (e[k] && e[k] != q && k < 63) { enc[k] = e[k]; k++; }
                enc[k] = 0;
                char *out = vbos_enc_utf8(enc, p + s, n - s, outn);
                if (out) { sb_free(&b); return out; }
            }
        }
        for (long i = s; i < n; i++) { if (latin && p[i] >= 0x80) sb_utf8(&b, p[i]); else sb_addc(&b, (char)p[i]); }
    }
    *outn = b.n;
    return b.p;
}
/* the folder of a path is not there (an error of MSXML of its own then: ERROR_PATH_NOT_FOUND) */
static int dir_missing(const char *p)
{
    char *d = sdup(p);
    char *s1 = strrchr(d, '/'), *s2 = strrchr(d, '\\');
    char *s = s1 > s2 ? s1 : s2;
    int r = 0;
    if (s && s != d) { *s = 0; struct stat st; r = stat(d, &st) != 0 || !S_ISDIR(st.st_mode); }
    free(d);
    return r;
}
static int doc_load_file(xn *d, const char *url)
{
    sset(&d->d->url, url);
    char *p = apath(url);
    FILE *f = fopen(p, "rb");
    int nodir = !f && dir_missing(p);
    free(p);
    if (!f) {
        doc_empty(d);
        if (nodir) doc_seterr(d, (vb_i32)0x80070003u, "The system cannot find the path specified.", 0, 0, 0, "");
        else doc_seterr(d, (vb_i32)0x800C0006u, "The system cannot locate the object specified.", 0, 0, 0, "");
        return 0;
    }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *buf = malloc((size_t)n + 1);
    n = (long)fread(buf, 1, (size_t)n, f);
    fclose(f);
    int len; char *u = to_utf8(buf, n, &len);
    free(buf);
    int ok = doc_parse(d, u, len);
    free(u);
    return ok;
}
static int doc_save(xn *d, const char *dest)
{
    char *x = xml_of(d, 1);
    char *p = apath(dest);
    /* the encoding of its declaration: Latin-1 when it asks for it, else UTF-8 (as msxml3.dll writes) */
    int latin = 0;
    xn *decl = d->nk && d->kids[0]->type == XN_PI && !strcmp(d->kids[0]->name, "xml") ? d->kids[0] : 0;
    if (decl) { int k = attr_find(decl, "encoding"); if (k >= 0) { const char *e = decl->attrs[k]->value; latin = !strncasecmp(e, "iso-8859", 8) || !strncasecmp(e, "windows-125", 11); } }
    FILE *f = fopen(p, "wb");
    int nodir = !f && dir_missing(p);
    free(p);
    if (!f) {                                   /* (a folder that is not there: ERROR_PATH_NOT_FOUND, VB6 + MSXML) */
        free(x);
        if (nodir) xerr((vb_i32)0x80070003u, "The system cannot find the path specified.");
        else xerr(E_FAIL_, "Access is denied.");
        return 0;
    }
    if (latin) { for (int i = 0; x[i];) { unsigned c = u8next(x, &i); fputc(c < 256 ? (int)c : '?', f); } }
    else fwrite(x, 1, strlen(x), f);
    fclose(f);
    free(x);
    return 1;
}
/* responseXML of XMLHTTP (xmlhttp.c): a DOMDocument of the bytes of a response (parse 0: an empty one) */
vbobj vb_xml_doc_from(const unsigned char *p, long n, int parse)
{
    xn *d = (xn *)vb_onew(&vb_cls_xml_document);
    if (d && parse) { int len; char *u = to_utf8(p, n, &len); doc_parse(d, u, len); free(u); }
    return (vbobj)d;
}
static void doc_init_ver(vbobj o, int ver)
{
    xn *d = (xn *)o;
    d->type = XN_DOCUMENT;
    d->d = calloc(1, sizeof(xdoc));
    d->d->async = 1; d->d->vop = 1; d->d->resolve = ver < 60; d->d->ver = ver; d->d->xpath = ver >= 40;
    d->d->allowdoc = ver < 60; d->d->allowscript = ver < 60; d->d->prohibitdtd = ver >= 60;
}
static void doc_init(vbobj o) { doc_init_ver(o, 30); }
static void doc_init26(vbobj o) { doc_init_ver(o, 26); }
static void doc_init40(vbobj o) { doc_init_ver(o, 40); }
static void doc_init60(vbobj o) { doc_init_ver(o, 60); }
static void doc_initft(vbobj o) { doc_init_ver(o, 30); ((xn *)o)->d->ft = 1; }
static void doc_initft60(vbobj o) { doc_init_ver(o, 60); ((xn *)o)->d->ft = 1; }
/* WithEvents of a DOMDocument: onreadystatechange for the readyState 1, 2, 3, 4 of a load (VB6 + msxml3.dll: four,
   tests/com c_com1 "events") */
static void doc_states(xn *d)
{
    if (!d->h.sinks) return;
    vbobj o = (vbobj)d;
    vb_oaddref(o);
    for (int k = 0; k < 4 && !vb_errpend; k++) vb_fire_named(o, "onreadystatechange", 0, 0);
    vb_orelease(o);
}
static vbvar doc_validate(xn *d, xn *focus);       /* (xmlval.inc) */
static vbvar doc_schemas(xn *d, int set, vbvar v);
static xn *doc_nodefromid(xn *d, const char *id);
static vbvar doc_member(xn *d, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xdoc *x = d->d;
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "documentelement")) {
        if (set) {
            xn *e = vnode(argv[argc - 1]);
            xn *old = doc_root(d);
            /* (VB6 + MSXML: Nothing is E_INVALIDARG, 5; a node that is not an element DISP_E_TYPEMISMATCH, 13 - the
               property is an IXMLDOMElement) */
            if (!e) { vb_raise(5); return vb_v_empty(); }
            if (e->type != XN_ELEMENT) { vb_raise(13); return vb_v_empty(); }
            if (old == e) return vb_v_empty();
            int at = old ? kid_index(d, old) : -1;
            if (old) kid_remove(d, at);
            insert_child(d, e, at);
            return vb_v_empty();
        }
        return retnode(doc_root(d));
    }
    if (!strncmp(name, "create", 6)) {
        const char *w = name + 6;
        int t = !strcmp(w, "element") ? XN_ELEMENT : !strcmp(w, "documentfragment") ? XN_FRAGMENT : !strcmp(w, "textnode") ? XN_TEXT :
                !strcmp(w, "comment") ? XN_COMMENT : !strcmp(w, "cdatasection") ? XN_CDATA : !strcmp(w, "processinginstruction") ? XN_PI :
                !strcmp(w, "attribute") ? XN_ATTRIBUTE : !strcmp(w, "entityreference") ? XN_ENTITYREF : !strcmp(w, "node") ? -1 : 0;
        if (t) {
            /* more arguments than the method has: DISP_E_BADPARAMCOUNT, VB6's 450 */
            if (argc > (t == -1 ? 3 : t == XN_PI ? 2 : t == XN_FRAGMENT ? 0 : 1)) { vb_raise(450); return vb_v_empty(); }
            char *nm = 0, *val = 0, *uri = 0;
            if (t == -1) {                       /* createNode(type, name, namespaceURI) */
                if (argc < 3) { vb_raise(450); return vb_v_empty(); }
                vbvar tv = argv[0];
                if (tv.vt == VT_BSTR) {
                    char *s = argstr(tv);
                    t = 0;
                    for (int k = 1; k <= 12; k++) if (!strcasecmp(s, type_string(k))) t = k;
                    free(s);
                } else t = vb_v2l(tv);
                if (vb_errpend) return vb_v_empty();
                if (t != XN_ELEMENT && t != XN_ATTRIBUTE && t != XN_TEXT && t != XN_CDATA && t != XN_ENTITYREF && t != XN_PI &&
                    t != XN_COMMENT && t != XN_FRAGMENT) { vb_raise(5); return vb_v_empty(); }
                nm = argstr(argv[1]); uri = argstr(argv[2]);
                if ((t == XN_ELEMENT || t == XN_ATTRIBUTE || t == XN_PI || t == XN_ENTITYREF) && bad_name(nm, t)) { free(nm); free(uri); return vb_v_empty(); }
                if (t == XN_TEXT || t == XN_CDATA || t == XN_COMMENT || t == XN_FRAGMENT) { free(nm); nm = 0; }
            } else if (t == XN_FRAGMENT) {
            } else if (t == XN_TEXT || t == XN_COMMENT || t == XN_CDATA) {
                if (argc < 1) { vb_raise(450); return vb_v_empty(); }
                val = argstr(argv[0]);
            } else {
                if (argc < 1) { vb_raise(450); return vb_v_empty(); }
                nm = argstr(argv[0]);
                if (bad_name(nm, t)) { free(nm); return vb_v_empty(); }
                if (t == XN_PI) val = argc > 1 ? argstr(argv[1]) : sdup("");
            }
            xn *n = xn_new(d, t, nm, val ? val : (t == XN_ATTRIBUTE ? "" : 0));
            if (uri && *uri) n->uri = sdup(uri);
            free(nm); free(val); free(uri);
            vbvar r = retnode(n);
            vb_orelease((vbobj)n);
            return r;
        }
    }
    if (!strcmp(name, "getelementsbytagname")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *nm = argstr(argv[0]); nset s = { 0 }; by_tag(d, nm, &s); free(nm);
        vbvar r = list_of_set(&s, 0); free(s.v); return r;
    }
    if (!strcmp(name, "loadxml")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *s = argstr(argv[0]);
        int ok = doc_parse(d, s, (int)strlen(s));
        free(s);
        doc_states(d);
        return vb_v_bool(ok ? -1 : 0);
    }
    if (!strcmp(name, "load")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xn *src = vnode(argv[0]);
        if (src) { char *t = xml_of(src, 0); int ok = doc_parse(d, t, (int)strlen(t)); free(t); return vb_v_bool(ok ? -1 : 0); }
        char *s = argstr(argv[0]);
        int ok = doc_load_file(d, s);
        free(s);
        doc_states(d);
        return vb_v_bool(ok ? -1 : 0);
    }
    if (!strcmp(name, "save")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xn *dst = vnode(argv[0]);
        if (dst && dst->type == XN_DOCUMENT) { char *t = xml_of(d, 0); doc_parse(dst, t, (int)strlen(t)); free(t); return vb_v_empty(); }
        char *s = argstr(argv[0]);
        doc_save(d, s);
        free(s);
        return vb_v_empty();
    }
    if (!strcmp(name, "parseerror")) {
        xperr *p = (xperr *)vb_onew(&vb_cls_xml_parseerror);
        p->code = x->ecode; p->line = x->eline; p->pos = x->epos; p->fpos = x->efpos;
        p->reason = sdup(x->ereason ? x->ereason : ""); p->src = sdup(x->esrc ? x->esrc : ""); p->url = sdup(x->eurl ? x->eurl : "");
        p->xp = sdup(x->expath ? x->expath : ""); p->ver = x->ver;
        if (x->eall) { p->all = x->eall; vb_oaddref(p->all); }
        return retobj((vbobj)p);
    }
    if (!strcmp(name, "readystate")) return vb_v_l(4);
    if (!strcmp(name, "url")) return x->url ? vstr(x->url) : vb_v_null();
    if (!strcmp(name, "doctype")) { for (int k = 0; k < d->nk; k++) if (d->kids[k]->type == XN_DOCTYPE) return retnode(d->kids[k]); return retnode(0); }
    if (!strcmp(name, "nodefromid")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *id = argstr(argv[0]); xn *r = doc_nodefromid(d, id); free(id);
        return retnode(r);
    }
    if (!strcmp(name, "schemas")) return doc_schemas(d, set, set ? argv[argc - 1] : vb_v_empty());
    if (!strcmp(name, "implementation")) return retobj(vb_onew(&vb_cls_xml_impl));   /* (IXMLDOMImplementation) */
    if (!strcmp(name, "namespaces")) return retnode(0);
    if (!strcmp(name, "abort")) return vb_v_empty();
    int *flag = !strcmp(name, "async") ? &x->async : !strcmp(name, "validateonparse") ? &x->vop :
                !strcmp(name, "resolveexternals") ? &x->resolve : !strcmp(name, "preservewhitespace") ? &x->pws : 0;
    if (flag) {
        if (set) { *flag = vb_v2bool(argv[argc - 1]) != 0; return vb_v_empty(); }
        return vb_v_bool(*flag ? -1 : 0);
    }
    if (!strcmp(name, "onreadystatechange") || !strcmp(name, "ondataavailable") || !strcmp(name, "ontransformnode")) return vb_v_empty();
    if (!strcmp(name, "setproperty") || !strcmp(name, "getproperty")) {
        if (argc < (name[0] == 's' ? 2 : 1)) { vb_raise(450); return vb_v_empty(); }
        char *p = argstr(argv[0]);
        vbvar r = vb_v_empty();
        if (!strcmp(p, "SelectionLanguage")) {
            if (name[0] == 'g') r = vstr(x->xpath ? "XPath" : "XSLPattern");
            else {
                char *v = argstr(argv[1]);
                if (!strcmp(v, "XPath")) x->xpath = 1;
                else if (!strcmp(v, "XSLPattern") && x->ver < 40) x->xpath = 0;
                else if (!strcmp(v, "XSLPattern") && x->ver >= 60)
                    xerr(E_FAIL_, "The XSLPattern selection language is not supported in this version of MSXML.");
                else xerr(E_FAIL_, "Property value is invalid.");
                free(v);
            }
        } else if (!strcmp(p, "SelectionNamespaces")) {
            if (name[0] == 'g') r = vstr(x->selns ? x->selns : "");
            else { char *v = argstr(argv[1]); sset(&x->selns, v); free(v); }
        } else if (!strcmp(p, "AllowDocumentFunction") || !strcmp(p, "AllowXsltScript") ||
                   (x->ver >= 40 && (!strcmp(p, "ProhibitDTD") || !strcmp(p, "MultipleErrorMessages") || !strcmp(p, "UseInlineSchema") ||
                                     !strcmp(p, "ResolveExternals") || !strcmp(p, "ValidateOnParse")))) {
            int *f = !strcmp(p, "AllowDocumentFunction") ? &x->allowdoc : !strcmp(p, "AllowXsltScript") ? &x->allowscript :
                     !strcmp(p, "ProhibitDTD") ? &x->prohibitdtd : !strcmp(p, "MultipleErrorMessages") ? &x->multerr :
                     !strcmp(p, "UseInlineSchema") ? &x->inlineschema : !strcmp(p, "ResolveExternals") ? &x->resolve : &x->vop;
            if (name[0] == 'g') r = vb_v_bool(*f ? -1 : 0);
            else { *f = vb_v2bool(argv[1]) != 0; }
        } else if (!strcmp(p, "ServerHTTPRequest") || !strcmp(p, "NewParser") || !strcmp(p, "ForcedResync") || !strcmp(p, "MaxXMLSize") ||
                   !strcmp(p, "MaxElementDepth")) {
            if (name[0] == 'g') r = vb_v_bool(0);
        } else xerr(E_FAIL_, "Property name is invalid.");
        free(p);
        return r;
    }
    if (!strcmp(name, "validate")) return doc_validate(d, 0);
    if (x->ver >= 40 && !strcmp(name, "validatenode")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        xn *n = vnode(argv[0]);
        if (!n || (n->type != XN_ELEMENT && n->type != XN_DOCUMENT) || (n != d && n->doc != d)) { xerr(E_INVALIDARG_, "The parameter is incorrect."); return vb_v_empty(); }
        return doc_validate(d, n->type == XN_DOCUMENT ? 0 : n);
    }
    *found = 0;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- the classes, CreateObject */
#define XNODE(var, tn, init) const vb_class var = { tn, sizeof(xn), init, 0, xn_clear, 0, 0, 0, 0, 0, 0, xn_member }
XNODE(vb_cls_xml_document, "DOMDocument", doc_init);
XNODE(vb_cls_xml_document26, "DOMDocument26", doc_init26);
XNODE(vb_cls_xml_document30, "DOMDocument", doc_init);   /* (TypeName: "DOMDocument", as msxml3.dll gives it) */
XNODE(vb_cls_xml_document40, "DOMDocument40", doc_init40);
XNODE(vb_cls_xml_document60, "DOMDocument60", doc_init60);
XNODE(vb_cls_xml_ftdocument, "DOMDocument", doc_initft);
XNODE(vb_cls_xml_ftdocument60, "DOMDocument60", doc_initft60);
XNODE(vb_cls_xml_element, "IXMLDOMElement", 0);
XNODE(vb_cls_xml_attribute, "IXMLDOMAttribute", 0);
XNODE(vb_cls_xml_text, "IXMLDOMText", 0);
XNODE(vb_cls_xml_cdata, "IXMLDOMCDATASection", 0);
XNODE(vb_cls_xml_comment, "IXMLDOMComment", 0);
XNODE(vb_cls_xml_pi, "IXMLDOMProcessingInstruction", 0);
XNODE(vb_cls_xml_fragment, "IXMLDOMDocumentFragment", 0);
XNODE(vb_cls_xml_entityref, "IXMLDOMEntityReference", 0);
XNODE(vb_cls_xml_doctype, "IXMLDOMDocumentType", 0);
/* IXMLDOMImplementation (DOMDocument.implementation): hasFeature as msxml3.dll answers it - "XML", "DOM", "MS-DOM"
   in version "1.0" (or none) */
static vbvar impl_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o; (void)kind;
    *found = 1;
    if (!strcmp(name, "hasfeature")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *f = argstr(argv[0]), *v = argstr(argv[1]);
        int ok = !vb_errpend && (!strcasecmp(f, "XML") || !strcasecmp(f, "DOM") || !strcasecmp(f, "MS-DOM")) && (!*v || !strcmp(v, "1.0"));
        free(f); free(v);
        return vb_v_bool(ok ? -1 : 0);
    }
    *found = 0;
    return vb_v_empty();
}
const vb_class vb_cls_xml_impl = { "IXMLDOMImplementation", sizeof(vbobjh), 0, 0, 0, 0, 0, 0, 0, 0, 0, impl_member };
const vb_class vb_cls_xml_nodelist = { "IXMLDOMNodeList", sizeof(xlist), 0, 0, xlist_clear, 0, 0, "item", xlist_each_count, xlist_each_item, 0, xlist_member };
const vb_class vb_cls_xml_selection = { "IXMLDOMSelection", sizeof(xlist), 0, 0, xlist_clear, 0, 0, "item", xlist_each_count, xlist_each_item, 0, xlist_member };
const vb_class vb_cls_xml_nodemap = { "IXMLDOMNamedNodeMap", sizeof(xmap), 0, 0, xmap_clear, 0, 0, "item", xmap_each_count, xmap_each_item, 0, xmap_member };
const vb_class vb_cls_xml_parseerror = { "IXMLDOMParseError", sizeof(xperr), 0, 0, xperr_clear, 0, 0, "errorcode", 0, 0, 0, xperr_member };

/* CreateObject("MSXML2.DOMDocument.3.0", "Microsoft.XMLDOM" ...): the class, or 0 (low: lower case, a version of
   one number already left out by vb_createobject) */
const vb_class *vb_xml_progid(const char *low)
{
    char p[128]; snprintf(p, sizeof p, "%s", low);
    /* the version at its end: ".6.0", ".6", ".3.0", ".2.6" (the first number decides) */
    char v = 0;
    for (;;) {
        size_t n = strlen(p);
        char *dot = strrchr(p, '.');
        if (!dot || !dot[1]) break;
        int digits = 1;
        for (char *q = dot + 1; *q; q++) if (!isdigit((unsigned char)*q)) digits = 0;
        if (!digits || dot == p) break;
        v = dot[1];
        *dot = 0;
        (void)n;
    }
    extern const vb_class vb_cls_xml_template, vb_cls_xml_template60, vb_cls_xml_schemacache, vb_cls_xml_schemacache60;
    int hi = v == '6' || v == '4' || v == '5';
    if (!strcmp(p, "msxml2.domdocument"))
        return !v ? &vb_cls_xml_document : v == '6' ? &vb_cls_xml_document60 : v == '4' ? &vb_cls_xml_document40 : v == '3' ? &vb_cls_xml_document30 : &vb_cls_xml_document26;
    if (!strcmp(p, "msxml2.freethreadeddomdocument")) return hi ? &vb_cls_xml_ftdocument60 : &vb_cls_xml_ftdocument;
    if (!strcmp(p, "msxml2.xsltemplate")) return hi ? &vb_cls_xml_template60 : &vb_cls_xml_template;
    if (!strcmp(p, "msxml2.xmlschemacache")) return hi ? &vb_cls_xml_schemacache60 : &vb_cls_xml_schemacache;
    if (v) return 0;
    if (!strcmp(p, "msxml.domdocument") || !strcmp(p, "microsoft.xmldom")) return &vb_cls_xml_document;
    if (!strcmp(p, "msxml.freethreadeddomdocument") || !strcmp(p, "microsoft.freethreadedxmldom") || !strcmp(p, "msxml.domfreethreadeddocument"))
        return &vb_cls_xml_ftdocument;
    return 0;
}

/* TypeOf o Is MSXML2.IXMLDOMNode / IXMLDOMElement / DOMDocument ... (iface in lower case) */
int vb_xml_obj(vbobj o)                        /* an object of MSXML of ours (vb_late_on: named arguments 448) */
{
    extern int vb_xmlhttp_obj(vbobj o), vb_xmlsax_obj(vbobj o);
    const vb_class *c = o ? o->cls : 0;
    extern const vb_class vb_cls_xml_template, vb_cls_xml_template60, vb_cls_xml_processor, vb_cls_xml_schemacache, vb_cls_xml_schemacache60;
    return c && (vb_xmlhttp_obj(o) || vb_xmlsax_obj(o) || is_node_class(c) || c == &vb_cls_xml_nodelist || c == &vb_cls_xml_selection ||
                 c == &vb_cls_xml_nodemap || c == &vb_cls_xml_parseerror || c == &vb_cls_xml_impl || c == &vb_cls_xml_template || c == &vb_cls_xml_template60 ||
                 c == &vb_cls_xml_processor || c == &vb_cls_xml_schemacache || c == &vb_cls_xml_schemacache60);
}

vb_bool vb_xml_typeof(vbobj o, const char *iface)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }
    const vb_class *c = o->cls;
    extern int vb_xmlhttp_obj(vbobj o);
    if (vb_is_com(o) && (strstr(iface, "xmlhttp") || !strcmp(iface, "ixmlhttprequest"))) {
        /* (Windows: an XMLHTTP of CreateObject is Windows' own; the interfaces it answers) */
        int srv = vb_typeof_iid(o, "{2E9196BF-13BA-4DD4-91CA-6C571F281495}") ? 1 : 0;
        if (!vb_typeof_iid(o, "{ED8C108D-4349-11D2-91A4-00C04F7969E8}")) return 0;
        if (!strcmp(iface, "ixmlhttprequest")) return -1;
        if (!strncmp(iface, "iserverxmlhttprequest", 21) || !strncmp(iface, "serverxmlhttp", 13)) return srv ? -1 : 0;
        return srv ? 0 : -1;
    }
    if (vb_xmlhttp_obj(o)) {                    /* (xmlhttp.c) */
        int server = !strcmp(c->name, "IServerXMLHTTPRequest");
        if (!strcmp(iface, "ixmlhttprequest")) return -1;
        if (!strncmp(iface, "iserverxmlhttprequest", 21) || !strncmp(iface, "serverxmlhttp", 13)) return server ? -1 : 0;
        if (!strncmp(iface, "xmlhttp", 7)) return server ? 0 : -1;
        return 0;
    }
    if (c == &vb_cls_xml_nodelist || c == &vb_cls_xml_selection)
        return !strcmp(iface, "ixmldomnodelist") || (c == &vb_cls_xml_selection && !strcmp(iface, "ixmldomselection")) ? -1 : 0;
    if (c == &vb_cls_xml_nodemap) return !strcmp(iface, "ixmldomnamednodemap") ? -1 : 0;
    if (c == &vb_cls_xml_parseerror) return !strcmp(iface, "ixmldomparseerror") || !strcmp(iface, "ixmldomparseerror2") ? -1 : 0;
    if (c == &vb_cls_xml_impl) return !strcmp(iface, "ixmldomimplementation") ? -1 : 0;
    {
        extern const vb_class vb_cls_xml_template, vb_cls_xml_template60, vb_cls_xml_processor, vb_cls_xml_schemacache, vb_cls_xml_schemacache60;
        if (c == &vb_cls_xml_template || c == &vb_cls_xml_template60) return !strcmp(iface, "ixsltemplate") || !strncmp(iface, "xsltemplate", 11) ? -1 : 0;
        if (c == &vb_cls_xml_processor) return !strcmp(iface, "ixslprocessor") ? -1 : 0;
        if (c == &vb_cls_xml_schemacache || c == &vb_cls_xml_schemacache60)
            return !strcmp(iface, "ixmldomschemacollection") || (c == &vb_cls_xml_schemacache60 && !strcmp(iface, "ixmldomschemacollection2")) || !strncmp(iface, "xmlschemacache", 14) ? -1 : 0;
    }
    if (!is_node_class(c)) return 0;
    int t = ((xn *)o)->type;
    if (!strcmp(iface, "ixmldomnode")) return -1;
    if (!strcmp(iface, "ixmldomdocumenttype")) return t == XN_DOCTYPE ? -1 : 0;
    if (!strcmp(iface, "ixmldomdocument3"))     /* (msxml6.dll's documents only: msxml3.dll's do not answer it) */
        return t == XN_DOCUMENT && (c == &vb_cls_xml_document60 || c == &vb_cls_xml_ftdocument60) ? -1 : 0;
    if (!strncmp(iface, "ixmldomdocument", 15) && strcmp(iface, "ixmldomdocumentfragment")) return t == XN_DOCUMENT ? -1 : 0;
    if (strncmp(iface, "ixml", 4) && strstr(iface, "domdocument")) {   /* a coclass: DOMDocument, DOMDocument30, FreeThreaded ... */
        if (t != XN_DOCUMENT) return 0;
        return strstr(iface, "40") ? (c == &vb_cls_xml_document40 ? -1 : 0) : strstr(iface, "60") ? (c == &vb_cls_xml_document60 || c == &vb_cls_xml_ftdocument60 ? -1 : 0) :
               strstr(iface, "freethreaded") ? (c == &vb_cls_xml_ftdocument || c == &vb_cls_xml_ftdocument60 ? -1 : 0) : -1;
    }
    static const struct { const char *n; int t1, t2, t3; } m[] = {
        { "ixmldomelement", XN_ELEMENT, 0, 0 }, { "ixmldomattribute", XN_ATTRIBUTE, 0, 0 }, { "ixmldomtext", XN_TEXT, XN_CDATA, 0 },
        { "ixmldomcdatasection", XN_CDATA, 0, 0 }, { "ixmldomcharacterdata", XN_TEXT, XN_CDATA, XN_COMMENT },
        { "ixmldomcomment", XN_COMMENT, 0, 0 }, { "ixmldomprocessinginstruction", XN_PI, 0, 0 },
        { "ixmldomdocumentfragment", XN_FRAGMENT, 0, 0 }, { "ixmldomentityreference", XN_ENTITYREF, 0, 0 } };
    for (size_t k = 0; k < sizeof m / sizeof *m; k++)
        if (!strcmp(iface, m[k].n)) return t == m[k].t1 || (m[k].t2 && t == m[k].t2) || (m[k].t3 && t == m[k].t3) ? -1 : 0;
    return 0;
}

/* TypeOf o Is MSXML2.Name (compiler: the interface - a coclass's default one - and its IID): an object of COM
   (Windows' MSXML) is asked for the IID (QueryInterface, as VB6 does: DEV-COM438b typeof3 / typeof6), one of ours
   answers as the object of MSXML it stands for (vb_xml_typeof) */
extern int vb_xml_iid(vbobj o, const char *iid);
vb_bool vb_xml_typeof_iid(vbobj o, const char *iface, const char *iid)
{
    o = vb_oid(o);
    if (!o) { vb_raise(91); return 0; }
    if (vb_is_com(o)) return vb_typeof_iid(o, iid);
    if (vb_xml_iid(o, iid)) return -1;
    return vb_xml_typeof(o, iface);
}

#include "xmlxslt.inc"
#include "xmlval.inc"

/* the interfaces (IIDs) of the runtime's XSLTemplate, IXSLProcessor and IXMLDOMImplementation (TypeOf: QueryInterface
   as Microsoft's objects answer it - msxml6.dll's processor also IMXWriter; DEV-COM438b typeof3 / typeof6) */
int vb_xml_iid_more(vbobj o, const char *iid)
{
    const vb_class *c = o ? o->cls : 0;
    if (!c || !iid) return 0;
    if (c == &vb_cls_xml_template || c == &vb_cls_xml_template60) return !strcasecmp(iid, "{2933BF93-7B36-11D2-B20E-00C04F983E60}");
    if (c == &vb_cls_xml_processor) {
        xproc *p = (xproc *)o;
        if (!strcasecmp(iid, "{2933BF92-7B36-11D2-B20E-00C04F983E60}")) return 1;
        return p->owner && p->owner->ver >= 60 && !strcasecmp(iid, "{4D7FF4BA-1565-4EA8-94E1-6E724A46F98D}");
    }
    if (c == &vb_cls_xml_impl) return !strcasecmp(iid, "{2933BF8F-7B36-11D2-B20E-00C04F983E60}");
    return 0;
}
