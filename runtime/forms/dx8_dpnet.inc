/* dx8_dpnet.inc - DirectPlay 8 on the wire, as Microsoft's dpnet.dll speaks it (Phase 20.7): [MC-DPL8R] Reliable
 * (frames of UDP: the CFRAMEs CONNECT, CONNECTED, HARD_DISCONNECT, SACK; the DFRAMEs with their sequence numbers,
 * acknowledgements, retries, big messages in pieces, coalesced payloads, KeepAlives), [MC-DPLHP] the enumerations
 * (EnumQuery, EnumResponse; the port 6073 of DPNSVR) and [MC-DPL8CS] the session (the name table, the connection of
 * a player: CONNECT_INFO, SEND_CONNECT_INFO, ACK_CONNECT_INFO, ADD_PLAYER, INSTRUCT_CONNECT, SEND_PLAYER_DPNID; the
 * data; the information of the players; the groups; DESTROY_PLAYER, TERMINATE_SESSION; host migration), from the
 * Open Specifications of Microsoft (notes/dpl8-wire.md), checked against dpnet.dll of the Windows 7 VM (VB6 oracle
 * DEV-20 rd60 and the next ones, tools/dp8/dp8.py). A program of LinBASIC and a program of Windows with dx8vb.dll
 * join each other's sessions; a session of peers is a mesh (each peer has a link to every other), the host keeps the
 * name table. Included by dx8_play.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <memory>
#include <QRandomGenerator>
#include <QFile>
#include <QDir>
#include <QStandardPaths>

/* ---------------------------------------------------------------- bytes: little-endian numbers, GUIDs, Strings */
static void d8_le(QByteArray &b, vb_u32 v) { char c[4] = { (char)v, (char)(v >> 8), (char)(v >> 16), (char)(v >> 24) }; b.append(c, 4); }
static vb_u32 d8_rd(const QByteArray &b, int at, bool *bad = nullptr)
{
    if (at < 0 || at + 4 > b.size()) { if (bad) *bad = true; return 0; }
    const uchar *p = (const uchar *)b.constData() + at;
    return (vb_u32)p[0] | (vb_u32)p[1] << 8 | (vb_u32)p[2] << 16 | (vb_u32)p[3] << 24;
}
static QByteArray d8_guidbin(const QString &g)   /* "{...}" -> the 16 bytes of a GUID (its first fields little-endian) */
{
    QByteArray r(16, 0);
    QUuid u(g);
    if (u.isNull()) return r;
    QByteArray be = u.toRfc4122();
    const char *p = be.constData();
    r[0] = p[3]; r[1] = p[2]; r[2] = p[1]; r[3] = p[0]; r[4] = p[5]; r[5] = p[4]; r[6] = p[7]; r[7] = p[6];
    for (int i = 8; i < 16; i++) r[i] = p[i];
    return r;
}
static QString d8_guidtxt(const QByteArray &b)
{
    if (b.size() < 16) return QString();
    QByteArray be(16, 0);
    const char *p = b.constData();
    be[0] = p[3]; be[1] = p[2]; be[2] = p[1]; be[3] = p[0]; be[4] = p[5]; be[5] = p[4]; be[6] = p[7]; be[7] = p[6];
    for (int i = 8; i < 16; i++) be[i] = p[i];
    return QUuid::fromRfc4122(be).toString(QUuid::WithBraces).toUpper();
}
static bool d8_guidnull(const QByteArray &b) { return b.count('\0') == b.size(); }
static QByteArray d8_wz(const QString &s)       /* a String: UTF-16 with its 0 (none: empty) */
{
    if (s.isEmpty()) return QByteArray();
    QByteArray b((const char *)s.utf16(), (qsizetype)s.size() * 2);
    b.append(2, '\0');
    return b;
}
static QString d8_wzs(const QByteArray &b)
{
    QString s = QString::fromUtf16((const char16_t *)b.constData(), b.size() / 2);
    int z = s.indexOf(QChar(0));
    return z >= 0 ? s.left(z) : s;
}
/* a message of the session: dwPacketType, the fixed fields, the variable data; the offsets of the variable data are
   from the end of dwPacketType (MC-DPL8CS 2.2) */
struct D8Out {
    QByteArray f;
    struct Ref { int at; QByteArray d; };
    std::vector<Ref> refs;
    D8Out &u(vb_u32 x) { d8_le(f, x); return *this; }
    D8Out &raw(const QByteArray &x) { f += x; return *this; }
    D8Out &blob(const QByteArray &x) { refs.push_back(Ref{ (int)f.size(), x }); u(0); u(0); return *this; }   /* offset, size */
    QByteArray make(vb_u32 type, int adj = 0) const   /* (adj 4: the offsets from the end of dwPacketContext) */
    {
        QByteArray out, body = f, var;
        d8_le(out, type);
        for (auto &r : refs) {
            if (r.d.isEmpty()) continue;
            vb_u32 off = (vb_u32)(f.size() + var.size() - adj), n = (vb_u32)r.d.size();
            memcpy(body.data() + r.at, &off, 4); memcpy(body.data() + r.at + 4, &n, 4);
            var += r.d;
        }
        return out + body + var;
    }
};
struct D8In {                                    /* reads one (b: the whole message, dwPacketType first) */
    const QByteArray &b; bool bad = false;
    int base = 4;                                /* (the REQ messages of a peer: 8, after dwPacketContext - dpnet) */
    explicit D8In(const QByteArray &x, int bs = 4) : b(x), base(bs) {}
    vb_u32 u(int at) { return d8_rd(b, at, &bad); }
    vb_i32 i(int at) { return (vb_i32)d8_rd(b, at, &bad); }
    QByteArray blob(int at)
    {
        vb_u32 off = u(at), n = u(at + 4);
        if (!off || !n) return QByteArray();
        if ((qint64)off + base + n > b.size()) { bad = true; return QByteArray(); }
        return b.mid(base + (int)off, (int)n);
    }
    QString ws(int at) { return d8_wzs(blob(at)); }
    QByteArray guid(int at) { if (at + 16 > b.size()) { bad = true; return QByteArray(16, '\0'); } return b.mid(at, 16); }
};
enum {                                           /* the messages of the session (MC-DPL8CS 2.2) */
    DN_CONNECT_INFO = 0xC1, DN_SEND_CONNECT_INFO, DN_ACK_CONNECT_INFO, DN_SEND_PLAYER_DPNID, DN_CONNECT_FAILED,
    DN_INSTRUCT_CONNECT, DN_INSTRUCTED_CONNECT_FAILED, DN_CONNECT_ATTEMPT_FAILED, DN_NAMETABLE_VERSION,
    DN_RESYNC_VERSION, DN_REQ_NAMETABLE_OP, DN_ACK_NAMETABLE_OP, DN_HOST_MIGRATE, DN_HOST_MIGRATE_COMPLETE,
    DN_ADD_PLAYER = 0xD0, DN_DESTROY_PLAYER, DN_REQ_CREATE_GROUP, DN_REQ_ADD_PLAYER_TO_GROUP,
    DN_REQ_DELETE_PLAYER_FROM_GROUP, DN_REQ_DESTROY_GROUP, DN_REQ_UPDATE_INFO, DN_CREATE_GROUP, DN_DESTROY_GROUP,
    DN_ADD_PLAYER_TO_GROUP, DN_DELETE_PLAYER_FROM_GROUP, DN_UPDATE_INFO, DN_TERMINATE_SESSION = 0xDF,
    DN_REQ_PROCESS_COMPLETION = 0xE0, DN_PROCESS_COMPLETION, DN_REQ_INTEGRITY_CHECK, DN_INTEGRITY_CHECK,
    DN_INTEGRITY_CHECK_RESPONSE
};
enum {                                           /* the flags of an entry of the name table */
    NTF_LOCAL = 1, NTF_HOST = 2, NTF_ALLPLAYERS = 4, NTF_GROUP = 0x10, NTF_AUTODESTRUCT = 0x40, NTF_PEER = 0x100,
    NTF_CLIENT = 0x200, NTF_SERVER = 0x400
};
#define DPNERR_INVALIDINSTANCE  DPNHR(0x380)
#define DPNERR_INVALIDINTERFACE DPNHR(0x390)


/* ---------------------------------------------------------------- the serial and modem providers (Phase 55)
 * The device of a serial port or a modem: dpnmodem's GUID of the provider's devices with the number of the device in its
 * first byte (COMn: n; VB-TESTS/DEV-55 r_dpser8). The frames of the session on the line (dx_serial.inc: 0x40), the
 * enumerations as frames of their own (0x60 | n a query, 0x20 | n its answer: the bytes of MC-DPLHP after the first
 * four); the addresses of the line: the provider alone for the players, the device with its settings for the device. */
#define DP8_SERKEY "{66AFD073-206B-416C-A0B6-09B216FE007B}"
#define DP8_MDMKEY "{735D5A43-8249-4628-BE0C-F4DC6836ACDD}"
static bool d8_linesp(const QString &sp) { return sp == DP8_GUID_SERIAL || sp == DP8_GUID_MODEM; }
static QString d8_devguid(bool modem, int id)
{
    QByteArray b = d8_guidbin(modem ? DP8_MDMKEY : DP8_SERKEY);
    b[0] = (char)(b[0] ^ id);
    return d8_guidtxt(b);
}
static int d8_devid(bool modem, const QString &g)
{
    QByteArray k = d8_guidbin(modem ? DP8_MDMKEY : DP8_SERKEY), b = d8_guidbin(g);
    for (int i = 1; i < 16; i++) if (k[i] != b[i]) return -1;
    return (uchar)(k[0] ^ b[0]);
}
static QString d8_spurl(const QString &sp) { return "x-directplay:/provider=%7B" + sp.mid(1, 36) + "%7D"; }
static const char *const d8_parnames[] = { "NONE", "ODD", "EVEN", "MARK", "SPACE" };
static const char *const d8_flownames[] = { "NONE", "XONXOFF", "RTS", "DTR", "RTSDTR" };
static QString d8_linedev(D8Play *P)             /* the URL of the line's device */
{
    D8Addr a;
    bool modem = P->linesp == DP8_GUID_MODEM;
    a.set("provider", false, P->linesp, 0);
    a.set("device", false, d8_devguid(modem, P->linedev), 0);
    if (!modem && P->line) {
        const DpLineCfg &c = P->line->cfg;
        a.set("baud", true, QString(), c.baud);
        a.set("stopbits", false, c.stop == DPL_STOP2 ? "2" : c.stop == DPL_STOP15 ? "1.5" : "1", 0);
        a.set("parity", false, d8_parnames[c.parity >= 0 && c.parity <= 4 ? c.parity : 0], 0);
        a.set("flowcontrol", false, d8_flownames[c.flow >= 0 && c.flow <= 4 ? c.flow : 0], 0);
    }
    return d8_url(&a);
}
static int d8_word(const QString &v, const char *const *names, int n, int def)
{
    for (int i = 0; i < n; i++) if (!v.compare(QLatin1String(names[i]), Qt::CaseInsensitive)) return i;
    return def;
}
/* the settings of the device of an address (false: no device of the provider there) */
static bool d8_linecfg(D8Addr *A, bool modem, DpLineCfg *c, int *dev)
{
    D8Comp *d = A ? A->find("device") : nullptr;
    if (!d) return false;
    int id = d8_devid(modem, d->s);
    if (id < 0) return false;
    *dev = id;
    if (modem) {
        std::vector<DpModem> v = dpl_modems();
        if (id < 1 || id > (int)v.size()) return false;
        c->port = v[(size_t)id - 1].port; c->flow = DPL_RTSDTR;
        return true;
    }
    c->port = id;
    if (D8Comp *x = A->find("baud")) c->baud = x->isl ? x->l : x->s.toInt();
    if (D8Comp *x = A->find("stopbits")) c->stop = x->s == "2" ? DPL_STOP2 : x->s == "1.5" ? DPL_STOP15 : DPL_STOP1;
    if (D8Comp *x = A->find("parity")) c->parity = d8_word(x->s, d8_parnames, 5, DPL_NOPARITY);
    if (D8Comp *x = A->find("flowcontrol")) c->flow = d8_word(x->s, d8_flownames, 5, DPL_NOFLOW);
    return true;
}
static void d8_line_close(D8Play *P)
{
    if (!P->line) return;
    dpl_close(P->line);
    delete P->line;
    P->line = nullptr;
}
static bool d8_dialog_modem8(D8Play *P, bool answer, DpLineCfg *c, int *dev, QString *phone);
/* the line of the object: the device of the address, or the dialog of the provider (OKTOQUERYFORADDRESSING) */
static DXHR d8_line_open(D8Play *P, D8Addr *dev, D8Addr *host, bool hosting, bool query)
{
    if (P->line && P->line->h != -1) return DX_OK;
    QString sp = dev && d8_linesp(dev->sp()) ? dev->sp() : host ? host->sp() : QString();
    bool modem = sp == DP8_GUID_MODEM;
    DpLineCfg c; c.flow = DPL_NOFLOW;
    int id = 0;
    QString phone;
    if (modem) { D8Comp *x = host ? host->find("phonenumber") : nullptr; if (x) phone = x->s; }
    bool have = d8_linecfg(dev, modem, &c, &id) && (hosting || !modem || !phone.isEmpty());
    if (!have) {
        if (!query) return DPNHR(0x320);         /* DPNERR_INVALIDDEVICEADDRESS (r_dpser8: Host without a device) */
        if (modem) { if (!d8_dialog_modem8(P, hosting, &c, &id, &phone)) return DPNERR_USERCANCEL; }
        else { if (!dpl_dialog_serial8(&c)) return DPNERR_USERCANCEL; id = c.port; }
    }
    d8_line_close(P);
    P->line = new DpLine;
    P->line->modem = modem;
    if (!dpl_open(P->line, c)) { d8_line_close(P); return DPNHR(0x320); }
    P->linesp = sp; P->linedev = id;
    if (modem) dpl_modem_start(P->line, hosting, phone);
    return DX_OK;
}
/* the dialog of the modem provider (dpnmodem's): the number to call and the modem */
static bool d8_dialog_modem8(D8Play *P, bool answer, DpLineCfg *c, int *dev, QString *phone)
{
    (void)P;
    std::vector<DpModem> v = dpl_modems();
    int a = dpl_dialog_auto();
    int sel = 0;
    if (a) {
        if (a == 2 || v.empty() || (!answer && phone->isEmpty())) return false;
    } else {
        QDialog d;
        d.setWindowTitle(answer ? "Answer" : "Modem Settings");
        d.setFixedSize(332, answer ? 120 : 160);
        QLabel *lm = new QLabel("Modem", &d); lm->setGeometry(16, 16, 100, 18);
        QStringList names;
        for (auto &m : v) names << m.name;
        QComboBox *cm = dpl_combo(&d, names, 0, 16, 36, 200);
        QLabel *lp = new QLabel("Phone Number", &d); lp->setGeometry(16, 68, 100, 18);
        QLineEdit *ph = new QLineEdit(*phone, &d); ph->setGeometry(16, 88, 200, 22);
        if (answer) { lp->hide(); ph->hide(); }
        QPushButton *ok = new QPushButton("OK", &d), *cancel = new QPushButton("Cancel", &d);
        ok->setGeometry(240, 16, 75, 23); cancel->setGeometry(240, 46, 75, 23);
        if (!dpl_dialog_run(d, ok, cancel) || v.empty()) return false;
        sel = cm->currentIndex();
        *phone = ph->text().trimmed();
        if (!answer && phone->isEmpty()) return false;
    }
    *c = DpLineCfg(); c->port = v[(size_t)sel].port; c->flow = DPL_RTSDTR;
    *dev = sel + 1;
    return true;
}
static void d8h_enumq(D8Play *P, const QString &ip, int port, const QByteArray &b, bool viasvr);
static void d8e_response(D8Play *P, D8Enum &E, const QString &ip, int port, const QByteArray &b);
static void d8k_rx(D8Play *P, const QString &ip, int port, const QByteArray &b);
static void d8p_end_session(D8Play *P);
static D8Link *d8k_connect(D8Play *P, const QString &ip, int port);
static void d8_line_io(D8Play *P)
{
    DpLine *L = P->line;
    if (!L || L->h == -1) return;
    dpl_pump(L);
    if (L->modem && P->state == 1 && !P->hl) {   /* (a modem: the session's link once the call is made) */
        if (L->st == DPL_CONNECTED) P->hl = d8k_connect(P, P->connip, 0);
        else if (L->st == DPL_FAILED) {
            d8p_end_session(P);
            D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = DPNERR_NORESPONSE;
            d8p_ev(P, e);
            return;
        }
    }
    int kind, g = P->gen;
    QByteArray b;
    while (P->line == L && dpl_take(L->in, true, &kind, &b) && P->gen == g) {
        int t = kind & 0xE0, key = kind & 0x1F;
        QByteArray h(4, 0);
        h[2] = (char)key;
        if (t == 0x40 && b.size()) d8k_rx(P, "line:" + P->linesp, 0, b);
        else if (t == 0x60) { h[1] = 2; d8h_enumq(P, "line:" + P->linesp, 0, h + b, false); }
        else if (t == 0x20) {
            h[1] = 3;
            for (auto &E : P->enums) if (E.online) d8e_response(P, E, "line:" + P->linesp, 0, h + b);
        }
    }
}

/* ---------------------------------------------------------------- [MC-DPL8R]: the links */
static void d8k_raw(D8Play *P, D8Link *L, const QByteArray &b)
{
    if (P->line) { dpl_write(P->line, dpl_frame(true, 0x40, b)); return; }   /* (the serial / modem provider) */
    if (P->us != -1) lbnet_sendto(P->us, L->ip.toLatin1().constData(), L->port, b.constData(), (int)b.size());
}
static QByteArray d8k_cframe(D8Link *L, int op, bool poll, int rsp)
{
    QByteArray b;
    b += (char)(0x80 | (poll ? 8 : 0)); b += (char)op; b += (char)L->msgid; b += (char)rsp;
    d8_le(b, 0x00010006); d8_le(b, L->sess); d8_le(b, (vb_u32)d8_now());
    return b;
}
static D8Link *d8k_find(D8Play *P, const QString &ip, int port)   /* (the newest for the address, down ones too) */
{
    for (size_t i = P->lk.size(); i-- > 0;)
        if (P->lk[i]->port == port && P->lk[i]->ip == ip) return P->lk[i].get();
    return nullptr;
}
static D8Link *d8k_new(D8Play *P, const QString &ip, int port, bool out, vb_u32 sess)
{
    auto l = std::make_unique<D8Link>();
    l->ip = ip; l->port = port; l->out = out; l->sess = sess; l->lastrx = d8_now();
    D8Link *r = l.get();
    P->lk.push_back(std::move(l));
    return r;
}
static D8Link *d8k_connect(D8Play *P, const QString &ip, int port)
{
    D8Link *L = d8k_new(P, ip, port, true, QRandomGenerator::global()->generate() | 1);
    d8k_raw(P, L, d8k_cframe(L, 1, true, 0));
    L->cnext = d8_now() + 200;
    return L;
}
static void d8k_sack(D8Play *P, D8Link *L)
{
    QByteArray b;
    b += (char)0x80; b += (char)0x06; b += (char)0x01; b += (char)0; b += (char)L->nsend; b += (char)L->nrecv;
    b += (char)0; b += (char)0;
    d8_le(b, (vb_u32)d8_now());
    vb_u32 m = 0;
    for (auto &o : L->ooo) { int d = (uchar)(o.first - L->nrecv - 1); if (d < 32) m |= 1u << d; }
    if (m) { b[2] = (char)(b[2] | 0x02); d8_le(b, m); }
    d8k_raw(P, L, b);
    L->ackdue = -1;
}
static const int D8K_MTU = 1356;                 /* (the most dpnet puts in a frame) */
static void d8k_pump(D8Play *P, D8Link *L)
{
    while (L->st == D8K_UP && !L->q.empty() && L->unacked.size() < 48) {
        D8Pend f = std::move(L->q.front());
        L->q.pop_front();
        if (L->q.empty()) f.cmd |= 0x08;         /* (POLL on the last that waits: the other acknowledges at once) */
        uchar seq = L->nsend++;
        QByteArray b;
        b += (char)f.cmd; b += (char)f.ctl; b += (char)seq; b += (char)L->nrecv;
        b += f.p;
        D8Fr &fr = L->unacked[seq];
        fr.b = b; fr.sent = d8_now(); fr.tries = 0;
        d8k_raw(P, L, b);
        L->ackdue = -1;                          /* (the frame acknowledges what came) */
    }
}
/* a message (user1: one of the session; user2: voice), in frames of at most D8K_MTU, reliable and in order */
static void d8k_send(D8Play *P, D8Link *L, const QByteArray &p, bool user1, bool user2 = false)
{
    if (!L || L->st == D8K_DOWN || L->endsent) return;
    int n = (int)p.size(), at = 0;
    const int mtu = P->line ? 1464 : D8K_MTU;   /* (dpnmodem: frames of 1468 bytes) */
    do {
        int k = std::min(mtu, n - at);
        uchar cmd = (uchar)(0x01 | 0x02 | 0x04 | (user1 ? 0x40 : 0) | (user2 ? 0x80 : 0));
        if (at == 0) cmd |= 0x10;
        if (at + k >= n) cmd |= 0x20;
        L->q.push_back(D8Pend{ cmd, 0, p.mid(at, k) });
        L->nqueued++;
        at += k;
    } while (at < n);
    d8k_pump(P, L);
}
static void d8s_down(D8Play *P, D8Link *L);
static void d8k_down(D8Play *P, D8Link *L, int why)
{
    if (L->st == D8K_DOWN && L->spent) return;
    L->st = D8K_DOWN;
    if (!L->why) L->why = why;
    L->downat = d8_now();
    L->q.clear(); L->unacked.clear();
    if (!L->spent) { L->spent = true; d8s_down(P, L); }
}
static void d8k_end(D8Play *P, D8Link *L)        /* closes it: END_STREAM after what waits (MC-DPL8R 3.1.4.3) */
{
    if (!L || L->st == D8K_DOWN || L->endsent) return;
    L->endsent = true;
    L->spent = true;                             /* (the session closes it: it needs no message) */
    if (L->st != D8K_UP) { L->st = D8K_DOWN; L->why = 1; L->downat = d8_now(); return; }
    L->q.push_back(D8Pend{ 0x37, 0x08, QByteArray() });
    d8k_pump(P, L);
}
static void d8s_up(D8Play *P, D8Link *L);
static void d8s_msg(D8Play *P, D8Link *L, const QByteArray &p, bool u1, bool u2);
static void d8k_up(D8Play *P, D8Link *L)
{
    L->st = D8K_UP;
    L->lastrx = d8_now();
    d8s_up(P, L);
    if (L->st == D8K_UP) d8k_pump(P, L);
}
/* frames that came in order: a message, the pieces of a big one, the payloads of a coalesced frame */
static void d8k_indicate(D8Play *P, D8Link *L, const D8Pend &f)
{
    if (f.ctl & 0x08) {                          /* END_STREAM: the other closes the link */
        d8k_sack(P, L);
        if (!L->endsent) {
            L->endsent = true;
            L->q.clear();
            L->q.push_back(D8Pend{ 0x37, 0x08, QByteArray() });
            d8k_pump(P, L);
        }
        d8k_down(P, L, 1);
        return;
    }
    if ((f.ctl & 0x02) && L->pver >= 0x00010005) return;   /* a KeepAlive */
    const QByteArray &p = f.p;
    if (f.ctl & 0x04) {                          /* coalesced payloads (MC-DPL8R 2.2.3) */
        std::vector<std::pair<int, uchar>> h;
        int o = 0;
        while (o + 2 <= p.size() && h.size() < 32) {
            uchar bs = (uchar)p[o], bc = (uchar)p[o + 1];
            o += 2;
            h.push_back({ ((bc & 0x38) << 5) | bs, bc });
            if (bc & 1) break;
        }
        if (h.size() & 1) o += 2;
        int g = P->gen;
        for (size_t i = 0; i < h.size() && o + h[i].first <= p.size(); i++) {
            d8s_msg(P, L, p.mid(o, h[i].first), h[i].second & 0x40, h[i].second & 0x80);
            if (P->gen != g || L->st != D8K_UP) return;
            o += h[i].first;
            if (i + 1 < h.size()) o = (o + 3) & ~3;
        }
        return;
    }
    if ((f.cmd & 0x10) && (f.cmd & 0x20)) { d8s_msg(P, L, p, f.cmd & 0x40, f.cmd & 0x80); return; }
    if (f.cmd & 0x10) { L->part = p; L->inpart = true; return; }
    if (!L->inpart) return;
    L->part += p;
    if (f.cmd & 0x20) {
        QByteArray whole = L->part;
        L->part.clear(); L->inpart = false;
        d8s_msg(P, L, whole, f.cmd & 0x40, f.cmd & 0x80);
    }
}
static void d8k_sentcheck(D8Play *P, D8Link *L)  /* (the SendComplete of guaranteed sends on a line, once acknowledged) */
{
    for (size_t i = 0; i < L->sentwait.size();)
        if (L->nacked >= L->sentwait[i].second) { d8p_ev(P, D8E_SENT, L->sentwait[i].first, DX_OK, 0); L->sentwait.erase(L->sentwait.begin() + (long)i); }
        else i++;
}
static void d8k_acked(D8Link *L, uchar nr, quint64 sack)
{
    for (auto it = L->unacked.begin(); it != L->unacked.end();) {
        uchar s = (uchar)it->first;
        bool ok = (uchar)(nr - 1 - s) < 64;
        if (!ok) { int fwd = (uchar)(s - nr - 1); if (fwd < 64 && ((sack >> fwd) & 1)) ok = true; }
        if (ok) {
            if (!it->second.tries) { qint64 r = d8_now() - it->second.sent; L->rtt = (L->rtt * 7 + std::max<qint64>(r, 1)) / 8; }
            it = L->unacked.erase(it);
            L->nacked++;
        } else ++it;
    }
}
static void d8k_inorder(D8Play *P, D8Link *L)
{
    int g = P->gen;
    while (L->st == D8K_UP) {
        auto it = L->ooo.find(L->nrecv);
        if (it == L->ooo.end()) break;
        D8Pend f = std::move(it->second);
        L->ooo.erase(it);
        L->nrecv++;
        d8k_indicate(P, L, f);
        if (P->gen != g) return;
    }
}
static void d8k_dframe(D8Play *P, D8Link *L, const QByteArray &b)
{
    uchar cmd = (uchar)b[0], ctl = (uchar)b[1], seq = (uchar)b[2], nr = (uchar)b[3];
    int o = 4;
    quint64 sack = 0, smask = 0;
    if (ctl & 0x10) { sack |= d8_rd(b, o); o += 4; }
    if (ctl & 0x20) { sack |= (quint64)d8_rd(b, o) << 32; o += 4; }
    if (ctl & 0x40) { smask |= d8_rd(b, o); o += 4; }
    if (ctl & 0x80) { smask |= (quint64)d8_rd(b, o) << 32; o += 4; }
    if (o > b.size()) return;
    if (L->st == D8K_CONNECTING) {
        if (L->out) return;                      /* (an outbound link: not before CONNECTED) */
        d8k_up(P, L);                            /* (its CONNECTED was lost: the data shows it came) */
        if (L->st != D8K_UP) return;
    }
    L->lastrx = d8_now();
    /* (the data first, then the SendComplete its acknowledgement brings: as dpnet over a line, where the answer
       carries the acknowledgement of what it answers) */
    bool acked = false;
    if (L->st == D8K_UP) { d8k_acked(L, nr, sack); acked = true; }
    for (int i = 0; i < 64; i++)                 /* (frames before it that will not come: sent unreliably) */
        if ((smask >> i) & 1) { uchar s = (uchar)(seq - 1 - i); if (s == L->nrecv && !L->ooo.count(s)) L->nrecv++; }
    int d = (uchar)(seq - L->nrecv);
    if (d >= 64) { L->ackdue = d8_now(); if (L->st == D8K_DOWN) d8k_sack(P, L); if (acked) d8k_sentcheck(P, L); return; }   /* (a retry: again) */
    if (L->st == D8K_DOWN) { if (d == 0) L->nrecv++; d8k_sack(P, L); return; }   /* (acknowledged, nothing more) */
    L->ooo[seq] = D8Pend{ cmd, ctl, b.mid(o) };
    int g = P->gen;
    d8k_inorder(P, L);
    if (P->gen != g) return;
    if (acked) d8k_sentcheck(P, L);
    if (L->st != D8K_UP) return;
    if (d) L->ackdue = d8_now();
    else if (cmd & 0x08)                         /* (a poll: acknowledged at once; over modems the answer the program
                                                    sends at once carries it, as dpnet's on Windows XP did, the
                                                    acknowledgement alone after 50 ms) */
        L->ackdue = P->line && P->linesp == DP8_GUID_MODEM ? d8_now() + 50 : d8_now();
    else if (L->ackdue < 0) L->ackdue = d8_now() + 100;
    d8k_pump(P, L);
}
static void d8k_sackin(D8Play *P, D8Link *L, const QByteArray &b)
{
    uchar fl = (uchar)b[2], nseq = (uchar)b[4], nr = (uchar)b[5];
    int o = 12;
    quint64 m = 0, smask = 0;
    if (fl & 0x02) { m |= d8_rd(b, o); o += 4; }
    if (fl & 0x04) { m |= (quint64)d8_rd(b, o) << 32; o += 4; }
    if (fl & 0x08) { smask |= d8_rd(b, o); o += 4; }
    if (fl & 0x10) { smask |= (quint64)d8_rd(b, o) << 32; o += 4; }
    L->lastrx = d8_now();
    d8k_acked(L, nr, m);
    d8k_sentcheck(P, L);
    bool moved = false;
    for (int i = 63; i >= 0; i--)
        if ((smask >> i) & 1) { uchar s = (uchar)(nseq - 1 - i); if (s == L->nrecv && !L->ooo.count(s)) { L->nrecv++; moved = true; } }
    if (moved) { int g = P->gen; d8k_inorder(P, L); if (P->gen != g || L->st != D8K_UP) return; }
    d8k_pump(P, L);
}
static bool d8s_accepting(D8Play *P);
static void d8k_rx(D8Play *P, const QString &ip, int port, const QByteArray &b)
{
    int n = (int)b.size();
    uchar c0 = (uchar)b[0];
    D8Link *L = d8k_find(P, ip, port);
    if (n >= 4 && (c0 & 1)) { if (L) d8k_dframe(P, L, b); return; }
    if (n < 12 || (c0 != 0x80 && c0 != 0x88)) return;
    int op = (uchar)b[1];
    if (op == 6) { if (L && L->st == D8K_UP) d8k_sackin(P, L, b); return; }
    if (n < 16) return;
    uchar msgid = (uchar)b[2];
    vb_u32 ver = d8_rd(b, 4), sess = d8_rd(b, 8);
    if ((ver >> 16) != 1) return;
    switch (op) {
    case 1:                                      /* CONNECT */
        if (L && L->st != D8K_DOWN) {
            if (!L->out && L->sess == sess && L->st == D8K_CONNECTING) { L->rspid = msgid; d8k_raw(P, L, d8k_cframe(L, 2, true, msgid)); }
            return;
        }
        if (!d8s_accepting(P)) return;
        L = d8k_new(P, ip, port, false, sess);
        L->pver = ver; L->rspid = msgid;
        d8k_raw(P, L, d8k_cframe(L, 2, true, msgid));
        L->cnext = d8_now() + 200;
        return;
    case 2:                                      /* CONNECTED */
        if (!L || L->sess != sess) return;
        L->pver = ver;
        if (L->out && L->st == D8K_CONNECTING && (c0 & 8)) { d8k_raw(P, L, d8k_cframe(L, 2, false, msgid)); d8k_up(P, L); }
        else if (!L->out && L->st == D8K_CONNECTING && !(c0 & 8)) d8k_up(P, L);
        else if (L->out && L->st == D8K_UP && (c0 & 8)) d8k_raw(P, L, d8k_cframe(L, 2, false, msgid));
        return;
    case 4:                                      /* HARD_DISCONNECT */
        if (!L || L->st == D8K_DOWN || L->sess != sess) return;
        for (int i = 0; i < 3; i++) d8k_raw(P, L, d8k_cframe(L, 4, false, 0));
        d8k_down(P, L, 3);
        return;
    default:
        return;
    }
}
/* the timers of a link: CONNECT / CONNECTED again, the acknowledgements, the retries, the KeepAlives */
static void d8k_tick(D8Play *P, D8Link *L, qint64 now)
{
    if (L->st == D8K_CONNECTING) {
        if (now < L->cnext) return;
        if (++L->ctries > 14) { d8k_down(P, L, 2); return; }
        if (L->out) { L->msgid++; d8k_raw(P, L, d8k_cframe(L, 1, true, 0)); }
        else d8k_raw(P, L, d8k_cframe(L, 2, true, L->rspid));
        L->cnext = now + std::min<qint64>(5000, 200LL << std::min(L->ctries, 5));
        return;
    }
    if (L->st != D8K_UP) return;
    if (L->ackdue >= 0 && now >= L->ackdue) d8k_sack(P, L);
    for (auto &u : L->unacked) {
        qint64 to = std::min<qint64>(5000, std::max<qint64>(L->rtt * 5 / 2 + 100, 120) * (u.second.tries + 1));
        if (now - u.second.sent < to) continue;
        if (++u.second.tries > 10) { d8k_down(P, L, 2); return; }
        QByteArray &fb = u.second.b;
        fb[1] = (char)(fb[1] | 0x01);            /* PACKET_CONTROL_RETRY */
        fb[3] = (char)L->nrecv;
        u.second.sent = now;
        d8k_raw(P, L, fb);
    }
    if (now - L->lastrx > 25000 && now - L->lastka > 25000 && L->pver >= 0x00010005) {
        L->lastka = now;
        QByteArray k;
        d8_le(k, L->sess);
        L->q.push_back(D8Pend{ 0x37, 0x02, k });
        d8k_pump(P, L);
    }
}

/* ---------------------------------------------------------------- [MC-DPL8CS]: the session */
static void d8p_desc_cur(D8Play *P) { P->desc.cur = (vb_i32)P->pl.size(); }
static bool d8p_cs(D8Play *P) { return P->kind != 0; }
static QString d8_localip() { char ip[16]; lbnet_localip(ip); return QString::fromLatin1(ip); }
static bool d8_inprocess(const QString &ip, int port)   /* (a link to an object of this program) */
{
    return (ip.startsWith("127.") || ip == d8_localip()) && d8_ports().count(port);
}
static QString d8k_url(D8Link *L)
{
    if (L && L->ip.startsWith("line:")) return d8_spurl(L->ip.mid(5));   /* (a line: the provider alone) */
    return L ? d8_hosturl(L->ip, L->port) : QString();
}
static bool d8s_accepting(D8Play *P)            /* new links: the host; a peer, from the other peers */
{
    if (P->us == -1 && !P->line) return false;
    if (P->host) return P->state == 2;
    return P->kind == 0 && P->state >= 1;
}
/* the targets of a message to id: a player, a group's members, everyone (0) */
static std::vector<vb_i32> d8p_targets(D8Play *P, vb_i32 to)
{
    std::vector<vb_i32> r;
    if (to == 0) { for (auto &x : P->pl) r.push_back(x.id); return r; }
    if (D8Group *g = d8p_group(P, to)) return g->mem;
    if (d8p_player(P, to)) r.push_back(to);
    return r;
}
static D8Link *d8s_linkof(D8Play *P, vb_i32 id)  /* the link a message to the player id goes on */
{
    if (P->kind == 1) return P->hl;              /* (a client: the server only) */
    D8Player *x = d8p_player(P, id);
    return x && x->lk && x->lk->st == D8K_UP ? x->lk : nullptr;
}
static void d8s_to(D8Play *P, vb_i32 id, const QByteArray &m) { if (D8Link *L = d8s_linkof(P, id)) d8k_send(P, L, m, true); }
static void d8s_all(D8Play *P, const QByteArray &m, vb_i32 except = 0)   /* to every other player */
{
    for (auto &x : P->pl) if (x.id != P->me && x.id != except && x.lk && x.lk->st == D8K_UP) d8k_send(P, x.lk, m, true);
}
/* the host: a new entry of the name table, its number (MC-DPL8CS 2.2.7: the index, the version, xor the instance) */
static vb_i32 d8s_newid(D8Play *P)
{
    P->ntver++; P->ntidx++;
    vb_u32 x = ((P->ntidx & 0xFFFFF) | (P->ntver << 20)) ^ d8_rd(d8_guidbin(P->desc.inst), 0);
    return (vb_i32)(x ? x : 1);
}
/* an entry (DN_NAMETABLE_ENTRY_INFO, 48 bytes; its name, data and URL as variable data) */
static void d8s_entry(D8Out &m, vb_i32 id, vb_i32 owner, vb_i32 flags, vb_i32 ver, vb_i32 dnet, const QString &name,
                      const QByteArray &data, const QString &url)
{
    m.u((vb_u32)id).u((vb_u32)owner).u((vb_u32)flags).u((vb_u32)ver).u(0).u((vb_u32)dnet);
    m.blob(d8_wz(name)).blob(data);
    QByteArray u = url.toLatin1();
    if (!u.isEmpty()) u += '\0';
    m.blob(u);
}
struct D8Ent { vb_i32 id, owner, flags, ver, dnet; QString name; QByteArray data; QString url; };
static D8Ent d8s_rdentry(D8In &r, int at)
{
    D8Ent e;
    e.id = r.i(at); e.owner = r.i(at + 4); e.flags = r.i(at + 8); e.ver = r.i(at + 12); e.dnet = r.i(at + 20);
    e.name = r.ws(at + 24); e.data = r.blob(at + 32);
    QByteArray u = r.blob(at + 40);
    e.url = QString::fromLatin1(u.left(u.indexOf('\0') < 0 ? u.size() : u.indexOf('\0')));
    return e;
}
/* the description of the session as SEND_CONNECT_INFO and EnumResponse carry it (dwSize 0x50 ... the GUIDs) */
static void d8s_desc(D8Out &m, const D8Desc &d, bool pass)
{
    m.u(0x50).u((vb_u32)d.flags).u((vb_u32)d.maxp).u((vb_u32)d.cur);
    m.blob(d8_wz(d.session)).blob(pass && (d.flags & DPNSESSION_REQUIREPASSWORD) ? d8_wz(d.password) : QByteArray());
    m.blob(QByteArray()).blob(QByteArray());
    m.raw(d8_guidbin(d.inst)).raw(d8_guidbin(d.app));
}
static D8Desc d8s_rddesc(D8In &r, int at)
{
    D8Desc d;
    d.flags = r.i(at + 4); d.maxp = r.i(at + 8); d.cur = r.i(at + 12);
    d.session = r.ws(at + 16); d.password = r.ws(at + 24);
    d.inst = d8_guidtxt(r.guid(at + 48)); d.app = d8_guidtxt(r.guid(at + 64));
    return d;
}
static vb_i32 d8s_myflags(D8Play *P, bool host)
{
    if (P->kind == 0) return NTF_PEER | (host ? NTF_HOST : 0);
    return host ? (NTF_SERVER | NTF_HOST) : NTF_CLIENT;
}
/* the host: SEND_CONNECT_INFO to a new player (all the players and groups; to a client the server and itself) */
static void d8h_connectinfo(D8Play *P, D8Link *L, vb_i32 id)
{
    D8Out m;
    m.blob(QByteArray());                        /* (the reply of IndicateConnect: none) */
    d8s_desc(m, P->desc, true);
    std::vector<const D8Player *> ps;
    if (d8p_cs(P)) { ps.push_back(d8p_player(P, P->me)); ps.push_back(d8p_player(P, id)); }
    else for (auto &x : P->pl) ps.push_back(&x);
    size_t ng = d8p_cs(P) ? 0 : P->gr.size(), nm = 0;
    for (size_t i = 0; i < ng; i++) nm += P->gr[i].mem.size();
    m.u((vb_u32)id).u(P->ntver).u(0).u((vb_u32)(ps.size() + ng)).u((vb_u32)nm);
    for (const D8Player *x : ps)
        if (x) d8s_entry(m, x->id, 0, x->flags, x->ver, x->dnet, x->name, x->data, x->url);
    for (size_t i = 0; i < ng; i++) {
        const D8Group &g = P->gr[i];
        d8s_entry(m, g.id, g.owner ? g.owner : P->me, NTF_GROUP | ((g.flags & 1) ? NTF_AUTODESTRUCT : 0), g.ver, 7,
                  g.name, g.data, QString());
    }
    for (size_t i = 0; i < ng; i++)
        for (vb_i32 pid : P->gr[i].mem) m.u((vb_u32)pid).u((vb_u32)P->gr[i].id).u((vb_u32)P->gr[i].ver).u(0);
    d8k_send(P, L, m.make(DN_SEND_CONNECT_INFO), true);
}
static void d8h_failed(D8Play *P, D8Link *L, DXHR hr)
{
    D8Out m;
    m.u((vb_u32)hr).blob(QByteArray());
    d8k_send(P, L, m.make(DN_CONNECT_FAILED), true);
    d8k_end(P, L);
}
/* a player that goes leaves its groups first, each told to the program (AddRemovePlayerGroup 0xFFFF0012: VB-TESTS/DEV-55
   r_dpser8, ih8 / ic8) */
static void d8p_leave_groups(D8Play *P, vb_i32 id, bool tell = true)
{
    for (auto &g : P->gr) {
        auto it = std::find(g.mem.begin(), g.mem.end(), id);
        if (it == g.mem.end()) continue;
        g.mem.erase(it);
        if (tell) d8p_ev(P, D8E_ADDREMOVE, (vb_i32)0xFFFF0012, id, g.id);
    }
}
/* a player leaves (the host): the others are told, the host's program too */
static void d8h_remove(D8Play *P, vb_i32 id, vb_i32 reason)
{
    D8Player *x = d8p_player(P, id);
    if (!x) return;
    d8p_leave_groups(P, id);
    P->pl.erase(P->pl.begin() + (x - P->pl.data()));
    d8p_desc_cur(P);
    if (!d8p_cs(P)) {
        D8Out m;
        m.u((vb_u32)id).u(++P->ntver).u(0).u((vb_u32)reason);
        d8s_all(P, m.make(DN_DESTROY_PLAYER));
    }
    d8p_ev(P, D8E_DESTROYPLAYER, id, reason);
}
static DXHR d8h_group(D8Play *P, int op, vb_i32 &gid, vb_i32 pid, const QString &name, const QByteArray &data, vb_i32 flags,
                      vb_i32 req = 0, vb_u32 ctx = 0);
static void d8v_local(D8Play *P);
static void d8s_voice(D8Play *P, D8Link *L, const QByteArray &p);

/* the host: CONNECT_INFO of a new player (MC-DPL8CS 2.2.1.1, 2.2.1.2) */
static void d8h_connect(D8Play *P, D8Link *L, const QByteArray &p)
{
    if (L->player) return;
    D8In r(p);
    vb_u32 flags = r.u(4), dnet = r.u(8);
    QString name = r.ws(12);
    QByteArray data = r.blob(20);
    QString pass = r.ws(28);
    QByteArray user = r.blob(36);
    QByteArray inst = r.guid(52), app = r.guid(68);
    if (r.bad) return;
    DXHR hr = DX_OK;
    bool peer = flags & 4;
    if (!d8_guidnull(inst) && d8_guidtxt(inst) != P->desc.inst) hr = DPNERR_INVALIDINSTANCE;
    else if (!d8_guidnull(app) && d8_guidtxt(app).compare(P->desc.app, Qt::CaseInsensitive)) hr = DPNERR_INVALIDAPPLICATION;
    else if (peer != !d8p_cs(P)) hr = DPNERR_INVALIDINTERFACE;
    else if (pass != ((P->desc.flags & DPNSESSION_REQUIREPASSWORD) ? P->desc.password : QString()))
        hr = DPNERR_INVALIDPASSWORD;             /* (a password to a session without one too: dpnet, rd43) */
    else if (P->desc.maxp > 0 && (vb_i32)P->pl.size() >= P->desc.maxp) hr = DPNERR_SESSIONFULL;
    else if (d8p_cs(P) || P->line) {             /* the server's program may refuse it (IndicateConnect; a peer too on a
                                                    line: r_dpser8) */
        D8Ev e; e.t = D8E_INDICATE; e.d = user; e.s1 = d8k_url(L); e.s2 = P->line ? d8_linedev(P) : d8_devurl(P->port);
        d8p_flush(P);
        if (d8p_fire(P, e)) hr = DPNERR_HOSTREJECTEDCONNECTION;
        if (L->st != D8K_UP || P->state != 2) return;
    }
    if (hr < 0) { d8h_failed(P, L, hr); return; }
    vb_i32 id = d8s_newid(P);
    L->player = id;
    D8Player np;
    np.id = id; np.name = name; np.data = data; np.lk = L; np.url = d8k_url(L);
    np.ver = (vb_i32)P->ntver; np.flags = peer ? NTF_PEER : NTF_CLIENT; np.dnet = (vb_i32)(dnet ? dnet : 7);
    P->pl.push_back(np);
    d8p_desc_cur(P);
    d8h_connectinfo(P, L, id);
    if (!d8p_cs(P)) {                            /* the others are told of it (ADD_PLAYER) */
        D8Out m;
        d8s_entry(m, id, 0, np.flags, np.ver, np.dnet, name, data, np.url);
        d8s_all(P, m.make(DN_ADD_PLAYER), id);
    }
    /* (its CreatePlayer: when it acknowledges the name table, ACK_CONNECT_INFO, as dpnet: after the new player's own
       CreatePlayer messages, rd42 "B:CreatePlayer Bob 2 3 5" before "A:CreatePlayer Bob 0 3 0") */
}
static void d8h_msg(D8Play *P, D8Link *L, vb_u32 t, const QByteArray &p)
{
    D8In r(p);
    vb_i32 from = L->player;
    if (t == DN_CONNECT_INFO) { d8h_connect(P, L, p); return; }
    if (!from) return;
    switch (t) {
    case DN_ACK_CONNECT_INFO:                    /* the others connect to it (and it learns the version) */
        d8p_ev(P, D8E_CREATEPLAYER, from);
        if (!d8p_cs(P)) {
            D8Out m;
            m.u((vb_u32)from).u(++P->ntver).u(0);
            QByteArray b = m.make(DN_INSTRUCT_CONNECT);
            for (auto &x : P->pl) if (x.id != P->me && x.lk) d8k_send(P, x.lk, b, true);
        }
        break;
    case DN_REQ_UPDATE_INFO: {                   /* a player (or a group) changes its name / data */
        r.base = 8;
        vb_u32 ctx = r.u(4); vb_i32 id = r.i(8); vb_u32 inf = r.u(12);
        QString name = r.ws(16); QByteArray data = r.blob(24);
        if (r.bad) return;
        if (D8Group *g = d8p_group(P, id)) {
            if (d8p_cs(P)) return;
            vb_i32 gid = g->id;
            d8h_group(P, 5, gid, 0, (inf & 1) ? name : g->name, (inf & 2) ? data : g->data, 0, from, ctx);
            return;
        }
        D8Player *x = d8p_player(P, from);
        if (!x) return;
        if (inf & 1) x->name = name;
        if (inf & 2) x->data = data;
        D8Out m;                                 /* (UPDATE_INFO as dpnet writes it: the context last) */
        m.u((vb_u32)from).u(++P->ntver).u(0).u(inf).blob(d8_wz(x->name)).blob(x->data).u((vb_u32)from).u(ctx);
        QByteArray b = m.make(DN_UPDATE_INFO);
        if (d8p_cs(P)) d8k_send(P, L, b, true);  /* (a client: only it hears of its own information) */
        else d8s_all(P, b);
        d8p_ev(P, D8E_INFO, (vb_i32)(d8p_cs(P) ? 0xFFFF0004 : 0xFFFF0010), from);
        break;
    }
    case DN_REQ_CREATE_GROUP: {
        r.base = 8;
        vb_u32 ctx = r.u(4), gflags = r.u(8), inf = r.u(12);
        QString name = (inf & 1) ? r.ws(16) : QString();
        QByteArray data = (inf & 2) ? r.blob(24) : QByteArray();
        if (r.bad || d8p_cs(P)) return;
        vb_i32 gid = 0;
        d8h_group(P, 1, gid, 0, name, data, (vb_i32)gflags, from, ctx);
        break;
    }
    case DN_REQ_ADD_PLAYER_TO_GROUP: case DN_REQ_DELETE_PLAYER_FROM_GROUP: case DN_REQ_DESTROY_GROUP: {
        vb_u32 ctx = r.u(4); vb_i32 gid = r.i(8), pid = r.i(12);
        if (r.bad || d8p_cs(P)) return;
        int op = t == DN_REQ_ADD_PLAYER_TO_GROUP ? 2 : t == DN_REQ_DELETE_PLAYER_FROM_GROUP ? 3 : 4;
        d8h_group(P, op, gid, pid, QString(), QByteArray(), 0, from, ctx);
        break;
    }
    case DN_INTEGRITY_CHECK_RESPONSE: case DN_NAMETABLE_VERSION: case DN_ACK_NAMETABLE_OP:
        break;
    case DN_REQ_INTEGRITY_CHECK: {               /* (a peer lost another: is it still there?) */
        vb_i32 target = r.i(8);
        D8Out m; m.u((vb_u32)from);
        d8s_to(P, target, m.make(DN_INTEGRITY_CHECK));
        break;
    }
    case DN_REQ_PROCESS_COMPLETION: {
        vb_u32 ctx = r.u(4);
        D8Ev e; e.t = D8E_RECEIVE; e.a = from; e.d = p.mid(8);
        d8p_ev(P, e);
        D8Out m; m.u(ctx);
        d8k_send(P, L, m.make(DN_PROCESS_COMPLETION), true);
        break;
    }
    default: break;
    }
}
/* the groups: the host makes the change, tells the others (a session of peers) and its own program; op 1 create, 2 add
   a player, 3 remove one, 4 destroy, 5 its info; req, ctx: the peer that asked, its context (its AsyncOpComplete) */
static DXHR d8h_group(D8Play *P, int op, vb_i32 &gid, vb_i32 pid, const QString &name, const QByteArray &data, vb_i32 flags,
                      vb_i32 req, vb_u32 ctx)
{
    D8Group *g = op == 1 ? nullptr : d8p_group(P, gid);
    if (op != 1 && !g) return DPNERR_INVALIDGROUP;
    if ((op == 2 || op == 3) && !d8p_player(P, pid)) return DPNERR_INVALIDPLAYER;
    vb_i32 rq = req ? req : P->me;
    QByteArray b;
    switch (op) {
    case 1: {
        gid = d8s_newid(P);
        P->gr.push_back(D8Group{ gid, name, data, flags, {}, (vb_i32)P->ntver, rq });
        D8Out m;
        m.u((vb_u32)rq).u(ctx);
        d8s_entry(m, gid, rq, NTF_GROUP | ((flags & 1) ? NTF_AUTODESTRUCT : 0), (vb_i32)P->ntver, 0, name, data, QString());
        b = m.make(DN_CREATE_GROUP);
        d8p_ev(P, D8E_CREATEGROUP, gid, 0);
        break;
    }
    case 2: {
        if (std::find(g->mem.begin(), g->mem.end(), pid) != g->mem.end()) return DPNERR_PLAYERALREADYINGROUP;
        g->mem.push_back(pid);
        D8Out m;
        m.u((vb_u32)gid).u((vb_u32)pid).u(++P->ntver).u(0).u((vb_u32)rq).u(ctx);
        b = m.make(DN_ADD_PLAYER_TO_GROUP);
        d8p_ev(P, D8E_ADDREMOVE, (vb_i32)0xFFFF0001, pid, gid);
        break;
    }
    case 3: {
        auto it = std::find(g->mem.begin(), g->mem.end(), pid);
        if (it == g->mem.end()) return DPNERR_PLAYERNOTINGROUP;
        g->mem.erase(it);
        D8Out m;
        m.u((vb_u32)gid).u((vb_u32)pid).u(++P->ntver).u(0).u((vb_u32)rq).u(ctx);
        b = m.make(DN_DELETE_PLAYER_FROM_GROUP);
        d8p_ev(P, D8E_ADDREMOVE, (vb_i32)0xFFFF0012, pid, gid);
        break;
    }
    case 4: {
        std::vector<vb_i32> mem = g->mem;       /* (its players leave it first: AddRemovePlayerGroup, r_dpser8) */
        P->gr.erase(P->gr.begin() + (g - P->gr.data()));
        D8Out m;
        m.u((vb_u32)gid).u(++P->ntver).u(0).u((vb_u32)rq).u(ctx);
        b = m.make(DN_DESTROY_GROUP);
        for (vb_i32 x : mem) d8p_ev(P, D8E_ADDREMOVE, (vb_i32)0xFFFF0012, x, gid);
        d8p_ev(P, D8E_DESTROYGROUP, gid, 1);
        break;
    }
    case 5: {
        g->name = name; g->data = data;
        D8Out m;
        m.u((vb_u32)gid).u(++P->ntver).u(0).u(3).blob(d8_wz(name)).blob(data).u((vb_u32)rq).u(ctx);
        b = m.make(DN_UPDATE_INFO);
        d8p_ev(P, D8E_INFO, (vb_i32)0xFFFF000C, gid);
        break;
    }
    default: return DXE_INVALIDARG;
    }
    if (!d8p_cs(P)) d8s_all(P, b);
    return DX_OK;
}

/* ---------------------------------------------------------------- the session: the others (a peer, a client) */
static void d8p_order_destroy(D8Play *P, vb_i32 reason_others, vb_i32 reason_me, bool terminate, DXHR hr,
                              const QByteArray &tdata = QByteArray())
{
    /* the players leave the program's view: the others in their order, then its own (rd42, rd43) */
    for (auto &x : P->pl) if (x.id != P->me && !P->pendcp.count(x.id)) { d8p_leave_groups(P, x.id); d8p_ev(P, D8E_DESTROYPLAYER, x.id, reason_others); }
    if (terminate) { D8Ev e; e.t = D8E_TERMINATE; e.a = hr; e.d = tdata; d8p_ev(P, e); }
    if (P->me && d8p_player(P, P->me)) { d8p_leave_groups(P, P->me); d8p_ev(P, D8E_DESTROYPLAYER, P->me, reason_me); }
    for (auto &g : P->gr) d8p_ev(P, D8E_DESTROYGROUP, g.id, 3);
}
static void d8p_end_session(D8Play *P)
{
    for (auto &l : P->lk) d8k_end(P, l.get());
    d8p_sockets_close(P);
    P->state = 0; P->pl.clear(); P->gr.clear(); P->pendcp.clear(); P->me = P->hostid = 0; P->host = false;
}
static void d8s_bind_svr(D8Play *P);
/* the host left a session that migrates (DPNSESSION_MIGRATE_HOST): the oldest player that is left (the lowest version
   of the name table) is the host (MC-DPL8CS 3.2.5.4); it tells the others (HOST_MIGRATE). The program sees the old
   host go (DestroyPlayer, reason) and HostMigrate (VB6 oracle rd55) */
static bool d8p_migrate(D8Play *P, vb_i32 reason)
{
    if (P->kind != 0 || P->state != 2 || !(P->desc.flags & DPNSESSION_MIGRATE_HOST) || P->host) return false;
    vb_i32 old = P->hostid;
    const D8Player *n = nullptr;
    for (auto &x : P->pl)
        if (x.id != old && (!n || x.ver < n->ver || (x.ver == n->ver && (vb_u32)x.id < (vb_u32)n->id))) n = &x;
    if (!n) return false;
    vb_i32 nh = n->id;
    if (D8Player *o = d8p_player(P, old)) {
        for (auto &g : P->gr) g.mem.erase(std::remove(g.mem.begin(), g.mem.end(), old), g.mem.end());
        P->pl.erase(P->pl.begin() + (o - P->pl.data()));
    }
    d8p_desc_cur(P);
    d8p_ev(P, D8E_DESTROYPLAYER, old, reason);
    P->hostid = nh;
    for (auto &x : P->pl) { x.flags &= ~NTF_HOST; if (x.id == nh) x.flags |= NTF_HOST; }
    if (nh == P->me) {                           /* this peer is the host now */
        P->host = true;
        P->hl = nullptr;
        for (auto &x : P->pl) if (x.id != P->me) P->ntidx = std::max<vb_u32>(P->ntidx, (vb_u32)((x.id ^ d8_rd(d8_guidbin(P->desc.inst), 0)) & 0xFFFFF));
        for (auto &g : P->gr) P->ntidx = std::max<vb_u32>(P->ntidx, (vb_u32)((g.id ^ d8_rd(d8_guidbin(P->desc.inst), 0)) & 0xFFFFF));
        d8s_bind_svr(P);
        D8Out m;
        m.u((vb_u32)old).u((vb_u32)nh);
        d8s_all(P, m.make(DN_HOST_MIGRATE));
        d8s_all(P, D8Out().make(DN_HOST_MIGRATE_COMPLETE));
    } else {
        D8Player *x = d8p_player(P, nh);
        P->hl = x ? x->lk : nullptr;
    }
    d8p_ev(P, D8E_HOSTMIGRATE, nh);
    return true;
}
static void d8p_lost(D8Play *P, DXHR hr, vb_i32 reason = 2)   /* the link to the host ended */
{
    if (P->state == 2 && d8p_migrate(P, reason)) return;
    if (P->state == 1) {                         /* (still connecting: the connection failed) */
        d8p_end_session(P);
        D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = DPNERR_NORESPONSE;
        d8p_ev(P, e);
        return;
    }
    if (P->kind == 1) { D8Ev e; e.t = D8E_TERMINATE; e.a = hr; d8p_ev(P, e); }
    else d8p_order_destroy(P, 1, 2, true, hr);
    d8p_end_session(P);
}
/* a peer connecting: it is in the session when every other peer has connected to it (SEND_PLAYER_DPNID) */
static void d8c_complete(D8Play *P)
{
    if (P->state != 1 || !P->gotc2 || !P->waitc4.empty()) return;
    P->state = 2;
    if (P->kind == 0) {                          /* (its players told already: its own and the host's with the name table,
                                                    the others as they connected to it) the groups (rd42) */
        for (auto &g : P->gr) {
            d8p_ev(P, D8E_CREATEGROUP, g.id, 0);
            for (vb_i32 m : g.mem) d8p_ev(P, D8E_ADDREMOVE, (vb_i32)0xFFFF0001, m, g.id);
        }
    }
    D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = DX_OK;
    d8p_ev(P, e);
}
static void d8c_connectinfo(D8Play *P, D8Link *L, const QByteArray &p)   /* SEND_CONNECT_INFO (MC-DPL8CS 2.2.1.4) */
{
    if (P->state != 1 || L != P->hl || P->gotc2) return;
    D8In r(p);
    D8Desc d = d8s_rddesc(r, 12);
    vb_i32 me = r.i(92);
    vb_u32 ver = r.u(96), ne = r.u(104), nm = r.u(108);
    if (r.bad || ne > 100000 || nm > 1000000) return;
    std::vector<D8Player> pl;
    std::vector<D8Group> gr;
    vb_i32 host = 0;
    for (vb_u32 i = 0; i < ne; i++) {
        D8Ent e = d8s_rdentry(r, 112 + 48 * (int)i);
        if (r.bad) return;
        if (e.flags & NTF_GROUP) { gr.push_back(D8Group{ e.id, e.name, e.data, (e.flags & NTF_AUTODESTRUCT) ? 1 : 0, {}, e.ver, e.owner }); continue; }
        if (e.flags & NTF_ALLPLAYERS) continue;
        D8Player x;
        x.id = e.id; x.name = e.name; x.data = e.data; x.url = e.url; x.ver = e.ver; x.flags = e.flags; x.dnet = e.dnet;
        if (e.flags & NTF_HOST) host = e.id;
        if (e.id == me) { x.name = P->myname; x.data = P->mydata; }
        pl.push_back(x);
    }
    for (vb_u32 i = 0; i < nm; i++) {
        int at = 112 + 48 * (int)ne + 16 * (int)i;
        vb_i32 pid = r.i(at), gid = r.i(at + 4);
        for (auto &g : gr) if (g.id == gid) g.mem.push_back(pid);
    }
    if (r.bad || !host) return;
    P->me = me; P->hostid = host; P->ntver = ver; P->gotc2 = true;
    QString pass = P->desc.password;
    P->desc = d;
    if (!(d.flags & DPNSESSION_REQUIREPASSWORD)) P->desc.password.clear();
    else if (P->desc.password.isEmpty()) P->desc.password = pass;
    P->pl = pl;
    P->gr = gr;
    L->player = host;
    if (D8Player *h = d8p_player(P, host)) h->lk = L;
    /* a peer: its own player and the host's with the name table (dpnet: before the host's CreatePlayer of it and the
       other peers': rd42 "C:CreatePlayer Carl 2 3 5" first), the other peers as they connect to it */
    if (P->kind == 0) {
        d8p_ev(P, D8E_CREATEPLAYER, me);
        d8p_ev(P, D8E_CREATEPLAYER, host);
    }
    d8k_send(P, L, D8Out().make(DN_ACK_CONNECT_INFO), true);
    P->waitc4.clear();
    if (P->kind == 0)
        for (auto &x : P->pl) if (x.id != me && x.id != host) P->waitc4.insert(x.id);
    for (auto &l : P->lk)                        /* (peers whose DPNID came before this) */
        if (l->player && P->waitc4.erase(l->player)) if (D8Player *x = d8p_player(P, l->player)) {
            x->lk = l.get();
            d8p_ev(P, D8E_CREATEPLAYER, x->id);
        }
    d8c_complete(P);
}
static void d8c_msg(D8Play *P, D8Link *L, vb_u32 t, const QByteArray &p)
{
    D8In r(p);
    switch (t) {
    case DN_SEND_CONNECT_INFO: d8c_connectinfo(P, L, p); break;
    case DN_CONNECT_FAILED: {
        if (P->state != 1 || L != P->hl) return;
        DXHR hr = (DXHR)r.u(4);
        QByteArray reply = r.blob(8);
        d8p_end_session(P);
        D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = hr; e.d = reply;
        d8p_ev(P, e);
        break;
    }
    case DN_SEND_PLAYER_DPNID: {                 /* a peer that connected to this one: who it is */
        vb_i32 id = r.i(4);
        if (r.bad || L->out) return;
        L->player = id;
        if (D8Player *x = d8p_player(P, id)) x->lk = L;
        if (P->waitc4.erase(id)) {
            d8p_ev(P, D8E_CREATEPLAYER, id);
            d8c_complete(P);
        }
        break;
    }
    case DN_INSTRUCT_CONNECT: {                  /* the host: connect to a new peer */
        vb_i32 id = r.i(4);
        P->ntver = std::max(P->ntver, r.u(8));
        if (r.bad || id == P->me || P->kind != 0) return;
        D8Player *x = d8p_player(P, id);
        if (!x || x->lk) return;
        D8Addr a;
        d8_parse(&a, x->url);
        QString ip = a.host(); int port = a.port();
        char rip[16];
        if (ip.isEmpty() || !port || lbnet_resolve(ip.toLatin1().constData(), rip)) {
            D8Out m; m.u((vb_u32)id);
            d8k_send(P, P->hl, m.make(DN_INSTRUCTED_CONNECT_FAILED), true);
            return;
        }
        D8Link *K = d8k_connect(P, QString::fromLatin1(rip), port);
        K->player = id;
        x->lk = K;
        break;
    }
    case DN_ADD_PLAYER: {                        /* a new peer (the host tells) */
        D8Ent e = d8s_rdentry(r, 4);
        if (r.bad || d8p_player(P, e.id)) return;
        D8Player x;
        x.id = e.id; x.name = e.name; x.data = e.data; x.url = e.url; x.ver = e.ver; x.flags = e.flags; x.dnet = e.dnet;
        P->ntver = std::max(P->ntver, (vb_u32)e.ver);
        P->pl.push_back(x);
        if (P->kind == 0) d8p_desc_cur(P);       /* (the players of the description, as the host's: rd55) */
        /* (a peer in the session: its CreatePlayer when it is connected to, d8s_up; rd42 "B:CreatePlayer Carl" after C's) */
        if (P->kind == 0 && P->state == 2) P->pendcp.insert(x.id);
        else d8p_ev(P, D8E_CREATEPLAYER, x.id);
        break;
    }
    case DN_DESTROY_PLAYER: {
        vb_i32 id = r.i(4), reason = r.i(16);
        D8Player *x = d8p_player(P, id);
        if (r.bad || !x) return;
        if (x->lk && x->lk != P->hl) d8k_end(P, x->lk);
        d8p_leave_groups(P, id, !P->pendcp.count(id));
        x = d8p_player(P, id);
        P->pl.erase(P->pl.begin() + (x - P->pl.data()));
        if (P->kind == 0) d8p_desc_cur(P);
        if (!P->pendcp.erase(id)) d8p_ev(P, D8E_DESTROYPLAYER, id, reason);   /* (one never told of: nothing) */
        break;
    }
    case DN_UPDATE_INFO: {                       /* (dpnid version notused flags name data requesting context) */
        vb_i32 id = r.i(4); vb_u32 inf = r.u(16);
        QString name = r.ws(20); QByteArray data = r.blob(28);
        vb_i32 req = r.i(36);
        if (r.bad) return;
        if (D8Group *g = d8p_group(P, id)) {
            if (inf & 1) g->name = name;
            if (inf & 2) g->data = data;
            auto it = req == P->me ? P->greq.find((vb_i32)r.u(40)) : P->greq.end();
            d8p_ev(P, D8E_INFO, (vb_i32)0xFFFF000C, id);
            if (it != P->greq.end()) { if (it->second) d8p_ev(P, D8E_ASYNC, it->second, DX_OK); P->greq.erase(it); }
            break;
        }
        if (req == P->me && id == P->me) break;  /* (its own: the program heard of it at SetPeerInfo) */
        if (D8Player *x = d8p_player(P, id)) { if (inf & 1) x->name = name; if (inf & 2) x->data = data; }
        d8p_ev(P, D8E_INFO, (vb_i32)(P->kind == 1 ? 0xFFFF0015 : 0xFFFF0010), P->kind == 1 ? 0 : id);
        break;
    }
    case DN_CREATE_GROUP: case DN_ADD_PLAYER_TO_GROUP: case DN_DELETE_PLAYER_FROM_GROUP: case DN_DESTROY_GROUP: {
        vb_i32 req = 0; vb_u32 ctx = 0;
        if (t == DN_CREATE_GROUP) {
            req = r.i(4); ctx = r.u(8);
            D8Ent e = d8s_rdentry(r, 12);
            if (r.bad || d8p_group(P, e.id)) return;
            P->gr.push_back(D8Group{ e.id, e.name, e.data, (e.flags & NTF_AUTODESTRUCT) ? 1 : 0, {}, e.ver, e.owner });
            d8p_ev(P, D8E_CREATEGROUP, e.id, 0);
        } else if (t == DN_DESTROY_GROUP) {
            vb_i32 gid = r.i(4);
            req = r.i(16); ctx = r.u(20);
            D8Group *g = d8p_group(P, gid);
            if (r.bad || !g) return;
            std::vector<vb_i32> mem = g->mem;   /* (its players leave it first: AddRemovePlayerGroup, r_dpser8) */
            P->gr.erase(P->gr.begin() + (g - P->gr.data()));
            for (vb_i32 x : mem) d8p_ev(P, D8E_ADDREMOVE, (vb_i32)0xFFFF0012, x, gid);
            d8p_ev(P, D8E_DESTROYGROUP, gid, 1);
        } else {
            vb_i32 gid = r.i(4), pid = r.i(8);
            req = r.i(20); ctx = r.u(24);
            D8Group *g = d8p_group(P, gid);
            if (r.bad || !g) return;
            bool add = t == DN_ADD_PLAYER_TO_GROUP;
            if (add) g->mem.push_back(pid); else g->mem.erase(std::remove(g->mem.begin(), g->mem.end(), pid), g->mem.end());
            d8p_ev(P, D8E_ADDREMOVE, (vb_i32)(add ? 0xFFFF0001 : 0xFFFF0012), pid, gid);
        }
        if (req == P->me) {                      /* (the answer to this peer's request) */
            auto it = P->greq.find((vb_i32)ctx);
            if (it != P->greq.end()) { if (it->second) d8p_ev(P, D8E_ASYNC, it->second, DX_OK); P->greq.erase(it); }
        }
        break;
    }
    case 0xCF: {                                 /* the application description changed (SetApplicationDesc) */
        D8Desc d = d8s_rddesc(r, 4);
        if (r.bad) return;
        QString pass = P->desc.password;
        P->desc.session = d.session; P->desc.maxp = d.maxp; P->desc.flags = d.flags;
        P->desc.password = (d.flags & DPNSESSION_REQUIREPASSWORD) ? (d.password.isEmpty() ? pass : d.password) : QString();
        d8p_ev(P, D8E_APPDESC);
        break;
    }
    case DN_TERMINATE_SESSION: {                 /* the host ends it for this player (DestroyPeer, TerminateSession) */
        QByteArray data = r.blob(4);
        if (P->kind == 0) d8p_order_destroy(P, 1, 4, false, 0);
        D8Ev e; e.t = D8E_TERMINATE; e.a = DPNERR_HOSTTERMINATEDSESSION; e.d = data;
        d8p_ev(P, e);
        d8p_end_session(P);
        break;
    }
    case DN_HOST_MIGRATE: {                      /* a new host (the others found it gone first: it is told here) */
        vb_i32 old = r.i(4), nh = r.i(8);
        if (r.bad) return;
        if (P->hostid == old && d8p_player(P, old)) {   /* (this one still had the old host: it leaves now) */
            if (D8Player *o = d8p_player(P, old)) {
                if (o->lk) d8k_end(P, o->lk);
                for (auto &g : P->gr) g.mem.erase(std::remove(g.mem.begin(), g.mem.end(), old), g.mem.end());
                P->pl.erase(P->pl.begin() + (o - P->pl.data()));
            }
            d8p_desc_cur(P);
            d8p_ev(P, D8E_DESTROYPLAYER, old, 1);
            P->hostid = nh;
            d8p_ev(P, D8E_HOSTMIGRATE, nh);
        }
        P->hostid = nh;
        P->hl = L;
        D8Out m; m.u(P->ntver).u(0);
        d8k_send(P, L, m.make(DN_NAMETABLE_VERSION), true);
        break;
    }
    case DN_REQ_NAMETABLE_OP: {                  /* (nothing newer here) */
        D8Out m; m.u(0);
        d8k_send(P, L, m.make(DN_ACK_NAMETABLE_OP), true);
        break;
    }
    case DN_INTEGRITY_CHECK: {
        D8Out m; m.u(r.u(4));
        d8k_send(P, L, m.make(DN_INTEGRITY_CHECK_RESPONSE), true);
        break;
    }
    case DN_REQ_PROCESS_COMPLETION: {
        vb_u32 ctx = r.u(4);
        D8Ev e; e.t = D8E_RECEIVE; e.a = P->kind == 1 ? 0 : L->player; e.d = p.mid(8);
        d8p_ev(P, e);
        D8Out m; m.u(ctx);
        d8k_send(P, L, m.make(DN_PROCESS_COMPLETION), true);
        break;
    }
    case DN_RESYNC_VERSION: case DN_HOST_MIGRATE_COMPLETE: case DN_NAMETABLE_VERSION: case DN_PROCESS_COMPLETION:
    case DN_CONNECT_ATTEMPT_FAILED:
        break;
    default: break;
    }
}
/* what comes on a link: data for the program, a message of the session, voice */
static void d8s_msg(D8Play *P, D8Link *L, const QByteArray &p, bool u1, bool u2)
{
    if (P->closing) return;                      /* (Close: only the links are finished) */
    if (u2) { d8s_voice(P, L, p); return; }
    if (!u1) {                                   /* DN_SEND_DATA: the program's data */
        if (P->state != 2 || !L->player) return;
        D8Ev e; e.t = D8E_RECEIVE; e.a = P->kind == 1 ? 0 : L->player; e.d = p;
        d8p_ev(P, e);
        return;
    }
    if (p.size() < 4) return;
    vb_u32 t = d8_rd(p, 0);
    static int trace = qEnvironmentVariableIntValue("LINBASIC_DP8_TRACE");
    if (trace) fprintf(stderr, "dp8 <- %s:%d %s\n", L->ip.toLatin1().constData(), L->port, p.toHex(' ').constData());
    if (P->host) d8h_msg(P, L, t, p);
    else d8c_msg(P, L, t, p);
}
static void d8s_up(D8Play *P, D8Link *L)        /* a link came up */
{
    if (P->host || !L->out) return;
    if (L == P->hl && P->state == 1) {           /* to the host: CONNECT_INFO (MC-DPL8CS 2.2.1.2) */
        D8Out m;
        m.u(P->kind == 0 ? 4 : 2).u(7);
        m.blob(d8_wz(P->myname)).blob(P->mydata).blob(d8_wz(P->connpass)).blob(P->connuser).blob(QByteArray());
        m.raw(d8_guidbin(P->desc.inst.isEmpty() ? QString("{00000000-0000-0000-0000-000000000000}") : P->desc.inst));
        m.raw(d8_guidbin(P->desc.app));
        m.blob(QByteArray());                    /* (no alternate addresses) */
        d8k_send(P, L, m.make(DN_CONNECT_INFO), true);
        return;
    }
    if (L->player && P->kind == 0) {             /* to a new peer (INSTRUCT_CONNECT): who this one is */
        D8Out m; m.u((vb_u32)P->me);
        d8k_send(P, L, m.make(DN_SEND_PLAYER_DPNID), true);
        if (P->pendcp.erase(L->player)) d8p_ev(P, D8E_CREATEPLAYER, L->player);
    }
}
static void d8s_down(D8Play *P, D8Link *L)      /* a link ended (the other closed it, or it was lost) */
{
    vb_i32 reason = L->why == 1 ? 1 : 2;         /* (DPNDESTROYPLAYERREASON_NORMAL, _CONNECTIONLOST) */
    if (P->host) {
        if (L->player && P->state == 2 && d8p_player(P, L->player) && L->player != P->me) d8h_remove(P, L->player, reason);
        return;
    }
    if (L == P->hl) {
        if (P->state == 1 && !P->gotc2) {        /* (no answer, or the host refused) */
            d8p_end_session(P);
            D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = DPNERR_NORESPONSE;
            d8p_ev(P, e);
            return;
        }
        d8p_lost(P, DPNERR_CONNECTIONLOST, reason);
        return;
    }
    if (D8Player *x = L->player ? d8p_player(P, L->player) : nullptr)
        if (x->lk == L) x->lk = nullptr;         /* (another peer: the host tells when it leaves) */
}

/* ---------------------------------------------------------------- the enumerations ([MC-DPLHP]) */
static QString d8s_svrdir()
{
    QString d = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/linbasic-studio/dplay8-dpnsvr";
    QDir().mkpath(d);
    return d;
}
/* the host on the port of DPNSVR (6073), shared by the sessions of the computer; each has an entry in a folder, so that
   a query that came to one reaches the others (as dpnsvr.exe passes it on) */
static void d8s_bind_svr(D8Play *P)
{
    long long ds = lbnet_open(1);
    if (ds != -1 && (lbnet_udp_share(ds) || lbnet_bind(ds, "", DP8_DPNSVR_PORT))) { lbnet_close(ds); ds = -1; }
    P->ds = ds;
    P->svrfile = d8s_svrdir() + "/" + QString::number(P->port);
    QFile f(P->svrfile);
    if (f.open(QIODevice::WriteOnly)) f.write(QByteArray::number(QCoreApplication::applicationPid()));
}
static void d8h_enumq(D8Play *P, const QString &ip, int port, const QByteArray &b, bool viasvr)
{
    if (b.size() < 5 || P->state != 2 || !P->host) return;
    quint16 pl = (quint16)((uchar)b[2] | (uchar)b[3] << 8);
    int type = (uchar)b[4], o = 5;
    if (type == 1) {
        if (b.size() < 21) return;
        QString g = d8_guidtxt(b.mid(5, 16));
        o = 21;
        if (!d8_guidnull(b.mid(5, 16)) && g.compare(P->desc.app, Qt::CaseInsensitive)) return;
    }
    qint64 now = d8_now();
    for (auto it = P->queried.begin(); it != P->queried.end();) { if (now - it->second > 5000) it = P->queried.erase(it); else ++it; }
    QString qk = QString("q%1:%2").arg(port).arg(pl);   /* (the same query by more ways: one answer) */
    if (P->queried.count(qk)) return;
    P->queried[qk] = now;
    QString ek = QString("e%1").arg(port);      /* (one message for an enumeration, however many times it asks; on a
                                                    line one for each query: r_dpser8) */
    if (!P->queried.count(ek) || P->line) {
        P->queried[ek] = now;
        D8Ev e; e.t = D8E_ENUMQ; e.d = b.mid(o);
        e.s1 = P->line ? d8_spurl(P->linesp) : d8_hosturl(ip, port); e.s2 = P->line ? d8_linedev(P) : d8_devurl(P->port);
        d8p_ev(P, e);
    } else P->queried[ek] = now;
    D8Out m;                                     /* EnumResponse (MC-DPLHP 2.2.2), from the session's port */
    m.blob(QByteArray());
    D8Desc d = P->desc;
    m.u(0x50).u((vb_u32)d.flags).u((vb_u32)d.maxp).u((vb_u32)d.cur);
    m.blob(d8_wz(d.session)).blob(QByteArray()).blob(QByteArray()).blob(QByteArray());
    m.raw(d8_guidbin(d.inst)).raw(d8_guidbin(d.app));
    QByteArray r = m.make(0);
    r[0] = 0; r[1] = 3; r[2] = (char)(pl & 0xFF); r[3] = (char)(pl >> 8);
    if (P->line) { dpl_write(P->line, dpl_frame(true, 0x20 | (pl & 0x1F), r.mid(4))); return; }
    lbnet_sendto(P->us, ip.toLatin1().constData(), port, r.constData(), (int)r.size());
    if (viasvr) {                                /* (the other sessions of this computer: as dpnsvr.exe) */
        QDir dir(d8s_svrdir());
        for (const QString &f : dir.entryList(QDir::Files)) {
            int op = f.toInt();
            if (op <= 0 || op == P->port) continue;
            QByteArray fw("LBSV");
            char ip4[16]; snprintf(ip4, sizeof ip4, "%s", ip.toLatin1().constData());
            fw += ip.toLatin1(); fw += '\0'; d8_le(fw, (vb_u32)port); fw += b;
            lbnet_sendto(P->us, "127.0.0.1", op, fw.constData(), (int)fw.size());
        }
    }
}
static void d8e_response(D8Play *P, D8Enum &E, const QString &ip, int port, const QByteArray &b)
{
    if (b.size() < 4 + 4 * 14 + 32 || b[1] != 3) return;
    quint16 pl = (quint16)((uchar)b[2] | (uchar)b[3] << 8);
    auto it = E.sent.find(pl);
    if (it == E.sent.end()) return;
    QByteArray m = b;                            /* (read with the offsets of the session's messages: from byte 4) */
    D8In r(m);
    D8Desc d;
    QByteArray reply = r.blob(4);
    d.flags = r.i(16); d.maxp = r.i(20); d.cur = r.i(24);
    d.session = r.ws(28);
    d.inst = d8_guidtxt(r.guid(60)); d.app = d8_guidtxt(r.guid(76));
    if (r.bad) return;
    char lip[16]; int lport = 0;
    if (!E.online) lbnet_name(E.s, 0, lip, &lport);
    D8Ev e; e.t = D8E_ENUMR; e.desc = d; e.a = (vb_i32)std::max<qint64>(0, d8_now() - it->second);
    e.s1 = E.online ? d8_spurl(P->linesp) : d8_hosturl(ip, port); e.s2 = E.online ? d8_linedev(P) : d8_devurl(lport); e.d = reply;
    if (E.online && P->line && P->line->modem) e.s1 += ";phonenumber=" + d8_esc(P->line->phone);   /* (r_dpmdm8) */
    d8p_ev(P, e);
}
static void d8e_tick(D8Play *P)
{
    qint64 now = d8_now();
    for (size_t i = 0; i < P->enums.size();) {
        D8Enum &E = P->enums[i];
        if (E.byconnect) {
            if (P->state != 1) { d8p_ev(P, D8E_ASYNC, E.h, DPNHR(0x150)); P->enums.erase(P->enums.begin() + (long)i); continue; }
            i++;
            continue;
        }
        char buf[65536], ip[16]; int port = 0;
        for (; !E.online;) {                     /* the answers */
            int n = lbnet_recvfrom(E.s, buf, sizeof buf, ip, &port);
            if (n == -10035) break;
            if (n <= 0) { if (n == 0 || n == -10054 || n == -10040) continue; break; }
            if (n >= 4 && buf[0] == 0) d8e_response(P, E, QString::fromLatin1(ip), port, QByteArray(buf, n));
        }
        if (E.online && P->line && P->line->modem && P->line->st != DPL_CONNECTED) { E.next = now; i++; continue; }   /* (the call first) */
        if ((E.endless || E.left > 0) && now >= E.next) {   /* the queries */
            QByteArray q;
            E.payload++;
            q += (char)0; q += (char)2; q += (char)(E.payload & 0xFF); q += (char)(E.payload >> 8);
            QByteArray g = d8_guidbin(E.app);
            if (E.app.isEmpty() || d8_guidnull(g)) q += (char)2;
            else { q += (char)1; q += g; }
            q += E.user;
            if (E.online) {                      /* (the line: the key of the query 1-31 in the kind of its frame) */
                if (E.payload > 31) E.payload = 1;
                q[2] = (char)E.payload; q[3] = 0;
                if (P->line) dpl_write(P->line, dpl_frame(true, 0x60 | E.payload, q.mid(4)));
            }
            E.sent[E.payload] = now;
            while (E.sent.size() > 64) E.sent.erase(E.sent.begin());
            if (!E.online) for (auto &t : E.to) lbnet_sendto(E.s, t.first.toLatin1().constData(), t.second, q.constData(), (int)q.size());
            if (!E.endless) E.left--;
            E.next = now + E.retry;
            /* (on a line dpnet's enumeration does not end by its timeout - still going 40 s after its last query in
               r_dpmdm8, 3.5 s in r_dpser8: the Connect that ends it, Cancel or Close) */
            if (!E.endless && E.left == 0) E.end = E.timeout < 0 || E.online ? -1 : now + E.timeout;
        }
        if (!E.endless && E.left == 0 && E.end >= 0 && now >= E.end) {
            d8p_ev(P, D8E_ASYNC, E.h, DX_OK);
            lbnet_close(E.s);
            P->enums.erase(P->enums.begin() + (long)i);
            continue;
        }
        i++;
    }
}

/* ---------------------------------------------------------------- the timer: the sockets, then the messages */
static void d8p_udp(D8Play *P, long long s, bool svr)
{
    char buf[65536], ip[16];
    int port = 0, g = P->gen;
    for (int k = 0; k < 256 && s != -1 && P->gen == g; k++) {
        int n = lbnet_recvfrom(s, buf, sizeof buf, ip, &port);
        if (n == -10035) break;
        if (n <= 0) { if (n == 0 || n == -10054 || n == -10040) continue; break; }   /* (Windows: ICMP of a port that was closed) */
        QByteArray b(buf, n);
        QString from = QString::fromLatin1(ip);
        if (n >= 2 && buf[0] == 0) { if (buf[1] == 2) d8h_enumq(P, from, port, b, svr); continue; }
        if (n > 9 && !memcmp(buf, "LBSV", 4)) {  /* (a query passed on by another session's DPNSVR) */
            int z = b.indexOf('\0', 4);
            if (z < 0 || z + 5 > n) continue;
            QString qip = QString::fromLatin1(b.mid(4, z - 4));
            int qport = (int)d8_rd(b, z + 1);
            QByteArray q = b.mid(z + 5);
            if (q.size() >= 2 && q[0] == 0 && q[1] == 2) d8h_enumq(P, qip, qport, q, false);
            continue;
        }
        if (svr) continue;
        d8k_rx(P, from, port, b);
    }
}
static void d8p_io(D8Play *P)
{
    P->gone.clear();
    if (P->us == -1 && !P->line) return;
    int g = P->gen;
    if (P->line) d8_line_io(P);
    if (P->gen != g) return;
    if (P->us != -1) d8p_udp(P, P->us, false);
    if (P->gen != g) return;
    if (P->ds != -1) d8p_udp(P, P->ds, true);
    if (P->gen != g) return;
    qint64 now = d8_now();
    for (size_t i = 0; i < P->lk.size(); i++) {
        d8k_tick(P, P->lk[i].get(), now);
        if (P->gen != g) return;
    }
    for (size_t i = 0; i < P->lk.size();) {      /* (links down a while: gone; their last acknowledgements were sent) */
        D8Link *L = P->lk[i].get();
        if (L->st == D8K_DOWN && L->spent && now - L->downat > 3000) {
            for (auto &x : P->pl) if (x.lk == L) x.lk = nullptr;
            if (P->hl == L) P->hl = nullptr;
            P->lk.erase(P->lk.begin() + (long)i);
            continue;
        }
        i++;
    }
    if (P->state == 1 && now > P->conndue) {    /* (no session: dpnet gives up) */
        d8p_end_session(P);
        D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = DPNERR_NORESPONSE;
        d8p_ev(P, e);
    }
}
static void d8p_tick(D8Play *P)
{
    if (P->delivering) return;                   /* (a message is running: the next tick) */
    d8p_io(P);
    d8e_tick(P);
    d8v_local(P);
    if (!P->q.empty()) d8p_flush(P, false);      /* (the object may be gone after this) */
}
/* a member that waits (DPNOP_SYNC): the sockets and the messages until done(), or ms */
template <class F> static void d8p_wait(D8Play *P, F done, int ms)
{
    qint64 end = d8_now() + ms;
    while (!done() && d8_now() < end) {
        d8p_io(P);
        d8e_tick(P);
        if (!P->q.empty()) d8p_flush(P);
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QThread::msleep(2);
    }
}

/* (voice on the links, USER_2 frames: d8s_voice of dx8_voice.inc) */

/* ---------------------------------------------------------------- the members (Peer, Client, Server) */
static DXHR d8p_new(int kind, const char *iface, dxif **ret)
{
    D8Play *P = new D8Play;
    P->kind = kind;
    *ret = dx8_new(iface, P);
    if (!*ret) return DXE_OUTOFMEMORY;
    P->owner = (*ret)->owner;
    return DX_OK;
}
DXM8(IDirectX8, DirectPlayPeerCreate)(dxif *self, dxif **ret) { (void)self; return d8p_new(0, "DirectPlay8Peer", ret); }
DXM8(IDirectX8, DirectPlayClientCreate)(dxif *self, dxif **ret) { (void)self; return d8p_new(1, "DirectPlay8Client", ret); }
DXM8(IDirectX8, DirectPlayServerCreate)(dxif *self, dxif **ret) { (void)self; return d8p_new(2, "DirectPlay8Server", ret); }

#define DPLAY(self) D8Play *P = d8_play(self); if (!P) return DXE_INVALIDARG
#define DPINIT(self) DPLAY(self); if (!P->inited) return DPNERR_UNINITIALIZED
#define DPCONN(self) DPINIT(self); if (P->state != 2) return DPNERR_NOCONNECTION

static DXHR d8p_register(dxif *self, dxif *event)
{
    DPLAY(self);
    if (P->inited) return DPNERR_ALREADYINITIALIZED;
    if (!event || !event->owner) return DXE_INVALIDARG;
    vb_oaddref(event->owner);
    P->sink = event->owner;
    P->inited = true;
    d8p_start(P);
    return DX_OK;
}
static DXHR d8p_unregister(dxif *self)
{
    DPLAY(self);
    if (P->sink) { vbobj s = P->sink; P->sink = nullptr; vb_orelease(s); }
    P->q.clear();
    return DX_OK;
}
/* Close: the program sees the players leave (they are its messages before Close returns), then the object is as new */
static DXHR d8p_close(dxif *self, bool terminate = false, const QByteArray &tdata = QByteArray())
{
    DPLAY(self);
    if (!P->inited) return DX_OK;
    vbobj o = P->owner;
    vb_oaddref(o);
    for (auto &E : P->enums) { d8p_ev(P, D8E_ASYNC, E.h, DPNERR_USERCANCEL); lbnet_close(E.s); }
    P->enums.clear();
    if (P->state == 1) {
        /* connecting: ConnectComplete, no session to end (rd43: the TerminateSession of "R:" after it is the client's
           whose server closed, the same procedures) */
        D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = DPNERR_USERCANCEL;
        d8p_ev(P, e);
        P->state = 0;                            /* (its link to the host ends quietly) */
    } else if (P->state == 2) {
        if (P->host && terminate) {              /* TerminateSession: each is told (TERMINATE_SESSION) */
            D8Out m; m.blob(tdata);
            d8s_all(P, m.make(DN_TERMINATE_SESSION));
        }
        if (P->kind != 1) {                      /* (the host's own player first, the others' last: rd42, rd43) */
            bool first = P->host;
            if (first && P->me) { d8p_leave_groups(P, P->me); d8p_ev(P, D8E_DESTROYPLAYER, P->me, 1); }
            for (auto &x : P->pl) if (x.id != P->me && !P->pendcp.count(x.id)) { d8p_leave_groups(P, x.id); d8p_ev(P, D8E_DESTROYPLAYER, x.id, 1); }
            if (!first && P->me) { d8p_leave_groups(P, P->me); d8p_ev(P, D8E_DESTROYPLAYER, P->me, 1); }
            for (auto &g : P->gr) d8p_ev(P, D8E_DESTROYGROUP, g.id, 1);
        }
    }
    for (auto &l : P->lk) d8k_end(P, l.get());   /* (the others hear the links close: END_STREAM) */
    /* as dpnet's Close: until the others closed the links too (their END_STREAM acknowledged, so that their Close does
       not wait), at most 1 s; not for the objects of this program (their timers finish the links themselves) */
    P->closing = true;
    for (qint64 end = d8_now() + 1000; d8_now() < end && (P->us != -1 || P->line);) {
        bool open = false;
        for (auto &l : P->lk) if (l->st == D8K_UP && !d8_inprocess(l->ip, l->port)) open = true;
        if (!open) break;
        int g = P->gen;
        if (P->line) d8_line_io(P); else d8p_udp(P, P->us, false);
        if (P->gen != g) break;
        qint64 now = d8_now();
        for (size_t i = 0; i < P->lk.size() && P->gen == g; i++) d8k_tick(P, P->lk[i].get(), now);
        QThread::msleep(2);
    }
    P->closing = false;
    d8p_reset(P);
    d8p_flush(P, false);                         /* (Close: the messages leave the program's Err alone, rd43 closeS 0) */
    P->q.clear();
    P->inited = false;
    if (P->sink) { vbobj s = P->sink; P->sink = nullptr; vb_orelease(s); }
    vb_orelease(o);
    return DX_OK;
}
/* the service providers of the computer of the oracle: Serial, TCP/IP (rd42); the modem's first when the computer has
   modems (as the keys of dpnet's registry: DPNSPModemModem, DPNSPModemSerial, DPNSPWinsockTCP) */
static const char *const d8_sps[][2] = { { "DirectPlay8 Modem Service Provider", DP8_GUID_MODEM },
                                         { "DirectPlay8 Serial Service Provider", DP8_GUID_SERIAL },
                                         { "DirectPlay8 TCP/IP Service Provider", DP8_GUID_TCPIP } };
static int d8_spfirst() { return dpl_modems().empty() ? 1 : 0; }
static DXHR d8p_spcount(dxif *self, vb_i32 *n) { DPINIT(self); *n = 3 - d8_spfirst(); return DX_OK; }
static DXHR d8p_sp(dxif *self, vb_i32 i, DX8_DPN_SERVICE_PROVIDER_INFO *r)
{
    DPINIT(self);
    int f = d8_spfirst();
    if (i < 1 || i > 3 - f) return DXE_INVALIDARG;
    r->lFlags = 0;
    d8_ws(&r->name, d8_sps[i - 1 + f][0]);
    d8_ws(&r->guid, d8_sps[i - 1 + f][1]);
    return DX_OK;
}
static DXHR d8p_caps(dxif *self, DX8_DPN_CAPS *c)
{
    DPINIT(self);
    c->lSize = 20; c->lFlags = 0; c->lConnectTimeout = 200; c->lConnectRetries = 14; c->lTimeoutUntilKeepAlive = 25000;
    return DX_OK;
}
static DXHR d8p_spcaps(dxif *self, vb_wchar *g, DX8_DPN_SP_CAPS *c)
{
    DPINIT(self);
    QString sp = d8_guidstr(dx_str(g));
    if (sp == DP8_GUID_MODEM && dpl_modems().empty()) return DXE_NOTIMPL;   /* (no modem: error 445, r_dpser8) */
    if (sp == DP8_GUID_SERIAL || sp == DP8_GUID_MODEM) {   /* (dpnmodem: r_dpser8) */
        c->lSize = 36; c->lFlags = 32; c->lNumThreads = 6; c->lDefaultEnumCount = 5; c->lDefaultEnumRetryInterval = 1500;
        c->lDefaultEnumTimeout = 1500; c->lMaxEnumPayloadSize = 983; c->lBuffersPerThread = 1; c->lSystemBufferSize = 0;
        return DX_OK;
    }
    if (sp != DP8_GUID_TCPIP) return DXE_INVALIDARG;
    c->lSize = 36; c->lFlags = 15; c->lNumThreads = 3; c->lDefaultEnumCount = 5; c->lDefaultEnumRetryInterval = 1500;
    c->lDefaultEnumTimeout = 1500; c->lMaxEnumPayloadSize = 983; c->lBuffersPerThread = 1; c->lSystemBufferSize = 8192;
    return DX_OK;
}
/* the UDP port of the object: the one asked for, or the first free from 2302 to 2400 (MC-DPLHP 1.9) */
static bool d8p_bind(D8Play *P, int want)
{
    for (int port = want ? want : DP8_DEFAULT_PORT; port <= (want ? want : 2400); port++) {
        long long us = lbnet_open(1);
        if (us == -1) return false;
        if (lbnet_bind(us, "", port)) { lbnet_close(us); continue; }
        lbnet_udp_share(us);                     /* (SO_BROADCAST: enumerations to everyone) */
        P->us = us; P->port = port;
        d8_ports().insert(port);
        return true;
    }
    return false;
}
static DXHR d8p_host(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *addr, vb_i32 flags = 0)
{
    DPINIT(self);
    if (P->state == 2 && P->host) return DPNERR_HOSTING;
    if (P->state != 0) return DPNERR_ALREADYCONNECTED;
    D8Addr *A = d8_addr(addr);
    if (!ad) return DXE_INVALIDARG;
    D8Desc d = d8_desc_in(ad);
    bool online = A && d8_linesp(A->sp());
    if (online) {                                /* (the serial / modem provider: the line; the modem waits for a call) */
        DXHR hr = d8_line_open(P, A, nullptr, true, (flags & 1) != 0);
        if (hr) return hr;
    } else {
        if (A && !A->sp().isEmpty() && A->sp() != DP8_GUID_TCPIP) return DPNHR(0x320);   /* (DPNERR_INVALIDDEVICEADDRESS) */
        if (!d8p_bind(P, A ? A->port() : 0)) return DPNHR(0x320);
        d8s_bind_svr(P);
    }
    if (d.inst.isEmpty() || d.inst == "{00000000-0000-0000-0000-000000000000}") d.inst = d8_newguid();
    if (!(d.flags & DPNSESSION_REQUIREPASSWORD)) d.password.clear();
    P->desc = d;
    P->state = 2; P->host = true;
    P->ntver = P->ntidx = 1;                     /* (1: the group of all the players, as dpnet's name table) */
    P->me = P->hostid = d8s_newid(P);
    D8Player me;
    me.id = P->me; me.name = P->myname; me.data = P->mydata;
    me.url = online ? d8_spurl(P->linesp) : d8_hosturl(d8_localip(), P->port);
    me.ver = (vb_i32)P->ntver; me.flags = d8s_myflags(P, true);
    P->pl.push_back(me);
    d8p_desc_cur(P);
    d8p_ev(P, D8E_CREATEPLAYER, P->me);          /* (during Host: rd42) */
    d8p_flush(P);
    /* (dx8vb's Host on the serial provider: error 5 for a session that is there - VB6 oracle r_dpser8, Windows 7) */
    return online ? DXE_INVALIDARG : DX_OK;
}
static DXHR d8p_connect(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *haddr, vb_i32 flags, void *user, vb_i32 usize, vb_i32 *h,
                         dxif *devaddr = nullptr)
{
    DPINIT(self);
    if (P->state != 0) return DPNERR_ALREADYCONNECTED;
    D8Addr *A = d8_addr(haddr), *Dv = d8_addr(devaddr);
    bool online = (A && d8_linesp(A->sp())) || (Dv && d8_linesp(Dv->sp()));
    QString host = A ? A->host() : QString();
    char ip[16] = "";
    int port = 0;
    if (online) {                                /* (the serial / modem provider: the line of the device; the modem dials) */
        DXHR hr = d8_line_open(P, Dv, A, false, (flags & 1) != 0);
        if (hr) return hr;
        snprintf(ip, sizeof ip, "line");
    } else {
        if (host.isEmpty()) return DPNERR_INVALIDHOSTADDRESS;
        if (lbnet_resolve(host.toLatin1().constData(), ip)) return DPNERR_INVALIDHOSTADDRESS;
        port = A->port() ? A->port() : DP8_DEFAULT_PORT;
        if (!d8p_bind(P, 0)) return DPNERR_NORESPONSE;
    }
    for (auto &E : P->enums) {                   /* (dpnet: Connect ends the enumerations still going, VB6 oracle rd60; on a
                                                    line with DPNERR_CONNECTING once the connection is done, r_dpser8) */
        if (E.online) { E.byconnect = true; continue; }
        d8p_ev(P, D8E_ASYNC, E.h, DPNERR_USERCANCEL);
        lbnet_close(E.s);
    }
    P->enums.erase(std::remove_if(P->enums.begin(), P->enums.end(), [](const D8Enum &E) { return !E.online; }), P->enums.end());
    D8Desc d = d8_desc_in(ad);
    P->desc = d;
    P->connpass = d.password;
    P->connuser = user && usize > 0 ? QByteArray((const char *)user, usize) : QByteArray();
    P->connip = online ? "line:" + P->linesp : QString::fromLatin1(ip); P->connport = port;
    P->state = 1; P->gotc2 = false; P->waitc4.clear();
    P->connh = d8p_handle(P);
    P->conndue = d8_now() + (online && P->line && P->line->modem ? 90000 : 8000);
    P->hl = online && P->line && P->line->modem && P->line->st != DPL_CONNECTED ? nullptr : d8k_connect(P, P->connip, port);
    if (h) *h = P->connh;
    if (flags & DPN_SYNC) {                      /* the result as the value of Connect */
        DXHR hr = DPNERR_NORESPONSE;
        d8p_wait(P, [P, &hr]() {
            for (auto &x : P->q) if (x.t == D8E_CONNECTED) { hr = x.b; return true; }
            return P->state != 1;
        }, 9000);
        if (P->state == 2) hr = DX_OK;
        d8p_flush(P);
        if (hr < 0) return hr;
    }
    return DX_OK;
}
static DXHR d8p_enum(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *haddr, vb_i32 count, vb_i32 retry, vb_i32 timeout,
                     vb_i32 flags, void *user, vb_i32 usize, vb_i32 *h, dxif *devaddr = nullptr)
{
    DPINIT(self);
    D8Enum E;
    D8Addr *A = d8_addr(haddr), *Dv = d8_addr(devaddr);
    QString host = A ? A->host() : QString();
    int port = A ? A->port() : 0;
    if ((A && d8_linesp(A->sp())) || (Dv && d8_linesp(Dv->sp()))) {   /* (the serial / modem provider: the line) */
        DXHR hr = d8_line_open(P, Dv, A, false, (flags & 1) != 0);
        if (hr) return hr;
        E.online = true;
        E.payload = 0;
    } else {
    E.s = lbnet_open(1);
    if (E.s == -1) return DXE_FAIL;
    lbnet_udp_share(E.s);
    lbnet_bind(E.s, "", 0);
    }
    if (E.online) {
    } else if (!host.isEmpty()) {
        char ip[16];
        if (lbnet_resolve(host.toLatin1().constData(), ip)) { lbnet_close(E.s); return DPNERR_INVALIDHOSTADDRESS; }
        E.to.push_back({ QString(ip), port ? port : DP8_DPNSVR_PORT });
    } else {                                     /* (everyone: broadcast, and this computer) */
        E.to.push_back({ QString("255.255.255.255"), port ? port : DP8_DPNSVR_PORT });
        E.to.push_back({ QString("127.0.0.1"), port ? port : DP8_DPNSVR_PORT });
    }
    E.app = ad ? d8_guidstr(d8_rs(ad->guidApplication)) : QString();
    E.user = user && usize > 0 ? QByteArray((const char *)user, usize) : QByteArray();
    E.endless = count == -1;
    E.left = count == 0 ? 5 : count;
    E.retry = retry <= 0 ? 1500 : retry;
    E.timeout = timeout == 0 ? 1500 : timeout;
    E.h = d8p_handle(P);
    E.payload = (quint16)QRandomGenerator::global()->generate();
    E.next = d8_now();
    if (h) *h = E.h;
    P->enums.push_back(E);
    if (flags & DPN_SYNC) {
        vb_i32 hh = E.h;
        d8p_wait(P, [P, hh]() { for (auto &x : P->enums) if (x.h == hh) return false; return true; }, 600000);
    }
    return DX_OK;
}
static DXHR d8p_cancel(dxif *self, vb_i32 h, vb_i32 flags)
{
    DPINIT(self);
    bool any = false;
    for (size_t i = 0; i < P->enums.size();) {
        if ((h && P->enums[i].h == h) || (!h && (flags & (0x8000 | 0x2)))) {
            d8p_ev(P, D8E_ASYNC, P->enums[i].h, DPNERR_USERCANCEL);
            lbnet_close(P->enums[i].s);
            P->enums.erase(P->enums.begin() + (long)i);
            any = true;
            continue;
        }
        i++;
    }
    if (P->state == 1 && ((h && h == P->connh) || (!h && (flags & (0x8000 | 0x1))))) {
        d8p_end_session(P);
        D8Ev e; e.t = D8E_CONNECTED; e.a = P->connh; e.b = DPNERR_USERCANCEL;
        d8p_ev(P, e);
        any = true;
    }
    return any || !h ? DX_OK : DPNERR_INVALIDHANDLE;
}
/* SendTo: the sender's program gets SendComplete, then its own copy (loopback: rd42); each other on its link */
static DXHR d8p_send(dxif *self, vb_i32 to, vbvar *buf, vb_i32 flags, vb_i32 *h)
{
    DPCONN(self);
    QByteArray data;
    if (buf && (buf->vt & VT_ARRAY) && buf->u.a && buf->u.a->data) data = QByteArray(buf->u.a->data, (qsizetype)buf->u.a->n * buf->u.a->esz);
    if (P->kind == 1) to = P->hostid;            /* (Client.Send: to the server) */
    if (to != 0 && !d8p_player(P, to) && !d8p_group(P, to)) return DPNERR_INVALIDPLAYER;
    std::vector<vb_i32> ts = d8p_targets(P, to);
    bool self_too = std::find(ts.begin(), ts.end(), P->me) != ts.end() && !(flags & DPNSEND_NOLOOPBACK);
    vb_i32 hh = (flags & DPN_SYNC) ? 0 : d8p_handle(P);
    if (h && (flags & DPN_SYNC)) *h = d8p_synch(P);   /* (dpnet's handle of the send, done when it returns: rd42 send3) */
    D8Link *lastl = nullptr;
    for (vb_i32 t : ts)
        if (t != P->me) if (D8Link *L = d8s_linkof(P, t)) { d8k_send(P, L, data, false); lastl = L; }
    /* (on a line the own copy first: SendComplete when the other has it, after - r_dpser8; a guaranteed one when its
       frames are acknowledged - ih8 / ic8) */
    if (self_too && P->line) { D8Ev e; e.t = D8E_RECEIVE; e.a = P->kind == 1 ? 0 : P->me; e.d = data; d8p_ev(P, e); }
    if (hh && !(flags & DPNSEND_NOCOMPLETE)) {
        if (P->line && lastl && (flags & 0x8) && lastl->nacked < lastl->nqueued) lastl->sentwait.push_back({ hh, lastl->nqueued });
        else d8p_ev(P, D8E_SENT, hh, DX_OK, 0);
    }
    if (self_too && !P->line) { D8Ev e; e.t = D8E_RECEIVE; e.a = P->kind == 1 ? 0 : P->me; e.d = data; d8p_ev(P, e); }
    if (h && !(flags & DPN_SYNC)) *h = hh;
    if (flags & DPN_SYNC) d8p_flush(P);
    return DX_OK;
}
static DXHR d8p_count(dxif *self, vb_i32 flags, vb_i32 *n)
{
    DPCONN(self);
    vb_i32 c = 0;
    if (flags & 1) c += (vb_i32)P->pl.size();
    if (flags & 0x10) c += (vb_i32)P->gr.size();
    *n = c;
    return DX_OK;
}
static DXHR d8p_item(dxif *self, vb_i32 i, vb_i32 *id)
{
    DPCONN(self);
    vb_i32 np = (vb_i32)P->pl.size(), ng = (vb_i32)P->gr.size();
    if (i >= 1 && i <= np) { *id = P->pl[(size_t)i - 1].id; return DX_OK; }
    if (i > np && i <= np + ng) { *id = P->gr[(size_t)(i - np - 1)].id; return DX_OK; }
    return DXE_INVALIDARG;
}
static DXHR d8p_members(dxif *self, vb_i32 gid, vb_i32 *n)
{
    DPCONN(self);
    D8Group *g = d8p_group(P, gid);
    if (!g) return DPNERR_INVALIDGROUP;
    *n = (vb_i32)g->mem.size();
    return DX_OK;
}
static DXHR d8p_member(dxif *self, vb_i32 i, vb_i32 gid, vb_i32 *id)
{
    DPCONN(self);
    D8Group *g = d8p_group(P, gid);
    if (!g) return DPNERR_INVALIDGROUP;
    if (i < 1 || i > (vb_i32)g->mem.size()) return DXE_INVALIDARG;
    *id = g->mem[(size_t)i - 1];
    return DX_OK;
}
static void d8_pinfo_out(DX8_DPN_PLAYER_INFO *r, const QString &name, const QByteArray &data, vb_i32 flags)
{
    r->lSize = 0; r->lInfoFlags = 3; r->lDataSize = (vb_i32)data.size(); r->lPlayerFlags = flags;
    d8_ws(&r->name, name);
}
static DXHR d8p_getinfo(dxif *self, vb_i32 id, DX8_DPN_PLAYER_INFO *r)
{
    DPLAY(self);
    D8Player *x = P->inited && (P->state == 2 || (P->state == 1 && P->gotc2)) ? d8p_player(P, id) : nullptr;
    if (!x) return DPNERR_INVALIDPLAYER;       /* (connecting, with the name table: its CreatePlayer messages) */
    if (P->kind == 2 && id == P->me) return DPNERR_INVALIDPLAYER;   /* (GetClientInfo of the server's own: rd43) */
    vb_i32 f = (id == P->me ? DPNPLAYER_LOCAL : 0) | (id == P->hostid ? DPNPLAYER_HOST : 0);
    d8_pinfo_out(r, x->name, x->data, f);
    return DX_OK;
}
/* SetPeerInfo / SetClientInfo / SetServerInfo: kept before a session; in one, the others are told (InfoNotify) */
static DXHR d8p_setinfo(dxif *self, DX8_DPN_PLAYER_INFO *pi, vb_i32 flags, vb_i32 *h)
{
    DPINIT(self);
    if (!pi) return DXE_INVALIDARG;
    if (pi->lPlayerFlags) return DPNHR(0x340);   /* (DPNERR_INVALIDFLAGS: the flags of GetServerInfo given back, rd43) */
    if (pi->lInfoFlags & 1) P->myname = d8_rs(pi->name);
    if (h) *h = 0;
    if (P->state != 2) return DX_OK;
    if (D8Player *x = d8p_player(P, P->me)) { x->name = P->myname; x->data = P->mydata; }
    vb_i32 hh = (flags & DPN_SYNC) ? 0 : d8p_handle(P);
    if (P->host) {                               /* UPDATE_INFO to every other player */
        D8Out m;
        m.u((vb_u32)P->me).u(++P->ntver).u(0).u(3).blob(d8_wz(P->myname)).blob(P->mydata).u((vb_u32)P->me).u(0);
        d8s_all(P, m.make(DN_UPDATE_INFO));
    } else if (P->hl) {                          /* REQ_UPDATE_INFO to the host */
        D8Out m;
        m.u((vb_u32)++P->greqn).u((vb_u32)P->me).u(3).blob(d8_wz(P->myname)).blob(P->mydata);
        d8k_send(P, P->hl, m.make(DN_REQ_UPDATE_INFO, 4), true);
    }
    if (P->kind == 0) d8p_ev(P, D8E_INFO, (vb_i32)0xFFFF0010, P->me);
    if (hh) d8p_ev(P, D8E_ASYNC, hh, DX_OK);
    if (h) *h = hh;
    if (!hh) d8p_flush(P);
    return DX_OK;
}
static DXHR d8p_appdesc(dxif *self, DX8_DPN_APPLICATION_DESC *r)
{
    DPCONN(self);
    D8Desc d = P->desc;
    if (P->kind == 1) d.cur = 0;                 /* (a client sees 0 players: rd43) */
    d8_desc_out(r, d, true);
    return DX_OK;
}
static DXHR d8p_setappdesc(dxif *self, DX8_DPN_APPLICATION_DESC *ad)
{
    DPCONN(self);
    if (!P->host) return DPNERR_NOTHOST;
    D8Desc d = d8_desc_in(ad);
    P->desc.session = d.session; P->desc.maxp = d.maxp; P->desc.password = d.password;
    P->desc.flags = (P->desc.flags & DPNSESSION_CLIENT_SERVER) | (d.flags & ~DPNSESSION_CLIENT_SERVER);
    D8Out m;
    d8s_desc(m, P->desc, true);
    d8s_all(P, m.make(0xCF));
    d8p_ev(P, D8E_APPDESC);
    return DX_OK;
}
/* the groups: the host makes them, the others ask it (the answer: AsyncOpComplete) */
static DXHR d8p_groupop(dxif *self, int op, vb_i32 gid, vb_i32 pid, DX8_DPN_GROUP_INFO *gi, vb_i32 flags, vb_i32 *h)
{
    DPCONN(self);
    QString name = gi && (gi->lInfoFlags & 1) ? d8_rs(gi->name) : QString();
    vb_i32 gflags = gi ? gi->lGroupFlags : 0;
    vb_i32 hh = (flags & DPN_SYNC) ? 0 : d8p_handle(P);
    if (h) *h = hh;
    if (P->host) {
        DXHR hr = d8h_group(P, op, gid, pid, name, QByteArray(), gflags);
        if (hr < 0) { if (h) *h = 0; return hr; }
        if (hh) d8p_ev(P, D8E_ASYNC, hh, DX_OK);
        d8p_flush(P);                            /* (their messages before the call returns: VB-TESTS/DEV-55 ih8) */
        return DX_OK;
    }
    if (P->kind == 1) return DPNERR_NOTHOST;
    D8Group *g = op == 1 ? nullptr : d8p_group(P, gid);
    if (op != 1 && !g) { if (h) *h = 0; return DPNERR_INVALIDGROUP; }
    if ((op == 2 || op == 3) && !d8p_player(P, pid)) { if (h) *h = 0; return DPNERR_INVALIDPLAYER; }
    if (op == 2 && std::find(g->mem.begin(), g->mem.end(), pid) != g->mem.end()) { if (h) *h = 0; return DPNERR_PLAYERALREADYINGROUP; }
    if (op == 3 && std::find(g->mem.begin(), g->mem.end(), pid) == g->mem.end()) { if (h) *h = 0; return DPNERR_PLAYERNOTINGROUP; }
    if (!P->hl) return DPNERR_NOCONNECTION;
    vb_i32 req = ++P->greqn;
    P->greq[req] = hh;
    D8Out m;
    QByteArray b;
    switch (op) {
    case 1: m.u((vb_u32)req).u((vb_u32)gflags).u(name.isEmpty() ? 0 : 1).blob(d8_wz(name)).blob(QByteArray()); b = m.make(DN_REQ_CREATE_GROUP, 4); break;
    case 2: m.u((vb_u32)req).u((vb_u32)gid).u((vb_u32)pid); b = m.make(DN_REQ_ADD_PLAYER_TO_GROUP); break;
    case 3: m.u((vb_u32)req).u((vb_u32)gid).u((vb_u32)pid); b = m.make(DN_REQ_DELETE_PLAYER_FROM_GROUP); break;
    case 4: m.u((vb_u32)req).u((vb_u32)gid).u(0); b = m.make(DN_REQ_DESTROY_GROUP); break;
    case 5: m.u((vb_u32)req).u((vb_u32)gid).u(3).blob(d8_wz(name)).blob(QByteArray()); b = m.make(DN_REQ_UPDATE_INFO, 4); break;
    default: return DXE_INVALIDARG;
    }
    d8k_send(P, P->hl, b, true);
    if (!hh) d8p_wait(P, [P, req]() { return !P->greq.count(req) || P->state != 2; }, 5000);
    return DX_OK;
}
static DXHR d8p_groupinfo(dxif *self, vb_i32 gid, DX8_DPN_GROUP_INFO *r)
{
    DPCONN(self);
    D8Group *g = d8p_group(P, gid);
    if (!g) return DPNERR_INVALIDGROUP;
    r->lSize = 0; r->lInfoFlags = 3; r->lDataSize = (vb_i32)g->data.size(); r->lGroupFlags = g->flags;
    d8_ws(&r->name, g->name);
    return DX_OK;
}
/* DestroyPeer / DestroyClient (the host): the player goes, it is told why (TERMINATE_SESSION) */
static DXHR d8p_destroy(dxif *self, vb_i32 id, void *data, vb_i32 n)
{
    DPCONN(self);
    if (!P->host) return DPNERR_NOTHOST;
    D8Player *x = d8p_player(P, id);
    if (!x || id == P->me) return DPNERR_INVALIDPLAYER;
    if (D8Link *L = x->lk) {
        D8Out m; m.blob(data && n > 0 ? QByteArray((const char *)data, n) : QByteArray());
        d8k_send(P, L, m.make(DN_TERMINATE_SESSION), true);
        d8k_end(P, L);
        x->lk = nullptr;
    }
    d8h_remove(P, id, 4);
    return DX_OK;
}
static DXHR d8p_terminate(dxif *self, void *data, vb_i32 n)
{
    DPCONN(self);
    if (!P->host) return DPNERR_NOTHOST;
    return d8p_close(self, true, data && n > 0 ? QByteArray((const char *)data, n) : QByteArray());
}
static DXHR d8p_conninfo(dxif *self, vb_i32 id, DX8_DPN_CONNECTION_INFO *r)
{
    DPCONN(self);
    if (id && !d8p_player(P, id)) return DPNERR_INVALIDPLAYER;
    memset(r, 0, sizeof *r);
    r->lSize = (vb_i32)sizeof *r;
    return DX_OK;
}
static DXHR d8p_addrof(dxif *self, vb_i32 id, dxif **r, bool local)
{
    DPCONN(self);
    D8Addr a;
    if (P->line || !P->linesp.isEmpty()) {       /* (the serial / modem provider: the provider alone, r_dpser8; the
                                                    number called for the others on the modem that called, r_dpmdm8) */
        if (!local && !d8p_player(P, id)) return DPNERR_INVALIDPLAYER;
        a.set("provider", false, P->linesp, 0);
        if (!local && id != P->me && P->line && P->line->modem && !P->line->answer) a.set("phonenumber", false, P->line->phone, 0);
        *r = d8_newaddr(a);
        return *r ? DX_OK : DXE_OUTOFMEMORY;
    }
    a.set("provider", false, DP8_GUID_TCPIP, 0);
    QString ip; int port = 0;
    if (local) { ip = d8_localip(); port = P->port; }
    else {
        D8Player *x = d8p_player(P, id);
        if (!x) return DPNERR_INVALIDPLAYER;
        D8Link *L = P->kind == 1 ? P->hl : x->lk;
        if (L) { ip = L->ip; port = L->port; }
        else if (id == P->me) { ip = d8_localip(); port = P->port; }
        else { D8Addr u; d8_parse(&u, x->url); ip = u.host(); port = u.port(); }
    }
    a.set("hostname", false, ip, 0);
    a.set("port", true, QString(), port);
    *r = d8_newaddr(a);
    return *r ? DX_OK : DXE_OUTOFMEMORY;
}
