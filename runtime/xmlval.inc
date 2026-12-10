/* xmlval.inc - validation of MSXML (Phase 33), included at the end of xml.c: the DTD (DOCTYPE, ELEMENT, ATTLIST,
 * ENTITY; the internal and the external subset, entity reference nodes, default attributes, ID), XSD (4.0 / 6.0:
 * XMLSchemaCache, xsi:schemaLocation, simple types with their facets, complex types, extension, xsi:type, xsi:nil,
 * any, key / keyref / unique), XDR (3.0: x-schema: and the cache; datatypes of urn:schemas-microsoft-com:datatypes),
 * validateOnParse, validate, validateNode, the IXMLDOMParseError of each with errorXPath and allErrors, and the
 * texts and HRESULTs of msxml3.dll / msxml6.dll (VB6 oracle DEV-33 r_xmlval in the Win7 VM).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#define XSD_NS "http://www.w3.org/2001/XMLSchema"
#define XSI_NS "http://www.w3.org/2001/XMLSchema-instance"
#define XDR_NS "urn:schemas-microsoft-com:xml-data"

/* ---------------------------------------------------------------- the declarations (an arena per grammar) */
typedef struct { void **v; int n, c; } vec;
enum { GK_DTD = 1, GK_XSD, GK_XDR };
enum { CP_EL = 1, CP_SEQ, CP_CHO, CP_ANY };
enum { CT_EMPTY = 1, CT_ANY, CT_ELTS, CT_SIMPLE };
enum { AT_CDATA = 0, AT_ID, AT_IDREF, AT_IDREFS, AT_ENTITY, AT_ENTITIES, AT_NMTOKEN, AT_NMTOKENS, AT_ENUM, AT_NOTATION };
typedef struct edecl edecl;
typedef struct ctype ctype;
typedef struct stype stype;
typedef struct cp {
    int k, min, max, ord;                       /* max -1: unbounded; ord: its place in the model (Expecting) */
    char *uri, *local;                          /* CP_EL: its name (DTD: the qualified name in local) */
    edecl *d;                                   /* CP_EL: the declaration (0: by name, DTD / XDR) */
    char *ns; int pc;                           /* CP_ANY: namespace, processContents (0 strict, 1 lax, 2 skip) */
    vec kids;
} cp;
typedef struct ntr { int from, to; cp *leaf; } ntr;
typedef struct nfa { int ns, final; ntr *t; int nt, ct; } nfa;
typedef struct adecl {
    char *uri, *local; stype *st; int use;      /* use: 0 optional, 1 required */
    char *dflt, *fixed; int dt; vec en;         /* DTD: its type, the names of an enumeration */
    char *sdt;                                  /* XDR: dt:type */
} adecl;
struct ctype {
    char *name; int kind, mixed, anyattr, open, dtdmixed, xdr;
    cp *model; nfa *n; vec attrs; stype *st; ctype *base;
    xn *src; int built, building;
};
typedef struct ipath { int desc, nst; struct { char *uri, *local; int any, attr; } st[8]; } ipath;
typedef struct idc { int kind; char *name, *refer; vec sel; vec fld; } idc;    /* kind: 1 key, 2 unique, 3 keyref */
struct edecl {
    char *uri, *local; ctype *ct; stype *st; int nillable, declared;
    char *dflt, *fixed, *sdt; vec idc; xn *src; int built, building; char *tref;   /* tref: XDR, before the fix up */
};
typedef struct rx rx;
struct stype {
    char *name; int bt; const char *dtname; stype *base, *item; int variety;   /* variety: 0 atomic, 1 list, 2 union */
    vec members;
    int len, minlen, maxlen, totd, fracd, ws;     /* -1: none; ws: 0 preserve, 1 replace, 2 collapse */
    char *mininc, *maxinc, *minexc, *maxexc;
    vec en; char *entext; vec pat; vec patsrc;
    xn *src; int built, building;
};
struct gram {
    int kind, refs, qualified;
    char *tns, *url;
    void **blk; int nblk, cblk;                 /* the arena */
    vec **vecs; int nvec, cvec;
    vec el, ct, st, at, ent;                    /* the global declarations; DTD: its entities (name, text pairs) */
    xn *src;                                    /* the schema document (a reference) */
    char *err; vb_i32 ecode;
    char *root; int extunloaded;
};
static void *ga(gram *g, size_t n)
{
    void *p = calloc(1, n ? n : 1);
    if (g->nblk == g->cblk) { g->cblk = g->cblk * 2 + 32; g->blk = realloc(g->blk, sizeof(void *) * (size_t)g->cblk); }
    g->blk[g->nblk++] = p;
    return p;
}
static char *gs(gram *g, const char *s) { if (!s) return 0; size_t n = strlen(s); char *r = ga(g, n + 1); memcpy(r, s, n); return r; }
static char *gsn(gram *g, const char *s, int n) { char *r = ga(g, (size_t)n + 1); memcpy(r, s, (size_t)n); return r; }
static void vpush(gram *g, vec *v, void *x)
{
    if (v->n == v->c) {
        if (!v->v && g) { if (g->nvec == g->cvec) { g->cvec = g->cvec * 2 + 16; g->vecs = realloc(g->vecs, sizeof(vec *) * (size_t)g->cvec); } g->vecs[g->nvec++] = v; }
        v->c = v->c * 2 + 4; v->v = realloc(v->v, sizeof(void *) * (size_t)v->c);
    }
    v->v[v->n++] = x;
}
static gram *gram_new(int kind) { gram *g = calloc(1, sizeof(gram)); g->kind = kind; g->refs = 1; return g; }
static void gram_release(gram *g)
{
    if (!g || --g->refs > 0) return;
    for (int k = 0; k < g->nvec; k++) free(g->vecs[k]->v);
    free(g->vecs);
    if (g->src) vb_orelease((vbobj)g->src);
    for (int k = 0; k < g->nblk; k++) free(g->blk[k]);
    free(g->blk); free(g->err);
    free(g);
}
static cp *cp_new(gram *g, int k) { cp *p = ga(g, sizeof(cp)); p->k = k; p->min = p->max = 1; return p; }
static int nm_eq(const char *a, const char *b) { return !strcmp(a ? a : "", b ? b : ""); }
static edecl *gel_find(gram *g, const char *uri, const char *local)
{
    for (int k = 0; k < g->el.n; k++) {
        edecl *e = g->el.v[k];
        if (!strcmp(e->local, local) && (g->kind != GK_XSD || nm_eq(e->uri, uri))) return e;
    }
    return 0;
}

/* ---------------------------------------------------------------- the content model: an automaton */
static int nfa_state(nfa *n) { return n->ns++; }
static void nfa_edge(nfa *n, int f, int t, cp *leaf)
{
    if (n->nt == n->ct) { n->ct = n->ct * 2 + 16; n->t = realloc(n->t, sizeof(ntr) * (size_t)n->ct); }
    n->t[n->nt].from = f; n->t[n->nt].to = t; n->t[n->nt].leaf = leaf; n->nt++;
}
static int nfa_frag(nfa *n, cp *p, int s);
static int nfa_one(nfa *n, cp *p, int s)
{
    if (p->k == CP_EL || p->k == CP_ANY) { int t = nfa_state(n); nfa_edge(n, s, t, p); return t; }
    if (p->k == CP_SEQ) { int cur = s; for (int k = 0; k < p->kids.n; k++) cur = nfa_frag(n, p->kids.v[k], cur); return cur; }
    int e = nfa_state(n);
    if (!p->kids.n) nfa_edge(n, s, e, 0);
    for (int k = 0; k < p->kids.n; k++) { int x = nfa_frag(n, p->kids.v[k], s); nfa_edge(n, x, e, 0); }
    return e;
}
static int nfa_frag(nfa *n, cp *p, int s)
{
    if (p->max == 0) return s;
    int min = p->min > 64 ? 64 : p->min, max = p->max;
    if (max > 64 && max - min > 32) max = -1;
    int cur = s;
    for (int i = 0; i < min; i++) cur = nfa_one(n, p, cur);
    if (max < 0) {
        int a = nfa_state(n); nfa_edge(n, cur, a, 0);
        int b = nfa_one(n, p, a); nfa_edge(n, b, a, 0);
        return a;
    }
    for (int i = min; i < max; i++) {
        int nx = nfa_one(n, p, cur), e = nfa_state(n);
        nfa_edge(n, cur, e, 0); nfa_edge(n, nx, e, 0);
        cur = e;
    }
    return cur;
}
static void cp_order(cp *p, int *ord) { if (p->k == CP_EL || p->k == CP_ANY) p->ord = (*ord)++; for (int k = 0; k < p->kids.n; k++) cp_order(p->kids.v[k], ord); }
static nfa *nfa_of(ctype *ct)
{
    if (ct->n) return ct->n;
    nfa *n = calloc(1, sizeof(nfa));
    int s = nfa_state(n);
    if (ct->model) { int ord = 0; cp_order(ct->model, &ord); n->final = nfa_frag(n, ct->model, s); }
    else n->final = s;
    ct->n = n;
    return n;
}
static void nfa_close(nfa *n, char *set)
{
    for (int ch = 1; ch;) {
        ch = 0;
        for (int k = 0; k < n->nt; k++) if (!n->t[k].leaf && set[n->t[k].from] && !set[n->t[k].to]) { set[n->t[k].to] = 1; ch = 1; }
    }
}

/* ---------------------------------------------------------------- XSD regular expressions (the pattern facet) */
enum { RX_CHAR = 1, RX_CLASS, RX_DOT, RX_ALT, RX_SEQ, RX_REP };
typedef struct rcls { int neg; unsigned (*r)[2]; int nr; char esc[16]; int ne; struct rcls *sub; } rcls;
struct rx { int k; unsigned c; rcls *cl; struct rx **kid; int nk; int min, max; };
typedef struct { const unsigned *p; int n, i; int bad; } rxp;
static rx *rx_node(int k) { rx *r = calloc(1, sizeof(rx)); r->k = k; return r; }
static void rx_add(rx *r, rx *k) { r->kid = realloc(r->kid, sizeof(rx *) * (size_t)(r->nk + 1)); r->kid[r->nk++] = k; }
static void rcls_free(rcls *c) { if (!c) return; free(c->r); rcls_free(c->sub); free(c); }
static void rx_free(rx *r) { if (!r) return; for (int k = 0; k < r->nk; k++) rx_free(r->kid[k]); free(r->kid); rcls_free(r->cl); free(r); }
static void rcls_range(rcls *c, unsigned a, unsigned b) { c->r = realloc(c->r, sizeof(unsigned[2]) * (size_t)(c->nr + 1)); c->r[c->nr][0] = a; c->r[c->nr][1] = b; c->nr++; }
static int esc_match(char e, unsigned c)
{
    switch (e) {
    case 'd': return c >= '0' && c <= '9';
    case 's': return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    case 'w': return !(c == ' ' || c == '\t' || c == '\n' || c == '\r') && (c >= 0x80 || isalnum((int)c));
    case 'i': return name_start(c);
    case 'c': return name_char(c);
    case 'L': return c >= 0x80 ? 1 : isalpha((int)c);
    case 'U': return c < 0x80 ? isupper((int)c) : 1;
    case 'l': return c < 0x80 ? islower((int)c) : 1;
    case 'N': return c >= '0' && c <= '9';
    case '*': return 1;
    case 'D': return !esc_match('d', c);
    case 'S': return !esc_match('s', c);
    case 'W': return !esc_match('w', c);
    case 'I': return !esc_match('i', c);
    case 'C': return !esc_match('c', c);
    }
    return 0;
}
static int rcls_match(rcls *c, unsigned ch)
{
    int in = 0;
    for (int k = 0; k < c->nr && !in; k++) if (ch >= c->r[k][0] && ch <= c->r[k][1]) in = 1;
    for (int k = 0; k < c->ne && !in; k++) if (esc_match(c->esc[k], ch)) in = 1;
    if (c->neg) in = !in;
    if (in && c->sub && rcls_match(c->sub, ch)) in = 0;
    return in;
}
static char rx_escclass(rxp *P, unsigned e)      /* \d \p{L} ...: its class letter, or 0 */
{
    if (strchr("dDsSwWiIcC", (int)e)) return (char)e;
    if (e == 'p' || e == 'P') {
        char nm[16] = { 0 }; int k = 0;
        if (P->i < P->n && P->p[P->i] == '{') { P->i++; while (P->i < P->n && P->p[P->i] != '}' && k < 15) nm[k++] = (char)P->p[P->i++]; if (P->i < P->n) P->i++; }
        char r = !strcmp(nm, "L") ? 'L' : !strcmp(nm, "Lu") ? 'U' : !strcmp(nm, "Ll") ? 'l' : nm[0] == 'N' ? 'N' : '*';
        if (e == 'P') r = r == 'N' ? 'D' : r == '*' ? '*' : r;   /* (approximate) */
        return r;
    }
    return 0;
}
static unsigned rx_esclit(unsigned e) { return e == 'n' ? '\n' : e == 'r' ? '\r' : e == 't' ? '\t' : e; }
static rcls *rx_class(rxp *P)                    /* after '[' */
{
    rcls *c = calloc(1, sizeof(rcls));
    if (P->i < P->n && P->p[P->i] == '^') { c->neg = 1; P->i++; }
    int first = 1;
    while (P->i < P->n && (P->p[P->i] != ']' || first)) {
        first = 0;
        unsigned ch = P->p[P->i];
        if (ch == '-' && P->i + 1 < P->n && P->p[P->i + 1] == '[') { P->i += 2; c->sub = rx_class(P); continue; }
        P->i++;
        if (ch == '\\' && P->i < P->n) {
            unsigned e = P->p[P->i++];
            char k = rx_escclass(P, e);
            if (k) { if (c->ne < 16) c->esc[c->ne++] = k; continue; }
            ch = rx_esclit(e);
        }
        unsigned hi = ch;
        if (P->i + 1 < P->n && P->p[P->i] == '-' && P->p[P->i + 1] != ']' && P->p[P->i + 1] != '[') {
            P->i++; hi = P->p[P->i++];
            if (hi == '\\' && P->i < P->n) hi = rx_esclit(P->p[P->i++]);
        }
        rcls_range(c, ch, hi);
    }
    if (P->i < P->n) P->i++; else P->bad = 1;
    return c;
}
static rx *rx_alt(rxp *P);
static rx *rx_atom(rxp *P)
{
    unsigned ch = P->p[P->i++];
    if (ch == '(') { rx *r = rx_alt(P); if (P->i < P->n && P->p[P->i] == ')') P->i++; else P->bad = 1; return r; }
    if (ch == '[') { rx *r = rx_node(RX_CLASS); r->cl = rx_class(P); return r; }
    if (ch == '.') return rx_node(RX_DOT);
    if (ch == '\\' && P->i < P->n) {
        unsigned e = P->p[P->i++];
        char k = rx_escclass(P, e);
        if (k) { rx *r = rx_node(RX_CLASS); r->cl = calloc(1, sizeof(rcls)); r->cl->esc[r->cl->ne++] = k; return r; }
        ch = rx_esclit(e);
    }
    rx *r = rx_node(RX_CHAR); r->c = ch; return r;
}
static rx *rx_seq(rxp *P)
{
    rx *s = rx_node(RX_SEQ);
    while (P->i < P->n && P->p[P->i] != '|' && P->p[P->i] != ')') {
        rx *a = rx_atom(P);
        while (P->i < P->n && (P->p[P->i] == '*' || P->p[P->i] == '+' || P->p[P->i] == '?' || P->p[P->i] == '{')) {
            rx *r = rx_node(RX_REP); rx_add(r, a);
            unsigned q = P->p[P->i++];
            if (q == '*') { r->min = 0; r->max = -1; }
            else if (q == '+') { r->min = 1; r->max = -1; }
            else if (q == '?') { r->min = 0; r->max = 1; }
            else {
                int a1 = 0, b1 = -2;
                while (P->i < P->n && P->p[P->i] >= '0' && P->p[P->i] <= '9') a1 = a1 * 10 + (int)(P->p[P->i++] - '0');
                if (P->i < P->n && P->p[P->i] == ',') {
                    P->i++; b1 = -1;
                    if (P->i < P->n && P->p[P->i] >= '0' && P->p[P->i] <= '9') { b1 = 0; while (P->i < P->n && P->p[P->i] >= '0' && P->p[P->i] <= '9') b1 = b1 * 10 + (int)(P->p[P->i++] - '0'); }
                }
                if (P->i < P->n && P->p[P->i] == '}') P->i++; else P->bad = 1;
                r->min = a1; r->max = b1 == -2 ? a1 : b1;
            }
            a = r;
        }
        rx_add(s, a);
    }
    return s;
}
static rx *rx_alt(rxp *P)
{
    rx *a = rx_node(RX_ALT);
    rx_add(a, rx_seq(P));
    while (P->i < P->n && P->p[P->i] == '|') { P->i++; rx_add(a, rx_seq(P)); }
    return a;
}
static unsigned *u32_of(const char *s, int *n)
{
    int len = (int)strlen(s), k = 0;
    unsigned *r = malloc(sizeof(unsigned) * (size_t)(len + 1));
    for (int i = 0; i < len;) r[k++] = u8next(s, &i);
    *n = k;
    return r;
}
static rx *rx_compile(const char *pat)
{
    rxp P; int n; unsigned *u = u32_of(pat, &n);
    P.p = u; P.n = n; P.i = 0; P.bad = 0;
    rx *r = rx_alt(&P);
    if (P.i < P.n) P.bad = 1;
    free(u);
    if (P.bad) { rx_free(r); return 0; }
    return r;
}
/* matching: a Thompson automaton of the expression, simulated over the characters */
typedef struct { int from, to; rx *on; } rtr;
typedef struct { int ns; rtr *t; int nt, ct; } rnfa;
static int rn_state(rnfa *n) { return n->ns++; }
static void rn_edge(rnfa *n, int f, int t, rx *on) { if (n->nt == n->ct) { n->ct = n->ct * 2 + 32; n->t = realloc(n->t, sizeof(rtr) * (size_t)n->ct); } n->t[n->nt].from = f; n->t[n->nt].to = t; n->t[n->nt].on = on; n->nt++; }
static int rn_build(rnfa *n, rx *r, int s)
{
    switch (r->k) {
    case RX_CHAR: case RX_CLASS: case RX_DOT: { int t = rn_state(n); rn_edge(n, s, t, r); return t; }
    case RX_SEQ: { int cur = s; for (int k = 0; k < r->nk; k++) cur = rn_build(n, r->kid[k], cur); return cur; }
    case RX_ALT: { int e = rn_state(n); for (int k = 0; k < r->nk; k++) rn_edge(n, rn_build(n, r->kid[k], s), e, 0); return e; }
    case RX_REP: {
        int cur = s, min = r->min > 200 ? 200 : r->min, max = r->max > 200 ? -1 : r->max;
        for (int i = 0; i < min; i++) cur = rn_build(n, r->kid[0], cur);
        if (max < 0) { int a = rn_state(n); rn_edge(n, cur, a, 0); rn_edge(n, rn_build(n, r->kid[0], a), a, 0); return a; }
        for (int i = min; i < max; i++) { int nx = rn_build(n, r->kid[0], cur), e = rn_state(n); rn_edge(n, cur, e, 0); rn_edge(n, nx, e, 0); cur = e; }
        return cur;
    }
    }
    return s;
}
static int rx_on(rx *r, unsigned c)
{
    if (r->k == RX_CHAR) return r->c == c;
    if (r->k == RX_DOT) return c != '\n' && c != '\r';
    return rcls_match(r->cl, c);
}
static int rx_match(rx *r, const char *s)
{
    rnfa n = { 0 };
    int st = rn_state(&n), fin = rn_build(&n, r, st);
    char *cur = calloc((size_t)n.ns, 1), *nx = calloc((size_t)n.ns, 1);
    cur[st] = 1;
    int len; unsigned *u = u32_of(s, &len), ok = 1;
    for (int i = 0; ok; i++) {
        for (int ch = 1; ch;) { ch = 0; for (int k = 0; k < n.nt; k++) if (!n.t[k].on && cur[n.t[k].from] && !cur[n.t[k].to]) { cur[n.t[k].to] = 1; ch = 1; } }
        if (i == len) break;
        memset(nx, 0, (size_t)n.ns);
        int any = 0;
        for (int k = 0; k < n.nt; k++) if (n.t[k].on && cur[n.t[k].from] && rx_on(n.t[k].on, u[i])) { nx[n.t[k].to] = 1; any = 1; }
        char *t = cur; cur = nx; nx = t;
        if (!any) ok = 0;
    }
    ok = ok && cur[fin];
    free(cur); free(nx); free(u); free(n.t);
    return (int)ok;
}

/* ---------------------------------------------------------------- simple types: the built in ones */
enum { BT_ANY = 0, BT_STRING, BT_NAME, BT_NCNAME, BT_ID, BT_IDREF, BT_ENTITY, BT_NMTOKEN, BT_QNAME, BT_URI, BT_LANG,
       BT_BOOL, BT_DEC, BT_INT, BT_FLOAT, BT_DATE, BT_DATETIME, BT_TIME, BT_DUR, BT_GYM, BT_GY, BT_GMD, BT_GD, BT_GM,
       BT_HEX, BT_B64 };
static gram *bt_gram;
static stype *bt_find(const char *local);
static stype *bt_make(const char *name, int bt, int ws, const char *mininc, const char *maxinc, const char *list)
{
    stype *s = ga(bt_gram, sizeof(stype));
    s->name = gs(bt_gram, name); s->bt = bt; s->dtname = s->name; s->ws = ws;
    s->len = s->minlen = s->maxlen = s->totd = s->fracd = -1;
    s->mininc = mininc ? gs(bt_gram, mininc) : 0; s->maxinc = maxinc ? gs(bt_gram, maxinc) : 0;
    if (list) { s->variety = 1; s->item = bt_find(list); s->minlen = 1; }
    s->built = 1;
    vpush(bt_gram, &bt_gram->st, s);
    return s;
}
static stype *bt_find(const char *local)
{
    if (!bt_gram) {
        bt_gram = gram_new(GK_XSD);
        bt_make("anySimpleType", BT_ANY, 0, 0, 0, 0); bt_make("string", BT_STRING, 0, 0, 0, 0);
        bt_make("normalizedString", BT_STRING, 1, 0, 0, 0); bt_make("token", BT_STRING, 2, 0, 0, 0);
        bt_make("language", BT_LANG, 2, 0, 0, 0); bt_make("Name", BT_NAME, 2, 0, 0, 0); bt_make("NCName", BT_NCNAME, 2, 0, 0, 0);
        bt_make("ID", BT_ID, 2, 0, 0, 0); bt_make("IDREF", BT_IDREF, 2, 0, 0, 0); bt_make("ENTITY", BT_ENTITY, 2, 0, 0, 0);
        bt_make("NMTOKEN", BT_NMTOKEN, 2, 0, 0, 0); bt_make("QName", BT_QNAME, 2, 0, 0, 0); bt_make("NOTATION", BT_QNAME, 2, 0, 0, 0);
        bt_make("anyURI", BT_URI, 2, 0, 0, 0);
        bt_make("IDREFS", BT_IDREF, 2, 0, 0, "IDREF"); bt_make("ENTITIES", BT_ENTITY, 2, 0, 0, "ENTITY"); bt_make("NMTOKENS", BT_NMTOKEN, 2, 0, 0, "NMTOKEN");
        bt_make("boolean", BT_BOOL, 2, 0, 0, 0); bt_make("decimal", BT_DEC, 2, 0, 0, 0); bt_make("integer", BT_INT, 2, 0, 0, 0);
        bt_make("nonPositiveInteger", BT_INT, 2, 0, "0", 0); bt_make("negativeInteger", BT_INT, 2, 0, "-1", 0);
        bt_make("long", BT_INT, 2, "-9223372036854775808", "9223372036854775807", 0);
        bt_make("int", BT_INT, 2, "-2147483648", "2147483647", 0); bt_make("short", BT_INT, 2, "-32768", "32767", 0);
        bt_make("byte", BT_INT, 2, "-128", "127", 0); bt_make("nonNegativeInteger", BT_INT, 2, "0", 0, 0);
        bt_make("unsignedLong", BT_INT, 2, "0", "18446744073709551615", 0); bt_make("unsignedInt", BT_INT, 2, "0", "4294967295", 0);
        bt_make("unsignedShort", BT_INT, 2, "0", "65535", 0); bt_make("unsignedByte", BT_INT, 2, "0", "255", 0);
        bt_make("positiveInteger", BT_INT, 2, "1", 0, 0);
        bt_make("float", BT_FLOAT, 2, 0, 0, 0); bt_make("double", BT_FLOAT, 2, 0, 0, 0);
        bt_make("duration", BT_DUR, 2, 0, 0, 0); bt_make("dateTime", BT_DATETIME, 2, 0, 0, 0); bt_make("time", BT_TIME, 2, 0, 0, 0);
        bt_make("date", BT_DATE, 2, 0, 0, 0); bt_make("gYearMonth", BT_GYM, 2, 0, 0, 0); bt_make("gYear", BT_GY, 2, 0, 0, 0);
        bt_make("gMonthDay", BT_GMD, 2, 0, 0, 0); bt_make("gDay", BT_GD, 2, 0, 0, 0); bt_make("gMonth", BT_GM, 2, 0, 0, 0);
        bt_make("hexBinary", BT_HEX, 2, 0, 0, 0); bt_make("base64Binary", BT_B64, 2, 0, 0, 0);
    }
    for (int k = 0; k < bt_gram->st.n; k++) { stype *s = bt_gram->st.v[k]; if (!strcmp(s->name, local)) return s; }
    return 0;
}

/* ---------------------------------------------------------------- values: their lexical forms */
static char *ws_norm(const char *s, int ws)      /* replace / collapse */
{
    sb b = { 0 }; sb_add(&b, "");
    if (ws == 0) { sb_add(&b, s); return b.p; }
    int sp = 0;
    for (const char *p = s; *p; p++) {
        int w = is_ws((unsigned char)*p);
        if (ws == 1) { sb_addc(&b, w ? ' ' : *p); continue; }
        if (w) { sp = 1; continue; }
        if (sp && b.n) sb_addc(&b, ' ');
        sp = 0; sb_addc(&b, *p);
    }
    return b.p;
}
static int name_check(const char *s, int nc)     /* 0, or 0xC00CE504 / 505 */
{
    int i = 0, first = 1;
    if (!*s) return (int)0xC00CE504u;
    while (s[i]) {
        unsigned c = u8next(s, &i);
        if (first ? !name_start(c) || (nc && c == ':') : !name_char(c) || (nc && c == ':')) return first ? (int)0xC00CE504u : (int)0xC00CE505u;
        first = 0;
    }
    return 0;
}
static int nmtoken_check(const char *s)
{
    int i = 0;
    if (!*s) return (int)0xC00CE505u;
    while (s[i]) { unsigned c = u8next(s, &i); if (!name_char(c)) return (int)0xC00CE505u; }
    return 0;
}
static int lex_digits(const char **p) { int k = 0; while (isdigit((unsigned char)**p)) { (*p)++; k++; } return k; }
static int lex_dec(const char *s, int integer)
{
    const char *p = s;
    if (*p == '+' || *p == '-') p++;
    int a = lex_digits(&p), b = 0;
    if (*p == '.' && !integer) { p++; b = lex_digits(&p); }
    return !*p && a + b > 0;
}
static int lex_float(const char *s)
{
    if (!strcmp(s, "INF") || !strcmp(s, "-INF") || !strcmp(s, "NaN")) return 1;
    const char *p = s;
    if (*p == '+' || *p == '-') p++;
    int a = lex_digits(&p), b = 0;
    if (*p == '.') { p++; b = lex_digits(&p); }
    if (a + b == 0) return 0;
    if (*p == 'e' || *p == 'E') { p++; if (*p == '+' || *p == '-') p++; if (!lex_digits(&p)) return 0; }
    return !*p;
}
static int days_in(int y, int m) { static const int d[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 }; if (m == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0)) return 29; return m >= 1 && m <= 12 ? d[m - 1] : 0; }
static int lex_tz(const char *p)
{
    if (!*p) return 1;
    if (!strcmp(p, "Z")) return 1;
    if ((*p == '+' || *p == '-') && isdigit((unsigned char)p[1]) && isdigit((unsigned char)p[2]) && p[3] == ':' && isdigit((unsigned char)p[4]) && isdigit((unsigned char)p[5]) && !p[6])
        return (p[1] - '0') * 10 + (p[2] - '0') <= 14 && (p[4] - '0') * 10 + (p[5] - '0') < 60;
    return 0;
}
static const char *lex_ymd(const char *p)        /* -?YYYY-MM-DD: after it, or 0 */
{
    if (*p == '-') p++;
    const char *b = p;
    if (lex_digits(&p) < 4) return 0;
    int y = atoi(b);
    if (*p++ != '-' || !isdigit((unsigned char)p[0]) || !isdigit((unsigned char)p[1]) || p[2] != '-') return 0;
    int m = (p[0] - '0') * 10 + (p[1] - '0'); p += 3;
    if (!isdigit((unsigned char)p[0]) || !isdigit((unsigned char)p[1])) return 0;
    int d = (p[0] - '0') * 10 + (p[1] - '0'); p += 2;
    if (m < 1 || m > 12 || d < 1 || d > days_in(y, m)) return 0;
    return p;
}
static const char *lex_hms(const char *p)
{
    if (!isdigit((unsigned char)p[0]) || !isdigit((unsigned char)p[1]) || p[2] != ':' || !isdigit((unsigned char)p[3]) || !isdigit((unsigned char)p[4]) || p[5] != ':' ||
        !isdigit((unsigned char)p[6]) || !isdigit((unsigned char)p[7])) return 0;
    int h = (p[0] - '0') * 10 + (p[1] - '0'), mi = (p[3] - '0') * 10 + (p[4] - '0'), se = (p[6] - '0') * 10 + (p[7] - '0');
    if (h > 24 || mi > 59 || se > 60) return 0;
    p += 8;
    if (*p == '.') { p++; if (!lex_digits(&p)) return 0; }
    return p;
}
static int lex_of(int bt, const char *v)
{
    const char *p;
    switch (bt) {
    case BT_BOOL: return !strcmp(v, "true") || !strcmp(v, "false") || !strcmp(v, "1") || !strcmp(v, "0");
    case BT_DEC: return lex_dec(v, 0);
    case BT_INT: return lex_dec(v, 1);
    case BT_FLOAT: return lex_float(v);
    case BT_DATE: p = lex_ymd(v); return p && lex_tz(p);
    case BT_DATETIME: p = lex_ymd(v); if (!p || *p != 'T') return 0; p = lex_hms(p + 1); return p && lex_tz(p);
    case BT_TIME: p = lex_hms(v); return p && lex_tz(p);
    case BT_HEX: { int n = 0; for (p = v; *p; p++, n++) if (!isxdigit((unsigned char)*p)) return 0; return n % 2 == 0; }
    case BT_DUR: return *v == 'P' || (*v == '-' && v[1] == 'P');
    default: return 1;
    }
}
/* a decimal as sign, integer digits (no leading zeros), fraction digits (no trailing zeros) */
static void dec_parts(const char *v, int *neg, char *ip, char *fp)
{
    const char *p = v; *neg = 0;
    if (*p == '+' || *p == '-') { *neg = *p == '-'; p++; }
    while (*p == '0' && isdigit((unsigned char)p[1])) p++;
    int k = 0; while (isdigit((unsigned char)*p) && k < 120) ip[k++] = *p++;
    ip[k] = 0;
    if (!strcmp(ip, "0")) ip[0] = 0;
    k = 0;
    if (*p == '.') { p++; while (isdigit((unsigned char)*p) && k < 120) fp[k++] = *p++; }
    fp[k] = 0;
    while (k > 0 && fp[k - 1] == '0') fp[--k] = 0;
    if (!ip[0] && !fp[0]) *neg = 0;
}
static int dec_cmp(const char *a, const char *b)
{
    char ia[128], fa[128], ib[128], fb[128]; int na, nb;
    dec_parts(a, &na, ia, fa); dec_parts(b, &nb, ib, fb);
    if (na != nb) return na ? -1 : 1;
    int r;
    if (strlen(ia) != strlen(ib)) r = strlen(ia) < strlen(ib) ? -1 : 1;
    else if ((r = strcmp(ia, ib)) == 0) r = strcmp(fa, fb);
    r = r < 0 ? -1 : r > 0;
    return na ? -r : r;
}
static int val_cmp(int bt, const char *a, const char *b)
{
    if (bt == BT_DEC || bt == BT_INT) return dec_cmp(a, b);
    if (bt == BT_FLOAT) { double x = strtod(a, 0), y = strtod(b, 0); return x < y ? -1 : x > y; }
    int r = strcmp(a, b); return r < 0 ? -1 : r > 0;
}
static int u8len(const char *s) { int k = 0; for (int i = 0; s[i];) { u8next(s, &i); k++; } return k; }

/* a value against a simple type: 0, or the HRESULT and the first lines of the text in *msg */
static vb_i32 st_check(stype *st, const char *raw, char **msg);
static vb_i32 st_fail(char **msg, vb_i32 code, const char *fmt, const char *a, const char *b, const char *c)
{
    char m[1200]; snprintf(m, sizeof m, fmt, a, b, c);
    *msg = sdup(m);
    return code;
}
static vb_i32 st_atomic(stype *st, const char *v, char **msg)
{
    const char *dn = st->dtname ? st->dtname : "string";
    char num[16];
    switch (st->bt) {
    case BT_NAME: case BT_NCNAME: case BT_ID: case BT_IDREF: case BT_ENTITY: case BT_QNAME: {
        int r = st->bt == BT_QNAME ? 0 : name_check(v, st->bt != BT_NAME);
        if (st->bt == BT_QNAME) { r = name_check(v, 0); }
        if (r) return st_fail(msg, r, "%s\r\nError parsing '%s' as %s datatype.", r == (int)0xC00CE504u ? "A name was started with an invalid character." : "A name contained an invalid character.", v, dn);
        break;
    }
    case BT_NMTOKEN: {
        int r = nmtoken_check(v);
        if (r) return st_fail(msg, r, "%s\r\nError parsing '%s' as %s datatype.", "A name contained an invalid character.", v, dn);
        break;
    }
    default:
        if (!lex_of(st->bt, v)) return st_fail(msg, (vb_i32)0xC00CE201u, "Error parsing '%s' as %s datatype.", v, dn, 0);
    }
    /* the facets, from the type up to the built in one */
    for (stype *t = st; t; t = t->variety == 0 ? t->base : 0) {
        int len = u8len(v);
        if (t->len >= 0 && len != t->len) { snprintf(num, sizeof num, "%d", t->len); return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "length", num); }
        if (t->minlen >= 0 && len < t->minlen) { snprintf(num, sizeof num, "%d", t->minlen); return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "minLength", num); }
        if (t->maxlen >= 0 && len > t->maxlen) { snprintf(num, sizeof num, "%d", t->maxlen); return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "maxLength", num); }
        if (t->pat.n) {
            int ok = 0;
            for (int k = 0; k < t->pat.n && !ok; k++) ok = !t->pat.v[k] || rx_match(t->pat.v[k], v);
            if (!ok) return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "pattern", t->patsrc.v[0]);
        }
        if (t->en.n) {
            int ok = 0;
            for (int k = 0; k < t->en.n && !ok; k++) ok = (st->bt == BT_DEC || st->bt == BT_INT || st->bt == BT_FLOAT) ? !val_cmp(st->bt, v, t->en.v[k]) : !strcmp(v, t->en.v[k]);
            if (!ok) return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "enumeration", t->entext ? t->entext : "");
        }
        if (st->bt == BT_DEC || st->bt == BT_INT) {
            char ip[128], fp[128]; int ng;
            dec_parts(v, &ng, ip, fp);
            if (t->totd >= 0 && (int)(strlen(ip) + strlen(fp)) > t->totd) { snprintf(num, sizeof num, "%d", t->totd); return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "totalDigits", num); }
            if (t->fracd >= 0 && (int)strlen(fp) > t->fracd) { snprintf(num, sizeof num, "%d", t->fracd); return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "fractionDigits", num); }
        }
        if (st->bt == BT_DEC || st->bt == BT_INT || st->bt == BT_FLOAT || st->bt == BT_DATE || st->bt == BT_DATETIME || st->bt == BT_TIME) {
            if (t->maxinc && val_cmp(st->bt, v, t->maxinc) > 0) return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "maxInclusive", t->maxinc);
            if (t->maxexc && val_cmp(st->bt, v, t->maxexc) >= 0) return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "maxExclusive", t->maxexc);
            if (t->mininc && val_cmp(st->bt, v, t->mininc) < 0) return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "minInclusive", t->mininc);
            if (t->minexc && val_cmp(st->bt, v, t->minexc) <= 0) return st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "minExclusive", t->minexc);
        }
    }
    return 0;
}
static int st_ws(stype *st) { for (stype *t = st; t; t = t->base) if (t->ws) return t->ws; return 0; }
static vb_i32 st_check(stype *st, const char *raw, char **msg)
{
    *msg = 0;
    if (!st) return 0;
    if (st->variety == 2) {                      /* a union: one of its members */
        for (int k = 0; k < st->members.n; k++) { char *m = 0; vb_i32 r = st_check(st->members.v[k], raw, &m); free(m); if (!r) return 0; }
        char *v = ws_norm(raw, 2);
        vb_i32 r = st_fail(msg, (vb_i32)0xC00CE201u, "Error parsing '%s' as %s datatype.", v, "union", 0);
        free(v);
        return r;
    }
    if (st->variety == 1) {                      /* a list: each item, then the facets of the list */
        char *v = ws_norm(raw, 2);
        int items = 0;
        for (char *p = v; *p;) {
            char *q = strchr(p, ' ');
            char *it = q ? sdupn(p, (int)(q - p)) : sdup(p);
            vb_i32 r = st_check(st->item, it, msg);
            free(it);
            if (r) { free(v); return r; }
            items++;
            p = q ? q + 1 : p + strlen(p);
        }
        char num[16], cnt[16]; snprintf(cnt, sizeof cnt, "%d", items); (void)cnt;
        vb_i32 r = 0;
        if (st->len >= 0 && items != st->len) { snprintf(num, sizeof num, "%d", st->len); r = st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "length", num); }
        else if (st->minlen >= 0 && items < st->minlen && st->name && strcmp(st->name, "NMTOKENS") && strcmp(st->name, "IDREFS") && strcmp(st->name, "ENTITIES")) { snprintf(num, sizeof num, "%d", st->minlen); r = st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "minLength", num); }
        else if (st->maxlen >= 0 && items > st->maxlen) { snprintf(num, sizeof num, "%d", st->maxlen); r = st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "maxLength", num); }
        else if (st->en.n) {
            int ok = 0; for (int k = 0; k < st->en.n && !ok; k++) ok = !strcmp(v, st->en.v[k]);
            if (!ok) r = st_fail(msg, (vb_i32)0xC00CE169u, "'%s' violates %s constraint of '%s'.", v, "enumeration", st->entext ? st->entext : "");
        }
        free(v);
        return r;
    }
    char *v = ws_norm(raw, st_ws(st));
    vb_i32 r = st_atomic(st, v, msg);
    free(v);
    return r;
}
/* XDR: dt:type */
static vb_i32 xdr_check(const char *dt, const char *raw, adecl *en, char **msg)
{
    *msg = 0;
    if (!dt) return 0;
    char *v = trim_dup(raw);
    int ok = 1;
    if (!strcmp(dt, "int") || !strcmp(dt, "i4") || !strcmp(dt, "i2") || !strcmp(dt, "i1") || !strcmp(dt, "i8") || !strncmp(dt, "ui", 2)) {
        ok = lex_dec(v, 1);
        if (ok && (!strcmp(dt, "int") || !strcmp(dt, "i4"))) ok = dec_cmp(v, "2147483647") <= 0 && dec_cmp(v, "-2147483648") >= 0;
    } else if (!strcmp(dt, "float") || !strcmp(dt, "r8") || !strcmp(dt, "r4") || !strcmp(dt, "number") || !strcmp(dt, "fixed.14.4")) ok = lex_float(v);
    else if (!strcmp(dt, "boolean")) ok = !strcmp(v, "0") || !strcmp(v, "1");
    else if (!strcmp(dt, "date")) { const char *p = lex_ymd(v); ok = p && !*p; }
    else if (!strcmp(dt, "dateTime") || !strcmp(dt, "dateTime.tz")) { const char *p = lex_ymd(v); if (p && *p == 'T') p = lex_hms(p + 1); else if (p && *p) p = 0; ok = p && (!*p || lex_tz(p)); }
    else if (!strcmp(dt, "time") || !strcmp(dt, "time.tz")) { const char *p = lex_hms(v); ok = p && (!*p || lex_tz(p)); }
    else if (!strcmp(dt, "enumeration") && en) { ok = 0; for (int k = 0; k < en->en.n && !ok; k++) ok = !strcmp(v, en->en.v[k]); if (!ok) { free(v); return st_fail(msg, (vb_i32)0xC00CE017u, "%s", "", 0, 0); } }
    vb_i32 r = ok ? 0 : st_fail(msg, (vb_i32)0xC00CE201u, "Error parsing '%s' as %s datatype.", v, dt, 0);
    free(v);
    return r;
}

/* ---------------------------------------------------------------- the DTD */
typedef struct { const char *s; int n, i; } dsc;
static void d_ws(dsc *D) { while (D->i < D->n && is_ws((unsigned char)D->s[D->i])) D->i++; }
static int d_starts(dsc *D, const char *t) { size_t k = strlen(t); return (size_t)(D->n - D->i) >= k && !memcmp(D->s + D->i, t, k); }
static char *d_name(dsc *D, gram *g)
{
    int b = D->i, j = D->i;
    if (j >= D->n) return 0;
    unsigned c = u8next(D->s, &j);
    if (!name_start(c)) return 0;
    D->i = j;
    while (D->i < D->n) { j = D->i; c = u8next(D->s, &j); if (!name_char(c)) break; D->i = j; }
    return gsn(g, D->s + b, D->i - b);
}
static char *d_lit(dsc *D, gram *g)
{
    if (D->i >= D->n || (D->s[D->i] != '"' && D->s[D->i] != '\'')) return 0;
    char q = D->s[D->i++]; int b = D->i;
    while (D->i < D->n && D->s[D->i] != q) D->i++;
    char *r = gsn(g, D->s + b, D->i - b);
    if (D->i < D->n) D->i++;
    return r;
}
static void d_skipdecl(dsc *D)                   /* to the '>' of a declaration (quotes skipped) */
{
    while (D->i < D->n && D->s[D->i] != '>') {
        if (D->s[D->i] == '"' || D->s[D->i] == '\'') { char q = D->s[D->i++]; while (D->i < D->n && D->s[D->i] != q) D->i++; }
        if (D->i < D->n) D->i++;
    }
    if (D->i < D->n) D->i++;
}
static char *refs_expand(gram *g, const char *s, int chars_only)   /* character references (and the predefined entities) */
{
    sb b = { 0 }; sb_add(&b, "");
    for (const char *p = s; *p; p++) {
        if (*p == '&' && p[1] == '#') {
            const char *q = p + 2; unsigned long v = 0; int hex = *q == 'x';
            if (hex) q++;
            while (*q && *q != ';') { v = hex ? v * 16 + (unsigned long)(isdigit((unsigned char)*q) ? *q - '0' : tolower((unsigned char)*q) - 'a' + 10) : v * 10 + (unsigned long)(*q - '0'); q++; }
            if (*q == ';') { sb_utf8(&b, (unsigned)v); p = q; continue; }
        }
        if (!chars_only && *p == '&') {
            const char *t = !strncmp(p, "&lt;", 4) ? "<" : !strncmp(p, "&gt;", 4) ? ">" : !strncmp(p, "&amp;", 5) ? "&" : !strncmp(p, "&quot;", 6) ? "\"" : !strncmp(p, "&apos;", 6) ? "'" : 0;
            if (t) { sb_add(&b, t); p = strchr(p, ';'); continue; }
        }
        sb_addc(&b, *p);
    }
    char *r = gs(g, b.p); sb_free(&b);
    return r;
}
static edecl *dtd_el(gram *g, const char *name)
{
    edecl *e = gel_find(g, 0, name);
    if (e) return e;
    e = ga(g, sizeof(edecl)); e->local = gs(g, name); e->built = 1;
    e->ct = ga(g, sizeof(ctype)); e->ct->kind = CT_ANY; e->ct->built = 1;
    vpush(g, &g->el, e);
    return e;
}
static cp *dtd_particle(dsc *D, gram *g);
static void dtd_occ(dsc *D, cp *p)
{
    if (D->i < D->n) {
        char c = D->s[D->i];
        if (c == '*') { p->min = 0; p->max = -1; D->i++; }
        else if (c == '+') { p->min = 1; p->max = -1; D->i++; }
        else if (c == '?') { p->min = 0; p->max = 1; D->i++; }
    }
}
static cp *dtd_group(dsc *D, gram *g)            /* after '(' */
{
    cp *grp = cp_new(g, CP_SEQ); int sep = 0;
    for (;;) {
        d_ws(D);
        cp *p = dtd_particle(D, g);
        if (!p) break;
        vpush(g, &grp->kids, p);
        d_ws(D);
        if (D->i < D->n && (D->s[D->i] == ',' || D->s[D->i] == '|')) { sep = D->s[D->i]; D->i++; continue; }
        break;
    }
    if (D->i < D->n && D->s[D->i] == ')') D->i++;
    if (sep == '|') grp->k = CP_CHO;
    dtd_occ(D, grp);
    return grp;
}
static cp *dtd_particle(dsc *D, gram *g)
{
    if (D->i < D->n && D->s[D->i] == '(') { D->i++; return dtd_group(D, g); }
    char *nm = d_name(D, g);
    if (!nm) return 0;
    cp *p = cp_new(g, CP_EL); p->local = nm;
    dtd_occ(D, p);
    return p;
}
static void dtd_decls(gram *g, const char *s, int n, int external)
{
    dsc D = { s, n, 0 };
    for (;;) {
        d_ws(&D);
        if (D.i >= D.n) break;
        if (d_starts(&D, "<!--")) { const char *e = strstr(D.s + D.i + 4, "-->"); D.i = e && e < D.s + D.n ? (int)(e - D.s) + 3 : D.n; continue; }
        if (d_starts(&D, "<?")) { const char *e = strstr(D.s + D.i, "?>"); D.i = e && e < D.s + D.n ? (int)(e - D.s) + 2 : D.n; continue; }
        if (D.s[D.i] == '%') { while (D.i < D.n && D.s[D.i] != ';') D.i++; D.i++; continue; }
        if (d_starts(&D, "<![")) {                /* INCLUDE / IGNORE: (left out) */
            const char *e = strstr(D.s + D.i, "]]>"); D.i = e && e < D.s + D.n ? (int)(e - D.s) + 3 : D.n; continue;
        }
        if (d_starts(&D, "<!ELEMENT")) {
            D.i += 9; d_ws(&D);
            char *nm = d_name(&D, g);
            d_ws(&D);
            if (!nm) { d_skipdecl(&D); continue; }
            edecl *e = dtd_el(g, nm);
            if (e->declared) { d_skipdecl(&D); continue; }
            e->declared = 1;
            ctype *ct = e->ct;
            if (d_starts(&D, "EMPTY")) { ct->kind = CT_EMPTY; D.i += 5; }
            else if (d_starts(&D, "ANY")) { ct->kind = CT_ANY; D.i += 3; }
            else if (D.i < D.n && D.s[D.i] == '(') {
                int save = D.i;
                D.i++; d_ws(&D);
                if (d_starts(&D, "#PCDATA")) {
                    D.i += 7;
                    ct->kind = CT_ELTS; ct->mixed = 1; ct->dtdmixed = 1;
                    cp *ch = cp_new(g, CP_CHO); ch->min = 0; ch->max = -1;
                    for (;;) {
                        d_ws(&D);
                        if (D.i < D.n && D.s[D.i] == '|') { D.i++; d_ws(&D); char *en = d_name(&D, g); if (en) { cp *p = cp_new(g, CP_EL); p->local = en; vpush(g, &ch->kids, p); } continue; }
                        break;
                    }
                    if (D.i < D.n && D.s[D.i] == ')') D.i++;
                    if (D.i < D.n && D.s[D.i] == '*') D.i++;
                    ct->model = ch->kids.n ? ch : 0;
                } else {
                    D.i = save + 1;
                    ct->kind = CT_ELTS;
                    ct->model = dtd_group(&D, g);
                }
            }
            d_skipdecl(&D);
            continue;
        }
        if (d_starts(&D, "<!ATTLIST")) {
            D.i += 9; d_ws(&D);
            char *en = d_name(&D, g);
            if (!en) { d_skipdecl(&D); continue; }
            edecl *e = dtd_el(g, en);
            for (;;) {
                d_ws(&D);
                if (D.i >= D.n || D.s[D.i] == '>') break;
                char *an = d_name(&D, g);
                if (!an) break;
                adecl *a = ga(g, sizeof(adecl)); a->local = an;
                d_ws(&D);
                static const char *tn[] = { "CDATA", "IDREFS", "IDREF", "ID", "ENTITIES", "ENTITY", "NMTOKENS", "NMTOKEN", "NOTATION" };
                static const int tv[] = { AT_CDATA, AT_IDREFS, AT_IDREF, AT_ID, AT_ENTITIES, AT_ENTITY, AT_NMTOKENS, AT_NMTOKEN, AT_NOTATION };
                a->dt = -1;
                for (int k = 0; k < 9; k++) if (d_starts(&D, tn[k])) { a->dt = tv[k]; D.i += (int)strlen(tn[k]); break; }
                d_ws(&D);
                if (a->dt == AT_NOTATION || a->dt == -1) {
                    if (a->dt == -1) a->dt = AT_ENUM;
                    if (D.i < D.n && D.s[D.i] == '(') {
                        D.i++;
                        for (;;) {
                            d_ws(&D);
                            int b = D.i;
                            while (D.i < D.n && !is_ws((unsigned char)D.s[D.i]) && D.s[D.i] != '|' && D.s[D.i] != ')') D.i++;
                            if (D.i > b) vpush(g, &a->en, gsn(g, D.s + b, D.i - b));
                            d_ws(&D);
                            if (D.i < D.n && D.s[D.i] == '|') { D.i++; continue; }
                            break;
                        }
                        if (D.i < D.n && D.s[D.i] == ')') D.i++;
                    }
                }
                d_ws(&D);
                if (d_starts(&D, "#REQUIRED")) { a->use = 1; D.i += 9; }
                else if (d_starts(&D, "#IMPLIED")) D.i += 8;
                else {
                    int fixed = 0;
                    if (d_starts(&D, "#FIXED")) { fixed = 1; D.i += 6; d_ws(&D); }
                    char *lit = d_lit(&D, g);
                    if (lit) { char *v = refs_expand(g, lit, 0); a->dflt = v; if (fixed) a->fixed = v; }
                }
                int have = 0;
                for (int k = 0; k < e->ct->attrs.n; k++) if (!strcmp(((adecl *)e->ct->attrs.v[k])->local, an)) have = 1;
                if (!have) vpush(g, &e->ct->attrs, a);   /* (the first declaration binds) */
            }
            d_skipdecl(&D);
            continue;
        }
        if (d_starts(&D, "<!ENTITY")) {
            D.i += 8; d_ws(&D);
            int pe = 0;
            if (D.i < D.n && D.s[D.i] == '%') { pe = 1; D.i++; d_ws(&D); }
            char *nm = d_name(&D, g);
            d_ws(&D);
            char *lit = d_lit(&D, g);
            if (nm && !pe) {
                int have = 0;
                for (int k = 0; k + 1 < g->ent.n; k += 2) if (!strcmp(g->ent.v[k], nm)) have = 1;
                if (!have) { vpush(g, &g->ent, nm); vpush(g, &g->ent, lit ? refs_expand(g, lit, 1) : gs(g, "")); }
            }
            d_skipdecl(&D);
            continue;
        }
        if (D.s[D.i] == '<') { d_skipdecl(&D); continue; }
        D.i++;
    }
    (void)external;
}
/* (url_join: xmlxslt.inc) */
static const char *url_base(const char *u) { const char *a = strrchr(u, '/'), *b = strrchr(u, '\\'); if (b > a) a = b; return a ? a + 1 : u; }
static char *read_url(const char *url, int *n)   /* a file as UTF-8, or 0 */
{
    char *p = apath(url);
    FILE *f = fopen(p, "rb");
    free(p);
    if (!f) return 0;
    fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *buf = malloc((size_t)len + 1);
    len = (long)fread(buf, 1, (size_t)len, f);
    fclose(f);
    char *u = to_utf8(buf, len, n);
    free(buf);
    return u;
}
static int parse_doctype(xparse *P)
{
    xdoc *x = P->doc->d;
    int b0 = P->i;
    if (x->prohibitdtd) return perr(P, (vb_i32)0xC00CE584u, "DTD is prohibited.", b0 + 10);
    P->i += 9;
    skip_ws(P);
    char *name = read_name(P);
    if (!name) return perr(P, (vb_i32)0xC00CE504u, "A name was started with an invalid character.", P->i);
    skip_ws(P);
    char *sys = 0;
    if (starts(P, "SYSTEM") || starts(P, "PUBLIC")) {
        int pub = starts(P, "PUBLIC");
        P->i += 6; skip_ws(P);
        for (int k = 0; k < (pub ? 2 : 1); k++) {
            int q = peek(P);
            if (q != '"' && q != '\'') { free(name); free(sys); return perr(P, (vb_i32)0xC00CE502u, "A string literal was expected, but no opening quotation mark was found.", P->i); }
            P->i++; int b = P->i;
            while (!at_eof(P) && peek(P) != q) P->i++;
            if (at_eof(P)) { free(name); free(sys); return perr(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input.", P->i); }
            free(sys); sys = sdupn(P->s + b, P->i - b);
            P->i++; skip_ws(P);
        }
    }
    int isb = -1, ise = -1;
    if (peek(P) == '[') {
        isb = ++P->i;
        while (!at_eof(P) && peek(P) != ']') {
            int c = peek(P);
            if (c == '"' || c == '\'') { P->i++; while (!at_eof(P) && peek(P) != c) P->i++; if (!at_eof(P)) P->i++; continue; }
            if (starts(P, "<!--")) { const char *e = strstr(P->s + P->i + 4, "-->"); P->i = e && e < P->s + P->n ? (int)(e - P->s) + 3 : P->n; continue; }
            P->i++;
        }
        if (at_eof(P)) { free(name); free(sys); return perr(P, (vb_i32)0xC00CE55Fu, "Unexpected end of input.", P->i); }
        ise = P->i++;
        skip_ws(P);
    }
    if (peek(P) != '>') { free(name); free(sys); return perr(P, (vb_i32)0xC00CE506u, "Expecting '>'.", P->i); }
    P->i++;
    gram *g = gram_new(GK_DTD);
    g->root = gs(g, name);
    if (isb >= 0) dtd_decls(g, P->s + isb, ise - isb, 0);
    if (sys) {
        if (x->resolve) {
            char *u = url_join(x->url, sys);
            int n; char *t = read_url(u, &n);
            free(u);
            if (!t) {
                char m[700];
                gram_release(g);
                if (x->ver < 40) {
                    snprintf(m, sizeof m, "Unspecified error\r\nError processing resource '%s'.", sys);
                    perr(P, (vb_i32)0x80004005u, m, P->i);
                    P->eline = P->epos = P->efpos = 0; free(P->esrc); P->esrc = sdup("");
                } else {
                    snprintf(m, sizeof m, "The system cannot locate the object specified.\r\nError processing resource '%s'.", sys);
                    perr(P, (vb_i32)0x800C0006u, m, P->i);
                }
                free(name); free(sys);
                return 0;
            }
            int s0 = n >= 5 && !memcmp(t, "<?xml", 5) ? 0 : -1;   /* (a text declaration) */
            if (!s0) { char *e = strstr(t, "?>"); s0 = e ? (int)(e - t) + 2 : 0; } else s0 = 0;
            dtd_decls(g, t + s0, n - s0, 1);
            free(t);
        } else g->extunloaded = 1;
    }
    /* the DOCTYPE node, its text as written */
    sb raw = { 0 };
    for (int k = b0; k < P->i; k++) { if (P->s[k] == '\r') { sb_addc(&raw, '\n'); if (k + 1 < P->i && P->s[k + 1] == '\n') k++; } else sb_addc(&raw, P->s[k]); }
    free(x->dtraw); x->dtraw = raw.p;
    gram_release(x->dtd); x->dtd = g;
    xn *dt = xn_new(P->doc, XN_DOCTYPE, name, 0);
    kid_insert(P->doc, dt, -1);
    vb_orelease((vbobj)dt);
    free(name); free(sys);
    return 1;
}
static const char *dtd_entity(gram *g, const char *nm)
{
    if (!g) return 0;
    for (int k = 0; k + 1 < g->ent.n; k += 2) if (!strcmp(g->ent.v[k], nm)) return g->ent.v[k + 1];
    return 0;
}
static int attr_entity(xparse *P, const char *nm, sb *b)   /* an entity of the DTD in an attribute value: 1, 0 (an error), -1 none */
{
    const char *t = dtd_entity(P->doc && P->doc->d ? P->doc->d->dtd : 0, nm);
    if (!t) return -1;
    if (P->edepth > 16) return 1;
    for (const char *p = t; *p; p++) {
        if (*p == '&') {
            const char *e = strchr(p, ';');
            if (e) {
                char *n2 = sdupn(p + 1, (int)(e - p - 1));
                const char *pre = !strcmp(n2, "lt") ? "<" : !strcmp(n2, "gt") ? ">" : !strcmp(n2, "amp") ? "&" : !strcmp(n2, "quot") ? "\"" : !strcmp(n2, "apos") ? "'" : 0;
                if (pre) sb_add(b, pre);
                else { P->edepth++; attr_entity(P, n2, b); P->edepth--; }
                free(n2); p = e; continue;
            }
        }
        sb_addc(b, is_ws((unsigned char)*p) ? ' ' : *p);
    }
    return 1;
}
static int content_entity(xparse *P, xn *parent, sb *t, int *pws)   /* at '&': 1 an entity reference node, 0 an error, 2 not one */
{
    gram *g = P->doc && P->doc->d ? P->doc->d->dtd : 0;
    if (!g || !g->ent.n || P->i + 1 >= P->n || P->s[P->i + 1] == '#') return 2;
    int save = P->i;
    P->i++;
    char *nm = read_name(P);
    if (!nm || peek(P) != ';') { free(nm); P->i = save; return 2; }
    const char *rt = dtd_entity(g, nm);
    if (!rt || !strcmp(nm, "lt") || !strcmp(nm, "gt") || !strcmp(nm, "amp") || !strcmp(nm, "quot") || !strcmp(nm, "apos")) { free(nm); P->i = save; return 2; }
    P->i++;
    if (!text_node(P, parent, t, pws)) { free(nm); return 0; }
    xn *er = xn_new(P->doc, XN_ENTITYREF, nm, 0);
    er->p0 = save;
    add_kid(P, parent, er, pws);
    free(nm);
    if (P->edepth > 16) return 1;
    xparse Q; memset(&Q, 0, sizeof Q);
    Q.s = rt; Q.n = (int)strlen(rt); Q.line = 1; Q.doc = P->doc; Q.pws = P->pws; Q.edepth = P->edepth + 1;
    for (int k = 0; k < P->nns; k++) ns_push(&Q, P->nsp[k], P->nsu[k]);
    int ok = parse_content(&Q, er, 1);
    ns_pop(&Q, 0); free(Q.nsp); free(Q.nsu);
    if (!ok && Q.code) {                         /* (an error in its text: at the reference) */
        P->code = 0;
        perr(P, Q.code, Q.reason, save + 1);
    }
    free(Q.reason); free(Q.esrc); free(Q.expath);
    return ok;
}
static char *xpath_of(xn *n);
static char *ent_xpath(xn *parent)
{
    if (!parent || parent->type != XN_ELEMENT) return sdup("");
    char *p = xpath_of(parent);
    int k = 1;
    for (int i = 0; i < parent->nk; i++) if (parent->kids[i]->type == XN_TEXT) k++;
    sb b = { 0 }; sb_add(&b, p); free(p);
    char m[24]; snprintf(m, sizeof m, "[%d]", k); sb_add(&b, m);
    return b.p;
}
static void dtd_defaults_el(gram *g, xn *e)
{
    if (e->type == XN_ELEMENT) {
        edecl *d = gel_find(g, 0, e->name);
        if (d && d->ct) {
            for (int k = 0; k < d->ct->attrs.n; k++) {
                adecl *a = d->ct->attrs.v[k];
                int i = attr_find(e, a->local);
                if (i >= 0) { if (a->dt == AT_ID) e->attrs[i]->isid = 1; continue; }
                if (!a->dflt) continue;
                xn *na = xn_new(e->doc, XN_ATTRIBUTE, a->local, a->dflt);
                na->dflt = 1;
                if (a->dt == AT_ID) na->isid = 1;
                if (!strncmp(a->local, "xml:", 4)) na->uri = sdup(XML_NS);
                attr_add(e, na);
                vb_orelease((vbobj)na);
            }
        }
    }
    for (int k = 0; k < e->nk; k++) dtd_defaults_el(g, e->kids[k]);
}
static void dtd_defaults(xn *d) { if (d->d && d->d->dtd) dtd_defaults_el(d->d->dtd, d); }
static xn *find_id(xn *n, const char *id)
{
    if (n->type == XN_ELEMENT) for (int k = 0; k < n->na; k++) if (n->attrs[k]->isid && !strcmp(n->attrs[k]->value, id)) return n;
    for (int k = 0; k < n->nk; k++) { xn *r = find_id(n->kids[k], id); if (r) return r; }
    return 0;
}
static xn *doc_nodefromid(xn *d, const char *id) { return find_id(d, id); }

/* ---------------------------------------------------------------- XSD: the schema documents */
static const char *ns_of_prefix(xn *at, const char *pfx)
{
    if (!strcmp(pfx, "xml")) return XML_NS;
    for (xn *e = at; e && e->type == XN_ELEMENT; e = e->parent) {
        for (int k = 0; k < e->na; k++) {
            const char *an = e->attrs[k]->name;
            if (*pfx ? (!strncmp(an, "xmlns:", 6) && !strcmp(an + 6, pfx)) : !strcmp(an, "xmlns")) return e->attrs[k]->value;
        }
    }
    return *pfx ? 0 : "";
}
static const char *xa(xn *e, const char *name) { int k = attr_find(e, name); return k >= 0 ? e->attrs[k]->value : 0; }
static int xs_is(xn *e, const char *local) { return e->type == XN_ELEMENT && nm_eq(e->uri, XSD_NS) && !strcmp(local_of(e->name), local); }
static char *schema_path(xn *n, const char *aname)   /* "/schema/element[1][@name = 'x']" (for the texts of 6.0) */
{
    xn *chain[64]; int k = 0;
    for (xn *p = n; p && p->type == XN_ELEMENT && k < 64; p = p->parent) chain[k++] = p;
    sb b = { 0 }; sb_add(&b, "");
    for (int i = k - 1; i >= 0; i--) {
        xn *e = chain[i];
        sb_addc(&b, '/'); sb_add(&b, local_of(e->name));
        if (i != k - 1) {
            int idx = 1;
            xn *p = e->parent;
            for (int j = 0; p && j < p->nk && p->kids[j] != e; j++) if (p->kids[j]->type == XN_ELEMENT && !strcmp(local_of(p->kids[j]->name), local_of(e->name))) idx++;
            char m[24]; snprintf(m, sizeof m, "[%d]", idx); sb_add(&b, m);
        }
        const char *nm = xa(e, "name");
        if (nm) { sb_add(&b, "[@name = '"); sb_add(&b, nm); sb_add(&b, "']"); }
    }
    if (aname) { sb_addc(&b, '/'); sb_add(&b, aname); sb_add(&b, "[1]"); }
    return b.p;
}
static void g_fail(gram *g, xn *at, const char *aname, const char *msg)
{
    if (g->err) return;
    char *p = schema_path(at, aname);
    sb b = { 0 }; sb_add(&b, url_base(g->url ? g->url : "")); sb_addc(&b, '#'); sb_add(&b, p); sb_add(&b, "\r\n"); sb_add(&b, msg);
    free(p);
    g->err = b.p; g->ecode = E_FAIL_;
}
typedef struct { const char *uri, *local; } qn;
static int qname_of(xn *at, const char *v, qn *q, char *buf, int bn)
{
    const char *c = strchr(v, ':');
    char pfx[128] = "";
    if (c) { int l = (int)(c - v); if (l > 127) l = 127; memcpy(pfx, v, (size_t)l); pfx[l] = 0; }
    const char *u = ns_of_prefix(at, pfx);
    snprintf(buf, (size_t)bn, "%s", c ? c + 1 : v);
    q->local = buf; q->uri = u ? u : "";
    return u != 0;
}
static stype *xs_simple(gram *g, xn *n);
static ctype *xs_complex(gram *g, xn *n);
static stype *xs_named_st(gram *g, const char *uri, const char *local)
{
    if (!strcmp(uri, XSD_NS)) return bt_find(local);
    if (!nm_eq(uri, g->tns)) return 0;
    for (int k = 0; k < g->st.n; k++) { stype *s = g->st.v[k]; if (!strcmp(s->name, local)) { if (!s->built && !s->building) xs_simple(g, s->src); return s; } }
    return 0;
}
static ctype *xs_named_ct(gram *g, const char *uri, const char *local)
{
    if (!strcmp(uri, XSD_NS) && !strcmp(local, "anyType")) { ctype *c = ga(g, sizeof(ctype)); c->kind = CT_ANY; c->built = 1; c->mixed = 1; c->anyattr = 1; return c; }
    if (!nm_eq(uri, g->tns)) return 0;
    for (int k = 0; k < g->ct.n; k++) { ctype *c = g->ct.v[k]; if (!strcmp(c->name, local)) { if (!c->built && !c->building) xs_complex(g, c->src); return c; } }
    return 0;
}
static void undeclared_type(gram *g, xn *at, qn *q)
{
    char m[600]; snprintf(m, sizeof m, "Undeclared XSD type : '{%s}%s'.", q->uri, q->local);
    g_fail(g, at, 0, m);
}
static stype *st_new(gram *g) { stype *s = ga(g, sizeof(stype)); s->len = s->minlen = s->maxlen = s->totd = s->fracd = -1; return s; }
static stype *xs_simple_body(gram *g, xn *n, stype *s)
{
    for (int k = 0; k < n->nk; k++) {
        xn *c = n->kids[k];
        if (xs_is(c, "restriction")) {
            const char *b = xa(c, "base");
            stype *base = 0;
            if (b) {
                qn q; char buf[256]; qname_of(c, b, &q, buf, sizeof buf);
                base = xs_named_st(g, q.uri, q.local);
                if (!base) { undeclared_type(g, c, &q); return s; }
            }
            for (int j = 0; j < c->nk && !base; j++) if (xs_is(c->kids[j], "simpleType")) base = xs_simple(g, c->kids[j]);
            if (!base) base = bt_find("anySimpleType");
            s->base = base; s->bt = base->bt; s->variety = base->variety; s->item = base->item;
            if (base->variety == 2) s->members = base->members;
            for (int j = 0; j < c->nk; j++) {
                xn *f = c->kids[j];
                if (f->type != XN_ELEMENT || !nm_eq(f->uri, XSD_NS)) continue;
                const char *fn = local_of(f->name), *v = xa(f, "value");
                if (!v) continue;
                if (!strcmp(fn, "enumeration")) {
                    vpush(g, &s->en, gs(g, v));
                    sb t = { 0 }; if (s->entext) { sb_add(&t, s->entext); sb_addc(&t, ' '); } sb_add(&t, v); s->entext = gs(g, t.p); sb_free(&t);
                } else if (!strcmp(fn, "pattern")) { vpush(g, &s->pat, rx_compile(v)); vpush(g, &s->patsrc, gs(g, v)); }
                else if (!strcmp(fn, "length")) s->len = atoi(v);
                else if (!strcmp(fn, "minLength")) s->minlen = atoi(v);
                else if (!strcmp(fn, "maxLength")) s->maxlen = atoi(v);
                else if (!strcmp(fn, "totalDigits")) s->totd = atoi(v);
                else if (!strcmp(fn, "fractionDigits")) s->fracd = atoi(v);
                else if (!strcmp(fn, "minInclusive")) s->mininc = gs(g, v);
                else if (!strcmp(fn, "maxInclusive")) s->maxinc = gs(g, v);
                else if (!strcmp(fn, "minExclusive")) s->minexc = gs(g, v);
                else if (!strcmp(fn, "maxExclusive")) s->maxexc = gs(g, v);
                else if (!strcmp(fn, "whiteSpace")) s->ws = !strcmp(v, "collapse") ? 2 : !strcmp(v, "replace") ? 1 : 0;
            }
        } else if (xs_is(c, "list")) {
            s->variety = 1;
            const char *it = xa(c, "itemType");
            if (it) {
                qn q; char buf[256]; qname_of(c, it, &q, buf, sizeof buf);
                s->item = xs_named_st(g, q.uri, q.local);
                if (!s->item) { undeclared_type(g, c, &q); return s; }
            }
            for (int j = 0; j < c->nk && !s->item; j++) if (xs_is(c->kids[j], "simpleType")) s->item = xs_simple(g, c->kids[j]);
            s->bt = s->item ? s->item->bt : BT_STRING;
        } else if (xs_is(c, "union")) {
            s->variety = 2; s->bt = BT_STRING;
            const char *mt = xa(c, "memberTypes");
            if (mt) {
                char *list = ws_norm(mt, 2);
                for (char *p = list; *p;) {
                    char *q2 = strchr(p, ' '); if (q2) *q2 = 0;
                    qn q; char buf[256]; qname_of(c, p, &q, buf, sizeof buf);
                    stype *m = xs_named_st(g, q.uri, q.local);
                    if (!m) { undeclared_type(g, c, &q); free(list); return s; }
                    vpush(g, &s->members, m);
                    p = q2 ? q2 + 1 : p + strlen(p);
                }
                free(list);
            }
            for (int j = 0; j < c->nk; j++) if (xs_is(c->kids[j], "simpleType")) vpush(g, &s->members, xs_simple(g, c->kids[j]));
        }
    }
    return s;
}
static stype *xs_simple(gram *g, xn *n)          /* a simpleType element (named: its shell) */
{
    stype *s = 0;
    const char *nm = xa(n, "name");
    if (nm && n->parent && xs_is(n->parent, "schema")) for (int k = 0; k < g->st.n; k++) if (((stype *)g->st.v[k])->src == n) s = g->st.v[k];
    if (!s) { s = st_new(g); s->src = n; s->name = gs(g, nm); }
    if (s->built || s->building) return s;
    s->building = 1;
    xs_simple_body(g, n, s);
    if (!s->bt && s->base) s->bt = s->base->bt;
    /* its datatype name: the one of the nearest built in type */
    for (stype *t = s; t; t = t->variety ? t->item : t->base) { if (t->src == 0 && t->name) { s->dtname = t->name; break; } }
    s->building = 0; s->built = 1;
    return s;
}
static int occurs(xn *e, const char *a, int dflt)
{
    const char *v = xa(e, a);
    if (!v) return dflt;
    if (!strcmp(v, "unbounded")) return -1;
    return atoi(v);
}
static edecl *xs_element(gram *g, xn *n, int global);
static cp *xs_particle(gram *g, xn *n);
static cp *xs_group(gram *g, xn *n)              /* sequence / choice / all */
{
    cp *p = cp_new(g, xs_is(n, "choice") ? CP_CHO : CP_SEQ);
    p->min = occurs(n, "minOccurs", 1); p->max = occurs(n, "maxOccurs", 1);
    int all = xs_is(n, "all");
    for (int k = 0; k < n->nk; k++) {
        cp *c = xs_particle(g, n->kids[k]);
        if (c) vpush(g, &p->kids, c);
        if (g->err) return p;
    }
    if (all) {                                  /* all: (approximated) any order, each at most once */
        p->k = CP_CHO; int mn = p->min; p->min = 0; p->max = p->kids.n ? -1 : 0; (void)mn;
    }
    return p;
}
static cp *xs_particle(gram *g, xn *n)
{
    if (n->type != XN_ELEMENT || !nm_eq(n->uri, XSD_NS)) return 0;
    const char *ln = local_of(n->name);
    if (!strcmp(ln, "element")) {
        edecl *d = xs_element(g, n, 0);
        if (!d) return 0;
        cp *p = cp_new(g, CP_EL); p->d = d; p->uri = d->uri; p->local = d->local;
        p->min = occurs(n, "minOccurs", 1); p->max = occurs(n, "maxOccurs", 1);
        return p;
    }
    if (!strcmp(ln, "sequence") || !strcmp(ln, "choice") || !strcmp(ln, "all")) return xs_group(g, n);
    if (!strcmp(ln, "any")) {
        cp *p = cp_new(g, CP_ANY);
        p->min = occurs(n, "minOccurs", 1); p->max = occurs(n, "maxOccurs", 1);
        const char *ns = xa(n, "namespace"), *pc = xa(n, "processContents");
        p->ns = gs(g, ns ? ns : "##any"); p->pc = pc ? (!strcmp(pc, "lax") ? 1 : !strcmp(pc, "skip") ? 2 : 0) : 0;
        p->uri = g->tns;
        return p;
    }
    if (!strcmp(ln, "group")) {                  /* a reference to a named group */
        const char *r = xa(n, "ref");
        if (!r || !g->src) return 0;
        qn q; char buf[256]; qname_of(n, r, &q, buf, sizeof buf);
        xn *sc = g->src;
        for (int k = 0; k < sc->nk; k++) {
            xn *c = sc->kids[k];
            if (xs_is(c, "group") && xa(c, "name") && !strcmp(xa(c, "name"), q.local))
                for (int j = 0; j < c->nk; j++) { cp *p = xs_particle(g, c->kids[j]); if (p) { p->min = occurs(n, "minOccurs", 1); p->max = occurs(n, "maxOccurs", 1); return p; } }
        }
        return 0;
    }
    return 0;
}
static adecl *xs_attribute(gram *g, xn *n, int global)
{
    const char *r = xa(n, "ref");
    if (r) {
        qn q; char buf[256]; qname_of(n, r, &q, buf, sizeof buf);
        adecl *found = 0;
        for (int k = 0; k < g->at.n; k++) { adecl *a = g->at.v[k]; if (!strcmp(a->local, q.local) && nm_eq(a->uri, q.uri)) found = a; }
        if (!found) return 0;
        adecl *a = ga(g, sizeof(adecl)); *a = *found;
        memset(&a->en, 0, sizeof a->en);
        const char *u = xa(n, "use"); a->use = u && !strcmp(u, "required");
        return a;
    }
    adecl *a = ga(g, sizeof(adecl));
    a->local = gs(g, xa(n, "name") ? xa(n, "name") : "");
    const char *form = xa(n, "form");
    if (global || (form ? !strcmp(form, "qualified") : 0)) a->uri = g->tns;
    const char *u = xa(n, "use"); a->use = u && !strcmp(u, "required");
    if (u && !strcmp(u, "prohibited")) a->use = 2;
    a->dflt = gs(g, xa(n, "default")); a->fixed = gs(g, xa(n, "fixed"));
    if (a->fixed && !a->dflt) a->dflt = a->fixed;
    const char *t = xa(n, "type");
    if (t) {
        qn q; char buf[256]; qname_of(n, t, &q, buf, sizeof buf);
        a->st = xs_named_st(g, q.uri, q.local);
        if (!a->st) undeclared_type(g, n, &q);
    }
    for (int k = 0; k < n->nk && !a->st; k++) if (xs_is(n->kids[k], "simpleType")) a->st = xs_simple(g, n->kids[k]);
    return a;
}
static void xs_attrs(gram *g, xn *n, ctype *ct)  /* the attributes of a complexType / extension / restriction */
{
    for (int k = 0; k < n->nk && !g->err; k++) {
        xn *c = n->kids[k];
        if (xs_is(c, "attribute")) { adecl *a = xs_attribute(g, c, 0); if (a && a->use != 2) vpush(g, &ct->attrs, a); }
        else if (xs_is(c, "anyAttribute")) ct->anyattr = 1;
        else if (xs_is(c, "attributeGroup") && xa(c, "ref") && g->src) {
            qn q; char buf[256]; qname_of(c, xa(c, "ref"), &q, buf, sizeof buf);
            for (int j = 0; j < g->src->nk; j++) { xn *ag = g->src->kids[j]; if (xs_is(ag, "attributeGroup") && xa(ag, "name") && !strcmp(xa(ag, "name"), q.local)) xs_attrs(g, ag, ct); }
        }
    }
}
static ctype *xs_complex(gram *g, xn *n)
{
    ctype *ct = 0;
    const char *nm = xa(n, "name");
    if (nm && n->parent && xs_is(n->parent, "schema")) for (int k = 0; k < g->ct.n; k++) if (((ctype *)g->ct.v[k])->src == n) ct = g->ct.v[k];
    if (!ct) { ct = ga(g, sizeof(ctype)); ct->src = n; ct->name = gs(g, nm); }
    if (ct->built || ct->building) return ct;
    ct->building = 1;
    const char *mx = xa(n, "mixed");
    ct->mixed = mx && (!strcmp(mx, "true") || !strcmp(mx, "1"));
    for (int k = 0; k < n->nk && !g->err; k++) {
        xn *c = n->kids[k];
        if (xs_is(c, "sequence") || xs_is(c, "choice") || xs_is(c, "all") || xs_is(c, "group")) ct->model = xs_particle(g, c);
        else if (xs_is(c, "simpleContent") || xs_is(c, "complexContent")) {
            int simple = xs_is(c, "simpleContent");
            const char *cm = xa(c, "mixed");
            if (cm) ct->mixed = !strcmp(cm, "true") || !strcmp(cm, "1");
            for (int j = 0; j < c->nk && !g->err; j++) {
                xn *d = c->kids[j];
                int ext = xs_is(d, "extension");
                if (!ext && !xs_is(d, "restriction")) continue;
                const char *b = xa(d, "base");
                if (!b) continue;
                qn q; char buf[256]; qname_of(d, b, &q, buf, sizeof buf);
                ctype *bc = xs_named_ct(g, q.uri, q.local);
                stype *bs = bc ? 0 : xs_named_st(g, q.uri, q.local);
                if (!bc && !bs) { undeclared_type(g, d, &q); break; }
                ct->base = bc;
                if (simple) {
                    ct->st = bs ? bs : bc ? bc->st : 0;
                    if (!ext && bs == 0 && bc) { stype *s = st_new(g); s->base = bc->st; xs_simple_body(g, d, s); if (s->base) s->bt = s->base->bt; s->dtname = s->base ? s->base->dtname : "string"; s->built = 1; ct->st = s; }
                    if (bc && ext) for (int a = 0; a < bc->attrs.n; a++) vpush(g, &ct->attrs, bc->attrs.v[a]);
                    xs_attrs(g, d, ct);
                } else {
                    cp *own = 0;
                    for (int a = 0; a < d->nk && !g->err; a++) if (xs_is(d->kids[a], "sequence") || xs_is(d->kids[a], "choice") || xs_is(d->kids[a], "all") || xs_is(d->kids[a], "group")) own = xs_particle(g, d->kids[a]);
                    if (ext && bc && bc->model) {
                        if (own) { cp *s = cp_new(g, CP_SEQ); vpush(g, &s->kids, bc->model); vpush(g, &s->kids, own); ct->model = s; }
                        else ct->model = bc->model;
                    } else ct->model = own;
                    if (ext && bc) { for (int a = 0; a < bc->attrs.n; a++) vpush(g, &ct->attrs, bc->attrs.v[a]); if (bc->anyattr) ct->anyattr = 1; if (bc->mixed) ct->mixed = 1; }
                    xs_attrs(g, d, ct);
                }
            }
        }
    }
    xs_attrs(g, n, ct);
    ct->kind = ct->st ? CT_SIMPLE : ct->model ? CT_ELTS : CT_EMPTY;
    ct->building = 0; ct->built = 1;
    return ct;
}
static idc *xs_idc(gram *g, xn *n)
{
    idc *c = ga(g, sizeof(idc));
    c->kind = xs_is(n, "key") ? 1 : xs_is(n, "unique") ? 2 : 3;
    c->name = gs(g, xa(n, "name") ? xa(n, "name") : "");
    if (c->kind == 3 && xa(n, "refer")) { const char *r = xa(n, "refer"), *col = strchr(r, ':'); c->refer = gs(g, col ? col + 1 : r); }
    for (int k = 0; k < n->nk; k++) {
        xn *s = n->kids[k];
        int sel = xs_is(s, "selector");
        if (!sel && !xs_is(s, "field")) continue;
        const char *xp = xa(s, "xpath");
        if (!xp) continue;
        char *all = sdup(xp);
        for (char *alt = strtok(all, "|"); alt; alt = strtok(0, "|")) {
            ipath *p = ga(g, sizeof(ipath));
            char *t = alt; while (is_ws((unsigned char)*t)) t++;
            if (!strncmp(t, ".//", 3)) { p->desc = 1; t += 3; }
            char *e = t + strlen(t); while (e > t && is_ws((unsigned char)e[-1])) *--e = 0;
            for (char *st = t; st && *st && p->nst < 8;) {
                char *sl = strchr(st, '/');
                if (sl) *sl = 0;
                if (strcmp(st, ".") && *st) {
                    int at = 0;
                    if (!strncmp(st, "attribute::", 11)) { at = 1; st += 11; }
                    else if (!strncmp(st, "child::", 7)) st += 7;
                    if (*st == '@') { at = 1; st++; }
                    p->st[p->nst].attr = at;
                    if (!strcmp(st, "*")) p->st[p->nst].any = 1;
                    else {
                        qn q; char buf[256];
                        if (strchr(st, ':')) qname_of(s, st, &q, buf, sizeof buf); else { q.uri = ""; snprintf(buf, sizeof buf, "%s", st); q.local = buf; }
                        p->st[p->nst].uri = gs(g, q.uri); p->st[p->nst].local = gs(g, q.local);
                    }
                    p->nst++;
                }
                st = sl ? sl + 1 : 0;
            }
            vpush(g, sel ? &c->sel : &c->fld, p);
            if (!sel) break;
        }
        free(all);
    }
    return c;
}
static edecl *xs_element(gram *g, xn *n, int global)
{
    const char *r = xa(n, "ref");
    if (r) {
        qn q; char buf[256]; qname_of(n, r, &q, buf, sizeof buf);
        for (int k = 0; k < g->el.n; k++) {
            edecl *e = g->el.v[k];
            if (!strcmp(e->local, q.local) && nm_eq(e->uri, q.uri)) { if (!e->built && !e->building) xs_element(g, e->src, 1); return e; }
        }
        char m[600]; snprintf(m, sizeof m, "Undeclared XSD element : '{%s}%s'.", q.uri, q.local);
        g_fail(g, n, 0, m);
        return 0;
    }
    edecl *e = 0;
    if (global) for (int k = 0; k < g->el.n; k++) if (((edecl *)g->el.v[k])->src == n) e = g->el.v[k];
    if (!e) { e = ga(g, sizeof(edecl)); e->src = n; e->local = gs(g, xa(n, "name") ? xa(n, "name") : ""); }
    if (e->built || e->building) return e;
    e->building = 1; e->declared = 1;
    const char *form = xa(n, "form");
    if (global || (form ? !strcmp(form, "qualified") : g->qualified)) e->uri = g->tns;
    const char *ni = xa(n, "nillable");
    e->nillable = ni && (!strcmp(ni, "true") || !strcmp(ni, "1"));
    e->dflt = gs(g, xa(n, "default")); e->fixed = gs(g, xa(n, "fixed"));
    const char *t = xa(n, "type");
    if (t) {
        qn q; char buf[256]; qname_of(n, t, &q, buf, sizeof buf);
        e->ct = xs_named_ct(g, q.uri, q.local);
        if (!e->ct) e->st = xs_named_st(g, q.uri, q.local);
        if (!e->ct && !e->st) { undeclared_type(g, n, &q); e->building = 0; return e; }
    }
    for (int k = 0; k < n->nk && !g->err; k++) {
        xn *c = n->kids[k];
        if (xs_is(c, "complexType")) e->ct = xs_complex(g, c);
        else if (xs_is(c, "simpleType")) e->st = xs_simple(g, c);
        else if (xs_is(c, "key") || xs_is(c, "keyref") || xs_is(c, "unique")) vpush(g, &e->idc, xs_idc(g, c));
    }
    if (!e->ct && !e->st) e->ct = xs_named_ct(g, XSD_NS, "anyType");
    e->building = 0; e->built = 1;
    return e;
}
static int xs_build(gram *g, xn *root)
{
    g->tns = gs(g, xa(root, "targetNamespace") ? xa(root, "targetNamespace") : "");
    const char *ef = xa(root, "elementFormDefault");
    g->qualified = ef && !strcmp(ef, "qualified");
    for (int k = 0; k < root->nk; k++) {        /* the shells of the named ones */
        xn *c = root->kids[k];
        const char *nm = xa(c, "name");
        if (!nm) continue;
        if (xs_is(c, "complexType")) { ctype *ct = ga(g, sizeof(ctype)); ct->src = c; ct->name = gs(g, nm); vpush(g, &g->ct, ct); }
        else if (xs_is(c, "simpleType")) { stype *s = st_new(g); s->src = c; s->name = gs(g, nm); vpush(g, &g->st, s); }
        else if (xs_is(c, "element")) { edecl *e = ga(g, sizeof(edecl)); e->src = c; e->local = gs(g, nm); e->uri = g->tns; vpush(g, &g->el, e); }
    }
    for (int k = 0; k < root->nk && !g->err; k++) if (xs_is(root->kids[k], "attribute")) vpush(g, &g->at, xs_attribute(g, root->kids[k], 1));
    for (int k = 0; k < root->nk && !g->err; k++) {
        xn *c = root->kids[k];
        if (xs_is(c, "element")) xs_element(g, c, 1);
        else if (xs_is(c, "complexType")) xs_complex(g, c);
        else if (xs_is(c, "simpleType")) xs_simple(g, c);
    }
    return !g->err;
}

/* ---------------------------------------------------------------- XDR (urn:schemas-microsoft-com:xml-data) */
static int xdr_is(xn *e, const char *local) { return e->type == XN_ELEMENT && nm_eq(e->uri, XDR_NS) && !strcmp(local_of(e->name), local); }
static const char *xdr_dt(xn *e, const char *local)
{
    for (int k = 0; k < e->na; k++) if (nm_eq(e->attrs[k]->uri, DT_NS) && !strcmp(local_of(e->attrs[k]->name), local)) return e->attrs[k]->value;
    return 0;
}
static adecl *xdr_attrtype(gram *g, xn *n)
{
    adecl *a = ga(g, sizeof(adecl));
    a->local = gs(g, xa(n, "name") ? xa(n, "name") : "");
    const char *rq = xa(n, "required"); a->use = rq && !strcmp(rq, "yes");
    a->dflt = gs(g, xa(n, "default"));
    a->sdt = gs(g, xdr_dt(n, "type"));
    const char *vals = xdr_dt(n, "values");
    if (vals) { char *v = ws_norm(vals, 2); for (char *p = strtok(v, " "); p; p = strtok(0, " ")) vpush(g, &a->en, gs(g, p)); free(v); }
    return a;
}
static cp *xdr_group(gram *g, xn *n, const char *order, int many_ok)
{
    int one = !strcmp(order, "one"), many = !strcmp(order, "many");
    cp *p = cp_new(g, one || many ? CP_CHO : CP_SEQ);
    if (many) { p->min = 0; p->max = -1; }
    for (int k = 0; k < n->nk; k++) {
        xn *c = n->kids[k];
        if (xdr_is(c, "element")) {
            cp *e = cp_new(g, CP_EL); e->local = gs(g, xa(c, "type") ? xa(c, "type") : "");
            const char *mn = xa(c, "minOccurs"), *mx = xa(c, "maxOccurs");
            e->min = mn ? atoi(mn) : 1; e->max = mx ? (!strcmp(mx, "*") ? -1 : atoi(mx)) : 1;
            if (many) { e->min = 1; e->max = 1; }
            vpush(g, &p->kids, e);
        } else if (xdr_is(c, "group")) {
            const char *o = xa(c, "order");
            cp *sub = xdr_group(g, c, o ? o : "seq", many_ok);
            const char *mn = xa(c, "minOccurs"), *mx = xa(c, "maxOccurs");
            if (mn) sub->min = atoi(mn);
            if (mx) sub->max = !strcmp(mx, "*") ? -1 : atoi(mx);
            vpush(g, &p->kids, sub);
        }
    }
    return p;
}
static int xdr_build(gram *g, xn *root)
{
    for (int k = 0; k < root->nk; k++) if (xdr_is(root->kids[k], "AttributeType")) vpush(g, &g->at, xdr_attrtype(g, root->kids[k]));
    for (int k = 0; k < root->nk; k++) {
        xn *c = root->kids[k];
        if (!xdr_is(c, "ElementType")) continue;
        edecl *e = ga(g, sizeof(edecl)); e->local = gs(g, xa(c, "name") ? xa(c, "name") : ""); e->declared = 1; e->built = 1;
        ctype *ct = ga(g, sizeof(ctype)); ct->built = 1; ct->xdr = 1; e->ct = ct;
        const char *content = xa(c, "content"), *order = xa(c, "order"), *model = xa(c, "model");
        const char *dt = xdr_dt(c, "type");
        e->sdt = gs(g, dt);
        ct->open = !model || strcmp(model, "closed");
        if (dt) content = "textOnly";
        if (!content) content = "mixed";
        if (!strcmp(content, "empty")) ct->kind = CT_EMPTY;
        else if (!strcmp(content, "textOnly")) ct->kind = CT_SIMPLE;
        else {
            ct->kind = CT_ELTS; ct->mixed = !strcmp(content, "mixed");
            ct->model = xdr_group(g, c, ct->mixed ? "many" : order ? order : "seq", 1);
        }
        for (int j = 0; j < c->nk; j++) {
            xn *a = c->kids[j];
            if (xdr_is(a, "AttributeType")) { adecl *d = xdr_attrtype(g, a); d->dt = -2; vpush(g, &ct->attrs, d); }   /* (local: dt -2 until used) */
        }
        for (int j = 0; j < c->nk; j++) {
            xn *a = c->kids[j];
            if (!xdr_is(a, "attribute")) continue;
            const char *t = xa(a, "type");
            if (!t) continue;
            adecl *found = 0;
            for (int i = 0; i < ct->attrs.n; i++) { adecl *d = ct->attrs.v[i]; if (d->dt == -2 && !strcmp(d->local, t)) found = d; }
            if (found) { found->dt = 0; }
            else {
                for (int i = 0; i < g->at.n; i++) { adecl *d = g->at.v[i]; if (!strcmp(d->local, t)) found = d; }
                if (!found) continue;
                adecl *cpy = ga(g, sizeof(adecl)); *cpy = *found; found = cpy;
                vpush(g, &ct->attrs, found);
            }
            const char *rq = xa(a, "required"), *df = xa(a, "default");
            if (rq) found->use = !strcmp(rq, "yes");
            if (df) found->dflt = gs(g, df);
        }
        /* (local AttributeTypes not used by an attribute are left out) */
        int w = 0;
        for (int i = 0; i < ct->attrs.n; i++) { adecl *d = ct->attrs.v[i]; if (d->dt != -2) ct->attrs.v[w++] = d; }
        ct->attrs.n = w;
        vpush(g, &g->el, e);
    }
    return 1;
}

/* ---------------------------------------------------------------- the schema cache (XMLSchemaCache) */
typedef struct { char *ns; gram *g; xn *src; } xsent;
typedef struct { vbobjh h; xsent *e; int n, c; int locked, vol; } xscache;
static int cache_ver(vbobj o) { extern const vb_class vb_cls_xml_schemacache60; return o->cls == &vb_cls_xml_schemacache60 ? 60 : 30; }
static void xscache_clear(vbobj o)
{
    xscache *c = (xscache *)o;
    for (int k = 0; k < c->n; k++) { free(c->e[k].ns); gram_release(c->e[k].g); if (c->e[k].src) vb_orelease((vbobj)c->e[k].src); }
    free(c->e); c->e = 0; c->n = c->c = 0;
}
static void cache_put(xscache *c, const char *ns, gram *g, xn *src)   /* (takes g; src gets a reference) */
{
    for (int k = 0; k < c->n; k++) if (!strcmp(c->e[k].ns, ns)) {
        gram_release(c->e[k].g); if (c->e[k].src) vb_orelease((vbobj)c->e[k].src);
        c->e[k].g = g; c->e[k].src = src; if (src) vb_oaddref((vbobj)src);
        return;
    }
    if (c->n == c->c) { c->c = c->c * 2 + 4; c->e = realloc(c->e, sizeof(xsent) * (size_t)c->c); }
    c->e[c->n].ns = sdup(ns); c->e[c->n].g = g; c->e[c->n].src = src; if (src) vb_oaddref((vbobj)src);
    c->n++;
}
static xn *aux_doc(void)                          /* a document to read a schema into */
{
    xn *d = (xn *)vb_onew(&vb_cls_xml_document60);
    vb_oaddref((vbobj)d);                        /* (ours; vb_orelease when done) */
    d->d->vop = 0; d->d->prohibitdtd = 0; d->d->resolve = 0; d->d->async = 0;
    return d;
}
/* a schema from a document: the grammar, or 0 with the error raised (ns: the namespace of add; ver of the cache) */
static gram *schema_of(xn *root, const char *url, const char *ns, int ver)
{
    int xsd = xs_is(root, "schema"), xdr = xdr_is(root, "Schema");
    if (ver < 40) {
        if (!xdr) { xerr(E_FAIL_, "Incorrect definition for the root element in schema."); return 0; }
        gram *g = gram_new(GK_XDR); g->url = gs(g, url); g->tns = gs(g, ns);
        xdr_build(g, root);
        return g;
    }
    gram *g = gram_new(GK_XSD); g->url = gs(g, url ? url : "");
    if (!xsd) { g_fail(g, root, 0, "Incorrect definition for the root element in schema."); xerr(g->ecode, g->err); gram_release(g); return 0; }
    g->src = root->doc ? root->doc : root; vb_oaddref((vbobj)g->src);
    const char *tns = xa(root, "targetNamespace");
    if (ns && tns && *tns && strcmp(ns, tns)) {
        char m[800]; snprintf(m, sizeof m, "The namespace '%s' provided differs from the schema's targetNamespace '%s' .", ns, tns);
        g_fail(g, root, "targetNamespace", m);
        xerr(g->ecode, g->err); gram_release(g); return 0;
    }
    g->src = root;  /* (xs_particle "group" / attributeGroup: the schema element) */
    vb_orelease((vbobj)(root->doc ? root->doc : root)); vb_oaddref((vbobj)root);
    if (!xs_build(g, root)) { xerr(g->ecode, g->err); gram_release(g); return 0; }
    return g;
}
static gram *schema_load(const char *url, const char *ns, int ver, int raise)   /* (raise 0: no errors raised) */
{
    xn *d = aux_doc();
    int ok = doc_load_file(d, url);
    if (!ok) {
        if (raise) {
            xdoc *x = d->d;
            char *r = sdup(x->ereason ? x->ereason : "");
            int l = (int)strlen(r); while (l > 0 && (r[l - 1] == '\r' || r[l - 1] == '\n')) r[--l] = 0;
            if (x->ecode == (vb_i32)0x800C0006u || ver < 40) xerr(x->ecode, r);
            else { char m[1600]; snprintf(m, sizeof m, "While loading schema '%s' following error has occured:\r\n%s", url, r); xerr(x->ecode, m); }
            free(r);
        }
        vb_orelease((vbobj)d);
        return 0;
    }
    xn *root = doc_root(d);
    gram *g = 0;
    void *st = raise ? 0 : vb_err_stash();
    if (root) g = schema_of(root, url, ns, ver);
    if (!raise) { if (vb_errpend) vb_err_clear_pending(); if (st) vb_err_unstash(st); }
    vb_orelease((vbobj)d);
    return g;
}
static vbvar xscache_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xscache *c = (xscache *)vb_oid(o);
    int ver = cache_ver(vb_oid(o));
    *found = 1;
    if (!strcmp(name, "add")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        char *ns = argstr(argv[0]);
        vbvar s = argv[1];
        gram *g = 0; xn *src = 0;
        if (s.vt == VT_DISPATCH || s.vt == VT_EMPTY || s.vt == VT_NULL) {
            xn *n = vnode(s);
            if (!n) { free(ns); xerr(E_INVALIDARG_, "The parameter is incorrect."); return vb_v_empty(); }
            xn *root = n->type == XN_DOCUMENT ? doc_root(n) : n;
            if (!root) { free(ns); xerr(E_INVALIDARG_, "The parameter is incorrect."); return vb_v_empty(); }
            const char *u = n->type == XN_DOCUMENT && n->d ? n->d->url : 0;
            g = schema_of(root, u ? u : "", ns, ver);
            src = root;
        } else {
            char *url = argstr(s);
            xn *d = aux_doc();
            if (!doc_load_file(d, url)) {
                xdoc *x = d->d;
                char *r = sdup(x->ereason ? x->ereason : "");
                int l = (int)strlen(r); while (l > 0 && (r[l - 1] == '\r' || r[l - 1] == '\n')) r[--l] = 0;
                if (x->ecode == (vb_i32)0x800C0006u || ver < 40) xerr(x->ecode, r);
                else { char m[1600]; snprintf(m, sizeof m, "While loading schema '%s' following error has occured:\r\n%s", url, r); xerr(x->ecode, m); }
                free(r);
            } else if (doc_root(d)) {
                g = schema_of(doc_root(d), url, ns, ver);
                src = doc_root(d);
            }
            if (g) cache_put(c, ns, g, src);
            vb_orelease((vbobj)d);
            free(url); free(ns);
            return vb_v_empty();
        }
        if (g) cache_put(c, ns, g, src);
        free(ns);
        return vb_v_empty();
    }
    if (!strcmp(name, "length")) return vb_v_l(c->n);
    if (!strcmp(name, "namespaceuri")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int i = vb_v2l(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (i < 0 || i >= c->n || c->locked) { xerr(E_FAIL_, "Index refers beyond end of list."); return vb_v_empty(); }
        return vstr(c->e[i].ns);
    }
    if (!strcmp(name, "get") || !strcmp(name, "remove")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        if (ver >= 40) { xerr((vb_i32)0x80004001u, "Not implemented"); return vb_v_empty(); }
        char *ns = argstr(argv[0]);
        int at = -1;
        for (int k = 0; k < c->n; k++) if (!strcmp(c->e[k].ns, ns)) at = k;
        free(ns);
        if (name[0] == 'g') return retnode(at >= 0 ? c->e[at].src : 0);
        if (at >= 0) {
            free(c->e[at].ns); gram_release(c->e[at].g); if (c->e[at].src) vb_orelease((vbobj)c->e[at].src);
            memmove(c->e + at, c->e + at + 1, sizeof(xsent) * (size_t)(c->n - at - 1)); c->n--;
        }
        return vb_v_empty();
    }
    if (!strcmp(name, "addcollection")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbvar s = argv[0];
        extern const vb_class vb_cls_xml_schemacache, vb_cls_xml_schemacache60;
        vbobj so = s.vt == VT_DISPATCH && s.u.o ? vb_oid(s.u.o) : 0;
        if (!so || (so->cls != &vb_cls_xml_schemacache && so->cls != &vb_cls_xml_schemacache60)) { xerr(E_INVALIDARG_, "The parameter is incorrect."); return vb_v_empty(); }
        xscache *o2 = (xscache *)so;
        if (o2 == c) return vb_v_empty();
        for (int k = 0; k < o2->n; k++) { o2->e[k].g->refs++; cache_put(c, o2->e[k].ns, o2->e[k].g, o2->e[k].src); }
        if (ver >= 40) c->locked = 1;
        return vb_v_empty();
    }
    if (ver >= 40 && !strcmp(name, "validate")) return vb_v_empty();
    if (ver >= 40 && !strcmp(name, "validateonload")) {
        if (kind == VBM_LET || kind == VBM_SET) { c->vol = !vb_v2bool(argv[argc - 1]); return vb_v_empty(); }
        return vb_v_bool(c->vol ? 0 : -1);
    }
    if (ver >= 40 && (!strcmp(name, "getschema") || !strcmp(name, "getdeclaration"))) { xerr((vb_i32)0x80004001u, "Not implemented"); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}
const vb_class vb_cls_xml_schemacache = { "IXMLDOMSchemaCollection", sizeof(xscache), 0, 0, xscache_clear, 0, 0, 0, 0, 0, 0, xscache_member };
const vb_class vb_cls_xml_schemacache60 = { "IXMLDOMSchemaCollection2", sizeof(xscache), 0, 0, xscache_clear, 0, 0, 0, 0, 0, 0, xscache_member };
static vbvar doc_schemas(xn *d, int set, vbvar v)
{
    xdoc *x = d->d;
    if (!set) return x->schemas ? retobj(x->schemas) : vb_v_null();
    if (v.vt == VT_EMPTY || v.vt == VT_NULL || (v.vt == VT_DISPATCH && !v.u.o)) { if (x->schemas) vb_orelease(x->schemas); x->schemas = 0; return vb_v_empty(); }
    vbobj o = v.vt == VT_DISPATCH ? vb_oid(v.u.o) : 0;
    if (!o || (o->cls != &vb_cls_xml_schemacache && o->cls != &vb_cls_xml_schemacache60)) { xerr(E_FAIL_, "Only XMLSchemaCache schema collections can be used."); return vb_v_empty(); }
    vb_oaddref(o);
    if (x->schemas) vb_orelease(x->schemas);
    x->schemas = o;
    return vb_v_empty();
}

/* ---------------------------------------------------------------- allErrors (IXMLDOMParseErrorCollection) */
typedef struct { vbobjh h; vbobj *v; int n, at; } xperrs;
static void xperrs_clear(vbobj o) { xperrs *l = (xperrs *)o; for (int k = 0; k < l->n; k++) vb_orelease(l->v[k]); free(l->v); l->v = 0; l->n = 0; }
static vb_i32 xperrs_count(vbobj o) { return ((xperrs *)vb_oid(o))->n; }
static vbvar xperrs_item(vbobj o, vb_i32 i) { xperrs *l = (xperrs *)vb_oid(o); return retobj(i >= 0 && i < l->n ? l->v[i] : 0); }
static vbvar xperrs_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    xperrs *l = (xperrs *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (!strcmp(name, "length")) return vb_v_l(l->n);
    if (!strcmp(name, "item")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        int i = vb_v2l(argv[0]);
        if (vb_errpend) return vb_v_empty();
        return retobj(i >= 0 && i < l->n ? l->v[i] : 0);
    }
    if (!strcmp(name, "next")) { if (l->at < l->n) return retobj(l->v[l->at++]); return retobj(0); }
    if (!strcmp(name, "reset")) { l->at = 0; return vb_v_empty(); }
    if (!strcmp(name, "_newenum")) return retobj(o);
    *found = 0;
    return vb_v_empty();
}
const vb_class vb_cls_xml_parseerrors = { "IXMLDOMParseErrorCollection", sizeof(xperrs), 0, 0, xperrs_clear, 0, 0, "item", xperrs_count, xperrs_item, 0, xperrs_member };

/* ---------------------------------------------------------------- validation */
typedef struct { vb_i32 code; char *reason, *xp, *src; int line, pos, fpos; } verr;
typedef struct { char **k; xn **v; int n, cap; } htab;
static unsigned h_str(const char *s) { unsigned h = 2166136261u; for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return h; }
static xn *h_get(htab *t, const char *k)
{
    if (!t->cap) return 0;
    for (unsigned i = h_str(k) & (unsigned)(t->cap - 1);; i = (i + 1) & (unsigned)(t->cap - 1)) { if (!t->k[i]) return 0; if (!strcmp(t->k[i], k)) return t->v[i]; }
}
static void h_put(htab *t, const char *k, xn *v)
{
    if ((t->n + 1) * 2 > t->cap) {
        htab o = *t;
        t->cap = t->cap ? t->cap * 2 : 64; t->n = 0;
        t->k = calloc((size_t)t->cap, sizeof(char *)); t->v = calloc((size_t)t->cap, sizeof(xn *));
        for (int i = 0; i < o.cap; i++) if (o.k[i]) { h_put(t, o.k[i], o.v[i]); free(o.k[i]); }
        free(o.k); free(o.v);
    }
    unsigned i = h_str(k) & (unsigned)(t->cap - 1);
    while (t->k[i]) { if (!strcmp(t->k[i], k)) { t->v[i] = v; return; } i = (i + 1) & (unsigned)(t->cap - 1); }
    t->k[i] = sdup(k); t->v[i] = v; t->n++;
}
static void h_free(htab *t) { for (int i = 0; i < t->cap; i++) free(t->k[i]); free(t->k); free(t->v); memset(t, 0, sizeof *t); }
typedef struct { char *val; xn *attr, *el; } iref;
typedef struct { idc *c; xn *owner; char **keys; int n, cap; } iscope;
typedef struct vctx {
    xn *doc; xdoc *x; int ver, load, multi, stop;
    const char *src; int srcn;
    xn *focus;
    gram *dtd;
    gram **own; int nown;                        /* grammars it loaded (x-schema:, schemaLocation) */
    char **ownns;
    htab ids; iref *refs; int nref, cref;
    iscope *sc; int nsc, csc;
    verr *e; int ne, ce;
} vctx;
enum { PK_NONE = 0, PK_START, PK_END, PK_TEXT, PK_IDREF };
static char *xpath_of(xn *n)
{
    if (!n) return sdup("");
    if (n->type == XN_ATTRIBUTE) {
        char *p = xpath_of(n->owner);
        sb b = { 0 }; sb_add(&b, p); free(p); sb_add(&b, "/@"); sb_add(&b, n->name);
        return b.p;
    }
    xn *chain[256]; int k = 0;
    for (xn *p = n; p && (p->type == XN_ELEMENT || p->type == XN_ENTITYREF) && k < 256; p = p->parent) if (p->type == XN_ELEMENT) chain[k++] = p;
    sb b = { 0 }; sb_add(&b, "");
    for (int i = k - 1; i >= 0; i--) {
        xn *e = chain[i];
        if (e->uri && *e->uri) { sb_add(&b, "/*[local-name()=\""); sb_add(&b, local_of(e->name)); sb_add(&b, "\" and namespace-uri()=\""); sb_add(&b, e->uri); sb_add(&b, "\"]"); }
        else { sb_addc(&b, '/'); sb_add(&b, local_of(e->name)); }
        xn *p = e->parent;
        while (p && p->type == XN_ENTITYREF) p = p->parent;
        if (p && p->type == XN_ELEMENT) {
            int idx = 1;
            xn *q = e->parent;
            for (int j = 0; j < q->nk && q->kids[j] != e; j++) {
                xn *s = q->kids[j];
                if (s->type == XN_ELEMENT && !strcmp(local_of(s->name), local_of(e->name)) && nm_eq(s->uri, e->uri)) idx++;
            }
            char m[24]; snprintf(m, sizeof m, "[%d]", idx); sb_add(&b, m);
        }
    }
    return b.p;
}
static int in_focus(vctx *V, xn *n)
{
    if (!V->focus) return 1;
    if (n && n->type == XN_ATTRIBUTE) n = n->owner;
    for (xn *p = n; p; p = p->parent) if (p == V->focus) return 1;
    return 0;
}
static void vemit(vctx *V, vb_i32 code, const char *reason, xn *xpn, xn *posn, int pk, xn *filt)
{
    if (V->stop) return;
    if (V->focus && filt && !in_focus(V, filt)) return;
    if (xpn) xpn->vbad = 1;
    if (V->ne == V->ce) { V->ce = V->ce * 2 + 4; V->e = realloc(V->e, sizeof(verr) * (size_t)V->ce); }
    verr *e = &V->e[V->ne++];
    memset(e, 0, sizeof *e);
    e->code = code; e->reason = sdup(reason);
    e->xp = V->ver >= 40 ? xpath_of(xpn) : 0;
    if (V->load && posn && pk) {
        int at = pk == PK_END ? posn->p1 : posn->p0;
        if (at > V->srcn) at = V->srcn;
        int ls = 0, ln = 1;
        for (int j = 0; j < at; j++) if (V->src[j] == '\n') { ln++; ls = j + 1; }
        int col = 1; for (int j = ls; j < at;) { u8next(V->src, &j); col++; }
        e->line = ln; e->pos = col;
        if (pk == PK_IDREF) { e->fpos = 0; e->src = sdup(""); }
        else {
            int fp = 0; for (int j = 0; j < at;) { u8next(V->src, &j); fp++; }
            e->fpos = fp;
            int le = ls; while (le < V->srcn && V->src[le] != '\n' && V->src[le] != '\r') le++;
            e->src = sdupn(V->src + ls, le - ls);
        }
    }
    if (!e->src) e->src = sdup("");
    if (!V->multi) V->stop = 1;
}
static void vef(vctx *V, vb_i32 code, xn *xpn, xn *posn, int pk, xn *filt, const char *fmt, ...) __attribute__((format(printf, 7, 8)));
static void vef(vctx *V, vb_i32 code, xn *xpn, xn *posn, int pk, xn *filt, const char *fmt, ...)
{
    if (V->stop) return;
    char m[2400];
    va_list ap; va_start(ap, fmt); vsnprintf(m, sizeof m, fmt, ap); va_end(ap);
    vemit(V, code, m, xpn, posn, pk, filt);
}
static const char *ename(vctx *V, xn *e, char *buf, int bn)   /* an element in the texts: name / {uri}local */
{
    if (V->dtd || !e->uri || !*e->uri) snprintf(buf, (size_t)bn, "%s", V->dtd ? e->name : local_of(e->name));
    else snprintf(buf, (size_t)bn, "{%s}%s", e->uri, local_of(e->name));
    return buf;
}
static gram *v_xdr(vctx *V, const char *uri)     /* 3.0: the XDR schema of an x-schema: namespace */
{
    for (int k = 0; k < V->nown; k++) if (V->ownns[k] && !strcmp(V->ownns[k], uri)) return V->own[k];
    gram *g = 0;
    if (!strncmp(uri, "x-schema:", 9)) {
        char *u = url_join(V->x->url, uri + 9);
        g = schema_load(u, uri, 30, 0);
        free(u);
    }
    V->own = realloc(V->own, sizeof(gram *) * (size_t)(V->nown + 1)); V->ownns = realloc(V->ownns, sizeof(char *) * (size_t)(V->nown + 1));
    V->own[V->nown] = g; V->ownns[V->nown] = sdup(uri); V->nown++;
    return g;
}
static edecl *find_global(vctx *V, xn *el)
{
    if (V->dtd) { edecl *d = gel_find(V->dtd, 0, el->name); return d && d->declared ? d : 0; }
    const char *uri = el->uri ? el->uri : "", *local = local_of(el->name);
    xscache *c = V->x->schemas ? (xscache *)V->x->schemas : 0;
    if (V->ver >= 40) {
        for (int k = 0; c && k < c->n; k++) if (c->e[k].g->kind == GK_XSD && nm_eq(c->e[k].g->tns, uri)) { edecl *d = gel_find(c->e[k].g, uri, local); if (d) return d; }
        for (int k = 0; k < V->nown; k++) if (V->own[k] && V->own[k]->kind == GK_XSD && nm_eq(V->own[k]->tns, uri)) { edecl *d = gel_find(V->own[k], uri, local); if (d) return d; }
        return 0;
    }
    for (int k = 0; c && k < c->n; k++) if (c->e[k].g->kind == GK_XDR && !strcmp(c->e[k].ns, uri)) { edecl *d = gel_find(c->e[k].g, uri, local); if (d) return d; }
    if (!strncmp(uri, "x-schema:", 9)) { gram *g = v_xdr(V, uri); if (g) return gel_find(g, uri, local); }
    return 0;
}
static gram *gram_of_decl(vctx *V, xn *el)        /* (XDR: the grammar its namespace has, for undeclared children of an open model) */
{
    const char *uri = el->uri ? el->uri : "";
    xscache *c = V->x->schemas ? (xscache *)V->x->schemas : 0;
    for (int k = 0; c && k < c->n; k++) if (c->e[k].g->kind == GK_XDR && !strcmp(c->e[k].ns, uri)) return c->e[k].g;
    if (!strncmp(uri, "x-schema:", 9)) return v_xdr(V, uri);
    return 0;
}
static char *el_text(xn *e)                       /* the text of its text children (entity references through) */
{
    sb b = { 0 }; sb_add(&b, "");
    for (int k = 0; k < e->nk; k++) {
        xn *c = e->kids[k];
        if (c->type == XN_TEXT || c->type == XN_CDATA) sb_add(&b, c->value);
        else if (c->type == XN_ENTITYREF) { char *t = el_text(c); sb_add(&b, t); free(t); }
    }
    return b.p;
}
static void flat_kids(xn *e, nset *o) { for (int k = 0; k < e->nk; k++) { xn *c = e->kids[k]; if (c->type == XN_ENTITYREF) flat_kids(c, o); else ns_add(o, c); } }
static int is_xsi(xn *a) { return nm_eq(a->uri, XSI_NS); }
static int is_nsdecl(xn *a) { return !strcmp(a->name, "xmlns") || !strncmp(a->name, "xmlns:", 6); }
static void v_id(vctx *V, xn *a, xn *el, const char *v)
{
    a->isid = 1;
    if (h_get(&V->ids, v)) { vef(V, (vb_i32)0xC00CE200u, a, el, PK_START, a, "The ID '%s' is duplicated.", v); return; }
    h_put(&V->ids, v, el);
}
static void v_ref(vctx *V, xn *a, xn *el, const char *v)
{
    if (V->nref == V->cref) { V->cref = V->cref * 2 + 8; V->refs = realloc(V->refs, sizeof(iref) * (size_t)V->cref); }
    V->refs[V->nref].val = sdup(v); V->refs[V->nref].attr = a; V->refs[V->nref].el = el; V->nref++;
}
/* an attribute of the DTD */
static void v_dtd_attr(vctx *V, xn *a, xn *el, adecl *d)
{
    const char *raw = a->value ? a->value : "";
    char *v = d->dt == AT_CDATA ? sdup(raw) : ws_norm(raw, 2);
    int bad = 0;
    switch (d->dt) {
    case AT_ID: case AT_IDREF: case AT_ENTITY: {
        int r = name_check(v, 0);
        if (r) { vef(V, r, a, el, PK_START, a, "%s", r == (int)0xC00CE504u ? "A name was started with an invalid character." : "A name contained an invalid character."); bad = 1; break; }
        if (d->dt == AT_ID) v_id(V, a, el, v);
        else if (d->dt == AT_IDREF) v_ref(V, a, el, v);
        break;
    }
    case AT_IDREFS: case AT_ENTITIES: case AT_NMTOKENS: {
        char *t = sdup(v);
        for (char *p = strtok(t, " "); p && !bad; p = strtok(0, " ")) {
            int r = d->dt == AT_NMTOKENS ? nmtoken_check(p) : name_check(p, 0);
            if (r) { vef(V, r, a, el, PK_START, a, "%s", r == (int)0xC00CE504u ? "A name was started with an invalid character." : "A name contained an invalid character."); bad = 1; }
            else if (d->dt == AT_IDREFS) v_ref(V, a, el, p);
        }
        free(t);
        break;
    }
    case AT_NMTOKEN:
        if (strchr(v, ' ')) { vef(V, (vb_i32)0xC00CE574u, a, el, PK_START, a, "Multiple names found in attribute value when only one was expected."); bad = 1; }
        else { int r = nmtoken_check(v); if (r) { vef(V, r, a, el, PK_START, a, "A name contained an invalid character."); bad = 1; } }
        break;
    case AT_ENUM: case AT_NOTATION: {
        int ok = 0;
        for (int k = 0; k < d->en.n && !ok; k++) ok = !strcmp(v, d->en.v[k]);
        if (!ok) { vef(V, (vb_i32)0xC00CE017u, a, el, PK_START, a, "Attribute '%s' has an invalid value according to the DTD/Schema.", a->name); bad = 1; }
        break;
    }
    }
    if (!bad && d->fixed && strcmp(v, d->fixed)) {
        if (V->ver >= 40) vef(V, (vb_i32)0xC00CE016u, a, el, PK_START, a, "Attribute '%s' has a value '%s' which does not match the fixed value '%s' in the DTD/Schema.", a->name, v, d->fixed);
        else vef(V, (vb_i32)0xC00CE016u, a, el, PK_START, a, "Attribute '%s' has a value which does not match the fixed value defined in the DTD/Schema.", a->name);
    }
    free(v);
}
static void v_attrs(vctx *V, xn *el, ctype *ct, int kind)
{
    char eb[600];
    for (int k = 0; k < el->na && !V->stop; k++) {
        xn *a = el->attrs[k];
        if (is_nsdecl(a) || a->dflt) continue;
        if (kind != GK_DTD && is_xsi(a)) continue;
        if (!strncmp(a->name, "xml:", 4) && kind != GK_DTD) continue;
        adecl *d = 0;
        for (int j = 0; ct && j < ct->attrs.n && !d; j++) {
            adecl *x = ct->attrs.v[j];
            if (kind == GK_DTD) { if (!strcmp(x->local, a->name)) d = x; }
            else if (kind == GK_XDR) { if (!strcmp(x->local, local_of(a->name)) && !(a->uri && *a->uri)) d = x; }
            else if (!strcmp(x->local, local_of(a->name)) && nm_eq(x->uri, a->uri)) d = x;
        }
        if (!d) {
            if (ct && (ct->anyattr || (kind == GK_XDR && ct->open))) continue;
            if (kind == GK_XDR && a->uri && *a->uri) continue;
            if (V->ver >= 40) vef(V, (vb_i32)0xC00CE015u, a, el, PK_START, a, "The attribute '%s' on the element '%s' is not defined in the DTD/Schema.", a->name, ename(V, el, eb, sizeof eb));
            else vef(V, (vb_i32)0xC00CE015u, a, el, PK_START, a, "The attribute '%s' on this element is not defined in the DTD/Schema.", a->name);
            continue;
        }
        if (kind == GK_DTD) { v_dtd_attr(V, a, el, d); continue; }
        char *msg = 0; vb_i32 r;
        if (kind == GK_XDR) {
            r = xdr_check(d->sdt, a->value, d, &msg);
            if (r == (vb_i32)0xC00CE017u) vef(V, r, a, el, PK_START, a, "Attribute '%s' has an invalid value according to the DTD/Schema.", a->name);
            else if (r) vemit(V, r, msg, a, el, PK_START, a);
            else if (d->sdt && !strcmp(d->sdt, "id")) { char *v = trim_dup(a->value); v_id(V, a, el, v); free(v); }
            else if (d->sdt && !strcmp(d->sdt, "idref")) { char *v = trim_dup(a->value); v_ref(V, a, el, v); free(v); }
        } else {
            r = st_check(d->st, a->value, &msg);
            if (r) vef(V, r, a, el, PK_START, a, "%s\r\nThe attribute '%s' with value '%s' failed to parse.", msg, a->name, a->value);
            else if (d->st) {
                stype *b = d->st; while (b->base && b->variety == 0 && b->src) b = b->base;
                char *v = ws_norm(a->value, 2);
                if (b->bt == BT_ID && b->variety == 0) v_id(V, a, el, v);
                else if (b->bt == BT_IDREF) { if (b->variety == 1) { for (char *p = strtok(v, " "); p; p = strtok(0, " ")) v_ref(V, a, el, p); } else v_ref(V, a, el, v); }
                if (!V->stop && d->fixed && strcmp(v, d->fixed)) vef(V, (vb_i32)0xC00CE016u, a, el, PK_START, a, "Attribute '%s' has a value '%s' which does not match the fixed value '%s' in the DTD/Schema.", a->name, v, d->fixed);
                free(v);
            }
        }
        free(msg);
    }
    for (int j = 0; ct && j < ct->attrs.n && !V->stop; j++) {
        adecl *d = ct->attrs.v[j];
        int have = 0;
        for (int k = 0; k < el->na && !have; k++) {
            xn *a = el->attrs[k];
            if (kind == GK_DTD) have = !strcmp(a->name, d->local);
            else if (kind == GK_XDR) have = !strcmp(local_of(a->name), d->local) && !(a->uri && *a->uri);
            else have = !strcmp(local_of(a->name), d->local) && nm_eq(a->uri, d->uri);
        }
        if (!have && d->use == 1) vef(V, (vb_i32)0xC00CE020u, el, el, PK_START, el, "Required attribute '%s' is missing.", d->local);
        if (!have && d->use != 1 && d->dflt && V->load && kind == GK_XDR) {   /* (XDR: its default in the document) */
            xn *na = xn_new(el->doc, XN_ATTRIBUTE, d->local, d->dflt); na->dflt = 1; attr_add(el, na); vb_orelease((vbobj)na);
        }
    }
}
/* the labels of what may come next, in the order of the model */
static void expecting(vctx *V, nfa *n, char *set, ctype *ct, sb *b, const char *duri)
{
    cp *got[128]; int ng = 0;
    for (int k = 0; k < n->nt; k++) {
        cp *l = n->t[k].leaf;
        if (!l || !set[n->t[k].from] || l->k != CP_EL) continue;
        int dup = 0;
        for (int i = 0; i < ng && !dup; i++) if (got[i] == l || (!strcmp(got[i]->local, l->local) && nm_eq(got[i]->uri, l->uri))) dup = 1;
        if (!dup && ng < 128) got[ng++] = l;
    }
    for (int i = 1; i < ng; i++) for (int j = i; j > 0 && got[j]->ord < got[j - 1]->ord; j--) { cp *t = got[j]; got[j] = got[j - 1]; got[j - 1] = t; }
    if (ct && ct->dtdmixed) { sb_add(b, "#PCDATA"); if (ng) sb_add(b, ", "); }
    for (int i = 0; i < ng; i++) {
        if (i) sb_add(b, ", ");
        const char *u = ct && ct->xdr ? duri : got[i]->uri;
        if (u && *u && !V->dtd) { sb_addc(b, '{'); sb_add(b, u); sb_addc(b, '}'); }
        sb_add(b, got[i]->local);
    }
    (void)V;
}
static int any_ns_ok(cp *l, const char *uri)
{
    const char *ns = l->ns ? l->ns : "##any";
    uri = uri ? uri : "";
    if (!strcmp(ns, "##any")) return 1;
    if (!strcmp(ns, "##other")) return *uri && !nm_eq(uri, l->uri);
    char *t = sdup(ns); int ok = 0;
    for (char *p = strtok(t, " \t\r\n"); p && !ok; p = strtok(0, " \t\r\n"))
        ok = !strcmp(p, "##local") ? !*uri : !strcmp(p, "##targetNamespace") ? nm_eq(uri, l->uri) : !strcmp(p, uri);
    free(t);
    return ok;
}
static void v_elem(vctx *V, xn *el, edecl *d, int how);   /* how: 0 strict, 1 lax, 2 skip */
static void idc_end(vctx *V, xn *el);
static void v_children_lax(vctx *V, xn *el)
{
    nset ks = { 0 }; flat_kids(el, &ks);
    for (int k = 0; k < ks.n && !V->stop; k++) if (ks.v[k]->type == XN_ELEMENT) v_elem(V, ks.v[k], find_global(V, ks.v[k]), 1);
    free(ks.v);
}
static void v_content(vctx *V, xn *el, ctype *ct, gram *g)
{
    char eb[600], cb[600];
    nset ks = { 0 }; flat_kids(el, &ks);
    int kind = V->dtd ? GK_DTD : ct->xdr ? GK_XDR : GK_XSD;
    if (ct->kind == CT_ANY) {
        for (int k = 0; k < ks.n && !V->stop; k++) {
            xn *c = ks.v[k];
            if (c->type != XN_ELEMENT) continue;
            edecl *cd = find_global(V, c);
            if (!cd && kind == GK_DTD) { vef(V, (vb_i32)0xC00CE00Du, c, c, PK_START, c, "The element '%s' is used but not declared in the DTD/Schema.", ename(V, c, cb, sizeof cb)); continue; }
            v_elem(V, c, cd, kind == GK_DTD ? 0 : 1);
        }
        free(ks.v);
        return;
    }
    nfa *n = nfa_of(ct);
    char *cur = calloc((size_t)n->ns, 1), *nx = calloc((size_t)n->ns, 1);
    cur[0] = 1; nfa_close(n, cur);
    int texterr = 0, nel = 0;
    for (int k = 0; k < ks.n && !V->stop; k++) {
        xn *c = ks.v[k];
        if (c->type == XN_TEXT || c->type == XN_CDATA) {
            if (texterr || all_ws(c->value)) continue;
            if (ct->mixed || ct->kind == CT_SIMPLE || (ct->kind == CT_EMPTY && kind == GK_XDR)) continue;
            texterr = 1;
            sb x = { 0 }; expecting(V, n, cur, ct, &x, el->uri);
            if (V->ver >= 40) vef(V, (vb_i32)0xC00CE018u, el, c, PK_TEXT, el, "Text is not allowed in the context of element '%s' according to DTD/Schema.%s%s%s", ename(V, el, eb, sizeof eb), x.n ? "\r\nExpecting: " : "", x.n ? x.p : "", x.n ? "." : "");
            else vef(V, (vb_i32)0xC00CE018u, el, c, PK_TEXT, el, "Text is not allowed in this context according to DTD/Schema.%s%s%s", x.n ? "\r\nExpecting: " : "", x.n ? x.p : "", x.n ? "." : "");
            sb_free(&x);
            continue;
        }
        if (c->type != XN_ELEMENT) continue;
        nel++;
        cp *best = 0;
        memset(nx, 0, (size_t)n->ns);
        for (int t = 0; t < n->nt; t++) {
            cp *l = n->t[t].leaf;
            if (!l || !cur[n->t[t].from]) continue;
            int m;
            if (l->k == CP_ANY) m = any_ns_ok(l, c->uri);
            else if (kind == GK_DTD) m = !strcmp(l->local, c->name);
            else if (kind == GK_XDR) m = !strcmp(l->local, local_of(c->name)) && nm_eq(c->uri, el->uri);
            else m = !strcmp(l->local, local_of(c->name)) && nm_eq(l->uri, c->uri);
            if (!m) continue;
            nx[n->t[t].to] = 1;
            if (!best || l->ord < best->ord) best = l;
        }
        if (!best) {
            if (kind == GK_XDR && ct->open) {         /* an open model: what the schema declares, else not declared */
                gram *xg = nm_eq(c->uri, el->uri) ? g : 0;
                edecl *cd = xg ? gel_find(xg, 0, local_of(c->name)) : 0;
                if (cd) { v_elem(V, c, cd, 0); continue; }
                if (!nm_eq(c->uri, el->uri)) { v_elem(V, c, find_global(V, c), 1); continue; }
                vef(V, (vb_i32)0xC00CE00Du, c, c, PK_START, c, "The element '%s' is used but not declared in the DTD/Schema.", c->name);
                continue;
            }
            sb x = { 0 }; expecting(V, n, cur, ct, &x, el->uri);
            if (V->ver >= 40) vef(V, (vb_i32)0xC00CE014u, c, c, PK_START, c, "Element '%s' is unexpected according to content model of parent element '%s'.%s%s%s", ename(V, c, cb, sizeof cb), ename(V, el, eb, sizeof eb), x.n ? "\r\nExpecting: " : "", x.n ? x.p : "", x.n ? "." : "");
            else vef(V, (vb_i32)0xC00CE014u, c, c, PK_START, c, "Element content is invalid according to the DTD/Schema.%s%s%s", x.n ? "\r\nExpecting: " : "", x.n ? x.p : "", x.n ? "." : "");
            sb_free(&x);
            free(cur); free(nx); free(ks.v);         /* (the rest of its content is not validated: MSXML 6.0 allErrors) */
            return;
        }
        char *t = cur; cur = nx; nx = t;
        nfa_close(n, cur);
        if (best->k == CP_ANY) {
            if (best->pc == 2) continue;
            edecl *cd = find_global(V, c);
            if (!cd && best->pc == 0) { vef(V, (vb_i32)0xC00CE00Du, c, c, PK_START, c, "The element '%s' is used but not declared in the DTD/Schema.", ename(V, c, cb, sizeof cb)); continue; }
            v_elem(V, c, cd, best->pc);
            continue;
        }
        edecl *cd = best->d;
        if (!cd) {
            if (kind == GK_DTD) { cd = gel_find(g, 0, c->name); if (cd && !cd->declared) cd = 0; }
            else if (kind == GK_XDR) cd = gel_find(g, 0, local_of(c->name));
            if (!cd) { vef(V, (vb_i32)0xC00CE00Du, c, c, PK_START, c, "The element '%s' is used but not declared in the DTD/Schema.", kind == GK_XDR ? c->name : ename(V, c, cb, sizeof cb)); continue; }
        }
        v_elem(V, c, cd, 0);
    }
    if (!V->stop && !cur[n->final] && ct->kind == CT_ELTS) {
        if (!nel) {
            if (V->ver >= 40) vef(V, (vb_i32)0xC00CE011u, el, el, PK_END, el, "Element '%s' cannot be empty according to the DTD/Schema.", ename(V, el, eb, sizeof eb));
            else vef(V, (vb_i32)0xC00CE011u, el, el, PK_END, el, "Element cannot be empty according to the DTD/Schema.");
        } else {
            sb x = { 0 }; expecting(V, n, cur, ct, &x, el->uri);
            if (V->ver >= 40) vef(V, (vb_i32)0xC00CE012u, el, el, PK_END, el, "Content for element '%s' is incomplete according to the DTD/Schema.%s%s%s", ename(V, el, eb, sizeof eb), x.n ? "\r\nExpecting: " : "", x.n ? x.p : "", x.n ? "." : "");
            else vef(V, (vb_i32)0xC00CE012u, el, el, PK_END, el, "Element content is incomplete according to the DTD/Schema.");
            sb_free(&x);
        }
    }
    free(cur); free(nx); free(ks.v);
}
static ctype *xsi_type(vctx *V, xn *el, edecl *d, int *bad, char **tname)
{
    *bad = 0; *tname = 0;
    for (int k = 0; k < el->na; k++) {
        xn *a = el->attrs[k];
        if (!is_xsi(a) || strcmp(local_of(a->name), "type")) continue;
        qn q; char buf[256];
        const char *c = strchr(a->value, ':');
        char pfx[128] = "";
        if (c) { int l = (int)(c - a->value); if (l > 127) l = 127; memcpy(pfx, a->value, (size_t)l); pfx[l] = 0; }
        const char *u = ns_of_prefix(el, pfx);
        snprintf(buf, sizeof buf, "%s", c ? c + 1 : a->value);
        q.local = buf; q.uri = u ? u : "";
        *tname = sdup(buf);
        xscache *ca = V->x->schemas ? (xscache *)V->x->schemas : 0;
        for (int i = 0; ca && i < ca->n; i++) {
            gram *g = ca->e[i].g;
            if (g->kind != GK_XSD || !nm_eq(g->tns, q.uri)) continue;
            ctype *t = xs_named_ct(g, q.uri, q.local);
            if (t) return t;
        }
        for (int i = 0; i < V->nown; i++) {
            gram *g = V->own[i];
            if (!g || g->kind != GK_XSD || !nm_eq(g->tns, q.uri)) continue;
            ctype *t = xs_named_ct(g, q.uri, q.local);
            if (t) return t;
        }
        *bad = 1;
        (void)d;
        return 0;
    }
    return 0;
}
static gram *gram_of(vctx *V, edecl *d)
{
    if (V->dtd) return V->dtd;
    xscache *c = V->x->schemas ? (xscache *)V->x->schemas : 0;
    for (int k = 0; c && k < c->n; k++) { gram *g = c->e[k].g; for (int i = 0; i < g->el.n; i++) if (g->el.v[i] == d) return g; }
    for (int k = 0; k < V->nown; k++) { gram *g = V->own[k]; if (!g) continue; for (int i = 0; i < g->el.n; i++) if (g->el.v[i] == d) return g; }
    return 0;
}
static void v_elem(vctx *V, xn *el, edecl *d, int how)
{
    char eb[600];
    if (V->stop || how == 2) return;
    if (el == V->focus && !d) d = find_global(V, el);
    if (el == V->focus && !d) { vef(V, (vb_i32)0xC00CE00Du, el, el, PK_START, el, "The element '%s' is used but not declared in the DTD/Schema.", ename(V, el, eb, sizeof eb)); return; }
    if (!d) { v_children_lax(V, el); return; }
    ctype *ct = d->ct; stype *st = d->st;
    int kind = V->dtd ? GK_DTD : (ct && ct->xdr) ? GK_XDR : GK_XSD;
    gram *g = kind == GK_XSD ? 0 : kind == GK_DTD ? V->dtd : gram_of_decl(V, el);
    int nil = 0;
    if (kind == GK_XSD) {
        int bad; char *tn;
        ctype *xt = xsi_type(V, el, d, &bad, &tn);
        if (bad && el == V->focus) { vef(V, (vb_i32)0xC00CE037u, el, el, PK_START, el, "Use of type '%s' is not allowed on element '(null)'.", tn); free(tn); return; }
        free(tn);
        if (xt) { ct = xt; st = 0; }
        for (int k = 0; k < el->na; k++) {
            xn *a = el->attrs[k];
            if (!is_xsi(a) || strcmp(local_of(a->name), "nil")) continue;
            if (!d->nillable) { vef(V, (vb_i32)0xC00CE035u, el, el, PK_START, el, "xsi:nil attribute on element '%s' is invalid.", ename(V, el, eb, sizeof eb)); return; }
            nil = !strcmp(a->value, "true") || !strcmp(a->value, "1");
        }
    }
    if (kind == GK_XDR && d->sdt) { free(el->sdt); el->sdt = sdup(d->sdt); }
    v_attrs(V, el, ct, kind);
    if (V->stop) return;
    int sc0 = V->nsc;
    for (int k = 0; k < d->idc.n; k++) {
        if (V->nsc == V->csc) { V->csc = V->csc * 2 + 4; V->sc = realloc(V->sc, sizeof(iscope) * (size_t)V->csc); }
        iscope *s = &V->sc[V->nsc++]; memset(s, 0, sizeof *s);
        s->c = d->idc.v[k]; s->owner = el;
    }
    if (!nil) {
        if (st || (ct && ct->kind == CT_SIMPLE)) {
            stype *t = st ? st : ct->st;
            nset ks = { 0 }; flat_kids(el, &ks);
            for (int k = 0; k < ks.n && !V->stop; k++) if (ks.v[k]->type == XN_ELEMENT) {
                char cb[600];
                if (kind == GK_XDR) { if (!(ct && ct->open)) vef(V, (vb_i32)0xC00CE014u, ks.v[k], ks.v[k], PK_START, ks.v[k], "Element content is invalid according to the DTD/Schema."); }
                else vef(V, (vb_i32)0xC00CE014u, ks.v[k], ks.v[k], PK_START, ks.v[k], "Element '%s' cannot contain child element '%s' because the parent element's content model is text only.", ename(V, el, eb, sizeof eb), ename(V, ks.v[k], cb, sizeof cb));
            }
            free(ks.v);
            if (!V->stop) {
                char *raw = el_text(el), *msg = 0;
                vb_i32 r = kind == GK_XDR ? xdr_check(d->sdt, raw, 0, &msg) : st_check(t, raw, &msg);
                if (r) {
                    if (kind == GK_XDR) vemit(V, r, msg, el, el, PK_END, el);
                    else vef(V, r, el, el, PK_END, el, "%s\r\nThe element '%s' with value '%s' failed to parse.", msg, ename(V, el, eb, sizeof eb), raw);
                } else if (kind == GK_XSD && t) {
                    stype *b = t; while (b->base && b->variety == 0 && b->src) b = b->base;
                    char *v = ws_norm(raw, 2);
                    if (b->bt == BT_ID && b->variety == 0) v_id(V, el, el, v); else if (b->bt == BT_IDREF && b->variety == 0) v_ref(V, el, el, v);
                    free(v);
                }
                free(raw); free(msg);
            }
        } else if (ct) v_content(V, el, ct, g);
    }
    if (V->stop) { V->nsc = sc0; return; }
    idc_end(V, el);
    /* its own constraints: the keyrefs */
    for (int k = sc0; k < V->nsc && !V->stop; k++) {
        iscope *s = &V->sc[k];
        if (s->c->kind != 3) continue;
        iscope *key = 0;
        for (int j = sc0; j < V->nsc; j++) if (V->sc[j].c->kind != 3 && s->c->refer && !strcmp(V->sc[j].c->name, s->c->refer)) key = &V->sc[j];
        for (int i = 0; i < s->n && !V->stop; i++) {
            int ok = 0;
            for (int j = 0; key && j < key->n && !ok; j++) ok = !strcmp(key->keys[j], s->keys[i]);
            if (!ok) vef(V, (vb_i32)0xC00CE1A2u, el, el, PK_END, el, "The keyref '%s' does not resolve to a key for the Identity Constraint '%s'.", s->keys[i], s->c->refer ? s->c->refer : "");
        }
    }
    for (int k = sc0; k < V->nsc; k++) { for (int i = 0; i < V->sc[k].n; i++) free(V->sc[k].keys[i]); free(V->sc[k].keys); }
    V->nsc = sc0;
    (void)gram_of;
}
static int step_ok(xn *n, ipath *p, int i) { return p->st[i].any || (!strcmp(local_of(n->name), p->st[i].local) && nm_eq(n->uri, p->st[i].uri)); }
static int sel_match(iscope *s, xn *el)
{
    xn *chain[64]; int d = 0;
    for (xn *p = el; p && p != s->owner && d < 64; p = p->parent) if (p->type == XN_ELEMENT) chain[d++] = p;
    for (int a = 0; a < s->c->sel.n; a++) {
        ipath *p = s->c->sel.v[a];
        if (p->desc ? d < p->nst : d != p->nst) continue;
        int ok = 1;
        for (int i = 0; i < p->nst && ok; i++) ok = !p->st[i].attr && step_ok(chain[p->nst - 1 - i], p, i);
        if (ok) return 1;
    }
    return 0;
}
static char *field_val(xn *el, ipath *p)          /* one node: its value; else 0 */
{
    nset cur = { 0 }; ns_add(&cur, el);
    for (int i = 0; i < p->nst; i++) {
        nset nx = { 0 };
        for (int k = 0; k < cur.n; k++) {
            xn *n = cur.v[k];
            if (p->st[i].attr) { for (int j = 0; j < n->na; j++) if (!is_nsdecl(n->attrs[j]) && step_ok(n->attrs[j], p, i)) ns_add(&nx, n->attrs[j]); }
            else for (int j = 0; j < n->nk; j++) if (n->kids[j]->type == XN_ELEMENT && step_ok(n->kids[j], p, i)) ns_add(&nx, n->kids[j]);
        }
        free(cur.v); cur = nx;
    }
    char *r = 0;
    if (cur.n == 1 && !cur.v[0]->vbad) r = cur.v[0]->type == XN_ATTRIBUTE ? ws_norm(cur.v[0]->value, 2) : el_text(cur.v[0]);
    free(cur.v);
    return r;
}
static void idc_end(vctx *V, xn *el)
{
    for (int k = 0; k < V->nsc && !V->stop; k++) {
        iscope *s = &V->sc[k];
        if (s->owner == el || !sel_match(s, el)) continue;
        sb key = { 0 }; sb_add(&key, "");
        int missing = 0;
        for (int f = 0; f < s->c->fld.n; f++) {
            char *v = field_val(el, s->c->fld.v[f]);
            if (!v) { missing = 1; continue; }
            if (f) sb_addc(&key, ' ');
            sb_add(&key, v); free(v);
        }
        if (missing) {
            if (s->c->kind == 1) vef(V, (vb_i32)0xC00CE1A0u, el, el, PK_END, s->owner, "The key '%s' is missing or incomplete for the Identity Constraint '%s'.", key.p, s->c->name);
            sb_free(&key); continue;
        }
        if (s->c->kind != 3) {
            int dup = 0;
            for (int i = 0; i < s->n && !dup; i++) dup = !strcmp(s->keys[i], key.p);
            if (dup) { vef(V, (vb_i32)0xC00CE1A1u, el, el, PK_END, s->owner, "'%s' is a duplicate key for the %s Identity Constraint '%s'.", key.p, s->c->kind == 1 ? "key" : "unique", s->c->name); sb_free(&key); continue; }
        }
        if (s->n == s->cap) { s->cap = s->cap * 2 + 8; s->keys = realloc(s->keys, sizeof(char *) * (size_t)s->cap); }
        s->keys[s->n++] = key.p;
    }
}
static void clear_bad(xn *n) { n->vbad = 0; for (int k = 0; k < n->na; k++) n->attrs[k]->vbad = 0; for (int k = 0; k < n->nk; k++) clear_bad(n->kids[k]); }
static void v_schemaloc(vctx *V, xn *root)        /* 4.0 / 6.0 with resolveExternals: xsi:schemaLocation, xsi:noNamespaceSchemaLocation */
{
    if (V->ver < 40 || !V->x->resolve) return;
    for (int k = 0; k < root->na; k++) {
        xn *a = root->attrs[k];
        if (!is_xsi(a)) continue;
        const char *ln = local_of(a->name);
        int nons = !strcmp(ln, "noNamespaceSchemaLocation");
        if (!nons && strcmp(ln, "schemaLocation")) continue;
        char *v = ws_norm(a->value, 2);
        char *p = v;
        while (*p) {
            char *ns = "", *loc;
            if (!nons) { ns = p; char *sp = strchr(p, ' '); if (!sp) break; *sp = 0; p = sp + 1; }
            loc = p; char *sp = strchr(p, ' '); if (sp) { *sp = 0; p = sp + 1; } else p += strlen(p);
            char *u = url_join(V->x->url, loc);
            gram *g = schema_load(u, *ns ? ns : 0, V->ver, 0);
            free(u);
            if (g) {
                V->own = realloc(V->own, sizeof(gram *) * (size_t)(V->nown + 1)); V->ownns = realloc(V->ownns, sizeof(char *) * (size_t)(V->nown + 1));
                V->own[V->nown] = g; V->ownns[V->nown] = 0; V->nown++;
            }
            if (nons) break;
        }
        free(v);
    }
}
static void v_run(vctx *V)
{
    xn *root = doc_root(V->doc);
    V->dtd = V->x->dtd;
    if (V->ver >= 60 && V->x->prohibitdtd) V->dtd = 0;
    clear_bad(V->doc);
    if (!root) return;
    char eb[600];
    if (!V->dtd) v_schemaloc(V, root);
    if (V->dtd && !V->focus && V->dtd->root && strcmp(V->dtd->root, root->name)) {
        if (V->ver >= 40) {
            if (V->load) vef(V, (vb_i32)0xC00CE013u, root, root, PK_START, root, "The name of the top most element '%s' must match the name of the DOCTYPE declaration '%s'.", root->name, V->dtd->root);
            else vemit(V, (vb_i32)0xC00CE013u, "", 0, 0, 0, 0);
        } else vef(V, (vb_i32)0xC00CE013u, root, root, PK_START, root, "The name of the top most element must match the name of the DOCTYPE declaration.");
        return;
    }
    edecl *d = find_global(V, root);
    if (!d && !V->focus) {
        if (V->load) { if (V->dtd) vef(V, (vb_i32)0xC00CE00Du, root, root, PK_START, root, "The element '%s' is used but not declared in the DTD/Schema.", ename(V, root, eb, sizeof eb)); }
        else if (V->ver >= 40) vemit(V, (vb_i32)0xC00CE224u, "The node is neither valid nor invalid because no DTD/Schema declaration was found.", root, 0, 0, 0);
        else vemit(V, (vb_i32)0xC00CE224u, "Validate failed because the root element had no associated DTD/schema.", 0, 0, 0, 0);
        if (V->dtd || !V->load) return;
    }
    if (V->focus && V->focus != root && !d) {    /* validateNode below an undeclared root: the node by itself */
        v_elem(V, V->focus, find_global(V, V->focus), 0);
    } else v_elem(V, root, d, d ? 0 : 1);
    for (int k = 0; k < V->nref && !V->stop; k++) {
        if (h_get(&V->ids, V->refs[k].val)) continue;
        xn *a = V->refs[k].attr;
        vef(V, (vb_i32)0xC00CE00Eu, V->load ? 0 : root, V->refs[k].el, PK_IDREF, V->refs[k].el,
            "The attribute '%s' with namespace '%s' references the ID '%s' which is not defined anywhere in the document.", a->type == XN_ATTRIBUTE ? a->name : "", a->uri ? a->uri : "", V->refs[k].val);
    }
}
static void v_free(vctx *V)
{
    for (int k = 0; k < V->nown; k++) { gram_release(V->own[k]); free(V->ownns[k]); }
    free(V->own); free(V->ownns);
    h_free(&V->ids);
    for (int k = 0; k < V->nref; k++) free(V->refs[k].val);
    free(V->refs);
    for (int k = 0; k < V->nsc; k++) { for (int i = 0; i < V->sc[k].n; i++) free(V->sc[k].keys[i]); free(V->sc[k].keys); }
    free(V->sc);
    for (int k = 0; k < V->ne; k++) { free(V->e[k].reason); free(V->e[k].xp); free(V->e[k].src); }
    free(V->e);
}
static vbobj errs_list(vctx *V, int load)        /* allErrors */
{
    xperrs *l = (xperrs *)vb_onew(&vb_cls_xml_parseerrors);
    vb_oaddref((vbobj)l);                        /* (the caller's reference) */
    for (int k = 0; k < V->ne; k++) {
        xperr *p = (xperr *)vb_onew(&vb_cls_xml_parseerror);
        vb_oaddref((vbobj)p);
        verr *e = &V->e[k];
        p->code = e->code; p->ver = V->ver;
        sb r = { 0 }; sb_add(&r, e->reason); sb_add(&r, "\r\n"); p->reason = r.p;
        p->xp = sdup(e->xp ? e->xp : "");
        if (load) { p->line = e->line; p->pos = e->pos; p->fpos = e->fpos; p->src = sdup(e->src); p->url = sdup(V->x->url ? V->x->url : ""); }
        else { p->src = sdup(""); p->url = sdup(""); }
        l->v = realloc(l->v, sizeof(vbobj) * (size_t)(l->n + 1)); l->v[l->n++] = (vbobj)p;
    }
    return (vbobj)l;
}
static int val_load(xn *d, xparse *P)
{
    xdoc *x = d->d;
    xn *root = doc_root(d);
    if (!root) return 1;
    int dtd = x->dtd && !(x->ver >= 60 && x->prohibitdtd);
    if (dtd && x->dtd->extunloaded) { int any = 0; for (int k = 0; k < x->dtd->el.n; k++) if (((edecl *)x->dtd->el.v[k])->declared) any = 1; if (!any) return 1; }
    int loc = 0;
    if (x->ver >= 40 && x->resolve) for (int k = 0; k < root->na; k++) if (is_xsi(root->attrs[k])) loc = 1;
    if (!dtd && !x->schemas && !P->xschema && !loc) return 1;
    if (!dtd && x->ver < 40 && !P->xschema && !(x->schemas && ((xscache *)x->schemas)->n)) return 1;
    vctx V; memset(&V, 0, sizeof V);
    V.doc = d; V.x = x; V.ver = x->ver; V.load = 1; V.multi = x->ver >= 60 && x->multerr;
    V.src = P->s; V.srcn = P->n;
    v_run(&V);
    int ok = V.ne == 0;
    if (!ok) {
        verr *e = &V.e[0];
        doc_seterr(d, e->code, e->reason, e->line, e->pos, e->fpos, e->src);
        if (x->ver >= 40) x->expath = sdup(e->xp ? e->xp : "");
        if (V.multi) x->eall = errs_list(&V, 1);
    }
    v_free(&V);
    return ok;
}
static vbvar doc_validate(xn *d, xn *focus)
{
    xdoc *x = d->d;
    vctx V; memset(&V, 0, sizeof V);
    V.doc = d; V.x = x; V.ver = x->ver; V.multi = x->ver >= 60 && x->multerr; V.focus = focus;
    v_run(&V);
    xperr *p = (xperr *)vb_onew(&vb_cls_xml_parseerror);
    p->ver = x->ver;
    if (V.ne) {
        verr *e = &V.e[0];
        p->code = e->code;
        sb r = { 0 }; sb_add(&r, e->reason); if (*e->reason) sb_add(&r, "\r\n"); p->reason = r.p;
        p->xp = sdup(e->xp ? e->xp : "");
        if (V.multi) p->all = errs_list(&V, 0);
    } else { p->reason = sdup(""); p->xp = sdup(""); }
    p->src = sdup(""); p->url = sdup("");
    v_free(&V);
    return retobj((vbobj)p);
}
