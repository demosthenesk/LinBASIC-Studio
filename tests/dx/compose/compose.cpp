// compose.cpp - the composer of LinBASIC Studio (runtime/forms/dx_compose.inc) on our chord maps and cases, as
// dmcompos.dll of Windows 7 composed them (Phase 20.10): a template of a shape (ComposeTemplateFromShape), a segment
// of it (ComposeSegmentFromTemplate: its chords by GetParam as the chord track gives them), the chord map changed
// (ChangeChordMap). Each case gives the FNV-1a hash of its dump, compared with expected.txt (the hashes of the dumps
// of dmcomp2.exe in the VM: VB-TESTS/DEV-20/comp2; no file of Microsoft here).
//   g++ -O2 -o compose compose.cpp && python3 mkdm.py work && ./compose work cases.txt expected.txt
//   ./compose work cases.txt -        (the dumps)
//   ./compose work cases.txt -probe   (the cases dmcompos would never return from: "hang")
//   ./compose work cases.txt expected.txt scases.txt sexpected.txt   (and ComposeSegmentFromShape's composition,
//                                     Phase 20.12: the hashes of dmcompos run in an emulator, tmp/fx/comp_scases.py)
// Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
#include "../../../runtime/forms/dx_compose.inc"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

static bool load(const std::string &path, DmcMap &M, uint32_t &key)
{
    std::ifstream f(path, std::ios::binary);
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (b.size() < 12 || !dmc_load_map(b.data(), b.size(), M)) return false;
    key = M.scale;
    return true;
}
struct Placed { int32_t mt; int16_t meas, beat; DmcChord ch; };
// the chord track by GetParam: at a time the last chord not after it (before the first: the first), the time to the
// one after it; no chords: no chord track
static void dump(std::string &o, const DmcMap &M, const std::vector<Placed> &L, uint32_t key, int32_t len)
{
    char t[256];
    for (int32_t mt = 0; mt < len;) {
        if (L.empty()) { o += "chord " + std::to_string(mt) + " hr=88781166\n"; break; }
        size_t i = 0;                            /* (the last not after it; before the first: the first) */
        for (size_t k = 0; k < L.size() && L[k].mt <= mt; k++) i = k;
        const Placed *c = &L[i];
        int32_t nx = i + 1 < L.size() ? L[i + 1].mt - mt : 0;
        snprintf(t, sizeof t, "chord %d m%d b%d key%u scale%08x n%u", mt, c->meas, c->beat, key >> 24, key & 0xffffff,
                 (unsigned)c->ch.subs.size());
        o += t;
        for (int s : c->ch.subs) {
            const DmcSub &u = M.subs[(size_t)s];
            snprintf(t, sizeof t, " [%08x %08x %08x %08x %u %u]", u.chord, u.scale, u.invert, u.levels, u.croot, u.sroot);
            o += t;
        }
        o += " next " + std::to_string(nx) + "\n";
        if (nx <= 0) break;
        mt += nx;
    }
}
static uint32_t fnv(const std::string &s)
{
    uint32_t h = 2166136261u;
    for (unsigned char c : s) { h ^= c; h *= 16777619u; }
    return h;
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "compose <dir> <cases> <expected|-|-probe>\n"); return 2; }
    std::string dir = argv[1];
    DmcMap A, B;
    uint32_t ka = 0, kb = 0;
    if (!load(dir + "/ca.cdm", A, ka) || !load(dir + "/cb.cdm", B, kb)) { fprintf(stderr, "no chord maps in %s\n", argv[1]); return 2; }
    std::map<std::string, uint32_t> exp;
    std::string mode = argv[3];
    if (mode != "-" && mode != "-probe") {
        std::ifstream e(mode);
        std::string id; uint32_t h;
        while (e >> id >> std::hex >> h >> std::dec) exp[id] = h;
    }
    std::ifstream in(argv[2]);
    std::string id;
    int ok = 0, bad = 0;
    int tseed, meas, shape, intro, end, endlen, cseed, act, map, tsc;
    while (in >> id >> tseed >> meas >> shape >> intro >> end >> endlen >> cseed >> act >> map >> tsc) {
        DmcMap &M = map ? B : A, &N = map ? A : B;
        uint32_t key = map ? kb : ka, nkey = map ? ka : kb;
        std::string o = "== case " + id + "\n";
        DmcRand R; R.s = (uint32_t)tseed;
        DmcTemplate T;
        if (!dmc_template(R, T, (uint16_t)meas, shape, intro != 0, end != 0, 1, 1, 1, (uint16_t)endlen)) {
            o += "template 80070057\n";
        } else {
            int32_t len = (int32_t)T.measures * 3072;
            o += "template 00000000 length " + std::to_string(len) + "\n";
            std::vector<DmcItem> items;
            for (int p = T.head; p >= 0; p = T.pool[(size_t)p].next) items.push_back(T.pool[(size_t)p]);
            R.s = (uint32_t)cseed;
            bool looped = false;
            std::vector<Placed> L;
            for (const DmcPlaced &c : dmc_compose(R, M, items, act, 4, 3072, len, &looped))
                L.push_back({ c.meas * 3072 + c.beat * 768, c.meas, c.beat, c.chord });
            if (mode == "-probe") { printf("%s %s\n", id.c_str(), looped ? "hang" : "ok"); continue; }
            o += std::string(L.empty() ? "segment 00000001" : "segment 00000000") + " length " + std::to_string(len) + "\n";
            dump(o, M, L, key, len);
            DmcKeyChange k = dmc_key_change(N, nkey, key);
            bool missing = false;
            for (Placed &p : L) {
                int v = dmc_palette_step(k, p.ch.subs.empty() ? 0 : M.subs[(size_t)p.ch.subs[0]].croot, tsc != 0);
                if ((size_t)v >= N.palette.size()) { missing = true; continue; }
                p.ch = N.palette[(size_t)v];
            }
            o += std::string("change ") + (L.empty() ? "88781161" : missing ? "80004003" : "00000000") + "\n";
            dump(o, N, L, ((uint32_t)k.nroot << 24) | k.nscale, len);
        }
        if (mode == "-probe") { printf("%s ok\n", id.c_str()); continue; }
        if (mode == "-") { fputs(o.c_str(), stdout); continue; }
        uint32_t h = fnv(o);
        auto it = exp.find(id);
        if (it != exp.end() && it->second == h) ok++;
        else { bad++; printf("DIFFERS %s (%08x, expected %08x)\n", id.c_str(), h, it == exp.end() ? 0 : it->second); }
    }
    /* ComposeSegmentFromShape's composition (Phase 20.12): the commands and chords of dmc_shape_compose against the
       hashes of dmcompos's 04fa774d run in an emulator on our machine (tmp/fx/comp_scases.py; dx8vb gives VB only
       E_POINTER for ComposeSegmentFromShape, so no VB program in the VM reaches it) */
    if (argc >= 6) {
        std::map<std::string, uint32_t> sexp;
        if (std::string(argv[5]) != "-") {
            std::ifstream e(argv[5]);
            std::string sid; uint32_t h;
            while (e >> sid >> std::hex >> h >> std::dec) sexp[sid] = h;
        }
        std::ifstream sin(argv[4]);
        std::string sid, mname;
        unsigned seed;
        int m, sh, sin_, send, il, fl, bl, el, sact;
        while (sin >> sid >> mname >> seed >> m >> sh >> sin_ >> send >> il >> fl >> bl >> el >> sact) {
            DmcMap M;
            uint32_t k = 0;
            if (!load(dir + "/" + mname, M, k)) { printf("no chord map %s\n", mname.c_str()); bad++; continue; }
            DmcRand R; R.s = seed;
            DmcShapeResult r = dmc_shape_compose(R, M, m, sh, sin_ != 0, send != 0, il, fl, bl, el, sact, 4);
            std::string o;
            char t[96];
            if (r.looped) o = "hang";
            else {
                o = "cmds";
                for (auto &c : r.cmds) { snprintf(t, sizeof t, " %d:%d/%d/%d/%d/%x", c.meas, c.cmd, c.groove, c.b4, c.b5, c.sp); o += t; }
                o += " chords";
                for (auto &c : r.chords) {
                    snprintf(t, sizeof t, " %d.%d:", c.meas, c.beat); o += t;
                    for (size_t i = 0; i < c.chord.subs.size(); i++) {
                        const DmcSub &u = M.subs[(size_t)c.chord.subs[i]];
                        snprintf(t, sizeof t, "%s%x@%d", i ? "/" : "", u.chord, u.croot); o += t;
                    }
                }
                snprintf(t, sizeof t, " rand %08x", R.s); o += t;
            }
            if (std::string(argv[5]) == "-") { printf("%s %s\n", sid.c_str(), o.c_str()); continue; }
            uint32_t h = fnv(o);
            auto it = sexp.find(sid);
            if (it != sexp.end() && it->second == h) ok++;
            else { bad++; printf("DIFFERS %s (%08x, expected %08x)\n", sid.c_str(), h, it == sexp.end() ? 0 : it->second); }
        }
    }
    if (mode != "-" && mode != "-probe") printf("%d/%d same\n", ok, ok + bad);
    return bad ? 1 : 0;
}
