/* winapi.inc - more Windows procedures for the Declares of programs on Linux (part of dll.c):
 * kernel32 (files, memory, modules, locale, time), advapi32 (the registry, kept in a file),
 * shell32 (ShellExecute, the special folders, SHFileOperation), user32 (rectangles, MessageBox),
 * comctl32, ole32, winmm, wininet (wininet.inc: HTTP and FTP over inet.c). The procedures of windows and drawing are in the forms runtime
 * (forms/winapi_gui.inc). Seen in the Planet Source Code test corpus: the procedures that VB6
 * programs call most.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <sys/statvfs.h>
#include <fnmatch.h>
#include <dirent.h>
#include <ctype.h>
#include <sys/stat.h>
#include <errno.h>

static vb_i32 *a_long(args *x, int i) { return (vb_i32 *)a_ptr(x, i, 4); }
static void put16(unsigned char *p, vb_u16 v) { memcpy(p, &v, 2); }
/* a result string into a buffer of the program: n = its size; the length written (without the 0) */
static vb_i64 put_text(char *buf, vb_i64 size, const char *v)
{
    size_t n = strlen(v);
    if (!buf || size <= 0) return (vb_i64)n + 1;
    if ((vb_i64)n + 1 > size) { memcpy(buf, v, (size_t)size - 1); buf[size - 1] = 0; return (vb_i64)n + 1; }
    memcpy(buf, v, n + 1);
    return (vb_i64)n;
}
/* a path of the program (C:\x\y.txt, x\y) as a path of this computer */
static void lpath(const char *in, char *out, size_t n)
{
    vb_i32 mk = vb_mark();
    vbs s = vb_sfromansi(in ? in : "", in ? (int)strlen(in) : 0);
    snprintf(out, n, "%s", vb_stoutf8(s));
    vb_release(mk);
    for (char *p = out; *p; p++) if (*p == '\\') *p = '/';
    if (((out[0] | 0x20) >= 'a' && (out[0] | 0x20) <= 'z') && out[1] == ':') memmove(out, out + 2, strlen(out + 2) + 1);
    if (!out[0]) snprintf(out, n, ".");
}

/* ---------------------------------------------------------------- user32: rectangles, MessageBox */
static vb_i64 u_SetRect(args *x)
{
    vb_i32 *r = (vb_i32 *)a_ptr(x, 0, 16);
    if (!r) return 0;
    r[0] = (vb_i32)a_int(x, 1); r[1] = (vb_i32)a_int(x, 2); r[2] = (vb_i32)a_int(x, 3); r[3] = (vb_i32)a_int(x, 4);
    return 1;
}
static vb_i64 u_SetRectEmpty(args *x) { vb_i32 *r = (vb_i32 *)a_ptr(x, 0, 16); if (r) memset(r, 0, 16); return r != 0; }
static vb_i64 u_CopyRect(args *x)
{
    vb_i32 *d = (vb_i32 *)a_ptr(x, 0, 16), *s = (vb_i32 *)a_ptr(x, 1, 16);
    if (!d || !s) return 0;
    memmove(d, s, 16);
    return 1;
}
static vb_i64 u_InflateRect(args *x)
{
    vb_i32 *r = (vb_i32 *)a_ptr(x, 0, 16), dx = (vb_i32)a_int(x, 1), dy = (vb_i32)a_int(x, 2);
    if (!r) return 0;
    r[0] -= dx; r[1] -= dy; r[2] += dx; r[3] += dy;
    return 1;
}
static vb_i64 u_OffsetRect(args *x)
{
    vb_i32 *r = (vb_i32 *)a_ptr(x, 0, 16), dx = (vb_i32)a_int(x, 1), dy = (vb_i32)a_int(x, 2);
    if (!r) return 0;
    r[0] += dx; r[1] += dy; r[2] += dx; r[3] += dy;
    return 1;
}
static int rect_empty(const vb_i32 *r) { return r[2] <= r[0] || r[3] <= r[1]; }
static vb_i64 u_IntersectRect(args *x)
{
    vb_i32 *d = (vb_i32 *)a_ptr(x, 0, 16), *a = (vb_i32 *)a_ptr(x, 1, 16), *b = (vb_i32 *)a_ptr(x, 2, 16);
    if (!d || !a || !b) return 0;
    vb_i32 r[4] = { a[0] > b[0] ? a[0] : b[0], a[1] > b[1] ? a[1] : b[1], a[2] < b[2] ? a[2] : b[2], a[3] < b[3] ? a[3] : b[3] };
    if (rect_empty(r)) { memset(d, 0, 16); return 0; }
    memcpy(d, r, 16);
    return 1;
}
static vb_i64 u_UnionRect(args *x)
{
    vb_i32 *d = (vb_i32 *)a_ptr(x, 0, 16), *a = (vb_i32 *)a_ptr(x, 1, 16), *b = (vb_i32 *)a_ptr(x, 2, 16);
    if (!d || !a || !b) return 0;
    if (rect_empty(a)) { memmove(d, b, 16); return !rect_empty(b); }
    if (rect_empty(b)) { memmove(d, a, 16); return 1; }
    vb_i32 r[4] = { a[0] < b[0] ? a[0] : b[0], a[1] < b[1] ? a[1] : b[1], a[2] > b[2] ? a[2] : b[2], a[3] > b[3] ? a[3] : b[3] };
    memcpy(d, r, 16);
    return 1;
}
static vb_i64 u_PtInRect(args *x)
{
    vb_i32 *r = (vb_i32 *)a_ptr(x, 0, 16);
    vb_i32 px = (vb_i32)a_int(x, 1), py = (vb_i32)a_int(x, 2);
    if (x->n == 2) { vb_i32 *p = (vb_i32 *)a_ptr(x, 1, 8); if (!p) return 0; px = p[0]; py = p[1]; }
    return r && px >= r[0] && px < r[2] && py >= r[1] && py < r[3];
}
static vb_i64 u_EqualRect(args *x)
{
    vb_i32 *a = (vb_i32 *)a_ptr(x, 0, 16), *b = (vb_i32 *)a_ptr(x, 1, 16);
    return a && b && !memcmp(a, b, 16);
}
static vb_i64 u_IsRectEmpty(args *x) { vb_i32 *r = (vb_i32 *)a_ptr(x, 0, 16); return !r || rect_empty(r); }
static vb_i64 u_MessageBoxA(args *x)
{
    vb_i32 mk = vb_mark();
    char *t = a_str(x, 1), *c = a_str(x, 2);
    vb_i32 r = vb_msgbox(vb_sfromansi(t ? t : "", t ? (int)strlen(t) : 0), (vb_i32)(a_int(x, 3) & 0xFFFF),
                         vb_sfromansi(c ? c : "", c ? (int)strlen(c) : 0));
    vb_release(mk);
    return r;
}
static vb_i64 u_CharUpperA(args *x) { char *s = a_str(x, 0); if (s) for (char *p = s; *p; p++) *p = (char)toupper((unsigned char)*p); return x->n ? a_int(x, 0) : 0; }
static vb_i64 u_CharLowerA(args *x) { char *s = a_str(x, 0); if (s) for (char *p = s; *p; p++) *p = (char)tolower((unsigned char)*p); return x->n ? a_int(x, 0) : 0; }
static vb_i64 ret0(args *x) { (void)x; return 0; }
static void cr_random(unsigned char *b, int n);
/* RtlCompareMemory(Source1, Source2, Length): the number of bytes that are the same before the first that is not */
static vb_i64 k_RtlCompareMemory(args *x)
{
    vb_i64 n = a_int(x, 2);
    if (n <= 0) return 0;
    const unsigned char *a = (const unsigned char *)a_ptr(x, 0, (vb_i32)n), *b = (const unsigned char *)a_ptr(x, 1, (vb_i32)n);
    if (!a || !b) return 0;
    if (!memcmp(a, b, (size_t)n)) return n;
    vb_i64 i = 0;
    while (i < n && a[i] == b[i]) i++;
    return i;
}
/* RtlGenRandom (advapi32's SystemFunction036): the bytes of the system's random source */
static vb_i64 k_RtlGenRandom(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 1);
    unsigned char *b = n > 0 ? (unsigned char *)a_ptr(x, 0, n) : 0;
    if (!b) return n == 0;
    cr_random(b, n);
    return 1;
}
static vb_i64 ret1(args *x) { (void)x; return 1; }

/* ---------------------------------------------------------------- kernel32: names, drives, modules */
static vb_i64 k_GetShortPathNameA(args *x)
{
    char *s = a_str(x, 0);
    return put_text(a_str(x, 1), a_int(x, 2), s ? s : "");
}
static vb_i64 k_GetFullPathNameA(args *x)
{
    char *s = a_str(x, 0), p[2048], cwd[1500] = "";
    if (!s) return 0;
    if (s[0] == '/' || s[0] == '\\' || (s[0] && s[1] == ':')) snprintf(p, sizeof p, "%s", s);
    else { if (!getcwd(cwd, sizeof cwd)) cwd[0] = 0; snprintf(p, sizeof p, "%s/%s", cwd, s); }
    return put_text(a_str(x, 2), a_int(x, 1), p);
}
static vb_u32 volume_serial(void)
{
    FILE *f = fopen("/etc/machine-id", "r");
    char id[64] = "linbasic";
    if (f) { if (!fgets(id, sizeof id, f)) id[0] = 0; fclose(f); }
    vb_u32 h = 2166136261u;
    for (char *p = id; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
    return h;
}
static vb_i64 k_GetVolumeInformationA(args *x)
{
    put_text(a_str(x, 1), a_int(x, 2), "");
    vb_i32 *serial = x->n > 3 ? a_long(x, 3) : 0, *maxc = x->n > 4 ? a_long(x, 4) : 0, *fl = x->n > 5 ? a_long(x, 5) : 0;
    if (x->n > 3 && x->a[3].kind == VBD_PTR && serial) *serial = (vb_i32)volume_serial();
    if (x->n > 4 && x->a[4].kind == VBD_PTR && maxc) *maxc = 255;
    if (x->n > 5 && x->a[5].kind == VBD_PTR && fl) *fl = 0x3;
    if (x->n > 6) put_text(a_str(x, 6), a_int(x, 7), "NTFS");
    return 1;
}
static vb_i64 k_GetLogicalDriveStringsA(args *x)
{
    char *b = a_str(x, 1);
    vb_i64 n = a_int(x, 0);
    if (!b || n < 5) return 4;
    memcpy(b, "C:\\\0\0", 5);
    return 4;
}
static vb_i64 k_GetLogicalDriveStringsW(args *x)   /* "C:\\" and the empty string after it, UTF-16 */
{
    vb_wchar *b = (vb_wchar *)a_ptr(x, 1, 10);
    vb_i64 n = a_int(x, 0);
    if (!b || n < 5) return 4;
    static const vb_wchar d[5] = { 'C', ':', '\\', 0, 0 };
    memcpy(b, d, sizeof d);
    return 4;
}
/* activation contexts (the manifest of comctl32 6 of cTaskDialog and others): nothing to do */
static vb_i64 k_CreateActCtx(args *x) { (void)x; return 0x00ACC001; }
static vb_i64 k_ActivateActCtx(args *x) { vb_i32 *c = (vb_i32 *)a_ptr(x, 1, 4); if (c) *c = 0x00ACC002; return 1; }
static vb_i64 k_GetLogicalDrives(args *x) { (void)x; return 4; }      /* C: */
static vb_i64 k_GetDriveTypeA(args *x)
{
    char *r = a_str(x, 0);
    if (r && *r && (r[0] | 0x20) != 'c' && r[1] == ':') return 1;    /* DRIVE_NO_ROOT_DIR */
    return 3;                                   /* DRIVE_FIXED */
}
static void disk_space(const char *root, unsigned long long *freeb, unsigned long long *total)
{
    char p[1024]; struct statvfs sv;
    lpath(root ? root : "/", p, sizeof p);
    if (p[0] == '/' && p[1] == 0) snprintf(p, sizeof p, "%s", getenv("HOME") ? getenv("HOME") : "/");
    if (statvfs(p, &sv) != 0 && statvfs("/", &sv) != 0) { *freeb = *total = 0; return; }
    *freeb = (unsigned long long)sv.f_bavail * sv.f_frsize; *total = (unsigned long long)sv.f_blocks * sv.f_frsize;
}
static vb_i64 k_GetDiskFreeSpaceA(args *x)
{
    unsigned long long fr, tot; disk_space(a_str(x, 0), &fr, &tot);
    vb_i32 *spc = a_long(x, 1), *bps = a_long(x, 2), *nfree = a_long(x, 3), *ntot = a_long(x, 4);
    if (spc) *spc = 8;
    if (bps) *bps = 512;
    unsigned long long c1 = fr / 4096, c2 = tot / 4096;
    if (nfree) *nfree = (vb_i32)(c1 > 0x7FFFFFFF ? 0x7FFFFFFF : c1);
    if (ntot) *ntot = (vb_i32)(c2 > 0x7FFFFFFF ? 0x7FFFFFFF : c2);
    return 1;
}
static vb_i64 k_GetDiskFreeSpaceExA(args *x)
{
    unsigned long long fr, tot; disk_space(a_str(x, 0), &fr, &tot);
    /* the 64-bit counts: as Currency (count / 10000) or as two Longs (a Type) - the same 8 bytes */
    for (int i = 1; i <= 3; i++) {
        unsigned char *p = (unsigned char *)a_ptr(x, i, 8);
        unsigned long long v = i == 2 ? tot : fr;
        if (p && x->a[i].kind == VBD_PTR) memcpy(p, &v, 8);
    }
    return 1;
}
static vb_i64 k_GetModuleHandleA(args *x) { (void)x; return 0x00400000; }
static vb_i64 k_GetModuleFileNameA(args *x)
{
    char p[1024] = "";
    ssize_t n = readlink("/proc/self/exe", p, sizeof p - 1);
    p[n > 0 ? n : 0] = 0;
    vb_i64 r = put_text(a_str(x, 1), a_int(x, 2), p);
    return r > a_int(x, 2) ? a_int(x, 2) : r;
}
static vb_i64 k_GetCurrentProcess(args *x) { (void)x; return -1; }
static vb_i64 k_GetCurrentThread(args *x) { (void)x; return -2; }
static vb_i64 k_GetCurrentThreadId(args *x) { (void)x; return (vb_i64)vb_app_threadid(); }   /* (gettid) */
static vb_i64 k_LoadLibraryA(args *x)
{
    char key[256], *n = a_str(x, 0);
    if (!n) return 0;
    lib_key(n, key, sizeof key);
    for (int i = 0; win_libs[i]; i++) if (!strcmp(win_libs[i], key)) return 0x10000000 + i * 0x10000;
    return 0;                                   /* another DLL: none on this computer */
}
/* GetProcAddress(hModule, name) of a DLL of Windows (LoadLibrary's numbers): a number not 0 for a procedure the
   runtime does (vbAccelerator's ComCtlVersion: comctl32's DllGetVersion - 0, version 4, kept its controls from the
   views of comctl32 6, the tiles), 0 else; the program calls it through its Declare, not this number */
static int api_known(const char *key, const char *name);   /* (dll.c) */
static vb_i64 k_GetProcAddress(args *x)
{
    vb_i64 h = a_int(x, 0);
    /* a procedure by its ordinal (lpProcName below 64K: wqweto's GetProcByOrdinal(GetModuleHandle("comctl32"), 410)
       of the MST, VbAsyncSocket): "#410", no string to read there (error 5 before, Phase 50) */
    char ord[16], *n;
    if (x->n > 1 && x->a[1].kind == VBD_INT && x->a[1].i >= 0 && x->a[1].i < 0x10000) {
        if (!x->a[1].i) return 0;
        snprintf(ord, sizeof ord, "#%d", (int)x->a[1].i); n = ord;
    } else n = a_str(x, 1);
    if (!n || h < 0x10000000 || (h & 0xFFFF)) return 0;
    int i = (int)((h - 0x10000000) / 0x10000);
    for (int k = 0; k <= i; k++) if (!win_libs[k]) return 0;
    if (!api_known(win_libs[i], n)) return 0;
    unsigned u = 0; for (const char *c = n; *c; c++) u = u * 31 + (unsigned char)*c;
    return h + 0x100 + (u & 0xFF00) / 0x100 * 0x10;
}
/* FindResource(W)(hModule, name, type), LoadResource, LockResource, SizeofResource, FreeResource: the version resource
   of a system DLL (RT_VERSION 16: fafalone's ucShellBrowse reads kernel32's to know the version of Windows) - 6.1.7601,
   as GetVersion; other resources of other modules: none (ERROR_RESOURCE_TYPE_NOT_FOUND) */
#define RES_VER 0x7E5E0010
static unsigned char res_ver[92];
/* The program's own module (App.hInstance, GetModuleHandle(vbNullString), 0): the resources of its .res (ResFile32,
   resource.c), as the .exe of VB6 has them (GitHub issue #14) - a handle RES_OWN + 16 * (index + 1) */
#define RES_OWN 0x7E600000
static int res_own_module(vb_i64 h) { return h == 0 || h == 0x00400000 || h == vb_app_hinstance(); }
/* a name of a resource: MAKEINTRESOURCE (below 64K) -> *id, else the name ("#123": the number) */
static int res_arg(args *x, int i, int wide, vb_i32 *id, char *nm, size_t cap)
{
    *id = 0; nm[0] = 0;
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_INT && (unsigned long long)a->i < 0x10000) { *id = (vb_i32)a->i; return 1; }
    if (wide) {
        const vb_wchar *w = a_wstr(x, i, 1);
        size_t k = 0;
        if (!w) return 0;
        for (; w[k] && k < cap - 1; k++) nm[k] = (char)(w[k] < 128 ? w[k] : '?');
        nm[k] = 0;
    } else {
        char *t = a_str(x, i);
        if (!t) return 0;
        snprintf(nm, cap, "%s", t);
    }
    if (nm[0] == '#') { *id = atoi(nm + 1); nm[0] = 0; }
    return 1;
}
static vb_i64 res_find(args *x, int iname, int itype, int wide)
{
    vb_i32 tid, nid, err = 1813;
    char tn[256], nn[256];
    if (!res_arg(x, itype, wide, &tid, tn, sizeof tn) || !res_arg(x, iname, wide, &nid, nn, sizeof nn)) { emu_lasterr = 1813; return 0; }
    vb_i32 i = vb_res_lookup(tid, tn[0] ? tn : 0, nid, nn[0] ? nn : 0, &err);
    if (!i) { emu_lasterr = err; return 0; }
    return RES_OWN + 16 * (vb_i64)i;
}
static const vb_res *res_of(vb_i64 h) { return h > RES_OWN && h < RES_OWN + 0x1000000 && !(h & 15) ? vb_res_at((vb_i32)((h - RES_OWN) / 16)) : 0; }
static vb_i64 k_FindResourceAny(args *x, int wide)
{
    if (res_own_module(a_int(x, 0))) return res_find(x, 1, 2, wide);
    if (a_int(x, 2) != 16) { emu_lasterr = 1813; return 0; }
    return RES_VER;
}
static vb_i64 k_FindResource(args *x) { return k_FindResourceAny(x, 0); }
static vb_i64 k_FindResourceW(args *x) { return k_FindResourceAny(x, 1); }
/* FindResourceEx(hModule, lpType, lpName, wLanguage): the language of the .res is not looked at */
static vb_i64 k_FindResourceExAny(args *x, int wide)
{
    if (res_own_module(a_int(x, 0))) return res_find(x, 2, 1, wide);
    emu_lasterr = 1813;
    return 0;
}
static vb_i64 k_FindResourceExA(args *x) { return k_FindResourceExAny(x, 0); }
static vb_i64 k_FindResourceExW(args *x) { return k_FindResourceExAny(x, 1); }
/* LoadString(hInstance, uID, lpBuffer, cchBufferMax) of the program's string table: the characters copied (with a 0
   after them), 0 if there is no such string; LoadStringW with cchBufferMax 0: a pointer to the string (not ended
   by a 0), its length */
static vb_i64 res_string(vb_i32 uid, const unsigned char **p)
{
    vb_i32 i = vb_res_lookup(6, 0, ((uid >> 4) & 0xFFF) + 1, 0, 0);
    const vb_res *r = vb_res_at(i);
    if (!r) return 0;
    const unsigned char *q = r->data, *end = r->data + r->size;
    for (int k = 0; k < 16 && q + 2 <= end; k++) {
        int len = q[0] | q[1] << 8;
        q += 2;
        if (k == (uid & 15)) { *p = q; return q + 2 * len <= end ? len : 0; }
        q += 2 * len;
    }
    return 0;
}
static vb_i64 k_LoadStringA(args *x)
{
    const unsigned char *p = 0;
    vb_i64 len = res_own_module(a_int(x, 0)) ? res_string((vb_i32)a_int(x, 1), &p) : 0;
    vb_i64 cap = a_int(x, 3);
    char *b = a_str(x, 2);
    if (!b || cap <= 0) return 0;
    if (!len) { b[0] = 0; return 0; }
    vb_i32 mk = vb_mark();
    vbs t = vb_stmp((vb_i32)len);
    for (vb_i64 k = 0; k < len; k++) t.p[k] = (vb_wchar)(p[2 * k] | p[2 * k + 1] << 8);
    int an = 0; char *c = vb_stoansi(t, &an);
    if (an > cap - 1) an = (int)cap - 1;
    memcpy(b, c, (size_t)an); b[an] = 0;
    vb_release(mk);
    return an;
}
static vb_i64 k_LoadStringW(args *x)
{
    const unsigned char *p = 0;
    vb_i64 len = res_own_module(a_int(x, 0)) ? res_string((vb_i32)a_int(x, 1), &p) : 0;
    vb_i64 cap = a_int(x, 3);
    if (cap == 0) {
        vb_i64 *pp = (vb_i64 *)a_ptr(x, 2, 4);
        if (pp && len) { vb_i32 v = (vb_i32)vb_varptr((void *)p, (vb_i32)len * 2); memcpy(pp, &v, 4); }
        return len;
    }
    vb_wchar *b = (vb_wchar *)a_ptr(x, 2, (vb_i32)(cap > 0 ? cap * 2 : 2));
    if (!b || cap <= 0) return 0;
    if (len > cap - 1) len = cap - 1;
    for (vb_i64 k = 0; k < len; k++) b[k] = (vb_wchar)(p[2 * k] | p[2 * k + 1] << 8);
    b[len] = 0;
    return len;
}
static vb_i64 k_LoadResource(args *x)
{
    vb_i64 h = a_int(x, 1);
    if (res_of(h)) return h;
    return h == RES_VER ? RES_VER : 0;
}
static vb_i64 k_LockResource(args *x)
{
    const vb_res *r = res_of(a_int(x, 0));
    if (r) return vb_varptr((void *)r->data, r->size > 0 ? r->size : 1);
    if (a_int(x, 0) != RES_VER) return 0;
    unsigned char *b = res_ver;
    memset(b, 0, sizeof res_ver);
    vb_u16 len = sizeof res_ver, vlen = 52; memcpy(b, &len, 2); memcpy(b + 2, &vlen, 2);
    static const char key[] = "VS_VERSION_INFO";
    for (int i = 0; key[i]; i++) b[6 + 2 * i] = (unsigned char)key[i];
    vb_u32 f[13] = { 0xFEEF04BDu, 0x10000u, 0x60001u, 0x1DB1446Au, 0x60001u, 0x1DB1446Au, 0x3F, 0, 0x40004u, 2, 0, 0, 0 };
    memcpy(b + 40, f, sizeof f);                /* VS_FIXEDFILEINFO: 6.1.7601.17514, VOS_NT_WINDOWS32, VFT_DLL */
    return vb_varptr(b, (vb_i32)sizeof res_ver);
}
static vb_i64 k_SizeofResource(args *x)
{
    const vb_res *r = res_of(a_int(x, 1));
    if (r) return r->size;
    return a_int(x, 1) == RES_VER ? (vb_i64)sizeof res_ver : 0;
}
/* ole32: CoCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv) of a class no program here has (the classes of
   the runtime: New / CreateObject) - REGDB_E_CLASSNOTREG; CreateStreamOnHGlobal(hGlobal, fDeleteOnRelease, ppstm):
   no IStream (E_OUTOFMEMORY: ucShellBrowse then draws its ratings as text) */
/* ntdll on Linux: the directory functions fafalone's ucShellBrowse lists a folder with (its high-performance loader):
   RtlInitUnicodeString, RtlFreeUnicodeString (the program's own buffer: nothing), NtCreateFile of a directory
   (OBJECT_ATTRIBUTES' name "\??\C:\x" - the runtime's C:\x is /x - or a path of Linux), NtQueryDirectoryFile with
   FileDirectoryInformation (1): FILE_DIRECTORY_INFORMATION records, as many as fit (one with ReturnSingleEntry), then
   STATUS_NO_MORE_FILES; NtClose */
typedef struct { char name[256]; int dir; long long size; long long mt, at, ct; unsigned attr; } ntent;
typedef struct { int used; ntent *e; int n, pos; } ntdir;
static ntdir ntdirs[64];
static vb_i64 nt_RtlInitUnicodeString(args *x)
{
    unsigned char *us = (unsigned char *)a_ptr(x, 0, 8);
    vb_i32 src = (vb_i32)a_int(x, 1);
    const vb_wchar *w = src ? (const vb_wchar *)vb_ptr_try(src, 2) : 0;
    if (!us) return 0;
    vb_u16 n = (vb_u16)(w ? wlen(w) * 2 : 0), m = (vb_u16)(w ? n + 2 : 0);
    memcpy(us, &n, 2); memcpy(us + 2, &m, 2); memcpy(us + 4, &src, 4);
    return 0;
}
static int nt_cmp(const void *a, const void *b) { return strcasecmp(((const ntent *)a)->name, ((const ntent *)b)->name); }
static long long nt_ft(struct timespec t) { return ((long long)t.tv_sec + 11644473600LL) * 10000000LL + t.tv_nsec / 100; }
static vb_i64 nt_NtCreateFile(args *x)
{
    vb_i32 *ph = (vb_i32 *)a_ptr(x, 0, 4);
    unsigned char *oa = (unsigned char *)a_ptr(x, 2, 24);
    if (!ph || !oa) return (vb_i32)0xC000000D;  /* STATUS_INVALID_PARAMETER */
    *ph = -1;
    vb_i32 un; memcpy(&un, oa + 8, 4);
    unsigned char *us = un ? (unsigned char *)vb_ptr_try(un, 8) : 0;
    if (!us) return (vb_i32)0xC000000D;
    vb_u16 len; vb_i32 buf; memcpy(&len, us, 2); memcpy(&buf, us + 4, 4);
    const vb_wchar *w = buf ? (const vb_wchar *)vb_ptr_try(buf, len > 0 ? len : 2) : 0;
    if (!w) return (vb_i32)0xC000000D;
    vb_i32 mk = vb_mark();
    char *u = vb_stoutf8(vb_slit(w, len / 2));
    char path[4096]; snprintf(path, sizeof path, "%s", u ? u : "");
    vb_release(mk);
    char *p = path;
    if (!strncmp(p, "\\??\\", 4)) p += 4;
    if (isalpha((unsigned char)p[0]) && p[1] == ':') p += 2;
    for (char *q = p; *q; q++) if (*q == '\\') *q = '/';
    if (!*p) p = (char *)"/";
    DIR *d = opendir(p);
    if (!d) return (vb_i32)0xC0000034;          /* STATUS_OBJECT_NAME_NOT_FOUND */
    int k = 0;
    while (k < 64 && ntdirs[k].used) k++;
    if (k == 64) { closedir(d); return (vb_i32)0xC000009A; }   /* STATUS_INSUFFICIENT_RESOURCES */
    ntdir *nd = &ntdirs[k];
    memset(nd, 0, sizeof *nd); nd->used = 1;
    int cap = 0;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (nd->n == cap) { cap = cap ? cap * 2 : 64; ntent *ne = (ntent *)realloc(nd->e, (size_t)cap * sizeof *ne); if (!ne) break; nd->e = ne; }
        ntent *e = &nd->e[nd->n];
        memset(e, 0, sizeof *e);
        snprintf(e->name, sizeof e->name, "%s", de->d_name);
        char fp[4352]; snprintf(fp, sizeof fp, "%s/%s", p, de->d_name);
        struct stat st;
        if (stat(fp, &st) && lstat(fp, &st)) continue;
        e->dir = S_ISDIR(st.st_mode);
        e->size = e->dir ? 0 : (long long)st.st_size;
        e->mt = nt_ft(st.st_mtim); e->at = nt_ft(st.st_atim); e->ct = nt_ft(st.st_ctim);
        e->attr = e->dir ? 0x10 : 0x20;
        if (de->d_name[0] == '.' && strcmp(de->d_name, ".") && strcmp(de->d_name, "..")) e->attr |= 0x2;   /* HIDDEN */
        if (!(st.st_mode & S_IWUSR)) e->attr |= 0x1;   /* READONLY */
        nd->n++;
    }
    closedir(d);
    if (nd->n > 1) qsort(nd->e, (size_t)nd->n, sizeof *nd->e, nt_cmp);
    *ph = 0x7E6E0000 + k;
    unsigned char *io = (unsigned char *)a_ptr(x, 3, 8);
    if (io) { vb_i32 z = 0, inf = 1; memcpy(io, &z, 4); memcpy(io + 4, &inf, 4); }   /* (FILE_OPENED) */
    return 0;
}
static ntdir *nt_of(vb_i64 h) { int k = (int)(h - 0x7E6E0000); return k >= 0 && k < 64 && ntdirs[k].used ? &ntdirs[k] : 0; }
static vb_i64 nt_NtQueryDirectoryFile(args *x)
{
    ntdir *nd = nt_of(a_int(x, 0));
    vb_i32 len = (vb_i32)a_int(x, 6);
    unsigned char *b = len > 0 ? (unsigned char *)a_ptr(x, 5, len) : 0, *io = (unsigned char *)a_ptr(x, 4, 8);
    if (!nd) return (vb_i32)0xC0000008;         /* STATUS_INVALID_HANDLE */
    if (!b) return (vb_i32)0xC000000D;
    if (a_int(x, 7) != 1) return (vb_i32)0xC0000003;   /* STATUS_INVALID_INFO_CLASS: only FileDirectoryInformation */
    if (x->n > 10 && a_int(x, 10)) nd->pos = 0; /* RestartScan */
    int single = a_int(x, 8) != 0, off = 0, last = -1, cnt = 0;
    while (nd->pos < nd->n) {
        ntent *e = &nd->e[nd->pos];
        vb_i32 m = vb_mark();
        vbs ws = vb_sfromutf8(e->name);
        int need = 64 + ws.len * 2, rec = (need + 7) & ~7;
        if (off + need > len) { vb_release(m); break; }
        unsigned char *r = b + off;
        memset(r, 0, (size_t)(off + rec <= len ? rec : need));
        vb_u32 idx = (vb_u32)nd->pos; memcpy(r + 4, &idx, 4);
        memcpy(r + 8, &e->ct, 8); memcpy(r + 16, &e->at, 8); memcpy(r + 24, &e->mt, 8); memcpy(r + 32, &e->ct, 8);
        long long alloc = (e->size + 4095) / 4096 * 4096;
        memcpy(r + 40, &e->size, 8); memcpy(r + 48, &alloc, 8);
        memcpy(r + 56, &e->attr, 4);
        vb_u32 fl = (vb_u32)ws.len * 2; memcpy(r + 60, &fl, 4);
        if (ws.len) memcpy(r + 64, ws.p, (size_t)ws.len * 2);
        vb_release(m);
        if (last >= 0) { vb_u32 nx = (vb_u32)(off - last); memcpy(b + last, &nx, 4); }
        last = off; off += rec; nd->pos++; cnt++;
        if (single) break;
    }
    if (!cnt) {
        if (io) { vb_i32 st = (vb_i32)0x80000006, z = 0; memcpy(io, &st, 4); memcpy(io + 4, &z, 4); }
        return nd->pos >= nd->n ? (vb_i32)0x80000006 : (vb_i32)0x80000005;   /* STATUS_NO_MORE_FILES / BUFFER_OVERFLOW */
    }
    if (io) { vb_i32 z = 0, inf = off; memcpy(io, &z, 4); memcpy(io + 4, &inf, 4); }
    return 0;
}
static vb_i64 nt_NtClose(args *x)
{
    ntdir *nd = nt_of(a_int(x, 0));
    if (!nd) return 0;
    free(nd->e); memset(nd, 0, sizeof *nd);
    return 0;
}
static vb_i64 o_CoCreateInstance(args *x) { void *p = x->n > 4 ? a_ptr(x, 4, 4) : 0; if (p) memset(p, 0, 4); return (vb_i32)0x80040154; }
/* a memory stream of the runtime (IStream): CreateStreamOnHGlobal(hGlobal, fDeleteOnRelease, ppstm) - the bytes of
   the block, or none - and SHCreateMemStream(pInit, cbInit) of shlwapi (#12); what takes it: GDI+'s
   GdipLoadImageFromStream / GdipSaveImageToStream (forms: vb_memstm_bytes / vb_memstm_put), so NinePatch's,
   AlphaBlendImage's, ucShellBrowse's and VBCCR's pictures from arrays of bytes load. Its methods of IStream through a
   vtable are not there (DispCallFunc of VbQRCodegen). */
typedef struct { vbobjh h; unsigned char *b; vb_i64 n, cap, pos; char *file; } memstm;   /* (file: SHCreateStreamOnFile's) */
static int gmem_find(vb_i32 h, const void **p, vb_i64 *n, int release);
static void memstm_clear(vbobj o) { memstm *m = (memstm *)o; free(m->b); m->b = 0; m->n = m->cap = m->pos = 0; free(m->file); m->file = 0; }
static const vb_class CLS_MEMSTM = { "IStream", (vb_i32)sizeof(memstm), 0, 0, memstm_clear, 0, 0, 0, 0, 0, 0, 0 };
static vbobj memstm_new(const void *p, vb_i64 n)
{
    vbobj o = vb_onew(&CLS_MEMSTM);
    if (!o) return 0;
    memstm *m = (memstm *)o;
    if (n > 0) {
        if (!(m->b = (unsigned char *)malloc((size_t)n))) return o;
        if (p) memcpy(m->b, p, (size_t)n); else memset(m->b, 0, (size_t)n);
        m->n = m->cap = n;
    }
    return o;
}
static memstm *memstm_of(vbobj o)
{
    if (o && o->main) o = o->main;
    return o && o->cls == &CLS_MEMSTM ? (memstm *)o : 0;
}
/* the stream an argument stands for: a ByVal object (its ObjPtr number), the object itself */
static memstm *memstm_arg(const vb_dllarg *a)
{
    if (!a) return 0;
    if (a->kind == VBD_OBJ) return memstm_of((vbobj)a->p);
    if (a->kind != VBD_INT || !a->i) return 0;
    amap *m = map_find(a->i, 1);
    if (m && m->fake == a->i && (m->kind == 5 || m->kind == 0)) return memstm_of((vbobj)m->real);
    return 0;
}
int vb_memstm_bytes(const vb_dllarg *a, const unsigned char **p, vb_i64 *n)
{
    memstm *m = memstm_arg(a);
    if (!m) return 0;
    *p = m->b; *n = m->n;
    return 1;
}
int vb_memstm_put(const vb_dllarg *a, const void *p, vb_i64 n)   /* (GdipSaveImageToStream: at its position) */
{
    memstm *m = memstm_arg(a);
    if (!m || n < 0) return 0;
    if (m->pos + n > m->cap) {
        vb_i64 c = (m->pos + n) * 2;
        unsigned char *b = (unsigned char *)realloc(m->b, (size_t)c);
        if (!b) return 0;
        m->b = b; m->cap = c;
    }
    memcpy(m->b + m->pos, p, (size_t)n);
    m->pos += n;
    if (m->pos > m->n) m->n = m->pos;
    return 1;
}
/* (a Declare ... As IUnknown that gives such a stream: the object, its reference - com.c vb_com_from_unk) */
static vbobj memstm_made[16]; static int memstm_nmade;
vbobj vb_memstm_from(void *p)
{
    for (int i = 0; p && i < memstm_nmade; i++)
        if (memstm_made[i] == (vbobj)p) { memstm_made[i] = memstm_made[--memstm_nmade]; return (vbobj)p; }
    return 0;
}
static vbobj memstm_slot(args *x, int i, vbobj s)   /* ppstm As Any / As IStream: the program's object variable */
{
    vbobj *d = 0;
    if (i < x->n && x->a[i].kind == VBD_OREF) d = (vbobj *)x->a[i].p;
    if (!d) d = obj_slot(x, i);
    if (d) { vb_oset(d, s); return s; }
    if (i < x->n && x->a[i].kind == VBD_PTR && x->a[i].p) {   /* (an object variable ByRef: the slot of call() gets
                                                                 its number, the variable the object - as
                                                                 OleCreatePictureIndirect) */
        vb_oaddref(s);
        vb_i64 n = map_addr_k(s, (vb_i32)sizeof(vbobjh), 5);
        memcpy(x->a[i].p, &n, sizeof n);
        return s;
    }
    return 0;
}
static vb_i64 o_CreateStreamOnHGlobal(args *x)
{
    vb_i32 h = (vb_i32)a_int(x, 0);
    const void *p = 0; vb_i64 n = 0;
    if (h && !gmem_find(h, &p, &n, a_int(x, 1) != 0)) return (vb_i32)0x80070057;   /* E_INVALIDARG */
    vbobj s = memstm_new(p, n);
    if (!s) return (vb_i32)0x8007000E;
    if (!memstm_slot(x, 2, s)) return (vb_i32)0x80004003;   /* E_POINTER */
    return 0;
}
/* the running object table of oleaut32 - RegisterActiveObject(pUnk, rclsid, dwFlags, pdwRegister),
   RevokeActiveObject(dwRegister, pvReserved), GetActiveObject(rclsid, pvReserved, ppunk) (wqweto's RotServer): Wine's,
   through the host of COM (comhost.c), which the other programs of the same prefix share, so that RotClient finds the
   object RotServerUI registered and calls it; without Wine, the program's own table. GetActiveObject in the program
   that registered the object: the object itself */
static struct { vb_i32 cookie, host, strong; char clsid[40]; vbobj o; } rot[32];
static int nrot; static vb_i32 rot_next = 0x2D10;
static void rot_guid(const unsigned char *g, char *t)
{
    vb_u32 d1; vb_u16 d2, d3;
    memcpy(&d1, g, 4); memcpy(&d2, g + 4, 2); memcpy(&d3, g + 6, 2);
    sprintf(t, "{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", d1, d2, d3, g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
}
static vbobj rot_obj(args *x, int i)            /* ByVal pUnk As IUnknown: the object (VBD_OBJ) or its ObjPtr number */
{
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_OBJ) return vb_oid((vbobj)a->p);
    if (a->kind == VBD_OREF) return a->p ? vb_oid(*(vbobj *)a->p) : 0;
    if (a->kind != VBD_INT || !a->i) return 0;
    amap *m = map_find(a->i, 1);
    return m && m->fake == a->i && m->kind == 5 ? vb_oid((vbobj)m->real) : 0;
}
static vb_i64 o_RegisterActiveObject(args *x)
{
    vbobj o = rot_obj(x, 0);
    const unsigned char *g = (const unsigned char *)a_ptr(x, 1, 16);
    vb_i32 flags = (vb_i32)a_int(x, 2);
    if (!o || !g) return (vb_i32)0x80070057;   /* E_INVALIDARG */
    if (vb_obj_private(o)) return (vb_i32)0x800A0062;   /* an object of a private class: VB6 does not marshal it */
    if (nrot == (int)(sizeof rot / sizeof *rot)) return (vb_i32)0x8007000E;
    char t[40]; rot_guid(g, t);
    vb_i32 cookie = 0, hr = vb_comhost_regactive(o, t, flags, &cookie);
    if (hr != 0 && hr != -1) return hr;
    rot[nrot].host = hr == 0;
    rot[nrot].cookie = hr == 0 ? cookie : rot_next++;
    rot[nrot].strong = 1;                       /* (held, ACTIVEOBJECT_WEAK too: no object of the table goes before
                                                   RevokeActiveObject - the host holds the one it registered as well) */
    rot[nrot].o = o;                            /* (GetActiveObject of this program: the object itself, as COM gives) */
    if (rot[nrot].strong) vb_oaddref(o);
    memcpy(rot[nrot].clsid, t, sizeof t);
    vb_i32 *pc = x->n > 3 ? (vb_i32 *)a_ptr(x, 3, 4) : 0;
    if (pc) *pc = rot[nrot].cookie;
    nrot++;
    return 0;
}
static vb_i64 o_RevokeActiveObject(args *x)
{
    vb_i32 c = (vb_i32)a_int(x, 0);
    for (int i = 0; i < nrot; i++) {
        if (rot[i].cookie != c) continue;
        int host = rot[i].host, strong = rot[i].strong; vbobj o = rot[i].o;
        rot[i] = rot[--nrot];
        vb_i32 hr = host ? vb_comhost_revoke(c) : 0;
        if (strong && o) vb_orelease(o);
        return hr == -1 ? 0 : hr;
    }
    return (vb_i32)0x80070057;
}
static vb_i64 o_GetActiveObject(args *x)
{
    const unsigned char *g = (const unsigned char *)a_ptr(x, 0, 16);
    if (!g) return (vb_i32)0x80070057;
    char t[40]; rot_guid(g, t);
    for (int i = 0; i < nrot; i++)
        if (rot[i].o && !strcmp(rot[i].clsid, t))
            return memstm_slot(x, 2, rot[i].o) ? 0 : (vb_i32)0x80004003;
    vbobj o = 0;
    vb_i32 hr = vb_comhost_getactive(t, &o);
    if (hr == -1 || !o) return hr == -1 || hr == 0 ? (vb_i32)0x800401E3 : hr;   /* MK_E_UNAVAILABLE */
    vb_i64 r = memstm_slot(x, 2, o) ? 0 : (vb_i32)0x80004003;
    vb_orelease(o);
    return r;
}
static vb_i64 sh_SHCreateMemStream(args *x)
{
    vb_i64 n = a_int(x, 1);
    const void *p = n > 0 ? a_ptr(x, 0, (vb_i32)n) : 0;
    vbobj s = memstm_new(p, n > 0 ? n : 0);
    if (!s) return 0;
    vb_oaddref(s);                              /* (the reference the caller takes: vb_com_from_unk) */
    if (memstm_nmade < 16) memstm_made[memstm_nmade++] = s;
    return (vb_i64)(intptr_t)s;
}
/* ---- IStream of a memory stream through its vtable (Phase 59: DispCallFunc of wqweto's VbVncServer - DispCallByVtbl
   of Read 3, Write 4, Seek 5, SetSize 6, Stat 12; QueryInterface / AddRef / Release 0-2). The arguments are the
   program's Variants: numbers of its memory, a Currency for the LARGE_INTEGERs. 1: done (*hr) */
static void *ms_ptr(vbvar *v, vb_i32 n) { vb_i64 a = vb_v2ll(*v); return a ? vb_ptr_try(a, n > 0 ? n : 1) : 0; }
static vb_i64 ms_ll(vbvar *v) { return v->vt == VT_CY ? v->u.cy : vb_v2ll(*v); }
static int memstm_dispcall(vbobj o, int slot, int n, vbvar **v, vb_i32 *hr)
{
    memstm *m = memstm_of(o);
    if (!m) return 0;
    *hr = 0;
    switch (slot) {
    case 1: vb_oaddref(o); *hr = o->refs; return 1;
    case 2: { vb_i32 c = o->refs - 1; vb_orelease(o); *hr = c < 0 ? 0 : c; return 1; }
    case 3: case 4: {                           /* Read / Write (pv, cb, pcb) */
        vb_i32 cb = n > 1 ? (vb_i32)vb_v2ll(*v[1]) : 0;
        if (cb < 0) cb = 0;
        unsigned char *p = n > 0 && cb ? (unsigned char *)ms_ptr(v[0], cb) : 0;
        vb_i32 *pcb = n > 2 ? (vb_i32 *)ms_ptr(v[2], 4) : 0;
        if (cb && !p) { *hr = (vb_i32)0x80030009; return 1; }   /* STG_E_INVALIDPOINTER */
        if (slot == 3) {
            vb_i64 k = m->n - m->pos;
            if (k > cb) k = cb;
            if (k < 0) k = 0;
            if (k) memcpy(p, m->b + m->pos, (size_t)k);
            m->pos += k;
            if (pcb) *pcb = (vb_i32)k;
            *hr = k < cb ? 1 : 0;               /* S_FALSE at the end */
        } else {
            if (m->pos + cb > m->cap) {
                vb_i64 c = (m->pos + cb) * 2;
                unsigned char *nb = (unsigned char *)realloc(m->b, (size_t)c);
                if (!nb) { *hr = (vb_i32)0x8007000E; return 1; }
                m->b = nb; m->cap = c;
            }
            if (cb) memcpy(m->b + m->pos, p, (size_t)cb);
            if (cb && m->file) {                /* (a stream of a file: written through) */
                FILE *f = fopen(m->file, "r+b");
                if (!f || fseek(f, (long)m->pos, SEEK_SET) || fwrite(p, 1, (size_t)cb, f) != (size_t)cb) {
                    if (f) fclose(f);
                    *hr = (vb_i32)0x8003001D;   /* STG_E_WRITEFAULT */
                    return 1;
                }
                fclose(f);
            }
            m->pos += cb;
            if (m->pos > m->n) m->n = m->pos;
            if (pcb) *pcb = cb;
        }
        return 1;
    }
    case 5: {                                   /* Seek (dlibMove, dwOrigin, plibNewPosition) */
        vb_i64 mv = n > 0 ? ms_ll(v[0]) : 0;
        vb_i32 org = n > 1 ? (vb_i32)vb_v2ll(*v[1]) : 0;
        vb_i64 np = org == 0 ? mv : org == 1 ? m->pos + mv : org == 2 ? m->n + mv : -1;
        if (np < 0) { *hr = (vb_i32)0x80030019; return 1; }   /* STG_E_INVALIDFUNCTION */
        m->pos = np;
        if (n > 2) { vb_i64 *q = (vb_i64 *)ms_ptr(v[2], 8); if (q) *q = np; }
        return 1;
    }
    case 6: {                                   /* SetSize (libNewSize) */
        vb_i64 ns = n > 0 ? ms_ll(v[0]) : 0;
        if (ns < 0) { *hr = (vb_i32)0x80070057; return 1; }
        if (ns > m->cap) {
            unsigned char *nb = (unsigned char *)realloc(m->b, (size_t)ns);
            if (!nb) { *hr = (vb_i32)0x8007000E; return 1; }
            memset(nb + m->n, 0, (size_t)(ns - m->n));
            m->b = nb; m->cap = ns;
        }
        m->n = ns;
        if (m->file && truncate(m->file, (off_t)ns)) *hr = (vb_i32)0x8003001D;
        return 1;
    }
    case 8: case 9: return 1;                   /* Commit, Revert */
    case 12: {                                  /* Stat (pstatstg, grfStatFlag): STATSTG of 32-bit Windows (72 bytes) */
        unsigned char *st = n > 0 ? (unsigned char *)ms_ptr(v[0], 72) : 0;
        if (!st) { *hr = (vb_i32)0x80030009; return 1; }
        memset(st, 0, 72);
        vb_i32 type = 2;                        /* STGTY_STREAM */
        memcpy(st + 4, &type, 4); memcpy(st + 8, &m->n, 8);
        return 1;
    }
    case 0: {
        vb_i32 *out = n > 1 ? (vb_i32 *)ms_ptr(v[1], 4) : 0;
        if (!out) { *hr = (vb_i32)0x80004003; return 1; }
        vb_oaddref(o); *out = vb_objmap(o);
        return 1;
    }
    }
    *hr = (vb_i32)0x80004001;
    return 1;
}
/* SHCreateStreamOnFileW / A(pszFile, grfMode, ppstm), SHCreateStreamOnFileEx(pszFile, grfMode, dwAttributes, fCreate,
   pstmTemplate, ppstm) of shlwapi (Phase 59: wqweto's cHttpDownload, VbVncServer's file transfer): a memory stream of
   the file's bytes, its writes written through to the file. STGM_CREATE (&H1000) / fCreate: a new empty file; else
   the file must be there (ERROR_FILE_NOT_FOUND) */
static vb_wchar *wp_arg(args *x, int i, vb_i32 bytes);
static vb_i32 wp_len(const vb_wchar *w);
static vb_i64 sh_stream_file(args *x, const char *name, int create, int out)
{
    char f[1500];
    if (!name || !*name) return (vb_i32)0x80070057;
    lpath(name, f, sizeof f);
    vb_i32 mode = (vb_i32)a_int(x, 1);
    FILE *h = 0;
    if (create) h = fopen(f, "w+b");
    else h = fopen(f, (mode & 3) ? "r+b" : "rb");
    if (!h) return errno == ENOENT ? (vb_i32)0x80070002 : errno == EACCES ? (vb_i32)0x80070005 : (vb_i32)0x80004005;
    unsigned char *b = 0; long n = 0;
    if (!create && !fseek(h, 0, SEEK_END) && (n = ftell(h)) > 0 && !fseek(h, 0, SEEK_SET)) {
        b = (unsigned char *)malloc((size_t)n);
        if (!b || fread(b, 1, (size_t)n, h) != (size_t)n) { free(b); fclose(h); return (vb_i32)0x8007000E; }
    }
    fclose(h);
    vbobj s = memstm_new(b, n > 0 ? n : 0);
    free(b);
    if (!s) return (vb_i32)0x8007000E;
    memstm *m = (memstm *)s;
    if ((mode & 3) || create) m->file = strdup(f);
    if (!memstm_slot(x, out, s)) return (vb_i32)0x80004003;
    return 0;
}
static vb_i64 sh_SHCreateStreamOnFileW(args *x)
{
    const vb_wchar *w = wp_arg(x, 0, 2);
    if (!w) return (vb_i32)0x80070057;
    vb_i32 mk = vb_mark();
    vbs s = { (vb_wchar *)w, wp_len(w), 0 };
    vb_i64 r = sh_stream_file(x, vb_stoutf8(s), (a_int(x, 1) & 0x1000) != 0, 2);
    vb_release(mk);
    return r;
}
static vb_i64 sh_SHCreateStreamOnFileA(args *x) { return sh_stream_file(x, a_str(x, 0), (a_int(x, 1) & 0x1000) != 0, 2); }
static vb_i64 sh_SHCreateStreamOnFileEx(args *x)
{
    const vb_wchar *w = wp_arg(x, 0, 2);
    if (!w) return (vb_i32)0x80070057;
    vb_i32 mk = vb_mark();
    vbs s = { (vb_wchar *)w, wp_len(w), 0 };
    vb_i64 r = sh_stream_file(x, vb_stoutf8(s), (a_int(x, 1) & 0x1000) != 0 || a_int(x, 3) != 0, 5);
    vb_release(mk);
    return r;
}
/* ---- WIC (windowscodecs): the encoders of JPEG and PNG of wqweto's VbVncServer (the Tight encoding's JPEG) through the
   flat procedures of windowscodecs.dll - WICCreateImagingFactory_Proxy, IWICImagingFactory_CreateStream_Proxy,
   _CreateEncoder_Proxy, _CreateBitmapFromMemory_Proxy, IWICStream_InitializeFromIStream_Proxy,
   IWICBitmapEncoder_Initialize / CreateNewFrame / Commit_Proxy, IPropertyBag2_Write_Proxy (ImageQuality),
   IWICBitmapFrameEncode_Initialize / SetSize / WriteSource / Commit_Proxy: objects of the runtime; the picture made
   by the forms runtime (Qt: vb_img_encode_hook) into the memory stream of the IWICStream at its position */
int (*vb_img_encode_hook)(const unsigned char *bgrx, int w, int h, int stride, int jpeg, int quality, unsigned char **out,
                          vb_i64 *n);
typedef struct { vbobjh hd; int kind, jpeg, w, h, stride, has_q; float q; vbobj target, bmp, bag; unsigned char *px; } wicobj;
enum { WIC_FACTORY = 1, WIC_STREAM, WIC_ENCODER, WIC_FRAME, WIC_BAG, WIC_BITMAP };
static void wic_clear(vbobj o)
{
    wicobj *w = (wicobj *)o;
    free(w->px); w->px = 0;
    if (w->target) vb_ofree(&w->target);
    if (w->bmp) vb_ofree(&w->bmp);
    if (w->bag) vb_ofree(&w->bag);
}
static const vb_class CLS_WIC = { "Unknown", (vb_i32)sizeof(wicobj), 0, 0, wic_clear, 0, 0, 0, 0, 0, 0, 0 };
static wicobj *wic_new(int kind)
{
    vbobj o = vb_onew(&CLS_WIC);
    if (o) ((wicobj *)o)->kind = kind;
    return (wicobj *)o;
}
static wicobj *wic_of(args *x, int i, int kind)
{
    vbobj o = rot_obj(x, i);
    if (o && o->main) o = o->main;
    return o && o->cls == &CLS_WIC && (!kind || ((wicobj *)o)->kind == kind) ? (wicobj *)o : 0;
}
static vb_i64 wic_out(args *x, int i, wicobj *w)
{
    if (!w) return (vb_i32)0x8007000E;
    return memstm_slot(x, i, (vbobj)w) ? 0 : (vb_i32)0x80004003;   /* (vb_onew's reference: the statement's) */
}
static vb_i64 wic_Factory(args *x) { return wic_out(x, 1, wic_new(WIC_FACTORY)); }
static vb_i64 wic_CreateStream(args *x) { return wic_of(x, 0, WIC_FACTORY) ? wic_out(x, 1, wic_new(WIC_STREAM)) : (vb_i32)0x80070057; }
static vb_i64 wic_CreateEncoder(args *x)
{
    static const unsigned char jpg[16] = { 0xAA,0xA5,0xE4,0x19, 0x62,0x56, 0xC5,0x4F, 0xA0,0xC0,0x17,0x58,0x02,0x8E,0x10,0x57 };
    static const unsigned char png[16] = { 0xF4,0xFA,0x7C,0x1B, 0x3F,0x71, 0x3C,0x47, 0xBB,0xCD,0x61,0x37,0x42,0x5F,0xAE,0xAF };
    const unsigned char *g = (const unsigned char *)a_ptr(x, 1, 16);
    if (!wic_of(x, 0, WIC_FACTORY) || !g) return (vb_i32)0x80070057;
    int j = !memcmp(g, jpg, 16);
    if (!j && memcmp(g, png, 16)) return (vb_i32)0x88982F50;   /* WINCODEC_ERR_COMPONENTNOTFOUND */
    wicobj *e = wic_new(WIC_ENCODER);
    if (e) e->jpeg = j;
    return wic_out(x, 3, e);
}
/* CreateBitmapFromMemory(factory, w, h, pixelFormat, stride, size, buffer, ppBitmap): 32bpp BGR / BGRA */
static vb_i64 wic_CreateBitmap(args *x)
{
    vb_i32 w = (vb_i32)a_int(x, 1), h = (vb_i32)a_int(x, 2), stride = (vb_i32)a_int(x, 4), size = (vb_i32)a_int(x, 5);
    if (!wic_of(x, 0, WIC_FACTORY) || w <= 0 || h <= 0 || stride < w * 4 || size < stride * (h - 1) + w * 4) return (vb_i32)0x80070057;
    const unsigned char *p = (const unsigned char *)a_ptr(x, 6, size);
    if (!p) return (vb_i32)0x80070057;
    wicobj *b = wic_new(WIC_BITMAP);
    if (!b || !(b->px = (unsigned char *)malloc((size_t)w * h * 4))) return (vb_i32)0x8007000E;
    for (vb_i32 r = 0; r < h; r++) memcpy(b->px + (size_t)r * w * 4, p + (size_t)r * stride, (size_t)w * 4);
    b->w = w; b->h = h; b->stride = w * 4;
    return wic_out(x, 7, b);
}
static void wic_set(vbobj *slot, vbobj o) { vbobj old = *slot; if (o) vb_oaddref(o); *slot = o; if (old) vb_ofree(&old); }
static vb_i64 wic_StreamInit(args *x)
{
    wicobj *s = wic_of(x, 0, WIC_STREAM);
    vbobj t = rot_obj(x, 1);
    if (!s || !t || !memstm_of(t)) return (vb_i32)0x80070057;
    wic_set(&s->target, t);
    return 0;
}
static vb_i64 wic_EncoderInit(args *x)
{
    wicobj *e = wic_of(x, 0, WIC_ENCODER), *s = wic_of(x, 1, WIC_STREAM);
    if (!e || !s) return (vb_i32)0x80070057;
    wic_set(&e->target, (vbobj)s);
    return 0;
}
static vb_i64 wic_NewFrame(args *x)
{
    wicobj *e = wic_of(x, 0, WIC_ENCODER);
    if (!e || !e->target) return (vb_i32)0x88982F0C;   /* WINCODEC_ERR_NOTINITIALIZED */
    wicobj *f = wic_new(WIC_FRAME), *b = wic_new(WIC_BAG);
    if (!f || !b) return (vb_i32)0x8007000E;
    wic_set(&f->target, (vbobj)e);
    wic_set(&f->bag, (vbobj)b);
    vb_i64 r = wic_out(x, 1, f);
    if (!r) r = wic_out(x, 2, b);
    return r;
}
/* IPropertyBag2_Write_Proxy(bag, cProperties, PROPBAG2 *, VARIANT *): ImageQuality (a Single, 0 - 1) */
static vb_i64 wic_BagWrite(args *x)
{
    wicobj *b = wic_of(x, 0, WIC_BAG);
    vb_i32 n = (vb_i32)a_int(x, 1);
    const vb_i32 *pb = n > 0 ? (const vb_i32 *)a_ptr(x, 2, 32 * n) : 0;
    if (!b || !pb) return (vb_i32)0x80070057;
    const vb_wchar *nm = pb[3] ? (const vb_wchar *)vb_ptr_try(pb[3], 2) : 0;
    static const vb_wchar iq[] = { 'I','m','a','g','e','Q','u','a','l','i','t','y',0 };
    if (nm && !memcmp(nm, iq, sizeof iq) && x->n > 3 && x->a[3].kind == VBD_VAR && x->a[3].p) {
        b->q = (float)vb_v2d(*(vbvar *)x->a[3].p); b->has_q = 1;
    }
    return 0;
}
static vb_i64 wic_FrameInit(args *x)
{
    wicobj *f = wic_of(x, 0, WIC_FRAME), *b = wic_of(x, 1, WIC_BAG);
    if (!f) return (vb_i32)0x80070057;
    if (b && b->has_q) { f->q = b->q; f->has_q = 1; }
    return 0;
}
static vb_i64 wic_FrameSize(args *x)
{
    wicobj *f = wic_of(x, 0, WIC_FRAME);
    if (!f) return (vb_i32)0x80070057;
    f->w = (vb_i32)a_int(x, 1); f->h = (vb_i32)a_int(x, 2);
    return 0;
}
static vb_i64 wic_WriteSource(args *x)
{
    wicobj *f = wic_of(x, 0, WIC_FRAME), *b = wic_of(x, 1, WIC_BITMAP);
    if (!f || !b) return (vb_i32)0x80070057;
    wic_set(&f->bmp, (vbobj)b);
    return 0;
}
static vb_i64 wic_FrameCommit(args *x)
{
    wicobj *f = wic_of(x, 0, WIC_FRAME);
    if (!f || !f->bmp || !f->target) return (vb_i32)0x88982F0C;
    wicobj *b = (wicobj *)f->bmp, *e = (wicobj *)f->target, *s = e->target ? (wicobj *)e->target : 0;
    memstm *m = s && s->target ? memstm_of(s->target) : 0;
    if (!m || !vb_img_encode_hook) return (vb_i32)0x88982F0C;
    int w = f->w > 0 && f->w <= b->w ? f->w : b->w, h = f->h > 0 && f->h <= b->h ? f->h : b->h;
    int q = f->has_q ? (int)(f->q * 100.0f + 0.5f) : 75;
    unsigned char *out = 0; vb_i64 n = 0;
    if (!vb_img_encode_hook(b->px, w, h, b->stride, e->jpeg, q < 0 ? 0 : q > 100 ? 100 : q, &out, &n) || !out) return (vb_i32)0x80004005;
    if (m->pos + n > m->cap) {
        vb_i64 c = (m->pos + n) * 2;
        unsigned char *nb = (unsigned char *)realloc(m->b, (size_t)c);
        if (!nb) { free(out); return (vb_i32)0x8007000E; }
        m->b = nb; m->cap = c;
    }
    memcpy(m->b + m->pos, out, (size_t)n);
    m->pos += n;
    if (m->pos > m->n) m->n = m->pos;
    free(out);
    return 0;
}
static vb_i64 wic_EncoderCommit(args *x) { return wic_of(x, 0, WIC_ENCODER) ? 0 : (vb_i32)0x80070057; }
#define WIC_APIS \
    { "windowscodecs", "WICCreateImagingFactory_Proxy", wic_Factory }, \
    { "windowscodecs", "IWICImagingFactory_CreateStream_Proxy", wic_CreateStream }, \
    { "windowscodecs", "IWICImagingFactory_CreateEncoder_Proxy", wic_CreateEncoder }, \
    { "windowscodecs", "IWICImagingFactory_CreateBitmapFromMemory_Proxy", wic_CreateBitmap }, \
    { "windowscodecs", "IWICStream_InitializeFromIStream_Proxy", wic_StreamInit }, \
    { "windowscodecs", "IWICBitmapEncoder_Initialize_Proxy", wic_EncoderInit }, \
    { "windowscodecs", "IWICBitmapEncoder_CreateNewFrame_Proxy", wic_NewFrame }, \
    { "windowscodecs", "IWICBitmapEncoder_Commit_Proxy", wic_EncoderCommit }, \
    { "windowscodecs", "IPropertyBag2_Write_Proxy", wic_BagWrite }, \
    { "windowscodecs", "IWICBitmapFrameEncode_Initialize_Proxy", wic_FrameInit }, \
    { "windowscodecs", "IWICBitmapFrameEncode_SetSize_Proxy", wic_FrameSize }, \
    { "windowscodecs", "IWICBitmapFrameEncode_WriteSource_Proxy", wic_WriteSource }, \
    { "windowscodecs", "IWICBitmapFrameEncode_Commit_Proxy", wic_FrameCommit },
/* (16/12/2026) SHGetMalloc(ppMalloc) / CoGetMalloc(1, ppMalloc): the shell's IMalloc - an object of the runtime whose
   calls through a type library's IMalloc (com.c: vb_imalloc_slot) are QueryInterface, AddRef, Release, Alloc, Realloc,
   Free, GetSize, DidAlloc, HeapMinimize on blocks of their own (vbAccelerator's ColumnTreeView keeps each node's data
   in one: many of them, so not GlobalAlloc's 256) */
struct imblk { vb_i32 h; char *p; vb_i32 n; int used; };
static struct imblk *imb;
static int imn, imcap;
static const vb_class CLS_IMALLOC = { "IMalloc", (vb_i32)sizeof(vbobjh), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static vbobjh im_obj = { &CLS_IMALLOC, 0x3FFFFFFF, 0, 0, 0, 0, 0 };
static struct imblk *im_find(vb_i64 h) { for (int i = 0; i < imn; i++) if (imb[i].used && imb[i].h == (vb_i32)h) return &imb[i]; return 0; }
static vb_i64 im_alloc(intptr_t self, intptr_t cb)
{
    (void)self;
    vb_i32 n = (vb_i32)cb;
    if (n < 0) return 0;
    for (int i = 0; i < imn; i++) if (!imb[i].used && imb[i].n == n) { memset(imb[i].p, 0, (size_t)n + 1); imb[i].used = 1; return imb[i].h; }
    if (imn == imcap) {
        int nc = imcap ? imcap * 2 : 256;
        struct imblk *nb = (struct imblk *)realloc(imb, sizeof *nb * (size_t)nc);
        if (!nb) return 0;
        imb = nb; imcap = nc;
    }
    char *p = (char *)calloc(1, (size_t)n + 1);
    if (!p) return 0;
    imb[imn].h = map_addr(p, n + 1); imb[imn].p = p; imb[imn].n = n; imb[imn].used = 1;
    return imb[imn++].h;
}
static vb_i64 im_free(intptr_t self, intptr_t pv) { (void)self; struct imblk *b = im_find(pv); if (b) b->used = 0; return 0; }
static vb_i64 im_realloc(intptr_t self, intptr_t pv, intptr_t cb)
{
    if (!pv) return im_alloc(self, cb);
    if ((vb_i32)cb <= 0) { im_free(self, pv); return 0; }
    struct imblk *b = im_find(pv);
    if (!b) return 0;
    if ((vb_i32)cb <= b->n) return pv;
    vb_i32 old = b->n;
    char *op = b->p;
    vb_i64 nh = im_alloc(self, cb);             /* (imb may move: found again) */
    struct imblk *nb = im_find(nh);
    if (!nb) return 0;
    memcpy(nb->p, op, (size_t)old);
    b = im_find(pv);
    if (b) b->used = 0;
    return nh;
}
static vb_i64 im_getsize(intptr_t self, intptr_t pv) { (void)self; struct imblk *b = im_find(pv); return b ? b->n : -1; }
static vb_i64 im_didalloc(intptr_t self, intptr_t pv) { (void)self; return pv ? (im_find(pv) ? 1 : 0) : -1; }
static vb_i64 im_qi(intptr_t self, intptr_t riid, intptr_t ppv) { (void)self; (void)riid; (void)ppv; return (vb_i32)0x80004002; }
static vb_i64 im_one(intptr_t self) { (void)self; return 1; }
static vb_i64 im_zero(intptr_t self) { (void)self; return 0; }
void *vb_imalloc_slot(vbobj o, int slot)
{
    static void *const vt[] = { (void *)im_qi, (void *)im_one, (void *)im_one, (void *)im_alloc, (void *)im_realloc,
                                (void *)im_free, (void *)im_getsize, (void *)im_didalloc, (void *)im_zero };
    return o == &im_obj && slot >= 0 && slot < 9 ? vt[slot] : 0;
}
static vb_i64 sh_give_imalloc(vb_dllarg *a)
{
    unsigned char *pp = a ? (unsigned char *)vb_dllarg_ptr(a, 4) : 0;
    if (!pp) return (vb_i32)0x80070057;         /* E_INVALIDARG */
    vb_i32 n = vb_objptr(&im_obj, 0);
    memcpy(pp, &n, 4);
    return 0;
}
static vb_i64 sh_SHGetMalloc(args *x) { return x->n >= 1 ? sh_give_imalloc(&x->a[0]) : (vb_i32)0x80070057; }
static vb_i64 o_CoGetMalloc(args *x) { return x->n >= 2 ? sh_give_imalloc(&x->a[1]) : (vb_i32)0x80070057; }
static vb_i64 k_GetVersion(args *x) { (void)x; return 0x1DB10106; }   /* 6.1 build 7601 */
static vb_i64 k_GetCommandLineA(args *x)
{
    static char *cl;
    (void)x;
    if (!cl) {
        char buf[4096] = "", exe[1024] = "";
        ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
        exe[n > 0 ? n : 0] = 0;
        vb_i32 mk = vb_mark();
        snprintf(buf, sizeof buf, "\"%s\" %s", exe, vb_stoutf8(vb_command()));
        vb_release(mk);
        cl = strdup(buf);
    }
    return map_addr(cl, (vb_i32)strlen(cl) + 1);
}
static vb_i64 k_GetCommandLineW(args *x)       /* the same, UTF-16 (VBCCR's Common.bas) */
{
    static vb_wchar *cl;
    static vb_i32 n;
    if (!cl) {
        k_GetCommandLineA(x);
        char exe[1024] = "";
        ssize_t k = readlink("/proc/self/exe", exe, sizeof exe - 1);
        exe[k > 0 ? k : 0] = 0;
        vb_i32 mk = vb_mark();
        vbs a = vb_sfromutf8(exe), c = vb_command();
        n = a.len + c.len + 4;
        cl = (vb_wchar *)calloc((size_t)n + 1, sizeof(vb_wchar));
        if (cl) {
            vb_i32 at = 0;
            cl[at++] = '"'; for (vb_i32 i = 0; i < a.len; i++) cl[at++] = a.p[i]; cl[at++] = '"'; cl[at++] = ' ';
            for (vb_i32 i = 0; i < c.len; i++) cl[at++] = c.p[i];
            cl[at] = 0; n = at + 1;
        }
        vb_release(mk);
    }
    return cl ? map_addr(cl, n * 2) : 0;
}
static vb_i64 k_lstrcpynA(args *x)
{
    char *d = a_str(x, 0), *s = a_str(x, 1);
    vb_i64 n = a_int(x, 2);
    if (!d || !s || n <= 0) return 0;
    size_t k = strlen(s);
    if ((vb_i64)k > n - 1) k = (size_t)n - 1;
    memmove(d, s, k); d[k] = 0;
    return x->a[0].kind == VBD_INT ? x->a[0].i : 1;
}
static vb_i64 k_GetCurrentDirectoryA(args *x)
{
    char c[1500] = "";
    if (!getcwd(c, sizeof c)) c[0] = 0;
    return put_text(a_str(x, 1), a_int(x, 0), c);
}
static vb_i64 k_SetCurrentDirectoryA(args *x) { char p[1500]; lpath(a_str(x, 0), p, sizeof p); return chdir(p) == 0 ? 1 : seterr(w32err(errno, p), 0); }
static vb_i64 k_ExpandEnvironmentStringsA(args *x)
{
    char *s = a_str(x, 0), out[4096]; size_t k = 0;
    if (!s) return 0;
    for (const char *p = s; *p && k < sizeof out - 1;) {
        const char *e = *p == '%' ? strchr(p + 1, '%') : 0;
        if (e && e > p + 1) {
            char name[256]; size_t l = (size_t)(e - p - 1) < sizeof name - 1 ? (size_t)(e - p - 1) : sizeof name - 1;
            memcpy(name, p + 1, l); name[l] = 0;
            const char *v = getenv(name);
            if (!v && !strcasecmp(name, "windir")) v = win_dir(0);
            if (!v && !strcasecmp(name, "systemroot")) v = win_dir(0);
            if (!v && !strcasecmp(name, "userprofile")) v = getenv("HOME");
            if (!v && !strcasecmp(name, "temp")) v = getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp";
            if (!v && !strcasecmp(name, "tmp")) v = getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp";
            if (v) { for (; *v && k < sizeof out - 1; v++) out[k++] = *v; p = e + 1; continue; }
        }
        out[k++] = *p++;
    }
    out[k] = 0;
    vb_i64 r = put_text(a_str(x, 1), a_int(x, 2), out);
    return r <= a_int(x, 2) ? r + 1 : r;        /* the size with the 0 */
}

/* ---------------------------------------------------------------- kernel32: time, locale */
static void systime(unsigned char *p, int local)
{
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    time_t t = ts.tv_sec; struct tm tm;
    if (local) localtime_r(&t, &tm); else gmtime_r(&t, &tm);
    put16(p, (vb_u16)(tm.tm_year + 1900)); put16(p + 2, (vb_u16)(tm.tm_mon + 1)); put16(p + 4, (vb_u16)tm.tm_wday);
    put16(p + 6, (vb_u16)tm.tm_mday); put16(p + 8, (vb_u16)tm.tm_hour); put16(p + 10, (vb_u16)tm.tm_min);
    put16(p + 12, (vb_u16)tm.tm_sec); put16(p + 14, (vb_u16)(ts.tv_nsec / 1000000));
}
static vb_i64 k_GetSystemTime(args *x) { unsigned char *p = (unsigned char *)a_ptr(x, 0, 16); if (p) systime(p, 0); return 0; }
static vb_i64 k_GetLocalTime(args *x) { unsigned char *p = (unsigned char *)a_ptr(x, 0, 16); if (p) systime(p, 1); return 0; }
/* FILETIME (100 ns since 1601-01-01 UTC) and SYSTEMTIME: SystemTimeToFileTime, FileTimeToSystemTime, FileTimeToLocalFileTime,
   LocalFileTimeToFileTime, CompareFileTime, GetSystemTimeAsFileTime (fafalone's ucShellBrowse: the dates of its columns) */
#define FT_EPOCH 116444736000000000LL           /* (1970-01-01 as a FILETIME) */
static vb_u16 get16(const unsigned char *p) { vb_u16 v; memcpy(&v, p, 2); return v; }
static long long ft_get64(const unsigned char *p) { long long v; memcpy(&v, p, 8); return v; }
static void ft_put64(unsigned char *p, long long v) { memcpy(p, &v, 8); }
static long long days_from_civil(long long y, unsigned m, unsigned d)   /* (days since 1970-01-01, proleptic Gregorian) */
{
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400), doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}
static vb_i64 k_SystemTimeToFileTime(args *x)
{
    unsigned char *st = (unsigned char *)a_ptr(x, 0, 16), *ft = (unsigned char *)a_ptr(x, 1, 8);
    if (!st || !ft) return 0;
    unsigned y = get16(st), mo = get16(st + 2), d = get16(st + 6), h = get16(st + 8), mi = get16(st + 10), se = get16(st + 12), ms = get16(st + 14);
    if (y < 1601 || y > 30827 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 59 || ms > 999) { emu_lasterr = 87; return 0; }
    long long sec = days_from_civil(y, mo, d) * 86400LL + h * 3600 + mi * 60 + se;
    ft_put64(ft, sec * 10000000LL + ms * 10000LL + FT_EPOCH);
    return 1;
}
static vb_i64 k_FileTimeToSystemTime(args *x)
{
    unsigned char *ft = (unsigned char *)a_ptr(x, 0, 8), *st = (unsigned char *)a_ptr(x, 1, 16);
    if (!st || !ft) return 0;
    long long v = ft_get64(ft);
    if (v < 0) { emu_lasterr = 87; return 0; }
    long long u = v - FT_EPOCH, sec = u >= 0 ? u / 10000000LL : -((-u + 9999999) / 10000000LL);
    int ms = (int)((v / 10000) % 1000);
    time_t t = (time_t)sec; struct tm tm;
    gmtime_r(&t, &tm);
    put16(st, (vb_u16)(tm.tm_year + 1900)); put16(st + 2, (vb_u16)(tm.tm_mon + 1)); put16(st + 4, (vb_u16)tm.tm_wday);
    put16(st + 6, (vb_u16)tm.tm_mday); put16(st + 8, (vb_u16)tm.tm_hour); put16(st + 10, (vb_u16)tm.tm_min);
    put16(st + 12, (vb_u16)tm.tm_sec); put16(st + 14, (vb_u16)ms);
    return 1;
}
static long long ft_offset(long long v, int tolocal)   /* the offset of the local time zone (seconds) at that time */
{
    time_t t = (time_t)((v - FT_EPOCH) / 10000000LL); struct tm tm;
    localtime_r(&t, &tm);
    long long off = tm.tm_gmtoff;
    if (!tolocal) { t -= (time_t)off; localtime_r(&t, &tm); off = tm.tm_gmtoff; }
    return off;
}
static vb_i64 k_FileTimeToLocalFileTime(args *x)
{
    unsigned char *a = (unsigned char *)a_ptr(x, 0, 8), *b = (unsigned char *)a_ptr(x, 1, 8);
    if (!a || !b) return 0;
    long long v = ft_get64(a);
    ft_put64(b, v + ft_offset(v, 1) * 10000000LL);
    return 1;
}
static vb_i64 k_LocalFileTimeToFileTime(args *x)
{
    unsigned char *a = (unsigned char *)a_ptr(x, 0, 8), *b = (unsigned char *)a_ptr(x, 1, 8);
    if (!a || !b) return 0;
    long long v = ft_get64(a);
    ft_put64(b, v - ft_offset(v, 0) * 10000000LL);
    return 1;
}
static vb_i64 k_CompareFileTime(args *x)
{
    unsigned char *a = (unsigned char *)a_ptr(x, 0, 8), *b = (unsigned char *)a_ptr(x, 1, 8);
    if (!a || !b) return 0;
    unsigned long long va, vb; memcpy(&va, a, 8); memcpy(&vb, b, 8);
    return va < vb ? -1 : va > vb ? 1 : 0;
}
static vb_i64 k_GetSystemTimeAsFileTime(args *x)
{
    unsigned char *ft = (unsigned char *)a_ptr(x, 0, 8);
    if (!ft) return 0;
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    ft_put64(ft, (long long)ts.tv_sec * 10000000LL + ts.tv_nsec / 100 + FT_EPOCH);
    return 0;
}
static vb_i64 k_GetTimeZoneInformation(args *x)
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 172);
    if (!p) return 0;
    memset(p, 0, 172);
    time_t t = time(0); struct tm tm; localtime_r(&t, &tm);
    put32(p, (vb_u32)(vb_i32)(-tm.tm_gmtoff / 60));
    return tm.tm_isdst > 0 ? 2 : 1;
}
static vb_i64 k_GetUserDefaultLCID(args *x) { (void)x; return vb_lcid; }
static vb_i64 k_GetUserDefaultLangID(args *x) { (void)x; return vb_lcid & 0xFFFF; }
static vb_i64 k_GetLocaleInfoA(args *x)
{
    extern const char *vb_lc_sdate, *vb_lc_ldate, *vb_lc_ltime, *vb_lc_cursym, *vb_lc_am, *vb_lc_pm;
    vb_i32 t = (vb_i32)a_int(x, 1) & 0xFFFF;
    char v[128] = "";
    switch (t) {
    case 0x0E: v[0] = vb_lc_dec; v[1] = 0; break;                       /* LOCALE_SDECIMAL */
    case 0x0F: v[0] = vb_lc_grp; v[1] = 0; break;                       /* LOCALE_STHOUSAND */
    case 0x10: snprintf(v, sizeof v, "3;0"); break;                    /* LOCALE_SGROUPING */
    case 0x1F: snprintf(v, sizeof v, "%s", vb_lc_sdate); break;        /* LOCALE_SSHORTDATE */
    case 0x20: snprintf(v, sizeof v, "%s", vb_lc_ldate); break;        /* LOCALE_SLONGDATE */
    case 0x1003: snprintf(v, sizeof v, "%s", vb_lc_ltime); break;      /* LOCALE_STIMEFORMAT */
    case 0x14: snprintf(v, sizeof v, "%s", vb_lc_cursym); break;       /* LOCALE_SCURRENCY */
    case 0x28: snprintf(v, sizeof v, "%s", vb_lc_am); break;           /* LOCALE_S1159 */
    case 0x29: snprintf(v, sizeof v, "%s", vb_lc_pm); break;           /* LOCALE_S2359 */
    case 0x1D: snprintf(v, sizeof v, "%c", strchr(vb_lc_sdate, '.') ? '.' : strchr(vb_lc_sdate, '-') ? '-' : '/'); break;
    case 0x1E: snprintf(v, sizeof v, ":"); break;                      /* LOCALE_STIME */
    case 0x0C: snprintf(v, sizeof v, ";"); break;                      /* LOCALE_SLIST */
    case 0x01: snprintf(v, sizeof v, "%04x", vb_lcid); break;          /* LOCALE_ILANGUAGE */
    case 0x02: case 0x1001: snprintf(v, sizeof v, "%s", vb_lcid == 1032 ? "Greek" : vb_lcid == 1031 ? "German" :
                                       vb_lcid == 1036 ? "French" : "English"); break;
    case 0x06: case 0x1002: snprintf(v, sizeof v, "%s", vb_lcid == 1032 ? "Greece" : vb_lcid == 2057 ? "United Kingdom" :
                                       vb_lcid == 1031 ? "Germany" : "United States"); break;
    case 0x03: case 0x59: snprintf(v, sizeof v, "%s", vb_lcid == 1032 ? "ELL" : "ENU"); break;
    case 0x1004: snprintf(v, sizeof v, "%d", vb_lcid == 1032 ? 1253 : 1252); break;   /* LOCALE_IDEFAULTANSICODEPAGE */
    case 0x0B: snprintf(v, sizeof v, "%d", vb_lcid == 1032 ? 737 : 437); break;
    case 0x05: snprintf(v, sizeof v, "%d", vb_lcid == 1032 ? 30 : 1); break;          /* LOCALE_ICOUNTRY */
    default: return 0;
    }
    vb_i64 r = put_text(a_str(x, 2), a_int(x, 3), v);
    return a_int(x, 3) == 0 ? r : (r <= a_int(x, 3) ? r + 1 : 0);
}

/* ---------------------------------------------------------------- kernel32: files */
/* (on failure: the Windows error code for Err.LastDllError) */
static vb_i64 k_CreateDirectoryA(args *x)
{
    char p[1500]; lpath(a_str(x, 0), p, sizeof p);
    return mkdir(p, 0777) == 0 ? 1 : seterr(w32err(errno, p), 0);
}
static vb_i64 k_RemoveDirectoryA(args *x)
{
    char p[1500]; lpath(a_str(x, 0), p, sizeof p);
    return rmdir(p) == 0 ? 1 : seterr(errno == ENOTDIR ? 267 : w32err(errno, p), 0);
}
static vb_i64 k_DeleteFileA(args *x)
{
    char p[1500]; lpath(a_str(x, 0), p, sizeof p);
    return unlink(p) == 0 ? 1 : seterr(w32err(errno, p), 0);
}
static vb_i64 k_MoveFileA(args *x)
{
    char a[1500], b[1500]; lpath(a_str(x, 0), a, sizeof a); lpath(a_str(x, 1), b, sizeof b);
    if (access(b, F_OK) == 0 && access(a, F_OK) == 0) return seterr(183, 0);   /* MoveFile does not replace */
    return rename(a, b) == 0 ? 1 : seterr(w32err(errno, a), 0);
}
static int copy_file(const char *a, const char *b, int fail_if_exists)
{
    if (fail_if_exists && access(b, F_OK) == 0) return (int)seterr(80, 0);    /* ERROR_FILE_EXISTS */
    FILE *f = fopen(a, "rb"); if (!f) return (int)seterr(w32err(errno, a), 0);
    FILE *g = fopen(b, "wb"); if (!g) { int e = errno; fclose(f); return (int)seterr(w32err(e, b), 0); }
    char buf[65536]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) fwrite(buf, 1, n, g);
    fclose(f); fclose(g);
    return 1;
}
static vb_i64 k_CopyFileA(args *x)
{
    char a[1500], b[1500]; lpath(a_str(x, 0), a, sizeof a); lpath(a_str(x, 1), b, sizeof b);
    return copy_file(a, b, (int)a_int(x, 2));
}
static vb_i64 k_GetFileAttributesA(args *x)
{
    char p[1500]; struct stat st;
    lpath(a_str(x, 0), p, sizeof p);
    if (stat(p, &st) != 0) return seterr(w32err(errno, p), -1);    /* INVALID_FILE_ATTRIBUTES */
    vb_i64 a = S_ISDIR(st.st_mode) ? 0x10 : 0x20;
    if (access(p, W_OK) != 0) a |= 1;
    const char *b = strrchr(p, '/'); b = b ? b + 1 : p;
    if (b[0] == '.' && b[1]) a |= 2;
    return a;
}
static vb_i64 k_SetFileAttributesA(args *x)
{
    char p[1500]; struct stat st;
    lpath(a_str(x, 0), p, sizeof p);
    if (stat(p, &st) != 0) return seterr(w32err(errno, p), 0);
    mode_t m = st.st_mode;
    if (a_int(x, 1) & 1) m &= (mode_t)~0222; else m |= S_IWUSR;
    return chmod(p, m) == 0;
}
static vb_i64 k_GetTempFileNameA(args *x)
{
    char d[1500], out[1700]; static unsigned seq;
    lpath(a_str(x, 0), d, sizeof d);
    char *pre = a_str(x, 1);
    vb_u32 u = (vb_u32)a_int(x, 2);
    if (!u) u = ((vb_u32)getpid() + ++seq) & 0xFFFF;
    snprintf(out, sizeof out, "%s/%.3s%04X.tmp", d, pre ? pre : "tmp", u & 0xFFFF);
    if (!a_int(x, 2)) { FILE *f = fopen(out, "wb"); if (f) fclose(f); }
    put_text(a_str(x, 3), 260, out);
    return u;
}
/* CreateFile / ReadFile / WriteFile: handles of open files */
#define FH_BASE 0x00700000
static FILE *fh[64];
static vb_i64 k_CreateFileA(args *x)
{
    char p[1500]; lpath(a_str(x, 0), p, sizeof p);
    vb_u32 acc = (vb_u32)a_int(x, 1);
    vb_i32 disp = (vb_i32)a_int(x, 4);
    int exists = access(p, F_OK) == 0;
    if (disp == 1 && exists) return seterr(80, -1);                 /* CREATE_NEW: ERROR_FILE_EXISTS */
    if ((disp == 3 || disp == 5) && !exists) return seterr(w32err(ENOENT, p), -1);
    const char *mode = (acc & 0x40000000) ? ((disp == 2 || disp == 1 || disp == 5) ? "w+b" : (exists ? "r+b" : "w+b")) : "rb";
    if (!strcmp(p, "\\\\.\\PhysicalDrive0") || !strncmp(p, "//./", 4)) return -1;
    FILE *f = fopen(p, mode);
    if (!f) return seterr(w32err(errno, p), -1);
    if ((disp == 2 || disp == 4) && exists) emu_lasterr = 183;     /* CREATE_ALWAYS / OPEN_ALWAYS over a file */
    for (int i = 1; i < 64; i++) if (!fh[i]) { fh[i] = f; return FH_BASE + i; }
    fclose(f);
    return -1;
}
/* OpenFile(lpFileName, lpReOpenBuff As OFSTRUCT, wStyle): OF_EXIST, OF_DELETE, OF_READ / WRITE / READWRITE,
 * OF_CREATE; the OFSTRUCT gets the full path (szPathName, at offset 8) */
static vb_i64 k_OpenFile(args *x)
{
    char p[1500]; lpath(a_str(x, 0), p, sizeof p);
    vb_u32 st = (vb_u32)a_int(x, 2);
    unsigned char *of = (unsigned char *)a_ptr(x, 1, 136);
    if (vb_errpend) { vb_errpend = 0; of = 0; }
    if (of) { of[0] = 136; of[1] = 1; of[2] = of[3] = 0; memset(of + 8, 0, 128); snprintf((char *)of + 8, 128, "%s", a_str(x, 0)); }
    int exists = access(p, F_OK) == 0;
    if (st & 0x0200) {                                  /* OF_DELETE */
        if (remove(p) != 0) return seterr(w32err(errno, p), -1);
        return 1;
    }
    if (st & 0x4000) return exists ? 1 : seterr(2, -1); /* OF_EXIST: the file is there (and closed) */
    if (!exists && !(st & 0x1000)) return seterr(2, -1);
    const char *mode = (st & 0x1000) ? "w+b" : (st & 3) ? "r+b" : "rb";   /* OF_CREATE, OF_WRITE / READWRITE */
    FILE *f = fopen(p, mode);
    if (!f) return seterr(w32err(errno, p), -1);
    for (int i = 1; i < 64; i++) if (!fh[i]) { fh[i] = f; return FH_BASE + i; }
    fclose(f);
    return -1;
}
static FILE *fh_of(vb_i64 h) { vb_i64 i = h - FH_BASE; return i > 0 && i < 64 ? fh[i] : 0; }
/* the handles of GetStdHandle (STD_INPUT_HANDLE -10, OUTPUT -11, ERROR -12): 0, 1, 2; -1 for another handle.
 * ReadFile / WriteFile (and ReadConsoleA / WriteConsoleA) on them are a console program's input and output, as
 * on Windows; the program's ANSI text is UTF-8 on the terminal */
static int std_of(vb_i64 h) { return h == 0x00600001 ? 0 : h == 0x00600002 ? 1 : h == 0x00600003 ? 2 : -1; }
static vb_i64 std_read(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 2);
    char *b = n > 0 ? (char *)a_ptr(x, 1, n) : 0;
    vb_i32 *done = x->n > 3 && x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    if (!b) { if (done) *done = 0; return 0; }
    fflush(stdout); fflush(stderr);
    ssize_t k = read(0, b, (size_t)n);          /* (what there is: a line from the terminal, as ReadFile) */
    if (k < 0) k = 0;
    if (k > 0) {                                /* UTF-8 -> ANSI (never longer) */
        vb_i32 m = vb_mark();
        char *t = (char *)malloc((size_t)k + 1); memcpy(t, b, (size_t)k); t[k] = 0;
        int an = 0; char *a = vb_stoansi(vb_sfromutf8(t), &an);
        free(t);
        if (an > k) an = (int)k;
        memcpy(b, a, (size_t)an); k = an;
        vb_release(m);
    }
    if (done) *done = (vb_i32)k;
    return 1;
}
static vb_i64 std_write(args *x, int fd)
{
    vb_i32 n = (vb_i32)a_int(x, 2);
    const char *b = n > 0 ? (const char *)a_ptr(x, 1, n) : 0;
    vb_i32 *done = x->n > 3 && x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    FILE *f = fd == 2 ? stderr : stdout;
    if (b) {
        vb_i32 m = vb_mark();
        char *u = vb_stoutf8(vb_sfromansi(b, n));
        fwrite(u, 1, strlen(u), f);
        fflush(f);
        vb_release(m);
    }
    if (done) *done = b ? n : 0;
    return 1;
}
static vb_i64 k_ReadFile(args *x)
{
    if (std_of(a_int(x, 0)) == 0) return std_read(x);
    FILE *f = fh_of(a_int(x, 0));
    vb_i32 n = (vb_i32)a_int(x, 2);
    void *b = n > 0 ? a_ptr(x, 1, n) : 0;
    vb_i32 *done = x->n > 3 && x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    if (!f || !b) { if (done) *done = 0; return 0; }
    size_t k = fread(b, 1, (size_t)n, f);
    if (done) *done = (vb_i32)k;
    return 1;
}
static vb_i64 k_WriteFile(args *x)
{
    { int s = std_of(a_int(x, 0)); if (s == 1 || s == 2) return std_write(x, s); }
    FILE *f = fh_of(a_int(x, 0));
    vb_i32 n = (vb_i32)a_int(x, 2);
    void *b = n > 0 ? a_ptr(x, 1, n) : 0;
    vb_i32 *done = x->n > 3 && x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    if (!f) { if (done) *done = 0; return 0; }
    size_t k = b ? fwrite(b, 1, (size_t)n, f) : 0;
    if (done) *done = (vb_i32)k;
    return 1;
}
/* WriteConsoleW(h, chars, count, &written, 0): the UTF-16 text to the terminal (wqweto's vbzip) */
static vb_i64 k_WriteConsoleW(args *x)
{
    int sd = std_of(a_int(x, 0));
    vb_i32 n = (vb_i32)a_int(x, 2);
    const vb_wchar *w = n > 0 ? (const vb_wchar *)a_ptr(x, 1, n * 2) : 0;
    vb_i32 *done = x->n > 3 && x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    if (sd != 1 && sd != 2) { if (done) *done = 0; return 0; }
    if (w) {
        vb_i32 m = vb_mark();
        vbs t = { (vb_wchar *)w, n, 0 };
        char *u = vb_stoutf8(t);
        FILE *f = sd == 2 ? stderr : stdout;
        fwrite(u, 1, strlen(u), f); fflush(f);
        vb_release(m);
    }
    if (done) *done = n;
    return 1;
}
/* MultiByteToWideChar(cp, flags, mb, cb, wide, cch) / WideCharToMultiByte(cp, flags, wide, cch, mb, cb, def, &used):
   CP_UTF8 (65001), any other code page as the program's ANSI one; -1: up to the zero, which is counted; a size of 0:
   the size needed (wqweto's VbQRCodegen, VbAsyncSocket, ZipArchive) */
static vb_i64 k_MultiByteToWideChar(args *x)
{
    vb_i32 cp = (vb_i32)a_int(x, 0), n = (vb_i32)a_int(x, 3), room = (vb_i32)a_int(x, 5);
    const char *s = (const char *)a_ptr(x, 2, n > 0 ? n : 1);
    if (!s || n == 0) return seterr(87, 0);
    int z = n < 0;
    if (z) n = (vb_i32)strlen(s);
    vb_i32 m = vb_mark();
    vbs r;
    if (cp == 65001) { char *c = (char *)malloc((size_t)n + 1); memcpy(c, s, (size_t)n); c[n] = 0; r = vb_sfromutf8(c); free(c); }
    else r = vb_sfromansi(s, n);
    vb_i32 need = r.len + z;
    if (room) {
        vb_wchar *w = (vb_wchar *)a_ptr(x, 4, room * 2);
        if (!w || room < need) { vb_release(m); return seterr(122, 0); }
        memcpy(w, r.p, (size_t)r.len * 2);
        if (z) w[r.len] = 0;
    }
    vb_release(m);
    return need;
}
static vb_i64 k_WideCharToMultiByte(args *x)
{
    vb_i32 cp = (vb_i32)a_int(x, 0), n = (vb_i32)a_int(x, 3), room = (vb_i32)a_int(x, 5);
    const vb_wchar *w = (const vb_wchar *)a_ptr(x, 2, n > 0 ? n * 2 : 2);
    if (!w || n == 0) return seterr(87, 0);
    int z = n < 0;
    if (z) { n = 0; while (w[n]) n++; }
    vb_i32 m = vb_mark();
    vbs t = { (vb_wchar *)w, n, 0 };
    int k = 0;
    char *o;
    if (cp == 65001) { o = vb_stoutf8(t); k = (int)strlen(o); }
    else o = vb_stoansi(t, &k);
    vb_i32 need = k + z;
    vb_i32 *used = x->n > 7 && x->a[7].kind == VBD_PTR ? a_long(x, 7) : 0;
    if (used) *used = 0;
    if (room) {
        char *d = (char *)a_ptr(x, 4, room);
        if (!d || room < need) { vb_release(m); return seterr(122, 0); }
        memcpy(d, o, (size_t)k);
        if (z) d[k] = 0;
    }
    vb_release(m);
    return need;
}
/* CharToOem* / OemToChar*: the text as it is (one code page here; wqweto's VbPeg) */
static vb_i64 u_CharToOemBuffA(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 2);
    const char *s = n > 0 ? (const char *)a_ptr(x, 0, n) : 0;
    char *d = n > 0 ? (char *)a_ptr(x, 1, n) : 0;
    if (s && d && s != d) memmove(d, s, (size_t)n);
    return 1;
}
static vb_i64 u_CharToOemA(args *x)
{
    const char *s = a_str(x, 0);
    char *d = (char *)a_ptr(x, 1, s ? (vb_i32)strlen(s) + 1 : 1);
    if (s && d && s != d) memmove(d, s, strlen(s) + 1);
    return 1;
}
/* (advapi32 CryptAcquireContext / CryptGenRandom ...: crypt.inc, Phase 37) */
static vb_i64 k_CloseHandleProc(vb_i32 h);
static vb_i64 k_CloseHandle(args *x)
{
    vb_i64 h = a_int(x, 0), i = h - FH_BASE;
    if (i > 0 && i < 64 && fh[i]) { fclose(fh[i]); fh[i] = 0; }
    else k_CloseHandleProc((vb_i32)h);
    return 1;
}
static vb_i64 k_GetFileSize(args *x)
{
    FILE *f = fh_of(a_int(x, 0));
    if (!f) return -1;
    long at = ftell(f); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, at, SEEK_SET);
    vb_i32 *hi = x->n > 1 && x->a[1].kind == VBD_PTR ? a_long(x, 1) : 0;
    if (hi) *hi = 0;
    return (vb_i32)n;
}
static vb_i64 k_SetFilePointer(args *x)
{
    FILE *f = fh_of(a_int(x, 0));
    if (!f) return -1;
    int how = (int)a_int(x, 3);
    fseek(f, (long)(vb_i32)a_int(x, 1), how == 2 ? SEEK_END : how == 1 ? SEEK_CUR : SEEK_SET);
    return ftell(f);
}
static vb_i64 k_SetEndOfFile(args *x)
{
    FILE *f = fh_of(a_int(x, 0));
    if (!f) return 0;
    fflush(f);
    return ftruncate(fileno(f), ftell(f)) == 0;
}
static vb_i64 k_FlushFileBuffers(args *x) { FILE *f = fh_of(a_int(x, 0)); if (f) fflush(f); return f != 0; }

/* ---------------------------------------------------------------- kernel32: memory */
/* the map of addresses keeps a block for good: a freed block is given again to an allocation of its size (a
   program that allocates and frees in a loop, as clsVolume of Invasion does for each mixer call, uses a few) */
typedef struct { vb_i32 h; char *p; vb_i32 n; int used; } gmem;
static gmem gm[256];
static vb_i64 k_GlobalAlloc(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 1);
    if (n < 0) return 0;
    for (int i = 0; i < 256; i++)
        if (gm[i].p && !gm[i].used && gm[i].n == n) { memset(gm[i].p, 0, (size_t)n + 1); gm[i].used = 1; return gm[i].h; }
    char *p = (char *)calloc(1, (size_t)n + 1);
    if (!p) return 0;
    vb_i32 h = (vb_i32)map_addr(p, n + 1);
    for (int i = 0; i < 256; i++) if (!gm[i].p) { gm[i].h = h; gm[i].p = p; gm[i].n = n; gm[i].used = 1; break; }
    return h;
}
static vb_i64 k_GlobalLock(args *x) { return a_int(x, 0); }
static vb_i64 k_GlobalCompact(args *x) { (void)x; return 0x7FFFFFFF; }
static vb_i64 k_GlobalSize(args *x)
{
    vb_i32 h = (vb_i32)a_int(x, 0);
    for (int i = 0; i < 256; i++) if (gm[i].p && gm[i].used && gm[i].h == h) return gm[i].n;
    return 0;
}
/* the block of a handle of GlobalAlloc: its bytes (release: fDeleteOnRelease of CreateStreamOnHGlobal - the stream has
   its own copy, the handle goes) */
static int gmem_find(vb_i32 h, const void **p, vb_i64 *n, int release)
{
    for (int i = 0; i < 256; i++)
        if (gm[i].p && gm[i].used && gm[i].h == h) { *p = gm[i].p; *n = gm[i].n; if (release) gm[i].used = 0; return 1; }
    return 0;
}
static vb_i64 k_GlobalFree(args *x)
{
    vb_i32 h = (vb_i32)a_int(x, 0);
    for (int i = 0; i < 256; i++) if (gm[i].p && gm[i].used && gm[i].h == h) { gm[i].used = 0; return 0; }
    return h;                                   /* (not a handle: Windows gives it back) */
}
/* GlobalReAlloc(h, n, flags): the block bigger or smaller, its bytes kept (a new handle when it moved, as GMEM_MOVEABLE
   allows; vbAccelerator's cCommonDialog) */
static vb_i64 k_GlobalReAlloc(args *x)
{
    vb_i32 h = (vb_i32)a_int(x, 0), n = (vb_i32)a_int(x, 1);
    if (n < 0) return 0;
    for (int i = 0; i < 256; i++)
        if (gm[i].p && gm[i].used && gm[i].h == h) {
            if (n <= gm[i].n) return h;
            vb_dllarg d[2]; memset(d, 0, sizeof d);
            d[0].kind = VBD_INT; d[0].i = 0x40; d[1].kind = VBD_INT; d[1].i = n;
            args y = { d, 2, 0 };
            vb_i32 nh = (vb_i32)k_GlobalAlloc(&y);
            if (!nh) return 0;
            for (int j = 0; j < 256; j++)
                if (gm[j].p && gm[j].used && gm[j].h == nh) { memcpy(gm[j].p, gm[i].p, (size_t)gm[i].n); break; }
            gm[i].used = 0;
            return nh;
        }
    return 0;
}
/* CoTaskMemAlloc / CoTaskMemFree: blocks of the same pool (VBCCR: its lightweight objects of COM) */
static vb_i64 o_CoTaskMemAlloc(args *x)
{
    vb_dllarg d[2]; memset(d, 0, sizeof d);
    d[0].kind = VBD_INT; d[0].i = 0x40; d[1].kind = VBD_INT; d[1].i = a_int(x, 0);
    args y = { d, 2, 0 };
    return k_GlobalAlloc(&y);
}
static vb_i64 o_CoTaskMemFree(args *x) { k_GlobalFree(x); return 0; }
/* ---- wqweto's ZipArchive (cZipArchive of 12.1.2018 - VbVncServer's, Biff12Writer's): the procedures of its machine
   code (PuTTY's sshzlib) that CallWindowProc runs through its table of addresses - CompressInit, CompressBlock (each
   block raw deflate ending in a flush, so its reader has all of it; Final: the last), CompressCleanup, DecompressInit /
   Block / Cleanup, CalcCrc32 - done with zlib (libz.so.1 by dlopen), on Linux (Phase 59: VbVncServer's Zlib encoding,
   its folders of file transfer). Its own crypto procedures (MemNonce, MemXor, ZipCrypt): not done (0). */
#if defined(__has_include)
#if __has_include(<zlib.h>)
#include <zlib.h>
#define LB_ZIPEMU 1
#endif
#endif
#ifdef LB_ZIPEMU
static struct {
    int (*deflateInit2_)(z_streamp, int, int, int, int, int, const char *, int);
    int (*deflate)(z_streamp, int);
    int (*deflateEnd)(z_streamp);
    int (*deflateParams)(z_streamp, int, int);
    int (*inflateInit2_)(z_streamp, int, const char *, int);
    int (*inflate)(z_streamp, int);
    int (*inflateEnd)(z_streamp);
    uLong (*crc32)(uLong, const Bytef *, uInt);
    const char *(*zlibVersion)(void);
} ZL;
static int zl_load(void)
{
    static int st;
    if (st) return st > 0;
    st = -1;
    void *h = dlopen("libz.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!h) return 0;
    *(void **)&ZL.deflateInit2_ = dlsym(h, "deflateInit2_"); *(void **)&ZL.deflate = dlsym(h, "deflate");
    *(void **)&ZL.deflateEnd = dlsym(h, "deflateEnd"); *(void **)&ZL.deflateParams = dlsym(h, "deflateParams");
    *(void **)&ZL.inflateInit2_ = dlsym(h, "inflateInit2_"); *(void **)&ZL.inflate = dlsym(h, "inflate");
    *(void **)&ZL.inflateEnd = dlsym(h, "inflateEnd"); *(void **)&ZL.crc32 = dlsym(h, "crc32");
    *(void **)&ZL.zlibVersion = dlsym(h, "zlibVersion");
    if (!ZL.deflateInit2_ || !ZL.deflate || !ZL.deflateEnd || !ZL.inflateInit2_ || !ZL.inflate || !ZL.inflateEnd || !ZL.crc32 ||
        !ZL.zlibVersion) return 0;
    st = 1;
    return 1;
}
static const unsigned char zip_sig[12] = { 0x51,0x8B,0x44,0x24,0x08,0x53,0x8B,0x5C,0x24,0x10,0x55,0x8B };
static const int zip_offs[10] = { 592, 656, 704, 784, 800, 912, 0, 288, 368, 416 };   /* (STR_THUNK_OFFSETS) */
enum { ZE_CINIT, ZE_CCLEAN, ZE_CBLOCK, ZE_DINIT, ZE_DCLEAN, ZE_DBLOCK, ZE_CRC, ZE_NONCE, ZE_XOR, ZE_CRYPT };
static z_stream *zstreams[64];
static int zstream_kind[64];
#define ZE_BASE 0x5A000010
static z_stream *ze_ctx(vb_i64 h, int kind)
{
    vb_i64 i = (h - ZE_BASE) / 4;
    if (h < ZE_BASE || (h - ZE_BASE) % 4 || i >= 64 || !zstreams[i] || zstream_kind[i] != kind) return 0;
    return zstreams[i];
}
/* CompressBlock / DecompressBlock (hCtx, VarPtr(uBuf) [, VarPtr(Crc32) [, level]]): uBuf InBlock, InLen, OutBlock,
   OutLen, Final ... - OutBlock a block of CoTaskMemAlloc the program frees */
static vb_i32 ze_block(z_stream *z, int comp, const vb_i32 *v, int nv)
{
    vb_i32 *b = (vb_i32 *)vb_ptr_try(v[1], 32);
    if (!b) return 0;
    vb_i32 inlen = b[1] > 0 ? b[1] : 0;
    unsigned char *in = inlen ? (unsigned char *)vb_ptr_try(b[0], inlen) : 0;
    if (inlen && !in) return 0;
    if (nv > 2 && v[2] && comp && in) {         /* (the CRC-32 of what goes in: a ZIP's entry) */
        vb_u32 *pc = (vb_u32 *)vb_ptr_try(v[2], 4);
        if (pc) *pc = (vb_u32)ZL.crc32(*pc, in, (uInt)inlen);
    }
    size_t cap = comp ? (size_t)inlen + (size_t)inlen / 8 + 1024 : (size_t)inlen * 4 + 4096, n = 0;
    unsigned char *out = (unsigned char *)malloc(cap);
    if (!out) return 0;
    z->next_in = in; z->avail_in = (uInt)inlen;
    int fin = comp && b[4] != 0, r;
    for (;;) {
        if (n == cap) { size_t c2 = cap * 2; unsigned char *o2 = (unsigned char *)realloc(out, c2); if (!o2) { free(out); return 0; } out = o2; cap = c2; }
        z->next_out = out + n; z->avail_out = (uInt)(cap - n);
        r = comp ? ZL.deflate(z, fin ? Z_FINISH : Z_SYNC_FLUSH) : ZL.inflate(z, Z_NO_FLUSH);
        n = cap - z->avail_out;
        if (r == Z_STREAM_END) break;
        if (r != Z_OK && r != Z_BUF_ERROR) { free(out); return 0; }
        if (z->avail_out > 0 && (comp ? !fin || r == Z_BUF_ERROR : z->avail_in == 0)) break;
    }
    if (!comp && nv > 2 && v[2] && n) {          /* (the CRC-32 of what came out) */
        vb_u32 *pc = (vb_u32 *)vb_ptr_try(v[2], 4);
        if (pc) *pc = (vb_u32)ZL.crc32(*pc, out, (uInt)n);
    }
    vb_dllarg d[1]; memset(d, 0, sizeof d);
    d[0].kind = VBD_INT; d[0].i = (vb_i64)(n ? n : 1);
    args y = { d, 1, 0 };
    vb_i32 num = (vb_i32)o_CoTaskMemAlloc(&y);
    unsigned char *dst = num ? (unsigned char *)vb_ptr_try(num, (vb_i32)(n ? n : 1)) : 0;
    if (!dst) { free(out); return 0; }
    if (n) memcpy(dst, out, n);
    free(out);
    b[2] = num; b[3] = (vb_i32)n;
    return 1;
}
static int zip_call(vb_i64 h, const vb_i32 *v, int nv, vb_i64 *ret)
{
    int b = thmem_of(h);
    if (b < 0 || thmem[b].size < 7300 || memcmp(thmem[b].real, zip_sig, sizeof zip_sig)) return 0;
    vb_i64 off = h - thmem[b].num;
    int k = -1;
    for (int i = 0; i < 10; i++) if (zip_offs[i] == off) k = i;
    if (k < 0 || !zl_load()) return 0;
    *ret = 0;
    switch (k) {
    case ZE_CINIT: case ZE_DINIT: {
        int i = 0;
        while (i < 64 && zstreams[i]) i++;
        if (i == 64) return 1;
        z_stream *z = (z_stream *)calloc(1, sizeof *z);
        if (!z) return 1;
        int r = k == ZE_CINIT ? ZL.deflateInit2_(z, 6, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY, ZL.zlibVersion(), (int)sizeof *z)
                              : ZL.inflateInit2_(z, -15, ZL.zlibVersion(), (int)sizeof *z);
        if (r != Z_OK) { free(z); return 1; }
        zstreams[i] = z; zstream_kind[i] = k == ZE_CINIT;
        *ret = ZE_BASE + 4 * i;
        return 1;
    }
    case ZE_CCLEAN: case ZE_DCLEAN: {
        z_stream *z = ze_ctx(v[0], k == ZE_CCLEAN);
        if (z) {
            if (k == ZE_CCLEAN) ZL.deflateEnd(z); else ZL.inflateEnd(z);
            free(z);
            zstreams[(v[0] - ZE_BASE) / 4] = 0;
        }
        return 1;
    }
    case ZE_CBLOCK: case ZE_DBLOCK: {
        z_stream *z = ze_ctx(v[0], k == ZE_CBLOCK);
        *ret = z ? ze_block(z, k == ZE_CBLOCK, v, nv) : 0;
        return 1;
    }
    case ZE_CRC: {                              /* CalcCrc32(pRtbl, pData, size, pCrc) */
        vb_i32 n = v[2];
        const unsigned char *p = n > 0 ? (const unsigned char *)vb_ptr_try(v[1], n) : 0;
        vb_u32 *pc = (vb_u32 *)vb_ptr_try(v[3], 4);
        if (p && pc) *pc = (vb_u32)ZL.crc32(*pc, p, (uInt)n);
        return 1;
    }
    }
    return 1;                                   /* (MemNonce, MemXor, ZipCrypt: not done) */
}
#else
static int zip_call(vb_i64 h, const vb_i32 *v, int nv, vb_i64 *ret) { (void)h; (void)v; (void)nv; (void)ret; return 0; }
#endif
/* VariantCopy(dest, src) / VariantClear(v): a Variant of the program at an address (VarPtr) or ByRef */
static vbvar *var_at(args *x, int i)
{
    if (i >= x->n) return 0;
    if (x->a[i].kind == VBD_VAR) return (vbvar *)x->a[i].p;
    if (x->a[i].kind == VBD_PTR)                /* (a Variant ByRef: the buffer call() made of it) */
        for (int k = 0; k < cur_nvars; k++) if (cur_vars[k].buf == x->a[i].p) return cur_vars[k].v;
    if (x->a[i].kind == VBD_INT && x->a[i].i) return (vbvar *)vb_ptr_try(x->a[i].i, (vb_i32)sizeof(vbvar));
    return 0;
}
static vb_i64 o_VariantCopy(args *x)
{
    vbvar *d = var_at(x, 0), *s = var_at(x, 1);
    if (!d || !s) return (vb_i32)0x80070057;   /* E_INVALIDARG */
    if (d != s) vb_vset(d, *s);
    return 0;
}
static vb_i64 o_VariantClear(args *x) { vbvar *v = var_at(x, 0); if (!v) return (vb_i32)0x80070057; vb_vfree(v); return 0; }
/* (20.20) an HGLOBAL with these bytes for the forms runtime (the data objects of the shell: CF_HDROP ...); its size */
vb_i32 vb_galloc(const void *data, vb_i32 n)
{
    vb_dllarg d[2]; memset(d, 0, sizeof d);
    d[0].kind = VBD_INT; d[0].i = 0x40; d[1].kind = VBD_INT; d[1].i = n;
    args x = { d, 2, 0 };
    vb_i32 h = (vb_i32)k_GlobalAlloc(&x);
    for (int i = 0; h && data && n > 0 && i < 256; i++) if (gm[i].h == h && gm[i].used) { memcpy(gm[i].p, data, (size_t)n); break; }
    return h;
}
vb_i32 vb_gsize(vb_i32 h)
{
    for (int i = 0; i < 256; i++) if (gm[i].p && gm[i].used && gm[i].h == h) return gm[i].n;
    return 0;
}

/* ---------------------------------------------------------------- kernel32: processes, sync */
static vb_i64 k_WinExec(args *x)
{
    char *c = a_str(x, 0);
    if (!c) return 2;
    char cmd[4200];
    vb_i32 mk = vb_mark();
    snprintf(cmd, sizeof cmd, "(%s) >/dev/null 2>&1 &", vb_stoutf8(vb_sfromansi(c, (int)strlen(c))));
    vb_release(mk);
    for (char *p = cmd; *p; p++) if (*p == '\\') *p = '/';
    return system(cmd) == 0 ? 33 : 2;
}
static vb_i64 k_ExitProcess(args *x) { vb_files_flush(); exit((int)a_int(x, 0)); return 0; }
static vb_i64 k_OutputDebugStringA(args *x) { char *s = a_str(x, 0); if (s && getenv("VBRT_TRACE")) fprintf(stderr, "%s\n", s); return 0; }
static vb_i64 k_handle(args *x) { (void)x; static vb_i32 next = 0x00600010; next += 4; return next; }   /* CreateMutex, CreateEvent */
/* processes: CreateProcess / OpenProcess (by the number Shell gives) / WaitForSingleObject /
 * GetExitCodeProcess / TerminateProcess - the classic "Shell and wait" of VB6 programs */
#include <sys/wait.h>
#include <signal.h>
static struct { vb_i32 h; pid_t pid; int done, code; } procs[64];
static vb_i32 proc_handle(pid_t pid)
{
    static vb_i32 next = 0x00700010;
    for (int i = 0; i < 64; i++)
        if (!procs[i].h) { procs[i].h = (next += 4); procs[i].pid = pid; procs[i].done = 0; procs[i].code = 0; return procs[i].h; }
    return 0;
}
static int proc_of(vb_i32 h)
{
    for (int i = 0; i < 64; i++) if (procs[i].h && procs[i].h == h) return i;
    return -1;
}
static int proc_poll(int i)                     /* 1: it has ended */
{
    if (procs[i].done) return 1;
    int st;
    pid_t r = waitpid(procs[i].pid, &st, WNOHANG);
    if (r == procs[i].pid) { procs[i].done = 1; procs[i].code = WIFEXITED(st) ? WEXITSTATUS(st) : 1; return 1; }
    if (r < 0 && kill(procs[i].pid, 0) != 0) { procs[i].done = 1; return 1; }   /* not our child: gone */
    return 0;
}
static vb_i64 k_CreateProcessA(args *x)
{
    char *app = a_str(x, 0), *cmdl = a_str(x, 1), *dir = a_str(x, 7);
    unsigned char *pi = (unsigned char *)a_ptr(x, 9, 16);
    char cmd[4200] = "";
    vb_i32 mk = vb_mark();
    const char *c = cmdl && *cmdl ? cmdl : app;
    if (!c) { vb_release(mk); return 0; }
    snprintf(cmd, sizeof cmd, "%s", vb_stoutf8(vb_sfromansi(c, (int)strlen(c))));
    vb_release(mk);
    for (char *p = cmd; *p; p++) if (*p == '\\') *p = '/';
    char wd[1500] = "";
    if (dir && *dir) lpath(dir, wd, sizeof wd);
    vb_files_flush();
    pid_t pid = fork();
    if (pid < 0) return 0;
    if (pid == 0) {
        if (wd[0] && chdir(wd) != 0) _exit(127);
        execl("/bin/sh", "sh", "-c", cmd, (char *)0);
        _exit(127);
    }
    if (pi) {
        vb_i32 h = proc_handle(pid), t = h + 1, id = (vb_i32)pid;
        memcpy(pi, &h, 4); memcpy(pi + 4, &t, 4); memcpy(pi + 8, &id, 4); memcpy(pi + 12, &id, 4);
    }
    return 1;
}
static vb_i64 k_OpenProcess(args *x)
{
    pid_t pid = (pid_t)a_int(x, 2);
    if (pid <= 0 || kill(pid, 0) != 0) return 0;
    for (int i = 0; i < 64; i++) if (procs[i].h && procs[i].pid == pid) return procs[i].h;
    return proc_handle(pid);
}
static vb_i64 k_WaitForSingleObject(args *x)
{
    int i = proc_of((vb_i32)a_int(x, 0));
    if (i < 0) return 0;                        /* WAIT_OBJECT_0: mutexes, events */
    vb_i64 ms = a_int(x, 1);
    vb_files_flush();
    for (vb_i64 waited = 0; ; waited += 20) {
        if (proc_poll(i)) return 0;
        if (ms >= 0 && ms != 0xFFFFFFFF && waited >= ms) return 0x102;   /* WAIT_TIMEOUT */
        usleep(20000);
    }
}
/* (Phase 59b) CoWaitForMultipleHandles(dwFlags, dwTimeout, cHandles, pHandles, lpdwindex) of ole32 (wqweto's
   cWebView2's message pump): as WaitForSingleObject here - a process handle when it has ended, an event or mutex
   (always signalled here) at once; the index of the first one, S_OK; RPC_S_CALLPENDING after the timeout */
static vb_i64 k_CoWaitForMultipleHandles(args *x)
{
    vb_i64 ms = a_int(x, 1);
    vb_i32 n = (vb_i32)a_int(x, 2);
    vb_i32 *h = n > 0 && n <= 64 ? (vb_i32 *)a_ptr(x, 3, 4 * n) : 0;
    vb_i32 *idx = a_long(x, 4);
    if (!h) return (vb_i32)0x80070057;         /* E_INVALIDARG */
    for (vb_i64 waited = 0; ; waited += 20) {
        for (vb_i32 k = 0; k < n; k++) {
            int i = proc_of(h[k]);
            if (i < 0 || proc_poll(i)) { if (idx) *idx = k; return 0; }
        }
        if (ms >= 0 && ms != 0xFFFFFFFF && waited >= ms) return (vb_i32)0x80010115;   /* RPC_S_CALLPENDING */
        usleep(20000);
    }
}
static vb_i64 k_GetExitCodeProcess(args *x)
{
    int i = proc_of((vb_i32)a_int(x, 0));
    vb_i32 *code = a_long(x, 1);
    if (i < 0 || !code) return 0;
    *code = proc_poll(i) ? procs[i].code : 259;   /* STILL_ACTIVE */
    return 1;
}
static vb_i64 k_TerminateProcess(args *x)
{
    int i = proc_of((vb_i32)a_int(x, 0));
    if (i < 0) return 0;
    kill(procs[i].pid, SIGTERM);
    proc_poll(i);
    procs[i].code = (int)a_int(x, 1);
    return 1;
}
static vb_i64 k_CloseHandleProc(vb_i32 h)
{
    int i = proc_of(h);
    if (i < 0) return 0;
    procs[i].h = 0;
    return 1;
}

/* ---------------------------------------------------------------- FindFirstFileA / FindNextFileA / FindClose
 * WIN32_FIND_DATA (318 bytes in VB6's layout): dwFileAttributes, ftCreationTime, ftLastAccessTime,
 * ftLastWriteTime, nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1, cFileName (260), cAlternate (14) */
#define FF_BASE 0x4F000
typedef struct { DIR *d; char dir[1500]; char pat[1500]; int wide; } findh;   /* (wide: FindFirstFileW's 592 bytes) */
static findh *ffh[32];
static void ft_put(unsigned char *p, time_t t)
{
    vb_i64 v = ((vb_i64)t + 11644473600LL) * 10000000LL;   /* 100 ns since 1601 */
    memcpy(p, &v, 8);
}
static int ff_next(findh *f, unsigned char *wfd)
{
    struct dirent *e;
    while ((e = readdir(f->d)) != 0) {
        if (fnmatch(f->pat, e->d_name, FNM_CASEFOLD) != 0) {
            if (!(strcmp(f->pat, "*.*") == 0)) continue;         /* "*.*" is every name, with or without a dot */
        }
        char full[1800]; struct stat st;
        snprintf(full, sizeof full, "%s/%s", f->dir, e->d_name);
        if (stat(full, &st) != 0) memset(&st, 0, sizeof st);
        memset(wfd, 0, f->wide ? 592 : 318);
        vb_i32 at = S_ISDIR(st.st_mode) ? 0x10 : 0x20;
        if (access(full, W_OK) != 0 && getuid() != 0) at |= 1;
        if (e->d_name[0] == '.' && strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) at |= 2;
        memcpy(wfd, &at, 4);
        ft_put(wfd + 4, st.st_ctime); ft_put(wfd + 12, st.st_atime); ft_put(wfd + 20, st.st_mtime);
        vb_u32 hi = (vb_u32)((unsigned long long)st.st_size >> 32), lo = (vb_u32)st.st_size;
        memcpy(wfd + 28, &hi, 4); memcpy(wfd + 32, &lo, 4);
        if (f->wide) {                          /* WIN32_FIND_DATAW: cFileName as 260 WCHARs */
            vb_i32 mk = vb_mark();
            vbs w = vb_sfromutf8(e->d_name);
            memcpy(wfd + 44, w.p, (size_t)(w.len < 259 ? w.len : 259) * 2);
            vb_release(mk);
        } else
            put_ansi(e->d_name, (char *)wfd + 44, 260);     /* the name in the ANSI code page of the program */
        return 1;
    }
    return 0;
}
static vb_i64 ff_first(char *p, unsigned char *wfd, int wide);
static vb_i64 k_FindFirstFileA(args *x)
{
    char p[1500];
    lpath(a_str(x, 0), p, sizeof p);
    unsigned char *wfd = (unsigned char *)a_ptr(x, 1, 318);
    if (!wfd) return -1;
    return ff_first(p, wfd, 0);
}
/* FindFirstFileW (Krool's VBCCR: its own Dir in Common.bas): the path in UTF-16, "\\?\" before it as Windows
   allows; WIN32_FIND_DATAW */
static vb_i64 k_FindFirstFileW(args *x)
{
    const vb_wchar *w = a_wstr(x, 0, 1);
    unsigned char *wfd = (unsigned char *)a_ptr(x, 1, 592);
    if (!w || !wfd) return -1;
    vb_i32 n = 0; while (w[n]) n++;
    if (n >= 4 && w[0] == '\\' && w[1] == '\\' && w[2] == '?' && w[3] == '\\') { w += 4; n -= 4; }
    vb_i32 mk = vb_mark();
    vbs t = { (vb_wchar *)w, n, 0 };
    char p[1500];
    snprintf(p, sizeof p, "%s", vb_stoutf8(t));
    vb_release(mk);
    for (char *q = p; *q; q++) if (*q == '\\') *q = '/';
    if (((p[0] | 0x20) >= 'a' && (p[0] | 0x20) <= 'z') && p[1] == ':') memmove(p, p + 2, strlen(p + 2) + 1);
    if (!p[0]) snprintf(p, sizeof p, ".");
    return ff_first(p, wfd, 1);
}
static vb_i64 k_FindNextFileW(args *x)
{
    vb_i64 i = a_int(x, 0) - FF_BASE;
    unsigned char *wfd = (unsigned char *)a_ptr(x, 1, 592);
    if (i < 1 || i >= 32 || !ffh[i] || !wfd) return seterr(6, 0);
    return ff_next(ffh[i], wfd) ? 1 : seterr(18, 0);                /* ERROR_NO_MORE_FILES */
}
static vb_i64 ff_first(char *p, unsigned char *wfd, int wide)
{
    int slot = -1;
    for (int i = 1; i < 32; i++) if (!ffh[i]) { slot = i; break; }
    if (slot < 0) return -1;
    findh *f = (findh *)calloc(1, sizeof *f);
    f->wide = wide;
    char *b = strrchr(p, '/');
    if (b) { *b = 0; snprintf(f->dir, sizeof f->dir, "%s", *p ? p : "/"); snprintf(f->pat, sizeof f->pat, "%s", b + 1); }
    else { snprintf(f->dir, sizeof f->dir, "."); snprintf(f->pat, sizeof f->pat, "%s", p); }
    if (!f->pat[0]) snprintf(f->pat, sizeof f->pat, "*");
    if (!strpbrk(f->pat, "*?")) {                 /* one name: found by its own name, not by the case of the disk */
        DIR *d = opendir(f->dir);
        if (!d) { free(f); return seterr(3, -1); }
        f->d = d;
    } else if (!(f->d = opendir(f->dir))) { free(f); return seterr(3, -1); }
    if (!ff_next(f, wfd)) { closedir(f->d); free(f); return seterr(2, -1); }
    ffh[slot] = f;
    return FF_BASE + slot;
}
static vb_i64 k_FindNextFileA(args *x)
{
    vb_i64 i = a_int(x, 0) - FF_BASE;
    unsigned char *wfd = (unsigned char *)a_ptr(x, 1, 318);
    if (i < 1 || i >= 32 || !ffh[i] || !wfd) return seterr(6, 0);
    return ff_next(ffh[i], wfd) ? 1 : seterr(18, 0);                /* ERROR_NO_MORE_FILES */
}
static vb_i64 k_FindClose(args *x)
{
    vb_i64 i = a_int(x, 0) - FF_BASE;
    if (i < 1 || i >= 32 || !ffh[i]) return 0;
    closedir(ffh[i]->d); free(ffh[i]); ffh[i] = 0;
    return 1;
}

/* ---------------------------------------------------------------- the processes (Toolhelp32), from /proc
 * PROCESSENTRY32 (296 bytes): dwSize, cntUsage, th32ProcessID, th32DefaultHeapID, th32ModuleID,
 * cntThreads, th32ParentProcessID, pcPriClassBase, dwFlags, szExeFile (260) */
#define SNAP_HANDLE 0x4E001
typedef struct { int pid, ppid, threads; char name[260]; } psnap;
static psnap *snap; static int nsnap, isnap;
static vb_i64 k_CreateToolhelp32Snapshot(args *x)
{
    (void)x;
    free(snap); snap = 0; nsnap = isnap = 0;
    DIR *d = opendir("/proc");
    if (!d) return -1;
    struct dirent *e; int cap = 0;
    while ((e = readdir(d)) != 0) {
        if (!isdigit((unsigned char)e->d_name[0])) continue;
        char fn[300], buf[600]; FILE *f;
        snprintf(fn, sizeof fn, "/proc/%s/stat", e->d_name);
        if (!(f = fopen(fn, "r"))) continue;
        size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[n] = 0;
        char *l = strchr(buf, '('), *r = strrchr(buf, ')');
        if (!l || !r) continue;
        if (nsnap == cap) { cap = cap ? cap * 2 : 64; snap = (psnap *)realloc(snap, sizeof(psnap) * (size_t)cap); }
        psnap *p = &snap[nsnap++];
        memset(p, 0, sizeof *p);
        p->pid = atoi(e->d_name);
        snprintf(p->name, sizeof p->name, "%.*s", (int)(r - l - 1), l + 1);
        int ppid = 0, thr = 1; char st;
        long dummy;
        if (sscanf(r + 2, "%c %d %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %d", &st, &ppid,
                   &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy,
                   &dummy, &dummy, &dummy, &thr) >= 2) { p->ppid = ppid; p->threads = thr; }
    }
    closedir(d);
    return SNAP_HANDLE;
}
static vb_i64 k_Process32(args *x, int first)
{
    if (a_int(x, 0) != SNAP_HANDLE) return 0;
    unsigned char *pe = (unsigned char *)a_ptr(x, 1, 296);
    if (!pe) return 0;
    if (first) isnap = 0;
    if (isnap >= nsnap) return 0;
    psnap *p = &snap[isnap++];
    vb_i32 v[9] = { 296, 0, p->pid, 0, 0, p->threads, p->ppid, 8, 0 };
    memcpy(pe, v, sizeof v);
    memset(pe + 36, 0, 260);
    memcpy(pe + 36, p->name, strnlen(p->name, 259));
    return 1;
}
static vb_i64 k_Process32First(args *x) { return k_Process32(x, 1); }
static vb_i64 k_Process32Next(args *x) { return k_Process32(x, 0); }
static vb_i64 k_GetPriorityClass(args *x) { (void)x; return 0x20; }     /* NORMAL_PRIORITY_CLASS */
/* winmm timeGetDevCaps: TIMECAPS { wPeriodMin, wPeriodMax } */
static vb_i64 w_timeGetDevCaps(args *x)
{
    vb_i32 *tc = (vb_i32 *)a_ptr(x, 0, 8);
    if (!tc) return 97;
    tc[0] = 1; tc[1] = 1000000;
    return 0;
}

/* winmm mixer: one mixer of its own (the volume of the computer is not the program's to change): the lines of a
   sound card of Windows 7 (Speakers with Wave, SW Synth, CD Audio, Line In, Microphone; Recording with Microphone and
   Line In), a Volume and a Mute on each, a Peak Meter on Wave and Recording; the values are kept here (Invasion's
   clsVolume: mixerOpen, mixerGetLineInfoA by component type, mixerGetLineControlsA one by type, Get/SetControlDetails) */
#define MX_HANDLE 0x00610001
typedef struct { vb_u32 id; int dest, src; vb_u32 type, target; int ch; const char *sn, *nm; int meter; } mxline;
static const mxline mxl_[] = {
    { 0xFFFF0000u, 0, -1, 4, 1, 2, "Volume", "Speakers", 0 },             /* DST_SPEAKERS (WAVEOUT target) */
    { 0xFFFF0001u, 1, -1, 7, 2, 2, "Recording", "Recording", 1 },         /* DST_WAVEIN */
    { 0x00000000u, 0, 0, 0x1008, 1, 2, "Wave", "Wave", 1 },               /* SRC_WAVEOUT */
    { 0x00010000u, 0, 1, 0x1004, 3, 2, "SW Synth", "SW Synth", 0 },       /* SRC_SYNTHESIZER (MIDIOUT) */
    { 0x00020000u, 0, 2, 0x1005, 5, 2, "CD Audio", "CD Audio", 0 },       /* SRC_COMPACTDISC (AUX) */
    { 0x00030000u, 0, 3, 0x1002, 0, 2, "Line In", "Line In", 0 },         /* SRC_LINE */
    { 0x00040000u, 0, 4, 0x1003, 0, 1, "Microphone", "Microphone", 0 },   /* SRC_MICROPHONE */
    { 0x00000001u, 1, 0, 0x1003, 2, 1, "Microphone", "Microphone", 0 },
    { 0x00010001u, 1, 1, 0x1002, 2, 2, "Line In", "Line In", 0 },
};
#define MX_NL ((int)(sizeof mxl_ / sizeof mxl_[0]))
static vb_i32 mx_val[MX_NL][3][2];             /* volume, mute, meter: two channels */
static int mx_inited, mx_opens;           /* (one handle for every mixerOpen: open while one is not closed) */
static void mx_init(void)
{
    if (mx_inited) return;
    mx_inited = 1;
    for (int i = 0; i < MX_NL; i++) mx_val[i][0][0] = mx_val[i][0][1] = 0xC000;
}
static int mx_ncontrols(int l) { return 2 + mxl_[l].meter; }
static vb_u32 mx_ctype(int k) { return k == 0 ? 0x50030001u : k == 1 ? 0x20010002u : 0x10020001u; }   /* VOLUME, MUTE, PEAKMETER */
static void mx_name(unsigned char *d, int n, const char *v) { memset(d, 0, (size_t)n); memcpy(d, v, strnlen(v, (size_t)n - 1)); }
static int mx_handle_ok(vb_i64 h) { return h == 0 || (h == MX_HANDLE && mx_opens > 0); }
static void mx_fill_line(unsigned char *p, int l)
{
    const mxline *m = &mxl_[l];
    int conns = 0;
    if (m->src < 0) for (int i = 0; i < MX_NL; i++) if (mxl_[i].src >= 0 && mxl_[i].dest == m->dest) conns++;
    put32(p + 4, (vb_u32)m->dest); put32(p + 8, m->src < 0 ? 0 : (vb_u32)m->src); put32(p + 12, m->id);
    put32(p + 16, m->src < 0 ? 1u : 0x80000001u);           /* ACTIVE (| SOURCE) */
    put32(p + 20, 0); put32(p + 24, m->type); put32(p + 28, (vb_u32)m->ch); put32(p + 32, (vb_u32)conns);
    put32(p + 36, (vb_u32)mx_ncontrols(l));
    mx_name(p + 40, 16, m->sn); mx_name(p + 56, 64, m->nm);
    put32(p + 120, m->target); put32(p + 124, 0); put16(p + 128, 1); put16(p + 130, 104); put32(p + 132, 0x0500);
    mx_name(p + 136, 32, "LinBASIC Mixer");
}
static void mx_fill_control(unsigned char *p, int l, int k)
{
    static const char *const sn[] = { "Volume", "Mute", "Peak" }, *const nm[] = { "Volume", "Mute", "Peak Meter" };
    memset(p + 4, 0, 144);
    put32(p, 148);
    put32(p + 4, (vb_u32)(l * 16 + k)); put32(p + 8, mx_ctype(k));
    put32(p + 12, mxl_[l].ch == 1 || k == 1 ? 1u : 0u);    /* UNIFORM */
    mx_name(p + 20, 16, sn[k]); mx_name(p + 36, 64, nm[k]);
    if (k == 2) { put32(p + 100, (vb_u32)-32768); put32(p + 104, 32767); put32(p + 124, 32767); }
    else { put32(p + 100, 0); put32(p + 104, k ? 1 : 65535); put32(p + 124, k ? 0 : 192); }
}
static vb_i64 w_mixerGetNumDevs(args *x) { (void)x; return 1; }
static vb_i64 w_mixerOpen(args *x)
{
    vb_i32 *ph = a_long(x, 0);
    if (a_int(x, 1) != 0 && a_int(x, 1) != MX_HANDLE) return 2;   /* MMSYSERR_BADDEVICEID */
    mx_init();
    mx_opens++;
    if (ph) *ph = MX_HANDLE;
    return 0;
}
static vb_i64 w_mixerClose(args *x) { if (a_int(x, 0) != MX_HANDLE || mx_opens <= 0) return 5; mx_opens--; return 0; }
static vb_i64 w_mixerGetID(args *x) { vb_i32 *id = a_long(x, 1); if (!mx_handle_ok(a_int(x, 0))) return 5; if (id) *id = 0; return 0; }
static vb_i64 w_mixerMessage(args *x) { (void)x; return 8; }      /* MMSYSERR_NOTSUPPORTED */
static vb_i64 w_mixerGetDevCapsA(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 2);
    if (a_int(x, 0) != 0 && a_int(x, 0) != MX_HANDLE) return 2;
    unsigned char *p = n > 0 ? (unsigned char *)a_ptr(x, 1, n < 48 ? n : 48) : 0;
    if (!p) return 11;
    unsigned char c[48];
    memset(c, 0, sizeof c);
    put16(c, 1); put16(c + 2, 104); put32(c + 4, 0x0500); mx_name(c + 8, 32, "LinBASIC Mixer"); put32(c + 44, 2);
    memcpy(p, c, (size_t)(n < 48 ? n : 48));
    return 0;
}
static vb_i64 w_mixerGetLineInfoA(args *x)
{
    if (!mx_handle_ok(a_int(x, 0))) return 5;
    unsigned char *p = (unsigned char *)a_ptr(x, 1, 168);
    if (!p) return 11;
    mx_init();
    vb_u32 f = (vb_u32)a_int(x, 2) & 0xF, v;
    int l = -1;
    switch (f) {
    case 0: memcpy(&v, p + 4, 4); for (int i = 0; i < MX_NL; i++) if (mxl_[i].src < 0 && (vb_u32)mxl_[i].dest == v) { l = i; break; } break;
    case 1: { vb_u32 d, sr; memcpy(&d, p + 4, 4); memcpy(&sr, p + 8, 4);
        for (int i = 0; i < MX_NL; i++) if (mxl_[i].src >= 0 && (vb_u32)mxl_[i].dest == d && (vb_u32)mxl_[i].src == sr) { l = i; break; }
        break; }
    case 2: memcpy(&v, p + 12, 4); for (int i = 0; i < MX_NL; i++) if (mxl_[i].id == v) { l = i; break; } break;
    case 3: memcpy(&v, p + 24, 4); for (int i = 0; i < MX_NL; i++) if (mxl_[i].type == v) { l = i; break; } break;
    case 4: memcpy(&v, p + 120, 4); for (int i = 0; i < MX_NL; i++) if (mxl_[i].target == v) { l = i; break; } break;
    default: return 10;                         /* MMSYSERR_INVALFLAG */
    }
    if (l < 0) return 1024;                     /* MIXERR_INVALLINE */
    mx_fill_line(p, l);
    return 0;
}
static vb_i64 w_mixerGetLineControlsA(args *x)
{
    if (!mx_handle_ok(a_int(x, 0))) return 5;
    unsigned char *p = (unsigned char *)a_ptr(x, 1, 24);
    if (!p) return 11;
    mx_init();
    vb_u32 f = (vb_u32)a_int(x, 2) & 0xF, lid, sel, n, cb, pa;
    memcpy(&lid, p + 4, 4); memcpy(&sel, p + 8, 4); memcpy(&n, p + 12, 4); memcpy(&cb, p + 16, 4); memcpy(&pa, p + 20, 4);
    if (cb < 148 || !pa) return 11;
    int l = -1, k = -1;
    if (f == 1) { l = (int)(sel / 16); k = (int)(sel % 16); if (l >= MX_NL || k >= mx_ncontrols(l)) return 1025; }
    else {
        for (int i = 0; i < MX_NL; i++) if (mxl_[i].id == lid) { l = i; break; }
        if (l < 0) return 1024;
        if (f == 2) { for (int j = 0; j < mx_ncontrols(l); j++) if (mx_ctype(j) == sel) { k = j; break; } if (k < 0) return 1025; }
        else if (f != 0) return 10;
    }
    if (f == 0) {
        if ((int)n != mx_ncontrols(l)) return 11;
        unsigned char *a = (unsigned char *)vb_ptr_resolve(pa, (vb_i32)(cb * n));
        if (!a) return 11;
        for (int j = 0; j < (int)n; j++) mx_fill_control(a + j * cb, l, j);
        return 0;
    }
    unsigned char *a = (unsigned char *)vb_ptr_resolve(pa, (vb_i32)cb);
    if (!a) return 11;
    mx_fill_control(a, l, k);
    if (f == 1) put32(p + 4, mxl_[l].id);
    return 0;
}
static vb_i64 mx_details(args *x, int set)
{
    if (!mx_handle_ok(a_int(x, 0))) return 5;
    unsigned char *p = (unsigned char *)a_ptr(x, 1, 24);
    if (!p) return 11;
    mx_init();
    if (((vb_u32)a_int(x, 2) & 0xF) != 0) return 10;   /* (LISTTEXT: no list controls) */
    vb_u32 id, ch, cb, pa;
    memcpy(&id, p + 4, 4); memcpy(&ch, p + 8, 4); memcpy(&cb, p + 16, 4); memcpy(&pa, p + 20, 4);
    int l = (int)(id / 16), k = (int)(id % 16);
    if (l >= MX_NL || k >= mx_ncontrols(l)) return 1025;
    int nch = k == 1 ? 1 : mxl_[l].ch;
    if (ch == 0 || (int)ch > nch || cb < 4 || !pa) return 11;
    unsigned char *a = (unsigned char *)vb_ptr_resolve(pa, (vb_i32)(cb * ch));
    if (!a) return 11;
    if (set) {
        if (k == 2) return 0;
        for (int c = 0; c < 2; c++) {
            vb_i32 v; memcpy(&v, a + (ch == 1 ? 0 : (c < (int)ch ? c : 0)) * cb, 4);
            if (k == 0) v = v < 0 ? 0 : v > 65535 ? 65535 : v; else v = v != 0;
            mx_val[l][k][c] = v;
        }
    } else
        for (int c = 0; c < (int)ch; c++) put32(a + c * cb, (vb_u32)mx_val[l][k][c]);
    return 0;
}
static vb_i64 w_mixerGetControlDetailsA(args *x) { return mx_details(x, 0); }
static vb_i64 w_mixerSetControlDetails(args *x) { return mx_details(x, 1); }
/* no recording device here: the programs ask waveInGetNumDevs and see none */
static vb_i64 w_waveInOpen(args *x) { (void)x; return 2; }

/* ---------------------------------------------------------------- advapi32: the registry
 * kept in ~/.local/share/linbasic-studio/registry.txt: one line per value,
 *   <key path>\t<value name>\t<type>\t<hex data>   (a key without values: <path>\t\t-1\t) */
typedef struct { char *key, *name; vb_i32 type; unsigned char *data; vb_i32 n; } regval;
static regval *rv; static int nrv, caprv, reg_loaded;
static struct { vb_i32 h; char *path; } rkeys[256];
static const char *reg_file(void)
{
    static char f[700];
    if (!f[0]) {
        const char *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME");
        char d[600];
        if (x && *x) snprintf(d, sizeof d, "%s/linbasic-studio", x); else snprintf(d, sizeof d, "%s/.local/share/linbasic-studio", h ? h : "/tmp");
        mkdir(d, 0777);
        snprintf(f, sizeof f, "%s/registry.txt", d);
    }
    return f;
}
static void reg_add(const char *key, const char *name, vb_i32 type, const unsigned char *d, vb_i32 n)
{
    if (nrv == caprv) { caprv = caprv ? caprv * 2 : 64; rv = (regval *)realloc(rv, sizeof(regval) * (size_t)caprv); }
    rv[nrv].key = strdup(key); rv[nrv].name = strdup(name); rv[nrv].type = type;
    rv[nrv].data = (unsigned char *)malloc((size_t)n + 1); if (n) memcpy(rv[nrv].data, d, (size_t)n); rv[nrv].data[n] = 0;
    rv[nrv].n = n; nrv++;
}
static int reg_find(const char *key, const char *name)
{
    for (int i = 0; i < nrv; i++) if (!strcasecmp(rv[i].key, key) && !strcasecmp(rv[i].name, name) && rv[i].type >= 0) return i;
    return -1;
}
static int reg_key_exists(const char *key)
{
    size_t n = strlen(key);
    for (int i = 0; i < nrv; i++)
        if (!strncasecmp(rv[i].key, key, n) && (rv[i].key[n] == 0 || rv[i].key[n] == '\\')) return 1;
    return 0;
}
static void reg_set_sz(const char *key, const char *name, const char *v) { if (reg_find(key, name) < 0) reg_add(key, name, 1, (const unsigned char *)v, (vb_i32)strlen(v) + 1); }
static void reg_load(void)
{
    if (reg_loaded) return;
    reg_loaded = 1;
    FILE *f = fopen(reg_file(), "r");
    if (f) {
        char line[66000];
        while (fgets(line, sizeof line, f)) {
            char *k = line, *t1 = strchr(k, '\t'); if (!t1) continue; *t1 = 0;
            char *nm = t1 + 1, *t2 = strchr(nm, '\t'); if (!t2) continue; *t2 = 0;
            char *ty = t2 + 1, *t3 = strchr(ty, '\t'); if (!t3) continue; *t3 = 0;
            char *hx = t3 + 1; hx[strcspn(hx, "\r\n")] = 0;
            vb_i32 n = (vb_i32)strlen(hx) / 2; unsigned char *d = (unsigned char *)malloc((size_t)n + 1);
            for (vb_i32 i = 0; i < n; i++) { unsigned v; sscanf(hx + 2 * i, "%2x", &v); d[i] = (unsigned char)v; }
            reg_add(k, nm, atoi(ty), d, n);
            free(d);
        }
        fclose(f);
    }
    /* what programs read of Windows */
    const char *u = getenv("USER");
    reg_set_sz("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "ProductName", "Windows 7 Professional");
    reg_set_sz("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "CurrentVersion", "6.1");
    reg_set_sz("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "CurrentBuildNumber", "7601");
    reg_set_sz("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "RegisteredOwner", u ? u : "user");
    reg_set_sz("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "RegisteredOrganization", "");
    reg_set_sz("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion", "ProgramFilesDir", "C:\\Program Files");
    reg_set_sz("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion", "CommonFilesDir", "C:\\Program Files\\Common Files");
    reg_set_sz("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", "x86 Processor");
    reg_set_sz("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "VendorIdentifier", "GenuineIntel");
    if (reg_find("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "~MHz") < 0) {
        vb_i32 mhz = 2000;
        FILE *c = fopen("/proc/cpuinfo", "r");
        if (c) { char l[512]; while (fgets(l, sizeof l, c)) if (!strncmp(l, "cpu MHz", 7)) { char *p = strchr(l, ':'); if (p) mhz = (vb_i32)atof(p + 1); break; } fclose(c); }
        reg_add("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "~MHz", 4, (unsigned char *)&mhz, 4);
    }
    reg_set_sz("HKEY_CURRENT_USER\\Control Panel\\Desktop", "Wallpaper", "");
}
static void reg_save(void)
{
    FILE *f = fopen(reg_file(), "w");
    if (!f) return;
    for (int i = 0; i < nrv; i++) {
        if (!strncasecmp(rv[i].key, "HKEY_LOCAL_MACHINE\\HARDWARE", 27)) continue;
        fprintf(f, "%s\t%s\t%d\t", rv[i].key, rv[i].name, rv[i].type);
        for (vb_i32 k = 0; k < rv[i].n; k++) fprintf(f, "%02x", rv[i].data[k]);
        fputc('\n', f);
    }
    fclose(f);
}
static const char *reg_root(vb_i64 h)
{
    switch ((vb_u32)h) {
    case 0x80000000u: return "HKEY_CLASSES_ROOT";
    case 0x80000001u: return "HKEY_CURRENT_USER";
    case 0x80000002u: return "HKEY_LOCAL_MACHINE";
    case 0x80000003u: return "HKEY_USERS";
    case 0x80000005u: return "HKEY_CURRENT_CONFIG";
    }
    for (int i = 0; i < 256; i++) if (rkeys[i].path && rkeys[i].h == (vb_i32)h) return rkeys[i].path;
    return 0;
}
static void reg_join(char *out, size_t n, const char *base, const char *sub)
{
    snprintf(out, n, "%s%s%s", base, sub && *sub ? "\\" : "", sub ? sub : "");
    size_t l = strlen(out);
    while (l && out[l - 1] == '\\') out[--l] = 0;
}
static vb_i32 reg_handle(const char *path)
{
    static vb_i32 next = 0x00500010;
    for (int i = 0; i < 256; i++) if (!rkeys[i].path) { rkeys[i].path = strdup(path); rkeys[i].h = next; next += 4; return rkeys[i].h; }
    return 0;
}
static vb_i64 reg_open(args *x, int sub, int out, int create)
{
    reg_load();
    const char *base = reg_root(a_int(x, 0));
    vb_i32 *ph = a_long(x, out);
    if (!base) return 6;                          /* ERROR_INVALID_HANDLE */
    char p[2048];
    reg_join(p, sizeof p, base, a_str(x, sub));
    if (!reg_key_exists(p) && !strchr(p, '\\')) {}         /* a root key: always there */
    else if (!reg_key_exists(p)) {
        if (!create) { if (ph) *ph = 0; return 2; } /* ERROR_FILE_NOT_FOUND */
        reg_add(p, "", -1, (const unsigned char *)"", 0);
        reg_save();
    }
    if (ph) *ph = reg_handle(p);
    return 0;
}
/* RegConnectRegistry: this computer only (lpMachineName empty): the predefined key itself; another one: ERROR_BAD_NETPATH
   (the media.bas of the DirectX 8 SDK samples) */
static vb_i64 a_RegConnectRegistryA(args *x)
{
    const char *m = a_str(x, 0);
    vb_i32 *ph = a_long(x, 2);
    if (m && *m && strcmp(m, "\\\\.") ) return 53;
    if (ph) *ph = (vb_i32)a_int(x, 1);
    return reg_root(a_int(x, 1)) ? 0 : 6;
}
static vb_i64 a_RegOpenKeyA(args *x) { return reg_open(x, 1, 2, 0); }
static vb_i64 a_RegOpenKeyExA(args *x) { return reg_open(x, 1, 4, 0); }
static vb_i64 a_RegCreateKeyA(args *x) { return reg_open(x, 1, 2, 1); }
static vb_i64 a_RegCreateKeyExA(args *x)
{
    vb_i64 r = reg_open(x, 1, 7, 1);
    vb_i32 *disp = x->n > 8 && x->a[8].kind == VBD_PTR ? a_long(x, 8) : 0;
    if (disp) *disp = 1;
    return r;
}
static vb_i64 a_RegCloseKey(args *x)
{
    vb_i32 h = (vb_i32)a_int(x, 0);
    for (int i = 0; i < 256; i++) if (rkeys[i].path && rkeys[i].h == h) { free(rkeys[i].path); rkeys[i].path = 0; }
    return 0;
}
static vb_i64 a_RegSetValueExA(args *x)
{
    reg_load();
    const char *k = reg_root(a_int(x, 0));
    if (!k) return 6;
    char *name = a_str(x, 1);
    vb_i32 type = (vb_i32)a_int(x, 3), n = (vb_i32)a_int(x, 5);
    const unsigned char *d;
    if (x->a[4].kind == VBD_STR) { d = (const unsigned char *)x->ansi[4]; if (type == 1 || type == 2) n = d ? (vb_i32)strlen((const char *)d) + 1 : 1; }
    else d = (const unsigned char *)a_ptr(x, 4, n > 0 ? n : 1);
    if (!d) { d = (const unsigned char *)""; n = 0; }
    int i = reg_find(k, name ? name : "");
    if (i >= 0) { free(rv[i].data); rv[i].data = (unsigned char *)malloc((size_t)n + 1); memcpy(rv[i].data, d, (size_t)n); rv[i].data[n] = 0; rv[i].n = n; rv[i].type = type; }
    else reg_add(k, name ? name : "", type, d, n);
    reg_save();
    return 0;
}
static vb_i64 a_RegSetValueA(args *x)       /* RegSetValue(hKey, subkey, REG_SZ, data, n): the default value */
{
    reg_load();
    const char *base = reg_root(a_int(x, 0));
    if (!base) return 6;
    char p[2048]; reg_join(p, sizeof p, base, a_str(x, 1));
    char *v = a_str(x, 3);
    int i = reg_find(p, "");
    if (i >= 0) { free(rv[i].data); rv[i].data = (unsigned char *)strdup(v ? v : ""); rv[i].n = (vb_i32)strlen(v ? v : "") + 1; rv[i].type = 1; }
    else reg_add(p, "", 1, (const unsigned char *)(v ? v : ""), (vb_i32)strlen(v ? v : "") + 1);
    reg_save();
    return 0;
}
static vb_i64 a_RegQueryValueExA(args *x)
{
    reg_load();
    const char *k = reg_root(a_int(x, 0));
    if (!k) return 6;
    char *name = a_str(x, 1);
    int i = reg_find(k, name ? name : "");
    vb_i32 *type = x->n > 3 && x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    vb_i32 *size = x->n > 5 ? a_long(x, 5) : 0;
    if (i < 0) return 2;
    if (type) *type = rv[i].type;
    vb_i32 room = size ? *size : 0;
    unsigned char *d = x->n > 4 && !(x->a[4].kind == VBD_INT && x->a[4].i == 0) ? (unsigned char *)a_ptr(x, 4, room > 0 ? room : 1) : 0;
    if (x->n > 4 && x->a[4].kind == VBD_STR) d = (unsigned char *)x->ansi[4];
    if (size) *size = rv[i].n;
    if (!d) return 0;
    if (room < rv[i].n) return 234;               /* ERROR_MORE_DATA */
    memcpy(d, rv[i].data, (size_t)rv[i].n);
    return 0;
}
/* RegQueryValueExW: the name in UTF-16; a string value (REG_SZ, EXPAND_SZ, MULTI_SZ) in UTF-16, its size in bytes */
static vb_i64 a_RegQueryValueExW(args *x)
{
    reg_load();
    const char *k = reg_root(a_int(x, 0));
    if (!k) return 6;
    const vb_wchar *wn = a_wstr(x, 1, 1);
    char name[512]; int m = 0;
    for (; wn && wn[m] && m < 511; m++) name[m] = wn[m] < 128 ? (char)wn[m] : '?';
    name[m] = 0;
    int i = reg_find(k, name);
    vb_i32 *type = x->n > 3 && x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    vb_i32 *size = x->n > 5 ? a_long(x, 5) : 0;
    if (i < 0) return 2;
    if (type) *type = rv[i].type;
    int str = rv[i].type == 1 || rv[i].type == 2 || rv[i].type == 7;
    vb_i32 need = str ? rv[i].n * 2 : rv[i].n, room = size ? *size : 0;
    unsigned char *d = x->n > 4 && !(x->a[4].kind == VBD_INT && x->a[4].i == 0) ? (unsigned char *)a_ptr(x, 4, room > 0 ? room : 1) : 0;
    if (size) *size = need;
    if (!d) return 0;
    if (room < need) return 234;                  /* ERROR_MORE_DATA */
    if (str) { vb_wchar *w = (vb_wchar *)d; for (int j = 0; j < rv[i].n; j++) w[j] = (unsigned char)rv[i].data[j]; }
    else memcpy(d, rv[i].data, (size_t)rv[i].n);
    return 0;
}
static vb_i64 a_RegQueryValueA(args *x)
{
    reg_load();
    const char *base = reg_root(a_int(x, 0));
    if (!base) return 6;
    char p[2048]; reg_join(p, sizeof p, base, a_str(x, 1));
    int i = reg_find(p, "");
    vb_i32 *size = a_long(x, 3);
    if (i < 0) return 2;
    char *b = a_str(x, 2);
    if (b && size && *size >= rv[i].n) memcpy(b, rv[i].data, (size_t)rv[i].n);
    if (size) *size = rv[i].n;
    return 0;
}
static vb_i64 a_RegDeleteValueA(args *x)
{
    reg_load();
    const char *k = reg_root(a_int(x, 0));
    char *name = a_str(x, 1);
    int i = k ? reg_find(k, name ? name : "") : -1;
    if (i < 0) return 2;
    rv[i] = rv[--nrv];
    reg_save();
    return 0;
}
static vb_i64 a_RegDeleteKeyA(args *x)
{
    reg_load();
    const char *base = reg_root(a_int(x, 0));
    if (!base) return 6;
    char p[2048]; reg_join(p, sizeof p, base, a_str(x, 1));
    size_t n = strlen(p); int found = 0;
    for (int i = 0; i < nrv; i++)
        if (!strncasecmp(rv[i].key, p, n) && (rv[i].key[n] == 0 || rv[i].key[n] == '\\')) { rv[i] = rv[--nrv]; i--; found = 1; }
    if (found) reg_save();
    return found ? 0 : 2;
}
/* the sub-keys of a key, in order: RegEnumKey(Ex) */
static vb_i64 a_RegEnumKeyA(args *x)
{
    reg_load();
    const char *k = reg_root(a_int(x, 0));
    if (!k) return 6;
    vb_i32 want = (vb_i32)a_int(x, 1), seen = 0;
    size_t n = strlen(k);
    char names[256][260]; int nn = 0;
    for (int i = 0; i < nrv && nn < 256; i++) {
        if (strncasecmp(rv[i].key, k, n) || rv[i].key[n] != '\\') continue;
        const char *rest = rv[i].key + n + 1;
        size_t l = strcspn(rest, "\\"); if (l >= 260) l = 259;
        int dup = 0;
        for (int j = 0; j < nn; j++) if (strlen(names[j]) == l && !strncasecmp(names[j], rest, l)) dup = 1;
        if (!dup) { memcpy(names[nn], rest, l); names[nn][l] = 0; nn++; }
    }
    (void)seen;
    if (want < 0 || want >= nn) return 259;      /* ERROR_NO_MORE_ITEMS */
    char *b = a_str(x, 2);
    vb_i32 *psize = x->a[3].kind == VBD_PTR ? a_long(x, 3) : 0;
    vb_i64 room = psize ? *psize : a_int(x, 3);
    put_text(b, room, names[want]);
    if (psize) *psize = (vb_i32)strlen(names[want]);
    return 0;
}
static vb_i64 a_RegEnumValueA(args *x)
{
    reg_load();
    const char *k = reg_root(a_int(x, 0));
    if (!k) return 6;
    vb_i32 want = (vb_i32)a_int(x, 1), seen = 0;
    for (int i = 0; i < nrv; i++) {
        if (strcasecmp(rv[i].key, k) || rv[i].type < 0) continue;
        if (seen++ != want) continue;
        vb_i32 *nsize = a_long(x, 3);
        put_text(a_str(x, 2), nsize ? *nsize : 0, rv[i].name);
        if (nsize) *nsize = (vb_i32)strlen(rv[i].name);
        vb_i32 *type = x->n > 5 && x->a[5].kind == VBD_PTR ? a_long(x, 5) : 0;
        if (type) *type = rv[i].type;
        vb_i32 *dsize = x->n > 7 && x->a[7].kind == VBD_PTR ? a_long(x, 7) : 0;
        unsigned char *d = x->n > 6 && !(x->a[6].kind == VBD_INT && x->a[6].i == 0) ? (unsigned char *)a_ptr(x, 6, dsize && *dsize > 0 ? *dsize : 1) : 0;
        if (x->n > 6 && x->a[6].kind == VBD_STR) d = (unsigned char *)x->ansi[6];
        if (d && dsize && *dsize >= rv[i].n) memcpy(d, rv[i].data, (size_t)rv[i].n);
        if (dsize) *dsize = rv[i].n;
        return 0;
    }
    return 259;
}
static vb_i64 a_RegQueryInfoKeyA(args *x) { (void)x; return 0; }

/* ---------------------------------------------------------------- shell32 */
static vb_i64 s_ShellExecuteA(args *x)
{
    char *op = a_str(x, 1), *file = a_str(x, 2), *par = a_str(x, 3);
    if (!file || !*file) return 2;
    char f[1500], cmd[3500];
    int url = strstr(file, "://") != 0 || !strncasecmp(file, "mailto:", 7) || !strncasecmp(file, "www.", 4);
    if (url) snprintf(f, sizeof f, "%s%s", !strncasecmp(file, "www.", 4) ? "http://" : "", file);
    else lpath(file, f, sizeof f);
    const char *ext = strrchr(f, '.');
    int exe = !url && ext && (!strcasecmp(ext, ".exe") || !strcasecmp(ext, ".bat") || !strcasecmp(ext, ".com"));
    if (op && !strcasecmp(op, "explore")) exe = 0;
    if (!url && access(f, F_OK) != 0) return 2;  /* SE_ERR_FNF */
    if (exe) snprintf(cmd, sizeof cmd, "('%s' %s) >/dev/null 2>&1 &", f, par ? par : "");
    else snprintf(cmd, sizeof cmd, "xdg-open '%s' >/dev/null 2>&1 &", f);
    return system(cmd) == 0 ? 42 : 31;
}
/* the special folders (CSIDL) and their "item lists": numbers that stand for a path */
/* (one number for one path: the programs never free them - CoTaskMemFree, ILFree do nothing - and the list of the
   Printers folder, of ucShellBrowse, asks for the same ones again and again.) Phase 59: the number is that of memory
   holding an ITEMIDLIST as Windows' - one SHITEMID (cb, "LBPI", zeros to 40, the path) and the 0 that ends it - so a
   program that copies an item list into a Byte array by its sizes (wqweto's PrintersCombo: pvToPidl, the printers'
   folder and a printer joined by CopyMemory) gives the shell a copy that is the same place: an item list that is
   no number of these is read in memory, the last such SHITEMID in it. (The zeros: no field of an object there for
   the code that tries a number as an ObjPtr.) */
#define PIDL_OFF 40
typedef struct { char *path; vb_i32 num; } pidlent;
static pidlent *pidlv; static int npidl, cappidl;
static int *pidl_hp, *pidl_hn; static int pidl_hcap;     /* (index + 1 by path, by number) */
static unsigned pidl_shash(const char *s) { unsigned h = 2166136261u; while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; } return h; }
static void pidl_hput(int i)
{
    unsigned m = (unsigned)pidl_hcap - 1, h = pidl_shash(pidlv[i].path) & m;
    while (pidl_hp[h]) h = (h + 1) & m;
    pidl_hp[h] = i + 1;
    h = ((unsigned)pidlv[i].num * 2654435761u) & m;
    while (pidl_hn[h]) h = (h + 1) & m;
    pidl_hn[h] = i + 1;
}
vb_i32 vb_pidl_make(const char *path)
{
    if (!path) path = "";
    if (pidl_hcap) {
        unsigned m = (unsigned)pidl_hcap - 1;
        for (unsigned h = pidl_shash(path) & m; pidl_hp[h]; h = (h + 1) & m)
            if (!strcmp(pidlv[pidl_hp[h] - 1].path, path)) return pidlv[pidl_hp[h] - 1].num;
    }
    size_t L = strlen(path);
    if (L > 60000) return 0;
    vb_u16 cb = (vb_u16)(PIDL_OFF + L + 1);
    size_t sz = (size_t)cb + 2 < 64 ? 64 : (size_t)cb + 2;
    unsigned char *b = (unsigned char *)calloc(1, sz);
    if (!b) return 0;
    memcpy(b, &cb, 2); memcpy(b + 2, "LBPI", 4); memcpy(b + PIDL_OFF, path, L + 1);
    if (npidl == cappidl) {
        int nc = cappidl ? cappidl * 2 : 256;
        pidlent *n = (pidlent *)realloc(pidlv, sizeof *n * (size_t)nc);
        if (!n) { free(b); return 0; }
        pidlv = n; cappidl = nc;
    }
    vb_i32 num = vb_varptr(b, (vb_i32)sz);
    pidlv[npidl].path = (char *)b + PIDL_OFF; pidlv[npidl].num = num; npidl++;
    if (npidl * 2 > pidl_hcap) {
        int nc = pidl_hcap ? pidl_hcap * 2 : 1024;
        free(pidl_hp); free(pidl_hn);
        pidl_hp = (int *)calloc((size_t)nc, sizeof(int)); pidl_hn = (int *)calloc((size_t)nc, sizeof(int));
        if (!pidl_hp || !pidl_hn) { free(pidl_hp); free(pidl_hn); pidl_hp = pidl_hn = 0; pidl_hcap = 0; return num; }
        pidl_hcap = nc;
        for (int i = 0; i < npidl; i++) pidl_hput(i);
    } else pidl_hput(npidl - 1);
    return num;
}
static const char *pidl_path(vb_i64 p)
{
    if (!p) return 0;
    if (pidl_hcap) {
        unsigned m = (unsigned)pidl_hcap - 1;
        for (unsigned h = ((unsigned)(vb_i32)p * 2654435761u) & m; pidl_hn[h]; h = (h + 1) & m)
            if (pidlv[pidl_hn[h] - 1].num == (vb_i32)p) return pidlv[pidl_hn[h] - 1].path;
    }
    const char *last = 0;                       /* (a copy: its SHITEMIDs in memory) */
    vb_i64 off = 0;
    for (int k = 0; k < 64; k++) {
        const unsigned char *q = (const unsigned char *)vb_ptr_try(p + off, 2);
        if (!q) break;
        vb_u16 cb; memcpy(&cb, q, 2);
        if (!cb) break;
        q = (const unsigned char *)vb_ptr_try(p + off, cb);
        if (!q) break;
        if (cb > PIDL_OFF && !memcmp(q + 2, "LBPI", 4) && !q[cb - 1]) last = (const char *)q + PIDL_OFF;
        off += cb;
    }
    return last;
}
const char *vb_pidl_path(vb_i32 p) { return pidl_path(p); }   /* (SHGetFileInfo of winapi_ext.inc) */
/* (Phase 59b) the same for an item list given ByRef (SHGetFileInfo(pidlAbsolute(0), ...) of wqweto's cPrintersCombo:
   the Printers folder's item, then the printer's, in a Byte array): the path of its last item of the runtime */
const char *vb_pidl_path_mem(const void *m)
{
    const unsigned char *q = (const unsigned char *)m;
    const char *last = 0;
    for (int k = 0; q && k < 64; k++) {
        vb_u16 cb; memcpy(&cb, q, 2);
        if (!cb) break;
        if (cb > PIDL_OFF && !memcmp(q + 2, "LBPI", 4) && !q[cb - 1]) last = (const char *)q + PIDL_OFF;
        q += cb;
    }
    return last;
}
static void csidl_path(int c, char *out, size_t n)
{
    const char *h = getenv("HOME"); if (!h) h = "/tmp";
    switch (c & 0xFF) {
    case 0x00: case 0x10: case 0x19: snprintf(out, n, "%s/Desktop", h); break;
    case 0x05: case 0x2E: snprintf(out, n, "%s/Documents", h); break;
    case 0x0D: snprintf(out, n, "%s/Music", h); break;
    case 0x27: snprintf(out, n, "%s/Pictures", h); break;
    case 0x0E: snprintf(out, n, "%s/Videos", h); break;
    case 0x1A: case 0x23: snprintf(out, n, "%s/.config", h); break;
    case 0x1C: snprintf(out, n, "%s/.local/share", h); break;
    case 0x24: snprintf(out, n, "%s", win_dir(0)); break;
    case 0x25: case 0x29: snprintf(out, n, "%s", win_dir(1)); break;
    case 0x14: snprintf(out, n, "/usr/share/fonts"); break;
    case 0x26: case 0x2A: snprintf(out, n, "/usr"); break;
    case 0x20: snprintf(out, n, "%s/.cache", h); break;
    default: snprintf(out, n, "%s", h);
    }
}
static vb_i64 s_SHGetSpecialFolderLocation(args *x)
{
    char p[1024]; csidl_path((int)a_int(x, 1), p, sizeof p);
    if (((int)a_int(x, 1) & 0xFF) == 4) snprintf(p, sizeof p, "::printers");   /* CSIDL_PRINTERS (as SHGetFolderLocation) */
    vb_i32 *out = a_long(x, 2);
    if (out) *out = vb_pidl_make(p);
    return 0;
}
/* SHGetFolderLocation(hwnd, csidl, hToken, dwReserved, ppidl): as SHGetSpecialFolderLocation; CSIDL_PRINTERS (4) the
   Printers folder of the shell (forms/shellns.inc: "::printers") */
/* IsBadCodePtr(p): a number that is no memory of the runtime is bad (0 too: the end of a vtable the self-subclassers
   of Paul Caton probe, Phase 20.19.3) */
static vb_i64 k_IsBadCodePtr(args *x) { vb_i64 a = a_int(x, 0); return a && vb_ptr_try(a, 1) ? 0 : 1; }
static vb_i64 s_SHGetFolderLocation(args *x)
{
    vb_i32 *out = a_long(x, 4);
    if (!out) return (vb_i32)0x80070057;
    int c = (int)a_int(x, 1) & 0xFF;
    if (c == 4) { *out = vb_pidl_make("::printers"); return 0; }
    char p[1024]; csidl_path(c, p, sizeof p);
    *out = vb_pidl_make(p);
    return 0;
}
/* ILCombine(pidl1, pidl2): the item list of the second under the first (a whole path of its own: that one) */
static vb_i64 s_ILCombine(args *x)
{
    const char *a = pidl_path(a_int(x, 0)), *b = pidl_path(a_int(x, 1));
    if (!b) return a ? vb_pidl_make(a) : 0;
    if (!a || b[0] == '/' || !strncmp(b, "::", 2)) return vb_pidl_make(b);
    char p[2048]; snprintf(p, sizeof p, "%s/%s", a, b);
    return vb_pidl_make(p);
}
/* ILFindLastID(pidl): the last name of the list (a PIDL of the runtime for it, as ILCombine joins), ILIsEqual(a, b),
   ILClone / ILCloneFull(pidl): the same number (the numbers are never freed), ILGetSize(pidl) */
static vb_i64 s_ILFindLastID(args *x)
{
    vb_i32 p = (vb_i32)a_int(x, 0);
    const char *a = pidl_path(p);
    if (!a) return p;
    if (!strncmp(a, "::", 2) && !strchr(a + 2, '/')) return p;
    const char *b = strrchr(a, '/');
    if (!b || !b[1]) return p;
    return vb_pidl_make(b + 1);
}
static vb_i64 s_ILIsEqual(args *x)
{
    const char *a = pidl_path(a_int(x, 0)), *b = pidl_path(a_int(x, 1));
    return a && b ? !strcmp(a, b) : a_int(x, 0) == a_int(x, 1);
}
static vb_i64 s_ILClone(args *x) { return a_int(x, 0); }
static vb_i64 s_ILGetSize(args *x) { const char *a = pidl_path(a_int(x, 0)); return a ? (vb_i64)strlen(a) + 4 : 2; }
/* SHParseDisplayName(pszName, pbc, ppidl, sfgaoIn, psfgaoOut): a PIDL of the runtime for the name (UTF-16) */
static vb_i64 s_SHParseDisplayName(args *x)
{
    const vb_wchar *w = a_wstr(x, 0, 1);
    vb_i32 *out = a_long(x, 2), *att = x->n > 4 && !(x->a[4].kind == VBD_INT && !x->a[4].i) ? a_long(x, 4) : 0;
    if (!w || !out) return (vb_i32)0x80070057;    /* E_INVALIDARG */
    char p[1024]; int n = 0;
    for (; w[n] && n < 1023; n++) p[n] = w[n] < 128 ? (char)w[n] : '?';
    p[n] = 0;
    *out = vb_pidl_make(p);
    if (att) *att = 0;
    return 0;
}
/* SHGetNameFromIDList(pidl, sigdnName, ppszName): SIGDN_NORMALDISPLAY its name ("Local Disk (C:)" of a drive),
 * SIGDN_FILESYSPATH and the others its path; a string the program frees with CoTaskMemFree */
static vb_i64 s_SHGetNameFromIDList(args *x)
{
    const char *p = pidl_path(a_int(x, 0));
    vb_i32 *out = a_long(x, 2);
    if (!p || !out) return (vb_i32)0x80070057;
    char nm[1100];
    vb_i32 how = (vb_i32)a_int(x, 1);
    size_t L = strlen(p);
    if (how == 0 && L >= 2 && L <= 3 && p[1] == ':') snprintf(nm, sizeof nm, "Local Disk (%c:)", p[0]);
    else if (how == 0) { const char *b = p + L; while (b > p && b[-1] != '\\' && b[-1] != '/') b--; snprintf(nm, sizeof nm, "%s", *b ? b : p); }
    else snprintf(nm, sizeof nm, "%s", p);
    vb_wchar w[1100]; int n = 0;
    for (; nm[n] && n < 1099; n++) w[n] = (unsigned char)nm[n];
    w[n] = 0;
    *out = (vb_i32)bstr_ret(bstr_new(w, n * 2));
    return 0;
}
static vb_i64 s_SHGetPathFromIDListA(args *x)
{
    const char *p = pidl_path(a_int(x, 0));
    char *b = a_str(x, 1);
    if (!p || !b) { if (b) b[0] = 0; return 0; }
    put_text(b, 260, p);
    return 1;
}
static vb_i64 s_SHGetSpecialFolderPathA(args *x)
{
    char p[1024]; csidl_path((int)a_int(x, 2), p, sizeof p);
    if (a_int(x, 3)) mkdir(p, 0777);
    put_text(a_str(x, 1), 260, p);
    return 1;
}
static vb_i64 s_SHGetFolderPathA(args *x)
{
    char p[1024]; csidl_path((int)a_int(x, 1), p, sizeof p);
    put_text(a_str(x, 4), 260, p);
    return 0;
}
/* SHFileOperation: SHFILEOPSTRUCT (wFunc 1 move, 2 copy, 3 delete, 4 rename; pFrom/pTo lists) */
static vb_i64 s_SHFileOperationA(args *x)
{
    unsigned char *s = (unsigned char *)a_ptr(x, 0, 30);
    if (!s) return 1;
    vb_i32 func, from, to;
    memcpy(&func, s + 4, 4); memcpy(&from, s + 8, 4); memcpy(&to, s + 12, 4);
    const char *pf = from ? (const char *)vb_ptr_resolve(from, 1) : 0, *pt = to ? (const char *)vb_ptr_resolve(to, 1) : 0;
    if (!pf) return 1;
    int bad = 0;
    for (const char *f = pf; *f; f += strlen(f) + 1) {
        char a[1500], b[1500]; lpath(f, a, sizeof a);
        if (func == 3) { if (remove(a) != 0) bad = 1; continue; }
        if (!pt) { bad = 1; continue; }
        lpath(pt, b, sizeof b);
        struct stat st;
        if (stat(b, &st) == 0 && S_ISDIR(st.st_mode)) {
            const char *base = strrchr(a, '/'); base = base ? base + 1 : a;
            size_t l = strlen(b), k = strlen(base); if (l + 1 + k < sizeof b) { b[l] = '/'; memcpy(b + l + 1, base, k + 1); }
        }
        if (func == 2) { if (!copy_file(a, b, 0)) bad = 1; }
        else if (rename(a, b) != 0) bad = 1;
    }
    return bad;
}
static vb_i64 s_ShellAboutA(args *x)
{
    vb_i32 mk = vb_mark();
    char *app = a_str(x, 1), *other = a_str(x, 2), t[1024];
    snprintf(t, sizeof t, "%s\n%s", app ? app : "", other ? other : "");
    vb_msgbox(vb_sfromansi(t, (int)strlen(t)), 64, vb_sfromansi(app ? app : "", app ? (int)strlen(app) : 0));
    vb_release(mk);
    return 1;
}
static vb_i64 o_CoCreateGuid(args *x)
{
    unsigned char *g = (unsigned char *)a_ptr(x, 0, 16);
    if (!g) return 0x80004003;
    FILE *f = fopen("/dev/urandom", "rb");
    if (!f || fread(g, 1, 16, f) != 16) for (int i = 0; i < 16; i++) g[i] = (unsigned char)rand();
    if (f) fclose(f);
    g[7] = (unsigned char)((g[7] & 0x0F) | 0x40); g[8] = (unsigned char)((g[8] & 0x3F) | 0x80);
    return 0;
}
static vb_i64 i_InternetGetConnectedState(args *x)
{
    vb_i32 *fl = a_long(x, 0);
    if (fl && x->a[0].kind == VBD_PTR) *fl = 0x02;      /* INTERNET_CONNECTION_LAN */
    return 1;
}
static vb_i64 w_waveOutGetVolume(args *x) { vb_i32 *v = a_long(x, 1); if (v && x->a[1].kind == VBD_PTR) *v = -1; return 0; }


/* ---------------------------------------------------------------- more of kernel32, shlwapi, msvbvm60, winmm */
static vb_i64 k_SleepEx(args *x) { vb_files_flush(); usleep((useconds_t)(a_int(x, 0) * 1000)); return 0; }
static vb_i64 k_GetStdHandle(args *x) { vb_i32 n = (vb_i32)a_int(x, 0); return n == -10 ? 0x00600001 : n == -11 ? 0x00600002 : 0x00600003; }
static vb_i64 k_GlobalAddAtomA(args *x) { (void)x; static vb_i32 next = 0xC000; return next++; }
static vb_i64 k_GetModuleHandleW(args *x) { (void)x; return 0x00400000; }
static vb_i64 k_IsProcessorFeaturePresent(args *x) { vb_i32 f = (vb_i32)a_int(x, 0); return f == 6 || f == 10 || f == 3; }   /* MMX, SSE2, ... */
static vb_i64 k_GetSystemPowerStatus(args *x)
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 12);
    if (!p) return 0;
    memset(p, 0, 12);
    p[0] = 1; p[1] = 255; p[2] = 255;           /* on AC power, battery unknown */
    vb_i32 m1 = -1; memcpy(p + 4, &m1, 4); memcpy(p + 8, &m1, 4);
    return 1;
}
static vb_i64 k_GetComputerNameExA(args *x)
{
    char host[256] = "LINUX";
    gethostname(host, sizeof host - 1);
    char *buf = a_str(x, 1);
    vb_i32 *n = (vb_i32 *)a_ptr(x, 2, 4);
    if (!buf || !n) return 0;
    size_t l = strlen(host);
    if ((vb_i32)l >= *n) { *n = (vb_i32)l + 1; return 0; }
    memcpy(buf, host, l + 1); *n = (vb_i32)l;
    return 1;
}
static vb_i64 sh_PathFileExistsA(args *x)
{
    char *s = a_str(x, 0), p[1500];
    if (!s) return 0;
    lpath(s, p, sizeof p);
    struct stat st;
    return stat(p, &st) == 0;
}
static vb_i64 sh_PathIsDirectoryA(args *x)
{
    char *s = a_str(x, 0), p[1500];
    if (!s) return 0;
    lpath(s, p, sizeof p);
    struct stat st;
    return stat(p, &st) == 0 && S_ISDIR(st.st_mode) ? 16 : 0;
}
static vb_i64 sh_DllGetVersion(args *x)
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 20);
    if (!p) return 0x80004005;
    vb_i32 v[4] = { 6, 0, 2900, 0 };            /* the shell of Windows XP and later */
    memcpy(p + 4, v, 12);
    return 0;
}
/* comctl32 6.10 of Windows 7 (the oracle): Krool's ComCtlsSupportLevel 2 - the Vista features of his controls (group
   subsets, LVN_GETEMPTYMARKUP ...) as there */
static vb_i64 cc_DllGetVersion(args *x)
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 20);
    if (!p) return 0x80004005;
    vb_i32 v[4] = { 6, 10, 7601, 0 };
    memcpy(p + 4, v, 12);
    return 0;
}
/* ---------------------------------------------------------------- the W string procedures of kernel32 / shlwapi
 * (Phase 20.17): the strings are UTF-16 (StrPtr, LPWSTR); the ones that give a pointer into their argument give that
 * number plus the offset, so it stays a number of VarPtr's map */
static vb_wchar *wp_arg(args *x, int i, vb_i32 bytes)
{
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_INT) return a->i ? (vb_wchar *)vb_ptr_resolve(a->i, bytes) : 0;
    if (a->kind == VBD_PTR) return (vb_wchar *)a->p;
    return 0;
}
static vb_i32 wp_len(const vb_wchar *w) { vb_i32 n = 0; if (w) while (w[n]) n++; return n; }
static vb_i64 wp_ret(args *x, int i, vb_i32 off)    /* the argument's pointer + off characters */
{
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_INT) return a->i + 2 * off;
    return 0;
}
static vb_wchar wp_low(vb_wchar c) { return c < 128 ? (vb_wchar)tolower(c) : c; }
static vb_i64 k_lstrcpyW(args *x)
{
    vb_wchar *d = wp_arg(x, 0, 2), *s = wp_arg(x, 1, 2);
    if (!d || !s) return 0;
    vb_i32 n = wp_len(s);
    memmove(d, s, (size_t)(n + 1) * 2);
    return wp_ret(x, 0, 0);
}
static vb_i64 k_lstrcpynW(args *x)
{
    vb_wchar *d = wp_arg(x, 0, 2), *s = wp_arg(x, 1, 2);
    vb_i32 m = (vb_i32)a_int(x, 2);
    if (!d || !s || m <= 0) return 0;
    vb_i32 n = 0;
    while (n < m - 1 && s[n]) { d[n] = s[n]; n++; }
    d[n] = 0;
    return wp_ret(x, 0, 0);
}
static vb_i64 k_lstrcatW(args *x)
{
    vb_wchar *d = wp_arg(x, 0, 2), *s = wp_arg(x, 1, 2);
    if (!d || !s) return 0;
    vb_i32 n = wp_len(d), m = wp_len(s);
    memmove(d + n, s, (size_t)(m + 1) * 2);
    return wp_ret(x, 0, 0);
}
static vb_i64 wcmp(const vb_wchar *a, const vb_wchar *b, int ci)
{
    static const vb_wchar wz[1] = { 0 };
    if (!a) a = wz;
    if (!b) b = wz;
    vb_i32 mk = vb_mark();
    vbs sa = { (vb_wchar *)a, wp_len(a), 0 }, sb = { (vb_wchar *)b, wp_len(b), 0 };
    int r = strcoll(ci ? vb_stoutf8(vb_lcase(sa)) : vb_stoutf8(sa), ci ? vb_stoutf8(vb_lcase(sb)) : vb_stoutf8(sb));
    vb_release(mk);
    return r < 0 ? -1 : r > 0;
}
static vb_i64 k_lstrcmpW(args *x) { return wcmp(wp_arg(x, 0, 2), wp_arg(x, 1, 2), 0); }
static vb_i64 k_lstrcmpiW(args *x) { return wcmp(wp_arg(x, 0, 2), wp_arg(x, 1, 2), 1); }
/* UrlEscapeW / UrlEscapeA(pszUrl, pszEscaped, pcchEscaped, dwFlags) of shlwapi (Phase 59: wqweto's cHttpRequest):
   the characters Windows escapes as %XX - the controls, 127-255, space < > " { } | \ ^ [ ] ` (% with
   URL_ESCAPE_PERCENT &H1000; only spaces with URL_ESCAPE_SPACES_ONLY &H4000000; / ? # too with URL_ESCAPE_SEGMENT_ONLY
   &H2000, else what follows ? or # as it is). *pcchEscaped: the buffer's characters; too few: E_POINTER and the size
   it needs (with the 0), else the length */
static vb_i64 sh_url_escape(args *x, int wide)
{
    vb_i32 *pc = a_long(x, 2);
    vb_u32 fl = (vb_u32)a_int(x, 3);
    if (!pc) return (vb_i32)0x80070057;
    const vb_wchar *wi = wide ? wp_arg(x, 0, 2) : 0;
    const char *ai = wide ? 0 : a_str(x, 0);
    if (wide ? !wi : !ai) return (vb_i32)0x80070057;
    vb_i32 n = 0;
    if (wide) while (wi[n]) n++; else n = (vb_i32)strlen(ai);
    vb_wchar *o = (vb_wchar *)malloc(sizeof(vb_wchar) * ((size_t)n * 3 + 1));
    if (!o) return (vb_i32)0x8007000E;
    vb_i32 k = 0, extra = 0;
    static const char hx[] = "0123456789ABCDEF";
    for (vb_i32 i = 0; i < n; i++) {
        unsigned c = wide ? wi[i] : (unsigned char)ai[i];
        int esc;
        if (!(fl & 0x2000) && (c == '?' || c == '#')) extra = 1;
        if (extra) esc = 0;
        else if (fl & 0x4000000) esc = c == ' ';
        else if (c == '%') esc = (fl & 0x1000) != 0;
        else if (c <= 31 || (c >= 127 && c <= 255)) esc = 1;
        else if (c > 255) esc = 0;
        else if (strchr(" <>\"{}|\\^[]`", (int)c)) esc = 1;
        else if (c == '/' || c == '?' || c == '#') esc = (fl & 0x2000) != 0;
        else esc = 0;
        if (esc) { o[k++] = '%'; o[k++] = (vb_wchar)hx[(c >> 4) & 15]; o[k++] = (vb_wchar)hx[c & 15]; }
        else o[k++] = (vb_wchar)c;
    }
    if (*pc < k + 1) { *pc = k + 1; free(o); return (vb_i32)0x80004003; }   /* E_POINTER */
    if (wide) {
        vb_wchar *d = (vb_wchar *)ptr_arg(a_int(x, 1), (k + 1) * 2);
        if (!d) { free(o); return (vb_i32)0x80070057; }
        memcpy(d, o, sizeof(vb_wchar) * (size_t)k); d[k] = 0;
    } else {
        char *d = a_str(x, 1);
        if (!d) { free(o); return (vb_i32)0x80070057; }
        for (vb_i32 i = 0; i < k; i++) d[i] = (char)o[i];
        d[k] = 0;
    }
    *pc = k;
    free(o);
    return 0;
}
static vb_i64 sh_UrlEscapeW(args *x) { return sh_url_escape(x, 1); }
static vb_i64 sh_UrlEscapeA(args *x) { return sh_url_escape(x, 0); }
/* StrCmpLogicalW: the digits as numbers ("file2" < "file10"), the rest without case */
static vb_i64 sh_StrCmpLogicalW(args *x)
{
    const vb_wchar *a = wp_arg(x, 0, 2), *b = wp_arg(x, 1, 2);
    if (!a || !b) return a ? 1 : b ? -1 : 0;
    while (*a && *b) {
        if (*a >= '0' && *a <= '9' && *b >= '0' && *b <= '9') {
            while (*a == '0') a++;
            while (*b == '0') b++;
            const vb_wchar *ea = a, *eb = b;
            while (*ea >= '0' && *ea <= '9') ea++;
            while (*eb >= '0' && *eb <= '9') eb++;
            if (ea - a != eb - b) return ea - a < eb - b ? -1 : 1;
            for (; a < ea; a++, b++) if (*a != *b) return *a < *b ? -1 : 1;
            continue;
        }
        vb_wchar ca = wp_low(*a), cb = wp_low(*b);
        if (ca != cb) { vb_wchar s1[2] = { ca, 0 }, s2[2] = { cb, 0 }; return wcmp(s1, s2, 1); }
        a++; b++;
    }
    return *a ? 1 : *b ? -1 : 0;
}
static vb_i32 wp_name(const vb_wchar *s)     /* the offset of the name after the last \ / : */
{
    vb_i32 n = wp_len(s), k = 0;
    for (vb_i32 i = 0; i < n; i++) if ((s[i] == '\\' || s[i] == '/' || s[i] == ':') && i + 1 < n) k = i + 1;
    return k;
}
static vb_i64 sh_PathFindFileNameW(args *x) { const vb_wchar *s = wp_arg(x, 0, 2); return s ? wp_ret(x, 0, wp_name(s)) : 0; }
static vb_i64 sh_PathFindExtensionW(args *x)
{
    const vb_wchar *s = wp_arg(x, 0, 2);
    if (!s) return 0;
    vb_i32 n = wp_len(s), k = n;
    for (vb_i32 i = n - 1; i >= 0 && s[i] != '\\' && s[i] != '/' && s[i] != ' '; i--) if (s[i] == '.') { k = i; break; }
    return wp_ret(x, 0, k);
}
static vb_i64 sh_PathGetArgsW(args *x)
{
    const vb_wchar *s = wp_arg(x, 0, 2);
    if (!s) return 0;
    vb_i32 i = 0, q = 0;
    for (; s[i]; i++) { if (s[i] == '"') q = !q; else if (s[i] == ' ' && !q) { i++; break; } }
    return wp_ret(x, 0, i);
}
static vb_i64 sh_PathIsUNCW(args *x) { const vb_wchar *s = wp_arg(x, 0, 2); return s && s[0] == '\\' && s[1] == '\\'; }
static vb_i64 sh_PathRemoveFileSpecW(args *x)
{
    vb_wchar *s = wp_arg(x, 0, 2);
    if (!s) return 0;
    vb_i32 n = wp_len(s), k = -1;
    for (vb_i32 i = 0; i < n; i++) if (s[i] == '\\' || s[i] == '/') k = i;
    if (k < 0) { if (n) { s[0] = 0; return 1; } return 0; }
    if (k == 2 && s[1] == ':') k = 3;           /* C:\ stays */
    if (k >= n) return 0;
    s[k] = 0;
    return 1;
}
static vb_i64 sh_PathAddBackslashW(args *x)
{
    vb_wchar *s = wp_arg(x, 0, 2);
    if (!s) return 0;
    vb_i32 n = wp_len(s);
    if (n && s[n - 1] != '\\') { s[n] = '\\'; s[n + 1] = 0; n++; }
    return wp_ret(x, 0, n);
}
static vb_i64 sh_PathStripPathW(args *x)
{
    vb_wchar *s = wp_arg(x, 0, 2);
    if (!s) return 0;
    vb_i32 k = wp_name(s), n = wp_len(s);
    memmove(s, s + k, (size_t)(n - k + 1) * 2);
    return 0;
}
static vb_i64 sh_PathCombineW(args *x)
{
    vb_wchar *d = wp_arg(x, 0, 520), *a = wp_arg(x, 1, 2), *b = wp_arg(x, 2, 2);
    if (!d) return 0;
    vb_wchar t[1040]; vb_i32 n = 0;
    if (b && (b[0] == '\\' || (b[0] && b[1] == ':'))) a = 0;
    if (a) { for (vb_i32 i = 0; a[i] && n < 1000; i++) t[n++] = a[i]; if (n && t[n - 1] != '\\' && b && b[0]) t[n++] = '\\'; }
    if (b) for (vb_i32 i = 0; b[i] && n < 1030; i++) t[n++] = b[i];
    if (n > 259) n = 259;
    memcpy(d, t, (size_t)n * 2); d[n] = 0;
    return wp_ret(x, 0, 0);
}
/* PathMatchSpecW(file, spec): * and ? without case; the spec may have several, separated by ; */
static int wmatch(const vb_wchar *f, const vb_wchar *p, const vb_wchar *pe)
{
    if (p == pe) return !*f;
    if (*p == '*') { for (;; f++) { if (wmatch(f, p + 1, pe)) return 1; if (!*f) return 0; } }
    if (!*f) return 0;
    if (*p != '?' && wp_low(*p) != wp_low(*f)) return 0;
    return wmatch(f + 1, p + 1, pe);
}
static vb_i64 sh_PathMatchSpecW(args *x)
{
    const vb_wchar *f = wp_arg(x, 0, 2), *p = wp_arg(x, 1, 2);
    if (!f || !p) return 0;
    const vb_wchar *nm = f + wp_name(f);
    while (*p) {
        while (*p == ' ' || *p == ';') p++;
        const vb_wchar *e = p;
        while (*e && *e != ';') e++;
        const vb_wchar *t = e;
        while (t > p && t[-1] == ' ') t--;
        if (t > p && (wmatch(nm, p, t) || wmatch(f, p, t))) return 1;
        p = e;
    }
    return 0;
}
static vb_i64 sh_PathIsNetworkPathW(args *x) { return sh_PathIsUNCW(x); }

/* ---------------------------------------------------------------- wsprintfA / wsprintfW (issue #11)
 * The formatting of user32's wsprintf: %[-][#][0][width][.precision][h|l|I64]type with the types c C d i u x X s S
 * (no floating point), "%%" and any other character after % as itself, 1024 characters at most with the 0 at the
 * end (as Windows 7 does them: VB-TESTS/DEV-I11, tests/lang t_vararg). The arguments come from the "..." of a variadic Declare (or from a Declare with a
 * fixed number of them), each with its own kind: a number, a String (its ANSI copy; for W its StrPtr) or an
 * address (StrPtr, VarPtr). wide: wsprintfW (c / s are WCHAR / LPWSTR, C / S CHAR / LPSTR). */
static vb_i64 wsp_int(args *x, int i) { return i < x->n ? (x->a[i].kind == VBD_DBL ? (vb_i64)x->a[i].d : x->a[i].i) : 0; }
static int wsp_put(vb_wchar *o, int n, vb_wchar c) { if (n < 1023) o[n] = c; return n + 1; }
static int wsp_ansi_w(const char *s, vb_wchar *w, int max)   /* an ANSI string as UTF-16 code units */
{
    if (!s) return -1;
    vbs t = vb_sfromansi(s, (vb_i32)strlen(s));
    int n = t.len < max ? t.len : max;
    for (int k = 0; k < n; k++) w[k] = t.p[k];
    return n;
}
static vb_i64 wsp_format(args *x, int first, int wide, vb_wchar *o)
{
    const vb_wchar *fw = 0; const char *fa = 0;
    if (wide) fw = wp_arg(x, 1, 2); else fa = a_str(x, 1);
    static vb_wchar fbuf[1100];
    if (!wide) { int n = wsp_ansi_w(fa, fbuf, 1024); if (n < 0) return -1; fbuf[n] = 0; fw = fbuf; }
    if (!fw) return -1;
    int n = 0, ai = first;
    vb_wchar tmp[1100];
    for (const vb_wchar *p = fw; *p; p++) {
        if (*p != '%') { n = wsp_put(o, n, *p); continue; }
        p++;
        int left = 0, alt = 0, zero = 0, width = 0, prec = -1, sz = 0;   /* sz: 'h', 'l', '6' (I64) */
        for (;; p++) {
            if (*p == '-') left = 1; else if (*p == '#') alt = 1; else if (*p == '0') zero = 1; else break;
        }
        while (*p >= '0' && *p <= '9') width = width * 10 + (*p++ - '0');
        if (*p == '.') { p++; prec = 0; while (*p >= '0' && *p <= '9') prec = prec * 10 + (*p++ - '0'); }
        if (*p == 'h' || *p == 'l' || *p == 'L') sz = *p++ == 'h' ? 'h' : 'l';
        else if (p[0] == 'I' && p[1] == '6' && p[2] == '4') { sz = '6'; p += 3; }
        else if (p[0] == 'I' && p[1] == '3' && p[2] == '2') p += 3;
        if (!*p) break;
        vb_wchar ty = *p;
        int len = 0, pre = 0; vb_wchar pfx[2];
        if (ty == 'c' || ty == 'C') {
            int wch = sz == 'l' ? 1 : sz == 'h' ? 0 : (ty == 'c') == !!wide;
            vb_i64 v = wsp_int(x, ai++);
            if (wch) tmp[0] = (vb_wchar)v;
            else { char c[2] = { (char)v, 0 }; if (wsp_ansi_w(c, tmp, 1) < 1) tmp[0] = 0; }
            len = 1;                            /* (a character 0 too: Windows 7 writes it, DEV-I11) */
        } else if (ty == 's' || ty == 'S') {
            int wch = sz == 'l' ? 1 : sz == 'h' ? 0 : (ty == 's') == !!wide;
            int i = ai++;
            int max = prec >= 0 && prec < 1024 ? prec : 1024;
            if (i >= x->n) len = -1;
            else if (wch) {
                const vb_wchar *w = x->a[i].kind == VBD_INT && !x->a[i].i ? 0 : wp_arg(x, i, 2);
                if (!w) len = -1;
                else while (len < max && w[len]) { tmp[len] = w[len]; len++; }
            } else {
                const char *a = x->a[i].kind == VBD_INT && !x->a[i].i ? 0 : a_str(x, i);
                len = a ? wsp_ansi_w(a, tmp, max) : -1;
            }
            if (len < 0) len = 0;               /* (a null pointer: nothing - Windows 7, DEV-I11; Wine: "(null)") */
        } else if (ty == 'd' || ty == 'i' || ty == 'u' || ty == 'x' || ty == 'X') {
            vb_i64 v = wsp_int(x, ai++);
            unsigned long long u;
            int neg = 0;
            if (sz == '6') u = (unsigned long long)v;
            else if (ty == 'd' || ty == 'i') { vb_i32 s32 = (vb_i32)v; if (sz == 'h') s32 = (vb_i16)s32; neg = s32 < 0; u = neg ? (unsigned long long)(-(long long)s32) : (unsigned long long)s32; }
            else { vb_u32 u32 = (vb_u32)v; if (sz == 'h') u32 = (vb_u16)u32; u = u32; }
            if (sz == '6' && (ty == 'd' || ty == 'i') && v < 0) { neg = 1; u = (unsigned long long)(-(v + 1)) + 1; }
            char d[32]; int nd = 0;
            int base = (ty == 'x' || ty == 'X') ? 16 : 10;
            const char *dig = ty == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            do { d[nd++] = dig[u % (unsigned)base]; u /= (unsigned)base; } while (u);
            if (prec == 0 && nd == 1 && d[0] == '0') nd = 0;
            while (nd < prec && nd < 30) d[nd++] = '0';
            if (neg) pfx[pre++] = '-';
            else if (alt && base == 16 && !(nd == 1 && d[0] == '0') && nd) { pfx[pre++] = '0'; pfx[pre++] = ty; }
            if (zero && !left && prec < 0) while (pre + nd < width && nd < 30) d[nd++] = '0';
            for (int k = 0; k < nd; k++) tmp[k] = (vb_wchar)d[nd - 1 - k];
            len = nd;
        } else {                                /* "%%", or another character: itself */
            n = wsp_put(o, n, ty);
            continue;
        }
        int pad = width - len - pre;
        if (!left) while (pad-- > 0) n = wsp_put(o, n, ' ');
        for (int k = 0; k < pre; k++) n = wsp_put(o, n, pfx[k]);
        for (int k = 0; k < len; k++) n = wsp_put(o, n, tmp[k]);
        if (left) while (pad-- > 0) n = wsp_put(o, n, ' ');
    }
    if (n > 1023) n = 1023;
    o[n] = 0;
    return n;
}
static vb_i64 u_wsprintfA(args *x)
{
    vb_wchar o[1024];
    vb_i64 n = wsp_format(x, 2, 0, o);
    if (n < 0) return 0;
    vbs t = { o, (vb_i32)n, 0 };
    int na; char *a = vb_stoansi(t, &na);
    char *d = (char *)a_ptr(x, 0, na + 1);
    if (!d) return 0;
    if (x->a[0].kind == VBD_STR && x->a[0].s && na > x->a[0].s->len) na = x->a[0].s->len;   /* (its ANSI copy) */
    memcpy(d, a, (size_t)na);
    d[na] = 0;
    return na;
}
static vb_i64 u_wsprintfW(args *x)
{
    vb_wchar o[1024];
    vb_i64 n = wsp_format(x, 2, 1, o);
    if (n < 0) return 0;
    vb_wchar *d = wp_arg(x, 0, (vb_i32)(n + 1) * 2);
    if (!d) return 0;
    memcpy(d, o, (size_t)(n + 1) * 2);
    return n;
}

#include "wininet.inc"

#include "crypt.inc"                            /* (advapi32 CryptoAPI, crypt32: Phase 37) */
#include "cert.inc"
#include "tlsthunk.inc"                         /* (wqweto's mdTlsThunks: Phase 37) */
#include "cng.inc"                              /* (bcrypt, libsodium: Phase 37) */
#include "sspi.inc"                             /* (ncrypt, SChannel: Phase 37) */

static const struct { const char *lib, *name; apifn fn; } apis2[] = {
    /* (Phase 59, wqweto's VbVncServer: the input desktop of Windows - none here, as without the right to it; its
       random challenge: RtlGenRandom; the priority of the GPU) */
    { "user32", "OpenInputDesktop", ret0 }, { "user32", "SetThreadDesktop", ret1 }, { "user32", "CloseDesktop", ret1 },
    { "advapi32", "SystemFunction036", k_RtlGenRandom }, { "gdi32", "D3DKMTSetProcessSchedulingPriorityClass", ret0 },
    { "ntdll", "RtlCompareMemory", k_RtlCompareMemory },
    { "user32", "SetRect", u_SetRect }, { "user32", "SetRectEmpty", u_SetRectEmpty }, { "user32", "CopyRect", u_CopyRect },
    { "user32", "InflateRect", u_InflateRect }, { "user32", "OffsetRect", u_OffsetRect },
    { "user32", "IntersectRect", u_IntersectRect }, { "user32", "UnionRect", u_UnionRect },
    { "user32", "PtInRect", u_PtInRect }, { "user32", "EqualRect", u_EqualRect }, { "user32", "IsRectEmpty", u_IsRectEmpty },
    { "user32", "MessageBoxA", u_MessageBoxA }, { "user32", "MessageBox", u_MessageBoxA },
    { "user32", "CharUpperA", u_CharUpperA }, { "user32", "CharLowerA", u_CharLowerA },
    { "user32", "wsprintfA", u_wsprintfA }, { "user32", "wsprintf", u_wsprintfA }, { "user32", "wsprintfW", u_wsprintfW },
    { "user32", "ExitWindowsEx", ret0 }, { "user32", "SwapMouseButton", ret0 }, { "user32", "ClipCursor", ret1 },
    { "user32", "RegisterHotKey", ret1 }, { "user32", "UnregisterHotKey", ret1 }, { "user32", "WinHelpA", ret0 },
    { "user32", "SetWindowsHookExA", k_handle }, { "user32", "SetWindowsHookEx", k_handle }, { "user32", "SetWindowsHookExW", k_handle },
    { "user32", "UnhookWindowsHookEx", ret1 }, { "user32", "CallNextHookEx", ret0 },
    { "comctl32", "InitCommonControls", ret1 }, { "comctl32", "InitCommonControlsEx", ret1 },
    { "kernel32", "GetShortPathNameA", k_GetShortPathNameA }, { "kernel32", "GetLongPathNameA", k_GetShortPathNameA },
    { "kernel32", "GetFullPathNameA", k_GetFullPathNameA },
    { "kernel32", "GetVolumeInformationA", k_GetVolumeInformationA }, { "kernel32", "GetVolumeInformation", k_GetVolumeInformationA },
    { "kernel32", "GetLogicalDriveStringsA", k_GetLogicalDriveStringsA }, { "kernel32", "GetLogicalDriveStringsW", k_GetLogicalDriveStringsW },
    { "kernel32", "CreateActCtxA", k_CreateActCtx }, { "kernel32", "CreateActCtxW", k_CreateActCtx },
    { "kernel32", "CreateActCtx", k_CreateActCtx }, { "kernel32", "ActivateActCtx", k_ActivateActCtx },
    { "kernel32", "DeactivateActCtx", ret1 }, { "kernel32", "ReleaseActCtx", ret1 }, { "kernel32", "GetLogicalDrives", k_GetLogicalDrives },
    { "kernel32", "GetDriveTypeA", k_GetDriveTypeA }, { "kernel32", "GetDriveType", k_GetDriveTypeA },
    { "kernel32", "GetDiskFreeSpaceA", k_GetDiskFreeSpaceA }, { "kernel32", "GetDiskFreeSpaceExA", k_GetDiskFreeSpaceExA },
    { "kernel32", "GetModuleHandleA", k_GetModuleHandleA }, { "kernel32", "GetModuleFileNameA", k_GetModuleFileNameA },
    { "kernel32", "GetCurrentProcess", k_GetCurrentProcess }, { "kernel32", "GetCurrentThread", k_GetCurrentThread },
    { "kernel32", "GetCurrentThreadId", k_GetCurrentThreadId },
    { "kernel32", "LoadLibraryA", k_LoadLibraryA }, { "kernel32", "LoadLibrary", k_LoadLibraryA },
    { "kernel32", "FreeLibrary", ret1 }, { "kernel32", "GetProcAddress", k_GetProcAddress },
    { "kernel32", "FindResourceW", k_FindResourceW }, { "kernel32", "FindResourceA", k_FindResource },
    { "kernel32", "FindResourceExA", k_FindResourceExA }, { "kernel32", "FindResourceEx", k_FindResourceExA },
    { "kernel32", "FindResourceExW", k_FindResourceExW },
    { "kernel32", "FindResource", k_FindResource }, { "kernel32", "LoadResource", k_LoadResource },
    { "kernel32", "LockResource", k_LockResource }, { "kernel32", "SizeofResource", k_SizeofResource },
    { "kernel32", "FreeResource", ret0 },
    { "ole32", "CoCreateInstance", o_CoCreateInstance }, { "ole32", "CreateStreamOnHGlobal", o_CreateStreamOnHGlobal },
    { "shell32", "SHGetMalloc", sh_SHGetMalloc }, { "ole32", "CoGetMalloc", o_CoGetMalloc },
    { "shlwapi", "#12", sh_SHCreateMemStream }, { "shlwapi", "SHCreateMemStream", sh_SHCreateMemStream },
    WIC_APIS
    { "oleaut32", "RegisterActiveObject", o_RegisterActiveObject }, { "oleaut32", "RevokeActiveObject", o_RevokeActiveObject },
    { "oleaut32", "GetActiveObject", o_GetActiveObject },
    { "ntdll", "RtlInitUnicodeString", nt_RtlInitUnicodeString }, { "ntdll", "RtlFreeUnicodeString", ret0 },
    { "ntdll", "NtCreateFile", nt_NtCreateFile }, { "ntdll", "NtOpenFile", nt_NtCreateFile },
    { "ntdll", "NtQueryDirectoryFile", nt_NtQueryDirectoryFile }, { "ntdll", "NtClose", nt_NtClose },
    { "kernel32", "GetVersion", k_GetVersion }, { "kernel32", "GetCommandLineA", k_GetCommandLineA }, { "kernel32", "GetCommandLineW", k_GetCommandLineW },
    { "kernel32", "lstrcpynA", k_lstrcpynA }, { "kernel32", "lstrcpyn", k_lstrcpynA },
    { "kernel32", "GetCurrentDirectoryA", k_GetCurrentDirectoryA }, { "kernel32", "SetCurrentDirectoryA", k_SetCurrentDirectoryA },
    { "kernel32", "ExpandEnvironmentStringsA", k_ExpandEnvironmentStringsA },
    { "kernel32", "GetSystemTime", k_GetSystemTime }, { "kernel32", "GetLocalTime", k_GetLocalTime },
    { "kernel32", "SystemTimeToFileTime", k_SystemTimeToFileTime }, { "kernel32", "FileTimeToSystemTime", k_FileTimeToSystemTime },
    { "kernel32", "FileTimeToLocalFileTime", k_FileTimeToLocalFileTime }, { "kernel32", "LocalFileTimeToFileTime", k_LocalFileTimeToFileTime },
    { "kernel32", "CompareFileTime", k_CompareFileTime }, { "kernel32", "GetSystemTimeAsFileTime", k_GetSystemTimeAsFileTime },
    { "kernel32", "GetTimeZoneInformation", k_GetTimeZoneInformation },
    { "kernel32", "GetUserDefaultLCID", k_GetUserDefaultLCID }, { "kernel32", "GetSystemDefaultLCID", k_GetUserDefaultLCID },
    { "kernel32", "GetThreadLocale", k_GetUserDefaultLCID }, { "kernel32", "GetUserDefaultLangID", k_GetUserDefaultLangID },
    { "kernel32", "GetSystemDefaultLangID", k_GetUserDefaultLangID },
    { "kernel32", "GetLocaleInfoA", k_GetLocaleInfoA }, { "kernel32", "GetLocaleInfo", k_GetLocaleInfoA },
    { "kernel32", "CreateDirectoryA", k_CreateDirectoryA }, { "kernel32", "RemoveDirectoryA", k_RemoveDirectoryA },
    { "kernel32", "DeleteFileA", k_DeleteFileA }, { "kernel32", "MoveFileA", k_MoveFileA }, { "kernel32", "CopyFileA", k_CopyFileA },
    { "kernel32", "GetFileAttributesA", k_GetFileAttributesA }, { "kernel32", "SetFileAttributesA", k_SetFileAttributesA },
    { "kernel32", "GetTempFileNameA", k_GetTempFileNameA },
    { "kernel32", "CreateFileA", k_CreateFileA }, { "kernel32", "CreateFile", k_CreateFileA },
    { "kernel32", "OpenFile", k_OpenFile },
    { "kernel32", "ReadFile", k_ReadFile }, { "kernel32", "WriteFile", k_WriteFile },
    { "kernel32", "ReadConsoleA", k_ReadFile }, { "kernel32", "WriteConsoleA", k_WriteFile },   /* (the same arguments) */
    { "kernel32", "WriteConsoleW", k_WriteConsoleW }, { "kernel32", "MultiByteToWideChar", k_MultiByteToWideChar },
    { "kernel32", "WideCharToMultiByte", k_WideCharToMultiByte },
    { "user32", "CharToOemBuffA", u_CharToOemBuffA }, { "user32", "OemToCharBuffA", u_CharToOemBuffA },
    { "user32", "CharToOemA", u_CharToOemA }, { "user32", "OemToCharA", u_CharToOemA },
    CRYPT_APIS CERT_APIS CNG_APIS SSPI_APIS
    { "kernel32", "FindFirstFileA", k_FindFirstFileA }, { "kernel32", "FindNextFileA", k_FindNextFileA },
    { "kernel32", "FindFirstFileW", k_FindFirstFileW }, { "kernel32", "FindNextFileW", k_FindNextFileW },
    { "kernel32", "FindFirstFile", k_FindFirstFileA }, { "kernel32", "FindNextFile", k_FindNextFileA },
    { "kernel32", "FindClose", k_FindClose }, { "kernel32", "CreateToolhelp32Snapshot", k_CreateToolhelp32Snapshot },
    { "kernel32", "Process32First", k_Process32First }, { "kernel32", "Process32Next", k_Process32Next },
    { "kernel32", "GetPriorityClass", k_GetPriorityClass },
    { "kernel32", "IsBadCodePtr", k_IsBadCodePtr }, { "kernel32", "LoadLibraryExA", k_LoadLibraryA },
    { "winmm", "timeGetDevCaps", w_timeGetDevCaps },
    { "kernel32", "CloseHandle", k_CloseHandle }, { "kernel32", "GetFileSize", k_GetFileSize },
    { "kernel32", "SetFilePointer", k_SetFilePointer }, { "kernel32", "SetEndOfFile", k_SetEndOfFile },
    { "kernel32", "FlushFileBuffers", k_FlushFileBuffers },
    { "kernel32", "GlobalAlloc", k_GlobalAlloc }, { "kernel32", "GlobalLock", k_GlobalLock },
    { "kernel32", "GlobalUnlock", ret1 }, { "kernel32", "GlobalFree", k_GlobalFree }, { "kernel32", "GlobalSize", k_GlobalSize },
    { "kernel32", "LocalAlloc", k_GlobalAlloc }, { "kernel32", "LocalFree", k_GlobalFree },
    /* (vbAccelerator's controls, MR on Discord: the Local ones are the Global ones; GlobalCompact: the largest free) */
    { "kernel32", "LocalLock", k_GlobalLock }, { "kernel32", "LocalUnlock", ret1 }, { "kernel32", "LocalSize", k_GlobalSize },
    { "kernel32", "LocalReAlloc", k_GlobalReAlloc }, { "kernel32", "GlobalReAlloc", k_GlobalReAlloc },
    { "kernel32", "GlobalCompact", k_GlobalCompact },
    { "kernel32", "WinExec", k_WinExec }, { "kernel32", "ExitProcess", k_ExitProcess },
    { "kernel32", "SetErrorMode", ret0 }, { "kernel32", "OutputDebugStringA", k_OutputDebugStringA },
    { "kernel32", "IsDebuggerPresent", ret0 }, { "kernel32", "FormatMessageA", ret0 }, { "kernel32", "FormatMessageW", ret0 },
    { "kernel32", "CreateMutexA", k_handle }, { "kernel32", "OpenMutexA", ret0 }, { "kernel32", "ReleaseMutex", ret1 },
    { "kernel32", "CreateEventA", k_handle }, { "kernel32", "SetEvent", ret1 }, { "kernel32", "ResetEvent", ret1 },
    { "kernel32", "WaitForSingleObject", k_WaitForSingleObject }, { "kernel32", "OpenProcess", k_OpenProcess },
    { "ole32", "CoWaitForMultipleHandles", k_CoWaitForMultipleHandles },
    { "kernel32", "TerminateProcess", k_TerminateProcess }, { "kernel32", "GetExitCodeProcess", k_GetExitCodeProcess },
    { "kernel32", "CreateProcessA", k_CreateProcessA }, { "kernel32", "CreateProcess", k_CreateProcessA },
    { "kernel32", "SetConsoleTextAttribute", ret1 }, { "kernel32", "WaitForInputIdle", ret0 },
    { "kernel32", "SetPriorityClass", ret1 }, { "kernel32", "SetThreadPriority", ret1 },
    { "kernel32", "AllocConsole", ret1 }, { "kernel32", "FreeConsole", ret1 },
    { "advapi32", "RegOpenKeyA", a_RegOpenKeyA }, { "advapi32", "RegOpenKey", a_RegOpenKeyA },
    { "advapi32", "RegOpenKeyExA", a_RegOpenKeyExA }, { "advapi32", "RegOpenKeyEx", a_RegOpenKeyExA },
    { "advapi32", "RegConnectRegistryA", a_RegConnectRegistryA }, { "advapi32", "RegConnectRegistry", a_RegConnectRegistryA },
    { "advapi32", "RegCreateKeyA", a_RegCreateKeyA }, { "advapi32", "RegCreateKey", a_RegCreateKeyA },
    { "advapi32", "RegCreateKeyExA", a_RegCreateKeyExA }, { "advapi32", "RegCreateKeyEx", a_RegCreateKeyExA },
    { "advapi32", "RegCloseKey", a_RegCloseKey }, { "advapi32", "RegFlushKey", ret0 },
    { "advapi32", "RegSetValueExA", a_RegSetValueExA }, { "advapi32", "RegSetValueEx", a_RegSetValueExA },
    { "advapi32", "RegSetValueExString", a_RegSetValueExA }, { "advapi32", "RegSetValueExLong", a_RegSetValueExA },
    { "advapi32", "RegSetValueA", a_RegSetValueA },
    { "advapi32", "RegQueryValueExA", a_RegQueryValueExA }, { "advapi32", "RegQueryValueExW", a_RegQueryValueExW }, { "advapi32", "RegQueryValueEx", a_RegQueryValueExA },
    { "advapi32", "RegQueryValueA", a_RegQueryValueA },
    { "advapi32", "RegDeleteValueA", a_RegDeleteValueA }, { "advapi32", "RegDeleteKeyA", a_RegDeleteKeyA },
    { "advapi32", "RegEnumKeyA", a_RegEnumKeyA }, { "advapi32", "RegEnumKeyExA", a_RegEnumKeyA },
    { "advapi32", "RegEnumValueA", a_RegEnumValueA }, { "advapi32", "RegQueryInfoKeyA", a_RegQueryInfoKeyA },
    { "shell32", "ShellExecuteA", s_ShellExecuteA }, { "shell32", "ShellExecute", s_ShellExecuteA },
    { "shell32", "SHGetSpecialFolderLocation", s_SHGetSpecialFolderLocation },
    { "shell32", "SHGetFolderLocation", s_SHGetFolderLocation }, { "shell32", "ILCombine", s_ILCombine }, { "shell32", "ILFindLastID", s_ILFindLastID }, { "shell32", "ILIsEqual", s_ILIsEqual },
    { "shell32", "ILClone", s_ILClone }, { "shell32", "ILCloneFull", s_ILClone }, { "shell32", "ILGetSize", s_ILGetSize },
    { "shell32", "SHGetPathFromIDListA", s_SHGetPathFromIDListA }, { "shell32", "SHParseDisplayName", s_SHParseDisplayName }, { "shell32", "SHGetNameFromIDList", s_SHGetNameFromIDList }, { "shell32", "ILFree", ret0 }, { "shell32", "SHGetPathFromIDList", s_SHGetPathFromIDListA },
    { "shell32", "SHGetSpecialFolderPathA", s_SHGetSpecialFolderPathA }, { "shell32", "SHGetFolderPathA", s_SHGetFolderPathA },
    { "shfolder", "SHGetFolderPathA", s_SHGetFolderPathA },
    { "shell32", "SHFileOperationA", s_SHFileOperationA }, { "shell32", "SHFileOperation", s_SHFileOperationA },
    { "shell32", "ShellAboutA", s_ShellAboutA }, { "shell32", "SHAddToRecentDocs", ret0 },
    { "shell32", "SHAppBarMessage", ret0 }, { "shell32", "ExtractIconA", ret0 }, { "shell32", "DragAcceptFiles", ret0 },
    { "shell32", "SHEmptyRecycleBinA", ret0 }, { "shell32", "SHChangeNotify", ret0 },
    { "ole32", "CoTaskMemFree", o_CoTaskMemFree }, { "ole32", "CoTaskMemAlloc", o_CoTaskMemAlloc },
    { "ole32", "CoTaskMemRealloc", ret0 }, { "oleaut32", "VariantCopy", o_VariantCopy }, { "oleaut32", "VariantClear", o_VariantClear },
    { "oleaut32", "VariantInit", o_VariantClear }, { "oleaut32", "VariantCopyInd", o_VariantCopy },   /* (no VT_BYREF here) */
    { "user32", "LoadStringW", k_LoadStringW }, { "user32", "LoadStringA", k_LoadStringA }, { "user32", "LoadString", k_LoadStringA },
    { "ole32", "CoCreateGuid", o_CoCreateGuid },
    { "ole32", "CoInitialize", ret0 }, { "ole32", "CoUninitialize", ret0 },
    { "winmm", "timeBeginPeriod", ret0 }, { "winmm", "timeEndPeriod", ret0 }, { "winmm", "midiOutGetNumDevs", ret0 },
    { "winmm", "waveOutSetVolume", ret0 }, { "winmm", "waveOutGetVolume", w_waveOutGetVolume },
    { "winmm", "mixerGetNumDevs", w_mixerGetNumDevs }, { "winmm", "mixerOpen", w_mixerOpen }, { "winmm", "mixerClose", w_mixerClose },
    { "winmm", "mixerGetID", w_mixerGetID }, { "winmm", "mixerMessage", w_mixerMessage },
    { "winmm", "mixerGetDevCapsA", w_mixerGetDevCapsA }, { "winmm", "mixerGetLineInfoA", w_mixerGetLineInfoA },
    { "winmm", "mixerGetLineControlsA", w_mixerGetLineControlsA },
    { "winmm", "mixerGetControlDetailsA", w_mixerGetControlDetailsA }, { "winmm", "mixerSetControlDetails", w_mixerSetControlDetails },
    { "winmm", "waveInGetNumDevs", ret0 }, { "winmm", "waveInOpen", w_waveInOpen },
    { "wininet", "InternetGetConnectedState", i_InternetGetConnectedState }, { "wininet", "InternetAttemptConnect", ret0 },
    { "wininet", "InternetOpenA", wi_InternetOpenA }, { "wininet", "InternetOpenUrlA", wi_InternetOpenUrlA },
    { "wininet", "InternetReadFile", wi_InternetReadFile }, { "wininet", "InternetCloseHandle", wi_InternetCloseHandle },
    { "wininet", "InternetConnectA", wi_InternetConnectA }, { "wininet", "HttpOpenRequestA", wi_HttpOpenRequestA },
    { "wininet", "HttpAddRequestHeadersA", wi_HttpAddRequestHeadersA }, { "wininet", "HttpSendRequestA", wi_HttpSendRequestA },
    { "wininet", "HttpQueryInfoA", wi_HttpQueryInfoA }, { "wininet", "FtpGetFileA", wi_FtpGetFileA },
    { "wininet", "FtpPutFileA", wi_FtpPutFileA }, { "wininet", "FtpSetCurrentDirectoryA", wi_FtpSetCurrentDirectoryA },
    { "wininet", "FtpGetCurrentDirectoryA", wi_FtpGetCurrentDirectoryA }, { "wininet", "FtpCreateDirectoryA", wi_FtpCreateDirectoryA },
    { "wininet", "FtpRemoveDirectoryA", wi_FtpRemoveDirectoryA }, { "wininet", "FtpDeleteFileA", wi_FtpDeleteFileA },
    { "wininet", "FtpRenameFileA", wi_FtpRenameFileA }, { "wininet", "InternetGetLastResponseInfoA", wi_InternetGetLastResponseInfoA },
    { "wininet", "InternetGetConnectedStateExA", wi_InternetGetConnectedStateExA },
    { "wininet", "InternetGetConnectedStateEx", wi_InternetGetConnectedStateExA },
    { "wininet", "InternetCheckConnectionA", ret1 }, { "wininet", "InternetSetOptionA", ret1 },
    { "wininet", "InternetAutodial", ret1 }, { "wininet", "InternetAutodialHangup", ret1 },
    { "wininet", "InternetDial", ret0 }, { "wininet", "InternetHangUp", ret0 },
    { "version", "GetFileVersionInfoSizeA", ret0 }, { "version", "GetFileVersionInfoA", ret0 },
    { "kernel32", "SleepEx", k_SleepEx }, { "kernel32", "GetStdHandle", k_GetStdHandle },
    { "kernel32", "GlobalAddAtomA", k_GlobalAddAtomA }, { "kernel32", "GlobalDeleteAtom", ret0 },
    { "kernel32", "GetModuleHandleW", k_GetModuleHandleW }, { "kernel32", "IsProcessorFeaturePresent", k_IsProcessorFeaturePresent },
    { "kernel32", "GetSystemPowerStatus", k_GetSystemPowerStatus }, { "kernel32", "IsSystemResumeAutomatic", ret0 },
    { "kernel32", "GetComputerNameExA", k_GetComputerNameExA }, { "kernel32", "RegisterServiceProcess", ret1 },
    { "kernel32", "SetSystemTime", ret0 }, { "kernel32", "SetLocalTime", ret0 }, { "kernel32", "Beep", ret1 },
    { "kernel32", "FlushInstructionCache", ret1 },
    { "kernel32", "SetConsoleTitleA", ret1 }, { "kernel32", "SetProcessWorkingSetSize", ret1 },
    { "shlwapi", "PathFileExistsA", sh_PathFileExistsA }, { "shlwapi", "PathFileExists", sh_PathFileExistsA },
    { "shlwapi", "PathIsDirectoryA", sh_PathIsDirectoryA }, { "shlwapi", "DllGetVersion", sh_DllGetVersion },
    { "kernel32", "lstrcpyW", k_lstrcpyW }, { "kernel32", "lstrcpynW", k_lstrcpynW }, { "kernel32", "lstrcatW", k_lstrcatW },
    { "kernel32", "lstrcmpW", k_lstrcmpW }, { "kernel32", "lstrcmpiW", k_lstrcmpiW },
    { "shlwapi", "StrCmpLogicalW", sh_StrCmpLogicalW }, { "shlwapi", "PathFindFileNameW", sh_PathFindFileNameW },
    { "shlwapi", "UrlEscapeW", sh_UrlEscapeW }, { "shlwapi", "UrlEscapeA", sh_UrlEscapeA },
    { "shlwapi", "SHCreateStreamOnFileW", sh_SHCreateStreamOnFileW }, { "shlwapi", "SHCreateStreamOnFileA", sh_SHCreateStreamOnFileA },
    { "shlwapi", "SHCreateStreamOnFile", sh_SHCreateStreamOnFileA }, { "shlwapi", "SHCreateStreamOnFileEx", sh_SHCreateStreamOnFileEx },
    { "shlwapi", "PathFindExtensionW", sh_PathFindExtensionW }, { "shlwapi", "PathGetArgsW", sh_PathGetArgsW },
    { "shlwapi", "PathIsUNCW", sh_PathIsUNCW }, { "shlwapi", "PathIsNetworkPathW", sh_PathIsNetworkPathW },
    { "shlwapi", "PathRemoveFileSpecW", sh_PathRemoveFileSpecW }, { "shlwapi", "PathAddBackslashW", sh_PathAddBackslashW },
    { "shlwapi", "PathStripPathW", sh_PathStripPathW }, { "shlwapi", "PathCombineW", sh_PathCombineW },
    { "shlwapi", "PathMatchSpecW", sh_PathMatchSpecW },
    { "shlwapi", "SHAutoComplete", ret0 }, { "comctl32", "DllGetVersion", cc_DllGetVersion },
    { "shell32", "DllGetVersion", sh_DllGetVersion }, { "shell32", "IsUserAnAdmin", ret0 },
    { "winmm", "midiOutOpen", ret0 }, { "winmm", "midiOutClose", ret0 }, { "winmm", "midiOutShortMsg", ret0 },
    { "winmm", "midiOutReset", ret0 }, { "winmm", "midiOutSetVolume", ret0 },
    { "advapi32", "CloseEventLog", ret1 }, { "advapi32", "OpenEventLogA", k_handle }, { "advapi32", "ReportEventA", ret1 },
    { "advapi32", "LookupPrivilegeValueA", ret0 }, { "advapi32", "OpenProcessToken", ret0 },
    { "advapi32", "AdjustTokenPrivileges", ret0 },
    { 0, 0, 0 }
};
#endif
