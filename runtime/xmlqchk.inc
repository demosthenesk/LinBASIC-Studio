/* xmlqchk.inc (included by xml.c) - the syntax of a query of selectNodes / selectSingleNode as MSXML checks it, and
 * the error it gives for one it refuses: msxml3.dll's XSL patterns (QC_XSL), msxml3.dll's XPath (QC_X3) and
 * msxml6.dll's XPath (QC_X6) parse a query each in their own way - which token they stop at, what they expected
 * ("Expected token ']' found 'eof'.", "NodeTest expected here.", "Expression expected.", "Unknown method.", "Invalid
 * axes name.", "Expression does not return a DOM node." / "Expression must evaluate to a node-set.", "A string literal
 * was not closed.", "Unexpected character in query string." ...) and the part of the query the text marks (-->...<--).
 * The rules were measured with VB6 and Microsoft's MSXML on Win7-32 (VB-TESTS/DEV-COM438b/xmlq: 108 queries in each
 * of the three, tests/com/c_xmlq). A query this accepts is evaluated by xml.c's own engine (select_nodes).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <setjmp.h>

enum { QC_XSL, QC_X3, QC_X6 };
enum { QT_EOF, QT_NAME, QT_NUM, QT_STR, QT_OP, QT_UNK };
enum { QK_NODE, QK_OTHER, QK_EMPTY };
typedef struct {
    const char *q; int n, i, d;
    int tk, tb, te;                             /* the current token: kind, its bytes */
    int pk, pb, pe;                             /* the one before it (QT_EOF at the start) */
    jmp_buf jb;
    char msg[300]; int eb, ee, echo;            /* the error */
    const char *selns;
} qchk;

static void qc_fail(qchk *C, const char *msg, int b, int e)
{
    snprintf(C->msg, sizeof C->msg, "%s", msg);
    C->eb = b; C->ee = e; C->echo = 1;
    longjmp(C->jb, 1);
}
static int qc_ncs(unsigned char c) { return isalpha(c) || c == '_' || c >= 0x80; }
static int qc_ncc(unsigned char c) { return qc_ncs(c) || isdigit(c) || c == '.' || c == '-'; }
static const char *qc_kname(qchk *C, int k, int b, int e, char *buf)
{
    switch (k) {
    case QT_EOF: return C->d == QC_X6 ? "EOF" : "eof";
    case QT_NAME: return "NAME";
    case QT_NUM: return "NUMBER";
    case QT_STR: return "STRING";
    case QT_UNK: return "unknown";
    default: snprintf(buf, 64, "%.*s", e - b, C->q + b); return buf;
    }
}
static void qc_lex(qchk *C);
static void qc_lexat(qchk *C, int i) { C->i = i; qc_lex(C); }
static const char *qc_prevname(qchk *C, char *buf) { return qc_kname(C, C->pk, C->pb, C->pe, buf); }
static void qc_tok(qchk *C, int k, int b, int e) { C->tk = k; C->tb = b; C->te = e; C->i = e; }
static void qc_lex(qchk *C)
{
    const char *q = C->q; int n = C->n, i = C->i;
    while (i < n && (q[i] == ' ' || q[i] == '\t' || q[i] == '\r' || q[i] == '\n')) i++;
    int b = i;
    if (i >= n) { qc_tok(C, QT_EOF, b, b); return; }
    unsigned char c = (unsigned char)q[i];
    if (qc_ncs(c)) {
        int j = i + 1;
        while (j < n && qc_ncc((unsigned char)q[j])) j++;
        if (j + 1 < n && q[j] == ':' && (qc_ncs((unsigned char)q[j + 1]) || q[j + 1] == '*')) {
            if (q[j + 1] == '*') j += 2;
            else { j += 2; while (j < n && qc_ncc((unsigned char)q[j])) j++; }
        }
        qc_tok(C, QT_NAME, b, j); return;
    }
    if (isdigit(c) || (c == '.' && i + 1 < n && isdigit((unsigned char)q[i + 1]) && C->d != QC_XSL)) {
        int j = i;
        while (j < n && isdigit((unsigned char)q[j])) j++;
        if (j < n && q[j] == '.') { j++; while (j < n && isdigit((unsigned char)q[j])) j++; }
        if (C->d == QC_XSL && j + 1 < n && (q[j] == 'e' || q[j] == 'E') &&   /* (XSL patterns: 1e3) */
            (isdigit((unsigned char)q[j + 1]) || ((q[j + 1] == '+' || q[j + 1] == '-') && j + 2 < n && isdigit((unsigned char)q[j + 2])))) {
            j += 2;
            while (j < n && isdigit((unsigned char)q[j])) j++;
        }
        qc_tok(C, QT_NUM, b, j); return;
    }
    if (c == '\'' || c == '"') {
        int j = i + 1;
        while (j < n && q[j] != (char)c) j++;
        if (j >= n) qc_fail(C, "A string literal was not closed.", b, n);
        qc_tok(C, QT_STR, b, j + 1); return;
    }
    if (i + 1 < n) {
        char t[3] = { (char)c, q[i + 1], 0 };
        if (!strcmp(t, "//") || !strcmp(t, "..") || !strcmp(t, "!=") || !strcmp(t, "<=") || !strcmp(t, ">=") ||
            (!strcmp(t, "||") && C->d == QC_XSL) || (!strcmp(t, "::") && C->d != QC_XSL)) { qc_tok(C, QT_OP, b, b + 2); return; }
    }
    if (c == '&') {
        if (C->d == QC_XSL && i + 1 < n && q[i + 1] == '&') { qc_tok(C, QT_OP, b, b + 2); return; }
        if (C->d == QC_XSL) {                   /* (MSXML names the token before it) */
            char m[100], kb[64];
            snprintf(m, sizeof m, "Expected token '&&' found '%s'.", qc_prevname(C, kb));
            qc_fail(C, m, b, b + 1);
        }
        qc_fail(C, "Unexpected character in query string.", b, b + 1);
    }
    if (c == '$' && C->d == QC_XSL) {           /* $eq$ ... */
        int j = i + 1;
        while (j < n && qc_ncc((unsigned char)q[j])) j++;
        if (j < n && q[j] == '$') {             /* an operator it knows, else a NAME */
            static const char *ops[] = { "and", "or", "not", "eq", "ieq", "ne", "ine", "lt", "ilt", "le", "ile", "gt", "igt",
                                         "ge", "ige", "all", "any" };
            int known = 0;
            for (size_t k = 0; k < sizeof ops / sizeof *ops; k++)
                if ((int)strlen(ops[k]) == j - i - 1 && !memcmp(q + i + 1, ops[k], strlen(ops[k]))) known = 1;
            qc_tok(C, known ? QT_OP : QT_NAME, b, j + 1); return;
        }
        char m[100], kb[64];
        snprintf(m, sizeof m, "Expected token '$' found '%s'.", qc_prevname(C, kb));
        qc_fail(C, m, b, j);
    }
    if (strchr("/.[]()@,|=<>+-*:!$", (char)c)) { qc_tok(C, QT_OP, b, b + 1); return; }
    if (c == '#' && C->d != QC_X6) { qc_tok(C, QT_UNK, b, b + 1); return; }
    qc_fail(C, "Unexpected character in query string.", b, b + 1);
}
static void qc_next(qchk *C) { C->pk = C->tk; C->pb = C->tb; C->pe = C->te; qc_lexat(C, C->te); }
static int qc_is(qchk *C, const char *t) { return C->tk == QT_OP && (int)strlen(t) == C->te - C->tb && !memcmp(C->q + C->tb, t, strlen(t)); }
static int qc_word(qchk *C, const char *w) { return C->tk == QT_NAME && (int)strlen(w) == C->te - C->tb && !memcmp(C->q + C->tb, w, strlen(w)); }
static int qc_paren_after(qchk *C)              /* a "(" after the current token (white space between) */
{
    int j = C->te;
    while (j < C->n && (C->q[j] == ' ' || C->q[j] == '\t' || C->q[j] == '\r' || C->q[j] == '\n')) j++;
    return j < C->n && C->q[j] == '(';
}
static int qc_after_is(qchk *C, const char *t)
{
    int j = C->te;
    while (j < C->n && (C->q[j] == ' ' || C->q[j] == '\t' || C->q[j] == '\r' || C->q[j] == '\n')) j++;
    return !strncmp(C->q + j, t, strlen(t));
}
static void qc_expected(qchk *C, const char *what)
{
    char m[160], kb[64];
    snprintf(m, sizeof m, "Expected token '%s' found '%s'.", what, qc_kname(C, C->tk, C->tb, C->te, kb));
    qc_fail(C, m, C->tb, C->te);
}
static void qc_expect(qchk *C, const char *t) { if (!qc_is(C, t)) qc_expected(C, t); qc_next(C); }
static const char *qc_typemsg(qchk *C)
{
    return C->d == QC_X6 ? "Expression must evaluate to a node-set." : "Expression does not return a DOM node.";
}
static int qc_name_is(qchk *C, int b, int e, const char *w) { return (int)strlen(w) == e - b && !memcmp(C->q + b, w, strlen(w)); }

/* ---- XPath (msxml3, msxml6) */
static int qc_expr(qchk *C);
static const struct { const char *n; int mn, mx; } qc_funcs[] = {
    { "last", 0, 0 }, { "position", 0, 0 }, { "count", 1, 1 }, { "id", 1, 1 }, { "local-name", 0, 1 }, { "namespace-uri", 0, 1 },
    { "name", 0, 1 }, { "string", 0, 1 }, { "concat", 2, 99 }, { "starts-with", 2, 2 }, { "contains", 2, 2 },
    { "substring-before", 2, 2 }, { "substring-after", 2, 2 }, { "substring", 2, 3 }, { "string-length", 0, 1 },
    { "normalize-space", 0, 1 }, { "translate", 3, 3 }, { "boolean", 1, 1 }, { "not", 1, 1 }, { "true", 0, 0 },
    { "false", 0, 0 }, { "lang", 1, 1 }, { "number", 0, 1 }, { "sum", 1, 1 }, { "floor", 1, 1 }, { "ceiling", 1, 1 },
    { "round", 1, 1 } };
static int qc_func(qchk *C, int b, int e)
{
    for (size_t k = 0; k < sizeof qc_funcs / sizeof *qc_funcs; k++) if (qc_name_is(C, b, e, qc_funcs[k].n)) return (int)k;
    if (memchr(C->q + b, ':', (size_t)(e - b))) return 1000;   /* (a function of a namespace: ms:string-compare ...) */
    return -1;
}
static int qc_nodetype(qchk *C, int b, int e)
{
    return qc_name_is(C, b, e, "node") || qc_name_is(C, b, e, "text") || qc_name_is(C, b, e, "comment") ||
           qc_name_is(C, b, e, "processing-instruction");
}
static int qc_path_start(qchk *C)
{
    if (C->tk == QT_NAME || C->tk == QT_NUM || C->tk == QT_STR) return 1;
    return qc_is(C, "/") || qc_is(C, "//") || qc_is(C, ".") || qc_is(C, "..") || qc_is(C, "@") || qc_is(C, "*") ||
           qc_is(C, "(") || qc_is(C, "$");
}
static int qc_step_start(qchk *C)
{
    if (C->tk == QT_NAME) return qc_paren_after(C) ? qc_nodetype(C, C->tb, C->te) : 1;
    return qc_is(C, ".") || qc_is(C, "..") || qc_is(C, "@") || qc_is(C, "*");
}
/* XPath: a prefix must be declared in SelectionNamespaces (msxml3.dll's text has no query; msxml6.dll's of a function
   marks the call) */
static void qc_prefix_at(qchk *C, int b, int e, int echo_e)
{
    const char *c = memchr(C->q + b, ':', (size_t)(e - b));
    if (!c) return;
    char pat[300];
    snprintf(pat, sizeof pat, "xmlns:%.*s=", (int)(c - (C->q + b)), C->q + b);
    if (C->selns && strstr(C->selns, pat)) return;
    if (c - (C->q + b) == 3 && !memcmp(C->q + b, "xml", 3)) return;
    char m[300];
    snprintf(m, sizeof m, "Reference to undeclared namespace prefix: '%.*s'.", (int)(c - (C->q + b)), C->q + b);
    if (echo_e >= 0) qc_fail(C, m, b, echo_e);
    snprintf(C->msg, sizeof C->msg, "%s", m);
    C->echo = 0;
    longjmp(C->jb, 1);
}
static void qc_prefix(qchk *C) { qc_prefix_at(C, C->tb, C->te, -1); }
static void qc_nodetest(qchk *C)
{
    if (qc_is(C, "*")) { qc_next(C); return; }
    if (C->tk == QT_NAME) {
        if (qc_paren_after(C)) {
            if (!qc_nodetype(C, C->tb, C->te)) qc_fail(C, "NodeTest expected here.", C->tb, C->te);
            int pi = qc_name_is(C, C->tb, C->te, "processing-instruction");
            qc_next(C); qc_next(C);
            if (pi && C->tk == QT_STR) qc_next(C);
            qc_expect(C, ")");
            return;
        }
        qc_prefix(C);
        qc_next(C);
        return;
    }
    qc_fail(C, "NodeTest expected here.", C->tb, C->te);
}
static void qc_step(qchk *C)
{
    if (qc_is(C, ".") || qc_is(C, "..")) { qc_next(C); return; }
    if (qc_is(C, "@")) { qc_next(C); qc_nodetest(C); }
    else if (C->tk == QT_NAME && qc_after_is(C, "::")) {
        static const char *axes[] = { "ancestor", "ancestor-or-self", "attribute", "child", "descendant", "descendant-or-self",
                                      "following", "following-sibling", "namespace", "parent", "preceding", "preceding-sibling", "self" };
        int ok = 0;
        for (size_t k = 0; k < sizeof axes / sizeof *axes; k++) if (qc_name_is(C, C->tb, C->te, axes[k])) ok = 1;
        if (!ok) qc_fail(C, "Invalid axes name.", C->tb, C->te);
        qc_next(C); qc_next(C);
        qc_nodetest(C);
    } else qc_nodetest(C);
    while (qc_is(C, "[")) { qc_next(C); qc_expr(C); qc_expect(C, "]"); }
}
static void qc_relpath(qchk *C) { while (qc_is(C, "/") || qc_is(C, "//")) { qc_next(C); qc_step(C); } }
static int qc_primary(qchk *C)
{
    int b = C->tb, e = C->te;
    if (C->tk == QT_NUM || C->tk == QT_STR) { qc_next(C); return QK_OTHER; }
    if (qc_is(C, "(")) { qc_next(C); int k = qc_expr(C); qc_expect(C, ")"); return k; }
    if (qc_is(C, "$")) {
        qc_next(C);
        if (C->tk == QT_NAME)
            qc_fail(C, C->d == QC_X6 ? "Variables may not be used within this expression." : "Error trying to resolve the variable.", b, C->te);
        qc_fail(C, "Expression expected.", C->tb, C->te);
    }
    if (C->tk == QT_NAME) {                     /* a function */
        int f = qc_func(C, b, e), mx = f >= 0 && f < 1000 ? qc_funcs[f].mx : 99, nargs = 0;
        qc_next(C); qc_next(C);
        int ab = C->tb;
        if (!qc_is(C, ")"))
            for (;;) {
                qc_expr(C); nargs++;
                if (C->d == QC_X3 && f >= 0 && f < 1000 && nargs >= mx) break;
                if (qc_is(C, ",")) { qc_next(C); continue; }
                break;
            }
        qc_expect(C, ")");
        if (f == 1000) qc_prefix_at(C, b, e, C->d == QC_X6 ? C->tb : -1);
        if (f < 0) qc_fail(C, "Unknown method.", b, C->tb);
        if (f < 1000 && (nargs < qc_funcs[f].mn || nargs > qc_funcs[f].mx))   /* (msxml3.dll marks the arguments) */
            qc_fail(C, "Invalid number of arguments.", C->d == QC_X6 ? b : ab, C->tb);
        return f < 1000 && !strcmp(qc_funcs[f].n, "id") ? QK_NODE : QK_OTHER;
    }
    qc_fail(C, "Expression expected.", b, e);
    return QK_OTHER;
}
static int qc_filter(qchk *C)
{
    int b = C->tb, k = qc_primary(C);
    while (qc_is(C, "[")) {
        if (k != QK_NODE) { if (C->d == QC_X6) qc_fail(C, qc_typemsg(C), b, C->tb); qc_fail(C, qc_typemsg(C), C->tb, C->te); }
        qc_next(C); qc_expr(C); qc_expect(C, "]");
    }
    return k;
}
static int qc_path(qchk *C)
{
    if (qc_is(C, "/")) { qc_next(C); if (qc_step_start(C)) { qc_step(C); qc_relpath(C); } return QK_NODE; }
    if (qc_is(C, "//")) { qc_next(C); qc_step(C); qc_relpath(C); return QK_NODE; }
    if (qc_step_start(C)) { qc_step(C); qc_relpath(C); return QK_NODE; }
    int k = qc_filter(C);
    if (qc_is(C, "/") || qc_is(C, "//")) { qc_relpath(C); return QK_NODE; }
    return k;
}
static int qc_unionx(qchk *C)
{
    if (!qc_path_start(C)) qc_fail(C, "Expression expected.", C->tb, C->te);
    int k = qc_path(C);
    while (qc_is(C, "|")) {
        qc_next(C);
        if (!qc_path_start(C)) qc_fail(C, qc_typemsg(C), C->tb, C->te);
        qc_path(C); k = QK_NODE;
    }
    return k;
}
static int qc_unx(qchk *C) { if (qc_is(C, "-")) { qc_next(C); qc_unx(C); return QK_OTHER; } return qc_unionx(C); }
static int qc_mulx(qchk *C)
{
    int k = qc_unx(C);
    while (qc_is(C, "*") || qc_word(C, "div") || qc_word(C, "mod")) { qc_next(C); qc_unx(C); k = QK_OTHER; }
    return k;
}
static int qc_addx(qchk *C)
{
    int k = qc_mulx(C);
    while (qc_is(C, "+") || qc_is(C, "-")) { qc_next(C); qc_mulx(C); k = QK_OTHER; }
    return k;
}
static int qc_relx(qchk *C)
{
    int k = qc_addx(C);
    while (qc_is(C, "<") || qc_is(C, ">") || qc_is(C, "<=") || qc_is(C, ">=")) { qc_next(C); qc_addx(C); k = QK_OTHER; }
    return k;
}
static int qc_eqx(qchk *C)
{
    int k = qc_relx(C);
    while (qc_is(C, "=") || qc_is(C, "!=")) { qc_next(C); qc_relx(C); k = QK_OTHER; }
    return k;
}
static int qc_andx(qchk *C)
{
    int k = qc_eqx(C);
    while (qc_word(C, "and")) { qc_next(C); qc_eqx(C); k = QK_OTHER; }
    return k;
}
static int qc_xexpr(qchk *C)
{
    int k = qc_andx(C);
    while (qc_word(C, "or")) { qc_next(C); qc_andx(C); k = QK_OTHER; }
    return k;
}

/* ---- XSL patterns (msxml3) */
static int qc_sexpr(qchk *C);
static void qc_sbad(qchk *C)
{
    char m[160];
    snprintf(m, sizeof m, "Unexpected token '%.*s'.", C->te - C->tb, C->q + C->tb);
    qc_fail(C, m, C->tb, C->te);
}
static int qc_sstep_start(qchk *C) { return C->tk == QT_NAME || qc_is(C, ".") || qc_is(C, "..") || qc_is(C, "@") || qc_is(C, "*"); }
static void qc_spreds(qchk *C)
{
    while (qc_is(C, "[")) {
        qc_next(C);
        if (qc_is(C, "]")) qc_sbad(C);
        if (C->tk != QT_EOF) qc_sexpr(C);
        qc_expect(C, "]");
    }
}
/* a method of XSL patterns: its arguments (0 none, 1 one, 2 one or none) and what it gives; an unknown one is an error
   after the token that follows its "(" */
static int qc_smethod(qchk *C)
{
    static const struct { const char *n; int args, kind; } m[] = {
        { "text", 0, QK_NODE }, { "node", 0, QK_NODE }, { "comment", 0, QK_NODE }, { "pi", 2, QK_NODE }, { "end", 0, QK_OTHER },
        { "index", 0, QK_OTHER }, { "nodeName", 0, QK_OTHER }, { "nodeType", 0, QK_OTHER }, { "nodeTypeString", 0, QK_OTHER },
        { "value", 0, QK_OTHER }, { "date", 1, QK_OTHER }, { "id", 1, QK_NODE }, { "ancestor", 1, QK_NODE },
        { "element", 2, QK_NODE }, { "attribute", 2, QK_NODE }, { "cdata", 0, QK_NODE }, { "textnode", 0, QK_NODE },
        { "string", 1, QK_NODE }, { "number", 1, QK_OTHER }, { "not", 1, QK_OTHER } };
    int b = C->tb, e = C->te;
    qc_next(C); qc_next(C);
    for (size_t k = 0; k < sizeof m / sizeof *m; k++)
        if (qc_name_is(C, b, e, m[k].n)) {
            if (m[k].args == 1 || (m[k].args == 2 && !qc_is(C, ")"))) qc_sexpr(C);
            qc_expect(C, ")");
            return m[k].kind;
        }
    if (C->tk != QT_EOF) qc_next(C);
    qc_fail(C, "Unknown method.", b, C->tb);
    return QK_OTHER;
}
static int qc_sstep(qchk *C)
{
    if (qc_is(C, ".") || qc_is(C, "..")) qc_next(C);
    else if (qc_is(C, "@")) {
        qc_next(C);
        if (qc_is(C, "*") || C->tk == QT_NAME) qc_next(C); else qc_expected(C, "NAME");
    } else if (qc_is(C, "*")) qc_next(C);
    else if (C->tk == QT_NAME) {
        if (qc_paren_after(C)) { int k = qc_smethod(C); qc_spreds(C); return k; }
        qc_next(C);
    }
    qc_spreds(C);
    while (qc_is(C, "!")) {
        qc_next(C);
        if (C->tk != QT_NAME) qc_expected(C, "NAME");
        qc_smethod(C); qc_spreds(C);
    }
    return QK_NODE;
}
static void qc_srel(qchk *C)
{
    while (qc_is(C, "/") || qc_is(C, "//")) {
        int dbl = qc_is(C, "//");
        qc_next(C);
        if (qc_is(C, "..")) qc_fail(C, ".. may not appear to the right of / or // or be used with |.", C->tb, C->te);
        if (qc_sstep_start(C)) { qc_sstep(C); continue; }
        if (C->tk == QT_EOF) { if (dbl) return; qc_fail(C, qc_typemsg(C), C->tb, C->tb); }
        qc_sbad(C);
    }
}
static int qc_spath(qchk *C)
{
    if (qc_is(C, "/")) {
        qc_next(C);
        if (qc_sstep_start(C)) { qc_sstep(C); qc_srel(C); return QK_NODE; }
        if (C->tk == QT_EOF || qc_is(C, "|")) return QK_NODE;
        qc_sbad(C);
    }
    if (qc_is(C, "//")) {
        qc_next(C);
        if (qc_sstep_start(C)) { qc_sstep(C); qc_srel(C); return QK_NODE; }
        if (C->tk == QT_EOF) return QK_NODE;
        qc_sbad(C);
    }
    if (qc_sstep_start(C)) { int k = qc_sstep(C); qc_srel(C); return k; }
    int b = C->tb;
    if (C->tk == QT_NUM || C->tk == QT_STR) {
        qc_next(C);
        if (qc_is(C, "[")) qc_fail(C, qc_typemsg(C), b, C->te);
        return QK_OTHER;
    }
    if (qc_is(C, "(")) {
        qc_next(C);
        int k = C->tk == QT_EOF || qc_is(C, ")") ? QK_EMPTY : qc_sexpr(C);
        if (!qc_is(C, ")") && C->tk != QT_EOF) qc_expected(C, ")");
        if (k != QK_NODE) qc_fail(C, qc_typemsg(C), b, C->tb);
        qc_expect(C, ")");
        qc_spreds(C); qc_srel(C);
        return k;
    }
    if (C->tk == QT_EOF) return QK_EMPTY;
    qc_sbad(C);
    return QK_OTHER;
}
static int qc_sisop(qchk *C)
{
    if (C->tk == QT_OP) {
        if (qc_is(C, "=") || qc_is(C, "!=") || qc_is(C, "<") || qc_is(C, ">") || qc_is(C, "<=") || qc_is(C, ">=") ||
            qc_is(C, "&&") || qc_is(C, "||")) return 1;
        return C->te - C->tb > 2 && C->q[C->tb] == '$';
    }
    return qc_word(C, "and") || qc_word(C, "or");
}
static int qc_sval(qchk *C)
{
    if (qc_is(C, "$not$")) qc_next(C);
    if (qc_is(C, "-")) { qc_next(C); if (C->tk != QT_NUM) qc_expected(C, "NUMBER"); }
    if (C->tk == QT_NUM || C->tk == QT_STR) { qc_next(C); return QK_OTHER; }
    if (C->tk == QT_EOF) return QK_EMPTY;
    if (qc_is(C, "(") || qc_is(C, "/") || qc_is(C, "//") || qc_sstep_start(C)) {
        int k = qc_spath(C);
        while (qc_is(C, "|")) { qc_next(C); qc_spath(C); }
        return k;
    }
    qc_sbad(C);
    return QK_OTHER;
}
static int qc_sexpr(qchk *C)
{
    int k = qc_sval(C);
    while (qc_sisop(C)) { qc_next(C); qc_sval(C); k = QK_OTHER; }
    return k;
}
static int qc_expr(qchk *C) { return C->d == QC_XSL ? qc_sexpr(C) : qc_xexpr(C); }

/* ---- the query: a union of paths */
static void qc_operand(qchk *C, int opb, int *k, int *b, int *e)
{
    *b = C->tb;
    if (C->d == QC_XSL) {
        if (C->tk == QT_EOF || (qc_is(C, "|") && opb >= 0)) { *k = QK_EMPTY; *b = opb >= 0 ? opb : C->tb; *e = C->tb; return; }
        if (qc_is(C, "..") && opb >= 0) qc_fail(C, ".. may not appear to the right of / or // or be used with |.", C->tb, C->te);
        *k = qc_spath(C);
        if (opb >= 0 && *k != QK_NODE) *b = opb;
        *e = C->tb;
        return;
    }
    if (!qc_path_start(C)) {
        if (C->d == QC_X6 && opb >= 0 && C->tk == QT_EOF) qc_fail(C, "Unexpected token 'EOF'.", *b, *b);
        if (C->d == QC_X6 && C->tk != QT_EOF) { qc_next(C); qc_fail(C, qc_typemsg(C), *b, C->tb); }
        *k = QK_EMPTY; *e = C->te;
        if (C->d == QC_X6) qc_fail(C, qc_typemsg(C), *b, *e);
        return;
    }
    *k = qc_path(C);
    *e = C->tb;
    if (C->d == QC_X6 && *k != QK_NODE) qc_fail(C, qc_typemsg(C), *b, *e);
}
/* 0: the query is one MSXML accepts; else the text of MSXML's error in *out (malloc'd: the reason, a line break and
   the query with -->...<-- round the part at fault, as MSXML writes it) */
static int qc_check(const char *q, int dialect, const char *selns, char **out)
{
    qchk C; memset(&C, 0, sizeof C);
    C.q = q; C.n = (int)strlen(q); C.d = dialect; C.selns = selns;
    int ks[64], bs[64], es[64], nops = 0;
    if (setjmp(C.jb)) {
        sb b = { 0 };
        sb_add(&b, C.msg); sb_add(&b, "\r\n");
        if (C.echo) {
            sb_add(&b, "\n");
            sb_addn(&b, q, C.eb);
            if (C.ee > C.eb) { sb_add(&b, "-->"); sb_addn(&b, q + C.eb, C.ee - C.eb); }
            sb_add(&b, "<--"); sb_add(&b, q + C.ee);
        }
        *out = sdup(sb_str(&b)); sb_free(&b);
        return 1;
    }
    C.pk = QT_EOF;
    qc_lexat(&C, 0);
    qc_operand(&C, -1, &ks[0], &bs[0], &es[0]); nops = 1;
    if (qc_is(&C, "|") && C.d != QC_X6) es[0] = C.te;   /* (an operand before "|": its part ends after the "|") */
    while (qc_is(&C, "|")) {
        int ob = C.tb;
        qc_next(&C);
        int k, b, e;
        qc_operand(&C, ob, &k, &b, &e);
        if (qc_is(&C, "|") && C.d != QC_X6) e = C.te;
        if (nops < 64) { ks[nops] = k; bs[nops] = b; es[nops] = e; nops++; }
    }
    if (C.tk != QT_EOF) qc_expected(&C, C.d == QC_X6 ? "EOF" : "eof");
    if (C.d != QC_X6)
        for (int k = 0; k < nops; k++) if (ks[k] != QK_NODE) qc_fail(&C, qc_typemsg(&C), bs[k], es[k]);
    return 0;
}
