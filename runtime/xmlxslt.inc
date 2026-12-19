/* xmlxslt.inc - XSLT of MSXML 3.0 / 6.0 written again for LinBASIC Studio (Phase 33), included by xml.c:
 * transformNode, transformNodeToObject, XSLTemplate / IXSLProcessor, XSLT 1.0 with the extensions of MSXML
 * (msxsl:node-set, msxsl:script through the Script Control, the msxsl: functions of 6.0, addObject) and the old
 * WD-xsl of MSXML 3.0. Its own XPath 1.0 (the numbers, the errors and their marks as MSXML gives them), the
 * output of MSXML (xml / html / text, the line breaks where the stylesheet dropped white space, the META of html).
 * The oracle: VB6 with msxml3.dll and msxml6.dll in the Win7 VM (VB-TESTS/DEV-33 r_xslt, tests/dx/r_xslt).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#include <stdint.h>
#define XSL_NS "http://www.w3.org/1999/XSL/Transform"
#define WDXSL_NS "http://www.w3.org/TR/WD-xsl"
#define MSXSL_NS "urn:schemas-microsoft-com:xslt"
#define XN_WSM 64                                /* the result tree: a mark of white space the stylesheet dropped */

/* ---------------------------------------------------------------- errors of the XSLT of MSXML */
static int xs_ver = 30;                          /* the version of the transform running (30 or 60) */
static void xs_raise(const char *text, int crlf)
{
    sb b = { 0 };
    sb_add(&b, text);
    if (crlf) sb_add(&b, "\r\n");
    vb_raise_srv(E_FAIL_, vb_sfromutf8(xs_ver >= 60 ? "msxml6.dll" : "msxml3.dll"), vb_sfromutf8(sb_str(&b)), 1);
    sb_free(&b);
}

/* ---------------------------------------------------------------- numbers as MSXML writes them */
static void num_text(double d, sb *b)
{
    if (isnan(d)) { sb_add(b, "NaN"); return; }
    if (isinf(d)) { sb_add(b, d < 0 ? "-Infinity" : "Infinity"); return; }
    if (d == 0) { sb_addc(b, '0'); return; }
    char buf[64], dig[40]; int nd = 0, ex = 0, neg = d < 0;
    double a = fabs(d);
    if (a >= 1e17 && a == floor(a)) {            /* a whole number past the digits of a double: 17 digits, cut */
        snprintf(buf, sizeof buf, "%.25e", a);
        for (char *p = buf; *p && *p != 'e'; p++) if (isdigit((unsigned char)*p) && nd < 17) dig[nd++] = *p;
        ex = atoi(strchr(buf, 'e') + 1);
    } else {
        int p;
        for (p = 1; p <= 17; p++) { snprintf(buf, sizeof buf, "%.*e", p - 1, a); if (strtod(buf, 0) == a) break; }
        for (char *q = buf; *q && *q != 'e'; q++) if (isdigit((unsigned char)*q)) dig[nd++] = *q;
        ex = atoi(strchr(buf, 'e') + 1);
    }
    while (nd > 1 && dig[nd - 1] == '0') nd--;
    dig[nd] = 0;
    if (neg) sb_addc(b, '-');
    int pt = ex + 1;                             /* the point after this many digits */
    if (pt <= 0) { sb_add(b, "0."); for (int k = 0; k < -pt; k++) sb_addc(b, '0'); sb_add(b, dig); }
    else if (pt >= nd) { sb_add(b, dig); for (int k = nd; k < pt; k++) sb_addc(b, '0'); }
    else { sb_addn(b, dig, pt); sb_addc(b, '.'); sb_add(b, dig + pt); }
}
static char *num_dup(double d) { sb b = { 0 }; sb_add(&b, ""); num_text(d, &b); return b.p; }
static double xs_str2num(const char *s)          /* XPath number(): white space, '-', digits, '.', no exponent */
{
    while (is_ws((unsigned char)*s)) s++;
    int neg = 0;
    if (*s == '-') { neg = 1; s++; }
    const char *p = s; int any = 0;
    while (isdigit((unsigned char)*p)) { p++; any = 1; }
    if (*p == '.') { p++; while (isdigit((unsigned char)*p)) { p++; any = 1; } }
    if (!any) return NAN;
    const char *e = p;
    while (is_ws((unsigned char)*e)) e++;
    if (*e) return NAN;
    char *t = sdupn(s, (int)(p - s)); double d = strtod(t, 0); free(t);
    return neg ? -d : d;
}

/* ---------------------------------------------------------------- the sort order of text (MSXML: the order of Windows)
 * Levels: the letters (accents and case left out; - and ' left out), then the accents, then the case (lower case
 * first unless upper-first), then the - and '. Symbols and white space before the digits, the digits before the
 * letters, Latin before Greek; ß as ss. */
static unsigned fold_letter(unsigned c, int *accent, int *upper)
{
    static const struct { unsigned c, base; unsigned char acc, up; } t[] = {
        { 0xC0, 'a', 1, 1 }, { 0xC1, 'a', 2, 1 }, { 0xC2, 'a', 3, 1 }, { 0xC3, 'a', 4, 1 }, { 0xC4, 'a', 5, 1 }, { 0xC5, 'a', 6, 1 },
        { 0xC7, 'c', 7, 1 }, { 0xC8, 'e', 1, 1 }, { 0xC9, 'e', 2, 1 }, { 0xCA, 'e', 3, 1 }, { 0xCB, 'e', 5, 1 }, { 0xCC, 'i', 1, 1 },
        { 0xCD, 'i', 2, 1 }, { 0xCE, 'i', 3, 1 }, { 0xCF, 'i', 5, 1 }, { 0xD1, 'n', 4, 1 }, { 0xD2, 'o', 1, 1 }, { 0xD3, 'o', 2, 1 },
        { 0xD4, 'o', 3, 1 }, { 0xD5, 'o', 4, 1 }, { 0xD6, 'o', 5, 1 }, { 0xD9, 'u', 1, 1 }, { 0xDA, 'u', 2, 1 }, { 0xDB, 'u', 3, 1 },
        { 0xDC, 'u', 5, 1 }, { 0xDD, 'y', 2, 1 },
        { 0xE0, 'a', 1, 0 }, { 0xE1, 'a', 2, 0 }, { 0xE2, 'a', 3, 0 }, { 0xE3, 'a', 4, 0 }, { 0xE4, 'a', 5, 0 }, { 0xE5, 'a', 6, 0 },
        { 0xE7, 'c', 7, 0 }, { 0xE8, 'e', 1, 0 }, { 0xE9, 'e', 2, 0 }, { 0xEA, 'e', 3, 0 }, { 0xEB, 'e', 5, 0 }, { 0xEC, 'i', 1, 0 },
        { 0xED, 'i', 2, 0 }, { 0xEE, 'i', 3, 0 }, { 0xEF, 'i', 5, 0 }, { 0xF1, 'n', 4, 0 }, { 0xF2, 'o', 1, 0 }, { 0xF3, 'o', 2, 0 },
        { 0xF4, 'o', 3, 0 }, { 0xF5, 'o', 4, 0 }, { 0xF6, 'o', 5, 0 }, { 0xF9, 'u', 1, 0 }, { 0xFA, 'u', 2, 0 }, { 0xFB, 'u', 3, 0 },
        { 0xFC, 'u', 5, 0 }, { 0xFD, 'y', 2, 0 }, { 0xFF, 'y', 5, 0 },
        /* Greek with tonos / dialytika */
        { 0x386, 0x3B1, 2, 1 }, { 0x388, 0x3B5, 2, 1 }, { 0x389, 0x3B7, 2, 1 }, { 0x38A, 0x3B9, 2, 1 }, { 0x38C, 0x3BF, 2, 1 },
        { 0x38E, 0x3C5, 2, 1 }, { 0x38F, 0x3C9, 2, 1 }, { 0x3AA, 0x3B9, 5, 1 }, { 0x3AB, 0x3C5, 5, 1 },
        { 0x3AC, 0x3B1, 2, 0 }, { 0x3AD, 0x3B5, 2, 0 }, { 0x3AE, 0x3B7, 2, 0 }, { 0x3AF, 0x3B9, 2, 0 }, { 0x3CC, 0x3BF, 2, 0 },
        { 0x3CD, 0x3C5, 2, 0 }, { 0x3CE, 0x3C9, 2, 0 }, { 0x3CA, 0x3B9, 5, 0 }, { 0x3CB, 0x3C5, 5, 0 }, { 0x390, 0x3B9, 8, 0 },
        { 0x3B0, 0x3C5, 8, 0 } };
    *accent = 0; *upper = 0;
    if (c >= 'A' && c <= 'Z') { *upper = 1; return c + 32; }
    if (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) { *upper = 1; return c + 32; }
    if (c == 0x3C2) { *upper = 2; return 0x3C3; }    /* final sigma: between σ and Σ */
    for (size_t k = 0; k < sizeof t / sizeof *t; k++) if (t[k].c == c) { *accent = t[k].acc; *upper = t[k].up; return t[k].base; }
    return c;
}
static unsigned prim_weight(unsigned c)          /* the place of a folded character */
{
    if (c == ' ') return 0x100;
    if (c < 0x30 || (c >= 0x3A && c <= 0x40) || (c >= 0x5B && c <= 0x60) || (c >= 0x7B && c <= 0x7F) || (c >= 0xA0 && c <= 0xBF)) return 0x200 + c;
    if (c >= '0' && c <= '9') return 0x1000 + c;
    if (c >= 'a' && c <= 'z') return 0x2000 + c;
    if (c >= 0x3B1 && c <= 0x3C9) return 0x3000 + c;
    return 0x10000 + c;
}
typedef struct { unsigned *p; int n; unsigned *acc; unsigned *cs; int hy; } ckey;
static void ckey_make(const char *s, int upperfirst, ckey *k)
{
    int len = (int)strlen(s) * 2 + 2;
    k->p = malloc(sizeof(unsigned) * (size_t)len); k->acc = malloc(sizeof(unsigned) * (size_t)len); k->cs = malloc(sizeof(unsigned) * (size_t)len);
    k->n = 0; k->hy = 0;
    for (int i = 0; s[i];) {
        unsigned c = u8next(s, &i);
        if (c == '-' || c == '\'') { k->hy++; continue; }
        if (c == 0xDF) {                         /* ß: ss */
            for (int j = 0; j < 2; j++) { k->p[k->n] = prim_weight('s'); k->acc[k->n] = 0; k->cs[k->n] = upperfirst ? 2 : 0; k->n++; }
            continue;
        }
        int a, up; unsigned f = fold_letter(c, &a, &up);
        k->p[k->n] = prim_weight(f); k->acc[k->n] = (unsigned)a;
        k->cs[k->n] = up == 2 ? 1 : upperfirst ? (up ? 0 : 2) : (unsigned)(up ? 2 : 0);
        k->n++;
    }
}
static void ckey_free(ckey *k) { free(k->p); free(k->acc); free(k->cs); }
static int ckey_cmp(ckey *a, ckey *b)
{
    int n = a->n < b->n ? a->n : b->n;
    for (int i = 0; i < n; i++) if (a->p[i] != b->p[i]) return a->p[i] < b->p[i] ? -1 : 1;
    if (a->n != b->n) return a->n < b->n ? -1 : 1;
    for (int i = 0; i < n; i++) if (a->acc[i] != b->acc[i]) return a->acc[i] < b->acc[i] ? -1 : 1;
    for (int i = 0; i < n; i++) if (a->cs[i] != b->cs[i]) return a->cs[i] < b->cs[i] ? -1 : 1;
    if (a->hy != b->hy) return a->hy < b->hy ? -1 : 1;
    return 0;
}
static int text_collate(const char *x, const char *y, int upperfirst)
{
    ckey a, b; ckey_make(x, upperfirst, &a); ckey_make(y, upperfirst, &b);
    int r = ckey_cmp(&a, &b);
    ckey_free(&a); ckey_free(&b);
    return r;
}

/* ---------------------------------------------------------------- the values of XPath in XSLT */
enum { TV_SET, TV_STR, TV_NUM, TV_BOOL, TV_RTF, TV_OBJ };
typedef struct { int t; nset s; char *str; double num; xn *rtf; vbobj obj; } tval;
static tval tv_num(double d) { tval v; memset(&v, 0, sizeof v); v.t = TV_NUM; v.num = d; return v; }
static tval tv_bool(int b) { tval v; memset(&v, 0, sizeof v); v.t = TV_BOOL; v.num = b ? 1 : 0; return v; }
static tval tv_str(char *s) { tval v; memset(&v, 0, sizeof v); v.t = TV_STR; v.str = s; return v; }
static tval tv_set(void) { tval v; memset(&v, 0, sizeof v); v.t = TV_SET; return v; }
static void tv_free(tval *v) { free(v->s.v); free(v->str); v->s.v = 0; v->str = 0; if (v->obj) vb_orelease(v->obj); v->obj = 0; }
static tval tv_copy(tval *v)
{
    tval r = *v;
    if (v->s.n) { r.s.v = malloc(sizeof(xn *) * (size_t)v->s.n); memcpy(r.s.v, v->s.v, sizeof(xn *) * (size_t)v->s.n); r.s.c = v->s.n; }
    else { r.s.v = 0; r.s.c = 0; }
    r.str = v->str ? sdup(v->str) : 0;
    if (r.obj) vb_oaddref(r.obj);
    return r;
}
static char *sv_node(xn *n)                      /* the string value of a node (XPath) */
{
    switch (n->type) {
    case XN_ELEMENT: case XN_DOCUMENT: case XN_FRAGMENT: case XN_ENTITYREF: {
        sb b = { 0 }; sb_add(&b, "");
        for (int k = 0; k < n->nk; k++) {
            xn *c = n->kids[k];
            if (c->wsbefore && n->type != XN_DOCUMENT) sb_addc(&b, ' ');   /* (white space the DOM dropped: one space, as MSXML) */
            if (c->type == XN_TEXT || c->type == XN_CDATA) sb_add(&b, c->value);
            else if (c->type == XN_ELEMENT || c->type == XN_ENTITYREF) { char *t = sv_node(c); sb_add(&b, t); free(t); }
        }
        if (n->wsend && n->type != XN_DOCUMENT) sb_addc(&b, ' ');
        return b.p;
    }
    default: return sdup(n->value ? n->value : "");
    }
}
static char *tv_tostr(tval *v)
{
    switch (v->t) {
    case TV_SET: return v->s.n ? sv_node(v->s.v[0]) : sdup("");
    case TV_RTF: return sv_node(v->rtf);
    case TV_STR: return sdup(v->str ? v->str : "");
    case TV_BOOL: return sdup(v->num ? "true" : "false");
    case TV_OBJ: return sdup("");
    default: return num_dup(v->num);
    }
}
static double tv_tonum(tval *v)
{
    if (v->t == TV_NUM || v->t == TV_BOOL) return v->num;
    char *s = tv_tostr(v); double d = xs_str2num(s); free(s); return d;
}
static int tv_tobool(tval *v)
{
    switch (v->t) {
    case TV_SET: return v->s.n > 0;
    case TV_RTF: return 1;
    case TV_STR: return v->str && *v->str;
    case TV_OBJ: return v->obj != 0;
    default: return v->num != 0 && !isnan(v->num);
    }
}

/* document order (the documents of a transform: in the order they were met) */
static int xs_docrank(xn *d);
static xn *xs_up(xn *n) { return n->type == XN_ATTRIBUTE ? n->owner : n->parent; }
static int node_cmp(xn *a, xn *b)
{
    if (a == b) return 0;
    xn *pa[512], *pb[512]; int na = 0, nb = 0;
    for (xn *p = a; p && na < 512; p = xs_up(p)) pa[na++] = p;
    for (xn *p = b; p && nb < 512; p = xs_up(p)) pb[nb++] = p;
    if (pa[na - 1] != pb[nb - 1]) {
        int ra = xs_docrank(pa[na - 1]), rb = xs_docrank(pb[nb - 1]);
        if (ra != rb) return ra < rb ? -1 : 1;
        return pa[na - 1] < pb[nb - 1] ? -1 : 1;
    }
    int i = na - 1, j = nb - 1;
    while (i >= 0 && j >= 0 && pa[i] == pb[j]) { i--; j--; }
    if (i < 0) return -1;                        /* a is an ancestor of b */
    if (j < 0) return 1;
    xn *x = pa[i], *y = pb[j], *par = pa[i + 1];
    if (x->type == XN_ATTRIBUTE && y->type != XN_ATTRIBUTE) return -1;
    if (y->type == XN_ATTRIBUTE && x->type != XN_ATTRIBUTE) return 1;
    if (x->type == XN_ATTRIBUTE) {
        for (int k = 0; k < par->na; k++) { if (par->attrs[k] == x) return -1; if (par->attrs[k] == y) return 1; }
        return 0;
    }
    return kid_index(par, x) < kid_index(par, y) ? -1 : 1;
}
static void set_add(nset *s, xn *x) { if (s->n == s->c) { s->c = s->c * 2 + 8; s->v = realloc(s->v, sizeof(xn *) * (size_t)s->c); } s->v[s->n++] = x; }
static int set_has(nset *s, xn *x) { for (int k = 0; k < s->n; k++) if (s->v[k] == x) return 1; return 0; }
static void msort_nodes(xn **v, xn **t, int n)
{
    if (n < 2) return;
    int h = n / 2;
    msort_nodes(v, t, h); msort_nodes(v + h, t, n - h);
    int i = 0, j = h, k = 0;
    while (i < h && j < n) t[k++] = node_cmp(v[i], v[j]) <= 0 ? v[i++] : v[j++];
    while (i < h) t[k++] = v[i++];
    while (j < n) t[k++] = v[j++];
    memcpy(v, t, sizeof(xn *) * (size_t)n);
}
static void set_sort(nset *s)                    /* document order, without the same node twice */
{
    if (s->n < 2) return;
    xn **t = malloc(sizeof(xn *) * (size_t)s->n);
    msort_nodes(s->v, t, s->n);
    free(t);
    int o = 1;
    for (int k = 1; k < s->n; k++) if (s->v[k] != s->v[o - 1]) s->v[o++] = s->v[k];
    s->n = o;
}

/* ---------------------------------------------------------------- the expressions: tokens */
enum { K_EOF, K_NUM, K_STR, K_NAME, K_VAR, K_FUNC, K_NODETYPE, K_AXIS, K_OPNAME,
       K_LP, K_RP, K_LB, K_RB, K_DOT, K_DDOT, K_AT, K_COMMA, K_DCOLON, K_SLASH, K_DSLASH, K_BAR, K_PLUS, K_MINUS,
       K_EQ, K_NE, K_LT, K_LE, K_GT, K_GE, K_STAR, K_BAD, K_BADSTR };
typedef struct { int k; int b, e; char *s; double num; } xtok;
typedef struct xsheet xsheet;
typedef struct xsnode xsnode;                    /* (an element of the stylesheet: its namespaces) */
typedef struct {
    const char *q; int n;                        /* the text */
    xtok *t; int nt, at;                          /* the tokens, the one at */
    int err; char *emsg; int eb, ee, nomark, crlf;
    xn *scope;                                   /* the element of the stylesheet it is in: its namespaces */
    xsheet *S;
    int avt;                                     /* (in an attribute value template: the marks show the whole value) */
} xp;
static void xp_err(xp *P, const char *msg, int b, int e)
{
    if (P->err) return;
    P->err = 1; P->emsg = sdup(msg); P->eb = b; P->ee = e;
}
static void xp_err_nomark(xp *P, const char *msg)
{
    if (P->err) return;
    P->err = 1; P->emsg = sdup(msg); P->nomark = 1; P->crlf = 1;
}
static int tok_prev_operand(xp *P)               /* is the token before one that ends an operand (for * and names) */
{
    if (P->nt == 0) return 0;
    int k = P->t[P->nt - 1].k;
    return !(k == K_AT || k == K_DCOLON || k == K_LP || k == K_LB || k == K_COMMA || k == K_SLASH || k == K_DSLASH || k == K_BAR ||
             k == K_PLUS || k == K_MINUS || k == K_EQ || k == K_NE || k == K_LT || k == K_LE || k == K_GT || k == K_GE ||
             k == K_OPNAME);
}
static void tok_add(xp *P, int k, int b, int e, char *s, double num)
{
    P->t = realloc(P->t, sizeof(xtok) * (size_t)(P->nt + 1));
    xtok *t = &P->t[P->nt++];
    t->k = k; t->b = b; t->e = e; t->s = s; t->num = num;
}
static int xs_ncname_at(const char *q, int i, int n)   /* the end of an NCName at i (i: none) */
{
    if (i >= n) return i;
    int j = i;
    unsigned c = u8next(q, &j);
    if (!name_start(c) || c == ':') return i;
    int e = j;
    while (e < n) { j = e; c = u8next(q, &j); if (!name_char(c) || c == ':') break; e = j; }
    return e;
}
static void xp_tokens(xp *P)
{
    const char *q = P->q; int n = P->n, i = 0;
    for (;;) {
        while (i < n && is_ws((unsigned char)q[i])) i++;
        if (i >= n) { tok_add(P, K_EOF, n, n, 0, 0); return; }
        int b = i; char c = q[i];
        if (c == '(') { tok_add(P, K_LP, b, ++i, 0, 0); continue; }
        if (c == ')') { tok_add(P, K_RP, b, ++i, 0, 0); continue; }
        if (c == '[') { tok_add(P, K_LB, b, ++i, 0, 0); continue; }
        if (c == ']') { tok_add(P, K_RB, b, ++i, 0, 0); continue; }
        if (c == '@') { tok_add(P, K_AT, b, ++i, 0, 0); continue; }
        if (c == ',') { tok_add(P, K_COMMA, b, ++i, 0, 0); continue; }
        if (c == '|') { tok_add(P, K_BAR, b, ++i, 0, 0); continue; }
        if (c == '+') { tok_add(P, K_PLUS, b, ++i, 0, 0); continue; }
        if (c == '-') { tok_add(P, K_MINUS, b, ++i, 0, 0); continue; }
        if (c == '=') { tok_add(P, K_EQ, b, ++i, 0, 0); continue; }
        if (c == '!' && i + 1 < n && q[i + 1] == '=') { i += 2; tok_add(P, K_NE, b, i, 0, 0); continue; }
        if (c == '<') { if (i + 1 < n && q[i + 1] == '=') { i += 2; tok_add(P, K_LE, b, i, 0, 0); } else tok_add(P, K_LT, b, ++i, 0, 0); continue; }
        if (c == '>') { if (i + 1 < n && q[i + 1] == '=') { i += 2; tok_add(P, K_GE, b, i, 0, 0); } else tok_add(P, K_GT, b, ++i, 0, 0); continue; }
        if (c == '/') { if (i + 1 < n && q[i + 1] == '/') { i += 2; tok_add(P, K_DSLASH, b, i, 0, 0); } else tok_add(P, K_SLASH, b, ++i, 0, 0); continue; }
        if (c == ':' && i + 1 < n && q[i + 1] == ':') { i += 2; tok_add(P, K_DCOLON, b, i, 0, 0); continue; }
        if (c == '*') {
            i++;
            if (tok_prev_operand(P)) tok_add(P, K_OPNAME, b, i, sdup("*"), 0);
            else tok_add(P, K_STAR, b, i, 0, 0);
            continue;
        }
        if (c == '\'' || c == '"') {
            int e = i + 1;
            while (e < n && q[e] != c) e++;
            if (e >= n) { tok_add(P, K_BADSTR, b, n, 0, 0); i = n; continue; }
            tok_add(P, K_STR, b, e + 1, sdupn(q + i + 1, e - i - 1), 0);
            i = e + 1;
            continue;
        }
        if (isdigit((unsigned char)c) || (c == '.' && i + 1 < n && isdigit((unsigned char)q[i + 1]))) {
            int e = i;
            while (e < n && isdigit((unsigned char)q[e])) e++;
            if (e < n && q[e] == '.') { e++; while (e < n && isdigit((unsigned char)q[e])) e++; }
            char *t = sdupn(q + i, e - i); double d = strtod(t, 0); free(t);
            if (xs_ver < 60 && e < n && (q[e] == 'e' || q[e] == 'E')) {   /* (msxml3: an exponent read, then left out) */
                int f = e + 1;
                if (f < n && (q[f] == '+' || q[f] == '-')) f++;
                if (f < n && isdigit((unsigned char)q[f])) { while (f < n && isdigit((unsigned char)q[f])) f++; e = f; }
            }
            tok_add(P, K_NUM, b, e, 0, d);
            i = e;
            continue;
        }
        if (c == '.') { if (i + 1 < n && q[i + 1] == '.') { i += 2; tok_add(P, K_DDOT, b, i, 0, 0); } else tok_add(P, K_DOT, b, ++i, 0, 0); continue; }
        if (c == '$') {
            int e = xs_ncname_at(q, i + 1, n);
            if (e > i + 1 && e < n && q[e] == ':' && e + 1 < n && q[e + 1] != ':') { int e2 = xs_ncname_at(q, e + 1, n); if (e2 > e + 1) e = e2; }
            tok_add(P, e > i + 1 ? K_VAR : K_BAD, b, e > i + 1 ? e : i + 1, sdupn(q + i + 1, e - i - 1), 0);
            i = e > i + 1 ? e : i + 1;
            continue;
        }
        int e = xs_ncname_at(q, i, n);
        if (e > i) {
            /* an operator name after an operand */
            if (tok_prev_operand(P)) {
                int len = e - i;
                if ((len == 3 && (!memcmp(q + i, "and", 3) || !memcmp(q + i, "div", 3) || !memcmp(q + i, "mod", 3))) || (len == 2 && !memcmp(q + i, "or", 2))) {
                    tok_add(P, K_OPNAME, b, e, sdupn(q + i, len), 0); i = e; continue;
                }
            }
            int qe = e;                          /* prefix:local, prefix:* */
            if (e < n && q[e] == ':' && !(e + 1 < n && q[e + 1] == ':')) {
                if (e + 1 < n && q[e + 1] == '*') qe = e + 2;
                else { int e2 = xs_ncname_at(q, e + 1, n); if (e2 > e + 1) qe = e2; }
            }
            char *nm = sdupn(q + i, qe - i);
            int j = qe; while (j < n && is_ws((unsigned char)q[j])) j++;
            if (qe == e && j + 1 < n && q[j] == ':' && q[j + 1] == ':') { tok_add(P, K_AXIS, b, qe, nm, 0); i = qe; continue; }
            if (j < n && q[j] == '(') {
                if (!strcmp(nm, "node") || !strcmp(nm, "text") || !strcmp(nm, "comment") || !strcmp(nm, "processing-instruction"))
                    tok_add(P, K_NODETYPE, b, qe, nm, 0);
                else tok_add(P, K_FUNC, b, qe, nm, 0);
                i = qe;
                continue;
            }
            tok_add(P, K_NAME, b, qe, nm, 0);
            i = qe;
            continue;
        }
        { int e2 = i; u8next(q, &e2); tok_add(P, K_BAD, b, e2, 0, 0); i = e2; }
    }
}
static void xp_free_tokens(xp *P) { for (int k = 0; k < P->nt; k++) free(P->t[k].s); free(P->t); P->t = 0; P->nt = 0; }

/* ---------------------------------------------------------------- the expressions: the tree */
enum { Y_OR = 1, Y_AND, Y_EQ, Y_NE, Y_LT, Y_GT, Y_LE, Y_GE, Y_ADD, Y_SUB, Y_MUL, Y_DIV, Y_MOD, Y_NEG, Y_UNION,
       Y_ROOT, Y_CTX, Y_STEP, Y_PATH, Y_FILTER, Y_LIT, Y_NUM, Y_VAR, Y_FUNC };
enum { ST_ANY, ST_SET, ST_STR, ST_NUM, ST_BOOL };
enum { YT_NAME, YT_ANY, YT_NSANY, YT_NODE, YT_TEXT, YT_COMMENT, YT_PI };
typedef struct ye ye;
struct ye {
    int op;
    ye *a, *b; ye **args; int nargs;
    char *s; double num;                         /* a literal, the name of a function or a variable */
    char *uri, *local;                           /* a name test, a variable, a function: its namespace and name */
    int axis, test;
    ye **preds; int npreds;
    int qb, qe;                                  /* where (bytes of the text) */
    int fid, stype;                              /* the function (see xfuncs), the static type */
};
static void ye_free(ye *e)
{
    if (!e) return;
    ye_free(e->a); ye_free(e->b);
    for (int k = 0; k < e->nargs; k++) ye_free(e->args[k]);
    for (int k = 0; k < e->npreds; k++) ye_free(e->preds[k]);
    free(e->args); free(e->preds); free(e->s); free(e->uri); free(e->local); free(e);
}
static ye *ye_new(int op, int qb) { ye *e = calloc(1, sizeof(ye)); e->op = op; e->qb = qb; return e; }

/* the functions: name, namespace (0 XPath / XSLT, 1 msxsl), arguments, node-set arguments, static type, where */
enum { F_LAST = 1, F_POSITION, F_COUNT, F_ID, F_LOCALNAME, F_NSURI, F_NAME, F_STRING, F_CONCAT, F_STARTS, F_CONTAINS,
       F_SBEFORE, F_SAFTER, F_SUBSTRING, F_SLEN, F_NORMALIZE, F_TRANSLATE, F_BOOLEAN, F_NOT, F_TRUE, F_FALSE, F_LANG,
       F_NUMBER, F_SUM, F_FLOOR, F_CEILING, F_ROUND,
       F_DOCUMENT, F_KEY, F_FORMATNUMBER, F_CURRENT, F_UNPARSED, F_GENID, F_SYSPROP, F_ELEMAVAIL, F_FUNCAVAIL,
       F_MS_NODESET, F_MS_FORMATDATE, F_MS_FORMATTIME, F_MS_LOCALNAME, F_MS_NSURI, F_MS_NUMBER, F_MS_STRCMP, F_MS_UTC,
       F_EXT };
static const struct xfunc { const char *name; int ms, fid, min, max, setargs, st, ver; } xfuncs[] = {
    { "last", 0, F_LAST, 0, 0, 0, ST_NUM, 0 }, { "position", 0, F_POSITION, 0, 0, 0, ST_NUM, 0 },
    { "count", 0, F_COUNT, 1, 1, 1, ST_NUM, 0 }, { "id", 0, F_ID, 1, 1, 0, ST_SET, 0 },
    { "local-name", 0, F_LOCALNAME, 0, 1, 1, ST_STR, 0 }, { "namespace-uri", 0, F_NSURI, 0, 1, 1, ST_STR, 0 },
    { "name", 0, F_NAME, 0, 1, 1, ST_STR, 0 }, { "string", 0, F_STRING, 0, 1, 0, ST_STR, 0 },
    { "concat", 0, F_CONCAT, 2, -1, 0, ST_STR, 0 }, { "starts-with", 0, F_STARTS, 2, 2, 0, ST_BOOL, 0 },
    { "contains", 0, F_CONTAINS, 2, 2, 0, ST_BOOL, 0 }, { "substring-before", 0, F_SBEFORE, 2, 2, 0, ST_STR, 0 },
    { "substring-after", 0, F_SAFTER, 2, 2, 0, ST_STR, 0 }, { "substring", 0, F_SUBSTRING, 2, 3, 0, ST_STR, 0 },
    { "string-length", 0, F_SLEN, 0, 1, 0, ST_NUM, 0 }, { "normalize-space", 0, F_NORMALIZE, 0, 1, 0, ST_STR, 0 },
    { "translate", 0, F_TRANSLATE, 3, 3, 0, ST_STR, 0 }, { "boolean", 0, F_BOOLEAN, 1, 1, 0, ST_BOOL, 0 },
    { "not", 0, F_NOT, 1, 1, 0, ST_BOOL, 0 }, { "true", 0, F_TRUE, 0, 0, 0, ST_BOOL, 0 }, { "false", 0, F_FALSE, 0, 0, 0, ST_BOOL, 0 },
    { "lang", 0, F_LANG, 1, 1, 0, ST_BOOL, 0 }, { "number", 0, F_NUMBER, 0, 1, 0, ST_NUM, 0 },
    { "sum", 0, F_SUM, 1, 1, 1, ST_NUM, 0 }, { "floor", 0, F_FLOOR, 1, 1, 0, ST_NUM, 0 },
    { "ceiling", 0, F_CEILING, 1, 1, 0, ST_NUM, 0 }, { "round", 0, F_ROUND, 1, 1, 0, ST_NUM, 0 },
    { "document", 0, F_DOCUMENT, 1, 2, 0, ST_SET, 0 }, { "key", 0, F_KEY, 2, 2, 0, ST_SET, 0 },
    { "format-number", 0, F_FORMATNUMBER, 2, 3, 0, ST_STR, 0 }, { "current", 0, F_CURRENT, 0, 0, 0, ST_SET, 0 },
    { "unparsed-entity-uri", 0, F_UNPARSED, 1, 1, 0, ST_STR, 0 }, { "generate-id", 0, F_GENID, 0, 1, 1, ST_STR, 0 },
    { "system-property", 0, F_SYSPROP, 1, 1, 0, ST_ANY, 0 }, { "element-available", 0, F_ELEMAVAIL, 1, 1, 0, ST_BOOL, 0 },
    { "function-available", 0, F_FUNCAVAIL, 1, 1, 0, ST_BOOL, 0 },
    { "node-set", 1, F_MS_NODESET, 1, 1, 0, ST_SET, 0 }, { "format-date", 1, F_MS_FORMATDATE, 1, 3, 0, ST_STR, 60 },
    { "format-time", 1, F_MS_FORMATTIME, 1, 3, 0, ST_STR, 60 }, { "local-name", 1, F_MS_LOCALNAME, 1, 1, 0, ST_STR, 60 },
    { "namespace-uri", 1, F_MS_NSURI, 1, 1, 0, ST_STR, 60 }, { "number", 1, F_MS_NUMBER, 1, 1, 0, ST_NUM, 60 },
    { "string-compare", 1, F_MS_STRCMP, 2, 4, 0, ST_NUM, 60 }, { "utc", 1, F_MS_UTC, 1, 1, 0, ST_STR, 60 } };
static const struct xfunc *xfunc_find(int ms, const char *local)
{
    for (size_t k = 0; k < sizeof xfuncs / sizeof *xfuncs; k++)
        if (xfuncs[k].ms == ms && !strcmp(xfuncs[k].name, local) && xs_ver >= xfuncs[k].ver) return &xfuncs[k];
    return 0;
}

/* a prefix of the stylesheet: its namespace (0: not declared) */
static const char *scope_ns(xn *el, const char *pfx)
{
    if (!strcmp(pfx, "xml")) return XML_NS;
    char decl[300];
    if (*pfx) snprintf(decl, sizeof decl, "xmlns:%s", pfx); else snprintf(decl, sizeof decl, "xmlns");
    for (xn *p = el; p; p = p->parent) {
        if (p->type != XN_ELEMENT) continue;
        int k = attr_find(p, decl);
        if (k >= 0) return p->attrs[k]->value;
    }
    return *pfx ? 0 : "";
}
static int xs_is_ext_ns(xsheet *S, const char *uri);   /* (a namespace of functions: msxsl:script, addObject) */

/* ---- the parser */
static xtok *pk(xp *P) { return &P->t[P->at]; }
static const char *tok_name(xp *P, xtok *t)
{
    static char b[64];
    switch (t->k) {
    case K_EOF: return xs_ver >= 60 ? "EOF" : "eof";
    case K_NAME: case K_FUNC: case K_NODETYPE: case K_AXIS: return "NAME";
    case K_NUM: return "NUMBER";
    case K_STR: return "STRING";
    case K_VAR: return "$";
    default: snprintf(b, sizeof b, "%.*s", t->e - t->b > 20 ? 20 : t->e - t->b, P->q + t->b); return b;
    }
}
static void expect(xp *P, int k, const char *what)
{
    if (P->err) return;
    xtok *t = pk(P);
    if (t->k == k) { P->at++; return; }
    char m[200]; snprintf(m, sizeof m, "Expected token '%s' found '%s'.", what, tok_name(P, t));
    xp_err(P, m, t->b, t->e);
}
static ye *p_expr(xp *P);
static int can_start_operand(xp *P)
{
    int k = pk(P)->k;
    return k == K_NUM || k == K_STR || k == K_NAME || k == K_VAR || k == K_FUNC || k == K_NODETYPE || k == K_AXIS || k == K_LP ||
           k == K_DOT || k == K_DDOT || k == K_AT || k == K_SLASH || k == K_DSLASH || k == K_STAR || k == K_MINUS || k == K_BADSTR;
}
static void bad_operand(xp *P, const char *msg)
{
    xtok *t = pk(P);
    if (t->k == K_BADSTR) { xp_err(P, "A string literal was not closed.", t->b, t->e); return; }
    xp_err(P, msg, t->b, t->e);
}
static int resolve_name(xp *P, const char *qn, char **uri, char **local, int forname)
{
    const char *c = strchr(qn, ':');
    if (!c) { *uri = sdup(""); *local = sdup(qn); return 1; }   /* (no prefix: no namespace, not the default one) */
    char *pf = sdupn(qn, (int)(c - qn));
    const char *u = scope_ns(P->scope, pf);
    if (!u) {
        char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", pf);
        free(pf);
        if (forname) xp_err_nomark(P, m);
        return 0;
    }
    free(pf);
    *uri = sdup(u); *local = sdup(c + 1);
    return 1;
}
static int axis_of(const char *n)
{
    static const struct { const char *n; int a; } axes[] = {
        { "child", AX_CHILD }, { "descendant", AX_DESC }, { "descendant-or-self", AX_DESCSELF }, { "self", AX_SELF },
        { "parent", AX_PARENT }, { "attribute", AX_ATTR }, { "ancestor", AX_ANC }, { "ancestor-or-self", AX_ANCSELF },
        { "following-sibling", AX_FSIB }, { "preceding-sibling", AX_PSIB }, { "following", AX_FOLLOW }, { "preceding", AX_PREC },
        { "namespace", 100 } };
    for (size_t k = 0; k < sizeof axes / sizeof *axes; k++) if (!strcmp(axes[k].n, n)) return axes[k].a;
    return -1;
}
static ye *p_step(xp *P)
{
    xtok *t = pk(P);
    int qb = t->b;
    if (t->k == K_DOT) { P->at++; ye *s = ye_new(Y_STEP, qb); s->axis = AX_SELF; s->test = YT_NODE; s->qe = t->e; return s; }
    if (t->k == K_DDOT) { P->at++; ye *s = ye_new(Y_STEP, qb); s->axis = AX_PARENT; s->test = YT_NODE; s->qe = t->e; return s; }
    ye *s = ye_new(Y_STEP, qb);
    s->axis = AX_CHILD;
    if (t->k == K_AT) { P->at++; s->axis = AX_ATTR; t = pk(P); }
    else if (t->k == K_AXIS) {
        int a = axis_of(t->s);
        if (a < 0) { xp_err(P, "Invalid axes name.", t->b, t->e); return s; }
        s->axis = a;
        P->at++;
        expect(P, K_DCOLON, "::");
        t = pk(P);
        if (t->k == K_AXIS) { xp_err(P, "Invalid axes name.", t->b, t->e); return s; }
    }
    if (P->err) return s;
    if (t->k == K_STAR) { P->at++; s->test = YT_ANY; }
    else if (t->k == K_NAME) {
        P->at++;
        size_t l = strlen(t->s);
        if (l > 2 && !strcmp(t->s + l - 2, ":*")) {
            char *pf = sdupn(t->s, (int)l - 2);
            const char *u = scope_ns(P->scope, pf);
            if (!u) { char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", pf); free(pf); xp_err_nomark(P, m); return s; }
            free(pf);
            s->test = YT_NSANY; s->uri = sdup(u);
        } else {
            s->test = YT_NAME;
            if (!resolve_name(P, t->s, &s->uri, &s->local, 1)) return s;
        }
    } else if (t->k == K_NODETYPE) {
        P->at++;
        s->test = !strcmp(t->s, "node") ? YT_NODE : !strcmp(t->s, "text") ? YT_TEXT : !strcmp(t->s, "comment") ? YT_COMMENT : YT_PI;
        expect(P, K_LP, "(");
        if (s->test == YT_PI && pk(P)->k == K_STR) { s->s = sdup(pk(P)->s); P->at++; }
        expect(P, K_RP, ")");
    } else {
        if (t->k == K_BADSTR) { xp_err(P, "A string literal was not closed.", t->b, t->e); return s; }
        xp_err(P, "NodeTest expected here.", t->b, t->e);
        return s;
    }
    while (!P->err && pk(P)->k == K_LB) {
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return s; }
        ye *p = p_expr(P);
        s->preds = realloc(s->preds, sizeof(ye *) * (size_t)(s->npreds + 1)); s->preds[s->npreds++] = p;
        expect(P, K_RB, "]");
    }
    s->qe = P->at > 0 ? P->t[P->at - 1].e : qb;
    return s;
}
static int at_step(xp *P)
{
    int k = pk(P)->k;
    return k == K_DOT || k == K_DDOT || k == K_AT || k == K_AXIS || k == K_STAR || k == K_NAME || k == K_NODETYPE;
}
static ye *p_relpath(xp *P, ye *left)
{
    ye *cur = left;
    while (!P->err) {
        xtok *t = pk(P);
        if (t->k == K_DSLASH) {
            P->at++;
            ye *ds = ye_new(Y_STEP, t->b); ds->axis = AX_DESCSELF; ds->test = YT_NODE;
            ye *p = ye_new(Y_PATH, cur->qb); p->a = cur; p->b = ds; cur = p;
        } else if (t->k == K_SLASH) P->at++;
        else break;
        if (!at_step(P)) { bad_operand(P, "NodeTest expected here."); break; }
        ye *st = p_step(P);
        ye *p = ye_new(Y_PATH, cur->qb); p->a = cur; p->b = st; p->qe = st->qe; cur = p;
    }
    return cur;
}
static ye *p_call(xp *P)
{
    xtok *t = pk(P);
    ye *f = ye_new(Y_FUNC, t->b);
    f->s = sdup(t->s);
    P->at++;
    int argsb = pk(P)->e;                        /* (after the '(') */
    expect(P, K_LP, "(");
    /* the function */
    const char *c = strchr(f->s, ':');
    const struct xfunc *fn = 0;
    if (!c) fn = xfunc_find(0, f->s);
    else {
        char *uri = 0, *local = 0;
        char *pf = sdupn(f->s, (int)(c - f->s));
        const char *u = scope_ns(P->scope, pf);
        free(pf);
        if (u) {
            uri = sdup(u); local = sdup(c + 1);
            f->uri = uri; f->local = local;
            if (!strcmp(uri, MSXSL_NS)) fn = xfunc_find(1, local);
        }
    }
    int fixed3 = 0;
    if (!P->err && pk(P)->k != K_RP) {
        for (;;) {
            if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); break; }
            ye *a = p_expr(P);
            f->args = realloc(f->args, sizeof(ye *) * (size_t)(f->nargs + 1)); f->args[f->nargs++] = a;
            if (P->err) break;
            if (xs_ver < 60 && fn && fn->max >= 0 && fn->min > f->nargs && pk(P)->k == K_RP && fn->fid != F_CONCAT) {
                expect(P, K_COMMA, ","); fixed3 = 1; break;
            }
            if (pk(P)->k == K_COMMA) { P->at++; continue; }
            break;
        }
    } else if (!P->err && xs_ver < 60 && fn && fn->min > 0 && fn->fid != F_CONCAT) { expect(P, K_COMMA, ","); fixed3 = 1; }
    if (P->err) return f;
    (void)fixed3;
    expect(P, K_RP, ")");
    if (P->err) return f;
    f->qe = P->t[P->at - 1].e;
    /* checks */
    if (c && !f->uri) {
        char *pf = sdupn(f->s, (int)(c - f->s));
        char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", pf); free(pf);
        xp_err(P, m, f->qb, f->qe);
        return f;
    }
    if (!fn) {
        if (!c) { char m[300]; snprintf(m, sizeof m, "'%s' is not a valid XSLT or XPath function.", f->s); xp_err(P, m, f->qb, f->qe); return f; }
        if (!strcmp(f->uri, MSXSL_NS)) {
            char m[600];
            snprintf(m, sizeof m, "Namespace '%s' does not contain function '%s'.", f->uri, f->local);
            xp_err(P, m, f->qb, f->qe);
            return f;
        }
        f->fid = F_EXT; f->stype = ST_ANY;
        return f;
    }
    f->fid = fn->fid; f->stype = fn->st;
    if (f->nargs < fn->min || (fn->max >= 0 && f->nargs > fn->max)) {
        if (xs_ver >= 60) xp_err(P, "Invalid number of arguments.", f->qb, f->qe);
        else xp_err(P, "Invalid number of arguments.", argsb, f->qe);
        return f;
    }
    for (int k = 0; k < f->nargs; k++)
        if ((fn->setargs >> k & 1) && f->args[k]->stype != ST_SET && f->args[k]->stype != ST_ANY) {
            if (xs_ver >= 60) { char m[100]; snprintf(m, sizeof m, "Argument %d must return a node-set.", k + 1); xp_err(P, m, f->qb, f->qe); }
            else xp_err(P, "Expression does not return a DOM node.", f->qb, f->qe);
            return f;
        }
    return f;
}
static ye *p_primary(xp *P)
{
    xtok *t = pk(P);
    switch (t->k) {
    case K_VAR: {
        P->at++;
        ye *v = ye_new(Y_VAR, t->b); v->qe = t->e; v->s = sdup(t->s);
        resolve_name(P, t->s, &v->uri, &v->local, 1);
        return v;
    }
    case K_LP: {
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return ye_new(Y_LIT, t->b); }
        ye *e = p_expr(P);
        expect(P, K_RP, ")");
        return e;
    }
    case K_STR: { P->at++; ye *l = ye_new(Y_LIT, t->b); l->s = sdup(t->s); l->qe = t->e; l->stype = ST_STR; return l; }
    case K_NUM: {
        P->at++;
        ye *l = ye_new(Y_NUM, t->b); l->num = t->num; l->qe = t->e; l->stype = ST_NUM;
        if (xs_ver >= 60 && pk(P)->k == K_NAME && pk(P)->b == t->e) {   /* 1.5e3 */
            const char *want = "EOF";
            int depth = 0;                       /* (what closes the innermost bracket open) */
            for (int k = P->at - 1; k >= 0; k--) {
                int kk = P->t[k].k;
                if (kk == K_RP || kk == K_RB) depth++;
                else if (kk == K_LP || kk == K_LB) { if (depth) depth--; else { want = kk == K_LP ? ")" : "]"; break; } }
            }
            char m[100]; snprintf(m, sizeof m, "Expected token '%s' found 'NAME'.", want);
            xp_err(P, m, pk(P)->b, pk(P)->e);
        }
        return l;
    }
    case K_FUNC: return p_call(P);
    case K_BADSTR: xp_err(P, "A string literal was not closed.", t->b, t->e); return ye_new(Y_LIT, t->b);
    default: break;
    }
    xp_err(P, "Expression expected.", t->b, t->e);
    return ye_new(Y_LIT, t->b);
}
static ye *p_path(xp *P)
{
    xtok *t = pk(P);
    if (t->k == K_SLASH) {
        P->at++;
        ye *r = ye_new(Y_ROOT, t->b); r->stype = ST_SET; r->qe = t->e;
        if (!at_step(P)) return r;
        ye *st = p_step(P);
        ye *p = ye_new(Y_PATH, t->b); p->a = r; p->b = st; p->stype = ST_SET;
        ye *res = P->err ? p : p_relpath(P, p);
        res->stype = ST_SET;
        return res;
    }
    if (t->k == K_DSLASH) {
        P->at++;
        ye *r = ye_new(Y_ROOT, t->b);
        ye *ds = ye_new(Y_STEP, t->b); ds->axis = AX_DESCSELF; ds->test = YT_NODE;
        ye *p = ye_new(Y_PATH, t->b); p->a = r; p->b = ds;
        if (!at_step(P)) { bad_operand(P, "NodeTest expected here."); return p; }
        ye *st = p_step(P);
        ye *p2 = ye_new(Y_PATH, t->b); p2->a = p; p2->b = st;
        ye *res = P->err ? p2 : p_relpath(P, p2);
        res->stype = ST_SET;
        return res;
    }
    if (at_step(P)) {
        ye *c = ye_new(Y_CTX, t->b);
        ye *st = p_step(P);
        ye *p = ye_new(Y_PATH, t->b); p->a = c; p->b = st;
        ye *res = P->err ? p : p_relpath(P, p);
        res->stype = ST_SET;
        return res;
    }
    ye *e = p_primary(P);
    if (P->err) return e;
    while (!P->err && pk(P)->k == K_LB) {
        int qb = e->qb;
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return e; }
        ye *pr = p_expr(P);
        expect(P, K_RB, "]");
        ye *f = ye_new(Y_FILTER, qb); f->a = e; f->preds = malloc(sizeof(ye *)); f->preds[0] = pr; f->npreds = 1;
        f->stype = ST_SET;
        e = f;
    }
    if (!P->err && (pk(P)->k == K_SLASH || pk(P)->k == K_DSLASH)) { e = p_relpath(P, e); e->stype = ST_SET; }
    return e;
}
static ye *p_union(xp *P)
{
    ye *a = p_path(P);
    while (!P->err && pk(P)->k == K_BAR) {
        int b = pk(P)->b; P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return a; }
        ye *u = ye_new(Y_UNION, b); u->a = a; u->b = p_path(P); u->stype = ST_SET; a = u;
    }
    return a;
}
static ye *p_unary(xp *P)
{
    if (pk(P)->k == K_MINUS) {
        int b = pk(P)->b; P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Number parameter expected."); return ye_new(Y_NUM, b); }
        ye *u = ye_new(Y_NEG, b); u->a = p_unary(P); u->stype = ST_NUM; return u;
    }
    return p_union(P);
}
static ye *p_mul(xp *P)
{
    ye *a = p_unary(P);
    while (!P->err) {
        xtok *t = pk(P); int op = 0;
        if (t->k == K_OPNAME && !strcmp(t->s, "*")) op = Y_MUL;
        else if (t->k == K_OPNAME && !strcmp(t->s, "div")) op = Y_DIV;
        else if (t->k == K_OPNAME && !strcmp(t->s, "mod")) op = Y_MOD;
        else break;
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Number parameter expected."); return a; }
        ye *e = ye_new(op, a->qb); e->a = a; e->b = p_unary(P); e->stype = ST_NUM; a = e;
    }
    return a;
}
static ye *p_add(xp *P)
{
    ye *a = p_mul(P);
    while (!P->err) {
        xtok *t = pk(P); int op = t->k == K_PLUS ? Y_ADD : t->k == K_MINUS ? Y_SUB : 0;
        if (!op) break;
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Number parameter expected."); return a; }
        ye *e = ye_new(op, a->qb); e->a = a; e->b = p_mul(P); e->stype = ST_NUM; a = e;
    }
    return a;
}
static ye *p_rel(xp *P)
{
    ye *a = p_add(P);
    while (!P->err) {
        int k = pk(P)->k, op = k == K_LT ? Y_LT : k == K_GT ? Y_GT : k == K_LE ? Y_LE : k == K_GE ? Y_GE : 0;
        if (!op) break;
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return a; }
        ye *e = ye_new(op, a->qb); e->a = a; e->b = p_add(P); e->stype = ST_BOOL; a = e;
    }
    return a;
}
static ye *p_eq(xp *P)
{
    ye *a = p_rel(P);
    while (!P->err) {
        int k = pk(P)->k, op = k == K_EQ ? Y_EQ : k == K_NE ? Y_NE : 0;
        if (!op) break;
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return a; }
        ye *e = ye_new(op, a->qb); e->a = a; e->b = p_rel(P); e->stype = ST_BOOL; a = e;
    }
    return a;
}
static ye *p_and(xp *P)
{
    ye *a = p_eq(P);
    while (!P->err && pk(P)->k == K_OPNAME && !strcmp(pk(P)->s, "and")) {
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return a; }
        ye *e = ye_new(Y_AND, a->qb); e->a = a; e->b = p_eq(P); e->stype = ST_BOOL; a = e;
    }
    return a;
}
static ye *p_expr(xp *P)
{
    ye *a = p_and(P);
    while (!P->err && pk(P)->k == K_OPNAME && !strcmp(pk(P)->s, "or")) {
        P->at++;
        if (!can_start_operand(P)) { bad_operand(P, "Expression expected."); return a; }
        ye *e = ye_new(Y_OR, a->qb); e->a = a; e->b = p_and(P); e->stype = ST_BOOL; a = e;
    }
    return a;
}
/* the text of an error of an expression: the message, then the expression with its mark */
static char *xp_errtext(xp *P, const char *whole, int off)
{
    sb b = { 0 };
    sb_add(&b, P->emsg);
    if (P->nomark) { sb_add(&b, "\r\n"); return b.p; }
    sb_add(&b, "\r\n\n");
    int eb = P->eb + off, ee = P->ee + off, n = (int)strlen(whole);
    if (eb > n) eb = n;
    if (ee > n) ee = n;
    if (P->avt && ee == eb && eb < n) ee = eb + 1;   /* (in a template of a value: the '}' after it) */
    sb_addn(&b, whole, eb);
    if (ee > eb) { sb_add(&b, "-->"); sb_addn(&b, whole + eb, ee - eb); }
    sb_add(&b, "<--");
    sb_add(&b, whole + ee);
    return b.p;
}
/* an expression of the stylesheet: its tree, or 0 with *err the text of MSXML's error */
static ye *xs_parse(xsheet *S, xn *scope, const char *q, int qlen, char **err, const char *whole, int off)
{
    xp P; memset(&P, 0, sizeof P);
    P.q = q; P.n = qlen; P.scope = scope; P.S = S; P.avt = whole && whole != q;
    xp_tokens(&P);
    ye *e = 0;
    if (pk(&P)->k == K_EOF) xp_err(&P, "Expression expected.", qlen, qlen);
    else if (!can_start_operand(&P)) bad_operand(&P, "Expression expected.");
    else {
        e = p_expr(&P);
        if (!P.err && pk(&P)->k != K_EOF) {
            xtok *t = pk(&P);
            if (t->k == K_BADSTR) xp_err(&P, "A string literal was not closed.", t->b, t->e);
            else { char m[200]; snprintf(m, sizeof m, "Unexpected token '%s'.", tok_name(&P, t)); xp_err(&P, m, t->b, t->e); }
        }
    }
    if (P.err) {
        *err = xp_errtext(&P, whole ? whole : q, off);
        ye_free(e); e = 0;
    }
    free(P.emsg);
    xp_free_tokens(&P);
    return e;
}

/* ---------------------------------------------------------------- the stylesheet */
typedef struct { ye *e; char *text; xn *scope; } xexp;   /* an expression, its text (the marks of its errors), its element */
typedef struct { int n; char **lit; xexp **ex; char *whole; } xavt;   /* an attribute value template: text, {expression} ... */
typedef struct xi xi;
enum { I_LITEL = 1, I_TEXT, I_WSM, I_APPLY, I_CALL, I_APPLYIMPORTS, I_FOREACH, I_IF, I_CHOOSE, I_WHEN, I_OTHERWISE, I_VALUEOF,
       I_COPYOF, I_COPY, I_ELEMENT, I_ATTRIBUTE, I_COMMENT, I_PI, I_NUMBER, I_VARIABLE, I_PARAM, I_WITHPARAM, I_MESSAGE,
       I_SORT, I_FALLBACK, I_EXTEL };
typedef struct { char *uri, *local; } qname;
typedef struct { char *pfx, *uri; } nsdecl;
struct xi {
    int k;
    xi **kids; int nk;                           /* the body */
    xn *el;                                      /* the element of the stylesheet */
    char *qn, *uri, *local;                      /* a literal element; the name of a variable, a template */
    char *text; int noesc;                       /* xsl:text, text */
    xexp *sel, *test;
    xavt *a_name, *a_ns, *a_fmt, *a_lang, *a_order, *a_dtype, *a_case, *a_gsep, *a_gsize;
    struct { char *qn, *uri, *local; xavt *v; } *attrs; int na;   /* a literal element's attributes */
    nsdecl *nss; int nns;                        /* the namespaces a literal element copies */
    qname *sets; int nsets;                      /* use-attribute-sets */
    qname mode; int hasmode;
    xi **sorts; int nsorts;
    xi **params; int nparams;                    /* xsl:with-param */
    int level; ye *count, *from; char *countt, *fromt;   /* xsl:number */
    int terminate;
};
typedef struct {                                 /* a template (one per alternative of its match) */
    ye *match; char *matcht; double prio; int prec, pos; qname mode; qname name; int hasname, hasmatch;
    xi *body;                                    /* (I_FALLBACK holding the body) */
} xtpl;
typedef struct { qname name; ye *match, *use; char *matcht, *uset; xn *el; } xkey;
typedef struct { qname name; char dsep[8], gsep[8], minus[8], pct[8], pmille[8], zero[8], digit[8], patsep[8]; char *inf, *nan; } xdfmt;
typedef struct { qname name; xi *body; qname *uses; int nuses; } xaset;
typedef struct { char *spfx, *suri, *rpfx, *ruri; } xalias;
typedef struct { qname name; int prec, isparam; xi *def; } xglob;
typedef struct { char *uri, *lang, *code; } xscript;
typedef struct { qname name; int strip; int prec; int any; char *uri; } xspace;   /* strip / preserve; any: * or ns:* */
struct xsheet {
    int ver;                                     /* 30 / 60 */
    xn *doc;                                     /* the main stylesheet document */
    xtpl *t; int nt;
    xkey *keys; int nkeys;
    xdfmt *fmts; int nfmts;
    xaset *sets; int nsets;
    xalias *aliases; int naliases;
    xglob *globs; int nglobs;
    xscript *scripts; int nscripts;
    xspace *spaces; int nspaces;
    char **extns; int nextns;                    /* the namespaces of extension functions (scripts, addObject) */
    /* xsl:output */
    char *method, *version, *encoding, *doctpub, *doctsys, *media; int omit, standalone, indent;   /* -1: not given */
    qname *cdata; int ncdata;
    xn **docs; int ndocs;                        /* the documents of its modules (references) */
    int simplified, wdxsl;
    xi *root;                                    /* a simplified stylesheet: its template */
    int allowdoc, allowscript;
};
static int xs_is_ext_ns(xsheet *S, const char *uri)
{
    for (int k = 0; S && k < S->nextns; k++) if (!strcmp(S->extns[k], uri)) return 1;
    return 0;
}

/* ---------------------------------------------------------------- the transform */
typedef struct { char *uri, *local; tval v; } xvar;
typedef struct { char *uri; vbobj obj; } xextobj;
typedef struct { int key; xn *doc; xn **nodes; char **vals; int n; } xkeyidx;
typedef struct xt {
    xsheet *S;
    xn *src;                                     /* the source document (or the node's document) */
    xn *cur;                                     /* current() */
    xvar *vars; int nv, cv;                      /* the variables in scope (a stack) */
    tval *gv; int *gstate;                       /* the global variables: their values, 0 / 1 (being made) / 2 */
    xvar *params; int nparams;                   /* the parameters of the processor */
    xn **docs; int ndocs, cdocs;                 /* the documents met (document order between them; references) */
    xn **keep; int nkeep, ckeep;                 /* trees of results kept to the end (references) */
    xkeyidx *kidx; int nkidx;
    xextobj *objs; int nobjs;                    /* addObject */
    xextobj *scs; int nscs;                      /* a Script Control for each namespace of msxsl:script */
    xn *out;                                     /* where the result goes */
    int depth;
    int curprec; xtpl *curtpl;                   /* (apply-imports) */
    qname curmode;
    int stopped; char *stopmsg;                  /* xsl:message terminate="yes" */
    xn *startnode; qname startmode;
} xt;
static xt *xs_T;                                 /* (the transform running: the order of its documents) */
static int xs_docrank(xn *d)
{
    if (!xs_T) return 0;
    for (int k = 0; k < xs_T->ndocs; k++) if (xs_T->docs[k] == d) return k;
    if (xs_T->ndocs == xs_T->cdocs) { xs_T->cdocs = xs_T->cdocs * 2 + 8; xs_T->docs = realloc(xs_T->docs, sizeof(xn *) * (size_t)xs_T->cdocs); }
    xs_T->docs[xs_T->ndocs++] = d;
    vb_oaddref((vbobj)d);
    return xs_T->ndocs - 1;
}
static void xt_keep(xt *T, xn *n)
{
    if (T->nkeep == T->ckeep) { T->ckeep = T->ckeep * 2 + 8; T->keep = realloc(T->keep, sizeof(xn *) * (size_t)T->ckeep); }
    T->keep[T->nkeep++] = n;
    vb_oaddref((vbobj)n);
}
/* an error of an expression while it runs: the message, the expression marked */
static void xs_raise_at(xexp *x, ye *e, const char *msg)
{
    if (vb_errpend) return;
    sb b = { 0 };
    sb_add(&b, msg); sb_add(&b, "\r\n\n");
    const char *t = x && x->text ? x->text : "";
    int n = (int)strlen(t), qb = e ? e->qb : 0, qe = e ? e->qe : n;
    if (qe < qb) qe = qb;
    if (qb > n) qb = n;
    if (qe > n) qe = n;
    sb_addn(&b, t, qb);
    if (qe > qb) { sb_add(&b, "-->"); sb_addn(&b, t + qb, qe - qb); }
    sb_add(&b, "<--"); sb_add(&b, t + qe);
    xs_raise(b.p, 0);
    sb_free(&b);
}

/* white space of the source the stylesheet strips (xsl:strip-space) */
static int xs_stripped(xt *T, xn *n)
{
    if (!T || !T->S->nspaces || n->type != XN_TEXT || !all_ws(n->value) || !n->parent || n->parent->type != XN_ELEMENT) return 0;
    xn *p = n->parent;
    for (xn *q = p; q && q->type == XN_ELEMENT; q = q->parent) {   /* xml:space="preserve" */
        int k = attr_find(q, "xml:space");
        if (k >= 0) { if (!strcmp(q->attrs[k]->value, "preserve")) return 0; if (!strcmp(q->attrs[k]->value, "default")) break; }
    }
    const char *u = p->uri ? p->uri : "", *l = local_of(p->name);
    int best = -1000000, strip = 0, bestprec = -1;
    for (int k = 0; k < T->S->nspaces; k++) {
        xspace *s = &T->S->spaces[k];
        int pri;
        if (s->any == 1) pri = -1;               /* * */
        else if (s->any == 2) { if (strcmp(s->uri, u)) continue; pri = 0; }   /* ns:* */
        else { if (strcmp(s->name.uri, u) || strcmp(s->name.local, l)) continue; pri = 1; }
        if (s->prec > bestprec || (s->prec == bestprec && pri >= best)) { bestprec = s->prec; best = pri; strip = s->strip; }
    }
    return strip;
}

/* ---------------------------------------------------------------- XPath: the steps */
static int ye_test(ye *s, xn *n, int axis)
{
    switch (s->test) {
    case YT_NODE: return n->type != XN_WSM;
    case YT_TEXT: return n->type == XN_TEXT || n->type == XN_CDATA;
    case YT_COMMENT: return n->type == XN_COMMENT;
    case YT_PI: return n->type == XN_PI && strcmp(n->name, "xml") && (!s->s || !strcmp(n->name, s->s));
    default: break;
    }
    int principal = axis == AX_ATTR ? XN_ATTRIBUTE : XN_ELEMENT;
    if (n->type != principal) return 0;
    if (s->test == YT_ANY) return 1;
    const char *u = n->uri ? n->uri : "";
    if (s->test == YT_NSANY) return !strcmp(u, s->uri);
    return !strcmp(u, s->uri) && !strcmp(local_of(n->name), s->local);
}
static int is_nsattr(xn *a) { return !strcmp(a->name, "xmlns") || !strncmp(a->name, "xmlns:", 6); }
static int kid_ok(xt *T, xn *c) { return c->type != XN_WSM && !(c->type == XN_PI && !strcmp(c->name, "xml")) && !xs_stripped(T, c) && c->type != 10; }
static void desc_nodes(xt *T, xn *n, nset *o)
{
    for (int k = 0; k < n->nk; k++) {
        xn *c = n->kids[k];
        if (!kid_ok(T, c)) continue;
        if (c->type == XN_ENTITYREF) { desc_nodes(T, c, o); continue; }
        set_add(o, c);
        desc_nodes(T, c, o);
    }
}
static void kids_of(xt *T, xn *n, nset *o)       /* (entity references: their contents in their place) */
{
    for (int k = 0; k < n->nk; k++) {
        xn *c = n->kids[k];
        if (!kid_ok(T, c)) continue;
        if (c->type == XN_ENTITYREF) kids_of(T, c, o); else set_add(o, c);
    }
}
static xn *parent_of(xn *n)
{
    if (n->type == XN_ATTRIBUTE) return n->owner;
    xn *p = n->parent;
    while (p && p->type == XN_ENTITYREF) p = p->parent;
    return p;
}
static void sibs_of(xt *T, xn *n, int after, nset *o)   /* following / preceding siblings, nearest first */
{
    xn *p = n->parent;
    if (!p || n->type == XN_ATTRIBUTE) return;
    nset all = { 0 };
    xn *up = p; while (up->type == XN_ENTITYREF && up->parent) up = up->parent;
    kids_of(T, up, &all);
    int i = -1;
    for (int k = 0; k < all.n; k++) if (all.v[k] == n) i = k;
    if (i >= 0) {
        if (after) for (int k = i + 1; k < all.n; k++) set_add(o, all.v[k]);
        else for (int k = i - 1; k >= 0; k--) set_add(o, all.v[k]);
    }
    free(all.v);
}
/* the nodes of a step from n, in the order of its axis (nearest first for the reverse axes) */
static void axis_nodes(xt *T, int axis, xn *n, nset *o)
{
    switch (axis) {
    case AX_CHILD: if (n->type != XN_ATTRIBUTE) kids_of(T, n, o); break;
    case AX_ATTR: if (n->type == XN_ELEMENT) for (int k = 0; k < n->na; k++) if (!is_nsattr(n->attrs[k])) set_add(o, n->attrs[k]); break;
    case AX_SELF: set_add(o, n); break;
    case AX_PARENT: { xn *p = parent_of(n); if (p) set_add(o, p); break; }
    case AX_DESC: if (n->type != XN_ATTRIBUTE) desc_nodes(T, n, o); break;
    case AX_DESCSELF: set_add(o, n); if (n->type != XN_ATTRIBUTE) desc_nodes(T, n, o); break;
    case AX_ANC: case AX_ANCSELF:
        if (axis == AX_ANCSELF) set_add(o, n);
        for (xn *p = parent_of(n); p; p = parent_of(p)) set_add(o, p);
        break;
    case AX_FSIB: sibs_of(T, n, 1, o); break;
    case AX_PSIB: sibs_of(T, n, 0, o); break;
    case AX_FOLLOW: {
        xn *x = n->type == XN_ATTRIBUTE ? n->owner : n;
        if (n->type == XN_ATTRIBUTE && x) { nset d = { 0 }; desc_nodes(T, x, &d); for (int k = 0; k < d.n; k++) set_add(o, d.v[k]); free(d.v); }
        for (; x; x = parent_of(x)) {
            nset s = { 0 }; sibs_of(T, x, 1, &s);
            for (int k = 0; k < s.n; k++) { set_add(o, s.v[k]); desc_nodes(T, s.v[k], o); }
            free(s.v);
        }
        break;
    }
    case AX_PREC: {
        xn *x = n->type == XN_ATTRIBUTE ? n->owner : n;
        for (; x; x = parent_of(x)) {
            nset s = { 0 }; sibs_of(T, x, 0, &s);
            for (int k = 0; k < s.n; k++) {          /* (nearest first: a sibling's descendants, last first, before it) */
                nset d = { 0 }; desc_nodes(T, s.v[k], &d);
                for (int j = d.n - 1; j >= 0; j--) set_add(o, d.v[j]);
                free(d.v);
                set_add(o, s.v[k]);
            }
            free(s.v);
        }
        break;
    }
    default: break;                              /* (the namespace axis: none) */
    }
}
static tval xs_eval(xt *T, xexp *X, ye *e, xn *ctx, int pos, int size);
static int pred_ok(xt *T, xexp *X, ye *p, xn *n, int pos, int size)
{
    tval v = xs_eval(T, X, p, n, pos, size);
    int r = v.t == TV_NUM ? v.num == pos : tv_tobool(&v);
    tv_free(&v);
    return r;
}
static void preds_apply(xt *T, xexp *X, ye **preds, int np, nset *s)   /* s in the order of its axis */
{
    for (int k = 0; k < np && !vb_errpend; k++) {
        nset o = { 0 };
        for (int j = 0; j < s->n && !vb_errpend; j++) if (pred_ok(T, X, preds[k], s->v[j], j + 1, s->n)) set_add(&o, s->v[j]);
        free(s->v); *s = o;
    }
}
static void step_eval(xt *T, xexp *X, ye *s, xn *n, nset *out)
{
    nset a = { 0 }, c = { 0 };
    axis_nodes(T, s->axis, n, &a);
    for (int k = 0; k < a.n; k++) if (ye_test(s, a.v[k], s->axis)) set_add(&c, a.v[k]);
    free(a.v);
    preds_apply(T, X, s->preds, s->npreds, &c);
    for (int k = 0; k < c.n; k++) set_add(out, c.v[k]);
    free(c.v);
}
static xn *root_of(xn *n) { xn *p = n; for (xn *q = xs_up(p); q; q = xs_up(q)) p = q; return p; }

/* comparisons */
static int tv_cmp(int op, tval *a, tval *b);
static int cmp_atom(int op, const char *x, tval *o)   /* a string of a node against a value */
{
    tval s = tv_str(sdup(x));
    int r = tv_cmp(op, &s, o);
    tv_free(&s);
    return r;
}
static int swap_op(int op) { return op == Y_LT ? Y_GT : op == Y_GT ? Y_LT : op == Y_LE ? Y_GE : op == Y_GE ? Y_LE : op; }
static int tv_cmp(int op, tval *a, tval *b)
{
    int as = a->t == TV_SET || a->t == TV_RTF, bs = b->t == TV_SET || b->t == TV_RTF;
    if (as || bs) {
        if (as && bs) {
            nset A = a->t == TV_RTF ? (nset){ &a->rtf, 1, 1 } : a->s, B = b->t == TV_RTF ? (nset){ &b->rtf, 1, 1 } : b->s;
            for (int i = 0; i < A.n; i++) {
                char *x = sv_node(A.v[i]);
                for (int j = 0; j < B.n; j++) {
                    char *y = sv_node(B.v[j]);
                    tval tx = tv_str(x), ty = tv_str(y);
                    int r = tv_cmp(op, &tx, &ty);
                    free(y);
                    if (r) { free(x); return 1; }
                }
                free(x);
            }
            return 0;
        }
        tval *s = as ? a : b, *o = as ? b : a;
        int sop = as ? op : swap_op(op);
        if (o->t == TV_BOOL) { tval tx = tv_bool(tv_tobool(s)); return tv_cmp(sop, &tx, o); }
        nset S = s->t == TV_RTF ? (nset){ &s->rtf, 1, 1 } : s->s;
        for (int i = 0; i < S.n; i++) {
            char *x = sv_node(S.v[i]);
            int r;
            if (o->t == TV_NUM) { tval tx = tv_num(xs_str2num(x)); r = tv_cmp(sop, &tx, o); }
            else r = cmp_atom(sop, x, o);
            free(x);
            if (r) return 1;
        }
        return 0;
    }
    if (op == Y_EQ || op == Y_NE) {
        int eq;
        if (a->t == TV_BOOL || b->t == TV_BOOL) eq = tv_tobool(a) == tv_tobool(b);
        else if (a->t == TV_NUM || b->t == TV_NUM) eq = tv_tonum(a) == tv_tonum(b);
        else { char *x = tv_tostr(a), *y = tv_tostr(b); eq = !strcmp(x, y); free(x); free(y); }
        return op == Y_EQ ? eq : !eq;
    }
    double x = tv_tonum(a), y = tv_tonum(b);
    return op == Y_LT ? x < y : op == Y_GT ? x > y : op == Y_LE ? x <= y : x >= y;
}

/* ---------------------------------------------------------------- format-number, xsl:number */
static void dfmt_default(xdfmt *f)
{
    memset(f, 0, sizeof *f);
    strcpy(f->dsep, "."); strcpy(f->gsep, ","); strcpy(f->minus, "-"); strcpy(f->pct, "%"); strcpy(f->pmille, "\xE2\x80\xB0");
    strcpy(f->zero, "0"); strcpy(f->digit, "#"); strcpy(f->patsep, ";");
    f->inf = sdup("Infinity"); f->nan = sdup("NaN");
}
static int u8eq(const char *p, const char *sym) { size_t k = strlen(sym); return k && !strncmp(p, sym, k); }
/* the digits of a number rounded to frac places, half away from zero: integer part, fraction part */
static void round_digits(double a, int frac, char **ip, char **fp)
{
    char buf[512];
    snprintf(buf, sizeof buf, "%.*f", frac + 3 > 340 ? 340 : frac + 3, a);
    char *dot = strchr(buf, '.');
    int il = dot ? (int)(dot - buf) : (int)strlen(buf);
    sb d = { 0 }; sb_addn(&d, buf, il);
    if (dot) sb_add(&d, dot + 1);
    /* d: all the digits; keep il + frac */
    int keep = il + frac, n = d.n;
    if (keep < n) {
        int up = d.p[keep] >= '5';
        d.n = keep; d.p[keep] = 0;
        for (int k = keep - 1; up && k >= 0; k--) { if (d.p[k] == '9') d.p[k] = '0'; else { d.p[k]++; up = 0; } }
        if (up) { sb t = { 0 }; sb_addc(&t, '1'); sb_add(&t, d.p); sb_free(&d); d = t; il++; }
    } else while (d.n < keep) sb_addc(&d, '0');
    *ip = sdupn(d.p, il); *fp = sdup(d.p + il);
    sb_free(&d);
}
static int fmt_number(double v, const char *pat, xdfmt *f, sb *out)   /* 0: a bad pattern */
{
    if (isnan(v)) { sb_add(out, f->nan); return 1; }
    /* the two sub-patterns */
    const char *sep = 0;
    for (const char *p = pat; *p; p++) if (u8eq(p, f->patsep)) { sep = p; break; }
    char *pos = sep ? sdupn(pat, (int)(sep - pat)) : sdup(pat);
    char *neg = sep ? sdup(sep + strlen(f->patsep)) : 0;
    int isneg = v < 0 || (v == 0 && signbit(v) && 0);
    const char *sp = isneg && neg ? neg : pos;
    /* prefix, the number part, suffix */
    sb pre = { 0 }, suf = { 0 }; sb_add(&pre, ""); sb_add(&suf, "");
    const char *p = sp;
    int stage = 0, mind = 0, maxf = 0, minf = 0, gsize = -1, sincegrp = 0, pct = 0, pml = 0, intdig = 0, infrac = 0, digits = 0;
    while (*p) {
        int isdig = u8eq(p, f->digit), iszero = u8eq(p, f->zero), isdec = u8eq(p, f->dsep), isgrp = u8eq(p, f->gsep);
        if (stage == 0 && !(isdig || iszero || isdec || isgrp)) {
            if (u8eq(p, f->pct)) pct = 1; else if (u8eq(p, f->pmille)) pml = 1;
            int i = 0; u8next(p, &i); sb_addn(&pre, p, i); p += i; continue;
        }
        if (stage <= 1 && (isdig || iszero || isdec || isgrp)) {
            stage = 1;
            if (isdec) { if (infrac) break; infrac = 1; p += strlen(f->dsep); continue; }
            if (isgrp) { if (infrac) break; gsize = 0; sincegrp = 0; p += strlen(f->gsep); continue; }
            if (!infrac) { intdig++; if (iszero) mind++; if (gsize >= 0) gsize++; }
            else { if (iszero) { minf++; maxf++; } else maxf++; }
            digits++;
            p += iszero ? strlen(f->zero) : strlen(f->digit);
            continue;
        }
        stage = 2;
        if (u8eq(p, f->pct)) pct = 1; else if (u8eq(p, f->pmille)) pml = 1;
        int i = 0; u8next(p, &i); sb_addn(&suf, p, i); p += i;
    }
    (void)sincegrp;
    if (!digits && !infrac) { free(pos); free(neg); sb_free(&pre); sb_free(&suf); return 0; }
    double a = fabs(v);
    if (pct) a *= 100; else if (pml) a *= 1000;
    if (isneg && !neg) sb_add(out, f->minus);
    sb_add(out, pre.p);
    if (isinf(a)) sb_add(out, f->inf);
    else {
        char *ip, *fp;
        round_digits(a, maxf, &ip, &fp);
        /* the integer digits: at least mind, the zeros before left out */
        char *q = ip; while (*q == '0' && q[1]) q++;
        if (!strcmp(q, "0") && mind == 0) q = "";
        int il = (int)strlen(q);
        sb id = { 0 }; sb_add(&id, "");
        for (int k = il; k < mind; k++) sb_add(&id, f->zero);
        for (int k = 0; k < il; k++) { char z[8]; if (q[k] >= '0' && q[k] <= '9') { int zc = 0; u8next(f->zero, &zc); (void)zc; } (void)z; sb_addc(&id, q[k]); }
        /* grouping */
        sb g = { 0 }; sb_add(&g, "");
        if (gsize > 0) {
            int len = (int)strlen(id.p);
            for (int k = 0; k < len; k++) { if (k && (len - k) % gsize == 0) sb_add(&g, f->gsep); sb_addc(&g, id.p[k]); }
        } else sb_add(&g, id.p);
        sb_add(out, g.p);
        /* the fraction: at least minf digits, the zeros after them left out */
        int fl = (int)strlen(fp);
        while (fl > minf && fp[fl - 1] == '0') fl--;
        if (fl > 0) { sb_add(out, f->dsep); sb_addn(out, fp, fl); }
        else if (!*g.p) sb_add(out, f->zero);
        sb_free(&id); sb_free(&g); free(ip); free(fp);
    }
    sb_add(out, suf.p);
    free(pos); free(neg); sb_free(&pre); sb_free(&suf);
    return 1;
}
static void alpha_num(long v, int upper, sb *b)  /* a b ... z aa ab */
{
    char t[64]; int k = 63; t[k] = 0;
    while (v > 0) { v--; t[--k] = (char)((upper ? 'A' : 'a') + v % 26); v /= 26; }
    sb_add(b, t + k);
}
static void roman_num(long v, int upper, sb *b)
{
    static const struct { int v; const char *s; } r[] = { { 1000, "m" }, { 900, "cm" }, { 500, "d" }, { 400, "cd" }, { 100, "c" }, { 90, "xc" },
        { 50, "l" }, { 40, "xl" }, { 10, "x" }, { 9, "ix" }, { 5, "v" }, { 4, "iv" }, { 1, "i" } };
    if (v <= 0 || v >= 4000) { char t[32]; snprintf(t, sizeof t, "%ld", v); sb_add(b, t); return; }
    for (int k = 0; k < 13; k++) while (v >= r[k].v) { for (const char *s = r[k].s; *s; s++) sb_addc(b, upper ? (char)toupper((unsigned char)*s) : *s); v -= r[k].v; }
}
/* xsl:number: the numbers with the format (1, 01, a, A, i, I), the separators between */
static void number_format(long *nums, int nn, const char *fmt, const char *gsep, int gsize, sb *out)
{
    /* tokens: alphanumeric runs and the others */
    typedef struct { char *s; int alnum; } tk;
    tk t[64]; int nt = 0;
    for (const char *p = fmt; *p && nt < 64;) {
        int al = isalnum((unsigned char)*p) || (unsigned char)*p >= 0x80;
        const char *q = p;
        while (*q && ((isalnum((unsigned char)*q) || (unsigned char)*q >= 0x80) ? 1 : 0) == al) q++;
        t[nt].s = sdupn(p, (int)(q - p)); t[nt].alnum = al; nt++;
        p = q;
    }
    int first = 0, last = nt;
    sb pre = { 0 }, post = { 0 }; sb_add(&pre, ""); sb_add(&post, "");
    if (nt && !t[0].alnum) { sb_add(&pre, t[0].s); first = 1; }
    if (nt > first && !t[nt - 1].alnum) { sb_add(&post, t[nt - 1].s); last = nt - 1; }
    sb_add(out, pre.p);
    int fi = first;                              /* the format token of the number */
    for (int k = 0; k < nn; k++) {
        const char *ft = "1", *sepv = ".";
        if (fi < last && t[fi].alnum) ft = t[fi].s;
        if (k > 0) {
            /* the separator before this one: the one before its format token, else the last one */
            if (fi - 1 > first && !t[fi - 1].alnum) sepv = t[fi - 1].s;
            else { for (int j = last - 1; j > first; j--) if (!t[j].alnum) { sepv = t[j].s; break; } }
            sb_add(out, sepv);
        }
        long v = nums[k];
        if (!strcmp(ft, "a") || !strcmp(ft, "A")) alpha_num(v, ft[0] == 'A', out);
        else if (!strcmp(ft, "i") || !strcmp(ft, "I")) roman_num(v, ft[0] == 'I', out);
        else {
            int width = (int)strlen(ft);
            char d[64]; snprintf(d, sizeof d, "%0*ld", width > 1 ? width : 1, v);
            if (gsep && *gsep && gsize > 0) {
                int len = (int)strlen(d);
                for (int j = 0; j < len; j++) { if (j && (len - j) % gsize == 0) sb_add(out, gsep); sb_addc(out, d[j]); }
            } else sb_add(out, d);
        }
        /* the next format token */
        int nx = fi + 1; while (nx < last && !t[nx].alnum) nx++;
        if (nx < last) fi = nx;
    }
    sb_add(out, post.p);
    for (int k = 0; k < nt; k++) free(t[k].s);
    sb_free(&pre); sb_free(&post);
}

/* ---------------------------------------------------------------- the functions */
static tval var_value(xt *T, const char *uri, const char *local);
static tval key_lookup(xt *T, xexp *X, ye *e, const char *qn, tval *val, xn *ctx);
static tval doc_func(xt *T, xexp *X, ye *e, tval *a, int n, xn *ctx);
static tval ext_call(xt *T, xexp *X, ye *e, tval *a, int n);
static xdfmt *dfmt_find(xsheet *S, const char *uri, const char *local);
static int elem_available(const char *uri, const char *local);
static xn *rtf_new(xt *T);
static xn *out_text_to(xn *parent, const char *s);
static char *qn_resolve(xt *T, xexp *X, ye *e, const char *qn, char **local, int *bad)   /* a QName of a string: its namespace */
{
    const char *c = strchr(qn, ':');
    *bad = 0;
    if (!c) { *local = sdup(qn); return sdup(""); }
    char *pf = sdupn(qn, (int)(c - qn));
    const char *u = X && X->scope ? scope_ns(X->scope, pf) : 0;
    if (!u) {
        char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", pf);
        free(pf); *bad = 1;
        xs_raise_at(X, e, m);
        return 0;
    }
    free(pf);
    *local = sdup(c + 1);
    return sdup(u);
}
static int lang_match(xn *n, const char *want)
{
    for (xn *p = n; p; p = parent_of(p)) {
        if (p->type != XN_ELEMENT) continue;
        int k = attr_find(p, "xml:lang");
        if (k < 0) continue;
        const char *v = p->attrs[k]->value;
        size_t l = strlen(want);
        return !strncasecmp(v, want, l) && (v[l] == 0 || v[l] == '-');
    }
    return 0;
}
static int iso_parse(const char *s, int *y, int *mo, int *d, int *h, int *mi, double *sec, int *tz, int *hastime, int *hasdate)
{
    int ny = 0, nmo = 0, nd = 0, nh = 0, nmi = 0; double ns = 0; const char *p = s;
    *tz = 10000; *hastime = 0; *hasdate = 0;
    while (is_ws((unsigned char)*p)) p++;
    if (isdigit((unsigned char)p[0]) && sscanf(p, "%4d-%2d-%2d", &ny, &nmo, &nd) == 3 && p[4] == '-' && p[7] == '-') {
        *hasdate = 1; p += 10;
        if (*p == 'T') p++;
    }
    if (isdigit((unsigned char)p[0]) && p[2] == ':') {
        int n = 0;
        if (sscanf(p, "%2d:%2d:%lf%n", &nh, &nmi, &ns, &n) >= 2) { *hastime = 1; p += n ? n : 5; }
    }
    if (*p == 'Z') { *tz = 0; p++; }
    else if ((*p == '+' || *p == '-') && isdigit((unsigned char)p[1])) { int th = 0, tm = 0; sscanf(p + 1, "%2d:%2d", &th, &tm); *tz = (*p == '-' ? -1 : 1) * (th * 60 + tm); p += 6; }
    if (!*hasdate && !*hastime) return 0;
    if (*hasdate) {
        static const int md[] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        if (nmo < 1 || nmo > 12 || nd < 1 || nd > md[nmo - 1]) return 0;
        if (nmo == 2 && nd == 29 && !((ny % 4 == 0 && ny % 100) || ny % 400 == 0)) return 0;
    }
    *y = ny; *mo = nmo; *d = nd; *h = nh; *mi = nmi; *sec = ns;
    return 1;
}
static const char *en_month[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
static const char *en_day[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static int dow(int y, int m, int d) { static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; if (m < 3) y--; return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7; }
static void ms_format_date(const char *val, const char *fmt, int english, int timefmt, sb *out)
{
    int y, mo, d, h, mi, tz, ht, hd; double sec;
    if (!iso_parse(val, &y, &mo, &d, &h, &mi, &sec, &tz, &ht, &hd)) return;
    if (!*fmt) fmt = timefmt ? (english ? "h:mm:ss tt" : "HH:mm:ss") : (english ? "M/d/yyyy" : "d/M/yyyy");
    for (const char *p = fmt; *p;) {
        char c = *p; int n = 0;
        while (p[n] == c) n++;
        char t[64]; t[0] = 0;
        if (c == '\'') { const char *q = strchr(p + 1, '\''); if (!q) q = p + strlen(p); sb_addn(out, p + 1, (int)(q - p - 1)); p = *q ? q + 1 : q; continue; }
        if (!timefmt && c == 'd') {
            if (n == 1) snprintf(t, sizeof t, "%d", d); else if (n == 2) snprintf(t, sizeof t, "%02d", d);
            else { int w = dow(y, mo, d); if (english) snprintf(t, sizeof t, "%.*s", n == 3 ? 3 : 40, en_day[w]); else { vbs s = vb_weekdayname(w + 1, n == 3, 1); snprintf(t, sizeof t, "%s", vb_stoutf8(s)); } }
        } else if (!timefmt && c == 'M') {
            if (n == 1) snprintf(t, sizeof t, "%d", mo); else if (n == 2) snprintf(t, sizeof t, "%02d", mo);
            else if (english) snprintf(t, sizeof t, "%.*s", n == 3 ? 3 : 40, en_month[mo - 1]);
            else snprintf(t, sizeof t, "%s", vb_lc_month(mo, n == 3 ? 1 : 0));
        } else if (!timefmt && c == 'y') { if (n <= 2) snprintf(t, sizeof t, "%02d", y % 100); else snprintf(t, sizeof t, "%04d", y); }
        else if (!timefmt && c == 'g') snprintf(t, sizeof t, "A.D.");
        else if (timefmt && (c == 'h' || c == 'H')) { int hh = c == 'h' ? (h % 12 ? h % 12 : 12) : h; snprintf(t, sizeof t, n >= 2 ? "%02d" : "%d", hh); }
        else if (timefmt && c == 'm') snprintf(t, sizeof t, n >= 2 ? "%02d" : "%d", mi);
        else if (timefmt && c == 's') snprintf(t, sizeof t, n >= 2 ? "%02d" : "%d", (int)sec);
        else if (timefmt && c == 't') snprintf(t, sizeof t, "%s", n >= 2 ? (h < 12 ? "AM" : "PM") : (h < 12 ? "A" : "P"));
        else { sb_addn(out, p, n); p += n; continue; }
        sb_add(out, t);
        p += n;
    }
}
static tval call_fn(xt *T, xexp *X, ye *e, xn *ctx, int pos, int size)
{
    int n = e->nargs;
    tval a[8]; memset(a, 0, sizeof a);
    if (e->fid != F_EXT && n > 8) n = 8;
    if (e->fid == F_EXT) {
        tval *aa = calloc((size_t)(n + 1), sizeof(tval));
        for (int k = 0; k < n; k++) aa[k] = xs_eval(T, X, e->args[k], ctx, pos, size);
        tval r = vb_errpend ? tv_str(sdup("")) : ext_call(T, X, e, aa, n);
        for (int k = 0; k < n; k++) tv_free(&aa[k]);
        free(aa);
        return r;
    }
    for (int k = 0; k < n && !vb_errpend; k++) a[k] = xs_eval(T, X, e->args[k], ctx, pos, size);
    tval r = tv_str(sdup(""));
    if (vb_errpend) goto done;
    tv_free(&r);
#define S(i) tv_tostr(&a[i])
#define NUM(i) tv_tonum(&a[i])
    switch (e->fid) {
    case F_LAST: r = tv_num(size); break;
    case F_POSITION: r = tv_num(pos); break;
    case F_COUNT: r = tv_num(a[0].t == TV_SET ? a[0].s.n : 1); break;
    case F_ID: {
        r = tv_set();
        sb ids = { 0 }; sb_add(&ids, "");
        if (a[0].t == TV_SET) for (int k = 0; k < a[0].s.n; k++) { char *s = sv_node(a[0].s.v[k]); sb_addc(&ids, ' '); sb_add(&ids, s); free(s); }
        else { char *s = S(0); sb_add(&ids, s); free(s); }
        nset all = { 0 }; xn *d = root_of(ctx);
        desc_nodes(T, d, &all);
        for (char *p = ids.p; *p;) {
            while (*p && is_ws((unsigned char)*p)) p++;
            char *q = p; while (*q && !is_ws((unsigned char)*q)) q++;
            if (q > p) {
                char *id = sdupn(p, (int)(q - p));
                for (int j = 0; j < all.n; j++) if (all.v[j]->type == XN_ELEMENT)
                    for (int i = 0; i < all.v[j]->na; i++) if (all.v[j]->attrs[i]->isid && !strcmp(all.v[j]->attrs[i]->value, id)) { if (!set_has(&r.s, all.v[j])) set_add(&r.s, all.v[j]); }
                free(id);
            }
            p = q;
        }
        free(all.v); sb_free(&ids);
        set_sort(&r.s);
        break;
    }
    case F_LOCALNAME: case F_NSURI: case F_NAME: {
        xn *t = n ? (a[0].t == TV_SET && a[0].s.n ? a[0].s.v[0] : 0) : ctx;
        const char *v = "";
        if (t && (t->type == XN_ELEMENT || t->type == XN_ATTRIBUTE || t->type == XN_PI)) {
            if (e->fid == F_NSURI) v = t->type == XN_PI ? "" : (t->uri ? t->uri : "");
            else if (e->fid == F_LOCALNAME) v = local_of(t->name);
            else v = t->name;
        }
        r = tv_str(sdup(v));
        break;
    }
    case F_STRING: r = tv_str(n ? S(0) : sv_node(ctx)); break;
    case F_CONCAT: { sb b = { 0 }; sb_add(&b, ""); for (int k = 0; k < e->nargs; k++) { tval v = k < 8 ? a[k] : xs_eval(T, X, e->args[k], ctx, pos, size); char *s = tv_tostr(&v); sb_add(&b, s); free(s); if (k >= 8) tv_free(&v); } r = tv_str(b.p); break; }
    case F_STARTS: { char *x = S(0), *y = S(1); r = tv_bool(!strncmp(x, y, strlen(y))); free(x); free(y); break; }
    case F_CONTAINS: { char *x = S(0), *y = S(1); r = tv_bool(strstr(x, y) != 0); free(x); free(y); break; }
    case F_SBEFORE: case F_SAFTER: {
        char *x = S(0), *y = S(1); char *h = strstr(x, y);
        r = tv_str(!h ? sdup("") : e->fid == F_SBEFORE ? sdupn(x, (int)(h - x)) : sdup(h + strlen(y)));
        free(x); free(y);
        break;
    }
    case F_SUBSTRING: {
        char *x = S(0); double st = NUM(1), ln = n > 2 ? NUM(2) : INFINITY;
        /* the characters whose place p (1 ...) has round(st) <= p < round(st) + round(ln) */
        double rs = floor(st + 0.5), re = rs + floor(ln + 0.5);
        if (n > 2 && isnan(ln)) re = NAN;
        sb b = { 0 }; sb_add(&b, "");
        int p = 1;
        for (int i = 0; x[i]; p++) { int j = i; u8next(x, &j); if ((double)p >= rs && (n < 3 || (double)p < re)) sb_addn(&b, x + i, j - i); i = j; }
        r = tv_str(b.p); free(x);
        break;
    }
    case F_SLEN: { char *x = n ? S(0) : sv_node(ctx); int k = 0; for (int j = 0; x[j];) { u8next(x, &j); k++; } r = tv_num(k); free(x); break; }
    case F_NORMALIZE: {
        char *x = n ? S(0) : sv_node(ctx); sb b = { 0 }; sb_add(&b, ""); int sp = 0;
        for (char *p = x; *p; p++) { if (is_ws((unsigned char)*p)) sp = 1; else { if (sp && b.n) sb_addc(&b, ' '); sp = 0; sb_addc(&b, *p); } }
        r = tv_str(b.p); free(x);
        break;
    }
    case F_TRANSLATE: {
        char *x = S(0), *f = S(1), *t = S(2);
        unsigned fc[512]; int nf = 0; for (int j = 0; f[j] && nf < 512;) fc[nf++] = u8next(f, &j);
        unsigned tc[512]; int ntc = 0; for (int j = 0; t[j] && ntc < 512;) tc[ntc++] = u8next(t, &j);
        sb b = { 0 }; sb_add(&b, "");
        for (int j = 0; x[j];) {
            unsigned c = u8next(x, &j); int k;
            for (k = 0; k < nf; k++) if (fc[k] == c) break;
            if (k == nf) sb_utf8(&b, c); else if (k < ntc) sb_utf8(&b, tc[k]);
        }
        r = tv_str(b.p); free(x); free(f); free(t);
        break;
    }
    case F_BOOLEAN: r = tv_bool(tv_tobool(&a[0])); break;
    case F_NOT: r = tv_bool(!tv_tobool(&a[0])); break;
    case F_TRUE: r = tv_bool(1); break;
    case F_FALSE: r = tv_bool(0); break;
    case F_LANG: { char *x = S(0); r = tv_bool(lang_match(ctx, x)); free(x); break; }
    case F_NUMBER: r = tv_num(n ? NUM(0) : ({ char *s = sv_node(ctx); double d = xs_str2num(s); free(s); d; })); break;
    case F_SUM: {
        double s = 0;
        if (a[0].t == TV_SET) for (int k = 0; k < a[0].s.n; k++) { char *v = sv_node(a[0].s.v[k]); s += xs_str2num(v); free(v); }
        else s = NUM(0);
        r = tv_num(s);
        break;
    }
    case F_FLOOR: r = tv_num(floor(NUM(0))); break;
    case F_CEILING: r = tv_num(ceil(NUM(0))); break;
    case F_ROUND: { double d = NUM(0); double q = floor(d + 0.5); if (q == 0 && d < 0) q = 0; r = tv_num(isnan(d) || isinf(d) ? d : q); if (r.num == 0) r.num = 0; break; }
    case F_DOCUMENT: r = doc_func(T, X, e, a, n, ctx); break;
    case F_KEY: { char *k = S(0); r = key_lookup(T, X, e, k, &a[1], ctx); free(k); break; }
    case F_FORMATNUMBER: {
        double v = NUM(0); char *pat = S(1);
        xdfmt *f = 0, def;
        if (n > 2) {
            char *q = S(2), *loc = 0; int bad;
            char *u = qn_resolve(T, X, e, q, &loc, &bad);
            if (!bad) {
                f = dfmt_find(T->S, u, loc);
                if (!f) { char m[400]; snprintf(m, sizeof m, "Decimal format '%s' does not exist in the stylesheet.", q); xs_raise(m, 1); }
            }
            free(q); free(u); free(loc);
        } else f = dfmt_find(T->S, "", "");
        if (!vb_errpend) {
            if (!f) { dfmt_default(&def); f = &def; }
            sb b = { 0 }; sb_add(&b, "");
            if (!fmt_number(v, pat, f, &b)) { char m[400]; snprintf(m, sizeof m, "Format cannot be empty."); xs_raise_at(X, e, m); }
            r = tv_str(b.p);
            if (f == &def) { free(def.inf); free(def.nan); }
        } else r = tv_str(sdup(""));
        free(pat);
        break;
    }
    case F_CURRENT: r = tv_set(); if (T->cur) set_add(&r.s, T->cur); break;
    case F_UNPARSED: r = tv_str(sdup("")); break;
    case F_GENID: {
        xn *t = n ? (a[0].t == TV_SET && a[0].s.n ? a[0].s.v[0] : 0) : ctx;
        if (!t) { r = tv_str(sdup("")); break; }
        char b[64]; snprintf(b, sizeof b, "IDA%llX", (unsigned long long)(uintptr_t)t);
        r = tv_str(sdup(b));
        break;
    }
    case F_SYSPROP: {
        char *q = S(0), *loc = 0; int bad;
        char *u = qn_resolve(T, X, e, q, &loc, &bad);
        if (!bad) {
            if (!strcmp(u, XSL_NS) && !strcmp(loc, "version")) r = tv_num(1);
            else if (!strcmp(u, XSL_NS) && !strcmp(loc, "vendor")) r = tv_str(sdup("Microsoft"));
            else if (!strcmp(u, XSL_NS) && !strcmp(loc, "vendor-url")) r = tv_str(sdup("http://www.microsoft.com"));
            else if (!strcmp(u, MSXSL_NS) && !strcmp(loc, "version")) r = tv_num(xs_ver >= 60 ? 6 : 3);
            else r = tv_str(sdup(""));
        } else r = tv_str(sdup(""));
        free(q); free(u); free(loc);
        break;
    }
    case F_ELEMAVAIL: case F_FUNCAVAIL: {
        char *q = S(0), *loc = 0; int bad;
        char *u = qn_resolve(T, X, e, q, &loc, &bad);
        int ok = 0;
        if (!bad) {
            if (e->fid == F_ELEMAVAIL) ok = elem_available(u, loc);
            else if (!*u) ok = xfunc_find(0, loc) != 0;
            else if (!strcmp(u, MSXSL_NS)) ok = xfunc_find(1, loc) != 0;
            else ok = xs_is_ext_ns(T->S, u);
        }
        r = tv_bool(ok);
        free(q); free(u); free(loc);
        break;
    }
    case F_MS_NODESET: {
        if (a[0].t == TV_SET) { r = a[0]; memset(&a[0], 0, sizeof a[0]); break; }
        r = tv_set();
        if (a[0].t == TV_RTF) { set_add(&r.s, a[0].rtf); break; }
        xn *d = rtf_new(T); char *s = S(0); out_text_to(d, s); free(s);
        set_add(&r.s, d);
        break;
    }
    case F_MS_FORMATDATE: case F_MS_FORMATTIME: {
        char *v = S(0), *f = n > 1 ? S(1) : sdup(""), *lc = n > 2 ? S(2) : sdup("");
        sb b = { 0 }; sb_add(&b, "");
        ms_format_date(v, f, !strncasecmp(lc, "en", 2), e->fid == F_MS_FORMATTIME, &b);
        r = tv_str(b.p); free(v); free(f); free(lc);
        break;
    }
    case F_MS_LOCALNAME: { char *x = S(0); r = tv_str(sdup(local_of(x))); free(x); break; }
    case F_MS_NSURI: r = tv_str(sdup("")); break;
    case F_MS_NUMBER: r = tv_num(NUM(0)); break;
    case F_MS_STRCMP: {
        char *x = S(0), *y = S(1), *opt = n > 3 ? S(3) : sdup("");
        int c;
        if (strchr(opt, 'i')) { ckey ka, kb; ckey_make(x, 0, &ka); ckey_make(y, 0, &kb); for (int k = 0; k < ka.n; k++) ka.cs[k] = 0; for (int k = 0; k < kb.n; k++) kb.cs[k] = 0; c = ckey_cmp(&ka, &kb); ckey_free(&ka); ckey_free(&kb); }
        else c = text_collate(x, y, 0);
        r = tv_num(c < 0 ? -1 : c > 0 ? 1 : 0);
        free(x); free(y); free(opt);
        break;
    }
    case F_MS_UTC: {
        char *v = S(0); int y, mo, d, h, mi, tz, ht, hd; double sec;
        if (!iso_parse(v, &y, &mo, &d, &h, &mi, &sec, &tz, &ht, &hd)) { r = tv_str(sdup("")); free(v); break; }
        if (ht && tz != 10000) {               /* to UTC */
            long m = (long)h * 60 + mi - tz;
            int dd = 0; while (m < 0) { m += 1440; dd--; } while (m >= 1440) { m -= 1440; dd++; }
            h = (int)(m / 60); mi = (int)(m % 60);
            static const int md[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            d += dd;
            int ml = md[mo - 1] + (mo == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0));
            if (d > ml) { d = 1; if (++mo > 12) { mo = 1; y++; } }
            if (d < 1) { if (--mo < 1) { mo = 12; y--; } d = md[mo - 1] + (mo == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0)); }
        }
        char b[64];
        if (hd && ht) snprintf(b, sizeof b, "%04d-%02d-%02dT%02d:%02d:%02d", y, mo, d, h, mi, (int)sec);
        else if (hd) snprintf(b, sizeof b, "%04d-%02d-%02d", y, mo, d);
        else snprintf(b, sizeof b, "%02d:%02d:%02d", h, mi, (int)sec);
        r = tv_str(sdup(b)); free(v);
        break;
    }
    default: r = tv_str(sdup("")); break;
    }
#undef S
#undef NUM
done:
    for (int k = 0; k < n; k++) tv_free(&a[k]);
    return r;
}

/* ---------------------------------------------------------------- the evaluation */
static tval xs_eval(xt *T, xexp *X, ye *e, xn *ctx, int pos, int size)
{
    tval r = tv_bool(0);
    if (vb_errpend || !e) return r;
    switch (e->op) {
    case Y_LIT: return tv_str(sdup(e->s ? e->s : ""));
    case Y_NUM: return tv_num(e->num);
    case Y_CTX: r = tv_set(); set_add(&r.s, ctx); return r;
    case Y_ROOT: { r = tv_set(); set_add(&r.s, root_of(ctx)); return r; }
    case Y_VAR: return var_value(T, e->uri, e->local);
    case Y_FUNC: return call_fn(T, X, e, ctx, pos, size);
    case Y_PATH: {
        tval l = xs_eval(T, X, e->a, ctx, pos, size);
        r = tv_set();
        if (vb_errpend) { tv_free(&l); return r; }
        if (l.t == TV_RTF) { set_add(&l.s, l.rtf); l.t = TV_SET; }
        if (l.t != TV_SET) {
            tv_free(&l);
            xs_raise_at(X, e->a, xs_ver >= 60 ? "Expression must evaluate to a node-set." : "Expression does not return a DOM node.");
            return r;
        }
        for (int k = 0; k < l.s.n && !vb_errpend; k++) step_eval(T, X, e->b, l.s.v[k], &r.s);
        int ax = e->b->axis;
        if (l.s.n > 1 || ax == AX_ANC || ax == AX_ANCSELF || ax == AX_PSIB || ax == AX_PREC || ax == AX_PARENT) set_sort(&r.s);
        tv_free(&l);
        return r;
    }
    case Y_FILTER: {
        tval l = xs_eval(T, X, e->a, ctx, pos, size);
        if (l.t == TV_RTF) { set_add(&l.s, l.rtf); l.t = TV_SET; }
        if (l.t != TV_SET) { tv_free(&l); xs_raise_at(X, e->a, xs_ver >= 60 ? "Expression must evaluate to a node-set." : "Expression does not return a DOM node."); return r; }
        preds_apply(T, X, e->preds, e->npreds, &l.s);
        return l;
    }
    case Y_UNION: {
        tval a = xs_eval(T, X, e->a, ctx, pos, size), b = xs_eval(T, X, e->b, ctx, pos, size);
        r = tv_set();
        if (!vb_errpend && (a.t != TV_SET || b.t != TV_SET)) xs_raise_at(X, a.t != TV_SET ? e->a : e->b, xs_ver >= 60 ? "Expression must evaluate to a node-set." : "Expression does not return a DOM node.");
        else {
            for (int k = 0; k < a.s.n; k++) set_add(&r.s, a.s.v[k]);
            for (int k = 0; k < b.s.n; k++) set_add(&r.s, b.s.v[k]);
            set_sort(&r.s);
        }
        tv_free(&a); tv_free(&b);
        return r;
    }
    case Y_OR: case Y_AND: {
        tval a = xs_eval(T, X, e->a, ctx, pos, size);
        int x = tv_tobool(&a); tv_free(&a);
        if (e->op == Y_OR ? x : !x) return tv_bool(x);
        tval b = xs_eval(T, X, e->b, ctx, pos, size);
        int y = tv_tobool(&b); tv_free(&b);
        return tv_bool(y);
    }
    case Y_NEG: { tval a = xs_eval(T, X, e->a, ctx, pos, size); double d = -tv_tonum(&a); tv_free(&a); return tv_num(d); }
    default: {
        tval a = xs_eval(T, X, e->a, ctx, pos, size), b = xs_eval(T, X, e->b, ctx, pos, size);
        if (e->op >= Y_EQ && e->op <= Y_GE) r = tv_bool(tv_cmp(e->op, &a, &b));
        else {
            double x = tv_tonum(&a), y = tv_tonum(&b), v;
            switch (e->op) {
            case Y_ADD: v = x + y; break;
            case Y_SUB: v = x - y; break;
            case Y_MUL: v = x * y; break;
            case Y_DIV: v = x / y; break;
            default: v = fmod(x, y); break;
            }
            r = tv_num(v);
        }
        tv_free(&a); tv_free(&b);
        return r;
    }
    }
}
static tval xs_evalx(xt *T, xexp *X, xn *ctx, int pos, int size) { return xs_eval(T, X, X->e, ctx, pos, size); }
static char *xs_evalstr(xt *T, xexp *X, xn *ctx, int pos, int size)
{
    tval v = xs_evalx(T, X, ctx, pos, size);
    char *s = tv_tostr(&v);
    tv_free(&v);
    return s;
}

/* ---------------------------------------------------------------- variables, keys, document(), extension functions */
static void run_body(xt *T, xi *b, xn *ctx, int pos, int size);
static tval glob_value(xt *T, int g);
static tval var_value(xt *T, const char *uri, const char *local)
{
    for (int k = T->nv - 1; k >= 0; k--)
        if (!strcmp(T->vars[k].uri, uri) && !strcmp(T->vars[k].local, local)) return tv_copy(&T->vars[k].v);
    int best = -1;
    for (int k = 0; k < T->S->nglobs; k++)
        if (!strcmp(T->S->globs[k].name.uri, uri) && !strcmp(T->S->globs[k].name.local, local) && (best < 0 || T->S->globs[k].prec > T->S->globs[best].prec)) best = k;
    if (best >= 0) return glob_value(T, best);
    return tv_str(sdup(""));
}
static void var_push(xt *T, const char *uri, const char *local, tval v)
{
    if (T->nv == T->cv) { T->cv = T->cv * 2 + 16; T->vars = realloc(T->vars, sizeof(xvar) * (size_t)T->cv); }
    T->vars[T->nv].uri = sdup(uri); T->vars[T->nv].local = sdup(local); T->vars[T->nv].v = v;
    T->nv++;
}
static void var_pop(xt *T, int to)
{
    while (T->nv > to) { T->nv--; free(T->vars[T->nv].uri); free(T->vars[T->nv].local); tv_free(&T->vars[T->nv].v); }
}
static tval var_def(xt *T, xi *v, xn *ctx, int pos, int size)   /* the value of xsl:variable / xsl:param / xsl:with-param */
{
    if (v->sel) return xs_evalx(T, v->sel, ctx, pos, size);
    if (!v->nk) return tv_str(sdup(""));
    xn *d = rtf_new(T);
    xn *save = T->out;
    T->out = d;
    run_body(T, v, ctx, pos, size);
    T->out = save;
    tval r; memset(&r, 0, sizeof r); r.t = TV_RTF; r.rtf = d;
    return r;
}
static tval glob_value(xt *T, int g)
{
    if (T->gstate[g] == 2) return tv_copy(&T->gv[g]);
    if (T->gstate[g] == 1) {
        char m[400]; snprintf(m, sizeof m, "Circular reference to variable or parameter '%s'.", T->S->globs[g].name.local);
        xs_raise(m, 1);
        return tv_str(sdup(""));
    }
    T->gstate[g] = 1;
    tval v;
    int found = 0;
    if (T->S->globs[g].isparam)
        for (int k = 0; k < T->nparams; k++)
            if (!strcmp(T->params[k].uri, T->S->globs[g].name.uri) && !strcmp(T->params[k].local, T->S->globs[g].name.local)) { v = tv_copy(&T->params[k].v); found = 1; break; }
    if (!found) {
        xvar *sv = T->vars; int snv = T->nv, scv = T->cv; xn *scur = T->cur;
        T->vars = 0; T->nv = T->cv = 0; T->cur = T->src;
        v = var_def(T, T->S->globs[g].def, T->src, 1, 1);
        var_pop(T, 0); free(T->vars);
        T->vars = sv; T->nv = snv; T->cv = scv; T->cur = scur;
    }
    T->gv[g] = v; T->gstate[g] = 2;
    return tv_copy(&T->gv[g]);
}
static int pat_match(xt *T, xexp *X, ye *e, xn *n);
static tval key_lookup(xt *T, xexp *X, ye *e, const char *qn, tval *val, xn *ctx)
{
    tval r = tv_set();
    char *loc = 0; int bad;
    char *u = qn_resolve(T, X, e, qn, &loc, &bad);
    if (bad) return r;
    int any = 0;
    for (int k = 0; k < T->S->nkeys; k++) if (!strcmp(T->S->keys[k].name.uri, u) && !strcmp(T->S->keys[k].name.local, loc)) any = 1;
    if (!any) {
        char m[600]; snprintf(m, sizeof m, "A reference to key '%s' cannot be resolved.  An xsl:key instruction of this name must be declared at the top-level of the stylesheet.", qn);
        xs_raise(m, 1);
        free(u); free(loc);
        return r;
    }
    xn *d = root_of(ctx);
    /* the index of this key in this document */
    xkeyidx *ix = 0;
    int kid = -1;
    for (int k = 0; k < T->S->nkeys; k++) if (!strcmp(T->S->keys[k].name.uri, u) && !strcmp(T->S->keys[k].name.local, loc)) { kid = k; break; }
    for (int k = 0; k < T->nkidx; k++) if (T->kidx[k].key == kid && T->kidx[k].doc == d) ix = &T->kidx[k];
    if (!ix) {
        T->kidx = realloc(T->kidx, sizeof(xkeyidx) * (size_t)(T->nkidx + 1));
        ix = &T->kidx[T->nkidx++];
        memset(ix, 0, sizeof *ix); ix->key = kid; ix->doc = d;
        nset all = { 0 };
        set_add(&all, d);
        desc_nodes(T, d, &all);
        int na = all.n;
        for (int j = 0; j < na; j++) if (all.v[j]->type == XN_ELEMENT) for (int i = 0; i < all.v[j]->na; i++) if (!is_nsattr(all.v[j]->attrs[i])) set_add(&all, all.v[j]->attrs[i]);
        set_sort(&all);
        for (int j = 0; j < all.n && !vb_errpend; j++) {
            for (int k = 0; k < T->S->nkeys && !vb_errpend; k++) {
                xkey *K = &T->S->keys[k];
                if (strcmp(K->name.uri, u) || strcmp(K->name.local, loc)) continue;
                xexp mx = { K->match, K->matcht, K->el }, ux = { K->use, K->uset, K->el };
                if (!pat_match(T, &mx, K->match, all.v[j])) continue;
                tval uv = xs_eval(T, &ux, K->use, all.v[j], 1, 1);
                int cnt = uv.t == TV_SET ? uv.s.n : 1;
                for (int i = 0; i < cnt; i++) {
                    char *s = uv.t == TV_SET ? sv_node(uv.s.v[i]) : tv_tostr(&uv);
                    ix->nodes = realloc(ix->nodes, sizeof(xn *) * (size_t)(ix->n + 1)); ix->vals = realloc(ix->vals, sizeof(char *) * (size_t)(ix->n + 1));
                    ix->nodes[ix->n] = all.v[j]; ix->vals[ix->n] = s; ix->n++;
                }
                tv_free(&uv);
            }
        }
        free(all.v);
    }
    int cnt = val->t == TV_SET ? val->s.n : 1;
    for (int i = 0; i < cnt; i++) {
        char *s = val->t == TV_SET ? sv_node(val->s.v[i]) : tv_tostr(val);
        for (int k = 0; k < ix->n; k++) if (!strcmp(ix->vals[k], s) && !set_has(&r.s, ix->nodes[k])) set_add(&r.s, ix->nodes[k]);
        free(s);
    }
    set_sort(&r.s);
    free(u); free(loc);
    return r;
}
static char *url_join(const char *base, const char *rel)
{
    if (!base || !*base || strchr(rel, ':') || rel[0] == '/' || rel[0] == '\\') return sdup(rel);
    const char *s1 = strrchr(base, '/'), *s2 = strrchr(base, '\\');
    const char *s = s1 > s2 ? s1 : s2;
    if (!s) return sdup(rel);
    sb b = { 0 }; sb_addn(&b, base, (int)(s - base) + 1); sb_add(&b, rel);
    return b.p;
}
static tval doc_func(xt *T, xexp *X, ye *e, tval *a, int n, xn *ctx)
{
    (void)ctx; (void)e;
    tval r = tv_set();
    if (T->S->ver >= 60 && !T->S->allowdoc) { xs_raise("Operation aborted: AllowDocumentFunction constraint violated.", 1); return r; }
    xn *sheet = X && X->scope ? root_of(X->scope) : T->S->doc;
    const char *base = sheet->d && sheet->d->url ? sheet->d->url : "";
    if (n > 1 && a[1].t == TV_SET && a[1].s.n) { xn *bd = root_of(a[1].s.v[0]); if (bd->d && bd->d->url) base = bd->d->url; }
    int cnt = a[0].t == TV_SET ? a[0].s.n : 1;
    for (int i = 0; i < cnt; i++) {
        char *uri = a[0].t == TV_SET ? sv_node(a[0].s.v[i]) : tv_tostr(&a[0]);
        const char *b = base;
        if (a[0].t == TV_SET && n < 2) { xn *bd = root_of(a[0].s.v[i]); if (bd->d && bd->d->url) b = bd->d->url; }
        if (!*uri) { if (!set_has(&r.s, sheet)) set_add(&r.s, sheet); free(uri); continue; }
        char *full = url_join(b, uri);
        xn *found = 0;
        for (int k = 0; k < T->ndocs; k++) if (T->docs[k]->d && T->docs[k]->d->url && !strcmp(T->docs[k]->d->url, full)) found = T->docs[k];
        if (!found) {
            xn *d = (xn *)vb_onew(T->S->ver >= 60 ? &vb_cls_xml_document60 : &vb_cls_xml_document30);
            vb_oaddref((vbobj)d);
            d->d->async = 0;
            if (doc_load_file(d, full)) { xs_docrank(d); found = d; }
            vb_orelease((vbobj)d);
        }
        if (found && !set_has(&r.s, found)) set_add(&r.s, found);
        free(full); free(uri);
    }
    set_sort(&r.s);
    return r;
}
static vbvar tv_to_variant(tval *v)
{
    switch (v->t) {
    case TV_SET: return list_of_set(&v->s, 0);
    case TV_RTF: { nset s = { &v->rtf, 1, 1 }; return list_of_set(&s, 0); }
    case TV_NUM: return vb_v_d(v->num);
    case TV_BOOL: return vb_v_bool(v->num ? -1 : 0);
    default: return vstr(v->str ? v->str : "");
    }
}
static tval variant_to_tv(vbvar v)
{
    int vt = v.vt & 0xFFF;
    if (vt == VT_EMPTY || vt == VT_NULL) return tv_str(sdup(""));
    if (vt == VT_BOOL) return tv_bool(v.u.i != 0);
    if (vt == VT_I2 || vt == VT_I4 || vt == VT_UI1 || vt == VT_R4 || vt == VT_R8 || vt == VT_CY || vt == VT_DECIMAL) return tv_num(vb_v2d(v));
    if (vt == VT_DISPATCH && v.u.o) {
        vbobj o = vb_oid(v.u.o);
        tval r = tv_set();
        if (o && (o->cls == &vb_cls_xml_nodelist || o->cls == &vb_cls_xml_selection)) {
            xlist *l = (xlist *)o;
            for (int k = 0; k < xlist_len(l); k++) set_add(&r.s, xlist_at(l, k));
            set_sort(&r.s);
            return r;
        }
        if (o && is_node_class(o->cls)) { set_add(&r.s, (xn *)o); return r; }
        free(r.s.v);
    }
    vbs s = vb_v2s(v);
    if (vb_errpend) return tv_str(sdup(""));
    return tv_str(sdup(vb_stoutf8(s)));
}
static vbobj script_control(xt *T, const char *uri);
static tval ext_call(xt *T, xexp *X, ye *e, tval *a, int n)
{
    (void)X;
    vbvar *argv = calloc((size_t)(n + 2), sizeof(vbvar));
    vbobj obj = 0;
    for (int k = 0; k < T->nobjs; k++) if (!strcmp(T->objs[k].uri, e->uri)) obj = T->objs[k].obj;
    vbvar res;
    if (obj) {
        for (int k = 0; k < n; k++) argv[k] = tv_to_variant(&a[k]);
        char *low = sdup(e->local);              /* (the members of the runtime: lower case names) */
        for (char *q = low; *q; q++) *q = (char)tolower((unsigned char)*q);
        if (!strncmp(low, "get-", 4)) res = vb_late_o(obj, low + 4, VBM_GET, n, argv);
        else if (!strncmp(low, "put-", 4)) res = vb_late_o(obj, low + 4, VBM_LET, n, argv);
        else res = vb_late_o(obj, low, VBM_GET, n, argv);
        free(low);
    } else {
        vbobj sc = script_control(T, e->uri);
        if (!sc) {
            free(argv);
            if (!vb_errpend) { char m[600]; snprintf(m, sizeof m, "Namespace '%s' does not contain any functions.", e->uri); xs_raise(m, 1); }
            return tv_str(sdup(""));
        }
        /* fn(arguments) through Eval: the values as literals of the language, the objects (node-sets) through
           AddObject (Run of the Script Control of Wine takes no arguments for JScript; Eval does) */
        int vbs = 1;
        for (int k = 0; k < T->S->nscripts; k++)
            if (!strcmp(T->S->scripts[k].uri, e->uri)) vbs = !strcasecmp(T->S->scripts[k].lang, "VBScript") || !strcasecmp(T->S->scripts[k].lang, "VBS");
        static int nobj;
        sb ex = { 0 }; sb_add(&ex, e->local); sb_addc(&ex, '(');
        for (int k = 0; k < n && !vb_errpend; k++) {
            if (k) sb_add(&ex, ", ");
            tval *v = &a[k];
            if (v->t == TV_NUM) { char t[64]; if (isnan(v->num)) sb_add(&ex, vbs ? "0" : "NaN"); else { snprintf(t, sizeof t, "%.17g", v->num); sb_add(&ex, t); } }
            else if (v->t == TV_BOOL) sb_add(&ex, v->num ? (vbs ? "True" : "true") : (vbs ? "False" : "false"));
            else if (v->t == TV_STR) {
                const char *p = v->str ? v->str : "";
                if (vbs) {
                    sb_addc(&ex, '"');
                    for (; *p; p++) {
                        if (*p == '"') sb_add(&ex, "\"\"");
                        else if (*p == '\n' || *p == '\r') { char t[32]; snprintf(t, sizeof t, "\" & Chr(%d) & \"", *p); sb_add(&ex, t); }
                        else sb_addc(&ex, *p);
                    }
                    sb_addc(&ex, '"');
                } else {
                    sb_addc(&ex, '\'');
                    for (; *p; p++) {
                        if (*p == '\'' || *p == '\\') { sb_addc(&ex, '\\'); sb_addc(&ex, *p); }
                        else if (*p == '\n') sb_add(&ex, "\\n");
                        else if (*p == '\r') sb_add(&ex, "\\r");
                        else sb_addc(&ex, *p);
                    }
                    sb_addc(&ex, '\'');
                }
            } else {                             /* a node-set: an object of the script */
                char nm[32]; snprintf(nm, sizeof nm, "lbxslarg%d", ++nobj);
                vbvar args2[2]; args2[0] = vstr(nm); args2[1] = tv_to_variant(v);
                vb_late_o(sc, "addobject", VBM_METHOD, 2, args2);
                sb_add(&ex, nm);
            }
        }
        sb_addc(&ex, ')');
        if (!vb_errpend) { argv[0] = vstr(ex.p); res = vb_late_o(sc, "eval", VBM_GET, 1, argv); }
        else res = vb_v_empty();
        sb_free(&ex);
    }
    free(argv);
    if (vb_errpend) return tv_str(sdup(""));
    return variant_to_tv(res);
}
static vbobj script_control(xt *T, const char *uri)
{
    for (int k = 0; k < T->nscs; k++) if (!strcmp(T->scs[k].uri, uri)) return T->scs[k].obj;
    sb code = { 0 }; sb_add(&code, "");
    const char *lang = 0;
    for (int k = 0; k < T->S->nscripts; k++) if (!strcmp(T->S->scripts[k].uri, uri)) { lang = T->S->scripts[k].lang; sb_add(&code, T->S->scripts[k].code); sb_add(&code, "\n"); }
    if (!lang) { sb_free(&code); return 0; }
    vbobj sc = vb_createobject(vb_sfromutf8("MSScriptControl.ScriptControl"), vb_v_empty());
    if (!sc || vb_errpend) { sb_free(&code); return 0; }
    vb_oaddref(sc);
    vbvar v = vstr(!strcasecmp(lang, "javascript") ? "JScript" : lang);
    vb_late_o(sc, "language", VBM_LET, 1, &v);
    if (!vb_errpend) { vbvar c = vstr(code.p); vb_late_o(sc, "addcode", VBM_METHOD, 1, &c); }
    sb_free(&code);
    T->scs = realloc(T->scs, sizeof(xextobj) * (size_t)(T->nscs + 1));
    T->scs[T->nscs].uri = sdup(uri); T->scs[T->nscs].obj = sc; T->nscs++;
    return vb_errpend ? 0 : sc;
}

/* ---------------------------------------------------------------- patterns */
static int step_matches(xt *T, xexp *X, ye *s, xn *n)   /* n is one of the nodes of step s from its parent */
{
    int axis = s->axis == AX_ATTR ? AX_ATTR : AX_CHILD;
    if (s->axis == AX_SELF || s->axis == AX_DESCSELF) axis = AX_CHILD;
    if (axis == AX_CHILD && (n->type == XN_ATTRIBUTE || !parent_of(n))) return 0;
    if (axis == AX_ATTR && n->type != XN_ATTRIBUTE) return 0;
    if (!ye_test(s, n, axis)) return 0;
    if (!s->npreds) return 1;
    xn *p = parent_of(n);
    if (!p) { nset c = { 0 }; set_add(&c, n); preds_apply(T, X, s->preds, s->npreds, &c); int r = c.n > 0; free(c.v); return r; }
    nset a = { 0 }, c = { 0 };
    axis_nodes(T, axis, p, &a);
    for (int k = 0; k < a.n; k++) if (ye_test(s, a.v[k], axis)) set_add(&c, a.v[k]);
    free(a.v);
    preds_apply(T, X, s->preds, s->npreds, &c);
    int r = set_has(&c, n);
    free(c.v);
    return r;
}
static int is_dos(ye *e) { return e && e->op == Y_STEP && e->axis == AX_DESCSELF && e->test == YT_NODE && !e->npreds; }
static int pat_match(xt *T, xexp *X, ye *e, xn *n)
{
    if (vb_errpend || !e) return 0;
    switch (e->op) {
    case Y_UNION: return pat_match(T, X, e->a, n) || pat_match(T, X, e->b, n);
    case Y_ROOT: return n->type == XN_DOCUMENT || (n->type == XN_FRAGMENT && !n->parent);
    case Y_CTX: return 1;
    case Y_FUNC: {                               /* id(...), key(...) */
        tval v = xs_eval(T, X, e, n, 1, 1);
        int r = v.t == TV_SET && set_has(&v.s, n);
        tv_free(&v);
        return r;
    }
    case Y_PATH: {
        ye *st = e->b;
        if (is_dos(st)) return 0;
        if (!step_matches(T, X, st, n)) return 0;
        xn *p = parent_of(n);
        ye *L = e->a;
        if (L->op == Y_CTX) return 1;
        if (L->op == Y_PATH && is_dos(L->b)) {   /* //: some ancestor */
            ye *L2 = L->a;
            if (L2->op == Y_CTX) return 1;
            for (xn *q = p; q; q = parent_of(q)) if (pat_match(T, X, L2, q)) return 1;
            return 0;
        }
        return p ? pat_match(T, X, L, p) : 0;
    }
    default: return 0;
    }
}
static double default_prio(ye *e)                /* one alternative */
{
    if (e->op == Y_PATH && e->a->op == Y_CTX && e->b->op == Y_STEP && !e->b->npreds && (e->b->axis == AX_CHILD || e->b->axis == AX_ATTR)) {
        ye *s = e->b;
        if (s->test == YT_NAME || (s->test == YT_PI && s->s)) return 0;
        if (s->test == YT_NSANY) return -0.25;
        return -0.5;
    }
    return 0.5;
}

/* ---------------------------------------------------------------- the compiler of the stylesheet */
typedef struct {
    xsheet *S;
    int prec;                                    /* the import precedence of the module being read */
    int pos;                                     /* the order of the templates */
    char *err;                                   /* the first error */
    qname *lv; int nlv;                          /* the local variables in scope */
    int fwd;                                     /* forwards-compatible (version > 1.0) */
} xcomp;
static int is_xsl(xn *e, const char *local) { return e->type == XN_ELEMENT && e->uri && !strcmp(e->uri, XSL_NS) && (!local || !strcmp(local_of(e->name), local)); }
static const char *xattr(xn *e, const char *name) { int k = attr_find(e, name); return k >= 0 ? e->attrs[k]->value : 0; }
static void c_err(xcomp *C, const char *text) { if (!C->err) C->err = sdup(text); }
static void c_errf(xcomp *C, const char *fmt, const char *a)
{
    char m[1000]; snprintf(m, sizeof m, fmt, a);
    sb b = { 0 }; sb_add(&b, m); sb_add(&b, "\r\n");
    c_err(C, b.p); sb_free(&b);
}
static int c_req(xcomp *C, xn *e, const char *attr)
{
    if (xattr(e, attr)) return 1;
    c_errf(C, "Required attribute '%s' is missing.", attr);
    return 0;
}
static xexp *c_expr(xcomp *C, xn *el, const char *text, int needset)
{
    if (!text || C->err) return 0;
    char *err = 0;
    ye *e = xs_parse(C->S, el, text, (int)strlen(text), &err, 0, 0);
    if (!e) { c_err(C, err); free(err); return 0; }
    if (needset && e->stype != ST_SET && e->stype != ST_ANY) {
        xexp tmp = { e, (char *)text, el };
        xp P; memset(&P, 0, sizeof P);
        P.emsg = sdup(xs_ver >= 60 ? "Expression must evaluate to a node-set." : "Expression does not return a DOM node.");
        P.eb = 0; P.ee = (int)strlen(text);
        char *t = xp_errtext(&P, text, 0);
        c_err(C, t); free(t); free(P.emsg);
        (void)tmp;
        ye_free(e);
        return 0;
    }
    xexp *x = calloc(1, sizeof(xexp));
    x->e = e; x->text = sdup(text); x->scope = el;
    return x;
}
/* the variables an expression uses: each must be in scope */
static int c_var_known(xcomp *C, const char *uri, const char *local)
{
    for (int k = 0; k < C->nlv; k++) if (!strcmp(C->lv[k].uri, uri) && !strcmp(C->lv[k].local, local)) return 1;
    for (int k = 0; k < C->S->nglobs; k++) if (!strcmp(C->S->globs[k].name.uri, uri) && !strcmp(C->S->globs[k].name.local, local)) return 1;
    return 0;
}
static void c_check_vars(xcomp *C, ye *e)
{
    if (!e || C->err) return;
    if (e->op == Y_VAR && e->uri && !c_var_known(C, e->uri, e->local)) {
        c_errf(C, "A reference to variable or parameter '%s' cannot be resolved.  The variable or parameter may not be defined, or it may not be in scope.", e->s);
        return;
    }
    c_check_vars(C, e->a); c_check_vars(C, e->b);
    for (int k = 0; k < e->nargs; k++) c_check_vars(C, e->args[k]);
    for (int k = 0; k < e->npreds; k++) c_check_vars(C, e->preds[k]);
}
static void c_check_xvars(xcomp *C, xexp *x) { if (x) c_check_vars(C, x->e); }
static xavt *c_avt(xcomp *C, xn *el, const char *text)
{
    if (!text || C->err) return 0;
    xavt *a = calloc(1, sizeof(xavt));
    a->whole = sdup(text);
    sb lit = { 0 }; sb_add(&lit, "");
    int n = (int)strlen(text);
    for (int i = 0; i < n;) {
        char c = text[i];
        if (c == '{' && i + 1 < n && text[i + 1] == '{') { sb_addc(&lit, '{'); i += 2; continue; }
        if (c == '}' && i + 1 < n && text[i + 1] == '}') { sb_addc(&lit, '}'); i += 2; continue; }
        if (c == '}') {
            xp P; memset(&P, 0, sizeof P); P.emsg = sdup("Unexpected token '}'."); P.eb = i; P.ee = i + 1;
            char *t = xp_errtext(&P, text, 0); c_err(C, t); free(t); free(P.emsg);
            break;
        }
        if (c == '{') {
            int j = i + 1; char q = 0;
            while (j < n && (q || text[j] != '}')) { if (q) { if (text[j] == q) q = 0; } else if (text[j] == '\'' || text[j] == '"') q = text[j]; j++; }
            char *err = 0;
            ye *e = xs_parse(C->S, el, text + i + 1, j - i - 1, &err, text, i + 1);
            if (!e) { c_err(C, err); free(err); break; }
            a->lit = realloc(a->lit, sizeof(char *) * (size_t)(a->n + 1)); a->ex = realloc(a->ex, sizeof(xexp *) * (size_t)(a->n + 1));
            a->lit[a->n] = sdup(lit.p); lit.n = 0; lit.p[0] = 0;
            xexp *x = calloc(1, sizeof(xexp)); x->e = e; x->text = sdupn(text + i + 1, j - i - 1); x->scope = el;
            a->ex[a->n] = x; a->n++;
            i = j + 1;
            continue;
        }
        sb_addc(&lit, c); i++;
    }
    a->lit = realloc(a->lit, sizeof(char *) * (size_t)(a->n + 1)); a->ex = realloc(a->ex, sizeof(xexp *) * (size_t)(a->n + 1));
    a->lit[a->n] = sdup(lit.p); a->ex[a->n] = 0;
    sb_free(&lit);
    for (int k = 0; k < a->n; k++) c_check_xvars(C, a->ex[k]);
    return a;
}
static char *avt_eval(xt *T, xavt *a, xn *ctx, int pos, int size)
{
    sb b = { 0 }; sb_add(&b, "");
    for (int k = 0; k <= a->n; k++) {
        sb_add(&b, a->lit[k]);
        if (k < a->n && a->ex[k]) { char *s = xs_evalstr(T, a->ex[k], ctx, pos, size); sb_add(&b, s); free(s); }
    }
    return b.p;
}
static int c_qname(xcomp *C, xn *el, const char *qn, qname *out)   /* a QName of an attribute of the stylesheet */
{
    const char *c = strchr(qn, ':');
    if (!c) { out->uri = sdup(""); out->local = sdup(qn); return 1; }
    char *pf = sdupn(qn, (int)(c - qn));
    const char *u = scope_ns(el, pf);
    if (!u) { c_errf(C, "Reference to undeclared namespace prefix: '%s'.", pf); free(pf); return 0; }
    free(pf);
    out->uri = sdup(u); out->local = sdup(c + 1);
    return 1;
}
static xi *xi_new(int k, xn *el) { xi *i = calloc(1, sizeof(xi)); i->k = k; i->el = el; return i; }
static void xi_add(xi *p, xi *c) { p->kids = realloc(p->kids, sizeof(xi *) * (size_t)(p->nk + 1)); p->kids[p->nk++] = c; }
static void c_body(xcomp *C, xi *dst, xn *el, int marks);
static int elem_available(const char *uri, const char *local)
{
    static const char *instr[] = { "apply-imports", "apply-templates", "attribute", "call-template", "choose", "comment", "copy", "copy-of",
        "element", "fallback", "for-each", "if", "message", "number", "processing-instruction", "text", "value-of", "variable", 0 };
    static const char *top[] = { "template", "sort", "output", "key", "attribute-set", "decimal-format", "import", "include",
        "namespace-alias", "param", "preserve-space", "strip-space", "stylesheet", "transform", "when", "otherwise", "with-param", 0 };
    if (!strcmp(uri, XSL_NS)) {
        for (int k = 0; instr[k]; k++) if (!strcmp(instr[k], local)) return 1;
        if (xs_ver < 60) for (int k = 0; top[k]; k++) if (!strcmp(top[k], local)) return 1;
        return 0;
    }
    if (!strcmp(uri, MSXSL_NS) && !strcmp(local, "script")) return xs_ver < 60;
    return 0;
}
/* the namespaces a literal element of the stylesheet copies (in scope, the XSLT one and the excluded ones left out) */
static int ns_excluded(xcomp *C, xn *el, const char *uri)
{
    (void)C;
    if (!strcmp(uri, XSL_NS)) return 1;
    for (xn *p = el; p && p->type == XN_ELEMENT; p = p->parent) {
        const char *ex = is_xsl(p, "stylesheet") || is_xsl(p, "transform") ? xattr(p, "exclude-result-prefixes") : xattr(p, "xsl:exclude-result-prefixes");
        const char *ee = is_xsl(p, "stylesheet") || is_xsl(p, "transform") ? xattr(p, "extension-element-prefixes") : xattr(p, "xsl:extension-element-prefixes");
        for (int w = 0; w < 2; w++) {
            const char *list = w ? ee : ex;
            if (!list) continue;
            for (const char *q = list; *q;) {
                while (*q && is_ws((unsigned char)*q)) q++;
                const char *e = q; while (*e && !is_ws((unsigned char)*e)) e++;
                if (e > q) {
                    char *pf = sdupn(q, (int)(e - q));
                    const char *u = scope_ns(p, !strcmp(pf, "#default") ? "" : pf);
                    if (u && !strcmp(u, uri)) { free(pf); return 1; }
                    free(pf);
                }
                q = e;
            }
        }
    }
    return 0;
}
static void c_nscopy(xcomp *C, xi *li, xn *el)
{
    /* nearest declaration of each prefix wins; the outer ones first */
    xn *chain[256]; int nc = 0;
    for (xn *p = el; p && p->type == XN_ELEMENT && nc < 256; p = p->parent) chain[nc++] = p;
    for (int i = nc - 1; i >= 0; i--) {
        xn *p = chain[i];
        for (int k = 0; k < p->na; k++) {
            xn *a = p->attrs[k];
            if (!is_nsattr(a)) continue;
            const char *pf = a->name[5] == ':' ? a->name + 6 : "";
            int j;
            for (j = 0; j < li->nns; j++) if (!strcmp(li->nss[j].pfx, pf)) break;
            if (j < li->nns) { free(li->nss[j].uri); li->nss[j].uri = sdup(a->value); continue; }
            li->nss = realloc(li->nss, sizeof(nsdecl) * (size_t)(li->nns + 1));
            li->nss[li->nns].pfx = sdup(pf); li->nss[li->nns].uri = sdup(a->value); li->nns++;
        }
    }
    int o = 0;
    for (int j = 0; j < li->nns; j++) {
        if (!*li->nss[j].uri || ns_excluded(C, el, li->nss[j].uri)) { free(li->nss[j].pfx); free(li->nss[j].uri); continue; }
        li->nss[o++] = li->nss[j];
    }
    li->nns = o;
}
static void c_sets(xcomp *C, xi *x, xn *el, const char *list)
{
    if (!list) return;
    for (const char *q = list; *q;) {
        while (*q && is_ws((unsigned char)*q)) q++;
        const char *e = q; while (*e && !is_ws((unsigned char)*e)) e++;
        if (e > q) {
            char *n = sdupn(q, (int)(e - q));
            x->sets = realloc(x->sets, sizeof(qname) * (size_t)(x->nsets + 1));
            if (c_qname(C, el, n, &x->sets[x->nsets])) x->nsets++;
            free(n);
        }
        q = e;
    }
}
static void lv_push(xcomp *C, qname n) { C->lv = realloc(C->lv, sizeof(qname) * (size_t)(C->nlv + 1)); C->lv[C->nlv].uri = sdup(n.uri); C->lv[C->nlv].local = sdup(n.local); C->nlv++; }
static void lv_pop(xcomp *C, int to) { while (C->nlv > to) { C->nlv--; free(C->lv[C->nlv].uri); free(C->lv[C->nlv].local); } }
static xi *c_instr(xcomp *C, xn *e, xn *parent, int *sortok);
static int ws_preserved(xn *t)                    /* a text node of the stylesheet in xml:space="preserve" */
{
    for (xn *p = t->parent; p && p->type == XN_ELEMENT; p = p->parent) {
        int k = attr_find(p, "xml:space");
        if (k >= 0) return !strcmp(p->attrs[k]->value, "preserve");
    }
    return 0;
}
static int lit_mixed(xn *el)                      /* a literal element with text of its own: no line breaks in it */
{
    for (int k = 0; k < el->nk; k++) if ((el->kids[k]->type == XN_TEXT || el->kids[k]->type == XN_CDATA) && !all_ws(el->kids[k]->value)) return 1;
    return 0;
}
/* the content of an element of the stylesheet: instructions, literal elements, text; marks: the white space it dropped
   becomes a mark of the result (MSXML writes a line break there when it indents) */
static void c_body(xcomp *C, xi *dst, xn *el, int marks)
{
    int mark = C->nlv, leading = 1, pending = 0;
    int istpl = is_xsl(el, "template"), isfe = is_xsl(el, "for-each");
    if (marks && (!el->uri || strcmp(el->uri, XSL_NS)) && lit_mixed(el)) marks = 0;
    for (int k = 0; k < el->nk && !C->err; k++) {
        xn *c = el->kids[k];
        if (c->wsbefore) pending = 1;
        if (c->type == XN_TEXT || c->type == XN_CDATA) {
            if (c->type == XN_TEXT && all_ws(c->value) && !ws_preserved(c)) { pending = 1; continue; }
            if (marks && pending) xi_add(dst, xi_new(I_WSM, c));
            pending = 0;
            xi *t = xi_new(I_TEXT, c); t->text = sdup(c->value ? c->value : "");
            xi_add(dst, t); leading = 0;
            continue;
        }
        if (c->type != XN_ELEMENT) continue;
        int isparam = is_xsl(c, "param"), issort = is_xsl(c, "sort");
        if (leading && ((istpl && isparam) || (isfe && issort))) {
            pending = 0;
            int so = 1;
            xi *i = c_instr(C, c, el, &so);
            if (i && i->k == I_SORT) { dst->sorts = realloc(dst->sorts, sizeof(xi *) * (size_t)(dst->nsorts + 1)); dst->sorts[dst->nsorts++] = i; }
            else if (i) xi_add(dst, i);
            continue;
        }
        if (issort || isparam) { c_errf(C, "Keyword %s may not be used here.", c->name); break; }
        leading = 0;
        if (marks && pending) xi_add(dst, xi_new(I_WSM, c));
        pending = 0;
        int so = 0;
        xi *i = c_instr(C, c, el, &so);
        if (i) xi_add(dst, i);
    }
    if (el->wsend) pending = 1;
    if (marks && pending) xi_add(dst, xi_new(I_WSM, el));
    lv_pop(C, mark);
}
static void c_withparams(xcomp *C, xi *x, xn *e, int sortsok)
{
    for (int k = 0; k < e->nk && !C->err; k++) {
        xn *c = e->kids[k];
        if (c->type != XN_ELEMENT) continue;
        if (is_xsl(c, "with-param")) {
            if (!c_req(C, c, "name")) return;
            xi *w = xi_new(I_WITHPARAM, c);
            qname q; if (!c_qname(C, c, xattr(c, "name"), &q)) return;
            w->uri = q.uri; w->local = q.local;
            for (int j = 0; j < x->nparams; j++)
                if (!strcmp(x->params[j]->uri, q.uri) && !strcmp(x->params[j]->local, q.local) && xs_ver >= 60) {
                    c_errf(C, "Parameter '%s' cannot be defined more than once within the same xsl:call-template or xsl:apply-templates instruction.", xattr(c, "name"));
                    return;
                }
            w->sel = c_expr(C, c, xattr(c, "select"), 0); c_check_xvars(C, w->sel);
            if (!w->sel) c_body(C, w, c, 0);
            x->params = realloc(x->params, sizeof(xi *) * (size_t)(x->nparams + 1)); x->params[x->nparams++] = w;
        } else if (sortsok && is_xsl(c, "sort")) {
            int dummy = 1;
            xi *s = c_instr(C, c, e, &dummy);
            if (s) { x->sorts = realloc(x->sorts, sizeof(xi *) * (size_t)(x->nsorts + 1)); x->sorts[x->nsorts++] = s; }
        } else {
            char m[400]; snprintf(m, sizeof m, "Keyword %s may not be used here.", c->name);
            c_errf(C, "%s", m);
            return;
        }
    }
}
static xi *c_instr(xcomp *C, xn *e, xn *parent, int *sortok)
{
    if (C->err) return 0;
    if (!e->uri || strcmp(e->uri, XSL_NS)) {
        if (e->uri && !strcmp(e->uri, MSXSL_NS) && !strcmp(local_of(e->name), "script")) { c_errf(C, "Keyword %s may not be used here.", e->name); return 0; }
        /* a literal result element */
        xi *li = xi_new(I_LITEL, e);
        li->qn = sdup(e->name); li->uri = sdup(e->uri ? e->uri : ""); li->local = sdup(local_of(e->name));
        c_nscopy(C, li, e);
        for (int k = 0; k < e->na && !C->err; k++) {
            xn *a = e->attrs[k];
            if (is_nsattr(a)) continue;
            if (a->uri && !strcmp(a->uri, XSL_NS)) {
                if (!strcmp(local_of(a->name), "use-attribute-sets")) c_sets(C, li, e, a->value);
                continue;
            }
            li->attrs = realloc(li->attrs, sizeof(*li->attrs) * (size_t)(li->na + 1));
            li->attrs[li->na].qn = sdup(a->name); li->attrs[li->na].uri = sdup(a->uri ? a->uri : ""); li->attrs[li->na].local = sdup(local_of(a->name));
            li->attrs[li->na].v = c_avt(C, e, a->value);
            li->na++;
        }
        c_body(C, li, e, 1);
        return li;
    }
    const char *nm = local_of(e->name);
    xi *x = 0;
    if (!strcmp(nm, "apply-templates")) {
        x = xi_new(I_APPLY, e);
        if (xattr(e, "select")) { x->sel = c_expr(C, e, xattr(e, "select"), 1); c_check_xvars(C, x->sel); }
        if (xattr(e, "mode")) { x->hasmode = c_qname(C, e, xattr(e, "mode"), &x->mode); }
        c_withparams(C, x, e, 1);
    } else if (!strcmp(nm, "call-template")) {
        if (!c_req(C, e, "name")) return 0;
        x = xi_new(I_CALL, e);
        qname q; if (!c_qname(C, e, xattr(e, "name"), &q)) return 0;
        x->uri = q.uri; x->local = q.local; x->qn = sdup(xattr(e, "name"));
        c_withparams(C, x, e, 0);
    } else if (!strcmp(nm, "apply-imports")) x = xi_new(I_APPLYIMPORTS, e);
    else if (!strcmp(nm, "for-each")) {
        if (!c_req(C, e, "select")) return 0;
        x = xi_new(I_FOREACH, e);
        x->sel = c_expr(C, e, xattr(e, "select"), 1); c_check_xvars(C, x->sel);
        c_body(C, x, e, 1);
    } else if (!strcmp(nm, "if")) {
        if (!c_req(C, e, "test")) return 0;
        x = xi_new(I_IF, e);
        x->test = c_expr(C, e, xattr(e, "test"), 0); c_check_xvars(C, x->test);
        c_body(C, x, e, 1);
    } else if (!strcmp(nm, "choose")) {
        x = xi_new(I_CHOOSE, e);
        int other = 0, whens = 0;
        for (int k = 0; k < e->nk && !C->err; k++) {
            xn *c = e->kids[k];
            if (c->type != XN_ELEMENT) continue;
            if (is_xsl(c, "when") && !other) {
                if (!c_req(C, c, "test")) return 0;
                xi *w = xi_new(I_WHEN, c); w->test = c_expr(C, c, xattr(c, "test"), 0); c_check_xvars(C, w->test);
                c_body(C, w, c, 1); xi_add(x, w); whens++;
            } else if (is_xsl(c, "otherwise") && !other) {
                if (!whens && xs_ver >= 60) { c_err(C, "xsl:choose must have at least one xsl:when child.\r\n"); return 0; }
                xi *w = xi_new(I_OTHERWISE, c); c_body(C, w, c, 1); xi_add(x, w); other = 1;
            } else { c_errf(C, "Keyword %s may not be used here.", c->name); return 0; }
        }
        if (!whens && !C->err && xs_ver >= 60) { c_err(C, "xsl:choose must have at least one xsl:when child.\r\n"); return 0; }
    } else if (!strcmp(nm, "value-of")) {
        if (!c_req(C, e, "select")) return 0;
        x = xi_new(I_VALUEOF, e);
        x->sel = c_expr(C, e, xattr(e, "select"), 0); c_check_xvars(C, x->sel);
        x->noesc = xattr(e, "disable-output-escaping") && !strcmp(xattr(e, "disable-output-escaping"), "yes");
    } else if (!strcmp(nm, "copy-of")) {
        if (!c_req(C, e, "select")) return 0;
        x = xi_new(I_COPYOF, e);
        x->sel = c_expr(C, e, xattr(e, "select"), 0); c_check_xvars(C, x->sel);
    } else if (!strcmp(nm, "copy")) {
        x = xi_new(I_COPY, e);
        c_sets(C, x, e, xattr(e, "use-attribute-sets"));
        c_body(C, x, e, 1);
    } else if (!strcmp(nm, "element")) {
        if (!c_req(C, e, "name")) return 0;
        x = xi_new(I_ELEMENT, e);
        x->a_name = c_avt(C, e, xattr(e, "name")); x->a_ns = c_avt(C, e, xattr(e, "namespace"));
        c_sets(C, x, e, xattr(e, "use-attribute-sets"));
        c_body(C, x, e, 1);
    } else if (!strcmp(nm, "attribute")) {
        if (!c_req(C, e, "name")) return 0;
        x = xi_new(I_ATTRIBUTE, e);
        x->a_name = c_avt(C, e, xattr(e, "name")); x->a_ns = c_avt(C, e, xattr(e, "namespace"));
        c_body(C, x, e, 0);
    } else if (!strcmp(nm, "comment")) { x = xi_new(I_COMMENT, e); c_body(C, x, e, 0); }
    else if (!strcmp(nm, "processing-instruction")) {
        if (!c_req(C, e, "name")) return 0;
        x = xi_new(I_PI, e); x->a_name = c_avt(C, e, xattr(e, "name")); c_body(C, x, e, 0);
    } else if (!strcmp(nm, "text")) {
        x = xi_new(I_TEXT, e);
        sb b = { 0 }; sb_add(&b, "");
        for (int k = 0; k < e->nk; k++) if (e->kids[k]->type == XN_TEXT || e->kids[k]->type == XN_CDATA) sb_add(&b, e->kids[k]->value);
        x->text = b.p;
        x->noesc = xattr(e, "disable-output-escaping") && !strcmp(xattr(e, "disable-output-escaping"), "yes");
    } else if (!strcmp(nm, "number")) {
        x = xi_new(I_NUMBER, e);
        const char *lv = xattr(e, "level");
        x->level = !lv || !strcmp(lv, "single") ? 0 : !strcmp(lv, "multiple") ? 1 : 2;
        if (xattr(e, "count")) { char *err = 0; x->count = xs_parse(C->S, e, xattr(e, "count"), (int)strlen(xattr(e, "count")), &err, 0, 0); if (!x->count) { c_err(C, err); free(err); return 0; } x->countt = sdup(xattr(e, "count")); }
        if (xattr(e, "from")) { char *err = 0; x->from = xs_parse(C->S, e, xattr(e, "from"), (int)strlen(xattr(e, "from")), &err, 0, 0); if (!x->from) { c_err(C, err); free(err); return 0; } x->fromt = sdup(xattr(e, "from")); }
        x->sel = c_expr(C, e, xattr(e, "value"), 0); c_check_xvars(C, x->sel);
        x->a_fmt = c_avt(C, e, xattr(e, "format") ? xattr(e, "format") : "1");
        x->a_gsep = c_avt(C, e, xattr(e, "grouping-separator")); x->a_gsize = c_avt(C, e, xattr(e, "grouping-size"));
    } else if (!strcmp(nm, "variable") || !strcmp(nm, "param")) {
        if (!c_req(C, e, "name")) return 0;
        x = xi_new(nm[0] == 'v' ? I_VARIABLE : I_PARAM, e);
        qname q; if (!c_qname(C, e, xattr(e, "name"), &q)) return 0;
        x->uri = q.uri; x->local = q.local;
        for (int k = 0; k < C->nlv; k++)
            if (!strcmp(C->lv[k].uri, q.uri) && !strcmp(C->lv[k].local, q.local)) {
                c_errf(C, "Variable or parameter '%s' cannot be defined twice within the same template.", xattr(e, "name"));
                return 0;
            }
        x->sel = c_expr(C, e, xattr(e, "select"), 0); c_check_xvars(C, x->sel);
        if (!x->sel) c_body(C, x, e, 0);
        lv_push(C, q);                           /* (in scope for what follows it: popped at the end of the body) */
    } else if (!strcmp(nm, "message")) {
        x = xi_new(I_MESSAGE, e);
        x->terminate = xattr(e, "terminate") && !strcmp(xattr(e, "terminate"), "yes");
        c_body(C, x, e, 0);
    } else if (!strcmp(nm, "sort")) {
        x = xi_new(I_SORT, e);
        x->sel = c_expr(C, e, xattr(e, "select") ? xattr(e, "select") : ".", 0); c_check_xvars(C, x->sel);
        x->a_order = c_avt(C, e, xattr(e, "order")); x->a_dtype = c_avt(C, e, xattr(e, "data-type"));
        x->a_case = c_avt(C, e, xattr(e, "case-order")); x->a_lang = c_avt(C, e, xattr(e, "lang"));
    } else if (!strcmp(nm, "fallback")) x = xi_new(I_FALLBACK, e);
    else {
        if (C->fwd) {
            char m[600]; snprintf(m, sizeof m, "Keyword %s may not contain %s.\r\n", parent->name, e->name);
            c_err(C, m);
        } else c_errf(C, "Keyword %s may not be used here.", e->name);
        return 0;
    }
    (void)sortok;
    return x;
}

/* ---- the top level */
static void c_add_template(xcomp *C, xn *e, xi *body)
{
    const char *m = xattr(e, "match"), *n = xattr(e, "name"), *md = xattr(e, "mode"), *pr = xattr(e, "priority");
    qname mode = { sdup(""), sdup("") }, name = { 0, 0 };
    if (md) { free(mode.uri); free(mode.local); if (!c_qname(C, e, md, &mode)) return; }
    if (n) {
        if (!c_qname(C, e, n, &name)) return;
        for (int k = 0; k < C->S->nt; k++)
            if (C->S->t[k].hasname && C->S->t[k].prec == C->prec && !strcmp(C->S->t[k].name.uri, name.uri) && !strcmp(C->S->t[k].name.local, name.local)) {
                c_errf(C, "Named template '%s' cannot be defined more than once with the same import precedence.", n);
                return;
            }
    }
    int pos = C->pos++;
    if (!m) {                                    /* a named template */
        C->S->t = realloc(C->S->t, sizeof(xtpl) * (size_t)(C->S->nt + 1));
        xtpl *t = &C->S->t[C->S->nt++]; memset(t, 0, sizeof *t);
        t->prec = C->prec; t->pos = pos; t->mode = mode; t->name = name; t->hasname = 1; t->body = body;
        return;
    }
    char *err = 0;
    ye *pat = xs_parse(C->S, e, m, (int)strlen(m), &err, 0, 0);
    if (!pat) { c_err(C, err); free(err); return; }
    /* each alternative of the union */
    ye *alts[256]; int na = 0;
    ye *stack[256]; int ns = 0; stack[ns++] = pat;
    while (ns && na < 256) {
        ye *x = stack[--ns];
        if (x->op == Y_UNION) { stack[ns++] = x->b; stack[ns++] = x->a; } else alts[na++] = x;
    }
    for (int k = 0; k < na; k++) {
        C->S->t = realloc(C->S->t, sizeof(xtpl) * (size_t)(C->S->nt + 1));
        xtpl *t = &C->S->t[C->S->nt++]; memset(t, 0, sizeof *t);
        t->match = alts[k]; t->matcht = sdup(m); t->hasmatch = 1;
        t->prio = pr ? strtod(pr, 0) : default_prio(alts[k]);
        t->prec = C->prec; t->pos = pos;
        t->mode.uri = sdup(mode.uri); t->mode.local = sdup(mode.local);
        if (n && k == 0) { t->name = name; t->hasname = 1; }
        t->body = body;
    }
    free(mode.uri); free(mode.local);
    /* (the tree of the union stays: its alternatives point into it) */
}
static xn *load_module(xcomp *C, xn *from, const char *href)
{
    const char *base = from->d && from->d->url ? from->d->url : "";
    char *full = url_join(base, href);
    xn *d = (xn *)vb_onew(C->S->ver >= 60 ? &vb_cls_xml_document60 : &vb_cls_xml_document30);
    vb_oaddref((vbobj)d);
    d->d->async = 0; d->d->resolve = from->d ? from->d->resolve : 1;
    int ok = doc_load_file(d, full);
    if (!ok) {
        sb b = { 0 };
        sb_add(&b, d->d->ereason ? d->d->ereason : "");
        sb_add(&b, "Error while parsing \""); sb_add(&b, full); sb_add(&b, "\".\r\n");
        c_err(C, b.p); sb_free(&b);
        vb_orelease((vbobj)d); free(full);
        return 0;
    }
    free(full);
    C->S->docs = realloc(C->S->docs, sizeof(xn *) * (size_t)(C->S->ndocs + 1)); C->S->docs[C->S->ndocs++] = d;
    return d;
}
static void c_module(xcomp *C, xn *doc, xn *root, int include);
static void c_toplevel(xcomp *C, xn *root, int pass)   /* pass 0: imports, 1: the rest */
{
    xsheet *S = C->S;
    for (int k = 0; k < root->nk && !C->err; k++) {
        xn *e = root->kids[k];
        if (e->type != XN_ELEMENT) continue;
        if (!e->uri || strcmp(e->uri, XSL_NS)) {
            if (pass == 1 && e->uri && !strcmp(e->uri, MSXSL_NS) && !strcmp(local_of(e->name), "script")) {
                const char *ip = xattr(e, "implements-prefix"), *lang = xattr(e, "language");
                const char *u = ip ? scope_ns(e, ip) : 0;
                if (!u) { if (ip) c_errf(C, "Reference to undeclared namespace prefix: '%s'.", ip); continue; }
                sb code = { 0 }; sb_add(&code, "");
                for (int j = 0; j < e->nk; j++) if (e->kids[j]->type == XN_TEXT || e->kids[j]->type == XN_CDATA) sb_add(&code, e->kids[j]->value);
                S->scripts = realloc(S->scripts, sizeof(xscript) * (size_t)(S->nscripts + 1));
                S->scripts[S->nscripts].uri = sdup(u); S->scripts[S->nscripts].lang = sdup(lang ? lang : "JScript"); S->scripts[S->nscripts].code = code.p;
                S->nscripts++;
                if (!xs_is_ext_ns(S, u)) { S->extns = realloc(S->extns, sizeof(char *) * (size_t)(S->nextns + 1)); S->extns[S->nextns++] = sdup(u); }
            }
            continue;
        }
        const char *nm = local_of(e->name);
        if (!strcmp(nm, "import")) {
            if (pass) continue;
            if (!c_req(C, e, "href")) return;
            if (!root->doc || !root->doc->d || root->doc->d->resolve) {
                xn *d = load_module(C, root->doc ? root->doc : root, xattr(e, "href"));
                if (d && doc_root(d)) c_module(C, d, doc_root(d), 0);
            }
            continue;
        }
        if (pass == 0) continue;
        if (!strcmp(nm, "include")) {
            /* (read by c_includes) */
        } else if (!strcmp(nm, "template")) {
            if (!xattr(e, "match") && !xattr(e, "name")) { c_errf(C, "Required attribute '%s' is missing.", "match"); return; }
            xi *body = xi_new(I_FALLBACK, e);
            c_body(C, body, e, 1);
            if (C->err) return;
            c_add_template(C, e, body);
        } else if (!strcmp(nm, "variable") || !strcmp(nm, "param")) {
            /* (compiled after the names of all the globals are known: see c_globals) */
        } else if (!strcmp(nm, "key")) {
            if (!c_req(C, e, "name") || !c_req(C, e, "match") || !c_req(C, e, "use")) return;
            xkey K; memset(&K, 0, sizeof K);
            if (!c_qname(C, e, xattr(e, "name"), &K.name)) return;
            char *err = 0;
            K.match = xs_parse(S, e, xattr(e, "match"), (int)strlen(xattr(e, "match")), &err, 0, 0);
            if (!K.match) { c_err(C, err); free(err); return; }
            K.use = xs_parse(S, e, xattr(e, "use"), (int)strlen(xattr(e, "use")), &err, 0, 0);
            if (!K.use) { c_err(C, err); free(err); return; }
            K.matcht = sdup(xattr(e, "match")); K.uset = sdup(xattr(e, "use")); K.el = e;
            S->keys = realloc(S->keys, sizeof(xkey) * (size_t)(S->nkeys + 1)); S->keys[S->nkeys++] = K;
        } else if (!strcmp(nm, "output")) {
            const char *v;
            if ((v = xattr(e, "method"))) { free(S->method); S->method = sdup(v); }
            if ((v = xattr(e, "version"))) { free(S->version); S->version = sdup(v); }
            if ((v = xattr(e, "encoding"))) { free(S->encoding); S->encoding = sdup(v); }
            if ((v = xattr(e, "doctype-public"))) { free(S->doctpub); S->doctpub = sdup(v); }
            if ((v = xattr(e, "doctype-system"))) { free(S->doctsys); S->doctsys = sdup(v); }
            if ((v = xattr(e, "media-type"))) { free(S->media); S->media = sdup(v); }
            if ((v = xattr(e, "omit-xml-declaration"))) S->omit = !strcmp(v, "yes");
            if ((v = xattr(e, "standalone"))) S->standalone = !strcmp(v, "yes");
            if ((v = xattr(e, "indent"))) S->indent = !strcmp(v, "yes");
            if ((v = xattr(e, "cdata-section-elements"))) {
                for (const char *q = v; *q;) {
                    while (*q && is_ws((unsigned char)*q)) q++;
                    const char *z = q; while (*z && !is_ws((unsigned char)*z)) z++;
                    if (z > q) {
                        char *n = sdupn(q, (int)(z - q));
                        S->cdata = realloc(S->cdata, sizeof(qname) * (size_t)(S->ncdata + 1));
                        const char *c = strchr(n, ':');
                        if (c) { char *pf = sdupn(n, (int)(c - n)); const char *u = scope_ns(e, pf); S->cdata[S->ncdata].uri = sdup(u ? u : ""); S->cdata[S->ncdata].local = sdup(c + 1); free(pf); }
                        else { const char *u = scope_ns(e, ""); S->cdata[S->ncdata].uri = sdup(u ? u : ""); S->cdata[S->ncdata].local = sdup(n); }
                        S->ncdata++;
                        free(n);
                    }
                    q = z;
                }
            }
        } else if (!strcmp(nm, "decimal-format")) {
            xdfmt f; dfmt_default(&f);
            if (xattr(e, "name")) { if (!c_qname(C, e, xattr(e, "name"), &f.name)) return; } else { f.name.uri = sdup(""); f.name.local = sdup(""); }
            const char *v;
#define DF(attr, field) if ((v = xattr(e, attr))) snprintf(f.field, sizeof f.field, "%s", v);
            DF("decimal-separator", dsep) DF("grouping-separator", gsep) DF("minus-sign", minus) DF("percent", pct) DF("per-mille", pmille)
            DF("zero-digit", zero) DF("digit", digit) DF("pattern-separator", patsep)
#undef DF
            if ((v = xattr(e, "infinity"))) { free(f.inf); f.inf = sdup(v); }
            if ((v = xattr(e, "NaN"))) { free(f.nan); f.nan = sdup(v); }
            S->fmts = realloc(S->fmts, sizeof(xdfmt) * (size_t)(S->nfmts + 1)); S->fmts[S->nfmts++] = f;
        } else if (!strcmp(nm, "attribute-set")) {
            if (!c_req(C, e, "name")) return;
            xaset A; memset(&A, 0, sizeof A);
            if (!c_qname(C, e, xattr(e, "name"), &A.name)) return;
            A.body = xi_new(I_FALLBACK, e);
            for (int j = 0; j < e->nk && !C->err; j++) {
                xn *c = e->kids[j];
                if (c->type != XN_ELEMENT) continue;
                if (!is_xsl(c, "attribute")) { c_errf(C, "Keyword %s may not be used here.", c->name); return; }
                int so = 0; xi *i = c_instr(C, c, e, &so); if (i) xi_add(A.body, i);
            }
            xi tmp; memset(&tmp, 0, sizeof tmp);
            c_sets(C, &tmp, e, xattr(e, "use-attribute-sets"));
            A.uses = tmp.sets; A.nuses = tmp.nsets;
            S->sets = realloc(S->sets, sizeof(xaset) * (size_t)(S->nsets + 1)); S->sets[S->nsets++] = A;
        } else if (!strcmp(nm, "namespace-alias")) {
            if (!c_req(C, e, "stylesheet-prefix") || !c_req(C, e, "result-prefix")) return;
            const char *sp = xattr(e, "stylesheet-prefix"), *rp = xattr(e, "result-prefix");
            const char *su = scope_ns(e, !strcmp(sp, "#default") ? "" : sp), *ru = scope_ns(e, !strcmp(rp, "#default") ? "" : rp);
            if (!su || !ru) { c_errf(C, "Reference to undeclared namespace prefix: '%s'.", !su ? sp : rp); return; }
            S->aliases = realloc(S->aliases, sizeof(xalias) * (size_t)(S->naliases + 1));
            S->aliases[S->naliases].spfx = sdup(!strcmp(sp, "#default") ? "" : sp); S->aliases[S->naliases].suri = sdup(su);
            S->aliases[S->naliases].rpfx = sdup(!strcmp(rp, "#default") ? "" : rp); S->aliases[S->naliases].ruri = sdup(ru);
            S->naliases++;
        } else if (!strcmp(nm, "strip-space") || !strcmp(nm, "preserve-space")) {
            if (!c_req(C, e, "elements")) return;
            for (const char *q = xattr(e, "elements"); *q;) {
                while (*q && is_ws((unsigned char)*q)) q++;
                const char *z = q; while (*z && !is_ws((unsigned char)*z)) z++;
                if (z > q) {
                    char *n = sdupn(q, (int)(z - q));
                    xspace sp; memset(&sp, 0, sizeof sp); sp.strip = nm[0] == 's'; sp.prec = C->prec;
                    size_t l = strlen(n);
                    if (!strcmp(n, "*")) sp.any = 1;
                    else if (l > 2 && !strcmp(n + l - 2, ":*")) { char *pf = sdupn(n, (int)l - 2); const char *u = scope_ns(e, pf); sp.any = 2; sp.uri = sdup(u ? u : ""); free(pf); }
                    else c_qname(C, e, n, &sp.name);
                    S->spaces = realloc(S->spaces, sizeof(xspace) * (size_t)(S->nspaces + 1)); S->spaces[S->nspaces++] = sp;
                    free(n);
                }
                q = z;
            }
        } else c_errf(C, "Keyword %s may not be used here.", e->name);
    }
}
static void c_globals(xcomp *C, xn *root, int pass)   /* pass 0 the names (so expressions can use any of them), 1 their values */
{
        for (int k = 0; k < root->nk && !C->err; k++) {
            xn *e = root->kids[k];
            if (!is_xsl(e, "variable") && !is_xsl(e, "param")) continue;
            if (!c_req(C, e, "name")) return;
            if (pass == 0) {
                qname q; if (!c_qname(C, e, xattr(e, "name"), &q)) return;
                for (int j = 0; j < C->S->nglobs; j++)
                    if (C->S->globs[j].prec == C->prec && !strcmp(C->S->globs[j].name.uri, q.uri) && !strcmp(C->S->globs[j].name.local, q.local)) {
                        c_errf(C, "Global variable or parameter '%s' cannot be defined more than once with the same import precedence.", xattr(e, "name"));
                        return;
                    }
                C->S->globs = realloc(C->S->globs, sizeof(xglob) * (size_t)(C->S->nglobs + 1));
                xglob *g = &C->S->globs[C->S->nglobs++]; memset(g, 0, sizeof *g);
                g->name = q; g->prec = C->prec; g->isparam = is_xsl(e, "param");
                g->def = (xi *)e;                /* (the element, till pass 1) */
            } else {
                for (int j = 0; j < C->S->nglobs; j++) {
                    xglob *g = &C->S->globs[j];
                    if ((xn *)g->def != e) continue;
                    xi *v = xi_new(I_VARIABLE, e);
                    v->sel = c_expr(C, e, xattr(e, "select"), 0); c_check_xvars(C, v->sel);
                    if (!v->sel) c_body(C, v, e, 0);
                    g->def = v;
                }
            }
        }
}
static void c_includes(xcomp *C, xn *root, xn ***list, int *n)   /* the module and the ones it includes */
{
    *list = realloc(*list, sizeof(xn *) * (size_t)(*n + 1)); (*list)[(*n)++] = root;
    for (int k = 0; k < root->nk && !C->err; k++) {
        xn *e = root->kids[k];
        if (!is_xsl(e, "include")) continue;
        if (!c_req(C, e, "href")) return;
        if (root->doc && root->doc->d && !root->doc->d->resolve) continue;
        xn *d = load_module(C, root->doc ? root->doc : root, xattr(e, "href"));
        if (d && doc_root(d)) c_includes(C, doc_root(d), list, n);
    }
}
static void c_module(xcomp *C, xn *doc, xn *root, int include)
{
    (void)doc; (void)include;
    const char *ver = xattr(root, "version");
    if (ver && strtod(ver, 0) > 1.0) C->fwd = 1;
    xn **mods = 0; int nm = 0;
    c_includes(C, root, &mods, &nm);
    for (int k = 0; k < nm && !C->err; k++) c_toplevel(C, mods[k], 0);   /* the imports: lower precedence */
    if (C->err) { free(mods); return; }
    C->prec++;
    for (int k = 0; k < nm && !C->err; k++) c_globals(C, mods[k], 0);
    for (int k = 0; k < nm && !C->err; k++) c_globals(C, mods[k], 1);
    for (int k = 0; k < nm && !C->err; k++) c_toplevel(C, mods[k], 1);
    free(mods);
}
static void xsheet_free(xsheet *S);
/* the stylesheet of a document: 0 with the error raised */
static xsheet *xs_compile(xn *doc, int ver)
{
    xs_ver = ver;
    xsheet *S = calloc(1, sizeof(xsheet));
    S->ver = ver; S->doc = doc; vb_oaddref((vbobj)doc);
    S->omit = -1; S->standalone = -1; S->indent = -1;
    S->allowdoc = doc->d ? doc->d->allowdoc : 1; S->allowscript = doc->d ? doc->d->allowscript : 1;
    xcomp C; memset(&C, 0, sizeof C); C.S = S;
    xn *root = doc->type == XN_DOCUMENT ? doc_root(doc) : doc;
    if (!root) { c_err(&C, "The stylesheet does not contain a document element.  The stylesheet may be empty, or it may not be a well-formed XML document.\r\n"); goto fail; }
    if (root->uri && !strcmp(root->uri, WDXSL_NS)) {
        if (ver >= 60) { c_err(&C, "The 'http://www.w3.org/TR/WD-xsl' namespace is no longer supported in this version of MSXML.\r\n"); goto fail; }
        S->wdxsl = 1;
        return S;
    }
    if (is_xsl(root, "stylesheet") || is_xsl(root, "transform")) {
        if (!xattr(root, "version") && ver >= 60) { c_err(&C, "Required attribute '{http://www.w3.org/1999/XSL/Transform}version' is missing.\r\n"); goto fail; }
        c_module(&C, doc, root, 0);
    } else {                                     /* a literal element as the stylesheet */
        if (!xattr(root, "xsl:version") && ver >= 60) { c_err(&C, "Required attribute '{http://www.w3.org/1999/XSL/Transform}version' is missing.\r\n"); goto fail; }
        S->simplified = 1;
        C.prec = 1;
        S->root = xi_new(I_FALLBACK, root);
        int so = 0;
        xi *li = c_instr(&C, root, root, &so);
        if (li) { xi_add(S->root, li); xi_add(S->root, xi_new(I_WSM, root)); }
        if (S->omit < 0) S->omit = 1;
        if (S->indent < 0) S->indent = 1;
    }
    if (C.err) goto fail;
    /* the named templates called must be there */
    if (ver >= 60 && S->nscripts && !S->allowscript) { c_err(&C, "Security settings do not allow the execution of script code within this stylesheet.\r\n"); goto fail; }
    for (int k = 0; k < S->nt && !C.err; k++) {
        /* (walk the bodies for xsl:call-template) */
        xi *stack[4096]; int ns = 0; stack[ns++] = S->t[k].body;
        while (ns && !C.err) {
            xi *x = stack[--ns];
            if (!x) continue;
            if (x->k == I_CALL) {
                int found = 0;
                for (int j = 0; j < S->nt; j++) if (S->t[j].hasname && !strcmp(S->t[j].name.uri, x->uri) && !strcmp(S->t[j].name.local, x->local)) found = 1;
                if (!found) c_errf(&C, "Named template '%s' does not exist in the stylesheet.", x->qn);
            }
            for (int j = 0; j < x->nk && ns < 4090; j++) stack[ns++] = x->kids[j];
            for (int j = 0; j < x->nparams && ns < 4090; j++) stack[ns++] = x->params[j];
        }
    }
    if (C.err) goto fail;
    lv_pop(&C, 0); free(C.lv);
    return S;
fail:
    lv_pop(&C, 0); free(C.lv);
    xs_raise(C.err, 0);
    free(C.err);
    xsheet_free(S);
    return 0;
}

/* ---------------------------------------------------------------- the result tree */
static xn *rtf_new(xt *T)
{
    xn *d = xn_new(0, XN_DOCUMENT, 0, 0);       /* (a reference: kept to the end of the transform) */
    if (!d->d) d->d = calloc(1, sizeof(xdoc));
    d->d->ver = 1;                               /* (a tree of results, not a document read) */
    xt_keep(T, d);
    vb_orelease((vbobj)d);
    xs_docrank(d);
    return d;
}
static xn *out_doc(xn *parent) { return parent->type == XN_DOCUMENT ? parent : parent->doc; }
static xn *out_text_to(xn *parent, const char *s)
{
    if (!s || !*s) return 0;
    xn *last = parent->nk ? parent->kids[parent->nk - 1] : 0;
    if (last && last->type == XN_TEXT && !last->noesc) {
        sb b = { 0 }; sb_add(&b, last->value); sb_add(&b, s); sset(&last->value, b.p); sb_free(&b);
        return last;
    }
    xn *t = xn_new(out_doc(parent), XN_TEXT, 0, s);
    kid_insert(parent, t, -1);
    vb_orelease((vbobj)t);
    return t;
}
static void out_text(xt *T, const char *s, int noesc)
{
    if (!s || !*s) return;
    if (!noesc) { out_text_to(T->out, s); return; }
    xn *last = T->out->nk ? T->out->kids[T->out->nk - 1] : 0;
    if (last && last->type == XN_TEXT && last->noesc) { sb b = { 0 }; sb_add(&b, last->value); sb_add(&b, s); sset(&last->value, b.p); sb_free(&b); return; }
    xn *t = xn_new(out_doc(T->out), XN_TEXT, 0, s);
    t->noesc = 1;
    kid_insert(T->out, t, -1);
    vb_orelease((vbobj)t);
}
static void out_node(xt *T, xn *n)               /* (n: a temporary reference) */
{
    kid_insert(T->out, n, -1);
    vb_orelease((vbobj)n);
}
static void out_wsm(xt *T)
{
    xn *m = xn_new(out_doc(T->out), XN_COMMENT, 0, "");
    m->type = XN_WSM;
    out_node(T, m);
}
static const char *alias_uri(xsheet *S, const char *uri, const char **pfx)
{
    for (int k = 0; k < S->naliases; k++) if (!strcmp(S->aliases[k].suri, uri)) { if (pfx) *pfx = S->aliases[k].rpfx; return S->aliases[k].ruri; }
    return uri;
}
static const char *out_ns_lookup(xn *el, const char *pfx)   /* a prefix in scope at an element of the result */
{
    char decl[300];
    if (*pfx) snprintf(decl, sizeof decl, "xmlns:%s", pfx); else snprintf(decl, sizeof decl, "xmlns");
    for (xn *p = el; p && p->type == XN_ELEMENT; p = p->parent) {
        int k = attr_find(p, decl);
        if (k >= 0) return p->attrs[k]->value;
        const char *pp = strchr(p->name, ':');
        if (pp ? (*pfx && (int)strlen(pfx) == pp - p->name && !strncmp(p->name, pfx, (size_t)(pp - p->name))) : !*pfx)
            if (p->uri || !*pfx) return p->uri ? p->uri : "";
    }
    return *pfx ? 0 : "";
}
static void out_nsdecl(xn *el, const char *pfx, const char *uri)   /* a namespace node, unless the same is in scope */
{
    const char *has = el->parent ? out_ns_lookup(el->parent, pfx) : 0;
    if (has ? !strcmp(has, uri) : (!*pfx && !*uri)) return;
    char decl[300];
    if (*pfx) snprintf(decl, sizeof decl, "xmlns:%s", pfx); else snprintf(decl, sizeof decl, "xmlns");
    if (attr_find(el, decl) >= 0) return;
    xn *a = xn_new(el->doc, XN_ATTRIBUTE, decl, uri);
    a->uri = sdup(XMLNS_NS);
    attr_add(el, a); vb_orelease((vbobj)a);
}
static xn *out_element(xt *T, const char *qn, const char *uri)
{
    xn *e = xn_new(out_doc(T->out), XN_ELEMENT, qn, 0);
    if (uri && *uri) e->uri = sdup(uri);
    kid_insert(T->out, e, -1);
    vb_orelease((vbobj)e);
    return e;
}
static int has_kids_out(xn *e) { for (int k = 0; k < e->nk; k++) if (e->kids[k]->type != XN_WSM) return 1; return 0; }
static void out_set_attr(xt *T, const char *qn, const char *uri, const char *v)
{
    xn *e = T->out;
    if (e->type != XN_ELEMENT || has_kids_out(e)) return;   /* (after a child, or without an element: left out, as MSXML does) */
    const char *loc = local_of(qn);
    for (int k = 0; k < e->na; k++) {
        xn *a = e->attrs[k];
        if (is_nsattr(a)) continue;
        if (!strcmp(local_of(a->name), loc) && !strcmp(a->uri ? a->uri : "", uri ? uri : "")) { sset(&a->value, v); return; }
    }
    char *name = sdup(qn);
    if (uri && *uri && !strchr(qn, ':')) {       /* a namespace without a prefix: one is made */
        free(name);
        sb b = { 0 }; char t[32]; int i = 0;
        do { snprintf(t, sizeof t, "ns%d", i++); } while (out_ns_lookup(e, t) && strcmp(out_ns_lookup(e, t), uri));
        sb_add(&b, t); sb_addc(&b, ':'); sb_add(&b, qn); name = b.p;
    }
    xn *a = xn_new(e->doc, XN_ATTRIBUTE, name, v);
    if (uri && *uri) a->uri = sdup(uri);
    attr_add(e, a); vb_orelease((vbobj)a);
    free(name);
}
static void copy_node(xt *T, xn *n, int deep)
{
    switch (n->type) {
    case XN_DOCUMENT: case XN_FRAGMENT: case XN_ENTITYREF:
        if (deep) for (int k = 0; k < n->nk; k++) if (kid_ok(T, n->kids[k]) || n->kids[k]->type == XN_PI) copy_node(T, n->kids[k], 1);
        if (deep && n->type == XN_DOCUMENT && n->d && n->d->ver >= 20 && doc_root(n)) out_text(T, "\n", 0);   /* (MSXML: the end of the document) */
        return;
    case XN_TEXT: case XN_CDATA: if (!xs_stripped(T, n)) out_text(T, n->value, n->noesc); return;
    case XN_ATTRIBUTE: if (!is_nsattr(n)) out_set_attr(T, n->name, n->uri, n->value); return;
    case XN_COMMENT: { xn *c = xn_new(out_doc(T->out), XN_COMMENT, 0, n->value); out_node(T, c); return; }
    case XN_PI: {
        if (!strcmp(n->name, "xml") && deep) return;
        xn *c = xn_new(out_doc(T->out), XN_PI, n->name, n->value);
        if (!strcmp(n->name, "xml")) { sb v = { 0 }; sb_add(&v, ""); for (int k = 0; k < n->na; k++) { if (k) sb_addc(&v, ' '); sb_add(&v, n->attrs[k]->name); sb_add(&v, "=\""); sb_add(&v, n->attrs[k]->value); sb_addc(&v, '"'); } if (n->na) sset(&c->value, v.p); sb_free(&v); }
        out_node(T, c);
        return;
    }
    case XN_WSM: out_wsm(T); return;
    case XN_ELEMENT: {
        xn *e = out_element(T, n->name, n->uri);
        for (int k = 0; k < n->na; k++) if (is_nsattr(n->attrs[k])) out_nsdecl(e, n->attrs[k]->name[5] == ':' ? n->attrs[k]->name + 6 : "", n->attrs[k]->value);
        /* (the namespaces in scope at n, declared above it: copied too) */
        for (xn *p = n->parent; p && p->type == XN_ELEMENT; p = p->parent)
            for (int k = 0; k < p->na; k++) if (is_nsattr(p->attrs[k])) {
                const char *pf = p->attrs[k]->name[5] == ':' ? p->attrs[k]->name + 6 : "";
                char d[300]; if (*pf) snprintf(d, sizeof d, "xmlns:%s", pf); else snprintf(d, sizeof d, "xmlns");
                int shadow = 0;
                for (xn *q = n; q != p; q = q->parent) if (attr_find(q, d) >= 0) shadow = 1;
                if (!shadow && (*pf || *p->attrs[k]->value)) out_nsdecl(e, pf, p->attrs[k]->value);
            }
        xn *save = T->out; T->out = e;
        for (int k = 0; k < n->na; k++) if (!is_nsattr(n->attrs[k])) out_set_attr(T, n->attrs[k]->name, n->attrs[k]->uri, n->attrs[k]->value);
        if (deep) for (int k = 0; k < n->nk; k++) if (kid_ok(T, n->kids[k]) || n->kids[k]->type == XN_PI) copy_node(T, n->kids[k], 1);
        if (deep && (n->full || n->nk)) e->full = 1;
        T->out = save;
        return;
    }
    default: return;
    }
}

/* ---------------------------------------------------------------- running the templates */
static void apply_one(xt *T, xn *n, qname *mode, xi **params, int np, xn *pctx, int ppos, int psize, int pos, int size);
static void run_instr(xt *T, xi *x, xn *ctx, int pos, int size);
static void run_body(xt *T, xi *b, xn *ctx, int pos, int size)
{
    int mark = T->nv;
    for (int k = 0; k < b->nk && !vb_errpend && !T->stopped; k++) run_instr(T, b->kids[k], ctx, pos, size);
    var_pop(T, mark);
}
static char *body_string(xt *T, xi *b, xn *ctx, int pos, int size)   /* the text of a body (xsl:attribute, xsl:comment ...) */
{
    xn *d = rtf_new(T);
    xn *save = T->out; T->out = d;
    run_body(T, b, ctx, pos, size);
    T->out = save;
    sb s = { 0 }; sb_add(&s, "");
    for (int k = 0; k < d->nk; k++) if (d->kids[k]->type == XN_TEXT) sb_add(&s, d->kids[k]->value);
    return s.p;
}
static void use_sets(xt *T, qname *sets, int n, xn *ctx, int pos, int size, int depth)
{
    for (int i = 0; i < n && !vb_errpend; i++)
        for (int k = 0; k < T->S->nsets; k++) {
            xaset *A = &T->S->sets[k];
            if (strcmp(A->name.uri, sets[i].uri) || strcmp(A->name.local, sets[i].local)) continue;
            if (depth < 32) use_sets(T, A->uses, A->nuses, ctx, pos, size, depth + 1);
            xvar *sv = T->vars; int snv = T->nv, scv = T->cv;
            T->vars = 0; T->nv = T->cv = 0;
            run_body(T, A->body, ctx, pos, size);
            free(T->vars);
            T->vars = sv; T->nv = snv; T->cv = scv;
        }
}
static int name_ok(const char *nm)               /* a QName for xsl:element / xsl:attribute; else the error raised */
{
    if (!nm || !*nm) { xs_raise("An empty string is not a valid name.", 1); return 0; }
    int i = 0, first = 1, b = 0;
    unsigned c = u8next(nm, &i);
    for (;;) {
        if (!(first ? name_start(c) && c != ':' : name_char(c))) {
            char m[600];
            snprintf(m, sizeof m, "This name may not %s the '%.*s' character:\r\n\r\n%.*s-->%.*s<--%s", first ? "begin with" : "contain",
                     i - b, nm + b, b, nm, i - b, nm + b, nm + i);
            xs_raise(m, 1);
            return 0;
        }
        if (!nm[i]) return 1;
        b = i;
        first = c == ':';
        c = u8next(nm, &i);
    }
}
typedef struct { xn *n; int pos; char **ks; double *kn; } xsortitem;
static xi **xs_sorts; static int xs_nsorts; static char **xs_sortord; static int *xs_sortnum, *xs_sortupper;
static int sort_cmp(const void *pa, const void *pb)
{
    const xsortitem *a = pa, *b = pb;
    for (int k = 0; k < xs_nsorts; k++) {
        int c;
        if (xs_sortnum[k]) {
            double x = a->kn[k], y = b->kn[k];
            c = isnan(x) ? (isnan(y) ? 0 : -1) : isnan(y) ? 1 : x < y ? -1 : x > y ? 1 : 0;
        } else c = text_collate(a->ks[k], b->ks[k], xs_sortupper[k]);
        if (xs_sortord[k][0] == 'd') c = -c;
        if (c) return c;
    }
    int desc3 = xs_ver < 60 && xs_nsorts && xs_sortord[xs_nsorts - 1][0] == 'd';
    return desc3 ? b->pos - a->pos : a->pos - b->pos;
}
static void sort_nodes(xt *T, xi **sorts, int ns, nset *s)
{
    if (!ns || s->n < 2) return;
    xsortitem *it = calloc((size_t)s->n, sizeof(xsortitem));
    char **ord = calloc((size_t)ns, sizeof(char *)); int *num = calloc((size_t)ns, sizeof(int)), *up = calloc((size_t)ns, sizeof(int));
    xn *scur = T->cur;
    for (int k = 0; k < ns; k++) {
        xi *x = sorts[k];
        ord[k] = x->a_order ? avt_eval(T, x->a_order, s->v[0], 1, s->n) : sdup("ascending");
        char *dt = x->a_dtype ? avt_eval(T, x->a_dtype, s->v[0], 1, s->n) : sdup("text");
        char *cs = x->a_case ? avt_eval(T, x->a_case, s->v[0], 1, s->n) : sdup("lower-first");
        num[k] = !strcmp(dt, "number"); up[k] = !strcmp(cs, "upper-first");
        free(dt); free(cs);
    }
    for (int i = 0; i < s->n && !vb_errpend; i++) {
        it[i].n = s->v[i]; it[i].pos = i;
        it[i].ks = calloc((size_t)ns, sizeof(char *)); it[i].kn = calloc((size_t)ns, sizeof(double));
        T->cur = s->v[i];
        for (int k = 0; k < ns; k++) {
            tval v = xs_evalx(T, sorts[k]->sel, s->v[i], i + 1, s->n);
            if (num[k]) it[i].kn[k] = tv_tonum(&v); else it[i].ks[k] = tv_tostr(&v);
            tv_free(&v);
        }
    }
    T->cur = scur;
    xs_sorts = sorts; xs_nsorts = ns; xs_sortord = ord; xs_sortnum = num; xs_sortupper = up;
    if (!vb_errpend) {
        /* a stable merge sort */
        xsortitem *tmp = calloc((size_t)s->n, sizeof(xsortitem));
        for (int w = 1; w < s->n; w *= 2)
            for (int lo = 0; lo < s->n; lo += 2 * w) {
                int mid = lo + w < s->n ? lo + w : s->n, hi = lo + 2 * w < s->n ? lo + 2 * w : s->n, i = lo, j = mid, o = lo;
                while (i < mid && j < hi) tmp[o++] = sort_cmp(&it[i], &it[j]) <= 0 ? it[i++] : it[j++];
                while (i < mid) tmp[o++] = it[i++];
                while (j < hi) tmp[o++] = it[j++];
                memcpy(it + lo, tmp + lo, sizeof(xsortitem) * (size_t)(hi - lo));
            }
        free(tmp);
        for (int i = 0; i < s->n; i++) s->v[i] = it[i].n;
    }
    for (int i = 0; i < s->n; i++) { if (it[i].ks) for (int k = 0; k < ns; k++) free(it[i].ks[k]); free(it[i].ks); free(it[i].kn); }
    for (int k = 0; k < ns; k++) free(ord[k]);
    free(it); free(ord); free(num); free(up);
}
static xtpl *find_template(xt *T, xn *n, qname *mode, int maxprec)   /* maxprec < 0: any */
{
    xtpl *best = 0;
    for (int k = 0; k < T->S->nt && !vb_errpend; k++) {
        xtpl *t = &T->S->t[k];
        if (!t->hasmatch) continue;
        if (strcmp(t->mode.uri, mode->uri) || strcmp(t->mode.local, mode->local)) continue;
        if (maxprec >= 0 && t->prec >= maxprec) continue;
        if (best && (t->prec < best->prec || (t->prec == best->prec && t->prio < best->prio))) continue;
        xexp X = { t->match, t->matcht, t->body->el };
        if (!pat_match(T, &X, t->match, n)) continue;
        if (!best || t->prec > best->prec || (t->prec == best->prec && (t->prio > best->prio || (t->prio == best->prio && t->pos >= best->pos)))) best = t;
    }
    return best;
}
static void run_template(xt *T, xtpl *t, xn *n, xi **params, int np, xn *pctx, int ppos, int psize, int pos, int size)
{
    if (++T->depth > 3000) { xs_raise("Stack overflow.", 1); T->depth--; return; }
    /* the parameters: evaluated where the call is */
    tval *pv = np ? calloc((size_t)np, sizeof(tval)) : 0;
    for (int k = 0; k < np && !vb_errpend; k++) pv[k] = var_def(T, params[k], pctx, ppos, psize);
    xvar *sv = T->vars; int snv = T->nv, scv = T->cv;
    xn *scur = T->cur; xtpl *stpl = T->curtpl;
    T->vars = 0; T->nv = T->cv = 0;
    T->cur = n; T->curtpl = t;
    xi *b = t->body;
    int k0 = 0;
    for (; k0 < b->nk && b->kids[k0]->k == I_PARAM && !vb_errpend; k0++) {
        xi *p = b->kids[k0];
        int j;
        for (j = 0; j < np; j++) if (!strcmp(params[j]->uri, p->uri) && !strcmp(params[j]->local, p->local)) break;
        if (j < np) { var_push(T, p->uri, p->local, pv[j]); memset(&pv[j], 0, sizeof pv[j]); }
        else var_push(T, p->uri, p->local, var_def(T, p, n, pos, size));
    }
    for (int k = k0; k < b->nk && !vb_errpend && !T->stopped; k++) run_instr(T, b->kids[k], n, pos, size);
    var_pop(T, 0); free(T->vars);
    T->vars = sv; T->nv = snv; T->cv = scv; T->cur = scur; T->curtpl = stpl;
    for (int k = 0; k < np; k++) tv_free(&pv[k]);
    free(pv);
    T->depth--;
}
static void apply_one(xt *T, xn *n, qname *mode, xi **params, int np, xn *pctx, int ppos, int psize, int pos, int size)
{
    xtpl *t = find_template(T, n, mode, -1);
    if (vb_errpend) return;
    qname smode = T->curmode; T->curmode = *mode;
    if (t) { run_template(T, t, n, params, np, pctx, ppos, psize, pos, size); T->curmode = smode; return; }
    /* the built-in templates */
    switch (n->type) {
    case XN_DOCUMENT: case XN_ELEMENT: case XN_FRAGMENT: {
        nset c = { 0 }; kids_of(T, n, &c);
        xn *scur = T->cur;
        for (int k = 0; k < c.n && !vb_errpend && !T->stopped; k++) { T->cur = c.v[k]; apply_one(T, c.v[k], mode, 0, 0, 0, 0, 0, k + 1, c.n); }
        T->cur = scur;
        free(c.v);
        break;
    }
    case XN_TEXT: case XN_CDATA: out_text(T, n->value, 0); break;
    case XN_ATTRIBUTE: out_text(T, n->value, 0); break;
    default: break;
    }
    T->curmode = smode;
}
static void number_instr(xt *T, xi *x, xn *ctx, int pos, int size)
{
    long nums[64]; int nn = 0;
    if (x->sel) {
        tval v = xs_evalx(T, x->sel, ctx, pos, size);
        double d = tv_tonum(&v); tv_free(&v);
        if (isnan(d) || isinf(d)) { char *s = num_dup(d); out_text(T, s, 0); free(s); return; }
        nums[nn++] = (long)floor(d + 0.5);
    } else {
        xexp cx = { x->count, x->countt, x->el }, fx = { x->from, x->fromt, x->el };
        /* count: the pattern, or nodes of the type and name of this one */
        #define COUNTS(nd) (x->count ? pat_match(T, &cx, x->count, nd) : ((nd)->type == ctx->type && ((nd)->type != XN_ELEMENT && (nd)->type != XN_ATTRIBUTE && (nd)->type != XN_PI ? 1 : !strcmp((nd)->name, ctx->name) && !strcmp((nd)->uri ? (nd)->uri : "", ctx->uri ? ctx->uri : ""))))
        #define FROM(nd) (x->from && pat_match(T, &fx, x->from, nd))
        if (x->level == 2) {                     /* any */
            long c = 0;
            nset all = { 0 }; xn *r = root_of(ctx);
            set_add(&all, r); desc_nodes(T, r, &all);
            for (int k = 0; k < all.n; k++) {
                xn *nd = all.v[k];
                if (FROM(nd) && node_cmp(nd, ctx) <= 0) c = 0;
                if (node_cmp(nd, ctx) > 0) break;
                if (COUNTS(nd)) c++;
            }
            free(all.v);
            if (c) nums[nn++] = c;
        } else {
            xn *chain[64]; int nc = 0;
            for (xn *p = ctx; p && nc < 64; p = parent_of(p)) {
                if (FROM(p)) break;
                if (COUNTS(p)) { chain[nc++] = p; if (x->level == 0) break; }
            }
            for (int k = nc - 1; k >= 0; k--) {
                long c = 1;
                nset ps = { 0 }; sibs_of(T, chain[k], 0, &ps);
                for (int j = 0; j < ps.n; j++) if (COUNTS(ps.v[j])) c++;
                free(ps.v);
                nums[nn++] = c;
            }
        }
        #undef COUNTS
        #undef FROM
    }
    char *fmt = avt_eval(T, x->a_fmt, ctx, pos, size);
    char *gs = x->a_gsep ? avt_eval(T, x->a_gsep, ctx, pos, size) : 0, *gz = x->a_gsize ? avt_eval(T, x->a_gsize, ctx, pos, size) : 0;
    sb b = { 0 }; sb_add(&b, "");
    number_format(nums, nn, fmt, gs, gz ? atoi(gz) : 0, &b);
    out_text(T, b.p, 0);
    sb_free(&b); free(fmt); free(gs); free(gz);
}
static void run_instr(xt *T, xi *x, xn *ctx, int pos, int size)
{
    switch (x->k) {
    case I_TEXT: out_text(T, x->text, x->noesc); return;
    case I_WSM: out_wsm(T); return;
    case I_LITEL: {
        const char *pfx = 0;
        const char *uri = alias_uri(T->S, x->uri, &pfx);
        char *qn = sdup(x->qn);
        if (pfx) { free(qn); sb b = { 0 }; sb_add(&b, pfx); if (*pfx) sb_addc(&b, ':'); sb_add(&b, x->local); qn = b.p; }
        xn *e = out_element(T, qn, uri);
        free(qn);
        for (int k = 0; k < x->nns; k++) {
            const char *ap = 0; const char *au = alias_uri(T->S, x->nss[k].uri, &ap);
            out_nsdecl(e, ap ? ap : x->nss[k].pfx, au);
        }
        xn *save = T->out; T->out = e;
        use_sets(T, x->sets, x->nsets, ctx, pos, size, 0);
        for (int k = 0; k < x->na && !vb_errpend; k++) {
            char *v = avt_eval(T, x->attrs[k].v, ctx, pos, size);
            const char *ap = 0; const char *au = alias_uri(T->S, x->attrs[k].uri, &ap);
            if (ap && *x->attrs[k].uri) { sb b = { 0 }; sb_add(&b, ap); sb_addc(&b, ':'); sb_add(&b, x->attrs[k].local); out_set_attr(T, b.p, au, v); sb_free(&b); }
            else out_set_attr(T, x->attrs[k].qn, au, v);
            free(v);
        }
        run_body(T, x, ctx, pos, size);
        T->out = save;
        return;
    }
    case I_VALUEOF: { char *s = xs_evalstr(T, x->sel, ctx, pos, size); out_text(T, s, x->noesc); free(s); return; }
    case I_COPYOF: {
        tval v = xs_evalx(T, x->sel, ctx, pos, size);
        if (v.t == TV_SET) for (int k = 0; k < v.s.n; k++) copy_node(T, v.s.v[k], 1);
        else if (v.t == TV_RTF) copy_node(T, v.rtf, 1);
        else { char *s = tv_tostr(&v); out_text(T, s, 0); free(s); }
        tv_free(&v);
        return;
    }
    case I_COPY: {
        if (ctx->type == XN_ELEMENT) {
            xn *e = out_element(T, ctx->name, ctx->uri);
            for (int k = 0; k < ctx->na; k++) if (is_nsattr(ctx->attrs[k])) out_nsdecl(e, ctx->attrs[k]->name[5] == ':' ? ctx->attrs[k]->name + 6 : "", ctx->attrs[k]->value);
            xn *save = T->out; T->out = e;
            use_sets(T, x->sets, x->nsets, ctx, pos, size, 0);
            run_body(T, x, ctx, pos, size);
            T->out = save;
        } else if (ctx->type == XN_DOCUMENT || ctx->type == XN_FRAGMENT) run_body(T, x, ctx, pos, size);
        else copy_node(T, ctx, 0);
        return;
    }
    case I_ELEMENT: {
        char *nm = avt_eval(T, x->a_name, ctx, pos, size);
        char *ns = x->a_ns ? avt_eval(T, x->a_ns, ctx, pos, size) : 0;
        if (vb_errpend || !name_ok(nm)) { free(nm); free(ns); return; }
        char *uri = ns;
        if (!uri) {
            const char *c = strchr(nm, ':');
            char *pf = c ? sdupn(nm, (int)(c - nm)) : sdup("");
            const char *u = scope_ns(x->el, pf);
            if (!u) { char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", pf); free(pf); free(nm); xs_raise(m, 1); return; }
            uri = sdup(u); free(pf);
        }
        xn *e = out_element(T, nm, uri);
        if (*uri && !strchr(nm, ':')) out_nsdecl(e, "", uri);
        else if (*uri) { char *pf = prefix_of(nm); out_nsdecl(e, pf, uri); free(pf); }
        xn *save = T->out; T->out = e;
        use_sets(T, x->sets, x->nsets, ctx, pos, size, 0);
        run_body(T, x, ctx, pos, size);
        T->out = save;
        free(nm); free(uri);
        return;
    }
    case I_ATTRIBUTE: {
        char *nm = avt_eval(T, x->a_name, ctx, pos, size);
        char *ns = x->a_ns ? avt_eval(T, x->a_ns, ctx, pos, size) : 0;
        if (vb_errpend) { free(nm); free(ns); return; }
        if (!strcmp(nm, "xmlns")) {
            xs_raise(xs_ver >= 60 ? "The value 'xmlns' is invalid for attribute 'name'." : "The value of the 'name' attribute may not be 'xmlns'.", 1);
            free(nm); free(ns); return;
        }
        if (!name_ok(nm)) { free(nm); free(ns); return; }
        char *uri = ns;
        if (!uri) {
            const char *c = strchr(nm, ':');
            if (c) {
                char *pf = sdupn(nm, (int)(c - nm));
                const char *u = scope_ns(x->el, pf);
                if (!u) { char m[300]; snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%s'.", pf); free(pf); free(nm); xs_raise(m, 1); return; }
                uri = sdup(u); free(pf);
            } else uri = sdup("");
        }
        char *v = body_string(T, x, ctx, pos, size);
        if (!vb_errpend) out_set_attr(T, nm, uri, v);
        free(v); free(nm); free(uri);
        return;
    }
    case I_COMMENT: { char *v = body_string(T, x, ctx, pos, size); xn *c = xn_new(out_doc(T->out), XN_COMMENT, 0, v); out_node(T, c); free(v); return; }
    case I_PI: {
        char *nm = avt_eval(T, x->a_name, ctx, pos, size);
        char *v = body_string(T, x, ctx, pos, size);
        xn *c = xn_new(out_doc(T->out), XN_PI, nm, v);
        out_node(T, c);
        free(nm); free(v);
        return;
    }
    case I_NUMBER: number_instr(T, x, ctx, pos, size); return;
    case I_VARIABLE: case I_PARAM: { tval v = var_def(T, x, ctx, pos, size); var_push(T, x->uri, x->local, v); return; }
    case I_IF: { tval v = xs_evalx(T, x->test, ctx, pos, size); int b = tv_tobool(&v); tv_free(&v); if (b) run_body(T, x, ctx, pos, size); return; }
    case I_CHOOSE:
        for (int k = 0; k < x->nk && !vb_errpend; k++) {
            xi *w = x->kids[k];
            if (w->k == I_OTHERWISE) { run_body(T, w, ctx, pos, size); return; }
            tval v = xs_evalx(T, w->test, ctx, pos, size); int b = tv_tobool(&v); tv_free(&v);
            if (b) { run_body(T, w, ctx, pos, size); return; }
        }
        return;
    case I_FOREACH: {
        tval v = xs_evalx(T, x->sel, ctx, pos, size);
        if (vb_errpend) { tv_free(&v); return; }
        if (v.t == TV_RTF) { set_add(&v.s, v.rtf); v.t = TV_SET; }
        if (v.t != TV_SET) { tv_free(&v); xs_raise_at(x->sel, x->sel->e, xs_ver >= 60 ? "Expression must evaluate to a node-set." : "Expression does not return a DOM node."); return; }
        sort_nodes(T, x->sorts, x->nsorts, &v.s);
        xn *scur = T->cur;
        for (int k = 0; k < v.s.n && !vb_errpend && !T->stopped; k++) { T->cur = v.s.v[k]; run_body(T, x, v.s.v[k], k + 1, v.s.n); }
        T->cur = scur;
        tv_free(&v);
        return;
    }
    case I_APPLY: {
        tval v;
        if (x->sel) v = xs_evalx(T, x->sel, ctx, pos, size);
        else { v = tv_set(); kids_of(T, ctx, &v.s); }
        if (vb_errpend) { tv_free(&v); return; }
        if (v.t == TV_RTF) { set_add(&v.s, v.rtf); v.t = TV_SET; }
        if (v.t != TV_SET) { tv_free(&v); xs_raise_at(x->sel, x->sel->e, xs_ver >= 60 ? "Expression must evaluate to a node-set." : "Expression does not return a DOM node."); return; }
        sort_nodes(T, x->sorts, x->nsorts, &v.s);
        qname none = { "", "" };
        qname *mode = x->hasmode ? &x->mode : &none;
        xn *scur = T->cur;
        for (int k = 0; k < v.s.n && !vb_errpend && !T->stopped; k++) { T->cur = v.s.v[k]; apply_one(T, v.s.v[k], mode, x->params, x->nparams, ctx, pos, size, k + 1, v.s.n); }
        T->cur = scur;
        tv_free(&v);
        return;
    }
    case I_CALL: {
        xtpl *best = 0;
        for (int k = 0; k < T->S->nt; k++) {
            xtpl *t = &T->S->t[k];
            if (t->hasname && !strcmp(t->name.uri, x->uri) && !strcmp(t->name.local, x->local) && (!best || t->prec > best->prec)) best = t;
        }
        if (!best) { char m[400]; snprintf(m, sizeof m, "Named template '%s' does not exist in the stylesheet.", x->qn); xs_raise(m, 1); return; }
        xn *scur = T->cur;
        run_template(T, best, ctx, x->params, x->nparams, ctx, pos, size, pos, size);
        T->cur = scur;
        return;
    }
    case I_APPLYIMPORTS: {
        if (!T->curtpl) return;
        xtpl *t = find_template(T, ctx, &T->curmode, T->curtpl->prec);
        if (t) run_template(T, t, ctx, 0, 0, 0, 0, 0, pos, size);
        else apply_one(T, ctx, &T->curmode, 0, 0, 0, 0, 0, pos, size);
        return;
    }
    case I_MESSAGE:
        if (x->terminate) {
            char *m = body_string(T, x, ctx, pos, size);
            if (!vb_errpend) { T->stopped = 1; T->stopmsg = m; } else free(m);
        }
        return;
    default: return;
    }
}

/* ---------------------------------------------------------------- the output (MSXML's serializer) */
enum { OM_XML, OM_HTML, OM_TEXT };
typedef struct { xsheet *S; int method, indent, tno; sb *b; nsctx sc; } xser;
static int is_void_html(const char *n)
{
    static const char *v[] = { "area", "base", "basefont", "br", "col", "frame", "hr", "img", "input", "isindex", "link", "meta", "param", 0 };
    for (int k = 0; v[k]; k++) if (!strcasecmp(v[k], n)) return 1;
    return 0;
}
static int is_bool_attr(const char *el, const char *at)
{
    static const struct { const char *e, *a; } t[] = { { "area", "nohref" }, { "img", "ismap" }, { "input", "checked" }, { "input", "disabled" },
        { "input", "readonly" }, { "input", "ismap" }, { "option", "selected" }, { "option", "disabled" }, { "select", "multiple" },
        { "select", "disabled" }, { "textarea", "disabled" }, { "textarea", "readonly" }, { "button", "disabled" }, { "optgroup", "disabled" },
        { "script", "defer" }, { "object", "declare" }, { "td", "nowrap" }, { "th", "nowrap" }, { "dir", "compact" }, { "dl", "compact" },
        { "menu", "compact" }, { "ol", "compact" }, { "ul", "compact" }, { "frame", "noresize" }, { "hr", "noshade" } };
    for (size_t k = 0; k < sizeof t / sizeof *t; k++) if (!strcasecmp(t[k].e, el) && !strcasecmp(t[k].a, at)) return 1;
    return 0;
}
static int is_uri_attr(const char *at)
{
    static const char *v[] = { "href", "src", "action", "background", "cite", "classid", "codebase", "data", "longdesc", "profile", "usemap", 0 };
    for (int k = 0; v[k]; k++) if (!strcasecmp(v[k], at)) return 1;
    return 0;
}
static void put_nl(sb *b, const char *s, int *i)  /* a line break of the text: CR LF */
{
    if (s[*i] == '\r') { sb_add(b, "\r\n"); if (s[*i + 1] == '\n') (*i)++; }
    else sb_add(b, "\r\n");
}
static void esc_out(xser *W, const char *s, int attr, int raw, int html, int uri)
{
    sb *b = W->b;
    for (int i = 0; s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\r' || c == '\n') {
            if (attr && !html) sb_add(b, c == '\n' ? "&#10;" : "&#13;");
            else put_nl(b, s, &i);
            continue;
        }
        if (raw) { sb_addc(b, (char)c); continue; }
        if (c == '&') { if (html && attr && s[i + 1] == '{') sb_addc(b, '&'); else sb_add(b, "&amp;"); continue; }
        if (c == '<') { if (html && attr) sb_addc(b, '<'); else sb_add(b, "&lt;"); continue; }
        if (c == '>') { if (attr) sb_addc(b, '>'); else sb_add(b, "&gt;"); continue; }
        if (c == '"' && attr) { sb_add(b, "&quot;"); continue; }
        if (uri && c >= 0x80) { char t[8]; snprintf(t, sizeof t, "%%%02X", c); sb_add(b, t); continue; }
        sb_addc(b, (char)c);
    }
}
/* which marks of white space give a line break: between two tags (or a tag and the end), one for a run of them */
static void wsm_walk(xn *n, int *last, xn **pending)
{
    for (int k = 0; k < n->nk; k++) {
        xn *c = n->kids[k];
        if (c->type == XN_WSM) { c->wsend = 0; if (*last == 1 && !*pending) *pending = c; continue; }
        if (c->type == XN_TEXT || c->type == XN_CDATA) { if (c->value && *c->value) { *pending = 0; *last = 2; } continue; }
        if (*pending) (*pending)->wsend = 1;
        *pending = 0; *last = 1;
        if (c->type == XN_ELEMENT) {
            wsm_walk(c, last, pending);
            if (*pending) (*pending)->wsend = 1;
            *pending = 0; *last = 1;
        }
    }
}
static void wsm_mark(xn *d) { int last = 0; xn *p = 0; wsm_walk(d, &last, &p); if (p) p->wsend = 1; }
static int out_visible(xser *W, xn *e)
{
    for (int k = 0; k < e->nk; k++) { xn *c = e->kids[k]; if (c->type != XN_WSM || (W->indent && c->wsend)) return 1; }
    return 0;
}
static int is_cdata_el(xser *W, xn *e)
{
    for (int k = 0; k < W->S->ncdata; k++) if (!strcmp(W->S->cdata[k].local, local_of(e->name)) && !strcmp(W->S->cdata[k].uri, e->uri ? e->uri : "")) return 1;
    return 0;
}
static void ser_out(xser *W, xn *n, xn *parent);
static void ser_decl_out(xser *W, const char *pfx, const char *uri)
{
    const char *has = ctx_lookup(&W->sc, pfx);
    if (has ? !strcmp(has, uri) : !*uri) return;
    if (!strcmp(pfx, "xml")) return;
    sb_add(W->b, *pfx ? " xmlns:" : " xmlns"); sb_add(W->b, pfx);
    sb_add(W->b, "=\""); esc_out(W, uri, 1, 0, 0, 0); sb_addc(W->b, '"');
    ctx_push(&W->sc, pfx, uri);
}
static void ser_el(xser *W, xn *e)
{
    sb *b = W->b;
    int html = W->method == OM_HTML && !e->uri;
    int mark = W->sc.n;
    sb_addc(b, '<'); sb_add(b, e->name);
    /* the namespace nodes, the element's own namespace, the attributes, the namespaces of the attributes */
    for (int k = 0; k < e->na; k++) if (is_nsattr(e->attrs[k])) ser_decl_out(W, e->attrs[k]->name[5] == ':' ? e->attrs[k]->name + 6 : "", e->attrs[k]->value);
    { char *pf = prefix_of(e->name); ser_decl_out(W, pf, e->uri ? e->uri : ""); free(pf); }
    for (int k = 0; k < e->na; k++) {
        xn *a = e->attrs[k];
        if (is_nsattr(a)) continue;
        sb_addc(b, ' '); sb_add(b, a->name);
        if (html && is_bool_attr(e->name, a->name) && !strcasecmp(a->value, a->name)) continue;
        sb_add(b, "=\"");
        esc_out(W, a->value ? a->value : "", 1, 0, html, html && is_uri_attr(a->name));
        sb_addc(b, '"');
    }
    for (int k = 0; k < e->na; k++) {
        xn *a = e->attrs[k];
        if (is_nsattr(a) || !strchr(a->name, ':')) continue;
        char *pf = prefix_of(a->name); ser_decl_out(W, pf, a->uri ? a->uri : ""); free(pf);
    }
    if (html) {
        sb_addc(b, '>');
        if (!strcasecmp(e->name, "head")) {
            sb_add(b, "\r\n<META http-equiv=\"Content-Type\" content=\"");
            sb_add(b, W->S->media ? W->S->media : "text/html");
            if (W->S->ver < 60) sb_add(b, "; charset=UTF-16");
            sb_add(b, "\">\r\n");
        }
        if (is_void_html(e->name) && !e->nk) { W->sc.n = mark; return; }
        int rawc = !strcasecmp(e->name, "script") || !strcasecmp(e->name, "style");
        for (int k = 0; k < e->nk; k++) {
            xn *c = e->kids[k];
            if (rawc && (c->type == XN_TEXT || c->type == XN_CDATA)) { esc_out(W, c->value ? c->value : "", 0, 1, 1, 0); continue; }
            ser_out(W, c, e);
        }
        sb_add(b, "</"); sb_add(b, e->name); sb_addc(b, '>');
        W->sc.n = mark;
        return;
    }
    if (!out_visible(W, e) && !e->full) { sb_add(b, " />"); W->sc.n = mark; return; }
    sb_addc(b, '>');
    int cd = is_cdata_el(W, e);
    for (int k = 0; k < e->nk; k++) {
        xn *c = e->kids[k];
        if (cd && c->type == XN_TEXT && c->value && *c->value) {
            sb_add(b, "<![CDATA[");
            for (const char *p = c->value; *p; p++) { if (!strncmp(p, "]]>", 3)) { sb_add(b, "]]]]><![CDATA[>"); p += 2; } else sb_addc(b, *p); }
            sb_add(b, "]]>");
            continue;
        }
        ser_out(W, c, e);
    }
    sb_add(b, "</"); sb_add(b, e->name); sb_addc(b, '>');
    W->sc.n = mark;
}
static void ser_out(xser *W, xn *n, xn *parent)
{
    (void)parent;
    sb *b = W->b;
    switch (n->type) {
    case XN_WSM: if (W->indent && n->wsend) sb_add(b, "\r\n"); return;
    case XN_TEXT: case XN_CDATA:
        if (W->indent && all_ws(n->value) && n->value && *n->value) { sb_addc(b, ' '); return; }
        if (n->type == XN_CDATA) { sb_add(b, "<![CDATA["); sb_add(b, n->value); sb_add(b, "]]>"); return; }
        esc_out(W, n->value ? n->value : "", 0, n->noesc, W->method == OM_HTML, 0);
        return;
    case XN_COMMENT: sb_add(b, "<!--"); sb_add(b, n->value ? n->value : ""); sb_add(b, "-->"); return;
    case XN_PI:
        sb_add(b, "<?"); sb_add(b, n->name);
        if (n->value && *n->value) { sb_addc(b, ' '); sb_add(b, n->value); }
        sb_add(b, W->method == OM_HTML ? ">" : "?>");
        return;
    case XN_ELEMENT: ser_el(W, n); return;
    default: return;
    }
}
static int out_method(xsheet *S, xn *d)
{
    if (S->method) return !strcmp(S->method, "html") ? OM_HTML : !strcmp(S->method, "text") ? OM_TEXT : OM_XML;
    for (int k = 0; k < d->nk; k++) {
        xn *c = d->kids[k];
        if (c->type == XN_TEXT && !all_ws(c->value)) return OM_XML;
        if (c->type == XN_ELEMENT) return !c->uri && !strcasecmp(c->name, "html") ? OM_HTML : OM_XML;
    }
    return OM_XML;
}
/* the result as text: tno 1 for transformNodeToObject (the declaration of UTF-16 in both versions) */
static char *xs_serialize(xsheet *S, xn *d, int tno)
{
    sb b = { 0 }; sb_add(&b, "");
    xser W; memset(&W, 0, sizeof W);
    W.S = S; W.b = &b; W.tno = tno;
    W.method = out_method(S, d);
    W.indent = S->indent >= 0 ? S->indent : W.method == OM_HTML;
    if (W.method == OM_TEXT) {
        for (int k = 0; k < d->nk; k++) {      /* (all the text of the result) */
            xn *stack[4096]; int ns = 0; stack[ns++] = d->kids[k];
            while (ns) {
                xn *c = stack[--ns];
                if (c->type == XN_TEXT || c->type == XN_CDATA) esc_out(&W, c->value ? c->value : "", 0, 1, 0, 0);
                else if (c->type == XN_ELEMENT) for (int j = c->nk - 1; j >= 0 && ns < 4090; j--) stack[ns++] = c->kids[j];
            }
        }
        return b.p;
    }
    if (W.indent) wsm_mark(d);
    if (W.method == OM_XML && !(S->omit == 1)) {
        sb_add(&b, "<?xml version=\"1.0\"");
        if (tno) { sb_add(&b, " encoding=\""); sb_add(&b, S->encoding ? S->encoding : "UTF-16"); sb_addc(&b, '"'); }
        else if (S->ver < 60) sb_add(&b, " encoding=\"UTF-16\"");
        if (S->standalone >= 0) sb_add(&b, S->standalone ? " standalone=\"yes\"" : " standalone=\"no\"");
        sb_add(&b, "?>");
        if (W.indent) sb_add(&b, "\r\n");
    }
    int doct = 0;
    for (int k = 0; k < d->nk; k++) {
        xn *c = d->kids[k];
        if (c->type == XN_ELEMENT && !doct && (S->doctsys || (W.method == OM_HTML && S->doctpub))) {
            doct = 1;
            sb_add(&b, "<!DOCTYPE "); sb_add(&b, W.method == OM_HTML ? "html" : c->name);
            if (S->doctpub) { sb_add(&b, " PUBLIC \""); sb_add(&b, S->doctpub); sb_addc(&b, '"'); if (S->doctsys) { sb_add(&b, " \""); sb_add(&b, S->doctsys); sb_addc(&b, '"'); } }
            else { sb_add(&b, " SYSTEM \""); sb_add(&b, S->doctsys); sb_addc(&b, '"'); }
            sb_addc(&b, '>');
            if (W.indent && W.method == OM_XML) sb_add(&b, "\r\n");
        }
        ser_out(&W, c, d);
    }
    free(W.sc.p); free(W.sc.u);
    return b.p;
}

/* ---------------------------------------------------------------- the transform: run */
static void wd_run(xt *T, xn *srcnode);
static void xt_free(xt *T)
{
    var_pop(T, 0); free(T->vars);
    if (T->gv) for (int k = 0; k < T->S->nglobs; k++) tv_free(&T->gv[k]);
    free(T->gv); free(T->gstate);
    for (int k = 0; k < T->nkidx; k++) { for (int j = 0; j < T->kidx[k].n; j++) free(T->kidx[k].vals[j]); free(T->kidx[k].nodes); free(T->kidx[k].vals); }
    free(T->kidx);
    for (int k = 0; k < T->nscs; k++) { free(T->scs[k].uri); vb_orelease(T->scs[k].obj); }
    free(T->scs);
    for (int k = 0; k < T->nkeep; k++) vb_orelease((vbobj)T->keep[k]);
    free(T->keep);
    for (int k = 0; k < T->ndocs; k++) vb_orelease((vbobj)T->docs[k]);
    free(T->docs);
    free(T->stopmsg);
}
/* the result tree of a transform (a reference), or 0 with the error raised; *partial: the result so far when it stopped */
static xn *xs_run(xsheet *S, xn *srcnode, xvar *params, int np, xextobj *objs, int nobjs, qname *startmode, xn **partial)
{
    xt T; memset(&T, 0, sizeof T);
    xt *saveT = xs_T; int savever = xs_ver;
    xs_T = &T; xs_ver = S->ver;
    T.S = S; T.params = params; T.nparams = np; T.objs = objs; T.nobjs = nobjs;
    for (int k = 0; k < nobjs; k++)
        if (!xs_is_ext_ns(S, objs[k].uri)) { S->extns = realloc(S->extns, sizeof(char *) * (size_t)(S->nextns + 1)); S->extns[S->nextns++] = sdup(objs[k].uri); }
    T.src = root_of(srcnode);
    xs_docrank(T.src); xs_docrank(S->doc);
    if (S->nglobs) { T.gv = calloc((size_t)S->nglobs, sizeof(tval)); T.gstate = calloc((size_t)S->nglobs, sizeof(int)); }
    xn *res = xn_new(0, XN_DOCUMENT, 0, 0);     /* (the caller's reference) */
    if (!res->d) res->d = calloc(1, sizeof(xdoc));
    res->d->ver = 1;
    T.out = res;
    T.cur = srcnode;
    qname none = { "", "" };
    T.curmode = none;
    if (S->wdxsl) wd_run(&T, srcnode);
    else if (S->simplified) run_body(&T, S->root, srcnode, 1, 1);
    else apply_one(&T, srcnode, startmode ? startmode : &none, 0, 0, 0, 0, 0, 1, 1);
    if (!vb_errpend && T.stopped) xs_raise(T.stopmsg ? T.stopmsg : "", 0);
    if (partial) *partial = 0;
    if (vb_errpend) {
        if (partial) *partial = res; else vb_orelease((vbobj)res);
        res = 0;
    }
    xt_free(&T);
    xs_T = saveT; xs_ver = savever;
    return res;
}
static void xsheet_free(xsheet *S)
{
    if (!S) return;
    /* (the trees of the expressions and instructions are left to the process: a stylesheet is small and compiled once
       per transform; its documents are released) */
    for (int k = 0; k < S->ndocs; k++) vb_orelease((vbobj)S->docs[k]);
    free(S->docs);
    if (S->doc) vb_orelease((vbobj)S->doc);
    free(S->t); free(S->keys); free(S->sets); free(S->globs); free(S->aliases); free(S->spaces);
    for (int k = 0; k < S->nscripts; k++) { free(S->scripts[k].uri); free(S->scripts[k].lang); free(S->scripts[k].code); }
    free(S->scripts);
    for (int k = 0; k < S->nextns; k++) free(S->extns[k]);
    free(S->extns);
    for (int k = 0; k < S->nfmts; k++) { free(S->fmts[k].inf); free(S->fmts[k].nan); }
    free(S->fmts);
    free(S->method); free(S->version); free(S->encoding); free(S->doctpub); free(S->doctsys); free(S->media); free(S->cdata);
    free(S);
}
static xdfmt *dfmt_find(xsheet *S, const char *uri, const char *local)
{
    for (int k = S->nfmts - 1; k >= 0; k--) if (!strcmp(S->fmts[k].name.uri, uri) && !strcmp(S->fmts[k].name.local, local)) return &S->fmts[k];
    return 0;
}
static int sheet_ver(xn *sheet) { xdoc *x = docset(sheet); return x->ver >= 40 ? 60 : 30; }

/* transformNodeToObject: the text of the result read into the document as MSXML reads its stream */
static int enc_ok(const char *enc, const char *s, char *bad, int nbad)
{
#ifndef _WIN32
    if (!enc || !strncasecmp(enc, "utf-", 4) || !strncasecmp(enc, "ucs", 3)) return 1;
    iconv_t cd = iconv_open(enc, "UTF-8");
    if (cd == (iconv_t)-1) return 1;
    int ok = 1;
    for (int i = 0; s[i] && ok;) {
        int j = i; u8next(s, &j);
        char in[8], out[16]; size_t il = (size_t)(j - i), ol = sizeof out;
        memcpy(in, s + i, il);
        char *ip = in, *op = out;
        if (iconv(cd, &ip, &il, &op, &ol) == (size_t)-1) { ok = 0; snprintf(bad, (size_t)nbad, "%s", enc); }
        i = j;
    }
    iconv_close(cd);
    return ok;
#else
    (void)enc; (void)s; (void)bad; (void)nbad;
    return 1;
#endif
}
static int xs_into_doc(xsheet *S, xn *res, xn *target)
{
    int method = out_method(S, res);
    if ((S->doctsys || S->doctpub) && method != OM_TEXT) {
        doc_empty(target);
        xs_raise(xs_ver >= 60 ? "DTD is prohibited." : method == OM_HTML ? "The character '>' was expected." : "Unspecified error", 1);
        return 0;
    }
    char *t = xs_serialize(S, res, 1);
    char bad[100];
    if (method == OM_TEXT && S->encoding && !enc_ok(S->encoding, t, bad, sizeof bad)) {
        free(t); doc_empty(target);
        char m[300]; snprintf(m, sizeof m, "Unable to save character to '%s' encoding.", bad);
        xs_raise(m, 1);
        return 0;
    }
    /* text before the first tag: read (its references), left out */
    const char *p = t;
    while (*p && *p != '<') {
        if (*p == '&') {
            xparse P; memset(&P, 0, sizeof P);
            P.s = t; P.n = (int)strlen(t); P.i = (int)(p - t) + 1; P.line = 1;
            sb x = { 0 }; sb_add(&x, "");
            if (!read_ref(&P, &x)) { sb_free(&x); doc_empty(target); xs_raise(P.reason ? P.reason : "", 1); free(P.reason); free(P.esrc); free(t); return 0; }
            sb_free(&x); free(P.reason); free(P.esrc);
            p = t + P.i;
            continue;
        }
        p++;
    }
    if (!*p) { doc_empty(target); free(t); return 1; }
    /* a declaration of another encoding than the stream's */
    if (!strncmp(p, "<?xml ", 6)) {
        const char *e = strstr(p, "encoding=\""), *end = strstr(p, "?>");
        if (e && end && e < end) {
            e += 10;
            const char *q = strchr(e, '"');
            const char *want = S->encoding ? S->encoding : "UTF-16";
            if (q && ((size_t)(q - e) != strlen(want) || strncasecmp(e, want, (size_t)(q - e)))) {
                doc_empty(target); free(t);
                xs_raise("Switch from current encoding to specified encoding not supported.", 1);
                return 0;
            }
        }
    }
    int ok = doc_parse(target, p, (int)strlen(p));
    if (!ok) {
        vb_i32 code = target->d->ecode;
        if (code == (vb_i32)0xC00CE55Fu || code == (vb_i32)0xC00CE558u) { doc_empty(target); doc_seterr(target, 0, 0, 0, 0, 0, 0); free(t); return 1; }
        const char *reason = code == (vb_i32)0xC00CE56Du || code == (vb_i32)0xC00CE002u ? "" : target->d->ereason ? target->d->ereason : "";
        char *r = sdup(reason);
        doc_empty(target);
        vb_raise_srv(E_FAIL_, vb_sfromutf8(xs_ver >= 60 ? "msxml6.dll" : "msxml3.dll"), vb_sfromutf8(r), 1);
        free(r); free(t);
        return 0;
    }
    free(t);
    return 1;
}
/* node.transformNode(stylesheet) / transformNodeToObject(stylesheet, document) */
static vbvar xs_transform_node(xn *n, vbvar sheetv, int toobj, vbvar target)
{
    xn *sn = vnode(sheetv);
    if (!sn && (sheetv.vt & 0xFFF) == VT_DISPATCH && !sheetv.u.o) { vb_raise(5); return vb_v_empty(); }   /* (Nothing: E_INVALIDARG
                                                   without a text, VB6's 5 - DEV-COM438b xmlerr) */
    if (!sn) { xerr(E_INVALIDARG_, "The parameter is incorrect."); return vb_v_empty(); }
    xn *sheet = sn->type == XN_DOCUMENT ? sn : sn->doc ? sn->doc : root_of(sn);
    int ver = sheet_ver(sheet);
    int savever = xs_ver; xs_ver = ver;
    xn *tgt = 0;
    if (toobj) {
        tgt = vnode(target);
        if (!tgt || tgt->type != XN_DOCUMENT) { xs_ver = savever; xerr(E_INVALIDARG_, "The parameter is incorrect."); return vb_v_empty(); }
    }
    xsheet *S = xs_compile(sheet, ver);
    if (!S) { xs_ver = savever; return vb_v_empty(); }
    xn *res = xs_run(S, n, 0, 0, 0, 0, 0, 0);
    vbvar r = vb_v_empty();
    if (res) {
        if (toobj) xs_into_doc(S, res, tgt);
        else { char *t = xs_serialize(S, res, 0); r = vstr_free(t); }
        vb_orelease((vbobj)res);
    }
    xsheet_free(S);
    xs_ver = savever;
    return r;
}

/* ---------------------------------------------------------------- XSLTemplate, IXSLProcessor */
typedef struct { vbobjh h; xn *sheet; int ver; } xtemplate;
typedef struct {
    vbobjh h; xtemplate *owner; xn *input; int rs;
    vbobj outobj; char *outstr;
    xvar *params; int nparams;
    xextobj *objs; int nobjs;
    qname mode;
} xproc;
extern const vb_class vb_cls_xml_template, vb_cls_xml_template60, vb_cls_xml_processor;
static void xtemplate_clear(vbobj o) { xtemplate *t = (xtemplate *)o; if (t->sheet) vb_orelease((vbobj)t->sheet); t->sheet = 0; }
static void xproc_clear(vbobj o)
{
    xproc *p = (xproc *)o;
    if (p->owner) vb_orelease((vbobj)p->owner);
    if (p->input) vb_orelease((vbobj)p->input);
    if (p->outobj) vb_orelease(p->outobj);
    free(p->outstr);
    for (int k = 0; k < p->nparams; k++) { free(p->params[k].uri); free(p->params[k].local); tv_free(&p->params[k].v); }
    free(p->params);
    for (int k = 0; k < p->nobjs; k++) { free(p->objs[k].uri); vb_orelease(p->objs[k].obj); }
    free(p->objs);
    free(p->mode.uri); free(p->mode.local);
    memset((char *)p + sizeof(vbobjh), 0, sizeof *p - sizeof(vbobjh));
}
static void xs_err_ver(int ver, vb_i32 hr, const char *text)
{
    sb b = { 0 }; sb_add(&b, text); sb_add(&b, "\r\n");
    vb_raise_srv(hr, vb_sfromutf8(ver >= 60 ? "msxml6.dll" : "msxml3.dll"), vb_sfromutf8(b.p), 0);
    sb_free(&b);
}
static vbvar xtemplate_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xtemplate *t = (xtemplate *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    *found = 1;
    if (!strcmp(name, "stylesheet")) {
        if (!set) return retnode(t->sheet);
        xn *d = vnode(argv[argc - 1]);
        if (!d || d->type != XN_DOCUMENT || !d->d || !d->d->ft) {
            xs_err_ver(t->ver, E_FAIL_, "The XSL stylesheet document must be free threaded in order to be used with the XSLTemplate object.");
            return vb_v_empty();
        }
        /* compiled now: its errors come here */
        int savever = xs_ver;
        xsheet *S = xs_compile(d, sheet_ver(d));
        xs_ver = savever;
        if (!S) return vb_v_empty();
        xsheet_free(S);
        vb_oaddref((vbobj)d);
        if (t->sheet) vb_orelease((vbobj)t->sheet);
        t->sheet = d;
        return vb_v_empty();
    }
    if (!strcmp(name, "createprocessor")) {
        if (!t->sheet) { xs_err_ver(t->ver, E_FAIL_, "Required property does not have a valid value."); return vb_v_empty(); }
        xproc *p = (xproc *)vb_onew(&vb_cls_xml_processor);
        p->owner = t; vb_oaddref((vbobj)t);
        p->mode.uri = sdup(""); p->mode.local = sdup("");
        return retobj((vbobj)p);
    }
    *found = 0;
    return vb_v_empty();
}
static int tv_from_param(vbvar v, tval *out, int ver)   /* 0: Type mismatch (raised) */
{
    int vt = v.vt & 0xFFF;
    if (vt == VT_DISPATCH) {
        vbobj o = v.u.o ? vb_oid(v.u.o) : 0;
        if (o && (o->cls == &vb_cls_xml_nodelist || o->cls == &vb_cls_xml_selection || is_node_class(o->cls))) { *out = variant_to_tv(v); return 1; }
        if (ver >= 60) xs_err_ver(ver, (vb_i32)0x80020005u, "Type mismatch.");
        else xs_err_ver(ver, E_INVALIDARG_, "The parameter is incorrect.");
        return 0;
    }
    if (vt == VT_EMPTY) { if (ver < 60) xs_err_ver(ver, (vb_i32)0x80020005u, "Type mismatch."); return 0; }
    *out = variant_to_tv(v);
    return 1;
}
static vbvar xproc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xproc *p = (xproc *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    int ver = p->owner ? p->owner->ver : 30;
    *found = 1;
    if (!strcmp(name, "input")) {
        if (!set) return retnode(p->input);
        vbvar v = argv[argc - 1];
        xn *n = vnode(v);
        if (!n) {
            if ((v.vt & 0xFFF) == VT_BSTR) { xs_err_ver(ver, (vb_i32)0x8007007Bu, "The filename, directory name, or volume label syntax is incorrect."); return vb_v_empty(); }
            xs_err_ver(ver, E_INVALIDARG_, "The parameter is incorrect."); return vb_v_empty();
        }
        vb_oaddref((vbobj)n);
        if (p->input) vb_orelease((vbobj)p->input);
        p->input = n; p->rs = 2;
        return vb_v_empty();
    }
    if (!strcmp(name, "output")) {
        if (set) {
            vbvar v = argv[argc - 1];
            if (p->outobj) vb_orelease(p->outobj);
            p->outobj = 0;
            if ((v.vt & 0xFFF) == VT_DISPATCH && v.u.o) { p->outobj = vb_oid(v.u.o); vb_oaddref(p->outobj); }
            return vb_v_empty();
        }
        if (p->outobj) return retobj(p->outobj);
        return vstr(p->outstr ? p->outstr : "");
    }
    if (!strcmp(name, "ownertemplate")) return retobj((vbobj)p->owner);
    if (!strcmp(name, "readystate")) return vb_v_l(p->rs);
    if (!strcmp(name, "stylesheet")) return retnode(p->owner ? p->owner->sheet : 0);
    if (!strcmp(name, "startmode")) return vstr(p->mode.local);
    if (!strcmp(name, "startmodeuri")) return vstr(p->mode.uri);
    if (!strcmp(name, "setstartmode")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *m = argstr(argv[0]), *u = argc > 1 && !missing(argc, argv, 1) ? argstr(argv[1]) : sdup("");
        free(p->mode.local); free(p->mode.uri); p->mode.local = m; p->mode.uri = u;
        return vb_v_empty();
    }
    if (!strcmp(name, "reset")) { p->rs = p->input ? 2 : 0; free(p->outstr); p->outstr = 0; return vb_v_empty(); }
    if (!strcmp(name, "addparameter")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *nm = argstr(argv[0]), *u = argc > 2 && !missing(argc, argv, 2) ? argstr(argv[2]) : sdup("");
        int k;
        for (k = 0; k < p->nparams; k++) if (!strcmp(p->params[k].local, nm) && !strcmp(p->params[k].uri, u)) break;
        if ((argv[1].vt & 0xFFF) == VT_EMPTY && ver >= 60) {   /* (6.0: Empty takes it away) */
            if (k < p->nparams) { free(p->params[k].uri); free(p->params[k].local); tv_free(&p->params[k].v); p->params[k] = p->params[--p->nparams]; }
            free(nm); free(u); return vb_v_empty();
        }
        tval v;
        if (!tv_from_param(argv[1], &v, ver)) { free(nm); free(u); return vb_v_empty(); }
        if (k < p->nparams) { tv_free(&p->params[k].v); p->params[k].v = v; free(nm); free(u); return vb_v_empty(); }
        p->params = realloc(p->params, sizeof(xvar) * (size_t)(p->nparams + 1));
        p->params[p->nparams].uri = u; p->params[p->nparams].local = nm; p->params[p->nparams].v = v; p->nparams++;
        return vb_v_empty();
    }
    if (!strcmp(name, "addobject")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *u = argstr(argv[1]);
        vbobj obj = (argv[0].vt & 0xFFF) == VT_DISPATCH && argv[0].u.o ? vb_oid(argv[0].u.o) : 0;
        int k;
        for (k = 0; k < p->nobjs; k++) if (!strcmp(p->objs[k].uri, u)) break;
        if (!obj) {
            if (ver < 60) { free(u); vb_raise(5); return vb_v_empty(); }
            if (k < p->nobjs) { free(p->objs[k].uri); vb_orelease(p->objs[k].obj); p->objs[k] = p->objs[--p->nobjs]; }
            free(u); return vb_v_empty();
        }
        vb_oaddref(obj);
        if (k < p->nobjs) { vb_orelease(p->objs[k].obj); p->objs[k].obj = obj; free(u); return vb_v_empty(); }
        p->objs = realloc(p->objs, sizeof(xextobj) * (size_t)(p->nobjs + 1));
        p->objs[p->nobjs].uri = u; p->objs[p->nobjs].obj = obj; p->nobjs++;
        return vb_v_empty();
    }
    if (!strcmp(name, "transform")) {
        if (!p->input || !p->owner || !p->owner->sheet) { xs_err_ver(ver, E_FAIL_, "Required property does not have a valid value."); return vb_v_empty(); }
        int savever = xs_ver;
        xsheet *S = xs_compile(p->owner->sheet, sheet_ver(p->owner->sheet));
        if (!S) { xs_ver = savever; return vb_v_empty(); }
        qname mode = { p->mode.uri, p->mode.local };
        xn *partial = 0;
        xn *res = xs_run(S, p->input, p->params, p->nparams, p->objs, p->nobjs, &mode, &partial);
        xn *tgt = p->outobj && is_node_class(p->outobj->cls) && ((xn *)p->outobj)->type == XN_DOCUMENT ? (xn *)p->outobj : 0;
        if (res) {
            if (tgt) xs_into_doc(S, res, tgt);
            else { free(p->outstr); p->outstr = xs_serialize(S, res, 0); }
            vb_orelease((vbobj)res);
            p->rs = 4;
        } else if (partial) {
            if (!tgt) { free(p->outstr); p->outstr = xs_serialize(S, partial, 0); }
            vb_orelease((vbobj)partial);
        }
        xsheet_free(S);
        xs_ver = savever;
        return vb_v_bool(-1);
    }
    *found = 0;
    return vb_v_empty();
}
static void xtemplate_init30(vbobj o) { ((xtemplate *)o)->ver = 30; }
static void xtemplate_init60(vbobj o) { ((xtemplate *)o)->ver = 60; }
const vb_class vb_cls_xml_template = { "IXSLTemplate", sizeof(xtemplate), xtemplate_init30, 0, xtemplate_clear, 0, 0, 0, 0, 0, 0, xtemplate_member };
const vb_class vb_cls_xml_template60 = { "IXSLTemplate", sizeof(xtemplate), xtemplate_init60, 0, xtemplate_clear, 0, 0, 0, 0, 0, 0, xtemplate_member };
const vb_class vb_cls_xml_processor = { "IXSLProcessor", sizeof(xproc), 0, 0, xproc_clear, 0, 0, 0, 0, 0, 0, xproc_member };

/* ---------------------------------------------------------------- WD-xsl (MSXML 2.0 / 3.0): XSL patterns, the last
   template that matches, no built-in templates */
static nset *wd_select(xn *n, const char *query)
{
    xq Q; memset(&Q, 0, sizeof Q);
    Q.q = query; Q.n = (int)strlen(query);
    xdoc ds = *docset(n); ds.xpath = 0;
    Q.ds = &ds; Q.xpath = 0;
    xexpr *e = q_expr(&Q);
    if (!Q.err) { q_ws(&Q); if (Q.i < Q.n) unexpected(&Q); }
    nset *res = calloc(1, sizeof(nset));
    if (!Q.err) {
        xval v = xeval(&Q, e, n, 1, 1);
        if (v.t == XV_SET) { *res = v.s; v.s.v = 0; }
        else if (xv_bool(&v)) ns_add(res, n);   /* (a test that gives true: the node itself) */
        xv_free(&v);
    }
    xe_free(e);
    if (Q.err) {
        sb b = { 0 };
        sb_add(&b, Q.emsg); sb_add(&b, "\r\n\r\n");
        sb_addn(&b, Q.q, Q.eb); sb_add(&b, "-->"); sb_addn(&b, Q.q + Q.eb, Q.ee - Q.eb); sb_add(&b, "<--"); sb_add(&b, Q.q + Q.ee);
        xs_raise(b.p, 0);
        sb_free(&b); free(Q.emsg);
        free(res->v); free(res);
        return 0;
    }
    return res;
}
static int wd_matches(xn *tpl, xn *n)
{
    const char *m = xattr(tpl, "match");
    if (!m) return 1;
    /* the node matches when a selection from it or one of its ancestors gives it */
    for (xn *p = n; p; p = xs_up(p)) {
        nset *s = wd_select(p, m);
        if (!s) return 0;
        int r = 0;
        for (int k = 0; k < s->n; k++) if (s->v[k] == n) r = 1;
        free(s->v); free(s);
        if (r) return 1;
        if (n->type == XN_DOCUMENT) break;
    }
    /* (a pattern from the root: "/") */
    if (!strcmp(m, "/")) return n->type == XN_DOCUMENT;
    return 0;
}
static void wd_body(xt *T, xn *el, xn *ctx);
static void wd_apply(xt *T, xn *n)
{
    xn *root = doc_root(T->S->doc), *best = 0;
    for (int k = 0; k < root->nk && !vb_errpend; k++) {
        xn *t = root->kids[k];
        if (t->type == XN_ELEMENT && t->uri && !strcmp(t->uri, WDXSL_NS) && !strcmp(local_of(t->name), "template") && wd_matches(t, n)) best = t;
    }
    if (best && !vb_errpend) {
        if (++T->depth > 3000) { xs_raise("Stack overflow.", 1); T->depth--; return; }
        wd_body(T, best, n);
        T->depth--;
    }
}
typedef struct { xn *n; char *s; double d; int isnum; } wdkey;
static void wd_order(xn *ctx, const char *order, nset *s)
{
    (void)ctx;
    if (!order || s->n < 2) return;
    /* the keys, last first: a stable sort for each */
    char *keys[16]; int desc[16], nk = 0;
    for (const char *p = order; *p && nk < 16;) {
        while (*p && (is_ws((unsigned char)*p) || *p == ';')) p++;
        if (!*p) break;
        int d = 0;
        if (*p == '+' || *p == '-') { d = *p == '-'; p++; while (is_ws((unsigned char)*p)) p++; }
        const char *e = p; int depth = 0; char q = 0;
        while (*e && (q || depth || *e != ';')) { if (q) { if (*e == q) q = 0; } else if (*e == '\'' || *e == '"') q = *e; else if (*e == '(' || *e == '[') depth++; else if (*e == ')' || *e == ']') depth--; e++; }
        keys[nk] = sdupn(p, (int)(e - p)); desc[nk] = d; nk++;
        p = e;
    }
    for (int k = nk - 1; k >= 0 && !vb_errpend; k--) {
        wdkey *v = calloc((size_t)s->n, sizeof(wdkey));
        for (int i = 0; i < s->n && !vb_errpend; i++) {
            v[i].n = s->v[i];
            xq Q; memset(&Q, 0, sizeof Q); Q.q = keys[k]; Q.n = (int)strlen(keys[k]);
            xdoc ds = *docset(s->v[i]); ds.xpath = 0; Q.ds = &ds;
            xexpr *e = q_expr(&Q);
            if (!Q.err) {
                xval x = xeval(&Q, e, s->v[i], 1, 1);
                if (x.t == XV_NUM) { v[i].isnum = 1; v[i].d = x.num; }
                else if (x.t == XV_SET) v[i].s = x.s.n ? text_of(x.s.v[0]) : sdup("");
                else v[i].s = xv_str(&x);
                xv_free(&x);
            } else { v[i].s = sdup(""); free(Q.emsg); }
            xe_free(e);
        }
        /* insertion sort: stable */
        for (int i = 1; i < s->n; i++) {
            wdkey x = v[i]; int j = i - 1;
            for (; j >= 0; j--) {
                int c = x.isnum && v[j].isnum ? (x.d < v[j].d ? -1 : x.d > v[j].d) : text_collate(x.s ? x.s : "", v[j].s ? v[j].s : "", 0);
                if (desc[k]) c = -c;
                if (c >= 0) break;
                v[j + 1] = v[j];
            }
            v[j + 1] = x;
        }
        for (int i = 0; i < s->n; i++) { s->v[i] = v[i].n; free(v[i].s); }
        free(v);
    }
    for (int k = 0; k < nk; k++) free(keys[k]);
}
static void wd_instr(xt *T, xn *e, xn *ctx)
{
    if (!e->uri || strcmp(e->uri, WDXSL_NS)) {          /* a literal element */
        xn *o = out_element(T, e->name, e->uri);
        for (int k = 0; k < e->na; k++) {
            if (is_nsattr(e->attrs[k])) { if (strcmp(e->attrs[k]->value, WDXSL_NS)) out_nsdecl(o, e->attrs[k]->name[5] == ':' ? e->attrs[k]->name + 6 : "", e->attrs[k]->value); continue; }
            xn *save = T->out; T->out = o; out_set_attr(T, e->attrs[k]->name, e->attrs[k]->uri, e->attrs[k]->value); T->out = save;
        }
        xn *save = T->out; T->out = o;
        wd_body(T, e, ctx);
        T->out = save;
        return;
    }
    const char *nm = local_of(e->name);
    if (!strcmp(nm, "apply-templates") || !strcmp(nm, "for-each")) {
        const char *sel = xattr(e, "select");
        nset *s;
        if (sel) { s = wd_select(ctx, sel); if (!s) return; }
        else { s = calloc(1, sizeof(nset)); for (int k = 0; k < ctx->nk; k++) ns_add(s, ctx->kids[k]); }
        wd_order(ctx, xattr(e, "order-by"), s);
        for (int k = 0; k < s->n && !vb_errpend; k++) {
            if (nm[0] == 'a') wd_apply(T, s->v[k]); else wd_body(T, e, s->v[k]);
        }
        free(s->v); free(s);
    } else if (!strcmp(nm, "value-of")) {
        const char *sel = xattr(e, "select");
        if (!sel) { char *t = text_of(ctx); out_text(T, t, 0); free(t); return; }
        nset *s = wd_select(ctx, sel);
        if (!s) return;
        if (s->n) { char *t = text_of(s->v[0]); out_text(T, t, 0); free(t); }
        free(s->v); free(s);
    } else if (!strcmp(nm, "if") || !strcmp(nm, "when")) {
        const char *t = xattr(e, "test") ? xattr(e, "test") : xattr(e, "expr");
        nset *s = t ? wd_select(ctx, t) : 0;
        if (s && s->n) wd_body(T, e, ctx);
        if (s) { free(s->v); free(s); }
    } else if (!strcmp(nm, "choose")) {
        for (int k = 0; k < e->nk && !vb_errpend; k++) {
            xn *c = e->kids[k];
            if (c->type != XN_ELEMENT) continue;
            if (!strcmp(local_of(c->name), "otherwise")) { wd_body(T, c, ctx); return; }
            const char *t = xattr(c, "test");
            nset *s = t ? wd_select(ctx, t) : 0;
            int ok = s && s->n;
            if (s) { free(s->v); free(s); }
            if (ok) { wd_body(T, c, ctx); return; }
        }
    } else if (!strcmp(nm, "attribute")) {
        xn *d = rtf_new(T); xn *save = T->out; T->out = d; wd_body(T, e, ctx); T->out = save;
        char *v = sv_node(d);
        out_set_attr(T, xattr(e, "name") ? xattr(e, "name") : "", "", v);
        free(v);
    } else if (!strcmp(nm, "element")) {
        xn *o = out_element(T, xattr(e, "name") ? xattr(e, "name") : "", "");
        xn *save = T->out; T->out = o; wd_body(T, e, ctx); T->out = save;
    } else if (!strcmp(nm, "comment") || !strcmp(nm, "pi")) {
        xn *d = rtf_new(T); xn *save = T->out; T->out = d; wd_body(T, e, ctx); T->out = save;
        char *v = sv_node(d);
        xn *c = nm[0] == 'c' ? xn_new(out_doc(T->out), XN_COMMENT, 0, v) : xn_new(out_doc(T->out), XN_PI, xattr(e, "name") ? xattr(e, "name") : "", v);
        out_node(T, c);
        free(v);
    } else if (!strcmp(nm, "copy")) {
        if (ctx->type == XN_ELEMENT) {
            xn *o = out_element(T, ctx->name, ctx->uri);
            xn *save = T->out; T->out = o; wd_body(T, e, ctx); T->out = save;
        } else if (ctx->type == XN_DOCUMENT) wd_body(T, e, ctx);
        else copy_node(T, ctx, 0);
    } else if (!strcmp(nm, "cdata")) {
        xn *d = rtf_new(T); xn *save = T->out; T->out = d; wd_body(T, e, ctx); T->out = save;
        char *v = sv_node(d);
        xn *c = xn_new(out_doc(T->out), XN_CDATA, 0, v); out_node(T, c);
        free(v);
    } else if (!strcmp(nm, "entity-ref")) {
        sb b = { 0 }; sb_addc(&b, '&'); sb_add(&b, xattr(e, "name") ? xattr(e, "name") : ""); sb_addc(&b, ';');
        out_text(T, b.p, 1); sb_free(&b);
    } else if (!strcmp(nm, "text")) {
        for (int k = 0; k < e->nk; k++) if (e->kids[k]->type == XN_TEXT || e->kids[k]->type == XN_CDATA) out_text(T, e->kids[k]->value, 0);
    } else if (!strcmp(nm, "eval") || !strcmp(nm, "script")) {
        /* (scripts of WD-xsl: not run) */
    }
}
static void wd_body(xt *T, xn *el, xn *ctx)
{
    for (int k = 0; k < el->nk && !vb_errpend; k++) {
        xn *c = el->kids[k];
        if (c->type == XN_TEXT || c->type == XN_CDATA) { if (!all_ws(c->value)) out_text(T, c->value, 0); continue; }
        if (c->type == XN_ELEMENT) wd_instr(T, c, ctx);
    }
}
static void wd_run(xt *T, xn *srcnode)
{
    T->S->omit = 1;
    wd_apply(T, srcnode);
}

/* (xml.c: node.transformNode, transformNodeToObject) */
vbvar vb_xml_transform(xn *n, vbvar sheet, int toobj, vbvar target) { return xs_transform_node(n, sheet, toobj, target); }
