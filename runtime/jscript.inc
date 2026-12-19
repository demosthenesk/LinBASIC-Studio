/* jscript.inc - the JScript engine of LinBASIC Studio's own Script Control (included by vbscript.c): Language =
 * "JScript" (or "JavaScript", "ECMAScript") works without Microsoft's jscript.dll / msscript.ocx and without Wine, as
 * Language = "VBScript" does - on Linux and on 64-bit Windows (a 32-bit program of Windows has Microsoft's
 * msscript.ocx, as VB6). MSXML's msxsl:script blocks in JScript run through it (xmlxslt.inc, tests/dx r_xslt).
 *
 * The language: JScript 5.x = ECMAScript 3 - var, function (declarations hoisted, closures, arguments, named function
 * expressions), all the statements (if, for, for-in, while, do, switch, break / continue with labels, with, try /
 * catch / finally, throw, return), all the operators, automatic semicolons, regular expression literals; the
 * objects Object, Function (call, apply, new Function), Array, String, Number, Boolean, Math, Date, RegExp (an engine
 * of its own: classes, groups, look-ahead, back references, lazy quantifiers, flags g i m), Error and its kinds
 * (number, description, message, name), the global functions (eval, parseInt, parseFloat, isNaN, isFinite, escape,
 * unescape, encodeURI[Component], decodeURI[Component], ScriptEngine...), and JScript's own: ActiveXObject,
 * GetObject, Enumerator (the collections of the program and of COM), VBArray (the arrays of VB).
 * The objects of the program (AddObject, also with AddMembers) and the objects they give are called by the late
 * binding of the runtime (members without regard to case, as IDispatch); a JScript object given to the program is a
 * "JScriptTypeInfo" object whose members are its properties and methods.
 * Errors as JScript gives them: "Microsoft JScript runtime error" / "Microsoft JScript compilation error", the
 * numbers of JScript (5009 'x' is undefined, 1004 Expected ';' ...); e.number in a catch is the HRESULT
 * (0x800A0000 + number), an error of an object of the program keeps its number, Source and Description.
 * Memory: a mark-and-sweep collector. Its roots: the global object, the values the engine keeps, the objects the
 * program holds (pinned) and - conservatively - the words of the C stack between the outermost call of the program
 * into the engine and the collector (temporaries of the interpreter live there).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <locale.h>

#define JSRC_RT "Microsoft JScript runtime error"
#define JSRC_CE "Microsoft JScript compilation error"

typedef struct jctx jctx;
typedef struct jobj jobj;
typedef struct jenv jenv;
typedef struct jfn jfn;
typedef struct jnode jnode;

/* ---------------------------------------------------------------- the heap */
enum { GK_STR = 1, GK_OBJ, GK_ENV };
typedef struct jgc { struct jgc *next; size_t size; unsigned char kind, mark, perm; } jgc;
typedef struct jstr { jgc h; int len; unsigned hash; vb_wchar s[]; } jstr;

enum { JT_UNDEF, JT_NULL, JT_BOOL, JT_NUM, JT_STR, JT_OBJ, JT_HOLE };
typedef struct jv { int t; union { double n; int b; jstr *s; jobj *o; } u; } jv;
static inline jv jundef(void) { jv v; v.t = JT_UNDEF; v.u.n = 0; return v; }
static inline jv jnull(void) { jv v; v.t = JT_NULL; v.u.n = 0; return v; }
static inline jv jhole(void) { jv v; v.t = JT_HOLE; v.u.n = 0; return v; }
static inline jv jbool(int b) { jv v; v.t = JT_BOOL; v.u.n = 0; v.u.b = b != 0; return v; }
static inline jv jnum(double n) { jv v; v.t = JT_NUM; v.u.n = n; return v; }
static inline jv jstrv(jstr *s) { jv v; v.t = JT_STR; v.u.n = 0; v.u.s = s; return v; }
static inline jv jobjv(jobj *o) { jv v; v.t = JT_OBJ; v.u.n = 0; v.u.o = o; return v; }

enum { JC_OBJECT, JC_ARRAY, JC_FUNC, JC_NATIVE, JC_BOOLEAN, JC_NUMBER, JC_STRING, JC_DATE, JC_REGEXP, JC_ERROR,
       JC_ARGS, JC_HOST, JC_VARIANT, JC_ENUM, JC_MATH, JC_GLOBAL, JC_ACT };
enum { PF_DONTENUM = 1, PF_READONLY = 2, PF_DONTDELETE = 4 };
typedef struct jprop { jstr *k; jv v; int fl; } jprop;
typedef jv (*jnat)(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self);
struct jre;
static void js_refree(struct jre *re);
struct jobj {
    jgc h; int cls; jobj *proto;
    jprop *p; int np, cap, ndel; int *ht; int hcap;   /* the properties in their order; a hash past 8 */
    jv *a; int alen, acap;                       /* the elements of an Array / of arguments */
    jv prim;                                     /* Boolean, Number, String, Date: the value */
    jfn *fn; jenv *scope;                        /* a function of the script */
    jnat nat; int nlen, ctor; const char *nname; /* a function of the engine */
    vbobj host; vbvar var;                       /* an object of the program / a value of it (VBArray, Date) */
    struct jre *re;                              /* RegExp */
    int ei, en; vbvar ev;                        /* Enumerator: where, how many, the collection */
    char *esrc;                                  /* an Error of an object of the program: its Source */
};
struct jenv { jgc h; jenv *up; jobj *vars; int with; };

typedef struct jsw jsw;
struct jctx {
    seng *e;
    jgc *heap; size_t bytes, limit;
    arena *code;                                 /* the compiled code and its strings (until Reset) */
    jobj *global; jenv *genv;
    jobj *pObject, *pFunction, *pArray, *pString, *pNumber, *pBoolean, *pDate, *pRegExp, *pError, *pEnum, *pVBArray;
    jobj *pErrs[7]; jobj *fEval;
    jv exc; int thr;                             /* an exception on its way */
    jv ret; jstr *label; jv last;                /* return value; the label of break / continue; Eval's value */
    jv *vs; int vsp, vcap;                       /* values the natives keep (arguments) */
    char *base;                                  /* the C stack of the outermost call (the collector scans to it) */
    int cdepth;
    jobj **pins; int npins, cappins;
    jsw **wraps; int nwraps, capwraps;           /* the JScript objects the program holds */
    int line, col, eline, ecol;
    jstr **procs; int *procargs; int nprocs;     /* Procedures: the functions of AddCode */
    jstr *re_input; int re_cap[20], re_ng;      /* RegExp.$1 ... of the last match */
    unsigned rnd;
};
struct jsw { vbobjh h; jctx *J; jobj *o; };

static void js_gc(jctx *J);
static void *jalloc(jctx *J, size_t size, int kind)
{
    if (J->bytes > J->limit && J->base) js_gc(J);
    jgc *g = (jgc *)calloc(1, size);
    if (!g) { fprintf(stderr, "jscript: out of memory\n"); abort(); }
    g->kind = (unsigned char)kind; g->size = size;
    g->next = J->heap; J->heap = g;
    J->bytes += size;
    return g;
}

/* ---------------------------------------------------------------- strings */
static jstr *js_snew(jctx *J, const vb_wchar *s, int n)
{
    if (n < 0) n = 0;
    jstr *r = (jstr *)jalloc(J, sizeof(jstr) + sizeof(vb_wchar) * (size_t)(n + 1), GK_STR);
    r->len = n;
    if (s && n) memcpy(r->s, s, sizeof(vb_wchar) * (size_t)n);
    return r;
}
static jstr *js_sperm(jctx *J, const vb_wchar *s, int n)   /* a string of the code: kept with the code */
{
    jstr *r = (jstr *)aalloc(&J->code, sizeof(jstr) + sizeof(vb_wchar) * (size_t)(n + 1));
    r->h.kind = GK_STR; r->h.perm = 1; r->len = n;
    if (n) memcpy(r->s, s, sizeof(vb_wchar) * (size_t)n);
    return r;
}
static jstr *js_sascii(jctx *J, const char *a)
{
    int n = (int)strlen(a);
    jstr *r = js_snew(J, 0, n);
    for (int i = 0; i < n; i++) r->s[i] = (unsigned char)a[i];
    return r;
}
static int utf8_dec(const char *s, int n, vb_wchar *out)   /* UTF-8 into UTF-16: the number of units */
{
    int k = 0;
    for (int i = 0; i < n;) {
        unsigned c = (unsigned char)s[i];
        unsigned cp; int len;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < n) { cp = ((c & 0x1F) << 6) | (s[i + 1] & 0x3F); len = 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < n) { cp = ((c & 0x0F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F); len = 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < n) { cp = ((c & 0x07) << 18) | ((s[i + 1] & 0x3F) << 12) | ((s[i + 2] & 0x3F) << 6) | (s[i + 3] & 0x3F); len = 4; }
        else { cp = c; len = 1; }
        if (cp >= 0x10000) { cp -= 0x10000; if (out) { out[k] = (vb_wchar)(0xD800 + (cp >> 10)); out[k + 1] = (vb_wchar)(0xDC00 + (cp & 0x3FF)); } k += 2; }
        else { if (out) out[k] = (vb_wchar)cp; k++; }
        i += len;
    }
    return k;
}
static jstr *js_sutf8(jctx *J, const char *a)
{
    int n = (int)strlen(a);
    int k = utf8_dec(a, n, 0);
    jstr *r = js_snew(J, 0, k);
    utf8_dec(a, n, r->s);
    return r;
}
static char *js_utf8(const vb_wchar *s, int n)   /* malloc'ed */
{
    char *r = (char *)malloc((size_t)n * 3 + 1), *q = r;
    for (int i = 0; i < n; i++) {
        unsigned c = s[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && s[i + 1] >= 0xDC00 && s[i + 1] < 0xE000) {
            c = 0x10000 + ((c - 0xD800) << 10) + (s[i + 1] - 0xDC00); i++;
            *q++ = (char)(0xF0 | (c >> 18)); *q++ = (char)(0x80 | ((c >> 12) & 0x3F));
            *q++ = (char)(0x80 | ((c >> 6) & 0x3F)); *q++ = (char)(0x80 | (c & 0x3F));
        } else if (c < 0x80) *q++ = (char)c;
        else if (c < 0x800) { *q++ = (char)(0xC0 | (c >> 6)); *q++ = (char)(0x80 | (c & 0x3F)); }
        else { *q++ = (char)(0xE0 | (c >> 12)); *q++ = (char)(0x80 | ((c >> 6) & 0x3F)); *q++ = (char)(0x80 | (c & 0x3F)); }
    }
    *q = 0;
    return r;
}
static char *js_sutf(jstr *s) { return js_utf8(s->s, s->len); }
static unsigned js_hash(jstr *s)
{
    if (s->hash) return s->hash;
    unsigned h = 2166136261u;
    for (int i = 0; i < s->len; i++) h = (h ^ s->s[i]) * 16777619u;
    if (!h) h = 1;
    s->hash = h;
    return h;
}
static int js_seq(jstr *a, jstr *b)
{
    if (a == b) return 1;
    if (a->len != b->len) return 0;
    if (a->hash && b->hash && a->hash != b->hash) return 0;
    return !memcmp(a->s, b->s, sizeof(vb_wchar) * (size_t)a->len);
}
static int js_sa(jstr *a, const char *b)         /* equal to an ASCII text */
{
    int i = 0;
    for (; i < a->len && b[i]; i++) if (a->s[i] != (unsigned char)b[i]) return 0;
    return i == a->len && !b[i];
}
static int js_scmp(jstr *a, jstr *b)
{
    int n = a->len < b->len ? a->len : b->len;
    for (int i = 0; i < n; i++) if (a->s[i] != b->s[i]) return a->s[i] < b->s[i] ? -1 : 1;
    return a->len < b->len ? -1 : a->len > b->len;
}
static jstr *js_scat(jctx *J, jstr *a, jstr *b)
{
    if (!a->len) return b;
    if (!b->len) return a;
    jstr *r = js_snew(J, 0, a->len + b->len);
    memcpy(r->s, a->s, sizeof(vb_wchar) * (size_t)a->len);
    memcpy(r->s + a->len, b->s, sizeof(vb_wchar) * (size_t)b->len);
    return r;
}
static jstr *js_ssub(jctx *J, jstr *s, int from, int to)
{
    if (from < 0) from = 0;
    if (to > s->len) to = s->len;
    if (to <= from) return js_snew(J, 0, 0);
    if (from == 0 && to == s->len) return s;
    return js_snew(J, s->s + from, to - from);
}
static vbs js_tovbs(jstr *s)
{
    vbs r = vb_stmp(s->len);
    if (s->len) memcpy(r.p, s->s, sizeof(vb_wchar) * (size_t)s->len);
    return r;
}
static jstr *js_fromvbs(jctx *J, vbs s) { return js_snew(J, s.p, s.len); }

/* a builder of UTF-16 text */
typedef struct jsb { vb_wchar *p; int n, cap; } jsb;
static void jsb_need(jsb *b, int k)
{
    if (b->n + k <= b->cap) return;
    int nc = b->cap ? b->cap * 2 : 64;
    while (nc < b->n + k) nc *= 2;
    b->p = (vb_wchar *)realloc(b->p, sizeof(vb_wchar) * (size_t)nc); b->cap = nc;
}
static void jsb_c(jsb *b, unsigned c) { jsb_need(b, 1); b->p[b->n++] = (vb_wchar)c; }
static void jsb_w(jsb *b, const vb_wchar *s, int n) { if (n <= 0) return; jsb_need(b, n); memcpy(b->p + b->n, s, sizeof(vb_wchar) * (size_t)n); b->n += n; }
static void jsb_s(jsb *b, jstr *s) { jsb_w(b, s->s, s->len); }
static void jsb_a(jsb *b, const char *a) { while (*a) jsb_c(b, (unsigned char)*a++); }
static jstr *jsb_done(jctx *J, jsb *b) { jstr *r = js_snew(J, b->p, b->n); free(b->p); b->p = 0; b->n = b->cap = 0; return r; }

/* numbers <-> text, whatever the locale of C says */
static double js_strtod(const char *buf, char **end)
{
    const char *dp = localeconv()->decimal_point;
    if (!dp || !strcmp(dp, ".")) return strtod(buf, end);
    char t[400]; size_t n = strlen(buf);
    if (n >= sizeof t) n = sizeof t - 1;
    memcpy(t, buf, n); t[n] = 0;
    for (char *q = t; *q; q++) if (*q == '.') *q = dp[0];
    char *e2; double d = strtod(t, &e2);
    if (end) *end = (char *)buf + (e2 - t);
    return d;
}
static void js_fixdp(char *buf)
{
    const char *dp = localeconv()->decimal_point;
    if (!dp || !strcmp(dp, ".")) return;
    for (char *q = buf; *q; q++) if (*q == dp[0]) *q = '.';
}
/* the shortest digits that give d back: dig (no point), the exponent of the first digit */
static int js_digits(double a, char *dig, int *ex)
{
    char buf[64]; int p, nd = 0;
    for (p = 1; p <= 17; p++) { snprintf(buf, sizeof buf, "%.*e", p - 1, a); js_fixdp(buf); if (js_strtod(buf, 0) == a) break; }
    for (char *q = buf; *q && *q != 'e'; q++) if (isdigit((unsigned char)*q)) dig[nd++] = *q;
    *ex = atoi(strchr(buf, 'e') + 1);
    while (nd > 1 && dig[nd - 1] == '0') nd--;
    dig[nd] = 0;
    return nd;
}
static void js_numtext(double d, char *out)      /* Number's ToString */
{
    if (isnan(d)) { strcpy(out, "NaN"); return; }
    if (isinf(d)) { strcpy(out, d < 0 ? "-Infinity" : "Infinity"); return; }
    if (d == 0) { strcpy(out, "0"); return; }
    char dig[40]; int ex, nd = js_digits(fabs(d), dig, &ex);
    char *q = out;
    if (d < 0) *q++ = '-';
    int n = ex + 1;
    if (nd <= n && n <= 21) { memcpy(q, dig, (size_t)nd); q += nd; for (int k = nd; k < n; k++) *q++ = '0'; }
    else if (0 < n && n <= 21) { memcpy(q, dig, (size_t)n); q += n; *q++ = '.'; memcpy(q, dig + n, (size_t)(nd - n)); q += nd - n; }
    else if (-6 < n && n <= 0) { *q++ = '0'; *q++ = '.'; for (int k = 0; k < -n; k++) *q++ = '0'; memcpy(q, dig, (size_t)nd); q += nd; }
    else {
        *q++ = dig[0];
        if (nd > 1) { *q++ = '.'; memcpy(q, dig + 1, (size_t)(nd - 1)); q += nd - 1; }
        q += sprintf(q, "e%c%d", n - 1 < 0 ? '-' : '+', abs(n - 1));
    }
    *q = 0;
}
static jstr *js_numstr(jctx *J, double d) { char b[64]; js_numtext(d, b); return js_sascii(J, b); }
static int js_isws(unsigned c)
{
    return c == 9 || c == 10 || c == 11 || c == 12 || c == 13 || c == 32 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) ||
           c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000 || c == 0xFEFF;
}
static double js_str2num(jstr *s)                /* ToNumber of a String */
{
    int i = 0, n = s->len;
    while (i < n && js_isws(s->s[i])) i++;
    while (n > i && js_isws(s->s[n - 1])) n--;
    if (i == n) return 0;
    if (n - i > 2 && s->s[i] == '0' && (s->s[i + 1] == 'x' || s->s[i + 1] == 'X')) {
        double v = 0;
        for (int k = i + 2; k < n; k++) {
            unsigned c = s->s[k]; int d;
            if (c >= '0' && c <= '9') d = (int)(c - '0'); else if (c >= 'a' && c <= 'f') d = (int)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') d = (int)(c - 'A' + 10); else return NAN;
            v = v * 16 + d;
        }
        return v;
    }
    char buf[400]; int k = 0;
    for (int j = i; j < n; j++) { if (s->s[j] > 127 || k >= (int)sizeof buf - 1) return NAN; buf[k++] = (char)s->s[j]; }
    buf[k] = 0;
    const char *p = buf; int neg = 0;
    if (*p == '+' || *p == '-') { neg = *p == '-'; p++; }
    if (!strcmp(p, "Infinity")) return neg ? -INFINITY : INFINITY;
    const char *q = p; int digits = 0;
    while (isdigit((unsigned char)*q)) { q++; digits++; }
    if (*q == '.') { q++; while (isdigit((unsigned char)*q)) { q++; digits++; } }
    if (!digits) return NAN;
    if (*q == 'e' || *q == 'E') { q++; if (*q == '+' || *q == '-') q++; if (!isdigit((unsigned char)*q)) return NAN; while (isdigit((unsigned char)*q)) q++; }
    if (*q) return NAN;
    double v = js_strtod(p, 0);
    return neg ? -v : v;
}

/* ---------------------------------------------------------------- objects and their properties */
static jobj *js_onew(jctx *J, int cls, jobj *proto)
{
    jobj *o = (jobj *)jalloc(J, sizeof(jobj), GK_OBJ);
    o->cls = cls; o->proto = proto;
    return o;
}
static void ht_rebuild(jobj *o)
{
    if (o->ndel) {                               /* the deleted ones out first */
        int k = 0;
        for (int i = 0; i < o->np; i++) if (o->p[i].k) o->p[k++] = o->p[i];
        o->np = k; o->ndel = 0;
    }
    free(o->ht); o->ht = 0; o->hcap = 0;
    if (o->np <= 8) return;
    int hc = 16;
    while (hc < o->np * 2) hc *= 2;
    o->ht = (int *)malloc(sizeof(int) * (size_t)hc); o->hcap = hc;
    for (int i = 0; i < hc; i++) o->ht[i] = -1;
    for (int i = 0; i < o->np; i++) {
        unsigned h = js_hash(o->p[i].k) & (unsigned)(hc - 1);
        while (o->ht[h] >= 0) h = (h + 1) & (unsigned)(hc - 1);
        o->ht[h] = i;
    }
}
static jprop *js_own(jobj *o, jstr *k)
{
    if (o->ht) {
        unsigned m = (unsigned)(o->hcap - 1), h = js_hash(k) & m;
        while (o->ht[h] >= 0) { jprop *p = &o->p[o->ht[h]]; if (p->k && js_seq(p->k, k)) return p; h = (h + 1) & m; }
        return 0;
    }
    for (int i = 0; i < o->np; i++) if (o->p[i].k && js_seq(o->p[i].k, k)) return &o->p[i];
    return 0;
}
static jprop *js_own_ci(jobj *o, const char *low)   /* a name of VB (lower case): the property without regard to case */
{
    for (int i = 0; i < o->np; i++) {
        jstr *k = o->p[i].k;
        if (!k) continue;
        int j = 0;
        for (; j < k->len && low[j]; j++) { unsigned c = k->s[j]; if (c < 128) c = (unsigned)tolower((int)c); if (c != (unsigned char)low[j]) break; }
        if (j == k->len && !low[j]) return &o->p[i];
    }
    return 0;
}
static jprop *js_addprop(jctx *J, jobj *o, jstr *k, jv v, int fl)
{
    if (o->np == o->cap) {
        o->cap = o->cap ? o->cap * 2 : 4;
        o->p = (jprop *)realloc(o->p, sizeof(jprop) * (size_t)o->cap);
        J->bytes += sizeof(jprop) * (size_t)o->cap / 2;
    }
    jprop *p = &o->p[o->np++];
    p->k = k; p->v = v; p->fl = fl;
    if (o->ht && o->np * 2 <= o->hcap) {
        unsigned m = (unsigned)(o->hcap - 1), h = js_hash(k) & m;
        while (o->ht[h] >= 0) h = (h + 1) & m;
        o->ht[h] = o->np - 1;
    } else if (o->np > 8) { ht_rebuild(o); p = js_own(o, k); }
    return p;
}
static void js_setown(jctx *J, jobj *o, jstr *k, jv v, int fl)   /* define (the engine's own properties) */
{
    jprop *p = js_own(o, k);
    if (p) { p->v = v; p->fl = fl; return; }
    js_addprop(J, o, k, v, fl);
}
static void js_defa(jctx *J, jobj *o, const char *name, jv v, int fl) { js_setown(J, o, js_sascii(J, name), v, fl); }
static int js_delown(jobj *o, jstr *k)
{
    jprop *p = js_own(o, k);
    if (!p) return 1;
    if (p->fl & PF_DONTDELETE) return 0;
    p->k = 0; p->v = jundef(); o->ndel++;
    if (o->ndel * 2 > o->np || o->ht) ht_rebuild(o);
    return 1;
}
static int js_arrindex(jstr *k)                  /* "12" -> 12; -1 if the key is no array index */
{
    if (!k->len || k->len > 10) return -1;
    if (k->s[0] == '0' && k->len > 1) return -1;
    long long v = 0;
    for (int i = 0; i < k->len; i++) { unsigned c = k->s[i]; if (c < '0' || c > '9') return -1; v = v * 10 + (c - '0'); }
    return v < 0x7FFFFFFF ? (int)v : -1;
}
static void js_arrset(jctx *J, jobj *o, int i, jv v)
{
    if (i >= o->acap) {
        int nc = o->acap ? o->acap : 8;
        while (nc <= i) nc *= 2;
        o->a = (jv *)realloc(o->a, sizeof(jv) * (size_t)nc);
        J->bytes += sizeof(jv) * (size_t)(nc - o->acap);
        o->acap = nc;
    }
    for (int k = o->alen; k < i; k++) o->a[k] = jhole();
    o->a[i] = v;
    if (i >= o->alen) o->alen = i + 1;
}
static void js_arrlen(jctx *J, jobj *o, int n)
{
    if (n < o->alen) { o->alen = n; return; }
    if (n > o->alen) {
        if (n - o->alen > 50000000) n = o->alen + 50000000;
        if (n > 0) { js_arrset(J, o, n - 1, jhole()); }
    }
}
static jobj *js_newarr(jctx *J) { return js_onew(J, JC_ARRAY, J->pArray); }
static void js_push(jctx *J, jobj *a, jv v) { js_arrset(J, a, a->alen, v); }

/* the value stack: argument lists of the calls (a root of the collector) */
static jv *js_vpush(jctx *J, int n)
{
    if (J->vsp + n > J->vcap) return 0;
    jv *r = J->vs + J->vsp;
    for (int i = 0; i < n; i++) r[i] = jundef();
    J->vsp += n;
    return r;
}

/* ---------------------------------------------------------------- the collector */
typedef struct gcrange { uintptr_t lo, hi; jgc *g; } gcrange;
static void gc_markv(jgc ***st, int *n, int *cap, jv v);
static void gc_push(jgc ***st, int *n, int *cap, jgc *g)
{
    if (!g || g->perm || g->mark) return;
    g->mark = 1;
    if (*n == *cap) { *cap = *cap ? *cap * 2 : 1024; *st = (jgc **)realloc(*st, sizeof(jgc *) * (size_t)*cap); }
    (*st)[(*n)++] = g;
}
static void gc_markv(jgc ***st, int *n, int *cap, jv v)
{
    if (v.t == JT_STR) gc_push(st, n, cap, &v.u.s->h);
    else if (v.t == JT_OBJ) gc_push(st, n, cap, &v.u.o->h);
}
static int gc_cmp(const void *a, const void *b)
{
    uintptr_t x = ((const gcrange *)a)->lo, y = ((const gcrange *)b)->lo;
    return x < y ? -1 : x > y;
}
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void gc_scan(jctx *J, jgc ***st, int *n, int *cap)
{
    jmp_buf regs;                                /* the registers on the stack too */
    setjmp(regs);
    volatile char here = 0;
    char *lo = (char *)&here, *hi = J->base;
    if (!hi || lo >= hi) return;
    size_t cnt = 0;
    for (jgc *g = J->heap; g; g = g->next) cnt++;
    gcrange *r = (gcrange *)malloc(sizeof(gcrange) * (cnt ? cnt : 1));
    size_t k = 0;
    for (jgc *g = J->heap; g; g = g->next) { r[k].lo = (uintptr_t)g; r[k].hi = (uintptr_t)g + g->size; r[k].g = g; k++; }
    qsort(r, cnt, sizeof(gcrange), gc_cmp);
    uintptr_t a0 = ((uintptr_t)lo + sizeof(void *) - 1) & ~(uintptr_t)(sizeof(void *) - 1);
    for (uintptr_t a = a0; a + sizeof(void *) <= (uintptr_t)hi; a += sizeof(void *)) {
        uintptr_t w = *(uintptr_t *)a;
        size_t L = 0, H = cnt;
        while (L < H) { size_t M = (L + H) / 2; if (r[M].lo <= w) L = M + 1; else H = M; }
        if (L > 0 && w < r[L - 1].hi) gc_push(st, n, cap, r[L - 1].g);
    }
    for (size_t i = 0; i < sizeof(regs) / (sizeof(uintptr_t)); i++) {
        uintptr_t w = ((uintptr_t *)(void *)&regs)[i];
        size_t L = 0, H = cnt;
        while (L < H) { size_t M = (L + H) / 2; if (r[M].lo <= w) L = M + 1; else H = M; }
        if (L > 0 && w < r[L - 1].hi) gc_push(st, n, cap, r[L - 1].g);
    }
    free(r);
}
static void js_ofree(jobj *o, vbobj **rel, int *nrel, int *caprel)
{
    free(o->p); free(o->ht); free(o->a); free(o->esrc);
    if (o->re) js_refree(o->re);
    if (o->host) {
        if (*nrel == *caprel) { *caprel = *caprel ? *caprel * 2 : 16; *rel = (vbobj *)realloc(*rel, sizeof(vbobj) * (size_t)*caprel); }
        (*rel)[(*nrel)++] = o->host;
    }
    if (o->var.vt) vb_vfree(&o->var);
    if (o->ev.vt) vb_vfree(&o->ev);
}
static void js_gc_full(jctx *J, int scan)
{
    jgc **st = 0; int n = 0, cap = 0;
    gc_push(&st, &n, &cap, &J->global->h);
    gc_push(&st, &n, &cap, &J->genv->h);
    jobj *roots[] = { J->pObject, J->pFunction, J->pArray, J->pString, J->pNumber, J->pBoolean, J->pDate, J->pRegExp,
                      J->pError, J->pEnum, J->pVBArray, J->fEval, J->pErrs[0], J->pErrs[1], J->pErrs[2], J->pErrs[3],
                      J->pErrs[4], J->pErrs[5], J->pErrs[6] };
    for (size_t i = 0; i < sizeof roots / sizeof roots[0]; i++) if (roots[i]) gc_push(&st, &n, &cap, &roots[i]->h);
    gc_markv(&st, &n, &cap, J->exc); gc_markv(&st, &n, &cap, J->ret); gc_markv(&st, &n, &cap, J->last);
    if (J->label) gc_push(&st, &n, &cap, &J->label->h);
    for (int i = 0; i < J->vsp; i++) gc_markv(&st, &n, &cap, J->vs[i]);
    for (int i = 0; i < J->npins; i++) gc_push(&st, &n, &cap, &J->pins[i]->h);
    for (int i = 0; i < J->nprocs; i++) gc_push(&st, &n, &cap, &J->procs[i]->h);
    if (J->re_input) gc_push(&st, &n, &cap, &J->re_input->h);
    if (scan) gc_scan(J, &st, &n, &cap);
    while (n) {
        jgc *g = st[--n];
        if (g->kind == GK_OBJ) {
            jobj *o = (jobj *)g;
            if (o->proto) gc_push(&st, &n, &cap, &o->proto->h);
            for (int i = 0; i < o->np; i++) { if (o->p[i].k) gc_push(&st, &n, &cap, &o->p[i].k->h); gc_markv(&st, &n, &cap, o->p[i].v); }
            for (int i = 0; i < o->alen; i++) gc_markv(&st, &n, &cap, o->a[i]);
            gc_markv(&st, &n, &cap, o->prim);
            if (o->scope) gc_push(&st, &n, &cap, &o->scope->h);
        } else if (g->kind == GK_ENV) {
            jenv *e = (jenv *)g;
            if (e->up) gc_push(&st, &n, &cap, &e->up->h);
            if (e->vars) gc_push(&st, &n, &cap, &e->vars->h);
        }
    }
    free(st);
    vbobj *rel = 0; int nrel = 0, caprel = 0;
    jgc **pp = &J->heap; size_t live = 0;
    while (*pp) {
        jgc *g = *pp;
        if (g->mark) { g->mark = 0; live += g->size; pp = &g->next; continue; }
        *pp = g->next;
        if (g->kind == GK_OBJ) js_ofree((jobj *)g, &rel, &nrel, &caprel);
        free(g);
    }
    J->bytes = live;
    J->limit = live * 2 > 8u << 20 ? live * 2 : 8u << 20;
    for (int i = 0; i < nrel; i++) vb_orelease(rel[i]);   /* (after: a Class_Terminate may call the script) */
    free(rel);
}
static void js_gc(jctx *J) { js_gc_full(J, 1); }
static void js_pin(jctx *J, jobj *o)
{
    if (J->npins == J->cappins) { J->cappins = J->cappins ? J->cappins * 2 : 16; J->pins = (jobj **)realloc(J->pins, sizeof(jobj *) * (size_t)J->cappins); }
    J->pins[J->npins++] = o;
}
static void js_unpin(jctx *J, jobj *o)
{
    for (int i = J->npins - 1; i >= 0; i--) if (J->pins[i] == o) { J->pins[i] = J->pins[--J->npins]; return; }
}

/* ---------------------------------------------------------------- the code: tokens, the tree */
enum { TK_EOF, TK_NUM, TK_STR, TK_ID, TK_OP, TK_RE };
typedef struct jtok { int t, pos, end, line, col, nl; double num; jstr *str, *flags; char op[5]; } jtok;
enum { JN_NUM = 1, JN_STR, JN_RE, JN_ID, JN_THIS, JN_NULL, JN_TRUE, JN_FALSE, JN_ARRAY, JN_OBJECT, JN_PROP, JN_FUNC, JN_MEMBER,
       JN_INDEX, JN_CALL, JN_NEW, JN_UNARY, JN_PREINC, JN_PREDEC, JN_POSTINC, JN_POSTDEC, JN_BIN, JN_AND, JN_OR, JN_COND,
       JN_ASSIGN, JN_COMMA, JN_VARDECL,
       JS_BLOCK, JS_VAR, JS_EMPTY, JS_EXPR, JS_IF, JS_DO, JS_WHILE, JS_FOR, JS_FORIN, JS_CONT, JS_BREAK, JS_RET, JS_WITH,
       JS_SWITCH, JS_CASE, JS_THROW, JS_TRY, JS_LABEL, JS_FUNC };
enum { JOP_NONE, JOP_ADD, JOP_SUB, JOP_MUL, JOP_DIV, JOP_MOD, JOP_SHL, JOP_SHR, JOP_USHR, JOP_LT, JOP_GT, JOP_LE, JOP_GE,
       JOP_INSTANCEOF, JOP_IN, JOP_EQ, JOP_NE, JOP_SEQ, JOP_SNE, JOP_BAND, JOP_BXOR, JOP_BOR,
       JOP_NEG, JOP_POS, JOP_NOT, JOP_BNOT, JOP_TYPEOF, JOP_VOID, JOP_DELETE };
struct jnode {
    int k, op, line, col;
    jnode *a, *b, *c, *d;
    jnode **list; int n;
    jstr *s, *flags; double num; jfn *fn;
    jstr **labels; int nlabels;
};
struct jfn {
    jstr *name; jstr **params; int np;
    jnode **body; int nb;
    jstr **vars; int nv, capv;                   /* var names (hoisted) */
    jnode **funcs; int nf, capf;                    /* function declarations (hoisted) */
    jstr *src; int line, uses_args, expr;
};

typedef struct jparse {
    jctx *J; const vb_wchar *s; int n, i, line, lstart;
    jtok t;
    jfn *fn; int loops, switches, infunc;
    jstr **labels; int nlabels, caplabels;
    jmp_buf jb; int enum_, eline, ecol; const char *emsg;
} jparse;
typedef struct jcerr { int num, line, col; const char *msg; } jcerr;

static void jperr(jparse *P, int num, const char *msg, int line, int col)
{
    P->enum_ = num; P->emsg = msg; P->eline = line; P->ecol = col;
    longjmp(P->jb, 1);
}
static void jperr_t(jparse *P, int num, const char *msg) { jperr(P, num, msg, P->t.line, P->t.col); }
static int is_lt(unsigned c) { return c == 10 || c == 13 || c == 0x2028 || c == 0x2029; }
static int id_start(unsigned c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$' || (c >= 0x80 && !js_isws(c) && !is_lt(c)); }
static int id_part(unsigned c) { return id_start(c) || (c >= '0' && c <= '9'); }
static int hexv(unsigned c) { return c >= '0' && c <= '9' ? (int)(c - '0') : c >= 'a' && c <= 'f' ? (int)(c - 'a' + 10) : c >= 'A' && c <= 'F' ? (int)(c - 'A' + 10) : -1; }
static const char *const js_puncs[] = { ">>>=", "===", "!==", ">>>", "<<=", ">>=", "==", "!=", "<=", ">=", "&&", "||", "++",
    "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<", ">>", "{", "}", "(", ")", "[", "]", ";", ",", "<", ">",
    "+", "-", "*", "/", "%", "&", "|", "^", "!", "~", "?", ":", "=", ".", 0 };

static void lex_next(jparse *P)
{
    const vb_wchar *s = P->s; int n = P->n, i = P->i, nl = 0;
    for (;;) {
        if (i >= n) break;
        unsigned c = s[i];
        if (is_lt(c)) { nl = 1; if (c == 13 && i + 1 < n && s[i + 1] == 10) i++; i++; P->line++; P->lstart = i; continue; }
        if (js_isws(c)) { i++; continue; }
        if (c == '/' && i + 1 < n && s[i + 1] == '/') { while (i < n && !is_lt(s[i])) i++; continue; }
        if (c == '/' && i + 1 < n && s[i + 1] == '*') {
            int l0 = P->line, c0 = i - P->lstart;
            i += 2;
            for (;;) {
                if (i >= n) jperr(P, 1016, "Unterminated comment", l0, c0);
                if (s[i] == '*' && i + 1 < n && s[i + 1] == '/') { i += 2; break; }
                if (is_lt(s[i])) { nl = 1; if (s[i] == 13 && i + 1 < n && s[i + 1] == 10) i++; i++; P->line++; P->lstart = i; continue; }
                i++;
            }
            continue;
        }
        break;
    }
    jtok *t = &P->t;
    memset(t, 0, sizeof *t);
    t->nl = nl; t->pos = i; t->line = P->line; t->col = i - P->lstart;
    if (i >= n) { t->t = TK_EOF; t->end = i; P->i = i; return; }
    unsigned c = s[i];
    if (id_start(c)) {
        int b = i;
        while (i < n && id_part(s[i])) i++;
        t->t = TK_ID; t->str = js_sperm(P->J, s + b, i - b);
    } else if ((c >= '0' && c <= '9') || (c == '.' && i + 1 < n && s[i + 1] >= '0' && s[i + 1] <= '9')) {
        double v = 0;
        if (c == '0' && i + 1 < n && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
            i += 2;
            if (i >= n || hexv(s[i]) < 0) jperr(P, 1023, "Expected hexadecimal digit", P->line, i - P->lstart);
            while (i < n && hexv(s[i]) >= 0) v = v * 16 + hexv(s[i++]);
        } else {
            int b = i, octal = c == '0' && i + 1 < n && s[i + 1] >= '0' && s[i + 1] <= '9';
            if (octal) {
                int j = i + 1;
                while (j < n && s[j] >= '0' && s[j] <= '9') { if (s[j] > '7') octal = 0; j++; }
                if (octal && !(j < n && (s[j] == '.' || s[j] == 'e' || s[j] == 'E'))) {
                    for (int k = i + 1; k < j; k++) v = v * 8 + (s[k] - '0');
                    i = j;
                    goto numdone;
                }
            }
            while (i < n && s[i] >= '0' && s[i] <= '9') i++;
            if (i < n && s[i] == '.') { i++; while (i < n && s[i] >= '0' && s[i] <= '9') i++; }
            if (i < n && (s[i] == 'e' || s[i] == 'E')) {
                int j = i + 1;
                if (j < n && (s[j] == '+' || s[j] == '-')) j++;
                if (j < n && s[j] >= '0' && s[j] <= '9') { i = j; while (i < n && s[i] >= '0' && s[i] <= '9') i++; }
            }
            char buf[400]; int k = 0;
            for (int j = b; j < i && k < (int)sizeof buf - 1; j++) buf[k++] = (char)s[j];
            buf[k] = 0;
            v = js_strtod(buf, 0);
        }
    numdone:
        if (i < n && id_start(s[i])) jperr(P, 1004, "Expected ';'", P->line, i - P->lstart);
        t->t = TK_NUM; t->num = v;
    } else if (c == '"' || c == '\'') {
        int l0 = P->line, c0 = t->col;
        jsb b = { 0 };
        i++;
        for (;;) {
            if (i >= n || is_lt(s[i])) { free(b.p); jperr(P, 1015, "Unterminated string constant", l0, c0); }
            unsigned ch = s[i];
            if (ch == c) { i++; break; }
            if (ch != '\\') { jsb_c(&b, ch); i++; continue; }
            i++;
            if (i >= n) continue;
            unsigned e = s[i++];
            switch (e) {
            case 'b': jsb_c(&b, 8); break;
            case 't': jsb_c(&b, 9); break;
            case 'n': jsb_c(&b, 10); break;
            case 'v': jsb_c(&b, 11); break;
            case 'f': jsb_c(&b, 12); break;
            case 'r': jsb_c(&b, 13); break;
            case 'x':
                if (i + 1 < n && hexv(s[i]) >= 0 && hexv(s[i + 1]) >= 0) { jsb_c(&b, (unsigned)(hexv(s[i]) * 16 + hexv(s[i + 1]))); i += 2; }
                else jsb_c(&b, 'x');
                break;
            case 'u':
                if (i + 3 < n && hexv(s[i]) >= 0 && hexv(s[i + 1]) >= 0 && hexv(s[i + 2]) >= 0 && hexv(s[i + 3]) >= 0) {
                    jsb_c(&b, (unsigned)((hexv(s[i]) << 12) | (hexv(s[i + 1]) << 8) | (hexv(s[i + 2]) << 4) | hexv(s[i + 3]))); i += 4;
                } else jsb_c(&b, 'u');
                break;
            case 13: if (i < n && s[i] == 10) i++; P->line++; P->lstart = i; break;
            case 10: case 0x2028: case 0x2029: P->line++; P->lstart = i; break;
            default:
                if (e >= '0' && e <= '7') {
                    unsigned v = e - '0';
                    if (i < n && s[i] >= '0' && s[i] <= '7') { v = v * 8 + (s[i++] - '0'); if (e <= '3' && i < n && s[i] >= '0' && s[i] <= '7') v = v * 8 + (s[i++] - '0'); }
                    jsb_c(&b, v);
                } else jsb_c(&b, e);
            }
        }
        t->t = TK_STR; t->str = js_sperm(P->J, b.p, b.n);
        free(b.p);
    } else {
        int found = 0;
        for (int k = 0; js_puncs[k]; k++) {
            const char *p = js_puncs[k]; int L = (int)strlen(p), j = 0;
            while (j < L && i + j < n && s[i + j] == (unsigned char)p[j]) j++;
            if (j == L) { strcpy(t->op, p); i += L; found = 1; break; }
        }
        if (!found) jperr(P, 1014, "Invalid character", P->line, i - P->lstart);
        t->t = TK_OP;
    }
    t->end = i;
    P->i = i;
}
static void lex_regex(jparse *P)                 /* at / or /=: a regular expression literal */
{
    const vb_wchar *s = P->s; int n = P->n, i = P->t.pos + 1, cls = 0;
    for (;;) {
        if (i >= n || is_lt(s[i])) jperr(P, 1012, "Expected '/'", P->t.line, P->t.col);
        unsigned c = s[i];
        if (c == '\\') { i += 2; continue; }
        if (c == '[') cls = 1;
        else if (c == ']') cls = 0;
        else if (c == '/' && !cls) break;
        i++;
    }
    jtok *t = &P->t;
    t->t = TK_RE; t->str = js_sperm(P->J, s + t->pos + 1, i - t->pos - 1);
    i++;
    int b = i;
    while (i < n && id_part(s[i])) i++;
    t->flags = js_sperm(P->J, s + b, i - b);
    for (int k = b; k < i; k++) if (s[k] != 'g' && s[k] != 'i' && s[k] != 'm') jperr(P, 1002, "Syntax error", t->line, t->col);
    t->end = i; P->i = i;
}

static int jisop(jparse *P, const char *o) { return P->t.t == TK_OP && !strcmp(P->t.op, o); }
static int jiskw(jparse *P, const char *k) { return P->t.t == TK_ID && js_sa(P->t.str, k); }
static void js_next(jparse *P) { lex_next(P); }
static void jexpect(jparse *P, const char *o, int num, const char *msg) { if (!jisop(P, o)) jperr_t(P, num, msg); js_next(P); }
static void jsemi(jparse *P)
{
    if (jisop(P, ";")) { js_next(P); return; }
    if (jisop(P, "}") || P->t.t == TK_EOF || P->t.nl) return;
    jperr_t(P, 1004, "Expected ';'");
}
static int js_reserved(jstr *s)
{
    static const char *const kw[] = { "break", "case", "catch", "continue", "default", "delete", "do", "else", "finally",
        "for", "function", "if", "in", "instanceof", "new", "return", "switch", "this", "throw", "try", "typeof", "var",
        "void", "while", "with", "null", "true", "false", 0 };
    for (int i = 0; kw[i]; i++) if (js_sa(s, kw[i])) return 1;
    return 0;
}
static jnode *jmk(jparse *P, int k)
{
    jnode *n = (jnode *)aalloc(&P->J->code, sizeof(jnode));
    n->k = k; n->line = P->t.line; n->col = P->t.col;
    return n;
}
typedef struct plist { void **v; int n, cap; } plist;
static void pl_push(jparse *P, plist *l, void *x)
{
    if (l->n == l->cap) {
        int nc = l->cap ? l->cap * 2 : 4;
        void **nv = (void **)aalloc(&P->J->code, sizeof(void *) * (size_t)nc);
        if (l->n) memcpy(nv, l->v, sizeof(void *) * (size_t)l->n);
        l->v = nv; l->cap = nc;
    }
    l->v[l->n++] = x;
}
static void fn_addvar(jparse *P, jstr *name)
{
    jfn *f = P->fn;
    for (int i = 0; i < f->nv; i++) if (js_seq(f->vars[i], name)) return;
    plist l = { (void **)f->vars, f->nv, f->capv };
    pl_push(P, &l, name);
    f->vars = (jstr **)l.v; f->nv = l.n; f->capv = l.cap;
}
static void fn_addfunc(jparse *P, jnode *fnode)
{
    jfn *f = P->fn;
    plist l = { (void **)f->funcs, f->nf, f->capf };
    pl_push(P, &l, fnode);
    f->funcs = (jnode **)l.v; f->nf = l.n; f->capf = l.cap;
}
static int peek_colon(jparse *P)
{
    int i = P->i, line = P->line, ls = P->lstart; jtok t = P->t;
    lex_next(P);
    int r = jisop(P, ":");
    P->i = i; P->line = line; P->lstart = ls; P->t = t;
    return r;
}

static jnode *jp_stmt(jparse *P);
static jnode *jp_expr(jparse *P, int noin);
static jnode *jp_assign(jparse *P, int noin);
static jnode *jp_unary(jparse *P);
static jnode *jp_function(jparse *P, int decl)
{
    int start = P->t.pos, line = P->t.line;
    jnode *n = jmk(P, JN_FUNC);
    js_next(P);
    jfn *f = (jfn *)aalloc(&P->J->code, sizeof(jfn));
    f->line = line;
    if (P->t.t == TK_ID && !js_reserved(P->t.str)) { f->name = P->t.str; js_next(P); }
    else if (decl) jperr_t(P, 1010, "Expected identifier");
    if (!decl && f->name) fn_addfunc(P, n);      /* (JScript: a named function expression also declares the name) */
    jexpect(P, "(", 1005, "Expected '('");
    plist ps = { 0 };
    if (!jisop(P, ")")) for (;;) {
        if (P->t.t != TK_ID || js_reserved(P->t.str)) jperr_t(P, 1010, "Expected identifier");
        pl_push(P, &ps, P->t.str);
        js_next(P);
        if (jisop(P, ",")) { js_next(P); continue; }
        break;
    }
    jexpect(P, ")", 1006, "Expected ')'");
    if (!jisop(P, "{")) jperr_t(P, 1008, "Expected '{'");
    js_next(P);
    jfn *sfn = P->fn; int sl = P->loops, ss = P->switches, si = P->infunc, snl = P->nlabels;
    P->fn = f; P->loops = P->switches = 0; P->infunc = 1; P->nlabels = 0;
    plist body = { 0 };
    while (!jisop(P, "}")) {
        if (P->t.t == TK_EOF) jperr_t(P, 1009, "Expected '}'");
        pl_push(P, &body, jp_stmt(P));
    }
    f->params = (jstr **)ps.v; f->np = ps.n;
    f->body = (jnode **)body.v; f->nb = body.n;
    f->src = js_sperm(P->J, P->s + start, P->t.pos + 1 - start);
    P->fn = sfn; P->loops = sl; P->switches = ss; P->infunc = si; P->nlabels = snl;
    js_next(P);
    n->fn = f; f->expr = !decl;
    return n;
}
static void jp_args(jparse *P, jnode *call)
{
    js_next(P);
    plist l = { 0 };
    if (!jisop(P, ")")) for (;;) {
        pl_push(P, &l, jp_assign(P, 0));
        if (jisop(P, ",")) { js_next(P); continue; }
        break;
    }
    jexpect(P, ")", 1006, "Expected ')'");
    call->list = (jnode **)l.v; call->n = l.n;
}
static jnode *jp_primary(jparse *P)
{
    jtok *t = &P->t;
    jnode *n;
    switch (t->t) {
    case TK_NUM: n = jmk(P, JN_NUM); n->num = t->num; js_next(P); return n;
    case TK_STR: n = jmk(P, JN_STR); n->s = t->str; js_next(P); return n;
    case TK_ID:
        if (jiskw(P, "function")) return jp_function(P, 0);
        if (jiskw(P, "this")) { n = jmk(P, JN_THIS); js_next(P); return n; }
        if (jiskw(P, "null")) { n = jmk(P, JN_NULL); js_next(P); return n; }
        if (jiskw(P, "true")) { n = jmk(P, JN_TRUE); js_next(P); return n; }
        if (jiskw(P, "false")) { n = jmk(P, JN_FALSE); js_next(P); return n; }
        if (js_reserved(t->str)) break;
        n = jmk(P, JN_ID); n->s = t->str;
        if (js_sa(t->str, "arguments")) P->fn->uses_args = 1;
        js_next(P);
        return n;
    case TK_OP:
        if (jisop(P, "(")) {
            int start = P->t.pos;
            js_next(P);
            n = jp_expr(P, 0);
            if (n->k == JN_FUNC && jisop(P, ")")) n->fn->src = js_sperm(P->J, P->s + start, P->t.pos + 1 - start);   /* (JScript) */
            jexpect(P, ")", 1006, "Expected ')'");
            return n;
        }
        if (jisop(P, "[")) {
            n = jmk(P, JN_ARRAY); js_next(P);
            plist l = { 0 };                     /* (JScript: [1,] and [,,] have 2 and 3 elements) */
            if (!jisop(P, "]")) for (;;) {
                if (P->t.t == TK_EOF) jperr_t(P, 1007, "Expected ']'");
                pl_push(P, &l, jisop(P, ",") ? 0 : jp_assign(P, 0));
                if (jisop(P, ",")) { js_next(P); if (jisop(P, "]")) { pl_push(P, &l, 0); break; } continue; }
                if (jisop(P, "]")) break;
                jperr_t(P, 1007, "Expected ']'");
            }
            js_next(P);
            n->list = (jnode **)l.v; n->n = l.n;
            return n;
        }
        if (jisop(P, "{")) {
            n = jmk(P, JN_OBJECT); js_next(P);
            plist l = { 0 };
            while (!jisop(P, "}")) {
                jnode *p = jmk(P, JN_PROP);
                if (P->t.t == TK_ID || P->t.t == TK_STR) p->s = P->t.str;
                else if (P->t.t == TK_NUM) { char b[64]; js_numtext(P->t.num, b); vb_wchar w[64]; int k = 0; for (; b[k]; k++) w[k] = (unsigned char)b[k]; p->s = js_sperm(P->J, w, k); }
                else jperr_t(P, 1028, "Expected identifier, string or number");
                js_next(P);
                jexpect(P, ":", 1003, "Expected ':'");
                p->a = jp_assign(P, 0);
                pl_push(P, &l, p);
                if (jisop(P, ",")) { js_next(P); continue; }
                if (!jisop(P, "}")) jperr_t(P, 1009, "Expected '}'");
            }
            js_next(P);
            n->list = (jnode **)l.v; n->n = l.n;
            return n;
        }
        if (jisop(P, "/") || jisop(P, "/=")) {
            n = jmk(P, JN_RE);
            lex_regex(P);
            n->s = t->str; n->flags = t->flags;
            js_next(P);
            return n;
        }
        break;
    default: break;
    }
    jperr_t(P, 1002, "Syntax error");
    return 0;
}
static jnode *jp_member(jparse *P, int allow_call)
{
    jnode *a;
    if (jiskw(P, "new")) {
        jnode *n = jmk(P, JN_NEW);
        js_next(P);
        n->a = jp_member(P, 0);
        if (jisop(P, "(")) jp_args(P, n);
        a = n;
    } else a = jp_primary(P);
    for (;;) {
        if (jisop(P, ".")) {
            jnode *n = jmk(P, JN_MEMBER);
            js_next(P);
            if (P->t.t != TK_ID) jperr_t(P, 1010, "Expected identifier");
            n->a = a; n->s = P->t.str;
            js_next(P);
            a = n;
        } else if (jisop(P, "[")) {
            jnode *n = jmk(P, JN_INDEX);
            js_next(P);
            n->a = a; n->b = jp_expr(P, 0);
            jexpect(P, "]", 1007, "Expected ']'");
            a = n;
        } else if (allow_call && jisop(P, "(")) {
            jnode *n = jmk(P, JN_CALL);
            n->a = a;
            jp_args(P, n);
            a = n;
        } else return a;
    }
}
static jnode *jp_postfix(jparse *P)
{
    jnode *a = jp_member(P, 1);
    if (!P->t.nl && (jisop(P, "++") || jisop(P, "--"))) {
        jnode *n = jmk(P, jisop(P, "++") ? JN_POSTINC : JN_POSTDEC);
        n->a = a;
        js_next(P);
        return n;
    }
    return a;
}
static jnode *jp_unary(jparse *P)
{
    int k = 0, op = 0;
    if (P->t.t == TK_OP) {
        if (jisop(P, "!")) { k = JN_UNARY; op = JOP_NOT; }
        else if (jisop(P, "~")) { k = JN_UNARY; op = JOP_BNOT; }
        else if (jisop(P, "+")) { k = JN_UNARY; op = JOP_POS; }
        else if (jisop(P, "-")) { k = JN_UNARY; op = JOP_NEG; }
        else if (jisop(P, "++")) k = JN_PREINC;
        else if (jisop(P, "--")) k = JN_PREDEC;
    } else if (P->t.t == TK_ID) {
        if (jiskw(P, "delete")) { k = JN_UNARY; op = JOP_DELETE; }
        else if (jiskw(P, "void")) { k = JN_UNARY; op = JOP_VOID; }
        else if (jiskw(P, "typeof")) { k = JN_UNARY; op = JOP_TYPEOF; }
    }
    if (!k) return jp_postfix(P);
    jnode *n = jmk(P, k);
    n->op = op;
    js_next(P);
    n->a = jp_unary(P);
    return n;
}
static int binprec(jparse *P, int noin, int *op)
{
    if (P->t.t == TK_OP) {
        static const struct { const char *o; int p, op; } t[] = {
            { "||", 1, 0 }, { "&&", 2, 0 }, { "|", 3, JOP_BOR }, { "^", 4, JOP_BXOR }, { "&", 5, JOP_BAND },
            { "==", 6, JOP_EQ }, { "!=", 6, JOP_NE }, { "===", 6, JOP_SEQ }, { "!==", 6, JOP_SNE },
            { "<", 7, JOP_LT }, { ">", 7, JOP_GT }, { "<=", 7, JOP_LE }, { ">=", 7, JOP_GE },
            { "<<", 8, JOP_SHL }, { ">>", 8, JOP_SHR }, { ">>>", 8, JOP_USHR }, { "+", 9, JOP_ADD }, { "-", 9, JOP_SUB },
            { "*", 10, JOP_MUL }, { "/", 10, JOP_DIV }, { "%", 10, JOP_MOD }, { 0, 0, 0 } };
        for (int i = 0; t[i].o; i++) if (!strcmp(P->t.op, t[i].o)) { *op = t[i].op; return t[i].p; }
        return 0;
    }
    if (jiskw(P, "instanceof")) { *op = JOP_INSTANCEOF; return 7; }
    if (!noin && jiskw(P, "in")) { *op = JOP_IN; return 7; }
    return 0;
}
static jnode *jp_binary(jparse *P, int minprec, int noin)
{
    jnode *a = jp_unary(P);
    for (;;) {
        int op = 0, pr = binprec(P, noin, &op);
        if (!pr || pr < minprec) return a;
        jnode *n = jmk(P, pr == 1 ? JN_OR : pr == 2 ? JN_AND : JN_BIN);
        n->op = op;
        js_next(P);
        n->a = a;
        n->b = jp_binary(P, pr + 1, noin);
        a = n;
    }
}
static jnode *jp_cond(jparse *P, int noin)
{
    jnode *c = jp_binary(P, 1, noin);
    if (!jisop(P, "?")) return c;
    jnode *n = jmk(P, JN_COND);
    js_next(P);
    n->a = c;
    n->b = jp_assign(P, 0);
    jexpect(P, ":", 1003, "Expected ':'");
    n->c = jp_assign(P, noin);
    return n;
}
static jnode *jp_assign(jparse *P, int noin)
{
    jnode *a = jp_cond(P, noin);
    if (P->t.t != TK_OP) return a;
    static const struct { const char *o; int op; } t[] = { { "=", JOP_NONE }, { "+=", JOP_ADD }, { "-=", JOP_SUB },
        { "*=", JOP_MUL }, { "/=", JOP_DIV }, { "%=", JOP_MOD }, { "<<=", JOP_SHL }, { ">>=", JOP_SHR }, { ">>>=", JOP_USHR },
        { "&=", JOP_BAND }, { "^=", JOP_BXOR }, { "|=", JOP_BOR }, { 0, 0 } };
    for (int i = 0; t[i].o; i++) if (!strcmp(P->t.op, t[i].o)) {
        jnode *n = jmk(P, JN_ASSIGN);
        n->op = t[i].op;
        js_next(P);
        n->a = a;
        n->b = jp_assign(P, noin);
        return n;
    }
    return a;
}
static jnode *jp_expr(jparse *P, int noin)
{
    jnode *a = jp_assign(P, noin);
    while (jisop(P, ",")) {
        jnode *c = jmk(P, JN_COMMA);
        js_next(P);
        c->a = a;
        c->b = jp_assign(P, noin);
        a = c;
    }
    return a;
}
static void jp_vardecls(jparse *P, jnode *v, int noin)
{
    plist l = { 0 };
    for (;;) {
        if (P->t.t != TK_ID || js_reserved(P->t.str)) jperr_t(P, 1010, "Expected identifier");
        jnode *d = jmk(P, JN_VARDECL);
        d->s = P->t.str;
        fn_addvar(P, d->s);
        js_next(P);
        if (jisop(P, "=")) { js_next(P); d->a = jp_assign(P, noin); }
        pl_push(P, &l, d);
        if (!jisop(P, ",")) break;
        js_next(P);
    }
    v->list = (jnode **)l.v; v->n = l.n;
}
static int is_loop(jnode *s) { return s->k == JS_DO || s->k == JS_WHILE || s->k == JS_FOR || s->k == JS_FORIN; }
static jnode *jp_stmt(jparse *P)
{
    jtok *t = &P->t;
    jnode *n;
    if (jisop(P, "{")) {
        n = jmk(P, JS_BLOCK);
        js_next(P);
        plist l = { 0 };
        while (!jisop(P, "}")) {
            if (t->t == TK_EOF) jperr_t(P, 1009, "Expected '}'");
            pl_push(P, &l, jp_stmt(P));
        }
        js_next(P);
        n->list = (jnode **)l.v; n->n = l.n;
        return n;
    }
    if (jisop(P, ";")) { n = jmk(P, JS_EMPTY); js_next(P); return n; }
    if (t->t == TK_ID) {
        if (jiskw(P, "var")) { n = jmk(P, JS_VAR); js_next(P); jp_vardecls(P, n, 0); jsemi(P); return n; }
        if (jiskw(P, "if")) {
            n = jmk(P, JS_IF); js_next(P);
            jexpect(P, "(", 1005, "Expected '('");
            n->a = jp_expr(P, 0);
            jexpect(P, ")", 1006, "Expected ')'");
            n->b = jp_stmt(P);
            if (jiskw(P, "else")) { js_next(P); n->c = jp_stmt(P); }
            return n;
        }
        if (jiskw(P, "while")) {
            n = jmk(P, JS_WHILE); js_next(P);
            jexpect(P, "(", 1005, "Expected '('");
            n->a = jp_expr(P, 0);
            jexpect(P, ")", 1006, "Expected ')'");
            P->loops++; n->b = jp_stmt(P); P->loops--;
            return n;
        }
        if (jiskw(P, "do")) {
            n = jmk(P, JS_DO); js_next(P);
            P->loops++; n->a = jp_stmt(P); P->loops--;
            if (!jiskw(P, "while")) jperr_t(P, 1024, "Expected 'while'");
            js_next(P);
            jexpect(P, "(", 1005, "Expected '('");
            n->b = jp_expr(P, 0);
            jexpect(P, ")", 1006, "Expected ')'");
            if (jisop(P, ";")) js_next(P);
            return n;
        }
        if (jiskw(P, "for")) {
            n = jmk(P, JS_FOR); js_next(P);
            jexpect(P, "(", 1005, "Expected '('");
            jnode *init = 0;
            if (jiskw(P, "var")) {
                jnode *v = jmk(P, JS_VAR);
                js_next(P);
                jp_vardecls(P, v, 1);
                if (v->n == 1 && jiskw(P, "in")) { n->k = JS_FORIN; n->a = v->list[0]; }
                else init = v;
            } else if (!jisop(P, ";")) {
                jnode *e = jp_expr(P, 1);
                if (jiskw(P, "in")) {
                    if (e->k != JN_ID && e->k != JN_MEMBER && e->k != JN_INDEX && e->k != JN_CALL) jperr_t(P, 1002, "Syntax error");
                    n->k = JS_FORIN; n->a = e;
                } else init = e;
            }
            if (n->k == JS_FORIN) {
                js_next(P);
                n->b = jp_expr(P, 0);
                jexpect(P, ")", 1006, "Expected ')'");
                P->loops++; n->c = jp_stmt(P); P->loops--;
                return n;
            }
            n->a = init;
            jexpect(P, ";", 1004, "Expected ';'");
            if (!jisop(P, ";")) n->b = jp_expr(P, 0);
            jexpect(P, ";", 1004, "Expected ';'");
            if (!jisop(P, ")")) n->c = jp_expr(P, 0);
            jexpect(P, ")", 1006, "Expected ')'");
            P->loops++; n->d = jp_stmt(P); P->loops--;
            return n;
        }
        if (jiskw(P, "continue") || jiskw(P, "break")) {
            int brk = jiskw(P, "break");
            n = jmk(P, brk ? JS_BREAK : JS_CONT); js_next(P);
            if (t->t == TK_ID && !t->nl && !js_reserved(t->str)) {
                int ok = 0;
                for (int i = 0; i < P->nlabels; i++) if (js_seq(P->labels[i], t->str)) ok = 1;
                if (!ok) jperr_t(P, 1026, "Label not found");
                n->s = t->str; js_next(P);
            } else if (brk ? !P->loops && !P->switches : !P->loops)
                jperr(P, brk ? 1019 : 1020, brk ? "Can't have 'break' outside of loop" : "Can't have 'continue' outside of loop", n->line, n->col);
            jsemi(P);
            return n;
        }
        if (jiskw(P, "return")) {
            if (!P->infunc) jperr_t(P, 1018, "'return' statement outside of function");
            n = jmk(P, JS_RET); js_next(P);
            if (!jisop(P, ";") && !jisop(P, "}") && t->t != TK_EOF && !t->nl) n->a = jp_expr(P, 0);
            jsemi(P);
            return n;
        }
        if (jiskw(P, "with")) {
            n = jmk(P, JS_WITH); js_next(P);
            jexpect(P, "(", 1005, "Expected '('");
            n->a = jp_expr(P, 0);
            jexpect(P, ")", 1006, "Expected ')'");
            n->b = jp_stmt(P);
            return n;
        }
        if (jiskw(P, "switch")) {
            n = jmk(P, JS_SWITCH); js_next(P);
            jexpect(P, "(", 1005, "Expected '('");
            n->a = jp_expr(P, 0);
            jexpect(P, ")", 1006, "Expected ')'");
            jexpect(P, "{", 1008, "Expected '{'");
            plist cases = { 0 }; int hasdef = 0;
            P->switches++;
            while (!jisop(P, "}")) {
                jnode *c = jmk(P, JS_CASE);
                if (jiskw(P, "case")) { js_next(P); c->a = jp_expr(P, 0); }
                else if (jiskw(P, "default")) { if (hasdef) jperr_t(P, 1027, "'default' can only appear once in a 'switch' statement"); hasdef = 1; c->op = 1; js_next(P); }
                else jperr_t(P, 1009, "Expected '}'");
                jexpect(P, ":", 1003, "Expected ':'");
                plist body = { 0 };
                while (!jiskw(P, "case") && !jiskw(P, "default") && !jisop(P, "}")) {
                    if (t->t == TK_EOF) jperr_t(P, 1009, "Expected '}'");
                    pl_push(P, &body, jp_stmt(P));
                }
                c->list = (jnode **)body.v; c->n = body.n;
                pl_push(P, &cases, c);
            }
            js_next(P);
            P->switches--;
            n->list = (jnode **)cases.v; n->n = cases.n;
            return n;
        }
        if (jiskw(P, "throw")) {
            n = jmk(P, JS_THROW); js_next(P);
            if (t->nl || jisop(P, ";") || jisop(P, "}") || t->t == TK_EOF) jperr_t(P, 1035, "Throw must be followed by an expression on the same source line");
            n->a = jp_expr(P, 0);
            jsemi(P);
            return n;
        }
        if (jiskw(P, "try")) {
            n = jmk(P, JS_TRY); js_next(P);
            if (!jisop(P, "{")) jperr_t(P, 1008, "Expected '{'");
            n->a = jp_stmt(P);
            if (jiskw(P, "catch")) {
                js_next(P);
                jexpect(P, "(", 1005, "Expected '('");
                if (t->t != TK_ID || js_reserved(t->str)) jperr_t(P, 1010, "Expected identifier");
                n->s = t->str; js_next(P);
                jexpect(P, ")", 1006, "Expected ')'");
                if (!jisop(P, "{")) jperr_t(P, 1008, "Expected '{'");
                n->b = jp_stmt(P);
            }
            if (jiskw(P, "finally")) {
                js_next(P);
                if (!jisop(P, "{")) jperr_t(P, 1008, "Expected '{'");
                n->c = jp_stmt(P);
            }
            if (!n->b && !n->c) jperr_t(P, 1033, "Expected 'catch'");
            return n;
        }
        if (jiskw(P, "function")) {
            jnode *f = jp_function(P, 1);
            fn_addfunc(P, f);
            n = jmk(P, JS_FUNC); n->a = f;
            return n;
        }
        if (!js_reserved(t->str) && peek_colon(P)) {
            n = jmk(P, JS_LABEL);
            n->s = t->str;
            for (int i = 0; i < P->nlabels; i++) if (js_seq(P->labels[i], n->s)) jperr_t(P, 1025, "Label redefined");
            js_next(P); js_next(P);
            if (P->nlabels == P->caplabels) { P->caplabels = P->caplabels ? P->caplabels * 2 : 8; P->labels = (jstr **)realloc(P->labels, sizeof(jstr *) * (size_t)P->caplabels); }
            P->labels[P->nlabels++] = n->s;
            n->a = jp_stmt(P);
            P->nlabels--;
            jnode *in = n->a;
            while (in->k == JS_LABEL) in = in->a;
            if (is_loop(in)) {
                plist l = { (void **)in->labels, in->nlabels, in->nlabels };
                pl_push(P, &l, n->s);
                in->labels = (jstr **)l.v; in->nlabels = l.n;
            }
            return n;
        }
    }
    n = jmk(P, JS_EXPR);
    n->a = jp_expr(P, 0);
    jsemi(P);
    return n;
}
/* the program in src: its function, or 0 with the error in ce; the code goes to J->code */
static jfn *js_compile(jctx *J, const vb_wchar *src, int n, jcerr *ce, int asfunc)
{
    jparse *P = (jparse *)calloc(1, sizeof(jparse));
    P->J = J; P->s = src; P->n = n; P->line = 1;
    arena *saved = J->code; J->code = 0;
    jfn *volatile top = 0;
    if (setjmp(P->jb)) {
        ce->num = P->enum_; ce->msg = P->emsg; ce->line = P->eline; ce->col = P->ecol;
        afree(J->code); J->code = saved;
        free(P->labels); free(P);
        return 0;
    }
    top = (jfn *)aalloc(&J->code, sizeof(jfn));
    top->line = 1;
    P->fn = top; P->infunc = asfunc;
    lex_next(P);
    plist body = { 0 };
    while (P->t.t != TK_EOF) pl_push(P, &body, jp_stmt(P));
    top->body = (jnode **)body.v; top->nb = body.n;
    free(P->labels); free(P);
    if (J->code) { arena *last = J->code; while (last->next) last = last->next; last->next = saved; }
    else J->code = saved;
    return top;
}

/* ---------------------------------------------------------------- errors */
enum { JE_ERROR, JE_EVAL, JE_RANGE, JE_REF, JE_SYNTAX, JE_TYPE, JE_URI };
static const char *const js_errnames[] = { "Error", "EvalError", "RangeError", "ReferenceError", "SyntaxError", "TypeError", "URIError" };
static jobj *js_mkerr(jctx *J, int kind, double number, jstr *desc)
{
    jobj *o = js_onew(J, JC_ERROR, J->pErrs[kind]);
    js_defa(J, o, "number", jnum(number), PF_DONTENUM);
    js_defa(J, o, "description", jstrv(desc), PF_DONTENUM);
    js_defa(J, o, "message", jstrv(desc), PF_DONTENUM);
    return o;
}
static void js_throw(jctx *J, jv v) { J->thr = 1; J->exc = v; J->eline = J->line; J->ecol = J->col; }
static double js_hr(int num) { return (double)(int32_t)(0x800A0000u | (unsigned)num); }
static void js_err(jctx *J, int kind, int num, const char *fmt, ...)
{
    if (J->thr) return;
    char buf[1200];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    js_throw(J, jobjv(js_mkerr(J, kind, js_hr(num), js_sutf8(J, buf))));
}
static void js_tick(jctx *J)                     /* the Timeout of the Script Control */
{
    if (timed_out(J->e) && !J->thr) { J->thr = 1; J->exc = jundef(); }
}

/* ---------------------------------------------------------------- the objects of the program */
static void jsw_clear(vbobj ob);
static vbvar jsw_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static const vb_class cls_jsw = { "JScriptTypeInfo", sizeof(jsw), 0, 0, jsw_clear, 0, 0, 0, 0, 0, 0, jsw_member };
static vbobj js_wrap(jctx *J, jobj *o)
{
    jsw *w = (jsw *)vb_onew(&cls_jsw);
    w->J = J; w->o = o;
    js_pin(J, o);
    if (J->nwraps == J->capwraps) { J->capwraps = J->capwraps ? J->capwraps * 2 : 16; J->wraps = (jsw **)realloc(J->wraps, sizeof(jsw *) * (size_t)J->capwraps); }
    J->wraps[J->nwraps++] = w;
    return &w->h;
}
static void jsw_clear(vbobj ob)
{
    jsw *w = (jsw *)ob;
    jctx *J = w->J;
    if (!J) return;
    js_unpin(J, w->o);
    for (int i = 0; i < J->nwraps; i++) if (J->wraps[i] == w) { J->wraps[i] = J->wraps[--J->nwraps]; break; }
    w->J = 0;
}
static jobj *js_hostobj(jctx *J, vbobj o)
{
    jobj *h = js_onew(J, JC_HOST, 0);
    h->host = o;
    vb_oaddref(o);
    return h;
}
static jv js_fromvar(jctx *J, vbvar v)
{
    if (v.vt & VT_ARRAY) { jobj *o = js_onew(J, JC_VARIANT, 0); vb_vset(&o->var, v); return jobjv(o); }
    switch (v.vt) {
    case VT_EMPTY: case VT_ERROR: return jundef();
    case VT_NULL: return jnull();
    case VT_BOOL: return jbool(v.u.i != 0);
    case VT_BSTR: return jstrv(js_fromvbs(J, v.u.s));
    case VT_DISPATCH: {
        if (!v.u.o) return jnull();
        vbobj id = vb_oid(v.u.o);
        if (id && id->cls == &cls_jsw && ((jsw *)id)->J == J) return jobjv(((jsw *)id)->o);
        return jobjv(js_hostobj(J, v.u.o));
    }
    case VT_DATE: { jobj *o = js_onew(J, JC_VARIANT, 0); vb_vset(&o->var, v); return jobjv(o); }
    default: return jnum(vb_v2d(v));
    }
}
static vbvar js_tovar(jctx *J, jv v)             /* a temporary of the runtime */
{
    switch (v.t) {
    case JT_NULL: return vb_v_null();
    case JT_BOOL: return vb_v_bool(v.u.b ? -1 : 0);
    case JT_NUM: {
        double d = v.u.n;
        if (d == floor(d) && d >= -2147483648.0 && d <= 2147483647.0 && !(d == 0 && signbit(d))) return vb_v_l((vb_i32)d);
        return vb_v_d(d);
    }
    case JT_STR: return vb_v_s(js_tovbs(v.u.s));
    case JT_OBJ: {
        jobj *o = v.u.o;
        if (o->cls == JC_HOST) return vb_v_obj(o->host);
        if (o->cls == JC_VARIANT) return vb_vtmp(o->var);
        return vb_v_obj(js_wrap(J, o));
    }
    default: return vb_v_empty();
    }
}
static void js_hosterr(jctx *J)                  /* the error of an object of the program: an exception */
{
    vb_err_take(0);
    vb_i32 n = vb_err_number();
    vb_i32 m = vb_mark();
    char *src = strdup(vb_stoutf8(vb_err_source())), *desc = strdup(vb_stoutf8(vb_err_description()));
    vb_release(m);
    vb_err_clear();
    double num = n > 0 && n <= 0xFFFF ? js_hr(n) : (double)n;
    jobj *o = js_mkerr(J, JE_ERROR, num, js_sutf8(J, desc));
    o->esrc = src;
    free(desc);
    J->thr = 0;
    js_throw(J, jobjv(o));
}
static char *js_lowname(jstr *k)
{
    char *u = js_sutf(k);
    for (char *p = u; *p; p++) *p = (char)tolower((unsigned char)*p);
    return u;
}
/* a member of an object of the program; with try: 1 when it has it (else 0, no error) */
static int js_hostdo(jctx *J, vbobj o, const char *low, int kind, int argc, jv *argv, jv *out, int try_)
{
    vb_i32 m = vb_mark();
    vbvar *va = (vbvar *)calloc((size_t)argc + 1, sizeof(vbvar));
    for (int i = 0; i < argc; i++) va[i] = js_tovar(J, argv[i]);
    J->e->inhost++;
    vbvar r = vb_late_o(o, low, kind, argc, va);
    J->e->inhost--;
    int has = 1;
    *out = jundef();
    if (vb_errpend) {
        if (try_ && vb_err_number_pending() == 438) { vb_err_clear_pending(); has = 0; }
        else js_hosterr(J);
    } else *out = js_fromvar(J, r);
    vb_release(m);
    free(va);
    return has;
}
static jv js_hostget(jctx *J, jobj *o, jstr *k)
{
    char *low = js_lowname(k);
    jv r; js_hostdo(J, o->host, low, VBM_GET, 0, 0, &r, 0);
    free(low);
    return r;
}
static void js_hostput(jctx *J, jobj *o, jstr *k, jv v)
{
    char *low = js_lowname(k);
    jv r; js_hostdo(J, o->host, low, v.t == JT_OBJ && v.u.o->cls != JC_VARIANT ? VBM_SET : VBM_LET, 1, &v, &r, 0);
    free(low);
}

/* ---------------------------------------------------------------- conversions */
static jv js_call(jctx *J, jv f, jv th, int argc, jv *argv);
static jv js_getobj(jctx *J, jobj *o, jstr *k);
static int js_restatic(jctx *J, jstr *k, jv *out);
static int js_iscallable(jv v) { return v.t == JT_OBJ && (v.u.o->cls == JC_FUNC || v.u.o->cls == JC_NATIVE || v.u.o->cls == JC_HOST); }
static double js_varnum(jctx *J, jobj *o);
static jstr *js_vartext(jctx *J, jobj *o);
static jv js_toprim(jctx *J, jv v, int hint)      /* hint: 0 none, 1 Number, 2 String */
{
    if (v.t == JT_HOLE) return jundef();
    if (v.t != JT_OBJ) return v;
    jobj *o = v.u.o;
    if (o->cls == JC_HOST) {
        vb_i32 m = vb_mark();
        vbvar r = vb_late_o(o->host, "", VBM_GET, 0, 0);
        jv res;
        if (vb_errpend) { vb_err_clear_pending(); res = jstrv(js_sascii(J, "[object]")); }
        else if (r.vt == VT_DISPATCH || (r.vt & VT_ARRAY)) res = jstrv(js_sascii(J, "[object]"));
        else res = js_fromvar(J, r);
        vb_release(m);
        if (res.t == JT_OBJ) res = jstrv(js_vartext(J, res.u.o));
        return res;
    }
    if (o->cls == JC_VARIANT) {
        if (o->var.vt == VT_DATE) return hint == 1 ? jnum(js_varnum(J, o)) : jstrv(js_vartext(J, o));
        return jstrv(js_sascii(J, "unknown"));
    }
    if (hint == 0) hint = o->cls == JC_DATE ? 2 : 1;
    const char *order[2] = { hint == 2 ? "toString" : "valueOf", hint == 2 ? "valueOf" : "toString" };
    for (int i = 0; i < 2; i++) {
        jv f = js_getobj(J, o, js_sascii(J, order[i]));
        if (J->thr) return jundef();
        if (js_iscallable(f)) {
            jv r = js_call(J, f, v, 0, 0);
            if (J->thr) return jundef();
            if (r.t != JT_OBJ) return r;
        }
    }
    js_err(J, JE_TYPE, 5007, "Object expected");
    return jundef();
}
static double js_tonum(jctx *J, jv v)
{
    switch (v.t) {
    case JT_NULL: return 0;
    case JT_BOOL: return v.u.b;
    case JT_NUM: return v.u.n;
    case JT_STR: return js_str2num(v.u.s);
    case JT_OBJ: { jv p = js_toprim(J, v, 1); return J->thr ? NAN : js_tonum(J, p); }
    default: return NAN;
    }
}
static jstr *js_tostr(jctx *J, jv v)
{
    switch (v.t) {
    case JT_NULL: return js_sascii(J, "null");
    case JT_BOOL: return js_sascii(J, v.u.b ? "true" : "false");
    case JT_NUM: return js_numstr(J, v.u.n);
    case JT_STR: return v.u.s;
    case JT_OBJ: { jv p = js_toprim(J, v, 2); return J->thr ? js_snew(J, 0, 0) : js_tostr(J, p); }
    default: return js_sascii(J, "undefined");
    }
}
static int js_tobool(jv v)
{
    switch (v.t) {
    case JT_BOOL: return v.u.b;
    case JT_NUM: return !(v.u.n == 0 || isnan(v.u.n));
    case JT_STR: return v.u.s->len > 0;
    case JT_OBJ: return 1;
    default: return 0;
    }
}
static double js_tointeger(jctx *J, jv v)
{
    double d = js_tonum(J, v);
    if (isnan(d)) return 0;
    if (isinf(d) || d == 0) return d;
    return d < 0 ? -floor(-d) : floor(d);
}
static uint32_t js_d2u32(double d)
{
    if (isnan(d) || isinf(d)) return 0;
    d = d < 0 ? -floor(-d) : floor(d);
    d = fmod(d, 4294967296.0);
    if (d < 0) d += 4294967296.0;
    return (uint32_t)d;
}
static uint32_t js_touint32(jctx *J, jv v) { return js_d2u32(js_tonum(J, v)); }
static int32_t js_toint32(jctx *J, jv v) { return (int32_t)js_touint32(J, v); }
static jobj *js_toobj(jctx *J, jv v)
{
    jobj *o;
    switch (v.t) {
    case JT_OBJ: return v.u.o;
    case JT_BOOL: o = js_onew(J, JC_BOOLEAN, J->pBoolean); o->prim = v; return o;
    case JT_NUM: o = js_onew(J, JC_NUMBER, J->pNumber); o->prim = v; return o;
    case JT_STR: o = js_onew(J, JC_STRING, J->pString); o->prim = v; return o;
    default: js_err(J, JE_TYPE, 5007, "Object expected"); return 0;
    }
}
static const char *js_typeof(jv v)
{
    switch (v.t) {
    case JT_NULL: return "object";
    case JT_BOOL: return "boolean";
    case JT_NUM: return "number";
    case JT_STR: return "string";
    case JT_OBJ:
        if (v.u.o->cls == JC_FUNC || v.u.o->cls == JC_NATIVE) return "function";
        if (v.u.o->cls == JC_VARIANT) return v.u.o->var.vt == VT_DATE ? "date" : "unknown";
        return "object";
    default: return "undefined";
    }
}

/* ---------------------------------------------------------------- properties */
static jv js_getobj(jctx *J, jobj *o, jstr *k)
{
    switch (o->cls) {
    case JC_ARRAY: case JC_ARGS: {
        int i = js_arrindex(k);
        if (i >= 0 && i < o->alen && o->a[i].t != JT_HOLE) return o->a[i];
        if (i < 0 && js_sa(k, "length")) return jnum(o->alen);
        break;
    }
    case JC_STRING: {
        jstr *s = o->prim.u.s;
        if (js_sa(k, "length")) return jnum(s->len);
        int i = js_arrindex(k);
        if (i >= 0 && i < s->len) return jstrv(js_snew(J, s->s + i, 1));
        break;
    }
    case JC_HOST: return js_hostget(J, o, k);
    case JC_NATIVE: if (o->ctor == 2) { jv v; if (js_restatic(J, k, &v)) return v; } break;
    default: break;
    }
    for (jobj *q = o; q; q = q->proto) { jprop *p = js_own(q, k); if (p) return p->v; }
    return jundef();
}
static int js_hasprop(jctx *J, jobj *o, jstr *k)
{
    (void)J;
    for (jobj *q = o; q; q = q->proto) {
        if (q->cls == JC_ARRAY || q->cls == JC_ARGS) {
            int i = js_arrindex(k);
            if (i >= 0 && i < q->alen && q->a[i].t != JT_HOLE) return 1;
            if (i < 0 && js_sa(k, "length")) return 1;
        }
        if (q->cls == JC_STRING) {
            int i = js_arrindex(k);
            if (js_sa(k, "length") || (i >= 0 && i < q->prim.u.s->len)) return 1;
        }
        if (js_own(q, k)) return 1;
    }
    return 0;
}
static void js_putobj(jctx *J, jobj *o, jstr *k, jv v)
{
    if (v.t == JT_HOLE) v = jundef();
    switch (o->cls) {
    case JC_ARRAY: {
        int i = js_arrindex(k);
        if (i >= 0) { js_arrset(J, o, i, v); return; }
        if (js_sa(k, "length")) {
            double d = js_tonum(J, v);
            uint32_t u = js_d2u32(d);
            if ((double)u != d || u > 0x7FFFFFFE) { js_err(J, JE_RANGE, 5030, "Array length must be assigned a finite positive number"); return; }
            js_arrlen(J, o, (int)u);
            return;
        }
        break;
    }
    case JC_ARGS: { int i = js_arrindex(k); if (i >= 0 && i < o->alen) { o->a[i] = v; return; } break; }
    case JC_STRING: if (js_sa(k, "length")) return; break;
    case JC_HOST: js_hostput(J, o, k, v); return;
    default: break;
    }
    jprop *p = js_own(o, k);
    if (p) { if (!(p->fl & PF_READONLY)) p->v = v; return; }
    for (jobj *q = o->proto; q; q = q->proto) { jprop *pp = js_own(q, k); if (pp) { if (pp->fl & PF_READONLY) return; break; } }
    js_addprop(J, o, k, v, 0);
}
static int js_delete(jctx *J, jobj *o, jstr *k)
{
    (void)J;
    if (o->cls == JC_ARRAY || o->cls == JC_ARGS) {
        int i = js_arrindex(k);
        if (i >= 0) { if (i < o->alen) o->a[i] = jhole(); return 1; }
        if (js_sa(k, "length")) return 0;
    }
    if (o->cls == JC_HOST) return 0;
    return js_delown(o, k);
}
static void js_exprtext(jnode *n, jsb *b)           /* 'x.y' of "'x.y' is null or not an object" */
{
    switch (n->k) {
    case JN_ID: jsb_s(b, n->s); break;
    case JN_THIS: jsb_a(b, "this"); break;
    case JN_MEMBER: js_exprtext(n->a, b); jsb_c(b, '.'); jsb_s(b, n->s); break;
    case JN_INDEX:
        js_exprtext(n->a, b); jsb_c(b, '[');
        if (n->b->k == JN_STR) { jsb_c(b, '\''); jsb_s(b, n->b->s); jsb_c(b, '\''); }
        else js_exprtext(n->b, b);
        jsb_c(b, ']');
        break;
    case JN_NULL: jsb_a(b, "null"); break;
    case JN_NUM: { char t[64]; js_numtext(n->num, t); jsb_a(b, t); break; }
    case JN_CALL: js_exprtext(n->a, b); jsb_a(b, "(...)"); break;
    default: jsb_a(b, "..."); break;
    }
}
static void js_notval(jctx *J, jv base)          /* a call or an assignment of a member of null / undefined */
{
    js_err(J, JE_TYPE, 5007, "'%s' is null or not an object", base.t == JT_NULL ? "null" : "undefined");
}
static void js_notobj(jctx *J, jnode *n)          /* getting a member: the text of the expression */
{
    if (n && (n->k == JN_ID || n->k == JN_MEMBER || n->k == JN_INDEX || n->k == JN_CALL || n->k == JN_THIS || n->k == JN_NULL)) {
        jsb b = { 0 }; js_exprtext(n, &b);
        char *u = js_utf8(b.p, b.n); free(b.p);
        js_err(J, JE_TYPE, 5007, "'%s' is null or not an object", u);
        free(u);
    } else js_err(J, JE_TYPE, 5007, "Object expected");
}
static jobj *js_protoof(jctx *J, jv v)
{
    return v.t == JT_STR ? J->pString : v.t == JT_NUM ? J->pNumber : v.t == JT_BOOL ? J->pBoolean : 0;
}
static jv js_getmember(jctx *J, jv base, jstr *k, jnode *n)
{
    if (base.t == JT_UNDEF || base.t == JT_NULL || base.t == JT_HOLE) { if (n) js_notobj(J, n); else js_notval(J, base); return jundef(); }
    if (base.t == JT_OBJ) return js_getobj(J, base.u.o, k);
    if (base.t == JT_STR) {
        if (js_sa(k, "length")) return jnum(base.u.s->len);
        int i = js_arrindex(k);
        if (i >= 0 && i < base.u.s->len) return jstrv(js_snew(J, base.u.s->s + i, 1));
    }
    return js_getobj(J, js_protoof(J, base), k);
}
static jv js_getindex(jctx *J, jv base, jv key, jnode *n)
{
    if (base.t == JT_OBJ && (base.u.o->cls == JC_ARRAY || base.u.o->cls == JC_ARGS) && key.t == JT_NUM) {
        double d = key.u.n;
        if (d >= 0 && d < 2147483647.0 && d == floor(d)) {
            int i = (int)d; jobj *o = base.u.o;
            if (i < o->alen && o->a[i].t != JT_HOLE) return o->a[i];
        }
    }
    if (base.t == JT_UNDEF || base.t == JT_NULL) { if (n) js_notobj(J, n); else js_notval(J, base); return jundef(); }
    jstr *k = js_tostr(J, key);
    if (J->thr) return jundef();
    return js_getmember(J, base, k, n);
}
static void js_putmember(jctx *J, jv base, jstr *k, jv v, jnode *n)
{
    (void)n;
    if (base.t == JT_UNDEF || base.t == JT_NULL || base.t == JT_HOLE) { js_notval(J, base); return; }
    if (base.t != JT_OBJ) return;                /* (a primitive: a temporary object) */
    js_putobj(J, base.u.o, k, v);
}

/* ---------------------------------------------------------------- the interpreter */
enum { CN, CBREAK, CCONT, CRET, CTHROW };
typedef struct jframe { jenv *E; jv th; jobj *vars; } jframe;
static jv js_eval(jctx *J, jframe *F, jnode *n);
static int js_exec(jctx *J, jframe *F, jnode *s);
static jobj *js_newregexp(jctx *J, jstr *src, jstr *flags);
static jenv *js_newenv(jctx *J, jenv *up, jobj *vars, int with)
{
    jenv *e = (jenv *)jalloc(J, sizeof(jenv), GK_ENV);
    e->up = up; e->vars = vars; e->with = with;
    return e;
}
static jstr *K(jctx *J, const char *a) { return js_sascii(J, a); }
static jobj *js_closure(jctx *J, jfn *f, jenv *scope)
{
    jobj *o = js_onew(J, JC_FUNC, J->pFunction);
    o->fn = f; o->scope = scope;
    js_defa(J, o, "length", jnum(f->np), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    jobj *pr = js_onew(J, JC_OBJECT, J->pObject);
    js_defa(J, pr, "constructor", jobjv(o), PF_DONTENUM);
    js_defa(J, o, "prototype", jobjv(pr), PF_DONTDELETE);
    return o;
}
static jobj *js_funcexpr(jctx *J, jfn *f, jenv *scope)
{
    if (!f->name || !f->expr) return js_closure(J, f, scope);
    jobj *vars = js_onew(J, JC_ACT, 0);
    jenv *e = js_newenv(J, scope, vars, 0);
    jobj *c = js_closure(J, f, e);
    js_setown(J, vars, f->name, jobjv(c), PF_DONTDELETE | PF_READONLY);
    return c;
}
static void js_hoist(jctx *J, jfn *f, jobj *vars, jenv *env, int fl)
{
    for (int i = 0; i < f->nf; i++) {
        jnode *d = f->funcs[i];
        jobj *c = js_closure(J, d->fn, env);
        jprop *p = js_own(vars, d->fn->name);
        if (p) p->v = jobjv(c);
        else js_addprop(J, vars, d->fn->name, jobjv(c), fl);
    }
    for (int i = 0; i < f->nv; i++) if (!js_own(vars, f->vars[i])) js_addprop(J, vars, f->vars[i], jundef(), fl);
}
/* the names the program gave (AddObject; AddMembers: the members of the object) */
static int js_named(jctx *J, jstr *name, jv *out, int call, int argc, jv *argv)
{
    seng *e = J->e;
    if (!e->nobjs) return 0;
    char *u = js_sutf(name);
    for (int i = 0; i < e->nobjs; i++) if (e->objs[i].o && !strcmp(e->objs[i].text, u)) {
        free(u);
        *out = jobjv(js_hostobj(J, e->objs[i].o));
        return call ? 2 : 1;                     /* (2: the object itself, to be called) */
    }
    for (char *p = u; *p; p++) *p = (char)tolower((unsigned char)*p);
    for (int i = 0; i < e->nobjs; i++) if (e->objs[i].members && e->objs[i].o) {
        if (js_hostdo(J, e->objs[i].o, u, VBM_GET, call ? argc : 0, argv, out, 1) || J->thr) { free(u); return 1; }
    }
    free(u);
    return 0;
}
/* a name in the scope: its value (and the object of a with that has it) */
static int js_lookup(jctx *J, jenv *E, jstr *name, jv *out, jobj **withobj, int named)
{
    if (withobj) *withobj = 0;
    for (jenv *e = E; e; e = e->up) {
        jobj *v = e->vars;
        if (e->with) {
            if (v->cls == JC_HOST) {
                char *low = js_lowname(name);
                int has = js_hostdo(J, v->host, low, VBM_GET, 0, 0, out, 1);
                free(low);
                if (J->thr) return 1;
                if (has) { if (withobj) *withobj = v; return 1; }
                continue;
            }
            if (js_hasprop(J, v, name)) { *out = js_getobj(J, v, name); if (withobj) *withobj = v; return 1; }
        } else if (v == J->global) {
            if (js_hasprop(J, v, name)) { *out = js_getobj(J, v, name); return 1; }
        } else {
            jprop *p = js_own(v, name);
            if (p) { *out = p->v; return 1; }
        }
    }
    return named ? js_named(J, name, out, 0, 0, 0) : 0;
}
static void js_undefined(jctx *J, jstr *name)
{
    char *u = js_sutf(name);
    js_err(J, JE_TYPE, 5009, "'%s' is undefined", u);
    free(u);
}
static void js_assignname(jctx *J, jenv *E, jstr *name, jv v)
{
    for (jenv *e = E; e; e = e->up) {
        jobj *o = e->vars;
        if (e->with) {
            if (o->cls == JC_HOST) {
                char *low = js_lowname(name); jv t;
                int has = js_hostdo(J, o->host, low, VBM_GET, 0, 0, &t, 1);
                free(low);
                if (J->thr) return;
                if (has) { js_hostput(J, o, name, v); return; }
                continue;
            }
            if (js_hasprop(J, o, name)) { js_putobj(J, o, name, v); return; }
        } else if (o == J->global) {
            if (js_hasprop(J, o, name)) { js_putobj(J, o, name, v); return; }
        } else {
            jprop *p = js_own(o, name);
            if (p) { if (!(p->fl & PF_READONLY)) p->v = v; return; }
        }
    }
    js_putobj(J, J->global, name, v);
}
typedef struct jref { int k; jv base; jstr *name; jnode *n; } jref;   /* k: 0 a name, 1 a property, 2 none */
static void js_ref(jctx *J, jframe *F, jnode *n, jref *r)
{
    r->n = n; r->base = jundef(); r->name = 0;
    if (n->k == JN_ID) { r->k = 0; r->name = n->s; return; }
    if (n->k == JN_MEMBER) { r->k = 1; r->base = js_eval(J, F, n->a); r->name = n->s; return; }
    if (n->k == JN_INDEX) {
        r->k = 1;
        r->base = js_eval(J, F, n->a);
        if (J->thr) return;
        jv key = js_eval(J, F, n->b);
        if (J->thr) return;
        if (r->base.t == JT_UNDEF || r->base.t == JT_NULL) { js_notval(J, r->base); return; }
        r->name = js_tostr(J, key);
        return;
    }
    r->k = 2;
    js_eval(J, F, n);
}
static jv js_refget(jctx *J, jframe *F, jref *r)
{
    if (J->thr) return jundef();
    if (r->k == 0) {
        jv v;
        if (js_lookup(J, F->E, r->name, &v, 0, 1)) return v;
        js_undefined(J, r->name);
        return jundef();
    }
    if (r->k == 1) return js_getmember(J, r->base, r->name, 0);
    js_err(J, JE_REF, 5008, "Illegal assignment");
    return jundef();
}
static void js_refput(jctx *J, jframe *F, jref *r, jv v)
{
    if (J->thr) return;
    if (r->k == 0) js_assignname(J, F->E, r->name, v);
    else if (r->k == 1) js_putmember(J, r->base, r->name, v, r->n->a);
    else js_err(J, JE_REF, 5008, "Illegal assignment");
}
static int js_sameobj(jobj *a, jobj *b)
{
    if (a == b) return 1;
    return a->cls == JC_HOST && b->cls == JC_HOST && vb_oid(a->host) == vb_oid(b->host);
}
static int js_strict(jv a, jv b)
{
    if (a.t == JT_HOLE) a = jundef();
    if (b.t == JT_HOLE) b = jundef();
    if (a.t != b.t) return 0;
    switch (a.t) {
    case JT_NUM: return a.u.n == b.u.n;
    case JT_STR: return js_seq(a.u.s, b.u.s);
    case JT_BOOL: return a.u.b == b.u.b;
    case JT_OBJ: return js_sameobj(a.u.o, b.u.o);
    default: return 1;
    }
}
static int js_eq(jctx *J, jv a, jv b)
{
    if (a.t == JT_HOLE) a = jundef();
    if (b.t == JT_HOLE) b = jundef();
    if (a.t == b.t) return js_strict(a, b);
    if ((a.t == JT_UNDEF && b.t == JT_NULL) || (a.t == JT_NULL && b.t == JT_UNDEF)) return 1;
    if (a.t == JT_NUM && b.t == JT_STR) return a.u.n == js_str2num(b.u.s);
    if (a.t == JT_STR && b.t == JT_NUM) return js_str2num(a.u.s) == b.u.n;
    if (a.t == JT_BOOL) return js_eq(J, jnum(a.u.b), b);
    if (b.t == JT_BOOL) return js_eq(J, a, jnum(b.u.b));
    if ((a.t == JT_NUM || a.t == JT_STR) && b.t == JT_OBJ) { jv p = js_toprim(J, b, 0); return J->thr ? 0 : js_eq(J, a, p); }
    if (a.t == JT_OBJ && (b.t == JT_NUM || b.t == JT_STR)) { jv p = js_toprim(J, a, 0); return J->thr ? 0 : js_eq(J, p, b); }
    return 0;
}
static int js_less(jctx *J, jv a, jv b, int leftfirst)   /* a < b: 1, 0, or -1 (undefined: NaN) */
{
    jv pa, pb;
    if (leftfirst) { pa = js_toprim(J, a, 1); pb = js_toprim(J, b, 1); }
    else { pb = js_toprim(J, b, 1); pa = js_toprim(J, a, 1); }
    if (J->thr) return 0;
    if (pa.t == JT_STR && pb.t == JT_STR) return js_scmp(pa.u.s, pb.u.s) < 0;
    double x = js_tonum(J, pa), y = js_tonum(J, pb);
    if (isnan(x) || isnan(y)) return -1;
    return x < y;
}
static jv js_binop(jctx *J, int op, jv a, jv b)
{
    switch (op) {
    case JOP_ADD: {
        jv pa = js_toprim(J, a, 0); if (J->thr) return jundef();
        jv pb = js_toprim(J, b, 0); if (J->thr) return jundef();
        if (pa.t == JT_STR || pb.t == JT_STR) {
            jstr *x = js_tostr(J, pa), *y = js_tostr(J, pb);
            return jstrv(js_scat(J, x, y));
        }
        return jnum(js_tonum(J, pa) + js_tonum(J, pb));
    }
    case JOP_SUB: { double x = js_tonum(J, a); return jnum(x - js_tonum(J, b)); }
    case JOP_MUL: { double x = js_tonum(J, a); return jnum(x * js_tonum(J, b)); }
    case JOP_DIV: { double x = js_tonum(J, a); return jnum(x / js_tonum(J, b)); }
    case JOP_MOD: { double x = js_tonum(J, a), y = js_tonum(J, b); return jnum(fmod(x, y)); }
    case JOP_SHL: { int32_t x = js_toint32(J, a); uint32_t s = js_touint32(J, b) & 31; return jnum((double)(int32_t)((uint32_t)x << s)); }
    case JOP_SHR: { int32_t x = js_toint32(J, a); uint32_t s = js_touint32(J, b) & 31; return jnum((double)(x >> s)); }
    case JOP_USHR: { uint32_t x = js_touint32(J, a); uint32_t s = js_touint32(J, b) & 31; return jnum((double)(x >> s)); }
    case JOP_BAND: { int32_t x = js_toint32(J, a); return jnum((double)(x & js_toint32(J, b))); }
    case JOP_BOR: { int32_t x = js_toint32(J, a); return jnum((double)(x | js_toint32(J, b))); }
    case JOP_BXOR: { int32_t x = js_toint32(J, a); return jnum((double)(x ^ js_toint32(J, b))); }
    case JOP_LT: { int r = js_less(J, a, b, 1); return jbool(r == 1); }
    case JOP_GT: { int r = js_less(J, b, a, 0); return jbool(r == 1); }
    case JOP_LE: { int r = js_less(J, b, a, 0); return jbool(r == 0); }
    case JOP_GE: { int r = js_less(J, a, b, 1); return jbool(r == 0); }
    case JOP_EQ: return jbool(js_eq(J, a, b));
    case JOP_NE: return jbool(!js_eq(J, a, b));
    case JOP_SEQ: return jbool(js_strict(a, b));
    case JOP_SNE: return jbool(!js_strict(a, b));
    case JOP_INSTANCEOF: {
        if (b.t != JT_OBJ || (b.u.o->cls != JC_FUNC && b.u.o->cls != JC_NATIVE)) { js_err(J, JE_TYPE, 5002, "Function expected"); return jundef(); }
        if (a.t != JT_OBJ) return jbool(0);
        jv pr = js_getobj(J, b.u.o, K(J, "prototype"));
        if (pr.t != JT_OBJ) { js_err(J, JE_TYPE, 5023, "Function does not have a valid prototype object"); return jundef(); }
        for (jobj *q = a.u.o->proto; q; q = q->proto) if (q == pr.u.o) return jbool(1);
        return jbool(0);
    }
    case JOP_IN: {
        if (b.t != JT_OBJ) { js_err(J, JE_TYPE, 5007, "Object expected"); return jundef(); }
        jstr *k = js_tostr(J, a);
        return jbool(js_hasprop(J, b.u.o, k));
    }
    }
    return jundef();
}
static int js_stacklow(jctx *J)
{
    volatile char probe = 0;
    if ((vb_stack_lim && (char *)&probe < vb_stack_lim) || J->cdepth > 1500) { js_err(J, JE_ERROR, 28, "Out of stack space"); return 1; }
    return 0;
}
static jv js_callfn(jctx *J, jobj *fo, jv th, int argc, jv *argv)
{
    jfn *f = fo->fn;
    if (js_stacklow(J)) return jundef();
    js_tick(J);
    if (J->thr) return jundef();
    jobj *act = js_onew(J, JC_ACT, 0);
    jenv *env = js_newenv(J, fo->scope, act, 0);
    for (int i = 0; i < f->np; i++) js_setown(J, act, f->params[i], i < argc ? argv[i] : jundef(), PF_DONTDELETE);
    if (f->uses_args) {
        jobj *ao = js_onew(J, JC_ARGS, J->pObject);
        for (int i = 0; i < argc; i++) js_arrset(J, ao, i, argv[i]);
        js_defa(J, ao, "callee", jobjv(fo), PF_DONTENUM);
        if (!js_own(act, K(J, "arguments"))) js_defa(J, act, "arguments", jobjv(ao), PF_DONTDELETE);
    }
    js_hoist(J, f, act, env, PF_DONTDELETE);
    if (th.t == JT_UNDEF || th.t == JT_NULL || th.t == JT_HOLE) th = jobjv(J->global);
    else if (th.t != JT_OBJ) th = jobjv(js_toobj(J, th));
    jframe F = { env, th, act };
    int sl = J->line, sc = J->col;
    J->cdepth++;
    int r = CN;
    for (int i = 0; i < f->nb && r == CN; i++) r = js_exec(J, &F, f->body[i]);
    J->cdepth--;
    J->line = sl; J->col = sc;
    if (r == CRET) { jv v = J->ret; J->ret = jundef(); return v; }
    return jundef();
}
static jv js_call(jctx *J, jv f, jv th, int argc, jv *argv)
{
    if (J->thr) return jundef();
    if (f.t == JT_OBJ) {
        jobj *o = f.u.o;
        if (o->cls == JC_FUNC) return js_callfn(J, o, th, argc, argv);
        if (o->cls == JC_NATIVE) { if (js_stacklow(J)) return jundef(); return o->nat(J, th, argc, argv, 0, o); }
        if (o->cls == JC_HOST) { jv r; js_hostdo(J, o->host, "", VBM_GET, argc, argv, &r, 0); return r; }
    }
    js_err(J, JE_TYPE, 5002, "Function expected");
    return jundef();
}
static jv js_construct(jctx *J, jv f, int argc, jv *argv)
{
    if (f.t == JT_OBJ && f.u.o->cls == JC_FUNC) {
        jv pr = js_getobj(J, f.u.o, K(J, "prototype"));
        jobj *o = js_onew(J, JC_OBJECT, pr.t == JT_OBJ ? pr.u.o : J->pObject);
        jv r = js_callfn(J, f.u.o, jobjv(o), argc, argv);
        if (J->thr) return jundef();
        return r.t == JT_OBJ ? r : jobjv(o);
    }
    if (f.t == JT_OBJ && f.u.o->cls == JC_NATIVE && f.u.o->ctor) {
        if (js_stacklow(J)) return jundef();
        return f.u.o->nat(J, jundef(), argc, argv, 1, f.u.o);
    }
    js_err(J, JE_TYPE, 445, "Object doesn't support this action");
    return jundef();
}
static jv js_direct_eval(jctx *J, jframe *F, int argc, jv *argv);
static jv js_eval_call(jctx *J, jframe *F, jnode *n)
{
    jnode *c = n->a;
    jv base = jundef(), fv = jundef(), th = jundef();
    jstr *k = 0;
    int kind = 0;                                /* 1 a member, 2 a name of the program to call */
    if (c->k == JN_MEMBER || c->k == JN_INDEX) {
        base = js_eval(J, F, c->a);
        if (J->thr) return jundef();
        if (c->k == JN_MEMBER) k = c->s;
        else { jv key = js_eval(J, F, c->b); if (J->thr) return jundef(); if (base.t == JT_UNDEF || base.t == JT_NULL) { js_notval(J, base); return jundef(); } k = js_tostr(J, key); }
        if (base.t == JT_UNDEF || base.t == JT_NULL || base.t == JT_HOLE) { js_notval(J, base); return jundef(); }
        kind = 1;
    } else if (c->k == JN_ID) {
        jobj *wo = 0;
        if (js_lookup(J, F->E, c->s, &fv, &wo, 0)) { if (wo) th = jobjv(wo); }
        else if (!J->thr) kind = 2;
    } else fv = js_eval(J, F, c);
    if (J->thr) return jundef();
    int argc = n->n;
    jv *argv = js_vpush(J, argc);
    if (!argv) { js_err(J, JE_ERROR, 28, "Out of stack space"); return jundef(); }
    for (int i = 0; i < argc; i++) { argv[i] = js_eval(J, F, n->list[i]); if (J->thr) { J->vsp -= argc; return jundef(); } }
    jv r = jundef();
    if (kind == 1 && base.t == JT_OBJ && base.u.o->cls == JC_HOST) {
        char *low = js_lowname(k);
        js_hostdo(J, base.u.o->host, low, VBM_GET, argc, argv, &r, 0);
        free(low);
    } else if (kind == 2) {
        int h = js_named(J, c->s, &r, 1, argc, argv);
        if (h == 2) { fv = r; r = js_call(J, fv, th, argc, argv); }
        else if (!h && !J->thr) js_err(J, JE_TYPE, 5007, "Object expected");   /* (JScript: not "'x' is undefined") */
    } else {
        if (kind == 1) { fv = js_getmember(J, base, k, 0); th = base; }
        if (!J->thr) {
            if (fv.t == JT_OBJ && fv.u.o == J->fEval && c->k == JN_ID) r = js_direct_eval(J, F, argc, argv);
            else if (!js_iscallable(fv)) {
                if (kind == 1 && fv.t == JT_UNDEF) js_err(J, JE_TYPE, 438, "Object doesn't support this property or method");
                else js_err(J, JE_TYPE, 5002, "Function expected");
            } else r = js_call(J, fv, th, argc, argv);
        }
    }
    J->vsp -= argc;
    return r;
}
static jv js_eval(jctx *J, jframe *F, jnode *n)
{
    if (J->thr) return jundef();
    switch (n->k) {
    case JN_NUM: return jnum(n->num);
    case JN_STR: return jstrv(n->s);
    case JN_RE: { jobj *o = js_newregexp(J, n->s, n->flags); return o ? jobjv(o) : jundef(); }
    case JN_THIS: return F->th;
    case JN_NULL: return jnull();
    case JN_TRUE: return jbool(1);
    case JN_FALSE: return jbool(0);
    case JN_ID: {
        jv v;
        if (js_lookup(J, F->E, n->s, &v, 0, 1)) return v;
        if (!J->thr) js_undefined(J, n->s);
        return jundef();
    }
    case JN_ARRAY: {
        jobj *a = js_newarr(J);
        for (int i = 0; i < n->n; i++) {
            if (!n->list[i]) { js_arrset(J, a, i, jhole()); continue; }
            jv v = js_eval(J, F, n->list[i]);
            if (J->thr) return jundef();
            js_arrset(J, a, i, v);
        }
        return jobjv(a);
    }
    case JN_OBJECT: {
        jobj *o = js_onew(J, JC_OBJECT, J->pObject);
        for (int i = 0; i < n->n; i++) {
            jv v = js_eval(J, F, n->list[i]->a);
            if (J->thr) return jundef();
            js_putobj(J, o, n->list[i]->s, v);
        }
        return jobjv(o);
    }
    case JN_FUNC: return jobjv(js_funcexpr(J, n->fn, F->E));
    case JN_MEMBER: {
        jv b = js_eval(J, F, n->a);
        if (J->thr) return jundef();
        return js_getmember(J, b, n->s, n);
    }
    case JN_INDEX: {
        jv b = js_eval(J, F, n->a);
        if (J->thr) return jundef();
        jv k = js_eval(J, F, n->b);
        if (J->thr) return jundef();
        return js_getindex(J, b, k, n);
    }
    case JN_CALL: return js_eval_call(J, F, n);
    case JN_NEW: {
        jv f = js_eval(J, F, n->a);
        if (J->thr) return jundef();
        int argc = n->n;
        jv *argv = js_vpush(J, argc);
        if (!argv) { js_err(J, JE_ERROR, 28, "Out of stack space"); return jundef(); }
        for (int i = 0; i < argc; i++) { argv[i] = js_eval(J, F, n->list[i]); if (J->thr) { J->vsp -= argc; return jundef(); } }
        jv r = js_construct(J, f, argc, argv);
        J->vsp -= argc;
        return r;
    }
    case JN_UNARY: {
        switch (n->op) {
        case JOP_TYPEOF: {
            jv v;
            if (n->a->k == JN_ID) { if (!js_lookup(J, F->E, n->a->s, &v, 0, 1)) { if (J->thr) return jundef(); return jstrv(K(J, "undefined")); } }
            else if (n->a->k == JN_MEMBER) {
                jv b = js_eval(J, F, n->a->a);
                if (J->thr) return jundef();
                if (b.t == JT_OBJ && b.u.o->cls == JC_HOST) {      /* (JScript: "unknown" when it cannot be read) */
                    char *low = js_lowname(n->a->s);
                    js_hostdo(J, b.u.o->host, low, VBM_GET, 0, 0, &v, 0);
                    free(low);
                    if (J->thr) { J->thr = 0; J->exc = jundef(); return jstrv(K(J, "unknown")); }
                } else v = js_getmember(J, b, n->a->s, n->a);
            } else v = js_eval(J, F, n->a);
            if (J->thr) return jundef();
            return jstrv(K(J, js_typeof(v)));
        }
        case JOP_DELETE: {
            jnode *a = n->a;
            if (a->k == JN_ID) {
                for (jenv *e = F->E; e; e = e->up) {
                    if (e->with || e->vars == J->global) { if (js_hasprop(J, e->vars, a->s)) return jbool(js_delete(J, e->vars, a->s)); }
                    else if (js_own(e->vars, a->s)) return jbool(js_delown(e->vars, a->s));
                }
                return jbool(1);
            }
            if (a->k == JN_MEMBER || a->k == JN_INDEX) {
                jref r; js_ref(J, F, a, &r);
                if (J->thr) return jundef();
                if (r.base.t != JT_OBJ) { if (r.base.t == JT_UNDEF || r.base.t == JT_NULL) { js_notval(J, r.base); return jundef(); } return jbool(1); }
                return jbool(js_delete(J, r.base.u.o, r.name));
            }
            js_eval(J, F, a);
            return jbool(1);
        }
        default: break;
        }
        jv v = js_eval(J, F, n->a);
        if (J->thr) return jundef();
        switch (n->op) {
        case JOP_VOID: return jundef();
        case JOP_NOT: return jbool(!js_tobool(v));
        case JOP_NEG: return jnum(-js_tonum(J, v));
        case JOP_POS: return jnum(js_tonum(J, v));
        case JOP_BNOT: return jnum((double)~js_toint32(J, v));
        }
        return jundef();
    }
    case JN_PREINC: case JN_PREDEC: case JN_POSTINC: case JN_POSTDEC: {
        jref r; js_ref(J, F, n->a, &r);
        jv old = js_refget(J, F, &r);
        if (J->thr) return jundef();
        double d = js_tonum(J, old);
        double nv = d + (n->k == JN_PREINC || n->k == JN_POSTINC ? 1 : -1);
        js_refput(J, F, &r, jnum(nv));
        return jnum(n->k == JN_PREINC || n->k == JN_PREDEC ? nv : d);
    }
    case JN_BIN: {
        jv a = js_eval(J, F, n->a);
        if (J->thr) return jundef();
        jv b = js_eval(J, F, n->b);
        if (J->thr) return jundef();
        return js_binop(J, n->op, a, b);
    }
    case JN_AND: { jv a = js_eval(J, F, n->a); if (J->thr || !js_tobool(a)) return a; return js_eval(J, F, n->b); }
    case JN_OR: { jv a = js_eval(J, F, n->a); if (J->thr || js_tobool(a)) return a; return js_eval(J, F, n->b); }
    case JN_COND: { jv c = js_eval(J, F, n->a); if (J->thr) return jundef(); return js_eval(J, F, js_tobool(c) ? n->b : n->c); }
    case JN_ASSIGN: {
        jref r; js_ref(J, F, n->a, &r);
        if (J->thr) return jundef();
        jv v;
        if (n->op == JOP_NONE) v = js_eval(J, F, n->b);
        else {
            jv old = js_refget(J, F, &r);
            if (J->thr) return jundef();
            jv rhs = js_eval(J, F, n->b);
            if (J->thr) return jundef();
            v = js_binop(J, n->op, old, rhs);
        }
        if (J->thr) return jundef();
        js_refput(J, F, &r, v);
        return v;
    }
    case JN_COMMA: js_eval(J, F, n->a); return js_eval(J, F, n->b);
    }
    return jundef();
}
static int js_haslabel(jnode *s, jstr *l)
{
    for (int i = 0; i < s->nlabels; i++) if (js_seq(s->labels[i], l)) return 1;
    return 0;
}
/* the end of one pass of a loop's body: 0 go on, 1 leave the loop (CN), 2 leave with r */
static int js_loopres(jctx *J, jnode *s, int *r)
{
    if (*r == CBREAK) { if (!J->label || js_haslabel(s, J->label)) { J->label = 0; *r = CN; return 1; } return 2; }
    if (*r == CCONT) { if (!J->label || js_haslabel(s, J->label)) { J->label = 0; *r = CN; return 0; } return 2; }
    if (*r) return 2;
    js_tick(J);
    if (J->thr) { *r = CTHROW; return 2; }
    return 0;
}
static int js_execlist(jctx *J, jframe *F, jnode **l, int n)
{
    for (int i = 0; i < n; i++) { int r = js_exec(J, F, l[i]); if (r) return r; }
    return CN;
}
static int js_exec(jctx *J, jframe *F, jnode *s)
{
    if (J->thr) return CTHROW;
    J->line = s->line; J->col = s->col;
    switch (s->k) {
    case JS_EMPTY: case JS_FUNC: return CN;
    case JS_BLOCK: return js_execlist(J, F, s->list, s->n);
    case JS_EXPR: {
        jv v = js_eval(J, F, s->a);
        if (J->thr) return CTHROW;
        J->last = s->a->k == JN_FUNC ? jundef() : v;   /* (JScript: a function expression alone is no value) */
        return CN;
    }
    case JS_VAR:
        for (int i = 0; i < s->n; i++) {
            jnode *d = s->list[i];
            if (!d->a) continue;
            jv v = js_eval(J, F, d->a);
            if (J->thr) return CTHROW;
            js_assignname(J, F->E, d->s, v);
            if (J->thr) return CTHROW;
        }
        return CN;
    case JS_IF: {
        jv c = js_eval(J, F, s->a);
        if (J->thr) return CTHROW;
        if (js_tobool(c)) return js_exec(J, F, s->b);
        return s->c ? js_exec(J, F, s->c) : CN;
    }
    case JS_WHILE:
        for (;;) {
            jv c = js_eval(J, F, s->a);
            if (J->thr) return CTHROW;
            if (!js_tobool(c)) return CN;
            int r = js_exec(J, F, s->b), k = js_loopres(J, s, &r);
            if (k == 1) return CN;
            if (k == 2) return r;
        }
    case JS_DO:
        for (;;) {
            int r = js_exec(J, F, s->a), k = js_loopres(J, s, &r);
            if (k == 1) return CN;
            if (k == 2) return r;
            jv c = js_eval(J, F, s->b);
            if (J->thr) return CTHROW;
            if (!js_tobool(c)) return CN;
        }
    case JS_FOR:
        if (s->a) {
            if (s->a->k == JS_VAR) { int r = js_exec(J, F, s->a); if (r) return r; }
            else { js_eval(J, F, s->a); if (J->thr) return CTHROW; }
        }
        for (;;) {
            if (s->b) { jv c = js_eval(J, F, s->b); if (J->thr) return CTHROW; if (!js_tobool(c)) return CN; }
            int r = js_exec(J, F, s->d), k = js_loopres(J, s, &r);
            if (k == 1) return CN;
            if (k == 2) return r;
            if (s->c) { js_eval(J, F, s->c); if (J->thr) return CTHROW; }
        }
    case JS_FORIN: {
        if (s->a->k == JN_VARDECL && s->a->a) {
            jv v = js_eval(J, F, s->a->a);
            if (J->thr) return CTHROW;
            js_assignname(J, F->E, s->a->s, v);
        }
        jv ov = js_eval(J, F, s->b);
        if (J->thr) return CTHROW;
        if (ov.t == JT_UNDEF || ov.t == JT_NULL) return CN;
        jobj *o = js_toobj(J, ov);
        if (!o) return CTHROW;
        jobj *keys = js_newarr(J);
        if (o->cls == JC_ARRAY || o->cls == JC_ARGS)
            for (int i = 0; i < o->alen; i++) if (o->a[i].t != JT_HOLE) js_push(J, keys, jstrv(js_numstr(J, i)));
        int own = keys->alen;
        for (jobj *q = o; q; q = q->proto) {
            for (int i = 0; i < q->np; i++) {
                jprop *p = &q->p[i];
                if (!p->k || (p->fl & PF_DONTENUM)) continue;
                int dup = 0;
                if (q != o) for (int j = 0; j < keys->alen && !dup; j++) dup = js_seq(keys->a[j].u.s, p->k);
                if (q != o && !dup) for (jobj *w = o; w != q && !dup; w = w->proto) dup = js_own(w, p->k) != 0;
                if (!dup) js_push(J, keys, jstrv(p->k));
            }
            if (q == o) own = keys->alen;
        }
        (void)own;
        for (int i = 0; i < keys->alen; i++) {
            jstr *k = keys->a[i].u.s;
            if (!js_hasprop(J, o, k)) continue;
            if (s->a->k == JN_VARDECL) js_assignname(J, F->E, s->a->s, jstrv(k));
            else { jref r; js_ref(J, F, s->a, &r); js_refput(J, F, &r, jstrv(k)); }
            if (J->thr) return CTHROW;
            int r = js_exec(J, F, s->c), kk = js_loopres(J, s, &r);
            if (kk == 1) return CN;
            if (kk == 2) return r;
        }
        return CN;
    }
    case JS_CONT: J->label = s->s; return CCONT;
    case JS_BREAK: J->label = s->s; return CBREAK;
    case JS_RET: {
        jv v = s->a ? js_eval(J, F, s->a) : jundef();
        if (J->thr) return CTHROW;
        J->ret = v;
        return CRET;
    }
    case JS_WITH: {
        jv ov = js_eval(J, F, s->a);
        if (J->thr) return CTHROW;
        jobj *o = js_toobj(J, ov);
        if (!o) return CTHROW;
        jenv *saved = F->E;
        F->E = js_newenv(J, saved, o, 1);
        int r = js_exec(J, F, s->b);
        F->E = saved;
        return r;
    }
    case JS_SWITCH: {
        jv d = js_eval(J, F, s->a);
        if (J->thr) return CTHROW;
        int start = -1;
        for (int i = 0; i < s->n && start < 0; i++) {
            jnode *c = s->list[i];
            if (c->op == 1) continue;
            jv v = js_eval(J, F, c->a);
            if (J->thr) return CTHROW;
            if (js_strict(d, v)) start = i;
        }
        if (start < 0) for (int i = 0; i < s->n; i++) if (s->list[i]->op == 1) start = i;
        if (start < 0) return CN;
        for (int i = start; i < s->n; i++) {
            int r = js_execlist(J, F, s->list[i]->list, s->list[i]->n);
            if (r == CBREAK && !J->label) return CN;
            if (r) return r;
        }
        return CN;
    }
    case JS_THROW: {
        jv v = js_eval(J, F, s->a);
        if (J->thr) return CTHROW;
        js_throw(J, v);
        return CTHROW;
    }
    case JS_TRY: {
        int r = js_exec(J, F, s->a);
        if (r == CTHROW && s->b && !J->e->aborted) {
            jv ex = J->exc;
            J->thr = 0; J->exc = jundef();
            jobj *cv = js_onew(J, JC_ACT, 0);
            js_setown(J, cv, s->s, ex, PF_DONTDELETE);
            jenv *saved = F->E;
            F->E = js_newenv(J, saved, cv, 0);
            r = js_exec(J, F, s->b);
            F->E = saved;
        }
        if (s->c && !J->e->aborted) {
            jv sret = J->ret, sexc = J->exc; int sthr = J->thr; jstr *slab = J->label;
            J->thr = 0;
            int r2 = js_exec(J, F, s->c);
            if (r2) return r2;
            J->ret = sret; J->exc = sexc; J->thr = sthr; J->label = slab;
        }
        return r;
    }
    case JS_LABEL: {
        int r = js_exec(J, F, s->a);
        if (r == CBREAK && J->label && js_seq(J->label, s->s)) { J->label = 0; r = CN; }
        return r;
    }
    }
    return CN;
}
/* eval(code) of the script: in the scope of the caller */
static jv js_evaltext(jctx *J, jframe *F, jstr *code)
{
    jcerr ce;
    jfn *f = js_compile(J, code->s, code->len, &ce, 0);
    if (!f) { js_err(J, JE_SYNTAX, ce.num, "%s", ce.msg); return jundef(); }
    js_hoist(J, f, F->vars, F->E, 0);
    jv saved = J->last;
    J->last = jundef();
    int r = js_execlist(J, F, f->body, f->nb);
    jv v = J->last;
    J->last = saved;
    if (r == CTHROW || J->thr) return jundef();
    if (r == CBREAK || r == CCONT) J->label = 0;
    return v;
}
static jv js_direct_eval(jctx *J, jframe *F, int argc, jv *argv)
{
    if (argc < 1 || argv[0].t != JT_STR) return argc ? argv[0] : jundef();
    return js_evaltext(J, F, argv[0].u.s);
}

/* ---------------------------------------------------------------- regular expressions (a backtracking matcher) */
enum { RX_CHAR, RX_ANY, RX_CLASS, RX_BOL, RX_EOL, RX_WORDB, RX_NWORDB, RX_GROUP, RX_LOOK, RX_BACKREF, RX_ALT, RX_REP };
typedef struct rrange { unsigned lo, hi; } rrange;
typedef struct rnode rnode;
struct rnode {
    int op; rnode *next;
    unsigned c;                                  /* RX_CHAR */
    rrange *rg; int nrg, neg;                    /* RX_CLASS; neg: a negative class / look-ahead */
    rnode *body;                                 /* GROUP, LOOK, REP */
    rnode **alts; int nalts;                     /* ALT */
    int grp;                                     /* GROUP: the capture (-1 none); BACKREF */
    int min, max, greedy, simple;                /* REP (max -1: no limit); simple: one character a time */
};
struct jre { rnode *prog; int ngroups, icase, multi, global; arena *ar; unsigned first; };
typedef struct rxp { const vb_wchar *s; int n, i, ngroups; arena **ar; int enum_; const char *emsg; jmp_buf jb; } rxp;
static void js_refree(struct jre *re) { if (re) { afree(re->ar); free(re); } }
static void rx_err(rxp *R, int num, const char *msg) { R->enum_ = num; R->emsg = msg; longjmp(R->jb, 1); }
static rnode *rx_new(rxp *R, int op) { rnode *n = (rnode *)aalloc(R->ar, sizeof(rnode)); n->op = op; n->grp = -1; return n; }
static unsigned rx_lower(unsigned c)
{
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c < 0x80) return c;
    if ((c >= 0xC0 && c <= 0xDE && c != 0xD7)) return c + 32;
    if (c >= 0x391 && c <= 0x3AB && c != 0x3A2) return c + 32;
    if (c == 0x386) return 0x3AC;
    if (c >= 0x388 && c <= 0x38A) return c + 37;
    if (c == 0x38C) return 0x3CC;
    if (c == 0x38E || c == 0x38F) return c + 63;
    if (c >= 0x410 && c <= 0x42F) return c + 32;
    if (c >= 0x400 && c <= 0x40F) return c + 80;
    if (c >= 0x100 && c <= 0x17F && !(c & 1) && c != 0x130 && c != 0x138) return c + 1;
    return c;
}
static unsigned rx_upper(unsigned c)
{
    if (c >= 'a' && c <= 'z') return c - 32;
    if (c < 0x80) return c;
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 32;
    if (c >= 0x3B1 && c <= 0x3CB && c != 0x3C2) return c - 32;
    if (c == 0x3C2) return 0x3A3;
    if (c == 0x3AC) return 0x386;
    if (c >= 0x3AD && c <= 0x3AF) return c - 37;
    if (c == 0x3CC) return 0x38C;
    if (c == 0x3CD || c == 0x3CE) return c - 63;
    if (c >= 0x430 && c <= 0x44F) return c - 32;
    if (c >= 0x450 && c <= 0x45F) return c - 80;
    if (c >= 0x101 && c <= 0x17F && (c & 1) && c != 0x131 && c != 0x149) return c - 1;
    return c;
}
static void rx_addr(rxp *R, rrange **rg, int *n, int *cap, unsigned lo, unsigned hi)
{
    if (*n == *cap) {
        int nc = *cap ? *cap * 2 : 8;
        rrange *nr = (rrange *)aalloc(R->ar, sizeof(rrange) * (size_t)nc);
        if (*n) memcpy(nr, *rg, sizeof(rrange) * (size_t)*n);
        *rg = nr; *cap = nc;
    }
    (*rg)[*n].lo = lo; (*rg)[*n].hi = hi; (*n)++;
}
static const unsigned rx_ws[][2] = { { 9, 13 }, { 32, 32 }, { 0xA0, 0xA0 }, { 0x1680, 0x1680 }, { 0x2000, 0x200A },
    { 0x2028, 0x2029 }, { 0x202F, 0x202F }, { 0x205F, 0x205F }, { 0x3000, 0x3000 }, { 0xFEFF, 0xFEFF } };
/* the ranges of \d \w \s (neg: \D \W \S) */
static void rx_esccls(rxp *R, unsigned e, rrange **rg, int *n, int *cap)
{
    rrange tmp[16]; int k = 0;
    unsigned l = (unsigned)tolower((int)e);
    if (l == 'd') { tmp[k].lo = '0'; tmp[k++].hi = '9'; }
    else if (l == 'w') { tmp[k].lo = '0'; tmp[k++].hi = '9'; tmp[k].lo = 'A'; tmp[k++].hi = 'Z'; tmp[k].lo = '_'; tmp[k++].hi = '_'; tmp[k].lo = 'a'; tmp[k++].hi = 'z'; }
    else for (size_t i = 0; i < sizeof rx_ws / sizeof rx_ws[0]; i++) { tmp[k].lo = rx_ws[i][0]; tmp[k++].hi = rx_ws[i][1]; }
    if (e == l) { for (int i = 0; i < k; i++) rx_addr(R, rg, n, cap, tmp[i].lo, tmp[i].hi); return; }
    unsigned from = 0;                           /* the complement (tmp is in order) */
    for (int i = 0; i < k; i++) { if (tmp[i].lo > from) rx_addr(R, rg, n, cap, from, tmp[i].lo - 1); from = tmp[i].hi + 1; }
    if (from <= 0xFFFF) rx_addr(R, rg, n, cap, from, 0xFFFF);
}
static int rx_isdig(unsigned c) { return c >= '0' && c <= '9'; }
static unsigned rx_escchar(rxp *R, unsigned e, int incls)   /* \n \t \x41 \u0041 \cJ ... */
{
    const vb_wchar *s = R->s;
    switch (e) {
    case 'n': return 10;
    case 'r': return 13;
    case 't': return 9;
    case 'f': return 12;
    case 'v': return 11;
    case 'b': return incls ? 8 : 'b';
    case '0': return 0;
    case 'c':
        if (R->i < R->n && ((s[R->i] >= 'a' && s[R->i] <= 'z') || (s[R->i] >= 'A' && s[R->i] <= 'Z'))) return s[R->i++] % 32;
        R->i--; return '\\';
    case 'x':
        if (R->i + 1 < R->n && hexv(s[R->i]) >= 0 && hexv(s[R->i + 1]) >= 0) { unsigned v = (unsigned)(hexv(s[R->i]) * 16 + hexv(s[R->i + 1])); R->i += 2; return v; }
        return 'x';
    case 'u':
        if (R->i + 3 < R->n && hexv(s[R->i]) >= 0 && hexv(s[R->i + 1]) >= 0 && hexv(s[R->i + 2]) >= 0 && hexv(s[R->i + 3]) >= 0) {
            unsigned v = (unsigned)((hexv(s[R->i]) << 12) | (hexv(s[R->i + 1]) << 8) | (hexv(s[R->i + 2]) << 4) | hexv(s[R->i + 3]));
            R->i += 4; return v;
        }
        return 'u';
    default: return e;
    }
}
static rnode *rx_alt(rxp *R);
static rnode *rx_class(rxp *R)
{
    const vb_wchar *s = R->s;
    rnode *n = rx_new(R, RX_CLASS);
    int cap = 0;
    if (R->i < R->n && s[R->i] == '^') { n->neg = 1; R->i++; }
    for (;;) {
        if (R->i >= R->n) rx_err(R, 5019, "Expected ']' in regular expression");
        unsigned c = s[R->i++];
        if (c == ']') break;
        unsigned lo;
        if (c == '\\') {
            if (R->i >= R->n) rx_err(R, 5019, "Expected ']' in regular expression");
            unsigned e = s[R->i++];
            if (e == 'd' || e == 'D' || e == 'w' || e == 'W' || e == 's' || e == 'S') { rx_esccls(R, e, &n->rg, &n->nrg, &cap); continue; }
            lo = rx_escchar(R, e, 1);
        } else lo = c;
        if (R->i + 1 < R->n && s[R->i] == '-' && s[R->i + 1] != ']') {
            R->i++;
            unsigned c2 = s[R->i++], hi;
            if (c2 == '\\') {
                unsigned e = s[R->i++];
                if (e == 'd' || e == 'D' || e == 'w' || e == 'W' || e == 's' || e == 'S') {
                    rx_addr(R, &n->rg, &n->nrg, &cap, lo, lo); rx_addr(R, &n->rg, &n->nrg, &cap, '-', '-');
                    rx_esccls(R, e, &n->rg, &n->nrg, &cap);
                    continue;
                }
                hi = rx_escchar(R, e, 1);
            } else hi = c2;
            if (hi < lo) rx_err(R, 5021, "Invalid range in character set");
            rx_addr(R, &n->rg, &n->nrg, &cap, lo, hi);
        } else rx_addr(R, &n->rg, &n->nrg, &cap, lo, lo);
    }
    return n;
}
static int rx_isquant(rxp *R)                    /* at * + ? or a {n,m} */
{
    const vb_wchar *s = R->s; int i = R->i;
    if (i >= R->n) return 0;
    if (s[i] == '*' || s[i] == '+' || s[i] == '?') return 1;
    if (s[i] != '{') return 0;
    i++;
    if (i >= R->n || !rx_isdig(s[i])) return 0;
    while (i < R->n && rx_isdig(s[i])) i++;
    if (i < R->n && s[i] == ',') { i++; while (i < R->n && rx_isdig(s[i])) i++; }
    return i < R->n && s[i] == '}';
}
static rnode *rx_atom(rxp *R)
{
    const vb_wchar *s = R->s;
    if (rx_isquant(R)) rx_err(R, 5018, "Unexpected quantifier");
    unsigned c = s[R->i++];
    rnode *n;
    switch (c) {
    case '^': return rx_new(R, RX_BOL);
    case '$': return rx_new(R, RX_EOL);
    case '.': return rx_new(R, RX_ANY);
    case '[': return rx_class(R);
    case '(': {
        if (R->i + 1 < R->n && s[R->i] == '?' && (s[R->i + 1] == ':' || s[R->i + 1] == '=' || s[R->i + 1] == '!')) {
            unsigned k = s[R->i + 1];
            R->i += 2;
            n = rx_new(R, k == ':' ? RX_GROUP : RX_LOOK);
            n->neg = k == '!';
        } else { n = rx_new(R, RX_GROUP); n->grp = ++R->ngroups; }
        n->body = rx_alt(R);
        if (R->i >= R->n || s[R->i] != ')') rx_err(R, 5020, "Expected ')' in regular expression");
        R->i++;
        return n;
    }
    case '\\': {
        if (R->i >= R->n) { n = rx_new(R, RX_CHAR); n->c = '\\'; return n; }
        unsigned e = s[R->i++];
        if (e == 'b') return rx_new(R, RX_WORDB);
        if (e == 'B') return rx_new(R, RX_NWORDB);
        if (e == 'd' || e == 'D' || e == 'w' || e == 'W' || e == 's' || e == 'S') {
            n = rx_new(R, RX_CLASS); int cap = 0;
            rx_esccls(R, e, &n->rg, &n->nrg, &cap);
            return n;
        }
        if (e >= '1' && e <= '9') {
            int g = (int)(e - '0');
            while (R->i < R->n && rx_isdig(s[R->i]) && g * 10 + (s[R->i] - '0') <= 99) g = g * 10 + (s[R->i++] - '0');
            n = rx_new(R, RX_BACKREF); n->grp = g;
            return n;
        }
        n = rx_new(R, RX_CHAR); n->c = rx_escchar(R, e, 0);
        return n;
    }
    default:
        n = rx_new(R, RX_CHAR); n->c = c;
        return n;
    }
}
static rnode *rx_quant(rxp *R, rnode *a)
{
    const vb_wchar *s = R->s;
    if (!rx_isquant(R)) return a;
    if (a->op == RX_BOL || a->op == RX_EOL || a->op == RX_WORDB || a->op == RX_NWORDB) rx_err(R, 5018, "Unexpected quantifier");
    int min, max;
    unsigned c = s[R->i++];
    if (c == '*') { min = 0; max = -1; }
    else if (c == '+') { min = 1; max = -1; }
    else if (c == '?') { min = 0; max = 1; }
    else {
        min = 0;
        while (rx_isdig(s[R->i])) { if (min < 100000000) min = min * 10 + (s[R->i] - '0'); R->i++; }
        max = min;
        if (s[R->i] == ',') {
            R->i++;
            if (rx_isdig(s[R->i])) { max = 0; while (rx_isdig(s[R->i])) { if (max < 100000000) max = max * 10 + (s[R->i] - '0'); R->i++; } }
            else max = -1;
        }
        R->i++;
        if (max >= 0 && max < min) rx_err(R, 5017, "Syntax error in regular expression");
    }
    rnode *n = rx_new(R, RX_REP);
    n->body = a; n->min = min; n->max = max; n->greedy = 1;
    n->simple = a->op == RX_CHAR || a->op == RX_ANY || a->op == RX_CLASS;
    if (R->i < R->n && s[R->i] == '?') { n->greedy = 0; R->i++; }
    if (rx_isquant(R)) rx_err(R, 5018, "Unexpected quantifier");
    return n;
}
static rnode *rx_seq(rxp *R)
{
    rnode *head = 0, **tail = &head;
    while (R->i < R->n && R->s[R->i] != '|' && R->s[R->i] != ')') {
        rnode *a = rx_quant(R, rx_atom(R));
        *tail = a; tail = &a->next;
    }
    return head;
}
static rnode *rx_alt(rxp *R)
{
    rnode *first = rx_seq(R);
    if (R->i >= R->n || R->s[R->i] != '|') return first;
    plist l = { 0 };
    rnode **v = 0; int n = 0, cap = 0;
    (void)l;
    for (;;) {
        if (n == cap) { int nc = cap ? cap * 2 : 4; rnode **nv = (rnode **)aalloc(R->ar, sizeof(rnode *) * (size_t)nc); if (n) memcpy(nv, v, sizeof(rnode *) * (size_t)n); v = nv; cap = nc; }
        v[n++] = first;
        if (R->i >= R->n || R->s[R->i] != '|') break;
        R->i++;
        first = rx_seq(R);
    }
    rnode *a = rx_new(R, RX_ALT);
    a->alts = v; a->nalts = n;
    return a;
}
static struct jre *js_recompile(const vb_wchar *src, int n, int icase, int multi, int global, int *enum_, const char **emsg)
{
    struct jre *volatile re = (struct jre *)calloc(1, sizeof(struct jre));
    rxp *R = (rxp *)calloc(1, sizeof(rxp));
    R->s = src; R->n = n; R->ar = &re->ar;
    if (setjmp(R->jb)) { *enum_ = R->enum_; *emsg = R->emsg; free(R); js_refree(re); return 0; }
    re->prog = rx_alt(R);
    if (R->i < R->n) rx_err(R, 5017, "Syntax error in regular expression");   /* a ) too many */
    re->ngroups = R->ngroups; re->icase = icase; re->multi = multi; re->global = global;
    re->first = re->prog && re->prog->op == RX_CHAR && !icase ? re->prog->c + 1 : 0;
    free(R);
    return re;
}

typedef struct rxm { const vb_wchar *s; int n, icase, multi, ng, end, abort; int *caps; long steps; } rxm;
typedef struct rk rk;
struct rk { int (*fn)(rxm *M, int i, rk *k); rnode *node; rk *next; int a, b; };
static int rx_m(rxm *M, rnode *n, int i, rk *k);
static int rx_isword(unsigned c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static int rx_inranges(rnode *n, unsigned c)
{
    for (int i = 0; i < n->nrg; i++) if (c >= n->rg[i].lo && c <= n->rg[i].hi) return 1;
    return 0;
}
static int rx_one(rxm *M, rnode *n, unsigned c)  /* one character against CHAR / ANY / CLASS */
{
    if (n->op == RX_CHAR) return c == n->c || (M->icase && rx_lower(c) == rx_lower(n->c));
    if (n->op == RX_ANY) return !is_lt(c);
    int in = rx_inranges(n, c);
    if (!in && M->icase) in = rx_inranges(n, rx_lower(c)) || rx_inranges(n, rx_upper(c));
    return in != n->neg;
}
static int rk_done(rxm *M, int i, rk *k) { (void)k; M->end = i; return 1; }
static int rk_next(rxm *M, int i, rk *k) { return rx_m(M, k->node, i, k->next); }
static int rk_gend(rxm *M, int i, rk *k)
{
    rnode *n = k->node; int g = n->grp;
    int os = M->caps[2 * g], oe = M->caps[2 * g + 1];
    M->caps[2 * g] = k->a; M->caps[2 * g + 1] = i;
    if (rx_m(M, n->next, i, k->next)) return 1;
    M->caps[2 * g] = os; M->caps[2 * g + 1] = oe;
    return 0;
}
static int rx_repn(rxm *M, rnode *n, int i, int count, rk *k);
static int rk_rep(rxm *M, int i, rk *k)
{
    rnode *n = k->node;
    if (i == k->b && k->a > n->min) return 0;    /* an empty pass past the minimum: no further */
    return rx_repn(M, n, i, k->a, k->next);
}
static int rx_repn(rxm *M, rnode *n, int i, int count, rk *k)
{
    int max = n->max < 0 ? 0x7FFFFFFF : n->max;
    rk kb = { rk_rep, n, k, count + 1, i };
    if (count < n->min) return rx_m(M, n->body, i, &kb);
    if (n->greedy) {
        if (count < max && rx_m(M, n->body, i, &kb)) return 1;
        return rx_m(M, n->next, i, k);
    }
    if (rx_m(M, n->next, i, k)) return 1;
    return count < max && rx_m(M, n->body, i, &kb);
}
static int rx_m(rxm *M, rnode *n, int i, rk *k)
{
    volatile char probe = 0;
    if (M->abort || ++M->steps > 200000000L || (vb_stack_lim && (char *)&probe < vb_stack_lim + 65536)) { M->abort = 1; return 0; }
    for (;;) {
        if (!n) return k->fn(M, i, k);
        switch (n->op) {
        case RX_CHAR: case RX_ANY: case RX_CLASS:
            if (i < M->n && rx_one(M, n, M->s[i])) { i++; n = n->next; continue; }
            return 0;
        case RX_BOL: if (i == 0 || (M->multi && is_lt(M->s[i - 1]))) { n = n->next; continue; } return 0;
        case RX_EOL: if (i == M->n || (M->multi && is_lt(M->s[i]))) { n = n->next; continue; } return 0;
        case RX_WORDB: case RX_NWORDB: {
            int a = i > 0 && rx_isword(M->s[i - 1]), b = i < M->n && rx_isword(M->s[i]);
            if ((a != b) == (n->op == RX_WORDB)) { n = n->next; continue; }
            return 0;
        }
        case RX_BACKREF: {
            int g = n->grp;
            if (g > M->ng || M->caps[2 * g] < 0 || M->caps[2 * g + 1] < 0) { n = n->next; continue; }
            int b = M->caps[2 * g], len = M->caps[2 * g + 1] - b;
            if (i + len > M->n) return 0;
            for (int j = 0; j < len; j++) {
                unsigned x = M->s[b + j], y = M->s[i + j];
                if (x != y && !(M->icase && rx_lower(x) == rx_lower(y))) return 0;
            }
            i += len; n = n->next;
            continue;
        }
        case RX_GROUP: {
            if (n->grp < 0) { rk k2 = { rk_next, n->next, k, 0, 0 }; return rx_m(M, n->body, i, &k2); }
            rk k2 = { rk_gend, n, k, i, 0 };
            return rx_m(M, n->body, i, &k2);
        }
        case RX_LOOK: {
            int nc = 2 * (M->ng + 1);
            int *save = (int *)malloc(sizeof(int) * (size_t)nc);
            memcpy(save, M->caps, sizeof(int) * (size_t)nc);
            int send = M->end;
            rk kd = { rk_done, 0, 0, 0, 0 };
            int r = rx_m(M, n->body, i, &kd);
            M->end = send;
            if (n->neg) { memcpy(M->caps, save, sizeof(int) * (size_t)nc); free(save); if (r) return 0; n = n->next; continue; }
            if (!r) { memcpy(M->caps, save, sizeof(int) * (size_t)nc); free(save); return 0; }
            if (rx_m(M, n->next, i, k)) { free(save); return 1; }
            memcpy(M->caps, save, sizeof(int) * (size_t)nc); free(save);
            return 0;
        }
        case RX_ALT:
            for (int a = 0; a < n->nalts; a++) {
                rk k2 = { rk_next, n->next, k, 0, 0 };
                if (rx_m(M, n->alts[a], i, &k2)) return 1;
                if (M->abort) return 0;
            }
            return 0;
        case RX_REP:
            if (n->simple) {
                int max = n->max < 0 ? 0x7FFFFFFF : n->max, cnt = 0, j = i;
                if (n->greedy) {
                    while (cnt < max && j < M->n && rx_one(M, n->body, M->s[j])) { j++; cnt++; }
                    if (cnt < n->min) return 0;
                    for (; cnt >= n->min; cnt--, j--) { if (rx_m(M, n->next, j, k)) return 1; if (M->abort) return 0; }
                    return 0;
                }
                while (cnt < n->min) { if (j < M->n && rx_one(M, n->body, M->s[j])) { j++; cnt++; } else return 0; }
                for (;;) {
                    if (rx_m(M, n->next, j, k)) return 1;
                    if (M->abort || cnt >= max || j >= M->n || !rx_one(M, n->body, M->s[j])) return 0;
                    j++; cnt++;
                }
            }
            return rx_repn(M, n, i, 0, k);
        }
        return 0;
    }
}
/* a match of re in s from start on: 1 (caps: 2 * (ngroups + 1) positions, -1 for none), 0, -1 too deep */
static int js_rexec(struct jre *re, jstr *s, int start, int *caps)
{
    rxm M; memset(&M, 0, sizeof M);
    M.s = s->s; M.n = s->len; M.icase = re->icase; M.multi = re->multi; M.ng = re->ngroups; M.caps = caps;
    for (int i = start; i <= s->len; i++) {
        if (re->first && (i >= s->len || s->s[i] != re->first - 1)) continue;
        for (int g = 0; g < 2 * (re->ngroups + 1); g++) caps[g] = -1;
        rk kd = { rk_done, 0, 0, 0, 0 };
        if (rx_m(&M, re->prog, i, &kd)) { caps[0] = i; caps[1] = M.end; return 1; }
        if (M.abort) return -1;
    }
    return 0;
}
static jobj *js_newregexp(jctx *J, jstr *src, jstr *flags)
{
    int g = 0, ic = 0, m = 0;
    for (int i = 0; flags && i < flags->len; i++) {
        unsigned c = flags->s[i];
        if (c == 'g' && !g) g = 1;
        else if (c == 'i' && !ic) ic = 1;
        else if (c == 'm' && !m) m = 1;
        else { js_err(J, JE_SYNTAX, 5017, "Syntax error in regular expression"); return 0; }
    }
    int num = 0; const char *msg = 0;
    struct jre *re = js_recompile(src->s, src->len, ic, m, g, &num, &msg);
    if (!re) { js_err(J, JE_SYNTAX, num, "%s", msg); return 0; }
    jobj *o = js_onew(J, JC_REGEXP, J->pRegExp);
    o->re = re;
    js_defa(J, o, "source", jstrv(src), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, o, "global", jbool(g), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, o, "ignoreCase", jbool(ic), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, o, "multiline", jbool(m), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, o, "lastIndex", jnum(0), PF_DONTENUM | PF_DONTDELETE);
    return o;
}

/* ---------------------------------------------------------------- the objects of the language */
#define ARG(i) ((i) < argc ? argv[i] : jundef())
static jobj *js_mknat(jctx *J, const char *name, jnat fn, int len, int ctor)
{
    jobj *o = js_onew(J, JC_NATIVE, J->pFunction);
    o->nat = fn; o->nlen = len; o->ctor = ctor; o->nname = name;
    js_defa(J, o, "length", jnum(len), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    return o;
}
static jobj *js_method(jctx *J, jobj *o, const char *name, jnat fn, int len)
{
    jobj *f = js_mknat(J, name, fn, len, 0);
    js_defa(J, o, name, jobjv(f), PF_DONTENUM);
    return f;
}
static jobj *js_ctor(jctx *J, const char *name, jnat fn, int len, jobj *proto)
{
    jobj *c = js_mknat(J, name, fn, len, 1);
    js_defa(J, c, "prototype", jobjv(proto), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, proto, "constructor", jobjv(c), PF_DONTENUM);
    js_defa(J, J->global, name, jobjv(c), PF_DONTENUM);
    return c;
}
static const char *js_classname(jobj *o)
{
    switch (o->cls) {
    case JC_ARRAY: return "Array";
    case JC_FUNC: case JC_NATIVE: return "Function";
    case JC_STRING: return "String";
    case JC_NUMBER: return "Number";
    case JC_BOOLEAN: return "Boolean";
    case JC_DATE: return "Date";
    case JC_REGEXP: return "RegExp";
    case JC_ERROR: return "Error";
    case JC_MATH: return "Math";
    default: return "Object";
    }
}
static jv n_empty(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self) { (void)J; (void)th; (void)argc; (void)argv; (void)isnew; (void)self; return jundef(); }
/* Object */
static jv n_Object(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jv v = ARG(0);
    if (v.t == JT_UNDEF || v.t == JT_NULL) return jobjv(js_onew(J, JC_OBJECT, J->pObject));
    return jobjv(js_toobj(J, v));
}
static jv n_obj_toString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    char b[64];
    snprintf(b, sizeof b, "[object %s]", th.t == JT_OBJ ? js_classname(th.u.o) : th.t == JT_STR ? "String" : th.t == JT_NUM ? "Number" : th.t == JT_BOOL ? "Boolean" : "Object");
    return jstrv(K(J, b));
}
static jv n_obj_toLocaleString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    jv f = th.t == JT_OBJ ? js_getobj(J, th.u.o, K(J, "toString")) : jundef();
    if (js_iscallable(f)) return js_call(J, f, th, 0, 0);
    return jstrv(js_tostr(J, th));
}
static jv n_obj_valueOf(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    jobj *o = js_toobj(J, th);
    return o ? jobjv(o) : jundef();
}
static int js_hasown(jctx *J, jobj *o, jstr *k)
{
    (void)J;
    if (o->cls == JC_ARRAY || o->cls == JC_ARGS) { int i = js_arrindex(k); if (i >= 0) return i < o->alen && o->a[i].t != JT_HOLE; if (js_sa(k, "length")) return 1; }
    if (o->cls == JC_STRING) { int i = js_arrindex(k); if (js_sa(k, "length") || (i >= 0 && i < o->prim.u.s->len)) return 1; }
    return js_own(o, k) != 0;
}
static jv n_obj_hasOwnProperty(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *o = js_toobj(J, th);
    if (!o) return jundef();
    jstr *k = js_tostr(J, ARG(0));
    return jbool(js_hasown(J, o, k));
}
static jv n_obj_isPrototypeOf(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jv v = ARG(0);
    if (v.t != JT_OBJ || th.t != JT_OBJ) return jbool(0);
    for (jobj *q = v.u.o->proto; q; q = q->proto) if (q == th.u.o) return jbool(1);
    (void)J;
    return jbool(0);
}
static jv n_obj_propertyIsEnumerable(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *o = js_toobj(J, th);
    if (!o) return jundef();
    jstr *k = js_tostr(J, ARG(0));
    if (o->cls == JC_ARRAY || o->cls == JC_ARGS) { int i = js_arrindex(k); if (i >= 0) return jbool(i < o->alen && o->a[i].t != JT_HOLE); }
    jprop *p = js_own(o, k);
    return jbool(p && !(p->fl & PF_DONTENUM));
}
/* Function */
static jv n_Function(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jsb b = { 0 };
    jsb_a(&b, "function anonymous(");
    for (int i = 0; i < argc - 1; i++) { if (i) jsb_a(&b, ", "); jsb_s(&b, js_tostr(J, argv[i])); }
    jsb_a(&b, ") {\n");
    if (argc) jsb_s(&b, js_tostr(J, argv[argc - 1]));
    jsb_a(&b, "\n}");
    if (J->thr) { free(b.p); return jundef(); }
    jcerr ce;
    jfn *f = js_compile(J, b.p, b.n, &ce, 0);
    free(b.p);
    if (!f) { js_err(J, JE_SYNTAX, ce.num, "%s", ce.msg); return jundef(); }
    if (f->nf != 1) { js_err(J, JE_SYNTAX, 1002, "Syntax error"); return jundef(); }
    return jobjv(js_closure(J, f->funcs[0]->fn, J->genv));
}
static jv n_fn_toString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    if (th.t == JT_OBJ && th.u.o->cls == JC_FUNC) return jstrv(th.u.o->fn->src);
    if (th.t == JT_OBJ && th.u.o->cls == JC_NATIVE) {
        char b[200]; snprintf(b, sizeof b, "\nfunction %s() {\n    [native code]\n}\n", th.u.o->nname ? th.u.o->nname : "");
        return jstrv(K(J, b));
    }
    js_err(J, JE_TYPE, 5002, "Function expected");
    return jundef();
}
static jv n_fn_call(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    if (!js_iscallable(th)) { js_err(J, JE_TYPE, 5002, "Function expected"); return jundef(); }
    return js_call(J, th, ARG(0), argc > 1 ? argc - 1 : 0, argc > 1 ? argv + 1 : 0);
}
static jv n_fn_apply(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    if (!js_iscallable(th)) { js_err(J, JE_TYPE, 5002, "Function expected"); return jundef(); }
    jv a = ARG(1);
    if (a.t == JT_UNDEF || a.t == JT_NULL) return js_call(J, th, ARG(0), 0, 0);
    if (a.t != JT_OBJ || (a.u.o->cls != JC_ARRAY && a.u.o->cls != JC_ARGS)) { js_err(J, JE_TYPE, 5028, "Array or arguments object expected"); return jundef(); }
    int n = a.u.o->alen;
    jv *av = js_vpush(J, n);
    if (!av) { js_err(J, JE_ERROR, 28, "Out of stack space"); return jundef(); }
    for (int i = 0; i < n; i++) av[i] = a.u.o->a[i].t == JT_HOLE ? jundef() : a.u.o->a[i];
    jv r = js_call(J, th, ARG(0), n, av);
    J->vsp -= n;
    return r;
}
/* Array */
static jobj *js_thisarr(jctx *J, jv th)
{
    if (th.t == JT_OBJ && (th.u.o->cls == JC_ARRAY || th.u.o->cls == JC_ARGS)) return th.u.o;
    js_err(J, JE_TYPE, 5028, "Array or arguments object expected");
    return 0;
}
static jv ael(jobj *a, int i) { return i < a->alen && a->a[i].t != JT_HOLE ? a->a[i] : jundef(); }
static jv n_Array(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jobj *a = js_newarr(J);
    if (argc == 1 && argv[0].t == JT_NUM) {
        double d = argv[0].u.n; uint32_t u = js_d2u32(d);
        if ((double)u != d || u > 0x7FFFFFFE) { js_err(J, JE_RANGE, 5029, "Array length must be a finite positive integer"); return jundef(); }
        js_arrlen(J, a, (int)u);
        return jobjv(a);
    }
    for (int i = 0; i < argc; i++) js_arrset(J, a, i, argv[i]);
    return jobjv(a);
}
static jstr *js_join(jctx *J, jobj *a, jstr *sep)
{
    jsb b = { 0 };
    for (int i = 0; i < a->alen && !J->thr; i++) {
        if (i) jsb_s(&b, sep);
        jv v = ael(a, i);
        if (v.t != JT_UNDEF && v.t != JT_NULL) jsb_s(&b, js_tostr(J, v));
    }
    return jsb_done(J, &b);
}
static jv n_arr_join(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    jstr *sep = argc && argv[0].t != JT_UNDEF ? js_tostr(J, argv[0]) : K(J, ",");
    return jstrv(js_join(J, a, sep));
}
static jv n_arr_toString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    if (th.t != JT_OBJ || th.u.o->cls != JC_ARRAY) { js_err(J, JE_TYPE, 5014, "Array object expected"); return jundef(); }
    return jstrv(js_join(J, th.u.o, K(J, ",")));
}
static jv n_arr_toLocaleString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    jsb b = { 0 };
    for (int i = 0; i < a->alen && !J->thr; i++) {
        if (i) jsb_a(&b, ", ");
        jv v = ael(a, i);
        if (v.t == JT_UNDEF || v.t == JT_NULL) continue;
        jv f = v.t == JT_OBJ ? js_getobj(J, v.u.o, K(J, "toLocaleString")) : jundef();
        jv r = js_iscallable(f) ? js_call(J, f, v, 0, 0) : v;
        jsb_s(&b, js_tostr(J, r));
    }
    return jstrv(jsb_done(J, &b));
}
static jv n_arr_push(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    for (int i = 0; i < argc; i++) js_push(J, a, argv[i]);
    return jnum(a->alen);
}
static jv n_arr_pop(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a || !a->alen) return jundef();
    jv v = ael(a, a->alen - 1);
    a->alen--;
    return v;
}
static jv n_arr_shift(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a || !a->alen) return jundef();
    jv v = ael(a, 0);
    memmove(a->a, a->a + 1, sizeof(jv) * (size_t)(a->alen - 1));
    a->alen--;
    return v;
}
static jv n_arr_unshift(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    if (argc) {
        int n = a->alen;
        js_arrset(J, a, n + argc - 1, jundef());
        memmove(a->a + argc, a->a, sizeof(jv) * (size_t)n);
        for (int i = 0; i < argc; i++) a->a[i] = argv[i];
    }
    return jnum(a->alen);
}
static jv n_arr_reverse(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    for (int i = 0, j = a->alen - 1; i < j; i++, j--) { jv t = a->a[i]; a->a[i] = a->a[j]; a->a[j] = t; }
    return th;
}
static int js_relidx(jctx *J, jv v, int len, int dflt)
{
    if (v.t == JT_UNDEF) return dflt;
    double d = js_tointeger(J, v);
    if (d < 0) { d += len; if (d < 0) d = 0; }
    else if (d > len) d = len;
    return (int)d;
}
static jv n_arr_slice(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    int from = js_relidx(J, ARG(0), a->alen, 0), to = js_relidx(J, ARG(1), a->alen, a->alen);
    jobj *r = js_newarr(J);
    for (int i = from, k = 0; i < to; i++, k++) js_arrset(J, r, k, i < a->alen ? a->a[i] : jhole());
    return jobjv(r);
}
static jv n_arr_splice(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    int len = a->alen, start = js_relidx(J, ARG(0), len, 0);
    double dc = argc < 2 ? len - start : js_tointeger(J, argv[1]);
    if (dc < 0) dc = 0;
    if (dc > len - start) dc = len - start;
    int del = (int)dc, ins = argc > 2 ? argc - 2 : 0;
    jobj *r = js_newarr(J);
    for (int i = 0; i < del; i++) js_arrset(J, r, i, a->a[start + i]);
    int nl = len - del + ins;
    if (ins > del) js_arrset(J, a, nl - 1, jundef());
    memmove(a->a + start + ins, a->a + start + del, sizeof(jv) * (size_t)(len - start - del));
    for (int i = 0; i < ins; i++) a->a[start + i] = argv[2 + i];
    a->alen = nl;
    return jobjv(r);
}
static jv n_arr_concat(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *r = js_newarr(J);
    for (int i = -1; i < argc; i++) {
        jv v = i < 0 ? th : argv[i];
        if (v.t == JT_OBJ && v.u.o->cls == JC_ARRAY) {
            jobj *a = v.u.o; int base = r->alen;
            for (int k = 0; k < a->alen; k++) js_arrset(J, r, base + k, a->a[k]);
            if (a->alen) js_arrlen(J, r, base + a->alen);
        } else js_push(J, r, v);
    }
    return jobjv(r);
}
static int js_sortcmp(jctx *J, jv cmp, jv a, jv b)
{
    if (a.t == JT_HOLE) return b.t == JT_HOLE ? 0 : 1;
    if (b.t == JT_HOLE) return -1;
    if (a.t == JT_UNDEF) return b.t == JT_UNDEF ? 0 : 1;
    if (b.t == JT_UNDEF) return -1;
    if (cmp.t != JT_UNDEF) {
        jv av[2] = { a, b };
        jv *s = js_vpush(J, 2);
        if (s) { s[0] = a; s[1] = b; }
        jv r = js_call(J, cmp, jundef(), 2, s ? s : av);
        if (s) J->vsp -= 2;
        double d = js_tonum(J, r);
        return d < 0 ? -1 : d > 0 ? 1 : 0;
    }
    return js_scmp(js_tostr(J, a), js_tostr(J, b));
}
static jv n_arr_sort(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *a = js_thisarr(J, th);
    if (!a) return jundef();
    jv cmp = ARG(0);
    if (cmp.t != JT_UNDEF && !js_iscallable(cmp)) { js_err(J, JE_TYPE, 5002, "Function expected"); return jundef(); }
    int n = a->alen;
    if (n < 2) return th;
    jobj *volatile tmp = js_newarr(J);           /* (the values in an array of the engine: a root while the comparison runs) */
    js_arrset(J, tmp, 2 * n - 1, jundef());
    jv *v = tmp->a, *t = v + n;
    memcpy(v, a->a, sizeof(jv) * (size_t)n);
    for (int w = 1; w < n && !J->thr; w *= 2) {          /* a merge sort: stable */
        for (int lo = 0; lo < n && !J->thr; lo += 2 * w) {
            int mid = lo + w < n ? lo + w : n, hi = lo + 2 * w < n ? lo + 2 * w : n, i = lo, j = mid, k = lo;
            while (i < mid && j < hi) t[k++] = js_sortcmp(J, cmp, v[j], v[i]) < 0 ? v[j++] : v[i++];
            while (i < mid) t[k++] = v[i++];
            while (j < hi) t[k++] = v[j++];
        }
        memcpy(v, t, sizeof(jv) * (size_t)n);
    }
    if (!J->thr && a->alen == n) memcpy(a->a, v, sizeof(jv) * (size_t)n);
    tmp->alen = 0;
    return th;
}
/* String */
static jstr *js_thisstr(jctx *J, jv th)
{
    if (th.t == JT_STR) return th.u.s;
    if (th.t == JT_OBJ && th.u.o->cls == JC_STRING) return th.u.o->prim.u.s;
    return js_tostr(J, th);
}
static jv n_String(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)self;
    jstr *s = argc ? js_tostr(J, argv[0]) : js_snew(J, 0, 0);
    if (!isnew) return jstrv(s);
    jobj *o = js_onew(J, JC_STRING, J->pString);
    o->prim = jstrv(s);
    return jobjv(o);
}
static jv n_str_fromCharCode(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jstr *s = js_snew(J, 0, argc);
    for (int i = 0; i < argc; i++) s->s[i] = (vb_wchar)(js_touint32(J, argv[i]) & 0xFFFF);
    return jstrv(s);
}
static jv n_str_valueOf(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    if (th.t == JT_STR) return th;
    if (th.t == JT_OBJ && th.u.o->cls == JC_STRING) return th.u.o->prim;
    js_err(J, JE_TYPE, 5005, "String expected");
    return jundef();
}
static jv n_str_charAt(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    double p = js_tointeger(J, ARG(0));
    if (p < 0 || p >= s->len) return jstrv(js_snew(J, 0, 0));
    return jstrv(js_snew(J, s->s + (int)p, 1));
}
static jv n_str_charCodeAt(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    double p = js_tointeger(J, ARG(0));
    if (p < 0 || p >= s->len) return jnum(NAN);
    return jnum(s->s[(int)p]);
}
static int js_sfind(jstr *s, jstr *t, int from)
{
    for (int i = from < 0 ? 0 : from; i + t->len <= s->len; i++)
        if (!memcmp(s->s + i, t->s, sizeof(vb_wchar) * (size_t)t->len)) return i;
    return -1;
}
static jv n_str_indexOf(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th), *t = js_tostr(J, ARG(0));
    double p = js_tointeger(J, ARG(1));
    if (p > s->len) p = s->len;
    return jnum(js_sfind(s, t, (int)(p < 0 ? 0 : p)));
}
static jv n_str_lastIndexOf(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th), *t = js_tostr(J, ARG(0));
    double n = js_tonum(J, ARG(1));
    int p = isnan(n) ? s->len : (int)(n < 0 ? 0 : n > s->len ? s->len : n);
    if (p > s->len - t->len) p = s->len - t->len;
    for (int i = p; i >= 0; i--) if (!memcmp(s->s + i, t->s, sizeof(vb_wchar) * (size_t)t->len)) return jnum(i);
    return jnum(-1);
}
static jv n_str_substring(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    double a = js_tointeger(J, ARG(0)), b = argc > 1 && argv[1].t != JT_UNDEF ? js_tointeger(J, argv[1]) : s->len;
    if (a < 0) a = 0;
    if (a > s->len) a = s->len;
    if (b < 0) b = 0;
    if (b > s->len) b = s->len;
    if (a > b) { double t = a; a = b; b = t; }
    return jstrv(js_ssub(J, s, (int)a, (int)b));
}
static jv n_str_substr(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    double a = js_tointeger(J, ARG(0)), n = argc > 1 && argv[1].t != JT_UNDEF ? js_tointeger(J, argv[1]) : s->len;
    if (a < 0) a = 0;                            /* (JScript: a negative start is 0) */
    if (a > s->len) a = s->len;
    if (n < 0) n = 0;
    if (a + n > s->len) n = s->len - a;
    return jstrv(js_ssub(J, s, (int)a, (int)(a + n)));
}
static jv n_str_slice(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    int a = js_relidx(J, ARG(0), s->len, 0), b = js_relidx(J, ARG(1), s->len, s->len);
    return jstrv(js_ssub(J, s, a, b));
}
static jv n_str_concat(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jsb b = { 0 };
    jsb_s(&b, js_thisstr(J, th));
    for (int i = 0; i < argc; i++) jsb_s(&b, js_tostr(J, argv[i]));
    return jstrv(jsb_done(J, &b));
}
static jv n_str_case(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)   /* toUpperCase ... (the runtime's UCase / LCase) */
{
    (void)argc; (void)argv; (void)isnew;
    jstr *s = js_thisstr(J, th);
    int up = strstr(self->nname, "Upper") != 0;
    vb_i32 m = vb_mark();
    vbs r = up ? vb_ucase(js_tovbs(s)) : vb_lcase(js_tovbs(s));
    jstr *t = js_fromvbs(J, r);
    vb_release(m);
    return jstrv(t);
}
static jv n_str_localeCompare(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th), *t = js_tostr(J, ARG(0));
    vb_i32 m = vb_mark();
    vb_i32 r = vb_scmp(js_tovbs(s), js_tovbs(t), 1);
    vb_release(m);
    if (r == 0) r = js_scmp(s, t);
    return jnum(r < 0 ? -1 : r > 0 ? 1 : 0);
}
static jv n_str_html(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)    /* bold, anchor ... */
{
    (void)isnew;
    static const char *const t[][3] = { { "anchor", "A", "NAME" }, { "big", "BIG", 0 }, { "blink", "BLINK", 0 },
        { "bold", "B", 0 }, { "fixed", "TT", 0 }, { "fontcolor", "FONT", "COLOR" }, { "fontsize", "FONT", "SIZE" },
        { "italics", "I", 0 }, { "link", "A", "HREF" }, { "small", "SMALL", 0 }, { "strike", "STRIKE", 0 },
        { "sub", "SUB", 0 }, { "sup", "SUP", 0 }, { 0, 0, 0 } };
    jstr *s = js_thisstr(J, th);
    int k = 0;
    while (t[k][0] && strcmp(t[k][0], self->nname)) k++;
    jsb b = { 0 };
    jsb_c(&b, '<'); jsb_a(&b, t[k][1]);
    if (t[k][2]) { jsb_c(&b, ' '); jsb_a(&b, t[k][2]); jsb_a(&b, "=\""); jsb_s(&b, js_tostr(J, ARG(0))); jsb_c(&b, '"'); }
    jsb_c(&b, '>'); jsb_s(&b, s); jsb_a(&b, "</"); jsb_a(&b, t[k][1]); jsb_c(&b, '>');
    return jstrv(jsb_done(J, &b));
}
/* the last match (RegExp.$1 ... RegExp.lastMatch) */
static void js_relast(jctx *J, jstr *s, struct jre *re, int *caps)
{
    J->re_input = s;
    J->re_ng = re->ngroups > 9 ? 9 : re->ngroups;
    for (int i = 0; i < 20; i++) J->re_cap[i] = i < 2 * (J->re_ng + 1) ? caps[i] : -1;
}
static jstr *js_recap(jctx *J, int g)
{
    if (!J->re_input || g > J->re_ng || J->re_cap[2 * g] < 0) return js_snew(J, 0, 0);
    return js_ssub(J, J->re_input, J->re_cap[2 * g], J->re_cap[2 * g + 1]);
}
static int js_restatic(jctx *J, jstr *k, jv *out)
{
    if (k->len == 2 && k->s[0] == '$' && k->s[1] >= '1' && k->s[1] <= '9') { *out = jstrv(js_recap(J, k->s[1] - '0')); return 1; }
    if (js_sa(k, "input") || js_sa(k, "$_")) { *out = jstrv(J->re_input ? J->re_input : js_snew(J, 0, 0)); return 1; }
    if (js_sa(k, "lastMatch") || js_sa(k, "$&")) { *out = jstrv(js_recap(J, 0)); return 1; }
    if (js_sa(k, "lastParen") || js_sa(k, "$+")) { *out = jstrv(js_recap(J, J->re_ng)); return 1; }
    if (js_sa(k, "index")) { *out = jnum(J->re_input ? J->re_cap[0] : -1); return 1; }
    if (js_sa(k, "lastIndex")) { *out = jnum(J->re_input ? J->re_cap[1] : -1); return 1; }
    if (js_sa(k, "leftContext") || js_sa(k, "$`")) { *out = jstrv(J->re_input ? js_ssub(J, J->re_input, 0, J->re_cap[0]) : js_snew(J, 0, 0)); return 1; }
    if (js_sa(k, "rightContext") || js_sa(k, "$'")) { *out = jstrv(J->re_input ? js_ssub(J, J->re_input, J->re_cap[1], J->re_input->len) : js_snew(J, 0, 0)); return 1; }
    return 0;
}
static int *js_capbuf(struct jre *re) { return (int *)malloc(sizeof(int) * (size_t)(2 * (re->ngroups + 1))); }
/* one match of a RegExp: the array exec gives, or null */
static jv js_reexec(jctx *J, jobj *ro, jstr *s)
{
    struct jre *re = ro->re;
    int start = 0;
    if (re->global) {
        double li = js_tointeger(J, js_getobj(J, ro, K(J, "lastIndex")));
        if (li < 0 || li > s->len) { js_putobj(J, ro, K(J, "lastIndex"), jnum(0)); return jnull(); }
        start = (int)li;
    }
    int *caps = js_capbuf(re);
    int r = js_rexec(re, s, start, caps);
    if (r < 0) { free(caps); js_err(J, JE_ERROR, 28, "Out of stack space"); return jundef(); }
    if (!r) { free(caps); if (re->global) js_putobj(J, ro, K(J, "lastIndex"), jnum(0)); return jnull(); }
    if (re->global) js_putobj(J, ro, K(J, "lastIndex"), jnum(caps[1]));
    js_relast(J, s, re, caps);
    jobj *a = js_newarr(J);
    for (int g = 0; g <= re->ngroups; g++) js_arrset(J, a, g, jstrv(caps[2 * g] < 0 ? js_snew(J, 0, 0) : js_ssub(J, s, caps[2 * g], caps[2 * g + 1])));
    js_defa(J, a, "index", jnum(caps[0]), 0);
    js_defa(J, a, "lastIndex", jnum(caps[1]), 0);
    js_defa(J, a, "input", jstrv(s), 0);
    free(caps);
    return jobjv(a);
}
static jobj *js_toregexp(jctx *J, jv v)
{
    if (v.t == JT_OBJ && v.u.o->cls == JC_REGEXP) return v.u.o;
    return js_newregexp(J, v.t == JT_UNDEF ? js_snew(J, 0, 0) : js_tostr(J, v), 0);
}
static jv n_str_match(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    jobj *ro = js_toregexp(J, ARG(0));
    if (!ro) return jundef();
    if (!ro->re->global) return js_reexec(J, ro, s);
    jobj *a = js_newarr(J);
    int *caps = js_capbuf(ro->re), pos = 0;
    while (pos <= s->len) {
        int r = js_rexec(ro->re, s, pos, caps);
        if (r < 0) { free(caps); js_err(J, JE_ERROR, 28, "Out of stack space"); return jundef(); }
        if (!r) break;
        js_relast(J, s, ro->re, caps);
        js_push(J, a, jstrv(js_ssub(J, s, caps[0], caps[1])));
        pos = caps[1] > caps[0] ? caps[1] : caps[1] + 1;
    }
    free(caps);
    js_putobj(J, ro, K(J, "lastIndex"), jnum(0));
    return a->alen ? jobjv(a) : jnull();
}
static jv n_str_search(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    jobj *ro = js_toregexp(J, ARG(0));
    if (!ro) return jundef();
    int *caps = js_capbuf(ro->re);
    int r = js_rexec(ro->re, s, 0, caps), at = -1;
    if (r > 0) { at = caps[0]; js_relast(J, s, ro->re, caps); }
    free(caps);
    if (r < 0) js_err(J, JE_ERROR, 28, "Out of stack space");
    return jnum(at);
}
/* the text that replaces a match: $$ $& $` $' $1 ... $99 */
static void js_subst(jctx *J, jsb *b, jstr *rep, jstr *s, int *caps, int ng)
{
    (void)J;
    for (int i = 0; i < rep->len; i++) {
        unsigned c = rep->s[i];
        if (c != '$' || i + 1 >= rep->len) { jsb_c(b, c); continue; }
        unsigned d = rep->s[i + 1];
        if (d == '$') { jsb_c(b, '$'); i++; }
        else if (d == '&') { jsb_w(b, s->s + caps[0], caps[1] - caps[0]); i++; }
        else if (d == '`') { jsb_w(b, s->s, caps[0]); i++; }
        else if (d == '\'') { jsb_w(b, s->s + caps[1], s->len - caps[1]); i++; }
        else if (d >= '0' && d <= '9') {
            int g = (int)(d - '0'), used = 1;
            if (i + 2 < rep->len && rep->s[i + 2] >= '0' && rep->s[i + 2] <= '9' && g * 10 + (rep->s[i + 2] - '0') <= ng) { g = g * 10 + (rep->s[i + 2] - '0'); used = 2; }
            if (g < 1 || g > ng) { jsb_c(b, c); continue; }
            if (caps[2 * g] >= 0) jsb_w(b, s->s + caps[2 * g], caps[2 * g + 1] - caps[2 * g]);
            i += used;
        } else jsb_c(b, c);
    }
}
static void js_repl1(jctx *J, jsb *b, jv rep, jstr *reps, jstr *s, int *caps, int ng)
{
    if (!js_iscallable(rep)) { js_subst(J, b, reps, s, caps, ng); return; }
    int n = ng + 3;
    jv *av = js_vpush(J, n);
    if (!av) { js_err(J, JE_ERROR, 28, "Out of stack space"); return; }
    for (int g = 0; g <= ng; g++) av[g] = jstrv(caps[2 * g] < 0 ? js_snew(J, 0, 0) : js_ssub(J, s, caps[2 * g], caps[2 * g + 1]));
    av[ng + 1] = jnum(caps[0]); av[ng + 2] = jstrv(s);
    jv r = js_call(J, rep, jundef(), n, av);
    J->vsp -= n;
    if (!J->thr) jsb_s(b, js_tostr(J, r));
}
static jv n_str_replace(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    jv pat = ARG(0), rep = ARG(1);
    jstr *reps = js_iscallable(rep) ? 0 : js_tostr(J, rep);
    if (J->thr) return jundef();
    jsb b = { 0 };
    if (pat.t == JT_OBJ && pat.u.o->cls == JC_REGEXP) {
        struct jre *re = pat.u.o->re;
        int *caps = js_capbuf(re), pos = 0, last = 0;
        while (pos <= s->len && !J->thr) {
            int r = js_rexec(re, s, pos, caps);
            if (r < 0) { js_err(J, JE_ERROR, 28, "Out of stack space"); break; }
            if (!r) break;
            js_relast(J, s, re, caps);
            jsb_w(&b, s->s + last, caps[0] - last);
            js_repl1(J, &b, rep, reps, s, caps, re->ngroups);
            last = caps[1];
            pos = caps[1] > caps[0] ? caps[1] : caps[1] + 1;
            if (!re->global) break;
        }
        free(caps);
        if (re->global) js_putobj(J, pat.u.o, K(J, "lastIndex"), jnum(0));
        if (J->thr) { free(b.p); return jundef(); }
        jsb_w(&b, s->s + last, s->len - last);
        return jstrv(jsb_done(J, &b));
    }
    jstr *t = js_tostr(J, pat);
    int at = js_sfind(s, t, 0);
    if (at < 0) return jstrv(s);
    int caps[2] = { at, at + t->len };
    jsb_w(&b, s->s, at);
    if (reps) jsb_s(&b, reps);                   /* (JScript: no $ patterns when the pattern is a string) */
    else js_repl1(J, &b, rep, reps, s, caps, 0);
    if (J->thr) { free(b.p); return jundef(); }
    jsb_w(&b, s->s + at + t->len, s->len - at - t->len);
    return jstrv(jsb_done(J, &b));
}
static jv n_str_split(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jstr *s = js_thisstr(J, th);
    jobj *a = js_newarr(J);
    uint32_t lim = argc > 1 && argv[1].t != JT_UNDEF ? js_touint32(J, argv[1]) : 0xFFFFFFFFu;
    if (lim == 0) return jobjv(a);
    jv sep = ARG(0);
    if (sep.t == JT_UNDEF) { js_push(J, a, jstrv(s)); return jobjv(a); }
    if (sep.t == JT_OBJ && sep.u.o->cls == JC_REGEXP) {
        struct jre *re = sep.u.o->re;
        int *caps = js_capbuf(re);
        if (!s->len) {
            int r = js_rexec(re, s, 0, caps);
            if (r <= 0 || caps[1] != 0) js_push(J, a, jstrv(s));
            free(caps);
            return jobjv(a);
        }
        int p = 0, q = 0;
        while (q < s->len) {
            int r = js_rexec(re, s, q, caps);
            if (r < 0) { free(caps); js_err(J, JE_ERROR, 28, "Out of stack space"); return jundef(); }
            if (!r || caps[0] >= s->len) break;
            int i = caps[0], e = caps[1];
            if (e == p || (e == i && i == p)) { q = i + 1; continue; }
            if (i > p) js_push(J, a, jstrv(js_ssub(J, s, p, i)));   /* (JScript: no empty strings, no captures) */
            if ((uint32_t)a->alen >= lim) { free(caps); return jobjv(a); }
            p = e; q = e > i ? e : e + 1;
        }
        free(caps);
        if (p < s->len) js_push(J, a, jstrv(js_ssub(J, s, p, s->len)));
        return jobjv(a);
    }
    jstr *t = js_tostr(J, sep);
    if (!t->len) {
        for (int i = 0; i < s->len && (uint32_t)a->alen < lim; i++) js_push(J, a, jstrv(js_snew(J, s->s + i, 1)));
        return jobjv(a);
    }
    int p = 0;
    for (;;) {
        int at = js_sfind(s, t, p);
        if (at < 0) break;
        js_push(J, a, jstrv(js_ssub(J, s, p, at)));
        if ((uint32_t)a->alen >= lim) return jobjv(a);
        p = at + t->len;
    }
    js_push(J, a, jstrv(js_ssub(J, s, p, s->len)));
    return jobjv(a);
}
/* Number, Boolean */
static jv n_Number(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)self;
    double d = argc ? js_tonum(J, argv[0]) : 0;
    if (!isnew) return jnum(d);
    jobj *o = js_onew(J, JC_NUMBER, J->pNumber);
    o->prim = jnum(d);
    return jobjv(o);
}
static int js_thisnum(jctx *J, jv th, double *d)
{
    if (th.t == JT_NUM) { *d = th.u.n; return 1; }
    if (th.t == JT_OBJ && th.u.o->cls == JC_NUMBER) { *d = th.u.o->prim.u.n; return 1; }
    js_err(J, JE_TYPE, 5001, "Number expected");
    return 0;
}
static jv n_num_valueOf(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    double d; return js_thisnum(J, th, &d) ? jnum(d) : jundef();
}
static jv n_num_toString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    double d;
    if (!js_thisnum(J, th, &d)) return jundef();
    int radix = argc && argv[0].t != JT_UNDEF ? (int)js_tointeger(J, argv[0]) : 10;
    if (radix < 2 || radix > 36) { js_err(J, JE_RANGE, 5, "Invalid procedure call or argument"); return jundef(); }
    if (radix == 10 || isnan(d) || isinf(d)) return jstrv(js_numstr(J, d));
    char buf[1200]; int k = 0, neg = d < 0;
    double a = fabs(d), ip = floor(a), fp = a - ip;
    char tmp[1100]; int t = 0;
    do { double q = floor(ip / radix); int r = (int)(ip - q * radix); tmp[t++] = "0123456789abcdefghijklmnopqrstuvwxyz"[r < 0 ? 0 : r]; ip = q; } while (ip >= 1 && t < 1090);
    if (neg) buf[k++] = '-';
    while (t) buf[k++] = tmp[--t];
    if (fp > 0) {
        buf[k++] = '.';
        for (int i = 0; i < 52 && fp > 0 && k < (int)sizeof buf - 2; i++) { fp *= radix; int dg = (int)floor(fp); buf[k++] = "0123456789abcdefghijklmnopqrstuvwxyz"[dg]; fp -= dg; }
    }
    buf[k] = 0;
    return jstrv(K(J, buf));
}
static jv n_num_toLocaleString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    double d;
    if (!js_thisnum(J, th, &d)) return jundef();
    if (isnan(d) || isinf(d)) return jstrv(js_numstr(J, d));
    vb_i32 m = vb_mark();
    jstr *r = js_fromvbs(J, vb_formatnumber(vb_v_d(d), 2, -2, -2, -2, 0));
    vb_release(m);
    return jstrv(r);
}
static jv n_num_toFixed(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    double d;
    if (!js_thisnum(J, th, &d)) return jundef();
    double f = js_tointeger(J, ARG(0));
    if (f < 0 || f > 20) { js_err(J, JE_RANGE, 5026, "The number of fractional digits is out of range"); return jundef(); }
    if (isnan(d) || fabs(d) >= 1e21) return jstrv(js_numstr(J, d));
    char buf[400];
    snprintf(buf, sizeof buf, "%.*f", (int)f, d);
    js_fixdp(buf);
    if (!strncmp(buf, "-0", 2) && !strpbrk(buf + 1, "123456789")) memmove(buf, buf + 1, strlen(buf));
    return jstrv(K(J, buf));
}
static jv n_num_toExponential(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    double d;
    if (!js_thisnum(J, th, &d)) return jundef();
    if (isnan(d) || isinf(d)) return jstrv(js_numstr(J, d));
    char buf[400], dig[40];
    int ex;
    if (ARG(0).t == JT_UNDEF) {
        int nd;
        if (d == 0) { dig[0] = '0'; dig[1] = 0; ex = 0; nd = 1; }
        else nd = js_digits(fabs(d), dig, &ex);
        snprintf(buf, sizeof buf, "%s%c%s%s", d < 0 ? "-" : "", dig[0], nd > 1 ? "." : "", dig + 1);
    } else {
        double f = js_tointeger(J, argv[0]);
        if (f < 0 || f > 20) { js_err(J, JE_RANGE, 5026, "The number of fractional digits is out of range"); return jundef(); }
        char t[100]; snprintf(t, sizeof t, "%.*e", (int)f, fabs(d)); js_fixdp(t);
        char *e = strchr(t, 'e'); *e = 0; ex = atoi(e + 1);
        snprintf(buf, sizeof buf, "%s%s", d < 0 ? "-" : "", t);
    }
    size_t L = strlen(buf);
    snprintf(buf + L, sizeof buf - L, "e%c%d", ex < 0 ? '-' : '+', abs(ex));
    return jstrv(K(J, buf));
}
static jv n_num_toPrecision(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    double d;
    if (!js_thisnum(J, th, &d)) return jundef();
    if (ARG(0).t == JT_UNDEF || isnan(d) || isinf(d)) return jstrv(js_numstr(J, d));
    double p = js_tointeger(J, argv[0]);
    if (p < 1 || p > 21) { js_err(J, JE_RANGE, 5027, "The precision is out of range"); return jundef(); }
    char t[100]; snprintf(t, sizeof t, "%.*e", (int)p - 1, fabs(d)); js_fixdp(t);
    char *e = strchr(t, 'e'); int ex = atoi(e + 1); *e = 0;
    char dig[40]; int nd = 0;
    for (char *q = t; *q; q++) if (isdigit((unsigned char)*q)) dig[nd++] = *q;
    dig[nd] = 0;
    char buf[200]; char *q = buf;
    if (d < 0) *q++ = '-';
    if (d != 0 && (ex < -6 || ex >= p)) {
        *q++ = dig[0];
        if (nd > 1) { *q++ = '.'; memcpy(q, dig + 1, (size_t)nd - 1); q += nd - 1; }
        q += sprintf(q, "e%c%d", ex < 0 ? '-' : '+', abs(ex));
    } else if (ex >= 0) {
        memcpy(q, dig, (size_t)ex + 1); q += ex + 1;
        if (nd > ex + 1) { *q++ = '.'; memcpy(q, dig + ex + 1, (size_t)(nd - ex - 1)); q += nd - ex - 1; }
    } else {
        *q++ = '0'; *q++ = '.';
        for (int i = 0; i < -ex - 1; i++) *q++ = '0';
        memcpy(q, dig, (size_t)nd); q += nd;
    }
    *q = 0;
    return jstrv(K(J, buf));
}
static jv n_Boolean(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)self;
    int b = js_tobool(ARG(0));
    if (!isnew) return jbool(b);
    jobj *o = js_onew(J, JC_BOOLEAN, J->pBoolean);
    o->prim = jbool(b);
    return jobjv(o);
}
static jv n_bool_valueOf(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew;
    int b;
    if (th.t == JT_BOOL) b = th.u.b;
    else if (th.t == JT_OBJ && th.u.o->cls == JC_BOOLEAN) b = th.u.o->prim.u.b;
    else { js_err(J, JE_TYPE, 5010, "Boolean expected"); return jundef(); }
    if (!strcmp(self->nname, "toString")) return jstrv(K(J, b ? "true" : "false"));
    return jbool(b);
}
/* Math */
static jv n_math(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew;
    const char *f = self->nname;
    if (!strcmp(f, "max") || !strcmp(f, "min")) {
        int mx = f[1] == 'a';
        double r = mx ? -INFINITY : INFINITY;
        for (int i = 0; i < argc; i++) {
            double x = js_tonum(J, argv[i]);
            if (isnan(x)) r = NAN;
            else if (!isnan(r) && (mx ? (x > r || (x == 0 && r == 0 && !signbit(x))) : (x < r || (x == 0 && r == 0 && signbit(x))))) r = x;
        }
        return jnum(r);
    }
    if (!strcmp(f, "random")) {
        J->rnd ^= J->rnd << 13; J->rnd ^= J->rnd >> 17; J->rnd ^= J->rnd << 5;
        unsigned a = J->rnd;
        J->rnd ^= J->rnd << 13; J->rnd ^= J->rnd >> 17; J->rnd ^= J->rnd << 5;
        return jnum(((double)(a >> 5) * 67108864.0 + (double)(J->rnd >> 6)) / 9007199254740992.0);
    }
    double x = js_tonum(J, ARG(0));
    if (!strcmp(f, "abs")) return jnum(fabs(x));
    if (!strcmp(f, "acos")) return jnum(acos(x));
    if (!strcmp(f, "asin")) return jnum(asin(x));
    if (!strcmp(f, "atan")) return jnum(atan(x));
    if (!strcmp(f, "atan2")) return jnum(atan2(x, js_tonum(J, ARG(1))));
    if (!strcmp(f, "ceil")) return jnum(ceil(x));
    if (!strcmp(f, "cos")) return jnum(cos(x));
    if (!strcmp(f, "exp")) return jnum(exp(x));
    if (!strcmp(f, "floor")) return jnum(floor(x));
    if (!strcmp(f, "log")) return jnum(log(x));
    if (!strcmp(f, "pow")) {
        double y = js_tonum(J, ARG(1));
        if (isnan(y)) return jnum(NAN);
        if ((x == 1 || x == -1) && isinf(y)) return jnum(NAN);
        return jnum(pow(x, y));
    }
    if (!strcmp(f, "round")) return jnum(isnan(x) || isinf(x) ? x : (x < 0 && x >= -0.5) ? -0.0 : floor(x + 0.5));
    if (!strcmp(f, "sin")) return jnum(sin(x));
    if (!strcmp(f, "sqrt")) return jnum(sqrt(x));
    if (!strcmp(f, "tan")) return jnum(tan(x));
    return jnum(NAN);
}
/* Date: the time values of ECMAScript (milliseconds since 1970 UTC) */
#define MSDAY 86400000.0
static double d_day(double t) { return floor(t / MSDAY); }
static double d_dayfromyear(double y) { return 365 * (y - 1970) + floor((y - 1969) / 4) - floor((y - 1901) / 100) + floor((y - 1601) / 400); }
static int d_leap(double y) { return fmod(y, 4) == 0 && (fmod(y, 100) != 0 || fmod(y, 400) == 0); }
static double d_year(double t)
{
    double y = floor(t / (MSDAY * 365.2425)) + 1970;
    while (d_dayfromyear(y) * MSDAY > t) y--;
    while (d_dayfromyear(y + 1) * MSDAY <= t) y++;
    return y;
}
static const int d_cum[2][13] = { { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365 }, { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335, 366 } };
static void d_split(double t, int f[7])          /* year, month, date, hours, minutes, seconds, ms; f[7]... weekday via d_wday */
{
    double y = d_year(t);
    int L = d_leap(y), dy = (int)(d_day(t) - d_dayfromyear(y)), m = 0;
    while (m < 11 && dy >= d_cum[L][m + 1]) m++;
    double tw = fmod(t, MSDAY); if (tw < 0) tw += MSDAY;
    f[0] = (int)y; f[1] = m; f[2] = dy - d_cum[L][m] + 1;
    f[3] = (int)(tw / 3600000); f[4] = (int)fmod(floor(tw / 60000), 60); f[5] = (int)fmod(floor(tw / 1000), 60); f[6] = (int)fmod(tw, 1000);
}
static int d_wday(double t) { double w = fmod(d_day(t) + 4, 7); if (w < 0) w += 7; return (int)w; }
static double d_makeday(double y, double m, double dt)
{
    if (isnan(y) || isnan(m) || isnan(dt) || isinf(y) || isinf(m) || isinf(dt)) return NAN;
    y = trunc(y); m = trunc(m); dt = trunc(dt);
    double ym = y + floor(m / 12), mn = fmod(m, 12);
    if (mn < 0) mn += 12;
    return d_dayfromyear(ym) + d_cum[d_leap(ym)][(int)mn] + dt - 1;
}
static double d_maketime(double h, double mi, double s, double ms)
{
    if (isnan(h) || isnan(mi) || isnan(s) || isnan(ms) || isinf(h) || isinf(mi) || isinf(s) || isinf(ms)) return NAN;
    return trunc(h) * 3600000 + trunc(mi) * 60000 + trunc(s) * 1000 + trunc(ms);
}
static double d_clip(double t) { if (isnan(t) || fabs(t) > 8.64e15) return NAN; return trunc(t) + 0.0; }
static long long d_civil(int y, int m, int d)    /* days since 1970 of a date of the calendar (m 1..12) */
{
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400), doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1), doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}
static double d_tzoff(double t)                  /* local time - UTC, at the UTC time t (ms) */
{
    if (isnan(t)) return 0;
    double s = floor(t / 1000);
    if (s < 0) s = 0;
    if (s > 32503680000.0) s = 32503680000.0;
    time_t tt = (time_t)s;
    struct tm lt;
#ifdef _WIN32
    struct tm *lp = localtime(&tt);
    if (!lp) return 0;
    lt = *lp;
#else
    if (!localtime_r(&tt, &lt)) return 0;
#endif
    double loc = (double)d_civil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) * 86400 + lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec;
    return (loc - (double)(long long)tt) * 1000;
}
static double d_local(double t) { return t + d_tzoff(t); }
static double d_utc(double t) { return t - d_tzoff(t - d_tzoff(t)); }
#ifdef _WIN32
__declspec(dllimport) void __stdcall GetSystemTimeAsFileTime(unsigned long long *ft);
#endif
static double d_now(void)
{
#ifdef _WIN32
    unsigned long long ft = 0;
    GetSystemTimeAsFileTime(&ft);
    return floor((double)(ft / 10000ULL) - 11644473600000.0);
#else
    struct timeval tv; gettimeofday(&tv, 0);
    return (double)tv.tv_sec * 1000 + tv.tv_usec / 1000;
#endif
}
static const char *const d_wd[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static const char *const d_wdl[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char *const d_mo[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static const char *const d_mol[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
static void d_zone(double t, char *b, size_t n)
{
    int off = (int)(d_tzoff(t) / 60000);
    if (!off) snprintf(b, n, "UTC");
    else snprintf(b, n, "UTC%c%02d%02d", off < 0 ? '-' : '+', abs(off) / 60, abs(off) % 60);
}
static void d_year_text(int y, char *b, size_t n) { if (y > 0) snprintf(b, n, "%d", y); else snprintf(b, n, "%d B.C.", 1 - y); }
static jstr *d_text(jctx *J, double t, int kind)   /* 0 toString, 1 UTC, 2 date, 3 time, 4 locale, 5 locale date, 6 locale time */
{
    if (isnan(t)) return K(J, "NaN");
    char b[200], z[32], y[32];
    int f[7];
    double lt = kind == 1 ? t : d_local(t);
    d_split(lt, f);
    int wd = d_wday(lt);
    d_zone(t, z, sizeof z);
    d_year_text(f[0], y, sizeof y);
    int h12 = f[3] % 12 ? f[3] % 12 : 12;
    switch (kind) {
    case 0: snprintf(b, sizeof b, "%s %s %d %02d:%02d:%02d %s %s", d_wd[wd], d_mo[f[1]], f[2], f[3], f[4], f[5], z, y); break;
    case 1: snprintf(b, sizeof b, "%s, %d %s %s %02d:%02d:%02d UTC", d_wd[wd], f[2], d_mo[f[1]], y, f[3], f[4], f[5]); break;
    case 2: snprintf(b, sizeof b, "%s %s %d %s", d_wd[wd], d_mo[f[1]], f[2], y); break;
    case 3: snprintf(b, sizeof b, "%02d:%02d:%02d %s", f[3], f[4], f[5], z); break;
    case 4: snprintf(b, sizeof b, "%s, %s %d, %s %d:%02d:%02d %s", d_wdl[wd], d_mol[f[1]], f[2], y, h12, f[4], f[5], f[3] < 12 ? "AM" : "PM"); break;
    case 5: snprintf(b, sizeof b, "%s, %s %d, %s", d_wdl[wd], d_mol[f[1]], f[2], y); break;
    default: snprintf(b, sizeof b, "%d:%02d:%02d %s", h12, f[4], f[5], f[3] < 12 ? "AM" : "PM"); break;
    }
    return K(J, b);
}
static double js_dateparse(jstr *s)              /* the texts toString / toUTCString give, "Month d, yyyy", m/d/yyyy */
{
    char *u = js_utf8(s->s, s->len), *p = u;
    double num[8]; int nn = 0, mon = -1, pm = -1, utc = 0, off = 0, hasoff = 0, bc = 0;
    double h = 0, mi = 0, se = 0; int hastime = 0;
    double md[3] = { 0, 0, 0 }; int nmd = 0;
    while (*p) {
        if (isspace((unsigned char)*p) || *p == ',') { p++; continue; }
        if (isalpha((unsigned char)*p)) {
            char w[32]; int k = 0;
            while (isalpha((unsigned char)*p) || *p == '.') { if (k < 31) w[k++] = (char)tolower((unsigned char)*p); p++; }
            w[k] = 0;
            if (!strcmp(w, "am") || !strcmp(w, "a.m.")) pm = 0;
            else if (!strcmp(w, "pm") || !strcmp(w, "p.m.")) pm = 1;
            else if (!strcmp(w, "utc") || !strcmp(w, "gmt") || !strcmp(w, "z") || !strcmp(w, "ut")) {
                utc = 1;
                if (*p == '+' || *p == '-') {
                    int sg = *p == '-' ? -1 : 1; p++;
                    int v = 0, nd = 0; while (isdigit((unsigned char)*p)) { v = v * 10 + (*p++ - '0'); nd++; }
                    if (*p == ':') { p++; int v2 = 0; while (isdigit((unsigned char)*p)) v2 = v2 * 10 + (*p++ - '0'); v = v * 100 + v2; nd = 4; }
                    off = sg * (nd <= 2 ? v * 60 : (v / 100) * 60 + v % 100); hasoff = 1;
                }
            }
            else if (!strcmp(w, "b.c.") || !strcmp(w, "bc")) bc = 1;
            else if (!strcmp(w, "est") || !strcmp(w, "edt") || !strcmp(w, "cst") || !strcmp(w, "cdt") || !strcmp(w, "mst") || !strcmp(w, "mdt") || !strcmp(w, "pst") || !strcmp(w, "pdt")) {
                static const char *const zn[] = { "est", "edt", "cst", "cdt", "mst", "mdt", "pst", "pdt" };
                static const int zo[] = { -300, -240, -360, -300, -420, -360, -480, -420 };
                for (int i = 0; i < 8; i++) if (!strcmp(w, zn[i])) off = zo[i];
                utc = 1; hasoff = 1;
            } else if (k >= 3) {
                for (int i = 0; i < 12; i++) if (tolower((unsigned char)d_mo[i][0]) == w[0] && d_mo[i][1] == w[1] && d_mo[i][2] == w[2]) mon = i;
            }
            continue;
        }
        if (isdigit((unsigned char)*p) || ((*p == '+' || *p == '-') && isdigit((unsigned char)p[1]))) {
            int sg = 1;
            if (*p == '+' || *p == '-') { if (utc && !hasoff) { sg = *p == '-' ? -1 : 1; p++; int v = 0, nd = 0; while (isdigit((unsigned char)*p)) { v = v * 10 + (*p++ - '0'); nd++; } off = sg * (nd <= 2 ? v * 60 : (v / 100) * 60 + v % 100); hasoff = 1; continue; } sg = *p == '-' ? -1 : 1; p++; }
            double v = 0;
            while (isdigit((unsigned char)*p)) v = v * 10 + (*p++ - '0');
            if (*p == ':') {
                h = v; p++; mi = 0; while (isdigit((unsigned char)*p)) mi = mi * 10 + (*p++ - '0');
                if (*p == ':') { p++; se = 0; while (isdigit((unsigned char)*p)) se = se * 10 + (*p++ - '0'); if (*p == '.') { p++; while (isdigit((unsigned char)*p)) p++; } }
                hastime = 1;
                continue;
            }
            if (*p == '/') {
                md[0] = v; nmd = 1;
                while (*p == '/' && nmd < 3) { p++; double x = 0; while (isdigit((unsigned char)*p)) x = x * 10 + (*p++ - '0'); md[nmd++] = x; }
                continue;
            }
            if (nn < 8) num[nn++] = sg * v;
            continue;
        }
        free(u); return NAN;
    }
    free(u);
    double y, m, d;
    if (nmd == 3) {
        if (md[0] > 31) { y = md[0]; m = md[1] - 1; d = md[2]; }
        else { m = md[0] - 1; d = md[1]; y = md[2]; }
    } else if (nmd == 2 && nn >= 1) { m = md[0] - 1; d = md[1]; y = num[0]; }
    else if (mon >= 0 && nn >= 2) {
        m = mon;
        if (num[0] > 31) { y = num[0]; d = num[1]; } else { d = num[0]; y = num[1]; }
    } else return NAN;
    if (y >= 0 && y < 100 && !bc) y += 1900;
    if (bc) y = 1 - y;
    if (pm == 1 && h < 12) h += 12;
    if (pm == 0 && h == 12) h = 0;
    (void)hastime;
    double t = d_makeday(y, m, d) * MSDAY + d_maketime(h, mi, se, 0);
    if (utc) t -= off * 60000.0;
    else t = d_utc(t);
    return d_clip(t);
}
static double js_vbdate2t(double d)              /* a Date of VB (local) -> a time value */
{
    double days = trunc(d), frac = fabs(d - days);
    double loc = (days - 25569) * MSDAY + floor(frac * MSDAY + 0.5);
    return d_utc(loc);
}
static double js_t2vbdate(double t)
{
    double loc = d_local(t);
    double days = floor(loc / MSDAY), frac = (loc - days * MSDAY) / MSDAY;
    days += 25569;
    return days < 0 ? days - frac : days + frac;
}
static double js_varnum(jctx *J, jobj *o) { (void)J; return o->var.vt == VT_DATE ? js_vbdate2t(o->var.u.d) : vb_v2d(o->var); }
static jstr *js_vartext(jctx *J, jobj *o)
{
    if (o->var.vt == VT_DATE) return d_text(J, js_vbdate2t(o->var.u.d), 0);
    if (o->cls != JC_VARIANT) return K(J, "[object]");
    vb_i32 m = vb_mark();
    jstr *r = (o->var.vt & VT_ARRAY) ? K(J, "unknown") : js_fromvbs(J, vb_v2s(o->var));
    vb_release(m);
    return r;
}
static jv n_Date(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)self;
    if (!isnew) return jstrv(d_text(J, d_now(), 0));
    double t;
    if (argc == 0) t = d_now();
    else if (argc == 1) {
        jv v = argv[0];
        if (v.t == JT_OBJ && v.u.o->cls == JC_VARIANT && v.u.o->var.vt == VT_DATE) t = js_vbdate2t(v.u.o->var.u.d);
        else if (v.t == JT_OBJ && v.u.o->cls == JC_DATE) t = v.u.o->prim.u.n;
        else {
            v = js_toprim(J, v, 0);
            t = v.t == JT_STR ? js_dateparse(v.u.s) : d_clip(js_tonum(J, v));
        }
    } else {
        double a[7] = { 0, 0, 1, 0, 0, 0, 0 };
        for (int i = 0; i < 7 && i < argc; i++) a[i] = js_tonum(J, argv[i]);
        if (!isnan(a[0]) && trunc(a[0]) >= 0 && trunc(a[0]) <= 99) a[0] = 1900 + trunc(a[0]);
        t = d_clip(d_utc(d_makeday(a[0], a[1], a[2]) * MSDAY + d_maketime(a[3], a[4], a[5], a[6])));
    }
    jobj *o = js_onew(J, JC_DATE, J->pDate);
    o->prim = jnum(t);
    return jobjv(o);
}
static jv n_date_UTC(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    double a[7] = { NAN, NAN, 1, 0, 0, 0, 0 };
    for (int i = 0; i < 7 && i < argc; i++) a[i] = js_tonum(J, argv[i]);
    if (!isnan(a[0]) && trunc(a[0]) >= 0 && trunc(a[0]) <= 99) a[0] = 1900 + trunc(a[0]);
    return jnum(d_clip(d_makeday(a[0], a[1], a[2]) * MSDAY + d_maketime(a[3], a[4], a[5], a[6])));
}
static jv n_date_parse(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    return jnum(js_dateparse(js_tostr(J, ARG(0))));
}
static jobj *js_thisdate(jctx *J, jv th)
{
    if (th.t == JT_OBJ && th.u.o->cls == JC_DATE) return th.u.o;
    js_err(J, JE_TYPE, 5006, "Date object expected");
    return 0;
}
static jv n_date_get(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew;
    jobj *o = js_thisdate(J, th);
    if (!o) return jundef();
    double t = o->prim.u.n;
    const char *f = self->nname;
    if (!strcmp(f, "getTime") || !strcmp(f, "valueOf")) return jnum(t);
    if (!strncmp(f, "to", 2)) {
        int kind = !strcmp(f, "toString") ? 0 : !strcmp(f, "toUTCString") || !strcmp(f, "toGMTString") ? 1 : !strcmp(f, "toDateString") ? 2 :
                   !strcmp(f, "toTimeString") ? 3 : !strcmp(f, "toLocaleString") ? 4 : !strcmp(f, "toLocaleDateString") ? 5 : 6;
        return jstrv(d_text(J, t, kind));
    }
    if (isnan(t)) return jnum(NAN);
    if (!strcmp(f, "getVarDate")) { jobj *v = js_onew(J, JC_VARIANT, 0); v->var = vb_v_date(js_t2vbdate(t)); return jobjv(v); }
    if (!strcmp(f, "getTimezoneOffset")) return jnum(-d_tzoff(t) / 60000);
    int utc = !strncmp(f, "getUTC", 6);
    double lt = utc ? t : d_local(t);
    int fl[7]; d_split(lt, fl);
    const char *n = f + (utc ? 6 : 3);
    if (!strcmp(n, "FullYear")) return jnum(fl[0]);
    if (!strcmp(n, "Year")) return jnum(fl[0] >= 1900 && fl[0] <= 1999 ? fl[0] - 1900 : fl[0]);
    if (!strcmp(n, "Month")) return jnum(fl[1]);
    if (!strcmp(n, "Date")) return jnum(fl[2]);
    if (!strcmp(n, "Day")) return jnum(d_wday(lt));
    if (!strcmp(n, "Hours")) return jnum(fl[3]);
    if (!strcmp(n, "Minutes")) return jnum(fl[4]);
    if (!strcmp(n, "Seconds")) return jnum(fl[5]);
    if (!strcmp(n, "Milliseconds")) return jnum(fl[6]);
    return jnum(NAN);
}
static jv n_date_set(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew;
    jobj *o = js_thisdate(J, th);
    if (!o) return jundef();
    const char *f = self->nname;
    if (!strcmp(f, "setTime")) { o->prim = jnum(d_clip(js_tonum(J, ARG(0)))); return o->prim; }
    int utc = !strncmp(f, "setUTC", 6);
    const char *n = f + (utc ? 6 : 3);
    static const char *const names[] = { "FullYear", "Month", "Date", "Hours", "Minutes", "Seconds", "Milliseconds", "Year" };
    static const int first[] = { 0, 1, 2, 3, 4, 5, 6, 0 }, most[] = { 3, 2, 1, 4, 3, 2, 1, 1 };
    int k = 0;
    while (k < 8 && strcmp(n, names[k])) k++;
    if (k == 8) return jundef();
    double t = o->prim.u.n;
    double a[7];
    if (isnan(t)) {
        if (k != 0 && k != 7) return jnum(NAN);
        t = 0; utc = 1;
    }
    double lt = utc ? t : d_local(t);
    int fl[7]; d_split(lt, fl);
    for (int i = 0; i < 7; i++) a[i] = fl[i];
    for (int i = 0; i < most[k] && i < argc; i++) a[first[k] + i] = js_tonum(J, argv[i]);
    if (!argc) a[first[k]] = NAN;
    if (k == 7 && !isnan(a[0]) && trunc(a[0]) >= 0 && trunc(a[0]) <= 99) a[0] = 1900 + trunc(a[0]);
    double nt = d_makeday(a[0], a[1], a[2]) * MSDAY + d_maketime(a[3], a[4], a[5], a[6]);
    o->prim = jnum(d_clip(utc ? nt : d_utc(nt)));
    return o->prim;
}
/* RegExp */
static jv n_RegExp(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)self;
    jv p = ARG(0), fl = ARG(1);
    if (p.t == JT_OBJ && p.u.o->cls == JC_REGEXP) {
        if (fl.t == JT_UNDEF && !isnew) return p;
        jobj *ro = p.u.o;
        jsb b = { 0 };
        if (ro->re->global) jsb_c(&b, 'g');
        if (ro->re->icase) jsb_c(&b, 'i');
        if (ro->re->multi) jsb_c(&b, 'm');
        jstr *f = fl.t == JT_UNDEF ? jsb_done(J, &b) : (free(b.p), js_tostr(J, fl));
        jobj *o = js_newregexp(J, js_tostr(J, js_getobj(J, ro, K(J, "source"))), f);
        return o ? jobjv(o) : jundef();
    }
    jobj *o = js_newregexp(J, p.t == JT_UNDEF ? js_snew(J, 0, 0) : js_tostr(J, p), fl.t == JT_UNDEF ? 0 : js_tostr(J, fl));
    return o ? jobjv(o) : jundef();
}
static jobj *js_thisre(jctx *J, jv th)
{
    if (th.t == JT_OBJ && th.u.o->cls == JC_REGEXP) return th.u.o;
    js_err(J, JE_TYPE, 5016, "Regular Expression object expected");
    return 0;
}
static jv n_re_exec(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew;
    jobj *ro = js_thisre(J, th);
    if (!ro) return jundef();
    jstr *s = argc ? js_tostr(J, argv[0]) : (J->re_input ? J->re_input : js_snew(J, 0, 0));
    jv r = js_reexec(J, ro, s);
    if (!strcmp(self->nname, "test")) return jbool(r.t == JT_OBJ);
    return r;
}
static jv n_re_toString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew; (void)self;
    jobj *ro = js_thisre(J, th);
    if (!ro) return jundef();
    jsb b = { 0 };
    jsb_c(&b, '/'); jsb_s(&b, js_tostr(J, js_getobj(J, ro, K(J, "source")))); jsb_c(&b, '/');
    if (ro->re->icase) jsb_c(&b, 'i');           /* (JScript's order) */
    if (ro->re->global) jsb_c(&b, 'g');
    if (ro->re->multi) jsb_c(&b, 'm');
    return jstrv(jsb_done(J, &b));
}
static jv n_re_compile(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew; (void)self;
    jobj *ro = js_thisre(J, th);
    if (!ro) return jundef();
    jv r = n_RegExp(J, jundef(), argc, argv, 1, self);
    if (J->thr || r.t != JT_OBJ) return jundef();
    jobj *n = r.u.o;
    struct jre *t = ro->re; ro->re = n->re; n->re = t;
    jstr *keys[] = { K(J, "source"), K(J, "global"), K(J, "ignoreCase"), K(J, "multiline") };
    for (int i = 0; i < 4; i++) { jprop *p = js_own(ro, keys[i]); if (p) p->v = js_getobj(J, n, keys[i]); }
    js_putobj(J, ro, K(J, "lastIndex"), jnum(0));
    return th;
}
/* Error and its kinds */
static jv n_Error(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew;
    double num = 0; jstr *d = js_snew(J, 0, 0);
    if (argc >= 2) { num = js_tonum(J, argv[0]); d = js_tostr(J, argv[1]); }
    else if (argc == 1) { if (argv[0].t == JT_NUM) num = argv[0].u.n; else if (argv[0].t != JT_UNDEF) d = js_tostr(J, argv[0]); }
    return jobjv(js_mkerr(J, self->en, num, d));
}
static jv n_err_toString(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)argc; (void)argv; (void)isnew; (void)self;
    return jstrv(K(J, "[object Error]"));
}
/* the global functions */
static jv n_eval(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)   /* (indirect: in the global scope) */
{
    (void)th; (void)isnew; (void)self;
    jframe F = { J->genv, jobjv(J->global), J->global };
    if (argc < 1 || argv[0].t != JT_STR) return ARG(0);
    return js_evaltext(J, &F, argv[0].u.s);
}
static jv n_parseInt(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jstr *s = js_tostr(J, ARG(0));
    int i = 0, neg = 0;
    while (i < s->len && js_isws(s->s[i])) i++;
    if (i < s->len && (s->s[i] == '+' || s->s[i] == '-')) { neg = s->s[i] == '-'; i++; }
    int r = js_toint32(J, ARG(1));
    if (r == 0) {
        if (i + 1 < s->len && s->s[i] == '0' && (s->s[i + 1] == 'x' || s->s[i + 1] == 'X')) { r = 16; i += 2; }
        else if (i < s->len && s->s[i] == '0') r = 8;
        else r = 10;
    } else if (r == 16 && i + 1 < s->len && s->s[i] == '0' && (s->s[i + 1] == 'x' || s->s[i + 1] == 'X')) i += 2;
    if (r < 2 || r > 36) return jnum(NAN);
    double v = 0; int any = 0;
    for (; i < s->len; i++) {
        unsigned c = s->s[i]; int d;
        if (c >= '0' && c <= '9') d = (int)(c - '0'); else if (c >= 'a' && c <= 'z') d = (int)(c - 'a' + 10); else if (c >= 'A' && c <= 'Z') d = (int)(c - 'A' + 10); else break;
        if (d >= r) break;
        v = v * r + d; any = 1;
    }
    if (!any) return jnum(NAN);
    return jnum(neg ? -v : v);
}
static jv n_parseFloat(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jstr *s = js_tostr(J, ARG(0));
    int i = 0;
    while (i < s->len && js_isws(s->s[i])) i++;
    char buf[400]; int k = 0, j = i;
    if (j < s->len && (s->s[j] == '+' || s->s[j] == '-')) buf[k++] = (char)s->s[j++];
    static const char inf[] = "Infinity";
    int m = 0; while (m < 8 && j + m < s->len && s->s[j + m] == (unsigned char)inf[m]) m++;
    if (m == 8) return jnum(k && buf[0] == '-' ? -INFINITY : INFINITY);
    int digits = 0;
    while (j < s->len && s->s[j] >= '0' && s->s[j] <= '9' && k < 380) { buf[k++] = (char)s->s[j++]; digits++; }
    if (j < s->len && s->s[j] == '.') { buf[k++] = '.'; j++; while (j < s->len && s->s[j] >= '0' && s->s[j] <= '9' && k < 380) { buf[k++] = (char)s->s[j++]; digits++; } }
    if (!digits) return jnum(NAN);
    if (j < s->len && (s->s[j] == 'e' || s->s[j] == 'E')) {
        int j2 = j + 1, k2 = k; char eb[16]; int ek = 0;
        eb[ek++] = 'e';
        if (j2 < s->len && (s->s[j2] == '+' || s->s[j2] == '-')) eb[ek++] = (char)s->s[j2++];
        if (j2 < s->len && s->s[j2] >= '0' && s->s[j2] <= '9') {
            while (j2 < s->len && s->s[j2] >= '0' && s->s[j2] <= '9' && ek < 14) eb[ek++] = (char)s->s[j2++];
            memcpy(buf + k2, eb, (size_t)ek); k = k2 + ek;
        }
    }
    buf[k] = 0;
    return jnum(js_strtod(buf, 0));
}
static jv n_isNaN(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self) { (void)th; (void)isnew; (void)self; return jbool(isnan(js_tonum(J, ARG(0)))); }
static jv n_isFinite(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self) { (void)th; (void)isnew; (void)self; double d = js_tonum(J, ARG(0)); return jbool(!isnan(d) && !isinf(d)); }
static jv n_escape(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jstr *s = js_tostr(J, ARG(0));
    jsb b = { 0 };
    for (int i = 0; i < s->len; i++) {
        unsigned c = s->s[i];
        char t[8];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c && strchr("@*_+-./", (int)c) && c < 128)) jsb_c(&b, c);
        else if (c < 256) { snprintf(t, sizeof t, "%%%02X", c); jsb_a(&b, t); }
        else { snprintf(t, sizeof t, "%%u%04X", c); jsb_a(&b, t); }
    }
    return jstrv(jsb_done(J, &b));
}
static jv n_unescape(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jstr *s = js_tostr(J, ARG(0));
    jsb b = { 0 };
    for (int i = 0; i < s->len; i++) {
        unsigned c = s->s[i];
        if (c == '%' && i + 5 < s->len && s->s[i + 1] == 'u' && hexv(s->s[i + 2]) >= 0 && hexv(s->s[i + 3]) >= 0 && hexv(s->s[i + 4]) >= 0 && hexv(s->s[i + 5]) >= 0) {
            jsb_c(&b, (unsigned)((hexv(s->s[i + 2]) << 12) | (hexv(s->s[i + 3]) << 8) | (hexv(s->s[i + 4]) << 4) | hexv(s->s[i + 5]))); i += 5;
        } else if (c == '%' && i + 2 < s->len && hexv(s->s[i + 1]) >= 0 && hexv(s->s[i + 2]) >= 0) {
            jsb_c(&b, (unsigned)(hexv(s->s[i + 1]) * 16 + hexv(s->s[i + 2]))); i += 2;
        } else jsb_c(&b, c);
    }
    return jstrv(jsb_done(J, &b));
}
static jv n_encodeURI(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew;
    int comp = !strcmp(self->nname, "encodeURIComponent");
    jstr *s = js_tostr(J, ARG(0));
    jsb b = { 0 };
    for (int i = 0; i < s->len; i++) {
        unsigned c = s->s[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c < 128 && c && strchr("-_.!~*'()", (int)c)) ||
            (!comp && c < 128 && c && strchr(";/?:@&=+$,#", (int)c))) { jsb_c(&b, c); continue; }
        unsigned cp = c;
        if (c >= 0xDC00 && c <= 0xDFFF) { free(b.p); js_err(J, JE_URI, 5024, "The URI to be encoded contains an invalid character"); return jundef(); }
        if (c >= 0xD800 && c <= 0xDBFF) {
            if (i + 1 >= s->len || s->s[i + 1] < 0xDC00 || s->s[i + 1] > 0xDFFF) { free(b.p); js_err(J, JE_URI, 5024, "The URI to be encoded contains an invalid character"); return jundef(); }
            cp = 0x10000 + ((c - 0xD800) << 10) + (s->s[i + 1] - 0xDC00); i++;
        }
        unsigned char u[4]; int n;
        if (cp < 0x80) { u[0] = (unsigned char)cp; n = 1; }
        else if (cp < 0x800) { u[0] = (unsigned char)(0xC0 | (cp >> 6)); u[1] = (unsigned char)(0x80 | (cp & 0x3F)); n = 2; }
        else if (cp < 0x10000) { u[0] = (unsigned char)(0xE0 | (cp >> 12)); u[1] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F)); u[2] = (unsigned char)(0x80 | (cp & 0x3F)); n = 3; }
        else { u[0] = (unsigned char)(0xF0 | (cp >> 18)); u[1] = (unsigned char)(0x80 | ((cp >> 12) & 0x3F)); u[2] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F)); u[3] = (unsigned char)(0x80 | (cp & 0x3F)); n = 4; }
        for (int k = 0; k < n; k++) { char t[4]; snprintf(t, sizeof t, "%%%02X", u[k]); jsb_a(&b, t); }
    }
    return jstrv(jsb_done(J, &b));
}
static jv n_decodeURI(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew;
    int comp = !strcmp(self->nname, "decodeURIComponent");
    jstr *s = js_tostr(J, ARG(0));
    jsb b = { 0 };
    for (int i = 0; i < s->len; i++) {
        unsigned c = s->s[i];
        if (c != '%') { jsb_c(&b, c); continue; }
        int st = i;
        if (i + 2 >= s->len || hexv(s->s[i + 1]) < 0 || hexv(s->s[i + 2]) < 0) goto bad;
        unsigned b0 = (unsigned)(hexv(s->s[i + 1]) * 16 + hexv(s->s[i + 2])); i += 2;
        if (b0 < 0x80) {
            if (!comp && b0 && strchr(";/?:@&=+$,#", (int)b0)) jsb_w(&b, s->s + st, 3);
            else jsb_c(&b, b0);
            continue;
        }
        int n = (b0 & 0xE0) == 0xC0 ? 2 : (b0 & 0xF0) == 0xE0 ? 3 : (b0 & 0xF8) == 0xF0 ? 4 : 0;
        if (!n) goto bad;
        unsigned cp = b0 & (0xFF >> (n + 1));
        for (int k = 1; k < n; k++) {
            if (i + 3 >= s->len || s->s[i + 1] != '%' || hexv(s->s[i + 2]) < 0 || hexv(s->s[i + 3]) < 0) goto bad;
            unsigned bx = (unsigned)(hexv(s->s[i + 2]) * 16 + hexv(s->s[i + 3]));
            if ((bx & 0xC0) != 0x80) goto bad;
            cp = (cp << 6) | (bx & 0x3F); i += 3;
        }
        if (cp >= 0x10000) { cp -= 0x10000; jsb_c(&b, 0xD800 + (cp >> 10)); jsb_c(&b, 0xDC00 + (cp & 0x3FF)); }
        else jsb_c(&b, cp);
    }
    return jstrv(jsb_done(J, &b));
bad:
    free(b.p);
    js_err(J, JE_URI, 5025, "The URI to be decoded is not a valid encoding");
    return jundef();
}
static jv n_engine(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)   /* ScriptEngine ... */
{
    (void)th; (void)argc; (void)argv; (void)isnew;
    const char *f = self->nname;
    if (!strcmp(f, "ScriptEngine")) return jstrv(K(J, "JScript"));
    if (!strcmp(f, "ScriptEngineMajorVersion")) return jnum(5);
    if (!strcmp(f, "ScriptEngineMinorVersion")) return jnum(8);
    if (!strcmp(f, "ScriptEngineBuildVersion")) return jnum(16384);
    if (!strcmp(f, "CollectGarbage")) { if (J->base) js_gc(J); return jundef(); }
    return jundef();
}
/* JScript's own: ActiveXObject, GetObject, Enumerator, VBArray */
static jv n_ActiveXObject(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jstr *p = js_tostr(J, ARG(0));
    if (J->thr) return jundef();
    vb_i32 m = vb_mark();
    vbvar srv = argc > 1 ? js_tovar(J, argv[1]) : vb_v_missing();
    vbobj o = vb_createobject(js_tovbs(p), srv);
    jv r = jundef();
    if (vb_errpend) js_hosterr(J);
    else if (o) r = jobjv(js_hostobj(J, o));
    vb_release(m);
    return r;
}
static jv n_GetObject(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    vb_i32 m = vb_mark();
    int hp = argc > 0 && argv[0].t != JT_UNDEF, hc = argc > 1 && argv[1].t != JT_UNDEF;
    vbs path = hp ? js_tovbs(js_tostr(J, argv[0])) : vb_sfromutf8(""), cls = hc ? js_tovbs(js_tostr(J, argv[1])) : vb_sfromutf8("");
    vbobj o = vb_getobject(path, hp, cls, hc);
    jv r = jundef();
    if (vb_errpend) js_hosterr(J);
    else if (o) r = jobjv(js_hostobj(J, o));
    vb_release(m);
    return r;
}
static jv n_Enumerator(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jobj *o = js_onew(J, JC_ENUM, J->pEnum);
    jv c = ARG(0);
    if (c.t == JT_UNDEF) return jobjv(o);
    if (c.t == JT_OBJ && (c.u.o->cls == JC_ARRAY || c.u.o->cls == JC_ARGS)) { o->prim = c; o->en = c.u.o->alen; return jobjv(o); }
    if (c.t != JT_OBJ || (c.u.o->cls != JC_HOST && c.u.o->cls != JC_VARIANT)) { js_err(J, JE_TYPE, 5015, "Enumerator object expected"); return jundef(); }
    vb_i32 m = vb_mark();
    vbvar v = js_tovar(J, c);
    vb_vset(&o->ev, v);
    vb_each_begin(&o->ev);
    if (!vb_errpend) o->en = vb_each_count(o->ev);
    if (vb_errpend) js_hosterr(J);
    vb_release(m);
    return J->thr ? jundef() : jobjv(o);
}
static jv n_enum(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)argc; (void)argv; (void)isnew;
    if (th.t != JT_OBJ || th.u.o->cls != JC_ENUM) { js_err(J, JE_TYPE, 5015, "Enumerator object expected"); return jundef(); }
    jobj *o = th.u.o;
    const char *f = self->nname;
    if (!strcmp(f, "atEnd")) return jbool(o->ei >= o->en);
    if (!strcmp(f, "moveFirst")) { o->ei = 0; return jundef(); }
    if (!strcmp(f, "moveNext")) {
        if (o->ei < o->en) o->ei++;
        if (o->ev.vt && !(o->ev.vt & VT_ARRAY)) { vb_i32 m = vb_mark(); vb_i32 n = vb_each_count(o->ev); if (vb_errpend) vb_err_clear_pending(); else o->en = n; vb_release(m); }
        return jundef();
    }
    if (o->ei >= o->en) return jundef();
    if (o->prim.t == JT_OBJ) return ael(o->prim.u.o, o->ei);
    if (!o->ev.vt) return jundef();
    vb_i32 m = vb_mark();
    vbvar v = vb_each_item(o->ev, o->ei);
    jv r = jundef();
    if (vb_errpend) js_hosterr(J); else r = js_fromvar(J, v);
    vb_release(m);
    return r;
}
static jv n_VBArray(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)th; (void)isnew; (void)self;
    jv a = ARG(0);
    if (a.t != JT_OBJ || a.u.o->cls != JC_VARIANT || !(a.u.o->var.vt & VT_ARRAY)) { js_err(J, JE_TYPE, 5013, "VBArray expected"); return jundef(); }
    jobj *o = js_onew(J, JC_VARIANT, J->pVBArray);
    vb_vset(&o->var, a.u.o->var);
    return jobjv(o);
}
static jv n_vba(jctx *J, jv th, int argc, jv *argv, int isnew, jobj *self)
{
    (void)isnew;
    if (th.t != JT_OBJ || th.u.o->cls != JC_VARIANT || !(th.u.o->var.vt & VT_ARRAY)) { js_err(J, JE_TYPE, 5013, "VBArray expected"); return jundef(); }
    jobj *o = th.u.o;
    const char *f = self->nname;
    vb_i32 m = vb_mark();
    vbarr *a = vb_v_arrptr(o->var);
    jv r = jundef();
    if (vb_errpend) { js_hosterr(J); vb_release(m); return jundef(); }
    if (!strcmp(f, "dimensions")) r = jnum(a->nd);
    else if (!strcmp(f, "lbound") || !strcmp(f, "ubound")) {
        int d = argc ? (int)js_tointeger(J, argv[0]) : 1;
        if (d < 1 || d > a->nd) js_err(J, JE_RANGE, 9, "Subscript out of range");
        else r = jnum(f[0] == 'l' ? vb_lbound(a, d) : vb_ubound(a, d));
    } else if (!strcmp(f, "getItem")) {
        vbvar *ix = (vbvar *)calloc((size_t)argc + 1, sizeof(vbvar));
        for (int i = 0; i < argc; i++) ix[i] = vb_v_l((vb_i32)js_tointeger(J, argv[i]));
        vbvar v = vb_v_index(o->var, argc, ix);
        free(ix);
        if (vb_errpend) js_hosterr(J); else r = js_fromvar(J, v);
    } else {                                     /* toArray: the elements in the order of memory */
        jobj *arr = js_newarr(J);
        vb_i32 n = vb_each_count(o->var);
        for (vb_i32 i = 0; i < n && !vb_errpend; i++) { vbvar v = vb_each_item(o->var, i); if (!vb_errpend) js_push(J, arr, js_fromvar(J, v)); }
        if (vb_errpend) js_hosterr(J); else r = jobjv(arr);
    }
    vb_release(m);
    return r;
}

/* ---------------------------------------------------------------- the global object */
static jctx *js_new(seng *e)
{
    jctx *J = (jctx *)calloc(1, sizeof(jctx));
    J->e = e;
    J->limit = 8u << 20;
    J->vcap = 65536;
    J->vs = (jv *)calloc((size_t)J->vcap, sizeof(jv));
    J->rnd = (unsigned)time(0) * 2654435761u + (unsigned)(uintptr_t)J;
    if (!J->rnd) J->rnd = 1;
    J->exc = J->ret = J->last = jundef();
    jobj *O = J->pObject = js_onew(J, JC_OBJECT, 0);
    jobj *Fp = J->pFunction = js_onew(J, JC_NATIVE, O);
    Fp->nat = n_empty; Fp->nname = "";
    J->global = js_onew(J, JC_GLOBAL, O);
    J->genv = js_newenv(J, 0, J->global, 0);
    jobj *G = J->global;
    js_ctor(J, "Object", n_Object, 1, O);
    js_method(J, O, "toString", n_obj_toString, 0);
    js_method(J, O, "toLocaleString", n_obj_toLocaleString, 0);
    js_method(J, O, "valueOf", n_obj_valueOf, 0);
    js_method(J, O, "hasOwnProperty", n_obj_hasOwnProperty, 1);
    js_method(J, O, "isPrototypeOf", n_obj_isPrototypeOf, 1);
    js_method(J, O, "propertyIsEnumerable", n_obj_propertyIsEnumerable, 1);
    js_ctor(J, "Function", n_Function, 1, Fp);
    js_method(J, Fp, "toString", n_fn_toString, 0);
    js_method(J, Fp, "call", n_fn_call, 1);
    js_method(J, Fp, "apply", n_fn_apply, 2);
    jobj *A = J->pArray = js_onew(J, JC_ARRAY, O);
    js_ctor(J, "Array", n_Array, 1, A);
    js_method(J, A, "toString", n_arr_toString, 0);
    js_method(J, A, "toLocaleString", n_arr_toLocaleString, 0);
    js_method(J, A, "join", n_arr_join, 1);
    js_method(J, A, "reverse", n_arr_reverse, 0);
    js_method(J, A, "sort", n_arr_sort, 1);
    js_method(J, A, "push", n_arr_push, 1);
    js_method(J, A, "pop", n_arr_pop, 0);
    js_method(J, A, "shift", n_arr_shift, 0);
    js_method(J, A, "unshift", n_arr_unshift, 1);
    js_method(J, A, "slice", n_arr_slice, 2);
    js_method(J, A, "splice", n_arr_splice, 2);
    js_method(J, A, "concat", n_arr_concat, 1);
    jobj *S = J->pString = js_onew(J, JC_STRING, O);
    S->prim = jstrv(js_snew(J, 0, 0));
    jobj *cs = js_ctor(J, "String", n_String, 1, S);
    js_method(J, cs, "fromCharCode", n_str_fromCharCode, 1);
    js_method(J, S, "toString", n_str_valueOf, 0);
    js_method(J, S, "valueOf", n_str_valueOf, 0);
    js_method(J, S, "charAt", n_str_charAt, 1);
    js_method(J, S, "charCodeAt", n_str_charCodeAt, 1);
    js_method(J, S, "indexOf", n_str_indexOf, 1);
    js_method(J, S, "lastIndexOf", n_str_lastIndexOf, 1);
    js_method(J, S, "substring", n_str_substring, 2);
    js_method(J, S, "substr", n_str_substr, 2);
    js_method(J, S, "slice", n_str_slice, 2);
    js_method(J, S, "concat", n_str_concat, 1);
    js_method(J, S, "toUpperCase", n_str_case, 0);
    js_method(J, S, "toLowerCase", n_str_case, 0);
    js_method(J, S, "toLocaleUpperCase", n_str_case, 0);
    js_method(J, S, "toLocaleLowerCase", n_str_case, 0);
    js_method(J, S, "localeCompare", n_str_localeCompare, 1);
    js_method(J, S, "match", n_str_match, 1);
    js_method(J, S, "search", n_str_search, 1);
    js_method(J, S, "replace", n_str_replace, 2);
    js_method(J, S, "split", n_str_split, 2);
    static const char *const html[] = { "anchor", "big", "blink", "bold", "fixed", "fontcolor", "fontsize", "italics", "link", "small", "strike", "sub", "sup", 0 };
    for (int i = 0; html[i]; i++) js_method(J, S, html[i], n_str_html, 0);
    jobj *N = J->pNumber = js_onew(J, JC_NUMBER, O);
    N->prim = jnum(0);
    jobj *cn = js_ctor(J, "Number", n_Number, 1, N);
    js_defa(J, cn, "MAX_VALUE", jnum(1.7976931348623157e308), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, cn, "MIN_VALUE", jnum(4.9406564584124654e-324), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, cn, "NaN", jnum(NAN), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, cn, "NEGATIVE_INFINITY", jnum(-INFINITY), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, cn, "POSITIVE_INFINITY", jnum(INFINITY), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_method(J, N, "toString", n_num_toString, 1);
    js_method(J, N, "toLocaleString", n_num_toLocaleString, 0);
    js_method(J, N, "valueOf", n_num_valueOf, 0);
    js_method(J, N, "toFixed", n_num_toFixed, 1);
    js_method(J, N, "toExponential", n_num_toExponential, 1);
    js_method(J, N, "toPrecision", n_num_toPrecision, 1);
    jobj *B = J->pBoolean = js_onew(J, JC_BOOLEAN, O);
    B->prim = jbool(0);
    js_ctor(J, "Boolean", n_Boolean, 1, B);
    js_method(J, B, "toString", n_bool_valueOf, 0);
    js_method(J, B, "valueOf", n_bool_valueOf, 0);
    jobj *M = js_onew(J, JC_MATH, O);
    js_defa(J, G, "Math", jobjv(M), PF_DONTENUM);
    static const char *const mf[] = { "abs", "acos", "asin", "atan", "atan2", "ceil", "cos", "exp", "floor", "log", "max", "min", "pow", "random", "round", "sin", "sqrt", "tan", 0 };
    for (int i = 0; mf[i]; i++) js_method(J, M, mf[i], n_math, !strcmp(mf[i], "atan2") || !strcmp(mf[i], "pow") || !strcmp(mf[i], "max") || !strcmp(mf[i], "min") ? 2 : !strcmp(mf[i], "random") ? 0 : 1);
    js_defa(J, M, "E", jnum(2.718281828459045), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, M, "LN10", jnum(2.302585092994046), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, M, "LN2", jnum(0.6931471805599453), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, M, "LOG10E", jnum(0.4342944819032518), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, M, "LOG2E", jnum(1.4426950408889634), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, M, "PI", jnum(3.141592653589793), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, M, "SQRT1_2", jnum(0.7071067811865476), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    js_defa(J, M, "SQRT2", jnum(1.4142135623730951), PF_DONTENUM | PF_READONLY | PF_DONTDELETE);
    jobj *D = J->pDate = js_onew(J, JC_DATE, O);
    D->prim = jnum(NAN);
    jobj *cd = js_ctor(J, "Date", n_Date, 7, D);
    js_method(J, cd, "UTC", n_date_UTC, 7);
    js_method(J, cd, "parse", n_date_parse, 1);
    static const char *const dg[] = { "getTime", "valueOf", "toString", "toUTCString", "toGMTString", "toDateString", "toTimeString",
        "toLocaleString", "toLocaleDateString", "toLocaleTimeString", "getVarDate", "getTimezoneOffset", "getFullYear", "getUTCFullYear",
        "getYear", "getMonth", "getUTCMonth", "getDate", "getUTCDate", "getDay", "getUTCDay", "getHours", "getUTCHours", "getMinutes",
        "getUTCMinutes", "getSeconds", "getUTCSeconds", "getMilliseconds", "getUTCMilliseconds", 0 };
    for (int i = 0; dg[i]; i++) js_method(J, D, dg[i], n_date_get, 0);
    static const char *const ds[] = { "setTime", "setFullYear", "setUTCFullYear", "setYear", "setMonth", "setUTCMonth", "setDate", "setUTCDate",
        "setHours", "setUTCHours", "setMinutes", "setUTCMinutes", "setSeconds", "setUTCSeconds", "setMilliseconds", "setUTCMilliseconds", 0 };
    for (int i = 0; ds[i]; i++) js_method(J, D, ds[i], n_date_set, 1);
    jobj *R = J->pRegExp = js_onew(J, JC_OBJECT, O);
    jobj *cr = js_ctor(J, "RegExp", n_RegExp, 2, R);
    cr->ctor = 2;                                /* (its $1 ... lastMatch: js_restatic) */
    js_method(J, R, "exec", n_re_exec, 1);
    js_method(J, R, "test", n_re_exec, 1);
    js_method(J, R, "toString", n_re_toString, 0);
    js_method(J, R, "compile", n_re_compile, 2);
    for (int k = 0; k < 7; k++) {
        jobj *P = J->pErrs[k] = js_onew(J, JC_OBJECT, k ? J->pErrs[0] : O);
        jobj *c = js_ctor(J, js_errnames[k], n_Error, 2, P);
        c->en = k;
        js_defa(J, P, "name", jstrv(K(J, js_errnames[k])), PF_DONTENUM);
        if (!k) {
            js_defa(J, P, "message", jstrv(js_snew(J, 0, 0)), PF_DONTENUM);
            js_defa(J, P, "description", jstrv(js_snew(J, 0, 0)), PF_DONTENUM);
            js_defa(J, P, "number", jnum(0), PF_DONTENUM);
            js_method(J, P, "toString", n_err_toString, 0);
        }
    }
    J->pError = J->pErrs[0];
    js_defa(J, G, "NaN", jnum(NAN), PF_DONTENUM | PF_DONTDELETE);
    js_defa(J, G, "Infinity", jnum(INFINITY), PF_DONTENUM | PF_DONTDELETE);
    js_defa(J, G, "undefined", jundef(), PF_DONTENUM | PF_DONTDELETE);
    J->fEval = js_method(J, G, "eval", n_eval, 1);
    js_method(J, G, "parseInt", n_parseInt, 2);
    js_method(J, G, "parseFloat", n_parseFloat, 1);
    js_method(J, G, "isNaN", n_isNaN, 1);
    js_method(J, G, "isFinite", n_isFinite, 1);
    js_method(J, G, "escape", n_escape, 1);
    js_method(J, G, "unescape", n_unescape, 1);
    js_method(J, G, "encodeURI", n_encodeURI, 1);
    js_method(J, G, "encodeURIComponent", n_encodeURI, 1);
    js_method(J, G, "decodeURI", n_decodeURI, 1);
    js_method(J, G, "decodeURIComponent", n_decodeURI, 1);
    static const char *const eng[] = { "ScriptEngine", "ScriptEngineMajorVersion", "ScriptEngineMinorVersion", "ScriptEngineBuildVersion", "CollectGarbage", 0 };
    for (int i = 0; eng[i]; i++) js_method(J, G, eng[i], n_engine, 0);
    js_method(J, G, "GetObject", n_GetObject, 2);
    jobj *X = js_onew(J, JC_OBJECT, O);
    js_ctor(J, "ActiveXObject", n_ActiveXObject, 1, X);
    jobj *E = J->pEnum = js_onew(J, JC_OBJECT, O);
    js_ctor(J, "Enumerator", n_Enumerator, 1, E);
    static const char *const en[] = { "atEnd", "item", "moveFirst", "moveNext", 0 };
    for (int i = 0; en[i]; i++) js_method(J, E, en[i], n_enum, 0);
    jobj *V = J->pVBArray = js_onew(J, JC_OBJECT, O);
    js_ctor(J, "VBArray", n_VBArray, 1, V);
    static const char *const va[] = { "dimensions", "getItem", "lbound", "toArray", "ubound", 0 };
    for (int i = 0; va[i]; i++) js_method(J, V, va[i], n_vba, 0);
    return J;
}
static void js_free(jctx *J)
{
    if (!J) return;
    for (int i = 0; i < J->nwraps; i++) J->wraps[i]->J = 0;
    free(J->wraps);
    vbobj *rel = 0; int nrel = 0, caprel = 0;
    jgc *g = J->heap;
    while (g) { jgc *n = g->next; if (g->kind == GK_OBJ) js_ofree((jobj *)g, &rel, &nrel, &caprel); free(g); g = n; }
    afree(J->code);
    free(J->vs); free(J->pins); free(J->procs); free(J->procargs);
    free(J);
    for (int i = 0; i < nrel; i++) vb_orelease(rel[i]);
    free(rel);
}

/* ---------------------------------------------------------------- the Script Control with Language = "JScript" */
#if defined(__GNUC__)
#define JS_FRAME() ((char *)__builtin_frame_address(0))
#else
#define JS_FRAME() ((char *)&J)
#endif
static int js_lang(const char *l)
{
    return !strcasecmp(l, "jscript") || !strcasecmp(l, "javascript") || !strcasecmp(l, "ecmascript") || !strcasecmp(l, "livescript");
}
static jctx *js_get(seng *e) { if (!e->js) e->js = js_new(e); return (jctx *)e->js; }
static void js_drop(seng *e) { if (e->js) { js_free((jctx *)e->js); e->js = 0; } }
static vb_i32 js_vbnum(double d)                 /* the number the program sees: 0x800A1391 -> 5009 */
{
    uint32_t u = js_d2u32(d);
    if ((u >> 16) == 0x800A) return (vb_i32)(u & 0xFFFF);
    return (vb_i32)u;
}
/* the exception that leaves the script: its number, Source and Description (malloc'ed) */
static void js_excinfo(jctx *J, jv ex, vb_i32 *num, char **src, char **desc)
{
    J->thr = 0; J->exc = jundef();
    *src = 0; *desc = 0; *num = 5022;
    if (ex.t == JT_OBJ && ex.u.o->cls == JC_ERROR) {
        jobj *o = ex.u.o;
        uint32_t u = js_d2u32(js_tonum(J, js_getobj(J, o, K(J, "number"))));
        jstr *d = js_tostr(J, js_getobj(J, o, K(J, "description")));
        if (!d->len) d = js_tostr(J, js_getobj(J, o, K(J, "message")));
        J->thr = 0;
        *desc = js_sutf(d);
        *src = strdup(o->esrc ? o->esrc : JSRC_RT);
        *num = js_vbnum((double)(int32_t)u);
        if (!u) *num = 5022;
        else if (!(u & 0x80000000u) && !o->esrc) { *num = E_FAIL_HR; free(*src); *src = strdup(""); }   /* (no HRESULT: E_FAIL) */
        if (!**desc && *num == 5022) { free(*desc); *desc = strdup("Exception thrown and not caught"); }
    } else {
        *src = strdup(JSRC_RT);
        *desc = strdup("Exception thrown and not caught");
    }
}
/* the end of a call of the program into the script: an error of the script goes to it, with the Error object and
   its event (a call from inside the script - an object of the program that calls the script back - gets the error
   as an error of its own) */
static void js_finish(seng *e, jctx *J)
{
    if (e->aborted) { if (e->depth > 0) return; J->thr = 0; J->exc = jundef(); finish(e); return; }
    if (e->depth > 0) {
        if (J->thr) {
            vb_i32 n; char *src, *desc;
            js_excinfo(J, J->exc, &n, &src, &desc);
            vb_i32 m = vb_mark();
            vb_raise_full_keep(n, vb_sfromutf8(src), vb_sfromutf8(desc));
            vb_release(m);
            free(src); free(desc);
        }
        return;
    }
    if (!J->thr) { host_err_back(e); return; }
    int line = J->eline, col = J->ecol;
    vb_i32 n; char *src, *desc;
    js_excinfo(J, J->exc, &n, &src, &desc);
    vb_err_clear();
    eng_clear_error(e);
    e->enum_ = n; free(e->esrc); e->esrc = dupz(src); free(e->edesc); e->edesc = dupz(desc);
    e->eline = line; e->ecol = col;
    fire_ev(e, "error");
    vb_i32 m = vb_mark();
    vb_raise_full_keep(n, vb_sfromutf8(src), vb_sfromutf8(desc));
    vb_release(m);
    free(src); free(desc);
}
static void js_compile_error(seng *e, jcerr *ce, const char *code)
{
    if (e->depth == 0) {
        eng_clear_error(e);
        e->enum_ = ce->num;
        free(e->esrc); e->esrc = dupz(JSRC_CE);
        free(e->edesc); e->edesc = dupz(ce->msg);
        free(e->etext); e->etext = line_text(code, ce->line);
        e->eline = ce->line; e->ecol = ce->col;
        fire_ev(e, "error");
    }
    vb_i32 m = vb_mark();
    vb_raise_full(ce->num, vb_sfromutf8(JSRC_CE), vb_sfromutf8(ce->msg));
    vb_release(m);
}
static jfn *js_compile_utf8(jctx *J, const char *code, jcerr *ce)
{
    int n = (int)strlen(code), k = utf8_dec(code, n, 0);
    vb_wchar *w = (vb_wchar *)malloc(sizeof(vb_wchar) * (size_t)(k + 1));
    utf8_dec(code, n, w);
    jfn *f = js_compile(J, w, k, ce, 0);
    free(w);
    return f;
}
static void js_addprocs(jctx *J, jfn *f)        /* Procedures: the functions the code declares */
{
    for (int i = 0; i < f->nf; i++) {
        jfn *d = f->funcs[i]->fn;
        int k = 0;
        while (k < J->nprocs && !js_seq(J->procs[k], d->name)) k++;
        if (k == J->nprocs) {
            J->procs = (jstr **)realloc(J->procs, sizeof(jstr *) * (size_t)(k + 1));
            J->procargs = (int *)realloc(J->procargs, sizeof(int) * (size_t)(k + 1));
            J->nprocs++;
        }
        J->procs[k] = d->name; J->procargs[k] = d->np;
    }
}
/* AddCode / ExecuteStatement: the code runs in the global scope; its functions and variables stay */
static void js_add_code(seng *e, const char *code)
{
    if (!begin(e)) return;
    jctx *J = js_get(e);
    int outer = !J->base;
    if (outer) J->base = JS_FRAME();
    jcerr ce;
    jfn *f = js_compile_utf8(J, code, &ce);
    if (!f) { if (outer) J->base = 0; js_compile_error(e, &ce, code); return; }
    js_addprocs(J, f);
    e->depth++;
    jframe F = { J->genv, jobjv(J->global), J->global };
    js_hoist(J, f, J->global, J->genv, PF_DONTDELETE);
    js_execlist(J, &F, f->body, f->nb);
    J->last = jundef();
    e->depth--;
    if (outer) J->base = 0;
    js_finish(e, J);
}
/* Eval: the value of the code (of its last expression statement) */
static vbvar js_evaluate(seng *e, const char *code)
{
    if (!begin(e)) return vb_v_empty();
    jctx *J = js_get(e);
    int outer = !J->base;
    if (outer) J->base = JS_FRAME();
    jcerr ce;
    jfn *f = js_compile_utf8(J, code, &ce);
    if (!f) { if (outer) J->base = 0; js_compile_error(e, &ce, code); return vb_v_empty(); }
    js_addprocs(J, f);
    e->depth++;
    jframe F = { J->genv, jobjv(J->global), J->global };
    js_hoist(J, f, J->global, J->genv, 0);
    J->last = jundef();
    js_execlist(J, &F, f->body, f->nb);
    jv v = J->last;
    J->last = jundef();
    vbvar res = vb_v_empty();
    if (!J->thr && !e->aborted) res = js_tovar(J, v);
    e->depth--;
    if (outer) J->base = 0;
    js_finish(e, J);
    return vb_errpend ? vb_v_empty() : res;
}
/* Run "name", arguments ... */
static vbvar js_run(seng *e, vb_i32 argc, vbvar *argv)
{
    if (!begin(e)) return vb_v_empty();
    if (argc < 1) { vb_raise(450); return vb_v_empty(); }
    vb_i32 jmk = vb_mark();
    char *name = strdup(vb_stoutf8(vb_v2s(argv[0])));
    vb_release(jmk);
    jctx *J = js_get(e);
    int outer = !J->base;
    if (outer) J->base = JS_FRAME();
    jv f = js_getobj(J, J->global, js_sutf8(J, name));
    if (!js_iscallable(f)) {
        for (char *p = name; *p; p++) *p = (char)tolower((unsigned char)*p);
        jprop *p = js_own_ci(J->global, name);
        f = p ? p->v : jundef();
    }
    free(name);
    if (!js_iscallable(f)) { if (outer) J->base = 0; vb_raise(438); return vb_v_empty(); }
    e->depth++;
    int n = argc - 1;
    jv *av = js_vpush(J, n);
    jv r = jundef();
    if (!av) js_err(J, JE_ERROR, 28, "Out of stack space");
    else {
        for (int i = 0; i < n; i++) av[i] = js_fromvar(J, argv[i + 1]);
        r = js_call(J, f, jobjv(J->global), n, av);
        J->vsp -= n;
    }
    vbvar res = vb_v_empty();
    if (!J->thr && !e->aborted) res = js_tovar(J, r);
    e->depth--;
    if (outer) J->base = 0;
    js_finish(e, J);
    return vb_errpend ? vb_v_empty() : res;
}
/* a member of a JScript object for the program (a JScriptTypeInfo object; the CodeObject): its properties, methods
   (a call), without regard to case as IDispatch; the default member of a function calls it */
static vbvar js_objmember(jctx *J, jobj *o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    seng *e = J->e;
    if (!begin(e)) return vb_v_empty();
    int outer = !J->base;
    if (outer) J->base = JS_FRAME();
    e->depth++;
    jv *av = js_vpush(J, argc);
    jv r = jundef();
    int missing = 0, set = kind == VBM_LET || kind == VBM_SET;
    if (!av) js_err(J, JE_ERROR, 28, "Out of stack space");
    else {
        for (int i = 0; i < argc; i++) av[i] = js_fromvar(J, argv[i]);
        if (!*name) {                            /* (IDispatch of JScript: a read without arguments is the value) */
            if (!set && !argc && kind != VBM_METHOD) r = jstrv(js_tostr(J, jobjv(o)));
            else if (o->cls == JC_FUNC || o->cls == JC_NATIVE) r = js_call(J, jobjv(o), jobjv(J->global), set ? 0 : argc, av);
            else missing = 1;
        } else {
            jstr *key = 0;
            if ((o->cls == JC_ARRAY || o->cls == JC_ARGS) && (!strcmp(name, "length") || isdigit((unsigned char)name[0]))) key = js_sascii(J, name);
            for (jobj *q = o; q && !key; q = q->proto) { jprop *p = js_own_ci(q, name); if (p) key = p->k; }
            if (set) js_putobj(J, o, key ? key : js_sutf8(J, name), argc ? av[argc - 1] : jundef());
            else if (!key) missing = 1;
            else {
                jv v = js_getobj(J, o, key);
                int call = js_iscallable(v) && v.u.o->cls != JC_HOST && (argc || kind == VBM_METHOD);
                r = call ? js_call(J, v, jobjv(o), argc, av) : v;   /* (a method read without arguments: the function) */
            }
        }
        J->vsp -= argc;
    }
    vbvar res = vb_v_empty();
    if (!J->thr && !e->aborted && !missing) res = js_tovar(J, r);
    e->depth--;
    if (outer) J->base = 0;
    js_finish(e, J);
    if (missing && !vb_errpend) vb_raise(438);
    return vb_errpend ? vb_v_empty() : res;
}
static vbvar jsw_member(vbobj ob, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    jsw *w = (jsw *)ob;
    *found = 1;
    if (!w->J) {
        vb_i32 m = vb_mark();
        vb_raise_full(5011, vb_sfromutf8(JSRC_RT), vb_sfromutf8("Can't execute code from a freed script"));
        vb_release(m);
        return vb_v_empty();
    }
    return js_objmember(w->J, w->o, name, kind, argc, argv);
}
/* Procedures of a JScript engine */
static int js_nprocs(seng *e) { return e->js ? ((jctx *)e->js)->nprocs : 0; }
static char *js_procname(seng *e, int i) { jctx *J = (jctx *)e->js; return J && i < J->nprocs ? js_sutf(J->procs[i]) : strdup(""); }
static int js_procargs(seng *e, int i) { jctx *J = (jctx *)e->js; return J && i < J->nprocs ? J->procargs[i] : 0; }
static int js_procfind(seng *e, const char *name)
{
    jctx *J = (jctx *)e->js;
    for (int i = 0; J && i < J->nprocs; i++) {
        char *u = js_sutf(J->procs[i]);
        int eq = !strcasecmp(u, name);
        free(u);
        if (eq) return i;
    }
    return -1;
}
