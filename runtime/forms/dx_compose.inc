/* dx_compose.inc - the composer of DirectMusic (dmcompos.dll) written again for LinBASIC Studio (Phase 20.10): the
 * templates from a shape (their signposts and commands), with the rand of msvcrt the composer seeds with the time
 * when it is made, so a composition comes out as the one of Windows for the same seed. Checked against dmcompos's
 * own code run in an emulator on our machine (tmp/, not here) and against the Win7 VM (tests/dx/compose).
 * Standalone C++: no Qt, so the test builds it alone.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef LB_DX_COMPOSE_INC
#define LB_DX_COMPOSE_INC
#include <algorithm>
#include <cstdint>
#include <vector>

/* the rand of msvcrt (its state is the thread's: a composer seeds it with time(NULL) when it is made) */
struct DmcRand {
    uint32_t s = 1;
    int operator()() { s = s * 214013u + 2531011u; return (int)((s >> 16) & 0x7fff); }
};

/* a measure of a template: its command (1 fill, 2 intro, 3 break, 4 end), groove level, signpost groups */
struct DmcItem { int16_t meas = 0; uint8_t cmd = 0, groove = 0, b4 = 0, b5 = 0; uint32_t sp = 0; int next = -1; };

/* a template: a list of measures in order (linked as dmcompos keeps it: insertions, merges and its sort matter) */
struct DmcTemplate {
    int16_t measures = 0;
    std::vector<DmcItem> pool;
    int head = -1;
    int alloc(const DmcItem &it) { pool.push_back(it); pool.back().next = -1; return (int)pool.size() - 1; }
    DmcItem &at(int i) { return pool[(size_t)i]; }
    int tail() const { int p = head; if (p < 0) return -1; while (pool[(size_t)p].next >= 0) p = pool[(size_t)p].next; return p; }
    void append(int n) { int t = tail(); if (t < 0) head = n; else at(t).next = n; }
    void prepend(int n) { at(n).next = head; head = n; }
    void insert_before(int p, int n)
    {
        int prev = -1;
        for (int q = head; q >= 0 && q != p; q = at(q).next) prev = q;
        at(n).next = p;
        if (prev < 0) head = n; else at(prev).next = n;
    }
    /* a new measure in order (dmcompos 04faa698): the same measure merges - a signpost (cmd false) takes the place
       of the command, a command clears the signpost */
    void add(const DmcItem &it, bool cmd)
    {
        for (int p = head; p >= 0; p = at(p).next) {
            DmcItem &q = at(p);
            if (q.meas == it.meas) {
                if (!cmd) { q.sp = it.sp; q.cmd = q.groove = q.b4 = q.b5 = 0; }
                else { q.sp = 0; q.cmd = it.cmd; q.groove = it.groove; q.b4 = it.b4; q.b5 = it.b5; }
                return;
            }
            if (it.meas <= q.meas) { insert_before(p, alloc(it)); return; }
        }
        append(alloc(it));
    }
    void add_signpost(int meas, uint32_t sp) { DmcItem it; it.meas = (int16_t)meas; it.sp = sp; add(it, false); }
    void add_command(int meas, unsigned type)    /* (04faa721: 1 fill, 2 intro, 0x20 break, 0x40 end, grooves) */
    {
        DmcItem it; it.meas = (int16_t)meas;
        if (type < 0x81 && type != 0x80) {
            if (type == 1) it.cmd = 1; else if (type == 2) it.cmd = 2; else if (type == 0x20) it.cmd = 3;
            else if (type == 0x40) it.cmd = 4; else it.groove = 0x3e;
        } else if (type == 0x80) it.groove = 0xc;
        else if (type == 0x100) it.groove = 0x25;
        else if (type == 0x400) it.groove = 0x57;
        else it.groove = 0x3e;
        add(it, true);
    }
    /* dmcompos's merge sort of the list by measure (04fa4493: split by turns, the second half first on a tie) */
    int sort_list(int h)
    {
        if (h < 0 || at(h).next < 0) return h;
        int a = -1, b = -1, p = h;
        for (;;) {                               /* (04fa2839: odd nodes to a, even to b, each reversed) */
            int nx = at(p).next;
            at(p).next = a; a = p;
            if (nx < 0) break;
            p = at(nx).next;
            at(nx).next = b; b = nx;
            if (p < 0) break;
        }
        int sb = sort_list(b), sa = sort_list(a);
        int out = -1, last = -1;                 /* (04fa2877: from a while a < b, else from b) */
        while (sa >= 0 && sb >= 0) {
            int t;
            if (at(sa).meas < at(sb).meas) { t = sa; sa = at(sa).next; }
            else { t = sb; sb = at(sb).next; }
            at(t).next = -1;
            if (last < 0) out = t; else at(last).next = t;
            last = t;
        }
        int rest = sa >= 0 ? sa : sb;
        if (last < 0) out = rest; else at(last).next = rest;
        return out;
    }
    void sort() { head = sort_list(head); }
};

/* a number 0..n-1, the lower more likely (04fa9af3) */
static int dmc_pick(DmcRand &R, int n)
{
    if ((unsigned)(n - 1) >= 15u) return 0;
    int s = 0, i;
    for (i = 0; i < n; i++) s += 1 << i;
    for (unsigned u = (unsigned)(R() % s + 1); u; u >>= 1) i--;
    return i;
}

/* the signposts of a template (04faa83c) */
static void dmc_signposts(DmcRand &R, DmcTemplate &T)
{
    T.head = -1;
    int L = -2;
    int16_t m = T.measures;
    if (m != 0) { do { L++; m >>= 1; } while (m); }
    if (L <= 0) L = 1;
    if (L > 7) L = 7;
    uint32_t chosen[7] = {}, avail[7] = { 0x100, 0x1, 0x4, 0x10, 0x2, 0x8, 0x20 };
    int step[7];
    for (int k = 0; k < 7; k++) step[k] = R() % 3 ? 4 : 2;
    if (R() & 1) step[0] = 4;
    for (int c = 0; c < L; c++) {
        int k = dmc_pick(R, c == 0 ? 3 : 7 - c);
        for (int j = 0; j < 7; j++) {
            if (!avail[j]) continue;
            if (k == 0) {
                chosen[c] = avail[j];
                if (R() & 1) chosen[c] |= 0x8000;
                avail[j] = 0;
                break;
            }
            k--;
        }
    }
    uint32_t last = chosen[0];
    T.add_signpost(0, chosen[0]);
    int pos = 0, idx = 0;
    if (T.measures > 0) {
        do {
            pos += step[idx];
            if (T.measures - 1 <= pos) {
                if (R() % 3) chosen[0] = 0x100;
                T.add_signpost(T.measures - 1, chosen[0]);
                return;
            }
            idx = dmc_pick(R, L);
            uint32_t sp = chosen[idx];
            if (sp == last) { idx = dmc_pick(R, L); sp = chosen[idx]; }
            T.add_signpost(pos, sp);
            last = sp;
        } while (pos < T.measures);
    }
}

static const uint8_t dmc_levels[4] = { 12, 37, 62, 87 };

/* the groove levels between two measures: a line from one level to another, or a random walk (04fa9c4d) */
static void dmc_grooves(DmcRand &R, DmcTemplate &T, int from, int to, int start, int end, bool random)
{
    int prev = -1, lastm = 0;
    uint8_t cur = 0;
    for (int p = T.head; p >= 0; p = T.at(p).next) {
        DmcItem &it = T.at(p);
        if (it.cmd == 0 && it.groove > 0) { cur = it.groove; lastm = it.meas; }
        if (it.meas < from) continue;
        if (it.meas >= to) return;
        int x = (it.next >= 0 ? ((T.at(it.next).meas + it.meas) >> 1) : it.meas) - from;
        int v;
        if (!random) {
            v = (x * (end - start) + ((to - from) >> 1)) / (to - from) + start;
            if (v > 3) continue;
        } else {
            v = R() % 3 - 1 + prev;
            if (v > 3) v = 2;
            if (v < 0) v = 1;
            else if (v > 3) continue;
        }
        uint8_t c;
        if (v >= 0 && v <= 3 && dmc_levels[v] == cur) {
            if (!(lastm + 6 < it.meas)) continue;
            v = v - 1 + R() % 3;
            if (v < 0) v += 2;
            if (v > 3) v -= 2;
            if (end - start == 0 && v < prev && v <= start && (R() & 1)) v++;
            c = dmc_levels[v];
            if (c == cur) continue;
        } else {
            if (prev >= 0) {
                if (v < prev) v = prev - 1;
                else if (prev < v) v = prev + 1;
            }
            c = dmc_levels[v];
        }
        it.groove = c; it.b4 = 0;
        cur = c; lastm = it.meas; prev = v;
    }
}

/* the grooves of a shape and its fills and breaks (04faa9d7); fill, brk: their lengths in measures */
static void dmc_shape(DmcRand &R, DmcTemplate &T, int shape, int fill, int brk)
{
    bool more = false;
    int m = T.measures;
    switch (shape) {
    case 0: dmc_grooves(R, T, 0, m - 1, 3, 0, false); break;
    case 3: more = true; dmc_grooves(R, T, 0, m - 1, 3, 3, false); break;
    case 4: more = true; dmc_grooves(R, T, 0, m - 1, 0, 1, false); break;
    case 5: dmc_grooves(R, T, 0, m >> 1, 0, 3, false); dmc_grooves(R, T, m >> 1, m - 1, 3, 0, false); break;
    case 6: dmc_grooves(R, T, 0, m - 1, 0, 0, true); break;
    case 7: dmc_grooves(R, T, 0, m - 1, 0, 3, false); break;
    default: more = true; dmc_grooves(R, T, 0, m - 1, 2, 2, false); break;
    }
    /* a fill (or a break) before a change of groove */
    int lastm = 0;
    uint8_t prevg = 0;
    for (int p = T.head; p >= 0; p = T.at(p).next) {
        if (T.at(p).cmd != 0) continue;
        uint8_t g = T.at(p).groove;
        int mm = T.at(p).meas;
        if (g != 0 && g != prevg && (R() & 1)) {
            if (mm < fill || mm - fill <= lastm || (g < 0x33 && prevg < 0x4c)) {
                if (brk <= mm && lastm < mm - brk && R() % 3) T.add_command(T.at(p).meas - brk, 0x20);
            } else T.add_command(mm - fill, 1);
        }
        prevg = g;
        if (T.at(p).groove != 0) lastm = T.at(p).meas;
    }
    if (!more) return;
    /* more fills and breaks in the long stretches */
    int last = 0;
    lastm = 0;
    for (int p = T.head; p >= 0; p = T.at(p).next) {
        int nx = T.at(p).next, mm = T.at(p).meas, keep = mm;
        if (T.at(p).cmd == 0) {
            uint8_t g = T.at(p).groove;
            keep = last;
            if (last + fill + 4 + brk < mm && R() % 3 == 0) {
                keep = mm;
                bool done = false;
                if (g > 0x32 && fill <= mm && lastm < mm - fill && (R() & 1)) { T.add_command(mm - fill, 1); done = true; }
                if (!done && nx >= 0) {
                    int at = mm, lim = brk + mm;
                    while (lim <= T.at(nx).meas) {
                        T.add_command(at, 0x20);
                        lim += brk;
                        if (R() & 1) break;
                        at += brk;
                    }
                }
            }
            if (g != 0) lastm = T.at(p).meas;
        }
        last = keep;
    }
}

/* the end (04faa5f9) and the introduction (04faa40c) */
static void dmc_end(DmcTemplate &T, int len)
{
    int f = -1;
    for (int p = T.head; p >= 0; p = T.at(p).next) if (T.measures - len == T.at(p).meas) { f = p; break; }
    int n = f >= 0 ? f : T.alloc(DmcItem());
    DmcItem &it = T.at(n);
    it.meas = (int16_t)(T.measures - len);
    if (f < 0 || T.at(f).meas > 1) it.sp = 0;
    it.cmd = 4; it.groove = it.b4 = it.b5 = 0;
    if (f < 0) T.append(n);
}
static void dmc_intro(DmcTemplate &T, bool keep, int len)
{
    DmcItem in; in.cmd = 2;
    bool found = false;
    for (int p = T.head; p >= 0; p = T.at(p).next) {
        DmcItem &it = T.at(p);
        if (it.meas < 1 && it.sp != 0) {
            if (!keep && (it.groove != 0 || it.cmd != 0)) { in.sp = it.sp; it.meas = (int16_t)(it.meas + len); it.sp = 0; }
            else { it.cmd = 2; it.groove = it.b4 = it.b5 = 0; found = true; }
        } else it.meas = (int16_t)(it.meas + len);
    }
    if (!keep) T.measures = (int16_t)(T.measures + len);
    if (!found) T.prepend(T.alloc(in));
}

/* a template's measure copied into another with its grooves a step up or down (04faa4e7, 04fa2146) */
static void dmc_merge(DmcTemplate &T, int pos, const DmcTemplate &S, int off)
{
    for (int p = S.head; p >= 0; p = S.pool[(size_t)p].next) {
        const DmcItem &s = S.pool[(size_t)p];
        DmcItem n;
        n.meas = (int16_t)(s.meas + pos);
        uint8_t c = s.cmd, g = s.groove;
        if (off > 0) {
            g = g == 12 ? 37 : g == 37 ? 62 : (g == 62 || g == 87) ? 87 : g;
            if (c == 1 || c == 3) c = 1;
        } else if (off < 0) {
            g = (g == 12 || g == 37) ? 12 : g == 62 ? 37 : g == 87 ? 62 : g;
            if (c == 1 || c == 3) c = 3;
        }
        n.cmd = c; n.groove = g; n.sp = s.sp;
        T.prepend(T.alloc(n));
    }
}
/* a fill or a break before a section of a song (04fa4d0c) */
static void dmc_section_cmd(DmcTemplate &T, int pos, int len, uint8_t cmd)
{
    int target = pos - len, cand = -1;
    for (int p = T.head; p >= 0; p = T.at(p).next) {
        const DmcItem &it = T.at(p);
        if (it.meas == target) { cand = p; continue; }
        if ((it.cmd != 0 || it.groove != 0) && target < it.meas && it.meas < len + target) return;
    }
    if (cand >= 0) { T.at(cand).cmd = cmd; return; }
    DmcItem n; n.meas = (int16_t)target; n.cmd = cmd;
    T.prepend(T.alloc(n));
}

/* ComposeTemplateFromShape (04fa6e60): false when the lengths do not fit */
static bool dmc_template(DmcRand &R, DmcTemplate &T, int measures, int shape, bool intro, bool end, int introLen,
                         int fillLen, int brkLen, int endLen)
{
    if (measures & 0x8000) measures = 1;
    if (measures == 0 || (end && endLen == 0) || (intro && introLen == 0)) return false;
    if (end && ((intro && measures < introLen + endLen) || measures < endLen)) return false;
    if (intro && measures < introLen) return false;
    if (end && endLen < 1) endLen = 1;
    if (shape < 0 || shape > 8) shape = 6;
    int full = 0, n = measures;
    bool keep = false;
    if (intro) { n = measures - introLen; if (n < introLen) { keep = true; n = introLen; } }
    if (end) { full = n; n = n + 1 - endLen; if (n < 1) n = 1; }
    T = DmcTemplate();
    if (shape == 8 && n >= 25) {
        static const int16_t lens[10] = { 8, 8, 8, 8, 6, 12, 8, 8, 10, 6 };
        static const int shapes[7] = { 1, 3, 4, 6, 6, 6, 6 };
        static const int offs[7] = { -1, 0, 0, 1, -1, 2, -2 };
        static const uint8_t cmds[7] = { 3, 1, 3, 1, 1, 3, 1 };   /* (the fill or break before a section) */
        DmcTemplate sub[8];
        int len[8] = {}, off[8] = {}, minlen = 12, count = 2;
        uint8_t cad[8] = {};
        unsigned u = (unsigned)n >> 5;
        while (u && count < 8) { count++; u >>= 1; }
        for (int k = 1; k < count; k++) {
            int16_t L = lens[R() % 10];
            sub[k].measures = L; len[k] = L;
            if (L == 0) continue;
            if (L < minlen) minlen = L;
            dmc_signposts(R, sub[k]);
            dmc_shape(R, sub[k], shapes[k - 1], fillLen, brkLen);
            off[k] = offs[k - 1];
            cad[k] = (R() & 3) ? cmds[k - 1] : 0;
        }
        int pos = 0, cur = 1, prev = 0;
        off[0] = 0;
        T.measures = (int16_t)n;
        while (pos < n) {
            if (n - pos <= minlen) {
                cur = 0;
                sub[0] = DmcTemplate();
                sub[0].measures = (int16_t)(n - pos); len[0] = n - pos;
                dmc_signposts(R, sub[0]);
                dmc_shape(R, sub[0], 0, fillLen, brkLen);
                off[0] = 0;
                cad[0] = (R() & 3) ? 1 : 0;
            }
            int o = off[cur];
            dmc_merge(T, pos, sub[cur], o);
            if (cad[cur] == 1 && fillLen <= pos) dmc_section_cmd(T, pos, fillLen, 1);
            else if (cad[cur] == 3 && brkLen <= pos) dmc_section_cmd(T, pos, brkLen, 3);
            if (o < 0) o++;
            else if (R() % 3) { if (R() & 1) o++; else o--; }
            off[cur] = o;
            pos += len[cur];
            int nx = dmc_pick(R, count - 1) + 1;
            if (nx == cur) {
                if (nx == prev) nx = dmc_pick(R, count - 1) + 1;
                if (nx == cur) nx = dmc_pick(R, count - 1) + 1;
            }
            int rest = n - pos;
            if (minlen < rest) while (rest < len[nx]) nx = dmc_pick(R, count - 1) + 1;
            prev = cur; cur = nx;
        }
        T.sort();
    } else {
        if (shape == 2) n++;
        T.measures = (int16_t)n;
        dmc_signposts(R, T);
        dmc_shape(R, T, shape, fillLen, brkLen);
        if (shape == 2) { n--; T.measures = (int16_t)n; }
    }
    if (end) {
        if (n != full) T.measures = (int16_t)full;
        if (full < endLen) endLen = full;
        dmc_end(T, endLen);
    }
    if (intro) dmc_intro(T, keep, introLen);
    return true;
}

/* ---------------------------------------------------------------- the chords (ComposeSegmentFromTemplate) */
/* a chord map as dmcompos keeps it (FUN_04fa9189): the subchords, the palette, the chord entries of its graph (in
   the reverse order of the file, as their next chords), the signposts (in order) */
struct DmcSub { uint32_t chord = 0, scale = 0, invert = 0, levels = 0; uint8_t croot = 0, sroot = 0; uint16_t flags = 0; };
struct DmcChord { std::vector<uint16_t> name; std::vector<int> subs; };   /* (subs: indices of DmcMap::subs) */
struct DmcNext { int target = -1; uint32_t flags = 0; uint16_t id = 0, weight = 0, minb = 0, maxb = 0; };
struct DmcEntry { uint32_t flags = 0; uint16_t id = 0; DmcChord chord; std::vector<DmcNext> next; };
struct DmcSignpost { uint32_t groups = 0, flags = 0, used = 0; DmcChord chord, cad1, cad2; };
struct DmcMap {
    uint32_t scale = 0xAB5AB5, flags = 0;
    std::vector<DmcSub> subs;
    std::vector<DmcChord> palette;
    std::vector<DmcEntry> entries;
    std::vector<DmcSignpost> signposts;
};
/* two chords alike: their subchords one by one, the pattern and the root (mod 12) (04fa2acc, 04fa1f42) */
static bool dmc_same(const DmcMap &M, const DmcChord &a, const DmcChord &b)
{
    if (a.subs.size() != b.subs.size()) return false;
    for (size_t i = 0; i < a.subs.size(); i++) {
        const DmcSub &x = M.subs[(size_t)a.subs[i]], &y = M.subs[(size_t)b.subs[i]];
        int rx = (int8_t)x.croot, ry = (int8_t)y.croot;
        if (rx > 11) rx = rx - ((uint8_t)(rx - 12) / 12) * 12 - 12;
        if (ry > 11) ry = ry - ((uint8_t)(ry - 12) / 12) * 12 - 12;
        if (x.chord != y.chord || (int8_t)rx != (int8_t)ry) return false;
    }
    return true;
}
/* a chord of the result: where it falls (measure, beat) */
struct DmcPlaced { DmcChord chord; int16_t meas = 0, beat = 0, minb = 0, maxb = 0; int link = -1; };
/* the search between two signposts (dmcompos's 0x38 bytes at +0x18 of a signpost node) */
struct DmcSearch {
    DmcChord from, to;
    int reuse = -1, reuseEntry = -1;             /* (+0x18 a node of an earlier path, +0x1c its first entry) */
    const std::vector<DmcPlaced> *reusePath = nullptr;
    int16_t total = 0, minsum = 0, maxsum = 0, depth = 0, minch = 0, maxch = 0, act = 0;
    int16_t c2e = 0, c30 = 0, c32 = 0, c34 = 0;
};
/* a measure of the template with a signpost (0x54 bytes) */
struct DmcSN {
    int16_t meas = 0; uint8_t cmd = 0, groove = 0, b4 = 0, b5 = 0; uint32_t sp = 0;
    int assigned = -1;                           /* (+0xc the signpost of the chord map) */
    int entry = -1;                              /* (+0x10 the first entry of its path) */
    std::vector<DmcPlaced> list;                 /* (+0x14 its chords) */
    DmcSearch st;
};
struct DmcComposer {
    DmcRand &R; DmcMap &M;
    bool looped = false;                         /* (a path where dmcompos never returns) */
    explicit DmcComposer(DmcRand &r, DmcMap &m) : R(r), M(m) {}
    /* the signposts of the chord map for the template's signposts of a group (04fa3190) */
    void assign(std::vector<DmcSN> &sn, uint32_t mask, bool reuse)
    {
        for (auto &n : sn) {
            uint32_t g = n.sp;
            if (!(mask & g)) continue;
            int found = -1;
            int16_t cnt = 0;
            for (size_t i = 0; i < M.signposts.size(); i++) {
                const DmcSignpost &p = M.signposts[i];
                if (mask & p.used & g) { found = (int)i; break; }
                if ((p.groups & g & mask) && (p.used == 0 || reuse)) cnt++;
            }
            if (found < 0) {
                unsigned u = cnt == 0 ? 0 : (unsigned)(R() % cnt) & 0xffff;
                int16_t k = (int16_t)(u + 1);
                for (size_t i = 0; i < M.signposts.size(); i++) {
                    const DmcSignpost &p = M.signposts[i];
                    if ((p.groups & n.sp & mask) && (p.used == 0 || reuse) && --k == 0) { found = (int)i; break; }
                }
                if (found < 0) continue;
            }
            if (n.assigned < 0) { M.signposts[(size_t)found].used |= n.sp; n.assigned = found; }
        }
    }
    /* a weighted next chord not tried yet (04fa2b5c) */
    int pick_next(DmcEntry &E)
    {
        int tot = 0;
        for (auto &nx : E.next) if (!(nx.flags & 4) && nx.target >= 0) tot += nx.weight;
        if (!tot) return -1;
        int r = R() % tot;
        for (size_t i = 0; i < E.next.size(); i++) {
            DmcNext &nx = E.next[i];
            if (nx.flags & 4) continue;
            if (nx.target >= 0) r -= nx.weight;
            if (r < 0) return (int)i;
        }
        return -1;
    }
    bool step(DmcNext &nx, DmcSearch &st)    /* (04fa2b0f) */
    {
        if (nx.target < 0) return false;
        st.minsum = (int16_t)(st.minsum + nx.minb); st.maxsum = (int16_t)(st.maxsum + nx.maxb); st.depth++;
        bool r = search(nx.target, st);
        st.depth--; st.minsum = (int16_t)(st.minsum - nx.minb); st.maxsum = (int16_t)(st.maxsum - nx.maxb);
        return r;
    }
    /* a path through the graph from an entry to the chord of the next signpost (04fa2bbb) */
    bool search(int e, DmcSearch &st)
    {
        DmcEntry &E = M.entries[(size_t)e];
        if (st.maxch < st.depth) { st.c32++; return false; }
        for (auto &nx : E.next) nx.flags &= ~6u;
        if ((E.flags & 4) && dmc_same(M, E.chord, st.to)) {
            if (st.depth < st.minch) st.c34++;
            else if (st.maxsum < st.total) st.c30++;
            else if (st.total < st.minsum) st.c2e++;
            else { E.flags |= 0x10; return true; }
        }
        E.flags &= ~0x10u;
        if (st.reusePath && st.reuse >= 0) st.reuse = st.reuse + 1 < (int)st.reusePath->size() ? st.reuse + 1 : -1;
        if (st.reusePath && st.reuse >= 0) {
            const DmcPlaced &p = (*st.reusePath)[(size_t)st.reuse];
            if (p.link >= 0) {
                DmcNext &nx = M.entries[(size_t)(p.link >> 16)].next[(size_t)(p.link & 0xffff)];
                if (step(nx, st)) { nx.flags |= 2; E.flags |= 0x10; return true; }
                nx.flags |= 4;
                st.reuse = -1;
            }
        }
        for (;;) {
            int i = pick_next(E);
            if (i < 0) return false;
            if (step(E.next[(size_t)i], st)) { E.next[(size_t)i].flags |= 2; E.flags |= 0x10; return true; }
            E.next[(size_t)i].flags |= 4;
        }
    }
    void clear_marks()
    {
        for (auto &E : M.entries) for (auto &nx : E.next) nx.flags &= ~2u;
        for (auto &E : M.entries) E.flags &= ~0x10u;
    }
    /* a path from the chord of a signpost (04fa45f4): into the node's list, true when found */
    bool path(DmcSN &n)
    {
        DmcSearch saved = n.st;
        int e = -1;
        if (n.st.reusePath && n.st.reuse >= 0 && n.st.reuseEntry >= 0) {
            e = n.st.reuseEntry;
            clear_marks();
            if (!search(e, n.st)) e = -1;
        }
        if (e < 0) {
            for (size_t i = 0; i < M.entries.size(); i++) {
                DmcEntry &E = M.entries[i];
                if (!(E.flags & 2) || !dmc_same(M, E.chord, n.st.from)) continue;
                clear_marks();
                int16_t a = n.st.c2e, b = n.st.c30, c = n.st.c32, d = n.st.c34;
                n.st = saved;
                n.st.c2e = a; n.st.c30 = b; n.st.c32 = c; n.st.c34 = d;
                if (search((int)i, n.st)) { e = (int)i; break; }
            }
            if (e < 0) return false;
        }
        DmcPlaced first; first.chord = M.entries[(size_t)e].chord;
        n.entry = e;
        n.list.push_back(first);
        int16_t idx = 1;
        /* (dmcompos follows the marks; when a search went round a loop of the graph, an entry keeps a mark
           from each visit and the walk never ends there - Windows hangs. Here such a path is not found.) */
        std::vector<char> seen(M.entries.size(), 0);
        for (int p = e; p >= 0;) {
            if (seen[(size_t)p]) { looped = true; n.list.clear(); n.entry = -1; return false; }
            seen[(size_t)p] = 1;
            int q = -1;
            DmcEntry &E = M.entries[(size_t)p];
            for (size_t i = 0; i < E.next.size(); i++) {
                DmcNext &nx = E.next[i];
                if (!(nx.flags & 2)) continue;
                DmcPlaced c; c.chord = M.entries[(size_t)nx.target].chord;
                c.meas = idx++; c.minb = (int16_t)nx.minb; c.maxb = (int16_t)nx.maxb; c.link = (p << 16) | (int)i;
                n.list.push_back(c);
                q = nx.target;
                break;
            }
            p = q;
        }
        return true;
    }
    static bool fits(const DmcPlaced &c, int prev) { int d = c.beat - prev; return !(d < c.minb || c.maxb < d); }
    /* the chords on whole measures where they can (04fa33e4; "beat" holds the position in beats until the end) */
    bool align(std::vector<DmcPlaced> &L, size_t i, int prev, int B)
    {
        for (; i < L.size(); i++) {
            DmcPlaced &c = L[i];
            if (i + 1 == L.size()) return fits(c, prev);
            int pos = c.beat;
            if (pos % B == 0) {
                if (!fits(c, prev)) return false;
            } else {
                int r = R() & 1;
                int16_t orig = c.beat;
                int16_t down = (int16_t)((orig / B) * B);
                c.beat = r ? (int16_t)(down + B) : down;
                if (fits(c, prev) && align(L, i + 1, c.beat, B)) return true;
                c.beat = r ? (int16_t)(c.beat - B) : (int16_t)(c.beat + B);
                if (fits(c, prev) && align(L, i + 1, c.beat, B)) return true;
                if (!r) c.beat = (int16_t)(c.beat - B);
                c.beat = (int16_t)(c.beat + ((B + 1) >> 1));
                int16_t half = c.beat;
                if (fits(c, prev) && align(L, i + 1, half, B)) return true;
                c.beat = orig;
                if (!fits(c, prev)) return false;
                pos = orig;
            }
            prev = pos;
        }
        return false;
    }
    void add(std::vector<DmcPlaced> &L, const DmcChord &ch, int16_t meas, int16_t beat, int16_t maxb, bool setmax)
    {
        DmcPlaced c; c.chord = ch; c.meas = meas; c.beat = beat; c.minb = 1;
        if (setmax) c.maxb = maxb;
        L.push_back(c);
    }
    /* the chords between a signpost and the next (04fa48bd) */
    void connect(DmcSN &n, int beats, const DmcChord *cad1, const DmcChord *cad2)
    {
        DmcSearch &st = n.st;
        int16_t total0 = st.total;
        st.minsum = st.maxsum = st.depth = 0; st.c2e = st.c30 = st.c32 = st.c34 = 0;
        if (cad1) { st.minsum = 1; st.maxsum = (int16_t)((beats + 1) >> 1); st.depth = 1; }
        if (cad2) { st.minsum++; st.maxsum = (int16_t)(st.maxsum + ((beats + 1) >> 1)); st.depth++; }
        DmcSearch saved = st;
        for (int t = 0; t < 4; t++) {
            n.list.clear();
            path(n);
            if (!n.list.empty()) break;
            if (st.c30 < st.c2e) saved.total = (int16_t)(saved.total >> 1);
            else if (st.c2e < st.c30) saved.total = (int16_t)(saved.total << 1);
            else { if (st.c34 <= st.c32) break; saved.minch = (int16_t)(saved.minch >> 1); }
            st = saved;
        }
        st.total = total0;
        int sumMin = 0, sumMax = 0;
        for (auto &c : n.list) { sumMin += c.minb; sumMax += c.maxb; }
        if (n.list.empty()) {
            int k = total0;
            add(n.list, st.from, 0, 0, 0, true);
            n.list.back().minb = 0;
            if (cad1) { add(n.list, *cad1, 0, 0, total0, true); sumMax += total0; sumMin++; k = beats + 1; }
            if (cad2) { add(n.list, *cad2, 0, 0, (int16_t)k, true); sumMax += k; sumMin++; k = beats + 1; }
            add(n.list, st.from, 0, 0, (int16_t)k, true);
            sumMin++; sumMax += k;
        } else {
            int cnt = (int)n.list.size();
            if (cnt > 1) cnt--;
            int per = sumMax / cnt;
            if (per < 1) per = 1;
            if (cad1 || cad2) {
                if (cad1 && cad2) { add(n.list, *cad2, 0, 0, (int16_t)per, true); sumMax += per; sumMin++; }
                add(n.list, st.to, 0, 0, (int16_t)per, true); sumMax += per; sumMin++;
            }
        }
        int span = sumMax - sumMin;
        if (span < 1) span = 1;
        int acc = 0;
        for (auto &c : n.list) {
            int v = ((c.maxb - c.minb) * (st.total - sumMin) + (span >> 1)) / span;
            if (v < c.minb) v = c.minb;
            if (c.maxb < v) v = c.maxb;
            acc += v;
            c.beat = (int16_t)acc;
        }
        int last = acc;
        if (!n.list.empty()) {
            if (acc == 0) acc = 1;
            for (auto &c : n.list) { c.beat = (int16_t)((c.beat * st.total - 1 + acc) / acc); last = c.beat; }
        } else last = 1;
        size_t cnt = n.list.size();
        if (cnt) {
            size_t li = cnt > 1 ? cnt - 1 : 0;   /* (04fa270a: the node count-1 from the head) */
            li = cnt - 1;
            if (last <= st.total) {          /* (04fa485f: the rest of the time back through the chords) */
                int d = st.total - last;
                size_t i = li;
                while (d != 0 && i > 0) {
                    DmcPlaced &c = n.list[i];
                    c.beat = (int16_t)(c.beat + d);
                    int g = c.beat - n.list[i - 1].beat;
                    if (g <= c.maxb && c.minb <= g) break;
                    d = g - (g > c.maxb ? c.maxb : c.minb);
                    i--;
                }
            }
        }
        align(n.list, 0, 0, beats);
        for (auto &c : n.list) { int16_t b = c.beat; c.meas = (int16_t)(b / beats + n.meas); c.beat = (int16_t)(b % beats); }
        if (!n.list.empty()) n.list.pop_back();
    }
    /* the chords of a template (04fa74f0): items in order; the result in order of the signposts */
    std::vector<DmcPlaced> compose(const DmcTemplate &T, int activity, int beats)
    {
        if ((unsigned)activity > 3) activity = 3;
        for (auto &s : M.signposts) s.used = 0;
        std::vector<DmcSN> sn;
        for (int p = T.head; p >= 0; p = T.pool[(size_t)p].next) {
            const DmcItem &it = T.pool[(size_t)p];
            DmcSN n; n.meas = it.meas; n.cmd = it.cmd; n.groove = it.groove; n.b4 = it.b4; n.b5 = it.b5; n.sp = it.sp;
            sn.push_back(n);
        }
        assign(sn, 0x7f00, false); assign(sn, 0x3f, false); assign(sn, 0x7f00, true); assign(sn, 0x3f, true);
        for (size_t i = 0; i < sn.size(); i++) {
            DmcSN &n = sn[i];
            if (!n.sp || n.assigned < 0) continue;
            size_t j = i + 1;
            while (j < sn.size() && !(sn[j].sp && sn[j].assigned >= 0)) j++;
            const DmcSignpost &S = M.signposts[(size_t)n.assigned];
            if (j >= sn.size()) { DmcPlaced c; c.chord = S.chord; c.meas = n.meas; c.minb = 1; n.list.push_back(c); continue; }
            DmcSN &x = sn[j];
            const DmcChord *cad1 = nullptr, *cad2 = nullptr;
            n.st = DmcSearch();
            n.st.from = S.chord;
            const DmcSignpost &X = M.signposts[(size_t)x.assigned];
            if (x.sp & 0x8000) {
                if (X.flags & 2) { n.st.to = X.cad1; cad1 = &X.cad1; if (X.flags & 4) cad2 = &X.cad2; }
                else if (X.flags & 4) { n.st.to = X.cad2; cad2 = &X.cad2; }
                else n.st.to = X.chord;
            } else n.st.to = X.chord;
            n.st.act = (int16_t)activity;
            int16_t tot = (int16_t)((x.meas - n.meas) * beats);
            n.st.total = tot;
            n.st.maxch = (int16_t)(tot >> activity);
            n.st.minch = (int16_t)(n.st.total >> (activity + 1));
            /* an earlier signpost of the same chord map signpost: its path again (04fa327e) */
            int last = -1;
            for (size_t k = 0; k < i; k++) {
                if (sn[k].assigned != n.assigned) continue;
                last = (int)k;
                if (dmc_same(M, sn[k].st.to, n.st.to)) break;
            }
            if (last >= 0) { n.st.reusePath = &sn[(size_t)last].list; n.st.reuse = sn[(size_t)last].list.empty() ? -1 : 0;
                             n.st.reuseEntry = sn[(size_t)last].entry; }
            connect(n, beats, cad1, cad2);
        }
        std::vector<DmcPlaced> out;
        for (auto &n : sn) for (auto &c : n.list) out.push_back(c);
        /* no chord inside the measure of an intro, a break or an end (04fa4bbd) */
        for (auto &n : sn) {
            if (n.cmd != 2 && n.cmd != 3 && n.cmd != 4) continue;
            for (;;) {
                size_t k = 0;
                bool hit = false;
                for (; k < out.size() && out[k].meas <= n.meas; k++)
                    if (out[k].meas == n.meas && out[k].beat != 0) { hit = true; break; }
                if (!hit) break;
                out.erase(out.begin() + (long)k);
            }
        }
        return out;
    }
};

/* a chord map from its file (RIFF 'DMPR', as FUN_04fa9189 reads it): false when it is not one */
static bool dmc_load_map(const uint8_t *b, size_t n, DmcMap &M)
{
    auto u32 = [](const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; };
    auto u16 = [](const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); };
    struct Ck { uint32_t id, type; const uint8_t *p; size_t n; };
    auto kids = [&](const uint8_t *p, size_t len) {
        std::vector<Ck> v;
        size_t o = 0;
        while (o + 8 <= len) {
            uint32_t id = u32(p + o), sz = u32(p + o + 4);
            if (o + 8 + sz > len) break;
            Ck c{ id, 0, p + o + 8, sz };
            if ((id == 0x5453494c || id == 0x46464952) && sz >= 4) { c.type = u32(p + o + 8); c.p += 4; c.n -= 4; }
            v.push_back(c);
            o += 8 + sz + (sz & 1);
        }
        return v;
    };
    const uint32_t LIST = 0x5453494c;
    auto fcc = [](const char *s) { return (uint32_t)(uint8_t)s[0] | (uint32_t)(uint8_t)s[1] << 8 | (uint32_t)(uint8_t)s[2] << 16 | (uint32_t)(uint8_t)s[3] << 24; };
    if (n < 12 || u32(b) != 0x46464952 || u32(b + 8) != fcc("DMPR")) return false;
    M = DmcMap();
    auto top = kids(b + 12, std::min<size_t>(n - 12, u32(b + 4) - 4));
    auto chord = [&](const Ck &c) {
        DmcChord ch;
        for (const Ck &k : kids(c.p, c.n)) {
            if (k.id == fcc("INAM")) for (size_t i = 0; i + 1 < k.n && i < 24; i += 2) ch.name.push_back(u16(k.p + i));
            else if (k.id == fcc("sbcn") && k.n >= 8) {
                ch.subs.clear();
                for (int w = 0; w < 4; w++) { int x = u16(k.p + 2 * w); ch.subs.push_back(x < (int)M.subs.size() ? x : 0); }
            }
        }
        return ch;
    };
    for (const Ck &c : top) {
        if (c.id == fcc("perh") && c.n >= 0x30) {
            M.scale = u32(c.p + 0x28); M.flags = u32(c.p + 0x2c) & 0xffff;
            if (!(M.flags & 1) && (M.scale & 0xff000000)) return false;
        } else if (c.id == fcc("chdt") && c.n >= 2) {
            uint16_t sz = u16(c.p);
            for (size_t o = 2; sz >= 20 && o + sz <= c.n; o += sz) {
                DmcSub s; s.chord = u32(c.p + o); s.scale = u32(c.p + o + 4); s.invert = u32(c.p + o + 8);
                s.croot = c.p[o + 12]; s.sroot = c.p[o + 13]; s.flags = u16(c.p + o + 14); s.levels = u32(c.p + o + 16);
                M.subs.push_back(s);
            }
        } else if (c.id == LIST && c.type == fcc("chpl")) {
            for (const Ck &k : kids(c.p, c.n)) if (k.id == LIST && k.type == fcc("chrd") && M.palette.size() < 24) M.palette.push_back(chord(k));
        } else if (c.id == LIST && c.type == fcc("cmap")) {
            std::vector<DmcEntry> file;
            std::vector<std::vector<std::pair<uint16_t, DmcNext>>> nexts;
            for (const Ck &k : kids(c.p, c.n)) {
                if (k.id != LIST || k.type != fcc("choe")) continue;
                DmcEntry e;
                std::vector<std::pair<uint16_t, DmcNext>> nx;
                for (const Ck &q : kids(k.p, k.n)) {
                    if (q.id == LIST && q.type == fcc("chrd")) e.chord = chord(q);
                    else if (q.id == fcc("cheh") && q.n >= 6) { e.flags = u32(q.p); e.id = u16(q.p + 4); }
                    else if (q.id == fcc("ncsq") && q.n >= 2) {
                        uint16_t sz = u16(q.p);
                        for (size_t o = 2; sz >= 12 && o + sz <= q.n; o += sz) {
                            DmcNext x; x.flags = u32(q.p + o); x.weight = u16(q.p + o + 4); x.minb = u16(q.p + o + 6);
                            x.maxb = u16(q.p + o + 8); x.id = u16(q.p + o + 10);
                            if (x.id) nx.push_back({ x.id, x });
                        }
                    }
                }
                file.push_back(e); nexts.push_back(nx);
            }
            /* (dmcompos puts each entry and each next chord in front: the reverse order) */
            for (size_t i = file.size(); i-- > 0;) {
                DmcEntry e = file[i];
                for (size_t j = nexts[i].size(); j-- > 0;) e.next.push_back(nexts[i][j].second);
                M.entries.push_back(e);
            }
            std::vector<int> byid(65536, -1);
            for (size_t i = 0; i < M.entries.size(); i++) byid[M.entries[i].id] = (int)i;
            for (auto &e : M.entries) for (auto &x : e.next) x.target = byid[x.id];
        } else if (c.id == LIST && c.type == fcc("spsq")) {
            for (const Ck &k : kids(c.p, c.n)) {
                if (k.id != LIST || k.type != fcc("spst")) continue;
                DmcSignpost s;
                for (const Ck &q : kids(k.p, k.n)) {
                    if (q.id == fcc("spsh") && q.n >= 8) { s.groups = u32(q.p); s.flags = u32(q.p + 4); }
                    else if (q.id == LIST && q.type == fcc("chrd")) s.chord = chord(q);
                    else if (q.id == LIST && q.type == fcc("cade")) {
                        int m = 0;
                        for (const Ck &r : kids(q.p, q.n))
                            if (r.id == LIST && r.type == fcc("chrd") && m < 2) { (m ? s.cad2 : s.cad1) = chord(r); m++; }
                    }
                }
                M.signposts.push_back(s);
            }
        }
    }
    return true;
}

/* the chords of a template's measures with a chord map (04fa7c8c: the measures before the end of the template, then
   04fa74f0). A path of dmcompos that never returns (looped) is a path not found here. */
static std::vector<DmcPlaced> dmc_compose(DmcRand &R, DmcMap &M, const std::vector<DmcItem> &items, int activity, int beats,
                                          int32_t mlen, int32_t length, bool *looped = nullptr)
{
    DmcTemplate T;
    for (const DmcItem &it : items) {
        int32_t t = (int32_t)it.meas * mlen;
        if (0 <= t && t < length) T.append(T.alloc(it));
    }
    DmcComposer C(R, M);
    std::vector<DmcPlaced> out = C.compose(T, activity, beats);
    if (looped) *looped = C.looped;
    return out;
}
/* dmcompos's merge sort of a list of chords by measure and beat (04fa444b with 04fa1f0c: as DmcTemplate::sort_list) */
static inline int dmc_sort_chords(std::vector<DmcPlaced> &L, std::vector<int> &nx, int h)
{
    if (h < 0 || nx[(size_t)h] < 0) return h;
    int a = -1, b = -1, p = h;
    for (;;) {
        int n = nx[(size_t)p];
        nx[(size_t)p] = a; a = p;
        if (n < 0) break;
        p = nx[(size_t)n];
        nx[(size_t)n] = b; b = n;
        if (p < 0) break;
    }
    int sb = dmc_sort_chords(L, nx, b), sa = dmc_sort_chords(L, nx, a);
    auto less = [&](int x, int y) {
        const DmcPlaced &u = L[(size_t)x], &v = L[(size_t)y];
        return u.meas < v.meas || (u.meas == v.meas && u.beat < v.beat);
    };
    int out = -1, last = -1;
    while (sa >= 0 && sb >= 0) {
        int t;
        if (less(sa, sb)) { t = sa; sa = nx[(size_t)sa]; } else { t = sb; sb = nx[(size_t)sb]; }
        nx[(size_t)t] = -1;
        if (last < 0) out = t; else nx[(size_t)last] = t;
        last = t;
    }
    int rest = sa >= 0 ? sa : sb;
    if (last < 0) out = rest; else nx[(size_t)last] = rest;
    return out;
}

/* ComposeSegmentFromShape's composition (04fa774d): a template from the shape as ComposeTemplateFromShape makes it,
   but with the chords of each part composed on its own (04fa74f0) and moved with it (04fa4c2b), then the end and the
   introduction (04faa327: the chords move too). The commands (the measures with a command or a groove, in order) and
   the chords for the segment (04fa3c40). The lengths are the style's (ComposeSegmentFromShape, 04fa8020). */
struct DmcShapeResult { int16_t measures = 0; std::vector<DmcItem> cmds; std::vector<DmcPlaced> chords; bool looped = false; };
static inline DmcShapeResult dmc_shape_compose(DmcRand &R, DmcMap &M, int measures, int shape, bool intro, bool end, int introLen,
                                               int fillLen, int brkLen, int endLen, int activity, int beats)
{
    DmcShapeResult res;
    unsigned n = (unsigned)measures;
    int full = 0;
    if (intro) n = introLen < (int)n ? n - (unsigned)introLen : 1u;
    if (end) { full = (int)n; n = n + 1u - (unsigned)endLen; if ((int)n < 1) n = 1; }
    DmcTemplate T;
    std::vector<DmcPlaced> chords;        /* (the list of the result as dmcompos links it: nx) */
    std::vector<int> nx;
    int head = -1;
    auto compose = [&](const DmcTemplate &S) {
        DmcComposer C(R, M);
        std::vector<DmcPlaced> out = C.compose(S, activity, beats);
        if (C.looped) res.looped = true;
        return out;
    };
    if (shape == 8 && (int)n >= 25) {
        static const int16_t lens[10] = { 8, 8, 8, 8, 6, 12, 8, 8, 10, 6 };
        static const int shapes[7] = { 1, 3, 4, 6, 6, 6, 6 };
        static const int offs[7] = { -1, 0, 0, 1, -1, 2, -2 };
        static const uint8_t cmds[7] = { 3, 1, 3, 1, 1, 3, 1 };
        DmcTemplate sub[8];
        std::vector<DmcPlaced> sch[8];
        int len[8] = {}, off[8] = {}, minlen = 12, count = 2;
        uint8_t cad[8] = {};
        for (unsigned u = n >> 5; u && count < 8; u >>= 1) count++;
        for (int k = 1; k < count; k++) {
            int16_t L = lens[R() % 10];
            sub[k].measures = L; len[k] = L;
            if (L == 0) continue;
            if (L < minlen) minlen = L;
            dmc_signposts(R, sub[k]);
            dmc_shape(R, sub[k], shapes[k - 1], fillLen, brkLen);
            sch[k] = compose(sub[k]);
            off[k] = offs[k - 1];
            cad[k] = (R() & 3) ? cmds[k - 1] : 0;
        }
        int pos = 0, cur = 1, prev = 0;
        T.measures = (int16_t)n;
        while (pos < (int)n) {
            if ((int)n - pos <= minlen) {
                cur = 0;
                sub[0] = DmcTemplate();
                sub[0].measures = (int16_t)((int)n - pos); len[0] = (int16_t)((int)n - pos);
                dmc_signposts(R, sub[0]);
                dmc_shape(R, sub[0], 0, fillLen, brkLen);
                sch[0] = compose(sub[0]);
                off[0] = 0;
                cad[0] = (R() & 3) ? 1 : 0;
            }
            int o = off[cur];
            dmc_merge(T, pos, sub[cur], o);
            for (const DmcPlaced &c : sch[cur]) {          /* (each in front) */
                DmcPlaced m = c; m.meas = (int16_t)(m.meas + pos);
                chords.push_back(m); nx.push_back(head); head = (int)chords.size() - 1;
            }
            if (cad[cur] == 1 && fillLen <= pos) dmc_section_cmd(T, pos, fillLen, 1);
            else if (cad[cur] == 3 && brkLen <= pos) dmc_section_cmd(T, pos, brkLen, 3);
            if (o < 0) o++;
            else if (R() % 3) { if (R() & 1) o++; else o--; }
            off[cur] = o;
            pos += len[cur];
            int nxs = dmc_pick(R, count - 1) + 1;
            if (nxs == cur) {
                if (nxs == prev) nxs = dmc_pick(R, count - 1) + 1;
                if (nxs == cur) nxs = dmc_pick(R, count - 1) + 1;
            }
            if (minlen < (int)n - pos) while ((int)n - pos < len[nxs]) nxs = dmc_pick(R, count - 1) + 1;
            prev = cur; cur = nxs;
        }
        T.sort();
        head = dmc_sort_chords(chords, nx, head);
    } else {
        if (shape == 2) n++;
        T.measures = (int16_t)n;
        dmc_signposts(R, T);
        dmc_shape(R, T, shape, fillLen, brkLen);
        if (shape == 2) { n--; T.measures = (int16_t)n; }
        chords = compose(T);
        for (size_t i = 0; i < chords.size(); i++) nx.push_back(i + 1 < chords.size() ? (int)i + 1 : -1);
        head = chords.empty() ? -1 : 0;
    }
    if (end) {
        if ((int)n != full) T.measures = (int16_t)full;
        if (full < endLen) endLen = full;
        dmc_end(T, endLen);
    }
    if (intro) {                                          /* (04faa327) */
        for (auto &c : chords) c.meas = (int16_t)(c.meas + introLen);
        DmcItem in; in.cmd = 2;
        bool merged = false;
        for (int p = T.head; p >= 0; p = T.at(p).next) {
            DmcItem &it = T.at(p);
            if (it.meas < introLen && it.sp != 0) {
                if (it.groove == 0 && it.cmd != 4) { it.cmd = 2; it.groove = it.b4 = it.b5 = 0; merged = true; }
                else { in.sp = it.sp; it.meas = (int16_t)(it.meas + introLen); it.sp = 0; }
            } else it.meas = (int16_t)(it.meas + introLen);
        }
        T.measures = (int16_t)(T.measures + introLen);
        if (!merged) T.prepend(T.alloc(in));
    }
    res.measures = T.measures;
    for (int p = T.head; p >= 0; p = T.at(p).next) {
        const DmcItem &it = T.at(p);
        if (it.cmd || it.groove) res.cmds.push_back(it);
    }
    for (int p = head; p >= 0; p = nx[(size_t)p]) res.chords.push_back(chords[(size_t)p]);
    return res;
}

/* the key of the scale of a chord map (04fa24be: the scales of the modes of the major scale; the root else) */
static int dmc_key(uint32_t scale, int root)
{
    int k = root;
    switch (scale & 0xfff) {
    case 0xad5: k += 7; break; case 0x56b: k += 1; break; case 0x5ab: k += 8; break; case 0x5ad: k += 3; break;
    case 0x6ad: k += 10; break; case 0x6b5: k += 5; break; case 0xad6: k += 2; break; case 0xb56: k += 9; break;
    case 0xb5a: k += 4; break; case 0xd5a: k += 11; break; case 0xd6a: k += 6; break; default: break;
    }
    return (uint8_t)k % 12;
}

/* ChangeChordMap (04fa5080): the key moves from the chord track's (oldKey: its scale | root << 24) to the new map's
   (by the keys of their scales, 04fa24be; a map with flags & 1: by their roots); a chord becomes the chord of the new
   map's palette on its step: the root of its first subchord (moved with the key when trackScale) above the old root */
struct DmcKeyChange { int8_t shift = 0; uint8_t oroot = 0, nroot = 0; uint32_t nscale = 0; };
static DmcKeyChange dmc_key_change(const DmcMap &M, uint32_t newKey, uint32_t oldKey)
{
    DmcKeyChange k;
    k.oroot = (uint8_t)((oldKey >> 24) % 24);
    k.nscale = newKey & 0xffffff;
    k.nroot = (uint8_t)(newKey >> 24);
    if (!(M.flags & 1)) k.shift = (int8_t)(dmc_key(k.nscale, k.nroot) - dmc_key(oldKey & 0xffffff, k.oroot));
    else {
        if (k.nroot < k.oroot % 12) k.nroot = (uint8_t)(k.nroot + 12);
        k.shift = (int8_t)(((int)k.nroot - k.oroot % 12) % 12);
    }
    return k;
}
static int dmc_palette_step(const DmcKeyChange &k, int chordRoot, bool trackScale)
{
    int8_t v = (int8_t)chordRoot;
    if (trackScale) v = (int8_t)(v + k.shift);
    v = (int8_t)(v - (int8_t)k.oroot);
    if (v < 0) v = (int8_t)(v + ((uint8_t)(-v - 1) / 12) * 12 + 12);
    if (v > 23) v = (int8_t)(v + ((uint8_t)(v - 24) / 12) * -12 - 12);
    return v;
}

#endif
