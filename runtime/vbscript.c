/* vbscript.c - LinBASIC Studio's own Microsoft Script Control (MSScriptControl.ScriptControl) with its own VBScript
 * engine (task #57, 16/12/2026): no msscript.ocx, no vbscript.dll, no Wine. Linux and 64-bit Windows have it always
 * (Microsoft never made a 64-bit msscript.ocx); a 32-bit program of Windows has Microsoft's msscript.ocx, as VB6
 * (LINBASIC_SCRIPT=native: this one there too).
 *
 * The object model of msscript.ocx 1.0: ScriptControl (Language, State, AllowUI, UseSafeSubset, Timeout, SitehWnd,
 * Error, Modules, Procedures, CodeObject, AddObject [AddMembers], AddCode, Eval, ExecuteStatement, Run, Reset; the
 * events Error and Timeout), Modules (Count, Item, Add), Module (Name, CodeObject, Procedures, AddCode, Eval,
 * ExecuteStatement, Run), Procedures / Procedure (Name, NumArgs, HasReturnValue), Error (Number, Source, Description,
 * HelpFile, HelpContext, Text, Line, Column, Clear). The objects the program adds are called by the late binding of
 * the runtime (vb_late_o): its classes (Public or Private), its forms and controls, COM objects.
 *
 * The language: VBScript 5.x - Dim / ReDim [Preserve] / Const / Erase, Public / Private, Function / Sub / Property
 * Get/Let/Set (ByVal / ByRef), Class ... End Class (Class_Initialize / Class_Terminate, Default, Me, New), If, Select
 * Case, For / For Each, Do / Loop, While / Wend, Exit, With, On Error Resume Next / GoTo 0, Option Explicit, Call,
 * Set, Randomize, Execute / ExecuteGlobal, Eval, the functions of VBScript (those of the runtime) and its constants.
 * The errors, their numbers, texts, Source, Line and Column as vbscript.dll gives them (VB6 oracle tests/com/c_vbs,
 * VB-TESTS/DEV-VBS on Win7-32; f_ocxscript, c_com1).
 * Language = "JScript" (also "JavaScript", "ECMAScript"): the JScript engine of jscript.inc (ECMAScript 3 as JScript 5.x),
 * also no jscript.dll and no Wine; MSXML's msxsl:script blocks in JScript run through it.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#ifdef _WIN32
__declspec(dllimport) unsigned long __stdcall GetTickCount(void);   /* (no windows.h: its VT_* are vbrt.h's) */
#else
#include <sys/time.h>
#endif

#define SRC_RT "Microsoft VBScript runtime error"
#define SRC_CE "Microsoft VBScript compilation error"
#define SRC_SC "ScriptControl"
#define E_FAIL_HR (-2147467259)
#define E_INVARG_HR (-2147024809)

static double now_ms(void)
{
#ifdef _WIN32
    return (double)GetTickCount();
#else
    struct timeval tv; gettimeofday(&tv, 0);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
#endif
}

/* ---------------------------------------------------------------- memory: an arena per piece of code */
typedef struct arena { struct arena *next; size_t used, cap; char data[]; } arena;
static void *aalloc(arena **a, size_t n)
{
    n = (n + 15) & ~(size_t)15;
    if (!*a || (*a)->used + n > (*a)->cap) {
        size_t cap = n > 65536 ? n : 65536;
        arena *b = (arena *)calloc(1, sizeof(arena) + cap);
        if (!b) { fprintf(stderr, "vbscript: out of memory\n"); abort(); }
        b->cap = cap; b->next = *a; *a = b;
    }
    void *p = (*a)->data + (*a)->used;
    (*a)->used += n;
    memset(p, 0, n);
    return p;
}
static void afree(arena *a) { while (a) { arena *n = a->next; free(a); a = n; } }
static char *astrdup(arena **a, const char *s, size_t n) { char *p = (char *)aalloc(a, n + 1); memcpy(p, s, n); p[n] = 0; return p; }

/* names, lower case, interned for the whole process: equal names are equal pointers */
static const char *intern(const char *s, size_t n)
{
    static char **tab; static size_t cap, cnt;
    char low[256];
    if (n > 255) n = 255;
    for (size_t i = 0; i < n; i++) low[i] = (char)tolower((unsigned char)s[i]);
    low[n] = 0;
    unsigned h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ (unsigned char)low[i]) * 16777619u;
    if (cnt * 2 >= cap) {
        size_t nc = cap ? cap * 2 : 1024;
        char **nt = (char **)calloc(nc, sizeof *nt);
        for (size_t i = 0; i < cap; i++) if (tab[i]) {
            unsigned g = 2166136261u;
            for (const char *p = tab[i]; *p; p++) g = (g ^ (unsigned char)*p) * 16777619u;
            size_t k = g & (nc - 1);
            while (nt[k]) k = (k + 1) & (nc - 1);
            nt[k] = tab[i];
        }
        free(tab); tab = nt; cap = nc;
    }
    size_t k = h & (cap - 1);
    while (tab[k]) { if (!strcmp(tab[k], low)) return tab[k]; k = (k + 1) & (cap - 1); }
    tab[k] = strdup(low); cnt++;
    return tab[k];
}
static const char *iname(const char *s) { return intern(s, strlen(s)); }

/* ---------------------------------------------------------------- tokens */
enum { T_EOF, T_NL, T_ID, T_NUM, T_STR, T_DATE, T_OP, T_DOTID };
typedef struct tok {
    int t;                              /* T_* */
    const char *id;                     /* T_ID / T_DOTID: interned lower case */
    const char *text;                   /* as written (T_ID, T_DOTID) */
    char op[3];                         /* T_OP: "(", "<=" ... ; T_NL: ":" or "\n" */
    double num; int isint;              /* T_NUM */
    char *str; int slen;                /* T_STR: UTF-8 */
    int line, col;                      /* 1-based line, 0-based column (of the piece of code) */
    int spaced;                         /* white space before it */
} tok;

typedef struct lexer {
    const char *src; size_t len, pos;
    int line, lstart;                   /* the line, where it starts */
    arena **ar;
    tok *toks; int ntoks, cap;
    int err, errline, errcol; const char *errmsg; int errnum;
} lexer;

static void lex_push(lexer *L, tok t)
{
    if (L->ntoks == L->cap) { L->cap = L->cap ? L->cap * 2 : 256; L->toks = (tok *)realloc(L->toks, sizeof(tok) * (size_t)L->cap); }
    L->toks[L->ntoks++] = t;
}
static int lex_fail(lexer *L, int num, const char *msg, int line, int col)
{
    if (!L->err) { L->err = 1; L->errnum = num; L->errmsg = msg; L->errline = line; L->errcol = col; }
    return -1;
}
static int is_idc(int c) { return isalnum(c) || c == '_' || c >= 0x80; }

static int lex(lexer *L)
{
    const char *s = L->src;
    size_t n = L->len;
    L->line = 1; L->lstart = 0;
    int spaced = 1;
    while (L->pos < n) {
        size_t p = L->pos;
        int c = (unsigned char)s[p];
        tok t; memset(&t, 0, sizeof t);
        t.line = L->line; t.col = (int)(p - (size_t)L->lstart); t.spaced = spaced;
        if (c == ' ' || c == '\t' || c == 0xA0) { L->pos++; spaced = 1; continue; }
        if (c == '\'' || ((c == 'r' || c == 'R') && p + 3 <= n && !strncasecmp(s + p, "rem", 3) &&
                          (p + 3 == n || !is_idc((unsigned char)s[p + 3])) && (p == 0 || !is_idc((unsigned char)s[p - 1])))) {
            while (L->pos < n && s[L->pos] != '\n' && s[L->pos] != '\r') L->pos++;
            continue;
        }
        if (c == '_') {                         /* a line goes on: _ then the end of the line */
            size_t q = p + 1;
            while (q < n && (s[q] == ' ' || s[q] == '\t')) q++;
            if (q >= n || s[q] == '\r' || s[q] == '\n') {
                if (q < n && s[q] == '\r') q++;
                if (q < n && s[q] == '\n') q++;
                L->pos = q; L->line++; L->lstart = (int)q; spaced = 1;
                continue;
            }
        }
        if (c == '\r' || c == '\n' || c == ':') {
            t.t = T_NL; t.op[0] = c == ':' ? ':' : '\n';
            if (c == '\r' && p + 1 < n && s[p + 1] == '\n') L->pos++;
            L->pos++;
            lex_push(L, t);
            if (c != ':') { L->line++; L->lstart = (int)L->pos; }
            spaced = 1;
            continue;
        }
        spaced = 0;
        if (c == '"') {
            size_t q = p + 1; char *buf = (char *)aalloc(L->ar, n - p + 1); int k = 0;
            for (;;) {
                if (q >= n || s[q] == '\r' || s[q] == '\n') return lex_fail(L, 1033, "Unterminated string constant", t.line, (int)(q - (size_t)L->lstart));
                if (s[q] == '"') { if (q + 1 < n && s[q + 1] == '"') { buf[k++] = '"'; q += 2; continue; } q++; break; }
                buf[k++] = s[q++];
            }
            buf[k] = 0;
            t.t = T_STR; t.str = buf; t.slen = k;
            L->pos = q;
            lex_push(L, t);
            continue;
        }
        if (c == '#') {                         /* #date# */
            size_t q = p + 1;
            while (q < n && s[q] != '#' && s[q] != '\n' && s[q] != '\r') q++;
            if (q >= n || s[q] != '#') return lex_fail(L, 1002, "Syntax error", t.line, t.col);
            t.t = T_DATE; t.str = astrdup(L->ar, s + p + 1, q - p - 1); t.slen = (int)(q - p - 1);
            L->pos = q + 1;
            lex_push(L, t);
            continue;
        }
        if (c == '&' && p + 1 < n && (s[p + 1] == 'h' || s[p + 1] == 'H' || s[p + 1] == 'o' || s[p + 1] == 'O' || isdigit((unsigned char)s[p + 1]))) {
            int hex = s[p + 1] == 'h' || s[p + 1] == 'H';
            size_t q = p + (isdigit((unsigned char)s[p + 1]) ? 1 : 2);
            unsigned long long v = 0; int any = 0;
            while (q < n && (hex ? isxdigit((unsigned char)s[q]) : (s[q] >= '0' && s[q] <= '7'))) {
                int d = isdigit((unsigned char)s[q]) ? s[q] - '0' : tolower((unsigned char)s[q]) - 'a' + 10;
                v = v * (hex ? 16 : 8) + (unsigned)d; q++; any = 1;
            }
            if (!any) return lex_fail(L, 1002, "Syntax error", t.line, t.col);
            if (q < n && s[q] == '&') q++;
            /* as VB: up to 16 bits an Integer (&HFFFF = -1), up to 32 bits a Long */
            long long sv = v <= 0xFFFF ? (long long)(short)(unsigned short)v : (long long)(int)(unsigned)v;
            t.t = T_NUM; t.num = (double)sv; t.isint = v <= 0xFFFF ? 2 : 3;
            L->pos = q;
            lex_push(L, t);
            continue;
        }
        if (isdigit(c) || (c == '.' && p + 1 < n && isdigit((unsigned char)s[p + 1]))) {
            size_t q = p; int dot = 0, exp = 0;
            while (q < n && (isdigit((unsigned char)s[q]) || (s[q] == '.' && !dot && !exp))) { if (s[q] == '.') dot = 1; q++; }
            if (q < n && (s[q] == 'e' || s[q] == 'E')) {
                size_t r = q + 1;
                if (r < n && (s[r] == '+' || s[r] == '-')) r++;
                if (r < n && isdigit((unsigned char)s[r])) { exp = 1; q = r; while (q < n && isdigit((unsigned char)s[q])) q++; }
            }
            char buf[64]; size_t k = q - p < 63 ? q - p : 63;
            memcpy(buf, s + p, k); buf[k] = 0;
            t.t = T_NUM; t.num = strtod(buf, 0);
            t.isint = !dot && !exp ? (t.num >= -32768 && t.num <= 32767 ? 2 : t.num >= -2147483648.0 && t.num <= 2147483647.0 ? 3 : 0) : 0;
            if (q < n && is_idc((unsigned char)s[q]) && s[q] != '_') return lex_fail(L, 1002, "Syntax error", t.line, (int)(q - (size_t)L->lstart));
            L->pos = q;
            lex_push(L, t);
            continue;
        }
        if (c == '[') {                         /* [name with spaces] */
            size_t q = p + 1;
            while (q < n && s[q] != ']' && s[q] != '\n') q++;
            if (q >= n || s[q] != ']') return lex_fail(L, 1002, "Syntax error", t.line, t.col);
            t.t = T_ID; t.id = intern(s + p + 1, q - p - 1); t.text = astrdup(L->ar, s + p + 1, q - p - 1);
            L->pos = q + 1;
            lex_push(L, t);
            continue;
        }
        if (is_idc(c) && !isdigit(c)) {
            size_t q = p;
            while (q < n && is_idc((unsigned char)s[q])) q++;
            t.t = T_ID; t.id = intern(s + p, q - p); t.text = astrdup(L->ar, s + p, q - p);
            L->pos = q;
            lex_push(L, t);
            continue;
        }
        if (c == '.' && p + 1 < n && (is_idc((unsigned char)s[p + 1]) || s[p + 1] == '[')) {
            /* .name: of the object before it, or of With when nothing (or an operator) comes before it */
            size_t q = p + 1;
            const char *nm; size_t nl;
            if (s[q] == '[') { size_t r = q + 1; while (r < n && s[r] != ']') r++; nm = s + q + 1; nl = r - q - 1; q = r < n ? r + 1 : r; }
            else { while (q < n && is_idc((unsigned char)s[q])) q++; nm = s + p + 1; nl = q - p - 1; }
            t.t = T_DOTID; t.id = intern(nm, nl); t.text = astrdup(L->ar, nm, nl);
            t.spaced = L->ntoks == 0 || L->toks[L->ntoks - 1].t == T_NL || (p > 0 && (s[p - 1] == ' ' || s[p - 1] == '\t'));
            L->pos = q;
            lex_push(L, t);
            continue;
        }
        static const char *two[] = { "<=", ">=", "<>", "=<", "=>", 0 };
        int got = 0;
        for (int i = 0; two[i]; i++) if (p + 1 < n && s[p] == two[i][0] && s[p + 1] == two[i][1]) {
            t.t = T_OP;
            if (!strcmp(two[i], "=<")) strcpy(t.op, "<=");
            else if (!strcmp(two[i], "=>")) strcpy(t.op, ">=");
            else strcpy(t.op, two[i]);
            L->pos += 2; got = 1; break;
        }
        if (got) { lex_push(L, t); continue; }
        if (strchr("+-*/\\^&=<>(),.", c)) { t.t = T_OP; t.op[0] = (char)c; L->pos++; lex_push(L, t); continue; }
        return lex_fail(L, 1032, "Invalid character", t.line, t.col);
    }
    tok e; memset(&e, 0, sizeof e);
    e.t = T_EOF; e.line = L->line; e.col = (int)(L->pos - (size_t)L->lstart);
    lex_push(L, e);
    return 0;
}

/* ---------------------------------------------------------------- the syntax tree */
enum { E_LIT, E_ID, E_MEMBER, E_WMEMBER, E_CALL, E_UN, E_BIN, E_NEW, E_ME, E_PAREN };
enum { O_NEG = 1, O_NOT, O_POW, O_MUL, O_DIV, O_IDIV, O_MOD, O_ADD, O_SUB, O_CAT, O_EQ, O_NE, O_LT, O_GT, O_LE, O_GE,
       O_IS, O_AND, O_OR, O_XOR, O_EQV, O_IMP };
typedef struct node {
    int k, op, line, col;
    const char *name, *text;            /* E_ID / E_MEMBER / E_WMEMBER / E_NEW: interned, as written */
    vbvar lit;                          /* E_LIT (strings: an owned vbs, freed with the code) */
    struct node *a, *b;                 /* E_MEMBER, E_CALL: a the object / the target; E_UN, E_BIN, E_PAREN */
    struct node **args; int nargs;      /* E_CALL; a missing argument is 0 */
    int parens;                         /* E_CALL: its arguments were in parentheses */
} node;

enum { S_EXPR, S_ASSIGN, S_DIM, S_REDIM, S_CONST, S_IF, S_SELECT, S_FOR, S_FOREACH, S_DO, S_WHILE, S_EXIT, S_ONERR,
       S_WITH, S_ERASE, S_RANDOMIZE, S_NOP, S_EXECUTE };
typedef struct stmt stmt;
typedef struct block { stmt **s; int n, cap; node **cases; int ncases; int iselse; } block;
struct stmt {
    int k, line, col, eline, ecol;      /* eline/ecol: Loop, Next, Wend (the timeout is told there) */
    node *a, *b, *c, *d;
    node **xs; int nxs;
    block *blocks; int nblocks;
    int flag;
};

enum { P_SUB, P_FUNC, P_GET, P_LET, P_SET };
typedef struct smod smod;
typedef struct scls scls;
typedef struct proc {
    const char *name, *text;
    int kind, pub, isdefault, explicit_;
    const char **params; int *byval; int nparams;
    block body;
    smod *mod; scls *cls;
    int line;
} proc;
struct scls {
    const char *name, *text;
    const char **fields; int *fpub; node **fdims; int nfields, capf;
    proc **procs; int nprocs, capp;
    smod *mod;
    vb_class *vcls;                     /* its objects: a class of the runtime of their own (TypeName) */
};

/* a variable: its name and value */
typedef struct svar { const char *name; vbvar v; int isconst; int pub; } svar;
typedef struct vtab { svar *v; int n, cap; } vtab;

static svar *vt_find(vtab *t, const char *name)
{
    for (int i = 0; i < t->n; i++) if (t->v[i].name == name) return &t->v[i];
    return 0;
}
static svar *vt_add(vtab *t, const char *name)
{
    svar *x = vt_find(t, name);
    if (x) return x;
    if (t->n == t->cap) {
        int nc = t->cap ? t->cap * 2 : 16;
        svar *nv = (svar *)calloc((size_t)nc, sizeof(svar));
        /* (the slots move: ByRef arguments point into them only during a call, which adds nothing to the same table) */
        if (t->n) memcpy(nv, t->v, sizeof(svar) * (size_t)t->n);
        free(t->v); t->v = nv; t->cap = nc;
    }
    x = &t->v[t->n++];
    memset(x, 0, sizeof *x);
    x->name = name;
    return x;
}
static void vt_clear(vtab *t)
{
    for (int i = 0; i < t->n; i++) vb_vfree(&t->v[i].v);
    free(t->v); t->v = 0; t->n = t->cap = 0;
}

/* ---------------------------------------------------------------- the parser */
typedef struct parser {
    lexer *L; int p;
    arena **ar;
    smod *mod;
    scls *cls;                          /* inside Class */
    proc *pr;                           /* inside a procedure */
    int indo, infor;                    /* Exit Do / Exit For allowed */
    int err, errnum, errline, errcol; const char *errmsg;   /* the first compile error */
    int inlineif;                       /* in a one-line If: Else ends a statement */
    int explicit_;
} parser;

/* the result of parsing a piece of code: its procedures and classes, the statements outside them */
typedef struct unit {
    proc **procs; int nprocs, capp;
    scls **classes; int nclasses, capc;
    block top;
    int explicit_;
} unit;

static tok *cur(parser *P) { return &P->L->toks[P->p]; }
static tok *peekt(parser *P, int k) { int i = P->p + k; return &P->L->toks[i < P->L->ntoks ? i : P->L->ntoks - 1]; }
static void adv(parser *P) { if (cur(P)->t != T_EOF) P->p++; }
static void *perr_at(parser *P, tok *t, int num, const char *msg)
{
    if (!P->err) { P->err = 1; P->errnum = num; P->errmsg = msg; P->errline = t->line; P->errcol = t->col; }
    return 0;
}
static void *perr(parser *P, int num, const char *msg) { return perr_at(P, cur(P), num, msg); }
static int is_kw(tok *t, const char *k) { return t->t == T_ID && !strcmp(t->id, k); }
static int at(parser *P, const char *k) { return is_kw(cur(P), k); }
static int is_op(tok *t, const char *o) { return t->t == T_OP && !strcmp(t->op, o); }
static int atop(parser *P, const char *o) { return is_op(cur(P), o); }
static int eos(parser *P) { return cur(P)->t == T_NL || cur(P)->t == T_EOF || (P->inlineif && cur(P)->t == T_ID && (!strcmp(cur(P)->id, "else") || !strcmp(cur(P)->id, "elseif"))); }
static int accept(parser *P, const char *k) { if (at(P, k)) { adv(P); return 1; } return 0; }
static int acceptop(parser *P, const char *o) { if (atop(P, o)) { adv(P); return 1; } return 0; }

static const char *const reserved[] = { "and", "byref", "byval", "call", "case", "class", "const", "dim", "do", "each",
    "else", "elseif", "empty", "end", "eqv", "erase", "exit", "false", "for", "function", "if", "imp", "in", "is",
    "loop", "me", "mod", "new", "next", "not", "nothing", "null", "on", "or", "preserve", "private", "public", "redim",
    "select", "set", "sub", "then", "to", "true", "until", "wend", "while", "with", "xor", "option", "property", "let",
    "get", "step", "rem", "resume", "goto", "stop", 0 };
static int reserved_word(const char *id)
{
    for (int i = 0; reserved[i]; i++) if (!strcmp(reserved[i], id)) return 1;
    return 0;
}

static node *mk(parser *P, int k, tok *t)
{
    node *n = (node *)aalloc(P->ar, sizeof(node));
    n->k = k; n->line = t->line; n->col = t->col;
    return n;
}
static void push_arg(parser *P, node *call, node *a)
{
    node **na = (node **)aalloc(P->ar, sizeof(node *) * (size_t)(call->nargs + 1));
    if (call->nargs) memcpy(na, call->args, sizeof(node *) * (size_t)call->nargs);
    na[call->nargs++] = a;
    call->args = na;
}

static node *p_expr(parser *P);
static int p_arglist_paren(parser *P, node *call)      /* ( [a] {, [a]} ) */
{
    adv(P);
    call->parens = 1;
    if (acceptop(P, ")")) return 1;
    for (;;) {
        node *a = 0;
        if (!atop(P, ",") && !atop(P, ")")) { a = p_expr(P); if (!a) return 0; }
        push_arg(P, call, a);
        if (acceptop(P, ",")) continue;
        if (acceptop(P, ")")) return 1;
        perr(P, 1006, "Expected ')'");
        return 0;
    }
}
static node *p_postfix(parser *P, node *n)
{
    for (;;) {
        tok *t = cur(P);
        if (is_op(t, "(")) {
            node *c = mk(P, E_CALL, t);
            c->a = n; c->line = n->line; c->col = n->col;
            if (!p_arglist_paren(P, c)) return 0;
            n = c;
            continue;
        }
        if (t->t == T_DOTID && !t->spaced) {
            node *m = mk(P, E_MEMBER, t);
            m->a = n; m->name = t->id; m->text = t->text; m->line = n->line; m->col = n->col;
            adv(P);
            n = m;
            continue;
        }
        return n;
    }
}
static node *p_primary(parser *P)
{
    tok *t = cur(P);
    node *n;
    switch (t->t) {
    case T_NUM:
        n = mk(P, E_LIT, t);
        n->lit = t->isint == 2 ? vb_v_i((vb_i16)t->num) : t->isint == 3 ? vb_v_l((vb_i32)t->num) : vb_v_d(t->num);
        adv(P);
        return n;
    case T_STR: {
        n = mk(P, E_LIT, t);
        vbvar z = vb_v_empty();
        vb_vset(&z, vb_v_s(vb_sfromutf8(t->str)));
        n->lit = z;
        adv(P);
        return n;
    }
    case T_DATE: {
        n = mk(P, E_LIT, t);
        vb_date d = vb_v2date(vb_v_s(vb_sfromutf8(t->str)));
        if (vb_errpend) { vb_err_clear_pending(); return perr_at(P, t, 1002, "Syntax error"); }
        n->lit = vb_v_date(d);
        adv(P);
        return n;
    }
    case T_DOTID:
        n = mk(P, E_WMEMBER, t);
        n->name = t->id; n->text = t->text;
        adv(P);
        return p_postfix(P, n);
    case T_OP:
        if (is_op(t, "(")) {
            adv(P);
            node *e = p_expr(P);
            if (!e) return 0;
            if (!acceptop(P, ")")) return perr(P, 1006, "Expected ')'");
            n = mk(P, E_PAREN, t);
            n->a = e;
            return p_postfix(P, n);
        }
        return perr(P, 1002, "Syntax error");
    case T_ID:
        if (!strcmp(t->id, "true") || !strcmp(t->id, "false")) { n = mk(P, E_LIT, t); n->lit = vb_v_bool(t->id[0] == 't' ? -1 : 0); adv(P); return n; }
        if (!strcmp(t->id, "empty")) { n = mk(P, E_LIT, t); n->lit = vb_v_empty(); adv(P); return n; }
        if (!strcmp(t->id, "null")) { n = mk(P, E_LIT, t); n->lit = vb_v_null(); adv(P); return n; }
        if (!strcmp(t->id, "nothing")) { n = mk(P, E_LIT, t); n->lit = vb_v_obj(0); adv(P); return n; }
        if (!strcmp(t->id, "me")) {
            if (!P->cls) return perr(P, 1037, "Invalid use of 'Me' keyword");
            n = mk(P, E_ME, t); adv(P); return p_postfix(P, n);
        }
        if (!strcmp(t->id, "new")) {
            adv(P);
            if (cur(P)->t != T_ID) return perr(P, 1010, "Expected identifier");
            n = mk(P, E_NEW, t); n->name = cur(P)->id; n->text = cur(P)->text;
            adv(P);
            return n;
        }
        if (reserved_word(t->id)) return perr(P, 1002, "Syntax error");
        n = mk(P, E_ID, t); n->name = t->id; n->text = t->text;
        adv(P);
        return p_postfix(P, n);
    default:
        return perr(P, 1002, "Syntax error");
    }
}
static node *bin(parser *P, tok *t, int op, node *a, node *b)
{
    node *n = mk(P, E_BIN, t);
    n->op = op; n->a = a; n->b = b; n->line = a->line; n->col = a->col;
    return n;
}
static node *p_pow(parser *P)
{
    node *a = p_primary(P);
    if (!a) return 0;
    while (atop(P, "^")) {
        tok *t = cur(P); adv(P);
        node *b;
        if (atop(P, "-") || atop(P, "+")) {          /* 2 ^ -1 */
            tok *u = cur(P); int neg = is_op(u, "-"); adv(P);
            b = p_primary(P); if (!b) return 0;
            if (neg) { node *x = mk(P, E_UN, u); x->op = O_NEG; x->a = b; b = x; }
        } else { b = p_primary(P); if (!b) return 0; }
        a = bin(P, t, O_POW, a, b);
    }
    return a;
}
static node *p_unary(parser *P)
{
    if (atop(P, "-") || atop(P, "+")) {
        tok *t = cur(P); int neg = is_op(t, "-"); adv(P);
        node *a = p_unary(P);
        if (!a) return 0;
        if (!neg) return a;
        node *n = mk(P, E_UN, t); n->op = O_NEG; n->a = a;
        return n;
    }
    return p_pow(P);
}
static node *p_mul(parser *P)
{
    node *a = p_unary(P);
    while (a && (atop(P, "*") || atop(P, "/"))) { tok *t = cur(P); int op = is_op(t, "*") ? O_MUL : O_DIV; adv(P); node *b = p_unary(P); if (!b) return 0; a = bin(P, t, op, a, b); }
    return a;
}
static node *p_idiv(parser *P)
{
    node *a = p_mul(P);
    while (a && atop(P, "\\")) { tok *t = cur(P); adv(P); node *b = p_mul(P); if (!b) return 0; a = bin(P, t, O_IDIV, a, b); }
    return a;
}
static node *p_mod(parser *P)
{
    node *a = p_idiv(P);
    while (a && at(P, "mod")) { tok *t = cur(P); adv(P); node *b = p_idiv(P); if (!b) return 0; a = bin(P, t, O_MOD, a, b); }
    return a;
}
static node *p_add(parser *P)
{
    node *a = p_mod(P);
    while (a && (atop(P, "+") || atop(P, "-"))) { tok *t = cur(P); int op = is_op(t, "+") ? O_ADD : O_SUB; adv(P); node *b = p_mod(P); if (!b) return 0; a = bin(P, t, op, a, b); }
    return a;
}
static node *p_cat(parser *P)
{
    node *a = p_add(P);
    while (a && atop(P, "&")) { tok *t = cur(P); adv(P); node *b = p_add(P); if (!b) return 0; a = bin(P, t, O_CAT, a, b); }
    return a;
}
static node *p_cmp(parser *P)
{
    node *a = p_cat(P);
    for (;;) {
        if (!a) return 0;
        tok *t = cur(P);
        int op = is_op(t, "=") ? O_EQ : is_op(t, "<>") ? O_NE : is_op(t, "<") ? O_LT : is_op(t, ">") ? O_GT :
                 is_op(t, "<=") ? O_LE : is_op(t, ">=") ? O_GE : is_kw(t, "is") ? O_IS : 0;
        if (!op) return a;
        adv(P);
        node *b = p_cat(P);
        if (!b) return 0;
        a = bin(P, t, op, a, b);
    }
}
static node *p_not(parser *P)
{
    if (at(P, "not")) {
        tok *t = cur(P); adv(P);
        node *a = p_not(P);
        if (!a) return 0;
        node *n = mk(P, E_UN, t); n->op = O_NOT; n->a = a;
        return n;
    }
    return p_cmp(P);
}
static node *p_and(parser *P)
{
    node *a = p_not(P);
    while (a && at(P, "and")) { tok *t = cur(P); adv(P); node *b = p_not(P); if (!b) return 0; a = bin(P, t, O_AND, a, b); }
    return a;
}
static node *p_or(parser *P)
{
    node *a = p_and(P);
    while (a && at(P, "or")) { tok *t = cur(P); adv(P); node *b = p_and(P); if (!b) return 0; a = bin(P, t, O_OR, a, b); }
    return a;
}
static node *p_xor(parser *P)
{
    node *a = p_or(P);
    while (a && at(P, "xor")) { tok *t = cur(P); adv(P); node *b = p_or(P); if (!b) return 0; a = bin(P, t, O_XOR, a, b); }
    return a;
}
static node *p_eqv(parser *P)
{
    node *a = p_xor(P);
    while (a && at(P, "eqv")) { tok *t = cur(P); adv(P); node *b = p_xor(P); if (!b) return 0; a = bin(P, t, O_EQV, a, b); }
    return a;
}
static node *p_expr(parser *P)
{
    node *a = p_eqv(P);
    while (a && at(P, "imp")) { tok *t = cur(P); adv(P); node *b = p_eqv(P); if (!b) return 0; a = bin(P, t, O_IMP, a, b); }
    return a;
}

/* ---- statements */
static void bpush(parser *P, block *b, stmt *s)
{
    if (b->n == b->cap) {
        int nc = b->cap ? b->cap * 2 : 8;
        stmt **ns = (stmt **)aalloc(P->ar, sizeof(stmt *) * (size_t)nc);
        if (b->n) memcpy(ns, b->s, sizeof(stmt *) * (size_t)b->n);
        b->s = ns; b->cap = nc;
    }
    b->s[b->n++] = s;
}
static block *addblock(parser *P, stmt *s)
{
    block *nb = (block *)aalloc(P->ar, sizeof(block) * (size_t)(s->nblocks + 1));
    if (s->nblocks) memcpy(nb, s->blocks, sizeof(block) * (size_t)s->nblocks);
    s->blocks = nb;
    return &s->blocks[s->nblocks++];
}
static void pushx(parser *P, stmt *s, node *x)
{
    node **nx = (node **)aalloc(P->ar, sizeof(node *) * (size_t)(s->nxs + 1));
    if (s->nxs) memcpy(nx, s->xs, sizeof(node *) * (size_t)s->nxs);
    nx[s->nxs++] = x;
    s->xs = nx;
}
static stmt *mks(parser *P, int k, tok *t)
{
    stmt *s = (stmt *)aalloc(P->ar, sizeof(stmt));
    s->k = k; s->line = t->line; s->col = t->col;
    return s;
}
static int end_of_stmt(parser *P)
{
    if (eos(P)) return 1;
    perr(P, 1025, "Expected end of statement");
    return 0;
}
static void skip_nl(parser *P) { while (cur(P)->t == T_NL) adv(P); }

static int p_block(parser *P, block *b, unit *u, int (*stop)(parser *));
static stmt *p_stmt(parser *P, unit *u);

/* the stop tests of the blocks: the statement that ends them */
static int st_endif(parser *P) { return at(P, "else") || at(P, "elseif") || (at(P, "end") && is_kw(peekt(P, 1), "if")); }
static int st_next(parser *P) { return at(P, "next"); }
static int st_loop(parser *P) { return at(P, "loop"); }
static int st_wend(parser *P) { return at(P, "wend"); }
static int st_case(parser *P) { return at(P, "case") || (at(P, "end") && is_kw(peekt(P, 1), "select")); }
static int st_with(parser *P) { return at(P, "end") && is_kw(peekt(P, 1), "with"); }
static int st_proc(parser *P) { return at(P, "end") && (is_kw(peekt(P, 1), "function") || is_kw(peekt(P, 1), "sub") || is_kw(peekt(P, 1), "property")); }
static int st_none(parser *P) { (void)P; return 0; }

static int expect_end(parser *P, const char *what, int num, const char *msg)
{
    if (!at(P, "end")) { perr(P, 1014, "Expected 'End'"); return 0; }
    adv(P);
    if (!accept(P, what)) { perr(P, num, msg); return 0; }
    return end_of_stmt(P);
}

/* Dim / ReDim / Public / Private: name [(bounds)] {, ...} */
static stmt *p_dimlist(parser *P, stmt *s, int redim)
{
    for (;;) {
        tok *t = cur(P);
        if (t->t != T_ID || reserved_word(t->id)) return perr(P, 1010, "Expected identifier");
        node *n = mk(P, E_ID, t); n->name = t->id; n->text = t->text;
        adv(P);
        if (atop(P, "(")) {
            adv(P);
            n->parens = 1;
            if (!acceptop(P, ")")) {
                for (;;) {
                    node *e = p_expr(P);
                    if (!e) return 0;
                    push_arg(P, n, e);
                    if (acceptop(P, ",")) continue;
                    if (acceptop(P, ")")) break;
                    return perr(P, 1006, "Expected ')'");
                }
            }
            if (redim && !n->nargs) return perr(P, 1023, "Expected expression");
        } else if (redim) return perr(P, 1005, "Expected '('");
        pushx(P, s, n);
        if (!acceptop(P, ",")) break;
    }
    return end_of_stmt(P) ? s : 0;
}
static stmt *p_const(parser *P, stmt *s)
{
    for (;;) {
        tok *t = cur(P);
        if (t->t != T_ID || reserved_word(t->id)) return perr(P, 1010, "Expected identifier");
        node *n = mk(P, E_ID, t); n->name = t->id; n->text = t->text;
        adv(P);
        if (!acceptop(P, "=")) return perr(P, 1011, "Expected '='");
        n->a = p_expr(P);
        if (!n->a) return 0;
        pushx(P, s, n);
        if (!acceptop(P, ",")) break;
    }
    return end_of_stmt(P) ? s : 0;
}

/* a statement that begins with an expression: an assignment, or a call */
static stmt *p_exprstmt(parser *P, int isset, int iscall)
{
    tok *t = cur(P);
    node *lhs;
    if (t->t == T_ID && !reserved_word(t->id)) {
        lhs = mk(P, E_ID, t); lhs->name = t->id; lhs->text = t->text; adv(P);
    } else if (t->t == T_DOTID) {
        lhs = mk(P, E_WMEMBER, t); lhs->name = t->id; lhs->text = t->text; adv(P);
    } else if (is_kw(t, "me")) {
        if (!P->cls) return perr(P, 1037, "Invalid use of 'Me' keyword");
        lhs = mk(P, E_ME, t); adv(P);
    } else return perr(P, 1024, "Expected statement");
    lhs = p_postfix(P, lhs);
    if (!lhs) return 0;
    if (!iscall && atop(P, "=")) {
        adv(P);
        stmt *s = mks(P, S_ASSIGN, t);
        s->a = lhs; s->flag = isset;
        s->b = p_expr(P);
        if (!s->b) return 0;
        return end_of_stmt(P) ? s : 0;
    }
    if (isset) return perr(P, 1011, "Expected '='");
    stmt *s = mks(P, S_EXPR, t);
    if (eos(P)) {                               /* Foo / Foo(x) / Call Foo(a, b) */
        if (lhs->k == E_CALL && !iscall && lhs->nargs > 1)
            return perr_at(P, t, 1044, "Cannot use parentheses when calling a Sub");
        if (lhs->k == E_CALL && !iscall && lhs->nargs == 1 && lhs->args[0]) {   /* Foo (x): x by value */
            node *pa = mk(P, E_PAREN, t); pa->a = lhs->args[0]; pa->line = lhs->args[0]->line; pa->col = lhs->args[0]->col;
            lhs->args[0] = pa;
        }
        if (lhs->k != E_CALL) { node *c = mk(P, E_CALL, t); c->a = lhs; c->line = lhs->line; c->col = lhs->col; lhs = c; }
        s->a = lhs;
        return s;
    }
    if (iscall) { end_of_stmt(P); return 0; }
    /* Foo a, b  (or Foo (a), b: the first argument in parentheses) */
    node *c = mk(P, E_CALL, t);
    c->line = lhs->line; c->col = lhs->col;
    if (lhs->k == E_CALL && lhs->nargs == 1 && lhs->args[0]) {
        node *pa = mk(P, E_PAREN, t); pa->a = lhs->args[0];
        c->a = lhs->a;
        push_arg(P, c, p_postfix(P, pa));
        if (!c->args[0]) return 0;
        /* (Foo (1) + 2, 3: the rest of the first argument) */
        if (!atop(P, ",") && !eos(P)) {
            P->p--; perr(P, 1025, "Expected end of statement"); return 0;
        }
        if (!acceptop(P, ",")) { s->a = c; return end_of_stmt(P) ? s : 0; }
    } else c->a = lhs;
    for (;;) {
        node *a = 0;
        if (!atop(P, ",") && !eos(P)) { a = p_expr(P); if (!a) return 0; }
        push_arg(P, c, a);
        if (acceptop(P, ",")) continue;
        break;
    }
    s->a = c;
    return end_of_stmt(P) ? s : 0;
}

static int p_inline_stmts(parser *P, block *b, unit *u, int stop_else)
{
    /* the statements of a one-line If / of a Case on its line: up to the end of the line (or Else) */
    for (;;) {
        if (cur(P)->t == T_EOF || (cur(P)->t == T_NL && cur(P)->op[0] == '\n')) return 1;
        if (cur(P)->t == T_NL) { adv(P); continue; }
        if (stop_else && (at(P, "else") || at(P, "elseif"))) return 1;
        stmt *s = p_stmt(P, u);
        if (!s) return 0;
        bpush(P, b, s);
    }
}

static stmt *p_if(parser *P, unit *u, tok *t)
{
    stmt *s = mks(P, S_IF, t);
    node *c = p_expr(P);
    if (!c) return 0;
    if (!accept(P, "then")) return perr(P, 1017, "Expected 'Then'");
    if (!eos(P)) {                              /* If c Then a: b [Else c: d] */
        pushx(P, s, c);
        int keep = P->inlineif;
        P->inlineif = 1;
        int ok = p_inline_stmts(P, addblock(P, s), u, 1);
        P->inlineif = keep;
        if (!ok) return 0;
        if (accept(P, "else")) { if (!p_inline_stmts(P, addblock(P, s), u, 0)) return 0; }
        else if (at(P, "elseif")) return perr(P, 1024, "Expected statement");
        return s;
    }
    pushx(P, s, c);
    if (!p_block(P, addblock(P, s), u, st_endif)) return 0;
    for (;;) {
        if (accept(P, "elseif")) {
            c = p_expr(P);
            if (!c) return 0;
            if (!accept(P, "then")) return perr(P, 1017, "Expected 'Then'");
            pushx(P, s, c);
            if (!eos(P)) {                      /* ElseIf c Then stmt (on its line) */
                block *b = addblock(P, s);
                if (!p_inline_stmts(P, b, u, 0)) return 0;
                if (!p_block(P, b, u, st_endif)) return 0;
            } else if (!p_block(P, addblock(P, s), u, st_endif)) return 0;
            continue;
        }
        if (accept(P, "else")) {
            block *b = addblock(P, s);
            if (!eos(P)) { if (!p_inline_stmts(P, b, u, 0)) return 0; }
            if (!p_block(P, b, u, st_endif)) return 0;
            if (at(P, "else") || at(P, "elseif")) return perr(P, 1014, "Expected 'End'");
        }
        break;
    }
    return expect_end(P, "if", 1012, "Expected 'If'") ? s : 0;
}

static stmt *p_select(parser *P, unit *u, tok *t)
{
    if (!accept(P, "case")) return perr(P, 1021, "Expected 'Case'");
    stmt *s = mks(P, S_SELECT, t);
    s->a = p_expr(P);
    if (!s->a || !end_of_stmt(P)) return 0;
    skip_nl(P);
    while (at(P, "case")) {
        adv(P);
        block *b = addblock(P, s);
        if (accept(P, "else")) b->iselse = 1;
        else for (;;) {
            node *e = p_expr(P);
            if (!e) return 0;
            node **nc = (node **)aalloc(P->ar, sizeof(node *) * (size_t)(b->ncases + 1));
            if (b->ncases) memcpy(nc, b->cases, sizeof(node *) * (size_t)b->ncases);
            nc[b->ncases++] = e; b->cases = nc;
            if (!acceptop(P, ",")) break;
        }
        if (!eos(P)) { if (!p_inline_stmts(P, b, u, 0)) return 0; }   /* Case 1 x = 2 (VBScript needs no ':') */
        if (!p_block(P, b, u, st_case)) return 0;
        if (b->iselse && at(P, "case")) return perr(P, 1014, "Expected 'End'");
    }
    if (!at(P, "end")) return perr(P, 1021, "Expected 'Case'");
    return expect_end(P, "select", 1022, "Expected 'Select'") ? s : 0;
}

static stmt *p_for(parser *P, unit *u, tok *t)
{
    stmt *s;
    if (accept(P, "each")) {
        s = mks(P, S_FOREACH, t);
        tok *v = cur(P);
        if (v->t != T_ID || reserved_word(v->id)) return perr(P, 1010, "Expected identifier");
        s->a = mk(P, E_ID, v); s->a->name = v->id; s->a->text = v->text; adv(P);
        if (!accept(P, "in")) return perr(P, 1046, "Expected 'In'");
        s->b = p_expr(P);
        if (!s->b || !end_of_stmt(P)) return 0;
    } else {
        s = mks(P, S_FOR, t);
        tok *v = cur(P);
        if (v->t != T_ID || reserved_word(v->id)) return perr(P, 1010, "Expected identifier");
        s->a = mk(P, E_ID, v); s->a->name = v->id; s->a->text = v->text; adv(P);
        if (!acceptop(P, "=")) return perr(P, 1011, "Expected '='");
        s->b = p_expr(P); if (!s->b) return 0;
        if (!accept(P, "to")) return perr(P, 1013, "Expected 'To'");
        s->c = p_expr(P); if (!s->c) return 0;
        if (accept(P, "step")) { s->d = p_expr(P); if (!s->d) return 0; }
        if (!end_of_stmt(P)) return 0;
    }
    P->infor++;
    int ok = p_block(P, addblock(P, s), u, st_next);
    P->infor--;
    if (!ok) return 0;
    if (!at(P, "next")) return perr(P, 1020, "Expected 'Next'");
    s->eline = cur(P)->line; s->ecol = cur(P)->col;
    adv(P);
    if (cur(P)->t == T_ID && !reserved_word(cur(P)->id)) adv(P);   /* (Next i) */
    return end_of_stmt(P) ? s : 0;
}

static stmt *p_do(parser *P, unit *u, tok *t)
{
    stmt *s = mks(P, S_DO, t);
    if (at(P, "while") || at(P, "until")) {
        s->flag = 1 | (at(P, "until") ? 4 : 0);
        adv(P);
        s->a = p_expr(P);
        if (!s->a) return 0;
    }
    if (!end_of_stmt(P)) return 0;
    P->indo++;
    int ok = p_block(P, addblock(P, s), u, st_loop);
    P->indo--;
    if (!ok) return 0;
    if (!at(P, "loop")) return perr(P, 1019, "Expected 'Loop'");
    s->eline = cur(P)->line; s->ecol = cur(P)->col;
    adv(P);
    if (at(P, "while") || at(P, "until")) {
        if (s->flag) return perr(P, 1025, "Expected end of statement");
        s->flag = 2 | (at(P, "until") ? 4 : 0);
        adv(P);
        s->a = p_expr(P);
        if (!s->a) return 0;
    }
    return end_of_stmt(P) ? s : 0;
}

static void unit_addproc(parser *P, unit *u, proc *pr)
{
    if (u->nprocs == u->capp) {
        int nc = u->capp ? u->capp * 2 : 8;
        proc **np = (proc **)aalloc(P->ar, sizeof(proc *) * (size_t)nc);
        if (u->nprocs) memcpy(np, u->procs, sizeof(proc *) * (size_t)u->nprocs);
        u->procs = np; u->capp = nc;
    }
    u->procs[u->nprocs++] = pr;
}
static void cls_addproc(parser *P, scls *c, proc *pr)
{
    if (c->nprocs == c->capp) {
        int nc = c->capp ? c->capp * 2 : 8;
        proc **np = (proc **)aalloc(P->ar, sizeof(proc *) * (size_t)nc);
        if (c->nprocs) memcpy(np, c->procs, sizeof(proc *) * (size_t)c->nprocs);
        c->procs = np; c->capp = nc;
    }
    c->procs[c->nprocs++] = pr;
}
static void cls_addfield(parser *P, scls *c, node *n, int pub)
{
    if (c->nfields == c->capf) {
        int nc = c->capf ? c->capf * 2 : 8;
        const char **nf = (const char **)aalloc(P->ar, sizeof(char *) * (size_t)nc);
        int *np = (int *)aalloc(P->ar, sizeof(int) * (size_t)nc);
        node **nd = (node **)aalloc(P->ar, sizeof(node *) * (size_t)nc);
        if (c->nfields) { memcpy(nf, c->fields, sizeof(char *) * (size_t)c->nfields); memcpy(np, c->fpub, sizeof(int) * (size_t)c->nfields);
                          memcpy(nd, c->fdims, sizeof(node *) * (size_t)c->nfields); }
        c->fields = nf; c->fpub = np; c->fdims = nd; c->capf = nc;
    }
    c->fields[c->nfields] = n->name; c->fpub[c->nfields] = pub; c->fdims[c->nfields] = n->parens ? n : 0;
    c->nfields++;
}

/* Function / Sub / Property ... End ... */
static proc *p_proc(parser *P, unit *u, int pub, int isdefault)
{
    tok *t = cur(P);
    int kind;
    const char *endw;
    if (accept(P, "function")) { kind = P_FUNC; endw = "function"; }
    else if (accept(P, "sub")) { kind = P_SUB; endw = "sub"; }
    else {
        adv(P);                                 /* property */
        if (accept(P, "get")) kind = P_GET;
        else if (accept(P, "let")) kind = P_LET;
        else if (accept(P, "set")) kind = P_SET;
        else return perr(P, 1049, "Expected Let or Set or Get in property declaration");
        if (!P->cls) return perr_at(P, t, 1048, "Must be defined inside a Class");
        endw = "property";
    }
    if (P->pr) return perr_at(P, t, 1024, "Expected statement");
    tok *nt = cur(P);
    if (nt->t != T_ID || reserved_word(nt->id)) return perr(P, 1010, "Expected identifier");
    proc *pr = (proc *)aalloc(P->ar, sizeof(proc));
    pr->name = nt->id; pr->text = nt->text; pr->kind = kind; pr->pub = pub; pr->isdefault = isdefault;
    pr->mod = P->mod; pr->cls = P->cls; pr->line = t->line; pr->explicit_ = P->explicit_;
    adv(P);
    if (isdefault && kind != P_FUNC && kind != P_GET && kind != P_SUB) return perr_at(P, t, 1058, "'Default' specification can only be on Property Get");
    if (acceptop(P, "(")) {
        if (!acceptop(P, ")")) {
            const char *names[64]; int bv[64]; int n = 0;
            for (;;) {
                int byval = 0;
                if (accept(P, "byval")) byval = 1;
                else accept(P, "byref");
                tok *pt = cur(P);
                if (pt->t != T_ID || reserved_word(pt->id)) return perr(P, 1010, "Expected identifier");
                adv(P);
                if (acceptop(P, "(")) { if (!acceptop(P, ")")) return perr(P, 1006, "Expected ')'"); }
                if (n < 64) { names[n] = pt->id; bv[n] = byval; n++; }
                if (acceptop(P, ",")) continue;
                if (acceptop(P, ")")) break;
                return perr(P, 1006, "Expected ')'");
            }
            pr->params = (const char **)aalloc(P->ar, sizeof(char *) * (size_t)n);
            pr->byval = (int *)aalloc(P->ar, sizeof(int) * (size_t)n);
            memcpy(pr->params, names, sizeof(char *) * (size_t)n);
            memcpy(pr->byval, bv, sizeof(int) * (size_t)n);
            pr->nparams = n;
        }
    }
    if (!end_of_stmt(P)) return 0;
    if (P->cls && (pr->name == iname("class_initialize") || pr->name == iname("class_terminate")) && pr->nparams)
        return perr_at(P, nt, 1053, "Class initialize or terminate do not have arguments");
    if ((kind == P_LET || kind == P_SET) && !pr->nparams) return perr_at(P, nt, 1054, "Property set or let must have at least one argument");
    P->pr = pr;
    int ok = p_block(P, &pr->body, u, st_proc);
    P->pr = 0;
    if (!ok) return 0;
    if (!at(P, "end")) return perr(P, 1014, "Expected 'End'");
    adv(P);
    if (!accept(P, endw)) return perr(P, kind == P_FUNC ? 1015 : kind == P_SUB ? 1016 : 1050,
                                     kind == P_FUNC ? "Expected 'Function'" : kind == P_SUB ? "Expected 'Sub'" : "Expected 'Property'");
    if (!end_of_stmt(P)) return 0;
    return pr;
}

static scls *p_class(parser *P, unit *u, tok *t)
{
    if (P->pr || P->cls) return perr_at(P, t, 1024, "Expected statement");
    tok *nt = cur(P);
    if (nt->t != T_ID || reserved_word(nt->id)) return perr(P, 1010, "Expected identifier");
    scls *c = (scls *)aalloc(P->ar, sizeof(scls));
    c->name = nt->id; c->text = nt->text; c->mod = P->mod;
    adv(P);
    if (!end_of_stmt(P)) return 0;
    P->cls = c;
    int hasdefault = 0;
    for (;;) {
        skip_nl(P);
        tok *s = cur(P);
        if (s->t == T_EOF) { P->cls = 0; return perr(P, 1014, "Expected 'End'"); }
        if (at(P, "end")) {
            adv(P);
            if (!accept(P, "class")) { P->cls = 0; return perr(P, 1047, "Expected 'Class'"); }
            P->cls = 0;
            return end_of_stmt(P) ? c : 0;
        }
        int pub = 1, isdefault = 0, given = 0;
        if (accept(P, "public")) { given = 1; if (accept(P, "default")) isdefault = 1; }
        else if (accept(P, "private")) { given = 1; pub = 0; }
        else if (at(P, "default")) { P->cls = 0; return perr(P, 1057, "'Default' specification must also specify 'Public'"); }
        if (at(P, "function") || at(P, "sub") || at(P, "property")) {
            proc *pr = p_proc(P, u, pub, isdefault);
            if (!pr) { P->cls = 0; return 0; }
            if (isdefault) { if (hasdefault) { P->cls = 0; return perr_at(P, s, 1052, "Cannot have multiple default property/method in a Class"); } hasdefault = 1; }
            cls_addproc(P, c, pr);
            continue;
        }
        if (isdefault) { P->cls = 0; return perr(P, 1058, "'Default' specification can only be on Property Get"); }
        if (accept(P, "dim") || given) {
            stmt tmp; memset(&tmp, 0, sizeof tmp);
            if (!p_dimlist(P, &tmp, 0)) { P->cls = 0; return 0; }
            for (int i = 0; i < tmp.nxs; i++) cls_addfield(P, c, tmp.xs[i], pub);
            continue;
        }
        P->cls = 0;
        return perr(P, 1024, "Expected statement");
    }
}

static stmt *p_stmt(parser *P, unit *u)
{
    tok *t = cur(P);
    if (t->t == T_DOTID) return p_exprstmt(P, 0, 0);
    if (t->t != T_ID) return perr(P, 1024, "Expected statement");
    const char *k = t->id;
    if (!strcmp(k, "dim")) { adv(P); stmt *s = mks(P, S_DIM, t); return p_dimlist(P, s, 0); }
    if (!strcmp(k, "redim")) {
        adv(P);
        stmt *s = mks(P, S_REDIM, t);
        if (accept(P, "preserve")) s->flag = 1;
        return p_dimlist(P, s, 1);
    }
    if (!strcmp(k, "const")) { adv(P); stmt *s = mks(P, S_CONST, t); return p_const(P, s); }
    if (!strcmp(k, "public") || !strcmp(k, "private")) {
        int pub = k[1] == 'u';
        adv(P);
        if (P->pr) return perr_at(P, t, 1024, "Expected statement");
        if (at(P, "function") || at(P, "sub") || at(P, "property")) {
            if (at(P, "property") && !P->cls) return perr(P, 1048, "Must be defined inside a Class");
            proc *pr = p_proc(P, u, pub, 0);
            if (!pr) return 0;
            unit_addproc(P, u, pr);
            return mks(P, S_NOP, t);
        }
        if (accept(P, "const")) { stmt *s = mks(P, S_CONST, t); s->flag = pub ? 2 : 1; return p_const(P, s); }
        if (at(P, "default")) return perr(P, 1048, "Must be defined inside a Class");
        stmt *s = mks(P, S_DIM, t);
        s->flag = pub ? 2 : 1;
        return p_dimlist(P, s, 0);
    }
    if (!strcmp(k, "function") || !strcmp(k, "sub") || (!strcmp(k, "property") && 0)) {
        proc *pr = p_proc(P, u, 1, 0);
        if (!pr) return 0;
        unit_addproc(P, u, pr);
        return mks(P, S_NOP, t);
    }
    if (!strcmp(k, "property")) return perr(P, 1048, "Must be defined inside a Class");
    if (!strcmp(k, "class")) {
        adv(P);
        scls *c = p_class(P, u, t);
        if (!c) return 0;
        if (u->nclasses == u->capc) {
            int nc = u->capc ? u->capc * 2 : 4;
            scls **ncl = (scls **)aalloc(P->ar, sizeof(scls *) * (size_t)nc);
            if (u->nclasses) memcpy(ncl, u->classes, sizeof(scls *) * (size_t)u->nclasses);
            u->classes = ncl; u->capc = nc;
        }
        u->classes[u->nclasses++] = c;
        return mks(P, S_NOP, t);
    }
    if (!strcmp(k, "if")) { adv(P); return p_if(P, u, t); }
    if (!strcmp(k, "select")) { adv(P); return p_select(P, u, t); }
    if (!strcmp(k, "for")) { adv(P); return p_for(P, u, t); }
    if (!strcmp(k, "do")) { adv(P); return p_do(P, u, t); }
    if (!strcmp(k, "while")) {
        adv(P);
        stmt *s = mks(P, S_WHILE, t);
        s->a = p_expr(P);
        if (!s->a || !end_of_stmt(P)) return 0;
        if (!p_block(P, addblock(P, s), u, st_wend)) return 0;
        if (!at(P, "wend")) return perr(P, 1018, "Expected 'Wend'");
        s->eline = cur(P)->line; s->ecol = cur(P)->col;
        adv(P);
        return end_of_stmt(P) ? s : 0;
    }
    if (!strcmp(k, "with")) {
        adv(P);
        stmt *s = mks(P, S_WITH, t);
        s->a = p_expr(P);
        if (!s->a || !end_of_stmt(P)) return 0;
        if (!p_block(P, addblock(P, s), u, st_with)) return 0;
        return expect_end(P, "with", 1029, "Expected 'With'") ? s : 0;
    }
    if (!strcmp(k, "exit")) {
        adv(P);
        stmt *s = mks(P, S_EXIT, t);
        if (accept(P, "do")) { if (!P->indo) return perr_at(P, t, 1039, "Invalid 'exit' statement"); s->flag = 1; }
        else if (accept(P, "for")) { if (!P->infor) return perr_at(P, t, 1039, "Invalid 'exit' statement"); s->flag = 2; }
        else if (accept(P, "function")) { if (!P->pr || P->pr->kind != P_FUNC) return perr_at(P, t, 1039, "Invalid 'exit' statement"); s->flag = 3; }
        else if (accept(P, "sub")) { if (!P->pr || P->pr->kind != P_SUB) return perr_at(P, t, 1039, "Invalid 'exit' statement"); s->flag = 3; }
        else if (accept(P, "property")) { if (!P->pr || P->pr->kind < P_GET) return perr_at(P, t, 1039, "Invalid 'exit' statement"); s->flag = 3; }
        else return perr(P, 1039, "Invalid 'exit' statement");
        return end_of_stmt(P) ? s : 0;
    }
    if (!strcmp(k, "on")) {
        adv(P);
        if (!accept(P, "error")) return perr(P, 1024, "Expected statement");
        stmt *s = mks(P, S_ONERR, t);
        if (accept(P, "resume")) { if (!accept(P, "next")) return perr(P, 1024, "Expected statement"); s->flag = 1; }
        else if (accept(P, "goto")) {
            if (cur(P)->t != T_NUM || cur(P)->num != 0) return perr(P, 1024, "Expected statement");
            adv(P);
        } else return perr(P, 1024, "Expected statement");
        return end_of_stmt(P) ? s : 0;
    }
    if (!strcmp(k, "option")) {
        adv(P);
        if (!accept(P, "explicit")) return perr(P, 1024, "Expected statement");
        u->explicit_ = 1; P->explicit_ = 1;
        return end_of_stmt(P) ? mks(P, S_NOP, t) : 0;
    }
    if (!strcmp(k, "erase")) {
        adv(P);
        stmt *s = mks(P, S_ERASE, t);
        for (;;) {
            tok *v = cur(P);
            if (v->t != T_ID || reserved_word(v->id)) return perr(P, 1010, "Expected identifier");
            node *n = mk(P, E_ID, v); n->name = v->id; n->text = v->text; adv(P);
            pushx(P, s, n);
            if (!acceptop(P, ",")) break;
        }
        return end_of_stmt(P) ? s : 0;
    }
    if (!strcmp(k, "randomize")) {
        adv(P);
        stmt *s = mks(P, S_RANDOMIZE, t);
        if (!eos(P)) { s->a = p_expr(P); if (!s->a) return 0; }
        return end_of_stmt(P) ? s : 0;
    }
    if ((!strcmp(k, "execute") || !strcmp(k, "executeglobal")) && !is_op(peekt(P, 1), "=") && !is_op(peekt(P, 1), "(")) {
        adv(P);
        stmt *s = mks(P, S_EXECUTE, t);
        s->flag = k[7] == 'g';
        s->a = p_expr(P);
        if (!s->a) return 0;
        return end_of_stmt(P) ? s : 0;
    }
    if (!strcmp(k, "call")) { adv(P); return p_exprstmt(P, 0, 1); }
    if (!strcmp(k, "set")) { adv(P); return p_exprstmt(P, 1, 0); }
    if (!strcmp(k, "let")) { adv(P); return p_exprstmt(P, 0, 0); }
    if (!strcmp(k, "stop")) { adv(P); return end_of_stmt(P) ? mks(P, S_NOP, t) : 0; }
    if (!strcmp(k, "me")) return p_exprstmt(P, 0, 0);
    if (reserved_word(k)) {
        if (!strcmp(k, "loop")) return perr(P, 1038, "'loop' without 'do'");
        if (!strcmp(k, "next")) return perr(P, 1055, "Unexpected 'Next'");
        return perr(P, 1024, "Expected statement");
    }
    return p_exprstmt(P, 0, 0);
}

static int p_block(parser *P, block *b, unit *u, int (*stop)(parser *))
{
    for (;;) {
        skip_nl(P);
        if (cur(P)->t == T_EOF) {
            if (stop == st_none) return 1;
            perr(P, stop == st_next ? 1020 : stop == st_loop ? 1019 : stop == st_wend ? 1018 : 1014,
                 stop == st_next ? "Expected 'Next'" : stop == st_loop ? "Expected 'Loop'" : stop == st_wend ? "Expected 'Wend'" : "Expected 'End'");
            return 0;
        }
        if (stop(P)) return 1;
        if (stop == st_none && at(P, "end")) { perr(P, 1024, "Expected statement"); return 0; }
        stmt *s = p_stmt(P, u);
        if (!s) return 0;
        if (s->k != S_NOP || s->flag) bpush(P, b, s);
    }
}

/* ---------------------------------------------------------------- modules, the engine */
typedef struct seng seng;
struct smod {
    const char *name; char *text;       /* interned; as given */
    seng *eng;
    vtab vars;
    proc **procs; int nprocs, capp;
    scls **classes; int nclasses, capc;
    arena *code;                        /* its parsed code */
    int explicit_;
    vbobj obj, codeobj, procsobj;       /* Module, its CodeObject, its Procedures (counted, made when asked) */
};
typedef struct sobjent { const char *name; char *text; vbobj o; int members; } sobjent;
struct seng {
    vbobjh h;                           /* the ScriptControl object */
    char *language; int lang_ok;
    int allowui, safe, state; vb_i32 timeout; vb_i32 sitehwnd;
    smod **mods; int nmods;
    sobjent *objs; int nobjs;
    vbobj errobj, modsobj;
    /* the Error object */
    vb_i32 enum_; char *esrc, *edesc, *ehelp, *etext; vb_i32 ehctx, eline, ecol;
    /* while it runs */
    int depth; double t0; long steps; int aborted, timed_out;
    int curline, curcol; int poskept;   /* where the statement that failed is */
    int inhost;                         /* in a call of an object of the program (its error keeps its Source) */
    vb_i32 hnum; char *hsrc, *hdesc;    /* the program's Err while the script runs */
    int isjs; void *js;                 /* Language = JScript: its engine (jscript.inc) */
};

/* a frame of a call */
typedef struct frame {
    seng *eng; smod *mod; proc *pr;
    vtab locals;
    vbobj me;                           /* in a method of a script class: the object */
    vbvar *withs; int nwith, capwith;
    int resume_next;
    int explicit_;                      /* Option Explicit in its code */
} frame;

/* the object of a script class */
typedef struct sinst { vbobjh h; scls *c; vbvar *fields; int nfields; int alive; } sinst;

static vbvar run_proc(frame *caller, proc *pr, vbobj me, vb_i32 argc, vbvar *argv, vbvar **refs, int kind);
static vbvar eval(frame *f, node *n);

/* ---- errors */
static char *dupz(const char *s) { return strdup(s ? s : ""); }
static void eng_clear_error(seng *e)
{
    e->enum_ = 0; free(e->esrc); free(e->edesc); free(e->ehelp); free(e->etext);
    e->esrc = dupz(""); e->edesc = dupz(""); e->ehelp = dupz(""); e->etext = dupz("");
    e->ehctx = 0; e->eline = 0; e->ecol = 0;
}
/* a runtime error of the script engine: VB's number, the text of VBScript, ": 'name'" */
static void rt_raise(vb_i32 n, const char *name)
{
    vb_i32 m = vb_mark();
    vbs t = vb_error_str(n);
    char buf[1024];
    const char *d = vb_stoutf8(t);
    if (n == 500) d = "Variable is undefined";
    else if (n == 501) d = "Illegal assignment";
    else if (n == 506) d = "Class not defined";
    if (name) snprintf(buf, sizeof buf, "%s: '%s'", d, name);
    else snprintf(buf, sizeof buf, "%s", d);
    vb_raise_full(n, vb_sfromutf8(SRC_RT), vb_sfromutf8(buf));
    vb_release(m);
}
static void sc_raise(vb_i32 n, const char *desc)
{
    vb_i32 m = vb_mark();
    vb_raise_full(n, vb_sfromutf8(SRC_SC), vb_sfromutf8(desc));
    vb_release(m);
}

/* an error the Script Control gives the program: the HelpFile / HelpContext VB6 has for it (msscript.ocx gives its
   errors in an EXCEPINFO with a text: the context 1000000 + n, the help file MSSCRIPT.HLP for its own, none for those
   of the scripts; oracle VB-TESTS/DEV-COM438 c_hrerr, comerr.inc); an error with VB's own text keeps VB's context */
void vb_err_pending_parts(vb_i32 *num, vbs *src, vbs *desc);   /* core.c */
static void sc_help(void)
{
    vb_i32 m = vb_mark(), n;
    vbs src, desc;
    vb_err_pending_parts(&n, &src, &desc);
    const char *u = vb_stoutf8(src);
    int own = !strcmp(u, SRC_SC);
    if (own || !strcmp(u, SRC_RT) || !strcmp(u, SRC_CE) || !strcmp(u, "Microsoft JScript runtime error") ||
        !strcmp(u, "Microsoft JScript compilation error"))
        vb_err_pending_help(vb_sfromutf8(own ? "MSSCRIPT.HLP" : ""), own, n < 0 ? 1000440 : 1000000 + n);
    vb_release(m);
}
/* the members of the objects of the Script Control, an error that leaves them with sc_help */
#define SC_HELPED(fn) static vbvar fn##_h(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found) \
    { int had = vb_errpend; vbvar r = fn(o, name, kind, argc, argv, found); if (!had && vb_errpend) sc_help(); return r; }

/* ---- the program's objects the script sees: by AddObject */
static sobjent *eng_obj(seng *e, const char *name)
{
    for (int i = 0; i < e->nobjs; i++) if (e->objs[i].name == name) return &e->objs[i];
    return 0;
}
static smod *eng_mod(seng *e, const char *name)
{
    for (int i = 0; i < e->nmods; i++) if (e->mods[i]->name == name) return e->mods[i];
    return 0;
}
static smod *global_mod(seng *e) { return e->nmods ? e->mods[0] : 0; }

static proc *mod_proc(smod *m, const char *name)
{
    for (int i = 0; m && i < m->nprocs; i++) if (m->procs[i]->name == name) return m->procs[i];
    return 0;
}
static scls *mod_class(smod *m, const char *name)
{
    for (int i = 0; m && i < m->nclasses; i++) if (m->classes[i]->name == name) return m->classes[i];
    return 0;
}
/* a procedure a module sees: its own, then those of the Global module (its Public ones) */
static proc *find_proc(frame *f, const char *name)
{
    proc *p = mod_proc(f->mod, name);
    if (p) return p;
    smod *g = global_mod(f->eng);
    if (g && g != f->mod) { p = mod_proc(g, name); if (p && p->pub) return p; }
    return 0;
}
static scls *find_class(frame *f, const char *name)
{
    scls *c = mod_class(f->mod, name);
    if (c) return c;
    smod *g = global_mod(f->eng);
    return g && g != f->mod ? mod_class(g, name) : 0;
}

static void mod_free(smod *m)
{
    vt_clear(&m->vars);
    for (int i = 0; i < m->nclasses; i++) {
        scls *c = m->classes[i];
        if (c->vcls) { c->vcls->name = 0; /* (objects of it may live on: they keep it) */ }
    }
    free(m->procs); free(m->classes);
    if (m->obj) { m->obj->ext = 0; vb_orelease(m->obj); }
    if (m->codeobj) { m->codeobj->ext = 0; vb_orelease(m->codeobj); }
    if (m->procsobj) { m->procsobj->ext = 0; vb_orelease(m->procsobj); }
    /* the code stays: an object of one of its classes may still be alive (the program keeps it) */
    free(m->text);
    free(m);
}
static smod *mod_new(seng *e, const char *text)
{
    smod *m = (smod *)calloc(1, sizeof(smod));
    m->eng = e; m->text = dupz(text); m->name = iname(text);
    e->mods = (smod **)realloc(e->mods, sizeof(smod *) * (size_t)(e->nmods + 1));
    e->mods[e->nmods++] = m;
    return m;
}

/* ---------------------------------------------------------------- variables */
static vbvar *class_field(frame *f, const char *name)
{
    if (!f->me) return 0;
    sinst *o = (sinst *)f->me;
    for (int i = 0; i < o->c->nfields && i < o->nfields; i++) if (o->c->fields[i] == name) return &o->fields[i];
    return 0;
}
/* the variable of a name, 0: none (create: a new one where the statement runs, as VBScript without Option Explicit) */
static vbvar *var_ref(frame *f, const char *name, int create, int *isconst)
{
    svar *x;
    if (isconst) *isconst = 0;
    if (f->pr && (x = vt_find(&f->locals, name))) { if (isconst) *isconst = x->isconst; return &x->v; }
    vbvar *cf = class_field(f, name);
    if (cf) return cf;
    if ((x = vt_find(&f->mod->vars, name))) { if (isconst) *isconst = x->isconst; return &x->v; }
    smod *g = global_mod(f->eng);
    if (g && g != f->mod && (x = vt_find(&g->vars, name)) && x->pub) { if (isconst) *isconst = x->isconst; return &x->v; }
    if (!create) return 0;
    x = vt_add(f->pr ? &f->locals : &f->mod->vars, name);
    x->pub = 1;
    return &x->v;
}

/* ---------------------------------------------------------------- the built-in functions and constants */
typedef vbvar (*bfn)(frame *f, int argc, vbvar *argv);
typedef struct builtin { const char *name; int min, max; bfn fn; } builtin;
static const builtin *find_builtin(const char *name);
static int const_value(const char *name, vbvar *out);

/* ---------------------------------------------------------------- calls of the program's objects */
static vbvar host_call(frame *f, vbvar target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv)
{
    seng *e = f->eng;
    if (vb_errpend) return vb_v_empty();
    if (target.vt == VT_DISPATCH && !target.u.o) { rt_raise(91, 0); return vb_v_empty(); }
    if (target.vt != VT_DISPATCH && !(target.vt & VT_ARRAY)) { rt_raise(424, 0); return vb_v_empty(); }
    e->inhost++;
    vbvar r = vb_late(target, name, kind, argc, argv);
    e->inhost--;
    if (vb_errpend && !e->poskept && target.vt == VT_DISPATCH && target.u.o && target.u.o->cls->name &&
        vb_v2obj(target) != vb_err_obj()) e->poskept = 2;     /* (2: the error is the object's own: its Source stays) */
    return r;
}

/* the arguments of a call: values, and the variables a ByRef parameter may change */
typedef struct args { vbvar *v; vbvar **ref; int n; } args;
static int eval_args(frame *f, node *call, args *a)
{
    a->n = call ? call->nargs : 0;
    a->v = (vbvar *)calloc((size_t)(a->n ? a->n : 1), sizeof(vbvar));
    a->ref = (vbvar **)calloc((size_t)(a->n ? a->n : 1), sizeof(vbvar *));
    for (int i = 0; i < a->n; i++) {
        node *x = call->args[i];
        if (!x) { a->v[i] = vb_v_missing(); continue; }
        if (x->k == E_ID) {                     /* a variable: by reference */
            int isc;
            vbvar *r = var_ref(f, x->name, 0, &isc);
            if (r && !isc) { a->ref[i] = r; a->v[i] = vb_vtmp(*r); continue; }
        }
        a->v[i] = eval(f, x);
        if (vb_errpend) return 0;
    }
    return 1;
}
static void args_back(args *a)                  /* what the callee left in ByRef arguments */
{
    for (int i = 0; i < a->n; i++) if (a->ref[i]) vb_vset(a->ref[i], a->v[i]);
}
static void args_free(args *a) { free(a->v); free(a->ref); a->v = 0; a->ref = 0; }

/* ---------------------------------------------------------------- script classes */
static vbvar cls_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
static void cls_clear(vbobj o)
{
    sinst *s = (sinst *)o;
    if (s->fields) { for (int i = 0; i < s->nfields; i++) vb_vfree(&s->fields[i]); free(s->fields); s->fields = 0; }
}
static void cls_term(vbobj o)
{
    sinst *s = (sinst *)o;
    if (!s->alive || !s->c) return;
    s->alive = 0;
    for (int i = 0; i < s->c->nprocs; i++)
        if (s->c->procs[i]->name == iname("class_terminate")) {
            void *st = vb_err_stash();
            frame f; memset(&f, 0, sizeof f);
            f.eng = s->c->mod->eng; f.mod = s->c->mod;
            vb_i32 m = vb_mark();
            run_proc(&f, s->c->procs[i], o, 0, 0, 0, VBM_METHOD);
            if (vb_errpend) vb_err_clear_pending();
            vb_release(m);
            vb_err_unstash(st);
        }
}
static vb_class *cls_vclass(scls *c)
{
    if (c->vcls) return c->vcls;
    vb_class *k = (vb_class *)calloc(1, sizeof(vb_class));
    k->name = c->text;
    k->size = (vb_i32)sizeof(sinst);
    k->clear = cls_clear;
    k->term = cls_term;
    k->fallback = cls_member;
    for (int i = 0; i < c->nprocs; i++) if (c->procs[i]->isdefault) { k->defmember = c->procs[i]->name; break; }
    c->vcls = k;
    return k;
}
static vbobj cls_new(frame *f, scls *c)
{
    vbobj o = vb_onew(cls_vclass(c));
    sinst *s = (sinst *)o;
    s->c = c;
    s->nfields = c->nfields;
    s->fields = (vbvar *)calloc((size_t)(c->nfields ? c->nfields : 1), sizeof(vbvar));
    for (int i = 0; i < c->nfields; i++) {
        s->fields[i] = vb_v_empty();
        node *d = c->fdims[i];
        if (d) {                                /* Public a(3) of a class */
            vbarr a; memset(&a, 0, sizeof a);
            if (!d->nargs) vb_aempty(&a, (vb_i32)sizeof(vbvar), VBA_VAR);
            else {
                vb_i32 ub = vb_v2l(eval(f, d->args[0]));
                vb_adim(&a, (vb_i32)sizeof(vbvar), VBA_VAR, 0, 1, 0, ub);
            }
            vb_vset(&s->fields[i], vb_v_arr(&a, VT_VARIANT));
            vb_afree(&a);
        }
    }
    s->alive = 1;
    for (int i = 0; i < c->nprocs; i++)
        if (c->procs[i]->name == iname("class_initialize")) {
            vb_oaddref(o);
            run_proc(f, c->procs[i], o, 0, 0, 0, VBM_METHOD);
            vb_otmp(o);
        }
    return o;
}
static proc *cls_proc(scls *c, const char *name, int kind, int any)
{
    proc *best = 0;
    for (int i = 0; i < c->nprocs; i++) {
        proc *p = c->procs[i];
        if (p->name != name) continue;
        if (kind == VBM_LET && p->kind == P_LET) return p;
        if (kind == VBM_SET && p->kind == P_SET) return p;
        if ((kind == VBM_GET || kind == VBM_METHOD) && (p->kind == P_GET || p->kind == P_FUNC || p->kind == P_SUB)) return p;
        if (any) best = p;
    }
    return best;
}
/* a member of an object of a script class, from outside (the program, another object) or inside (Me.X) */
static vbvar cls_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    sinst *s = (sinst *)vb_oid(o);
    *found = 1;
    if (!s->c) { vb_raise(91); return vb_v_empty(); }
    scls *c = s->c;
    const char *nm = iname(name);
    if (!*name) {                               /* the default member */
        for (int i = 0; i < c->nprocs; i++) if (c->procs[i]->isdefault) { nm = c->procs[i]->name; break; }
        if (!*name && nm == iname(name)) { rt_raise(438, 0); return vb_v_empty(); }
    }
    for (int i = 0; i < c->nfields; i++) if (c->fields[i] == nm && c->fpub[i]) {
        if (kind == VBM_LET || kind == VBM_SET) {
            if (argc == 1) { vb_vset(&s->fields[i], argv[0]); return vb_v_empty(); }
            vb_v_setindex(&s->fields[i], argv[argc - 1], argc - 1, argv, kind == VBM_SET);
            return vb_v_empty();
        }
        if (argc) return vb_v_index(s->fields[i], argc, argv);
        return vb_vtmp(s->fields[i]);
    }
    proc *p = cls_proc(c, nm, kind, 0);
    if (!p || !p->pub) { if (!p && cls_proc(c, nm, kind, 1)) { rt_raise(450, 0); return vb_v_empty(); } rt_raise(438, 0); return vb_v_empty(); }
    frame f; memset(&f, 0, sizeof f);
    f.eng = c->mod->eng; f.mod = c->mod;
    return run_proc(&f, p, vb_oid(o), argc, argv, 0, kind);
}

/* ---------------------------------------------------------------- statements */
enum { X_OK = 0, X_EXITDO, X_EXITFOR, X_EXITPROC, X_ERR, X_ABORT };
static int exec_block(frame *f, block *b);

/* a call of a procedure of the script: its frame, the arguments (ByRef: refs, the caller's variables; or argv given
 * back when refs is 0), the value of a Function / Property Get */
static vbvar run_proc(frame *caller, proc *pr, vbobj me, vb_i32 argc, vbvar *argv, vbvar **refs, int kind)
{
    seng *e = caller->eng;
    (void)kind;
    if (vb_errpend) return vb_v_empty();
    if (argc != pr->nparams) { rt_raise(450, pr->text); return vb_v_empty(); }
    if (e->depth > 400) { rt_raise(28, 0); return vb_v_empty(); }
    frame f; memset(&f, 0, sizeof f);
    f.eng = e; f.mod = pr->mod; f.pr = pr; f.me = me; f.explicit_ = pr->explicit_;
    if (me) vb_oaddref(me);
    for (int i = 0; i < pr->nparams; i++) {
        svar *x = vt_add(&f.locals, pr->params[i]);
        vbvar a = argv[i];
        if (a.vt == VT_ERROR && vb_ismissing(a)) a = vb_v_empty();
        vb_vset(&x->v, a);
    }
    svar *rv = 0;
    if (pr->kind == P_FUNC || pr->kind == P_GET) { rv = vt_add(&f.locals, pr->name); rv->v = vb_v_empty(); }
    e->depth++;
    int saveline = e->curline, savecol = e->curcol;
    int r = exec_block(&f, &pr->body);
    e->depth--;
    vbvar ret = vb_v_empty();
    if (r != X_ERR && r != X_ABORT && !vb_errpend) {
        e->curline = saveline; e->curcol = savecol;
        for (int i = 0; i < pr->nparams; i++) {
            if (pr->byval[i]) continue;
            svar *x = vt_find(&f.locals, pr->params[i]);
            if (!x) continue;
            if (refs && refs[i]) vb_vset(refs[i], x->v);
            else if (!refs && argv) argv[i] = vb_vtmp(x->v);
        }
        rv = rv ? vt_find(&f.locals, pr->name) : 0;
        if (rv) ret = vb_vtmp(rv->v);
    }
    for (int i = 0; i < f.nwith; i++) vb_vfree(&f.withs[i]);
    free(f.withs);
    void *st = vb_errpend ? vb_err_stash() : 0;      /* (the locals go: an object's Class_Terminate may run) */
    vt_clear(&f.locals);
    if (me) vb_orelease(me);
    if (st) vb_err_unstash(st);
    return ret;
}

static vbvar *with_top(frame *f)
{
    if (!f->nwith) { rt_raise(424, 0); return 0; }
    return &f->withs[f->nwith - 1];
}

/* the value of a name alone (no arguments) */
static vbvar eval_name(frame *f, node *n, int asmember)
{
    seng *e = f->eng;
    vbvar *v = var_ref(f, n->name, 0, 0);
    if (v) return vb_vtmp(*v);
    if (n->name == iname("err")) return vb_vtmp(vb_v_obj(vb_err_obj()));
    proc *p = f->me ? cls_proc(((sinst *)f->me)->c, n->name, VBM_GET, 1) : 0;
    if (p) return run_proc(f, p, f->me, 0, 0, 0, VBM_GET);
    p = find_proc(f, n->name);
    if (p) return run_proc(f, p, 0, 0, 0, 0, VBM_GET);
    sobjent *o = eng_obj(e, n->name);
    if (o) return vb_vtmp(vb_v_obj(o->o));
    vbvar cv;
    if (const_value(n->name, &cv)) return cv;
    const builtin *b = find_builtin(n->name);
    if (b) {
        if (b->min > 0) { rt_raise(450, n->text); return vb_v_empty(); }
        return b->fn(f, 0, 0);
    }
    for (int i = 0; i < e->nobjs; i++) if (e->objs[i].members) {     /* AddObject ..., True: its members */
        void *st = vb_err_stash();
        e->inhost++;
        vbvar r = vb_late_o(e->objs[i].o, n->name, VBM_GET, 0, 0);
        e->inhost--;
        if (!vb_errpend) { vb_err_unstash(st); return r; }
        if (vb_err_number_pending() != 438) { vb_err_unstash(st); if (!e->poskept) e->poskept = 2; return r; }
        vb_err_clear_pending();
        vb_err_unstash(st);
    }
    if (f->explicit_) { rt_raise(500, n->text); return vb_v_empty(); }
    (void)asmember;
    return vb_v_empty();
}

/* the object of an expression (for its members) */
static vbvar eval_target(frame *f, node *n)
{
    if (n->k == E_ID) {
        vbvar *v = var_ref(f, n->name, 0, 0);
        if (v) return vb_vtmp(*v);
        if (n->name == iname("err")) return vb_vtmp(vb_v_obj(vb_err_obj()));
        sobjent *o = eng_obj(f->eng, n->name);
        if (o) return vb_vtmp(vb_v_obj(o->o));
        proc *p = (f->me ? cls_proc(((sinst *)f->me)->c, n->name, VBM_GET, 1) : 0);
        if (p || find_proc(f, n->name) || find_builtin(n->name)) return eval_name(f, n, 1);
        for (int i = 0; i < f->eng->nobjs; i++) if (f->eng->objs[i].members) return eval_name(f, n, 1);
        if (f->explicit_) { rt_raise(500, n->text); return vb_v_empty(); }
        rt_raise(424, n->text);
        return vb_v_empty();
    }
    return eval(f, n);
}

/* Err.Raise of the script: its Source when none is given is VBScript's */
static vbvar err_member(frame *f, const char *name, vb_i32 kind, int argc, vbvar *argv)
{
    if (!strcmp(name, "raise")) {
        if (argc < 1) { rt_raise(450, "Raise"); return vb_v_empty(); }
        vb_i32 n = vb_v2l(argv[0]);
        if (vb_errpend) return vb_v_empty();
        vb_i32 m = vb_mark();
        vbs src = argc > 1 && !vb_ismissing(argv[1]) ? vb_v2s(argv[1]) : vb_sfromutf8(SRC_RT);
        vbs desc = argc > 2 && !vb_ismissing(argv[2]) ? vb_v2s(argv[2]) : vb_error_str(n);
        vb_raise_full_keep(n, src, desc);
        vb_release(m);
        if (!f->eng->poskept) f->eng->poskept = 2;
        return vb_v_empty();
    }
    return vb_late_o(vb_err_obj(), name, kind, argc, argv);
}

/* name(args): an array, a procedure, a function, the default member of an object */
static vbvar eval_call(frame *f, node *n, int kind)
{
    seng *e = f->eng;
    node *t = n->a;
    if (t->k == E_ID) {
        const char *name = t->name;
        vbvar *v = var_ref(f, name, 0, 0);
        if (v && f->pr && name == f->pr->name && n->parens && !f->me) v = 0;   /* Fact(n - 1) in Fact: the call */
        if (v && f->pr && name == f->pr->name && n->parens && f->me && f->pr->cls) v = 0;
        if (v) {
            if (v->vt & VT_ARRAY) {
                args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
                vbvar r = vb_v_index(*v, a.n, a.v);
                args_free(&a);
                return r;
            }
            if (v->vt == VT_DISPATCH) {
                vbvar obj = vb_vtmp(*v);
                args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
                vbvar r = a.n ? host_call(f, obj, "", VBM_GET, a.n, a.v) : obj;
                args_back(&a); args_free(&a);
                return r;
            }
            if (!n->nargs) return vb_vtmp(*v);
            rt_raise(13, t->text);
            return vb_v_empty();
        }
        proc *p = f->me ? cls_proc(((sinst *)f->me)->c, name, kind == VBM_METHOD ? VBM_METHOD : VBM_GET, 1) : 0;
        if (!p) p = find_proc(f, name);
        if (p) {
            args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
            vbvar r = run_proc(f, p, p->cls ? f->me : 0, a.n, a.v, a.ref, kind);
            args_free(&a);
            return r;
        }
        if (name == iname("err")) {
            args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
            vbvar r = vb_late_o(vb_err_obj(), "", VBM_GET, a.n, a.v);
            args_free(&a);
            return r;
        }
        sobjent *o = eng_obj(e, name);
        if (o) {
            args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
            vbvar r = host_call(f, vb_v_obj(o->o), "", VBM_GET, a.n, a.v);
            args_back(&a); args_free(&a);
            return r;
        }
        const builtin *b = find_builtin(name);
        if (b) {
            args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
            if (a.n < b->min || a.n > b->max) { args_free(&a); rt_raise(450, t->text); return vb_v_empty(); }
            for (int i = 0; i < a.n; i++) if (vb_ismissing(a.v[i]) && i < b->min) { args_free(&a); rt_raise(450, t->text); return vb_v_empty(); }
            vbvar r = b->fn(f, a.n, a.v);
            args_free(&a);
            return r;
        }
        for (int i = 0; i < e->nobjs; i++) if (e->objs[i].members) {
            args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
            void *st = vb_err_stash();
            e->inhost++;
            vbvar r = vb_late_o(e->objs[i].o, name, kind, a.n, a.v);
            e->inhost--;
            if (vb_errpend && vb_err_number_pending() == 438) { vb_err_clear_pending(); vb_err_unstash(st); args_free(&a); continue; }
            vb_err_unstash(st);
            if (vb_errpend && !e->poskept) e->poskept = 2;
            args_back(&a); args_free(&a);
            return r;
        }
        if (f->explicit_ && !n->parens) { rt_raise(500, t->text); return vb_v_empty(); }
        rt_raise(13, t->text);
        return vb_v_empty();
    }
    if (t->k == E_MEMBER || t->k == E_WMEMBER) {       /* obj.Member(args) */
        vbvar obj;
        if (t->k == E_WMEMBER) { vbvar *w = with_top(f); if (!w) return vb_v_empty(); obj = vb_vtmp(*w); }
        else { obj = eval_target(f, t->a); if (vb_errpend) return vb_v_empty(); }
        args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
        vbvar r;
        if (obj.vt == VT_DISPATCH && obj.u.o == vb_err_obj()) r = err_member(f, t->name, kind, a.n, a.v);
        else r = host_call(f, obj, t->name, kind, a.n, a.v);
        args_back(&a); args_free(&a);
        return r;
    }
    /* (expr)(args), x.y(1)(2): the value, then indexed or its default member */
    vbvar v = eval(f, t);
    if (vb_errpend) return vb_v_empty();
    args a; if (!eval_args(f, n, &a)) { args_free(&a); return vb_v_empty(); }
    vbvar r;
    if (v.vt & VT_ARRAY) r = vb_v_index(v, a.n, a.v);
    else if (v.vt == VT_DISPATCH) r = a.n ? host_call(f, v, "", VBM_GET, a.n, a.v) : v;
    else { rt_raise(13, 0); r = vb_v_empty(); }
    args_free(&a);
    return r;
}

static vbvar eval(frame *f, node *n)
{
    if (vb_errpend) return vb_v_empty();
    switch (n->k) {
    case E_LIT: return n->lit.vt == VT_BSTR ? vb_v_s(n->lit.u.s) : n->lit;
    case E_ID: return eval_name(f, n, 0);
    case E_PAREN: return eval(f, n->a);
    case E_ME: return vb_vtmp(vb_v_obj(f->me));
    case E_NEW: {
        scls *c = find_class(f, n->name);
        if (!c) { rt_raise(506, n->text); return vb_v_empty(); }
        vbobj o = cls_new(f, c);
        return vb_v_obj(o);
    }
    case E_MEMBER: case E_WMEMBER: {
        vbvar obj;
        if (n->k == E_WMEMBER) { vbvar *w = with_top(f); if (!w) return vb_v_empty(); obj = vb_vtmp(*w); }
        else { obj = eval_target(f, n->a); if (vb_errpend) return vb_v_empty(); }
        if (obj.vt == VT_DISPATCH && obj.u.o == vb_err_obj()) return err_member(f, n->name, VBM_GET, 0, 0);
        return host_call(f, obj, n->name, VBM_GET, 0, 0);
    }
    case E_CALL: return eval_call(f, n, VBM_GET);
    case E_UN: {
        vbvar a = eval(f, n->a);
        if (vb_errpend) return vb_v_empty();
        a = vb_v_letval(a);
        return n->op == O_NEG ? vb_v_neg(a) : vb_v_not(a);
    }
    case E_BIN: {
        vbvar a = eval(f, n->a);
        if (vb_errpend) return vb_v_empty();
        vbvar b = eval(f, n->b);
        if (vb_errpend) return vb_v_empty();
        if (n->op == O_IS) {
            if (a.vt != VT_DISPATCH || b.vt != VT_DISPATCH) { rt_raise(424, 0); return vb_v_empty(); }
            return vb_v_bool(vb_ois(a.u.o, b.u.o) ? -1 : 0);
        }
        a = vb_v_letval(a); if (vb_errpend) return vb_v_empty();
        b = vb_v_letval(b); if (vb_errpend) return vb_v_empty();
        switch (n->op) {
        case O_POW: return vb_v_pow(a, b);
        case O_MUL: return vb_v_mul(a, b);
        case O_DIV: return vb_v_div(a, b);
        case O_IDIV: return vb_v_idiv(a, b);
        case O_MOD: return vb_v_mod(a, b);
        case O_ADD: return vb_v_add(a, b);
        case O_SUB: return vb_v_sub(a, b);
        case O_CAT: return vb_v_cat(a, b);
        case O_EQ: return vb_v_cmp(a, b, 0, 0);
        case O_NE: return vb_v_cmp(a, b, 1, 0);
        case O_LT: return vb_v_cmp(a, b, 2, 0);
        case O_GT: return vb_v_cmp(a, b, 3, 0);
        case O_LE: return vb_v_cmp(a, b, 4, 0);
        case O_GE: return vb_v_cmp(a, b, 5, 0);
        case O_AND: return vb_v_and(a, b);
        case O_OR: return vb_v_or(a, b);
        case O_XOR: return vb_v_xor(a, b);
        case O_EQV: return vb_v_eqv(a, b);
        case O_IMP: return vb_v_imp(a, b);
        }
        return vb_v_empty();
    }
    }
    return vb_v_empty();
}

/* lhs = v / Set lhs = v */
static void assign(frame *f, node *lhs, vbvar v, int isset)
{
    seng *e = f->eng;
    int kind = isset ? VBM_SET : VBM_LET;
    if (isset && v.vt != VT_DISPATCH) { rt_raise(424, 0); return; }
    if (!isset) { v = vb_v_letval(v); if (vb_errpend) return; }
    if (lhs->k == E_ID) {
        int isc;
        vbvar *r = var_ref(f, lhs->name, 0, &isc);
        if (r && isc) { rt_raise(501, 0); return; }
        if (!r) {
            proc *p = f->me ? cls_proc(((sinst *)f->me)->c, lhs->name, kind, 0) : 0;
            if (p && (p->kind == P_LET || p->kind == P_SET)) { run_proc(f, p, f->me, 1, &v, 0, kind); return; }
            sobjent *o = eng_obj(e, lhs->name);
            if (o || find_proc(f, lhs->name)) { rt_raise(501, 0); return; }
            for (int i = 0; i < e->nobjs; i++) if (e->objs[i].members) {     /* a property of an object added with its members */
                void *st = vb_err_stash();
                e->inhost++;
                vb_late_o(e->objs[i].o, lhs->name, kind, 1, &v);
                e->inhost--;
                if (vb_errpend && vb_err_number_pending() == 438) { vb_err_clear_pending(); vb_err_unstash(st); continue; }
                vb_err_unstash(st);
                if (vb_errpend && !e->poskept) e->poskept = 2;
                return;
            }
            if (f->explicit_) { rt_raise(500, lhs->text); return; }
            r = var_ref(f, lhs->name, 1, 0);
        }
        vb_vset(r, v);
        return;
    }
    if (lhs->k == E_MEMBER || lhs->k == E_WMEMBER) {
        vbvar obj;
        if (lhs->k == E_WMEMBER) { vbvar *w = with_top(f); if (!w) return; obj = vb_vtmp(*w); }
        else { obj = eval_target(f, lhs->a); if (vb_errpend) return; }
        host_call(f, obj, lhs->name, kind, 1, &v);
        return;
    }
    if (lhs->k == E_CALL) {
        node *t = lhs->a;
        args a; if (!eval_args(f, lhs, &a)) { args_free(&a); return; }
        vbvar *all = (vbvar *)calloc((size_t)a.n + 1, sizeof(vbvar));
        memcpy(all, a.v, sizeof(vbvar) * (size_t)a.n);
        all[a.n] = v;
        if (t->k == E_ID) {
            vbvar *r = var_ref(f, t->name, 0, 0);
            if (r && (r->vt & VT_ARRAY)) vb_v_setindex(r, v, a.n, a.v, isset);
            else if (r && r->vt == VT_DISPATCH) host_call(f, *r, "", kind, a.n + 1, all);
            else if (r) rt_raise(13, t->text);
            else {
                proc *p = f->me ? cls_proc(((sinst *)f->me)->c, t->name, kind, 0) : 0;
                if (p && (p->kind == P_LET || p->kind == P_SET)) run_proc(f, p, f->me, a.n + 1, all, 0, kind);
                else {
                    sobjent *o = eng_obj(e, t->name);
                    if (o) host_call(f, vb_v_obj(o->o), "", kind, a.n + 1, all);
                    else rt_raise(13, t->text);
                }
            }
        } else if (t->k == E_MEMBER || t->k == E_WMEMBER) {
            vbvar obj;
            if (t->k == E_WMEMBER) { vbvar *w = with_top(f); obj = w ? vb_vtmp(*w) : vb_v_empty(); }
            else obj = eval_target(f, t->a);
            if (!vb_errpend) host_call(f, obj, t->name, kind, a.n + 1, all);
        } else rt_raise(501, 0);
        free(all);
        args_free(&a);
        return;
    }
    if (lhs->k == E_ME) { rt_raise(501, 0); return; }
    rt_raise(501, 0);
}

static void dim_array(vbvar *slot, frame *f, node *d, int redim, int preserve)
{
    vb_i32 ub[8]; int nd = d->nargs > 8 ? 8 : d->nargs;
    for (int i = 0; i < nd; i++) {
        vbvar x = eval(f, d->args[i]);
        if (vb_errpend) return;
        ub[i] = vb_v2l(x);
        if (vb_errpend) return;
    }
    if (redim && preserve && (slot->vt & VT_ARRAY)) {
        vbarr *a = vb_v_arrptr(*slot);
        if (vb_errpend) return;
        switch (nd) {
        case 1: vb_aredim(a, (vb_i32)sizeof(vbvar), VBA_VAR, 1, 1, 0, ub[0]); break;
        case 2: vb_aredim(a, (vb_i32)sizeof(vbvar), VBA_VAR, 1, 2, 0, ub[0], 0, ub[1]); break;
        case 3: vb_aredim(a, (vb_i32)sizeof(vbvar), VBA_VAR, 1, 3, 0, ub[0], 0, ub[1], 0, ub[2]); break;
        default: vb_aredim(a, (vb_i32)sizeof(vbvar), VBA_VAR, 1, 4, 0, ub[0], 0, ub[1], 0, ub[2], 0, ub[3]); break;
        }
        return;
    }
    vbarr a; memset(&a, 0, sizeof a);
    if (!nd) vb_aempty(&a, (vb_i32)sizeof(vbvar), VBA_VAR);
    else switch (nd) {
    case 1: vb_adim(&a, (vb_i32)sizeof(vbvar), VBA_VAR, 0, 1, 0, ub[0]); break;
    case 2: vb_adim(&a, (vb_i32)sizeof(vbvar), VBA_VAR, 0, 2, 0, ub[0], 0, ub[1]); break;
    case 3: vb_adim(&a, (vb_i32)sizeof(vbvar), VBA_VAR, 0, 3, 0, ub[0], 0, ub[1], 0, ub[2]); break;
    default: vb_adim(&a, (vb_i32)sizeof(vbvar), VBA_VAR, 0, 4, 0, ub[0], 0, ub[1], 0, ub[2], 0, ub[3]); break;
    }
    if (vb_errpend) { vb_afree(&a); return; }
    vb_vset(slot, vb_v_arr(&a, VT_VARIANT));
    vb_afree(&a);
}

static int timed_out(seng *e)
{
    if (e->timeout <= 0 || e->aborted) return e->aborted;
    if ((++e->steps & 127) != 0) return 0;
    if (now_ms() - e->t0 <= (double)e->timeout) return 0;
    e->aborted = 1;
    return 1;
}

static int exec_stmt(frame *f, stmt *s);
static int exec_block(frame *f, block *b)
{
    for (int i = 0; i < b->n; i++) {
        int r = exec_stmt(f, b->s[i]);
        if (r) return r;
    }
    return X_OK;
}
static int loop_check(frame *f, stmt *s)        /* the end of a turn of a loop: the timeout is told there */
{
    seng *e = f->eng;
    if (timed_out(e)) { e->curline = s->eline ? s->eline : s->line; e->curcol = s->eline ? s->ecol : s->col; return X_ABORT; }
    return X_OK;
}
static int exec_inner(frame *f, stmt *s);
static int exec_stmt(frame *f, stmt *s)
{
    seng *e = f->eng;
    if (e->aborted) return X_ABORT;
    if (timed_out(e)) { e->curline = s->line; e->curcol = s->col; return X_ABORT; }
    e->curline = s->line; e->curcol = s->col;
    vb_i32 m = vb_mark();
    int r = exec_inner(f, s);
    vb_release(m);
    if (r == X_ABORT || e->aborted) return X_ABORT;
    if (r == X_ERR || vb_errpend) {
        if (!vb_errpend) return X_ERR;
        if (e->poskept != 1) {                  /* the statement where it happened */
            if (e->poskept != 2 && !e->inhost) {       /* an error of VBScript itself: its Source */
                vb_i32 n = vb_err_number_pending();
                const char *t = vb_err_text_pending();
                char *keep = strdup(t ? t : "");
                vb_err_clear_pending();
                vb_i32 mk = vb_mark();
                vb_raise_full_keep(n, vb_sfromutf8(SRC_RT), vb_sfromutf8(keep));
                vb_release(mk);
                free(keep);
            }
            e->poskept = 1;
            e->eline = e->curline; e->ecol = e->curcol;
        }
        if (f->resume_next) { vb_err_take(0); e->poskept = 0; return X_OK; }
        return X_ERR;
    }
    return r;
}

static int exec_inner(frame *f, stmt *s)
{
    seng *e = f->eng;
    switch (s->k) {
    case S_NOP: return X_OK;
    case S_EXPR: {
        node *c = s->a;
        if (c->k == E_CALL && c->a->k == E_ID && !c->nargs) {
            /* Foo alone: a Sub, a Function, or a variable / object (its default member is not called) */
            vbvar *v = var_ref(f, c->a->name, 0, 0);
            if (v && !(f->pr && c->a->name == f->pr->name)) { rt_raise(13, c->a->text); return X_ERR; }
        }
        eval_call(f, c, VBM_METHOD);
        return vb_errpend ? X_ERR : X_OK;
    }
    case S_ASSIGN: {
        vbvar v = eval(f, s->b);
        if (vb_errpend) return X_ERR;
        assign(f, s->a, v, s->flag);
        return vb_errpend ? X_ERR : X_OK;
    }
    case S_DIM: case S_REDIM:
        for (int i = 0; i < s->nxs; i++) {
            node *d = s->xs[i];
            vbvar *slot;
            if (s->k == S_DIM) {
                svar *x = vt_add(f->pr ? &f->locals : &f->mod->vars, d->name);
                x->pub = s->flag != 1;
                slot = &x->v;
                if (!d->parens) continue;
            } else {
                slot = var_ref(f, d->name, 1, 0);
            }
            dim_array(slot, f, d, s->k == S_REDIM, s->flag);
            if (vb_errpend) return X_ERR;
        }
        return X_OK;
    case S_CONST:
        for (int i = 0; i < s->nxs; i++) {
            vbvar v = eval(f, s->xs[i]->a);
            if (vb_errpend) return X_ERR;
            svar *x = vt_add(f->pr ? &f->locals : &f->mod->vars, s->xs[i]->name);
            vb_vset(&x->v, v);
            x->isconst = 1; x->pub = s->flag != 1;
        }
        return X_OK;
    case S_IF:
        for (int i = 0; i < s->nxs; i++) {
            vbvar c = eval(f, s->xs[i]);
            if (vb_errpend) return X_ERR;
            c = vb_v_letval(c);
            int yes = c.vt == VT_NULL ? 0 : vb_v_truth(c);
            if (vb_errpend) return X_ERR;
            if (yes) return exec_block(f, &s->blocks[i]);
        }
        if (s->nblocks > s->nxs) return exec_block(f, &s->blocks[s->nxs]);
        return X_OK;
    case S_SELECT: {
        vbvar v = eval(f, s->a);
        if (vb_errpend) return X_ERR;
        vbvar keep = vb_v_empty();
        vb_vset(&keep, vb_v_letval(v));
        int r = X_OK;
        for (int i = 0; i < s->nblocks; i++) {
            block *b = &s->blocks[i];
            int hit = b->iselse;
            for (int k = 0; !hit && k < b->ncases; k++) {
                vbvar c = eval(f, b->cases[k]);
                if (vb_errpend) { vb_vfree(&keep); return X_ERR; }
                vbvar eq = vb_v_cmp(keep, vb_v_letval(c), 0, 0);
                if (vb_errpend) { vb_vfree(&keep); return X_ERR; }
                hit = eq.vt == VT_BOOL && eq.u.b;
            }
            if (hit) { r = exec_block(f, b); break; }
        }
        vb_vfree(&keep);
        return r;
    }
    case S_FOR: {
        vbvar from = eval(f, s->b); if (vb_errpend) return X_ERR;
        vbvar to = eval(f, s->c); if (vb_errpend) return X_ERR;
        vbvar step = s->d ? eval(f, s->d) : vb_v_i(1); if (vb_errpend) return X_ERR;
        vbvar vto = vb_v_empty(), vstep = vb_v_empty();
        vb_vset(&vto, vb_v_letval(to)); vb_vset(&vstep, vb_v_letval(step));
        assign(f, s->a, from, 0);
        if (vb_errpend) { vb_vfree(&vto); vb_vfree(&vstep); return X_ERR; }
        double st = vb_v2d(vstep);
        int r = X_OK;
        for (;;) {
            vbvar *cv = var_ref(f, s->a->name, 1, 0);
            vbvar cmp = vb_v_cmp(*cv, vto, st >= 0 ? 4 : 5, 0);
            if (vb_errpend) { r = X_ERR; break; }
            if (!(cmp.vt == VT_BOOL && cmp.u.b)) break;
            r = exec_block(f, &s->blocks[0]);
            if (r == X_EXITFOR) { r = X_OK; break; }
            if (r) break;
            if ((r = loop_check(f, s))) break;
            vb_i32 m = vb_mark();
            cv = var_ref(f, s->a->name, 1, 0);
            vbvar nx = vb_v_add(*cv, vstep);
            if (!vb_errpend) vb_vset(cv, nx);
            vb_release(m);
            if (vb_errpend) { r = X_ERR; break; }
        }
        vb_vfree(&vto); vb_vfree(&vstep);
        return r;
    }
    case S_FOREACH: {
        vbvar c = eval(f, s->b);
        if (vb_errpend) return X_ERR;
        vbvar keep = vb_v_empty();
        vb_vset(&keep, c);
        vb_each_begin(&keep);
        if (vb_errpend) { vb_vfree(&keep); return X_ERR; }
        vb_i32 n = vb_each_count(keep);
        int r = X_OK;
        for (vb_i32 i = 0; i < n && !vb_errpend; i++) {
            vb_i32 m = vb_mark();
            vbvar it = vb_each_item(keep, i);
            if (!vb_errpend) {
                vbvar *slot = var_ref(f, s->a->name, 1, 0);
                vb_vset(slot, it);
            }
            vb_release(m);
            if (vb_errpend) { r = X_ERR; break; }
            r = exec_block(f, &s->blocks[0]);
            if (r == X_EXITFOR) { r = X_OK; break; }
            if (r) break;
            if ((r = loop_check(f, s))) break;
            if (!(keep.vt & VT_ARRAY)) { vb_i32 n2 = vb_each_count(keep); if (n2 < n) n = n2; }
        }
        if (vb_errpend && !r) r = X_ERR;
        vb_vfree(&keep);
        return r;
    }
    case S_DO: case S_WHILE: {
        int r = X_OK;
        for (;;) {
            if (s->k == S_WHILE || (s->flag & 1)) {
                vbvar c = eval(f, s->a);
                if (vb_errpend) return X_ERR;
                c = vb_v_letval(c);
                int t = c.vt == VT_NULL ? 0 : vb_v_truth(c);
                if (s->k == S_DO && (s->flag & 4)) t = !t;
                if (!t) break;
            }
            r = exec_block(f, &s->blocks[0]);
            if (r == X_EXITDO && s->k == S_DO) { r = X_OK; break; }
            if (r) break;
            if ((r = loop_check(f, s))) break;
            if (s->k == S_DO && (s->flag & 2)) {
                e->curline = s->eline; e->curcol = s->ecol;
                vb_i32 m = vb_mark();
                vbvar c = eval(f, s->a);
                int t = 0;
                if (!vb_errpend) { c = vb_v_letval(c); t = c.vt == VT_NULL ? 0 : vb_v_truth(c); }
                vb_release(m);
                if (vb_errpend) return X_ERR;
                if (s->flag & 4) t = !t;
                if (!t) break;
            }
        }
        return r;
    }
    case S_EXIT: return s->flag == 1 ? X_EXITDO : s->flag == 2 ? X_EXITFOR : X_EXITPROC;
    case S_ONERR:
        f->resume_next = s->flag;
        if (!s->flag) vb_err_clear();
        return X_OK;
    case S_WITH: {
        vbvar v = eval(f, s->a);
        if (vb_errpend) return X_ERR;
        if (f->nwith == f->capwith) { f->capwith = f->capwith ? f->capwith * 2 : 4; f->withs = (vbvar *)realloc(f->withs, sizeof(vbvar) * (size_t)f->capwith); }
        f->withs[f->nwith] = vb_v_empty();
        vb_vset(&f->withs[f->nwith], v);
        f->nwith++;
        int r = exec_block(f, &s->blocks[0]);
        f->nwith--;
        vb_vfree(&f->withs[f->nwith]);
        return r;
    }
    case S_ERASE:
        for (int i = 0; i < s->nxs; i++) {
            vbvar *r = var_ref(f, s->xs[i]->name, 0, 0);
            if (!r || !(r->vt & VT_ARRAY)) { rt_raise(13, s->xs[i]->text); return X_ERR; }
            vb_v_erase(r);
        }
        return X_OK;
    case S_RANDOMIZE:
        if (s->a) { vbvar v = eval(f, s->a); if (vb_errpend) return X_ERR; vb_randomize(vb_v2d(v), 1); }
        else vb_randomize(0, 0);
        return X_OK;
    case S_EXECUTE: {
        extern int vbs_exec_text(frame *f, const char *code, int global);
        vbvar v = eval(f, s->a);
        if (vb_errpend) return X_ERR;
        char *code = strdup(vb_stoutf8(vb_v2s(v)));
        int r = vbs_exec_text(f, code, s->flag);
        free(code);
        return r;
    }
    }
    return X_OK;
}

/* ---------------------------------------------------------------- the functions of VBScript */
#define A(i) (argv[i])
#define GIVEN(i) (argc > (i) && !vb_ismissing(argv[i]))
static vbvar vstr(vbs s) { return vb_v_s(s); }
static vbvar nullor(vbvar v, int *isnull) { *isnull = v.vt == VT_NULL; return v; }
/* a String argument; Null gives Null back (Left(Null, 1) is Null) */
#define STRARG(i, s) vbs s; { int nl_; nullor(A(i), &nl_); if (nl_) return vb_v_null(); s = vb_v2s(A(i)); if (vb_errpend) return vb_v_empty(); }
static vbvar var_array_of(vbarr *a)             /* a String array as VBScript's: an array of Variants */
{
    vbarr r; memset(&r, 0, sizeof r);
    vb_i32 n = a->nd ? a->ub[0] - a->lb[0] + 1 : 0;
    if (n <= 0) vb_aempty(&r, (vb_i32)sizeof(vbvar), VBA_VAR);
    else {
        vb_adim(&r, (vb_i32)sizeof(vbvar), VBA_VAR, 0, 1, 0, n - 1);
        for (vb_i32 i = 0; i < n; i++) {
            vbs *s = (vbs *)(a->data + (vb_i64)i * a->esz);
            vb_vset((vbvar *)vb_aelem1(&r, i), vb_v_s(*s));
        }
    }
    vbvar v = vb_v_arr(&r, VT_VARIANT);
    vb_afree(&r);
    return v;
}
static vbvar b_abs(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_intfix(vb_v_letval(A(0)), 2); }
static vbvar b_array(frame *f, int argc, vbvar *argv) { (void)f; return vb_array(argc, argv); }
static vbvar b_asc(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); return vb_v_i((vb_i16)vb_asc(s)); }
static vbvar b_ascw(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); return vb_v_i((vb_i16)vb_ascw(s)); }
static vbvar b_atn(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_atn(vb_v2d(A(0)))); }
static vbvar b_cbool(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_bool(vb_v2bool(A(0))); }
static vbvar b_cbyte(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_byte(vb_v2byte(A(0))); }
static vbvar b_ccur(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_c(vb_v2c(A(0))); }
static vbvar b_cdate(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_date(vb_v2date(A(0))); }
static vbvar b_cdbl(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_v2d(A(0))); }
static vbvar b_chr(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vstr(vb_chr(vb_v2l(A(0)))); }
static vbvar b_chrw(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vstr(vb_chrw(vb_v2l(A(0)))); }
static vbvar b_cint(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i(vb_v2i(A(0))); }
static vbvar b_clng(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_l(vb_v2l(A(0))); }
static vbvar b_cos(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_cos(vb_v2d(A(0)))); }
static vbvar b_createobject(frame *f, int argc, vbvar *argv)
{
    (void)f;
    vbobj o = vb_createobject(vb_v2s(A(0)), GIVEN(1) ? A(1) : vb_v_missing());
    if (vb_errpend) return vb_v_empty();
    return vb_v_obj(o);
}
static vbvar b_csng(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_f(vb_v2f(A(0))); }
static vbvar b_cstr(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vstr(vb_v2s(vb_v_letval(A(0)))); }
static vbvar b_date(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; return vb_v_date(floor(vb_now())); }
static vbvar b_dateadd(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_date(vb_dateadd(vb_v2s(A(0)), vb_v2d(A(1)), vb_v2date(A(2)))); }
static vbvar b_datediff(frame *f, int argc, vbvar *argv) { (void)f; return vb_v_l(vb_datediff(vb_v2s(A(0)), vb_v2date(A(1)), vb_v2date(A(2)), GIVEN(3) ? vb_v2l(A(3)) : 1)); }
static vbvar b_datepart(frame *f, int argc, vbvar *argv) { (void)f; return vb_v_l(vb_datepart(vb_v2s(A(0)), vb_v2date(A(1)), GIVEN(2) ? vb_v2l(A(2)) : 1, GIVEN(3) ? vb_v2l(A(3)) : 1)); }
static vbvar b_dateserial(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_date(vb_dateserial(vb_v2l(A(0)), vb_v2l(A(1)), vb_v2l(A(2)))); }
static vbvar b_datevalue(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_date(vb_datevalue(vb_v2s(A(0)))); }
static vbvar b_day(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_day(vb_v2date(A(0)))); }
static vbvar b_eval(frame *f, int argc, vbvar *argv);
static vbvar b_exp(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_exp(vb_v2d(A(0)))); }
static vbvar b_filter(frame *f, int argc, vbvar *argv)
{
    (void)f;
    vbarr *a = vb_v_arrptr(A(0));
    if (vb_errpend) return vb_v_empty();
    vbarr r = vb_filter(a, VT_VARIANT, vb_v2s(A(1)), GIVEN(2) ? vb_v2bool(A(2)) != 0 : 1, GIVEN(3) ? vb_v2l(A(3)) : 0);
    if (vb_errpend) return vb_v_empty();
    vbvar v = var_array_of(&r);
    vb_afree(&r);
    return v;
}
static vbvar b_fix(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_intfix(vb_v_letval(A(0)), 1); }
static vbvar b_formatcurrency(frame *f, int argc, vbvar *argv) { (void)f; return vstr(vb_formatnumber(A(0), GIVEN(1) ? vb_v2l(A(1)) : -1, GIVEN(2) ? vb_v2l(A(2)) : -2, GIVEN(3) ? vb_v2l(A(3)) : -2, GIVEN(4) ? vb_v2l(A(4)) : -2, 1)); }
static vbvar b_formatnumber(frame *f, int argc, vbvar *argv) { (void)f; return vstr(vb_formatnumber(A(0), GIVEN(1) ? vb_v2l(A(1)) : -1, GIVEN(2) ? vb_v2l(A(2)) : -2, GIVEN(3) ? vb_v2l(A(3)) : -2, GIVEN(4) ? vb_v2l(A(4)) : -2, 0)); }
static vbvar b_formatpercent(frame *f, int argc, vbvar *argv) { (void)f; return vstr(vb_formatnumber(A(0), GIVEN(1) ? vb_v2l(A(1)) : -1, GIVEN(2) ? vb_v2l(A(2)) : -2, GIVEN(3) ? vb_v2l(A(3)) : -2, GIVEN(4) ? vb_v2l(A(4)) : -2, 2)); }
static vbvar b_formatdatetime(frame *f, int argc, vbvar *argv) { (void)f; return vstr(vb_formatdatetime(vb_v2date(A(0)), GIVEN(1) ? vb_v2l(A(1)) : 0)); }
static vbvar b_getobject(frame *f, int argc, vbvar *argv)
{
    (void)f;
    vbobj o = vb_getobject(GIVEN(0) ? vb_v2s(A(0)) : vb_sfromutf8(""), GIVEN(0), GIVEN(1) ? vb_v2s(A(1)) : vb_sfromutf8(""), GIVEN(1));
    if (vb_errpend) return vb_v_empty();
    return vb_v_obj(o);
}
static vbvar b_hex(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; vbvar v = vb_v_letval(A(0)); if (v.vt == VT_NULL) return v; vb_i32 x = vb_v2l(v); return vstr(vb_hex(x, v.vt == VT_I2 || v.vt == VT_UI1 ? 2 : 4)); }
static vbvar b_hour(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_hour(vb_v2date(A(0)))); }
static vbvar b_inputbox(frame *f, int argc, vbvar *argv)
{
    if (!f->eng->allowui) { rt_raise(70, 0); return vb_v_empty(); }
    return vstr(vb_inputbox(vb_v2s(A(0)), GIVEN(1) ? vb_v2s(A(1)) : vb_sfromutf8(""), GIVEN(2) ? vb_v2s(A(2)) : vb_sfromutf8("")));
}
static vbvar b_instr(frame *f, int argc, vbvar *argv)
{
    (void)f;
    if (argc >= 3 || (argc == 2 && 0)) {
        if (A(1).vt == VT_NULL || A(2).vt == VT_NULL) return vb_v_null();
        return vb_v_l(vb_instr(vb_v2l(A(0)), vb_v2s(A(1)), vb_v2s(A(2)), GIVEN(3) ? vb_v2l(A(3)) : 0));
    }
    if (A(0).vt == VT_NULL || A(1).vt == VT_NULL) return vb_v_null();
    return vb_v_l(vb_instr(1, vb_v2s(A(0)), vb_v2s(A(1)), 0));
}
static vbvar b_instrrev(frame *f, int argc, vbvar *argv) { (void)f; return vb_v_l(vb_instrrev(vb_v2s(A(0)), vb_v2s(A(1)), GIVEN(2) ? vb_v2l(A(2)) : -1, GIVEN(3) ? vb_v2l(A(3)) : 0)); }
static vbvar b_int(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_intfix(vb_v_letval(A(0)), 0); }
static vbvar b_isarray(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_bool(vb_isarray(A(0)) ? -1 : 0); }
static vbvar b_isdate(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_bool(vb_isdate(A(0)) ? -1 : 0); }
static vbvar b_isempty(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_bool(vb_vartype_def(A(0)) == VT_EMPTY ? -1 : 0); }
static vbvar b_isnull(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_bool(vb_vartype_def(A(0)) == VT_NULL ? -1 : 0); }
static vbvar b_isnumeric(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_bool(vb_isnumeric(A(0)) ? -1 : 0); }
static vbvar b_isobject(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_bool(vb_isobject(A(0)) ? -1 : 0); }
static vbvar b_join(frame *f, int argc, vbvar *argv)
{
    (void)f;
    vbarr *a = vb_v_arrptr(A(0));
    if (vb_errpend) return vb_v_empty();
    return vstr(vb_join(a, VT_VARIANT, GIVEN(1) ? vb_v2s(A(1)) : vb_sfromutf8(" "), 1));
}
static vbvar b_lbound(frame *f, int argc, vbvar *argv) { (void)f; vbarr *a = vb_v_arrptr(A(0)); if (vb_errpend) return vb_v_empty(); return vb_v_l(vb_lbound(a, GIVEN(1) ? vb_v2l(A(1)) : 1)); }
static vbvar b_lcase(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); return vstr(vb_lcase(s)); }
static vbvar b_left(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); vb_i32 n = vb_v2l(A(1)); if (n < 0) { rt_raise(5, "Left"); return vb_v_empty(); } return vstr(vb_left(s, n)); }
static vbvar b_len(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; if (A(0).vt == VT_NULL) return vb_v_null(); return vb_v_l(vb_len(vb_v2s(vb_v_letval(A(0))))); }
static vbvar b_log(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_log(vb_v2d(A(0)))); }
static vbvar b_ltrim(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); return vstr(vb_ltrim(s)); }
static vbvar b_mid(frame *f, int argc, vbvar *argv)
{
    (void)f;
    STRARG(0, s);
    vb_i32 st = vb_v2l(A(1));
    if (st <= 0) { rt_raise(5, "Mid"); return vb_v_empty(); }
    return vstr(vb_mid(s, st, GIVEN(2) ? vb_v2l(A(2)) : -1));
}
static vbvar b_minute(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_minute(vb_v2date(A(0)))); }
static vbvar b_month(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_month(vb_v2date(A(0)))); }
static vbvar b_monthname(frame *f, int argc, vbvar *argv) { (void)f; return vstr(vb_monthname(vb_v2l(A(0)), GIVEN(1) ? vb_v2bool(A(1)) != 0 : 0)); }
static vbvar b_msgbox(frame *f, int argc, vbvar *argv)
{
    if (!f->eng->allowui) { rt_raise(70, 0); return vb_v_empty(); }
    return vb_v_i((vb_i16)vb_msgbox(vb_v2s(vb_v_letval(A(0))), GIVEN(1) ? vb_v2l(A(1)) : 0, GIVEN(2) ? vb_v2s(A(2)) : vb_sfromutf8("VBScript")));
}
static vbvar b_now(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; return vb_v_date(vb_now()); }
static vbvar b_oct(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; vbvar v = vb_v_letval(A(0)); if (v.vt == VT_NULL) return v; vb_i32 x = vb_v2l(v); return vstr(vb_oct(x, v.vt == VT_I2 || v.vt == VT_UI1 ? 2 : 4)); }
static vbvar b_replace(frame *f, int argc, vbvar *argv)
{
    (void)f;
    STRARG(0, s);
    return vstr(vb_replace(s, vb_v2s(A(1)), vb_v2s(A(2)), GIVEN(3) ? vb_v2l(A(3)) : 1, GIVEN(4) ? vb_v2l(A(4)) : -1, GIVEN(5) ? vb_v2l(A(5)) : 0));
}
static vbvar b_rgb(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_l(vb_rgb(vb_v2l(A(0)), vb_v2l(A(1)), vb_v2l(A(2)))); }
static vbvar b_right(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); vb_i32 n = vb_v2l(A(1)); if (n < 0) { rt_raise(5, "Right"); return vb_v_empty(); } return vstr(vb_right(s, n)); }
static vbvar b_rnd(frame *f, int argc, vbvar *argv) { (void)f; return vb_v_f((float)vb_rnd(GIVEN(0) ? vb_v2d(A(0)) : 0, GIVEN(0))); }
static vbvar b_round(frame *f, int argc, vbvar *argv) { (void)f; return vb_v_round(vb_v_letval(A(0)), GIVEN(1) ? vb_v2l(A(1)) : 0); }
static vbvar b_rtrim(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); return vstr(vb_rtrim(s)); }
static vbvar b_scriptengine(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; return vstr(vb_sfromutf8("VBScript")); }
static vbvar b_sebuild(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; return vb_v_l(16384); }
static vbvar b_semajor(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; return vb_v_l(5); }
static vbvar b_seminor(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; return vb_v_l(8); }
static vbvar b_second(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_second(vb_v2date(A(0)))); }
static vbvar b_sgn(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_sgn(vb_v2d(A(0)))); }
static vbvar b_sin(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_sin(vb_v2d(A(0)))); }
static vbvar b_space(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vstr(vb_space(vb_v2l(A(0)))); }
static vbvar b_split(frame *f, int argc, vbvar *argv)
{
    (void)f;
    vbarr r = vb_split(vb_v2s(A(0)), GIVEN(1) ? vb_v2s(A(1)) : vb_sfromutf8(" "), 1, GIVEN(2) ? vb_v2l(A(2)) : -1, GIVEN(3) ? vb_v2l(A(3)) : 0);
    if (vb_errpend) return vb_v_empty();
    vbvar v = var_array_of(&r);
    vb_afree(&r);
    return v;
}
static vbvar b_sqr(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_sqr(vb_v2d(A(0)))); }
static vbvar b_strcomp(frame *f, int argc, vbvar *argv)
{
    (void)f;
    if (A(0).vt == VT_NULL || A(1).vt == VT_NULL) return vb_v_null();
    return vb_v_i((vb_i16)vb_strcomp(vb_v2s(A(0)), vb_v2s(A(1)), GIVEN(2) ? vb_v2l(A(2)) : 0));
}
static vbvar b_string(frame *f, int argc, vbvar *argv)
{
    (void)f; (void)argc;
    vbvar c = vb_v_letval(A(1));
    if (c.vt == VT_BSTR) return vstr(vb_string_s(vb_v2l(A(0)), c.u.s));
    return vstr(vb_string_n(vb_v2l(A(0)), vb_v2l(c)));
}
static vbvar b_strreverse(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vstr(vb_strreverse(vb_v2s(A(0)))); }
static vbvar b_tan(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_d(vb_tan(vb_v2d(A(0)))); }
static vbvar b_time(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; double d = vb_now(); return vb_v_date(d - floor(d)); }
static vbvar b_timer(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; (void)argv; return vb_v_f((float)vb_timer()); }
static vbvar b_timeserial(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_date(vb_timeserial(vb_v2l(A(0)), vb_v2l(A(1)), vb_v2l(A(2)))); }
static vbvar b_timevalue(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_date(vb_timevalue(vb_v2s(A(0)))); }
static vbvar b_trim(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); return vstr(vb_trim(s)); }
static vbvar b_typename(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vstr(vb_typename(A(0))); }
static vbvar b_ubound(frame *f, int argc, vbvar *argv) { (void)f; vbarr *a = vb_v_arrptr(A(0)); if (vb_errpend) return vb_v_empty(); return vb_v_l(vb_ubound(a, GIVEN(1) ? vb_v2l(A(1)) : 1)); }
static vbvar b_ucase(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; STRARG(0, s); return vstr(vb_ucase(s)); }
static vbvar b_vartype(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_vartype(A(0))); }
static vbvar b_weekday(frame *f, int argc, vbvar *argv) { (void)f; return vb_v_i((vb_i16)vb_weekday(vb_v2date(A(0)), GIVEN(1) ? vb_v2l(A(1)) : 1)); }
static vbvar b_weekdayname(frame *f, int argc, vbvar *argv) { (void)f; return vstr(vb_weekdayname(vb_v2l(A(0)), GIVEN(1) ? vb_v2bool(A(1)) != 0 : 0, GIVEN(2) ? vb_v2l(A(2)) : 1)); }
static vbvar b_year(frame *f, int argc, vbvar *argv) { (void)f; (void)argc; return vb_v_i((vb_i16)vb_year(vb_v2date(A(0)))); }
static vbvar b_loadpicture(frame *f, int argc, vbvar *argv) { (void)f; vbobj o = vb_loadpicture(GIVEN(0) ? vb_v2s(A(0)) : vb_sfromutf8(""), GIVEN(0)); if (vb_errpend) return vb_v_empty(); return vb_v_obj(o); }
static vbvar b_getref(frame *f, int argc, vbvar *argv);
static vbvar b_escape(frame *f, int argc, vbvar *argv)
{
    (void)f; (void)argc;
    vbs s = vb_v2s(A(0));
    char *out = (char *)malloc((size_t)s.len * 6 + 1); int k = 0;
    for (vb_i32 i = 0; i < s.len; i++) {
        unsigned c = s.p[i];
        if ((c < 128 && isalnum((int)c)) || (c && strchr("@*_+-./", (int)c) && c < 128)) out[k++] = (char)c;
        else if (c < 256) k += sprintf(out + k, "%%%02X", c);
        else k += sprintf(out + k, "%%u%04X", c);
    }
    out[k] = 0;
    vbvar v = vstr(vb_sfromutf8(out));
    free(out);
    return v;
}

static const builtin builtins[] = {
    { "abs", 1, 1, b_abs }, { "array", 0, 255, b_array }, { "asc", 1, 1, b_asc }, { "ascw", 1, 1, b_ascw }, { "atn", 1, 1, b_atn },
    { "cbool", 1, 1, b_cbool }, { "cbyte", 1, 1, b_cbyte }, { "ccur", 1, 1, b_ccur }, { "cdate", 1, 1, b_cdate },
    { "cdbl", 1, 1, b_cdbl }, { "chr", 1, 1, b_chr }, { "chrw", 1, 1, b_chrw }, { "cint", 1, 1, b_cint }, { "clng", 1, 1, b_clng },
    { "cos", 1, 1, b_cos }, { "createobject", 1, 2, b_createobject }, { "csng", 1, 1, b_csng }, { "cstr", 1, 1, b_cstr },
    { "date", 0, 0, b_date }, { "dateadd", 3, 3, b_dateadd }, { "datediff", 3, 5, b_datediff }, { "datepart", 2, 4, b_datepart },
    { "dateserial", 3, 3, b_dateserial }, { "datevalue", 1, 1, b_datevalue }, { "day", 1, 1, b_day }, { "escape", 1, 1, b_escape },
    { "eval", 1, 1, b_eval }, { "exp", 1, 1, b_exp }, { "filter", 2, 4, b_filter }, { "fix", 1, 1, b_fix },
    { "formatcurrency", 1, 5, b_formatcurrency }, { "formatdatetime", 1, 2, b_formatdatetime },
    { "formatnumber", 1, 5, b_formatnumber }, { "formatpercent", 1, 5, b_formatpercent }, { "getobject", 0, 2, b_getobject },
    { "getref", 1, 1, b_getref }, { "hex", 1, 1, b_hex }, { "hour", 1, 1, b_hour }, { "inputbox", 1, 7, b_inputbox },
    { "instr", 2, 4, b_instr }, { "instrrev", 2, 4, b_instrrev }, { "int", 1, 1, b_int }, { "isarray", 1, 1, b_isarray },
    { "isdate", 1, 1, b_isdate }, { "isempty", 1, 1, b_isempty }, { "isnull", 1, 1, b_isnull }, { "isnumeric", 1, 1, b_isnumeric },
    { "isobject", 1, 1, b_isobject }, { "join", 1, 2, b_join }, { "lbound", 1, 2, b_lbound }, { "lcase", 1, 1, b_lcase },
    { "left", 2, 2, b_left }, { "len", 1, 1, b_len }, { "loadpicture", 0, 1, b_loadpicture }, { "log", 1, 1, b_log },
    { "ltrim", 1, 1, b_ltrim }, { "mid", 2, 3, b_mid }, { "minute", 1, 1, b_minute }, { "month", 1, 1, b_month },
    { "monthname", 1, 2, b_monthname }, { "msgbox", 1, 5, b_msgbox }, { "now", 0, 0, b_now }, { "oct", 1, 1, b_oct },
    { "replace", 3, 6, b_replace }, { "rgb", 3, 3, b_rgb }, { "right", 2, 2, b_right }, { "rnd", 0, 1, b_rnd },
    { "round", 1, 2, b_round }, { "rtrim", 1, 1, b_rtrim }, { "scriptengine", 0, 0, b_scriptengine },
    { "scriptenginebuildversion", 0, 0, b_sebuild }, { "scriptenginemajorversion", 0, 0, b_semajor },
    { "scriptengineminorversion", 0, 0, b_seminor }, { "second", 1, 1, b_second }, { "sgn", 1, 1, b_sgn }, { "sin", 1, 1, b_sin },
    { "space", 1, 1, b_space }, { "split", 1, 4, b_split }, { "sqr", 1, 1, b_sqr }, { "strcomp", 2, 3, b_strcomp },
    { "string", 2, 2, b_string }, { "strreverse", 1, 1, b_strreverse }, { "tan", 1, 1, b_tan }, { "time", 0, 0, b_time },
    { "timer", 0, 0, b_timer }, { "timeserial", 3, 3, b_timeserial }, { "timevalue", 1, 1, b_timevalue }, { "trim", 1, 1, b_trim },
    { "typename", 1, 1, b_typename }, { "ubound", 1, 2, b_ubound }, { "ucase", 1, 1, b_ucase }, { "vartype", 1, 1, b_vartype },
    { "weekday", 1, 2, b_weekday }, { "weekdayname", 1, 3, b_weekdayname }, { "year", 1, 1, b_year },
    { 0, 0, 0, 0 }
};
static const builtin *find_builtin(const char *name)
{
    static const char **names;
    if (!names) {
        int n = 0; while (builtins[n].name) n++;
        names = (const char **)calloc((size_t)n + 1, sizeof(char *));
        for (int i = 0; i < n; i++) names[i] = iname(builtins[i].name);
    }
    for (int i = 0; builtins[i].name; i++) if (names[i] == name) return &builtins[i];
    return 0;
}

/* the constants of VBScript */
static int const_value(const char *name, vbvar *out)
{
    static const struct { const char *n; vb_i32 v; } nums[] = {
        { "vbobjecterror", -2147221504 }, { "vbokonly", 0 }, { "vbokcancel", 1 }, { "vbabortretryignore", 2 },
        { "vbyesnocancel", 3 }, { "vbyesno", 4 }, { "vbretrycancel", 5 }, { "vbcritical", 16 }, { "vbquestion", 32 },
        { "vbexclamation", 48 }, { "vbinformation", 64 }, { "vbdefaultbutton1", 0 }, { "vbdefaultbutton2", 256 },
        { "vbdefaultbutton3", 512 }, { "vbdefaultbutton4", 768 }, { "vbapplicationmodal", 0 }, { "vbsystemmodal", 4096 },
        { "vbok", 1 }, { "vbcancel", 2 }, { "vbabort", 3 }, { "vbretry", 4 }, { "vbignore", 5 }, { "vbyes", 6 }, { "vbno", 7 },
        { "vbbinarycompare", 0 }, { "vbtextcompare", 1 }, { "vbsunday", 1 }, { "vbmonday", 2 }, { "vbtuesday", 3 },
        { "vbwednesday", 4 }, { "vbthursday", 5 }, { "vbfriday", 6 }, { "vbsaturday", 7 }, { "vbusesystemdayofweek", 0 },
        { "vbfirstjan1", 1 }, { "vbfirstfourdays", 2 }, { "vbfirstfullweek", 3 }, { "vbgeneraldate", 0 }, { "vblongdate", 1 },
        { "vbshortdate", 2 }, { "vblongtime", 3 }, { "vbshorttime", 4 }, { "vbusedefault", -2 }, { "vbtrue", -1 },
        { "vbfalse", 0 }, { "vbempty", 0 }, { "vbnull", 1 }, { "vbinteger", 2 }, { "vblong", 3 }, { "vbsingle", 4 },
        { "vbdouble", 5 }, { "vbcurrency", 6 }, { "vbdate", 7 }, { "vbstring", 8 }, { "vbobject", 9 }, { "vberror", 10 },
        { "vbboolean", 11 }, { "vbvariant", 12 }, { "vbdataobject", 13 }, { "vbdecimal", 14 }, { "vbbyte", 17 },
        { "vbarray", 8192 }, { "vbblack", 0 }, { "vbred", 255 }, { "vbgreen", 65280 }, { "vbyellow", 65535 },
        { "vbblue", 16711680 }, { "vbmagenta", 16711935 }, { "vbcyan", 16776960 }, { "vbwhite", 16777215 }, { 0, 0 } };
    static const struct { const char *n; const char *s; } strs[] = {
        { "vbcr", "\r" }, { "vblf", "\n" }, { "vbcrlf", "\r\n" }, { "vbnewline", "\r\n" }, { "vbtab", "\t" },
        { "vbnullstring", "" }, { "vbformfeed", "\f" }, { "vbverticaltab", "\v" }, { 0, 0 } };
    for (int i = 0; nums[i].n; i++) if (iname(nums[i].n) == name) {
        *out = (!strcmp(nums[i].n, "vbtrue") || !strcmp(nums[i].n, "vbfalse")) ? vb_v_i((vb_i16)nums[i].v) :
               (nums[i].v >= -32768 && nums[i].v <= 32767) ? vb_v_i((vb_i16)nums[i].v) : vb_v_l(nums[i].v);
        return 1;
    }
    for (int i = 0; strs[i].n; i++) if (iname(strs[i].n) == name) { *out = vstr(vb_sfromutf8(strs[i].s)); return 1; }
    if (name == iname("vbnullchar")) { vb_wchar z = 0; *out = vstr(vb_scopy(vb_slit(&z, 1))); return 1; }
    return 0;
}

/* ---------------------------------------------------------------- compiling */
typedef struct cerr { int num, line, col; const char *msg; char *text; } cerr;
static char *line_text(const char *code, int line)
{
    const char *p = code;
    for (int l = 1; l < line && *p; p++) if (*p == '\n') l++;
    const char *q = p;
    while (*q && *q != '\r' && *q != '\n') q++;
    char *r = (char *)malloc((size_t)(q - p) + 1);
    memcpy(r, p, (size_t)(q - p)); r[q - p] = 0;
    return r;
}
/* code into u (expr: one expression into *ex); 0, or -1 with the error in ce */
static int compile(smod *m, const char *code, arena **ar, unit *u, node **ex, cerr *ce)
{
    lexer L; memset(&L, 0, sizeof L);
    L.src = code; L.len = strlen(code); L.ar = ar;
    memset(ce, 0, sizeof *ce);
    vb_i32 mk = vb_mark();
    int rc = 0;
    if (lex(&L) < 0) {
        ce->num = L.errnum; ce->msg = L.errmsg; ce->line = L.errline; ce->col = L.errcol;
        rc = -1;
    } else {
        parser P; memset(&P, 0, sizeof P);
        P.L = &L; P.ar = ar; P.mod = m;
        if (ex) {
            skip_nl(&P);
            *ex = p_expr(&P);
            if (*ex) { skip_nl(&P); if (cur(&P)->t != T_EOF) perr(&P, 1025, "Expected end of statement"); }
        } else p_block(&P, &u->top, u, st_none);
        if (P.err) { ce->num = P.errnum; ce->msg = P.errmsg; ce->line = P.errline; ce->col = P.errcol; rc = -1; }
    }
    if (rc) ce->text = line_text(code, ce->line);
    free(L.toks);
    vb_release(mk);
    return rc;
}
/* the procedures and classes of u join the module (a name it has: 1041) */
static int commit(smod *m, unit *u, cerr *ce)
{
    for (int i = 0; i < u->nprocs; i++) {
        int dup = mod_proc(m, u->procs[i]->name) != 0;
        for (int k = 0; k < i; k++) if (u->procs[k]->name == u->procs[i]->name) dup = 1;
        if (dup) { memset(ce, 0, sizeof *ce); ce->num = 1041; ce->msg = "Name redefined"; ce->line = u->procs[i]->line; ce->text = dupz(""); return -1; }
    }
    for (int i = 0; i < u->nprocs; i++) {
        if (m->nprocs == m->capp) { m->capp = m->capp ? m->capp * 2 : 16; m->procs = (proc **)realloc(m->procs, sizeof(proc *) * (size_t)m->capp); }
        u->procs[i]->mod = m;
        m->procs[m->nprocs++] = u->procs[i];
    }
    for (int i = 0; i < u->nclasses; i++) {
        if (m->nclasses == m->capc) { m->capc = m->capc ? m->capc * 2 : 8; m->classes = (scls **)realloc(m->classes, sizeof(scls *) * (size_t)m->capc); }
        u->classes[i]->mod = m;
        for (int k = 0; k < u->classes[i]->nprocs; k++) u->classes[i]->procs[k]->mod = m;
        m->classes[m->nclasses++] = u->classes[i];
    }
    if (u->explicit_) m->explicit_ = 1;
    return 0;
}

/* ---------------------------------------------------------------- the engine at work: a call of the program */
static void fire_ev(seng *e, const char *ev);
static int begin(seng *e)
{
    if (!e->lang_ok) {
        sc_raise(E_FAIL_HR, "The operation could not be completed because the script engine has not been initialized to a valid language.");
        return 0;
    }
    if (e->depth == 0) {
        eng_clear_error(e);
        e->t0 = now_ms(); e->steps = 0; e->aborted = 0; e->poskept = 0; e->curline = 1; e->curcol = 0;
        /* the script has an Err of its own: the program's comes back when the call ends without an error */
        vb_i32 m = vb_mark();
        e->hnum = vb_err_number();
        free(e->hsrc); e->hsrc = strdup(vb_stoutf8(vb_err_source()));
        free(e->hdesc); e->hdesc = strdup(vb_stoutf8(vb_err_description()));
        vb_release(m);
        vb_err_clear();
    }
    return 1;
}
static void host_err_back(seng *e)
{
    vb_err_clear();
    if (e->hnum) {
        vb_i32 m = vb_mark();
        vb_err_set_number(e->hnum);
        vb_err_set_source(vb_sfromutf8(e->hsrc ? e->hsrc : ""));
        vb_err_set_description(vb_sfromutf8(e->hdesc ? e->hdesc : ""));
        vb_release(m);
    }
}
/* a compile error: the Error object, the Error event, the error to the program */
static void compile_error(seng *e, cerr *ce)
{
    if (e->depth == 0) {
        eng_clear_error(e);
        e->enum_ = ce->num;
        free(e->esrc); e->esrc = dupz(SRC_CE);
        free(e->edesc); e->edesc = dupz(ce->msg);
        free(e->etext); e->etext = dupz(ce->text);
        e->eline = ce->line; e->ecol = ce->col;
        fire_ev(e, "error");
    }
    vb_i32 m = vb_mark();
    vb_raise_full(ce->num, vb_sfromutf8(SRC_CE), vb_sfromutf8(ce->msg));
    vb_release(m);
    free(ce->text); ce->text = 0;
}
/* the end of a call of the program: an error of the script goes to it, with the Error object and the events */
static void finish(seng *e)
{
    if (e->depth > 0) return;
    if (e->aborted) {
        if (vb_errpend) vb_err_clear_pending();
        e->aborted = 0;
        fire_ev(e, "timeout");
        eng_clear_error(e);
        e->enum_ = E_FAIL_HR;
        free(e->esrc); e->esrc = dupz(SRC_SC);
        free(e->edesc); e->edesc = dupz("The script was aborted because execution exceeded the specified timeout period.");
        e->eline = e->curline; e->ecol = e->curcol;
        fire_ev(e, "error");
        sc_raise(E_FAIL_HR, "The script was aborted because execution exceeded the specified timeout period.");
        return;
    }
    if (!vb_errpend) { host_err_back(e); return; }
    if (e->poskept != 1 && e->poskept != 2) {   /* an error of an expression (Eval): VBScript's, line 1 */
        vb_i32 n = vb_err_number_pending();
        const char *t = vb_err_text_pending();
        char *keep = strdup(t ? t : "");
        vb_err_clear_pending();
        vb_i32 mk = vb_mark();
        vb_raise_full_keep(n, vb_sfromutf8(SRC_RT), vb_sfromutf8(keep));
        vb_release(mk);
        free(keep);
        e->eline = 1; e->ecol = 0;
    } else if (e->poskept == 2) { e->eline = e->curline; e->ecol = e->curcol; }
    vb_err_take(0);
    vb_i32 n = vb_err_number();
    vb_i32 m = vb_mark();
    char *src = strdup(vb_stoutf8(vb_err_source())), *desc = strdup(vb_stoutf8(vb_err_description()));
    vb_release(m);
    vb_err_clear();
    int line = e->eline, col = e->ecol;
    eng_clear_error(e);
    e->enum_ = n; free(e->esrc); e->esrc = dupz(src); free(e->edesc); e->edesc = dupz(desc);
    e->eline = line; e->ecol = col;
    fire_ev(e, "error");
    m = vb_mark();
    vb_raise_full_keep(n, vb_sfromutf8(src), vb_sfromutf8(desc));
    vb_release(m);
    free(src); free(desc);
    e->poskept = 0;
}

#include "jscript.inc"

/* AddCode / ExecuteStatement: the code joins the module, its statements run */
static void add_code(seng *e, smod *m, const char *code)
{
    if (e->isjs) { js_add_code(e, code); return; }
    if (!begin(e)) return;
    arena *ar = 0;
    unit u; memset(&u, 0, sizeof u);
    cerr ce;
    if (compile(m, code, &ar, &u, 0, &ce) || commit(m, &u, &ce)) {
        afree(ar);
        compile_error(e, &ce);
        return;
    }
    /* the code stays with the module (its procedures) */
    if (ar) { arena *last = ar; while (last->next) last = last->next; last->next = m->code; m->code = ar; }
    frame f; memset(&f, 0, sizeof f);
    f.eng = e; f.mod = m; f.explicit_ = u.explicit_;
    e->depth++;
    exec_block(&f, &u.top);
    e->depth--;
    for (int i = 0; i < f.nwith; i++) vb_vfree(&f.withs[i]);
    free(f.withs);
    finish(e);
}
static vbvar eval_code(seng *e, smod *m, const char *code)
{
    if (e->isjs) return js_evaluate(e, code);
    if (!begin(e)) return vb_v_empty();
    arena *ar = 0;
    node *ex = 0;
    cerr ce;
    if (compile(m, code, &ar, 0, &ex, &ce)) { afree(ar); compile_error(e, &ce); return vb_v_empty(); }
    frame f; memset(&f, 0, sizeof f);
    f.eng = e; f.mod = m;
    e->depth++;
    vbvar r = eval(&f, ex);
    if (!vb_errpend && !e->aborted) r = vb_vtmp(r);
    e->depth--;
    if (ar) { arena *last = ar; while (last->next) last = last->next; last->next = m->code; m->code = ar; }
    finish(e);
    return vb_errpend ? vb_v_empty() : r;
}
static vbvar run_named(seng *e, smod *m, vb_i32 argc, vbvar *argv)
{
    if (e->isjs) return js_run(e, argc, argv);
    if (!begin(e)) return vb_v_empty();
    if (argc < 1) { vb_raise(450); return vb_v_empty(); }
    vb_i32 mk = vb_mark();
    const char *name = iname(vb_stoutf8(vb_v2s(argv[0])));
    vb_release(mk);
    proc *p = mod_proc(m, name);
    if (!p) { vb_raise(438); return vb_v_empty(); }
    if (argc - 1 != p->nparams) { vb_raise(450); return vb_v_empty(); }
    frame f; memset(&f, 0, sizeof f);
    f.eng = e; f.mod = m;
    vbvar *av = (vbvar *)calloc((size_t)argc, sizeof(vbvar));
    for (int i = 1; i < argc; i++) av[i - 1] = argv[i];
    vbvar r = run_proc(&f, p, 0, argc - 1, av, 0, VBM_GET);
    free(av);
    finish(e);
    return vb_errpend ? vb_v_empty() : r;
}

/* Execute / ExecuteGlobal of the script */
int vbs_exec_text(frame *f, const char *code, int global)
{
    seng *e = f->eng;
    arena *ar = 0;
    unit u; memset(&u, 0, sizeof u);
    cerr ce;
    if (compile(f->mod, code, &ar, &u, 0, &ce) || commit(f->mod, &u, &ce)) {
        afree(ar);
        vb_i32 m = vb_mark();
        vb_raise_full(ce.num, vb_sfromutf8(SRC_CE), vb_sfromutf8(ce.msg));
        vb_release(m);
        free(ce.text);
        e->poskept = 2;
        return X_ERR;
    }
    if (ar) { arena *last = ar; while (last->next) last = last->next; last->next = f->mod->code; f->mod->code = ar; }
    if (global) {
        frame g; memset(&g, 0, sizeof g);
        g.eng = e; g.mod = f->mod;
        int r = exec_block(&g, &u.top);
        free(g.withs);
        return r == X_ABORT ? X_ABORT : vb_errpend ? X_ERR : X_OK;
    }
    int r = exec_block(f, &u.top);
    return r == X_ABORT ? X_ABORT : vb_errpend ? X_ERR : X_OK;
}
static vbvar b_eval(frame *f, int argc, vbvar *argv)
{
    (void)argc;
    char *code = strdup(vb_stoutf8(vb_v2s(A(0))));
    arena *ar = 0;
    node *ex = 0;
    cerr ce;
    if (compile(f->mod, code, &ar, 0, &ex, &ce)) {
        free(code); afree(ar);
        vb_i32 m = vb_mark();
        vb_raise_full(ce.num, vb_sfromutf8(SRC_CE), vb_sfromutf8(ce.msg));
        vb_release(m);
        free(ce.text);
        return vb_v_empty();
    }
    free(code);
    vbvar r = eval(f, ex);
    if (ar) { arena *last = ar; while (last->next) last = last->next; last->next = f->mod->code; f->mod->code = ar; }
    return r;
}

/* GetRef("Name"): an object whose default member calls the procedure (event handlers of HTML pages) */
typedef struct sref { vbobjh h; proc *p; seng *e; } sref;
static vbvar ref_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    sref *r = (sref *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (*name && strcmp(name, "call")) { vb_raise(438); return vb_v_empty(); }
    frame f; memset(&f, 0, sizeof f);
    f.eng = r->e; f.mod = r->p->mod;
    return run_proc(&f, r->p, 0, argc, argv, 0, VBM_METHOD);
}
SC_HELPED(ref_member)
static const vb_class cls_ref = { "Object", sizeof(sref), 0, 0, 0, 0, 0, 0, 0, 0, 0, ref_member_h };
static vbvar b_getref(frame *f, int argc, vbvar *argv)
{
    (void)argc;
    vb_i32 m = vb_mark();
    const char *name = iname(vb_stoutf8(vb_v2s(A(0))));
    vb_release(m);
    proc *p = find_proc(f, name);
    if (!p) { rt_raise(5, 0); return vb_v_empty(); }
    sref *r = (sref *)vb_onew(&cls_ref);
    r->p = p; r->e = f->eng;
    return vb_v_obj((vbobj)r);
}

/* ---------------------------------------------------------------- the objects of the Script Control */
typedef struct sref2 { vbobjh h; seng *e; smod *m; int idx; } sref2;   /* Error, Modules, Module, Procedures, Procedure, CodeObject */
static vbvar strv(const char *t) { return vstr(vb_sfromutf8(t ? t : "")); }
static vbvar robj(vbobj o) { return vb_vtmp(vb_v_obj(o)); }
static seng *eng_alive(sref2 *r) { if (!r->e) { vb_raise(91); return 0; } return r->e; }

static void ev_hook_none(void *ctx, const char *ev) { (void)ctx; (void)ev; }
static void (*evhook)(vbobj sc, const char *ev) = 0;     /* the forms runtime: the events of a ScriptControl control */
void vb_vbs_event_hook(void (*fn)(vbobj sc, const char *ev)) { evhook = fn; }
static void fire_ev(seng *e, const char *ev)
{
    (void)ev_hook_none;
    void *st = vb_errpend ? vb_err_stash() : 0;
    vb_i32 m = vb_mark();
    vb_oaddref(&e->h);
    vb_fire_named(&e->h, ev, 0, 0);
    if (evhook) evhook(&e->h, ev);
    vb_orelease(&e->h);
    if (vb_errpend) vb_err_clear_pending();
    vb_release(m);
    if (st) vb_err_unstash(st);
}

/* Error */
static vbvar err_member2(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    seng *e = eng_alive((sref2 *)vb_oid(o));
    (void)argc; (void)argv; (void)kind;
    *found = 1;
    if (!e) return vb_v_empty();
    if (!strcmp(name, "number") || !*name) return vb_v_l(e->enum_);
    if (!strcmp(name, "source")) return strv(e->esrc);
    if (!strcmp(name, "description")) return strv(e->edesc);
    if (!strcmp(name, "helpfile")) return strv(e->ehelp);
    if (!strcmp(name, "helpcontext")) return vb_v_l(e->ehctx);
    if (!strcmp(name, "text")) return strv(e->etext);
    if (!strcmp(name, "line")) return vb_v_l(e->eline);
    if (!strcmp(name, "column")) return vb_v_l(e->ecol);
    if (!strcmp(name, "clear")) { eng_clear_error(e); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}
SC_HELPED(err_member2)
static const vb_class cls_err = { "Error", sizeof(sref2), 0, 0, 0, 0, 0, "number", 0, 0, 0, err_member2_h };

/* Procedures / Procedure */
static vbvar proc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
SC_HELPED(proc_member)
static const vb_class cls_procobj = { "Procedure", sizeof(sref2), 0, 0, 0, 0, 0, "name", 0, 0, 0, proc_member_h };
static vb_i32 procs_count(vbobj o) { sref2 *r = (sref2 *)vb_oid(o); if (r->e && r->e->isjs) return js_nprocs(r->e); return r->m ? r->m->nprocs : 0; }
static vbvar procs_item(vbobj o, vb_i32 i)
{
    sref2 *r = (sref2 *)vb_oid(o);
    sref2 *p = (sref2 *)vb_onew(&cls_procobj);
    p->e = r->e; p->m = r->m; p->idx = i;
    return vb_v_obj((vbobj)p);
}
static vbvar procs_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    sref2 *r = (sref2 *)vb_oid(o);
    (void)kind;
    *found = 1;
    if (!eng_alive(r)) return vb_v_empty();
    int js = r->e->isjs, np = js ? js_nprocs(r->e) : r->m ? r->m->nprocs : 0;
    if (!strcmp(name, "count")) return vb_v_l(np);
    if (!strcmp(name, "item") || !*name) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbvar x = vb_v_letval(argv[0]);
        if (x.vt == VT_BSTR) {
            vb_i32 m = vb_mark();
            if (js) {
                int i = js_procfind(r->e, vb_stoutf8(x.u.s));
                vb_release(m);
                if (i >= 0) return procs_item(o, i);
                sc_raise(E_INVARG_HR, "The procedure name is not valid.");
                return vb_v_empty();
            }
            const char *nm = iname(vb_stoutf8(x.u.s));
            vb_release(m);
            for (int i = 0; r->m && i < r->m->nprocs; i++) if (r->m->procs[i]->name == nm) return procs_item(o, i);
            sc_raise(E_INVARG_HR, "The procedure name is not valid.");
            return vb_v_empty();
        }
        vb_i32 i = vb_v2l(x);
        if (vb_errpend) return vb_v_empty();
        if ((!js && !r->m) || i < 1 || i > np) { vb_raise(9); return vb_v_empty(); }
        return procs_item(o, i - 1);
    }
    if (!strcmp(name, "_newenum")) return robj(o);
    *found = 0;
    return vb_v_empty();
}
SC_HELPED(procs_member)
static const vb_class cls_procs = { "Procedures", sizeof(sref2), 0, 0, 0, 0, 0, "item", procs_count, procs_item, 0, procs_member_h };
static vbvar proc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    sref2 *r = (sref2 *)vb_oid(o);
    (void)kind; (void)argc; (void)argv;
    *found = 1;
    if (eng_alive(r) && r->e->isjs) {
        if (r->idx >= js_nprocs(r->e)) { vb_raise(91); return vb_v_empty(); }
        if (!strcmp(name, "name") || !*name) { char *t = js_procname(r->e, r->idx); vbvar v = strv(t); free(t); return v; }
        if (!strcmp(name, "numargs")) return vb_v_l(js_procargs(r->e, r->idx));
        if (!strcmp(name, "hasreturnvalue")) return vb_v_bool(-1);
        *found = 0;
        return vb_v_empty();
    }
    if (!eng_alive(r) || !r->m || r->idx >= r->m->nprocs) { vb_raise(91); return vb_v_empty(); }
    proc *p = r->m->procs[r->idx];
    if (!strcmp(name, "name") || !*name) return strv(p->text);
    if (!strcmp(name, "numargs")) return vb_v_l(p->nparams);
    if (!strcmp(name, "hasreturnvalue")) return vb_v_bool(p->kind == P_FUNC || p->kind == P_GET ? -1 : 0);
    *found = 0;
    return vb_v_empty();
}

/* CodeObject: the procedures and the variables of a module as members */
static vbvar code_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    sref2 *r = (sref2 *)vb_oid(o);
    *found = 1;
    seng *e = eng_alive(r);
    if (!e || !r->m) return vb_v_empty();
    if (e->isjs) { jctx *J = js_get(e); return js_objmember(J, J->global, name, kind, argc, argv); }
    const char *nm = iname(name);
    proc *p = mod_proc(r->m, nm);
    if (p) {
        if (!begin(e)) return vb_v_empty();
        frame f; memset(&f, 0, sizeof f);
        f.eng = e; f.mod = r->m;
        vbvar v = run_proc(&f, p, 0, argc, argv, 0, kind);
        finish(e);
        return vb_errpend ? vb_v_empty() : v;
    }
    svar *x = vt_find(&r->m->vars, nm);
    if (x) {
        if (kind == VBM_LET || kind == VBM_SET) { if (argc) vb_vset(&x->v, argv[argc - 1]); return vb_v_empty(); }
        return vb_vtmp(x->v);
    }
    vb_raise(438);
    return vb_v_empty();
}
SC_HELPED(code_member)
static const vb_class cls_code = { "VBScriptTypeInfo", sizeof(sref2), 0, 0, 0, 0, 0, 0, 0, 0, 0, code_member_h };

/* Module */
static vbvar mod_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
SC_HELPED(mod_member)
static const vb_class cls_mod = { "Module", sizeof(sref2), 0, 0, 0, 0, 0, "name", 0, 0, 0, mod_member_h };
static vbobj mod_object(smod *m)
{
    if (!m->obj) { sref2 *r = (sref2 *)vb_onew(&cls_mod); r->e = m->eng; r->m = m; m->obj = (vbobj)r; vb_oaddref(m->obj); r->h.ext = m; }
    return m->obj;
}
static vbobj mod_procs(smod *m)
{
    if (!m->procsobj) { sref2 *r = (sref2 *)vb_onew(&cls_procs); r->e = m->eng; r->m = m; m->procsobj = (vbobj)r; vb_oaddref(m->procsobj); }
    return m->procsobj;
}
static vbobj mod_code(smod *m)
{
    if (!m->codeobj) { sref2 *r = (sref2 *)vb_onew(&cls_code); r->e = m->eng; r->m = m; m->codeobj = (vbobj)r; vb_oaddref(m->codeobj); }
    return m->codeobj;
}
static vbvar mod_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    sref2 *r = (sref2 *)vb_oid(o);
    (void)kind;
    *found = 1;
    seng *e = eng_alive(r);
    if (!e || !r->m) { if (e) vb_raise(91); return vb_v_empty(); }
    smod *m = r->m;
    if (!strcmp(name, "name") || !*name) return strv(m->text);
    if (!strcmp(name, "codeobject")) {
        if (e->isjs) { jctx *J = js_get(e); return vb_v_obj(js_wrap(J, J->global)); }
        return robj(mod_code(m));
    }
    if (!strcmp(name, "procedures")) { if (argc) return vb_late_o(mod_procs(m), "item", VBM_GET, argc, argv); return robj(mod_procs(m)); }
    vb_i32 mk = vb_mark();
    if (!strcmp(name, "addcode")) { if (argc < 1) { vb_raise(450); return vb_v_empty(); } char *c = strdup(vb_stoutf8(vb_v2s(argv[0]))); vb_release(mk); add_code(e, m, c); free(c); return vb_v_empty(); }
    if (!strcmp(name, "executestatement")) { if (argc < 1) { vb_raise(450); return vb_v_empty(); } char *c = strdup(vb_stoutf8(vb_v2s(argv[0]))); vb_release(mk); add_code(e, m, c); free(c); return vb_v_empty(); }
    if (!strcmp(name, "eval")) { if (argc < 1) { vb_raise(450); return vb_v_empty(); } char *c = strdup(vb_stoutf8(vb_v2s(argv[0]))); vb_release(mk); vbvar v = eval_code(e, m, c); free(c); return v; }
    vb_release(mk);
    if (!strcmp(name, "run")) return run_named(e, m, argc, argv);
    *found = 0;
    return vb_v_empty();
}

/* Modules */
static vb_i32 mods_count(vbobj o) { sref2 *r = (sref2 *)vb_oid(o); return r->e ? r->e->nmods : 0; }
static vbvar mods_item(vbobj o, vb_i32 i) { sref2 *r = (sref2 *)vb_oid(o); return vb_v_obj(mod_object(r->e->mods[i])); }
static vbvar mods_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    sref2 *r = (sref2 *)vb_oid(o);
    (void)kind;
    *found = 1;
    seng *e = eng_alive(r);
    if (!e) return vb_v_empty();
    if (!e->lang_ok) { begin(e); return vb_v_empty(); }
    if (!strcmp(name, "count")) return vb_v_l(e->nmods);
    if (!strcmp(name, "item") || !*name) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbvar x = vb_v_letval(argv[0]);
        if (x.vt == VT_BSTR) {
            vb_i32 m = vb_mark();
            smod *md = eng_mod(e, iname(vb_stoutf8(x.u.s)));
            vb_release(m);
            if (!md) { vb_raise(9); return vb_v_empty(); }
            return robj(mod_object(md));
        }
        vb_i32 i = vb_v2l(x);
        if (vb_errpend) return vb_v_empty();
        if (i < 1 || i > e->nmods) { vb_raise(9); return vb_v_empty(); }
        return robj(mod_object(e->mods[i - 1]));
    }
    if (!strcmp(name, "add")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vb_i32 m = vb_mark();
        char *nm = strdup(vb_stoutf8(vb_v2s(argv[0])));
        vb_release(m);
        if (eng_mod(e, iname(nm))) { free(nm); sc_raise(E_INVARG_HR, "An object with the given name has already been added."); return vb_v_empty(); }
        smod *md = mod_new(e, nm);
        free(nm);
        return robj(mod_object(md));
    }
    if (!strcmp(name, "_newenum")) return robj(o);
    *found = 0;
    return vb_v_empty();
}
SC_HELPED(mods_member)
static const vb_class cls_mods = { "Modules", sizeof(sref2), 0, 0, 0, 0, 0, "item", mods_count, mods_item, 0, mods_member_h };

/* ScriptControl */
static void eng_reset(seng *e)
{
    for (int i = 0; i < e->nmods; i++) {
        smod *m = e->mods[i];
        if (m->obj) ((sref2 *)m->obj)->m = 0;
        if (m->codeobj) ((sref2 *)m->codeobj)->m = 0;
        if (m->procsobj) ((sref2 *)m->procsobj)->m = 0;
        mod_free(m);
    }
    free(e->mods); e->mods = 0; e->nmods = 0;
    for (int i = 0; i < e->nobjs; i++) { if (e->objs[i].o) vb_orelease(e->objs[i].o); free(e->objs[i].text); }
    free(e->objs); e->objs = 0; e->nobjs = 0;
    js_drop(e);
    mod_new(e, "Global");
    e->state = 0;
}
static void sc_init(vbobj o)
{
    seng *e = (seng *)o;
    e->language = dupz("");
    e->allowui = 1; e->timeout = 10000;
    eng_clear_error(e);
    mod_new(e, "Global");
}
static void sc_clear(vbobj o)
{
    seng *e = (seng *)o;
    eng_reset(e);
    smod *g = e->nmods ? e->mods[0] : 0;
    if (g) { if (g->obj) ((sref2 *)g->obj)->m = 0; mod_free(g); }
    free(e->mods); e->mods = 0; e->nmods = 0;
    js_drop(e);
    if (e->errobj) { ((sref2 *)e->errobj)->e = 0; vb_orelease(e->errobj); }
    if (e->modsobj) { ((sref2 *)e->modsobj)->e = 0; vb_orelease(e->modsobj); }
    free(e->language); free(e->esrc); free(e->edesc); free(e->ehelp); free(e->etext);
}
static vbvar sc_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    seng *e = (seng *)vb_oid(o);
    int set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    *found = 1;
    if (!strcmp(name, "language")) {
        if (!set) return strv(e->language);
        vb_i32 m = vb_mark();
        char *l = strdup(vb_stoutf8(vb_v2s(val)));
        vb_release(m);
        int js = js_lang(l);
        if (strcasecmp(l, "vbscript") && strcasecmp(l, "vbs") && !js) {
            free(l);
            sc_raise(380, "A script engine for the specified language can not be created.");
            return vb_v_empty();
        }
        if (e->lang_ok) eng_reset(e);
        free(e->language); e->language = l; e->lang_ok = 1; e->isjs = js;
        return vb_v_empty();
    }
    if (!strcmp(name, "allowui")) { if (set) { e->allowui = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(e->allowui ? -1 : 0); }
    if (!strcmp(name, "usesafesubset")) { if (set) { e->safe = vb_v2bool(val) != 0; return vb_v_empty(); } return vb_v_bool(e->safe ? -1 : 0); }
    if (!strcmp(name, "timeout")) {
        if (set) { vb_i32 t = vb_v2l(val); if (t < -1) { vb_raise(380); return vb_v_empty(); } e->timeout = t; return vb_v_empty(); }
        return vb_v_l(e->timeout);
    }
    if (!strcmp(name, "sitehwnd")) { if (set) { e->sitehwnd = vb_v2l(val); return vb_v_empty(); } return vb_v_l(e->sitehwnd); }
    if (!strcmp(name, "error")) {
        if (!e->errobj) { sref2 *r = (sref2 *)vb_onew(&cls_err); r->e = e; e->errobj = (vbobj)r; vb_oaddref(e->errobj); }
        return robj(e->errobj);
    }
    if (!strcmp(name, "aboutbox") || !strcmp(name, "_aboutbox")) return vb_v_empty();
    if (!e->lang_ok) { begin(e); return vb_v_empty(); }
    if (!strcmp(name, "state")) {
        if (set) { vb_i32 st = vb_v2l(val); if (st < 0 || st > 1) { vb_raise(380); return vb_v_empty(); } e->state = st; return vb_v_empty(); }
        return vb_v_l(e->state);
    }
    if (!strcmp(name, "modules")) {
        if (!e->modsobj) { sref2 *r = (sref2 *)vb_onew(&cls_mods); r->e = e; e->modsobj = (vbobj)r; vb_oaddref(e->modsobj); }
        if (argc && !set) return vb_late_o(e->modsobj, "item", VBM_GET, argc, argv);
        return robj(e->modsobj);
    }
    if (!strcmp(name, "procedures")) {
        if (argc && !set) return vb_late_o(mod_procs(global_mod(e)), "item", VBM_GET, argc, argv);
        return robj(mod_procs(global_mod(e)));
    }
    if (!strcmp(name, "codeobject")) {
        if (e->isjs) { jctx *J = js_get(e); return vb_v_obj(js_wrap(J, J->global)); }   /* (JScriptTypeInfo) */
        return robj(mod_code(global_mod(e)));
    }
    vb_i32 mk = vb_mark();
    if (!strcmp(name, "addcode") || !strcmp(name, "executestatement")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *c = strdup(vb_stoutf8(vb_v2s(argv[0])));
        vb_release(mk);
        add_code(e, global_mod(e), c);
        free(c);
        return vb_v_empty();
    }
    if (!strcmp(name, "eval")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        char *c = strdup(vb_stoutf8(vb_v2s(argv[0])));
        vb_release(mk);
        vbvar v = eval_code(e, global_mod(e), c);
        free(c);
        return v;
    }
    vb_release(mk);
    if (!strcmp(name, "run")) return run_named(e, global_mod(e), argc, argv);
    if (!strcmp(name, "addobject")) {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        mk = vb_mark();
        char *nm = strdup(vb_stoutf8(vb_v2s(argv[0])));
        vb_release(mk);
        vbobj ob = vb_v2obj(argv[1]);
        if (vb_errpend) { free(nm); return vb_v_empty(); }
        const char *in = iname(nm);
        if (eng_obj(e, in) || !*nm) { free(nm); sc_raise(E_INVARG_HR, "An object with the given name has already been added."); return vb_v_empty(); }
        e->objs = (sobjent *)realloc(e->objs, sizeof(sobjent) * (size_t)(e->nobjs + 1));
        sobjent *x = &e->objs[e->nobjs++];
        x->name = in; x->text = nm; x->o = vb_oid(ob); x->members = argc > 2 && !vb_ismissing(argv[2]) && vb_v2bool(argv[2]) != 0;
        if (x->o) vb_oaddref(x->o);
        return vb_v_empty();
    }
    if (!strcmp(name, "reset")) { eng_reset(e); eng_clear_error(e); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}
SC_HELPED(sc_member)
static const vb_class cls_sc = { "ScriptControl", sizeof(seng), sc_init, 0, sc_clear, 0, 0, 0, 0, 0, 0, sc_member_h };

/* the class of New MSScriptControl.ScriptControl (cgen OWN_COCLASSES), CreateObject of its ProgID */
const vb_class *vb_vbs_sc_class(void) { return &cls_sc; }
const vb_class *vb_vbs_progid(const char *low)
{
    if (strcmp(low, "msscriptcontrol.scriptcontrol")) return 0;
#if defined(_WIN32) && !defined(_WIN64)
    {                                           /* 32-bit Windows: Microsoft's msscript.ocx, as VB6 */
        const char *m = getenv("LINBASIC_SCRIPT");
        if (!m || strcmp(m, "native")) return 0;
    }
#endif
    return &cls_sc;
}
/* a ScriptControl control of a form (forms runtime): Language VBScript, as the control of msscript.ocx has it */
vbobj vb_vbs_new_control(const char *language, vb_i32 allowui, vb_i32 timeout, vb_i32 safe)
{
    seng *e = (seng *)vb_onew(&cls_sc);
    vb_oaddref(&e->h);
    free(e->language);
    e->language = dupz(language && *language ? language : "VBScript");
    e->isjs = js_lang(e->language);
    e->lang_ok = !strcasecmp(e->language, "vbscript") || e->isjs;
    e->allowui = allowui; e->timeout = timeout; e->safe = safe;
    return &e->h;
}

/* an object of this file (x As MSScriptControl.ScriptControl / Module / Procedure / Error: dll.c vb_com_as) */
int vb_vbs_ours(vbobj o)
{
    const vb_class *c = o ? o->cls : 0;
    return c && (c == &cls_sc || c == &cls_mods || c == &cls_mod || c == &cls_procs || c == &cls_procobj || c == &cls_err ||
                 c == &cls_code);
}
