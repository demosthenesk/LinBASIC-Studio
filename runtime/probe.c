/* probe.c - the folders where a program finds its components (17/12/2026).
 *
 * CreateObject, New Lib.Class and Controls.Add look for a class in this order: the runtime's own classes, the
 * components compiled into the program, then the components in the probing folders, then the registry (Windows);
 * "registry first" puts the registry before the folders. A component in a folder is
 *   - on Windows a DLL / OCX with its type library inside (VB6's and LinBASIC's): its classes are made without
 *     registration (com.c: the type library of the file names its classes, DllGetClassObject makes them);
 *   - on Linux a plug-in of LinBASIC Studio: an ActiveX DLL / control project built with lbvc --plugin, a shared
 *     library <Project>.so that registers its classes as the components compiled into the program do (component.c).
 *
 * The folders: the program's folder, then bin and plugins in it. A file <program>.components next to the program
 * (the program's name without .exe) changes them:
 *     ; the folders, in order: relative to the program's folder or absolute
 *     path=plugins\v2
 *     path=.
 *     order=files        ; files (the default when the file is there) or registry
 *     trace=probe.log    ; 1: to stderr, or a file (relative to the program's folder)
 * Without the file the order is "registry" (as VB6: a registered class first), the folders the three above.
 * LBVC_PROBE_TRACE=1 (or a file name) traces too. From the program: CreateObject("LinBASIC.Components"), an object
 * with Path (the folders, ";" between them), AddPath folder[, First], ClearPaths, RegistryFirst, Trace,
 * Find(progid) (the file a class comes from, "" if none) and Refresh.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception. */
#include "vbrt_int.h"
#include "vbos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <ctype.h>

static struct {
    int loaded;
    char base[4096];                    /* the program's folder */
    char **paths; int n;                /* absolute folders, in order */
    int files_first;
    int trace;                          /* 0 none, 1 stderr, 2 file */
    char tracefile[4096];
    unsigned gen;                       /* changes when the folders change (com.c / component.c index again) */
} pc;

static int is_abs(const char *p)
{
    return p[0] == '/' || p[0] == '\\' || (p[0] && p[1] == ':');
}
static void norm(char *p)
{
#ifdef _WIN32
    for (char *q = p; *q; q++) if (*q == '/') *q = '\\';
#else
    for (char *q = p; *q; q++) if (*q == '\\') *q = '/';
#endif
    size_t n = strlen(p);
    while (n > 1 && (p[n - 1] == '/' || p[n - 1] == '\\') && !(n == 3 && p[1] == ':')) p[--n] = 0;
}
static char *absolute(const char *p)
{
    char b[8192];
    while (*p == ' ' || *p == '\t') p++;
    if (!*p || !strcmp(p, ".")) snprintf(b, sizeof b, "%s", pc.base);
    else if (is_abs(p)) snprintf(b, sizeof b, "%s", p);
    else {
        if (p[0] == '.' && (p[1] == '/' || p[1] == '\\')) p += 2;
#ifdef _WIN32
        snprintf(b, sizeof b, "%s\\%s", pc.base, p);
#else
        snprintf(b, sizeof b, "%s/%s", pc.base, p);
#endif
    }
    norm(b);
#ifndef _WIN32
    vbos_ci_path(b);                    /* names without case, as on Windows */
#endif
    return strdup(b);
}
static void add_path(const char *p, int first)
{
    char *a = absolute(p);
    if (!a) return;
    for (int i = 0; i < pc.n; i++)
        if (!strcmp(pc.paths[i], a)) {          /* there already: first moves it to the front */
            free(a);
            if (first && i) { char *t = pc.paths[i]; memmove(pc.paths + 1, pc.paths, sizeof *pc.paths * (size_t)i); pc.paths[0] = t; pc.gen++; }
            return;
        }
    char **np = realloc(pc.paths, sizeof *np * (size_t)(pc.n + 1));
    if (!np) { free(a); return; }
    pc.paths = np;
    if (first) { memmove(pc.paths + 1, pc.paths, sizeof *np * (size_t)pc.n); pc.paths[0] = a; }
    else pc.paths[pc.n] = a;
    pc.n++;
    pc.gen++;
}
static void clear_paths(void)
{
    for (int i = 0; i < pc.n; i++) free(pc.paths[i]);
    free(pc.paths); pc.paths = 0; pc.n = 0; pc.gen++;
}
static void set_trace(const char *v)
{
    while (*v == ' ') v++;
    if (!*v || !strcmp(v, "0")) { pc.trace = 0; return; }
    if (!strcmp(v, "1")) { pc.trace = 1; return; }
    char b[8192];
    if (is_abs(v)) snprintf(b, sizeof b, "%s", v);
#ifdef _WIN32
    else snprintf(b, sizeof b, "%s\\%s", pc.base, v);
#else
    else snprintf(b, sizeof b, "%s/%s", pc.base, v);
#endif
    snprintf(pc.tracefile, sizeof pc.tracefile, "%s", b);
    pc.trace = 2;
}

static void load(void)
{
    if (pc.loaded) return;
    pc.loaded = 1;
    char exe[4096] = "";
    const char *ide = getenv("VBRT_APP_PATH");  /* run from the IDE: the project's folder */
    vbos_exe_path(exe, sizeof exe);
    if (ide && *ide) snprintf(pc.base, sizeof pc.base, "%s", ide);
    else {
        snprintf(pc.base, sizeof pc.base, "%s", exe);
        char *s = strrchr(pc.base, '/'), *bs = strrchr(pc.base, '\\');
        if (bs > s) s = bs;
        if (s) *s = 0; else strcpy(pc.base, ".");
    }
    norm(pc.base);
    char name[1024] = "";                       /* <program>.components next to the program */
    {
        const char *s = strrchr(exe, '/'), *bs = strrchr(exe, '\\');
        if (bs > s) s = bs;
        snprintf(name, sizeof name, "%s", s ? s + 1 : exe);
        char *dot = strrchr(name, '.');
        if (dot && !strcasecmp(dot, ".exe")) *dot = 0;
    }
    const char *e = getenv("LBVC_PROBE_TRACE");
    char cfg[8192];
#ifdef _WIN32
    snprintf(cfg, sizeof cfg, "%s\\%s.components", pc.base, name);
#else
    snprintf(cfg, sizeof cfg, "%s/%s.components", pc.base, name);
    vbos_ci_path(cfg);
#endif
    FILE *f = name[0] ? fopen(cfg, "rb") : 0;
    int had = f != 0;
    if (f) {
        pc.files_first = 1;
        char line[4096];
        while (fgets(line, sizeof line, f)) {
            char *p = line;
            if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
            char *c = strchr(p, ';'); if (c) *c = 0;     /* a comment */
            size_t n = strlen(p);
            while (n && (p[n - 1] == '\r' || p[n - 1] == '\n' || p[n - 1] == ' ' || p[n - 1] == '\t')) p[--n] = 0;
            while (*p == ' ' || *p == '\t') p++;
            if (!*p || *p == '[' || *p == '#') continue;
            char *eq = strchr(p, '=');
            if (!eq) continue;
            *eq = 0;
            char *k = p, *v = eq + 1;
            n = strlen(k); while (n && (k[n - 1] == ' ' || k[n - 1] == '\t')) k[--n] = 0;
            while (*v == ' ' || *v == '\t') v++;
            if (!strcasecmp(k, "path") || !strcasecmp(k, "folder")) add_path(v, 0);
            else if (!strcasecmp(k, "order")) pc.files_first = strncasecmp(v, "reg", 3) != 0;
            else if (!strcasecmp(k, "trace")) set_trace(v);
        }
        fclose(f);
    }
    if (!pc.n) { add_path(".", 0); add_path("bin", 0); add_path("plugins", 0); }
    if (e && *e) set_trace(e);
    vb_probe_trace("folders: %s (%s first)%s%s", pc.n ? pc.paths[0] : "", pc.files_first ? "files" : "registry",
                   had ? ", from " : "", had ? cfg : "");
    for (int i = 1; i < pc.n; i++) vb_probe_trace("  then %s", pc.paths[i]);
}

int vb_probe_count(void) { load(); return pc.n; }
const char *vb_probe_folder(int i) { load(); return i >= 0 && i < pc.n ? pc.paths[i] : 0; }
int vb_probe_files_first(void) { load(); return pc.files_first; }
unsigned vb_probe_gen(void) { load(); return pc.gen; }
/* a folder of components more (the Automation Manager of Linux: --path; as the object's AddPath) */
void vb_probe_add(const char *dir, int first) { load(); add_path(dir, first); }

void vb_probe_trace(const char *fmt, ...)
{
    if (!pc.trace) return;
    char b[8192];
    va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    FILE *f = pc.trace == 2 ? fopen(pc.tracefile, "ab") : stderr;
    if (!f) return;
    fprintf(f, "probe: %s\n", b);
    if (f != stderr) fclose(f); else fflush(f);
}

/* the file a class comes from: com.c (Windows, a DLL / OCX), component.c (a plug-in); "" or 0 if none */
const char *(*vb_probe_find_hook_win)(const char *progid);

/* ---------------------------------------------------------------- LinBASIC.Components */
static vbvar pstr(const char *s) { return vb_v_s(vb_sfromutf8(s)); }
static vbvar comp_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)o;
    load();
    *found = 1;
    int set = kind == VBM_LET || kind == VBM_SET;
    if (!strcmp(name, "path")) {
        if (set) {
            vbs s = vb_v2s(argv[argc - 1]); if (vb_errpend) return vb_v_empty();
            char *p = strdup(vb_stoutf8(s));
            if (!p) { vb_raise(7); return vb_v_empty(); }
            clear_paths();
            for (char *t = p, *q; t && *t; t = q) {
                q = strchr(t, ';'); if (q) *q++ = 0;
                if (*t) add_path(t, 0);
            }
            free(p);
            vb_probe_trace("folders set: %s", pc.n ? pc.paths[0] : "(none)");
            for (int i = 1; i < pc.n; i++) vb_probe_trace("  then %s", pc.paths[i]);
            return vb_v_empty();
        }
        size_t cap = 1; for (int i = 0; i < pc.n; i++) cap += strlen(pc.paths[i]) + 1;
        char *b = calloc(cap, 1);
        if (!b) { vb_raise(7); return vb_v_empty(); }
        for (int i = 0; i < pc.n; i++) { if (i) strcat(b, ";"); strcat(b, pc.paths[i]); }
        vbvar r = pstr(b); free(b);
        return r;
    }
    if (!strcmp(name, "addpath")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbs s = vb_v2s(argv[0]); if (vb_errpend) return vb_v_empty();
        int first = argc > 1 && !vb_ismissing(argv[1]) && vb_v2bool(argv[1]);
        add_path(vb_stoutf8(s), first);
        vb_probe_trace("folder added: %s%s", vb_stoutf8(s), first ? " (first)" : "");
        return vb_v_empty();
    }
    if (!strcmp(name, "clearpaths")) { clear_paths(); return vb_v_empty(); }
    if (!strcmp(name, "registryfirst")) {
        if (set) { pc.files_first = !vb_v2bool(argv[argc - 1]); pc.gen++; return vb_v_empty(); }
        return vb_v_bool(pc.files_first ? 0 : -1);
    }
    if (!strcmp(name, "trace")) {
        if (set) {
            vbvar v = argv[argc - 1];
            if (v.vt == VT_BOOL) pc.trace = vb_v2bool(v) ? 1 : 0;
            else { vbs s = vb_v2s(v); if (vb_errpend) return vb_v_empty(); set_trace(vb_stoutf8(s)); }
            return vb_v_empty();
        }
        return pc.trace == 2 ? pstr(pc.tracefile) : vb_v_bool(pc.trace ? -1 : 0);
    }
    if (!strcmp(name, "refresh")) { pc.gen++; return vb_v_empty(); }
    if (!strcmp(name, "find")) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vbs s = vb_v2s(argv[0]); if (vb_errpend) return vb_v_empty();
        char *p = strdup(vb_stoutf8(s));
        if (!p) { vb_raise(7); return vb_v_empty(); }
        extern const char *vb_probe_plugin_find(const char *progid);   /* component.c */
        const char *r = vb_probe_plugin_find(p);
        if ((!r || !*r) && vb_probe_find_hook_win) r = vb_probe_find_hook_win(p);
        vbvar v = pstr(r ? r : "");
        free(p);
        return v;
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class cls_components = { "Components", sizeof(vbobjh), 0, 0, 0, 0, 0, 0, 0, 0, 0, comp_member };
const vb_class *vb_probe_progid(const char *low)
{
    return !strcmp(low, "linbasic.components") ? &cls_components : 0;
}
