/* persist.inc - ADO Recordset.Save and the recordsets of a saved file or Stream: the provider MSPersist (part of
 * ado.c, after rds.inc whose TableGram it uses; Phase 64 part 3). adPersistADTG: the Advanced Data TableGram of
 * [MS-ADTG] (rds.inc's tg_write / tg_read); adPersistXML: the rowset XML of ADO 2.1 and later as ADO 6.1 of Windows 7
 * writes it (VB6 oracle VB-TESTS/DEV-64C, tests/db/d_save64): the schema (s:AttributeType / s:datatype) and the rows
 * (z:row; rs:update with rs:original, rs:insert, rs:delete for the changes not sent yet), attributes in single quotes,
 * < & > ' " as &#x3c; ..., UTF-8 in a file and UTF-16 in a Stream, a tag's attributes going on a new line (its tabs
 * and a space) once the line has 108 bytes of the output. Recordset.Open of such a file (Provider=MSPersist, or no
 * connection at all) or of a Stream: a client cursor of its own (static, batch optimistic) with the changes it carries.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#define SRC_PERSIST "Microsoft OLEDB Persistence Provider"
#define XML_WRAP 108
#define PS_UBIGINT 21                           /* (adUnsignedBigInt, adVarNumeric) */
#define PS_VARNUM 139
static char *ps_ndup(const char *s, size_t n)    /* (strndup: not in mingw-w64) */
{
    size_t k = 0;
    while (k < n && s[k]) k++;
    char *o = malloc(k + 1);
    memcpy(o, s, k); o[k] = 0;
    return o;
}

/* ---------------------------------------------------------------- writing */
typedef struct xw { rb b; int wide; long width; } xw;
static void xw_s(xw *w, const char *s)
{
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (*p == '\n') w->width = 0;
        else if (*p == '\t') w->width++;                /* (a tab counts 1 in UTF-16 too: d_save64's Stream) */
        else if (!w->wide) w->width++;
        else if ((*p & 0xC0) != 0x80) w->width += (*p >= 0xF0) ? 4 : 2;     /* (UTF-16: 2 bytes a unit) */
    }
    rb_str(&w->b, s);
}
static void xw_tabs(xw *w, int n) { while (n-- > 0) xw_s(w, "\t"); }
static void xw_nl(xw *w, int tabs) { xw_s(w, "\r\n"); xw_tabs(w, tabs); }
/* an attribute: on a new line (its tabs, then " name='...'") once the line is long */
static void xw_attr(xw *w, const char *name, const char *val, int cont)
{
    if (w->width >= XML_WRAP) xw_nl(w, cont);
    xw_s(w, " "); xw_s(w, name); xw_s(w, "='"); xw_s(w, val); xw_s(w, "'");
}
static char *xml_escape(const char *u)                  /* < & > ' " as ADO writes them */
{
    size_t n = strlen(u);
    char *o = malloc(n * 6 + 1), *q = o;
    for (; *u; u++) {
        switch (*u) {
        case '<': q += sprintf(q, "&#x3c;"); break;
        case '&': q += sprintf(q, "&#x26;"); break;
        case '>': q += sprintf(q, "&#x3e;"); break;
        case '\'': q += sprintf(q, "&#x27;"); break;
        case '"': q += sprintf(q, "&#x22;"); break;
        case '\r': q += sprintf(q, "&#xd;"); break;
        case '\n': q += sprintf(q, "&#xa;"); break;
        case '\t': q += sprintf(q, "&#x9;"); break;
        default: *q++ = *u;
        }
    }
    *q = 0;
    return o;
}
static const char *xml_dtype(int ad, const char **dbtype, int *islong)
{
    *dbtype = 0; *islong = 0;
    switch (ad) {
    case adInteger: return "int";
    case adSmallInt: return "i2";
    case adTinyInt: return "i1";
    case adUnsignedTinyInt: return "ui1";
    case adUnsignedSmallInt: return "ui2";
    case adUnsignedInt: return "ui4";
    case adBigInt: return "i8";
    case PS_UBIGINT: return "ui8";
    case adSingle: return "r4";
    case adDouble: return "float";
    case adCurrency: *dbtype = "currency"; return "number";
    case adNumeric: *dbtype = "numeric"; return "number";
    case adDecimal: *dbtype = "decimal"; return "number";
    case PS_VARNUM: *dbtype = "varnumeric"; return "number";
    case adBoolean: return "boolean";
    case adDate: *dbtype = "variantdate"; return "dateTime";
    case adDBTimeStamp: *dbtype = "timestamp"; return "dateTime";
    case adDBDate: return "date";
    case adDBTime: return "time";
    case adGUID: return "uuid";
    case adChar: case adVarChar: *dbtype = "str"; return "string";
    case adLongVarChar: *dbtype = "str"; *islong = 1; return "string";
    case adLongVarWChar: *islong = 1; return "string";
    case adBinary: case adVarBinary: return "bin.hex";
    case adLongVarBinary: *islong = 1; return "bin.hex";
    default: return "string";
    }
}
static int xml_name_ok(const char *s)                    /* a name XML takes as an attribute's (else cN) */
{
    if (!*s || !(isalpha((unsigned char)*s) || *s == '_' || (unsigned char)*s >= 0x80)) return 0;
    for (; *s; s++) if (!(isalnum((unsigned char)*s) || *s == '_' || *s == '-' || *s == '.' || (unsigned char)*s >= 0x80)) return 0;
    return 1;
}
/* a date of VB (days since 1899-12-30) as 2026-12-24T17:45:01 */
static void xml_date(double d, char *out)
{
    long long ms = llround(d * 86400000.0);
    long long day = ms >= 0 ? ms / 86400000 : -((-ms + 86399999) / 86400000);
    long long t = ms - day * 86400000;
    if (d < 0) t = llround(fmod(-d, 1.0) * 86400000.0), day = (long long)ceil(d);   /* (VB: the time part is absolute) */
    long z = (long)(day - 25569 + 719468);                 /* days since 1970-01-01 -> civil */
    long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long y = (long)yoe + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    unsigned dd = doy - (153 * mp + 2) / 5 + 1;
    unsigned mm = mp < 10 ? mp + 3 : mp - 9;
    if (mm <= 2) y++;
    long sec = (long)(t / 1000);
    sprintf(out, "%04ld-%02u-%02uT%02ld:%02ld:%02ld", y, mm, dd, sec / 3600, sec / 60 % 60, sec % 60);
    if (t % 1000) sprintf(out + strlen(out), ".%03ld", (long)(t % 1000));
}
/* a value as the text of its attribute (NULL / Empty: 0, no attribute) */
static char *xml_value(const tgcol *c, vbvar v)
{
    char t[128];
    if (v.vt == VT_EMPTY || v.vt == VT_NULL) return 0;
    switch (c->adtype) {
    case adBoolean: return strdup(vb_v2l(v) ? "True" : "False");
    case adDouble: case adSingle: {
        double d = vb_v2d(v);
        snprintf(t, sizeof t, c->adtype == adSingle ? "%.9G" : "%.17G", d);
        return strdup(t);
    }
    case adCurrency: {
        vb_cy cy = v.vt == VT_CY ? v.u.cy : vb_v2c(v);
        long long x = cy, a = x < 0 ? -x : x;
        int k = sprintf(t, "%s%lld", x < 0 ? "-" : "", a / 10000);
        if (a % 10000) {
            char f[8]; sprintf(f, "%04lld", a % 10000);
            for (int i = 3; i >= 0 && f[i] == '0'; i--) f[i] = 0;
            sprintf(t + k, ".%s", f);
        }
        return strdup(t);
    }
    case adNumeric: case adDecimal: case PS_VARNUM: {
        vbvar dv = v.vt == VT_DECIMAL ? v : vb_dec_from_double(vb_v2d(v), 15);
        char s[96]; vb_dec_text(dv, 0, s);
        for (char *q = s; *q; q++) if (*q == ',') *q = '.';
        int neg = s[0] == '-';
        char *num = s + neg, *dot = strchr(num, '.');
        int have = dot ? (int)strlen(dot + 1) : 0, scale = c->scale >= 0 && c->scale < 64 ? c->scale : 0;
        char ip[96]; snprintf(ip, sizeof ip, "%.*s", dot ? (int)(dot - num) : (int)strlen(num), num);
        rb o = { 0 };
        if (neg) rb_str(&o, "-");
        if (strcmp(ip, "0") || !scale) rb_str(&o, ip);
        if (scale) {
            rb_str(&o, ".");
            for (int i = 0; i < scale; i++) rb_u8(&o, i < have ? dot[1 + i] : '0');
        }
        rb_u8(&o, 0);
        return (char *)o.p;
    }
    case adDate: case adDBTimeStamp: case adDBDate: case adDBTime:
        xml_date(vb_v2date(v), t);
        if (c->adtype == adDBDate) t[10] = 0;
        return strdup(c->adtype == adDBTime ? t + 11 : t);
    case adBinary: case adVarBinary: case adLongVarBinary:
        if ((v.vt & VT_ARRAY) && v.u.a) {
            vbarr *a = v.u.a;
            long n = (long)a->n;
            char *o = malloc((size_t)n * 2 + 1);
            for (long i = 0; i < n; i++) sprintf(o + 2 * i, "%02x", ((unsigned char *)a->data)[i]);
            o[2 * n] = 0;
            return o;
        }
        break;
    case adBigInt: case adInteger: case adSmallInt: case adTinyInt: case adUnsignedTinyInt:
        snprintf(t, sizeof t, "%lld", (long long)vb_v2ll(v));
        return strdup(t);
    }
    char *u = vb_stoutf8(vb_v2s(v));
    return xml_escape(u);
}
static void xml_row(xw *w, tgram *g, const char **anames, vbvar *vals, int *only, int indent)
{
    xw_tabs(w, indent);
    xw_s(w, "<z:row");
    for (int c = 0; c < g->ncols; c++) {
        if (only && !only[c]) continue;
        char *val = xml_value(&g->cols[c], vals[c]);
        if (!val) continue;
        xw_attr(w, anames[c], val, indent + 1);
        free(val);
    }
    xw_s(w, "/>\r\n");
}
static void persist_xml(tgram *g, xw *w)
{
    char **anames = calloc((size_t)(g->ncols ? g->ncols : 1), sizeof(char *));
    char nb[32];
    xw_s(w, "<xml xmlns:s='uuid:BDC6E3F0-6DA3-11d1-A2A3-00AA00C14882'\r\n"
            "\txmlns:dt='uuid:C2F41010-65B3-11d1-A29F-00AA00C14882'\r\n"
            "\txmlns:rs='urn:schemas-microsoft-com:rowset'\r\n"
            "\txmlns:z='#RowsetSchema'>\r\n"
            "<s:Schema id='RowsetSchema'>\r\n"
            "\t<s:ElementType name='row' content='eltOnly' rs:updatable='true'>\r\n");
    for (int i = 0; i < g->ncols; i++) {
        tgcol *c = &g->cols[i];
        const char *nm = c->name ? c->name : "";
        char *en = xml_escape(nm);
        if (xml_name_ok(nm)) anames[i] = strdup(en);
        else { snprintf(nb, sizeof nb, "c%d", i); anames[i] = strdup(nb); }
        xw_s(w, "\t\t<s:AttributeType");
        xw_attr(w, "name", anames[i], 3);
        if (strcmp(anames[i], en)) xw_attr(w, "rs:name", en, 3);
        free(en);
        snprintf(nb, sizeof nb, "%d", i + 1);
        xw_attr(w, "rs:number", nb, 3);
        if (c->flags & DBCF_ISNULLABLE) xw_attr(w, "rs:nullable", "true", 3);
        if (c->flags & DBCF_MAYDEFER) xw_attr(w, "rs:maydefer", "true", 3);
        if (c->flags & DBCF_WRITE) xw_attr(w, "rs:write", "true", 3);
        if (c->flags & DBCF_WRITEUNKNOWN) xw_attr(w, "rs:writeunknown", "true", 3);
        if (g->table && c->bname && c->catalog) {         /* (SQL Server's: VB6 oracle d_save64s) */
            char *k = xml_escape(c->catalog);
            xw_attr(w, "rs:basecatalog", k, 3);
            free(k);
        }
        if (g->table && c->bname) {
            char *t = xml_escape(g->table), *b = xml_escape(c->bname);
            xw_attr(w, "rs:basetable", t, 3);
            xw_attr(w, "rs:basecolumn", b, 3);
            free(t); free(b);
        }
        if (c->iskey) xw_attr(w, "rs:keycolumn", "true", 3);
        if (c->autoinc) xw_attr(w, "rs:autoincrement", "true", 3);
        xw_s(w, ">\r\n\t\t\t<s:datatype");
        const char *dbt; int islong;
        const char *dt = xml_dtype(c->adtype, &dbt, &islong);
        xw_attr(w, "dt:type", dt, 3);
        if (dbt) xw_attr(w, "rs:dbtype", dbt, 3);
        snprintf(nb, sizeof nb, "%d", c->adtype == adDate ? 16 : c->size);
        xw_attr(w, "dt:maxLength", nb, 3);
        if (c->adtype == adNumeric || c->adtype == adDecimal) { snprintf(nb, sizeof nb, "%d", c->scale); xw_attr(w, "rs:scale", nb, 3); }
        if (c->prec != 255) { snprintf(nb, sizeof nb, "%d", c->prec); xw_attr(w, "rs:precision", nb, 3); }
        if (islong || (c->flags & DBCF_ISLONG)) xw_attr(w, "rs:long", "true", 3);
        if (c->flags & DBCF_FIXED) xw_attr(w, "rs:fixedlength", "true", 3);
        if (!(c->flags & DBCF_MAYBENULL)) xw_attr(w, "rs:maybenull", "false", 3);
        xw_s(w, "/>\r\n\t\t</s:AttributeType>\r\n");
    }
    xw_s(w, "\t\t<s:extends type='rs:rowbase'/>\r\n\t</s:ElementType>\r\n</s:Schema>\r\n<rs:data>\r\n");
    for (int pass = 0; pass < 2; pass++) {                 /* (the rows deleted come last) */
        for (int i = 0; i < g->nrows; i++) {
            tgrow *r = &g->rows[i];
            if ((r->op == 3) != pass) continue;
            switch (r->op) {
            case 0: xml_row(w, g, (const char **)anames, r->orig, 0, 1); break;
            case 1:
                xw_s(w, "\t<rs:insert>\r\n");
                xml_row(w, g, (const char **)anames, r->now, 0, 2);
                xw_s(w, "\t</rs:insert>\r\n");
                break;
            case 2:
                xw_s(w, "\t<rs:update>\r\n\t\t<rs:original>\r\n");
                xml_row(w, g, (const char **)anames, r->orig, 0, 3);
                xw_s(w, "\t\t</rs:original>\r\n");
                xml_row(w, g, (const char **)anames, r->now, r->dirty, 2);
                xw_s(w, "\t</rs:update>\r\n");
                break;
            case 3:
                xw_s(w, "\t<rs:delete>\r\n");
                xml_row(w, g, (const char **)anames, r->orig, 0, 2);
                xw_s(w, "\t</rs:delete>\r\n");
                break;
            }
        }
    }
    xw_s(w, "</rs:data>\r\n</xml>");
    for (int i = 0; i < g->ncols; i++) free(anames[i]);
    free(anames);
}

/* ---------------------------------------------------------------- reading the XML */
typedef struct xr { const char *p, *e; } xr;
typedef struct xattr { char *name, *val; } xattr;
typedef struct xel { char *tag; xattr *a; int na; int close, empty; } xel;   /* close: </tag> */
static void xel_free(xel *x) { free(x->tag); for (int i = 0; i < x->na; i++) { free(x->a[i].name); free(x->a[i].val); } free(x->a); memset(x, 0, sizeof *x); }
static char *xml_unescape(const char *s, size_t n)
{
    rb o = { 0 };
    for (size_t i = 0; i < n; i++) {
        if (s[i] != '&') { rb_u8(&o, s[i]); continue; }
        const char *semi = memchr(s + i, ';', n - i);
        if (!semi) { rb_u8(&o, '&'); continue; }
        size_t k = (size_t)(semi - (s + i));
        unsigned long cp = 0;
        if (k > 2 && s[i + 1] == '#') cp = s[i + 2] == 'x' || s[i + 2] == 'X' ? strtoul(s + i + 3, 0, 16) : strtoul(s + i + 2, 0, 10);
        else if (k == 3 && !strncmp(s + i + 1, "lt", 2)) cp = '<';
        else if (k == 3 && !strncmp(s + i + 1, "gt", 2)) cp = '>';
        else if (k == 4 && !strncmp(s + i + 1, "amp", 3)) cp = '&';
        else if (k == 5 && !strncmp(s + i + 1, "apos", 4)) cp = '\'';
        else if (k == 5 && !strncmp(s + i + 1, "quot", 4)) cp = '"';
        if (!cp) { rb_u8(&o, '&'); continue; }
        if (cp < 0x80) rb_u8(&o, (int)cp);
        else if (cp < 0x800) { rb_u8(&o, 0xC0 | (int)(cp >> 6)); rb_u8(&o, 0x80 | (int)(cp & 63)); }
        else { rb_u8(&o, 0xE0 | (int)(cp >> 12)); rb_u8(&o, 0x80 | (int)((cp >> 6) & 63)); rb_u8(&o, 0x80 | (int)(cp & 63)); }
        i += k;
    }
    rb_u8(&o, 0);
    return (char *)o.p;
}
/* the next element tag (comments, the prolog and text skipped); 0 at the end */
static int xr_next(xr *r, xel *x)
{
    memset(x, 0, sizeof *x);
    for (;;) {
        while (r->p < r->e && *r->p != '<') r->p++;
        if (r->p >= r->e) return 0;
        if (r->e - r->p >= 4 && !strncmp(r->p, "<!--", 4)) { const char *q = strstr(r->p, "-->"); r->p = q ? q + 3 : r->e; continue; }
        if (r->p[1] == '?' || r->p[1] == '!') { while (r->p < r->e && *r->p != '>') r->p++; continue; }
        break;
    }
    r->p++;
    if (*r->p == '/') { x->close = 1; r->p++; }
    const char *s = r->p;
    while (r->p < r->e && !isspace((unsigned char)*r->p) && *r->p != '>' && *r->p != '/') r->p++;
    x->tag = ps_ndup(s, (size_t)(r->p - s));
    for (;;) {
        while (r->p < r->e && isspace((unsigned char)*r->p)) r->p++;
        if (r->p >= r->e) return 0;
        if (*r->p == '>') { r->p++; return 1; }
        if (*r->p == '/') { x->empty = 1; r->p++; continue; }
        const char *n0 = r->p;
        while (r->p < r->e && *r->p != '=' && !isspace((unsigned char)*r->p) && *r->p != '>') r->p++;
        char *name = ps_ndup(n0, (size_t)(r->p - n0));
        while (r->p < r->e && (isspace((unsigned char)*r->p) || *r->p == '=')) r->p++;
        char q = *r->p;
        if (q != '\'' && q != '"') { free(name); return 0; }
        const char *v0 = ++r->p;
        while (r->p < r->e && *r->p != q) r->p++;
        x->a = realloc(x->a, sizeof(xattr) * (size_t)(x->na + 1));
        x->a[x->na].name = name;
        x->a[x->na].val = xml_unescape(v0, (size_t)(r->p - v0));
        x->na++;
        if (r->p < r->e) r->p++;
    }
}
static const char *xel_get(xel *x, const char *name)
{
    for (int i = 0; i < x->na; i++) if (!strcmp(x->a[i].name, name)) return x->a[i].val;
    return 0;
}
static int xel_true(xel *x, const char *name) { const char *v = xel_get(x, name); return v && (!strcmp(v, "true") || !strcmp(v, "1")); }
static int ad_of_xml(const char *dt, const char *dbt, int islong, int fixed)
{
    if (!dt) dt = "string";
    if (!strcmp(dt, "int")) return adInteger;
    if (!strcmp(dt, "i4")) return adInteger;
    if (!strcmp(dt, "i2")) return adSmallInt;
    if (!strcmp(dt, "i1")) return adTinyInt;
    if (!strcmp(dt, "ui1")) return adUnsignedTinyInt;
    if (!strcmp(dt, "ui2")) return adUnsignedSmallInt;
    if (!strcmp(dt, "ui4")) return adUnsignedInt;
    if (!strcmp(dt, "i8")) return adBigInt;
    if (!strcmp(dt, "ui8")) return PS_UBIGINT;
    if (!strcmp(dt, "r4")) return adSingle;
    if (!strcmp(dt, "float") || !strcmp(dt, "r8")) return adDouble;
    if (!strcmp(dt, "boolean")) return adBoolean;
    if (!strcmp(dt, "uuid")) return adGUID;
    if (!strcmp(dt, "date")) return adDBDate;
    if (!strcmp(dt, "time")) return adDBTime;
    if (!strcmp(dt, "dateTime")) return dbt && !strcmp(dbt, "variantdate") ? adDate : adDBTimeStamp;
    if (!strcmp(dt, "number")) {
        if (dbt && !strcmp(dbt, "currency")) return adCurrency;
        if (dbt && !strcmp(dbt, "decimal")) return adDecimal;
        if (dbt && !strcmp(dbt, "varnumeric")) return PS_VARNUM;
        return adNumeric;
    }
    if (!strcmp(dt, "bin.hex") || !strcmp(dt, "bin.base64")) return islong ? adLongVarBinary : fixed ? adBinary : adVarBinary;
    if (dbt && !strcmp(dbt, "str")) return islong ? adLongVarChar : fixed ? adChar : adVarChar;
    return islong ? adLongVarWChar : fixed ? adWChar : adVarWChar;
}
static vbvar xml_parse_value(const tgcol *c, const char *s)
{
    switch (c->adtype) {
    case adBoolean: return vb_v_bool(!strcmp(s, "True") || !strcmp(s, "true") || !strcmp(s, "1") ? -1 : 0);
    case adInteger: case adSmallInt: case adTinyInt: case adUnsignedTinyInt: case adUnsignedSmallInt:
        return c->adtype == adInteger ? vb_v_l((vb_i32)strtol(s, 0, 10)) : c->adtype == adUnsignedTinyInt ?
               vb_v_i((vb_i16)strtol(s, 0, 10)) : vb_v_i((vb_i16)strtol(s, 0, 10));
    case adBigInt: case adUnsignedInt: case PS_UBIGINT: return vb_v_ll(strtoll(s, 0, 10));
    case adSingle: case adDouble: return vb_v_d(strtod(s, 0));
    case adCurrency: {
        vbvar d = vb_dec_from_ascii(s);
        return d.vt == VT_EMPTY ? vb_v_c(vb_ccur(strtod(s, 0))) : vb_v_c(vb_dec2cy(d));
    }
    case adNumeric: case adDecimal: case PS_VARNUM: {
        char t[96];
        snprintf(t, sizeof t, "%s%s", (s[0] == '.' || (s[0] == '-' && s[1] == '.')) ? "" : "", s);
        if (t[0] == '.') { memmove(t + 1, t, strlen(t) + 1); t[0] = '0'; }
        else if (t[0] == '-' && t[1] == '.') { memmove(t + 2, t + 1, strlen(t)); t[1] = '0'; }
        return vb_dec_from_ascii(t);
    }
    case adDate: case adDBTimeStamp: case adDBDate: case adDBTime: {
        int y = 1899, mo = 12, d = 30, h = 0, mi = 0, se = 0;
        double frac = 0;
        if (c->adtype == adDBTime) sscanf(s, "%d:%d:%d", &h, &mi, &se);
        else {
            sscanf(s, "%d-%d-%d", &y, &mo, &d);
            const char *t = strchr(s, 'T');
            if (t) sscanf(t + 1, "%d:%d:%d", &h, &mi, &se);
            const char *f = t ? strchr(t, '.') : 0;
            if (f) frac = strtod(f, 0);
        }
        double v = vb_dateserial(y, mo, d);
        double tm = (h * 3600 + mi * 60 + se + frac) / 86400.0;
        return vb_v_date(v >= 0 ? v + tm : v - tm);
    }
    case adBinary: case adVarBinary: case adLongVarBinary: {
        size_t n = strlen(s) / 2;
        vbarr a = { 0 };
        if (n) { vb_adim(&a, 1, VBA_PLAIN, 0, 1, 0, (vb_i32)n - 1); for (size_t i = 0; i < n; i++) { unsigned x; sscanf(s + 2 * i, "%2x", &x); ((unsigned char *)a.data)[i] = (unsigned char)x; } }
        else vb_aempty(&a, 1, VBA_PLAIN);
        vbvar v = vb_v_arr(&a, VT_UI1);
        vb_afree(&a);
        return v;
    }
    }
    vbvar v = vb_v_s(vb_sfromutf8(s));
    vbvar out; memset(&out, 0, sizeof out);
    vb_vset(&out, v);
    return out;
}
/* the rowset XML into a TableGram; 0, or -1 when it is not one */
static int xml_read(const char *p, size_t n, tgram *g)
{
    xr r = { p, p + n };
    xel x;
    char **anames = 0;
    int incols = 0, ok = 0;
    memset(g, 0, sizeof *g);
    /* the schema */
    while (xr_next(&r, &x)) {
        if (!strcmp(x.tag, "s:AttributeType") && !x.close) {
            g->cols = realloc(g->cols, sizeof(tgcol) * (size_t)(g->ncols + 1));
            anames = realloc(anames, sizeof(char *) * (size_t)(g->ncols + 1));
            tgcol *c = &g->cols[g->ncols];
            memset(c, 0, sizeof *c);
            const char *nm = xel_get(&x, "name"), *rn = xel_get(&x, "rs:name");
            anames[g->ncols] = strdup(nm ? nm : "");
            c->name = strdup(rn ? rn : nm ? nm : "");
            c->flags = (xel_true(&x, "rs:nullable") ? DBCF_ISNULLABLE : 0) | (xel_true(&x, "rs:maydefer") ? DBCF_MAYDEFER : 0) |
                       (xel_true(&x, "rs:write") ? DBCF_WRITE : 0) | (xel_true(&x, "rs:writeunknown") ? DBCF_WRITEUNKNOWN : 0);
            const char *bt = xel_get(&x, "rs:basetable"), *bc = xel_get(&x, "rs:basecolumn");
            if (bt && !g->table) g->table = strdup(bt);
            if (bc) c->bname = strdup(bc);
            const char *bk = xel_get(&x, "rs:basecatalog");
            if (bk) { c->catalog = strdup(bk); if (!g->catalog) g->catalog = strdup(bk); }
            c->iskey = xel_true(&x, "rs:keycolumn");
            c->autoinc = xel_true(&x, "rs:autoincrement");
            c->prec = 255; c->scale = 255;
            g->ncols++;
            incols = 1;
        } else if (!strcmp(x.tag, "s:datatype") && incols && g->ncols) {
            tgcol *c = &g->cols[g->ncols - 1];
            const char *dt = xel_get(&x, "dt:type"), *dbt = xel_get(&x, "rs:dbtype"), *ml = xel_get(&x, "dt:maxLength");
            const char *pr = xel_get(&x, "rs:precision"), *sc = xel_get(&x, "rs:scale"), *mb = xel_get(&x, "rs:maybenull");
            int islong = xel_true(&x, "rs:long"), fixed = xel_true(&x, "rs:fixedlength");
            if (fixed) c->flags |= DBCF_FIXED;
            if (islong) c->flags |= DBCF_ISLONG;
            if (!mb || strcmp(mb, "false")) c->flags |= DBCF_MAYBENULL;
            c->adtype = ad_of_xml(dt, dbt, islong, fixed);
            c->size = ml ? atoi(ml) : 0;
            if (c->adtype == adDate) c->size = 8;
            if (pr) c->prec = atoi(pr);
            if (sc) c->scale = atoi(sc);
            c->dbtype = db_of_ad(c->adtype, &c->flags);
        } else if (!strcmp(x.tag, "rs:data")) { ok = 1; xel_free(&x); break; }
        xel_free(&x);
    }
    if (!ok || !g->ncols) { for (int i = 0; i < g->ncols; i++) free(anames ? anames[i] : 0); free(anames); tg_free(g); return -1; }
    /* the rows */
    int mode = 0, inorig = 0;                              /* mode: 0 rows, 1 insert, 2 update, 3 delete */
    tgrow *upd = 0;
    while (xr_next(&r, &x)) {
        if (!strcmp(x.tag, "rs:data") && x.close) { xel_free(&x); break; }
        if (!strcmp(x.tag, "rs:insert")) mode = x.close ? 0 : 1;
        else if (!strcmp(x.tag, "rs:delete")) mode = x.close ? 0 : 3;
        else if (!strcmp(x.tag, "rs:update")) { mode = x.close ? 0 : 2; upd = 0; }
        else if (!strcmp(x.tag, "rs:original")) inorig = !x.close;
        else if (!strcmp(x.tag, "z:row") && !x.close) {
            vbvar *vals = calloc((size_t)g->ncols, sizeof(vbvar));
            int *seen = calloc((size_t)g->ncols, sizeof(int));
            for (int i = 0; i < g->ncols; i++) vals[i] = vb_v_null();
            for (int k = 0; k < x.na; k++)
                for (int i = 0; i < g->ncols; i++)
                    if (!strcmp(x.a[k].name, anames[i])) { vb_vfree(&vals[i]); vals[i] = xml_parse_value(&g->cols[i], x.a[k].val); seen[i] = 1; break; }
            if (mode == 2 && !inorig && upd) {              /* the update's new values (its changed columns) */
                upd->now = calloc((size_t)g->ncols, sizeof(vbvar));
                upd->dirty = seen; seen = 0;
                for (int i = 0; i < g->ncols; i++) vb_vset(&upd->now[i], upd->dirty[i] ? vals[i] : upd->orig[i]);
                for (int i = 0; i < g->ncols; i++) vb_vfree(&vals[i]);
                free(vals);
            } else {
                g->rows = realloc(g->rows, sizeof(tgrow) * (size_t)(g->nrows + 1));
                tgrow *w = &g->rows[g->nrows++];
                memset(w, 0, sizeof *w);
                w->op = mode;
                if (mode == 1) w->now = vals; else w->orig = vals;
                if (mode == 2) upd = w;
            }
            free(seen);
        }
        xel_free(&x);
    }
    /* (the rows deleted were written last: in the base they are where they were - at the end here) */
    g->rowcount = g->nrows;
    for (int i = 0; i < g->ncols; i++) free(anames[i]);
    free(anames);
    return 0;
}

/* ---------------------------------------------------------------- Recordset.Save, Recordset.Open of a file */
static void persist_native(const char *path, char *out, size_t n)
{
    snprintf(out, n, "%s", path);
#ifndef _WIN32
    for (char *q = out; *q; q++) if (*q == '\\') *q = '/';
    vbos_ci_path(out);
#endif
}
static astm *persist_stream(vbvar v)
{
    if (!vb_isobject(v)) return 0;
    vbobj o = vb_oid(vb_v2obj(v));
    return o && o->cls == &vb_cls_ado_stream ? (astm *)o : 0;
}
/* rs.Save [Destination], [PersistFormat]: a file (an existing one: error 58), a Stream, or (none) the file it came from */
/* a change of a recordset of the program's own or of a saved file: kept when it is a batch's (UpdateBatch takes
 * them: there is no server); a delete of any other cursor is a delete */
static int fab_hold(void *ctx, struct drs *d, int op)
{
    ars *r = (ars *)ctx;
    if (!is_batch(r)) return 0;
    return rds_hold(ctx, d, op);
}

static vbvar rs_save(ars *r, vb_i32 argc, vbvar *argv)
{
    if (need_open(r, SRC_RS)) return vb_v_empty();
    int fmt = (int)along(argc, argv, 1, 0);                 /* adPersistADTG 0, adPersistXML 1 */
    astm *st = missing(argc, argv, 0) ? 0 : persist_stream(argv[0]);
    char path[4096] = "";
    if (!st) {
        const char *p = missing(argc, argv, 0) ? (r->persist ? r->persist : "") : vb_stoutf8(vb_v2s(argv[0]));
        if (!*p) { raise(3001, SRC_RS, MSG_ARGS); return vb_v_empty(); }
        persist_native(p, path, sizeof path);
        if (!missing(argc, argv, 0)) {
            FILE *f = vbos_fopen(path, "rb");
            if (f) { fclose(f); vb_raise(58); return vb_v_empty(); }
        }
    }
    tgram g; memset(&g, 0, sizeof g);
    flush_edit(r);
    if (vb_errpend) return vb_v_empty();
    tg_cols_of(r, &g);
    tg_rows_of(r, &g, 0);
    rb out = { 0 };
    if (fmt == 1) {
        xw w; memset(&w, 0, sizeof w);
        w.wide = st != 0;                                   /* (a Stream gets the text as UTF-16) */
        persist_xml(&g, &w);
        out = w.b;
    } else
        tg_write(&out, &g);
    tg_free(&g);
    if (st) {
        if (!st->state) { rb_free(&out); raise(3704, SRC_STM, MSG_CLOSED); return vb_v_empty(); }
        st->n = st->pos = 0;
        if (fmt == 1) {
            rb_u8(&out, 0);
            vbs t = vb_sfromutf8((const char *)out.p);
            st->type = 2; st->cs = CS_UNICODE; strcpy(st->charset, "Unicode");
            stm_writetext(st, t, 0);
        } else {
            st->type = 1;
            stm_put(st, out.p, (long)out.n);
        }
        st->pos = 0;
        rb_free(&out);
        return vb_v_empty();
    }
    FILE *f = vbos_fopen(path, "wb");
    if (!f) { rb_free(&out); vb_raise(75); return vb_v_empty(); }
    if (out.n) fwrite(out.p, 1, out.n, f);
    fclose(f);
    rb_free(&out);
    if (!missing(argc, argv, 0)) { free(r->persist); r->persist = strdup(path); }
    return vb_v_empty();
}
/* Recordset.Open of a saved recordset: Source a file name or a Stream; 1 when it was one (the recordset open, or the
 * error raised), 0 when the Open is not one of MSPersist */
static int persist_wanted(ars *r, vb_i32 argc, vbvar *argv)
{
    if (missing(argc, argv, 0)) return 0;
    vbvar src = argv[0];
    if (persist_stream(src)) return 1;
    if (vb_isobject(src)) return 0;
    if (!missing(argc, argv, 1)) {
        vbvar a = argv[1];
        if (vb_isobject(a)) return 0;
        char *cs = vb_stoutf8(vb_v2s(a));
        for (char *q = cs; *q; q++) *q = (char)tolower((unsigned char)*q);
        return strstr(cs, "mspersist") != 0;
    }
    if (r->cn) return 0;
    int opts = along(argc, argv, 4, r->options);
    if (opts == adCmdFile) return 1;
    char path[4096];                                       /* (no connection: a file that exists) */
    persist_native(vb_stoutf8(vb_v2s(src)), path, sizeof path);
    FILE *f = vbos_fopen(path, "rb");
    if (f) { fclose(f); return 1; }
    return 0;
}
static vbvar rs_open_persist(ars *r, vb_i32 argc, vbvar *argv)
{
    vbvar src = argv[0];
    astm *st = persist_stream(src);
    unsigned char *data = 0; long n = 0;
    char path[4096] = "";
    int wide = 0;
    if (st) {
        if (!st->state || st->pos >= st->n) {
            raise((vb_i32)0x80004005, SRC_PERSIST, "Stream object cannot be read because it is empty, or the current "
                  "position is at the end of the stream. For non-empty streams, set the current position with the "
                  "Position property.");
            return vb_v_empty();
        }
        n = st->n - st->pos;
        data = malloc((size_t)n + 2);
        memcpy(data, st->d + st->pos, (size_t)n);
        if (st->type == 2 && st->cs == CS_UNICODE) wide = 1;
    } else {
        const char *p = vb_stoutf8(vb_v2s(src));
        persist_native(p, path, sizeof path);
        FILE *f = vbos_fopen(path, "rb");
        if (!f) {
            char m[4200]; snprintf(m, sizeof m, "File %s cannot be found.", p);
            raise((vb_i32)0x80030002, SRC_PERSIST, m);
            return vb_v_empty();
        }
        fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
        data = malloc((size_t)(n > 0 ? n : 0) + 2);
        if (n > 0 && fread(data, 1, (size_t)n, f) != (size_t)n) n = 0;
        fclose(f);
    }
    if (n >= 2 && data[0] == 0xFF && data[1] == 0xFE) wide = 1;
    tgram g; memset(&g, 0, sizeof g);
    int e = -1;
    if (n >= 4 && data[0] == 0x01 && data[1] == 0x07 && data[2] == 'T' && data[3] == 'G') {
        rr rd = { data, (size_t)n, 0, 0 };
        e = tg_read(&rd, &g);
    } else {
        char *text;
        if (wide) {                                         /* UTF-16 (a Stream's text): as UTF-8 */
            long k = (n >= 2 && data[0] == 0xFF && data[1] == 0xFE) ? 2 : 0;
            vbs s = vb_stmp((vb_i32)((n - k) / 2));
            for (long i = 0; i < (n - k) / 2; i++) s.p[i] = (vb_wchar)(data[k + 2 * i] | data[k + 2 * i + 1] << 8);
            text = strdup(vb_stoutf8(s));
        } else {
            long k = (n >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) ? 3 : 0;
            text = ps_ndup((const char *)data + k, (size_t)(n - k));
        }
        e = xml_read(text, strlen(text), &g);
        free(text);
        for (int i = 0; !e && i < g.nrows; i++)
            if (g.rows[i].op == 2 && !g.rows[i].now) {       /* (an update without its new values) */
                g.rows[i].now = calloc((size_t)g.ncols, sizeof(vbvar));
                g.rows[i].dirty = calloc((size_t)g.ncols, sizeof(int));
                for (int c = 0; c < g.ncols; c++) vb_vset(&g.rows[i].now[c], g.rows[i].orig[c]);
            }
    }
    free(data);
    if (e) {
        tg_free(&g);
        raise((vb_i32)0x80004005, SRC_PERSIST, "Recordset cannot be created from the specified source. The source file "
              "or stream must contain Recordset data in XML or ADTG format.");
        return vb_v_empty();
    }
    if (r->cn) { vb_orelease(r->cn); r->cn = 0; }
    mm_decimal = 1;
    e = rds_rs_from(r, &g, adUseClient);
    mm_decimal = 0;
    if (!e) r->fab = 1;
    tg_free(&g);
    if (e) return vb_v_empty();
    r->rds = 0;
    ((ddb *)DB(r->db))->remote = fab_hold;          /* (its changes kept as a batch's: Status, Save) */
    if (!missing(argc, argv, 1) && !vb_isobject(argv[1])) {    /* Provider=MSPersist: its Connection is the recordset's
                                                     * ActiveConnection (no database: UpdateBatch takes the changes) */
        acn *c = (acn *)vb_onew(&vb_cls_ado_connection);
        vb_oaddref((vbobj)c);
        free(c->cs); c->cs = strdup(vb_stoutf8(vb_v2s(argv[1])));
        c->state = 1; c->mspersist = 1;
        if (r->cn) vb_orelease(r->cn);
        r->cn = (vbobj)c;
    }
    if (!st) { free(r->persist); r->persist = strdup(path); }
    ev_opened(r);
    return vb_v_empty();
}
