/* jetedit.c - Phase 68: rows of a Jet 3 / Jet 4 file added, changed and deleted as one transaction (the Visual
 * Component Manager writing VB6's VCM.MDB, a Microsoft Repository 2.0 database): the file is read whole into the model
 * of jetfile.h (jetread.c), the operations are applied to it, the new file is written next to it (jetwrite.c: the
 * indexes made again from the rows), read back and checked, and only then put in the place of the old one (a rename).
 * If anything fails the file is left as it was. While it works the file is held against other writers: Windows: the
 * .mdb opened denying write (Jet / VB6 / Access with the file open: "Could not use ...; file already in use.", and
 * they cannot open it meanwhile); the programs of LinBASIC Studio: the exclusive open of jetlock.c.
 *
 * The operations (a text file, one per line; UTF-8):
 *   T <table>                          the table of the next lines
 *   I <col>=<v> ...                    a new row (the columns not named: Null; Yes/No: False)
 *   U [#n] <col>=<v> ... | <col>=<v> ... the rows whose columns have the values before "|" get the values after it
 *   D [#n] <col>=<v> ...               the rows whose columns have these values deleted
 *   #n: exactly n rows must match (else nothing is written). Lines starting with ';' are comments.
 * A value: "-" Null, "x<hex>" the bytes as the row keeps them (a Long: 4 bytes little-endian, a Date: the Double,
 * Binary / OLE: the bytes), "t<hex>" a text in UTF-8 (written in the file's code page, Jet 3, or UTF-16, Jet 4),
 * "t" an empty text, "b0" / "b1" a Yes/No.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "jetfile.h"
#include "jetlock.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <fcntl.h>
#endif

int jet_edit_file(const char *mdb, const char *ops, const char *backup, int codepage, char *err, int cap);

static const int FIXLEN[17] = { 0, 0, 1, 2, 4, 8, 4, 8, 8, 0, 0, 0, 0, 0, 0, 16, 17 };

typedef struct cv { jetcol *c; jv v; } cv;       /* a column and a value of an operation */

static int hexval(int ch) { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1; }
static unsigned char *unhex(const char *s, int *n)
{
    size_t l = strlen(s);
    if (l % 2) return 0;
    unsigned char *b = malloc(l / 2 + 1);
    for (size_t i = 0; i < l / 2; i++) {
        int a = hexval(s[2 * i]), c = hexval(s[2 * i + 1]);
        if (a < 0 || c < 0) { free(b); return 0; }
        b[i] = (unsigned char)(a << 4 | c);
    }
    *n = (int)(l / 2);
    return b;
}

/* "col=value" of the table into *o; 0 ok */
static int parse_cv(jdb *db, jtable *t, char *tok, cv *o, char *err, int cap)
{
    char *eq = strchr(tok, '=');
    if (!eq) { snprintf(err, (size_t)cap, "bad operand '%s'", tok); return -1; }
    *eq = 0;
    jetcol *c = jet_col(t, tok);
    if (!c) { snprintf(err, (size_t)cap, "%s has no column %s", t->name, tok); return -1; }
    const char *v = eq + 1;
    o->c = c; o->v.p = 0; o->v.n = 0; o->v.null = 0;
    if (!strcmp(v, "-")) {
        if (c->type == JT_BOOL) { snprintf(err, (size_t)cap, "%s.%s: a Yes/No is never Null", t->name, c->name); return -1; }
        o->v.null = 1;
        return 0;
    }
    if (c->type == JT_BOOL) {
        if (strcmp(v, "b0") && strcmp(v, "b1")) { snprintf(err, (size_t)cap, "%s.%s: b0 / b1", t->name, c->name); return -1; }
        o->v.n = v[1] == '1';
        return 0;
    }
    int n = 0;
    unsigned char *b = 0;
    if (v[0] == 'x') {
        if (!(b = unhex(v + 1, &n))) { snprintf(err, (size_t)cap, "%s.%s: bad hex", t->name, c->name); return -1; }
    } else if (v[0] == 't') {
        int un = 0;
        unsigned char *u = v[1] ? unhex(v + 1, &un) : calloc(1, 1);
        if (!u) { snprintf(err, (size_t)cap, "%s.%s: bad hex", t->name, c->name); return -1; }
        u[un] = 0;
        if (c->type != JT_TEXT && c->type != JT_MEMO) {
            free(u); snprintf(err, (size_t)cap, "%s.%s is not a text", t->name, c->name); return -1;
        }
        uint16_t *w;
        int wn = jet_utf8_to_utf16((const char *)u, &w);
        free(u);
        if (db->jet4) {
            b = malloc((size_t)wn * 2 + 1);
            for (int i = 0; i < wn; i++) { b[2 * i] = (unsigned char)w[i]; b[2 * i + 1] = (unsigned char)(w[i] >> 8); }
            n = wn * 2;
        } else {
            b = malloc((size_t)wn * 2 + 1);
            n = jet_utf16_to_cp(db->codepage ? db->codepage : 1252, w, wn, b);
        }
        free(w);
    } else { snprintf(err, (size_t)cap, "%s.%s: bad value", t->name, c->name); return -1; }
    int fl = c->type < 17 ? FIXLEN[c->type] : 0;
    if (fl && n != fl) { free(b); snprintf(err, (size_t)cap, "%s.%s: %d bytes, not %d", t->name, c->name, n, fl); return -1; }
    if ((c->type == JT_TEXT || c->type == JT_BINARY) && c->len > 0 && n > c->len) {
        free(b); snprintf(err, (size_t)cap, "%s.%s: longer than %d bytes", t->name, c->name, c->len); return -1;
    }
    o->v.p = b; o->v.n = n;
    return 0;
}

static int same(const jetcol *c, const jv *a, const jv *b)
{
    if (c->type == JT_BOOL) return !a->n == !b->n;
    if (a->null || b->null) return a->null && b->null;
    return a->n == b->n && (!a->n || !memcmp(a->p, b->p, (size_t)a->n));
}

static void row_free_vals(jtable *t, int r)
{
    for (int c = 0; c < t->width; c++) { jv *v = jet_val(t, r, c); free(v->p); v->p = 0; }
}
static void row_delete(jtable *t, int r)
{
    row_free_vals(t, r);
    if (r < t->nrows - 1)
        memmove(jet_val(t, r, 0), jet_val(t, r + 1, 0), sizeof(jv) * (size_t)t->width * (size_t)(t->nrows - 1 - r));
    t->nrows--;
}

/* the keys of a unique index: no two rows the same (Jet: 3022); 0 ok */
typedef struct krow { unsigned char *p; int n; } krow;
static int kcmp(const void *a, const void *b)
{
    const krow *x = a, *y = b;
    int m = x->n < y->n ? x->n : y->n, r = memcmp(x->p, y->p, (size_t)m);
    return r ? r : x->n - y->n;
}
static int check_unique(jdb *db, jtable *t, char *err, int cap)
{
    for (int i = 0; i < t->nridx; i++) {
        jridx *x = &t->ridx[i];
        if (!(x->flags & 1) || t->nrows < 2) continue;
        krow *k = calloc((size_t)t->nrows, sizeof *k);
        for (int r = 0; r < t->nrows; r++) {
            jkey key = { 0 };
            int allnull = 1;
            for (int j = 0; j < x->n; j++) {
                jetcol *c = 0;
                for (int q = 0; q < t->ncols; q++) if (t->cols[q].num == x->col[j]) c = &t->cols[q];
                if (!c) continue;
                jv *v = jet_val(t, r, c->num);
                if (c->type == JT_BOOL || !v->null) allnull = 0;
                jet_col_key(&key, c->type, v, !x->order[j], db->jet4);
            }
            if (allnull && (x->flags & 2)) { free(key.p); key.p = 0; key.n = -1; }   /* (ignore nulls) */
            k[r].p = key.p; k[r].n = key.n;
        }
        int bad = 0;
        krow *ks = malloc(sizeof *ks * (size_t)t->nrows);
        int nk = 0;
        for (int r = 0; r < t->nrows; r++) if (k[r].n >= 0) ks[nk++] = k[r];
        qsort(ks, (size_t)nk, sizeof *ks, kcmp);
        for (int r = 1; r < nk && !bad; r++) if (!kcmp(&ks[r - 1], &ks[r])) bad = 1;
        for (int r = 0; r < t->nrows; r++) free(k[r].p);
        free(k); free(ks);
        if (bad) {
            snprintf(err, (size_t)cap, "The changes you requested to the table '%s' were not successful because they would create duplicate values in the index, primary key, or relationship.", t->name);
            return -1;
        }
    }
    return 0;
}

static int copy_file(const char *a, const char *b)
{
    FILE *f = fopen(a, "rb"), *g = f ? fopen(b, "wb") : 0;
    if (!f || !g) { if (f) fclose(f); return -1; }
    char buf[65536];
    size_t n;
    int r = 0;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) if (fwrite(buf, 1, n, g) != n) { r = -1; break; }
    fclose(f);
    if (fclose(g)) r = -1;
    if (r) remove(b);
    return r;
}

/* the new file in the place of the old one */
static int replace_file(const char *tmp, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
#else
    int fd = open(tmp, O_RDONLY);
    if (fd >= 0) { fsync(fd); close(fd); }
    struct stat st;
    if (!stat(path, &st)) chmod(tmp, st.st_mode & 07777);   /* (the mode of the file as it was) */
    return rename(tmp, path);
#endif
}

int jet_edit_file(const char *mdb, const char *ops, const char *backup, int codepage, char *err, int cap)
{
    *err = 0;
    FILE *of = fopen(ops, "rb");
    if (!of) { snprintf(err, (size_t)cap, "cannot open %s", ops); return -1; }
    struct stat st;
    if (stat(mdb, &st)) { fclose(of); snprintf(err, (size_t)cap, "'%s' no longer exists!", mdb); return -1; }
    /* held against the other writers */
    size_t ml = strlen(mdb);
    char *lockf = malloc(ml + 16);
    sprintf(lockf, "%s.lbdb-lock", mdb);
    struct stat ls;
    int lock_was = stat(lockf, &ls) == 0;
#ifdef _WIN32
    HANDLE hold = CreateFileA(mdb, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (hold == INVALID_HANDLE_VALUE) {
        fclose(of); free(lockf);
        snprintf(err, (size_t)cap, "Could not use '%s'; file already in use.", mdb);
        return 3045;
    }
#endif
    int e = 0; char m[600]; static int key;
    jlsess *js = jl_open(mdb, mdb, 0, &key, 1, 0, 0, &e, m, sizeof m);
    if (!js) {
#ifdef _WIN32
        CloseHandle(hold);
#endif
        fclose(of); free(lockf);
        snprintf(err, (size_t)cap, "%s", m);
        return e ? e : -1;
    }
    int rc = -1;
    jdb *db = jet_read(mdb, codepage, err, cap);
    char *tmp = malloc(ml + 16);
    sprintf(tmp, "%s.lbnew", mdb);
    int *want = 0; char **wname = 0; int nwant = 0;  /* the row counts the new file must have */
    char **changed = 0; int nchanged = 0;
    if (!db) goto done;
    {
        char *line = 0; size_t lcap = 0;
        jtable *t = 0;
        int lineno = 0;
        size_t bufcap = 1 << 16;
        line = malloc(bufcap); lcap = bufcap;
        for (;;) {
            /* a line of any length */
            size_t len = 0;
            int ch;
            while ((ch = fgetc(of)) != EOF && ch != '\n') {
                if (len + 2 > lcap) { lcap *= 2; line = realloc(line, lcap); }
                line[len++] = (char)ch;
            }
            if (ch == EOF && len == 0) break;
            line[len] = 0;
            if (len && line[len - 1] == '\r') line[--len] = 0;
            lineno++;
            if (!len || line[0] == ';') continue;
            char op = line[0];
            char *rest = line + 1;
            while (*rest == ' ') rest++;
            if (op == 'T') {
                t = jet_table(db, rest);
                if (!t) { snprintf(err, (size_t)cap, "line %d: no table %s", lineno, rest); goto bad; }
                int k = 0;
                for (; k < nchanged; k++) if (!strcmp(changed[k], t->name)) break;
                if (k == nchanged) { changed = realloc(changed, sizeof(char *) * (size_t)(nchanged + 1)); changed[nchanged++] = t->name; }
                continue;
            }
            if (!t) { snprintf(err, (size_t)cap, "line %d: no table", lineno); goto bad; }
            int expect = -1;
            if ((op == 'U' || op == 'D') && *rest == '#') {
                expect = atoi(rest + 1);
                while (*rest && *rest != ' ') rest++;
                while (*rest == ' ') rest++;
            }
            cv where[64], set[64];
            int nw = 0, ns = 0, side = op == 'I' ? 1 : 0;
            char *save = 0;
            for (char *tok = strtok_r(rest, " ", &save); tok; tok = strtok_r(0, " ", &save)) {
                if (!strcmp(tok, "|")) { side = 1; continue; }
                cv *o = side ? &set[ns] : &where[nw];
                if ((side ? ns : nw) >= 64) { snprintf(err, (size_t)cap, "line %d: too many columns", lineno); goto bad; }
                char e2[300];
                if (parse_cv(db, t, tok, o, e2, sizeof e2)) { snprintf(err, (size_t)cap, "line %d: %s", lineno, e2); goto bad_ops; }
                if (side) ns++; else nw++;
                continue;
            bad_ops:
                for (int i = 0; i < nw; i++) free(where[i].v.p);
                for (int i = 0; i < ns; i++) free(set[i].v.p);
                goto bad;
            }
            int hits = 0;
            if (op == 'I') {
                int r = jet_row_add(t);
                for (int i = 0; i < ns; i++) { jv *v = jet_val(t, r, set[i].c->num); free(v->p); *v = set[i].v; set[i].v.p = 0; }
                hits = 1;
            } else if (op == 'U' || op == 'D') {
                if (op == 'U' && !ns) { snprintf(err, (size_t)cap, "line %d: nothing to set", lineno); goto bad_free; }
                for (int r = 0; r < t->nrows; r++) {
                    int ok = 1;
                    for (int i = 0; i < nw && ok; i++) ok = same(where[i].c, jet_val(t, r, where[i].c->num), &where[i].v);
                    if (ok) hits++;
                }
                if (expect >= 0 && hits != expect) {
                    snprintf(err, (size_t)cap, "line %d: %d rows of %s match, not %d", lineno, hits, t->name, expect);
                    goto bad_free;
                }
                for (int r = 0; r < t->nrows; r++) {
                    int ok = 1;
                    for (int i = 0; i < nw && ok; i++) ok = same(where[i].c, jet_val(t, r, where[i].c->num), &where[i].v);
                    if (!ok) continue;
                    if (op == 'D') { row_delete(t, r); r--; continue; }
                    for (int i = 0; i < ns; i++) jet_val_set(jet_val(t, r, set[i].c->num), set[i].v.null ? 0 : (set[i].v.p ? (const void *)set[i].v.p : (const void *)""), set[i].v.n);
                    for (int i = 0; i < ns; i++) if (set[i].c->type == JT_BOOL) { jv *v = jet_val(t, r, set[i].c->num); free(v->p); v->p = 0; v->null = 0; v->n = set[i].v.n; }
                }
            } else { snprintf(err, (size_t)cap, "line %d: unknown operation %c", lineno, op); goto bad_free; }
            for (int i = 0; i < nw; i++) free(where[i].v.p);
            for (int i = 0; i < ns; i++) free(set[i].v.p);
            continue;
        bad_free:
            for (int i = 0; i < nw; i++) free(where[i].v.p);
            for (int i = 0; i < ns; i++) free(set[i].v.p);
            goto bad;
        }
        free(line);
        line = 0;
        for (int k = 0; k < nchanged; k++)
            if (check_unique(db, jet_table(db, changed[k]), err, cap)) goto bad;
        /* the row counts of every table, to check the file written */
        nwant = db->nt;
        want = malloc(sizeof(int) * (size_t)nwant);
        wname = malloc(sizeof(char *) * (size_t)nwant);
        for (int i = 0; i < nwant; i++) { want[i] = db->t[i]->nrows; wname[i] = strdup(db->t[i]->name); }
        if (backup && *backup && copy_file(mdb, backup)) { snprintf(err, (size_t)cap, "cannot write the backup %s", backup); goto bad; }
        remove(tmp);
        if (jet_write(db, tmp, err, cap)) goto bad;
        jet_free(db);
        db = 0;
        /* read back: every table, every row */
        jdb *chk = jet_read(tmp, codepage, err, cap);
        if (!chk) { remove(tmp); if (!*err) snprintf(err, (size_t)cap, "the new file cannot be read"); goto bad; }
        int okc = chk->nt == nwant;
        for (int i = 0; okc && i < nwant; i++) {
            jtable *x = jet_table(chk, wname[i]);
            if (!x || x->nrows != want[i]) { okc = 0; snprintf(err, (size_t)cap, "the new file differs: %s", wname[i]); }
        }
        jet_free(chk);
        if (!okc) { remove(tmp); if (!*err) snprintf(err, (size_t)cap, "the new file differs"); goto bad; }
#ifdef _WIN32
        CloseHandle(hold);
        hold = INVALID_HANDLE_VALUE;
#endif
        if (replace_file(tmp, mdb)) { remove(tmp); snprintf(err, (size_t)cap, "Could not use '%s'; file already in use.", mdb); rc = 3045; goto done; }
        rc = 0;
        goto done;
    bad:
        free(line);
        rc = -1;
    }
done:
    if (db) jet_free(db);
    for (int i = 0; i < nwant; i++) free(wname[i]);
    free(want); free(wname); free(changed);
    fclose(of);
    jl_close(js);
    if (!lock_was) remove(lockf);
#ifdef _WIN32
    if (hold != INVALID_HANDLE_VALUE) CloseHandle(hold);
#endif
    free(lockf); free(tmp);
    return rc;
}
