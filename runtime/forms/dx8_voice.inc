/* ---------------------------------------------------------------- DirectPlay Voice ([MC-DPLVP], Phase 20.7)
 * The protocol of dpvoice.dll on the links of DirectPlay 8 (USER_2 frames: d8s_voice), so that a program of LinBASIC
 * talks with one of Windows XP (Windows Vista and later have no DirectPlay Voice: DirectPlayVoiceClientCreate of
 * dx8vb.dll there gives Nothing, VB6 oracle rd63 in the Win7 VM).
 *   the connection: Connect Request 0x51 (to every player of a peer session, to the server of a client) -> Connect
 *     Accept 0x56 (the type, the flags, the codec) -> Client Capability Confirmation 0x58; Connect Refuse 0x53;
 *     Disconnect 0x54 -> 0x5A; Session Lost 0x03; Set Client Voice Target 0x0D
 *   peer (1): Voice Client List 0x61 and Add Voice Client 0x01 / Remove 0x02 from the server, Speech 0x55 from one
 *     client to the other directly; host migration (0x62 the server leaves, 0x0C the new one is ready)
 *   mixing (2): Speech with Target 0x63 to the server, which mixes and sends Speech with Bounce 0x60
 *   forwarding (3): 0x63 to the server, which passes it on as Speech with From 0x64
 *   echo (4): Speech 0x55 to the server, which sends it back as 0x60
 * The codecs (8000 Hz, one channel; one frame a message): MS-PCM (8 bits, 394 samples), MS-ADPCM (blocks of 256
 * bytes, 500 samples), GSM 6.10 (WAV49, 130 bytes, 640 samples; libgsm by dlopen); the others of the list (Voxware
 * VR12 / SC03 / SC06, TrueSpeech) are not implemented: a session of ours that names one of them uses MS-ADPCM on the
 * wire (its GetSessionDesc still gives what the program set); a client of ours refuses a server that uses one
 * (ConnectResult DVERR_COMPRESSIONNOTSUPPORTED). The list and its names are those of dpvoice.dll of XP (rd63 X1).
 * The microphone: DirectSoundCapture's (PulseAudio / waveIn, or the WAV of LINBASIC_DX_SOUND_IN); what the others say
 * goes into the output of DirectSound. Speech goes reliable on the link (dpvoice sends it without guarantee). */
#ifndef _WIN32
#include <dlfcn.h>
#endif
#define DVERR(c) ((DXHR)(0x80150000u | (c)))
#define DVERR_SESSIONLOST_           DVERR(0x12C)
#define DVERR_NOTINITIALIZED_        DVERR(0x169)
#define DVERR_CONNECTED_             DVERR(0x16A)
#define DVERR_NOTCONNECTED_          DVERR(0x16B)
#define DVERR_CONNECTABORTING_       DVERR(0x16E)
#define DVERR_NOTALLOWED_            DVERR(0x16F)
#define DVERR_INVALIDTARGET_         DVERR(0x170)
#define DVERR_COMPRESSIONNOTSUPPORTED_ DVERR(0x172)
#define DVERR_ALREADYPENDING_        DVERR(0x173)
#define DVERR_TIMEOUT_               DVERR(0x175)
#define DVERR_CONNECTABORTED_        DVERR(0x176)
#define DVERR_HOSTING_               DVERR(0x17A)
#define DVERR_NOTHOSTING_            DVERR(0x17B)
#define DVERR_INVALIDPLAYER_         DVERR(0x087)
#define DVERR_INVALIDPARAM_          ((DXHR)0x80070057u)

enum { DVM_CREATEVOICEPLAYER = 0x01, DVM_DELETEVOICEPLAYER = 0x02, DVM_SESSIONLOST = 0x03, DVM_HOSTMIGRATED = 0x0C,
       DVM_SETTARGETS = 0x0D, DVM_CONNECTREQUEST = 0x51, DVM_CONNECTREFUSE = 0x53, DVM_DISCONNECT = 0x54,
       DVM_SPEECH = 0x55, DVM_CONNECTACCEPT = 0x56, DVM_SETTINGSCONFIRM = 0x58, DVM_DISCONNECTCONFIRM = 0x5A,
       DVM_SPEECHBOUNCE = 0x60, DVM_PLAYERLIST = 0x61, DVM_HOSTMIGRATELEAVE = 0x62, DVM_SPEECHWITHTARGET = 0x63,
       DVM_SPEECHWITHFROM = 0x64 };
enum { DVT_PEER = 1, DVT_MIXING = 2, DVT_FORWARDING = 3, DVT_ECHO = 4 };
static const vb_u32 DV_NOHOSTORDER = 0xFFFFFFFFu;

/* ---------------------------------------------------------------- the codecs */
enum { DVC_VR12, DVC_SC06, DVC_SC03, DVC_PCM, DVC_ADPCM, DVC_GSM, DVC_TS, DVC_N };
static const struct { const char *guid, *name; vb_i32 bits; } d8v_cts[DVC_N] = {   /* (the order of dpvoice.dll) */
    { "{FE44A9FE-8ED4-48BF-9D66-1B1ADFF9FF6D}", "Voxware VR12 1.4kbit/s", 1822 },
    { "{53DEF900-7168-4633-B47F-D143916A13C7}", "Voxware SC06 6.4kbit/s", 6400 },
    { "{7D82A29B-2242-4F82-8F39-5D1153DF3E41}", "Voxware SC03 3.2kbit/s", 3200 },
    { "{8DE12FD4-7CB3-48CE-A7E8-9C47A22E8AC5}", "MS-PCM 64 kbit/s", 64000 },
    { "{699B52C1-A885-46A8-A308-97172419ADC7}", "MS-ADPCM 32.8 kbit/s", 32768 },
    { "{24768C60-5A0D-11D3-9BE4-525400D985E7}", "Microsoft GSM 6.10 13 kbit/s", 13000 },
    { "{D7954361-5A0B-11D3-9BE4-525400D985E7}", "TrueSpeech(TM) 8.6 kbit/s", 8536 },
};
static int d8v_ctidx(const QString &g)
{
    QString t = g.trimmed();
    if (!t.startsWith('{')) t = "{" + t + "}";
    for (int i = 0; i < DVC_N; i++) if (!t.compare(d8v_cts[i].guid, Qt::CaseInsensitive)) return i;
    return -1;
}
static const int D8V_RATE = 8000;
static int d8v_fsamples(int c) { return c == DVC_PCM ? 394 : c == DVC_GSM ? 640 : 500; }
static int d8v_fbytes(int c) { return c == DVC_PCM ? 394 : c == DVC_GSM ? 130 : 256; }

/* GSM 6.10 of libgsm (its own licence, permissive), the WAV49 framing of MS GSM 6.10: 65 bytes for two frames */
struct D8Gsm {
    bool ok = false;
    void *(*create)() = nullptr;
    void (*destroy)(void *) = nullptr;
    int (*option)(void *, int, int *) = nullptr;
    void (*encode)(void *, short *, unsigned char *) = nullptr;
    int (*decode)(void *, unsigned char *, short *) = nullptr;
};
static D8Gsm &d8_gsm()
{
    static D8Gsm g;
    static bool tried = false;
    if (tried) return g;
    tried = true;
#ifdef _WIN32
    HMODULE h = LoadLibraryA("libgsm.dll");
    if (!h) h = LoadLibraryA("gsm.dll");
    if (!h) return g;
    auto sym = [&](const char *n) { return (void *)GetProcAddress(h, n); };
#else
    void *h = dlopen("libgsm.so.1", RTLD_NOW);
    if (!h) h = dlopen("libgsm.so", RTLD_NOW);
    if (!h) return g;
    auto sym = [&](const char *n) { return dlsym(h, n); };
#endif
    g.create = (decltype(g.create))sym("gsm_create");
    g.destroy = (decltype(g.destroy))sym("gsm_destroy");
    g.option = (decltype(g.option))sym("gsm_option");
    g.encode = (decltype(g.encode))sym("gsm_encode");
    g.decode = (decltype(g.decode))sym("gsm_decode");
    g.ok = g.create && g.destroy && g.option && g.encode && g.decode;
    return g;
}
static bool d8v_can(int c) { return c == DVC_PCM || c == DVC_ADPCM || (c == DVC_GSM && d8_gsm().ok); }
static int d8v_wire(int c) { return d8v_can(c) ? c : DVC_ADPCM; }   /* (what a session of ours sends) */

/* MS-ADPCM, one channel: bPredictor, iDelta, iSamp1, iSamp2, then 498 samples in nibbles (the high one first) */
static const int d8_adpcm_c1[7] = { 256, 512, 0, 192, 240, 460, 392 };
static const int d8_adpcm_c2[7] = { 0, -256, 0, 64, 0, -208, -232 };
static const int d8_adpcm_ad[16] = { 230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230 };
static int d8_clamp16(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }
static void d8_adpcm_dec(const uchar *b, vb_i16 *out)
{
    int pr = b[0] > 6 ? 0 : b[0];
    int delta = (vb_i16)(b[1] | b[2] << 8);
    int s1 = (vb_i16)(b[3] | b[4] << 8), s2 = (vb_i16)(b[5] | b[6] << 8);
    int k = 0;
    out[k++] = (vb_i16)s2; out[k++] = (vb_i16)s1;
    for (int i = 7; i < 256; i++)
        for (int h = 0; h < 2; h++) {
            int n = h ? b[i] & 15 : b[i] >> 4;
            int sn = n >= 8 ? n - 16 : n;
            int p = (s1 * d8_adpcm_c1[pr] + s2 * d8_adpcm_c2[pr]) / 256;
            int v = d8_clamp16(p + sn * delta);
            s2 = s1; s1 = v;
            out[k++] = (vb_i16)v;
            delta = d8_adpcm_ad[n] * delta / 256;
            if (delta < 16) delta = 16;
        }
}
static double d8_adpcm_try(const vb_i16 *s, int pr, int delta0, uchar *b)
{
    int delta = delta0, s1 = s[1], s2 = s[0];
    double err = 0;
    b[0] = (uchar)pr; b[1] = (uchar)delta; b[2] = (uchar)(delta >> 8);
    b[3] = (uchar)s1; b[4] = (uchar)(s1 >> 8); b[5] = (uchar)s2; b[6] = (uchar)(s2 >> 8);
    for (int i = 2, o = 7; i < 500; i++) {
        int p = (s1 * d8_adpcm_c1[pr] + s2 * d8_adpcm_c2[pr]) / 256;
        int e = s[i] - p;
        int sn = (e >= 0 ? e + delta / 2 : e - delta / 2) / delta;
        if (sn > 7) sn = 7;
        if (sn < -8) sn = -8;
        int v = d8_clamp16(p + sn * delta);
        err += (double)(v - s[i]) * (v - s[i]);
        int n = sn & 15;
        if (i & 1) { b[o] |= (uchar)n; o++; } else b[o] = (uchar)(n << 4);
        s2 = s1; s1 = v;
        delta = d8_adpcm_ad[n] * delta / 256;
        if (delta < 16) delta = 16;
    }
    return err;
}
static void d8_adpcm_enc(const vb_i16 *s, uchar *out)
{
    double best = -1;
    uchar b[256];
    for (int pr = 0; pr < 7; pr++) {
        int p = (s[1] * d8_adpcm_c1[pr] + s[0] * d8_adpcm_c2[pr]) / 256;
        int d0 = std::max(16, std::abs(s[2] - p) / 4);
        double e = d8_adpcm_try(s, pr, std::min(d0, 32767), b);
        if (best < 0 || e < best) { best = e; memcpy(out, b, 256); }
    }
}
/* a codec's state for one stream (the encoder of a client, the decoder of one who speaks) */
struct D8VCodec {
    int c = -1; void *g = nullptr;
    explicit D8VCodec(int c_) : c(c_) {}
    ~D8VCodec() { if (g) d8_gsm().destroy(g); }
    D8VCodec(const D8VCodec &) = delete;
    D8VCodec &operator=(const D8VCodec &) = delete;
};
static QByteArray d8v_encode(D8VCodec &k, const vb_i16 *s)
{
    QByteArray b(d8v_fbytes(k.c), 0);
    uchar *o = (uchar *)b.data();
    if (k.c == DVC_PCM) { for (int i = 0; i < 394; i++) o[i] = (uchar)(std::min(127, (s[i] + 128) >> 8) + 128); return b; }
    if (k.c == DVC_ADPCM) { d8_adpcm_enc(s, o); return b; }
    D8Gsm &G = d8_gsm();
    if (!k.g) { k.g = G.create(); int one = 1; G.option(k.g, 4, &one); }   /* (GSM_OPT_WAV49) */
    short f[160];
    for (int pair = 0; pair < 2; pair++) {
        int zero = 0; G.option(k.g, 5, &zero);   /* (GSM_OPT_FRAME_INDEX: each 65 bytes on their own) */
        uchar *p = o + 65 * pair;
        memcpy(f, s + 320 * pair, sizeof f); G.encode(k.g, f, p);
        memcpy(f, s + 320 * pair + 160, sizeof f); G.encode(k.g, f, p + 32);
    }
    return b;
}
static bool d8v_decode(D8VCodec &k, const QByteArray &b, std::vector<vb_i16> &out)
{
    if (b.size() != d8v_fbytes(k.c)) return false;
    const uchar *p = (const uchar *)b.constData();
    out.resize(d8v_fsamples(k.c));
    if (k.c == DVC_PCM) { for (int i = 0; i < 394; i++) out[i] = (vb_i16)((p[i] - 128) << 8); return true; }
    if (k.c == DVC_ADPCM) { d8_adpcm_dec(p, out.data()); return true; }
    D8Gsm &G = d8_gsm();
    if (!G.ok) return false;
    if (!k.g) { k.g = G.create(); int one = 1; G.option(k.g, 4, &one); }
    for (int pair = 0; pair < 2; pair++) {
        int zero = 0; G.option(k.g, 5, &zero);
        uchar t[65]; memcpy(t, p + 65 * pair, 65);
        G.decode(k.g, t, (short *)&out[320 * pair]);
        G.decode(k.g, t + 33, (short *)&out[320 * pair + 160]);
    }
    return true;
}

/* ---------------------------------------------------------------- the objects */
struct D8VoiceIn {                               /* the voice of one who speaks: decoded, waiting for the output */
    std::deque<vb_i16> q; double frac = 0; qint64 last = 0; bool talking = false; int peak = 0;
    std::unique_ptr<D8VCodec> dec; int msg = -1;
};
struct D8VClient {                               /* (the server) a voice client of the session */
    vb_u32 flags = 0, hoid = DV_NOHOSTORDER;
    std::vector<vb_i32> targets;                 /* (server-controlled targeting) */
    std::deque<vb_i16> mixq; std::vector<vb_i32> mixto;   /* (mixing) what it said, to whom */
    std::unique_ptr<D8VCodec> dec, enc;
    uchar msg = 0, seq = 0; bool hearing = false;
};
struct D8Voice : DxImpl {
    vbobj sink = nullptr;
    bool server = false;
    dxif *dpif = nullptr; D8Play *dp = nullptr; /* the session (a reference) */
    QTimer *tm = nullptr;
    /* the server */
    bool session = false;
    DX8_DVSESSIONDESC sd{}; QString ct;          /* (as the program gave them) */
    int wct = DVC_ADPCM;                         /* the codec on the wire */
    std::map<vb_i32, D8VClient> cl;
    vb_u32 nexthoid = 0;
    qint64 mixat = 0;
    /* the client */
    int vst = 0;                                 /* 0 not connected, 1 connecting, 2 connected, 3 disconnecting */
    bool sync = false;                           /* (a member with DVFLAGS_SYNC waits: no message) */
    DXHR result = DX_OK;
    qint64 cstart = 0, cnext = 0;
    vb_i32 svr = 0;                              /* the voice server */
    vb_u32 stype = 0, sflags = 0, hoid = DV_NOHOSTORDER; int vct = -1;
    QString sct;                                 /* (the codec's GUID, as the server named it) */
    std::map<vb_i32, vb_u32> list;               /* the voice clients it knows: their host order */
    DX8_DVCLIENTCONFIG cc{};
    DX8_DVSOUNDDEVICECONFIG sc{}; QString play, cap;
    std::vector<vb_i32> targets;
    std::unique_ptr<DxCBuf> mic; vb_i64 rd = 0;
    std::vector<vb_i16> acc;                     /* (the microphone's samples, a frame at a time) */
    std::unique_ptr<D8VCodec> enc;
    uchar msgnum = 0, seqnum = 0;
    bool talking = false; int hang = 0, inpeak = 0; qint64 lastNotify = 0;
    std::map<vb_i32, D8VoiceIn> in;              /* (dx_mixer.m: the mixer reads them) */
    dxif *migsrv = nullptr;                      /* (the server this client became at a host migration) */
    ~D8Voice() override;
};
static std::vector<D8Voice *> d8v_all;           /* (dx_mixer.m) */
static const char *const D8_VOICE_IID = "{26AE5141-8010-46EA-861C-F9FC0F8B61D9}";
static void d8v_event(D8Voice *V, const char *name, vb_i32 a, vb_i32 b, int argc, dxif *obj = nullptr)
{
    if (!V->sink) return;
    vbobj s = V->sink;
    vbobj o = obj ? obj->owner : nullptr;
    vb_oaddref(s);
    if (o) vb_oaddref(o);
    QTimer::singleShot(0, [s, o, name, a, b, argc]() {
        vb_i32 mk = vb_mark();
        vbvar av[2] = { vb_v_l(a), o ? vb_v_obj(o) : vb_v_l(b) };
        if (!o && !strcmp(name, "hostmigrated")) av[1] = vb_v_obj(nullptr);
        d8_event_call(s, D8_VOICE_IID, name, argc, av);
        vb_release(mk);
        if (o) vb_orelease(o);
        vb_orelease(s);
    });
}

/* ---------------------------------------------------------------- the messages on the links */
static void d8v_tx(D8Play *P, vb_i32 to, const QByteArray &m)
{
    if (!P || P->state != 2) return;
    if (to == P->me) { P->vloc.push_back(m); return; }   /* (a voice object of this session: d8v_local) */
    static int trace = qEnvironmentVariableIntValue("LINBASIC_DP8_TRACE");
    if (trace) fprintf(stderr, "dpv -> #%x %s\n", (unsigned)to, m.left(24).toHex(' ').constData());
    if (D8Link *L = d8s_linkof(P, to)) d8k_send(P, L, m, false, true);
}
static QByteArray d8v_m(uchar t) { return QByteArray(1, (char)t); }
static void d8v_u8(QByteArray &m, uchar v) { m.append((char)v); }
static std::set<vb_i32> d8v_expand(D8Play *P, const std::vector<vb_i32> &to, const std::set<vb_i32> &among)
{
    std::set<vb_i32> r;
    for (vb_i32 t : to) {
        if (t == 0) { r.insert(among.begin(), among.end()); continue; }
        for (vb_i32 m : d8p_targets(P, t)) if (among.count(m)) r.insert(m);
        if (among.count(t)) r.insert(t);
    }
    return r;
}

/* ---- the server */
static std::set<vb_i32> d8v_clients(D8Voice *V) { std::set<vb_i32> r; for (auto &c : V->cl) r.insert(c.first); return r; }
static bool d8v_migrates(D8Voice *V) { return V->sd.lSessionType == DVT_PEER && !(V->sd.lFlags & 1); }
static void d8v_accept(D8Voice *V, vb_i32 from)
{
    QByteArray m = d8v_m(DVM_CONNECTACCEPT);
    d8_le(m, (vb_u32)V->sd.lSessionType); d8v_u8(m, 1); d8v_u8(m, 0); d8_le(m, 3); d8_le(m, (vb_u32)V->sd.lFlags);
    m += d8_guidbin(d8v_cts[V->wct].guid);
    d8v_tx(V->dp, from, m);
}
static void d8v_addclient(D8Voice *V, vb_i32 id, vb_u32 flags, vb_u32 hoid)
{
    D8Play *P = V->dp;
    bool fresh = !V->cl.count(id);
    D8VClient &c = V->cl[id];
    c.flags = flags;
    if (d8v_migrates(V)) {
        if (hoid != DV_NOHOSTORDER) { c.hoid = hoid; if (hoid >= V->nexthoid) V->nexthoid = hoid + 1; }
        else if (fresh || c.hoid == DV_NOHOSTORDER) c.hoid = V->nexthoid++;
    } else c.hoid = V->sd.lSessionType == DVT_PEER ? 0 : DV_NOHOSTORDER;   /* (dpvoice of XP: 0, rd63 X10) */
    if (V->sd.lSessionType == DVT_PEER) {
        QByteArray m = d8v_m(DVM_PLAYERLIST);
        d8_le(m, c.hoid); d8_le(m, (vb_u32)V->cl.size());
        for (auto &x : V->cl) { d8_le(m, (vb_u32)x.first); d8_le(m, x.second.flags); d8_le(m, x.second.hoid); }
        d8v_tx(P, id, m);
        QByteArray a = d8v_m(DVM_CREATEVOICEPLAYER);
        d8_le(a, (vb_u32)id); d8_le(a, flags); d8_le(a, c.hoid);
        for (auto &x : V->cl) d8v_tx(P, x.first, a);   /* (the new one too, after its list: rd63 X10) */
    } else {
        QByteArray a = d8v_m(DVM_CREATEVOICEPLAYER);
        d8_le(a, (vb_u32)id); d8_le(a, flags); d8_le(a, DV_NOHOSTORDER);
        d8v_tx(P, id, a);
        if (V->sd.lSessionType == DVT_MIXING) {
            c.dec.reset(new D8VCodec(V->wct)); c.enc.reset(new D8VCodec(V->wct));
        }
    }
    if (fresh) d8v_event(V, "createvoiceplayer", id, (vb_i32)flags, 2);
}
static void d8v_dropclient(D8Voice *V, vb_i32 id, bool confirm)
{
    if (!V->cl.count(id)) return;
    if (V->sd.lSessionType == DVT_PEER) {      /* (to all, the one that leaves too, then its confirmation: rd63 X10) */
        QByteArray m = d8v_m(DVM_DELETEVOICEPLAYER); d8_le(m, (vb_u32)id);
        for (auto &x : V->cl) if (x.first != id || confirm) d8v_tx(V->dp, x.first, m);
    }
    V->cl.erase(id);
    d8v_local(V->dp);                            /* (this session's clients forget it before it hears the confirmation:
                                                    speech after it makes dpvoice of XP fail, rd63 X9) */
    if (confirm) { QByteArray m = d8v_m(DVM_DISCONNECTCONFIRM); d8_le(m, 0); d8v_tx(V->dp, id, m); }   /* (+ a result) */
    d8v_event(V, "deletevoiceplayer", id, 0, 1);
}
static void d8v_srx(D8Voice *V, vb_i32 from, const QByteArray &p)
{
    D8Play *P = V->dp;
    uchar t = (uchar)p[0];
    switch (t) {
    case DVM_CONNECTREQUEST:
        if (V->session) { d8v_accept(V, from); break; }
        { QByteArray m = d8v_m(DVM_CONNECTREFUSE); d8_le(m, (vb_u32)DVERR_NOTHOSTING_); d8v_u8(m, 1); d8v_u8(m, 0); d8_le(m, 3); d8v_tx(P, from, m); }
        break;
    case DVM_SETTINGSCONFIRM:
        if (V->session && p.size() >= 9) d8v_addclient(V, from, d8_rd(p, 1), d8_rd(p, 5));
        break;
    case DVM_DISCONNECT:
        if (V->session) d8v_dropclient(V, from, true);
        break;
    case DVM_SPEECHWITHTARGET: {
        if (!V->session || !V->cl.count(from) || p.size() < 7) break;
        vb_u32 n = d8_rd(p, 3);
        if (n > 64 || 7 + 4 * (int)n > p.size()) break;
        std::vector<vb_i32> to;
        for (vb_u32 k = 0; k < n; k++) to.push_back((vb_i32)d8_rd(p, 7 + 4 * (int)k));
        QByteArray data = p.mid(7 + 4 * (int)n);
        if (V->sd.lSessionType == DVT_FORWARDING) {
            QByteArray m = d8v_m(DVM_SPEECHWITHFROM);
            m.append(p[1]); m.append(p[2]); d8_le(m, (vb_u32)from); m += data;
            for (vb_i32 id : d8v_expand(P, to, d8v_clients(V))) if (id != from) d8v_tx(P, id, m);
        } else if (V->sd.lSessionType == DVT_MIXING) {
            D8VClient &c = V->cl[from];
            std::vector<vb_i16> s;
            if (!c.dec || !d8v_decode(*c.dec, data, s)) break;
            c.mixq.insert(c.mixq.end(), s.begin(), s.end());
            while (c.mixq.size() > (size_t)D8V_RATE) c.mixq.pop_front();
            c.mixto = to;
        }
        break;
    }
    case DVM_SPEECH:
        if (V->session && V->sd.lSessionType == DVT_ECHO && V->cl.count(from) && p.size() >= 3) {
            QByteArray m = p; m[0] = (char)DVM_SPEECHBOUNCE;
            d8v_tx(P, from, m);
        }
        break;
    default: break;
    }
}
/* (mixing) a frame for each client of what the others said to it */
static void d8v_mixtick(D8Voice *V, qint64 now)
{
    int N = d8v_fsamples(V->wct);
    qint64 period = (qint64)N * 1000 / D8V_RATE;
    if (!V->mixat) V->mixat = now;
    while (now - V->mixat >= period) {
        V->mixat += period;
        std::map<vb_i32, std::vector<vb_i16>> said;
        for (auto &c : V->cl) {
            if (c.second.mixq.empty()) continue;
            std::vector<vb_i16> f(N, 0);
            for (int i = 0; i < N && !c.second.mixq.empty(); i++) { f[i] = c.second.mixq.front(); c.second.mixq.pop_front(); }
            said[c.first] = std::move(f);
        }
        std::set<vb_i32> all = d8v_clients(V);
        for (auto &r : V->cl) {
            std::vector<int> sum(N, 0); bool any = false;
            for (auto &s : said) {
                if (s.first == r.first) continue;
                std::set<vb_i32> to = d8v_expand(V->dp, V->cl[s.first].mixto, all);
                if (!to.count(r.first)) continue;
                for (int i = 0; i < N; i++) sum[i] += s.second[i];
                any = true;
            }
            D8VClient &c = r.second;
            if (!any) { c.hearing = false; continue; }
            if (!c.hearing) { c.hearing = true; c.msg++; c.seq = 0; }
            std::vector<vb_i16> f(N);
            for (int i = 0; i < N; i++) f[i] = (vb_i16)d8_clamp16(sum[i]);
            if (!c.enc) c.enc.reset(new D8VCodec(V->wct));
            QByteArray m = d8v_m(DVM_SPEECHBOUNCE);
            d8v_u8(m, c.msg); d8v_u8(m, c.seq++);
            m += d8v_encode(*c.enc, f.data());
            d8v_tx(V->dp, r.first, m);
        }
    }
}

/* ---- the client */
static void d8v_stop(D8Voice *V);
static void d8v_start(D8Voice *V);
static void d8v_play(D8Voice *V, vb_i32 from, uchar msg, const QByteArray &data)
{
    if (V->vst != 2) return;
    D8VoiceIn *I;
    std::vector<vb_i16> s;
    bool start = false;
    {
        QMutexLocker lk(&dx_mixer.m);
        I = &V->in[from];
        if (!I->dec || I->dec->c != V->vct) I->dec.reset(new D8VCodec(V->vct));
    }
    if (!d8v_decode(*I->dec, data, s)) return;
    int pk = 0;
    for (vb_i16 x : s) pk = std::max(pk, std::abs((int)x));
    {
        QMutexLocker lk(&dx_mixer.m);
        I = &V->in[from];
        I->q.insert(I->q.end(), s.begin(), s.end());
        while (I->q.size() > (size_t)D8V_RATE) I->q.pop_front();   /* (at most a second behind) */
        I->last = d8_now(); I->peak = pk * 99 / 32768;
        if (!I->talking || I->msg != msg) { start = !I->talking; I->talking = true; I->msg = msg; }
    }
    if (start) d8v_event(V, "playervoicestart", from, 0, 1);
}
static void d8v_addvoice(D8Voice *V, vb_i32 id, vb_u32 flags, vb_u32 hoid, bool event)
{
    bool fresh = !V->list.count(id);
    V->list[id] = hoid;
    if (V->dp && id == V->dp->me) flags |= 2;    /* (DVPLAYERCAPS_LOCAL: itself, rd63 X9) */
    if (fresh && event) d8v_event(V, "createvoiceplayer", id, (vb_i32)flags, 2);
}
/* the session of voice ended: dpvoice tells DeleteVoicePlayer for each voice it knew (itself too), then SessionLost
   (rd63 X9) */
static void d8v_ended(D8Voice *V);
static void d8v_sessionlost(D8Voice *V, vb_i32 code)
{
    if (V->stype == DVT_PEER) for (auto &x : V->list) d8v_event(V, "deletevoiceplayer", x.first, 0, 1);
    d8v_ended(V);
    d8v_event(V, "sessionlost", code, 0, 1);
}
static void d8v_ended(D8Voice *V)               /* (the client stops: what it played, the microphone) */
{
    V->vst = 0;
    V->list.clear();
    d8v_stop(V);
}
static void d8v_migrate(D8Voice *V);
static void d8v_crx(D8Voice *V, vb_i32 from, const QByteArray &p)
{
    D8Play *P = V->dp;
    uchar t = (uchar)p[0];
    if (!V->vst) return;
    if (t == DVM_CONNECTACCEPT) {
        if (V->vst != 1 || p.size() < 31) return;
        V->stype = d8_rd(p, 1); V->sflags = d8_rd(p, 11);
        V->sct = d8_guidtxt(p.mid(15, 16));
        V->vct = d8v_ctidx(V->sct);
        V->svr = from;
        if (!d8v_can(V->vct) || V->stype < 1 || V->stype > 4) {   /* (no answer: the server forgets it) */
            V->result = DVERR_COMPRESSIONNOTSUPPORTED_;
            d8v_ended(V);
            if (!V->sync) d8v_event(V, "connectresult", V->result, 0, 1);
            return;
        }
        V->vst = 2;
        V->hoid = DV_NOHOSTORDER;
        QByteArray m = d8v_m(DVM_SETTINGSCONFIRM);
        d8_le(m, (V->sc.lFlags & 4) ? 1 : 0); d8_le(m, DV_NOHOSTORDER);
        d8v_tx(P, from, m);
        V->enc.reset(new D8VCodec(V->vct));
        V->acc.clear(); V->msgnum = 0; V->seqnum = 0;
        V->result = DX_OK;
        d8v_start(V);
        if (!V->sync) d8v_event(V, "connectresult", DX_OK, 0, 1);
        return;
    }
    if (t == DVM_CONNECTREFUSE) {
        if (V->vst != 1) return;
        V->result = p.size() >= 5 ? (DXHR)d8_rd(p, 1) : DVERR_NOTHOSTING_;
        d8v_ended(V);
        if (!V->sync) d8v_event(V, "connectresult", V->result, 0, 1);
        return;
    }
    if (V->vst < 2) return;
    bool fromsvr = from == V->svr;
    switch (t) {
    case DVM_PLAYERLIST: {
        if (!fromsvr || p.size() < 9) break;
        vb_u32 n = d8_rd(p, 5);
        if (n > 0x52 || 9 + 12 * (int)n > p.size()) break;
        V->hoid = d8_rd(p, 1);
        for (vb_u32 k = 0; k < n; k++) {
            int o = 9 + 12 * (int)k;
            d8v_addvoice(V, (vb_i32)d8_rd(p, o), d8_rd(p, o + 4), d8_rd(p, o + 8), true);
        }
        break;
    }
    case DVM_CREATEVOICEPLAYER:
        if (!fromsvr || p.size() < 13) break;
        /* (mixing, forwarding, echo: the Add of itself only says it may speak: dpvoice tells nothing, rd63 X7) */
        d8v_addvoice(V, (vb_i32)d8_rd(p, 1), d8_rd(p, 5), d8_rd(p, 9), V->stype == DVT_PEER || (vb_i32)d8_rd(p, 1) != P->me);
        break;
    case DVM_DELETEVOICEPLAYER: {
        if (!fromsvr || p.size() < 5) break;
        vb_i32 id = (vb_i32)d8_rd(p, 1);
        if (V->list.erase(id)) {
            { QMutexLocker lk(&dx_mixer.m); V->in.erase(id); }
            d8v_event(V, "deletevoiceplayer", id, 0, 1);
        }
        break;
    }
    case DVM_SESSIONLOST:
        if (!fromsvr) break;
        d8v_sessionlost(V, p.size() >= 5 ? (vb_i32)d8_rd(p, 1) : (vb_i32)DVERR_SESSIONLOST_);
        break;
    case DVM_DISCONNECTCONFIRM:
        if (!fromsvr || V->vst != 3) break;
        /* (peer: DeleteVoicePlayer for each voice still known, then DisconnectResult: rd63 X9 on XP) */
        if (V->stype == DVT_PEER) for (auto &x : V->list) d8v_event(V, "deletevoiceplayer", x.first, 0, 1);
        d8v_ended(V);
        if (!V->sync) d8v_event(V, "disconnectresult", DX_OK, 0, 1);
        break;
    case DVM_SETTARGETS: {
        if (!fromsvr || !(V->sflags & 2) || p.size() < 5) break;
        vb_u32 n = d8_rd(p, 1);
        if (n > 64 || 5 + 4 * (int)n > p.size()) break;
        V->targets.clear();
        for (vb_u32 k = 0; k < n; k++) V->targets.push_back((vb_i32)d8_rd(p, 5 + 4 * (int)k));
        break;
    }
    case DVM_SPEECH:
        if (V->stype == DVT_PEER && V->list.count(from) && p.size() > 3) d8v_play(V, from, (uchar)p[1], p.mid(3));
        break;
    case DVM_SPEECHBOUNCE:
        if ((V->stype == DVT_MIXING || V->stype == DVT_ECHO) && fromsvr && p.size() > 3)
            d8v_play(V, V->stype == DVT_ECHO ? P->me : from, (uchar)p[1], p.mid(3));
        break;
    case DVM_SPEECHWITHFROM: {
        if (V->stype != DVT_FORWARDING || !fromsvr || p.size() <= 7) break;
        vb_i32 src = (vb_i32)d8_rd(p, 3);
        d8v_addvoice(V, src, 0, DV_NOHOSTORDER, false);   /* (forwarding: dpvoice tells no CreateVoicePlayer, rd63 X11) */
        d8v_play(V, src, (uchar)p[1], p.mid(7));
        break;
    }
    case DVM_HOSTMIGRATELEAVE:
        if (fromsvr && V->stype == DVT_PEER && !(V->sflags & 1)) { V->list.erase(from); d8v_migrate(V); }
        break;
    case DVM_HOSTMIGRATED:
        if (V->stype != DVT_PEER) break;
        if (from != V->svr && from != P->me) {   /* (the elected one: the one that tells) */
            V->svr = from;
        }
        {
            QByteArray m = d8v_m(DVM_SETTINGSCONFIRM);
            d8_le(m, (V->sc.lFlags & 4) ? 1 : 0); d8_le(m, V->hoid);
            d8v_tx(P, from, m);
        }
        if (from != P->me) d8v_event(V, "hostmigrated", from, 0, 2);
        break;
    default: break;
    }
}
/* the voice server left a peer session that migrates: the client with the lowest host order makes the new one */
static void d8v_migrate(D8Voice *V)
{
    D8Play *P = V->dp;
    vb_i32 best = P->me; vb_u32 bo = V->hoid;
    for (auto &x : V->list) if (x.first != V->svr && x.second < bo) { best = x.first; bo = x.second; }
    V->list.erase(V->svr);
    { QMutexLocker lk(&dx_mixer.m); V->in.erase(V->svr); }
    if (bo == DV_NOHOSTORDER) { d8v_sessionlost(V, (vb_i32)DVERR_SESSIONLOST_); return; }   /* (no one can) */
    V->svr = best;
    if (best != P->me) return;                   /* (the Host Migration Complete of the new server comes) */
    D8Voice *S = new D8Voice;
    dxif *nv = dx8_new("DirectPlayVoiceServer8", S);
    if (!nv) return;
    S->server = true;
    S->dp = P; S->dpif = V->dpif; dx_keep(S->dpif); P->voices.push_back(S);
    { QMutexLocker lk(&dx_mixer.m); d8v_all.push_back(S); }
    S->sd.lSessionType = DVT_PEER; S->sd.lFlags = (vb_i32)V->sflags; S->ct = V->sct; S->wct = V->vct;
    S->session = true;
    vb_u32 top = 0;
    for (auto &x : V->list) { D8VClient &c = S->cl[x.first]; c.hoid = x.second; if (x.second != DV_NOHOSTORDER) top = std::max(top, x.second); }
    S->cl[P->me].hoid = V->hoid;
    top = std::max(top, V->hoid);
    S->nexthoid = top + 255;
    d8v_start(S);
    for (auto &x : S->cl) d8v_tx(P, x.first, d8v_m(DVM_HOSTMIGRATED));
    dx_drop(&V->migsrv);
    V->migsrv = nv;                              /* (the client keeps it; the program gets it with HostMigrated) */
    d8v_event(V, "hostmigrated", P->me, 0, 2, nv);
}
/* every voice message that came: to the objects of this session (a server takes some, a client the others) */
static void d8v_rx(D8Play *P, vb_i32 from, const QByteArray &p)
{
    if (p.isEmpty()) return;
    std::vector<D8Voice *> vs = P->voices;
    for (D8Voice *V : vs) {
        if (std::find(P->voices.begin(), P->voices.end(), V) == P->voices.end()) continue;
        if (V->server) d8v_srx(V, from, p); else d8v_crx(V, from, p);
    }
}
static void d8v_local(D8Play *P)                /* (the messages of this session's objects to each other) */
{
    while (!P->vloc.empty() && P->state == 2) {
        QByteArray m = P->vloc.front(); P->vloc.pop_front();
        d8v_rx(P, P->me, m);
    }
    if (P->state != 2) P->vloc.clear();
}
static void d8s_voice(D8Play *P, D8Link *L, const QByteArray &p)
{
    if (P->state != 2) return;
    vb_i32 from = L->player ? L->player : (L == P->hl ? P->hostid : 0);
    if (!from) return;
    static int trace = qEnvironmentVariableIntValue("LINBASIC_DP8_TRACE");
    if (trace) fprintf(stderr, "dpv <- #%x %s\n", (unsigned)from, p.left(48).toHex(' ').constData());
    d8v_rx(P, from, p);
}
/* a player left the game: its voice too (the server tells the others); the voice server: a migration or the end */
static void d8v_gone(D8Play *P, vb_i32 id)
{
    if (id == P->me) return;
    std::vector<D8Voice *> vs = P->voices;
    for (D8Voice *V : vs) {
        if (V->server) { if (V->session) d8v_dropclient(V, id, false); continue; }
        if (V->vst < 2) continue;
        if (id == V->svr && id != P->me) {
            if (V->stype == DVT_PEER && !(V->sflags & 1)) d8v_migrate(V);
            else d8v_sessionlost(V, (vb_i32)DVERR_SESSIONLOST_);
            continue;
        }
        if (V->list.erase(id)) {
            { QMutexLocker lk(&dx_mixer.m); V->in.erase(id); }
            if (V->stype == DVT_PEER) d8v_event(V, "deletevoiceplayer", id, 0, 1);
        }
    }
}
static void d8v_lost(D8Play *P)                 /* (the game session ended) */
{
    std::vector<D8Voice *> vs = P->voices;
    for (D8Voice *V : vs) {
        if (V->server) { if (V->session) { V->session = false; V->cl.clear(); d8v_stop(V); } continue; }
        if (!V->vst) continue;
        d8v_sessionlost(V, (vb_i32)DVERR_SESSIONLOST_);
    }
}

/* ---------------------------------------------------------------- the sound: what the others say, the microphone */
static void d8v_mix(float *out, int n)          /* (dx_mix, under the lock of the mixer) */
{
    double step = (double)D8V_RATE / DX_OUT_RATE;
    for (D8Voice *V : d8v_all) {
        if (V->vst != 2 || (V->cc.lFlags & 2)) continue;   /* (DVCLIENTCONFIG_PLAYBACKMUTE) */
        float g = V->cc.lPlaybackVolume < 0 ? dx_db(V->cc.lPlaybackVolume) : 1.0f;
        for (auto &kv : V->in) {
            D8VoiceIn &I = kv.second;
            for (int i = 0; i < n && !I.q.empty(); i++) {
                float a = I.q[0] / 32768.0f, b = I.q.size() > 1 ? I.q[1] / 32768.0f : a;
                float v = (float)(a + (b - a) * I.frac) * g;
                out[2 * i] += v; out[2 * i + 1] += v;
                I.frac += step;
                while (I.frac >= 1 && !I.q.empty()) { I.q.pop_front(); I.frac -= 1; }
            }
        }
    }
}
static void d8v_speak(D8Voice *V, const vb_i16 *f)   /* one frame of the microphone, to its targets */
{
    D8Play *P = V->dp;
    if (!P || V->targets.empty()) return;
    QByteArray data = d8v_encode(*V->enc, f);
    if (V->stype == DVT_PEER) {
        std::set<vb_i32> among;
        for (auto &x : V->list) if (x.first != P->me) among.insert(x.first);
        QByteArray m = d8v_m(DVM_SPEECH);
        d8v_u8(m, V->msgnum); d8v_u8(m, V->seqnum); m += data;
        for (vb_i32 id : d8v_expand(P, V->targets, among)) if (id != P->me) d8v_tx(P, id, m);
    } else if (V->stype == DVT_ECHO) {
        QByteArray m = d8v_m(DVM_SPEECH);
        d8v_u8(m, V->msgnum); d8v_u8(m, V->seqnum); m += data;
        d8v_tx(P, V->svr, m);
    } else {
        QByteArray m = d8v_m(DVM_SPEECHWITHTARGET);
        d8v_u8(m, V->msgnum); d8v_u8(m, V->seqnum);
        d8_le(m, (vb_u32)V->targets.size());
        for (vb_i32 id : V->targets) d8_le(m, (vb_u32)id);
        m += data;
        d8v_tx(P, V->svr, m);
    }
    V->seqnum++;
}
/* every 20 ms: the connection's retries, the microphone (its level, the activation, the frames), the voices that
   stopped, the levels; the server's mixing */
static void d8v_tick(D8Voice *V)
{
    qint64 now = d8_now();
    D8Play *P = V->dp;
    if (V->server) { if (V->session && V->sd.lSessionType == DVT_MIXING && P) d8v_mixtick(V, now); return; }
    if (V->vst == 1) {                           /* (Connection Retry Timer 1250 ms, Connection Request Timer 30 s) */
        if (now - V->cstart >= 30000) {
            V->result = DVERR_TIMEOUT_;
            d8v_ended(V);
            if (!V->sync) d8v_event(V, "connectresult", V->result, 0, 1);
            return;
        }
        if (now >= V->cnext && P && P->state == 2) {
            V->cnext = now + 1250;
            QByteArray m = d8v_m(DVM_CONNECTREQUEST);
            d8v_u8(m, 1); d8v_u8(m, 0); d8_le(m, 3);
            if (P->kind == 0) { for (auto &x : P->pl) d8v_tx(P, x.id, m); }
            else d8v_tx(P, P->kind == 1 ? P->hostid : P->me, m);
        }
        return;
    }
    if (V->vst == 3) {                           /* (no confirmation: done after a while) */
        if (now - V->cstart >= 5000) {
            d8v_ended(V);
            if (!V->sync) d8v_event(V, "disconnectresult", DX_OK, 0, 1);
        }
        return;
    }
    if (V->vst != 2) return;
    if (DxCBuf *m = V->mic.get()) {
        if (!m->live) {                          /* (the WAV of LINBASIC_DX_SOUND_IN again and again) */
            if (!m->src.isEmpty() && m->srcpos >= m->src.size()) m->srcpos = 0;
            m->advance();
        }
        {
            QMutexLocker lk(&m->m);
            vb_i64 sz = (vb_i64)m->data.size();
            if (m->pos - V->rd > sz) V->rd = m->pos - sz;
            for (; V->rd + 1 < m->pos; V->rd += 2) {
                vb_i64 q = V->rd % sz;
                V->acc.push_back((vb_i16)(m->data[(size_t)q] | m->data[(size_t)((q + 1) % sz)] << 8));
            }
        }
        int N = d8v_fsamples(V->vct);
        size_t k = 0;
        for (; k + N <= V->acc.size(); k += N) {
            const vb_i16 *f = &V->acc[k];
            int pk = 0;
            for (int i = 0; i < N; i++) pk = std::max(pk, std::abs((int)f[i]));
            V->inpeak = pk * 99 / 32768;
            bool mute = V->cc.lFlags & 1;        /* (DVCLIENTCONFIG_RECORDMUTE) */
            bool send;
            if (V->cc.lFlags & (4 | 0x20)) {     /* (voice activated: MANUAL by the threshold, AUTO) */
                vb_i32 th = (V->cc.lFlags & 4) && V->cc.lThreshold >= 0 && V->cc.lThreshold <= 99 ? V->cc.lThreshold : 20;
                bool loud = !mute && V->inpeak > th;
                if (loud) V->hang = 400 / std::max(1, N * 1000 / D8V_RATE); else if (V->hang > 0) V->hang--;
                send = loud || V->hang > 0;
            } else send = !mute;                 /* (push to talk: RECORDMUTE says when) */
            if (send && !V->talking) { V->talking = true; V->msgnum++; V->seqnum = 0; d8v_event(V, "recordstart", V->inpeak, 0, 1); }
            if (!send && V->talking) { V->talking = false; d8v_event(V, "recordstop", V->inpeak, 0, 1); }
            if (send) d8v_speak(V, f);
        }
        V->acc.erase(V->acc.begin(), V->acc.begin() + (long)k);
    }
    std::vector<vb_i32> stopped;
    int outpk = 0;
    {
        QMutexLocker lk(&dx_mixer.m);
        for (auto &kv : V->in) {
            if (kv.second.talking && now - kv.second.last > 300) {   /* (no frame for a while: the burst ended) */
                kv.second.talking = false; stopped.push_back(kv.first); }
            if (kv.second.talking) outpk = std::max(outpk, kv.second.peak);
        }
    }
    for (vb_i32 id : stopped) d8v_event(V, "playervoicestop", id, 0, 1);
    if (V->cc.lNotifyPeriod > 0 && now - V->lastNotify >= V->cc.lNotifyPeriod) {
        V->lastNotify = now;
        d8v_event(V, "inputlevel", V->inpeak, V->cc.lRecordVolume, 2);
        d8v_event(V, "outputlevel", outpk, V->cc.lPlaybackVolume, 2);
    }
}
static void d8v_stop(D8Voice *V)
{
    if (V->tm) { V->tm->stop(); V->tm->deleteLater(); V->tm = nullptr; }
    V->mic.reset();
    V->acc.clear();
    V->talking = false;
    QMutexLocker lk(&dx_mixer.m);
    V->in.clear();
}
D8Voice::~D8Voice()
{
    d8v_stop(this);
    {
        QMutexLocker lk(&dx_mixer.m);
        d8v_all.erase(std::remove(d8v_all.begin(), d8v_all.end(), this), d8v_all.end());
    }
    if (dp) dp->voices.erase(std::remove(dp->voices.begin(), dp->voices.end(), this), dp->voices.end());
    dx_drop(&migsrv);
    dx_drop(&dpif);
    if (sink) { vbobj s = sink; sink = nullptr; vb_orelease(s); }
}
static void d8v_detach(D8Play *P)               /* (the session goes: its voices are left without it) */
{
    for (D8Voice *V : P->voices) { V->dp = nullptr; V->vst = 0; V->session = false; d8v_stop(V); }
    P->voices.clear();
}
static void d8v_init(D8Voice *V, dxif *dp)
{
    if (V->dp) V->dp->voices.erase(std::remove(V->dp->voices.begin(), V->dp->voices.end(), V), V->dp->voices.end());
    dx_drop(&V->dpif);
    V->dp = dp ? d8_play(dp) : nullptr;
    if (V->dp) { V->dpif = dp; dx_keep(dp); V->dp->voices.push_back(V); }
    QMutexLocker lk(&dx_mixer.m);
    if (std::find(d8v_all.begin(), d8v_all.end(), V) == d8v_all.end()) d8v_all.push_back(V);
    dx_voice_mix = d8v_mix;
}
/* the timer; a client: the output and the microphone at 8000 Hz, 16 bits, mono (a WAV of that format for
   LINBASIC_DX_SOUND_IN); half duplex (DVSOUNDCONFIG_HALFDUPLEX): no microphone */
static void d8v_start(D8Voice *V)
{
    if (!V->tm) {
        V->tm = new QTimer;
        V->tm->setInterval(20);
        QObject::connect(V->tm, &QTimer::timeout, [V]() { d8v_tick(V); });
        V->tm->start();
    }
    if (V->server || V->vst != 2) return;
    dx_mixer_start();
    if (V->mic || (V->sc.lFlags & 4)) return;
    DxCBuf *b = new DxCBuf;
    memset(&b->fmt, 0, sizeof b->fmt);
    b->fmt.nFormatTag = 1; b->fmt.nChannels = 1; b->fmt.lSamplesPerSec = D8V_RATE; b->fmt.nBitsPerSample = 16;
    b->fmt.nBlockAlign = 2; b->fmt.lAvgBytesPerSec = 2 * D8V_RATE;
    b->data.assign(2 * D8V_RATE, 0);
    QByteArray env = qgetenv("LINBASIC_DX_SOUND_IN");
    if (env.startsWith("file:")) {
        QFile f(QString::fromLocal8Bit(env.mid(5)));
        DX_WAVEFORMATEX w;
        if (f.open(QIODevice::ReadOnly)) dx_wav_read(f.readAll(), &w, &b->src);
    }
    b->loop = true; b->run = true; b->clk.start(); b->pos = 0;
    if (b->src.isEmpty() && qgetenv("LINBASIC_DX_SOUND") != "none") b->live = b->start_live();
    V->mic.reset(b);
    V->rd = 0;
}

/* ---------------------------------------------------------------- the members */
static D8Voice *d8_voice(dxif *p) { return dx_impl<D8Voice>(p); }
#define DPVOICE(self) D8Voice *V = d8_voice(self); if (!V) return DXE_INVALIDARG
DXM8(IDirectX8, DirectPlayVoiceClientCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx8_new("DirectPlayVoiceClient8", new D8Voice); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(IDirectX8, DirectPlayVoiceServerCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx8_new("DirectPlayVoiceServer8", new D8Voice); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(IDirectX8, DirectPlayVoiceTestCreate)(dxif *self, dxif **ret) { (void)self; *ret = dx8_new("DirectPlayVoiceTest8", new D8Voice); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(DirectPlayVoiceTest8, CheckAudioSetup)(dxif *self, vb_wchar *p, vb_wchar *c, vb_i32 h, vb_i32 f, vb_i32 *r)
{ (void)self; (void)p; (void)c; (void)h; (void)f; if (r) *r = 0; return DX_OK; }
static DXHR d8v_notify(dxif *self, dxif *ev)
{
    DPVOICE(self);
    if (V->sink) { vbobj s = V->sink; V->sink = nullptr; vb_orelease(s); }
    if (ev && ev->owner) { vb_oaddref(ev->owner); V->sink = ev->owner; }
    return DX_OK;
}
static DXHR d8v_unregister(dxif *self)
{
    DPVOICE(self);
    if (V->sink) { vbobj s = V->sink; V->sink = nullptr; vb_orelease(s); }
    return DX_OK;
}
static DXHR d8v_caps(DX8_DVCAPS *c) { c->lSize = 8; c->lFlags = 0; return DX_OK; }
static DXHR d8v_ctcount(vb_i32 *n) { *n = DVC_N; return DX_OK; }
static DXHR d8v_ct(vb_i32 i, DX8_DVCOMPRESSIONINFO *d)
{
    if (i < 0 || i > DVC_N) return DXE_INVALIDARG;
    if (i == 0) {                                /* (dpvoice: no error, GUID_NULL and what was on its stack, rd64) */
        d->lSize = 0; d->lFlags = 0; d->lMaxBitsPerSecond = 0;
        d8_ws(&d->guidType, "{00000000-0000-0000-0000-000000000000}");
        d8_ws(&d->strName, QString()); d8_ws(&d->strDescription, QString());
        return DX_OK;
    }
    d->lSize = 0; d->lFlags = 0; d->lMaxBitsPerSecond = d8v_cts[i - 1].bits;
    d8_ws(&d->guidType, d8v_cts[i - 1].guid);
    d8_ws(&d->strName, d8v_cts[i - 1].name);
    d8_ws(&d->strDescription, QString());
    return DX_OK;
}
static bool d8v_ids(vbvar *ids, std::vector<vb_i32> &out)
{
    out.clear();
    if (ids && (ids->vt & VT_ARRAY) && ids->u.a && ids->u.a->data && ids->u.a->esz == 4)
        for (vb_i32 i = 0; i < ids->u.a->n; i++) out.push_back(((vb_i32 *)ids->u.a->data)[i]);
    return true;
}
/* the targets of SetTransmitTargets: DVID_ALLPLAYERS alone, no twice the same, players or groups but not itself
   (dpvoice of XP, rd64: [12345, 0] E_INVALIDARG, [itself] DVERR_INVALIDTARGET) */
static DXHR d8v_checktargets(D8Play *P, const std::vector<vb_i32> &t, vb_i32 self)
{
    if (t.size() > 64) return DVERR_INVALIDPARAM_;
    std::set<vb_i32> seen;
    for (vb_i32 id : t) {
        if ((id == 0 && t.size() > 1) || !seen.insert(id).second) return DVERR_INVALIDPARAM_;
    }
    for (vb_i32 id : t) {
        if (id == 0) continue;
        if (id == self) return DVERR_INVALIDTARGET_;
        if (P && P->kind != 1 && !d8p_player(P, id) && !d8p_group(P, id)) return DVERR_INVALIDTARGET_;
    }
    return DX_OK;
}
static DXHR d8v_retids(const std::vector<vb_i32> &ids, vbvar *r)
{
    if (!r) return DXE_INVALIDARG;
    vbarr a = { 0 };
    if (!ids.empty()) {
        vb_adim(&a, 4, VBA_PLAIN, 0, 1, 0, (vb_i32)ids.size() - 1);
        memcpy(a.data, ids.data(), ids.size() * 4);
    }
    vb_vset(r, vb_v_arr(&a, VT_I4));
    vb_afree(&a);
    return DX_OK;
}
template <class F> static void d8v_waitfor(D8Voice *V, F done, int ms)
{
    qint64 end = d8_now() + ms;
    while (!done() && d8_now() < end) {
        if (D8Play *P = V->dp) { d8p_io(P); d8e_tick(P); d8v_local(P); if (!P->q.empty()) d8p_flush(P); }
        d8v_tick(V);
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QThread::msleep(2);
    }
}

/* the client */
DXM8(DirectPlayVoiceClient8, Initialize)(dxif *self, dxif *dp, vb_i32 f) { (void)f; DPVOICE(self); d8v_init(V, dp); return DX_OK; }
DXM8(DirectPlayVoiceClient8, Connect)(dxif *self, DX8_DVSOUNDDEVICECONFIG *s, DX8_DVCLIENTCONFIG *c, vb_i32 f)
{
    DPVOICE(self);
    if (!V->dp) return DVERR_NOTINITIALIZED_;
    if (V->vst == 1 || V->vst == 2) return DVERR_CONNECTED_;   /* (a second Connect at once: rd64 "c connect2") */
    if (V->vst == 3) return DVERR_CONNECTABORTING_;
    if (s) { V->sc = *s; V->play = d8_rs(s->guidPlaybackDevice); V->cap = d8_rs(s->guidCaptureDevice); }
    if (c) V->cc = *c;
    V->vst = 1; V->cstart = d8_now(); V->cnext = 0; V->svr = 0; V->list.clear(); V->result = DX_OK;
    V->targets.clear();                          /* (each connection starts with none: [MC-DPLVP] 3.1.3, rd64) */
    V->sync = f & 1;
    d8v_start(V);
    d8v_tick(V);
    if (!V->sync) return DX_OK;
    d8v_waitfor(V, [V]() { return V->vst != 1; }, 31000);
    V->sync = false;
    return V->vst == 2 ? DX_OK : V->result;
}
DXM8(DirectPlayVoiceClient8, Disconnect)(dxif *self, vb_i32 f)
{
    DPVOICE(self);
    if (!V->dp) return DVERR_NOTINITIALIZED_;
    if (V->vst == 0) return DVERR_NOTCONNECTED_;
    if (V->vst == 3) return DVERR_ALREADYPENDING_;
    if (V->vst == 1) {                           /* (still connecting: it stops) */
        d8v_ended(V);
        if (!(f & 1)) d8v_event(V, "connectresult", DVERR_CONNECTABORTED_, 0, 1);
        return DX_OK;
    }
    if (V->talking) { V->talking = false; d8v_event(V, "recordstop", V->inpeak, 0, 1); }
    V->mic.reset();
    V->vst = 3; V->cstart = d8_now();
    d8v_tx(V->dp, V->svr, d8v_m(DVM_DISCONNECT));
    if (!(f & 1)) return DX_OK;
    V->sync = true;
    d8v_waitfor(V, [V]() { return V->vst != 3; }, 5000);
    if (V->vst == 3) d8v_ended(V);
    V->sync = false;
    return DX_OK;
}
DXM8(DirectPlayVoiceClient8, GetSessionDesc)(dxif *self, DX8_DVSESSIONDESC *d)
{
    DPVOICE(self);
    if (!V->dp) return DVERR_NOTINITIALIZED_;
    if (V->vst != 2) return DVERR_NOTCONNECTED_;
    d->lSize = 0; d->lFlags = (vb_i32)V->sflags; d->lSessionType = (vb_i32)V->stype; d->lBufferQuality = 0; d->lBufferAggressiveness = 0;
    d8_ws(&d->guidCT, V->sct);
    return DX_OK;
}
DXM8(DirectPlayVoiceClient8, GetClientConfig)(dxif *self, DX8_DVCLIENTCONFIG *c) { DPVOICE(self); *c = V->cc; return DX_OK; }
DXM8(DirectPlayVoiceClient8, SetClientConfig)(dxif *self, DX8_DVCLIENTCONFIG *c) { DPVOICE(self); if (c) V->cc = *c; return DX_OK; }
DXM8(DirectPlayVoiceClient8, GetCaps)(dxif *self, DX8_DVCAPS *c) { (void)self; return d8v_caps(c); }
DXM8(DirectPlayVoiceClient8, GetCompressionTypeCount)(dxif *self, vb_i32 *n) { (void)self; return d8v_ctcount(n); }
DXM8(DirectPlayVoiceClient8, GetCompressionType)(dxif *self, vb_i32 i, DX8_DVCOMPRESSIONINFO *d, vb_i32 f) { (void)self; (void)f; return d8v_ct(i, d); }
DXM8(DirectPlayVoiceClient8, SetTransmitTargets)(dxif *self, vbvar *ids, vb_i32 f)
{
    (void)f; DPVOICE(self);
    if (V->vst == 2 && (V->sflags & 2)) return DVERR_NOTALLOWED_;
    std::vector<vb_i32> t;
    d8v_ids(ids, t);
    if (DXHR h = d8v_checktargets(V->dp, t, V->dp ? V->dp->me : 0)) return h;
    V->targets = t;
    return DX_OK;
}
DXM8(DirectPlayVoiceClient8, GetTransmitTargets)(dxif *self, vb_i32 f, vbvar *r) { (void)f; DPVOICE(self); return d8v_retids(V->targets, r); }
DXM8(DirectPlayVoiceClient8, SetCurrentSoundDevices)(dxif *self, dxif *ds, dxif *dc) { (void)self; (void)ds; (void)dc; return DX_OK; }
DXM8(DirectPlayVoiceClient8, GetSoundDevices)(dxif *self, dxif *ds, dxif *dc) { (void)self; (void)ds; (void)dc; return DX_OK; }
DXM8(DirectPlayVoiceClient8, GetSoundDeviceConfig)(dxif *self, DX8_DVSOUNDDEVICECONFIG *s)
{
    DPVOICE(self);
    s->lSize = V->sc.lSize; s->lFlags = V->sc.lFlags; s->hwndAppWindow = V->sc.hwndAppWindow;
    s->lMainBufferFlags = V->sc.lMainBufferFlags; s->lMainBufferPriority = V->sc.lMainBufferPriority;
    d8_ws(&s->guidPlaybackDevice, V->play); d8_ws(&s->guidCaptureDevice, V->cap);
    return DX_OK;
}
DXM8(DirectPlayVoiceClient8, StartClientNotification)(dxif *self, dxif *ev) { return d8v_notify(self, ev); }
DXM8(DirectPlayVoiceClient8, UnRegisterMessageHandler)(dxif *self) { return d8v_unregister(self); }

/* the server */
DXM8(DirectPlayVoiceServer8, Initialize)(dxif *self, dxif *dp, vb_i32 f) { (void)f; DPVOICE(self); V->server = true; d8v_init(V, dp); return DX_OK; }
DXM8(DirectPlayVoiceServer8, StartSession)(dxif *self, DX8_DVSESSIONDESC *d, vb_i32 f)
{
    (void)f; DPVOICE(self);
    if (!V->dp) return DVERR_NOTINITIALIZED_;
    if (V->session) return DVERR_HOSTING_;
    if (!d) return DVERR_INVALIDPARAM_;
    QString ct = d8_rs(d->guidCT);
    int c = d8v_ctidx(ct);
    if (c < 0) return DVERR_COMPRESSIONNOTSUPPORTED_;
    if (d->lSessionType < 1 || d->lSessionType > 4) return DVERR_INVALIDPARAM_;
    V->sd = *d; V->ct = d8v_cts[c].guid;
    if (!V->sd.lBufferQuality) V->sd.lBufferQuality = 15;   /* (DVBUFFERQUALITY_DEFAULT: what dpvoice gives back, rd63 X6) */
    if (!V->sd.lBufferAggressiveness) V->sd.lBufferAggressiveness = 15;
    V->wct = d8v_wire(c);
    V->session = true; V->cl.clear(); V->nexthoid = 0; V->mixat = 0;
    d8v_start(V);
    return DX_OK;
}
DXM8(DirectPlayVoiceServer8, StopSession)(dxif *self, vb_i32 f)
{
    DPVOICE(self);
    if (!V->dp) return DVERR_NOTINITIALIZED_;
    if (!V->session) return DVERR_NOTHOSTING_;
    bool mig = d8v_migrates(V) && !(f & 8);      /* (DVFLAGS_NOHOSTMIGRATE) */
    QByteArray m;
    if (mig) m = d8v_m(DVM_HOSTMIGRATELEAVE);
    else { m = d8v_m(DVM_SESSIONLOST); d8_le(m, (vb_u32)DVERR_SESSIONLOST_); }
    if (V->dp) for (auto &c : V->cl) d8v_tx(V->dp, c.first, m);
    V->session = false; V->cl.clear();
    d8v_stop(V);
    return DX_OK;
}
DXM8(DirectPlayVoiceServer8, GetSessionDesc)(dxif *self, DX8_DVSESSIONDESC *d)
{
    DPVOICE(self);
    if (!V->dp) return DVERR_NOTINITIALIZED_;
    if (!V->session) return DVERR_NOTHOSTING_;
    d->lSize = 0; d->lFlags = V->sd.lFlags; d->lSessionType = V->sd.lSessionType;
    d->lBufferQuality = V->sd.lBufferQuality; d->lBufferAggressiveness = V->sd.lBufferAggressiveness;
    d8_ws(&d->guidCT, V->ct);
    return DX_OK;
}
DXM8(DirectPlayVoiceServer8, SetSessionDesc)(dxif *self, DX8_DVSESSIONDESC *d)
{
    DPVOICE(self);
    if (!V->session) return DVERR_NOTHOSTING_;
    if (d) { V->sd.lBufferQuality = d->lBufferQuality ? d->lBufferQuality : 15; V->sd.lBufferAggressiveness = d->lBufferAggressiveness ? d->lBufferAggressiveness : 15; }
    return DX_OK;
}
DXM8(DirectPlayVoiceServer8, GetCaps)(dxif *self, DX8_DVCAPS *c) { (void)self; return d8v_caps(c); }
DXM8(DirectPlayVoiceServer8, GetCompressionTypeCount)(dxif *self, vb_i32 *n) { (void)self; return d8v_ctcount(n); }
DXM8(DirectPlayVoiceServer8, GetCompressionType)(dxif *self, vb_i32 i, DX8_DVCOMPRESSIONINFO *d, vb_i32 f) { (void)self; (void)f; return d8v_ct(i, d); }
DXM8(DirectPlayVoiceServer8, SetTransmitTargets)(dxif *self, vb_i32 src, vbvar *ids, vb_i32 f)
{
    (void)f; DPVOICE(self);
    if (!V->session) return DVERR_NOTHOSTING_;
    if (!(V->sd.lFlags & 2)) return DVERR_NOTALLOWED_;
    if (!V->cl.count(src)) return DVERR_INVALIDPLAYER_;
    std::vector<vb_i32> t;
    d8v_ids(ids, t);
    if (DXHR h = d8v_checktargets(V->dp, t, src)) return h;
    V->cl[src].targets = t;
    QByteArray m = d8v_m(DVM_SETTARGETS);
    d8_le(m, (vb_u32)t.size());
    for (vb_i32 id : t) d8_le(m, (vb_u32)id);
    d8v_tx(V->dp, src, m);
    return DX_OK;
}
DXM8(DirectPlayVoiceServer8, GetTransmitTargets)(dxif *self, vb_i32 src, vb_i32 f, vbvar *r)
{
    (void)f; DPVOICE(self);
    if (!V->session) return DVERR_NOTHOSTING_;
    if (!(V->sd.lFlags & 2)) return DVERR_NOTALLOWED_;
    if (!V->cl.count(src)) return DVERR_INVALIDPLAYER_;
    return d8v_retids(V->cl[src].targets, r);
}
DXM8(DirectPlayVoiceServer8, StartServerNotification)(dxif *self, dxif *ev) { return d8v_notify(self, ev); }
DXM8(DirectPlayVoiceServer8, UnRegisterMessageHandler)(dxif *self) { return d8v_unregister(self); }
