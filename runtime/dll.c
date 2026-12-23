#define _GNU_SOURCE
/* dll.c - Declare: calls of DLL procedures.
 *
 * VB6 programs call the Windows API through Declare. On Linux there is no kernel32, so
 * the runtime provides the procedures that programs use most (same names, same results);
 * a Declare of any other library loads it as a shared object (dlopen) and calls the
 * procedure with integer / pointer arguments.
 *
 * VarPtr, StrPtr and ObjPtr return 32-bit numbers that stand for real addresses (a map),
 * so that they fit in a Long as in VB6; the procedures here accept them wherever the
 * Windows procedure takes an address (CopyMemory dest, ByVal StrPtr(s), ...).
 *
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include <unistd.h>
#include <time.h>
#include <ctype.h>
#include <stdint.h>
#include <errno.h>
#include <sys/stat.h>
#include "vbos.h"
#ifndef _WIN32
#include <dlfcn.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <dirent.h>
#include <strings.h>
#include <signal.h>
#include <fcntl.h>
#endif

/* ---------------------------------------------------------------- address map
 * One entry per (address, kind): kind 0 a variable, 1 a String variable (its vbs: VarPtr(s)), 2 the characters of a
 * String (StrPtr). The fake numbers grow, so a number is found by a binary search, and an address by a hash
 * (robot 2026-11-10: TriQuickSort of 170,000 Strings with CopyMemory ByVal VarPtr(...): the old linear search) */
/* u: the VarPtr of a Type whose memory is not its VB6 layout (vb_varptr_udt): a DLL gets a copy in that layout;
   n, esz: the VarPtr of an element of an array of such Types (vb_varptr_elem_udt) - the n elements of esz bytes here
   are n of the VB6 layout's size at the fake number */
typedef struct { char *real; vb_i32 size; vb_i32 kind; vb_i64 fake; const vb_udt *u; vb_i32 n, esz; } amap;
static amap *maps; static int nmaps, capmaps;
static int *mhash; static int hcap;             /* index + 1 of the newest entry of an address, 0 = empty */
static int hfill;                               /* (the slots of mhash in use: an entry reused for other memory leaves
                                                   its old slot - Phase 59b: the table filled up and map_hget never
                                                   ended, wqweto's mdTlsThunks on Linux) */
#define FAKE_BASE 0x00100000
#define FAKE_TOP 0x7FF00000
static vb_i64 next_fake = FAKE_BASE;

static unsigned map_hkey(const void *p, int kind)
{
    uint64_t v = (uint64_t)(uintptr_t)p;
    v ^= v >> 29; v *= 0x9E3779B97F4A7C15ull;
    return (unsigned)(v >> 32) ^ (unsigned)kind * 0x85EBCA6Bu;
}
static void map_hput(int i)
{
    unsigned h = map_hkey(maps[i].real, maps[i].kind) & (unsigned)(hcap - 1);
    while (mhash[h]) {
        amap *m = &maps[mhash[h] - 1];
        if (m->real == maps[i].real && m->kind == maps[i].kind) break;
        h = (h + 1) & (unsigned)(hcap - 1);
    }
    if (!mhash[h]) hfill++;
    mhash[h] = i + 1;
}
static int map_hget(const void *p, int kind)
{
    if (!hcap) return -1;
    unsigned h = map_hkey(p, kind) & (unsigned)(hcap - 1);
    while (mhash[h]) {
        amap *m = &maps[mhash[h] - 1];
        if (m->real == (const char *)p && m->kind == kind) return mhash[h] - 1;
        h = (h + 1) & (unsigned)(hcap - 1);
    }
    return -1;
}
static void map_rehash(int cap)
{
    free(mhash);
    mhash = (int *)calloc((size_t)cap, sizeof(int));
    hcap = mhash ? cap : 0;
    hfill = 0;
    for (int i = 0; i < nmaps && hcap; i++) map_hput(i);
}
/* room in mhash for one more slot: built again (twice as big when the entries need it) when it is half full */
static void map_hroom(void)
{
    if (hcap && (hfill + 2) * 2 <= hcap) return;
    map_rehash(!hcap ? 1024 : (nmaps + 2) * 4 <= hcap ? hcap : hcap * 2);
}

#if defined(_WIN32) && defined(_WIN64)
static void fake_room(vb_i64 size);
#endif
/* (Phase 59b, 64-bit) the entries of an array's memory that was freed (array.c: vb_map_forget): their numbers go to
   memory mapped later (map_addr_k), so that a program that makes and frees buffers all the time (VbVncServer: a tile
   buffer of 256 KB for each tile, VarPtr(.Data(0)) of it) does not use up the numbers - they reached FAKE_TOP within
   two minutes, the map started again and the numbers of a DIB section the program still had pointed nowhere: a crash */
static int deadidx[4096], ndead;
static int ndead32;                             /* (32-bit: the entries vb_map_forget emptied, for map_compact32) */
static unsigned map_ver;                        /* (32-bit: the ranges changed - map_find32's index again) */
/* (Phase 59b, 32-bit) the map without the entries of freed memory: map_find looks through all entries for an address
   in one (the numbers are the real addresses there, in no order) - VbVncServer's buffers, made and freed for each
   frame, left tens of thousands of them and each Declare call took longer */
static void map_compact32(void)
{
    int w = 0;
    for (int i = 0; i < nmaps; i++) if (maps[i].real) maps[w++] = maps[i];
    nmaps = w; ndead32 = 0; map_ver++;
    map_rehash(hcap ? hcap : 1024);
}
static vb_i32 map_addr_k(const void *p, vb_i32 size, int kind)
{
    if (!p) return 0;
    if (sizeof(void *) == 4 && ndead32 > 1024 && ndead32 * 2 > nmaps) map_compact32();
    int j = map_hget(p, kind);
    if (j >= 0 && maps[j].size >= size) return (vb_i32)maps[j].fake;
    map_ver++;
    int grow = j;                               /* mapped before, smaller: a new entry takes its place */
    if (j >= 0 && sizeof(void *) != 4 && !maps[j].u) {
        /* (Phase 59b) the same memory grown (realloc in place: VbVncServer's send buffer, ArrPtr of it after each
           ReDim Preserve): its entry grows where the numbers after it leave room (half as much again was kept for a
           big one, below) - a new range for each size took the numbers to FAKE_TOP */
        vb_i64 need = ((size + 16 + 15) / 16) * 16;
        vb_i64 room = (j + 1 < nmaps ? maps[j + 1].fake : next_fake) - maps[j].fake;
        if (room >= need) { maps[j].size = size; return (vb_i32)maps[j].fake; }
    }
    if (sizeof(void *) != 4 && next_fake + size + 32 > FAKE_TOP) {   /* wrap (very long programs): a new map */
        nmaps = 0; next_fake = FAKE_BASE; grow = -1;
        if (hcap) memset(mhash, 0, sizeof(int) * (size_t)hcap);
        hfill = 0;
    }
    if (nmaps == capmaps) {
        int nc = capmaps ? capmaps * 2 : 64;
        amap *n = (amap *)realloc(maps, sizeof(amap) * nc);
        if (!n) { vb_raise(7); return 0; }
        maps = n; capmaps = nc;
    }
    if (sizeof(void *) != 4 && ndead) {        /* (Phase 59b) the numbers of memory freed since (vb_map_forget) */
        vb_i64 need = ((size + 16 + 15) / 16) * 16;
        for (int k = ndead - 1; k >= 0; k--) {
            int j = deadidx[k];
            if (j >= nmaps || maps[j].real) { deadidx[k] = deadidx[--ndead]; continue; }
            vb_i64 room = (j + 1 < nmaps ? maps[j + 1].fake : next_fake) - maps[j].fake;
            if (room < need) continue;
            deadidx[k] = deadidx[--ndead];
            amap *r = &maps[j];
            r->real = (char *)p; r->size = size; r->kind = kind; r->u = 0; r->n = r->esz = 0;
            map_hroom(); map_hput(j);
            return (vb_i32)r->fake;
        }
    }
    amap *m = &maps[nmaps];
    m->real = (char *)p; m->size = size; m->kind = kind; m->u = 0; m->n = m->esz = 0;
    if (sizeof(void *) == 4) {                  /* 32-bit: the real address fits in a Long, as in VB6 */
        m->fake = (vb_i64)(uintptr_t)p;
    } else {
#if defined(_WIN32) && defined(_WIN64)
        fake_room(((size + 16 + 15) / 16) * 16);   /* (out of the way of Windows' memory) */
#endif
        vb_i64 take = ((size + 16 + 15) / 16) * 16;
        if (grow >= 0 && size >= 65536 && size < 0x10000000) {   /* (grown: room to grow again in place) */
            take = (((vb_i64)size + size / 2 + 16 + 15) / 16) * 16;
#if defined(_WIN32) && defined(_WIN64)
            fake_room(take);
#endif
        }
        m->fake = next_fake;
        next_fake += take;
    }
    nmaps++;
    if (grow >= 0 && hcap && (nmaps + 1) * 2 <= hcap) {
        for (unsigned h = map_hkey(p, kind) & (unsigned)(hcap - 1); mhash[h]; h = (h + 1) & (unsigned)(hcap - 1))
            if (mhash[h] == grow + 1) { mhash[h] = nmaps; return (vb_i32)m->fake; }
    }
    map_hroom(); map_hput(nmaps - 1);
    return (vb_i32)m->fake;
}
static vb_i32 map_addr(const void *p, vb_i32 size) { return map_addr_k(p, size, 0); }
/* (kind 5: the ObjPtr of an object of the program - its own kind, so that memory a freed object leaves to calloc
   - CoTaskMemAlloc of SimplyVBUnit's lightweight enumerators - is not taken for that object again) */

/* (Phase 59b, 32-bit) the entries in the order of their addresses, with the highest end so far: an address in one
   by a binary search, not by a look through thousands of entries for each argument of each call of a DLL (VbVncServer:
   RtlCompareMemory for each line of each block of the screen, 57000 calls a frame - 56% of its time) */
static int *ms_idx; static vb_i64 *ms_pmax; static int ms_cap, ms_cnt, ms_nmaps = -1; static unsigned ms_ver;
static int ms_cmp(const void *a, const void *b)
{
    int i = *(const int *)a, j = *(const int *)b;
    return maps[i].fake < maps[j].fake ? -1 : maps[i].fake > maps[j].fake ? 1 : i - j;
}
static int map_index32(void)                    /* 0: no memory for it (map_find looks through them all) */
{
    if (ms_nmaps == nmaps && ms_ver == map_ver) return 1;
    if (ms_cap < nmaps) {
        int nc = nmaps * 2;
        int *ni = (int *)realloc(ms_idx, sizeof(int) * (size_t)nc);
        if (!ni) return 0;
        ms_idx = ni;
        vb_i64 *np = (vb_i64 *)realloc(ms_pmax, sizeof(vb_i64) * (size_t)nc);
        if (!np) return 0;
        ms_pmax = np; ms_cap = nc;
    }
    ms_cnt = 0;
    for (int i = 0; i < nmaps; i++) if (maps[i].real) ms_idx[ms_cnt++] = i;
    qsort(ms_idx, (size_t)ms_cnt, sizeof(int), ms_cmp);
    vb_i64 mx = 0;
    for (int i = 0; i < ms_cnt; i++) {
        vb_i64 e = maps[ms_idx[i]].fake + maps[ms_idx[i]].size;
        if (e > mx) mx = e;
        ms_pmax[i] = mx;
    }
    ms_nmaps = nmaps; ms_ver = map_ver;
    return 1;
}
/* (Phase 59b, 32-bit) the address of another variable of the program (VarPtr of an object variable, a Variant, a
   Long ...: an entry of its own that starts there): not a place in a Type before it whose VB6 layout is longer than
   its memory here - wqweto's PrintersCombo: VarPtr(pDataObject) lay in the range of the SHFILEINFO before it, the
   object IShellFolder::GetUIObjectOf wrote went into a copy of that Type and was lost */
static int var_own_at(vb_i64 addr)
{
    if (sizeof(void *) != 4 || !addr) return 0;
    for (int k = 1; k <= 6; k++) if (map_hget((void *)(uintptr_t)addr, k) >= 0) return 1;
    int j = map_hget((void *)(uintptr_t)addr, 0);
    return j >= 0 && !maps[j].u;
}
/* the entry whose range holds [addr, addr + size) */
static amap *map_find(vb_i64 addr, vb_i32 size)
{
    if (sizeof(void *) == 4) {                  /* 32-bit: fake = real, not in order */
        for (int k = 0; k < 3; k++) { int j = map_hget((void *)(uintptr_t)addr, k); if (j >= 0 && maps[j].size >= size) return &maps[j]; }
        if (nmaps > 32 && map_index32()) {     /* (the newest entry that holds it, as the look below) */
            int lo = 0, hi = ms_cnt - 1, at = -1, best = -1;
            while (lo <= hi) {
                int mid = (lo + hi) / 2;
                if (maps[ms_idx[mid]].fake <= addr) { at = mid; lo = mid + 1; } else hi = mid - 1;
            }
            for (int i = at; i >= 0 && ms_pmax[i] >= addr + size; i--) {
                const amap *m = &maps[ms_idx[i]];
                if (addr + size <= m->fake + m->size && ms_idx[i] > best) best = ms_idx[i];
            }
            return best >= 0 ? &maps[best] : 0;
        }
        for (int i = nmaps - 1; i >= 0; i--)
            if (maps[i].real && addr >= maps[i].fake && addr + size <= maps[i].fake + maps[i].size) return &maps[i];
        return 0;
    }
    int lo = 0, hi = nmaps - 1, at = -1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (maps[mid].fake <= addr) { at = mid; lo = mid + 1; } else hi = mid - 1;
    }
    if (at >= 0 && addr + size <= maps[at].fake + maps[at].size) return &maps[at];
    return 0;
}

vb_i32 vb_varptr(const void *p, vb_i32 size) { return map_addr(p, size); }
/* AddressOf a Declare of an object file (issue #13): its symbol - the data of a block or a procedure, whose size the
   program does not know (16 MB of it are in the map, for an address inside it) */
vb_i32 vb_extaddr(const void *p) { return map_addr(p, 0x01000000); }
/* VarPtr(a(0)): the element and those after it (GradientFill hDC, VarPtr(Vert(0)), 5, ...) */
/* (Phase 59b, 64-bit) the numbers of an array whose memory moved (ReDim Preserve: wqweto's VbVncServer grows its send
   buffer of megabytes frame after frame, and takes VarPtr(.Data(.Pos)) for each send): the same range of numbers again
   while the new memory fits in what was kept for it (half as much again as its first size), its entry pointing at the
   new memory - before, each move took a new range, the numbers reached 0x4004667F (FIONREAD) within a minute, so that
   ioctlsocket's command was taken for an address (WSAEOPNOTSUPP: VbVncServer closed the connection), and later the
   whole map started again (FAKE_TOP) */
static struct { const vbarr *a; vb_i64 fake; vb_i32 room; int idx; } relem[64];
static int nrelem;
static vb_i32 elem_base(const vbarr *a, vb_i32 len)
{
    if (sizeof(void *) == 4) return map_addr(a->data, len);
    int j = map_hget(a->data, 0);
    if (j >= 0 && maps[j].size >= len) return (vb_i32)maps[j].fake;
    int k;
    for (k = 0; k < 64 && k < nrelem; k++) if (relem[k].a == a) break;
    if (k < 64 && k < nrelem && relem[k].idx < nmaps && maps[relem[k].idx].fake == relem[k].fake &&
        maps[relem[k].idx].kind == 0 && !maps[relem[k].idx].u && len <= relem[k].room) {
        amap *m = &maps[relem[k].idx];
        m->real = a->data; m->size = len;
        map_rehash(hcap ? hcap : 1024);
        return (vb_i32)m->fake;
    }
    if (len < 65536) return map_addr(a->data, len);   /* (small arrays: as before) */
    vb_i32 room = len > 0x20000000 ? len : len + len / 2;
    vb_i32 base = map_addr(a->data, room);
    j = base ? map_hget(a->data, 0) : -1;
    if (j < 0) return base;
    maps[j].size = len;                         /* (the rest of the range kept, not mapped) */
    if (k < 64 && k < nrelem && relem[k].a == a) {   /* (its old range, if its memory is gone: for others) */
        int o = relem[k].idx;
        if (o < nmaps && o != j && maps[o].fake == relem[k].fake && !maps[o].real && ndead < 4096) deadidx[ndead++] = o;
    }
    if (k == 64 || k == nrelem) k = nrelem++ % 64;
    relem[k].a = a; relem[k].fake = maps[j].fake; relem[k].room = room; relem[k].idx = j;
    return base;
}
void vb_map_forget(const void *p)
{
    if (!p || !hcap) return;
    int j = map_hget(p, 0);
    if (j < 0 || maps[j].u) return;
    maps[j].real = 0; maps[j].size = 0;         /* (its number points nowhere now) */
    if (sizeof(void *) == 4) { ndead32++; map_ver++; return; }   /* (32-bit: the number is the address; map_compact32) */
    for (int k = 0; k < nrelem && k < 64; k++)
        if (relem[k].idx == j && relem[k].fake == maps[j].fake) return;   /* (kept for that array: elem_base) */
    if (ndead < 4096) deadidx[ndead++] = j;
}
vb_i32 vb_varptr_elem(const void *p, vb_i32 size, const vbarr *a)
{
    if (p && a && a->data && a->n > 0) {       /* the whole array: VarPtr(a(1)) - VarPtr(a(0)) = 4, as in VB6 */
        const char *e = a->data + (vb_i64)a->n * a->esz;
        if ((const char *)p >= a->data && (const char *)p < e && e - a->data < 0x40000000) {
            vb_i32 base = elem_base(a, (vb_i32)(e - a->data));
            return base ? base + (vb_i32)((const char *)p - a->data) : 0;
        }
    }
    return map_addr(p, size);
}
/* (Phase 59b) VarPtr(v(i)) of an array of Variants: as vb_varptr_elem; on 32-bit Windows the array is noted, so that a
   procedure of Windows given that number inside a record (DISPPARAMS.rgvarg of IDispatch::Invoke: wqweto's cWebView2)
   gets VARIANTs of 16 bytes there (vb_ptr_layout_rw) - the Variants of the runtime have 24 */
#if defined(_WIN32) && !defined(_WIN64)
static struct { const vbarr *a; const char *data; vb_i32 n; } varrs[32];
static int nvarrs;
#endif
#if defined(_WIN32) && !defined(_WIN64)
static int varr_has(vb_u32 w)
{
    for (int k = 0; k < nvarrs && k < 32; k++)
        if (w >= (vb_u32)(uintptr_t)varrs[k].data && w < (vb_u32)(uintptr_t)varrs[k].data + (vb_u32)varrs[k].n * sizeof(vbvar) &&
            varrs[k].a->data == varrs[k].data)
            return 1;
    return 0;
}
#endif
vb_i32 vb_varptr_velem(const void *p, const vbarr *a)
{
#if defined(_WIN32) && !defined(_WIN64)
    if (a && a->data && a->n > 0 && a->esz == (vb_i32)sizeof(vbvar)) {
        int k;
        for (k = 0; k < 32 && k < nvarrs; k++) if (varrs[k].a == a || varrs[k].data == a->data) break;
        if (k == 32 || k == nvarrs) k = nvarrs++ % 32;
        varrs[k].a = a; varrs[k].data = a->data; varrs[k].n = a->n;
    }
#endif
    return vb_varptr_elem(p, (vb_i32)sizeof(vbvar), a);
}
vb_i32 vb_varptr_str(const vbs *p) { return map_addr_k(p, (vb_i32)sizeof(vbs), 1); }
void vb_tmp_pin(const void *p);                  /* (core.c: a temporary string whose StrPtr was taken) */
vb_i32 vb_strptr(vbs s) { if (!s.p) return 0; vb_tmp_pin(s.p); return map_addr_k(s.p, (s.len + 1) * 2, 2); }

#ifndef _WIN32
/* KUSER_SHARED_DATA, the page every Windows process has at &H7FFE0000 (programs read the version there:
   fafalone's ucSimplePlayer, CopyMemory dwMajor, ByVal &H7FFE026C, 4): Windows 7 as GetVersionEx says (6.1), the
   tick count and the times of now */
static void *kuser(vb_i64 addr, vb_i32 size)
{
    static unsigned char k[4096];
    if (addr < 0x7FFE0000 || addr + size > 0x7FFE0000 + (vb_i64)sizeof k || size < 0) return 0;
    struct timespec mt, rt; clock_gettime(CLOCK_MONOTONIC, &mt); clock_gettime(CLOCK_REALTIME, &rt);
    uint64_t it = (uint64_t)mt.tv_sec * 10000000ull + (uint64_t)mt.tv_nsec / 100;          /* 100 ns since the boot */
    uint64_t st = (uint64_t)rt.tv_sec * 10000000ull + (uint64_t)rt.tv_nsec / 100 + 116444736000000000ull;   /* FILETIME */
    uint64_t tq = it / 156250;                  /* ticks of 15.625 ms: TickCountMultiplier &H0FA00000 (x >> 24) */
    #define KPUT(o, v, n) do { uint64_t _v = (v); memcpy(k + (o), &_v, (n)); } while (0)
    KPUT(0x000, tq, 4);                         /* TickCountLowDeprecated */
    KPUT(0x004, 0x0FA00000u, 4);                /* TickCountMultiplier */
    KPUT(0x008, it, 4); KPUT(0x00C, it >> 32, 4); KPUT(0x010, it >> 32, 4);   /* InterruptTime */
    KPUT(0x014, st, 4); KPUT(0x018, st >> 32, 4); KPUT(0x01C, st >> 32, 4);   /* SystemTime */
    if (!k[0x30]) {                             /* NtSystemRoot */
        static const char root[] = "C:\\Windows";
        for (int i = 0; root[i]; i++) k[0x30 + 2 * i] = (unsigned char)root[i];
        KPUT(0x02C, 0x0409, 2); KPUT(0x02E, 0x0409, 2);   /* ImageNumberLow / High (i386) */
        KPUT(0x264, 1, 4); KPUT(0x268, 1, 1);    /* NtProductType: WinNt, ProductTypeIsValid */
        KPUT(0x26C, 6, 4); KPUT(0x270, 1, 4);    /* NtMajorVersion, NtMinorVersion */
        long n = sysconf(_SC_NPROCESSORS_ONLN); KPUT(0x3C0, n > 0 ? n : 1, 4);   /* ActiveProcessorCount */
        long pg = sysconf(_SC_PHYS_PAGES); KPUT(0x2E8, pg > 0 ? pg : 0, 4);       /* NumberOfPhysicalPages */
    }
    KPUT(0x320, tq, 4); KPUT(0x324, tq >> 32, 4); KPUT(0x328, tq >> 32, 4);
    #undef KPUT
    return k + (addr - 0x7FFE0000);
}
#endif
#ifndef _WIN32
/* memory of a shared object of Linux made for LinBASIC below 2 GB (its export lb_lowmem: libyoga.so of wqweto's VbYoga
   keeps its nodes there): its real addresses are the program's numbers too, as a DLL's pointers in VB6 */
static struct { vb_i64 base, size; } lowr[8];
static int nlowr;
static void *low_native(vb_i64 addr, vb_i32 size)
{
    for (int i = 0; i < nlowr; i++)
        if (addr >= lowr[i].base && addr + size <= lowr[i].base + lowr[i].size) return (void *)(intptr_t)addr;
    return 0;
}
static void low_register(void *h)
{
    void (*lm)(void **, size_t *) = (void (*)(void **, size_t *))dlsym(h, "lb_lowmem");
    if (!lm || nlowr == 8) return;
    void *b = 0; size_t n = 0;
    lm(&b, &n);
    if (!b || !n || (uintptr_t)b + n > 0x80000000u) return;
    for (int i = 0; i < nlowr; i++) if (lowr[i].base == (vb_i64)(intptr_t)b) return;
    lowr[nlowr].base = (vb_i64)(intptr_t)b; lowr[nlowr].size = (vb_i64)n; nlowr++;
}
#endif
void *vb_ptr_try(vb_i64 addr, vb_i32 size)   /* vb_ptr_resolve without the error: 0 for no address of the runtime */
{
    amap *m = addr ? map_find(addr, size) : 0;
#ifndef _WIN32
    if (!m && addr) { void *k = kuser(addr, size); return k ? k : low_native(addr, size); }
#endif
    return m ? m->real + (addr - m->fake) : 0;
}
void *vb_ptr_try_data(vb_i64 addr, vb_i32 size)   /* vb_ptr_try for the memory of an array: not the descriptor slot
                                                   of an array variable (kind 3) */
{
    amap *m = addr ? map_find(addr, size) : 0;
    if (m && m->kind == 3) return 0;
    return vb_ptr_try(addr, size);
}
void *vb_ptr_resolve(vb_i64 addr, vb_i32 size)
{
    amap *m = map_find(addr, size);
    if (m) return m->real + (addr - m->fake);
#ifndef _WIN32
    void *k = kuser(addr, size);
    if (k) return k;
    if ((k = low_native(addr, size))) return k;
#endif
    vb_raise(5);
    return 0;
}

vb_i32 (*vb_objptr_hook)(vbobj o);             /* the forms runtime: an object whose ObjPtr is a handle (IImageList) */
static vb_i32 lw_objptr(vbobj o);
/* the number of the map that stands for an object (kind 5), without the ObjPtr of COM or of a handle (an out argument
   of a procedure of the runtime the program's object variable gets: OleCreatePictureIndirect, ImageList_*) */
vb_i32 vb_objmap(vbobj o) { o = vb_oid(o); return o ? map_addr_k(o, (vb_i32)sizeof(vbobjh), 5) : 0; }
vb_i32 vb_objptr(vbobj o, const char *iid)
{
    o = vb_oid(o);
    if (!o) return 0;
    if (vb_objptr_hook) { vb_i32 h = vb_objptr_hook(o); if (h) return h; }
    { vb_i32 lw = lw_objptr(o); if (lw) return lw; }   /* (a lightweight object: its memory) */
#ifdef _WIN32
    if (vb_is_com(o)) { extern vb_i32 vb_objptr_com(vbobj o, const char *iid); return vb_objptr_com(o, iid); }
    /* ObjPtr(x), x As Lib.IFace that the class Implements: that interface for COM, as VB6 (com.c vb_objptr_own) */
    if (iid && *iid && vb_comvt_find(o, iid)) {
        extern vb_i32 vb_objptr_own(vbobj o, const char *iid);
        vb_i32 r = vb_objptr_own(o, iid);
        if (r) return r;
    }
#endif
    (void)iid;
    { extern vb_i32 vb_mstx_objptr(vbobj o); vb_i32 x = vb_mstx_objptr(o); if (x) return x; }   /* (a thunk's object of
                                                                                     the runtime: its image, Phase 59) */
    return map_addr_k(o, (vb_i32)sizeof(vbobjh), 5);
}
/* an object ByVal to a Declare (ByVal x As IUnknown / As Object / As SomeClass): the ObjPtr number of an object of
   the program, as before; an object of COM on Windows: its interface pointer (VBD_OBJ: vb_com_unk_of), as VB6 */
/* a Variant to the "..." of a variadic procedure (issue #11): what it holds, as the compiler passes that type (a
   String through *tmp, which the caller frees; wide: its Unicode, for a procedure whose name ends in W) */
vb_dllarg vb_dllarg_var(vbvar v, vbs *tmp, vb_i32 wide)
{
    vb_dllarg a = { VBD_INT, 0, 0, 0, 0 };
    switch (v.vt) {
    case VT_I2: a.i = v.u.i; break;
    case VT_I4: case VT_ERROR: a.i = v.u.l; break;
    case VT_UI1: a.i = v.u.b; break;
    case VT_BOOL: a.i = v.u.i ? -1 : 0; break;
    case VT_R4: a.kind = VBD_DBL; a.d = v.u.f; break;
    case VT_R8: case VT_DATE: a.kind = VBD_DBL; a.d = v.u.d; break;
    case VT_CY: case VT_I8: a.kind = VBD_CUR; a.i = v.u.ll; break;
    case VT_BSTR:
        vb_sset(tmp, v.u.s);
        if (wide) a.i = vb_strptr(*tmp);
        else { a.kind = VBD_STR; a.s = tmp; }
        break;
    case VT_EMPTY: break;
    default: vb_raise(13);
    }
    return a;
}

vb_dllarg vb_dllarg_obj(vbobj o, const char *iid)
{
    vb_dllarg a; memset(&a, 0, sizeof a);
    o = vb_oid(o);
#ifdef _WIN32
    if (o && vb_is_com(o)) { a.kind = VBD_OBJ; a.p = (void *)o; a.s = (vbs *)iid; return a; }
    /* an object of the program that Implements the interface of the parameter (RegisterDragDrop(hWnd, Me) of
       fafalone's ucShellTree, ByVal DropTarget As IDropTarget): its interface of COM (com.c), as VB6 passes it - the
       ObjPtr number was a crash in ole32 */
    if (o && iid && *iid && vb_comvt_find(o, iid)) { a.kind = VBD_OBJ; a.p = (void *)o; a.s = (vbs *)iid; return a; }
    /* ByVal pUnk As IUnknown: the IUnknown of the object (its CCW), as VB6's ObjPtr is one (RegisterActiveObject(Me,
       ...) of wqweto's RotServer: oleaut32 called the ObjPtr number - a crash) */
    if (o && iid && !strcmp(iid, "{00000000-0000-0000-C000-000000000046}")) {
        a.kind = VBD_OBJ; a.p = (void *)o; a.s = (vbs *)iid; return a;
    }
#endif
    (void)iid;
    a.kind = VBD_INT; a.i = o ? (vb_i64)map_addr_k(o, (vb_i32)sizeof(vbobjh), 5) : 0;
    return a;
}

/* ---------------------------------------------------------------- arguments */
typedef struct { vb_dllarg *a; int n; char **ansi; } args;

static vb_i64 a_int(args *x, int i)
{
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    return a->kind == VBD_DBL ? (vb_i64)a->d : a->i;
}

/* a number as an address: one of the runtime (VarPtr, StrPtr ...), or on Windows a real one of committed memory
   (GlobalAlloc / VirtualAlloc / HeapAlloc of the program: CallInterface of fafalone's ucShellTree writes its thunk with
   PutMem2 into a GlobalAlloc - error 5 before); else error 5 */
#ifdef _WIN32
typedef struct { void *base, *abase; unsigned long aprot; size_t size; unsigned long state, prot, type; } lb_mbi;
__declspec(dllimport) size_t __stdcall VirtualQuery(const void *, lb_mbi *, size_t);
static int real_mem(vb_i64 addr, vb_i32 size)
{
    lb_mbi m;
    if (addr < 0x10000) return 0;
    if (!VirtualQuery((const void *)(intptr_t)addr, &m, sizeof m)) return 0;
    if (m.state != 0x1000 || (m.prot & 0x101) || !m.prot) return 0;   /* MEM_COMMIT; not PAGE_NOACCESS / PAGE_GUARD */
    return (char *)(intptr_t)addr + (size > 0 ? size : 1) <= (char *)m.base + m.size;
}
#if defined(_WIN64)
/* (Phase 59b) 64-bit Windows: the numbers of the map are kept apart from memory of Windows below 2 GB - their range is
   reserved (MEM_RESERVE, nothing committed) as they grow, and memory Windows had already given there is stepped over.
   Before, the numbers reached memory VirtualAlloc gave the program later (wqweto's thunks at 0x07A10000 in
   VbVncServer, which grows its buffers by megabytes): CopyMemory into it and CallWindowProc of it took the number for one
   of the map's - crashes */
__declspec(dllimport) void *__stdcall VirtualAlloc(void *, size_t, unsigned long, unsigned long);
static vb_i64 fake_resv;                        /* [FAKE_BASE, fake_resv): reserved for the map, or stepped over */
static void fake_room(vb_i64 size)
{
    if (!fake_resv) fake_resv = FAKE_BASE;
    for (int guard = 0; guard < 100000; guard++) {
        vb_i64 e = next_fake + size;
        if (e > FAKE_TOP || fake_resv >= e) return;
        vb_i64 p = next_fake > fake_resv ? next_fake : fake_resv;
        lb_mbi mb;
        if (!VirtualQuery((const void *)(intptr_t)p, &mb, sizeof mb)) return;
        vb_i64 rend = (vb_i64)(intptr_t)mb.base + (vb_i64)mb.size;
        if (mb.state == 0x10000) {              /* MEM_FREE: reserved for the map, 64 MB at a time */
            vb_i64 want = e - p < 0x4000000 ? 0x4000000 : ((e - p + 0xFFFF) & ~(vb_i64)0xFFFF);
            vb_i64 len = rend - p < want ? rend - p : want;
            if (len > 0 && VirtualAlloc((void *)(intptr_t)p, (size_t)len, 0x2000, 0x01)) { fake_resv = p + len; continue; }
            rend = p + 0x10000;                 /* (not reservable: stepped over) */
        }
        /* memory of Windows (or not reservable): the map's numbers go on after it */
        rend = (rend + 0xFFFF) & ~(vb_i64)0xFFFF;
        fake_resv = rend;
        if (next_fake < rend) next_fake = rend;
    }
}
#endif
/* an interface pointer of COM: memory whose first word is a vtable of three procedures of code (QueryInterface, AddRef,
   Release) - not an object of this runtime, whose first word is its class (its name: data) */
/* an ObjPtr of ours (an interface of an object of the program) that no one holds, written into an object variable:
   that object, without a reference, as VB6's variable is the pointer (com.c vb_com_ccw_dormant); 0 otherwise */
static vbobj own_raw(vb_i64 p)
{
    extern void *vb_com_ccw_dormant(void *u);
    return p ? (vbobj)vb_com_ccw_dormant((void *)(intptr_t)p) : 0;
}
static int com_ptr_like(vb_i64 p)
{
    extern int lbw_native_proc(long long h);
    if (!real_mem(p, (vb_i32)sizeof(void *))) return 0;
    void **vt = *(void ***)(intptr_t)p;
    if (!real_mem((vb_i64)(intptr_t)vt, 3 * (vb_i32)sizeof(void *))) return 0;
    return lbw_native_proc((long long)(intptr_t)vt[0]) && lbw_native_proc((long long)(intptr_t)vt[1]) &&
           lbw_native_proc((long long)(intptr_t)vt[2]);
}
/* 32-bit Windows: the object variables whose VarPtr the program took. A DLL of Windows that writes an interface pointer
   there (an out parameter through VarPtr - DispCallFunc of IShellFolder::BindToObject(..., VarPtr(g_pPrintersFolder))
   in wqweto's PrintersCombo) makes the variable that object of COM, as VB6, whose variable is that pointer (Phase 49) */
static vbobj **oslots; static int noslots;
void vb_dll_stats(int *slots, int *nm) { *slots = noslots; *nm = nmaps; }   /* (VBRT_PROF: winui.c) */
#define OSLOTS_MAX 4096
static void oslot_add(const vbobj *p)
{
    if (sizeof(void *) != 4 || !p) return;
    for (int i = 0; i < noslots; i++) if (oslots[i] == p) return;
    if (!oslots) { oslots = (vbobj **)calloc(OSLOTS_MAX, sizeof *oslots); if (!oslots) return; }
    if (noslots == OSLOTS_MAX) { memmove(oslots, oslots + 1, sizeof *oslots * (OSLOTS_MAX - 1)); noslots--; }   /* (the oldest go) */
    oslots[noslots++] = (vbobj *)p;
}
/* (Phase 59b) real_mem of many addresses at once (the slots: thousands of them, VirtualQuery twice for each in each
   call of a DLL - VbVncServer's frames took twice as long): the regions VirtualQuery gave, for those after them */
typedef struct { uintptr_t lo, hi; unsigned gen, pass; char ok; } rm_cell;
static rm_cell rm_cells[1024];                  /* (by 64 KB granule of the address; gen: of these 50 ms) */
static unsigned rm_gen = 1, rm_tick, rm_pass;
__declspec(dllimport) unsigned long __stdcall GetTickCount(void);
static void rm_next(void)                       /* (what VirtualQuery said is kept for 50 ms: the slots are the program's
                                                   variables - its stack, heap and statics, whose memory stays) */
{
    unsigned t = (unsigned)GetTickCount();
    if (t - rm_tick >= 50) { rm_tick = t; rm_gen++; }
    rm_pass++;
}
static int real_mem_c(vb_i64 addr, vb_i32 size)
{
    uintptr_t a = (uintptr_t)addr, e = a + (uintptr_t)(size > 0 ? size : 1);
    rm_cell *c = &rm_cells[(a >> 16) & 1023];
    /* (memory that is there: for 50 ms; memory that is not: for this pass only - the stack grows into it: a slot of an
       object variable there became real and the object a DLL wrote into it was missed, PrintersCombo's IDataObject) */
    if (a >= c->lo && a < c->hi && (c->ok ? c->gen == rm_gen : c->pass == rm_pass)) return c->ok && e <= c->hi;
    lb_mbi m;
    if (addr < 0x10000 || !VirtualQuery((const void *)(intptr_t)addr, &m, sizeof m)) return 0;
    int ok = !(m.state != 0x1000 || (m.prot & 0x101) || !m.prot);
    c->lo = (uintptr_t)m.base; c->hi = c->lo + (uintptr_t)m.size; c->ok = (char)ok; c->gen = rm_gen; c->pass = rm_pass;
    return ok && e <= c->hi;
}
static vbobj *oslot_snap(void)                  /* what they hold before a call of a DLL */
{
    if (!noslots) return 0;
    rm_next();
    int w = 0;                                  /* (slots whose memory is gone: dropped - a variable of the stack there
                                                   comes again with the VarPtr the program takes of it) */
    for (int i = 0; i < noslots; i++) if (real_mem_c((vb_i64)(intptr_t)oslots[i], 4)) oslots[w++] = oslots[i];
    noslots = w;
    if (!noslots) return 0;
    vbobj *v = (vbobj *)malloc(sizeof *v * (size_t)noslots);
    if (!v) return 0;
    for (int i = 0; i < noslots; i++) v[i] = *oslots[i];
    return v;
}
static void oslot_check(vbobj *v, int n)        /* after it: what the DLL wrote there */
{
    rm_next();
    for (int i = 0; i < n && i < noslots; i++) {
        if (!real_mem_c((vb_i64)(intptr_t)oslots[i], 4)) continue;
        vbobj now = *oslots[i];
        if (!now || now == v[i] || !com_ptr_like((vb_i64)(intptr_t)now)) continue;
        vbobj mine = own_raw((vb_i64)(intptr_t)now);
        if (mine) { *oslots[i] = mine; continue; }
        vbobj w = vb_com_from_unk((void *)now);   /* (takes the reference the DLL gave; the old object stays, as VB6) */
        if (getenv("VBRT_TRACE")) { fprintf(stderr, "dll: wrote %p into an object variable: an object of COM\n", (void *)now); fflush(stderr); }
        *oslots[i] = w ? (vb_oaddref(w), w) : 0;
    }
    free(v);
}
#endif
#if !defined(_WIN32) || defined(_WIN64)
static void *vt6_cell(vb_i64 addr);              /* (the vtable of VB6 at ObjPtr, Linux: Phase 20.19.3; 64-bit Windows,
                                                    classes: Phase 59) */
#endif
static void *ptr_arg(vb_i64 addr, vb_i32 size)
{
#if !defined(_WIN32) || defined(_WIN64)
    if (size <= 4) { void *c = vt6_cell(addr); if (c) return c; }
#endif
    void *p = vb_ptr_try(addr, size);
    if (p) return p;
#ifdef _WIN32
    if (real_mem(addr, size)) return (void *)(intptr_t)addr;
#endif
    return vb_ptr_resolve(addr, size);         /* (error 5) */
}

/* an address argument: a ByRef variable, a ByVal String (its ANSI copy) or a VarPtr number */
static void *a_ptr(args *x, int i, vb_i32 size)
{
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    switch (a->kind) {
    case VBD_PTR: return a->p;
    case VBD_STR: return x->ansi[i];
    case VBD_INT: return a->i ? ptr_arg(a->i, size) : 0;
    }
    return 0;
}

static char *a_str(args *x, int i)
{
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_STR) return x->ansi[i];
    if (a->kind == VBD_INT && a->i) return (char *)ptr_arg(a->i, 1);
    if (a->kind == VBD_PTR) return (char *)a->p;
    return 0;
}

/* ---------------------------------------------------------------- Err.LastDllError */
vb_i32 vb_lastdllerr;                           /* GetLastError right after the last Declare call */
static vb_i32 emu_lasterr;                      /* the last error of the procedures of this runtime */
#ifdef _WIN32
__declspec(dllimport) unsigned long __stdcall GetLastError(void);
__declspec(dllimport) void __stdcall SetLastError(unsigned long);
#endif
static vb_i64 seterr(vb_i32 e, vb_i64 r) { emu_lasterr = e; return r; }
/* the error a procedure of the runtime (forms: winapi_gui.inc ...) leaves for Err.LastDllError / GetLastError */
void vb_setlasterr(vb_i32 e)
{
#ifdef _WIN32
    SetLastError((unsigned long)e);
#else
    emu_lasterr = e;
#endif
}
/* errno -> the Windows error code (path: to tell ERROR_FILE_NOT_FOUND from ERROR_PATH_NOT_FOUND) */
static __attribute__((unused)) vb_i32 w32err(int e, const char *path)
{
    switch (e) {
    case ENOENT: case ENOTDIR:
        if (path) {
            char d[1500]; snprintf(d, sizeof d, "%s", path);
            char *s = strrchr(d, '/');
            if (s && s != d) { *s = 0; struct stat st; if (stat(d, &st) != 0 || !S_ISDIR(st.st_mode)) return 3; }
        }
        return e == ENOTDIR ? 3 : 2;
    case EEXIST: return 183;                    /* ERROR_ALREADY_EXISTS */
    case EACCES: case EPERM: case EISDIR: return 5;
    case ENOTEMPTY: return 145;                 /* ERROR_DIR_NOT_EMPTY */
    case EBUSY: case ETXTBSY: return 32;        /* ERROR_SHARING_VIOLATION */
    case EMFILE: case ENFILE: return 4;
    case ENOSPC: return 112;
    case ENAMETOOLONG: return 206;
    case EROFS: return 19;
    case EXDEV: return 17;
    case EINVAL: return 87;
    case ENOMEM: return 8;
    }
    return 31;                                  /* ERROR_GEN_FAILURE */
}

/* ---------------------------------------------------------------- BSTR
 * VB6 gives a String to a Declare as an ANSI BSTR: the length in bytes in the 4 bytes before the text,
 * two zero bytes after it. On Windows the real ones of oleaut32 (the procedure may free or reallocate
 * them); here a buffer with the same layout, marked so that SysFreeString knows its own. */
#define BSTR_MAGIC 0x52545342u                  /* "BSTR" */
#ifdef _WIN32
typedef char *(__stdcall *bs_alloc_fn)(const char *, unsigned);
typedef void (__stdcall *bs_free_fn)(char *);
static bs_alloc_fn bs_alloc; static bs_free_fn bs_free;
static int bs_loaded;
static void bs_load(void)
{
    if (bs_loaded) return;
    bs_loaded = 1;
    void *h = vbos_dlopen("oleaut32.dll");
    if (h) { bs_alloc = (bs_alloc_fn)vbos_dlsym(h, "SysAllocStringByteLen"); bs_free = (bs_free_fn)vbos_dlsym(h, "SysFreeString"); }
}
#endif
static char *bstr_new(const void *b, vb_i32 n)
{
    if (n < 0) n = 0;
#ifdef _WIN32
    bs_load();
    if (bs_alloc && bs_free) {
        char *p = bs_alloc(0, (unsigned)n);
        if (p && n) { if (b) memcpy(p, b, (size_t)n); else memset(p, 0, (size_t)n); }
        return p;
    }
#endif
    /* room for at least 1024 bytes: a procedure told a bigger size than the string has (GetWindowsDirectory tmp, 255
     * with tmp = "": robot, malloc() corrupted) writes into it, not past it (VB6: into the slack of its heap) */
    char *m = (char *)malloc((size_t)(n < 1024 ? 1024 : n) + 10);
    if (!m) return 0;
    vb_u32 h[2] = { BSTR_MAGIC, (vb_u32)n };
    memcpy(m, h, 8);
    if (n) { if (b) memcpy(m + 8, b, (size_t)n); else memset(m + 8, 0, (size_t)n); }
    m[8 + n] = m[9 + n] = 0;
    return m + 8;
}
static vb_i32 bstr_len(const char *p) { vb_u32 n = 0; if (p) memcpy(&n, p - 4, 4); return (vb_i32)n; }
static int bstr_ours(const char *p)
{
#ifdef _WIN32
    bs_load();
    if (bs_alloc && bs_free) return p != 0;
#endif
    vb_u32 m = 0;
    if (p) memcpy(&m, p - 8, 4);
    return m == BSTR_MAGIC;
}
static void bstr_free(char *p)
{
    if (!p) return;
#ifdef _WIN32
    bs_load();
    if (bs_alloc && bs_free) { bs_free(p); return; }
#endif
    if (!bstr_ours(p)) return;
    /* freed a little later: a program may still read it through the address it was given, which
     * works in VB6 (OLE keeps freed BSTRs in a cache) */
    static char *ring[32]; static int k;
    memset(p - 8, 0, 4);
    if (ring[k]) free(ring[k] - 8);
    ring[k] = p; k = (k + 1) % 32;
}
/* an ANSI BSTR of a String (NULL for vbNullString) */
static char *bstr_ansi(const vbs *s)
{
    if (!s || !s->p) return 0;
    int n; char *a = vb_stoansi(*s, &n);
    return bstr_new(a, n);
}
/* the String of an ANSI BSTR: one character for each byte (VB6 converts the whole length) */
static vbs bstr_str(const char *p, vb_i32 n)
{
    if (!p) { vbs z = { 0, 0, 0 }; return z; }
    vbs r = vb_sfromansi(p, n);
    if (!r.p) { r = vb_stmp(0); }               /* "" (not vbNullString) */
    return r;
}

/* ---------------------------------------------------------------- the Windows procedures */
typedef vb_i64 (*apifn)(args *x);

static vb_i64 k_GetTickCount(args *x)
{
    (void)x;
#ifndef _WIN32
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (vb_i32)(vb_u32)((vb_i64)ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
#else
    return 0;
#endif
}
static vb_i64 k_Sleep(args *x) { vb_files_flush(); usleep((useconds_t)(a_int(x, 0) * 1000)); return 0; }
/* the critical sections of a program of one thread (the DirectPlay samples guard what their callbacks share): nothing */
static vb_i64 k_CritSec(args *x) { (void)x; return 0; }
static vb_i64 k_lstrlenA(args *x) { char *s = a_str(x, 0); return s ? (vb_i64)strlen(s) : 0; }
static vb_i64 k_lstrlenW(args *x)
{
    vb_dllarg *a = x->n ? &x->a[0] : 0;
    if (!a) return 0;
    if (a->kind == VBD_STR) return a->s ? a->s->len : 0;
    const vb_wchar *w = a->kind == VBD_PTR ? (const vb_wchar *)a->p : a->i ? (const vb_wchar *)vb_ptr_resolve(a->i, 2) : 0;
    if (!w) return 0;
    vb_i64 n = 0;
    while (w[n]) n++;
    return n;
}
static vb_i64 k_lstrcpyA(args *x)
{
    char *d = a_str(x, 0), *s = a_str(x, 1);
    if (!d || !s) return 0;
    memmove(d, s, strlen(s) + 1);
    return x->a[0].kind == VBD_INT ? x->a[0].i : 1;   /* a non-zero "pointer" */
}
static vb_i64 k_lstrcatA(args *x)
{
    char *d = a_str(x, 0), *s = a_str(x, 1);
    if (!d || !s) return 0;
    memmove(d + strlen(d), s, strlen(s) + 1);
    return 1;
}
static vb_i64 k_lstrcmpA(args *x) { char *a = a_str(x, 0), *b = a_str(x, 1); int r = strcoll(a ? a : "", b ? b : ""); return r < 0 ? -1 : r > 0; }
static vb_i64 k_lstrcmpiA(args *x) { char *a = a_str(x, 0), *b = a_str(x, 1); int r = strcasecmp(a ? a : "", b ? b : ""); return r < 0 ? -1 : r > 0; }

static vb_i64 k_GetEnvironmentVariableA(args *x)
{
    char *name = a_str(x, 0), *buf = a_str(x, 1);
    vb_i64 size = a_int(x, 2);
    const char *v = name ? getenv(name) : 0;
    if (!v) return seterr(203, 0);              /* ERROR_ENVVAR_NOT_FOUND */
    size_t n = strlen(v);
    if ((vb_i64)n + 1 > size || !buf) return (vb_i64)n + 1;      /* buffer too small: size needed */
    memcpy(buf, v, n + 1);
    return (vb_i64)n;
}
static vb_i64 k_SetEnvironmentVariableA(args *x)
{
    char *name = a_str(x, 0), *v = a_str(x, 1);
    if (!name) return 0;
#ifndef _WIN32
    if (v) setenv(name, v, 1); else unsetenv(name);
#endif
    return 1;
}
/* VB6 programs copy the 4-byte BSTR pointer of a String variable: CopyMemory ByVal VarPtr(s1), ByVal VarPtr(s2), 4
 * swaps / moves Strings without copying them (TriQuickSort, InsertionSort of PSC), and a 0 empties the variable
 * without freeing (the other variable still has the characters). A String of LinBASIC is more than a pointer: the
 * copy of the 4 bytes is the copy of the whole String (its buffer shared, as VB6 shares the BSTR); the 4 bytes of a
 * String read into a Long are its StrPtr, and a StrPtr written into a String makes it point at those characters */
static vbs *str_slot(args *x, int i)
{
    if (i >= x->n || x->a[i].kind != VBD_INT || !x->a[i].i) return 0;
    amap *m = map_find(x->a[i].i, 1);
    return m && m->kind == 1 && m->fake == x->a[i].i ? (vbs *)m->real : 0;
}
static void str_put_ptr(vbs *d, vb_i32 v)       /* the BSTR pointer of d = v (0, a StrPtr, a VarPtr of a String) */
{
    amap *m = v ? map_find(v, 1) : 0;
    if (!v) { d->p = 0; d->len = 0; d->flags = 0; }
    else if (m && m->kind == 2 && m->fake == v) { d->p = (vb_wchar *)m->real; d->len = m->size / 2 - 1; d->flags = 1; }
    else if (m && m->kind == 1 && m->fake == v) *d = *(vbs *)m->real;
    else vb_raise(5);
}
/* the Variants of the call that runs (call): the buffer of the VB6 layout each was put in, and the program's Variant
   (var_at of winapi.inc: VariantCopy a, b got only the buffers - E_INVALIDARG; var_target) */
struct cvar { void *buf; vbvar *v; };
static struct cvar *cur_vars;
static int cur_nvars;
/* CopyMemory ByVal VarPtrArray(a()), VarPtr(sa), 4: the array is over the memory the SAFEARRAY Type sa describes
 * (cDims, fFeatures, cbElements, cLocks, pvData, then the bounds, the rightmost dimension first) - the VB6 idiom
 * for the bits of a DIB (fafalone's Lems64); CopyMemory ByVal VarPtrArray(a()), 0&, 4 lets the memory go. The
 * number of VarPtrArray is an entry of kind 3 of the map (the vbarr of the variable) */
static void arr_from_sa(vbarr *a, vb_i32 v);
static int arr_overlay(args *x, int di, int si, vb_i32 n)
{
    if (n != 4 || di >= x->n || x->a[di].kind != VBD_INT || !x->a[di].i) return 0;
    vb_i64 at = x->a[di].i;
    amap *m;
    if (sizeof(void *) == 4) { int j = map_hget((void *)(uintptr_t)at, 3); m = j >= 0 ? &maps[j] : 0; }
    else { m = map_find(at, 4); if (m && (m->kind != 3 || m->fake != at)) m = 0; }
    if (!m) return 0;
    void *s = a_ptr(x, si, 4);
    vb_i32 v = 0;
    if (s) memcpy(&v, s, 4);
    arr_from_sa((vbarr *)m->real, v);
    return 1;
}
/* the array a over the memory the SAFEARRAY at the VarPtr v describes (0: a lets its memory go) */
static void arr_from_sa(vbarr *a, vb_i32 v)
{
    if (!v) { vb_afree(a); return; }
    unsigned char *sa = (unsigned char *)vb_ptr_resolve(v, 24);
    if (!sa) return;
    vb_i16 nd; memcpy(&nd, sa, 2);
    if (nd < 1 || nd > 8) { vb_raise(5); return; }
    /* Bounds(0 To 1) As SAFEARRAYBOUND in the Type: LinBASIC keeps a fixed array of a Type as a vbarr, so the
       bounds are its elements (in VB6 they are at offset 16 of the Type itself) */
    const unsigned char *bd = 0;
    if (nd > 1 && map_find(v, 16 + (vb_i32)sizeof(vbarr))) {
        const vbarr *ba = (const vbarr *)(sa + 16);
        if (ba->nd == 1 && ba->esz == 8 && ba->n >= nd && ba->data) bd = (const unsigned char *)ba->data;
    }
    if (!bd) {
        if (!(sa = (unsigned char *)vb_ptr_resolve(v, 16 + 8 * nd))) return;
        bd = sa + 16;
    }
    vb_i32 esz, pv, lb[8], ub[8];
    memcpy(&esz, sa + 4, 4); memcpy(&pv, sa + 12, 4);
    /* (an array not dimensioned yet has no kind of element - Data() As Variant of SimplyVBUnit's ArrayProxy, its
       pvData = VarPtr(FirstArgument): cbElements 16 over a Variant of the program is an array of Variants) */
    if (a->nd == 0 && a->kind == VBA_PLAIN && esz == 16 && pv) {
        amap *vm = map_find(pv, 1);
        if (vm && vm->kind == 6) a->kind = VBA_VAR;
    }
    /* the size of an element as VB6 has it (cbElements = 16 for a Variant: SimplyVBUnit's ArrayProxy over a
       ParamArray): the program's own */
    if (a->kind == VBA_VAR && esz == 16) esz = (vb_i32)sizeof(vbvar);
    else if (a->kind == VBA_STR && esz == 4) esz = (vb_i32)sizeof(vbs);
    else if (a->kind == VBA_OBJ && esz == 4) esz = (vb_i32)sizeof(vbobj);
    vb_i64 total = esz > 0 ? esz : 1;
    for (int k = 0; k < nd; k++) {
        vb_i32 cnt, lo;
        memcpy(&cnt, bd + 8 * (nd - 1 - k), 4); memcpy(&lo, bd + 4 + 8 * (nd - 1 - k), 4);
        lb[k] = lo; ub[k] = lo + cnt - 1; total *= cnt > 0 ? cnt : 0;
    }
    void *data = 0;
    if (pv && total > 0) {
        amap *dm = map_find(pv, total > 0x7FFFFFFF ? 0x7FFFFFFF : (vb_i32)total);
        if (!dm && (dm = map_find(pv, 1)) && dm->kind != 6) dm = 0;
        if (dm && dm->kind == 3) { vb_raise(5); return; }   /* (the descriptor slot of an array variable: F19) */   /* (VarPtr of an element of a Variant array,
                                                       ByRef FirstArgument: the elements after it, as in VB6) */
        if (dm) data = dm->real + (pv - dm->fake);
#ifdef _WIN32
        else data = (void *)(uintptr_t)(vb_u32)pv;   /* memory of Windows (CreateDIBSection's bits): its address */
#else
        else { vb_raise(5); return; }
#endif
    }
    if (esz <= 0) esz = a->esz > 0 ? a->esz : 1;
    vb_aextern(a, data, esz, a->kind, nd, lb, ub);
    vb_aextern_bind(a);
    if (nd == 1) vb_aextern_live(a, sa);   /* (its pvData / cElements set after: they show) */
    return;
}
/* VarPtr of an object variable (kind 4 of the map): its 4 bytes are the ObjPtr of the object, as in VB6; a number
 * written there makes the variable that object without a reference of its own (CopyMemory oCallback, ObjPtr ..., 4
 * then CopyMemory oCallback, 0&, 4 of the thunks of Paul Caton / LaVolpe: zTerminateThunks of fafalone's
 * ucShellTree - the 4 bytes of the number in an 8-byte pointer were a crash) */
vb_i32 vb_varptr_obj(const vbobj *p)
{
#ifdef _WIN32
    oslot_add(p);                               /* (a DLL may write an interface pointer there) */
#endif
    return map_addr_k(p, (vb_i32)sizeof(vbobj), 4);
}
/* VarPtr of a Variant variable: an entry of kind 6, so that its bytes 8..11 read as VB6's (CopyMemory Ptr, ByVal
   VarPtr(v) + 8, 4 of Krool's ListView: the SAFEARRAY of the array it holds, a BSTR, an object's pointer) */
vb_i32 vb_varptr_var(const vbvar *p) { return map_addr_k(p, (vb_i32)sizeof(vbvar), 6); }
/* the SAFEARRAY of VB6 that describes an array of the program (cDims, fFeatures, cbElements, cLocks, pvData, the bounds
   from the rightmost dimension): a block kept for each array, filled again each time */
static vb_i32 sa_of(const vbarr *a)
{
    static struct { const vbarr *a; unsigned char *b; } c[64];
    static int nc, rr;
    int k = 0;
    while (k < nc && c[k].a != a) k++;
    if (k == nc) {
        if (nc < 64) { c[nc].b = (unsigned char *)calloc(1, 16 + 8 * 8); if (!c[nc].b) return 0; nc++; }
        else k = rr++ % 64;
        c[k].a = a;
    }
    unsigned char *b = c[k].b;
    memset(b, 0, 16 + 8 * 8);
    vb_i16 nd = (vb_i16)(a->nd > 8 ? 8 : a->nd);
    vb_i32 esz = a->esz, pv = a->data && a->n > 0 ? map_addr(a->data, a->n * a->esz) : 0;
    memcpy(b, &nd, 2); memcpy(b + 4, &esz, 4); memcpy(b + 12, &pv, 4);
    for (int i = 0; i < nd; i++) {
        vb_i32 cnt = a->ub[i] - a->lb[i] + 1, lo = a->lb[i];
        memcpy(b + 16 + 8 * (nd - 1 - i), &cnt, 4); memcpy(b + 20 + 8 * (nd - 1 - i), &lo, 4);
    }
    return map_addr(b, 16 + 8 * 8);
}
static int var_put_word(args *x, vb_i32 n);    /* CopyMemory ByVal VarPtr(v) [+ 8], ...: the type / SAFEARRAY of v */
/* CopyMemory x, ByVal VarPtr(v) + 8, 4: 1 when done */
static int var_word(args *x, int di, int si, vb_i32 n)
{
    if (n != 4 || si >= x->n || x->a[si].kind != VBD_INT || !x->a[si].i) return 0;
    amap *m = map_find(x->a[si].i, 4);
    if (!m || m->kind != 6 || x->a[si].i - m->fake != 8) return 0;
    const vbvar *v = (const vbvar *)m->real;
    vb_i32 w;
    if ((v->vt & VT_ARRAY) && v->u.a) w = sa_of(v->u.a);
    else if (v->vt == VT_BSTR) w = vb_strptr(v->u.s);
    else if (v->vt == VT_DISPATCH) w = v->u.o ? vb_objptr(v->u.o, 0) : 0;
    else return 0;
    void *d = a_ptr(x, di, 4);
    if (d) memcpy(d, &w, 4);
    return 1;
}
static vbobj *obj_slot(args *x, int i)
{
    if (i >= x->n || x->a[i].kind != VBD_INT || !x->a[i].i) return 0;
    if (sizeof(void *) == 4) { int j = map_hget((void *)(uintptr_t)x->a[i].i, 4); return j >= 0 ? (vbobj *)maps[j].real : 0; }
    amap *m = map_find(x->a[i].i, 1);
    return m && m->kind == 4 && m->fake == x->a[i].i ? (vbobj *)m->real : 0;
}
/* (Phase 59) an object into the program's object variable whose VarPtr is num - an interface pointer out through
   DispCallFunc (wqweto's PrintersCombo: IShellFolder::EnumObjects(..., VarPtr(pEnumIds))); a Long there: its ObjPtr
   with a reference. 1: done */
int vb_objvar_put(vb_i64 num, vbobj o)
{
    vb_dllarg a; memset(&a, 0, sizeof a);
    a.kind = VBD_INT; a.i = num;
    args xa = { &a, 1, 0 };
    vbobj *d = obj_slot(&xa, 0);
    if (d) { vb_oset(d, o); return 1; }
    vb_i32 *p = num ? (vb_i32 *)vb_ptr_try(num, 4) : 0;
    if (!p) return 0;
    if (o) vb_oaddref(o);
    *p = o ? vb_objptr(o, 0) : 0;
    return 1;
}
/* a lightweight object of COM the program made itself in memory (Krool's GetNewEnum of VBCCR: a block of
 * CoTaskMemAlloc with the address of a vtable of AddressOf procedures, put into an object variable with CopyMemory):
 * an object of the runtime that keeps that address (ObjPtr gives it back) and calls the procedures of the vtable -
 * IEnumVARIANT's Next for For Each (each item fetched once, when the loop begins), Release when it goes.
 * (Phase 62c) Windows too: SimplyVBUnit's modIEnumerator built into a win32 program - its block of CoTaskMemAlloc is
 * real memory there, and the object was taken for an interface of COM whose QueryInterface (the program's own, through
 * its real thunk) wrote the IID back into read-only memory - a crash; For Each over it was error 438 (no IDispatch) */
typedef struct { vbobjh h; vb_i32 addr; vbvar *items; vb_i32 n, cap; int filled; } lwobj;
static void *lw_mem(vb_i64 addr, vb_i32 size)
{
    void *p = vb_ptr_try(addr, size);
#if defined(_WIN32) && !defined(_WIN64)
    if (!p && real_mem(addr, size)) p = (void *)(uintptr_t)(vb_u32)addr;   /* (32-bit Windows: memory of Windows) */
#endif
    return p;
}
static vb_i32 lw_slot(vb_i32 addr, int k)
{
    vb_i32 *p = (vb_i32 *)lw_mem(addr, 4);
    if (!p || !*p) return 0;
    vb_i32 *vt = (vb_i32 *)lw_mem((vb_i64)(vb_u32)*p + 4 * k, 4);
    return vt ? *vt : 0;
}
static void lw_fill(lwobj *w)
{
    if (w->filled) return;
    w->filled = 1;
    vb_i32 next = lw_slot(w->addr, 3);
    if (!vb_callback_fn(next)) return;
    for (;;) {
        vbvar v = vb_v_empty(); vb_i32 got = 0;
        vb_i32 a[4] = { w->addr, 1, vb_varptr_var(&v), vb_varptr(&got, 4) };   /* (ByRef prgVar As Variant: v itself) */
        vb_i32 hr = vb_callback(next, 4, a);
        if (vb_errpend || got < 1) { vb_vfree(&v); break; }
        if (w->n == w->cap) {
            vb_i32 nc = w->cap ? w->cap * 2 : 16;
            vbvar *ni = (vbvar *)realloc(w->items, sizeof(vbvar) * (size_t)nc);
            if (!ni) { vb_vfree(&v); break; }
            w->items = ni; w->cap = nc;
        }
        w->items[w->n++] = v;
        if (hr != 0) break;                     /* S_FALSE: the last */
    }
}
static vb_i32 lw_count(vbobj o) { lwobj *w = (lwobj *)vb_oid(o); lw_fill(w); return w->n; }
static vbvar lw_item(vbobj o, vb_i32 i)
{
    lwobj *w = (lwobj *)vb_oid(o);
    return i >= 0 && i < w->n ? vb_vtmp(w->items[i]) : vb_v_empty();
}
static void lw_clear(vbobj o)
{
    lwobj *w = (lwobj *)o;
    for (vb_i32 i = 0; i < w->n; i++) vb_vfree(&w->items[i]);
    free(w->items); w->items = 0; w->n = w->cap = 0;
    vb_i32 rel = lw_slot(w->addr, 2);
    if (w->addr && vb_callback_fn(rel)) { vb_i32 a[1] = { w->addr }; vb_i32 e = vb_errpend; vb_callback(rel, 1, a); if (!e) vb_errpend = 0; }
    w->addr = 0;
}
static const vb_class CLS_LWOBJ = { "Object", (vb_i32)sizeof(lwobj), 0, 0, lw_clear, 0, 0, 0, lw_count, lw_item, 0, 0, 0, 0, 0, 0 };
static vbobj lw_new(vb_i32 addr)
{
    if (!vb_callback_fn(lw_slot(addr, 0))) return 0;   /* (its QueryInterface: a procedure of the program) */
    lwobj *w = (lwobj *)calloc(1, sizeof *w);
    if (!w) return 0;
    w->h.cls = &CLS_LWOBJ; w->h.refs = 1;
    w->addr = addr;
    return (vbobj)w;
}
static vb_i32 lw_objptr(vbobj o) { return o && o->cls == &CLS_LWOBJ ? ((lwobj *)o)->addr : 0; }
vb_i32 vb_lw_addr(vbobj o) { return lw_objptr(vb_oid(o)); }   /* (com.c: the block itself is the interface for COM) */
/* ---------------------------------------------------------------- wqweto's Modern Subclassing Thunk (MST), Phase 36
 * VbAsyncSocket's cAsyncSocket (and his other projects) make three thunks of x86 code with VirtualAlloc and run them
 * with CallWindowProc. Linux runs none of it, so the runtime does what they do (CallWindowProcA: mst_call):
 *  - InitAddressOfMethod(pObj, n): an object of vb_cls_mstaddr in the program's object variable; a Public Function of a
 *    class called on it gives a number that calls that member of pObj (component.c vb_addressof_method);
 *  - InitAsyncSelectNotifyThunk(hWnd, pObj, pfnCallback): the window subclassed (comctl32's SetWindowSubclass of the
 *    forms runtime); each message goes on to DefSubclassProc, then into a table of 1024 (message, wParam, lParam) that
 *    the callback gets as (lTablePtr, 1024, lStartIdx, lEndIdx), as the thunk's; while it runs, messages only queue;
 *    the object it gives (IUnknown) takes the subclass out when it goes;
 *  - InitCleanupThunk(hHandle, "user32", "DestroyWindow"): an object that destroys the window when it goes. */
static void mstaddr_clear(vbobj o) { o->ext = 0; }
const vb_class vb_cls_mstaddr = { "Object", (vb_i32)sizeof(vbobjh), 0, 0, mstaddr_clear, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
/* Windows too (wqweto 2026-12-13: test/Secure of VbAsyncSocket, error 91 in cAsyncSocket's Class_Initialize): the real
   InitAddressOfMethod thunk built an object in VB6's layout, which an object variable of this runtime cannot hold */
#ifdef _WIN32
extern int (*vb_hwnd_foreign)(vb_i32 h);
static intptr_t __stdcall mst_wsub(void *h, unsigned msg, uintptr_t wp, intptr_t lp, uintptr_t id, uintptr_t ref);
static void *mst_proc(const char *dll, const char *name, const char *ord)
{
    void *m = vbos_dlopen(dll);
    void *f = m ? vbos_dlsym(m, name) : 0;
    return f || !ord || !m ? f : vbos_dlsym(m, ord);
}
#endif
static vb_i64 mst_hook(const char *lib, const char *name, int n, const vb_i64 *v)
{
#ifdef _WIN32
    /* a window of Windows (cAsyncSocket's helper window, HWND_MESSAGE, CreateWindowEx of user32 itself): comctl32's
       subclass with the procedure here (mst_wsub), user32's DestroyWindow; a form or control of the program: the
       forms runtime's, as on Linux */
    int sub = !strcmp(lib, "comctl32");
    if (!sub || (vb_hwnd_foreign && vb_hwnd_foreign((vb_i32)v[0]))) {
        void *hw = (void *)(intptr_t)v[0];
        if (!strcmp(name, "SetWindowSubclass")) {
            void *f = mst_proc("comctl32.dll", name, "#410");
            int r = f ? ((int (__stdcall *)(void *, void *, uintptr_t, uintptr_t))f)(hw, (void *)mst_wsub,
                                                                                    (uintptr_t)v[2], (uintptr_t)v[3]) : 0;
            if (getenv("VBRT_TRACE")) { fprintf(stderr, "mst: the subclass of %p (comctl32): %d\n", hw, r); fflush(stderr); }
            return r;
        }
        if (!strcmp(name, "RemoveWindowSubclass")) {
            void *f = mst_proc("comctl32.dll", name, "#412");
            return f ? ((int (__stdcall *)(void *, void *, uintptr_t))f)(hw, (void *)mst_wsub, (uintptr_t)v[2]) : 0;
        }
        if (!strcmp(name, "DestroyWindow")) {
            void *f = mst_proc("user32.dll", name, 0);
            if (getenv("VBRT_TRACE")) { fprintf(stderr, "mst: DestroyWindow %p\n", hw); fflush(stderr); }
            return f ? ((int (__stdcall *)(void *))f)(hw) : 0;
        }
        return 0;                               /* (DefSubclassProc of such a window: mst_wsub) */
    }
#endif
    vb_apiext f = vb_api_hook ? vb_api_hook(lib, name) : 0;
    if (!f) return 0;
    vb_dllarg a[8];
    memset(a, 0, sizeof a);
    for (int i = 0; i < n && i < 8; i++) { a[i].kind = VBD_INT; a[i].i = v[i]; }
    return f(n, a);
}
typedef struct { vbobjh h; vb_i32 hwnd, cb, id, on, busy, start, end, tnum, obj; unsigned char *table; } mstnote;
static mstnote *mst_live[64];
static vb_i32 mst_subnum;
static void mstnote_off(mstnote *n)
{
    if (!n->on) return;
    n->on = 0;
    vb_i64 v[3] = { n->hwnd, mst_subnum, n->id };
    mst_hook("comctl32", "RemoveWindowSubclass", 3, v);
    if (n->id >= 1 && n->id <= 64 && mst_live[n->id - 1] == n) mst_live[n->id - 1] = 0;
}
static void mstnote_clear(vbobj o) { mstnote_off((mstnote *)o); }
static const vb_class CLS_MSTNOTE = { "Unknown", (vb_i32)sizeof(mstnote), 0, 0, mstnote_clear, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static vbobj objptr_obj(vb_i64 v);
/* ---- Phase 59: the methods wqweto's thunks call (InitAddressOfMethod's slots), as the thunks call them: the object
   (its ObjPtr kept by the thunk), the arguments, the address of a Boolean Handled (Subclassing, Hooking), the address
   of the Function's value - vb_vt6_invoke; a number of before (no slot: Phase 36) by vb_callback, its value returned */
static vb_i32 mst_depth;
static vb_i32 *mst_cell(vb_i32 *num)
{
    static vb_i32 cells[16][4]; static vb_i32 nums[16];
    int d = mst_depth < 0 ? 0 : mst_depth > 15 ? 15 : mst_depth;
    if (!nums[d]) nums[d] = vb_varptr(cells[d], 16);
    *num = nums[d];
    return cells[d];
}
static vb_i32 mst_method(vb_i64 objnum, vb_i64 pfn, int nargs, const vb_i32 *args, vb_bool *handled)
{
    vb_i32 num, *cell = mst_cell(&num), w[16], nw = 0;
    for (int i = 0; i < nargs && nw < 12; i++) w[nw++] = args[i];
    cell[0] = cell[1] = 0;
    if (handled) w[nw++] = num + 4;             /* (the Boolean in the second Long of the cell) */
    w[nw++] = num;
    vbobj o = objnum ? objptr_obj(objnum) : 0;
    vb_i32 e = vb_errpend, r = 0;
    mst_depth++;
    vb_i32 hr = o ? vb_vt6_invoke(o, pfn, nw, w) : (vb_i32)0x80004003;
    if (hr == (vb_i32)0x80004001 && vb_callback_ok(pfn)) {   /* (a number of vb_addressof_method: its value) */
        vb_i32 a[16];
        for (int i = 0; i < nargs && i < 16; i++) a[i] = args[i];
        cell[0] = vb_callback(pfn, nargs, a);
    }
    mst_depth--;
    r = cell[0];
    if (handled) *handled = (vb_bool)(cell[1] & 0xFFFF);
    if (!e) vb_errpend = 0;                     /* (an error of the method stays in it: the thunk goes on) */
    return r;
}
/* the procedures of the forms runtime (SetTimer, SetWindowsHookEx ...) - on Windows too: the program's timers and
   windows are Qt's (a window of Windows: mst_hook). WH_CBT on Windows: "lbrt" CbtHook / CbtUnhook / CbtNext of the
   forms runtime (the creation of the program's forms and controls, VB6's classes) */
#ifdef _WIN32
#define MST_HOOKLIB "lbrt"
#define MST_SETHOOK "CbtHook"
#define MST_UNHOOK "CbtUnhook"
#define MST_NEXTHOOK "CbtNext"
#else
#define MST_HOOKLIB "user32"
#define MST_SETHOOK "SetWindowsHookExA"
#define MST_UNHOOK "UnhookWindowsHookEx"
#define MST_NEXTHOOK "CallNextHookEx"
#endif
static vb_i64 mst_api(const char *lib, const char *name, int n, const vb_i64 *v)
{
    vb_apiext f = vb_api_hook ? vb_api_hook(lib, name) : 0;
    if (!f) return 0;
    vb_dllarg a[8];
    memset(a, 0, sizeof a);
    for (int i = 0; i < n && i < 8; i++) { a[i].kind = VBD_INT; a[i].i = v[i]; }
    return f(n, a);
}
/* the image of a thunk's object at its ObjPtr (64-bit: a number of its own) - 32-bit words as the real thunk keeps them:
   vtable, references, the timer / hook, ..., +16 the ObjPtr of the object it calls (cWebView2's TerminateFireOnceTimerThunk
   writes 0 there: no call), +20 the method */
typedef struct { vbobjh h; vb_i32 img[8]; vb_i32 imgnum; vb_i32 kind, hwnd, id, on, busy, gone; } mstx;
enum { MSTX_TIMER = 1, MSTX_SUB, MSTX_HOOK };
static mstx *mstx_live[256];
static mstx *mstx_hooks[8];               /* (the hooks: a procedure of its own each, mstx_hookfns) */
static vb_i32 mstx_timernum, mstx_subnum;
static void mstx_off(mstx *t)
{
    if (!t->on) return;
    t->on = 0;
    if (t->kind == MSTX_TIMER) { vb_i64 v[2] = { 0, t->img[2] }; mst_api("user32", "KillTimer", 2, v); t->img[2] = 0; }
    else if (t->kind == MSTX_SUB) { vb_i64 v[3] = { t->hwnd, mstx_subnum, t->id }; mst_api("comctl32", "RemoveWindowSubclass", 3, v); }
    else if (t->kind == MSTX_HOOK) { vb_i64 v[1] = { t->img[3] }; mst_api(MST_HOOKLIB, MST_UNHOOK, 1, v); }
    for (int k = 0; k < 8; k++) if (mstx_hooks[k] == t) mstx_hooks[k] = 0;
}
static void mstx_clear(vbobj o)
{
    mstx *t = (mstx *)o;
    mstx_off(t);
    for (int i = 0; i < 256; i++) if (mstx_live[i] == t) mstx_live[i] = 0;
}
static const vb_class CLS_MSTX = { "Unknown", (vb_i32)sizeof(mstx), 0, 0, mstx_clear, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static mstx *mstx_new(int kind, const vb_i32 *prm)
{
    int id = 0;
    for (int i = 0; i < 256 && !id; i++) if (!mstx_live[i]) id = i + 1;
    if (!id) return 0;
    mstx *t = (mstx *)calloc(1, sizeof(mstx));
    if (!t) return 0;
    t->h.cls = &CLS_MSTX; t->h.refs = 1;
    t->kind = kind; t->id = id;
    t->img[1] = 1; t->img[4] = prm[0]; t->img[5] = prm[1];
    t->imgnum = vb_varptr(t->img, (vb_i32)sizeof t->img);
    mstx_live[id - 1] = t;
    return t;
}
vb_i32 vb_mstx_objptr(vbobj o) { return o && o->cls == &CLS_MSTX ? ((mstx *)o)->imgnum : 0; }
/* the timer of InitFireOnceTimerThunk: once, then the method (if the object at +16 is still there) */
static vb_i32 mstx_timer(vb_i32 argc, vb_i32 *a)
{
    if (argc < 3) return 0;
    mstx *t = 0;
    for (int i = 0; i < 256 && !t; i++) if (mstx_live[i] && mstx_live[i]->kind == MSTX_TIMER && mstx_live[i]->img[2] == a[2]) t = mstx_live[i];
    if (!t || !t->on) return 0;
    mstx_off(t);
    if (!t->img[4]) return 0;
    vb_oaddref((vbobj)t);
    mst_method(t->img[4], t->img[5], 0, 0, 0);
    vb_orelease((vbobj)t);
    return 0;
}
/* the subclass of InitSubclassingThunk: (hWnd, uMsg, wParam, lParam, uIdSubclass, dwRefData) - the method first, then
   DefSubclassProc when it did not handle the message */
static vb_i32 mstx_sub(vb_i32 argc, vb_i32 *a)
{
    if (argc < 6) return 0;
    vb_i64 dv[4] = { a[0], a[1], a[2], a[3] };
    mstx *t = a[4] >= 1 && a[4] <= 256 ? mstx_live[a[4] - 1] : 0;
    if (!t || !t->on || t->kind != MSTX_SUB || !t->img[4]) return (vb_i32)mst_api("comctl32", "DefSubclassProc", 4, dv);
    vb_bool handled = 0;
    vb_oaddref((vbobj)t);
    t->img[6]++;
    vb_i32 r = mst_method(t->img[4], t->img[5], 4, a, &handled);
    t->img[6]--;
    if (!handled) r = (vb_i32)mst_api("comctl32", "DefSubclassProc", 4, dv);
    vb_orelease((vbobj)t);
    return r;
}
/* the hook of InitHookingThunk: (nCode, wParam, lParam) - the method, then CallNextHookEx when it did not handle it;
   a procedure of its own for each of 8 hooks (k: the hook's in mstx_hooks) */
static vb_i32 mstx_hook(int k, vb_i32 argc, vb_i32 *a)
{
    mstx *t = mstx_hooks[k];
    if (argc < 3 || !t || !t->on || t->kind != MSTX_HOOK || !t->img[4]) return 0;
    vb_bool handled = 0;
    vb_oaddref((vbobj)t);
    vb_i32 r = mst_method(t->img[4], t->img[5], 3, a, &handled);
    vb_i64 nv[4] = { t->img[3], a[0], a[1], a[2] };
    if (!handled) r = (vb_i32)mst_api(MST_HOOKLIB, MST_NEXTHOOK, 4, nv);
    vb_orelease((vbobj)t);
    return r;
}
#define MSTX_HK(k) static vb_i32 mstx_hook##k(vb_i32 c, vb_i32 *a) { return mstx_hook(k, c, a); }
MSTX_HK(0) MSTX_HK(1) MSTX_HK(2) MSTX_HK(3) MSTX_HK(4) MSTX_HK(5) MSTX_HK(6) MSTX_HK(7)
static const vb_cbfn mstx_hookfns[8] = { mstx_hook0, mstx_hook1, mstx_hook2, mstx_hook3, mstx_hook4, mstx_hook5,
                                         mstx_hook6, mstx_hook7 };
static vb_i32 mstx_hooknums[8];
static vb_cbfn mstx_timer_fn(void) { return mstx_timer; }
static vb_cbfn mstx_sub_fn(void) { return mstx_sub; }
/* a message the window got (after DefSubclassProc): into the table, and the callback for what is in it */
static void mst_note(vb_i32 id, vb_i32 msg, vb_i32 wp, vb_i32 lp)
{
    mstnote *n = id >= 1 && id <= 64 ? mst_live[id - 1] : 0;
    if (!n || !n->on) return;
    int next = (n->end + 1) & 1023;
    if (next != n->start) {                     /* (the table is full: the message is lost, as the thunk's) */
        vb_i32 e[3] = { msg, wp, lp };
        memcpy(n->table + 12 * n->end, e, 12);
        n->end = next;
    }
    if (n->busy) return;
    n->busy = 1;
    while (n->start != n->end && mst_live[id - 1] == n && n->on) {
        vb_i32 end = n->end, c[4] = { n->tnum, 1024, n->start, end };
        mst_method(n->obj, n->cb, 4, c, 0);     /* (NotifyProc of the object, by its slot: Phase 59) */
        if (mst_live[id - 1] != n) return;     /* (the object went while the callback ran) */
        n->start = end;
    }
    n->busy = 0;
}
/* the subclass of the forms runtime: (hWnd, uMsg, wParam, lParam, uIdSubclass, dwRefData) */
static vb_i32 mst_subproc(vb_i32 argc, vb_i32 *a)
{
    if (argc < 6) return 0;
    vb_i64 v[4] = { a[0], a[1], a[2], a[3] };
    vb_i32 r = (vb_i32)mst_hook("comctl32", "DefSubclassProc", 4, v);
    mst_note(a[4], a[1], a[2], a[3]);           /* (a[4]: uIdSubclass) */
    return r;
}
#ifdef _WIN32
/* inside a PeekMessage(..., PM_NOREMOVE) of the program (the forms runtime's: Qt's processEvents dispatches what Windows
   posted); Windows' own dispatches no posted message there. What the subclass gets then is kept, and posted to its
   window again when that PeekMessage has returned (mst_peek_done): the program's own PeekMessage(hWnd, msg, msg,
   PM_REMOVE) finds it, as with VB6 - cAsyncSocket's SyncWaitForEvent; its NotifyProc in the middle of SyncWaitForEvent
   was a crash now and then on Windows 7. (Posted again at once, Qt's processEvents would take it again for ever.) */
static int mst_peeking;
static struct { void *h; unsigned msg; uintptr_t wp; intptr_t lp; } mst_kept[256];
static int mst_nkept;
static void mst_peek_done(void)
{
    static void *post;
    if (!mst_nkept) return;
    if (!post) post = mst_proc("user32.dll", "PostMessageA", 0);
    int n = mst_nkept;
    mst_nkept = 0;
    for (int i = 0; i < n && post; i++)
        ((int (__stdcall *)(void *, unsigned, uintptr_t, intptr_t))post)(mst_kept[i].h, mst_kept[i].msg, mst_kept[i].wp,
                                                                          mst_kept[i].lp);
}
#if defined(_WIN64)
/* a message of ws64.c (WSAAsyncGetHostByName ... on 64-bit Windows): PostMessage of user32 to a window of Windows
   (cAsyncSocket's helper window), the forms runtime's to a form or control of the program */
void vb_ws64_post(vb_i32 hwnd, vb_i32 msg, vb_i64 wp, vb_i64 lp)
{
    if (vb_hwnd_foreign && vb_hwnd_foreign(hwnd)) {
        static void *post;
        if (!post) post = mst_proc("user32.dll", "PostMessageA", 0);
        if (post) ((int (__stdcall *)(void *, unsigned, uintptr_t, intptr_t))post)((void *)(intptr_t)hwnd, (unsigned)msg,
                                                                                (uintptr_t)wp, (intptr_t)lp);
        return;
    }
    vb_apiext f = vb_api_hook ? vb_api_hook("user32", "PostMessageA") : 0;
    if (!f) return;
    vb_dllarg a[4];
    memset(a, 0, sizeof a);
    for (int i = 0; i < 4; i++) a[i].kind = VBD_INT;
    a[0].i = hwnd; a[1].i = msg; a[2].i = wp; a[3].i = lp;
    f(4, a);
}
#endif
/* the subclass of comctl32 of a window of Windows: its DefSubclassProc with the message's full arguments, then the table */
static intptr_t __stdcall mst_wsub(void *h, unsigned msg, uintptr_t wp, intptr_t lp, uintptr_t id, uintptr_t ref)
{
    static void *def, *insend;
    if (mst_peeking > 0 && msg >= 0x400 && msg < 0xC000 && mst_nkept < 256) {   /* (a posted message: see mst_peeking) */
        if (!insend) insend = mst_proc("user32.dll", "InSendMessage", 0);
        if (insend && !((int (__stdcall *)(void))insend)()) {
            mst_kept[mst_nkept].h = h; mst_kept[mst_nkept].msg = msg; mst_kept[mst_nkept].wp = wp; mst_kept[mst_nkept].lp = lp;
            mst_nkept++;
            return 0;
        }
    }
    if (!def) def = mst_proc("comctl32.dll", "DefSubclassProc", "#413");
    intptr_t r = def ? ((intptr_t (__stdcall *)(void *, unsigned, uintptr_t, intptr_t))def)(h, msg, wp, lp) : 0;
    (void)ref;
    mst_note((vb_i32)id, (vb_i32)msg, (vb_i32)wp, (vb_i32)lp);
    return r;
}
#endif
static vbobj *mst_slot(vb_i64 num)
{
    vb_dllarg d; memset(&d, 0, sizeof d); d.kind = VBD_INT; d.i = num;
    args xa = { &d, 1, 0 };
    return obj_slot(&xa, 0);
}
static vbobj mst_new(const vb_class *c)
{
    vbobj o = (vbobj)calloc(1, (size_t)c->size);
    if (!o) return 0;
    o->cls = c; o->refs = 1;
    map_addr_k(o, c->size, 5);                  /* (ObjPtr: room for the thunk's own data the program reads, +8 ...) */
    return o;
}
static void mst_put(vbobj *slot, vbobj o)
{
    vbobj old = *slot;
    *slot = o;
    if (old) vb_ofree(&old);
}
static const unsigned char mst_sig_aom[16] = { 0xE8,0,0,0,0, 0x5A, 0x83,0xEA,0x05, 0x57, 0x8B,0xFA, 0x81,0xEF,0x50,0x10 };
static const unsigned char mst_sig_asn[16] = { 0xE8,0,0,0,0, 0x5A, 0x81,0xEA,0x65,0x10,0x44,0x00, 0x57,0x56,0x8B,0x74 };
static const unsigned char mst_sig_cln[16] = { 0xE8,0,0,0,0, 0x5A, 0x83,0xEA,0x05, 0x81,0xEA,0x50,0x10,0x3C,0x01,0x57 };
/* (Phase 59) InitFireOnceTimerThunk (13.5.2020 and 27.3.2019), InitSubclassingThunk, InitHookingThunk */
static const unsigned char mst_sig_fot[16] = { 0xE8,0,0,0,0, 0x5A, 0x83,0xEA,0x05, 0x81,0xEA,0x20,0x11,0x05,0x00,0x57 };
static const unsigned char mst_sig_fo1[16] = { 0xE8,0,0,0,0, 0x5A, 0x83,0xEA,0x05, 0x81,0xEA,0x20,0x11,0x19,0x00,0x57 };
static const unsigned char mst_sig_sub[16] = { 0xE8,0,0,0,0, 0x5A, 0x83,0xEA,0x05, 0x81,0xEA,0x70,0x10,0x10,0x00,0x57 };
static const unsigned char mst_sig_hok[16] = { 0xE8,0,0,0,0, 0x5A, 0x83,0xEA,0x05, 0x81,0xEA,0x70,0x10,0xDE,0x00,0x57 };
/* the object of InitCleanupThunk: its procedure (pfnCleanup, by the number GetProcAddress gave the program) called
   with the handle when it goes - user32's DestroyWindow (cAsyncSocket's helper window), ws2_32's closesocket (its
   socket: pvClose closes it only so, Phase 50 - the sockets stayed open before) */
typedef struct { vbobjh h; vb_i32 pfn; } mstclean;
static void mstclean_clear(vbobj o)
{
    vb_i64 h = (vb_i64)(intptr_t)o->ext;
    o->ext = 0;
    if (!h) return;
#ifdef _WIN32
    static vb_i32 pclose;
    if (!pclose) { void *f = mst_proc("ws2_32.dll", "closesocket", 0); pclose = f ? (vb_i32)(intptr_t)f : -1; }
    if (((mstclean *)o)->pfn && ((mstclean *)o)->pfn == pclose) {
        void *f = mst_proc("ws2_32.dll", "closesocket", 0);
        if (getenv("VBRT_TRACE")) { fprintf(stderr, "mst: closesocket %lld (%p)\n", (long long)h, (void *)o); fflush(stderr); }
        if (f) ((int (__stdcall *)(uintptr_t))f)((uintptr_t)(vb_u32)h);
        return;
    }
#endif
    mst_hook("user32", "DestroyWindow", 1, &h);
}
static const vb_class CLS_MSTCLEAN = { "Unknown", (vb_i32)sizeof(mstclean), 0, 0, mstclean_clear, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static vb_cbfn mst_cbfn(void) { return mst_subproc; }
static int mst_call(vb_i64 h, const vb_i32 *v, vb_i64 *ret)
{
    const unsigned char *p = h ? (const unsigned char *)vb_ptr_try(h, 16) : 0;
#ifdef _WIN32
    if (!p && real_mem(h, 16)) p = (const unsigned char *)(intptr_t)h;   /* (VirtualAlloc of Windows: its real memory) */
#endif
    if (!p) return 0;
    if (!memcmp(p, mst_sig_aom, 16)) {         /* InitAddressOfMethod(ObjPtr(pObj), MethodParamCount, pfnVirtualFree, VarPtr(ret)) */
        void *target = 0;
        if (sizeof(void *) == 4) {              /* (32-bit Windows: ObjPtr is the object's own address) */
            int j = v[0] ? map_hget((void *)(uintptr_t)(vb_u32)v[0], 5) : -1;
            if (j >= 0) target = maps[j].real;
        } else {
            amap *m = v[0] ? map_find(v[0], 1) : 0;
            if (m && m->kind == 5 && m->fake == v[0]) target = m->real;
        }
        vbobj *slot = mst_slot(v[3]);
        if (!slot) return 0;
        vbobj o = target ? mst_new(&vb_cls_mstaddr) : 0;
        if (o) o->ext = target;
        mst_put(slot, o);
        *ret = 16728;
        return 1;
    }
    if (!memcmp(p, mst_sig_asn, 16)) {         /* InitAsyncSelectNotifyThunk(hWnd, 0, VarPtr(aParams(0)), VarPtr(ret)) */
        const vb_i32 *prm = (const vb_i32 *)vb_ptr_try(v[2], 8);
#ifdef _WIN32
        if (!prm && sizeof(void *) == 4 && real_mem(v[2], 8)) prm = (const vb_i32 *)(intptr_t)v[2];
#endif
        vbobj *slot = mst_slot(v[3]);
        if (!prm || !slot) return 0;
        int id = 0;
        for (int i = 0; i < 64 && !id; i++) if (!mst_live[i]) id = i + 1;
        mstnote *n = id ? (mstnote *)mst_new(&CLS_MSTNOTE) : 0;
        if (n) n->table = (unsigned char *)calloc(1024, 12);
        if (n && n->table) {
            if (!mst_subnum) mst_subnum = vb_addressof(mst_cbfn());
            n->hwnd = v[0]; n->cb = prm[1]; n->id = id; n->obj = prm[0];
            n->tnum = vb_varptr(n->table, 1024 * 12);
            mst_live[id - 1] = n;
            vb_i64 sv[4] = { v[0], mst_subnum, id, id };
            n->on = mst_hook("comctl32", "SetWindowSubclass", 4, sv) != 0;
            if (!n->on) mst_live[id - 1] = 0;
        }
        mst_put(slot, (vbobj)n);
        *ret = 13064;
        return 1;
    }
    int fot = !memcmp(p, mst_sig_fot, 16), fo1 = !memcmp(p, mst_sig_fo1, 16), sub = !memcmp(p, mst_sig_sub, 16),
        hok = !memcmp(p, mst_sig_hok, 16);
#if defined(_WIN32) && !defined(_WIN64)
    /* (32-bit Windows runs these thunks - they call the real procedures of the slots, Phase 49 / 59 - but for a form or
       control of the program, whose window is no window of Windows (the subclass: the forms runtime's messages, DEV-59
       w_vt59) and WH_CBT (the creation of the program's windows, VB6's classes) */
    if (fot || fo1) fot = fo1 = 0;
    if (sub && (!vb_hwnd_foreign || vb_hwnd_foreign(v[0]))) sub = 0;
    if (hok && v[0] != 5) hok = 0;
#endif
    if (fot || fo1 || sub || hok) {             /* Init...Thunk(hWnd / idHook / 0, 0 / ThreadID / Delay, VarPtr(aParams(0)) -
                                                   its ObjPtr(pObj), pfnCallback -, VarPtr(ret)) */
        const vb_i32 *prm = (const vb_i32 *)vb_ptr_try(v[2], 8);
#ifdef _WIN32
        if (!prm && sizeof(void *) == 4 && real_mem(v[2], 8)) prm = (const vb_i32 *)(intptr_t)v[2];
#endif
        vbobj *slot = mst_slot(v[3]);
        if (!prm || !slot) return 0;
        mstx *t = mstx_new(fot || fo1 ? MSTX_TIMER : sub ? MSTX_SUB : MSTX_HOOK, prm);
        if (t && (fot || fo1)) {
            if (!mstx_timernum) mstx_timernum = vb_addressof(mstx_timer_fn());
            vb_i64 sv[4] = { 0, 0, v[1] > 0 ? v[1] : 10, mstx_timernum };
            t->img[2] = (vb_i32)mst_api("user32", "SetTimer", 4, sv);
            t->on = t->img[2] != 0;
        } else if (t && sub) {
            if (!mstx_subnum) mstx_subnum = vb_addressof(mstx_sub_fn());
            t->hwnd = v[0]; t->img[3] = v[0];
            vb_i64 sv[4] = { v[0], mstx_subnum, t->id, 0 };
            t->on = mst_api("comctl32", "SetWindowSubclass", 4, sv) != 0;
        } else if (t) {
            int k = -1;
            for (int i = 0; i < 8 && k < 0; i++) if (!mstx_hooks[i]) k = i;
            if (k >= 0) {
                if (!mstx_hooknums[k]) mstx_hooknums[k] = vb_addressof(mstx_hookfns[k]);
                mstx_hooks[k] = t;
                vb_i64 sv[4] = { v[0], mstx_hooknums[k], 0, v[1] };
                t->img[3] = (vb_i32)mst_api(MST_HOOKLIB, MST_SETHOOK, 4, sv);
                t->on = t->img[3] != 0;
            }
        }
        if (getenv("VBRT_TRACE")) { fprintf(stderr, "mst: %s %p on %d\n", fot || fo1 ? "timer" : sub ? "subclass" : "hook", (void *)t, t ? t->on : -1); fflush(stderr); }
        mst_put(slot, (vbobj)t);
        *ret = fot ? 5660 : fo1 ? 5652 : sub ? 492 : 5648;
        return 1;
    }
    if (!memcmp(p, mst_sig_cln, 16)) {         /* InitCleanupThunk(hHandle, pfnCleanup, VarPtr(aParams(0)), VarPtr(ret)) */
        vbobj *slot = mst_slot(v[3]);
        if (!slot) return 0;
        vbobj o = mst_new(&CLS_MSTCLEAN);
        if (o) { o->ext = (void *)(intptr_t)v[0]; ((mstclean *)o)->pfn = v[1]; }
        if (getenv("VBRT_TRACE")) { fprintf(stderr, "mst: cleanup of %d (%p)\n", v[0], (void *)o); fflush(stderr); }
        mst_put(slot, o);
        *ret = 256;
        return 1;
    }
    return 0;
}
/* the object of the program whose ObjPtr is v (the map's kind 5), or 0. 32-bit: the ObjPtr is the object's address,
   which an older entry of another kind (a variable that was there) may hold too - map_find found that one and took the
   object for an interface of COM (__vbaObjSetAddref of cAsyncSocket's pvToSocket in tls37t on Windows 7: a crash at
   0x138, Phase 50); the entry of kind 5 of that address first */
static vbobj objptr_obj(vb_i64 v)
{
    if (!v) return 0;
    if (sizeof(void *) == 4) {
        int j = map_hget((void *)(uintptr_t)(vb_u32)v, 5);
        if (j >= 0) return (vbobj)maps[j].real;
    }
    amap *m = map_find(v, 1);
    return m && m->kind == 5 && m->fake == v ? (vbobj)m->real : 0;
}
vbobj vb_objptr_obj(vb_i32 v) { return objptr_obj(v); }   /* (com.c vb_com_from_ret: Direct3D 11, Phase 58) */
static void obj_put_ptr(vbobj *d, vb_i32 v)
{
    if (!v) { *d = 0; return; }
    vbobj po = objptr_obj(v);
    if (po) *d = po;
#ifndef _WIN32
    else {
        vbobj w = lw_new(v);
        if (w) *d = w;
        /* memory of the program that is no object the runtime can call (SimplyVBUnit's ArrayProxy: ObjectPtr(.This)
           = VarPtr(.pVTable), a Release in the Type's VB6 layout only): the variable stays Nothing, no error */
        else if (map_find(v, 1)) *d = 0;
        else vb_raise(5);
    }
#else
    else if ((po = lw_new(v)) != 0) *d = po;   /* (a lightweight object the program made: Phase 62c) */
    else {
        /* an interface pointer of COM copied into an object variable (CopyMemory VarPtr(obj), VarPtr(pDisp), 4 of
           FtaGuy's LayeredImageSDK after IClassFactory::CreateInstance): the variable is that object of COM, with
           the reference that was copied, as VB6 (error 5 before); one of our own interfaces: our object */
        void *p = 0;
        amap *mm = map_find(v, 1);
        if (mm && mm->fake == v && mm->kind != 5) p = mm->real;
        else if (sizeof(void *) == 4) p = (void *)(uintptr_t)(vb_u32)v;
        if (!p || !com_ptr_like((vb_i64)(intptr_t)p)) { vb_raise(5); return; }
        extern void *vb_com_ccw_object(void *u);
        vbobj mine = (vbobj)vb_com_ccw_object(p);
        if (mine) { *d = mine; return; }        /* (no reference taken: the copy of a pointer, as before) */
        vbobj r = vb_com_from_unk(p);           /* (takes the copied reference; a statement temporary) */
        if (!r) { vb_raise(5); return; }
        vb_oaddref(r);
        *d = r;
    }
#endif
}
static __attribute__((unused)) void num_put(vb_i32 addr, vb_i32 v)   /* a 4-byte out parameter: a Long, or an object variable (its ObjPtr) */
{
    vb_dllarg a; memset(&a, 0, sizeof a); a.kind = VBD_INT; a.i = addr;
    args x = { &a, 1, 0 };
    vbobj *o = obj_slot(&x, 0);
    if (o) { obj_put_ptr(o, v); return; }
    vb_i32 *p = (vb_i32 *)vb_ptr_try(addr, 4);
    if (p) *p = v;
}
static int obj_copy(args *x, int di, int si)
{
    vbobj *d = obj_slot(x, di), *s = obj_slot(x, si);
    if (!d && !s) return 0;
    vb_i32 v = 0;
    if (s) v = *s ? vb_objptr(*s, 0) : 0;
    else { void *p = a_ptr(x, si, 4); if (p) memcpy(&v, p, 4); }
    if (d) obj_put_ptr(d, v);
    else { void *p = a_ptr(x, di, 4); if (p) memcpy(p, &v, 4); }
    return 1;
}
/* the SAFEARRAY pointer of an array variable, read and written with CopyMemory at its VarPtrArray / ArrPtr (wqweto's
 * pvArraySwap: the arrays of two variables swapped by their pointers - mdTlsThunks, Phase 37). Reading gives a number
 * that stands for the array as it is then (a copy of its descriptor, and a SAFEARRAY of VB6's layout at that number);
 * writing such a number makes the variable that array; writing 0 makes it empty, without freeing its memory when
 * another variable has that memory now (the last step of a swap with an empty array) */
typedef struct { vbarr a; unsigned char *blk; vb_i32 num; } amove;
static amove amv[64];
static int ramv;
static struct { char *data; const vbarr *owner; } amown[64];
static int ramown;
static amap *kind3_at(args *x, int i)
{
    if (i >= x->n || x->a[i].kind != VBD_INT || !x->a[i].i) return 0;
    vb_i64 at = x->a[i].i;
    if (sizeof(void *) == 4) { int j = map_hget((void *)(uintptr_t)at, 3); return j >= 0 ? &maps[j] : 0; }
    amap *m = map_find(at, 4);
    return m && m->kind == 3 && m->fake == at ? m : 0;
}
static vb_i32 amove_num(const vbarr *a)
{
    amove *e = &amv[ramv++ % 64];
    if (!e->blk && !(e->blk = (unsigned char *)calloc(1, 16 + 8 * 8))) return 0;
    e->a = *a;
    unsigned char *b = e->blk;
    memset(b, 0, 16 + 8 * 8);
    vb_i16 nd = (vb_i16)(a->nd > 8 ? 8 : a->nd);
    vb_i32 esz = a->esz, pv = a->data && a->n > 0 ? map_addr(a->data, a->n * a->esz) : 0;
    memcpy(b, &nd, 2); memcpy(b + 4, &esz, 4); memcpy(b + 12, &pv, 4);
    for (int i = 0; i < nd; i++) {
        vb_i32 cnt = a->ub[i] - a->lb[i] + 1, lo = a->lb[i];
        memcpy(b + 16 + 8 * (nd - 1 - i), &cnt, 4); memcpy(b + 20 + 8 * (nd - 1 - i), &lo, 4);
    }
    return e->num = map_addr(b, 16 + 8 * 8);
}
static amove *amove_find(vb_i32 v)
{
    if (!v) return 0;
    for (int k = 0; k < 64; k++) if (amv[k].blk && amv[k].num == v) return &amv[k];
    return 0;
}
static int arr_move(args *x, int di, int si, vb_i32 n)
{
    if (n != 4) return 0;
    amap *sm = kind3_at(x, si), *dm = kind3_at(x, di);
    if (!sm && !dm) return 0;
    vb_i32 v = 0;
    if (sm) { const vbarr *a = (const vbarr *)sm->real; if (a->nd > 0) v = amove_num(a); }
    else { void *s = a_ptr(x, si, 4); if (s) memcpy(&v, s, 4); }
    if (!dm) { void *d = a_ptr(x, di, 4); if (d) memcpy(d, &v, 4); return 1; }
    vbarr *b = (vbarr *)dm->real;
    amove *e = amove_find(v);
    if (e) {
        *b = e->a;
        if (b->data) { amown[ramown % 64].data = b->data; amown[ramown % 64].owner = b; ramown++; }
        return 1;
    }
    if (!v && b->data) {
        /* another variable has its memory now, or a number read from this array stands for it (the first step of a
           swap with an empty array: lTemp = its pointer, then the empty one's 0 written here) - not freed */
        int keep = 0;
        for (int k = 0; k < 64 && !keep; k++) if (amown[k].data == b->data && amown[k].owner != b) keep = 1;
        for (int k = 0; k < 64 && !keep; k++) if (amv[k].blk && amv[k].a.data == b->data) keep = 1;
        if (keep) {
            vb_i32 kind = b->kind, esz = b->esz; const vb_udt *u = b->udt;
            memset(b, 0, sizeof *b);
            b->kind = kind; b->esz = esz; b->udt = u;
            return 1;
        }
    }
    if (sm) { arr_from_sa(b, v); return 1; }
    return 0;                                   /* (arr_overlay) */
}
static int bstr_copy(args *x, int di, int si, vb_i32 n)   /* 1: done */
{
    if (n != 4) return 0;
    if (arr_move(x, di, si, n)) return 1;
    if (arr_overlay(x, di, si, n)) return 1;
    if (obj_copy(x, di, si)) return 1;
    vbs *ds = str_slot(x, di), *ss = str_slot(x, si);
    if (ds && ss) { *ds = *ss; return 1; }
    if (ds) {
        void *s = a_ptr(x, si, 4);
        vb_i32 v = 0;
        if (s) memcpy(&v, s, 4);
        str_put_ptr(ds, v);
        return 1;
    }
    if (ss) {
        void *d = a_ptr(x, di, 4);
        vb_i32 v = vb_strptr(*ss);
        if (d) memcpy(d, &v, 4);
        return 1;
    }
    return 0;
}
/* Windows: CopyMemory / GetMem4 / PutMem4 / __vbaCopyBytes of the real DLLs, when they would move the 4-byte BSTR
 * pointer of a String variable, are done here (the real procedure would copy only a part of LinBASIC's String) */
static int name_is(const char *a, const char *b)           /* the same name, without case */
{
    for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}
static vb_i32 wlen(const vb_wchar *w);
#ifdef _WIN32
static int vt6_read32(const char *entry, args *x);   /* (the vtable at ObjPtr: Phase 59) */
#endif
/* (Phase 62c) the blocks of CoTaskMemFree a callback of the program freed itself: a ByRef Type at such a block is not
   written back when the callback returns (Release -> Delete of SimplyVBUnit's lightweight enumerator: CoTaskMemFree
   VarPtr(This) - VB6 wrote This.UserEnum = Nothing into the block before; here the copy went back after the free) */
static vb_i32 cb_freed[8];
static int cb_nfreed;
static __attribute__((unused)) void cb_unfree(vb_i32 a) { for (int i = 0; i < 8; i++) if (cb_freed[i] == a) cb_freed[i] = 0; }
static __attribute__((unused)) int cb_was_freed(vb_i32 a)
{
    for (int i = 0; a && i < 8; i++) if (cb_freed[i] == a) { cb_freed[i] = 0; return 1; }
    return 0;
}
/* (Phase 62c) a Variant of the program an argument of a Declare stands for: ByRef (the buffer of call()) or its VarPtr */
static __attribute__((unused)) vbvar *wvar_at(args *x, int i)
{
    if (i >= x->n) return 0;
    if (x->a[i].kind == VBD_VAR) return (vbvar *)x->a[i].p;
    if (x->a[i].kind == VBD_PTR)
        for (int k = 0; k < cur_nvars; k++) if (cur_vars[k].buf == x->a[i].p) return cur_vars[k].v;
    if (x->a[i].kind == VBD_INT && x->a[i].i) {
        amap *m = map_find(x->a[i].i, 1);
        if (m && m->kind == 6 && m->fake == x->a[i].i) return (vbvar *)m->real;
    }
    return 0;
}
static __attribute__((unused)) int bstr_intercept(const char *entry, args *x)
{
    if (!entry) return 0;
    if (name_is(entry, "CoTaskMemFree") && x->n == 1 && x->a[0].kind == VBD_INT && x->a[0].i) {
        cb_freed[cb_nfreed++ & 7] = (vb_i32)x->a[0].i;     /* (and freed by the real one, below) */
    }
    /* (Phase 62c) VariantCopy / VariantCopyInd of two Variants of the program: the copy here, as on Linux - through
       oleaut32 an object came back as nothing (the VARIANT of the call gives back numbers and Strings only):
       SimplyVBUnit's IEnumVariant_Next (VariantCopyInd prgVar, This.UserEnum.Current) in a win32 program, error 424
       in For Each */
    if ((name_is(entry, "VariantCopy") || name_is(entry, "VariantCopyInd")) && x->n == 2) {
        vbvar *dv = wvar_at(x, 0), *sv = wvar_at(x, 1);
        if (dv && sv) { if (dv != sv) vb_vset(dv, *sv); return 1; }
    }
#ifdef _WIN32
    if (vt6_read32(entry, x)) return 1;
#endif
    if ((name_is(entry, "RtlMoveMemory") || name_is(entry, "CopyMemory") || name_is(entry, "MoveMemory") ||
         name_is(entry, "RtlCopyMemory")) && x->n == 3)
        return bstr_copy(x, 0, 1, (vb_i32)a_int(x, 2));
    if (name_is(entry, "__vbaCopyBytes") && x->n == 3) return bstr_copy(x, 1, 2, (vb_i32)a_int(x, 0));
    if (name_is(entry, "GetMem4") && x->n == 2) return bstr_copy(x, 1, 0, 4);
    if (name_is(entry, "PutMem4") && x->n == 2) {
        vbs *ds = str_slot(x, 0);
        if (ds) { str_put_ptr(ds, (vb_i32)a_int(x, 1)); return 1; }
    }
    /* RtlFreeUnicodeString of a UNICODE_STRING that RtlInitUnicodeString made over StrPtr(s) (fafalone's
       ucShellBrowse): with VB6 the buffer is a BSTR, not a block of the heap, and ntdll refuses it; ours is a block
       of another heap, which ntdll would free into its own - a crash. A String of the program: not freed */
    if (name_is(entry, "RtlFreeUnicodeString") && x->n == 1) {
        unsigned char *us = (unsigned char *)a_ptr(x, 0, 8);
        vb_i32 b = 0;
        if (us) memcpy(&b, us + 4, 4);
        if (us && sizeof(void *) == 4 && b && vb_ptr_try(b, 2)) { memset(us, 0, 8); return 1; }
        return 0;
    }
    /* SysReAllocString VarPtr(s), lpsz (the VB6 idiom for an LPWSTR of COM: fafalone's LPWSTRtoStr): the String
       variable gets a copy of the text; on Windows the variable is not a BSTR, so the real one must not touch it */
    if ((name_is(entry, "SysReAllocString") && x->n == 2) || (name_is(entry, "SysReAllocStringLen") && x->n == 3)) {
        vbs *ds = str_slot(x, 0);
        if (!ds) return 0;
        vb_i64 v = x->a[1].kind == VBD_INT ? x->a[1].i : 0;
        const vb_wchar *w = x->a[1].kind == VBD_PTR ? (const vb_wchar *)x->a[1].p : 0;
        if (v) { w = (const vb_wchar *)vb_ptr_try(v, 2); if (!w) w = (const vb_wchar *)(intptr_t)v; }   /* (a real one) */
        vb_i32 n = x->n == 3 ? (vb_i32)a_int(x, 2) : wlen(w);
        if (!w || n <= 0) { vb_sset(ds, vb_stmp(0)); return 1; }
        vb_sset(ds, vb_slit(w, n));
        return 1;
    }
    return 0;
}
static vb_i64 k_RtlMoveMemory(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 2);
    if (n <= 0) return 0;
    if (x->a[0].kind == VBD_INT && n == 8 && vb_ao_is_number(x->a[0].i)) {   /* a trampoline at an AddressOf (Phase 37) */
        static const unsigned char tr[5] = { 0x58, 0x59, 0x50, 0xFF, 0xE1 };
        const unsigned char *src = (const unsigned char *)a_ptr(x, 1, 8);
        static const unsigned char mt[8] = { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x00, 0xFF, 0xA0 };
        if (src && !memcmp(src, tr, 5)) vb_ao_tramp_set((vb_i32)x->a[0].i);
        else if (src && !memcmp(src, mt, 8)) vb_ao_tramp_mode((vb_i32)x->a[0].i, 2, -1);
        return 0;
    }
    if (x->a[0].kind == VBD_INT && n == 4 && vb_ao_is_number(x->a[0].i - 8)) {   /* ... the index of its method */
        const vb_i32 *src = (const vb_i32 *)a_ptr(x, 1, 4);
        if (src) vb_ao_tramp_mode((vb_i32)(x->a[0].i - 8), 0, *src / 4);
        return 0;
    }
    if (var_word(x, 0, 1, n)) return 0;
    if (var_put_word(x, n)) return 0;
    if (bstr_copy(x, 0, 1, n)) return 0;
    void *d = a_ptr(x, 0, n), *s = a_ptr(x, 1, n);
    if (d && s) memmove(d, s, (size_t)n);
    return 0;
}
static vb_i64 k_RtlZeroMemory(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 1);
    void *d = n > 0 ? a_ptr(x, 0, n) : 0;
    if (d) memset(d, 0, (size_t)n);
    return 0;
}
/* RtlFillMemory(Destination, Length, Fill) (FillMemory of wqweto's mdTlsThunks) */
static vb_i64 k_RtlFillMemory(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 1);
    void *d = n > 0 ? a_ptr(x, 0, n) : 0;
    if (d) memset(d, (int)(a_int(x, 2) & 0xFF), (size_t)n);
    return 0;
}
static vb_i64 k_GetCurrentProcessId(args *x) { (void)x; return (vb_i64)getpid(); }
static vb_i64 k_MulDiv(args *x)
{
    vb_i64 a = (vb_i32)a_int(x, 0), b = (vb_i32)a_int(x, 1), c = (vb_i32)a_int(x, 2);
    if (c == 0) return -1;
    vb_i64 p = a * b;
    int neg = (p < 0) != (c < 0);
    vb_i64 ap = p < 0 ? -p : p, ac = c < 0 ? -c : c;
    vb_i64 q = (ap * 2 + ac) / (ac * 2);       /* round half away from zero */
    if (q > 0x7FFFFFFF) return -1;
    return neg ? -q : q;
}
static vb_i64 k_GetLastError(args *x) { (void)x; return emu_lasterr; }
static vb_i64 k_SetLastError(args *x) { emu_lasterr = (vb_i32)a_int(x, 0); return 0; }

/* ---------------------------------------------------------------- oleaut32: BSTR */
static vb_i64 bstr_ret(char *p) { return p ? (vb_i64)vb_varptr(p, bstr_len(p) + 2) : 0; }
/* a BSTR argument: a ByVal String (its ANSI BSTR) or the number of one */
static char *a_bstr(args *x, int i)
{
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_STR) return x->ansi[i];
    if (a->kind == VBD_INT && a->i) return (char *)ptr_arg(a->i, 1);
    if (a->kind == VBD_PTR) return (char *)a->p;
    return 0;
}
static const vb_wchar *a_wstr(args *x, int i, vb_i32 n)
{
    if (i >= x->n) return 0;
    vb_dllarg *a = &x->a[i];
    if (a->kind == VBD_INT) return a->i ? (const vb_wchar *)vb_ptr_resolve(a->i, n * 2 > 2 ? n * 2 : 2) : 0;
    if (a->kind == VBD_PTR) return (const vb_wchar *)a->p;
    if (a->kind == VBD_STR) return (const vb_wchar *)x->ansi[i];
    return 0;
}
static vb_i32 wlen(const vb_wchar *w) { vb_i32 n = 0; if (w) while (w[n]) n++; return n; }
static vb_i64 o_SysAllocString(args *x)
{
    const vb_wchar *w = a_wstr(x, 0, 1);
    return w ? bstr_ret(bstr_new(w, wlen(w) * 2)) : 0;
}
static vb_i64 o_SysAllocStringLen(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 1);
    if (n < 0) return 0;
    return bstr_ret(bstr_new(a_wstr(x, 0, n), n * 2));
}
static vb_i64 o_SysAllocStringByteLen(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 1);
    if (n < 0) return 0;
    const char *s = a_str(x, 0);
    if (s && x->a[0].kind == VBD_STR && bstr_len(s) + 1 < n) {     /* (no reading past the copy) */
        char *p = bstr_new(0, n);
        if (p) memcpy(p, s, (size_t)bstr_len(s) + 1);
        return bstr_ret(p);
    }
    return bstr_ret(bstr_new(s, n));
}
static vb_i64 o_SysStringLen(args *x) { char *p = a_bstr(x, 0); return p ? bstr_len(p) / 2 : 0; }
static vb_i64 o_SysStringByteLen(args *x) { char *p = a_bstr(x, 0); return p ? bstr_len(p) : 0; }
static vb_i64 o_SysFreeString(args *x)
{
    if (x->n && x->a[0].kind != VBD_STR) { char *p = a_bstr(x, 0); if (p && bstr_ours(p)) bstr_free(p); }
    return 0;
}
/* a BSTR* (a ByRef String): the number of the BSTR in a Long (VarPtr-like) */
static void bstr_replace(vb_i32 *pp, char *n)
{
    char *o = *pp ? (char *)vb_ptr_resolve(*pp, 1) : 0;
    if (o && bstr_ours(o)) bstr_free(o);
    *pp = (vb_i32)bstr_ret(n);
}
/* SysReAllocString VarPtr(s), lpsz (fafalone's LPWSTRtoStr; VarPtr of a String variable, not the number of a BSTR):
   the String variable gets a copy of the text, as bstr_intercept does on Windows */
static int sysrealloc_var(args *x, int withlen)
{
    vbs *ds = str_slot(x, 0);
    if (!ds) return 0;
    const vb_wchar *w = a_wstr(x, 1, 1);
    vb_i32 n = withlen ? (vb_i32)a_int(x, 2) : wlen(w);
    if (withlen && n > 0) w = a_wstr(x, 1, n);
    if (!w || n <= 0) vb_sset(ds, vb_stmp(0));
    else vb_sset(ds, vb_slit(w, n));
    return 1;
}
static vb_i64 o_SysReAllocString(args *x)
{
    if (sysrealloc_var(x, 0)) return 1;
    vb_i32 *pp = (vb_i32 *)a_ptr(x, 0, 4);
    if (!pp) return 0;
    const vb_wchar *w = a_wstr(x, 1, 1);
    bstr_replace(pp, w ? bstr_new(w, wlen(w) * 2) : 0);
    return 1;
}
static vb_i64 o_SysReAllocStringLen(args *x)
{
    if (x->n > 2 && sysrealloc_var(x, 1)) return 1;
    vb_i32 *pp = (vb_i32 *)a_ptr(x, 0, 4);
    vb_i32 n = (vb_i32)a_int(x, 2);
    if (!pp || n < 0) return 0;
    bstr_replace(pp, bstr_new(a_wstr(x, 1, n), n * 2));
    return 1;
}
static vb_i64 k_Beep(args *x) { (void)x; vb_beep(); return 1; }
static vb_i64 k_QueryPerformanceFrequency(args *x)
{
    vb_cy *p = (vb_cy *)a_ptr(x, 0, 8);
    if (p) *p = 1000000;                        /* (Currency holds the 64-bit count / 10000) */
    return 1;
}
static vb_i64 k_QueryPerformanceCounter(args *x)
{
    vb_cy *p = (vb_cy *)a_ptr(x, 0, 8);
#ifndef _WIN32
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    if (p) *p = (vb_i64)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
#endif
    return 1;
}
static vb_i64 put_name(args *x, const char *v)
{
    char *buf = a_str(x, 0);
    vb_i32 *size = (vb_i32 *)a_ptr(x, 1, 4);
    size_t n = strlen(v);
    if (!buf || !size || (vb_i32)n + 1 > *size) { if (size) *size = (vb_i32)n + 1; return 0; }
    memcpy(buf, v, n + 1);
    *size = (vb_i32)n;
    return 1;
}
/* GetCurrencyFormatA(Locale, dwFlags, lpValue, lpFormat, lpCurrencyStr, cchCurrency): the number in lpValue
 * ("1234.5", "." as the separator) as FormatCurrency writes it in the program's locale */
static vb_i64 k_GetCurrencyFormatA(args *x)
{
    const char *v = a_str(x, 2);
    if (!v) return seterr(87, 0);
    vb_i32 m = vb_mark();
    vbs r = vb_formatnumber(vb_v_d(vb_val(vb_sfromutf8(v))), -1, -2, -2, -2, 1);
    int tn = 0;
    char *t = vb_stoansi(r, &tn);
    vb_i32 n = (vb_i32)tn, cch = (vb_i32)a_int(x, 5);
    vb_i64 ret = n + 1;
    if (cch > 0) {
        char *buf = a_str(x, 4);
        if (!buf || cch < n + 1) ret = seterr(122, 0);   /* ERROR_INSUFFICIENT_BUFFER */
        else memcpy(buf, t, (size_t)n + 1);
    }
    vb_release(m);
    return ret;
}
static vb_i64 k_GetComputerNameA(args *x)
{
    char h[256] = "localhost";
#ifndef _WIN32
    gethostname(h, sizeof h - 1);
#endif
    return put_name(x, h);
}
static vb_i64 a_GetUserNameA(args *x)
{
    const char *u = getenv("USER");
    return put_name(x, u ? u : "user");
}
static vb_i64 k_GetTempPathA(args *x)
{
    vb_i64 size = a_int(x, 0);
    char *buf = a_str(x, 1);
    const char *t = getenv("TMPDIR");
    char v[512];
    snprintf(v, sizeof v, "%s/", t && *t ? t : "/tmp");
    size_t n = strlen(v);
    if ((vb_i64)n + 1 > size || !buf) return (vb_i64)n + 1;
    memcpy(buf, v, n + 1);
    return (vb_i64)n;
}

#ifndef _WIN32
/* sndPlaySound / PlaySound (winmm): a .wav file, or one in memory (SND_MEMORY: LoadResData), played
 * by the sound player of the desktop (paplay of PulseAudio/PipeWire, pw-play, aplay of ALSA) */
enum { SND_ASYNC = 1, SND_NODEFAULT = 2, SND_MEMORY = 4, SND_LOOP = 8, SND_NOSTOP = 0x10, SND_PURGE = 0x40,
       SND_ALIAS = 0x10000, SND_FILENAME = 0x20000, SND_RESOURCE = 0x40004 };
static pid_t snd_pid;
static char snd_tmp[512];

static int snd_busy(void)
{
    if (snd_pid > 0 && waitpid(snd_pid, 0, WNOHANG) == snd_pid) snd_pid = 0;
    return snd_pid > 0;
}
static void snd_stop(void)
{
    if (snd_busy()) { kill(snd_pid, SIGTERM); waitpid(snd_pid, 0, 0); }
    snd_pid = 0;
}
static int snd_play(const char *file, int async)
{
    pid_t pid = fork();
    if (pid < 0) return 0;
    if (pid == 0) {
        int nul = open("/dev/null", O_RDWR);
        if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); }
        execlp("paplay", "paplay", file, (char *)0);
        execlp("pw-play", "pw-play", file, (char *)0);
        execlp("aplay", "aplay", "-q", file, (char *)0);
        _exit(127);
    }
    snd_pid = pid;
    if (!async) { int st = 0; waitpid(pid, &st, 0); snd_pid = 0; return WIFEXITED(st) && WEXITSTATUS(st) == 0; }
    return 1;
}
static vb_i64 snd_common(args *x, int flags)
{
    if (flags & SND_NOSTOP && snd_busy()) return 0;
    snd_stop();
    if (flags & SND_PURGE) return 1;
    const char *file = 0;
    if (flags & SND_MEMORY) {
        const unsigned char *h = (const unsigned char *)a_ptr(x, 0, 12);
        if (!h || memcmp(h, "RIFF", 4)) return 0;
        vb_i32 n = (vb_i32)(h[4] | h[5] << 8 | h[6] << 16 | (vb_u32)h[7] << 24) + 8;
        const unsigned char *d = (const unsigned char *)a_ptr(x, 0, n);
        if (!d) return 0;
        const char *t = getenv("TMPDIR");
        snprintf(snd_tmp, sizeof snd_tmp, "%s/vbrt-sound-%d.wav", t && *t ? t : "/tmp", (int)getpid());
        FILE *f = fopen(snd_tmp, "wb");
        if (!f) return 0;
        fwrite(d, 1, (size_t)n, f);
        fclose(f);
        file = snd_tmp;
    } else {
        char *name = a_str(x, 0);
        if (!name || !*name) return 1;          /* sndPlaySound vbNullString: stop */
        static char path[1024];
        snprintf(path, sizeof path, "%s", name);
        for (char *q = path; *q; q++) if (*q == '\\') *q = '/';
        if (access(path, R_OK) != 0) {         /* a system sound (SystemStart ...): the beep */
            if (!(flags & SND_NODEFAULT)) vb_beep();
            return 0;
        }
        file = path;
    }
    return snd_play(file, flags & SND_ASYNC);
}
static vb_i64 w_sndPlaySoundA(args *x) { return snd_common(x, (int)a_int(x, 1)); }
static vb_i64 w_PlaySoundA(args *x) { return snd_common(x, (int)a_int(x, 2)); }
#endif

#ifndef _WIN32
/* ---------------------------------------------------------------- the Windows folder and .ini files
 * GetWindowsDirectory is ~/.local/share/linbasic-studio/windows (system32 under it): the place of
 * WIN.INI and of the .ini files that programs name without a folder, as on Windows */
#include <sys/sysinfo.h>
#include <sys/stat.h>
static const char *win_dir(int system)
{
    static char d[600], sd[640];
    if (!d[0]) {
        const char *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME");
        if (x && *x) snprintf(d, sizeof d, "%s/linbasic-studio/windows", x);
        else snprintf(d, sizeof d, "%s/.local/share/linbasic-studio/windows", h ? h : "/tmp");
        snprintf(sd, sizeof sd, "%s/system32", d);
        for (char *p = sd + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(sd, 0777); *p = '/'; }
        mkdir(sd, 0777);
    }
    return system ? sd : d;
}
static vb_i64 put_dir(args *x, const char *v)
{
    char *buf = a_str(x, 0);
    vb_i64 size = a_int(x, 1);
    size_t n = strlen(v);
    if ((vb_i64)n + 1 > size || !buf) return (vb_i64)n + 1;
    memcpy(buf, v, n + 1);
    return (vb_i64)n;
}
static vb_i64 k_GetWindowsDirectoryA(args *x) { return put_dir(x, win_dir(0)); }
static vb_i64 k_GetSystemDirectoryA(args *x) { return put_dir(x, win_dir(1)); }
static vb_i64 put_dirw(args *x, const char *v)  /* the W ones: StrPtr(s) of a String of MAX_PATH characters */
{
    vb_dllarg *a = x->n ? &x->a[0] : 0;
    vb_i64 size = a_int(x, 1);
    size_t n = strlen(v);
    vb_wchar *w = !a ? 0 : a->kind == VBD_PTR ? (vb_wchar *)a->p
                : a->i ? (vb_wchar *)vb_ptr_resolve(a->i, (vb_i32)((n + 1) * 2)) : 0;
    if ((vb_i64)n + 1 > size || !w) return (vb_i64)n + 1;
    for (size_t i = 0; i <= n; i++) w[i] = (vb_wchar)(unsigned char)v[i];
    return (vb_i64)n;
}
static vb_i64 k_GetWindowsDirectoryW(args *x) { return put_dirw(x, win_dir(0)); }
static vb_i64 k_GetSystemDirectoryW(args *x) { return put_dirw(x, win_dir(1)); }

/* the file of a profile call: a name alone is in the Windows folder; C:\x\y.ini is y.ini there too */
static void ini_path(const char *name, char *out, size_t cap)
{
    if (!name || !*name) name = "win.ini";
    char n[1024]; snprintf(n, sizeof n, "%s", name);
    for (char *p = n; *p; p++) if (*p == '\\') *p = '/';
    if (n[0] == '/') { snprintf(out, cap, "%s", n); return; }
    const char *b = (isalpha((unsigned char)n[0]) && n[1] == ':') ? (strrchr(n, '/') ? strrchr(n, '/') + 1 : n + 2) : n;
    if (b == n && strchr(n, '/')) { snprintf(out, cap, "%s", n); return; }   /* relative to the current folder */
    char low[1024]; snprintf(low, sizeof low, "%s", b);
    snprintf(out, cap, "%s/%s", win_dir(0), low);
    /* WIN.INI and win.ini are the same file */
    char dir[700]; snprintf(dir, sizeof dir, "%s", win_dir(0));
    DIR *dh = opendir(dir);
    if (dh) {
        struct dirent *e;
        while ((e = readdir(dh))) if (!strcasecmp(e->d_name, low)) { snprintf(out, cap, "%s/%s", dir, e->d_name); break; }
        closedir(dh);
    }
}
static vb_i64 profile_string(args *x, int first, const char *file)
{
    const char *sec = a_str(x, first), *key = a_str(x, first + 1), *def = a_str(x, first + 2);
    char *buf = a_str(x, first + 3);
    vb_i64 size = a_int(x, first + 4);
    if (!buf || size <= 0) return 0;
    char path[1200]; ini_path(file, path, sizeof path);
    int n = vb_ini_read(path, sec, key, buf, (int)size);
    if (n < 0) {                                /* the default, without its blanks at the end */
        snprintf(buf, (size_t)size, "%s", def ? def : "");
        n = (int)strlen(buf);
        while (n && buf[n - 1] == ' ') buf[--n] = 0;
    }
    return n;
}
static vb_i64 k_GetPrivateProfileStringA(args *x) { return profile_string(x, 0, a_str(x, 5)); }
static vb_i64 k_GetProfileStringA(args *x) { return profile_string(x, 0, "win.ini"); }
static vb_i64 profile_int(args *x, const char *file)
{
    char path[1200], v[64]; ini_path(file, path, sizeof path);
    const char *sec = a_str(x, 0), *key = a_str(x, 1);
    if (!sec || !key || vb_ini_read(path, sec, key, v, sizeof v) < 0) return a_int(x, 2);
    return (vb_i64)(vb_i32)strtol(v, 0, 10);
}
static vb_i64 k_GetPrivateProfileIntA(args *x) { return profile_int(x, a_str(x, 3)); }
static vb_i64 k_GetProfileIntA(args *x) { return profile_int(x, "win.ini"); }
static vb_i64 profile_write(args *x, const char *file)
{
    char path[1200]; ini_path(file, path, sizeof path);
    const char *sec = a_str(x, 0);
    if (!sec) return 0;
    return vb_ini_write(path, sec, a_str(x, 1), a_str(x, 2));
}
static vb_i64 k_WritePrivateProfileStringA(args *x) { return profile_write(x, a_str(x, 3)); }
static vb_i64 k_WriteProfileStringA(args *x) { return profile_write(x, "win.ini"); }

/* GetSystemInfo, GlobalMemoryStatus, GetVersionEx: the structures of Windows, filled from Linux */
static void put32(unsigned char *p, vb_u32 v) { memcpy(p, &v, 4); }
static vb_i64 k_GetSystemInfo(args *x)
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 36);
    if (!p) return 0;
    memset(p, 0, 36);
    long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    put32(p + 0, 0);                            /* PROCESSOR_ARCHITECTURE_INTEL */
    put32(p + 4, (vb_u32)sysconf(_SC_PAGESIZE));
    put32(p + 8, 0x10000); put32(p + 12, 0x7FFEFFFF);
    put32(p + 16, cpus >= 32 ? 0xFFFFFFFFu : (1u << cpus) - 1);
    put32(p + 20, (vb_u32)cpus);
    put32(p + 24, 586);                         /* PROCESSOR_INTEL_PENTIUM */
    put32(p + 28, 0x10000);
    p[32] = 6; p[34] = 0;                       /* wProcessorLevel 6 */
    return 0;
}
static vb_i64 k_GlobalMemoryStatus(args *x)
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 32);
    struct sysinfo si;
    if (!p || sysinfo(&si) != 0) return 0;
    double u = si.mem_unit;
    double total = si.totalram * u, avail = (si.freeram + si.bufferram) * u;
    double swt = si.totalswap * u, swf = si.freeswap * u;
    vb_u32 cap = 0x7FFFFFFFu;                   /* a 32-bit program (not large-address aware) sees 2 GB at most */
    put32(p, 32);
    put32(p + 4, (vb_u32)(total > 0 ? 100 - 100 * avail / total : 0));
    put32(p + 8, total > cap ? cap : (vb_u32)total); put32(p + 12, avail > cap ? cap : (vb_u32)avail);
    put32(p + 16, total + swt > cap ? cap : (vb_u32)(total + swt)); put32(p + 20, avail + swf > cap ? cap : (vb_u32)(avail + swf));
    put32(p + 24, 0x7FFE0000u); put32(p + 28, 0x7FF00000u);
    return 0;
}
static void put64(unsigned char *p, unsigned long long v) { memcpy(p, &v, 8); }
static vb_i64 k_GlobalMemoryStatusEx(args *x)   /* MEMORYSTATUSEX: 64 bytes, the sizes in 64 bits (no 2 GB cap) */
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 64);
    struct sysinfo si;
    if (!p || sysinfo(&si) != 0) return 0;
    unsigned long long u = si.mem_unit, total = si.totalram * u, avail = (si.freeram + si.bufferram) * u;
    put32(p + 4, (vb_u32)(total ? 100 - 100 * avail / total : 0));
    put64(p + 8, total); put64(p + 16, avail);
    put64(p + 24, total + si.totalswap * u); put64(p + 32, avail + si.freeswap * u);
    put64(p + 40, 0x7FFE0000ull); put64(p + 48, 0x7FF00000ull); put64(p + 56, 0);
    return 1;
}
static vb_i64 k_InitCritSecSpin(args *x) { (void)x; return 1; }   /* InitializeCriticalSectionAndSpinCount: TRUE */
static vb_i64 k_GetVersionExA(args *x)
{
    unsigned char *p = (unsigned char *)a_ptr(x, 0, 148);
    if (!p) return 0;
    put32(p + 4, 6); put32(p + 8, 1); put32(p + 12, 7601); put32(p + 16, 2);   /* Windows NT 6.1 (7) */
    memset(p + 20, 0, 128);
    strcpy((char *)p + 20, "Service Pack 1");
    return 1;
}
static vb_i64 w_waveOutGetNumDevs(args *x) { (void)x; return 1; }

/* MCI (mci.c): the commands and the strings are ANSI in the program, UTF-8 in the MCI */
static char *ansi_utf8(const char *a)
{
    vbs s = vb_sfromansi(a ? a : "", a ? (int)strlen(a) : 0);
    return strdup(vb_stoutf8(s));
}
static vb_i64 put_ansi(const char *u, char *buf, vb_i64 n)
{
    int an = 0;
    char *a = vb_stoansi(vb_sfromutf8(u), &an);
    if (!buf || n <= 0) return 0;
    if (an >= n) { memcpy(buf, a, (size_t)n - 1); buf[n - 1] = 0; return 268; }   /* MCIERR_PARAM_OVERFLOW */
    memcpy(buf, a, (size_t)an + 1);
    return 0;
}
static vb_i64 m_mciSendStringA(args *x)
{
    vb_i32 mk = vb_mark();
    char *cmd = ansi_utf8(a_str(x, 0)), r[2048];
    vb_i64 e = vb_mci_send_hwnd(cmd, r, sizeof r, 0, 0, a_int(x, 3));
    free(cmd);
    vb_i64 o = put_ansi(r, a_str(x, 1), a_int(x, 2));
    vb_release(mk);
    return e ? e : o;
}
static vb_i64 m_mciGetErrorStringA(args *x)
{
    vb_i32 mk = vb_mark();
    char t[1024];
    int ok = vb_mci_error_text((vb_i32)a_int(x, 0), t, sizeof t);
    if (ok) put_ansi(t, a_str(x, 1), a_int(x, 2));
    else { char *b = a_str(x, 1); if (b && a_int(x, 2) > 0) b[0] = 0; }
    vb_release(mk);
    return ok;
}
static vb_i64 m_mciGetDeviceIDA(args *x)
{
    vb_i32 mk = vb_mark();
    char *n = ansi_utf8(a_str(x, 0));
    vb_i64 r = vb_mci_device_id(n);
    free(n);
    vb_release(mk);
    return r;
}
static vb_i64 m_mciExecute(args *x)
{
    vb_i32 mk = vb_mark();
    char *cmd = ansi_utf8(a_str(x, 0)), r[2048];
    vb_i32 e = vb_mci_send(cmd, r, sizeof r, 0, 0);
    free(cmd);
    if (e) { char t[1024]; vb_mci_error_text(e, t, sizeof t); vb_msgbox(vb_sfromutf8(t), 16, vb_sfromutf8("MCI")); }
    vb_release(mk);
    return e == 0;
}
#endif

#if !defined(_WIN32) || defined(_WIN64)
/* ---------------------------------------------------------------- the vtable of VB6 on Linux (Phase 20.19.3)
 * cgen vt6_code (64): the slots of a form / user control / class (its members in VB6's order). At ObjPtr the program
 * reads the address of a vtable (CopyMemory nAddr, ByVal ObjPtr(Me), 4); at its +&H6F8 / +&H7A4 (a form, a user
 * control) or +&H1C (a class, Phase 59: after IUnknown's and IDispatch's seven) the slots, each the number of 8 bytes
 * that begin with &HE9 (jmp, the signature GetAddressOfEx / zProbe look for), a 0 after the last and room after it
 * (a program reads more than there is, as in VB6's memory). The runtime calls the procedure of a slot itself when a
 * thunk of Paul Caton / LaVolpe or of wqweto would, or DispCallFunc (vb_vt6_invoke, vt6_call). 64-bit Windows the
 * same (Phase 59): its ObjPtr is a number of the map too. */
typedef struct { const vb_class *cls; vb_i32 cell; vb_i32 vtnum, code; int n; const vb_cbfn64 *fns; } vt6l;
static vt6l *vt6s;
static int nvt6;
#define VT6_IUNK 7                              /* (cells after the n slots: IUnknown's three, IDispatch's four) */
void vb_vt6_register(const vb_class *c, const vb_cbfn64 *fns, const unsigned char *na, int n, int uctl)
{
    (void)na;
    int off = uctl == 3 ? 0x1C : uctl == 2 ? 0x710 : uctl ? 0x7A4 : 0x6F8;   /* (2: a property page, 3: a class) */
    size_t vsz = (size_t)off + 4 * (size_t)(n + 1) + 512;
    unsigned char *vt = (unsigned char *)calloc(1, vsz);
    unsigned char *code = (unsigned char *)calloc(1, 8 * (size_t)(n + VT6_IUNK) + 16);
    if (!vt || !code) return;
    vb_i32 vtn = vb_varptr(vt, (vb_i32)vsz), cn = vb_varptr(code, 8 * (n + VT6_IUNK));
    for (int i = 0; i < n + VT6_IUNK; i++) {
        code[8 * i] = 0xE9; code[8 * i + 5] = code[8 * i + 6] = code[8 * i + 7] = 0xCC;
        vb_i32 e = cn + 8 * i;
        if (i < n) memcpy(vt + off + 4 * i, &e, 4);
        else if (i - n < 3 || uctl == 3) memcpy(vt + 4 * (i - n), &e, 4);   /* (slots 0-2: IUnknown's QueryInterface,
                                                                           AddRef, Release; a class: 3-6 IDispatch's) */
    }
    vt6s = realloc(vt6s, (size_t)(nvt6 + 1) * sizeof *vt6s);
    vt6s[nvt6].cls = c; vt6s[nvt6].cell = vtn; vt6s[nvt6].vtnum = vtn; vt6s[nvt6].code = cn; vt6s[nvt6].n = n; vt6s[nvt6].fns = fns;
    nvt6++;
}
static const vt6l *vt6_of_cls(const vb_class *c)
{
    for (int i = 0; i < nvt6; i++) if (vt6s[i].cls == c) return &vt6s[i];
    return 0;
}
static void *vt6_cell(vb_i64 addr)
{
    if (!nvt6 || !addr) return 0;
    amap *m = map_find(addr, 1);
    if (!m || m->kind != 5 || m->fake != addr) return 0;
    vbobj o = (vbobj)m->real;
    for (int i = 0; i < nvt6; i++) if (vt6s[i].cls == o->cls) return &vt6s[i].cell;
    return 0;
}
static const vt6l *vt6_of_code(vb_i32 num, int *slot)
{
    for (int i = 0; i < nvt6; i++)
        if (num >= vt6s[i].code && num < vt6s[i].code + 8 * vt6s[i].n && !((num - vt6s[i].code) & 7)) {
            *slot = (num - vt6s[i].code) / 8;
            return &vt6s[i];
        }
    return 0;
}
/* a cell of IUnknown / IDispatch of the vtable of a class (Phase 59): its index 0-6, or -1 */
static int vt6_iunk_of(vb_i32 num, const vt6l **pv)
{
    for (int i = 0; i < nvt6; i++) {
        vb_i32 b = vt6s[i].code + 8 * vt6s[i].n;
        if (num >= b && num < b + 8 * VT6_IUNK && !((num - b) & 7)) { *pv = &vt6s[i]; return (num - b) / 8; }
    }
    return -1;
}
#endif

/* ---------------------------------------------------------------- VB6's vtable of the program's objects (Phase 59)
 * cgen gives each class / form / user control the slots of its vtable in VB6's order (vt6_slots: oracle
 * VB-TESTS/DEV-59/vt59) with the member of each ("m:name", "g:", "l:", "s:"), the words of VB6's stack it takes
 * (vt6_code: i d D c C s v V o p x) and the offset of a variable's field. Then:
 *  - wqweto's InitAddressOfMethod (mst_call): a member called on its object gives the slot of that member, as the
 *    thunk reads it from the vtable at ObjPtr (vb_mst_member) - on 32-bit Windows a real procedure of VB6's
 *    convention (the real thunks call it), elsewhere the number of its cell (the runtime calls it: vb_vt6_invoke);
 *  - DispCallFunc(ObjPtr(o), slot * 4, CC_STDCALL, ...) and DispCallFunc(0, <a slot's address>, ..., ObjPtr(o), ...):
 *    the member, its error as VB6's HRESULT (vt6_dispcall);
 *  - CopyMemory / GetMem4 of the 4 bytes at ObjPtr: the vtable (Linux, 64-bit Windows: vt6_cell; 32-bit Windows: the
 *    runtime's vtable of real procedures - vb_vt6_class32 - for a class; a form's is after its class, Phase 20.17). */
typedef struct { const vb_class *cls; void *const *vt32; const void *fns; const char *const *names, *const *sigs;
                 const int *offs; int n, base; } vt6info;
static vt6info *vt6i;
static int nvt6i;
void vb_vt6_info(const vb_class *c, void *const *vt, const void *fns, const char *const *names, const char *const *sigs,
                 const int *offs, int n, int base)
{
    vt6info *p = (vt6info *)realloc(vt6i, (size_t)(nvt6i + 1) * sizeof *vt6i);
    if (!p) return;
    vt6i = p;
    vt6info *v = &vt6i[nvt6i++];
    v->cls = c; v->vt32 = vt; v->fns = fns; v->names = names; v->sigs = sigs; v->offs = offs; v->n = n; v->base = base;
}
static const vt6info *vt6i_of(const vb_class *c)
{
    for (int i = 0; i < nvt6i; i++) if (vt6i[i].cls == c) return &vt6i[i];
    return 0;
}
static int vt6i_slot(const vt6info *v, const char *name, char kind)
{
    for (int i = 0; i < v->n; i++)
        if (v->names[i][0] == kind && v->names[i][1] == ':' && !strcmp(v->names[i] + 2, name)) return i;
    return -1;
}
/* the address (32-bit Windows) or the number (else) of slot i of the vtable of class c, 0 if none */
static vb_i32 vt6_slot_addr(const vb_class *c, const vt6info *v, int i)
{
    if (i < 0 || i >= v->n) return 0;
#if defined(_WIN32) && !defined(_WIN64)
    (void)c;
    return v->vt32 ? (vb_i32)(intptr_t)v->vt32[i] : 0;
#else
    const vt6l *l = vt6_of_cls(c);
    return l && i < l->n ? l->code + 8 * i : 0;
#endif
}
/* the class and slot of a slot's address / number, or 0 */
static const vt6info *vt6_slot_of(vb_i64 pfn, int *slot)
{
#if defined(_WIN32) && !defined(_WIN64)
    for (int k = 0; k < nvt6i; k++)
        for (int i = 0; vt6i[k].vt32 && i < vt6i[k].n; i++)
            if ((vb_i64)(intptr_t)vt6i[k].vt32[i] == pfn) { *slot = i; return &vt6i[k]; }
    return 0;
#else
    const vt6l *l = pfn >= 0 && pfn <= 0x7FFFFFFF ? vt6_of_code((vb_i32)pfn, slot) : 0;
    return l ? vt6i_of(l->cls) : 0;
#endif
}
vb_i32 vb_mst_member(vbobj o, const char *name)
{
    vbobj t = o ? (vbobj)o->ext : 0;
    if (!t || !t->cls) return 0;
    const vt6info *v = vt6i_of(t->cls);
    if (v) {
        int i = vt6i_slot(v, name, 'm');
        if (i < 0) i = vt6i_slot(v, name, 'g');
        vb_i32 a = vt6_slot_addr(t->cls, v, i);
        if (a) return a;
    }
    if (!t->cls->members) return 0;             /* (a class of no slots: a number that calls the member, Phase 36) */
    for (vb_i32 i = 0; i < t->cls->nmembers; i++)
        if ((t->cls->members[i].kind & (VBM_METHOD | VBM_GET)) && !strcmp(t->cls->members[i].name, name))
            return vb_addressof_method_n(t, t->cls->members[i].fn, t->cls->members[i].nparams,
                                         t->cls->members[i].rvt != 24);
    return 0;
}
/* a Public variable read on InitAddressOfMethod's object (p.A): the address of the slot of its Get, in a copy of the
   fields of the class (object.c vb_ofields) */
void *vb_mst_fields(vbobj o, void *dummy)
{
    vbobj t = o ? (vbobj)o->ext : 0;
    static char *buf; static size_t cap;
    if (!t || !t->cls || t->cls->size <= 0) return dummy;
    size_t sz = (size_t)t->cls->size + 16;
    if (sz > cap) { char *b = (char *)realloc(buf, sz); if (!b) return dummy; buf = b; cap = sz; }
    memset(buf, 0, sz);
    const vt6info *v = vt6i_of(t->cls);
    for (int i = 0; v && v->offs && i < v->n; i++)
        if (v->offs[i] >= 0 && v->names[i][0] == 'g' && (size_t)v->offs[i] + 4 <= sz) {
            vb_i32 a = vt6_slot_addr(t->cls, v, i);
            memcpy(buf + v->offs[i], &a, 4);
        }
    return buf;
}
/* the error of a slot's procedure as VB6's HRESULT (0x800A0000 | number); Err keeps it, as after VB6's call */
vb_i32 vb_vt6_hr(void)
{
    if (!vb_errpend) return 0;
    vb_i32 num = vb_err_number_pending();
    vb_err_take(0);
    return num > 0 && num < 65536 ? (vb_i32)(0x800A0000u | (vb_u32)num) : num;
}
#if defined(_WIN32) && !defined(_WIN64)
typedef vb_i32 vt6w;                            /* (a word of the stack: 32-bit Windows' own) */
#else
typedef vb_i64 vt6w;
#endif
/* call slot i of v on o with the words a[1..nw] (a[0]: the object); the procedure's HRESULT */
static vb_i32 vt6_run(const vt6info *v, int i, vbobj o, vt6w *a, int nw)
{
    a[0] = (vt6w)(intptr_t)o;
#if defined(_WIN32) && !defined(_WIN64)
    const vb_cbfn *f = (const vb_cbfn *)v->fns;
#else
    const vb_cbfn64 *f = (const vb_cbfn64 *)v->fns;
#endif
    if (!f || !f[i]) return (vb_i32)0x80004001;
    vb_oaddref(o);                              /* (the object lives while its method runs, as VB6's call) */
    vb_i32 hr = f[i](1 + nw, a);
    vb_orelease(o);
    return hr;
}
/* IUnknown / IDispatch of an object of the program through its vtable: 0-2, 3-6 E_NOTIMPL (VB6: its own) */
static vb_i32 vt6_iunk(vbobj o, int k, vb_i64 riid_num, vb_i64 ppv_num)
{
    if (k == 1) { vb_oaddref(o); return o->refs; }
    if (k == 2) { vb_i32 n = o->refs - 1; vb_orelease(o); return n < 0 ? 0 : n; }
    if (k != 0) return (vb_i32)0x80004001;
    static const unsigned char iunk[16] = { 0,0,0,0, 0,0, 0,0, 0xC0,0,0,0,0,0,0,0x46 };
    static const unsigned char idisp[16] = { 0,4,2,0, 0,0, 0,0, 0xC0,0,0,0,0,0,0,0x46 };
    const unsigned char *iid = (const unsigned char *)vb_ptr_try(riid_num, 16);
#if defined(_WIN32) && !defined(_WIN64)
    if (!iid && real_mem(riid_num, 16)) iid = (const unsigned char *)(intptr_t)riid_num;
    vb_i32 *out = (vb_i32 *)vb_ptr_try(ppv_num, 4);
    if (!out && real_mem(ppv_num, 4)) out = (vb_i32 *)(intptr_t)ppv_num;
#else
    vb_i32 *out = (vb_i32 *)vb_ptr_try(ppv_num, 4);
#endif
    if (!out) return (vb_i32)0x80004003;
    if (iid && (!memcmp(iid, iunk, 16) || !memcmp(iid, idisp, 16))) {
        vb_oaddref(o);
        *out = vb_objmap(o);
        return 0;
    }
    *out = 0;
    return (vb_i32)0x80004002;
}
/* the program's number of an argument word as the slot takes it (sig c): 64-bit, a pointer real (0: none); *bad when
   a pointer the slot would write through is not one of the program */
static vt6w vt6_word(char c, vb_i64 w, int *bad)
{
    switch (c) {
    case 'o': return (vt6w)(intptr_t)(w ? objptr_obj(w) : 0);
    case 'p': case 'x': case 's': case 'v': {
        if (!w) return 0;
        void *p = vb_ptr_try(w, 1);
#if defined(_WIN32) && !defined(_WIN64)
        if (!p && real_mem(w, 1)) p = (void *)(intptr_t)w;
#endif
        if (!p) *bad = 1;
        return (vt6w)(intptr_t)p;
    }
    }
    return (vt6w)(vb_i32)w;
}
/* the method at pfn (a slot's address / number) on the object o with VB6's words w[0..nw) after the object, the
   pointers among them numbers of the program (the result's last): its HRESULT - wqweto's thunks done by the runtime
   (mst_call: FireOnceTimer, Subclassing, Hooking, AsyncSelectNotify), CallWindowProc of a slot */
vb_i32 vb_vt6_invoke(vbobj o, vb_i64 pfn, int nw, const vb_i32 *w)
{
    int slot = -1;
    if (!o) return (vb_i32)0x80004003;
    const vt6info *v = vt6_slot_of(pfn, &slot);
    if (!v || nw > 30) {
#if !defined(_WIN32) || defined(_WIN64)
        const vt6l *l = 0;
        int k = pfn >= 0 && pfn <= 0x7FFFFFFF ? vt6_iunk_of((vb_i32)pfn, &l) : -1;
        if (k >= 0) return vt6_iunk(o, k, nw > 0 ? w[0] : 0, nw > 1 ? w[1] : 0);
#endif
        return (vb_i32)0x80004001;
    }
    vt6w a[32] = { 0 };
    const char *sg = v->sigs[slot];
    int bad = 0;
    for (int k = 0; k < nw; k++) {
        char c = k < (int)strlen(sg) ? sg[k] : 'i';
        if (c == 'd' || c == 'c') {             /* (a Double / Currency: its 8 bytes in the first word) */
            vb_i64 q = (vb_i64)(vb_u32)w[k] | (k + 1 < nw ? (vb_i64)w[k + 1] << 32 : 0);
#if defined(_WIN32) && !defined(_WIN64)
            a[1 + k] = w[k]; if (k + 1 < nw) a[2 + k] = w[k + 1];
            (void)q;
#else
            a[1 + k] = q;
#endif
            k++;
            continue;
        }
        if (c == 's' || c == 'v') {             /* (a String / Variant ByVal from a thunk: an empty one) */
            static vbs es; static vbvar ev;
            a[1 + k] = (vt6w)(intptr_t)(c == 's' ? (void *)&es : (void *)&ev);
            continue;
        }
        a[1 + k] = vt6_word(c, w[k], &bad);
    }
    if (bad) return (vb_i32)0x80004003;         /* E_POINTER */
    return vt6_run(v, slot, o, a, nw);
}

/* DispCallFunc of a member of an object of the program by its vtable (Phase 59): pvInstance its ObjPtr and oVft the
   offset of the slot, or pvInstance 0 and oVft the slot's address with the object the first argument. The Variants
   (prgpvarg: their VarPtr) as the slot's words want them; the HRESULT in pvargResult (VT_I4 / VT_ERROR / VT_EMPTY ...),
   DispCallFunc itself S_OK, as oleaut32 gives it for VB6's objects. 0: not such a call */
#ifndef _WIN32
static int memstm_dispcall(vbobj o, int slot, int n, vbvar **v, vb_i32 *hr);   /* (winapi.inc: IStream of a memory
                                                                                stream - Phase 59) */
#endif
static int vt6_dispcall(vb_i32 argc, vb_dllarg *x, vb_i64 *res)
{
    if (argc != 8) return 0;
    args xa = { x, argc, 0 };
    vb_i64 inst = a_int(&xa, 0), off = a_int(&xa, 1);
    vb_i32 n = (vb_i32)a_int(&xa, 4);
    const vt6info *v = 0;
    vbobj o = 0;
    int slot = -1, iu = -1, first = 0;
    if (n < 0 || n > 24) return 0;
    const vb_u16 *vts = n ? (const vb_u16 *)a_ptr(&xa, 5, 2 * n) : 0;
    const vb_i32 *pv = n ? (const vb_i32 *)a_ptr(&xa, 6, 4 * n) : 0;
    if (n && (!vts || !pv)) return 0;
    vbvar *vars[24] = { 0 };
    for (int i = 0; i < n; i++) {
        vars[i] = (vbvar *)vb_ptr_try((vb_i64)(vb_u32)pv[i], (vb_i32)sizeof(vbvar));
#if defined(_WIN32) && !defined(_WIN64)
        if (!vars[i] && real_mem((vb_i64)(vb_u32)pv[i], (vb_i32)sizeof(vbvar))) vars[i] = (vbvar *)(intptr_t)(vb_u32)pv[i];
#endif
        if (!vars[i]) return 0;
    }
    if (inst) {
        o = objptr_obj(inst);
        if (!o || !o->cls) return 0;
#ifndef _WIN32
        vb_i32 mh;
        if (off >= 0 && !(off & 3) && memstm_dispcall(o, (int)(off / 4), n, vars, &mh)) {
            vb_u16 vtr0 = (vb_u16)a_int(&xa, 3);
            if (x[7].kind == VBD_VAR && x[7].p && vtr0 != VT_EMPTY) vb_vset((vbvar *)x[7].p, vb_v_l(mh));
            *res = 0;
            return 1;
        }
#endif
        if (!nvt6i) return 0;
        v = vt6i_of(o->cls);
        if (!v || off < 0 || (off & 3)) return 0;
        vb_i64 s = off / 4;
        if (s < 7 && v->base == 7) iu = (int)s;
        else if (s >= v->base && s < v->base + v->n) slot = (int)(s - v->base);
        else return 0;
    } else {
        if (!nvt6i) return 0;
        v = vt6_slot_of(off, &slot);
        if (!v || n < 1) return 0;
        vb_i64 self = vb_v2ll(*vars[0]);
        o = objptr_obj(self);
        if (!o) return 0;
        first = 1;
    }
    vb_i32 hr;
    if (iu >= 0) {
        hr = vt6_iunk(o, iu, n > 0 ? vb_v2ll(*vars[0]) : 0, n > 1 ? vb_v2ll(*vars[1]) : 0);
    } else {
        vt6w a[34] = { 0 };
        vbs tmps[24]; memset(tmps, 0, sizeof tmps);
        const char *sg = v->sigs[slot];
        int w = 0, bad = 0, sl = (int)strlen(sg);
        vb_i32 mk = vb_mark();
        for (int i = first; i < n && w < 30; i++) {
            vbvar *q = vars[i];
            vb_u16 vt = (vb_u16)(vts[i] & 0xFFF);
            char c = w < sl ? sg[w] : 'i';
            switch (c) {
            case 'd': case 'c': {
                vb_i64 b;
                if (c == 'd') { double d = vt == VT_CY ? (double)q->u.cy / 10000.0 : vb_v2d(*q); memcpy(&b, &d, 8); }
                else { vb_cy cy = vt == VT_CY ? q->u.cy : vb_v2c(*q); b = cy; }
#if defined(_WIN32) && !defined(_WIN64)
                a[1 + w] = (vb_i32)b; a[2 + w] = (vb_i32)(b >> 32);
#else
                a[1 + w] = b;
#endif
                w += 2;
                break;
            }
            case 's':                           /* a String ByVal: the Variant's own, or the text of a BSTR number */
                if (vt == VT_BSTR) a[1 + w] = (vt6w)(intptr_t)&q->u.s;
                else { tmps[i] = vb_scopy(vb_v2s(*q)); a[1 + w] = (vt6w)(intptr_t)&tmps[i]; }
                w++;
                break;
            case 'v':                           /* a Variant ByVal: the program's */
                a[1 + w] = (vt6w)(intptr_t)q;
                w += 4;
                break;
            case 'o':
                if (vt == VT_DISPATCH || vt == 13) a[1 + w] = (vt6w)(intptr_t)q->u.o;
                else a[1 + w] = vt6_word('o', vb_v2ll(*q), &bad);
                w++;
                break;
            default:                            /* i, p, x: a value or a number of the program */
                if (vt == VT_R4) { float f = (float)vb_v2d(*q); vb_i32 b; memcpy(&b, &f, 4); a[1 + w] = b; }
                else a[1 + w] = vt6_word(c, vb_v2ll(*q), &bad);
                w++;
            }
        }
        hr = bad ? (vb_i32)0x80004003 : vt6_run(v, slot, o, a, w);
        vb_release(mk);
    }
    vb_dllarg *r = &x[7];
    vb_u16 vtr = (vb_u16)a_int(&xa, 3);
    if (r->kind == VBD_VAR && r->p && vtr != VT_EMPTY) { vbvar e = vb_v_l(hr); if (vtr == 10) e.vt = 10; vb_vset((vbvar *)r->p, e); }
    *res = 0;
    return 1;
}
#if defined(_WIN32) && !defined(_WIN64)
/* 32-bit Windows: the vtable of a class of the program (its objects begin with their class, not with a vtable): real
   procedures - IUnknown's, IDispatch's E_NOTIMPL, the slots (vb_vt6_fill: jmp to the procedure of each) - which
   CopyMemory / GetMem4 of the 4 bytes at ObjPtr give (vt6_read32) */
static vb_i32 __stdcall vt6c_qi(vbobj o, vb_i32 riid, vb_i32 ppv) { return vt6_iunk(o, 0, riid, ppv); }
static vb_i32 __stdcall vt6c_addref(vbobj o) { return vt6_iunk(o, 1, 0, 0); }
static vb_i32 __stdcall vt6c_release(vbobj o) { return vt6_iunk(o, 2, 0, 0); }
static vb_i32 __stdcall vt6c_tic(vbobj o, vb_i32 a) { (void)o; (void)a; return (vb_i32)0x80004001; }
static vb_i32 __stdcall vt6c_ti(vbobj o, vb_i32 a, vb_i32 b, vb_i32 c) { (void)o; (void)a; (void)b; (void)c; return (vb_i32)0x80004001; }
static vb_i32 __stdcall vt6c_ids(vbobj o, vb_i32 a, vb_i32 b, vb_i32 c, vb_i32 d, vb_i32 e)
{ (void)o; (void)a; (void)b; (void)c; (void)d; (void)e; return (vb_i32)0x80004001; }
static vb_i32 __stdcall vt6c_inv(vbobj o, vb_i32 a, vb_i32 b, vb_i32 c, vb_i32 d, vb_i32 e, vb_i32 f, vb_i32 g, vb_i32 h)
{ (void)o; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; return (vb_i32)0x80004001; }
typedef struct { const vb_class *cls; void **vt; } vt6c32;
static vt6c32 *vt6c; static int nvt6c;
void *const *vb_vt6_class32(const vb_class *c, const vb_cbfn *fns, const unsigned char *na, int n)
{
    void **vt = (void **)calloc((size_t)(7 + n + 1) + 128, sizeof(void *));
    if (!vt) return 0;
    vt[0] = (void *)vt6c_qi; vt[1] = (void *)vt6c_addref; vt[2] = (void *)vt6c_release;
    vt[3] = (void *)vt6c_tic; vt[4] = (void *)vt6c_ti; vt[5] = (void *)vt6c_ids; vt[6] = (void *)vt6c_inv;
    vb_vt6_fill(vt + 7, fns, na, n);
    vt6c32 *p = (vt6c32 *)realloc(vt6c, (size_t)(nvt6c + 1) * sizeof *vt6c);
    if (p) { vt6c = p; vt6c[nvt6c].cls = c; vt6c[nvt6c].vt = vt; nvt6c++; }
    return (void *const *)(vt + 7);
}
/* CopyMemory x, ByVal ObjPtr(o), 4 / GetMem4 ObjPtr(o), x of an object of a class of the program: its vtable */
static int vt6_read32(const char *entry, args *x)
{
    int cm = (name_is(entry, "RtlMoveMemory") || name_is(entry, "CopyMemory") || name_is(entry, "MoveMemory") ||
              name_is(entry, "RtlCopyMemory")) && x->n == 3;
    int gm = name_is(entry, "GetMem4") && x->n == 2;
    if (!nvt6c || (!cm && !gm) || (cm && a_int(x, 2) != 4)) return 0;
    int si = cm ? 1 : 0, di = cm ? 0 : 1;
    if (x->a[si].kind != VBD_INT || !x->a[si].i) return 0;
    int j = map_hget((void *)(uintptr_t)(vb_u32)x->a[si].i, 5);
    if (j < 0) return 0;
    vbobj o = (vbobj)maps[j].real;
    for (int i = 0; i < nvt6c; i++)
        if (vt6c[i].cls == o->cls) {
            vb_i32 *d = (vb_i32 *)a_ptr(x, di, 4);
            if (!d) return 0;
            *d = (vb_i32)(intptr_t)vt6c[i].vt;
            return 1;
        }
    return 0;
}
#elif defined(_WIN64)
/* 64-bit Windows: the same reads (the real procedure would read the object of the runtime) give the vtable's number */
static int vt6_read32(const char *entry, args *x)
{
    int cm = (name_is(entry, "RtlMoveMemory") || name_is(entry, "CopyMemory") || name_is(entry, "MoveMemory") ||
              name_is(entry, "RtlCopyMemory")) && x->n == 3;
    int gm = name_is(entry, "GetMem4") && x->n == 2;
    if (!nvt6 || (!cm && !gm) || (cm && a_int(x, 2) != 4)) return 0;
    int si = cm ? 1 : 0, di = cm ? 0 : 1;
    if (x->a[si].kind != VBD_INT || !x->a[si].i) return 0;
    vb_i32 *c = (vb_i32 *)vt6_cell(x->a[si].i);
    if (!c) return 0;
    vb_i32 *d = (vb_i32 *)a_ptr(x, di, 4);
    if (!d) return 0;
    *d = *c;
    return 1;
}
#endif

#ifndef _WIN32
/* uxtheme on Linux: no visual styles (OpenThemeData 0: the program draws as without themes, as on Windows Classic);
   the theme's parts: E_FAIL; SetWindowTheme: S_OK (fafalone's ucPrinterComboEx, ucShellBrowse) */
static vb_i64 t_ok(args *x) { (void)x; return 0; }
static vb_i64 t_fail(args *x) { (void)x; return (vb_i32)0x80004005; }
static vb_i64 t_one(args *x) { (void)x; return 1; }
/* GetDefaultPrinterA / W (pszBuffer, pcchBuffer): the printer of the runtime (Printer.DeviceName) */
static vb_i64 p_defprinter(args *x, int wide)
{
    static const char name[] = "LinBASIC PDF";
    vb_i32 *pc = (vb_i32 *)a_ptr(x, 1, 4);
    int n = (int)sizeof name;                   /* (with the NUL) */
    if (!pc) return 0;
    if (*pc < n) { *pc = n; emu_lasterr = 122; return 0; }   /* ERROR_INSUFFICIENT_BUFFER */
    void *b = a_ptr(x, 0, n * (wide ? 2 : 1));
    if (!b) return 0;
    for (int i = 0; i < n; i++) { if (wide) ((vb_u16 *)b)[i] = (vb_u16)name[i]; else ((char *)b)[i] = name[i]; }
    *pc = n;
    return 1;
}
static vb_i64 p_GetDefaultPrinterA(args *x) { return p_defprinter(x, 0); }
static vb_i64 p_GetDefaultPrinterW(args *x) { return p_defprinter(x, 1); }
/* propsys on Linux (fafalone's ucPrinterComboEx, ucShellBrowse): no descriptions of the properties
   (PSGetPropertyDescription E_FAIL: the program asks IPropertyStore's GetValue for the value itself, forms/shellns.inc),
   PropVariantToVariant copies the PROPVARIANT (a BSTR, a VT_LPWSTR as a BSTR, a number) into the Variant */
static __attribute__((unused)) vb_i64 ps_fail(args *x) { (void)x; return (vb_i32)0x80004005; }
/* the shell and OLE on Linux, for fafalone's ShellControls (Phase 20.19.2): */
static vb_i64 ps_ok(args *x) { (void)x; return 0; }
static vb_i64 ps_notimpl(args *x) { (void)x; return (vb_i32)0x80004001; }
/* RegisterClipboardFormat(A / W)(name): one number from &HC000 for each name (without case) */
static char *cf_names[512]; static int cf_n;
vb_i32 vb_cf_register(const char *nm)           /* (the forms runtime: the formats of its data objects, 20.20) */
{
    if (!nm || !nm[0]) return 0;
    for (int i = 0; i < cf_n; i++) if (!strcasecmp(cf_names[i], nm)) return 0xC000 + i;
    if (cf_n == 512) return 0;
    cf_names[cf_n] = strdup(nm);
    return 0xC000 + cf_n++;
}
const char *vb_cf_name(vb_i32 id) { return id >= 0xC000 && id < 0xC000 + cf_n ? cf_names[id - 0xC000] : 0; }
static vb_i64 cb_register(args *x, int wide)
{
    char nm[256] = "";
    if (wide) { const vb_wchar *w = a_wstr(x, 0, 1); int i = 0; for (; w && w[i] && i < 255; i++) nm[i] = w[i] < 128 ? (char)w[i] : '?'; nm[i] = 0; }
    else { const char *a = a_str(x, 0); if (a) snprintf(nm, sizeof nm, "%s", a); }
    return vb_cf_register(nm);
}
static vb_i64 cb_RegisterClipboardFormatA(args *x) { return cb_register(x, 0); }
static vb_i64 cb_RegisterClipboardFormatW(args *x) { return cb_register(x, 1); }
/* IIDFromString / CLSIDFromString(lpsz, lpiid), IsEqualGUID / IsEqualIID(a, b) */
static vb_i64 o_IIDFromString(args *x)
{
    const vb_wchar *w = a_wstr(x, 0, 1);
    unsigned char *g = (unsigned char *)a_ptr(x, 1, 16);
    char t[64] = ""; int i = 0;
    for (; w && w[i] && i < 63; i++) t[i] = (char)w[i];
    t[i] = 0;
    unsigned d1, d2, d3, b[8];
    if (!g || sscanf(t, "{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}", &d1, &d2, &d3, &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &b[6], &b[7]) != 11)
        return (vb_i32)0x800401F3;              /* CO_E_CLASSSTRING */
    vb_u32 a = d1; vb_u16 c = (vb_u16)d2, d = (vb_u16)d3;
    memcpy(g, &a, 4); memcpy(g + 4, &c, 2); memcpy(g + 6, &d, 2);
    for (int k = 0; k < 8; k++) g[8 + k] = (unsigned char)b[k];
    return 0;
}
static vb_i64 o_IsEqualGUID(args *x)
{
    const void *a = a_ptr(x, 0, 16), *b = a_ptr(x, 1, 16);
    return a && b && !memcmp(a, b, 16) ? 1 : 0;
}
/* PathMatchSpecExW(pszFile, pszSpec, flags): S_OK when it matches (PMSF_MULTIPLE 1: specs separated by ';') */
static int wild(const char *p, const char *s)
{
    for (; *p; p++, s++) {
        if (*p == '*') { while (p[1] == '*') p++; if (!p[1]) return 1; for (; *s; s++) if (wild(p + 1, s)) return 1; return 0; }
        if (!*s) return 0;
        if (*p != '?' && tolower((unsigned char)*p) != tolower((unsigned char)*s)) return 0;
    }
    return !*s;
}
static vb_i64 s_PathMatchSpecExW(args *x)
{
    const vb_wchar *f = a_wstr(x, 0, 1), *sp = a_wstr(x, 1, 1);
    int multi = (int)(a_int(x, 2) & 1);
    char fn[1024], spec[1024]; int i;
    for (i = 0; f && f[i] && i < 1023; i++) fn[i] = f[i] < 128 ? (char)f[i] : '_';
    fn[i] = 0;
    for (i = 0; sp && sp[i] && i < 1023; i++) spec[i] = sp[i] < 128 ? (char)sp[i] : '_';
    spec[i] = 0;
    const char *b = strrchr(fn, '\\'); if (!b) b = strrchr(fn, '/'); b = b ? b + 1 : fn;
    char *save = 0;
    for (char *t = multi ? strtok_r(spec, ";", &save) : spec; t; t = multi ? strtok_r(0, ";", &save) : 0) {
        while (*t == ' ') t++;
        if (*t && wild(t, b)) return 0;
        if (!multi) break;
    }
    return 1;                                   /* S_FALSE */
}
/* SHGetSettings(lpss, mask): the defaults (zeros); SHChangeNotifyRegister: a registration with no notices */
static vb_i64 s_SHGetSettings(args *x) { (void)x; return 0; }
static vb_i64 s_SHChangeNotifyRegister(args *x) { (void)x; static vb_i32 id = 0x100; return ++id; }
/* SHDoDragDrop: DRAGDROP_S_CANCEL; OleGetClipboard, SHCreateShellItemArrayFrom...: E_NOTIMPL; ReleaseStgMedium */
static vb_i64 s_SHDoDragDrop(args *x) { (void)x; return 0x00040101; }
/* VirtualAlloc(addr, size, type, protect) / VirtualFree(addr, size, type): memory of the runtime by number (the
   thunks of Paul Caton / LaVolpe: their bytes are data here, Phase 20.19.3) */
static struct { vb_i32 num, size; unsigned char *real; } *thmem;
static int nthmem;
static vb_i64 k_VirtualAlloc(args *x)
{
    vb_i64 n = a_int(x, 1);
    if (n <= 0 || n > (1 << 26)) return 0;
    unsigned char *p = (unsigned char *)calloc(1, (size_t)n + 16);
    if (!p) return 0;
    vb_i32 num = vb_varptr(p, (vb_i32)n);
    thmem = realloc(thmem, (size_t)(nthmem + 1) * sizeof *thmem);
    thmem[nthmem].num = num; thmem[nthmem].size = (vb_i32)n; thmem[nthmem].real = p; nthmem++;
    return num;
}
static vb_i64 k_VirtualFree(args *x) { (void)x; return 1; }   /* (the number stays valid: a thunk may still be read) */
/* crypt32: CryptStringToBinaryA / W and CryptBinaryToStringA / W - base64 (CRYPT_STRING_BASE64 1, with a header 0 / 3,
   any 6 / 7) and hex (4 with spaces, 12 raw, 5 / 8 any) - the pictures wqweto's NinePatch / AlphaBlendImage keep in
   their source as text, VbAsyncSocket's keys. Windows' text: base64 in lines of 64 with CRLF (NOCRLF 0x40000000, NOCR
   0x80000000: LF), hex as bytes with spaces, 16 a line */
static int c_b64(int c)
{
    return c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 :
           c == '+' || c == '-' ? 62 : c == '/' || c == '_' ? 63 : -1;
}
static vb_i64 c_s2b(args *x, int wide)
{
    vb_i32 cch = (vb_i32)a_int(x, 1), mode = (vb_i32)a_int(x, 2) & 0xFFFF;
    const char *as = wide ? 0 : a_str(x, 0);
    const vb_wchar *ws = wide ? a_wstr(x, 0, cch > 0 ? cch : 1) : 0;
    if (!as && !ws) return seterr(87, 0);
    if (cch <= 0) { cch = 0; if (ws) while (ws[cch]) cch++; else cch = (vb_i32)strlen(as); }
    char *t = (char *)malloc((size_t)cch + 1);
    if (!t) return seterr(8, 0);
    for (vb_i32 i = 0; i < cch; i++) t[i] = ws ? (ws[i] < 128 ? (char)ws[i] : '?') : as[i];
    t[cch] = 0;
    unsigned char *buf = (unsigned char *)malloc((size_t)cch + 1);
    vb_i32 n = 0, used = mode;
    int b64 = mode == 0 || mode == 1 || mode == 3 || mode == 6 || mode == 7;
    int ok = 1;
    if (b64) {
        char *p = t;
        if (mode != 1) {                        /* a header line "-----BEGIN ...-----": the text after it */
            char *h = strstr(p, "-----BEGIN");
            if (h) { char *e = strchr(h + 10, '\n'); p = e ? e + 1 : p; char *f = strstr(p, "-----END"); if (f) *f = 0; used = 0; }
            else if (mode == 0 || mode == 3) ok = 0;
            else used = 1;
        }
        unsigned v = 0; int bits = 0;
        for (; ok && *p; p++) {
            int c = (unsigned char)*p;
            if (c == '=' || c == ' ' || c == '\r' || c == '\n' || c == '\t') continue;
            int d = c_b64(c);
            if (d < 0) { ok = 0; break; }
            v = (v << 6) | (unsigned)d; bits += 6;
            if (bits >= 8) { bits -= 8; buf[n++] = (unsigned char)(v >> bits); }
        }
        if (!ok && mode == 7) { b64 = 0; ok = 1; n = 0; used = 4; }
    }
    if (!b64) {
        int hi = -1;
        for (char *p = t; *p; p++) {
            int c = (unsigned char)*p, d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 :
                                       c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) { if (c == ' ' || c == '\r' || c == '\n' || c == '\t' || c == ',') continue; ok = 0; break; }
            if (hi < 0) hi = d; else { buf[n++] = (unsigned char)(hi * 16 + d); hi = -1; }
        }
        if (mode == 8 || mode == 7) used = 4;
    }
    free(t);
    vb_i32 *pcb = (vb_i32 *)a_ptr(x, 4, 4);
    if (!ok || !pcb) { free(buf); return seterr(13, 0); }   /* ERROR_INVALID_DATA */
    unsigned char *out = a_int(x, 3) ? (unsigned char *)a_ptr(x, 3, *pcb > 0 ? *pcb : 1) : 0;
    vb_i32 room = *pcb;
    *pcb = n;
    vb_i32 *sk = (vb_i32 *)a_ptr(x, 5, 4), *pfl = (vb_i32 *)a_ptr(x, 6, 4);
    if (sk) *sk = 0;
    if (pfl) *pfl = used;
    if (out) {
        if (room < n) { free(buf); return seterr(234, 0); }   /* ERROR_MORE_DATA */
        memcpy(out, buf, (size_t)n);
    }
    free(buf);
    return 1;
}
static vb_i64 c_CryptStringToBinaryA(args *x) { return c_s2b(x, 0); }
static vb_i64 c_CryptStringToBinaryW(args *x) { return c_s2b(x, 1); }
static vb_i64 c_b2s(args *x, int wide)
{
    vb_i32 cb = (vb_i32)a_int(x, 1), fl = (vb_i32)a_int(x, 2), mode = fl & 0xFFFF;
    const unsigned char *in = cb > 0 ? (const unsigned char *)a_ptr(x, 0, cb) : 0;
    vb_i32 *pcch = (vb_i32 *)a_ptr(x, 4, 4);
    if ((cb > 0 && !in) || !pcch) return seterr(87, 0);
    const char *eol = (fl & 0x40000000) ? "" : (fl & 0x80000000) ? "\n" : "\r\n";
    size_t cap = (size_t)cb * 4 + 64, k = 0;
    char *t = (char *)malloc(cap);
    if (!t) return seterr(8, 0);
    if (mode == 1 || mode == 0) {
        static const char al[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        if (mode == 0) { const char *h = "-----BEGIN CERTIFICATE-----"; memcpy(t + k, h, strlen(h)); k += strlen(h); memcpy(t + k, eol, strlen(eol)); k += strlen(eol); }
        int col = 0;
        for (vb_i32 i = 0; i < cb; i += 3) {
            unsigned v = (unsigned)in[i] << 16 | (i + 1 < cb ? (unsigned)in[i + 1] << 8 : 0) | (i + 2 < cb ? in[i + 2] : 0);
            char q[4] = { al[v >> 18 & 63], al[v >> 12 & 63], i + 1 < cb ? al[v >> 6 & 63] : '=', i + 2 < cb ? al[v & 63] : '=' };
            for (int j = 0; j < 4; j++) { t[k++] = q[j]; if (++col == 64) { memcpy(t + k, eol, strlen(eol)); k += strlen(eol); col = 0; } }
        }
        if (col) { memcpy(t + k, eol, strlen(eol)); k += strlen(eol); }
        if (mode == 0) { const char *h = "-----END CERTIFICATE-----"; memcpy(t + k, h, strlen(h)); k += strlen(h); memcpy(t + k, eol, strlen(eol)); k += strlen(eol); }
    } else if (mode == 4 || mode == 12) {
        for (vb_i32 i = 0; i < cb; i++) {
            if (mode == 4 && i % 16) t[k++] = ' ';
            k += (size_t)sprintf(t + k, "%02x", in[i]);
            if (mode == 4 && (i % 16 == 15 || i == cb - 1)) { memcpy(t + k, eol, strlen(eol)); k += strlen(eol); }
        }
        if (mode == 12) { memcpy(t + k, eol, strlen(eol)); k += strlen(eol); }
    } else { free(t); return seterr(87, 0); }
    vb_i32 need = (vb_i32)k + 1;
    if (!a_int(x, 3)) { *pcch = need; free(t); return 1; }
    if (*pcch < need) { *pcch = need; free(t); return seterr(234, 0); }
    if (wide) { vb_wchar *w = (vb_wchar *)a_ptr(x, 3, need * 2); if (!w) { free(t); return seterr(87, 0); } for (size_t i = 0; i < k; i++) w[i] = (unsigned char)t[i]; w[k] = 0; }
    else { char *o = (char *)a_ptr(x, 3, need); if (!o) { free(t); return seterr(87, 0); } memcpy(o, t, k); o[k] = 0; }
    *pcch = (vb_i32)k;
    free(t);
    return 1;
}
static vb_i64 c_CryptBinaryToStringA(args *x) { return c_b2s(x, 0); }
static vb_i64 c_CryptBinaryToStringW(args *x) { return c_b2s(x, 1); }
/* VirtualProtect(addr, size, new, &old): the memory of the runtime is read / write / execute already; the old one is
   PAGE_EXECUTE_READWRITE (wqweto's UsbBarcodeScanner); FlushInstructionCache: nothing to do */
static vb_i64 k_VirtualProtect(args *x)
{
    vb_i32 *old = (vb_i32 *)a_ptr(x, 3, 4);
    if (old) *old = 0x40;
    return 1;
}
/* VirtualQuery(addr, MEMORY_BASIC_INFORMATION *, size): memory of the runtime (a number it gave) is committed, read /
   write / execute, one region; other numbers are free (GetAddressOfEx of LaVolpe probes the vtable so) */
static vb_i64 k_VirtualQuery(args *x)
{
    vb_i64 a = a_int(x, 0);
    vb_i32 *mb = (vb_i32 *)a_ptr(x, 1, 28);
    if (!mb) return 0;
    memset(mb, 0, 28);
    amap *m = a ? map_find(a, 1) : 0;
    if (!m) { mb[0] = (vb_i32)(a & ~0xFFFLL); mb[3] = 0x1000; mb[4] = 0x10000; mb[5] = 1; return 28; }   /* MEM_FREE, PAGE_NOACCESS */
    mb[0] = (vb_i32)m->fake; mb[1] = (vb_i32)m->fake; mb[2] = 0x40; mb[3] = m->size;
    mb[4] = 0x1000; mb[5] = 0x40; mb[6] = 0x20000;   /* MEM_COMMIT, PAGE_EXECUTE_READWRITE, MEM_PRIVATE */
    return 28;
}
/* the subclassing thunk of ssc_Subclass (LaVolpe / Paul Caton): its data (IDX_SHUTDOWN 1, IDX_INDEX 2 hWnd,
   IDX_OWNER 8 ObjPtr, IDX_PREVPROC 9, IDX_CALLBACK 10 the slot, IDX_BTABLE 11, IDX_ATABLE 12, IDX_PARM_USER 13) and its
   code (z_Sc(24) = &HD231C031, z_Sc(25) = &HBBE58960 at WNDPROC_OFF &H60) */
static int thmem_of(vb_i64 h)
{
    for (int i = 0; i < nthmem; i++) if (h >= thmem[i].num && h < (vb_i64)thmem[i].num + thmem[i].size) return i;
    return -1;
}
/* CallInterface (fafalone's ucShellTree / ucShellBrowse): machine code in a GlobalAlloc - PUSH imm32 per argument (the
   last first), PUSH the interface, CALL rel32 the slot of its vtable, RET 10h - that CallWindowProcA runs. The runtime
   reads it: a slot of the vtable of VB6 of an object of the program (vt6) is its procedure, or IUnknown's */
typedef struct { vb_i32 n, target, a[16]; } ifcall;
static int ifcall_read(vb_i64 h, ifcall *c)
{
    amap *m = h ? map_find(h, 1) : 0;
    if (!m || m->fake != h || m->size < 11) return 0;
    const unsigned char *p = (const unsigned char *)m->real;
    int i = 0, n = 0;
    while (i + 5 <= m->size && p[i] == 0x68 && n < 16) { memcpy(&c->a[n++], p + i + 1, 4); i += 5; }
    if (n < 1 || i + 8 > m->size || p[i] != 0xE8 || p[i + 5] != 0xC2) return 0;
    vb_i32 rel; memcpy(&rel, p + i + 1, 4);
    c->target = (vb_i32)((vb_u32)h + (vb_u32)i + 5u + (vb_u32)rel);
    c->n = n;
    int slot;
    if (vt6_of_code(c->target, &slot)) return 1;
    for (int k = 0; k < nvt6; k++) if (c->target >= vt6s[k].code + 8 * vt6s[k].n && c->target < vt6s[k].code + 8 * (vt6s[k].n + 3)) return 1;
    return 0;
}
static vb_i32 ifcall_run(const ifcall *c)
{
    vb_i32 self = c->a[c->n - 1], p[16] = { 0 };
    for (int i = 0; i < c->n - 1; i++) p[i] = c->a[c->n - 2 - i];
    amap *m = self ? map_find(self, 1) : 0;
    if (!m || m->kind != 5 || m->fake != self) return (vb_i32)0x80004003;   /* E_POINTER */
    for (int k = 0; k < nvt6; k++) {   /* (a slot of a procedure: E_NOTIMPL - its ByRef arguments would be numbers) */
        int u = (c->target - (vt6s[k].code + 8 * vt6s[k].n)) / 8;
        if (c->target < vt6s[k].code + 8 * vt6s[k].n || u > 2) continue;
        if (u) return 1;                        /* AddRef / Release (the object lives as long as the program holds it) */
        static const unsigned char iunk[16] = { 0,0,0,0, 0,0, 0,0, 0xC0,0,0,0,0,0,0,0x46 };
        const unsigned char *iid = (const unsigned char *)vb_ptr_try(p[0], 16);
        if (!vb_ptr_try(p[1], 4)) return (vb_i32)0x80004003;
        if (iid && !memcmp(iid, iunk, 16)) { num_put(p[1], self); return 0; }
        num_put(p[1], 0);
        return (vb_i32)0x80004002;              /* E_NOINTERFACE: IOleObject, IOleInPlaceActiveObject ... (no OLE site here) */
    }
    return (vb_i32)0x80004001;
}
/* the PushParamThunk of mdSubclass (wqweto's UsbBarcodeScanner, after Matthew Curland): 24 bytes of a Type of the
   program - push [esp] / mov eax, ParamValue / mov [esp+4], eax / mov eax, pfnDest / jmp eax - that call pfnDest with
   ParamValue in front of their arguments (two of them in a row: FireOnceTimer's) */
static int pushparam_read(vb_i64 h, vb_i32 *param, vb_i32 *dest)
{
    const vb_i32 *d = h ? (const vb_i32 *)vb_ptr_try(h, 24) : 0;
    if (!d) return 0;
    /* (Code As ThunkBytes: a Type whose fixed array Thunk(0 To 5) As Long is a vbarr of the runtime) */
    if ((vb_u32)d[0] != 0xB82434FFu) {
        const vbarr *v = (const vbarr *)vb_ptr_try(h, (vb_i32)sizeof(vbarr));
        if (!v || v->nd != 1 || v->esz != 4 || v->kind != VBA_PLAIN || v->n < 6 || !v->data) return 0;
        d = (const vb_i32 *)v->data;
    }
    if ((vb_u32)d[0] != 0xB82434FFu || (vb_u32)d[2] != 0x04244489u || (vb_u32)d[3] != 0xB8909090u ||
        ((vb_u32)d[5] & 0xFFFFu) != 0xE0FFu) return 0;
    *param = d[1]; *dest = d[4];
    return 1;
}
static int pushparam_depth;
int vb_thunk_is(vb_i64 h)
{
    { vb_i32 p, d; if (pushparam_read(h, &p, &d)) { if (d == h || pushparam_depth > 8) return 0;
        pushparam_depth++; int ok = vb_callback_ok(d); pushparam_depth--; return ok; } }
    { ifcall c; if (ifcall_read(h, &c)) return 1; }
    int b = thmem_of(h);
    if (b < 0 || h - thmem[b].num != 0x60 || thmem[b].size < 0x70) return 0;
    vb_i32 *d = (vb_i32 *)thmem[b].real;
    return (vb_u32)d[24] == 0xD231C031u && (vb_u32)d[25] == 0xBBE58960u;
}
static int thunk_in(int b, vb_i32 tnum, vb_i32 msg)
{
    if (tnum < thmem[b].num || tnum + 4 > thmem[b].num + thmem[b].size) return 0;
    vb_i32 *t = (vb_i32 *)(thmem[b].real + (tnum - thmem[b].num));
    vb_i32 n = t[0];
    if (n == -1) return 1;                      /* ALL_MESSAGES */
    for (vb_i32 i = 1; i <= n && (char *)(t + i) < (char *)thmem[b].real + thmem[b].size; i++) if (t[i] == msg) return 1;
    return 0;
}
static vb_i32 thunk_api(const char *entry, vb_i32 argc, const vb_i32 *v)
{
    static vb_declare dd[2] = { { "user32", "CallWindowProcW", 0, 0, 0 }, { "user32", "SetWindowLongW", 0, 0, 0 } };
    vb_declare *d = !strcmp(entry, "CallWindowProcW") ? &dd[0] : &dd[1];
    vb_dllarg a[5];
    memset(a, 0, sizeof a);
    for (int i = 0; i < argc && i < 5; i++) { a[i].kind = VBD_INT; a[i].i = v[i]; }
    return (vb_i32)vb_dllcall(d, argc, a);
}
static int thunk_cb(int b, vb_bool before, vb_bool *handled, vb_i32 *ret, const vb_i32 *argv)
{
    vb_i32 *d = (vb_i32 *)thmem[b].real;
    int slot;
    const vt6l *v = vt6_of_code(d[10], &slot);
    amap *m = d[8] ? map_find(d[8], 1) : 0;
    if (!v || !m || slot >= v->n) return 0;
    vb_i64 a[9] = { (vb_i64)(intptr_t)m->real, before, (vb_i64)(intptr_t)handled, (vb_i64)(intptr_t)ret,
                    argv[0], argv[1], argv[2], argv[3], (vb_i64)(intptr_t)&d[13] };
    v->fns[slot](9, a);
    return 1;
}
vb_i32 vb_thunk_call(vb_i64 h, vb_i32 argc, vb_i32 *argv)
{
    { vb_i32 p, d;
      if (pushparam_read(h, &p, &d)) {
          if (d == h || argc < 0 || argc > 15 || pushparam_depth > 8) return 0;
          vb_i32 v[16]; v[0] = p;
          for (int i = 0; i < argc; i++) v[i + 1] = argv[i];
          pushparam_depth++; vb_i32 r = vb_callback(d, argc + 1, v); pushparam_depth--;
          return r;
      } }
    { ifcall c; if (ifcall_read(h, &c)) return ifcall_run(&c); }
    int b = thmem_of(h);
    if (b < 0 || argc < 4) return 0;
    vb_i32 *d = (vb_i32 *)thmem[b].real;
    vb_i32 msg = argv[1], prev = d[9];
    vb_i32 cw[5] = { prev, argv[0], argv[1], argv[2], argv[3] };
    if (d[1]) return thunk_api("CallWindowProcW", 5, cw);   /* (shut down: the window procedure before it) */
    vb_bool handled = 0;
    vb_i32 ret = 0;
    if (thunk_in(b, d[11], msg)) thunk_cb(b, -1, &handled, &ret, argv);
    if (!handled) ret = thunk_api("CallWindowProcW", 5, cw);
    if (thunk_in(b, d[12], msg)) thunk_cb(b, 0, &handled, &ret, argv);
    if (msg == 0x82) {                          /* WM_NCDESTROY: the thunk takes itself out */
        vb_i32 sw[3] = { argv[0], -4, prev };
        thunk_api("SetWindowLongW", 3, sw);
        d[1] = 1;
    }
    return ret;
}
/* ws2_32 htonl / ntohl / htons / ntohs: the byte order (cSuperClass of Paul Caton in SimplyVBUnit's component makes
   the bytes of its machine code with htonl) */
static vb_i64 w_htonl(args *x) { vb_u32 v = (vb_u32)a_int(x, 0); return (vb_i32)((v >> 24) | ((v >> 8) & 0xFF00u) | ((v << 8) & 0xFF0000u) | (v << 24)); }
/* SafeArrayGetDim / SafeArrayGetElemsize of the SAFEARRAY at a VarPtr (sa_of: the one of an array of the program -
   SimplyVBUnit's GetArrayRank) */
static vb_i64 o_SafeArrayGetDim(args *x) { const vb_u16 *p = (const vb_u16 *)vb_ptr_try(a_int(x, 0), 4); return p ? p[0] : 0; }
static vb_i64 o_SafeArrayGetElemsize(args *x) { const unsigned char *p = (const unsigned char *)vb_ptr_try(a_int(x, 0), 8); vb_i32 e = 0; if (p) memcpy(&e, p + 4, 4); return e; }
static vb_i64 w_htons(args *x) { vb_u16 v = (vb_u16)a_int(x, 0); return (vb_u16)((v >> 8) | (v << 8)); }
#include "wsock.inc"                            /* (the rest of ws2_32 / wsock32: Phase 36) */
static vb_i64 ps_PropVariantToVariant(args *x)
{
    unsigned char *s = (unsigned char *)a_ptr(x, 0, 16), *d = (unsigned char *)a_ptr(x, 1, 16);
    if (!s || !d) return (vb_i32)0x80070057;
    vb_u16 vt; memcpy(&vt, s, 2);
    if (vt == 31) {                             /* VT_LPWSTR: a BSTR of its text */
        vb_i32 a; memcpy(&a, s + 8, 4);
        const vb_wchar *w = a ? (const vb_wchar *)vb_ptr_try(a, 2) : 0;
        vb_i32 n = w ? wlen(w) : 0;
        vb_i32 b = w ? (vb_i32)bstr_ret(bstr_new(w, n * 2)) : 0;
        memset(d, 0, 16); vb_u16 t = 8; memcpy(d, &t, 2); memcpy(d + 8, &b, 4);
        return 0;
    }
    /* the types a VARIANT of VB6 cannot hold, as propsys converts them for it (ucShellBrowse: CLng(v) of SFGAOFlags,
       CStr of a size, a FILETIME): VT_UI1 .. VT_UINT a Long, VT_UI8 / VT_I8 a LongLong, VT_FILETIME a Date (UTC) */
    if (vt == 16 || vt == 18 || vt == 19 || vt == 22 || vt == 23) {
        vb_i32 x = 0;
        if (vt == 16) { signed char c; memcpy(&c, s + 8, 1); x = c; }
        else if (vt == 18) { vb_u16 u; memcpy(&u, s + 8, 2); x = u; }
        else memcpy(&x, s + 8, 4);
        memset(d, 0, 16); vb_u16 t = 3; memcpy(d, &t, 2); memcpy(d + 8, &x, 4);
        return 0;
    }
    if (vt == 21) { vb_i64 x; memcpy(&x, s + 8, 8); memset(d, 0, 16); vb_u16 t = 20; memcpy(d, &t, 2); memcpy(d + 8, &x, 8); return 0; }
    if (vt == 64) {
        vb_i64 ft; memcpy(&ft, s + 8, 8);
        double dt = (double)ft / 864000000000.0 - 109205.0;   /* (days since 1601 - days from 1601 to 1899-12-30) */
        memset(d, 0, 16); vb_u16 t = 7; memcpy(d, &t, 2); memcpy(d + 8, &dt, 8);
        return 0;
    }
    memcpy(d, s, 16);
    return 0;
}
#endif
static const struct { const char *lib, *name; apifn fn; } apis[] __attribute__((unused)) = {
#ifndef _WIN32
    { "uxtheme", "OpenThemeData", t_ok }, { "uxtheme", "OpenThemeDataEx", t_ok }, { "uxtheme", "CloseThemeData", t_ok },
    { "uxtheme", "SetWindowTheme", t_ok }, { "uxtheme", "IsThemeActive", t_ok }, { "uxtheme", "IsAppThemed", t_ok },
    { "uxtheme", "IsThemePartDefined", t_ok }, { "uxtheme", "SetWindowThemeAttribute", t_ok },
    { "uxtheme", "EnableThemeDialogTexture", t_ok }, { "uxtheme", "GetWindowTheme", t_ok },
    { "uxtheme", "DrawThemeBackground", t_fail }, { "uxtheme", "DrawThemeBackgroundEx", t_fail },
    { "uxtheme", "DrawThemeText", t_fail }, { "uxtheme", "DrawThemeParentBackground", t_fail },
    { "uxtheme", "GetThemeMetric", t_fail }, { "uxtheme", "GetThemePartSize", t_fail }, { "uxtheme", "GetThemeColor", t_fail },
    { "uxtheme", "GetThemeInt", t_fail }, { "uxtheme", "GetThemeMargins", t_fail }, { "uxtheme", "GetThemeFont", t_fail },
    { "uxtheme", "GetThemeBackgroundContentRect", t_fail }, { "uxtheme", "GetCurrentThemeName", t_fail },
    { "shell32", "SHLoadNonloadedIconOverlayIdentifiers", t_ok }, { "shell32", "SHChangeNotify", t_ok },
    { "imm32", "ImmCreateContext", t_one }, { "imm32", "ImmDestroyContext", t_one }, { "imm32", "ImmAssociateContext", t_ok },
    { "imm32", "ImmGetContext", t_one }, { "imm32", "ImmReleaseContext", t_one }, { "imm32", "ImmSetOpenStatus", t_one },
    { "imm32", "ImmGetOpenStatus", t_ok }, { "imm32", "ImmAssociateContextEx", t_one },
    { "winspool.drv", "GetDefaultPrinterA", p_GetDefaultPrinterA }, { "winspool.drv", "GetDefaultPrinterW", p_GetDefaultPrinterW },
    { "winspool.drv", "GetDefaultPrinter", p_GetDefaultPrinterA },
    { "propsys", "PropVariantToVariant", ps_PropVariantToVariant },   /* (PSGetPropertyDescription ...: propsys.inc of the forms) */
    { "user32", "RegisterClipboardFormatA", cb_RegisterClipboardFormatA }, { "user32", "RegisterClipboardFormatW", cb_RegisterClipboardFormatW },
    { "user32", "RegisterClipboardFormat", cb_RegisterClipboardFormatA },
    { "ole32", "IIDFromString", o_IIDFromString }, { "ole32", "CLSIDFromString", o_IIDFromString },
    { "ole32", "IsEqualGUID", o_IsEqualGUID }, { "ole32", "IsEqualIID", o_IsEqualGUID },
    { "shlwapi", "PathMatchSpecExW", s_PathMatchSpecExW },
    { "shell32", "SHGetSettings", s_SHGetSettings }, { "shell32", "SHGetSetSettings", s_SHGetSettings },
    { "shell32", "SHChangeNotifyRegister", s_SHChangeNotifyRegister }, { "shell32", "SHChangeNotifyDeregister", t_one },
    { "shell32", "SHChangeNotification_Lock", ps_ok }, { "shell32", "SHChangeNotification_Unlock", t_one },
    { "shell32", "SHDoDragDrop", s_SHDoDragDrop }, { "ole32", "OleGetClipboard", ps_notimpl }, { "ole32", "ReleaseStgMedium", ps_ok },
    { "ole32", "RegisterDragDrop", ps_ok }, { "ole32", "RevokeDragDrop", ps_ok },
    { "shell32", "SHCreateShellItemArrayFromDataObject", ps_notimpl }, { "shell32", "SHCreateShellItemArrayFromIDLists", ps_notimpl },
    { "kernel32", "VirtualAlloc", k_VirtualAlloc }, { "kernel32", "VirtualFree", k_VirtualFree }, { "kernel32", "VirtualQuery", k_VirtualQuery },
    { "crypt32", "CryptStringToBinaryA", c_CryptStringToBinaryA }, { "crypt32", "CryptStringToBinaryW", c_CryptStringToBinaryW },
    { "crypt32", "CryptBinaryToStringA", c_CryptBinaryToStringA }, { "crypt32", "CryptBinaryToStringW", c_CryptBinaryToStringW },
    { "kernel32", "VirtualProtect", k_VirtualProtect }, { "kernel32", "FlushInstructionCache", t_one },
    { "ole32", "CoDisconnectObject", ps_ok }, { "ole32", "CoLockObjectExternal", ps_ok },   /* (wqweto's RotServer) */
    { "oleaut32", "SafeArrayGetDim", o_SafeArrayGetDim }, { "oleaut32", "SafeArrayGetElemsize", o_SafeArrayGetElemsize },
    { "ws2_32", "htonl", w_htonl }, { "ws2_32", "ntohl", w_htonl }, { "ws2_32", "htons", w_htons }, { "ws2_32", "ntohs", w_htons },
    { "wsock32", "htonl", w_htonl }, { "wsock32", "ntohl", w_htonl }, { "wsock32", "htons", w_htons }, { "wsock32", "ntohs", w_htons },
    WS_APIS
    { "winmm", "PlaySoundW", ps_ok },
    { "uxtheme", "GetThemeSysColor", t_ok }, { "uxtheme", "BufferedPaintInit", t_ok }, { "uxtheme", "BufferedPaintUnInit", t_ok },
    { "winmm", "sndPlaySoundA", w_sndPlaySoundA }, { "winmm", "sndPlaySound", w_sndPlaySoundA },
    { "winmm", "PlaySoundA", w_PlaySoundA }, { "winmm", "PlaySound", w_PlaySoundA },
    { "winmm", "waveOutGetNumDevs", w_waveOutGetNumDevs },
    { "winmm", "mciSendStringA", m_mciSendStringA }, { "winmm", "mciSendString", m_mciSendStringA },
    { "winmm", "mciGetErrorStringA", m_mciGetErrorStringA }, { "winmm", "mciGetErrorString", m_mciGetErrorStringA },
    { "winmm", "mciGetDeviceIDA", m_mciGetDeviceIDA }, { "winmm", "mciGetDeviceID", m_mciGetDeviceIDA },
    { "winmm", "mciExecute", m_mciExecute },
    { "kernel32", "GetWindowsDirectoryA", k_GetWindowsDirectoryA }, { "kernel32", "GetSystemDirectoryA", k_GetSystemDirectoryA },
    { "kernel32", "GetWindowsDirectoryW", k_GetWindowsDirectoryW }, { "kernel32", "GetSystemDirectoryW", k_GetSystemDirectoryW },
    { "kernel32", "GetPrivateProfileStringA", k_GetPrivateProfileStringA }, { "kernel32", "GetProfileStringA", k_GetProfileStringA },
    { "kernel32", "GetPrivateProfileIntA", k_GetPrivateProfileIntA }, { "kernel32", "GetProfileIntA", k_GetProfileIntA },
    { "kernel32", "WritePrivateProfileStringA", k_WritePrivateProfileStringA },
    { "kernel32", "WriteProfileStringA", k_WriteProfileStringA },
    { "kernel32", "GetSystemInfo", k_GetSystemInfo }, { "kernel32", "GlobalMemoryStatus", k_GlobalMemoryStatus },
    { "kernel32", "GlobalMemoryStatusEx", k_GlobalMemoryStatusEx },
    { "kernel32", "InitializeCriticalSectionAndSpinCount", k_InitCritSecSpin },
    { "kernel32", "GetVersionExA", k_GetVersionExA }, { "kernel32", "GetCurrencyFormatA", k_GetCurrencyFormatA },
#endif
    { "kernel32", "GetTickCount", k_GetTickCount }, { "kernel32", "Sleep", k_Sleep },
    { "kernel32", "InitializeCriticalSection", k_CritSec }, { "kernel32", "EnterCriticalSection", k_CritSec },
    { "kernel32", "LeaveCriticalSection", k_CritSec }, { "kernel32", "DeleteCriticalSection", k_CritSec },
    { "kernel32", "lstrlenA", k_lstrlenA }, { "kernel32", "lstrlen", k_lstrlenA }, { "kernel32", "lstrlenW", k_lstrlenW },
    { "kernel32", "lstrcpyA", k_lstrcpyA }, { "kernel32", "lstrcpy", k_lstrcpyA },
    { "kernel32", "lstrcatA", k_lstrcatA }, { "kernel32", "lstrcat", k_lstrcatA },
    { "kernel32", "lstrcmpA", k_lstrcmpA }, { "kernel32", "lstrcmp", k_lstrcmpA },
    { "kernel32", "lstrcmpiA", k_lstrcmpiA }, { "kernel32", "lstrcmpi", k_lstrcmpiA },
    { "kernel32", "GetEnvironmentVariableA", k_GetEnvironmentVariableA },
    { "kernel32", "SetEnvironmentVariableA", k_SetEnvironmentVariableA },
    { "kernel32", "RtlMoveMemory", k_RtlMoveMemory }, { "kernel32", "RtlZeroMemory", k_RtlZeroMemory },
    { "kernel32", "RtlFillMemory", k_RtlFillMemory }, { "ntdll", "RtlFillMemory", k_RtlFillMemory },
    { "ntdll", "RtlMoveMemory", k_RtlMoveMemory }, { "ntdll", "RtlZeroMemory", k_RtlZeroMemory }, { "ntdll", "RtlCopyMemory", k_RtlMoveMemory },
    { "kernel32", "GetCurrentProcessId", k_GetCurrentProcessId }, { "kernel32", "MulDiv", k_MulDiv },
    { "kernel32", "GetLastError", k_GetLastError }, { "kernel32", "SetLastError", k_SetLastError },
    { "kernel32", "SetLastErrorEx", k_SetLastError }, { "kernel32", "Beep", k_Beep },
    { "oleaut32", "SysAllocString", o_SysAllocString }, { "oleaut32", "SysAllocStringLen", o_SysAllocStringLen },
    { "oleaut32", "SysAllocStringByteLen", o_SysAllocStringByteLen }, { "oleaut32", "SysStringLen", o_SysStringLen },
    { "oleaut32", "SysStringByteLen", o_SysStringByteLen }, { "oleaut32", "SysFreeString", o_SysFreeString },
    { "oleaut32", "SysReAllocString", o_SysReAllocString }, { "oleaut32", "SysReAllocStringLen", o_SysReAllocStringLen },
    { "kernel32", "QueryPerformanceCounter", k_QueryPerformanceCounter },
    { "kernel32", "QueryPerformanceFrequency", k_QueryPerformanceFrequency },
    { "kernel32", "GetComputerNameA", k_GetComputerNameA }, { "kernel32", "GetTempPathA", k_GetTempPathA },
    { "advapi32", "GetUserNameA", a_GetUserNameA },
    { "winmm", "timeGetTime", k_GetTickCount },
    { 0, 0, 0 }
};
static const char *win_libs[] __attribute__((unused)) = { "kernel32", "user32", "gdi32", "advapi32", "shell32", "winmm", "ole32",
                                  "oleaut32", "comdlg32", "comctl32", "shlwapi", "version", "msvbvm60", "msimg32",
                                  "wininet", "shfolder", "olepro32", "mpr", "ntdll", "uxtheme", "imm32", "winspool.drv",
                                  /* GDI+: Linux may have Mono's libgdiplus.so, which takes the handles of Windows
                                   * and crashes (robot: GdipCreateBitmapFromHBITMAP of a Picture.Handle) */
                                  "gdiplus",
                                  /* Direct3D 11 (the forms runtime, d3d11.inc): an entry Windows 7's DLLs have not -
                                     CreateDXGIFactory2, DXGIGetDebugInterface1 of Windows 8.1 - is 453 there, as in VB6
                                     (Phase 58b, VB-TESTS/DEV-58b/dbg) */
                                  "d3d11", "dxgi", "d3dcompiler_47", 0 };

vb_apiext (*vb_api_hook)(const char *lib, const char *name);
vb_i64 (*vb_realobj_hook)(vb_i32 h);              /* (Windows) a pen / brush / font of the runtime as Windows' own, or 0 */
double vb_api_dres;
int vb_api_dres_set;
vbs vb_api_sres;
int vb_api_sres_set;

/* procedures that call a procedure of the program by its AddressOf number (on every system; on
 * Windows a real procedure address goes on to the real one) */
#if defined(_WIN32) && defined(_WIN64)
static vb_i64 real_int(vb_i64 v);
/* an address in a Type of 32-bit Windows (a String, a VarPtr number): the real one; else the number as it is
   (GlobalLock's, sign-extended) */
static void *x64_res(int addr) { return (void *)(intptr_t)real_int(addr); }
#endif
#ifndef _WIN32
static int zip_call(vb_i64 h, const vb_i32 *v, int nv, vb_i64 *ret);   /* (winapi.inc: ZipArchive's thunk, Phase 59) */
#endif
static vb_i64 u_CallWindowProc(vb_i32 argc, vb_dllarg *a, const char *real)
{
    vb_i64 h = argc > 0 ? (a[0].kind == VBD_DBL ? (vb_i64)a[0].d : a[0].i) : 0;
    vb_i32 v[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 4 && i + 1 < argc; i++) v[i] = (vb_i32)(a[i + 1].kind == VBD_DBL ? (vb_i64)a[i + 1].d : a[i + 1].i);
    if (vb_callback_fn(h)) return vb_callback(h, 4, v);
    { vb_i64 r; if (mst_call(h, v, &r)) return r; }   /* (wqweto's MST: done here, Phase 36; Windows too) */
#if defined(_WIN32) && defined(_WIN64)
    {   /* 64-bit Windows: the full wParam / lParam of the message, a procedure above 4 GB by its number (winui.c) */
        extern long long lbw_callwndproc(int wide, long long proc, long long h, long long m, long long wp, long long lp);
        return lbw_callwndproc(real[14] == 'W', h, v[0], v[1], v[2], v[3]);
    }
#endif
#ifdef _WIN32
    /* a thunk of machine code the program wrote (PUSH imm32 ..., CALL rel32, RET 10h: CallInterface of ANDRay,
       fafalone's ShellControls) that calls a slot of the "vtable" of an object of this runtime (ObjPtr(Me): its first
       field is the class of the runtime, no vtable of COM): no code there - the call is not made, E_NOINTERFACE (the
       IOleInPlaceActiveObject of a user control: QueryInterface fails, as without an OLE container) */
    if (real_mem(h, 16)) {
        const unsigned char *p = (const unsigned char *)(intptr_t)h;
        int k = 0;
        while (k < 12 && p[0] == 0x68 && real_mem((vb_i64)(intptr_t)(p + 5), 1)) { p += 5; k++; }
        if (k > 0 && p[0] == 0xE8) {
            int rel; memcpy(&rel, p + 1, 4);
            vb_i64 target = (vb_i64)(intptr_t)(p + 5) + rel;
            extern int lbw_native_proc(long long h);
            if (!lbw_native_proc(target)) {
                if (getenv("VBRT_TRACE")) { fprintf(stderr, "thunk: call of %p, no code: E_NOINTERFACE\n", (void *)(intptr_t)target); fflush(stderr); }
                return (vb_i32)0x80004002;
            }
        }
    }
    void *u = vbos_dlopen("user32.dll");
    typedef intptr_t (__stdcall *cwp)(void *, void *, unsigned, uintptr_t, intptr_t);
    cwp f = u ? (cwp)vbos_dlsym(u, real) : 0;
    if (!f) return 0;
    /* machine code of the program that writes an object of its own making into an object variable whose VarPtr it
       got (wqweto's InitAddressOfMethod of PrintersCombo / OpenGridEX20: a block with a vtable after VB6's objects,
       put at VarPtr(InitAddressOfMethod)): no object of the runtime - the variable stays Nothing, as on Linux, where
       that code does not run (a crash in vb_ocast before) */
    vbobj *os[4] = { 0 }, ov[4] = { 0 };
    for (int i = 0; i < 4 && i + 1 < argc; i++)
        if (a[i + 1].kind == VBD_INT && a[i + 1].i) { args xa = { &a[i + 1], 1, 0 }; if ((os[i] = obj_slot(&xa, 0))) ov[i] = *os[i]; }
    vb_i64 r = f((void *)(intptr_t)h, (void *)(intptr_t)v[0], (unsigned)v[1], (uintptr_t)(unsigned)v[2], (intptr_t)v[3]);
    for (int i = 0; i < 4; i++)
        if (os[i] && *os[i] != ov[i]) {
            /* an object of COM (IUnknown: the subclass of wqweto's InitSubclassingThunk, whose Release takes it out): that
               object, as VB6 (Phase 49); else Nothing */
            vbobj mine = own_raw((vb_i64)(intptr_t)*os[i]);
            if (mine) { *os[i] = mine; continue; }   /* (an ObjPtr of ours: our object, no reference - VB6) */
            vbobj w = com_ptr_like((vb_i64)(intptr_t)*os[i]) ? vb_com_from_unk((void *)*os[i]) : 0;
            if (getenv("VBRT_TRACE")) { fprintf(stderr, "thunk: wrote %p into an object variable: %s\n", (void *)*os[i], w ? "an object of COM" : "Nothing"); fflush(stderr); }
            *os[i] = w ? (vb_oaddref(w), w) : 0;
        }
    return r;
#else
    { vb_i64 r; if (zip_call(h, v, argc - 1, &r)) return r; }
    /* Linux: a window of a class of the program or a subclassed form / control (winapi_wnd.inc, winapi_ext.inc) */
    if (vb_api_hook) { vb_apiext f = vb_api_hook("user32", "CallWindowProcA"); if (f) return f(argc, a); }
    (void)real;
#endif
    return 0;
}
static vb_i64 u_CallWindowProcA(vb_i32 argc, vb_dllarg *a) { return u_CallWindowProc(argc, a, "CallWindowProcA"); }
static vb_i64 u_CallWindowProcW(vb_i32 argc, vb_dllarg *a) { return u_CallWindowProc(argc, a, "CallWindowProcW"); }
static const struct { const char *lib, *name; vb_apiext fn; } cb_apis[] = {
    { "user32", "CallWindowProcA", u_CallWindowProcA }, { "user32", "CallWindowProcW", u_CallWindowProcW },
    { 0, 0, 0 }
};

void *vb_dllarg_ptr(vb_dllarg *a, vb_i32 size)
{
    switch (a->kind) {
    case VBD_PTR: return a->p;
    case VBD_INT: return a->i ? ptr_arg(a->i, size) : 0;
    }
    return 0;
}

static void lib_key(const char *lib, char *out, size_t n)
{
    const char *b = lib;
    for (const char *p = lib; *p; p++) if (*p == '\\' || *p == '/') b = p + 1;
    size_t k = 0;
    for (; *b && k < n - 1; b++) out[k++] = (char)tolower((unsigned char)*b);
    out[k] = 0;
    if (k > 4 && !strcmp(out + k - 4, ".dll")) out[k - 4] = 0;
}

static void entry_error(vb_declare *d, int number)
{
    char msg[512];
    if (number == 453) snprintf(msg, sizeof msg, "Can't find DLL entry point %s in %s", d->entry, d->lib);
    else snprintf(msg, sizeof msg, "File not found: %s", d->lib);
    if (number != 453) vb_lastdllerr = 0;       /* (VB6: the DLL not found leaves 0) */
    if (getenv("VBRT_TRACE")) { fprintf(stderr, "%s\n", msg); fflush(stderr); }
    vb_i32 m = vb_mark();
    vb_raise_full(number, vb_stmp(0), vb_sfromutf8(msg));
    vb_release(m);
}

/* msvbvm60's VarPtr, GetMem / PutMem, __vbaCopyBytes: here on every system - Linux has no msvbvm60, Wine neither,
 * a 64-bit program cannot load the 32-bit one of Windows (fafalone's Lems64 on win64: "File not found: msvbvm60"),
 * and VarPtr's numbers must be the runtime's own (the map of VarPtr / StrPtr) */
/* VarPtr / VarPtrArray of msvbvm60: the address of the variable, as the VarPtr of VB */
static vb_i64 v_VarPtr(args *x) { void *p = a_ptr(x, 0, 4); return p ? vb_varptr(p, 16) : 0; }
static vb_i64 v_vbaCopyBytes(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 0);
    if (bstr_copy(x, 1, 2, n)) return 0;
    void *d = n > 0 ? a_ptr(x, 1, n) : 0, *s = n > 0 ? a_ptr(x, 2, n) : 0;
    if (d && s) memmove(d, s, (size_t)n);
    return 0;
}
static vb_i64 v_vbaCopyBytesZero(args *x)
{
    vb_i32 n = (vb_i32)a_int(x, 0);
    void *d = n > 0 ? a_ptr(x, 1, n) : 0, *s = n > 0 ? a_ptr(x, 2, n) : 0;
    if (d && s) { memmove(d, s, (size_t)n); memset(s, 0, (size_t)n); }
    return 0;
}
static vb_i64 v_GetMem4(args *x) { if (bstr_copy(x, 1, 0, 4)) return 0;
    if (var_word(x, 1, 0, 4)) return 0;         /* (MemLong(VarPtr(v) + 8): VB6's word of the Variant - SimplyVBUnit) */
    void *s = a_ptr(x, 0, 4), *d = a_ptr(x, 1, 4); if (s && d) memmove(d, s, 4); return 0; }
static vb_i64 v_GetMem2(args *x) { void *s = a_ptr(x, 0, 2), *d = a_ptr(x, 1, 2); if (s && d) memmove(d, s, 2); return 0; }
static vb_i64 v_GetMem8(args *x) { void *s = a_ptr(x, 0, 8), *d = a_ptr(x, 1, 8); if (s && d) memmove(d, s, 8); return 0; }
static vb_i64 v_PutMem8(args *x)            /* PutMem8 p, ByVal c As Currency: its 8 bytes (VBD_CUR: the 64-bit number) */
{
    void *d = a_ptr(x, 0, 8);
    vb_i64 v = x->n > 1 ? (x->a[1].kind == VBD_DBL ? (vb_i64)x->a[1].d : x->a[1].i) : 0;
    if (d) memcpy(d, &v, 8);
    return 0;
}
static vb_i64 v_vbaAryMove(args *x) { (void)x; return 0; }   /* (done in call(): its array argument) */
static vb_i64 v_GetMem1(args *x) { void *s = a_ptr(x, 0, 1), *d = a_ptr(x, 1, 1); if (s && d) memmove(d, s, 1); return 0; }
/* __vbaObjSetAddref(dst As Any, ByVal ptr): the object variable dst gets the object of the pointer, with a reference of
   its own (Set without QueryInterface: The trick's CustomRenderer casts cSink to ID2D1SimplifiedGeometrySink and
   DirectWrite's drawing effect to its CColorEffect with it). The variable itself is set here (vb_oset), so that the
   old object is released and the new one counted; the slot of the call is left as it was (nothing after the call) */
static vb_i64 v_ObjSetAddref(args *x)
{
    if (x->n < 2) return 0;
    vb_dllarg *a = &x->a[0];
    vb_i64 src = a_int(x, 1);
    vbobj *ov = a->kind == VBD_PTR && a->s ? (vbobj *)a->s : 0;
    if (!ov) {                                  /* not an object variable: the number, as PutMem4 */
        vb_i32 *d = (vb_i32 *)a_ptr(x, 0, 4);
        if (d) *d = (vb_i32)src;
        return src;
    }
    vbobj o = 0;
    if (src) {
        vbobj po = objptr_obj(src);
        if (po) o = po;                         /* the ObjPtr of an object of the program */
#ifdef _WIN32
        else if (real_mem(src, 4)) {            /* an interface of COM (an object of ours through COM: that object) */
            void *p = (void *)(intptr_t)src;
            ((unsigned long (__stdcall *)(void *))(*(void ***)p)[1])(p);
            o = vb_com_from_unk(p);             /* (a statement temporary that took the reference) */
        }
#endif
        else { vb_raise(5); return 0; }
    }
    vb_oset(ov, o);
    return src;
}
static vbvar *var_target(args *x, int i, vb_i32 *off);
static void var_set_sa(vbvar *v, vb_i32 p);
static vb_i64 v_PutMem4(args *x) {
    /* PutMem4 VarPtrArray(a()), VarPtr(sa) (0: let go): a() over the memory sa describes, as CopyMemory's arr_overlay */
    if (x->n == 2 && x->a[0].kind == VBD_INT && x->a[0].i) {
        vb_i64 at = x->a[0].i;
        amap *m;
        if (sizeof(void *) == 4) { int j = map_hget((void *)(uintptr_t)at, 3); m = j >= 0 ? &maps[j] : 0; }
        else { m = map_find(at, 4); if (m && (m->kind != 3 || m->fake != at)) m = 0; }
        if (m) { arr_from_sa((vbarr *)m->real, (vb_i32)a_int(x, 1)); return 0; }
    }
    { vb_i32 off = -1; vbvar *pv = var_target(x, 0, &off); if (pv && off == 8 && (pv->vt & VT_ARRAY)) { var_set_sa(pv, (vb_i32)a_int(x, 1)); return 0; } } vbs *ds = str_slot(x, 0); if (ds) { str_put_ptr(ds, (vb_i32)a_int(x, 1)); return 0; } { vbobj *od = obj_slot(x, 0); if (od) { obj_put_ptr(od, (vb_i32)a_int(x, 1)); return 0; } } vb_i32 *d = (vb_i32 *)a_ptr(x, 0, 4); if (d) *d = (vb_i32)a_int(x, 1); return 0; }
/* a Variant of the program an argument stands for: ByRef (the buffer of call()) or its VarPtr (kind 6) + off */
static vbvar *var_target(args *x, int i, vb_i32 *off)
{
    if (i >= x->n) return 0;
    if (x->a[i].kind == VBD_PTR)
        for (int k = 0; k < cur_nvars; k++) if (cur_vars[k].buf == x->a[i].p) { *off = 0; return cur_vars[k].v; }
    if (x->a[i].kind != VBD_INT || !x->a[i].i) return 0;
    amap *m = map_find(x->a[i].i, 1);
    if (!m || m->kind != 6) return 0;
    *off = (vb_i32)(x->a[i].i - m->fake);
    return (vbvar *)m->real;
}
/* VariantType(v) = vt (PutMem2 of SimplyVBUnit's type library): the type of the Variant, its value not freed (VB6);
   MemLong(VarPtr(v) + 8) = VarPtr(sa) of a Variant whose type is an array: the array over the memory the SAFEARRAY
   sa describes (arr_from_sa: ArrayEnumerator / GetArrayElement of SimplyVBUnit - the bytes of a pointer were a crash) */
static void var_set_vt(vbvar *v, vb_u16 vt)
{
    if ((v->vt & VT_ARRAY) && v->u.a && v->u.a->fixed == VBA_EXTERN) { vb_afree(v->u.a); free(v->u.a); }
    memset(&v->u, 0, sizeof v->u);
    v->vt = vt; v->pad = 0;
}
static void var_set_sa(vbvar *v, vb_i32 p)
{
    vbarr *a = v->u.a;
    if (!p) { if (a) { vb_afree(a); free(a); } v->u.a = 0; return; }
    if (!a && !(a = (vbarr *)calloc(1, sizeof *a))) return;
    vb_i32 et = v->vt & ~VT_ARRAY;
    a->kind = et == VT_VARIANT ? VBA_VAR : et == VT_BSTR ? VBA_STR : (et == VT_DISPATCH || et == 13) ? VBA_OBJ : VBA_PLAIN;
    a->esz = 0;
    v->u.a = a;
    arr_from_sa(a, p);
}
/* CopyMemory ByVal VarPtr(v) + 8, VarPtr(sa), 4 and CopyMemory ByVal VarPtr(v), vType, 2: the SAFEARRAY of the array
   a Variant is and its type, as PutMem4 / PutMem2 do (LaVolpe's array serialization: the pointer first, while the
   Variant is still Empty, then the type - robot p48, a crash in vb_acopy). A pointer of a Variant that is not an array
   yet waits for its type; the other bytes of a Variant stay as they were written (a type that is not of an array) */
static struct { vbvar *v; vb_i32 sa; } var_pend[16];
static int var_put_word(args *x, vb_i32 n)
{
    if ((n != 2 && n != 4) || x->n < 2 || x->a[0].kind != VBD_INT) return 0;
    vb_i32 off = -1;
    vbvar *pv = var_target(x, 0, &off);
    if (!pv) return 0;
    const void *s = a_ptr(x, 1, n);
    if (!s) return 0;
    int k, slot = -1;
    for (k = 0; k < 16; k++) if (var_pend[k].v == pv) slot = k;
    if (off == 8 && n == 4) {
        vb_i32 p; memcpy(&p, s, 4);
        if (pv->vt & VT_ARRAY) { if (slot >= 0) var_pend[slot].v = 0; var_set_sa(pv, p); return 1; }
        if (pv->vt != VT_EMPTY) return 0;
        if (slot < 0) for (k = 0; k < 16 && slot < 0; k++) if (!var_pend[k].v) slot = k;
        if (slot < 0) slot = 0;
        var_pend[slot].v = p ? pv : 0; var_pend[slot].sa = p;
        return 1;
    }
    if (off == 0 && n == 2) {
        vb_u16 vt; memcpy(&vt, s, 2);
        if (!(vt & VT_ARRAY) && !(pv->vt & VT_ARRAY) && slot < 0) return 0;
        var_set_vt(pv, vt);
        if (slot >= 0) { if (vt & VT_ARRAY) var_set_sa(pv, var_pend[slot].sa); var_pend[slot].v = 0; }
        return 1;
    }
    return 0;
}
static vb_i64 v_PutMem2(args *x) {
    { vb_i32 off; vbvar *pv = var_target(x, 0, &off); if (pv && off == 0) { var_set_vt(pv, (vb_u16)a_int(x, 1)); return 0; } } vb_i16 *d = (vb_i16 *)a_ptr(x, 0, 2); if (d) *d = (vb_i16)a_int(x, 1); return 0; }
static vb_i64 v_PutMem1(args *x) { vb_u8 *d = (vb_u8 *)a_ptr(x, 0, 1); if (d) *d = (vb_u8)a_int(x, 1); return 0; }

static const struct { const char *name; apifn fn; } vbvm_apis[] = {
    { "VarPtr", v_VarPtr }, { "__vbaCopyBytes", v_vbaCopyBytes }, { "__vbaCopyBytesZero", v_vbaCopyBytesZero },
    { "GetMem8", v_GetMem8 }, { "PutMem8", v_PutMem8 }, { "__vbaAryMove", v_vbaAryMove },
    { "GetMem4", v_GetMem4 }, { "GetMem2", v_GetMem2 }, { "GetMem1", v_GetMem1 },
    { "PutMem4", v_PutMem4 }, { "PutMem2", v_PutMem2 }, { "PutMem1", v_PutMem1 }, { "__vbaObjSetAddref", v_ObjSetAddref }, { 0, 0 }
};

#ifndef _WIN32
#include <setjmp.h>
static jmp_buf *native_jb;                      /* (call: the call of a shared object of Linux that runs) */
#endif
/* the end of a procedure of the program a shared object of Linux called (cgen NA_) with an error: back to the
   Declare that called that library, the error with it, as VB6's error goes up through the frames of the DLL */
void vb_native_cb_error(void)
{
#ifndef _WIN32
    if (vb_errpend && native_jb) longjmp(*native_jb, 1);
#endif
    if (vb_errpend) vb_unhandled();
}
#include "winapi.inc"

#ifndef _WIN32
/* ---------------------------------------------------------------- the W procedures on Linux (Phase 20.17)
 * A W procedure whose A one is here goes through it (state 5): its strings are UTF-16 (StrPtr, the LPWSTR of a type
 * library), the A one's ANSI. The spec of each argument, separated by commas: "-" as it is, "i" a string it reads
 * (a number below 65536 stays: MAKEINTRESOURCE, an atom), "oN" a buffer it writes of as many characters as argument N
 * says ("o=N": N characters), "c" the number of characters of the "i" before it (-1: up to the 0). flags: 1 the
 * result is the length of the "o" string in characters */
typedef struct { const char *lib, *name, *aname, *spec; int flags; vb_declare ad; } wspec;
static wspec wspecs[] = {
    { "user32", "SetWindowTextW", "SetWindowTextA", "-,i", 0 },
    { "user32", "GetWindowTextW", "GetWindowTextA", "-,o2,-", 1 },
    { "user32", "GetWindowTextLengthW", "GetWindowTextLengthA", "-", 0 },
    { "user32", "FindWindowW", "FindWindowA", "i,i", 0 },
    { "user32", "FindWindowExW", "FindWindowExA", "-,-,i,i", 0 },
    { "user32", "GetClassNameW", "GetClassNameA", "-,o2,-", 1 },
    { "user32", "SetPropW", "SetPropA", "-,i,-", 0 },
    { "user32", "GetPropW", "GetPropA", "-,i", 0 },
    { "user32", "RemovePropW", "RemovePropA", "-,i", 0 },
    { "user32", "MessageBoxW", "MessageBoxA", "-,i,i,-", 0 },
    { "user32", "DrawTextW", "DrawTextA", "-,i,c,-,-", 0 },
    { "user32", "DrawTextExW", "DrawTextExA", "-,i,c,-,-,-", 0 },
    { "user32", "LoadCursorW", "LoadCursorA", "-,i", 0 },
    { "user32", "LoadIconW", "LoadIconA", "-,i", 0 },
    { "user32", "LoadImageW", "LoadImageA", "-,i,-,-,-,-", 0 },
    { "user32", "LoadBitmapW", "LoadBitmapA", "-,i", 0 },
    { "user32", "CreateWindowExW", "CreateWindowExA", "-,i,i,-,-,-,-,-,-,-,-,-", 0 },
    { "user32", "UnregisterClassW", "UnregisterClassA", "i,-", 0 },
    { "user32", "RegisterWindowMessageW", "RegisterWindowMessageA", "i", 0 },
    { "user32", "AppendMenuW", "AppendMenuA", "-,-,-,i", 0 },
    { "user32", "InsertMenuW", "InsertMenuA", "-,-,-,-,i", 0 },
    { "user32", "ModifyMenuW", "ModifyMenuA", "-,-,-,-,i", 0 },
    { "user32", "CharUpperW", "CharUpperA", "-", 0 },
    { "gdi32", "TextOutW", "TextOutA", "-,-,-,i,c", 0 },
    { "user32", "TabbedTextOutW", "TabbedTextOutA", "-,-,-,i,c,-,-,-", 0 },
    { "gdi32", "GetTextExtentPoint32W", "GetTextExtentPoint32A", "-,i,c,-", 0 },
    { "gdi32", "GetTextExtentPointW", "GetTextExtentPoint32A", "-,i,c,-", 0 },
    { "gdi32", "CreateFontW", "CreateFontA", "-,-,-,-,-,-,-,-,-,-,-,-,-,i", 0 },
    { "gdi32", "AddFontResourceW", "AddFontResourceA", "i", 0 },
    { "gdi32", "RemoveFontResourceW", "RemoveFontResourceA", "i", 0 },
    { "gdi32", "CreateDCW", "CreateDCA", "i,i,i,-", 0 },
    { "kernel32", "GetModuleFileNameW", "GetModuleFileNameA", "-,o2,-", 1 },
    { "kernel32", "GetModuleHandleW", "GetModuleHandleA", "i", 0 },
    { "kernel32", "LoadLibraryW", "LoadLibraryA", "i", 0 },
    { "kernel32", "LoadLibraryExW", "LoadLibraryExA", "i,-,-", 0 },
    { "kernel32", "GetFileAttributesW", "GetFileAttributesA", "i", 0 },
    { "kernel32", "SetFileAttributesW", "SetFileAttributesA", "i,-", 0 },
    { "kernel32", "CreateDirectoryW", "CreateDirectoryA", "i,-", 0 },
    { "kernel32", "RemoveDirectoryW", "RemoveDirectoryA", "i", 0 },
    { "kernel32", "DeleteFileW", "DeleteFileA", "i", 0 },
    { "kernel32", "CopyFileW", "CopyFileA", "i,i,-", 0 },
    { "kernel32", "MoveFileW", "MoveFileA", "i,i", 0 },
    { "kernel32", "CreateFileW", "CreateFileA", "i,-,-,-,-,-,-", 0 },
    { "kernel32", "GetDriveTypeW", "GetDriveTypeA", "i", 0 },
    { "kernel32", "GetVolumeInformationW", "GetVolumeInformationA", "i,o2,-,-,-,-,o7,-", 0 },
    { "kernel32", "GetDiskFreeSpaceExW", "GetDiskFreeSpaceExA", "i,-,-,-", 0 },
    { "kernel32", "GetDiskFreeSpaceW", "GetDiskFreeSpaceA", "i,-,-,-,-", 0 },
    { "kernel32", "GetTempPathW", "GetTempPathA", "-,o0", 1 },
    { "kernel32", "GetCurrentDirectoryW", "GetCurrentDirectoryA", "-,o0", 1 },
    { "kernel32", "SetCurrentDirectoryW", "SetCurrentDirectoryA", "i", 0 },
    { "kernel32", "GetEnvironmentVariableW", "GetEnvironmentVariableA", "i,o2,-", 1 },
    { "kernel32", "SetEnvironmentVariableW", "SetEnvironmentVariableA", "i,i", 0 },
    { "kernel32", "ExpandEnvironmentStringsW", "ExpandEnvironmentStringsA", "i,o2,-", 0 },
    { "kernel32", "GetShortPathNameW", "GetShortPathNameA", "i,o2,-", 1 },
    { "kernel32", "GetLongPathNameW", "GetLongPathNameA", "i,o2,-", 1 },
    { "kernel32", "GetFullPathNameW", "GetFullPathNameA", "i,-,o1,-", 1 },
    { "kernel32", "GetTempFileNameW", "GetTempFileNameA", "i,i,-,o=260", 0 },
    { "kernel32", "GetPrivateProfileStringW", "GetPrivateProfileStringA", "i,i,i,o4,-,i", 1 },
    { "kernel32", "WritePrivateProfileStringW", "WritePrivateProfileStringA", "i,i,i,i", 0 },
    { "kernel32", "GetPrivateProfileIntW", "GetPrivateProfileIntA", "i,i,-,i", 0 },
    { "kernel32", "OutputDebugStringW", "OutputDebugStringA", "i", 0 },
    { "kernel32", "CreateMutexW", "CreateMutexA", "-,-,i", 0 },
    { "kernel32", "OpenMutexW", "OpenMutexA", "-,-,i", 0 },
    { "kernel32", "CreateEventW", "CreateEventA", "-,-,-,i", 0 },
    { "kernel32", "GetLocaleInfoW", "GetLocaleInfoA", "-,-,o3,-", 1 },
    { "kernel32", "SetConsoleTitleW", "SetConsoleTitleA", "i", 0 },
    { "shell32", "ShellExecuteW", "ShellExecuteA", "-,i,i,i,i,-", 0 },
    { "shell32", "SHGetSpecialFolderPathW", "SHGetSpecialFolderPathA", "-,o=260,-,-", 0 },
    { "shell32", "SHGetFolderPathW", "SHGetFolderPathA", "-,-,-,-,o=260", 0 },
    { "shell32", "SHGetPathFromIDListW", "SHGetPathFromIDListA", "-,o=260", 0 },
    { "shlwapi", "PathFileExistsW", "PathFileExistsA", "i", 0 },
    { "shlwapi", "PathIsDirectoryW", "PathIsDirectoryA", "i", 0 },
    { "advapi32", "RegOpenKeyExW", "RegOpenKeyExA", "-,i,-,-,-", 0 },
    { "advapi32", "RegOpenKeyW", "RegOpenKeyA", "-,i,-", 0 },
    { "advapi32", "RegCreateKeyExW", "RegCreateKeyExA", "-,i,-,i,-,-,-,-,-", 0 },
    { "advapi32", "RegCreateKeyW", "RegCreateKeyA", "-,i,-", 0 },
    { "advapi32", "RegDeleteKeyW", "RegDeleteKeyA", "-,i", 0 },
    { "advapi32", "RegDeleteValueW", "RegDeleteValueA", "-,i", 0 },
    { 0, 0, 0, 0, 0 }
};
static wspec *wspec_find(const char *lib, const char *name)
{
    for (int i = 0; wspecs[i].lib; i++)
        if (!strcmp(wspecs[i].lib, lib) && !strcmp(wspecs[i].name, name)) return &wspecs[i];
    return 0;
}
static vb_i64 call(vb_declare *d, vb_i32 argc, vb_dllarg *argv, int *ok, int rk, double *dres);
static const vb_wchar *warg(const vb_dllarg *a, vb_i32 bytes)
{
    if (a->kind == VBD_INT) return a->i ? (const vb_wchar *)vb_ptr_resolve(a->i, bytes) : 0;
    if (a->kind == VBD_PTR) return (const vb_wchar *)a->p;
    return 0;
}
static vb_i64 wcall(wspec *ws, vb_i32 argc, vb_dllarg *argv, int *ok, int rk, double *dres)
{
    if (!ws->ad.lib) { ws->ad.lib = ws->lib; ws->ad.entry = ws->aname; }
    if (argc > 16) { vb_raise(450); return 0; }
    vb_dllarg b[16];
    char *buf[16] = { 0 };
    int out[16], outcap[16], nin = -1;
    vb_i32 mk = vb_mark();
    const char *sp = ws->spec;
    for (int i = 0; i < argc; i++) {
        b[i] = argv[i]; out[i] = 0; outcap[i] = 0;
        char t = sp && *sp ? *sp : '-';
        if (t == 'i' && (argv[i].kind == VBD_INT || argv[i].kind == VBD_PTR)) {
            if (argv[i].kind == VBD_INT && (vb_u64)argv[i].i < 0x10000) { nin = -1; }   /* MAKEINTRESOURCE / atom */
            else {
                const vb_wchar *w = warg(&argv[i], 2);
                if (w) {
                    vb_i32 n = 0; while (w[n]) n++;
                    vbs t1 = { (vb_wchar *)w, n, 0 };
                    int an = 0; char *ac = vb_stoansi(t1, &an);
                    buf[i] = (char *)malloc((size_t)an + 1);
                    if (buf[i]) { memcpy(buf[i], ac, (size_t)an); buf[i][an] = 0; }
                    b[i].kind = VBD_PTR; b[i].p = buf[i]; b[i].i = 0;
                    nin = i;
                } else nin = -1;
            }
        } else if (t == 'o') {
            int cap = 0;
            if (sp[1] == '=') cap = atoi(sp + 2);
            else { int k = atoi(sp + 1); if (k >= 0 && k < argc) cap = (int)(argv[k].kind == VBD_DBL ? argv[k].d : argv[k].i); }
            if (cap > 0 && cap < 0x1000000 && warg(&argv[i], 2)) {
                buf[i] = (char *)calloc(1, (size_t)cap * 2 + 4);
                out[i] = 1; outcap[i] = cap;
                b[i].kind = VBD_PTR; b[i].p = buf[i]; b[i].i = 0;
            }
        } else if (t == 'c' && nin >= 0 && b[i].kind == VBD_INT && b[i].i >= 0) {
            const vb_wchar *w = warg(&argv[nin], 2);
            vb_i32 n = (vb_i32)b[i].i, z = 0;
            if (w) { while (z < n && w[z]) z++; }
            vbs t1 = { (vb_wchar *)w, z, 0 };
            int an = 0; (void)vb_stoansi(t1, &an);
            b[i].i = an;
        }
        while (sp && *sp && *sp != ',') sp++;
        if (sp && *sp == ',') sp++;
    }
    vb_i64 r = call(&ws->ad, argc, b, ok, rk, dres);
    vb_i64 wl = -1;
    for (int i = 0; i < argc; i++) {
        if (!out[i] || !buf[i]) continue;
        size_t an = strnlen(buf[i], (size_t)outcap[i] * 2 + 2);
        vbs t1 = vb_sfromansi(buf[i], (int)an);
        vb_wchar *w = (vb_wchar *)warg(&argv[i], outcap[i] * 2);
        if (!w) continue;
        vb_i32 n = t1.len < outcap[i] - 1 ? t1.len : outcap[i] - 1;
        if (n < 0) n = 0;
        if (n) memcpy(w, t1.p, (size_t)n * 2);
        w[n] = 0;
        if (wl < 0) wl = n;
    }
    for (int i = 0; i < argc; i++) free(buf[i]);
    vb_release(mk);
    if ((ws->flags & 1) && wl >= 0 && r > 0) return wl;
    return r;
}
#endif

/* find the procedure once: state 1 = runtime procedure, 2 = shared object, -1 = error */
vb_apiext (*vb_api_first)(const char *lib, const char *name);
static vb_i64 api_missing(vb_i32 argc, vb_dllarg *argv) { (void)argc; (void)argv; return 0; }
/* a procedure of a DLL of Windows the runtime does (GetProcAddress, winapi.inc) */
static int api_known(const char *key, const char *name)
{
#ifndef _WIN32
    if (vb_api_first && vb_api_first(key, name)) return 1;
#endif
    for (int i = 0; cb_apis[i].lib; i++) if (!strcmp(cb_apis[i].lib, key) && !strcmp(cb_apis[i].name, name)) return 1;
#ifndef _WIN32
    for (int i = 0; apis[i].lib; i++) if (!strcmp(apis[i].lib, key) && !strcmp(apis[i].name, name)) return 1;
    for (int i = 0; apis2[i].lib; i++) if (!strcmp(apis2[i].lib, key) && !strcmp(apis2[i].name, name)) return 1;
    if (wspec_find(key, name)) return 1;
#endif
    return vb_api_hook && vb_api_hook(key, name) ? 1 : 0;
}
static int resolve(vb_declare *d)
{
    if (d->state) return d->state;
    char key[256];
    lib_key(d->lib, key, sizeof key);
#ifndef _WIN32
    /* the forms runtime's own procedures before the runtime's (SHFileOperationA, the shell's drag and drop: 20.20) */
    if (vb_api_first) { vb_apiext f = vb_api_first(key, d->entry); if (f) { d->fn = (void *)f; return d->state = 3; } }
#endif
    for (int i = 0; cb_apis[i].lib; i++)
        if (!strcmp(cb_apis[i].lib, key) && !strcmp(cb_apis[i].name, d->entry)) { d->fn = (void *)cb_apis[i].fn; return d->state = 3; }
    if (!strcmp(key, "msvbvm60"))
        for (int i = 0; vbvm_apis[i].name; i++)
            if (!strcmp(vbvm_apis[i].name, d->entry)) { d->fn = (void *)vbvm_apis[i].fn; return d->state = 1; }
#ifndef _WIN32                                  /* on Windows the real procedures of the DLLs */
    for (int pass = 0; pass < 2; pass++) {      /* the name, then with "A" as VB6 tries (MessageBox -> MessageBoxA) */
        char nm[300];
        snprintf(nm, sizeof nm, pass ? "%sA" : "%s", d->entry);
        for (int i = 0; apis[i].lib; i++)
            if (!strcmp(apis[i].lib, key) && !strcmp(apis[i].name, nm)) { d->fn = (void *)apis[i].fn; return d->state = 1; }
        for (int i = 0; apis2[i].lib; i++)
            if (!strcmp(apis2[i].lib, key) && !strcmp(apis2[i].name, nm)) { d->fn = (void *)apis2[i].fn; return d->state = 1; }
        if (vb_api_hook) { vb_apiext f = vb_api_hook(key, nm); if (f) { d->fn = (void *)f; return d->state = 3; } }
    }
#endif
#ifndef _WIN32
    if (vb_api_hook) { vb_apiext f = vb_api_hook(key, d->entry); if (f) { d->fn = (void *)f; return d->state = 3; } }
    {                                           /* a W procedure through its A one (wcall) */
        wspec *ws = wspec_find(key, d->entry);
        if (ws) { d->fn = (void *)ws; return d->state = 5; }
    }
#endif
#ifdef _WIN32
    /* VB6 loads the DLL of a Declare at its first call, also when the runtime does that procedure itself: a program
       that then asks GetModuleHandle for it finds it (wqweto's PrintersCombo: comctl32 after its DefSubclassProc #413,
       then GetProcAddress of SetWindowSubclass for its thunk - 0 before, a crash; Phase 49) */
    if (vb_api_hook && vb_api_hook(key, d->entry) && !vbos_dlopen(d->lib)) {
        char k2[300]; snprintf(k2, sizeof k2, "%s.dll", key); vbos_dlopen(k2);
    }
#endif
    if (vb_api_hook) { vb_apiext f = vb_api_hook(key, d->entry); if (f) { d->fn = (void *)f; return d->state = 3; } }
#ifndef _WIN32
    for (int i = 0; win_libs[i]; i++)
        if (!strcmp(win_libs[i], key)) {
            if (getenv("VBRT_API_MISSING")) {   /* (porting: each missing procedure listed once, then 0) */
                fprintf(stderr, "api-missing: %s %s\n", key, d->entry); fflush(stderr);
                d->fn = (void *)api_missing; return d->state = 3;
            }
            entry_error(d, 453); return 0;
        }
    char path[600];
    const char *tries[] = { "%s", "%s.so", "lib%s.so", 0 };
    void *h = 0;
    for (int i = 0; tries[i] && !h; i++) { snprintf(path, sizeof path, tries[i], i ? key : d->lib); h = dlopen(path, RTLD_NOW); }
    if (!h && !strchr(d->lib, '/')) {           /* the folder of the program, as Windows looks there first
                                                   (wqweto's VbYoga: Lib "yoga" -> libyoga.so next to it) */
        char exe[512]; ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
        if (n > 0) {
            exe[n] = 0;
            char *sl = strrchr(exe, '/');
            if (sl) *sl = 0;
            const char *t2[] = { "%s/%s.so", "%s/lib%s.so", 0 };
            for (int i = 0; t2[i] && !h; i++) { snprintf(path, sizeof path, t2[i], exe, key); h = dlopen(path, RTLD_NOW); }
        }
    }
    if (!h) { entry_error(d, 53); return 0; }
    low_register(h);
    d->fn = dlsym(h, d->entry);
    if (!d->fn && d->entry[0] == '_' && strchr(d->entry, '@')) {   /* "_YGNodeNew@0": a name of __stdcall of 32-bit
                                                                        Windows - the plain one on Linux */
        char nm[300]; snprintf(nm, sizeof nm, "%s", d->entry + 1);
        char *at = strrchr(nm, '@'); if (at) *at = 0;
        d->fn = dlsym(h, nm);
    }
    if (!d->fn) { entry_error(d, 453); return 0; }
    return d->state = 2;
#else
    /* Windows: the DLL itself (kernel32, user32, the user's own DLLs) */
    void *h = vbos_dlopen(d->lib);
    if (!h) { char k2[300]; snprintf(k2, sizeof k2, "%s.dll", key); h = vbos_dlopen(k2); }
    if (!h) { entry_error(d, 53); return 0; }
    d->fn = vbos_dlsym(h, d->entry);
    if (!d->fn) {                               /* VB6 tries the ANSI name too: MessageBox -> MessageBoxA */
        char a[300]; snprintf(a, sizeof a, "%sA", d->entry);
        d->fn = vbos_dlsym(h, a);
    }
    if (!d->fn) { entry_error(d, 453); return 0; }
    return d->state = 2;
#endif
}

#ifdef _WIN32
/* the forms runtime: 1 for a window of Windows that is none of the program's (no form, control or widget of Qt) */
int (*vb_hwnd_foreign)(vb_i32 h);
/* 64-bit Windows: CreateWindowEx of a class of Windows / comctl32 (Button, SysListView32 ...): a window of the forms
   runtime (winapi_ctl.inc, as on Linux), whose messages take the program's Types in their 32-bit layout - the 64-bit
   comctl32 read LVITEM, TVINSERTSTRUCT ... wrongly (w_sysctl); 0: not a class of those */
vb_i64 (*vb_syswnd_create)(vb_i32 argc, vb_dllarg *a, int wide, int *done);
/* the forms runtime: a window of the program a method of COM got (Direct2D's HWND render target, Direct3D's device):
   that form's client area is the DLL's to paint (realdc.inc rdc_mark_native) */
vb_i64 (*vb_native_target_hook)(vb_i64 h);     /* (another window for the DLL, or 0: a control's inside its border) */
/* (Phase 59b) the forms runtime: a message the program posted to one of its own windows (PostMessage of the forms
   runtime: its queue) for the program's PeekMessage / GetMessage of user32 (1: given, the MSG written), and its
   DispatchMessage (1: that window got it, *r its result) - wqweto's cWebView2 posts "cWebView2 Defer Event" to its
   host PictureBox and takes it back with PeekMessageW(msg, 0, 0, 0, PM_REMOVE): Windows' own queue never had it, the
   deferred events were lost */
int (*vb_postq_take)(vb_i32 argc, vb_dllarg *a, int get);
int vb_dll_real_depth;                          /* (> 0: inside a procedure of a DLL the program called: postq_run waits) */
int (*vb_postq_dispatch)(vb_i32 argc, vb_dllarg *a, vb_i64 *r);
/* the procedures of user32 whose first argument is a window, which the forms runtime gives for the program's */
static int hwnd_first(const char *e)
{
    static const char *const n[] = { "GetWindowPlacement", "SetWindowPlacement", "SetPropA", "GetPropA", "RemovePropA",
        "GetWindowRgn", "GetWindowTextA", "GetWindowTextLengthA", "SetWindowTextA", "ShowWindow", "IsWindow",
        "IsWindowVisible", "IsWindowEnabled", "IsIconic", "IsZoomed", "EnableWindow", "MoveWindow", "BringWindowToTop",
        "SetForegroundWindow", "SetActiveWindow", "GetParent", "SetParent", "DestroyWindow", "CloseWindow", "FlashWindow",
        "GetWindow", "GetClassNameA", "SetFocus", "InvalidateRect", "UpdateWindow", "RedrawWindow", "GetWindowLongA",
        "SetWindowLongA", "SetLayeredWindowAttributes", "SendMessageA", "SendMessageLongA", "SendMessageStringA",
        "SendMessageLong", "SendMessageString", "SendMessage", "PostMessageA", "PostMessage", "SendMessageTimeoutA",
        "SetWindowRgn", "GetWindowThreadProcessId", "MonitorFromWindow", "GetClassLongA", "SetClassLongA", "SetWindowWord",
        "GetWindowWord", "AnimateWindow", "EnumChildWindows", "GetWindowRect", "GetClientRect", "SetWindowPos",
        "ScreenToClient", "ClientToScreen", "GetWindowText", "SetWindowText", "GetClassName", "GetWindowLong",
        "SetWindowLong", "SetWindowSubclass", "#410", "GetWindowSubclass", "#411", "RemoveWindowSubclass", "#412",
        "DefSubclassProc", "#413", "GetWindowLongW", "SetWindowLongW", "GetClassLongW", "PostMessageW", "SendMessageW",
        "IsWindowUnicode", "SetPropW", "GetPropW", "RemovePropW", "GetClassNameW", 0 };   /* (GetClassNameW: Phase 59b) */
    for (int i = 0; n[i]; i++) if (!strcmp(n[i], e)) return 1;
    return 0;
}
static void *real_proc(vb_declare *d)
{
    void *h = d->lib ? vbos_dlopen(d->lib) : 0;
    if (!h && d->lib) { char k[300], k2[310]; lib_key(d->lib, k, sizeof k); snprintf(k2, sizeof k2, "%s.dll", k); h = vbos_dlopen(k2); }
    if (!h) return 0;
    void *f = vbos_dlsym(h, d->entry);
    if (!f) { char a[300]; snprintf(a, sizeof a, "%sA", d->entry); f = vbos_dlsym(h, a); }
    return f;
}
#endif
/* a ByVal LongLong of a Declare whose name says it is a pointer (lpString2, pData, lpBuf, SrcPtr ...: cgen marks it
   d = 1) holding a number of the map (VarPtr, StrPtr, AddressOf of an object file ...): the real address for the
   procedure, 64-bit (issue #13, Erol's ByVal lpString2 As LongLong) - a LongLong of another name stays a number */
static vb_i64 ll_addr(vb_i64 v)
{
    if (sizeof(void *) == 4 || v < FAKE_BASE || v > FAKE_TOP) return v;
    amap *m = map_find(v, 1);
    return m ? (vb_i64)(intptr_t)(m->real + (v - m->fake)) : v;
}
#ifdef _WIN32
/* an argument that is a VarPtr/StrPtr number: the real address for the DLL (64-bit Windows) */
static __attribute__((unused)) vb_i64 real_int(vb_i64 v)
{
    if (sizeof(void *) == 4 || v < FAKE_BASE || v > FAKE_TOP) return v;
    amap *m = map_find(v, 1);
    if (m) return (vb_i64)(intptr_t)(m->real + (v - m->fake));
    return v;
}
/* (64-bit Windows, Phase 50) an argument of a Declare that is a number of the map and also a real window or GDI object
   of Windows: the handle - the fake numbers grow from 1 MB over the handles of windows (an HWND of 0x1C022A: cAsyncSocket's
   helper window in GetWindowThreadProcessId / WSAAsyncSelect became an address, error 1400; GDI objects for the GDI
   libraries), a pointer of the program is not one */
#if defined(_WIN64)
/* (64-bit Windows, item 24) a handle that crypt32 / ncrypt / advapi32 / bcrypt gave the program (a return value, a
   ByRef Long it wrote) is that handle when the program gives it back, also when the number is one of the map too: an
   HCERTSTORE of the heap in the range of the fake numbers became another address (CertCloseStore crashed in crypt32;
   how often depended on where the heap put the store) */
static vb_i64 hreal[256]; static int nhreal;
static int hreal_lib(const vb_declare *d)
{
    char k[32];
    if (!d || !d->lib || d->lib[0] == '*') return 0;
    lib_key(d->lib, k, sizeof k);
    return !strcmp(k, "crypt32") || !strcmp(k, "ncrypt") || !strcmp(k, "advapi32") || !strcmp(k, "bcrypt");
}
static int hreal_has(vb_i64 v)
{
    int n = nhreal < 256 ? nhreal : 256;
    for (int i = 0; i < n; i++) if (hreal[i] == v) return 1;
    return 0;
}
static void hreal_add(vb_i64 v, vb_i64 fake_from)
{
    if (v < FAKE_BASE || v > FAKE_TOP || (v >= fake_from && v < next_fake) || hreal_has(v)) return;   /* (not a shadow just made) */
    amap *m = map_find(v, 1);
    if (m) { extern int lbw_crypt64_shadow(const void *p); if (lbw_crypt64_shadow(m->real + (v - m->fake))) return; }   /* (nor one of crypt64.c) */
    hreal[nhreal++ % 256] = v;
    if (nhreal >= 512) nhreal -= 256;
}
#endif
#if defined(_WIN64)
/* (Phase 59b) memory Windows gave the program below 2 GB (VirtualAlloc, HeapAlloc, GlobalAlloc / GlobalLock, LocalAlloc /
   LocalLock, CoTaskMemAlloc): its numbers are real addresses even where the map's numbers have reached them - the
   thunk wqweto's InitAddressOfMethod writes with CopyMemory into VirtualAlloc's memory (VbVncServer: 0x07A10000, a number
   of the map by then) went elsewhere, a crash in RtlMoveMemory */
static struct { vb_i64 a, n; } rmem[256];
static int nrmem;
static int rmem_has(vb_i64 v)
{
    int n = nrmem < 256 ? nrmem : 256;
    for (int i = 0; i < n; i++) if (v >= rmem[i].a && v < rmem[i].a + rmem[i].n) return 1;
    return 0;
}
static void rmem_note(const vb_declare *d, int argc, const vb_dllarg *argv, vb_i64 r)
{
    if (!d || !d->entry || r < FAKE_BASE || r > FAKE_TOP || rmem_has(r)) return;
    const char *e = d->entry;
    vb_i64 n = 0;
    if ((name_is(e, "VirtualAlloc") && argc >= 2) || (name_is(e, "VirtualAllocEx") && argc >= 3))
        n = argv[name_is(e, "VirtualAlloc") ? 1 : 2].i;
    else if (name_is(e, "HeapAlloc") && argc >= 3) n = argv[2].i;
    else if ((name_is(e, "GlobalAlloc") || name_is(e, "LocalAlloc")) && argc >= 2 && !(argv[0].i & 2)) n = argv[1].i;   /* (fixed) */
    else if (name_is(e, "CoTaskMemAlloc") && argc >= 1) n = argv[0].i;
    else if (name_is(e, "GlobalLock") || name_is(e, "LocalLock")) n = 16;
    else return;
    if (n <= 0) n = 1;
    rmem[nrmem % 256].a = r; rmem[nrmem % 256].n = n; nrmem++;
    if (nrmem >= 512) nrmem -= 256;
}
#endif
static __attribute__((unused)) vb_i64 real_int_arg(const vb_declare *d, vb_i64 v)
{
    if (sizeof(void *) == 4 || v < FAKE_BASE || v > FAKE_TOP || !map_find(v, 1)) return v;
#if defined(_WIN64)
    if (rmem_has(v)) return v;
#endif
#if defined(_WIN64)
    if (hreal_lib(d) && hreal_has(v)) return v;
#endif
    static int (__stdcall *iswin)(void *); static unsigned (__stdcall *objtype)(void *);
    static int done;
    if (!done) {
        done = 1;
        void *u = vbos_dlopen("user32.dll"), *g = vbos_dlopen("gdi32.dll");
        iswin = u ? (int (__stdcall *)(void *))vbos_dlsym(u, "IsWindow") : 0;
        objtype = g ? (unsigned (__stdcall *)(void *))vbos_dlsym(g, "GetObjectType") : 0;
    }
    if (iswin && iswin((void *)(intptr_t)v)) return v;
    if (objtype && d && d->lib) {
        char k[32]; lib_key(d->lib, k, sizeof k);
        if ((!strcmp(k, "gdi32") || !strcmp(k, "user32") || !strcmp(k, "msimg32") || !strcmp(k, "comctl32") ||
             !strcmp(k, "uxtheme")) && objtype((void *)(intptr_t)v)) return v;
    }
    return real_int(v);
}
#if defined(__i386__)
typedef unsigned W;
#define W1 W
#define W2 W, W
#define W4 W2, W2
#define W8 W4, W4
#define A(i) w[i]
/* the same call for a result in EDX:EAX (RT vb_i64) and in ST0 (RT double: Double, Single, Date) */
#define CALL_STD(NAME, RT)                                                                                  \
static __attribute__((unused)) RT NAME(void *fn, W *w, int n)                                              \
{                                                                                                           \
    switch (n) {                                                                                            \
    case 0: return ((RT (__stdcall *)(void))fn)();                                                          \
    case 1: return ((RT (__stdcall *)(W1))fn)(A(0));                                                        \
    case 2: return ((RT (__stdcall *)(W2))fn)(A(0), A(1));                                                  \
    case 3: return ((RT (__stdcall *)(W2, W1))fn)(A(0), A(1), A(2));                                        \
    case 4: return ((RT (__stdcall *)(W4))fn)(A(0), A(1), A(2), A(3));                                      \
    case 5: return ((RT (__stdcall *)(W4, W1))fn)(A(0), A(1), A(2), A(3), A(4));                            \
    case 6: return ((RT (__stdcall *)(W4, W2))fn)(A(0), A(1), A(2), A(3), A(4), A(5));                      \
    case 7: return ((RT (__stdcall *)(W4, W2, W1))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6));            \
    case 8: return ((RT (__stdcall *)(W8))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7));              \
    case 9: return ((RT (__stdcall *)(W8, W1))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8));    \
    case 10: return ((RT (__stdcall *)(W8, W2))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9)); \
    case 11: return ((RT (__stdcall *)(W8, W2, W1))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9), A(10)); \
    case 12: return ((RT (__stdcall *)(W8, W4))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9), A(10), A(11)); \
    case 13: return ((RT (__stdcall *)(W8, W4, W1))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9), A(10), A(11), A(12)); \
    case 14: return ((RT (__stdcall *)(W8, W4, W2))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9), A(10), A(11), A(12), A(13)); \
    case 15: return ((RT (__stdcall *)(W8, W4, W2, W1))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9), A(10), A(11), A(12), A(13), A(14)); \
    }                                                                                                       \
    vb_raise(450);                                                                                          \
    return 0;                                                                                               \
}                                                                                                           \
/* Declare ... CDecl Lib: the caller takes the arguments off the stack, so the words the procedure has not  \
 * do no harm */                                                                                            \
static RT NAME##_c(void *fn, W *w)                                                                          \
{                                                                                                           \
    return ((RT (__cdecl *)(W8, W8))fn)(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9), A(10), \
                                         A(11), A(12), A(13), A(14), A(15));                                \
}
/* Declare is __stdcall: the procedure takes its arguments off the stack, so it is called with
 * exactly as many 32-bit words as it expects (a ByVal Double or Currency is two, a ByVal Single one) */
CALL_STD(call_std, vb_i64)
CALL_STD(call_std_d, double)
#undef A
/* the call as a program of VB6 makes it: the stack pointer kept before it and put back after it - a procedure that
 * did not take its arguments off (a CDecl one under a Declare: msvcrt's srand ...) does no harm. (The compiled
 * program of VB6 raises no error there - r_dcomp's srand, DEV-20; its IDE says 49, "Bad DLL calling convention") */
static vb_i64 call_std_chk(void *fn, W *w, int n, int *bad)
{
    unsigned lo, hi, k = (unsigned)n;
    __asm__ volatile("movl %%esp, %%esi\n\t"
                     "testl %%ecx, %%ecx\n\t"
                     "jz 2f\n"
                     "1:\n\t"
                     "pushl -4(%%ebx,%%ecx,4)\n\t"
                     "decl %%ecx\n\t"
                     "jnz 1b\n"
                     "2:\n\t"
                     "call *%%edi\n\t"
                     "fnclex\n\t"                 /* (VB6 after each call: no FPU exception of the callee stays) */
                     "movl %%esp, %%ecx\n\t"
                     "subl %%esi, %%ecx\n\t"
                     "movl %%esi, %%esp\n\t"
                     : "=a"(lo), "=d"(hi), "+c"(k)
                     : "b"(w), "D"(fn)
                     : "esi", "memory", "cc");
    if (k) *bad = 1;
    return (vb_i64)((unsigned long long)hi << 32 | lo);
}
static double call_std_d_chk(void *fn, W *w, int n, int *bad)
{
    unsigned k = (unsigned)n;
    double r;
    __asm__ volatile("movl %%esp, %%esi\n\t"
                     "testl %%ecx, %%ecx\n\t"
                     "jz 2f\n"
                     "1:\n\t"
                     "pushl -4(%%ebx,%%ecx,4)\n\t"
                     "decl %%ecx\n\t"
                     "jnz 1b\n"
                     "2:\n\t"
                     "call *%%edi\n\t"
                     "fnclex\n\t"                 /* (VB6 after each call: no FPU exception of the callee stays) */
                     "movl %%esp, %%ecx\n\t"
                     "subl %%esi, %%ecx\n\t"
                     "movl %%esi, %%esp\n\t"
                     : "=t"(r), "+c"(k)
                     : "b"(w), "D"(fn)
                     : "eax", "edx", "esi", "memory", "cc");
    if (k) *bad = 1;
    return r;
}
#endif
#endif

#if !defined(__i386__)
/* x86-64: the integers (and pointers) and the floating-point numbers go in different registers. Windows gives the
 * first four arguments a register each by their place (RCX or XMM0, RDX or XMM1 ...), the rest go on the stack;
 * Linux (System V) gives the integers RDI, RSI, RDX, RCX, R8, R9 in their order and the numbers XMM0-XMM7 in theirs.
 * A Single goes as the low 32 bits of its XMM register; a result is in RAX, or in XMM0 (rk 1 double, 2 float). */
typedef vb_i64 Q; typedef double D;
#define Q2 Q, Q
#define Q4 Q2, Q2
#define Q8 Q4, Q4
#define D4 D, D, D, D
#if defined(_WIN32)
#define TY_0 Q
#define TY_1 D
#define AV_0(k) q[k]
#define AV_1(k) dd[k]
#define SQ s[0], s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8], s[9], s[10], s[11]
#define WCASE(a, b, c, e)                                                                                   \
    case a | b << 1 | c << 2 | e << 3:                                                                      \
        if (rk) { *dres = ((D (*)(TY_##a, TY_##b, TY_##c, TY_##e, Q8, Q4))fn)(AV_##a(0), AV_##b(1), AV_##c(2), AV_##e(3), SQ); return 0; } \
        return ((Q (*)(TY_##a, TY_##b, TY_##c, TY_##e, Q8, Q4))fn)(AV_##a(0), AV_##b(1), AV_##c(2), AV_##e(3), SQ);
static vb_i64 call64(void *fn, int n, const int *isd, const Q *q, const D *dd, int rk, double *dres)
{
    int mask = 0;
    Q s[12];
    for (int k = 0; k < 4; k++) if (k < n && isd[k]) mask |= 1 << k;
    for (int k = 4; k < 16; k++) {
        if (k < n && isd[k]) { union { D d; Q q; } c; c.d = dd[k]; s[k - 4] = c.q; }
        else s[k - 4] = k < n ? q[k] : 0;
    }
    switch (mask) {
    WCASE(0, 0, 0, 0) WCASE(1, 0, 0, 0) WCASE(0, 1, 0, 0) WCASE(1, 1, 0, 0)
    WCASE(0, 0, 1, 0) WCASE(1, 0, 1, 0) WCASE(0, 1, 1, 0) WCASE(1, 1, 1, 0)
    WCASE(0, 0, 0, 1) WCASE(1, 0, 0, 1) WCASE(0, 1, 0, 1) WCASE(1, 1, 0, 1)
    WCASE(0, 0, 1, 1) WCASE(1, 0, 1, 1) WCASE(0, 1, 1, 1) WCASE(1, 1, 1, 1)
    }
    return 0;
}
#else
static vb_i64 call64(void *fn, int n, const int *isd, const Q *q, const D *dd, int rk, double *dres)
{
    Q iv[16] = { 0 }; D dv[8] = { 0 };
    int ni = 0, nd = 0, ns = 6;                 /* iv[0..5] the registers, iv[6..] the stack in its order */
    for (int k = 0; k < n; k++) {
        if (isd[k] && nd < 8) dv[nd++] = dd[k];
        else if (isd[k]) { union { D d; Q q; } c; c.d = dd[k]; if (ns < 16) iv[ns++] = c.q; }   /* (a ninth: on the stack) */
        else if (ni < 6) iv[ni++] = q[k];
        else if (ns < 16) iv[ns++] = q[k];
    }
#define IV6 iv[0], iv[1], iv[2], iv[3], iv[4], iv[5]
#define DV8 dv[0], dv[1], dv[2], dv[3], dv[4], dv[5], dv[6], dv[7]
#define IVS iv[6], iv[7], iv[8], iv[9], iv[10], iv[11], iv[12], iv[13], iv[14], iv[15]
    if (rk) { *dres = ((D (*)(Q4, Q2, D4, D4, Q8, Q2))fn)(IV6, DV8, IVS); return 0; }
    return ((Q (*)(Q4, Q2, D4, D4, Q8, Q2))fn)(IV6, DV8, IVS);
}
/* a variadic procedure (printf(const char *, ...), issue #11): the same registers, and AL = the number of XMM
   registers used, which the procedure reads (the compiler sets it for a call through a prototype with "...") */
static vb_i64 call64v(void *fn, int n, const int *isd, const Q *q, const D *dd, int rk, double *dres)
{
    Q iv[16] = { 0 }; D dv[8] = { 0 };
    int ni = 0, nd = 0, ns = 6;                 /* iv[0..5] the registers, iv[6..] the stack in its order */
    for (int k = 0; k < n; k++) {
        if (isd[k] && nd < 8) dv[nd++] = dd[k];
        else if (isd[k]) { union { D d; Q q; } c; c.d = dd[k]; if (ns < 16) iv[ns++] = c.q; }   /* (a ninth: on the stack) */
        else if (ni < 6) iv[ni++] = q[k];
        else if (ns < 16) iv[ns++] = q[k];
    }
    if (rk) { *dres = ((D (*)(Q4, Q2, ...))fn)(IV6, DV8, IVS); return 0; }
    return ((Q (*)(Q4, Q2, ...))fn)(IV6, DV8, IVS);
}
#endif
#if defined(_WIN32)
/* a variadic procedure on 64-bit Windows (issue #11): a double of the "..." goes in its XMM register and in the
   integer one of its place both (the procedure copies RCX ... R9 next to its stack arguments for va_arg), which
   the compiler does for a call through a prototype with "..."; from the fifth on, its 8 bytes on the stack */
#define VCASE(b, c, e)                                                                                      \
    case b | c << 1 | e << 2:                                                                               \
        if (rk) { *dres = ((D (*)(Q, ...))fn)(q0, AV_##b(1), AV_##c(2), AV_##e(3), SQ); return 0; }        \
        return ((Q (*)(Q, ...))fn)(q0, AV_##b(1), AV_##c(2), AV_##e(3), SQ);
static vb_i64 call64v(void *fn, int n, const int *isd, const Q *q, const D *dd, int rk, double *dres)
{
    int mask = 0;
    Q s[12], q0 = n > 0 ? q[0] : 0;
    if (n > 0 && isd[0]) { union { D d; Q q; } c; c.d = dd[0]; q0 = c.q; }
    for (int k = 1; k < 4; k++) if (k < n && isd[k]) mask |= 1 << (k - 1);
    for (int k = 4; k < 16; k++) {
        if (k < n && isd[k]) { union { D d; Q q; } c; c.d = dd[k]; s[k - 4] = c.q; }
        else s[k - 4] = k < n ? q[k] : 0;
    }
    switch (mask) {
    VCASE(0, 0, 0) VCASE(1, 0, 0) VCASE(0, 1, 0) VCASE(1, 1, 0)
    VCASE(0, 0, 1) VCASE(1, 0, 1) VCASE(0, 1, 1) VCASE(1, 1, 1)
    }
    return 0;
}
#endif
#endif
/* ByRef ParamArray ... As Any (issue #11): the arguments of the "..." as a va_list - on x86 and 64-bit Windows the
   address of their words / 8-byte slots as the stack has them; on Linux (System V) a va_list whose registers are
   all used, its arguments in the area of the stack (vl: its 24 bytes) */
static __attribute__((unused)) void *va_block(vb_dllarg *a, int n, char **ans, vb_i64 *blk, void *vl)
{
#if defined(__i386__)
    unsigned *w = (unsigned *)blk; int k = 0;
    for (int i = 0; i < n && k < 38; i++) {
        if (a[i].kind == VBD_DBL || a[i].kind == VBD_CUR) {
            union { double d; vb_i64 q; unsigned u[2]; } c;
            if (a[i].kind == VBD_DBL) c.d = a[i].d; else c.q = a[i].i;
            w[k++] = c.u[0]; w[k++] = c.u[1];
        } else w[k++] = a[i].kind == VBD_PTR ? (unsigned)(uintptr_t)a[i].p : a[i].kind == VBD_STR ?
                        (unsigned)(uintptr_t)ans[i] : (unsigned)a[i].i;
    }
    (void)vl;
    return blk;
#else
    for (int i = 0; i < n && i < 20; i++) {
        if (a[i].kind == VBD_DBL) { union { double d; vb_i64 q; } c; c.d = a[i].d; blk[i] = c.q; }
        else blk[i] = a[i].kind == VBD_PTR ? (vb_i64)(intptr_t)a[i].p : a[i].kind == VBD_STR ?
                      (vb_i64)(intptr_t)ans[i] : a[i].i;
    }
#  if defined(_WIN32)
    (void)vl;
    return blk;
#  else
    struct { unsigned gp, fp; void *ovf, *reg; } v = { 48, 176, blk, blk };
    memcpy(vl, &v, sizeof v);
    return vl;
#  endif
#endif
}

/* ---------------------------------------------------------------- Type arguments
 * A user-defined type passed to a Declare (ByRef, or As Any) goes as VB6 passes it: in the layout
 * of 32-bit Windows (each member aligned to its size, at most 4), its String members as pointers to
 * ANSI copies, its String * n members as n ANSI bytes; after the call the values come back. */
typedef struct { char *buf; vbs *str; vb_i32 off, orig; } mstr;
/* wide: a method of an object of the runtime (DirectX 8: DPN_PLAYER_INFO.Name): the String members as BSTRs of COM
   (Unicode), as VB6 passes them to a method of a type library; a new BSTR the method leaves there comes back */
typedef struct { mstr *s; int n, cap, wide; } mstrs;

static vb_i32 kind_size(vb_i32 kind, vb_i32 fixlen, const vb_udt *u, vb_i32 *align);
static vb_i32 udt_layout(const vb_udt *u, vb_i32 *align)
{
    vb_i32 off = 0, al = 1;
    for (int i = 0; i < u->nfields; i++) {
        const vb_ufield *f = &u->fields[i];
        vb_i32 a, sz = f->arr == 2 ? (a = 4, 4) : kind_size(f->kind, f->fixlen, f->udt, &a);
        if (f->arr == 1) {
            /* the count of a fixed array is only known from the array itself: see udt_field_size */
        }
        if (a > al) al = a;
        off = (off + a - 1) / a * a + sz;
    }
    if (align) *align = al;
    return (off + al - 1) / al * al;
}
/* 1: the layout of a Type in the memory of VB6 (VarPtr of it: its String * n as n Unicode characters, LenB) and not
   the one a Declare gets it in (ANSI) - PrintersCombo's SystemParametersInfoW(..., VarPtr(uFont), ...) wrote 92
   bytes into a copy of 60 */
static int fstr_wide;
static int udt_objmem;                          /* (Windows: the Type is in the program's own memory - objects as ObjPtr) */
static vb_i32 kind_size(vb_i32 kind, vb_i32 fixlen, const vb_udt *u, vb_i32 *align)
{
    switch (kind) {
    case VBK_I2: case VBK_BOOL: *align = 2; return 2;
    case VBK_I4: case VBK_R4: case VBK_STR: case VBK_OBJ: *align = 4; return 4;
    case VBK_R8: case VBK_CY: case VBK_DATE: case VBK_I8: *align = 4; return 8;
    case VBK_U8: *align = 1; return 1;
    case VBK_FSTR: *align = fstr_wide ? 2 : 1; return fstr_wide ? 2 * fixlen : fixlen;
    case VBK_VAR: *align = 4; return 16;
    case VBK_UDT: return u ? udt_layout(u, align) : (*align = 4, 0);
    }
    *align = 4;
    return 4;
}
/* the size of one field in the VB6 layout, with the elements of a fixed array (from the array) */
static vb_i32 field_size(const vb_ufield *f, const char *src, vb_i32 *align, vb_i32 *count)
{
    *count = 1;
    if (f->arr == 2) { *align = 4; return 4; }
    vb_i32 one = kind_size(f->kind, f->fixlen, f->udt, align);
    if (f->arr == 1) {
        const vbarr *a = (const vbarr *)(src + f->offset);
        *count = a->nd ? a->n : 0;
    }
    return one * *count;
}
static vb_i32 udt_size(const vb_udt *u, const char *src, vb_i32 *align)
{
    vb_i32 off = 0, al = 1;
    for (int i = 0; i < u->nfields; i++) {
        vb_i32 a, cnt, sz = field_size(&u->fields[i], src, &a, &cnt);
        if (u->fields[i].kind == VBK_UDT && u->fields[i].arr == 0) sz = udt_size(u->fields[i].udt, src + u->fields[i].offset, &a);
        if (a > al) al = a;
        off = (off + a - 1) / a * a + sz;
    }
    if (align) *align = al;
    return (off + al - 1) / al * al;
}
/* the arrays of a Type look as they should (its memory is still that Type): the VarPtr of a local Type stays in the
   map after its procedure returned, and on 32-bit Windows that number is a real address of the stack - a pointer a
   window procedure is given later lies there (WM_NOTIFY of fafalone's ucShellTree after VarPtr(uiid) of a UUID: its
   Data4 was read from a garbage descriptor, a crash) */
static int udt_sane(const vb_udt *u, const char *src, int depth)
{
    if (!u || depth > 8) return 1;
    for (int i = 0; i < u->nfields; i++) {
        const vb_ufield *f = &u->fields[i];
        if (f->arr == 1) {
            const vbarr *a = (const vbarr *)(src + f->offset);
            if (a->nd < 1 || a->nd > 8 || a->n <= 0 || a->n > (1 << 24) || a->esz <= 0 || a->esz > (1 << 16) || !a->data)
                return 0;
#ifdef _WIN32
            if (!real_mem((vb_i64)(intptr_t)a->data, a->n * a->esz)) return 0;
#endif
        } else if (f->kind == VBK_UDT && f->arr == 0 && !udt_sane(f->udt, src + f->offset, depth + 1))
            return 0;
    }
    return 1;
}
static void mstr_add(mstrs *m, char *buf, vbs *str, vb_i32 off)
{
    if (m->n == m->cap) { m->cap = m->cap ? m->cap * 2 : 8; m->s = (mstr *)realloc(m->s, sizeof(mstr) * (size_t)m->cap); }
    m->s[m->n].buf = buf; m->s[m->n].str = str; m->s[m->n].off = off; m->s[m->n].orig = 0; m->n++;
}
static void put_value(vb_i32 kind, vb_i32 fixlen, const vb_udt *u, const char *src, char *dst, vb_i32 doff, mstrs *m);
static void put_dynarr(const vb_ufield *f, const vbarr *ar, char *d, mstrs *m);
static char *cb_addr(vb_i64 addr, vb_i32 size);
static void udt_put(const vb_udt *u, const char *src, char *dst, vb_i32 base, mstrs *m)
{
    vb_i32 off = 0;
    for (int i = 0; i < u->nfields; i++) {
        const vb_ufield *f = &u->fields[i];
        vb_i32 a, cnt, sz = field_size(f, src, &a, &cnt);
        if (f->kind == VBK_UDT && f->arr == 0) sz = udt_size(f->udt, src + f->offset, &a);
        off = (off + a - 1) / a * a;
        if (f->arr == 1 && cnt) {
            const vbarr *ar = (const vbarr *)(src + f->offset);
            vb_i32 one = sz / cnt;
            for (vb_i32 k = 0; k < cnt; k++)
                put_value(f->kind, f->fixlen, f->udt, ar->data + (size_t)k * ar->esz, dst, base + off + k * one, m);
        } else if (f->arr == 0)
            put_value(f->kind, f->fixlen, f->udt, src + f->offset, dst, base + off, m);
        else if (f->arr == 2 && m)
            put_dynarr(f, (const vbarr *)(src + f->offset), dst + base + off, m);
        off += sz;
    }
}
/* a dynamic array of a Type (DIACTIONFORMAT.ActionArray() of DirectX 8): a block of its own - the count, the lower
 * bound, then the elements in the VB6 layout - whose address goes in the field; the procedure may write into the
 * elements (BuildActionMap), udt_get takes them back. The block is freed with the Strings (off -1) */
static void put_dynarr(const vb_ufield *f, const vbarr *ar, char *d, mstrs *m)
{
    vb_i32 z = 0;
    memcpy(d, &z, 4);
    if (!ar || ar->nd != 1 || ar->n <= 0 || !ar->data) return;
    vb_i32 al, one = f->kind == VBK_UDT && f->udt ? udt_size(f->udt, ar->data, &al) : kind_size(f->kind, f->fixlen, f->udt, &al);
    if (one <= 0) return;
    size_t total = 8 + (size_t)one * (size_t)ar->n;
    char *blk = (char *)calloc(1, total + 8);
    if (!blk) return;
    vb_i32 hdr[2] = { ar->n, ar->lb[0] };
    memcpy(blk, hdr, 8);
    int first = m->n;
    for (vb_i32 k = 0; k < ar->n; k++)
        put_value(f->kind, f->fixlen, f->udt, ar->data + (size_t)k * ar->esz, blk, 8 + k * one, m);
    for (int j = first; j < m->n; j++) m->s[j].str = 0;     /* (Strings inside: only freed, never read back) */
    vb_i32 addr = map_addr(blk, (vb_i32)total);
    memcpy(d, &addr, 4);
    mstr_add(m, blk, 0, -1);
}
static void mstr_free(mstr *x, int wide)
{
    if (x->off < 0) free(x->buf);
    else if (wide) vb_com_bstr_free(x->buf);
    else bstr_free(x->buf);
}
static void put_value(vb_i32 kind, vb_i32 fixlen, const vb_udt *u, const char *src, char *dst, vb_i32 doff, mstrs *m)
{
    char *d = dst + doff;
    switch (kind) {
    case VBK_I2: case VBK_BOOL: memcpy(d, src, 2); break;
    case VBK_I4: case VBK_R4: memcpy(d, src, 4); break;
    case VBK_R8: case VBK_CY: case VBK_DATE: case VBK_I8: memcpy(d, src, 8); break;
    case VBK_U8: *d = *src; break;
#ifndef _WIN32
    /* an object: its ObjPtr, as VB6 has it in the Type's memory (no reference of its own): CopyMemory ByVal p,
       ByVal VarPtr(Wrapper), LenB(Wrapper) of SimplyVBUnit's modIEnumerator puts the enumerator into a lightweight
       object; the procedures of its vtable get it back in This.UserEnum (get_value) */
    case VBK_OBJ: { vbobj o = *(vbobj const *)src; vb_i32 z = o ? vb_objptr(o, 0) : 0; memcpy(d, &z, 4); break; }
#else
    /* (Phase 62c) the same in the program's own memory - the VB6 layout of VarPtr(t) for CopyMemory, a callback's
       ByRef Type: SimplyVBUnit's lightweight enumerator in a win32 program; a Type for a DLL of Windows: 0 as before */
    case VBK_OBJ: {
        vb_i32 z = 0;
        if (udt_objmem) { vbobj o = *(vbobj const *)src; z = o ? vb_objptr(o, 0) : 0; }
        memcpy(d, &z, 4);
        break;
    }
#endif
    case VBK_FSTR: {
        const vbs *v = (const vbs *)src;
        if (fstr_wide) {
            for (vb_i32 k = 0; k < fixlen; k++) {
                vb_u16 c = k < v->len && v->p ? (vb_u16)v->p[k] : 0;
                memcpy(d + 2 * k, &c, 2);
            }
            break;
        }
        for (vb_i32 k = 0; k < fixlen; k++) {
            int c = k < v->len && v->p ? vb_w2ansi(v->p[k]) : 0;
            d[k] = (char)(c < 0 ? '?' : c);
        }
        break;
    }
    case VBK_STR: {
        const vbs *v = (const vbs *)src;
        vb_i32 addr = 0;
        if (!m) break;                          /* (back to a callback's caller: its pointer stays)*/
        if (m->wide) {                          /* a BSTR of COM; vbNullString a null pointer */
            char *b = v->p ? (char *)vb_com_bstr_make(v) : 0;
            addr = b ? map_addr(b, 2 * v->len + 2) : 0;
            mstr_add(m, b, (vbs *)src, doff);
            m->s[m->n - 1].orig = addr;
            memcpy(d, &addr, 4);
            break;
        }
        if (v->p) {                             /* vbNullString stays a null pointer */
            char *b = bstr_ansi(v);             /* an ANSI BSTR */
            if (!b) break;
            addr = map_addr(b, v->len + 1);
            mstr_add(m, b, (vbs *)src, doff);
        }
        memcpy(d, &addr, 4);
        break;
    }
    case VBK_UDT: if (u) udt_put(u, src, dst, doff, m); break;
    default: break;
    }
}
static void get_value(vb_i32 kind, vb_i32 fixlen, const vb_udt *u, char *dstv, const char *buf, vb_i32 boff);
static int udt_cb_in;                           /* (get_value of vb_cb_udt_in: objects with a reference of their own) */
static void udt_get(const vb_udt *u, char *dstv, const char *buf, vb_i32 base)
{
    vb_i32 off = 0;
    for (int i = 0; i < u->nfields; i++) {
        const vb_ufield *f = &u->fields[i];
        vb_i32 a, cnt, sz = field_size(f, dstv, &a, &cnt);
        if (f->kind == VBK_UDT && f->arr == 0) sz = udt_size(f->udt, dstv + f->offset, &a);
        off = (off + a - 1) / a * a;
        if (f->arr == 1 && cnt) {
            vbarr *ar = (vbarr *)(dstv + f->offset);
            vb_i32 one = sz / cnt;
            for (vb_i32 k = 0; k < cnt; k++)
                get_value(f->kind, f->fixlen, f->udt, ar->data + (size_t)k * ar->esz, buf, base + off + k * one);
        } else if (f->arr == 0)
            get_value(f->kind, f->fixlen, f->udt, dstv + f->offset, buf, base + off);
        else if (f->arr == 2) {                 /* the block of put_dynarr: its elements back (the same count) */
            vbarr *ar = (vbarr *)(dstv + f->offset);
            vb_i32 addr, al, one = ar->nd == 1 && ar->n > 0 ? (f->kind == VBK_UDT && f->udt ? udt_size(f->udt, ar->data, &al)
                                                                  : kind_size(f->kind, f->fixlen, f->udt, &al)) : 0;
            memcpy(&addr, buf + base + off, 4);
            const char *blk = addr && ar->nd == 1 && ar->n > 0 && one > 0 ? cb_addr(addr, 8 + one * ar->n) : 0;
            vb_i32 cnt0 = 0;
            if (blk) memcpy(&cnt0, blk, 4);
            if (blk && cnt0 == ar->n)
                for (vb_i32 k = 0; k < ar->n; k++)
                    get_value(f->kind, f->fixlen, f->udt, ar->data + (size_t)k * ar->esz, blk, 8 + k * one);
        }
        off += sz;
    }
}
static void get_value(vb_i32 kind, vb_i32 fixlen, const vb_udt *u, char *dstv, const char *buf, vb_i32 boff)
{
    const char *s = buf + boff;
    switch (kind) {
    case VBK_I2: case VBK_BOOL: memcpy(dstv, s, 2); break;
    case VBK_I4: case VBK_R4: memcpy(dstv, s, 4); break;
    case VBK_R8: case VBK_CY: case VBK_DATE: case VBK_I8: memcpy(dstv, s, 8); break;
    case VBK_U8: *dstv = *s; break;
    case VBK_FSTR: {
        vbs *v = (vbs *)dstv;
        if (v->p && v->len >= fixlen) {
            if (fstr_wide) {
                for (vb_i32 k = 0; k < fixlen; k++) { vb_u16 c; memcpy(&c, s + 2 * k, 2); v->p[k] = (vb_wchar)c; }
                break;
            }
            vbs t = vb_sfromansi(s, fixlen);
            memcpy(v->p, t.p, sizeof(vb_wchar) * (size_t)fixlen);
        }
        break;
    }
    case VBK_UDT: if (u) udt_get(u, dstv, buf, boff); break;
    case VBK_OBJ: {
#ifdef _WIN32
        if (!udt_objmem) break;                 /* (Windows: in the program's own memory only - Phase 62c) */
#endif
        /* the ObjPtr in the memory (put_value): another number there is what the procedure wrote - ZeroMemory
           ByVal VarPtr(Wrapper) clears the variable without a Release (the memory keeps the reference, as in
           VB6); a callback's ByRef Type (vb_cb_udt_in) gets the object with a reference of its own, which its
           end releases */
        vbobj *o = (vbobj *)dstv;
        vb_i32 n; memcpy(&n, s, 4);
        vb_i32 cur = *o ? vb_objptr(*o, 0) : 0;
        if (n == cur) break;
        vbobj t = 0;
        if (n) {
            t = objptr_obj(n);
            if (!t) break;                      /* (not an object of the program: left as it was) */
        }
        if (udt_cb_in) vb_oset(o, t); else *o = t;
        break;
    }
    default: break;                             /* Strings: after, from their buffers */
    }
}
/* ---------------------------------------------------------------- callbacks (AddressOf)
 * A ByRef Type parameter of a callback: the caller's memory (in the VB6 layout) is copied into the
 * program's Type before the call and back after it (its String members stay as they are) */
static char *cb_addr(vb_i64 addr, vb_i32 size)
{
    if (!addr) return 0;
    amap *m = map_find(addr, size);
    if (m) return m->real + (addr - m->fake);
    if (sizeof(void *) == 4) return (char *)(uintptr_t)(vb_u32)addr;   /* 32-bit Windows: the address itself */
    return 0;
}
/* (Phase 62c) the callbacks that run: the program's copy of a ByRef Type, the caller's address and its bytes when the
   callback began. Windows: VarPtr(This) of that parameter is the caller's address, as in VB6 (SimplyVBUnit's
   lightweight enumerator: QueryInterface's pvObj = VarPtr(This), Delete's CoTaskMemFree VarPtr(This) - the address of
   the copy went to ole32's CoTaskMemFree before) */
typedef struct { const void *local; const vb_udt *u; vb_i32 addr, sz; char *snap; } cb_alias;
static cb_alias cbal[32];
static int ncbal;
static void cbal_drop(int k) { free(cbal[k].snap); for (int j = k; j + 1 < ncbal; j++) cbal[j] = cbal[j + 1]; ncbal--; }
void vb_cb_udt_in(const vb_udt *u, void *dst, vb_i32 addr)
{
    vb_i32 al, sz = udt_size(u, (const char *)dst, &al);
    char *p = cb_addr(addr, sz);
    if (p) { udt_cb_in = 1; udt_objmem = 1; udt_get(u, (char *)dst, p, 0); udt_cb_in = 0; udt_objmem = 0; }
    for (int k = ncbal - 1; k >= 0; k--) if (cbal[k].local == dst) cbal_drop(k);   /* (one left by an error) */
    if (ncbal == 32) cbal_drop(0);
    cb_alias *c = &cbal[ncbal++];
    c->local = dst; c->u = u; c->addr = addr; c->sz = p && sz > 0 ? sz : 0;
    c->snap = c->sz ? (char *)malloc((size_t)c->sz) : 0;
    if (c->snap) memcpy(c->snap, p, (size_t)c->sz); else c->sz = 0;
}
/* (Phase 62c) only what the procedure changed goes back (the bytes that differ from the caller's memory when the
   callback began): that memory may be read-only - the IID a QueryInterface of the program gets ByRef (riid As VBGUID)
   is a constant of the caller - or freed by the procedure itself (Delete: CoTaskMemFree VarPtr(This)), and VB6 writes
   nothing there unless the procedure does */
/* an object field of the caller's memory the procedure changed (Set This.UserEnum = Nothing): the reference that memory
   held goes, the new object gets one - as VB6's Set does in that memory (the copy's own references are its own) */
static void udt_objref_move(const vb_udt *u, const char *src, const char *oldb, const char *newb, vb_i32 base, int depth)
{
    vb_i32 off = 0;
    for (int i = 0; u && i < u->nfields && depth < 8; i++) {
        const vb_ufield *f = &u->fields[i];
        vb_i32 a, cnt, sz = field_size(f, src, &a, &cnt);
        if (f->kind == VBK_UDT && f->arr == 0) sz = udt_size(f->udt, src + f->offset, &a);
        off = (off + a - 1) / a * a;
        if (f->arr == 0 && f->kind == VBK_OBJ) {
            vb_i32 was, now;
            memcpy(&was, oldb + base + off, 4); memcpy(&now, newb + base + off, 4);
            if (was != now) {
                vbobj n = now ? objptr_obj(now) : 0, o = was ? objptr_obj(was) : 0;
                if (n) vb_oaddref(n);
                if (o) vb_orelease(o);          /* (may run its Class_Terminate) */
            }
        } else if (f->arr == 0 && f->kind == VBK_UDT && f->udt)
            udt_objref_move(f->udt, src + f->offset, oldb, newb, base + off, depth + 1);
        off += sz;
    }
}
void vb_cb_udt_out(const vb_udt *u, const void *src, vb_i32 addr)
{
    vb_i32 al, sz = udt_size(u, (const char *)src, &al);
    int k = ncbal - 1;
    while (k >= 0 && cbal[k].local != src) k--;
    char *snap = k >= 0 && cbal[k].sz == sz ? cbal[k].snap : 0;
    char *t = sz > 0 && snap ? (char *)malloc((size_t)sz + 16) : 0;
    if (t) {                                    /* the Type as the procedure left it, in the caller's layout */
        memcpy(t, snap, (size_t)sz);
        udt_objmem = 1;
        udt_put(u, (const char *)src, t, 0, 0);
        udt_objmem = 0;
        udt_objref_move(u, (const char *)src, snap, t, 0, 0);
    }
#ifdef _WIN32
    if (cb_was_freed(addr)) { free(t); if (k >= 0) cbal_drop(k); return; }
#endif
    char *p = cb_addr(addr, sz);
    if (!t) {
        if (p) { udt_objmem = 1; udt_put(u, (const char *)src, p, 0, 0); udt_objmem = 0; }
        if (k >= 0) cbal_drop(k);
        return;
    }
    if (p)
        for (vb_i32 i = 0; i < sz; i++)
            if (t[i] != snap[i]) p[i] = t[i];
    free(t);
    cbal_drop(k);
}
/* VarPtr of a callback's ByRef Type parameter: the caller's address (Windows, Phase 62c); 0 if p is no such copy */
static vb_i32 cb_alias_of(const void *p, const vb_udt *u)
{
#ifdef _WIN32
    for (int k = ncbal - 1; k >= 0; k--) if (cbal[k].local == p && cbal[k].u == u) return cbal[k].addr;
#else
    (void)p; (void)u;
#endif
    return 0;
}
/* a record parameter of a vtable of the program a COM object calls (com.c vb_comvt_call: DrawGlyphRun of
   IDWriteTextRenderer gets a DWRITE_GLYPH_RUN *): the Type from / into the memory of the caller, in the VB6 layout */
/* the object fields of a Type a COM object gave (glyphRun.fontFace of DWRITE_GLYPH_RUN): its interface pointers as objects
   of COM (Windows), each with a reference of its own; udt_get leaves objects as they are */
static void udt_objs_in(const vb_udt *u, char *dstv, const char *buf, vb_i32 base, int depth)
{
    vb_i32 off = 0;
    for (int i = 0; i < u->nfields && depth < 8; i++) {
        const vb_ufield *f = &u->fields[i];
        vb_i32 a, cnt, sz = field_size(f, dstv, &a, &cnt);
        if (f->kind == VBK_UDT && f->arr == 0) sz = udt_size(f->udt, dstv + f->offset, &a);
        off = (off + a - 1) / a * a;
        if (f->arr == 0 && f->kind == VBK_UDT && f->udt) udt_objs_in(f->udt, dstv + f->offset, buf, base + off, depth + 1);
#ifdef _WIN32
        else if (f->arr == 0 && f->kind == VBK_OBJ) {
            void *p = 0; memcpy(&p, buf + base + off, sizeof(vb_i32) < sizeof(void *) ? sizeof(vb_i32) : sizeof(void *));
            if (p) {
                ((unsigned long (__stdcall *)(void *))(*(void ***)p)[1])(p);   /* (vb_com_from_unk takes a reference) */
                vb_oset((vbobj *)(dstv + f->offset), vb_com_from_unk(p));
            }
        }
#endif
        off += sz;
    }
}
void vb_udt_from_native(const vb_udt *u, void *dst, const void *src)
{
    if (!u || !dst || !src) return;
    udt_get(u, (char *)dst, (const char *)src, 0);
    udt_objs_in(u, (char *)dst, (const char *)src, 0, 0);
}
void vb_udt_to_native(const vb_udt *u, const void *src, void *dst) { if (u && src && dst) udt_put(u, (const char *)src, (char *)dst, 0, 0); }
vbobj vb_cb_obj(vb_i32 addr)                   /* ByVal o As Object: the ObjPtr the caller was given */
{
    return (vbobj)cb_addr(addr, 1);
}

/* a Type of numbers of 1, 2 and 4 bytes whose fields lie where VB6 puts them: its own memory is the
 * VB6 layout, and the procedure gets it as it is - so that pts(0) passes the whole array (Polygon) */
/* a Type whose memory is already its VB6 layout: Byte, Integer, Long, Single fields (and Types of them: a vertex
   with a D3DVECTOR of DirectX 8, D3DVertexBuffer8GetData into an array of them), each at the offset of VB6 */
static int udt_flat_at(const vb_udt *u, vb_i32 *al)
{
    vb_i32 off = 0, a = 1;
    for (int i = 0; i < u->nfields; i++) {
        const vb_ufield *f = &u->fields[i];
        vb_i32 sz, fa;
        if (f->arr) return 0;
        switch (f->kind) {
        case VBK_U8: sz = fa = 1; break;
        case VBK_I2: case VBK_BOOL: sz = fa = 2; break;
        case VBK_I4: case VBK_R4: sz = fa = 4; break;
        case VBK_UDT:
            if (!f->udt || !udt_flat_at(f->udt, &fa)) return 0;
            sz = f->udt->size;
            break;
        default: return 0;
        }
        off = (off + fa - 1) / fa * fa;
        if (f->offset != off) return 0;
        off += sz;
        if (fa > a) a = fa;
    }
    if (al) *al = a;
    return u->nfields > 0 && (off + a - 1) / a * a == u->size;
}
static int udt_flat(const vb_udt *u) { return udt_flat_at(u, 0); }
vb_i64 vb_arest(const void *p, const struct vbarr *a)
{
    if (!p || !a || !a->data || a->n <= 0 || a->esz <= 0) return 1;
    const char *c = (const char *)p, *e = a->data + (vb_i64)a->n * a->esz;
    if (c < a->data || c >= e) return 1;
    return (vb_i64)((e - c) / a->esz);
}
static const vb_udt *dll_cur_udt; static int dll_cur_arg;   /* (the Type being made, for the crash filter) */
/* the arguments of Type: a buffer in the VB6 layout for each, given to the procedure as a pointer */
typedef struct { int i; char *buf; const vb_udt *u; void *src; mstrs strs; int n; } marg;   /* n: elements */
static int marshal_in(vb_i32 argc, vb_dllarg *argv, marg *ms, int wide)
{
    int n = 0;
    for (int i = 0; i < argc; i++) {
        if (argv[i].kind != VBD_UDT) continue;
        const vb_udt *u = (const vb_udt *)argv[i].s;
        marg *m = &ms[n++];
        memset(m, 0, sizeof *m);
        m->i = i; m->u = u; m->src = argv[i].p;
        m->strs.wide = wide;
        vb_i32 al, size = udt_size(u, (const char *)m->src, &al);
        vb_i64 cnt = argv[i].i > 1 && argv[i].i < (1 << 20) ? argv[i].i : 1;   /* (an element: those after it, cgen) */
        if (udt_flat(u) && size == u->size) {   /* its own memory (and the elements after it) */
            argv[i].kind = VBD_PTR;
            argv[i].i = size;
            continue;
        }
        m->n = (int)cnt;
        m->buf = (char *)calloc((size_t)cnt, (size_t)size + 16);
        dll_cur_udt = u; dll_cur_arg = i;
        for (vb_i64 k = 0; k < cnt; k++)        /* (the elements of a Type with no Strings / arrays: one size each) */
            udt_put(u, (const char *)m->src + k * u->size, m->buf, (vb_i32)(k * size), &m->strs);
        dll_cur_udt = 0;
        argv[i].kind = VBD_PTR;
        argv[i].p = m->buf;
        argv[i].i = size;                       /* the procedures here may want to know it */
    }
    return n;
}
static void marshal_out(vb_dllarg *argv, marg *ms, int n)
{
    for (int k = 0; k < n; k++) {
        marg *m = &ms[k];
        if (!m->buf) { argv[m->i].kind = VBD_UDT; continue; }    /* passed as it is */
        {
            vb_i32 al, one = udt_size(m->u, (const char *)m->src, &al);
            for (int k = 0; k < (m->n > 0 ? m->n : 1); k++)
                udt_get(m->u, (char *)m->src + (size_t)k * (size_t)m->u->size, m->buf, k * one);
        }
        for (int j = 0; j < m->strs.n; j++) {   /* the String members: what the procedure wrote */
            mstr *x = &m->strs.s[j];
            vbs *v = x->str;
            if (v && x->off >= 0 && m->strs.wide) {
                vb_i32 addr; memcpy(&addr, m->buf + x->off, 4);
                if (addr != x->orig) {          /* a new BSTR of the method (the old one is the caller's to free) */
                    void *b = addr ? vb_ptr_resolve(addr, 2) : 0;
                    vb_sset(v, b ? vb_com_bstr_take(b) : vb_stmp(0));
                } else if (addr && x->buf && v->p) memcpy(v->p, x->buf, sizeof(vb_wchar) * (size_t)v->len);
            } else if (v && x->off >= 0) {
                vb_i32 addr; memcpy(&addr, m->buf + x->off, 4);
                const char *b = addr ? (const char *)vb_ptr_resolve(addr, 1) : 0;
                if (b && v->p) {
                    vbs t = vb_sfromansi(b, v->len);
                    if (t.len == v->len) memcpy(v->p, t.p, sizeof(vb_wchar) * (size_t)v->len);
                }
            }
            mstr_free(x, m->strs.wide);
        }
        free(m->strs.s);
        free(m->buf);
        argv[m->i].kind = VBD_UDT;
        argv[m->i].p = m->src;
    }
}

/* VarPtr(t) of a Type: a Type whose memory is its VB6 layout as any variable; another one (a fixed array, a String,
 * a Variant in it) with its range as long as the VB6 layout and its vb_udt, so that a procedure given VarPtr(t) + n
 * gets the bytes of VB6 there (call(): GetMem8 c, ByVal VarPtr(IID) + 8 of a UUID of The trick's Direct2D modules) */
vb_i32 vb_varptr_udt(const void *p, vb_i32 size, const vb_udt *u)
{
    { vb_i32 a = p && u && ncbal ? cb_alias_of(p, u) : 0; if (a) return a; }   /* (a callback's ByRef Type) */
    if (!p || !u || udt_flat(u)) return map_addr(p, size);
    fstr_wide = 1;
    vb_i32 al, vs = udt_size(u, (const char *)p, &al);
    fstr_wide = 0;
    vb_i32 r = map_addr(p, vs > size ? vs : size);
    int j = map_hget(p, 0);
    if (j >= 0) maps[j].u = u;
    return r;
}

/* VarPtr(a(i)) of an array of Types that are not in their VB6 layout (a fixed array, a String in it): the array as
 * VB6 has it - its elements one after the other in that layout, VarPtr(a(1)) - VarPtr(a(0)) = the size of one there -
 * so that a procedure given the number gets the elements in that layout (call(), vb_ptr_layout): wqweto's VBD3D11
 * tutorial 9, D3D11_SUBRESOURCE_DATA.pSysMem = VarPtr(obj.vertexBuffer(0)) of a Type of pos(0 To 2) As Single ... */
vb_i32 vb_varptr_elem_udt(const void *p, vb_i32 size, const vbarr *a, const vb_udt *u)
{
    if (!p || !a || !u || udt_flat(u) || !a->data || a->n <= 0 || a->esz <= 0) return vb_varptr_elem(p, size, a);
    const char *e = a->data + (vb_i64)a->n * a->esz;
    if ((const char *)p < a->data || (const char *)p >= e) return vb_varptr_udt(p, size, u);
    if (!udt_sane(u, a->data, 0)) return vb_varptr_elem(p, size, a);
    fstr_wide = 1;
    vb_i32 al, vs = udt_size(u, a->data, &al);
    fstr_wide = 0;
    if (vs <= 0 || (vb_i64)vs * a->n >= 0x40000000) return vb_varptr_elem(p, size, a);
    vb_i32 base = map_addr(a->data, vs * a->n);
    int j = map_hget(a->data, 0);
    if (!base || j < 0) return 0;
    maps[j].u = u; maps[j].n = a->n; maps[j].esz = a->esz;
    return base + (vb_i32)(((const char *)p - a->data) / a->esz) * vs;
}

/* the Types of an entry (vb_varptr_udt, vb_varptr_elem_udt) in their VB6 layout into a new buffer (*len bytes); the
   Strings of it as ANSI copies in m (mstr_free) */
static char *layout_copy(const amap *m, vb_i32 *len, vb_i32 *one, mstrs *ms)
{
    vb_i32 n = m->n > 0 ? m->n : 1, al;
    fstr_wide = 1;
    vb_i32 vs = udt_size(m->u, m->real, &al);
    char *buf = vs > 0 ? (char *)calloc(1, (size_t)vs * n + 16) : 0;
    udt_objmem = 1;
    for (vb_i32 k = 0; buf && k < n; k++) udt_put(m->u, m->real + (size_t)k * m->esz, buf, k * vs, ms);
    udt_objmem = 0;
    fstr_wide = 0;
    *len = vs * n; *one = vs;
    return buf;
}
static void layout_back(const amap *m, const char *buf, vb_i32 one)
{
    vb_i32 n = m->n > 0 ? m->n : 1;
    fstr_wide = 1; udt_objmem = 1;
    for (vb_i32 k = 0; k < n; k++) udt_get(m->u, m->real + (size_t)k * m->esz, buf, k * one);
    fstr_wide = 0; udt_objmem = 0;
}
/* the memory at a number for a procedure of the runtime that reads it as VB6's (D3D11_SUBRESOURCE_DATA.pSysMem): a
   Type not in its VB6 layout as a copy in that layout (*owned: to free() after; its Strings are not there), any other
   address as it is */
void *vb_ptr_layout(vb_i64 addr, vb_i32 size, void **owned)
{
    *owned = 0;
    amap *m = addr ? map_find(addr, size) : 0;
    if (m && m->u && m->kind == 0 && udt_sane(m->u, m->real, 0)) {
        mstrs ms = { 0, 0, 0, 0 };
        vb_i32 len, one;
        char *buf = layout_copy(m, &len, &one, &ms);
        for (int j = 0; j < ms.n; j++) mstr_free(&ms.s[j], 0);
        free(ms.s);
        if (buf && addr - m->fake < len) { *owned = buf; return buf + (addr - m->fake); }
        free(buf);
    }
    return vb_ptr_try(addr, size);
}

/* the same for a procedure of the runtime that reads and writes the memory at a number (DispCallFunc's arguments,
   Phase 58b): 0 unless the number is in a Type that is not in its VB6 layout; then the address in a copy in that layout
   (*h: for vb_ptr_layout_done after the call - the copy back into the Type, then freed) */
typedef struct { amap m; char *buf; vb_i32 one; mstrs ms; void *vh; } layout_tmp;   /* (vh: vb_com_varr_in's) */
void *vb_com_varr_in(vbvar *src, int n, void **base);   /* (com.c) */
void vb_com_varr_out(void *h);
void *vb_ptr_layout_rw(vb_i64 addr, void **h)
{
    *h = 0;
#if defined(_WIN32) && !defined(_WIN64)
    /* an element of an array of Variants (vb_varptr_velem) that still is that array: VARIANTs of 16 bytes */
    for (int k = 0; addr && k < nvarrs && k < 32; k++) {
        const char *d = varrs[k].data;
        if ((uintptr_t)addr < (uintptr_t)d || (uintptr_t)addr >= (uintptr_t)d + (size_t)varrs[k].n * sizeof(vbvar)) continue;
        const vbarr *a = varrs[k].a;
        if (a->data != d || a->n != varrs[k].n || a->esz != (vb_i32)sizeof(vbvar)) continue;
        vb_i32 off = (vb_i32)((uintptr_t)addr - (uintptr_t)d);
        if (off % (vb_i32)sizeof(vbvar)) return 0;
        layout_tmp *t = (layout_tmp *)calloc(1, sizeof *t);
        void *base = 0;
        if (!t || !(t->vh = vb_com_varr_in((vbvar *)d, varrs[k].n, &base))) { free(t); return 0; }
        *h = t;
        return (char *)base + (off / (vb_i32)sizeof(vbvar)) * 16;
    }
#endif
    if (var_own_at(addr)) return 0;
    amap *m = addr ? map_find(addr, 1) : 0;
    if (!m || !m->u || m->kind != 0 || !udt_sane(m->u, m->real, 0)) return 0;
    layout_tmp *t = (layout_tmp *)calloc(1, sizeof *t);
    if (!t) return 0;
    vb_i32 len;
    t->m = *m;                                  /* (a copy: the map may grow during the call) */
    if (!(t->buf = layout_copy(m, &len, &t->one, &t->ms)) || addr - m->fake >= len) {
        for (int j = 0; j < t->ms.n; j++) mstr_free(&t->ms.s[j], 0);
        free(t->ms.s); free(t->buf); free(t);
        return 0;
    }
    *h = t;
    return t->buf + (addr - m->fake);
}
void vb_ptr_layout_done(void *h)
{
    layout_tmp *t = (layout_tmp *)h;
    if (!t) return;
#if defined(_WIN32) && !defined(_WIN64)
    if (t->vh) { vb_com_varr_out(t->vh); free(t); return; }
#endif
    layout_back(&t->m, t->buf, t->one);
    for (int j = 0; j < t->ms.n; j++) mstr_free(&t->ms.s[j], 0);
    free(t->ms.s); free(t->buf); free(t);
}

/* LSet a = b of two Types: the bytes of b (VB6 layout) over those of a */
void vb_udt_lset(void *d, const vb_udt *du, const void *s, const vb_udt *su)
{
    if (du == su) {
        /* the same Type: VB6 copies the bytes, a String member its BSTR pointer, so that t = a(j): a(j) = a(i):
         * a(i) = t swaps the Strings too (a sort of PSC: will-barden CombSort). Here the copy of the Type, its
         * Strings as copies (the bytes of the layout have no Strings, so they were left as they were) */
        if (d == s) return;
        if (du->copy) du->copy(d, s); else memcpy(d, s, (size_t)du->size);
        return;
    }
    vb_i32 al, ns = udt_size(su, (const char *)s, &al), nd = udt_size(du, (const char *)d, &al);
    char *bs = (char *)calloc(1, (size_t)ns + 8), *bd = (char *)calloc(1, (size_t)nd + 8);
    mstrs m1 = { 0, 0, 0 }, m2 = { 0, 0, 0 };
    udt_put(su, (const char *)s, bs, 0, &m1);
    udt_put(du, (const char *)d, bd, 0, &m2);
    memcpy(bd, bs, (size_t)(ns < nd ? ns : nd));
    udt_get(du, (char *)d, bd, 0);
    for (int j = 0; j < m1.n; j++) mstr_free(&m1.s[j], 0);
    for (int j = 0; j < m2.n; j++) mstr_free(&m2.s[j], 0);
    free(m1.s); free(m2.s); free(bs); free(bd);
}

/* the ANSI copies of the ByVal String arguments of the call that runs (the procedures of the forms
 * runtime read them with vb_dllarg_str) */
static vb_dllarg *cur_argv; static char **cur_ansi; static int cur_argc;
char *vb_dllarg_str(vb_dllarg *a)
{
    if (!a) return 0;
    if (a->kind == VBD_STR) {
        if (cur_argv && a >= cur_argv && a < cur_argv + cur_argc) return cur_ansi[a - cur_argv];
        return 0;
    }
    if (a->kind == VBD_INT) return a->i ? (char *)ptr_arg(a->i, 1) : 0;
    if (a->kind == VBD_PTR) return (char *)a->p;
    return 0;
}

/* a Variant ByRef (As Variant, As Any): a VARIANT of 16 bytes - vt, then the value at offset 8; a String
 * as a BSTR of its Unicode text */
typedef struct { int i; vbvar *v; unsigned char buf[24], was[24]; char *bstr; } mvar;   /* (24: a VARIANT of 64-bit Windows) */
static void var_put(mvar *m)
{
    vbvar *v = m->v;
    unsigned char *b = m->buf;
    memset(b, 0, sizeof m->buf);
    vb_u16 vt = v->vt;
    m->bstr = 0;
    switch (vt) {
    case VT_I2: case VT_BOOL: memcpy(b + 8, &v->u.i, 2); break;
    case VT_I4: case VT_ERROR: memcpy(b + 8, &v->u.l, 4); break;
    case VT_R4: memcpy(b + 8, &v->u.f, 4); break;
    case VT_R8: case VT_DATE: memcpy(b + 8, &v->u.d, 8); break;
    case VT_CY: memcpy(b + 8, &v->u.cy, 8); break;
    case VT_UI1: b[8] = v->u.b; break;
    case VT_DECIMAL:
        b[2] = (unsigned char)(v->pad & 0xFF); b[3] = (v->pad & 0x8000) ? 0x80 : 0;
        memcpy(b + 4, &v->u.dec.hi, 4); memcpy(b + 8, &v->u.dec.lo, 4); memcpy(b + 12, &v->u.dec.mid, 4);
        break;
    case VT_BSTR:
        if (v->u.s.p) {
            m->bstr = bstr_new(v->u.s.p, v->u.s.len * 2);
#ifdef _WIN32
            void *pp = m->bstr; memcpy(b + 8, &pp, sizeof pp);
#else
            vb_i32 a = vb_varptr(m->bstr, v->u.s.len * 2 + 2); memcpy(b + 8, &a, 4);
#endif
        }
        break;
    case VT_EMPTY: case VT_NULL: break;
    case VT_I8: memcpy(b + 8, &v->u.ll, 8); break;
    default:
        vt = v->vt;                             /* objects, arrays: the type only */
        if (vb_vt_raw(vt)) memcpy(b + 8, &v->u.ll, 8);   /* a PROPVARIANT's own (VT_LPWSTR ...): its 8 bytes */
        break;
    }
    memcpy(b, &vt, 2);
    memcpy(m->was, b, sizeof m->buf);
}
static void var_get(mvar *m)
{
    unsigned char *b = m->buf;
    if (memcmp(b, m->was, sizeof m->buf)) {    /* the procedure wrote into it */
        vb_u16 vt; memcpy(&vt, b, 2);
        vbvar n; memset(&n, 0, sizeof n);
        n.vt = vt;
        int ok = 1;
        switch (vt) {
        case VT_EMPTY: case VT_NULL: break;
        case VT_I2: case VT_BOOL: memcpy(&n.u.i, b + 8, 2); break;
        case VT_I4: case VT_ERROR: memcpy(&n.u.l, b + 8, 4); break;
        case VT_R4: memcpy(&n.u.f, b + 8, 4); break;
        case VT_R8: case VT_DATE: memcpy(&n.u.d, b + 8, 8); break;
        case VT_CY: memcpy(&n.u.cy, b + 8, 8); break;
        case VT_UI1: n.u.b = b[8]; break;
        case VT_I8: memcpy(&n.u.ll, b + 8, 8); break;
#ifdef _WIN32
        case VT_BSTR: {                         /* (PropVariantToVariant, VariantCopy ... into a Variant of the program) */
            void *bs; memcpy(&bs, b + 8, sizeof bs);
            if (bs == (void *)m->bstr) { ok = 0; break; }   /* (its own BSTR, not changed) */
            n.u.s = vb_com_bstr_take(bs);       /* the Variant owns it, as VB6's */
            break;
        }
#else
        case VT_BSTR: {                         /* (IPropertyStore's GetValue of shellns.inc, PropVariantToVariant):
                                                   the number of a BSTR; the Variant gets a copy of its text */
            vb_i32 a, was; memcpy(&a, b + 8, 4); memcpy(&was, m->was + 8, 4);
            vb_u16 wvt; memcpy(&wvt, m->was, 2);
            if (wvt == VT_BSTR && a == was) { ok = 0; break; }   /* (its own BSTR, not changed) */
            const vb_wchar *w = a ? (const vb_wchar *)vb_ptr_try(a, 2) : 0;
            vb_i32 len = w ? wlen(w) : 0;
            n.u.s = vb_stmp(len);
            if (len) memcpy(n.u.s.p, w, 2 * (size_t)len);
            break;
        }
#endif
        default:
            if (vb_vt_raw(vt)) memcpy(&n.u.ll, b + 8, 8);   /* VT_LPWSTR of a PROPVARIANT (IPropertyEnumType's GetValue) */
            else ok = 0;
        }
        if (ok) { vb_vset(m->v, n); }
    }
    bstr_free(m->bstr);
}
/* a ByRef Variant parameter of a callback (AddressOf): the Variant of the program at that address (VarPtr of a
   Variant, kind 6: IEnumVARIANT's Next of a lightweight object, lw_fill), else a VARIANT of 16 bytes in memory, in
   tmp before the call and back after it (cgen x_addressof; SimplyVBUnit's modIEnumerator: VariantCopyInd prgVar, ...) */
vbvar *vb_cb_var(vb_i32 addr, vbvar *tmp)
{
    *tmp = vb_v_empty();
    if (!addr) return tmp;
    amap *m = map_find(addr, 1);                /* (Windows too since Phase 62c: lw_fill of a win32 program) */
    if (m && m->kind == 6 && m->fake == addr) return (vbvar *)m->real;
    char *p = cb_addr(addr, 16);
    if (p) { mvar mm; memset(&mm, 0, sizeof mm); mm.v = tmp; memcpy(mm.buf, p, 16); var_get(&mm); }
    return tmp;
}
void vb_cb_var_out(vb_i32 addr, vbvar *v, vbvar *tmp)
{
    if (v != tmp) return;
    char *p = addr ? cb_addr(addr, 16) : 0;
    if (p) { mvar mm; memset(&mm, 0, sizeof mm); mm.v = tmp; var_put(&mm); memcpy(p, mm.buf, 16); }   /* (its BSTR: the caller's) */
    vb_vfree(tmp);
}

static char dll_ring[64][256];
static vb_declare *dll_cur;                     /* (the Declare being called: its arguments being made, for the crash filter) */
static unsigned dll_ringn;
const char *vb_dll_ring_last(void) { return dll_ringn ? dll_ring[(dll_ringn - 1) & 63] : ""; }
void vb_dll_ring_dump(void)                     /* (the crash filter of winui.c: the last calls of Declares) */
{
    unsigned n = dll_ringn < 64 ? dll_ringn : 64;
    for (unsigned i = dll_ringn - n; i != dll_ringn; i++) fprintf(stderr, "last %s\n", dll_ring[i & 63]);
    if (dll_cur) fprintf(stderr, "in the call of %s!%s\n", dll_cur->lib ? dll_cur->lib : "?", dll_cur->entry ? dll_cur->entry : "?");
    if (dll_cur && dll_cur_udt) {
        fprintf(stderr, "  making argument %d: a Type of %d bytes, %d fields:", dll_cur_arg + 1, (int)dll_cur_udt->size, (int)dll_cur_udt->nfields);
        for (int i = 0; i < dll_cur_udt->nfields && i < 40; i++)
            fprintf(stderr, " %d/%d@%d", (int)dll_cur_udt->fields[i].kind, (int)dll_cur_udt->fields[i].arr, (int)dll_cur_udt->fields[i].offset);
        fprintf(stderr, "\n");
    }
}
static vb_i64 call(vb_declare *d, vb_i32 argc, vb_dllarg *argv, int *ok, int rk, double *dres)
{
    *ok = 0;
    dll_cur = d;
    if (dres) *dres = 0;
    /* a Long variable ByRef (cgen marks it i = -4): on 64-bit Windows a DLL may write a handle of 8 bytes there
       (mixerOpen's HMIXER *, RegOpenKeyEx's HKEY *): it gets a slot of 8 bytes and the variable its low 32 bits */
    vb_i32 *lref[16] = { 0 };
    for (int i = 0; i < argc && i < 16; i++)
        if (argv[i].kind == VBD_PTR && argv[i].i == -4) { argv[i].i = 0; lref[i] = (vb_i32 *)argv[i].p; }
    (void)lref;
    if (!vb_errpend && argc == 8 && d->entry && name_is(d->entry, "DispCallFunc")) {   /* (a member of an object of the
                                                                                         program by its slot: Phase 59) */
        vb_i64 r;
        if (vt6_dispcall(argc, argv, &r)) { *ok = 1; return r; }
    }
    if (vb_errpend || !resolve(d)) return 0;
#ifdef _WIN32
    /* PeekMessage / GetMessage / DispatchMessage of user32 itself: first what the program posted to its own windows
       (the forms runtime's queue: vb_postq_take) */
    if (d->state == 2 && d->entry && argc >= 4 && vb_postq_take &&
        (name_is(d->entry, "PeekMessageW") || name_is(d->entry, "PeekMessageA") || name_is(d->entry, "PeekMessage") ||
         name_is(d->entry, "GetMessageW") || name_is(d->entry, "GetMessageA") || name_is(d->entry, "GetMessage")) &&
        vb_postq_take(argc, argv, d->entry[0] == 'G')) {
        *ok = 1;
        return 1;
    }
    if (d->state == 2 && d->entry && argc >= 1 && vb_postq_dispatch &&
        (name_is(d->entry, "DispatchMessageW") || name_is(d->entry, "DispatchMessageA") || name_is(d->entry, "DispatchMessage"))) {
        vb_i64 r;
        if (vb_postq_dispatch(argc, argv, &r)) { *ok = 1; return r; }
    }
    /* RegisterActiveObject of an object of a private class (a Standard EXE's): VB6's object does not let COM marshal
       it - 0x800A0062 (oracle DEV-22/apis); the CCW of the runtime would (Linux: winapi.inc) */
    if (d->state == 2 && d->entry && !strcmp(d->entry, "RegisterActiveObject") && argc > 0 &&
        argv[0].kind == VBD_OBJ && vb_obj_private((vbobj)argv[0].p)) {
        *ok = 1;
        return (vb_i32)0x800A0062;
    }
#endif
    if (d->state == 4) {                        /* an object of the program behind an interface (vb_com_vtthis) */
        vb_i64 r = argc > 0 ? vb_comvt_dllcall((vbobj)(intptr_t)argv[0].i, (const vb_comvt *)d->fn, atoi(d->entry),
                                               argc - 1, argv + 1) : 0;
        *ok = 1;
        return r;
    }
#ifndef _WIN32
    if (d->state == 5) return wcall((wspec *)d->fn, argc, argv, ok, rk, dres);
#endif
    if (argc > 16) { vb_raise(450); return 0; }
    char lk[64] = "";
    if (d->state == 3 && d->lib) lib_key(d->lib, lk, sizeof lk);
    if (d->state == 1 && d->fn == (void *)v_VarPtr && argc == 1 && argv[0].kind == VBD_ARR) {
        *ok = 1;                                /* VarPtrArray(a()): the array variable itself (arr_overlay) */
        return argv[0].p ? map_addr_k(argv[0].p, (vb_i32)sizeof(vbarr), 3) : 0;
    }
    /* __vbaAryMove a(), ByRef pSA (MoveArray bPixels(), VarPtr(tPixDesc) of The trick's SaveImage): a() becomes the
       array the SAFEARRAY at pSA describes - over its memory, as with arr_overlay -, and the source pointer 0 */
    if (d->state == 1 && d->fn == (void *)v_vbaAryMove) {
        *ok = 1;
        if (argc != 2 || argv[0].kind != VBD_ARR || !argv[0].p) { vb_raise(5); return 0; }
        vb_i32 v = 0;
        if (argv[1].kind == VBD_PTR && argv[1].p) { memcpy(&v, argv[1].p, 4); memset(argv[1].p, 0, 4); }
        else if (argv[1].kind == VBD_INT) v = (vb_i32)argv[1].i;
        else { vb_raise(5); return 0; }
        arr_from_sa((vbarr *)argv[0].p, v);
        return 0;
    }
    /* SAPtr(a) = VarPtr(sa) / SAPtr(a) of SimplyVBUnit's type library (PutMem4 / GetMem4 of the array argument, a
       SAFEARRAY ** in VB6): the array over the memory sa describes (arr_from_sa), 0 lets it go; its SAFEARRAY (sa_of) */
    if (d->state == 1 && (d->fn == (void *)v_PutMem4 || d->fn == (void *)v_GetMem4) && argc == 2 &&
        argv[0].kind == VBD_ARR && argv[0].p) {
        *ok = 1;
        vbarr *a = (vbarr *)argv[0].p;
        if (d->fn == (void *)v_PutMem4) {
            vb_i32 v = argv[1].kind == VBD_INT ? (vb_i32)argv[1].i : 0;
            if (!v && a->fixed == VBA_EXTERN) vb_afree(a);   /* (only lets the memory go) */
            else if (v) arr_from_sa(a, v);
        } else if (argv[1].kind == VBD_PTR && argv[1].p) {
            vb_i32 v = a->nd > 0 ? sa_of(a) : 0;
            memcpy(argv[1].p, &v, 4);
        }
        return 0;
    }
    for (int i = 0; i < argc; i++)            /* an array: its data (DirectX 8's procedures take the array) */
        if (argv[i].kind == VBD_ARR && strcmp(lk, "dx8vb")) {
            argv[i].kind = VBD_PTR;
            argv[i].p = argv[i].p ? (void *)((vbarr *)argv[i].p)->data : 0;
        }
    if (d->state != 2)                          /* the procedures of the runtime take a Single as a Double, a Currency */
        for (int i = 0; i < argc; i++) {        /* as its 64-bit number */
            if (argv[i].kind == VBD_SNG) argv[i].kind = VBD_DBL;
            else if (argv[i].kind == VBD_CUR) argv[i].kind = VBD_INT;
        }
    for (int i = 0; i < argc; i++)            /* a Variant ByVal to As Any: VB6 pushes its 16 bytes */
        if (argv[i].kind == VBD_BADCC) { vb_raise(49); return 0; }
    marg mbuf[16];
    int badcc = 0;                              /* (the stack of a call of 32-bit Windows was not as it should be) */
    /* a method of an object of the runtime (Lib "*vtbl", this one of its objects): Unicode BSTRs in the Types */
    int wide = d->lib && d->lib[0] == '*' && argc > 0 && argv[0].kind == VBD_INT && vb_ownif &&
               vb_ownif->object((void *)(intptr_t)argv[0].i) != 0;
    /* a number in the range of the VarPtr of a Type that is not in its VB6 layout (vb_varptr_udt): the procedure
       gets the same place of a copy of it in that layout, copied back after the call */
    struct { char *real; const vb_udt *u; vb_i64 fake; char *buf; mstrs strs; amap m; vb_i32 one, len; } sh[4];
    int nsh = 0;
    for (int i = 0; i < argc; i++) {
        if (argv[i].kind != VBD_INT || !argv[i].i) continue;
#if defined(_WIN32) && !defined(_WIN64)
        /* (Phase 59b) the ArrPtr of an array in such a Type (its descriptor's address: the number is the address on
           32-bit Windows): the array itself (CopyMemory lPtr, ByVal ArrPtr(uOutput.Data), 4 - arr_move), not a copy
           of the whole Type with its arrays of megabytes for each call (VbVncServer's send buffer: a frame took 15 s) */
        if (map_hget((void *)(uintptr_t)argv[i].i, 3) >= 0) continue;
#endif
        if (var_own_at(argv[i].i)) continue;       /* (another variable there: var_own_at) */
        amap *m = map_find(argv[i].i, 1);
        if (!m || !m->u || m->kind != 0) continue;
        int k = 0;
        while (k < nsh && sh[k].real != m->real) k++;
        if (k == nsh) {
            if (!udt_sane(m->u, m->real, 0)) continue;   /* (a Type that is no more: see udt_sane) */
            fstr_wide = 1;                      /* (the memory of VB6: its fixed-length Strings in Unicode) */
            vb_i32 al, vs = udt_size(m->u, m->real, &al) * (m->n > 0 ? m->n : 1);   /* (an array of them: all) */
            fstr_wide = 0;
            if (nsh == 4 || argv[i].i - m->fake >= vs) continue;
            memset(&sh[k], 0, sizeof sh[k]);
            sh[k].real = m->real; sh[k].u = m->u; sh[k].fake = m->fake; sh[k].strs.wide = wide;
            sh[k].m = *m;                       /* (a copy: the map may grow during the call) */
            vb_i32 len;
            if (!(sh[k].buf = layout_copy(m, &len, &sh[k].one, &sh[k].strs))) continue;
            sh[k].len = len;
            nsh++;
        }
        argv[i].kind = VBD_PTR;
        argv[i].p = sh[k].buf + (argv[i].i - sh[k].fake);
    }
#if defined(_WIN32) && !defined(_WIN64)
    vb_i32 rcnt[16];                            /* (the elements of a Type passed: those after it go too) */
    for (int i = 0; i < argc && i < 16; i++)
        rcnt[i] = argv[i].kind == VBD_UDT && argv[i].i > 1 && argv[i].i < (1 << 20) ? (vb_i32)argv[i].i : 1;
#endif
    int nm = marshal_in(argc, argv, mbuf, wide);
    /* ByVal String: an ANSI BSTR, copied back afterwards (the procedure may write into it);
     * ByRef String: the address of one, and what the procedure leaves there comes back */
    char *ansi[16] = { 0 };
    vb_i64 slot[16] = { 0 };            /* the BSTR of a ByRef String: its number here, its address for a DLL */
    int post[16] = { 0 }; vbs *psv[16] = { 0 };   /* (the BSTRs and interfaces of a method of a vtable) */
    void *ounk[16] = { 0 };                     /* (an object of COM ByRef: the interface given, released after) */
    (void)ounk;
    int real = d->state == 2;
#if defined(_WIN32) && !defined(_WIN64)
    /* 32-bit Windows: a pointer in a record the procedure gets that is the VarPtr of an element of an array of Types
       not in their VB6 layout (D3D11_SUBRESOURCE_DATA.pSysMem = VarPtr(obj.vertexBuffer(0)) of VBD3D11's tutorial 9,
       a Type with fixed arrays; CreateBuffer of d3d11.dll): the address of a copy in that layout, as for a number
       given to the procedure itself (sh above); the record's word put back after the call, the copy back into the
       array (Phase 58b - Linux: d3d11.inc d3_data) */
    struct { vb_i32 *at; vb_i32 was; void *h; } rp[16];
    int nrp = 0;
    if (real)
        for (int k = 0; k < nm; k++) {
            int ai = mbuf[k].i;
            vb_dllarg *a = &argv[ai];
            if (a->kind != VBD_PTR || !a->p || a->i <= 0) continue;
            vb_i64 bytes = (vb_i64)a->i * (mbuf[k].buf ? (mbuf[k].n > 0 ? mbuf[k].n : 1) : (ai < 16 ? rcnt[ai] : 1));
            for (vb_i64 off = 0; off + 4 <= bytes && off < 65536 && nrp < 16; off += 4) {
                vb_i32 w;
                memcpy(&w, (char *)a->p + off, 4);
                if ((vb_u32)w < 0x10000u) continue;
                void *h = 0, *q = vb_ptr_layout_rw((vb_i64)(vb_u32)w, &h);
                if (!q) continue;
                rp[nrp].at = (vb_i32 *)((char *)a->p + off); rp[nrp].was = w; rp[nrp].h = h; nrp++;
                vb_i32 nvw = (vb_i32)(intptr_t)q;
                memcpy((char *)a->p + off, &nvw, 4);
            }
        }
    /* (Phase 59b) a Long that is the VarPtr of an element of an array of Variants (vb_varptr_velem), or the VarPtr of a
       Type of the program in the VB6 layout already (a flat one: APIDISPPARAMS of wqweto's cWebView2) with such a
       number in it: VARIANTs of 16 bytes there for the procedure (vb_ptr_layout_rw), back into the array after it */
    vb_i32 vslot[16];
    if (real && nvarrs)
        for (int i = 0; i < argc && i < 16 && nrp < 16; i++) {
            if (argv[i].kind != VBD_INT || !argv[i].i) continue;
            if (varr_has((vb_u32)argv[i].i)) {
                void *h = 0, *q = vb_ptr_layout_rw(argv[i].i, &h);
                if (!q) continue;
                vslot[i] = (vb_i32)argv[i].i;
                rp[nrp].at = &vslot[i]; rp[nrp].was = vslot[i]; rp[nrp].h = h; nrp++;
                argv[i].i = (vb_i64)(uintptr_t)q;
                continue;
            }
            amap *m = map_find(argv[i].i, 4);
            if (!m || m->kind != 0 || m->u || m->size < 4 || m->size > 4096) continue;
            for (vb_i32 off = 0; off + 4 <= m->size && nrp < 16; off += 4) {
                vb_i32 w;
                memcpy(&w, m->real + off, 4);
                if (!varr_has((vb_u32)w)) continue;
                void *h = 0, *q = vb_ptr_layout_rw((vb_i64)(vb_u32)w, &h);
                if (!q) continue;
                rp[nrp].at = (vb_i32 *)(m->real + off); rp[nrp].was = w; rp[nrp].h = h; nrp++;
                vb_i32 nvw = (vb_i32)(intptr_t)q;
                memcpy(m->real + off, &nvw, 4);
            }
        }
    /* (Phase 59b) the same in a Type given by its VarPtr as a Long (its copy in the VB6 layout, sh above): IDispatch::Invoke
       of wqweto's cWebView2 (VarPtr(uParams), uParams.rgvarg = VarPtr(aRev(0)) of an array of Variants) */
    if (real)
        for (int k = 0; k < nsh && nrp < 16; k++)
            for (vb_i32 off = 0; off + 4 <= sh[k].len && off < 4096 && nrp < 16; off += 4) {
                vb_i32 w;
                memcpy(&w, sh[k].buf + off, 4);
                if ((vb_u32)w < 0x10000u) continue;
                void *h = 0, *q = vb_ptr_layout_rw((vb_i64)(vb_u32)w, &h);
                if (!q) continue;
                rp[nrp].at = (vb_i32 *)(sh[k].buf + off); rp[nrp].was = w; rp[nrp].h = h; nrp++;
                vb_i32 nvw = (vb_i32)(intptr_t)q;
                memcpy(sh[k].buf + off, &nvw, 4);
            }
    /* the same for the Long arguments of DispCallFunc (prgpvarg: the VarPtr of each Variant): a member of an interface
       called with the VarPtr of a Type not in its VB6 layout (QueryInterface(VarPtr(iid), ...) with an IID of a fixed
       Byte array) gets the address of a copy in that layout (Phase 58b: D3DReflect's object; Linux: d3d11.inc) */
    if (real && argc == 8 && d->entry && name_is(d->entry, "DispCallFunc") && argv[6].kind == VBD_PTR && argv[6].p &&
        argv[4].kind == VBD_INT && argv[4].i > 0 && real_mem((vb_i64)(intptr_t)argv[6].p, (vb_i32)argv[4].i * 4)) {
        const vb_u32 *pv = (const vb_u32 *)argv[6].p;
        for (vb_i64 j = 0; j < argv[4].i && j < 64 && nrp < 16; j++) {
            vbvar *v = (vbvar *)(uintptr_t)pv[j];
            if (!v || !real_mem((vb_i64)(uintptr_t)v, (vb_i32)sizeof *v) || v->vt != 3 || (vb_u32)v->u.l < 0x10000u) continue;
            void *h = 0, *q = vb_ptr_layout_rw((vb_i64)(vb_u32)v->u.l, &h);
            if (!q) continue;
            rp[nrp].at = &v->u.l; rp[nrp].was = v->u.l; rp[nrp].h = h; nrp++;
            v->u.l = (vb_i32)(intptr_t)q;
        }
    }
#endif
#ifndef _WIN32
    /* the number of AddressOf to a shared object of Linux: the C procedure cgen made for it (vb_addressof_nat) */
    if (real)
        for (int i = 0; i < argc; i++)
            if (argv[i].kind == VBD_INT && argv[i].i) {
                void *nat = vb_callback_native(argv[i].i);
                if (nat) argv[i].i = (vb_i64)(intptr_t)nat;
            }
#endif
    if (!real)                                  /* (a procedure of the runtime: a BSTR as StrPtr / an ANSI BSTR *) */
        for (int i = 0; i < argc; i++) {
            if (argv[i].kind == VBD_BSTR) { argv[i].kind = VBD_INT; argv[i].i = vb_strptr(*argv[i].s); argv[i].s = 0; }
            else if (argv[i].kind == VBD_BSREF) argv[i].kind = VBD_SREF;
        }
    mvar mv[16]; int nv = 0;
    for (int i = 0; i < argc; i++) {
        if (argv[i].kind == VBD_STR) ansi[i] = bstr_ansi(argv[i].s);
        else if (argv[i].kind == VBD_SREF) {
            char *b = bstr_ansi(argv[i].s);
            slot[i] = real ? (vb_i64)(intptr_t)b : bstr_ret(b);
            argv[i].kind = VBD_PTR;
            argv[i].p = &slot[i];
            argv[i].i = -1;                     /* (marks it, for after the call) */
        } else if (argv[i].kind == VBD_BSTR) {   /* a method of a vtable: ByVal String, a BSTR as it is (Unicode) */
            slot[i] = (vb_i64)(intptr_t)vb_com_bstr_make(argv[i].s);
            post[i] = 1; argv[i].kind = VBD_INT; argv[i].i = slot[i]; argv[i].s = 0;
        } else if (argv[i].kind == VBD_BSREF) {  /* ByRef String: a BSTR *, and what the method leaves there */
            slot[i] = (vb_i64)(intptr_t)vb_com_bstr_make(argv[i].s);
            post[i] = 2; psv[i] = argv[i].s;
            argv[i].kind = VBD_PTR; argv[i].p = &slot[i]; argv[i].s = 0; argv[i].i = -2;
        } else if (argv[i].kind == VBD_OBJ) {    /* ByVal IFoo *: the interface pointer of the object */
            slot[i] = (vb_i64)(intptr_t)vb_com_unk_of((vbobj)argv[i].p, (const char *)argv[i].s);
            post[i] = 3; argv[i].kind = VBD_INT; argv[i].i = slot[i]; argv[i].s = 0;
        } else if (argv[i].kind == VBD_OREF && (d->cconv & VB_DECL_RAWOBJ) && d->lib && d->lib[0] == '*') {
            /* (a slot of a vtable of the forms runtime that takes object variables as they are - an array of objects
               of Direct3D 11, ppVertexBuffers: vb_ownif_rawobj, Phase 58) */
            argv[i].kind = VBD_PTR; argv[i].s = 0; argv[i].i = 0;
        } else if (argv[i].kind == VBD_OREF) {   /* an object ByRef to As Any: its ObjPtr (CopyMemory o, lPtr, 4) */
            vbobj *ov = (vbobj *)argv[i].p;
            slot[i] = *ov ? (vb_i64)map_addr_k(vb_oid(*ov), (vb_i32)sizeof(vbobjh), 5) : 0;
#ifdef _WIN32
            /* an object of COM ByRef to a DLL of Windows: its interface pointer, as VB6 passes it (fafalone's
               ucShellBrowse: shell32 called the object of the runtime as an interface - a crash); IFoo ** of a method
               of a type library (s: the IID of IFoo, cgen): that interface (Phase 58b: OMSetRenderTargets of
               Direct3D 11, whose views' IUnknown is another pointer) */
            if (*ov && real && vb_is_com(vb_oid(*ov))) {
                const char *oiid = d->lib && d->lib[0] == '*' ? (const char *)argv[i].s : 0;
                ounk[i] = vb_com_unk_of(vb_oid(*ov), oiid && *oiid ? oiid : 0);
                if (!ounk[i] && oiid) ounk[i] = vb_com_unk_of(vb_oid(*ov), 0);
                slot[i] = (vb_i64)(intptr_t)ounk[i];
            }
#endif
            argv[i].i = slot[i];               /* (the value before the call) */
            argv[i].s = (vbs *)ov;
            argv[i].kind = VBD_PTR;
            argv[i].p = &slot[i];
        } else if (argv[i].kind == VBD_VAR) {
            mvar *m = &mv[nv++];
            m->i = i; m->v = (vbvar *)argv[i].p;
            var_put(m);
            argv[i].kind = VBD_PTR;
            argv[i].p = m->buf;
        }
    }
    struct cvar cvl[16];                        /* (var_at: the program's Variants behind their buffers) */
    for (int k = 0; k < nv; k++) { cvl[k].buf = mv[k].buf; cvl[k].v = mv[k].v; }
    struct cvar *cv_was = cur_vars; int cn_was = cur_nvars;
    cur_vars = cvl; cur_nvars = nv;
    /* the native code of VB6 starts each Declare call from error 0: a procedure that sets no error leaves 0 (w_crypt1
       on Windows 7: CryptImportKey, CryptSetKeyParam, CryptVerifySignature after a failed call); P-code (and the
       IDE's runs) keeps what the call before left (t_declare2: GetTickCount, MulDiv, CopyMemory) - VB-TESTS/DEV-LDE,
       the same calls made by VB6 both ways on Windows 7 (vb_lasterr_keep, from the .vbp's CompilationType).
       GetLastError / WSAGetLastError themselves still give the error of the call before them (README, Known
       differences) */
    if (!vb_lasterr_keep && d->entry && strcmp(d->entry, "GetLastError") && strcmp(d->entry, "WSAGetLastError")) {
#ifdef _WIN32
        SetLastError(0);
#else
        emu_lasterr = 0;
#endif
    }
    for (int i = 0; i < argc; i++)            /* VB6: a call with a String argument (not vbNullString) starts from 0 */
        if (ansi[i] || (argv[i].kind == VBD_PTR && argv[i].p == &slot[i] && slot[i])) {   /* (not vbNullString) */
#ifdef _WIN32
            SetLastError(0);
#else
            emu_lasterr = 0;
#endif
            break;
        }
    args x = { argv, argc, ansi };
    vb_i64 r = 0;
#ifdef _WIN32
#define LASTERR() (vb_lastdllerr = (vb_i32)GetLastError())
#else
#define LASTERR() (vb_lastdllerr = emu_lasterr)
#endif
    void *fn = d->fn; int st = d->state;
#ifdef _WIN32
    /* a window of Windows itself (CreateWindowEx of a class of Windows / comctl32 in a form, Phase 20.17 w_sysctl):
       the real procedure of user32 for it, not the one of the forms runtime (which knows only the program's windows) */
    if (st == 3 && vb_hwnd_foreign && argc > 0 && argv[0].kind == VBD_INT && hwnd_first(d->entry) &&
        vb_hwnd_foreign((vb_i32)argv[0].i)) {
        void *rf = real_proc(d);
        if (rf) { fn = rf; st = 2; }
        /* WM_SETFONT with a font of the runtime (UserControl.Font of vbAccelerator's ColumnTreeView): Windows' own
           font of it (realdc.inc win_real_obj) */
        if (rf && vb_realobj_hook && argc >= 3 && argv[1].kind == VBD_INT && argv[1].i == 0x30 && argv[2].kind == VBD_INT &&
            d->entry && (name_is(d->entry, "SendMessageA") || name_is(d->entry, "SendMessageW") || name_is(d->entry, "SendMessage") ||
                         name_is(d->entry, "PostMessageA") || name_is(d->entry, "PostMessageW"))) {
            vb_i64 h = vb_realobj_hook((vb_i32)argv[2].i);
            if (h) argv[2].i = h;
        }
    }
    /* PeekMessage / GetMessage for a window of Windows (32-bit: the MSG of the program is Windows' own; 64-bit: its
       32-bit MSG through winui.c lbw_x64, Phase 50): the messages Windows itself posted to it - ws2_32's WSAAsyncSelect
       to cAsyncSocket's helper window, which its SyncWaitForEvent takes with PeekMessage(hWnd, msg, msg, PM_REMOVE)
       (wqweto 2026-12-13: test/Secure, "Timeout") */
    if (st == 3 && vb_hwnd_foreign && argc >= 4 && argv[1].kind == VBD_INT && argv[1].i &&
        argv[1].i != -1 && d->entry && (name_is(d->entry, "PeekMessageA") || name_is(d->entry, "PeekMessageW") ||
        name_is(d->entry, "GetMessageA") || name_is(d->entry, "GetMessageW")) && vb_hwnd_foreign((vb_i32)argv[1].i)) {
        void *rf = real_proc(d);
        if (rf) { fn = rf; st = 2; }
    }
    if (vb_native_target_hook && d->lib && d->lib[0] == '*')   /* (a method of a vtable) */
        for (int i = 0; i < argc; i++) {
            vb_i32 v = 0;
            if (argv[i].kind == VBD_INT) v = (vb_i32)argv[i].i;
            else if ((argv[i].kind == VBD_UDT || argv[i].kind == VBD_PTR) && argv[i].p) memcpy(&v, argv[i].p, 4);
            vb_i64 nh = v ? vb_native_target_hook(v) : 0;
            if (nh && argv[i].kind == VBD_INT) argv[i].i = nh;   /* (Picture1.hWnd of a PictureBox with a border:
                                                                    the window inside it, as VB6's, Phase 58b) */
        }
#if defined(_WIN64)
    if (vb_syswnd_create && argc >= 12 && d->entry && (name_is(d->entry, "CreateWindowExA") ||
        name_is(d->entry, "CreateWindowExW") || name_is(d->entry, "CreateWindowEx"))) {
        int done = 0;
        vb_dllarg *sa = cur_argv; char **sn = cur_ansi; int sc = cur_argc;
        cur_argv = argv; cur_ansi = ansi; cur_argc = argc;   /* (vb_dllarg_str: the ANSI class name) */
        vb_i64 h = vb_syswnd_create(argc, argv, name_is(d->entry, "CreateWindowExW"), &done);
        cur_argv = sa; cur_ansi = sn; cur_argc = sc;
        if (done) { dll_cur = 0; *ok = 1; cur_vars = cv_was; cur_nvars = cn_was; return h; }
    }
#endif
#endif
    dll_cur = 0;                                /* (its arguments are made) */
    int tprint = 0;                             /* (VBRT_TRACE_ONLY: the result printed too) */
    {   /* VBRT_TRACE: the last calls of Declares in a ring (printed by a crash, winui.c); VBRT_TRACE=2 each call too,
           with its arguments (kind:value); st: 1 / 3 the runtime's, 2 the DLL's */
        static int tc = -1;
        if (tc < 0) { const char *t = getenv("VBRT_TRACE"); tc = t ? (atoi(t) >= 2 ? 2 : 1) : 0; }
        if (tc) {
            char *b = dll_ring[dll_ringn++ & 63]; int k;
            k = snprintf(b, 256, "dll%d: %s!%s", st, d->lib ? d->lib : "?", d->entry ? d->entry : "?");
            for (int i = 0; i < argc && k < 240; i++) k += snprintf(b + k, (size_t)(256 - k), " %d:%lld", argv[i].kind, (long long)argv[i].i);
            /* (VBRT_TRACE_ONLY="ws2_32 user32": only the calls of those libraries / names - a trace that keeps the
               timing of a program, Phase 50) */
            static const char *only = (const char *)-1;
            if (only == (const char *)-1) only = getenv("VBRT_TRACE_ONLY");
            if (tc >= 2 && (!only || (d->lib && strstr(only, d->lib)) || (d->entry && strstr(only, d->entry)))) {
                static int tt = -1;             /* (VBRT_TRACE_TIME: the ms of each call in front, Phase 59b) */
                if (tt < 0) tt = getenv("VBRT_TRACE_TIME") != 0;
#ifdef _WIN32
                if (tt) fprintf(stderr, "%lu ", (unsigned long)GetTickCount());
#else
                if (tt) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); fprintf(stderr, "%lu ", (unsigned long)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000)); }
#endif
                fprintf(stderr, "%s\n", b); fflush(stderr);
                tprint = only != 0;
            }
        }
    }
#ifdef _WIN32
    int osn = st == 2 && d->entry && !name_is(d->entry, "RtlMoveMemory") ? noslots : 0;
    vbobj *osv = osn ? oslot_snap() : 0;
    if (osv) osn = noslots;                     /* (the slots that are still there) */
#endif
#ifdef _WIN32
    int realcall = 0;
#endif
    if (st == 1) { r = ((apifn)fn)(&x); LASTERR(); }
    else if (st == 3) {
        vb_dllarg *sa = cur_argv; char **sn = cur_ansi; int sc = cur_argc;
        cur_argv = argv; cur_ansi = ansi; cur_argc = argc;
#ifdef _WIN32
        /* PeekMessage(..., PM_NOREMOVE) of the forms runtime: the messages Windows posted to a subclass of wqweto's MST
           wait for the program's own PeekMessage (mst_peeking) */
        int peek = argc >= 5 && argv[4].kind == VBD_INT && !(argv[4].i & 1) && d->entry &&
                   (name_is(d->entry, "PeekMessageA") || name_is(d->entry, "PeekMessageW") || name_is(d->entry, "PeekMessage"));
        if (peek) mst_peeking++;
        r = ((vb_apiext)fn)(argc, argv);
        if (peek && !--mst_peeking) mst_peek_done();
#else
        r = ((vb_apiext)fn)(argc, argv);
#endif
        LASTERR();
        cur_argv = sa; cur_ansi = sn; cur_argc = sc;
    }
    else {
#ifdef _WIN32
        realcall = 1; vb_dll_real_depth++;      /* (a procedure of a DLL runs: vb_dll_real_depth) */
        if (bstr_intercept(d->entry, &x)) { r = 0; goto bstr_done; }
#if defined(__i386__)
        /* a variadic procedure (cconv 2, issue #11): as many words as its arguments make (the caller takes them
           off: call_std_chk puts the stack back); ByRef ParamArray (cconv 4): the words of the "..." in a block,
           its address one word (a va_list) */
        int va = d->cconv & 2, nfix = d->cconv >> 8, wmax = va ? 38 : 15;
        unsigned w[40] = { 0 }; int nw = 0;
        vb_i64 wblk[20];
        for (int i = 0; i < argc && nw < wmax; i++) {
            if ((d->cconv & 4) && i == nfix) {
                w[nw++] = (unsigned)(uintptr_t)va_block(argv + i, argc - i, ansi + i, wblk, 0);
                break;
            }
            int k = argv[i].kind;
            if (k == VBD_DBL || k == VBD_CUR) {  /* 8 bytes: two words */
                union { double d; vb_i64 q; unsigned u[2]; } c;
                if (k == VBD_DBL) c.d = argv[i].d; else c.q = argv[i].i;
                w[nw++] = c.u[0]; w[nw++] = c.u[1];
            } else if (k == VBD_SNG) { union { float f; unsigned u; } c; c.f = (float)argv[i].d; w[nw++] = c.u; }
            else w[nw++] = k == VBD_PTR ? (unsigned)(uintptr_t)argv[i].p : k == VBD_STR ? (unsigned)(uintptr_t)ansi[i]
                         : (unsigned)argv[i].i;
        }
        if ((d->cconv & 4) && argc == nfix) w[nw++] = (unsigned)(uintptr_t)va_block(argv, 0, ansi, wblk, 0);
        if (va) {
            if (rk) *dres = call_std_d_chk(fn, w, nw, &badcc);
            else r = call_std_chk(fn, w, nw, &badcc);
            badcc = 0;
        }
        else if (rk) *dres = d->cconv ? call_std_d_c(fn, w) : call_std_d_chk(fn, w, nw, &badcc);
        else r = d->cconv ? call_std_c(fn, w) : call_std_chk(fn, w, nw, &badcc);
        LASTERR();
        goto copied;
#else
        {   /* a Long the program keeps at a window (SetWindowLong's GWL_USERDATA and extra bytes, SetClassLong's extra
               bytes, SetProp's data: cAsyncSocket's ObjPtr(Me) at its helper window, read back with GetWindowLong and
               __vbaObjSetAddref): Windows never takes it for an address - the number as the program gave it (Phase 50;
               the real address it stood for came back cut to 32 bits before) */
            int keep = -1;
            const char *en = d->entry ? d->entry : "";
            if (argc == 3 && argv[1].kind == VBD_INT &&
                (((name_is(en, "SetWindowLongA") || name_is(en, "SetWindowLongW") || name_is(en, "SetWindowLong")) &&
                  (argv[1].i == -21 || argv[1].i >= 0)) ||
                 ((name_is(en, "SetClassLongA") || name_is(en, "SetClassLongW") || name_is(en, "SetClassLong")) && argv[1].i >= 0)))
                keep = 2;
            if (argc == 3 && (name_is(en, "SetPropA") || name_is(en, "SetPropW") || name_is(en, "SetProp"))) keep = 2;
            /* (Phase 58b) the byte count of the memory procedures is a count, never an address: CopyMemory of a
               texture of 2048 x 512 bytes (1048576, the first number of the map) read 84 MB from elsewhere */
            if (argc == 3 && (name_is(en, "RtlMoveMemory") || name_is(en, "CopyMemory") || name_is(en, "MoveMemory") ||
                              name_is(en, "RtlCopyMemory"))) keep = 2;
            if ((argc == 2 || argc == 3) && (name_is(en, "RtlZeroMemory") || name_is(en, "ZeroMemory") ||
                                             name_is(en, "RtlFillMemory") || name_is(en, "FillMemory"))) keep = 1;
            /* (Phase 59b) the numbers of Winsock that are never addresses: the command of ioctlsocket / WSAIoctl
               (FIONREAD = &H4004667F was taken for an address once the map had grown that far: WSAEOPNOTSUPP),
               levels, options, lengths, flags, messages and events, the values of htons & co */
            unsigned kmask = keep >= 0 ? 1u << keep : 0;
            {
                char lk2[32] = "";
                if (d->lib) lib_key(d->lib, lk2, sizeof lk2);
                if (!strcmp(lk2, "ws2_32") || !strcmp(lk2, "wsock32")) {
                    static const struct { const char *n; unsigned m; } ws[] = {
                        { "ioctlsocket", 3 }, { "WSAIoctl", 1 | 2 | 8 | 32 }, { "setsockopt", 1 | 2 | 4 | 16 },
                        { "getsockopt", 1 | 2 | 4 }, { "send", 1 | 4 | 8 }, { "recv", 1 | 4 | 8 },
                        { "sendto", 1 | 4 | 8 | 32 }, { "recvfrom", 1 | 4 | 8 }, { "socket", 7 }, { "WSASocketA", 7 | 32 },
                        { "WSASocketW", 7 | 32 }, { "WSAAsyncSelect", 1 | 4 | 8 }, { "WSAEventSelect", 1 | 4 },
                        { "htons", 1 }, { "htonl", 1 }, { "ntohs", 1 }, { "ntohl", 1 }, { "inet_ntoa", 1 },
                        { "listen", 3 }, { "shutdown", 3 }, { "closesocket", 1 }, { "bind", 1 | 4 }, { "connect", 1 | 4 },
                        { "accept", 1 }, { "WSAAsyncGetHostByName", 2 | 16 }, { "WSAAsyncGetHostByAddr", 2 | 8 | 16 | 64 },
                        { "WSACancelAsyncRequest", 1 }, { "gethostname", 2 }, { "WSAStartup", 1 }, { 0, 0 } };
                    for (int w = 0; ws[w].n; w++) if (name_is(en, ws[w].n)) { kmask |= ws[w].m; break; }
                }
            }
            for (int i = 0; i < argc; i++)
                if (argv[i].kind == VBD_INT && !(i < 32 && (kmask >> i) & 1)) argv[i].i = real_int_arg(d, argv[i].i);
        }
#endif
#endif
        if (sizeof(void *) == 8 && !(d->lib && d->lib[0] == '*'))   /* (not a method of a vtable) */
            for (int i = 0; i < argc; i++)
                if (argv[i].kind == VBD_CUR && argv[i].d != 0) argv[i].i = ll_addr(argv[i].i);
        vb_i64 q[16] = { 0 }; double dd[16] = { 0 }; int isd[16] = { 0 };
#if defined(_WIN32) && defined(_WIN64)
        vb_i64 wide8[16], fake_from = next_fake;    /* (the shadows a call makes have numbers from here: item 24) */
        for (int i = 0; i < argc; i++)
            if (lref[i] && argv[i].kind == VBD_PTR && argv[i].p == lref[i]) { wide8[i] = *lref[i]; argv[i].p = &wide8[i]; }
#endif
        int cn = argc;                          /* (ByRef ParamArray: the fixed ones and the va_list) */
        vb_i64 vblk[20], vlist[4];
        for (int i = 0; i < argc; i++) {
            if ((d->cconv & 4) && i == (d->cconv >> 8)) {
                q[i] = (vb_i64)(intptr_t)va_block(argv + i, argc - i, ansi + i, vblk, vlist);
                cn = i + 1;
                break;
            }
            int k = argv[i].kind;
            if (k == VBD_DBL) { isd[i] = 1; dd[i] = argv[i].d; }
            else if (k == VBD_SNG) {             /* the float in the low 32 bits of its register */
                union { double d; float f[2]; } c; c.d = 0; c.f[0] = (float)argv[i].d; isd[i] = 1; dd[i] = c.d;
            }
            else q[i] = k == VBD_PTR ? (vb_i64)(intptr_t)argv[i].p : k == VBD_STR ? (vb_i64)(intptr_t)ansi[i] : argv[i].i;
        }
#if defined(_WIN32) && defined(_WIN64)
        /* a slot of the vtables of Direct3D 11 of the forms runtime (d3d11.inc, Phase 58b): its pointers numbers of the
           map, all of them, as on Linux - an address of 64-bit Windows can be below 4 GB, where the numbers are */
        if (argc > 0 && vb_ownif_rawobj && d->lib && d->lib[0] == '*' && argv[0].kind == VBD_INT &&
            vb_ownif_rawobj((void *)(intptr_t)argv[0].i))
            for (int i = 1; i < argc && i < 16; i++)
                if (argv[i].kind == VBD_PTR && argv[i].p)
                    q[i] = vb_varptr(argv[i].p, argv[i].i > 0 && argv[i].i < 0x40000000 ? (vb_i32)argv[i].i : 16);
#endif
        if ((d->cconv & 4) && argc == (d->cconv >> 8) && argc < 16) {
            q[argc] = (vb_i64)(intptr_t)va_block(argv, 0, ansi, vblk, vlist);
            cn = argc + 1;
        }
        int vac = (d->cconv & 6) == 2;          /* the arguments of "..." themselves (issue #11) */
#if defined(_WIN32) && defined(_WIN64)
        /* the structures of user32 in the layout of 32-bit Windows (WNDCLASSEX, MSG, PAINTSTRUCT ...): winui.c */
        if (!rk && d->lib) {
            extern int lbw_x64(const char *lib, const char *e, int argc, long long *q, const int *sz,
                               void *(*res)(int), long long *ret);
            char lk64[64]; lib_key(d->lib, lk64, sizeof lk64);
            int sz[16] = { 0 };
            for (int k = 0; k < nm; k++) if (argv[mbuf[k].i].kind == VBD_PTR) sz[mbuf[k].i] = (int)argv[mbuf[k].i].i;
            long long xr;
            if (lbw_x64(lk64, d->entry, argc, (long long *)q, sz, x64_res, &xr)) { r = xr; LASTERR(); goto x64_done; }
        }
#endif
#ifndef _WIN32
        if (st == 2) {                          /* a shared object of Linux: an error of a procedure of the program
                                                   it calls back comes out here, as VB6 unwinds through the DLL
                                                   (vb_native_cb_error; VbYoga: the logger of a fatal error of Yoga) */
            jmp_buf jb; jmp_buf *jb_was = native_jb;
            native_jb = &jb;
            if (!setjmp(jb)) r = vac ? call64v(fn, cn, isd, q, dd, rk, dres) : call64(fn, cn, isd, q, dd, rk, dres);
            else r = 0;
            native_jb = jb_was;
        } else
#endif
        r = vac ? call64v(fn, cn, isd, q, dd, rk, dres) : call64(fn, cn, isd, q, dd, rk, dres);
        if (rk == 2 && dres) { union { double d; float f[2]; } c; c.d = *dres; *dres = c.f[0]; }   /* a float in XMM0 */
        LASTERR();
#if defined(_WIN32) && defined(_WIN64)
x64_done:;
        rmem_note(d, argc, argv, r);
        if (hreal_lib(d)) {                     /* (the handles of crypt32 & co: real_int_arg, item 24) */
            hreal_add(r, fake_from);
            for (int i = 0; i < argc; i++) if (lref[i] && argv[i].p == &wide8[i]) hreal_add(wide8[i], fake_from);
        }
        for (int i = 0; i < argc; i++)
            if (lref[i] && argv[i].p == &wide8[i]) { *lref[i] = (vb_i32)wide8[i]; argv[i].p = lref[i]; }
#endif
    }
#undef LASTERR
#ifdef _WIN32
bstr_done:
#endif
#if defined(_WIN32) && defined(__i386__)
copied:
#endif
#ifdef _WIN32
    if (realcall && d->entry && (name_is(d->entry, "CoTaskMemAlloc") || name_is(d->entry, "CoTaskMemRealloc")) && r)
        cb_unfree((vb_i32)r);                   /* (the block is in use again: Phase 62c) */
#endif
    if (tprint) { fprintf(stderr, "  = %lld (error %d)\n", (long long)r, (int)vb_lastdllerr); fflush(stderr); }
#ifdef _WIN32
    if (realcall) vb_dll_real_depth--;
    if (osv) oslot_check(osv, osn);
#endif
    for (int i = 0; i < argc; i++) {          /* the BSTRs and interfaces of a method of a vtable */
        if (post[i] == 1) vb_com_bstr_free((void *)(intptr_t)slot[i]);
        else if (post[i] == 2) {
            vb_sset(psv[i], vb_com_bstr_take((void *)(intptr_t)slot[i]));
            argv[i].kind = VBD_SREF; argv[i].s = psv[i];
        } else if (post[i] == 3) vb_com_unref((void *)(intptr_t)slot[i]);
    }
    for (int i = 0; i < argc; i++) {
        if (ansi[i]) {
            vbs *s = argv[i].s;
            vbs t = vb_sfromansi(ansi[i], s->len);     /* same length as before the call */
            if (t.len == s->len) memcpy(s->p, t.p, sizeof(vb_wchar) * (size_t)s->len);
            bstr_free(ansi[i]);
        }
        if (argv[i].kind == VBD_PTR && argv[i].p == &slot[i] && argv[i].s && argv[i].i != -1) {
            vbobj *ov = (vbobj *)argv[i].s;     /* the object variable: what the procedure wrote, as VB6 (no AddRef) */
            vb_i32 nv = (vb_i32)slot[i];
#ifdef _WIN32
            vbobj mine = slot[i] != argv[i].i ? own_raw(slot[i]) : 0;
            if (mine) {                         /* (an ObjPtr of ours copied there: our object, no reference - VB6) */
                if (ounk[i]) { vb_com_unref(ounk[i]); ounk[i] = 0; }
                *ov = mine;
                argv[i].kind = VBD_OREF; argv[i].p = ov; argv[i].s = 0;
                continue;
            }
            if (ounk[i]) {                      /* (it gave the interface of an object of COM) */
                void *was = ounk[i]; ounk[i] = 0;
                if ((void *)(intptr_t)slot[i] != was)
                    vb_oset(ov, slot[i] ? vb_com_from_unk((void *)(intptr_t)slot[i]) : 0);
                vb_com_unref(was);
                argv[i].kind = VBD_OREF; argv[i].p = ov; argv[i].s = 0;
                continue;
            }
#endif
            if (d->lib && d->lib[0] == '*') {   /* a method of a vtable (ppvObject): an interface pointer of COM */
                if (slot[i] != argv[i].i) vb_oset(ov, slot[i] ? vb_com_from_unk((void *)(intptr_t)slot[i]) : 0);
            }
#ifdef _WIN32
            /* (Phase 62c) the block of a lightweight object the program made (ObjectPtr(CreateEnumerator) = This of
               SimplyVBUnit's modIEnumerator, a vtable of its AddressOf procedures): that object, as on Linux - taken
               for an interface of COM its own QueryInterface wrote the IID back into read-only memory (a crash) */
            else if (slot[i] != argv[i].i && slot[i] && !objptr_obj(nv) && lw_slot(nv, 0) &&
                     vb_callback_fn(lw_slot(nv, 0)))
                *ov = lw_new(nv);
            /* an interface pointer of COM a DLL of Windows gave (PSGetPropertyDescription(key, riid, ppd): propsys
               of fafalone's ucShellBrowse), not an ObjPtr of the program: the object of COM (no AddRef, VB6) */
            else if (slot[i] != argv[i].i && slot[i] && (!vb_ptr_try(nv, 1) || com_ptr_like(slot[i])))
                vb_oset(ov, vb_com_from_unk((void *)(intptr_t)slot[i]));
            /* (also when that pointer is memory of the runtime's map - the heap of propsys's IPropertyDescription in
               fafalone's ucPrinterComboEx: the variable was the raw pointer, ObjPtr(ppd) a crash) */
#endif
#ifndef _WIN32
            /* an object's ObjPtr, or the block of a lightweight object the program made (ObjectPtr(CreateEnumerator)
               = This of SimplyVBUnit's modIEnumerator: PutMem4 of its type library - the block taken for an object
               was a crash) */
            else if (nv != (vb_i32)argv[i].i) obj_put_ptr(ov, nv);
#else
            else if (nv != (vb_i32)argv[i].i) {
                /* an object's ObjPtr: that object; (Phase 62c) other memory of the program (SimplyVBUnit's ArrayProxy:
                   ObjectPtr(.This) = VarPtr(.pVTable), whose Release is in the Type's VB6 layout only): Nothing, as on
                   Linux - that memory was taken for an object, and the Type's end released it (a crash) */
                vbobj po = nv ? objptr_obj(nv) : 0;
                amap *mm = nv && !po ? map_find(nv, 1) : 0;
                if (po || !nv) *ov = po;
                else if (mm && mm->kind != 5) *ov = 0;
                else *ov = (vbobj)vb_ptr_resolve(nv, 1);
            }
#endif
            argv[i].kind = VBD_OREF; argv[i].p = ov; argv[i].s = 0;
            continue;
        }
        if (argv[i].kind == VBD_PTR && argv[i].p == &slot[i] && argv[i].i == -1) {
            char *b = real ? (char *)(intptr_t)slot[i] : slot[i] ? (char *)vb_ptr_resolve(slot[i], 1) : 0;
            vb_sset(argv[i].s, bstr_str(b, bstr_len(b)));
            bstr_free(b);
            argv[i].kind = VBD_SREF;
        }
    }
    cur_vars = cv_was; cur_nvars = cn_was;
    for (int k = 0; k < nv; k++) { var_get(&mv[k]); argv[mv[k].i].kind = VBD_VAR; argv[mv[k].i].p = mv[k].v; }
#if defined(_WIN32) && !defined(_WIN64)
    for (int k = nrp - 1; k >= 0; k--) { memcpy(rp[k].at, &rp[k].was, 4); vb_ptr_layout_done(rp[k].h); }
#endif
    if (nm) marshal_out(argv, mbuf, nm);
    for (int k = 0; k < nsh; k++) {
        layout_back(&sh[k].m, sh[k].buf, sh[k].one);
        for (int j = 0; j < sh[k].strs.n; j++) mstr_free(&sh[k].strs.s[j], wide);
        free(sh[k].strs.s);
        free(sh[k].buf);
    }
    *ok = 1;
    (void)badcc;
    return r;
}

/* ---------------------------------------------------------------- x.Member of an object of the program behind an
 * interface of a type library (Implements Lib.IFace): the vtable call of the program goes to the procedure of the slot
 * (the vb_comvt of the class), its arguments as Variants - a record as a Variant holding it (DPNMSG_RECEIVE of the
 * DirectPlay samples' moCallback.Receive dpnotify, fRejectMsg) - and the ByRef ones back */
static int iid_eq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}
const vb_comvt *vb_comvt_find(vbobj o, const char *iid)
{
    o = vb_oid(o);
    const vb_comvt *const *cvs = o && iid ? o->cls->comvts : 0;
    for (int i = 0; cvs && cvs[i]; i++) if (iid_eq(cvs[i]->iid, iid)) return cvs[i];
    return 0;
}
static vbvar slot_in(char k, vb_dllarg *a)
{
    int byref = k >= 'A' && k <= 'Z';
    char t = (char)(k | 0x20);
    if (t == 'r') return a->kind == VBD_UDT && a->s ? vb_v_rec(a->p, (const vb_udt *)a->s) : vb_v_empty();
    if (t == 's') {
        if (a->kind == VBD_BSTR || a->kind == VBD_BSREF || a->kind == VBD_STR || a->kind == VBD_SREF) return vb_v_s(*a->s);
        return vb_v_s(vb_stmp(0));
    }
    if (t == 'o') return vb_v_obj(a->kind == VBD_OBJ ? (vbobj)a->p : a->kind == VBD_OREF && a->p ? *(vbobj *)a->p : 0);
    if (t == 'v') return a->kind == VBD_VAR && a->p ? *(vbvar *)a->p : vb_v_empty();
    if (byref && a->kind == VBD_PTR && a->p) {
        switch (t) {
        case 'i': return vb_v_i(*(vb_i16 *)a->p);
        case 'b': return vb_v_bool(*(vb_i16 *)a->p ? -1 : 0);
        case 'y': return vb_v_byte(*(vb_u8 *)a->p);
        case 'f': return vb_v_f(*(float *)a->p);
        case 'd': return vb_v_d(*(double *)a->p);
        case 't': return vb_v_date(*(double *)a->p);
        default: return vb_v_l(*(vb_i32 *)a->p);
        }
    }
    double x = a->kind == VBD_DBL || a->kind == VBD_SNG ? a->d : (double)a->i;
    switch (t) {
    case 'i': return vb_v_i((vb_i16)x);
    case 'b': return vb_v_bool(x != 0 ? -1 : 0);
    case 'y': return vb_v_byte((vb_u8)x);
    case 'f': return vb_v_f((float)x);
    case 'd': return vb_v_d(x);
    case 't': return vb_v_date(x);
    default: return vb_v_l((vb_i32)(vb_i64)x);
    }
}
static void slot_out(char k, vb_dllarg *a, vbvar v)
{
    if (!(k >= 'A' && k <= 'Z')) return;
    char t = (char)(k | 0x20);
    if (t == 'r') { if (a->kind == VBD_UDT && a->s && v.vt == VT_RECORD) vb_v2rec(v, (const vb_udt *)a->s, a->p); return; }
    if (t == 's') { if ((a->kind == VBD_BSREF || a->kind == VBD_SREF) && a->s) vb_sset(a->s, vb_v2s(v)); return; }
    if (t == 'v') { if (a->kind == VBD_VAR && a->p) vb_vset((vbvar *)a->p, v); return; }
    if (t == 'o') { if (a->kind == VBD_OREF && a->p) vb_oset((vbobj *)a->p, v.vt == VT_DISPATCH ? v.u.o : 0); return; }
    if (a->kind != VBD_PTR || !a->p) return;
    switch (t) {
    case 'i': *(vb_i16 *)a->p = vb_v2i(v); break;
    case 'b': *(vb_i16 *)a->p = vb_v_truth(v) ? -1 : 0; break;
    case 'y': *(vb_u8 *)a->p = vb_v2byte(v); break;
    case 'f': *(float *)a->p = vb_v2f(v); break;
    case 'd': case 't': *(double *)a->p = vb_v2d(v); break;
    default: *(vb_i32 *)a->p = vb_v2l(v); break;
    }
}
vb_i64 vb_comvt_dllcall(vbobj o, const vb_comvt *cv, vb_i32 vtidx, vb_i32 argc, vb_dllarg *argv)
{
    if (!o || !cv || vtidx < 0) return (vb_i32)0x80004001;
    vb_i32 base = cv->dual ? 7 : 3, idx = 0;
    if (vtidx < base || !cv->vtbl[vtidx]) return (vb_i32)0x80004001;
    for (vb_i32 k = base; k < vtidx; k++) if (cv->vtbl[k]) idx++;   /* (the slots in the order of the vtable) */
    if (idx >= cv->nslots) return (vb_i32)0x80004001;
    const vb_comslot *sl = &cv->slots[idx];
    vb_i32 n = (vb_i32)strlen(sl->kinds);
    if (n > argc) n = argc;
    vbvar av[16];
    if (n > 16) n = 16;
    vb_i32 m = vb_mark();
    for (vb_i32 i = 0; i < n; i++) { av[i] = vb_v_empty(); vb_vset(&av[i], slot_in(sl->kinds[i], &argv[i])); }   /* (copies) */
    vb_oaddref(o);
    vbvar r = sl->fn(o, n, av);
    if (!vb_errpend) {
        for (vb_i32 i = 0; i < n; i++) slot_out(sl->kinds[i], &argv[i], av[i]);
        if (sl->ret && argc > n && argv[n].kind == VBD_PTR) slot_out((char)(sl->ret & ~0x20), &argv[n], r);
    }
    vb_vfree(&r);
    for (vb_i32 i = 0; i < n; i++) vb_vfree(&av[i]);
    vb_orelease(o);
    vb_release(m);
    return 0;                                   /* (an error of the procedure is pending: the caller's) */
}

vb_i64 vb_dllcall(vb_declare *d, vb_i32 argc, vb_dllarg *argv) { int ok; return call(d, argc, argv, &ok, 0, 0); }
/* As Double / Date, As Single: the result in ST0 (x86) or XMM0 (x86-64); a procedure of the runtime gives a number */
static double call_d(vb_declare *d, vb_i32 argc, vb_dllarg *argv, int rk)
{
    int ok; double x;
    vb_api_dres_set = 0;
    /* (the first call: the procedure found first, so that a shared object's float comes from XMM0 then too -
       VbYoga's first LayoutWidth was 0) */
    if (d->state == 0 && !vb_errpend) resolve(d);
    vb_i64 r = call(d, argc, argv, &ok, d->state == 2 ? rk : 0, &x);
    if (ok && d->state == 3 && vb_api_dres_set) { vb_api_dres_set = 0; return vb_api_dres; }
    return ok && d->state == 2 ? x : (double)r;
}
double vb_dllcall_d(vb_declare *d, vb_i32 argc, vb_dllarg *argv) { return call_d(d, argc, argv, 1); }
double vb_dllcall_f(vb_declare *d, vb_i32 argc, vb_dllarg *argv) { return call_d(d, argc, argv, 2); }
/* As String: the procedure returns a BSTR of ANSI bytes; VB6 makes them a String and frees the BSTR.
 * (A shared object of Linux returns a C string, which stays its own.) */
/* Set x = o with x As Lib.IFace: VB6 asks the object for the interface, error 13 when it has not (VB6 oracle
   DEV-15/c_vtbl: a DOMDocument As ITypeInfo, a Collection As IPersistStream); the controls of the forms (their
   Extender) are left as they are */
static int strcasecmp_iid(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) return 1;
    return *a != *b;
}
#ifdef _WIN32
#define IUNK_CC __stdcall
#else
#define IUNK_CC
#endif
static vb_i32 IUNK_CC iunk_addref(intptr_t self) { vbobj o = (vbobj)self; vb_oaddref(o); return o->refs; }
static vb_i32 IUNK_CC iunk_release(intptr_t self) { vbobj o = (vbobj)self; vb_i32 n = o->refs - 1; vb_orelease(o); return n < 0 ? 0 : n; }
static vb_i32 IUNK_CC iunk_qi(intptr_t self, intptr_t riid, intptr_t ppv) { (void)self; (void)riid; (void)ppv; return (vb_i32)0x80004002; }
/* a slot of IUnknown called through a type library's IUnknown (iUnk.AddRef with iUnk As IShellFolderEx_TLB.IUnknown,
   a vtable call - vb_com_vtthis) on an object of the program: its own count; 0 for another interface or slot */
int vb_ownobj(vbobj o) { return o && o->cls && !vb_is_com(o); }   /* (not an object of COM / Wine) */
void *vb_iunk_slot(const char *iid, int slot)
{
    if (!iid || strcasecmp_iid(iid, "{00000000-0000-0000-C000-000000000046}")) return 0;
    return slot == 0 ? (void *)iunk_qi : slot == 1 ? (void *)iunk_addref : slot == 2 ? (void *)iunk_release : 0;
}
/* (Phase 59b) a Collection of the program through a type library's _Collection ({A4C46780-499F-101B-BB78-00AA00383CBB},
   wqweto's IVBCollection of VBWebView2Impl.tlb: `cCol.Item(sKey) >= 0` of cWebView2's pvSearchCollection - Item 7, Add 8,
   Count 9, Remove 10, _NewEnum 11 after IUnknown and IDispatch, each giving its HRESULT as a Long, no error raised): the
   Collection's own methods; the VARIANT * arguments are the program's Variants behind their buffers (cur_vars).
   Error 430 before (vb_com_vtthis: no vtable of that interface) */
static vbvar *coll_var(vb_dllarg *a)
{
    if (a->kind != VBD_PTR || !a->p) return 0;
    for (int k = 0; k < cur_nvars; k++) if (cur_vars[k].buf == a->p) return cur_vars[k].v;
    return 0;
}
static vbobj coll_this(vb_i32 argc, vb_dllarg *argv)
{
    vbobj o = argc > 0 && argv[0].kind == VBD_INT ? (vbobj)(intptr_t)argv[0].i : 0;
    return o && vb_typeof(o, &vb_cls_collection) ? o : 0;
}
static vb_i64 coll_hr(void)
{
    if (!vb_errpend) return 0;
    vb_i32 e = vb_err_number_pending();
    vb_err_clear_pending();
    return (vb_i32)(0x800A0000u | (vb_u32)(e & 0xFFFF));
}
static int coll_missing(const vbvar *v) { return !v || vb_ismissing(*v) || (v->vt == VT_ERROR && (vb_u32)v->u.l == 0x80020004u); }
static vb_i64 coll_item(vb_i32 argc, vb_dllarg *argv)
{
    vbobj o = coll_this(argc, argv);
    vbvar *ix = argc > 1 ? coll_var(&argv[1]) : 0;
    if (!o) return (vb_i32)0x80004003;
    if (!ix) return (vb_i32)0x80070057;
    vbvar a = *ix;
    vbvar r = vb_late_o(o, "item", VBM_METHOD | VBM_GET, 1, &a);
    vb_i64 hr = coll_hr();
    vbvar *out = argc > 2 ? coll_var(&argv[2]) : 0;
    if (!hr && out && !coll_missing(out)) vb_vset(out, r);
    return hr;
}
static vb_i64 coll_add(vb_i32 argc, vb_dllarg *argv)
{
    vbobj o = coll_this(argc, argv);
    if (!o) return (vb_i32)0x80004003;
    vbvar a[4]; int n = 0;
    for (int k = 1; k < argc && k <= 4; k++) {
        vbvar *v = coll_var(&argv[k]);
        if (!v) break;
        a[n++] = *v;
    }
    while (n > 1 && coll_missing(&a[n - 1])) n--;
    if (!n) return (vb_i32)0x80070057;
    vb_late_o(o, "add", VBM_METHOD, n, a);
    return coll_hr();
}
static vb_i64 coll_count(vb_i32 argc, vb_dllarg *argv)
{
    vbobj o = coll_this(argc, argv);
    if (!o) return (vb_i32)0x80004003;
    vbvar r = vb_late_o(o, "count", VBM_GET, 0, 0);
    vb_i64 hr = coll_hr();
    vb_i32 n = hr ? 0 : vb_v2l(r);
    if (argc > 1 && argv[1].kind == VBD_PTR && argv[1].p) memcpy(argv[1].p, &n, 4);
    return hr;
}
static vb_i64 coll_remove(vb_i32 argc, vb_dllarg *argv)
{
    vbobj o = coll_this(argc, argv);
    vbvar *ix = argc > 1 ? coll_var(&argv[1]) : 0;
    if (!o) return (vb_i32)0x80004003;
    if (!ix) return (vb_i32)0x80070057;
    vbvar a = *ix;
    vb_late_o(o, "remove", VBM_METHOD, 1, &a);
    return coll_hr();
}
static vb_i64 coll_notimpl(vb_i32 argc, vb_dllarg *argv) { (void)argc; (void)argv; return (vb_i32)0x80004001; }
/* a Collection is a _Collection (Set ic = c, TypeOf c Is IVBCollection: VB6's QueryInterface) */
int vb_coll_iid(vbobj o, const char *iid)
{
    return o && iid && !strcasecmp_iid(iid, "{A4C46780-499F-101B-BB78-00AA00383CBB}") && vb_typeof(o, &vb_cls_collection);
}
void *vb_coll_slot(vbobj o, const char *iid, int slot)
{
    if (!o || !iid || strcasecmp_iid(iid, "{A4C46780-499F-101B-BB78-00AA00383CBB}") || !vb_typeof(o, &vb_cls_collection))
        return 0;
    switch (slot) {
    case 7: return (void *)coll_item;
    case 8: return (void *)coll_add;
    case 9: return (void *)coll_count;
    case 10: return (void *)coll_remove;
    default: return (void *)coll_notimpl;   /* (IDispatch's slots, _NewEnum: E_NOTIMPL) */
    }
}
/* IUnknown.AddRef / Release / QueryInterface of an object of the program through a type library's IUnknown (ISHF_Ex's
   IShellFolderEx_TLB.IUnknown): its own count of references, as VB6's objects (*done 0: another call) */
vbvar vb_iunk_call(vbobj o, const char *iid, const char *name, int *done)
{
    *done = 0;
    if (!o || !iid || strcasecmp_iid(iid, "{00000000-0000-0000-C000-000000000046}")) return vb_v_empty();
    if (!strcmp(name, "addref")) { *done = 1; vb_oaddref(o); return vb_v_l(o->refs); }
    if (!strcmp(name, "release")) { *done = 1; vb_i32 n = o->refs - 1; vb_orelease(o); return vb_v_l(n < 0 ? 0 : n); }
    return vb_v_empty();
}
/* an OLE interface that every UserControl (and form) of VB6 has, asked of an object of the forms runtime */
int vb_ole_ctl_iid(vbobj p, const char *iid)
{
    static const char *const ole[] = { "00000117", "00000112", "00000113", "B196B288", "7FD52380", "0000010D",
        "00000127", "B196B284", "B196B283", "37D84F60", "CF51ED10", "B196B28B", "0000010E", "0000010A", 0 };
    if (!p || !p->cls || !p->cls->fallback || !iid || iid[0] != '{' || strlen(iid) < 9) return 0;
    for (int k = 0; ole[k]; k++) {
        int same = 1;
        for (int j = 0; j < 8 && same; j++) same = toupper((unsigned char)iid[1 + j]) == ole[k][j];
        if (same) return 1;
    }
    return 0;
}
vbobj vb_com_as(vbobj o, const char *iid)
{
    vbobj p = vb_oid(o);
    if (!p || vb_errpend || p->ext) return o;
    if (p->cls == &CLS_LWOBJ) return o;         /* (an interface the program built itself - a vtable of AddressOf
                                                   procedures in memory: Krool's IRichEditOleCallback - is its own) */
    if (!vb_typeof_iid(p, iid)) {
        /* the OLE interfaces of a UserControl (and a form) of VB6, which every ActiveX control has: Set IPAO = Me
           of vbAccelerator's controls (the IOleInPlaceActiveObject hook of Mike Gainer / Matt Curland) - the object
           is kept, its calls through the vtable are the program's own (dll.c ifcall_run: E_NOINTERFACE) */
        if (vb_ole_ctl_iid(p, iid)) return o;
#ifndef _WIN32
        { extern void *vb_imalloc_slot(vbobj o, int slot); if (vb_imalloc_slot(p, 0)) return o; }   /* (SHGetMalloc's IMalloc) */
#endif
        { extern int vb_vbs_ours(vbobj o); if (vb_vbs_ours(p)) return o; }   /* the runtime's ScriptControl and its
                                                   objects for x As MSScriptControl.ScriptControl (vbscript.c) */
        if (iid && !strcasecmp_iid(iid, "{00000000-0000-0000-C000-000000000046}")) return o;   /* IUnknown: every object
                                                   (Set iUnk = pc: iUnk.AddRef of vbAccelerator's ListView items) */
        vb_raise(13); return 0;
    }
    return o;
}

vbs vb_dllcall_s(vb_declare *d, vb_i32 argc, vb_dllarg *argv)
{
    int ok;
    vb_api_sres_set = 0;
    vb_i64 r = call(d, argc, argv, &ok, 0, 0);
    vbs z = { 0, 0, 0 };
    if (ok && d->state == 3 && vb_api_sres_set) { vb_api_sres_set = 0; return vb_api_sres; }
    if (!ok || !r) return z;
    vb_lastdllerr = 0;                          /* (VB6: making the String of the result leaves 0) */
    char *p;
    if (d->state == 2) {
#ifdef _WIN32
        p = sizeof(void *) == 4 ? (char *)(uintptr_t)(vb_u32)r : (char *)(intptr_t)r;
        vbs s = bstr_str(p, bstr_len(p));
        bstr_free(p);
        return s;
#else
        p = (char *)(intptr_t)r;
        return bstr_str(p, (vb_i32)strlen(p));
#endif
    }
    p = (char *)vb_ptr_resolve(r, 1);
    if (!p) return z;
    if (bstr_ours(p)) { vbs s = bstr_str(p, bstr_len(p)); bstr_free(p); return s; }
    return bstr_str(p, (vb_i32)strlen(p));
}

#if defined(_WIN32) && defined(_WIN64)
/* ---------------------------------------------------------------- wqweto's mdTlsThunks on 64-bit Windows (Phase 50)
 * Its x86 thunk cannot run in a 64-bit process: the procedures the program calls through its trampolines (cgen
 * tramp_prologue, component.c vb_tramp_call) are done by tlsthunk.inc with tlsown.inc (no OpenSSL on Windows). The
 * thunk is in memory of Windows' own VirtualAlloc (a real address below 2 GB, as the program's Long holds it); the
 * numbers the program passes are VarPtr numbers of the map, or real addresses of such memory. */
static void *tls_ptr64(vb_i64 v, vb_i32 sz)
{
    void *p = vb_ptr_try(v, sz);
    if (!p && real_mem((vb_i64)(vb_u32)v, sz)) p = (void *)(uintptr_t)(vb_u32)v;
    return p;
}
#define TLS_OWN_ONLY 1
#define TLS_PTR(v, sz) tls_ptr64((v), (sz))
#include "tlsthunk.inc"
vb_i64 vb_tramp_win64(vb_i32 pfn, int n, const vb_i64 *a, const char *kinds)
{
    lb_mbi m;
    const char *p = (const char *)(uintptr_t)(vb_u32)pfn;
    if (!VirtualQuery(p, &m, sizeof m) || m.state != 0x1000 || !m.abase || (uintptr_t)m.abase > 0x7FFFFFFFu) return 0;
    const char *base = (const char *)m.abase, *q = base;
    size_t size = 0;                            /* (the committed regions of that allocation) */
    while (size < (1u << 26) && VirtualQuery(q, &m, sizeof m) && m.abase == (void *)base && m.state == 0x1000) {
        size += m.size; q += m.size;
    }
    if (size < 8) return 0;
    if (getenv("VBRT_TRACE")) { static int once; if (!once++) { fprintf(stderr, "tls: the thunk at %p (%lu bytes): tlsown.inc\n", (void *)base, (unsigned long)size); fflush(stderr); } }
    return tls_dispatch((const unsigned char *)base, (vb_i32)(uintptr_t)base, (vb_i32)size, pfn, n, a, kinds);
}
#endif
