/* adostream.inc - ADODB.Stream (part of ado.c; Phase 58: wqweto's VBD3D11 tutorials 9 and 10 read their files
 * with CreateObject("ADODB.Stream")). Text in the character sets of Windows (ADO's names: Unicode, utf-8, us-ascii,
 * iso-8859-1, Windows-125x and the code pages of intl.c, with the best fit of WideCharToMultiByte), binary data, the
 * files, the lines; what ADO 6.1 of Windows 7 does, VB6 oracle VB-TESTS/DEV-58/adostm (tests/db/d_adostm):
 * the BOM of utf-8 / Unicode written at Position 0 and skipped when read there, LoadFromFile giving the stream that
 * BOM when the file has none, an odd byte of Unicode dropped, Position past the end the provider's E_INVALIDARG ...
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#define SRC_STM "ADODB.Stream"
enum { CS_ANSI = 0, CS_UTF8, CS_UNICODE, CS_ASCII, CS_LATIN1 };
typedef struct astm {
    vbobjh h;
    int state, type, mode, sep;                 /* type: adTypeBinary 1, adTypeText 2; sep: adCRLF -1, adLF 10, adCR 13 */
    char charset[64];                           /* (as the program gave it; "Unicode" for its names) */
    int cs, cp;                                 /* CS_..., the code page of CS_ANSI */
    unsigned char *d;
    long n, cap, pos;
} astm;

static vbvar bytes_var_stm(const unsigned char *p, int n)
{
    vbarr a = { 0 };
    if (n > 0) { vb_adim(&a, 1, VBA_PLAIN, 0, 1, 0, n - 1); memcpy(a.data, p, (size_t)n); }
    else vb_aempty(&a, 1, VBA_PLAIN);
    vbvar v = vb_v_arr(&a, VT_UI1);
    vb_afree(&a);
    return v;
}
static void stm_init(vbobj o)
{
    astm *s = (astm *)o;
    s->type = 2; s->sep = -1; s->cs = CS_UNICODE;
    strcpy(s->charset, "Unicode");
}
static void stm_clear(vbobj o) { astm *s = (astm *)o; free(s->d); s->d = 0; s->n = s->cap = s->pos = 0; }

/* a name of ADO for a character set: its kind and code page; 0 for one ADO does not know (error 3001) */
static int stm_charset(const char *name, int *cs, int *cp, char *shown, size_t ns)
{
    char l[64];
    size_t k;
    for (k = 0; name[k] && k < sizeof l - 1; k++) l[k] = (char)tolower((unsigned char)name[k]);
    l[k] = 0;
    snprintf(shown, ns, "%s", name);
    *cp = 0;
    if (!strcmp(l, "unicode") || !strcmp(l, "utf-16") || !strcmp(l, "unicodefffe") || !strcmp(l, "unicodefeff") ||
        !strcmp(l, "ucs-2") || !strcmp(l, "iso-10646-ucs-2")) {
        *cs = CS_UNICODE; snprintf(shown, ns, "Unicode"); return 1;
    }
    if (!strcmp(l, "utf-8") || !strcmp(l, "unicode-2-0-utf-8") || !strcmp(l, "unicode-1-1-utf-8") || !strcmp(l, "x-unicode20utf8")) {
        *cs = CS_UTF8; return 1;
    }
    if (!strcmp(l, "us-ascii") || !strcmp(l, "ascii") || !strcmp(l, "us") || !strcmp(l, "iso646-us") ||
        !strcmp(l, "ansi_x3.4-1968") || !strcmp(l, "cp367") || !strcmp(l, "ibm367")) { *cs = CS_ASCII; return 1; }
    if (!strcmp(l, "iso-8859-1") || !strcmp(l, "latin1") || !strcmp(l, "l1") || !strcmp(l, "iso_8859-1") ||
        !strcmp(l, "iso8859-1") || !strcmp(l, "cp819") || !strcmp(l, "ibm819")) { *cs = CS_LATIN1; return 1; }
    if (!strncmp(l, "_autodetect", 11)) { *cs = CS_ANSI; *cp = vb_codepage; return 1; }   /* (the ANSI code page) */
    int n = 0;
    if (!strncmp(l, "windows-", 8)) n = atoi(l + 8);
    else if (!strncmp(l, "cp", 2) && isdigit((unsigned char)l[2])) n = atoi(l + 2);
    else if (!strncmp(l, "ibm", 3) && isdigit((unsigned char)l[3])) n = atoi(l + 3);
    else if (!strcmp(l, "shift_jis") || !strcmp(l, "x-sjis") || !strcmp(l, "ms_kanji")) n = 932;
    else if (!strcmp(l, "gb2312") || !strcmp(l, "gbk")) n = 936;
    else if (!strcmp(l, "ks_c_5601-1987") || !strcmp(l, "euc-kr")) n = 949;
    else if (!strcmp(l, "big5")) n = 950;
    else if (!strcmp(l, "iso-8859-7") || !strcmp(l, "greek")) n = 1253;   /* (no table of 28597: its Windows letters) */
    if (n && vb_cp_known(n)) { *cs = CS_ANSI; *cp = n; return 1; }
    return 0;
}
static int stm_open_chk(astm *s) { if (!s->state) { raise(3704, SRC_STM, MSG_CLOSED); return 0; } return 1; }
static int stm_text_chk(astm *s) { if (s->type != 2) { raise(3219, SRC_STM, MSG_CONTEXT); return 0; } return 1; }
static void stm_provider(vb_i32 hr, const char *msg) { raise(hr, "Provider", msg); }
static int stm_put(astm *s, const unsigned char *p, long n)      /* bytes at Position, Position after them */
{
    if (s->mode == 1) { stm_provider((vb_i32)0x80030005, "Access Denied."); return 0; }   /* adModeRead */
    if (s->pos + n > s->cap) {
        long c = s->cap ? s->cap : 256;
        while (c < s->pos + n) c *= 2;
        unsigned char *q = (unsigned char *)realloc(s->d, (size_t)c);
        if (!q) { vb_raise(7); return 0; }
        s->d = q; s->cap = c;
    }
    memcpy(s->d + s->pos, p, (size_t)n);
    s->pos += n;
    if (s->pos > s->n) s->n = s->pos;
    return 1;
}
/* the text in the character set (bytes, malloc; *len) */
static unsigned char *stm_encode(astm *s, vbs t, long *len)
{
    unsigned char *o = (unsigned char *)malloc((size_t)t.len * 4 + 8);
    long k = 0;
    if (!o) return 0;
    for (vb_i32 i = 0; i < t.len; i++) {
        unsigned u = t.p[i];
        switch (s->cs) {
        case CS_UNICODE: o[k++] = (unsigned char)u; o[k++] = (unsigned char)(u >> 8); break;
        case CS_UTF8:
            if (u >= 0xD800 && u < 0xDC00 && i + 1 < t.len && t.p[i + 1] >= 0xDC00 && t.p[i + 1] < 0xE000) {
                unsigned c = 0x10000 + ((u - 0xD800) << 10) + (t.p[++i] - 0xDC00);
                o[k++] = (unsigned char)(0xF0 | c >> 18); o[k++] = (unsigned char)(0x80 | ((c >> 12) & 63));
                o[k++] = (unsigned char)(0x80 | ((c >> 6) & 63)); o[k++] = (unsigned char)(0x80 | (c & 63));
            } else if (u < 0x80) o[k++] = (unsigned char)u;
            else if (u < 0x800) { o[k++] = (unsigned char)(0xC0 | u >> 6); o[k++] = (unsigned char)(0x80 | (u & 63)); }
            else { o[k++] = (unsigned char)(0xE0 | u >> 12); o[k++] = (unsigned char)(0x80 | ((u >> 6) & 63)); o[k++] = (unsigned char)(0x80 | (u & 63)); }
            break;
        case CS_ASCII: {                        /* (the best fit to ASCII: é -> e; else '?') */
            int c = vb_cp_ascii_fit((vb_wchar)u);
            o[k++] = (unsigned char)(c >= 0 ? c : '?');
            break;
        }
        case CS_LATIN1: o[k++] = (unsigned char)(u < 0x100 ? u : '?'); break;
        default: {
            int c = vb_cp_code(s->cp, (vb_wchar)u, 1);
            if (c < 0) c = '?';
            if (c > 0xFF) o[k++] = (unsigned char)(c >> 8);
            o[k++] = (unsigned char)c;
        }
        }
    }
    *len = k;
    return o;
}
/* one character at at: its UTF-16 (up to two units, *nw), the bytes it takes (0: the end) */
static long stm_dec1(astm *s, long at, vb_wchar *w, int *nw)
{
    *nw = 0;
    if (at >= s->n) return 0;
    const unsigned char *p = s->d + at;
    long left = s->n - at;
    switch (s->cs) {
    case CS_UNICODE:
        if (left < 2) return 1;                 /* (an odd last byte: dropped) */
        w[0] = (vb_wchar)(p[0] | p[1] << 8); *nw = 1;
        return 2;
    case CS_UTF8: {
        unsigned c = p[0], need = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 9;
        if (need == 0) { w[0] = (vb_wchar)c; *nw = 1; return 1; }
        if (need == 9 || (long)need >= left) { w[0] = 0xFFFD; *nw = 1; return 1; }
        unsigned v = c & (0x3F >> need);
        for (unsigned j = 1; j <= need; j++) {
            if ((p[j] & 0xC0) != 0x80) { w[0] = 0xFFFD; *nw = 1; return 1; }
            v = v << 6 | (p[j] & 63);
        }
        if ((need == 1 && v < 0x80) || (need == 2 && v < 0x800) || (need == 3 && (v < 0x10000 || v > 0x10FFFF)) ||
            (v >= 0xD800 && v < 0xE000)) { w[0] = 0xFFFD; *nw = 1; return 1; }
        if (v >= 0x10000) { v -= 0x10000; w[0] = (vb_wchar)(0xD800 + (v >> 10)); w[1] = (vb_wchar)(0xDC00 + (v & 0x3FF)); *nw = 2; }
        else { w[0] = (vb_wchar)v; *nw = 1; }
        return 1 + (long)need;
    }
    case CS_ASCII: w[0] = (vb_wchar)(p[0] & 0x7F); *nw = 1; return 1;
    case CS_LATIN1: w[0] = p[0]; *nw = 1; return 1;
    default: {
        long k = vb_cp_isdbcs(s->cp) && vb_cp_islead(s->cp, p[0]) && left >= 2 ? 2 : 1;
        vb_cp_decode(s->cp, p, (int)k, w); *nw = 1;
        return k;
    }
    }
}
/* the BOM of the character set (utf-8, Unicode), *n its bytes */
static const unsigned char *stm_bom(astm *s, long *n)
{
    static const unsigned char u8[] = { 0xEF, 0xBB, 0xBF }, u16[] = { 0xFF, 0xFE };
    if (s->cs == CS_UTF8) { *n = 3; return u8; }
    if (s->cs == CS_UNICODE) { *n = 2; return u16; }
    *n = 0; return 0;
}
static void stm_skipbom(astm *s)                /* reading at Position 0: past the BOM of the character set */
{
    long n; const unsigned char *b = stm_bom(s, &n);
    if (s->pos == 0 && b && s->n >= n && !memcmp(s->d, b, (size_t)n)) s->pos = n;
}
/* ReadText / SkipLine: n characters (>= 0), adReadAll -1, adReadLine -2 (the separator read, not returned) */
static vbs stm_readtext(astm *s, long n)
{
    stm_skipbom(s);
    long cap = 64, k = 0;
    vb_wchar *b = (vb_wchar *)malloc(sizeof(vb_wchar) * (size_t)cap);
    if (!b) { vb_raise(7); return vb_stmp(0); }
    int cr = 0;
    while (n < 0 || k < n) {
        vb_wchar w[2]; int nw;
        long used = stm_dec1(s, s->pos, w, &nw);
        if (!used) break;
        s->pos += used;
        if (!nw) continue;
        if (n == -2) {                          /* a line: up to its separator */
            if (s->sep == 10 && w[0] == 10) break;
            if (s->sep == 13 && w[0] == 13) break;
            if (s->sep == -1) {
                if (cr && w[0] == 10) { k--; break; }
                cr = w[0] == 13;
            }
        }
        if (k + 2 > cap) { cap *= 2; vb_wchar *q = (vb_wchar *)realloc(b, sizeof(vb_wchar) * (size_t)cap); if (!q) break; b = q; }
        for (int j = 0; j < nw; j++) b[k++] = w[j];
    }
    vbs r = vb_stmp((vb_i32)k);
    memcpy(r.p, b, sizeof(vb_wchar) * (size_t)k);
    free(b);
    return r;
}
static int stm_writetext(astm *s, vbs t, int line)
{
    long bn; const unsigned char *bom = stm_bom(s, &bn);
    if (s->pos == 0 && bom && !stm_put(s, bom, bn)) return 0;   /* (the BOM, at the start - again over an old one) */
    long n;
    unsigned char *e = stm_encode(s, t, &n);
    if (!e) { vb_raise(7); return 0; }
    int ok = stm_put(s, e, n);
    free(e);
    if (ok && line) {
        vb_wchar crlf[2] = { 13, 10 };
        vbs sp = { crlf + (s->sep == 10 ? 1 : 0), s->sep == -1 ? 2 : 1, 0 };
        e = stm_encode(s, sp, &n);
        if (e) { ok = stm_put(s, e, n); free(e); }
    }
    return ok;
}
static vbvar stm_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    astm *s = (astm *)vb_oid(o);
    int set = is_set(kind);
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    *found = 1;
    if (!strcmp(name, "state")) return vb_v_l(s->state);
    if (!strcmp(name, "type")) {
        if (!set) return vb_v_l(s->type);
        vb_i32 t = vb_v2l(val);
        if (t != 1 && t != 2) { raise(3001, SRC_STM, MSG_ARGS); return vb_v_empty(); }
        if (s->state && s->pos != 0) { raise(3219, SRC_STM, MSG_CONTEXT); return vb_v_empty(); }
        s->type = t;
        return vb_v_empty();
    }
    if (!strcmp(name, "mode")) {
        if (!set) return vb_v_l(s->mode);
        if (s->state) { raise(3705, SRC_STM, "Operation is not allowed when the object is open."); return vb_v_empty(); }
        s->mode = vb_v2l(val);
        return vb_v_empty();
    }
    if (!strcmp(name, "charset")) {
        if (s->type != 2) { raise(3219, SRC_STM, MSG_CONTEXT); return vb_v_empty(); }
        if (!set) return vstr(s->charset);
        if (s->state && s->pos != 0) { raise(3219, SRC_STM, MSG_CONTEXT); return vb_v_empty(); }
        int cs, cp; char shown[64];
        if (!stm_charset(vb_stoutf8(vb_v2s(val)), &cs, &cp, shown, sizeof shown)) { raise(3001, SRC_STM, MSG_ARGS); return vb_v_empty(); }
        s->cs = cs; s->cp = cp;
        snprintf(s->charset, sizeof s->charset, "%s", shown);
        return vb_v_empty();
    }
    if (!strcmp(name, "lineseparator")) {
        if (s->type != 2) { raise(3219, SRC_STM, MSG_CONTEXT); return vb_v_empty(); }
        if (!set) return vb_v_l(s->sep);
        vb_i32 v = vb_v2l(val);
        if (v != -1 && v != 10 && v != 13) { raise(3001, SRC_STM, MSG_ARGS); return vb_v_empty(); }
        s->sep = v;
        return vb_v_empty();
    }
    if (!strcmp(name, "open")) {
        if (s->state) { raise(3705, SRC_STM, "Operation is not allowed when the object is open."); return vb_v_empty(); }
        if (!missing(argc, argv, 0) && argv[0].vt != VT_EMPTY && !(argv[0].vt == VT_BSTR && !argv[0].u.s.len)) {
            raise(3001, SRC_STM, MSG_ARGS);     /* (a URL to open: no such provider here) */
            return vb_v_empty();
        }
        if (!missing(argc, argv, 1)) s->mode = vb_v2l(argv[1]);
        stm_clear(o);
        s->state = 1;
        return vb_v_empty();
    }
    if (!strcmp(name, "close")) {
        if (!stm_open_chk(s)) return vb_v_empty();
        stm_clear(o);
        s->state = 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "flush") || !strcmp(name, "cancel")) return vb_v_empty();
    if (!s->state) { raise(3704, SRC_STM, MSG_CLOSED); return vb_v_empty(); }   /* (the rest: open only) */
    if (!strcmp(name, "size")) return vb_v_l((vb_i32)s->n);
    if (!strcmp(name, "eos")) return vb_v_bool(s->pos >= s->n ? -1 : 0);
    if (!strcmp(name, "position")) {
        if (!set) return vb_v_l((vb_i32)s->pos);
        vb_i32 p = vb_v2l(val);
        if (p < 0) { raise(3001, SRC_STM, MSG_ARGS); return vb_v_empty(); }
        if (p > s->n) { stm_provider((vb_i32)0x80070057, "The parameter is incorrect."); return vb_v_empty(); }
        s->pos = p;
        return vb_v_empty();
    }
    if (!strcmp(name, "seteos")) {
        if (s->mode == 1) { stm_provider((vb_i32)0x80030005, "Access Denied."); return vb_v_empty(); }
        s->n = s->pos;
        return vb_v_empty();
    }
    if (!strcmp(name, "read")) {
        if (s->type != 1) { raise(3219, SRC_STM, MSG_CONTEXT); return vb_v_empty(); }
        if (s->mode == 2) { stm_provider((vb_i32)0x80030005, "Access Denied."); return vb_v_empty(); }
        long n = along(argc, argv, 0, -1), left = s->n - s->pos;
        if (n < 0 || n > left) n = left;
        if (left <= 0) { vbvar r = vb_v_empty(); r.vt = VT_NULL; return r; }
        vbvar r = bytes_var_stm(s->d + s->pos, (int)n);
        s->pos += n;
        return r;
    }
    if (!strcmp(name, "write")) {
        if (s->type != 1) { raise(3219, SRC_STM, MSG_CONTEXT); return vb_v_empty(); }
        vbvar b = argc ? argv[0] : vb_v_empty();
        if (b.vt != (VT_ARRAY | VT_UI1)) { raise(3001, SRC_STM, MSG_ARGS); return vb_v_empty(); }
        vbarr *a = vb_v_arrptr(b);
        if (vb_errpend) return vb_v_empty();
        if (a && a->nd && a->n > 0) stm_put(s, (const unsigned char *)a->data, (long)a->n);
        return vb_v_empty();
    }
    if (!strcmp(name, "readtext")) {
        if (!stm_text_chk(s)) return vb_v_empty();
        if (s->mode == 2) { stm_provider((vb_i32)0x80030005, "Access Denied."); return vb_v_empty(); }
        long n = along(argc, argv, 0, -1);
        if (n < -2) { raise(3001, SRC_STM, MSG_ARGS); return vb_v_empty(); }
        return vb_v_s(stm_readtext(s, n));
    }
    if (!strcmp(name, "skipline")) {
        if (!stm_text_chk(s)) return vb_v_empty();
        stm_readtext(s, -2);
        return vb_v_empty();
    }
    if (!strcmp(name, "writetext")) {
        if (!stm_text_chk(s)) return vb_v_empty();
        stm_writetext(s, argc ? vb_v2s(argv[0]) : vb_stmp(0), along(argc, argv, 1, 0) == 1);
        return vb_v_empty();
    }
    if (!strcmp(name, "loadfromfile")) {
        if (s->mode == 1) { stm_provider((vb_i32)0x80030005, "Access Denied."); return vb_v_empty(); }
        char *path = vb_stoutf8(vb_v2s(argc ? argv[0] : vb_v_empty()));
        char p2[4096];
        snprintf(p2, sizeof p2, "%s", path);
#ifndef _WIN32
        for (char *q = p2; *q; q++) if (*q == '\\') *q = '/';
        vbos_ci_path(p2);
#endif
        FILE *f = vbos_fopen(p2, "rb");
        if (!f) { raise(3002, SRC_STM, "File could not be opened."); return vb_v_empty(); }
        s->n = s->pos = 0;
        if (s->type == 2) {                     /* a text stream: the BOM of its character set, if the file has none */
            long bn; const unsigned char *bom = stm_bom(s, &bn);
            unsigned char head[3] = { 0 };
            size_t hn = fread(head, 1, sizeof head, f);
            if (bom && !(hn >= (size_t)bn && !memcmp(head, bom, (size_t)bn))) stm_put(s, bom, bn);
            if (hn) stm_put(s, head, (long)hn);
        }
        unsigned char buf[65536];
        size_t r;
        while ((r = fread(buf, 1, sizeof buf, f)) > 0) if (!stm_put(s, buf, (long)r)) break;
        fclose(f);
        s->pos = 0;
        return vb_v_empty();
    }
    if (!strcmp(name, "savetofile")) {
        char *path = vb_stoutf8(vb_v2s(argc ? argv[0] : vb_v_empty()));
        vb_i32 opt = along(argc, argv, 1, 1);  /* adSaveCreateNotExist 1, adSaveCreateOverWrite 2 */
        char p2[4096];
        snprintf(p2, sizeof p2, "%s", path);
#ifndef _WIN32
        for (char *q = p2; *q; q++) if (*q == '\\') *q = '/';
#endif
        FILE *f = (opt & 2) ? 0 : vbos_fopen(p2, "rb");
        if (f) { fclose(f); raise(3004, SRC_STM, "Write to file failed."); return vb_v_empty(); }
        f = vbos_fopen(p2, "wb");
        if (!f) { raise(3004, SRC_STM, "Write to file failed."); return vb_v_empty(); }
        if (s->n && fwrite(s->d, 1, (size_t)s->n, f) != (size_t)s->n) { fclose(f); raise(3004, SRC_STM, "Write to file failed."); return vb_v_empty(); }
        fclose(f);
        s->pos = 0;                             /* (ADO: Position at the start after SaveToFile) */
        return vb_v_empty();
    }
    if (!strcmp(name, "copyto")) {
        vbobj d = argc && argv[0].vt == VT_DISPATCH ? vb_oid(argv[0].u.o) : 0;
        if (!d || d->cls != &vb_cls_ado_stream) { raise(3001, SRC_STM, MSG_ARGS); return vb_v_empty(); }
        astm *t = (astm *)d;
        if (!stm_open_chk(t)) return vb_v_empty();
        long n = along(argc, argv, 1, -1);
        if (s->type == 2 && t->type == 2) {     /* text: the characters, in the character set of the other */
            vbs x = stm_readtext(s, n < 0 ? -1 : n);
            stm_writetext(t, x, 0);
            return vb_v_empty();
        }
        long left = s->n - s->pos;
        if (n < 0 || n > left) n = left;
        if (n > 0 && stm_put(t, s->d + s->pos, n)) s->pos += n;
        return vb_v_empty();
    }
    *found = 0;
    return vb_v_empty();
}
const vb_class vb_cls_ado_stream = { "Stream", sizeof(astm), stm_init, 0, stm_clear, 0, 0, 0, FB(stm_member) };
