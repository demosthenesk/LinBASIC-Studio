/* dx8_play.inc - DirectPlay 8 of DirectX 8 for VB (dx8vb.dll): DirectPlay8Address, DirectPlay8Peer, DirectPlay8Client,
 * DirectPlay8Server, DirectPlay Voice, and the helpers of the buffers (NewBuffer, AddDataToBuffer ...). On the wire the
 * protocol of Microsoft (dx8_dpnet.inc: UDP, MC-DPL8R, MC-DPLHP, MC-DPL8CS): a program of LinBASIC and a program of
 * Windows join each other's sessions. The sockets are those of runtime/net.c; a timer of the forms runtime reads them,
 * and the messages of DirectPlay8Event come from the loop of the program (DoEvents, a wait), as the threads of
 * dx8vb.dll call them while the program waits. What the VB6 oracles showed (DEV-20 rd41-rd43, rd54-rd56, rd60...):
 * the errors before RegisterMessageHandler (DPNERR_UNINITIALIZED), the order of the messages, the sizes and flags.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <set>
#include <deque>
#include <map>
#include <algorithm>
#include <QUuid>
#include <QThread>
#include <QCoreApplication>
#include <QTimer>

extern "C" {
int lbnet_resolve(const char *host, char ip[16]);
long long lbnet_open(int udp);
void lbnet_close(long long h);
int lbnet_bind(long long h, const char *ip, int port);
int lbnet_listen(long long h);
int lbnet_connect(long long h, const char *ip, int port);
int lbnet_poll(long long h, int *rd, int *wr, int *ex);
int lbnet_sockerr(long long h);
long long lbnet_accept(long long h);
int lbnet_send(long long h, const char *b, int n);
int lbnet_recv(long long h, char *b, int n);
int lbnet_sendto(long long h, const char *ip, int port, const char *b, int n);
int lbnet_recvfrom(long long h, char *b, int n, char ip[16], int *port);
int lbnet_name(long long h, int peer, char ip[16], int *port);
void lbnet_localip(char ip[16]);
int lbnet_udp_share(long long h);
int lbnet_mcast_join(long long h, const char *group);
}

#define DPNHR(c) ((DXHR)(0x80158000u | (c)))
#define DPNERR_ALREADYCONNECTED      DPNHR(0x060)
#define DPNERR_ALREADYINITIALIZED    DPNHR(0x080)
#define DPNERR_CONNECTIONLOST        DPNHR(0x160)
#define DPNERR_DOESNOTEXIST          DPNHR(0x180)
#define DPNERR_HOSTING               DPNHR(0x250)
#define DPNERR_HOSTREJECTEDCONNECTION DPNHR(0x260)
#define DPNERR_HOSTTERMINATEDSESSION DPNHR(0x270)
#define DPNERR_INVALIDAPPLICATION    DPNHR(0x300)
#define DPNERR_INVALIDGROUP          DPNHR(0x350)
#define DPNERR_INVALIDHANDLE         DPNHR(0x360)
#define DPNERR_INVALIDHOSTADDRESS    DPNHR(0x370)
#define DPNERR_INVALIDPASSWORD       DPNHR(0x410)
#define DPNERR_INVALIDPLAYER         DPNHR(0x420)
#define DPNERR_INVALIDURL            DPNHR(0x450)
#define DPNERR_NOCONNECTION          DPNHR(0x480)
#define DPNERR_NORESPONSE            DPNHR(0x510)
#define DPNERR_NOTHOST               DPNHR(0x530)
#define DPNERR_PLAYERALREADYINGROUP  DPNHR(0x560)
#define DPNERR_PLAYERNOTINGROUP      DPNHR(0x580)
#define DPNERR_SESSIONFULL           DPNHR(0x610)
#define DPNERR_UNINITIALIZED         DPNHR(0x640)
#define DPNERR_USERCANCEL            DPNHR(0x650)
#define DPN_SYNC        ((vb_i32)0x80000000)
#define DPNSEND_NOCOMPLETE 0x2
#define DPNSEND_NOLOOPBACK 0x20
#define DPNSESSION_CLIENT_SERVER 0x1
#define DPNSESSION_REQUIREPASSWORD 0x80
#define DPNSESSION_MIGRATE_HOST 0x4
#define DPNPLAYER_LOCAL 2
#define DPNPLAYER_HOST 4
#define DP8_GUID_TCPIP  "{EBFE7BA0-628D-11D2-AE0F-006097B01411}"
#define DP8_GUID_SERIAL "{743B5D60-628D-11D2-AE0F-006097B01411}"
#define DP8_GUID_IPX    "{53934290-628D-11D2-AE0F-006097B01411}"
#define DP8_GUID_MODEM  "{6D4A3650-628D-11D2-AE0F-006097B01411}"
#define DP8_DPNSVR_PORT 6073
#define DP8_MCAST "239.255.80.73"
static const vb_i32 DP8_DEFAULT_PORT = 2302;

/* ---------------------------------------------------------------- Strings of the records (BSTRs of COM) */
static QString d8_rs(vb_i32 a)
{
    if (!a) return QString();
    const char *p = (const char *)vb_ptr_resolve(a, 2);
    if (!p) return QString();
    vb_u32 bytes; memcpy(&bytes, p - 4, 4);
    return QString::fromUtf16((const char16_t *)p, (qsizetype)(bytes / 2));
}
static void d8_ws(vb_i32 *f, const QString &s)
{
    vb_wchar *b = dx_bstr(s);
    *f = b ? vb_varptr(b, (vb_i32)(2 * s.size() + 2)) : 0;
}
static QString d8_guidstr(const QString &g)       /* "{...}" upper case; the names of the service providers too */
{
    QString t = g.trimmed();
    if (!t.compare("CLSID_DP8SP_TCPIP", Qt::CaseInsensitive)) return DP8_GUID_TCPIP;
    if (!t.compare("CLSID_DP8SP_SERIAL", Qt::CaseInsensitive)) return DP8_GUID_SERIAL;
    if (!t.compare("CLSID_DP8SP_IPX", Qt::CaseInsensitive)) return DP8_GUID_IPX;
    if (!t.compare("CLSID_DP8SP_MODEM", Qt::CaseInsensitive)) return DP8_GUID_MODEM;
    QUuid u(t);
    if (u.isNull()) return QString();
    return u.toString(QUuid::WithBraces).toUpper();
}
static QString d8_newguid() { return QUuid::createUuid().toString(QUuid::WithBraces).toUpper(); }

/* ---------------------------------------------------------------- the buffers (DPLAYBUFFER_HELPER, dx8vb #120-124)
 * NewBuffer: ReDim (0 To 19), 0; AddDataToBuffer / AddStringToBuffer: the buffer grows by the size of what is added
 * when it does not hold it (as dx8vb.dll: rd41); a String is its length in bytes (a Long), then its characters
 * (UTF-16, no 0); GetDataFromBuffer past the end: error 5, the offset as it was */
static vbarr *d8_buf(vb_dllarg *a) { return a->kind == VBD_ARR ? (vbarr *)a->p : nullptr; }
static vb_i32 *d8_lref(vb_dllarg *a) { return (vb_i32 *)D8Arg{ a }.ptr(4); }
static vb_i32 d8_bufn(const vbarr *b) { return b && b->nd == 1 ? b->n : 0; }
static bool d8_bufgrow(vbarr *b, vb_i32 need, vb_i32 add)
{
    if (!b || b->fixed) return false;
    vb_i32 n = d8_bufn(b);
    if (need <= n) return true;
    vb_i32 m = n + add;
    if (m < need) m = need;
    vb_aredim(b, 1, VBA_PLAIN, 1, 1, 0, m - 1);
    return !vb_errpend;
}
static vb_i64 d8_bufapi(int ord, vb_i32 argc, vb_dllarg *argv)
{
    vbarr *b = argc > 0 ? d8_buf(&argv[0]) : nullptr;
    if (!b) return DXE_INVALIDARG;
    if (ord == 120) {                            /* NewBuffer(Buffer()) As Long */
        if (b->fixed) return 0;
        vb_aredim(b, 1, VBA_PLAIN, 0, 1, 0, 19);
        return 0;
    }
    if (ord == 121 || ord == 123) {              /* AddDataToBuffer / GetDataFromBuffer Buffer, lData, lSize, lOffset */
        if (argc < 4) return DXE_INVALIDARG;
        vb_i32 n = D8Arg{ &argv[2] }.l(), *off = d8_lref(&argv[3]);
        void *data = D8Arg{ &argv[1] }.ptr(n);
        if (!off || !data || n < 0 || *off < 0) { vb_raise(5); return 0; }
        if (ord == 121) {
            if (!d8_bufgrow(b, *off + n, n)) return 0;
            memcpy(b->data + *off, data, (size_t)n);
        } else {
            if (*off + n > d8_bufn(b)) { vb_raise(5); return 0; }
            memcpy(data, b->data + *off, (size_t)n);
        }
        *off += n;
        return 0;
    }
    if (ord == 122) {                            /* AddStringToBuffer Buffer, StringData, lOffset */
        if (argc < 3) return DXE_INVALIDARG;
        vb_i32 *off = d8_lref(&argv[2]);
        if (!off || *off < 0) { vb_raise(5); return 0; }
        vbs s = { 0, 0, 0 };
        if (argv[1].kind == VBD_STR || argv[1].kind == VBD_SREF) s = *argv[1].s;
        else if (argv[1].kind == VBD_INT && argv[1].i) {   /* (a BSTR as StrPtr: the characters of the String, a 0 after) */
            const vb_wchar *p = (const vb_wchar *)vb_ptr_resolve(argv[1].i, 2);
            if (p) { s.p = (vb_wchar *)p; while (p[s.len]) s.len++; }
        }
        vb_i32 bytes = 2 * s.len;
        if (!d8_bufgrow(b, *off + 4 + bytes, 4 + bytes)) return 0;
        memcpy(b->data + *off, &bytes, 4);
        if (bytes) memcpy(b->data + *off + 4, s.p, (size_t)bytes);
        *off += 4 + bytes;
        return 0;
    }
    if (ord == 124) {                            /* GetStringFromBuffer(Buffer, lOffset) As String */
        if (argc < 2) return DXE_INVALIDARG;
        vb_i32 *off = d8_lref(&argv[1]);
        if (!off || *off < 0 || *off + 4 > d8_bufn(b)) { vb_raise(5); return 0; }
        vb_i32 bytes; memcpy(&bytes, b->data + *off, 4);
        *off += 4;
        if (bytes < 0 || *off + bytes > d8_bufn(b)) { vb_raise(5); return 0; }
        vbs r = vb_stmp(bytes / 2);
        if (bytes / 2) memcpy(r.p, b->data + *off, (size_t)(bytes / 2) * 2);
        *off += bytes;
        vb_api_sres = r; vb_api_sres_set = 1;
        return 0;
    }
    return DXE_INVALIDARG;
}

/* ---------------------------------------------------------------- DirectPlay8Address
 * The components in their order (the provider first); a value is a String or a Long (port, baud); the URL
 * "x-directplay:/provider=%7B...%7D;hostname=localhost;port=2399" as dpnet gives it (rd41) */
struct D8Comp { QString key; bool isl; QString s; vb_i32 l; };
struct D8Addr : DxImpl {
    std::vector<D8Comp> c;
    QByteArray user;
    D8Comp *find(const QString &k)
    {
        for (auto &x : c) if (!x.key.compare(k, Qt::CaseInsensitive)) return &x;
        return nullptr;
    }
    void set(const QString &k, bool isl, const QString &s, vb_i32 l, bool front = false)
    {
        if (D8Comp *x = find(k)) { x->isl = isl; x->s = s; x->l = l; return; }
        D8Comp n{ k, isl, s, l };
        if (front) c.insert(c.begin(), n); else c.push_back(n);
    }
    QString sp() { D8Comp *x = find("provider"); return x ? x->s : QString(); }
    QString host() { D8Comp *x = find("hostname"); return x && !x->isl ? x->s : QString(); }
    vb_i32 port() { D8Comp *x = find("port"); return x ? (x->isl ? x->l : x->s.toInt()) : 0; }
};
static QString d8_esc(const QString &v)
{
    QString r;
    for (QChar ch : v) {
        ushort u = ch.unicode();
        if ((u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || u == '-' || u == '.' || u == '_')
            r += ch;
        else if (u < 0x80) r += "%" + QString::number(u, 16).rightJustified(2, '0').toUpper();
        else for (char b : QString(ch).toUtf8()) r += "%" + QString::number((uchar)b, 16).rightJustified(2, '0').toUpper();
    }
    return r;
}
static QString d8_unesc(const QString &v)
{
    QByteArray o;
    QByteArray u = v.toUtf8();
    for (int i = 0; i < u.size(); i++) {
        if (u[i] == '%' && i + 2 < u.size()) {
            bool ok = false;
            int x = u.mid(i + 1, 2).toInt(&ok, 16);
            if (ok) { o += (char)x; i += 2; continue; }
        }
        o += u[i];
    }
    return QString::fromUtf8(o);
}
static QString d8_url(const D8Addr *a)
{
    QStringList l;                               /* (the provider and the device first, as dpnet: r_dpser8 a2) */
    for (int pass = 0; pass < 3; pass++)
        for (const auto &x : a->c) {
            int k = !x.key.compare("provider", Qt::CaseInsensitive) ? 0 : !x.key.compare("device", Qt::CaseInsensitive) ? 1 : 2;
            if (k == pass) l << x.key + "=" + (x.isl ? QString::number(x.l) : d8_esc(x.s));
        }
    QString u = "x-directplay:/" + l.join(';');
    if (!a->user.isEmpty()) u += "#" + d8_esc(QString::fromLatin1(a->user));
    return u;
}
static bool d8_parse(D8Addr *a, const QString &url)
{
    a->c.clear(); a->user.clear();
    if (!url.startsWith("x-directplay:/", Qt::CaseInsensitive)) return false;
    QString rest = url.mid(14);
    int h = rest.indexOf('#');
    if (h >= 0) { a->user = d8_unesc(rest.mid(h + 1)).toLatin1(); rest = rest.left(h); }
    for (const QString &part : rest.split(';', Qt::SkipEmptyParts)) {
        int e = part.indexOf('=');
        if (e <= 0) return false;
        QString k = part.left(e), v = d8_unesc(part.mid(e + 1));
        bool num = !k.compare("port", Qt::CaseInsensitive) || !k.compare("baud", Qt::CaseInsensitive);
        bool ok = false;
        vb_i32 n = v.toInt(&ok);
        if (num && ok) a->set(k, true, QString(), n);
        else if (!k.compare("provider", Qt::CaseInsensitive) || !k.compare("device", Qt::CaseInsensitive)) a->set(k, false, d8_guidstr(v), 0);
        else a->set(k, false, v, 0);
    }
    return true;
}
static D8Addr *d8_addr(dxif *p) { return dx_impl<D8Addr>(p); }
static dxif *d8_newaddr(const D8Addr &src)
{
    D8Addr *n = new D8Addr(src);
    return dx8_new("DirectPlay8Address", n);
}
#define DPADDR(self) D8Addr *A = d8_addr(self); if (!A) return DXE_INVALIDARG

DXM8(IDirectX8, DirectPlayAddressCreate)(dxif *self, dxif **ret)
{
    (void)self;
    *ret = dx8_new("DirectPlay8Address", new D8Addr);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM8(DirectPlay8Address, BuildFromURL)(dxif *self, vb_wchar *url)
{
    DPADDR(self);
    if (!d8_parse(A, dx_str(url))) { A->c.clear(); A->user.clear(); return DPNERR_INVALIDURL; }
    return DX_OK;
}
DXM8(DirectPlay8Address, Duplicate)(dxif *self, dxif **r) { DPADDR(self); *r = d8_newaddr(*A); return *r ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(DirectPlay8Address, Clear)(dxif *self) { DPADDR(self); A->c.clear(); A->user.clear(); return DX_OK; }
DXM8(DirectPlay8Address, GetURL)(dxif *self, vb_wchar **r) { DPADDR(self); *r = dx_bstr(d8_url(A)); return DX_OK; }
DXM8(DirectPlay8Address, GetSP)(dxif *self, vb_wchar **r)
{
    DPADDR(self);
    D8Comp *x = A->find("provider");
    if (!x) return DPNERR_DOESNOTEXIST;
    *r = dx_bstr(x->s);
    return DX_OK;
}
DXM8(DirectPlay8Address, SetSP)(dxif *self, vb_wchar *g)
{
    DPADDR(self);
    QString s = d8_guidstr(dx_str(g));
    if (s.isEmpty()) return DXE_INVALIDARG;
    A->set("provider", false, s, 0, true);
    return DX_OK;
}
DXM8(DirectPlay8Address, GetDevice)(dxif *self, vb_wchar **r)
{
    DPADDR(self);
    D8Comp *x = A->find("device");
    if (!x) return DPNERR_DOESNOTEXIST;
    *r = dx_bstr(x->s);
    return DX_OK;
}
DXM8(DirectPlay8Address, SetDevice)(dxif *self, vb_wchar *g)
{
    DPADDR(self);
    QString s = d8_guidstr(dx_str(g));
    if (s.isEmpty()) return DXE_INVALIDARG;
    A->set("device", false, s, 0);
    return DX_OK;
}
DXM8(DirectPlay8Address, GetUserData)(dxif *self, void *data, vb_i32 *n)
{
    DPADDR(self);
    if (!n) return DXE_INVALIDARG;
    if (data && *n >= A->user.size()) memcpy(data, A->user.constData(), (size_t)A->user.size());
    *n = (vb_i32)A->user.size();
    return DX_OK;
}
DXM8(DirectPlay8Address, SetUserData)(dxif *self, void *data, vb_i32 n)
{
    DPADDR(self);
    A->user = data && n > 0 ? QByteArray((const char *)data, n) : QByteArray();
    return DX_OK;
}
DXM8(DirectPlay8Address, GetNumComponents)(dxif *self, vb_i32 *n) { DPADDR(self); *n = (vb_i32)A->c.size(); return DX_OK; }
DXM8(DirectPlay8Address, SetEqual)(dxif *self, dxif *other)
{
    DPADDR(self);
    D8Addr *o = d8_addr(other);
    if (!o) return DXE_INVALIDARG;
    A->c = o->c; A->user = o->user;
    return DX_OK;
}
DXM8(DirectPlay8Address, AddComponentLong)(dxif *self, vb_wchar *k, vb_i32 v)
{
    DPADDR(self);
    QString key = dx_str(k);
    if (key.isEmpty()) return DXE_INVALIDARG;
    A->set(key, true, QString(), v);
    return DX_OK;
}
DXM8(DirectPlay8Address, AddComponentString)(dxif *self, vb_wchar *k, vb_wchar *v)
{
    DPADDR(self);
    QString key = dx_str(k), val = dx_str(v);
    if (key.isEmpty()) return DXE_INVALIDARG;
    if (!key.compare("provider", Qt::CaseInsensitive) || !key.compare("device", Qt::CaseInsensitive)) {
        QString g = d8_guidstr(val);
        if (!g.isEmpty()) val = g;
    }
    A->set(key, false, val, 0);
    return DX_OK;
}
/* a Long of a String component: its first two characters (rd41: "localhost" gives &H6F006C); a String of a Long:
   its bytes as characters up to a 0 */
DXM8(DirectPlay8Address, GetComponentLong)(dxif *self, vb_wchar *k, vb_i32 *v)
{
    DPADDR(self);
    D8Comp *x = A->find(dx_str(k));
    if (!x) return DPNERR_DOESNOTEXIST;
    if (x->isl) { *v = x->l; return DX_OK; }
    vb_u16 w[2] = { 0, 0 };
    for (int i = 0; i < 2 && i < x->s.size(); i++) w[i] = x->s[i].unicode();
    memcpy(v, w, 4);
    return DX_OK;
}
DXM8(DirectPlay8Address, GetComponentString)(dxif *self, vb_wchar *k, vb_wchar **v)
{
    DPADDR(self);
    D8Comp *x = A->find(dx_str(k));
    if (!x) return DPNERR_DOESNOTEXIST;
    if (!x->isl) { *v = dx_bstr(x->s); return DX_OK; }
    vb_u16 w[2]; memcpy(w, &x->l, 4);
    QString s;
    for (int i = 0; i < 2 && w[i]; i++) s += QChar(w[i]);
    *v = dx_bstr(s);
    return DX_OK;
}

/* ---------------------------------------------------------------- the wire: frames of TCP [length][type ...],
 * datagrams of UDP "LBDP" [type ...]; numbers little-endian, Strings their length and UTF-16 */
struct D8W {
    QByteArray b;
    D8W &u8(int v) { b += (char)v; return *this; }
    D8W &i32(vb_i32 v) { char c[4]; memcpy(c, &v, 4); b.append(c, 4); return *this; }
    D8W &str(const QString &s) { i32((vb_i32)s.size()); b.append((const char *)s.utf16(), (qsizetype)s.size() * 2); return *this; }
    D8W &bytes(const QByteArray &x) { i32((vb_i32)x.size()); b += x; return *this; }
    QByteArray frame() const { QByteArray f; vb_i32 n = (vb_i32)b.size(); f.append((const char *)&n, 4); f += b; return f; }
};
struct D8R {
    const QByteArray &b; int p = 0; bool bad = false;
    explicit D8R(const QByteArray &x) : b(x) {}
    int u8() { if (p + 1 > b.size()) { bad = true; return 0; } return (uchar)b[p++]; }
    vb_i32 i32() { if (p + 4 > b.size()) { bad = true; return 0; } vb_i32 v; memcpy(&v, b.constData() + p, 4); p += 4; return v; }
    QString str()
    {
        vb_i32 n = i32();
        if (n < 0 || p + 2 * (qsizetype)n > b.size()) { bad = true; return QString(); }
        QByteArray t = b.mid(p, 2 * n);
        p += 2 * n;
        return QString::fromUtf16((const char16_t *)t.constData(), n);
    }
    QByteArray bytes()
    {
        vb_i32 n = i32();
        if (n < 0 || p + (qsizetype)n > b.size()) { bad = true; return QByteArray(); }
        QByteArray x = b.mid(p, n);
        p += n;
        return x;
    }
};
enum {                                           /* the messages of the session */
    D8M_HELLO = 1, D8M_WELCOME, D8M_REJECT, D8M_PADD, D8M_PDEL, D8M_SEND, D8M_DATA, D8M_INFO, D8M_PINFO, D8M_GREQ,
    D8M_GADD, D8M_GDEL, D8M_GMEM, D8M_GREPLY, D8M_TERM, D8M_BYE, D8M_APPDESC, D8M_GINFO, D8M_GONE,
    D8M_LADDR, D8M_PADDR, D8M_HLEAVE, D8M_REJOIN, /* (host migration: the port a peer listens on, the address of a
                                                    peer, the host leaves the session, a peer back to the new host) */
    D8M_VSEND, D8M_VDATA                         /* (DirectPlay Voice: to the host for some players, from the host) */
};
enum { D8U_ENUMQ = 1, D8U_ENUMR };

/* the description of a session (DPN_APPLICATION_DESC) */
struct D8Desc { QString session, password, app, inst; vb_i32 maxp = 0, cur = 0, flags = 0; };
static void d8_putdesc(D8W &w, const D8Desc &d)
{
    w.str(d.session).str(d.password).str(d.app).str(d.inst).i32(d.maxp).i32(d.cur).i32(d.flags);
}
static D8Desc d8_getdesc(D8R &r)
{
    D8Desc d;
    d.session = r.str(); d.password = r.str(); d.app = r.str(); d.inst = r.str();
    d.maxp = r.i32(); d.cur = r.i32(); d.flags = r.i32();
    return d;
}
static D8Desc d8_desc_in(const DX8_DPN_APPLICATION_DESC *a)
{
    D8Desc d;
    if (!a) return d;
    d.session = d8_rs(a->SessionName); d.password = d8_rs(a->Password);
    d.app = d8_guidstr(d8_rs(a->guidApplication)); d.inst = d8_guidstr(d8_rs(a->guidInstance));
    d.maxp = a->lMaxPlayers; d.cur = a->lCurrentPlayers; d.flags = a->lFlags;
    return d;
}
static vb_i32 d8_desc_size(const D8Desc &d)   /* (dpnet: the size of the buffer, its Strings too: rd42, rd43) */
{
    vb_i32 n = 72;
    if (!d.session.isEmpty()) n += 2 * ((vb_i32)d.session.size() + 1);
    if (!d.password.isEmpty()) n += 2 * ((vb_i32)d.password.size() + 1);
    return n;
}
static void d8_desc_out(DX8_DPN_APPLICATION_DESC *a, const D8Desc &d, bool pass)
{
    a->lSize = d8_desc_size(d); a->lFlags = d.flags; a->lMaxPlayers = d.maxp; a->lCurrentPlayers = d.cur;
    d8_ws(&a->SessionName, d.session); d8_ws(&a->Password, pass ? d.password : QString());
    d8_ws(&a->guidApplication, d.app); d8_ws(&a->guidInstance, d.inst);
    a->dwReservedDataSize = 0; a->dwApplicationReservedDataSize = 0;
}

/* ---------------------------------------------------------------- the messages for DirectPlay8Event */
enum {
    D8E_ADDREMOVE = 1, D8E_APPDESC, D8E_ASYNC, D8E_CREATEGROUP, D8E_CREATEPLAYER, D8E_CONNECTED, D8E_DESTROYGROUP,
    D8E_DESTROYPLAYER, D8E_ENUMQ, D8E_ENUMR, D8E_HOSTMIGRATE, D8E_INDICATE, D8E_ABORTED, D8E_INFO, D8E_RECEIVE,
    D8E_SENT, D8E_TERMINATE
};
struct D8Ev { int t; vb_i32 a = 0, b = 0, c = 0; QByteArray d; QString s1, s2; D8Desc desc; };

struct D8Link;
struct D8Player {                                /* a player of the name table (MC-DPL8CS 2.2.1.5) */
    vb_i32 id; QString name; QByteArray data;
    D8Link *lk = nullptr;                        /* the link to it (a peer: to each; the others: the host's) */
    QString url;                                 /* where it is (x-directplay:/...;hostname=...;port=...) */
    vb_i32 ver = 0, flags = 0, dnet = 7;         /* the version of the name table it came in, its flags */
};
struct D8Group { vb_i32 id; QString name; QByteArray data; vb_i32 flags = 0; std::vector<vb_i32> mem; vb_i32 ver = 0, owner = 0; };
struct D8Conn { long long s = -1; QByteArray in, out; bool connecting = false; bool dead = false; vb_i32 player = 0; };   /* (TCP: the lobby) */
struct D8Enum {
    vb_i32 h = 0; long long s = -1;
    bool online = false;                         /* (the serial / modem provider: the queries on the line) */
    bool byconnect = false;                      /* (a line's enumeration a Connect ended: told when it is done) */
    std::vector<std::pair<QString, int>> to;
    vb_i32 left = 0, retry = 1500, timeout = 1500; bool endless = false;
    qint64 next = 0, end = 0;
    QString app; QByteArray user;
    quint16 payload = 0;
    std::map<quint16, qint64> sent;              /* (the time of each query: the round trip of its answers) */
};
/* a connection of [MC-DPL8R]: frames of UDP on the session's port, sequence numbers, acknowledgements */
enum { D8K_CONNECTING, D8K_UP, D8K_DOWN };
struct D8Fr { QByteArray b; qint64 sent = 0; int tries = 0; };
struct D8Pend { uchar cmd = 0, ctl = 0; QByteArray p; };
struct D8Link {
    QString ip; int port = 0;
    bool out = false; int st = D8K_CONNECTING;
    vb_u32 sess = 0, pver = 0;
    uchar msgid = 0, rspid = 0, nsend = 0, nrecv = 0;
    std::map<int, D8Fr> unacked;
    std::deque<D8Pend> q;
    std::map<int, D8Pend> ooo;
    QByteArray part; bool inpart = false;
    qint64 ackdue = -1, lastrx = 0, lastka = 0, cnext = 0, downat = 0; int ctries = 0;
    qint64 rtt = 60;
    bool endsent = false;
    quint64 nqueued = 0, nacked = 0;             /* (the frames queued, acknowledged; SendComplete of a guaranteed send on
                                                    a line when the other has it: its handle, the count it waits for) */
    std::vector<std::pair<vb_i32, quint64>> sentwait;
    int why = 0;                                 /* why it went down: 1 the other closed it, 2 lost, 3 hard */
    bool spent = false;                          /* (the session was told it went down) */
    vb_i32 player = 0;                           /* the player at the other end (0: not yet known) */
};
struct D8Voice;
struct D8Play : DxImpl {
    std::vector<D8Voice *> voices;               /* the objects of DirectPlay Voice on this session (Initialize) */
    std::deque<QByteArray> vloc;                 /* (voice messages of this session's objects to each other) */
    int kind = 0;                                /* 0 a peer, 1 a client, 2 a server */
    vbobj owner = nullptr, sink = nullptr;
    bool inited = false;
    QString myname; QByteArray mydata;
    int state = 0;                               /* 0 not in a session, 1 connecting, 2 in a session */
    bool host = false;
    vb_i32 me = 0, hostid = 0;
    D8Desc desc;
    std::vector<D8Player> pl;
    std::vector<D8Group> gr;
    long long us = -1, ds = -1;                  /* UDP: the port of the session, that of DPNSVR (6073, the host) */
    int port = 0;
    QString svrfile;                             /* (the host: its entry for the other sessions' DPNSVR) */
    std::vector<std::unique_ptr<D8Link>> lk;
    std::vector<std::unique_ptr<D8Link>> gone;   /* (links of a session that ended: freed at the next tick) */
    int gen = 0;                                 /* (+1 each time the links are dropped) */
    bool closing = false;                        /* (Close: finishing the links) */
    D8Link *hl = nullptr;                        /* not the host: the link to the host */
    vb_u32 ntver = 0, ntidx = 0;                 /* the name table: its version, the last index (the host) */
    vb_i32 connh = 0; qint64 conndue = 0;
    QString connip; int connport = 0;
    QString connpass; QByteArray connuser;
    std::set<vb_i32> waitc4;                     /* a peer connecting: the peers still to connect to it */
    bool gotc2 = false;
    std::vector<D8Enum> enums;
    std::map<QString, qint64> queried;           /* (the queries of the enumerations told of, answered lately) */
    std::deque<D8Ev> q;
    vb_i32 nexth = 0x01000001;
    std::set<vb_i32> pendcp;                     /* (peers told of by ADD_PLAYER, not connected to yet: no CreatePlayer) */
    std::set<vb_i32> openh;                      /* (the handles of the operations not done yet) */
    DpLine *line = nullptr;                      /* the serial / modem provider: the line of the object (Phase 55) */
    QString linesp; int linedev = 0;
    std::map<vb_i32, vb_i32> greq;               /* the requests sent to the host (groups): their handles */
    vb_i32 greqn = 0;
    QTimer *tm = nullptr;
    int delivering = 0;
    ~D8Play() override;
};
static void d8p_tick(D8Play *P);
static void d8p_start(D8Play *P)
{
    if (P->tm) return;
    P->tm = new QTimer;
    P->tm->setInterval(5);
    QObject::connect(P->tm, &QTimer::timeout, [P]() { d8p_tick(P); });
    P->tm->start();
}
static std::set<int> &d8_ports() { static std::set<int> s; return s; }   /* (the UDP ports of this program's objects) */
static void d8_line_close(D8Play *P);
static void d8p_sockets_close(D8Play *P)
{
    d8_line_close(P);                            /* (the serial / modem provider: its line) */
    if (P->us != -1) d8_ports().erase(P->port);
    for (auto &l : P->lk) P->gone.push_back(std::move(l));
    P->lk.clear();
    P->gen++;
    P->hl = nullptr;
    lbnet_close(P->us); lbnet_close(P->ds);
    P->us = P->ds = -1;
    if (!P->svrfile.isEmpty()) { QFile::remove(P->svrfile); P->svrfile.clear(); }
}
static void d8v_lost(D8Play *P);
static void d8p_reset(D8Play *P)
{
    if (P->state == 2) d8v_lost(P);              /* (the voice of the session ends with it) */
    P->vloc.clear();
    d8p_sockets_close(P);
    for (auto &e : P->enums) lbnet_close(e.s);
    P->enums.clear();
    P->state = 0; P->host = false; P->me = P->hostid = 0;
    P->pl.clear(); P->gr.clear(); P->desc = D8Desc(); P->queried.clear(); P->greq.clear();
    P->connh = 0; P->ntver = P->ntidx = 0; P->waitc4.clear(); P->gotc2 = false;
    P->pendcp.clear();
    P->linesp.clear(); P->linedev = 0;
}
static void d8v_detach(D8Play *P);
D8Play::~D8Play()
{
    d8v_detach(this);
    d8p_reset(this);
    gone.clear();
    if (tm) { tm->stop(); tm->deleteLater(); tm = nullptr; }
    if (sink) { vbobj s = sink; sink = nullptr; vb_orelease(s); }
}
static D8Play *d8_play(dxif *p) { return dx_impl<D8Play>(p); }
static vb_i32 d8p_handle(D8Play *P) { P->openh.insert(P->nexth); return P->nexth++; }
/* the handle dpnet gives an operation done before the call returns (DPNSEND_SYNC): the first of its table not in use
   (rd42: "send3 16777217" after send2's SendComplete) */
static vb_i32 d8p_synch(D8Play *P)
{
    vb_i32 h = 0x01000001;
    while (P->openh.count(h)) h++;
    return h;
}
static D8Player *d8p_player(D8Play *P, vb_i32 id)
{
    for (auto &x : P->pl) if (x.id == id) return &x;
    return nullptr;
}
static D8Group *d8p_group(D8Play *P, vb_i32 id)
{
    for (auto &x : P->gr) if (x.id == id) return &x;
    return nullptr;
}
static void d8v_gone(D8Play *P, vb_i32 id);
static void d8p_ev(D8Play *P, D8Ev e)
{
    if (e.t == D8E_DESTROYPLAYER && e.a != P->me) d8v_gone(P, e.a);   /* (its voice goes too) */
    P->q.push_back(std::move(e));
}
static void d8p_ev(D8Play *P, int t, vb_i32 a = 0, vb_i32 b = 0, vb_i32 c = 0)
{
    D8Ev e; e.t = t; e.a = a; e.b = b; e.c = c;
    d8p_ev(P, std::move(e));
}

/* a record of the type library for a message (the program's own Type "DxVBLibA.DPNMSG_RECEIVE": vb_rec_find), its
   fields by name ("ApplicationDescription.SessionName"); a Variant holding it goes to the procedure of Implements */
struct D8Rec {
    const vb_udt *u = nullptr; char *p = nullptr;
    explicit D8Rec(const char *type)
    {
        char n[96];
        snprintf(n, sizeof n, "DxVBLibA.%s", type);
        u = vb_rec_find(n);
        if (u) { p = (char *)calloc(1, (size_t)u->size + 8); if (u->init) u->init(p); }
    }
    ~D8Rec() { if (p) { if (u->free) u->free(p); ::free(p); } }
    D8Rec(const D8Rec &) = delete;
    D8Rec &operator=(const D8Rec &) = delete;
    const vb_ufield *field(const char *path, char **base)
    {
        if (!u) return nullptr;
        const vb_udt *t = u;
        char *b = p;
        QByteArray rest(path);
        for (;;) {
            int dot = rest.indexOf('.');
            QByteArray name = dot < 0 ? rest : rest.left(dot);
            const vb_ufield *f = nullptr;
            for (vb_i32 i = 0; t && t->fnames && i < t->nfields; i++)
                if (!qstricmp(t->fnames[i], name.constData())) { f = &t->fields[i]; break; }
            if (!f) return nullptr;
            if (dot < 0) { *base = b; return f; }
            if (f->kind != VBK_UDT || f->arr || !f->udt) return nullptr;
            b += f->offset; t = f->udt; rest = rest.mid(dot + 1);
        }
    }
    void l(const char *path, vb_i32 v)
    {
        char *b; const vb_ufield *f = field(path, &b);
        if (f && !f->arr && (f->kind == VBK_I4)) memcpy(b + f->offset, &v, 4);
    }
    void s(const char *path, const QString &v)
    {
        char *b; const vb_ufield *f = field(path, &b);
        if (f && !f->arr && f->kind == VBK_STR) vb_sset((vbs *)(b + f->offset), vs(v));
    }
    void bytes(const char *path, const QByteArray &v)
    {
        char *b; const vb_ufield *f = field(path, &b);
        if (!f || f->arr != 2 || f->kind != VBK_U8 || v.isEmpty()) return;
        vbarr *a = (vbarr *)(b + f->offset);
        vb_aredim(a, 1, VBA_PLAIN, 0, 1, 0, (vb_i32)v.size() - 1);
        if (!vb_errpend && a->data) memcpy(a->data, v.constData(), (size_t)v.size());
    }
    void desc(const char *path, const D8Desc &d)
    {
        QByteArray x(path);
        l((x + ".lSize").constData(), 72);
        l((x + ".lFlags").constData(), d.flags);
        s((x + ".guidInstance").constData(), d.inst);
        s((x + ".guidApplication").constData(), d.app);
        l((x + ".lMaxPlayers").constData(), d.maxp);
        l((x + ".lCurrentPlayers").constData(), d.cur);
        s((x + ".SessionName").constData(), d.session);
    }
    vbvar var() const { return u ? vb_v_rec(p, u) : vb_v_empty(); }
};

/* the procedure <name> of the program's object that implements DirectPlay8Event (the slot of its vb_comvt); argv: its
   arguments, the last fRejectMsg (ByRef); true: the program rejected the message */
#pragma push_macro("slots")
#undef slots
/* the Err of a message: one with the program's (VB6 + dx8vb.dll: the messages run on dpnet's threads, and Err is
   the program's there too). A message starts with the program's Err, and what it leaves stays the program's: an
   On Error of the message clears it, an error it ignores (On Error Resume Next) is the program's after it, wherever
   the message ran (a wait of the program, a member call): rd42 "host 5" (SetName in CreatePlayer, inside Host),
   "connect 9" (UBound of A's EnumHostsQuery, run during the wait before B.Connect), rd43 "clinfo 9", "connect2 9" */
static bool d8_event_call(vbobj o, const char *iid, const char *name, vb_i32 argc, vbvar *argv)
{
    if (!o) return false;
    const vb_comvt *const *cvs = o->cls->comvts;
    for (int i = 0; cvs && cvs[i]; i++) {
        if (strcasecmp(cvs[i]->iid, iid)) continue;
        for (vb_i32 k = 0; k < cvs[i]->nslots; k++)
            if (!strcmp(cvs[i]->slots[k].name, name)) {
                void *stash = vb_err_stash();    /* (an error on its way up in the program stays so) */
                vb_oaddref(o);
                vbvar r = cvs[i]->slots[k].fn(o, argc, argv);
                vb_vfree(&r);
                if (vb_errpend) vb_err_clear_pending();
                vb_orelease(o);
                vb_err_unstash(stash);
                return argc > 0 && vb_v_truth(argv[argc - 1]);
            }
    }
    return false;
}
#pragma pop_macro("slots")
static const char *const D8_EVENT_IID = "{F9DCCD1D-E6B9-45ED-B3E2-C32414C71FA4}";
static bool d8p_fire(D8Play *P, const D8Ev &e)
{
    if (e.t == D8E_ASYNC || e.t == D8E_CONNECTED || e.t == D8E_SENT) P->openh.erase(e.a);   /* (its handle is done) */
    if (!P->sink) return false;
    vb_i32 mk = vb_mark();
    vbvar a[4];
    int n = 0;
    const char *name = nullptr;
    auto L = [&](vb_i32 v) { a[n++] = vb_v_l(v); };
    switch (e.t) {
    case D8E_ADDREMOVE: name = "addremoveplayergroup"; L(e.a); L(e.b); L(e.c); break;
    case D8E_APPDESC: name = "appdesc"; break;
    case D8E_ASYNC: {
        name = "asyncopcomplete";
        D8Rec r("DPNMSG_ASYNC_OP_COMPLETE");
        r.l("AsyncOpHandle", e.a); r.l("hResultCode", e.b);
        a[n++] = r.var();
        break;
    }
    case D8E_CREATEGROUP: name = "creategroup"; L(e.a); L(e.b); break;
    case D8E_CREATEPLAYER: name = "createplayer"; L(e.a); break;
    case D8E_CONNECTED: {
        name = "connectcomplete";
        D8Rec r("DPNMSG_CONNECT_COMPLETE");
        r.l("AsyncOpHandle", e.a); r.l("hResultCode", e.b); r.bytes("ReplyData", e.d);
        a[n++] = r.var();
        break;
    }
    case D8E_DESTROYGROUP: name = "destroygroup"; L(e.a); L(e.b); break;
    case D8E_DESTROYPLAYER: name = "destroyplayer"; L(e.a); L(e.b); break;
    case D8E_ENUMQ: {
        name = "enumhostsquery";
        D8Rec r("DPNMSG_ENUM_HOSTS_QUERY");
        r.bytes("ReceivedData", e.d); r.s("AddressSenderUrl", e.s1); r.s("AddressDeviceUrl", e.s2);
        a[n++] = r.var();
        break;
    }
    case D8E_ENUMR: {
        name = "enumhostsresponse";
        D8Rec r("DPNMSG_ENUM_HOSTS_RESPONSE");
        r.desc("ApplicationDescription", e.desc);
        r.l("lRoundTripLatencyMS", e.a); r.s("AddressSenderUrl", e.s1); r.s("AddressDeviceUrl", e.s2);
        r.bytes("ResponseData", e.d);
        a[n++] = r.var();
        break;
    }
    case D8E_HOSTMIGRATE: name = "hostmigrate"; L(e.a); break;
    case D8E_INDICATE: {
        name = "indicateconnect";
        D8Rec r("DPNMSG_INDICATE_CONNECT");
        r.bytes("UserData", e.d); r.s("AddressPlayerUrl", e.s1); r.s("AddressDeviceUrl", e.s2);
        a[n++] = r.var();
        break;
    }
    case D8E_ABORTED: name = "indicatedconnectaborted"; break;
    case D8E_INFO: name = "infonotify"; L(e.a); L(e.b); break;
    case D8E_RECEIVE: {
        name = "receive";
        D8Rec r("DPNMSG_RECEIVE");
        r.l("idSender", e.a); r.bytes("ReceivedData", e.d); r.l("lDataSize", (vb_i32)e.d.size());
        a[n++] = r.var();
        break;
    }
    case D8E_SENT: {
        name = "sendcomplete";
        D8Rec r("DPNMSG_SEND_COMPLETE");
        r.l("AsyncOpHandle", e.a); r.l("hResultCode", e.b); r.l("lSendTime", e.c);
        a[n++] = r.var();
        break;
    }
    case D8E_TERMINATE: {
        name = "terminatesession";
        D8Rec r("DPNMSG_TERMINATE_SESSION");
        r.l("hResultCode", e.a); r.bytes("TerminateData", e.d);
        a[n++] = r.var();
        break;
    }
    default: break;
    }
    bool rej = false;
    if (name) {
        a[n++] = vb_v_bool(0);
        for (int i = 0; i < n; i++) { vbvar t = a[i]; a[i] = vb_v_empty(); vb_vset(&a[i], t); }   /* (copies the procedure may replace) */
        rej = d8_event_call(P->sink, D8_EVENT_IID, name, n, a);
        for (int i = 0; i < n; i++) vb_vfree(&a[i]);
    }
    vb_release(mk);
    return rej;
}
/* the messages waiting, in their order (the loop of the program: DoEvents, a wait; a member that waits for them) */
static void d8p_flush(D8Play *P, bool member = true)
{
    if (!P->owner) return;
    vbobj o = P->owner;
    vb_oaddref(o);
    (void)member;                                /* (the Err of a message: the same wherever it runs) */
    P->delivering++;
    while (!P->q.empty() && P->sink) {
        D8Ev e = std::move(P->q.front());
        P->q.pop_front();
        d8p_fire(P, e);
        if (o->refs <= 1) break;                 /* (the program let the object go in the message) */
    }
    P->delivering--;
    vb_orelease(o);
}

/* ---------------------------------------------------------------- the sockets */
static qint64 d8_now() { return (qint64)dx_ticks(); }
static void d8c_send(D8Conn &c, const D8W &w)
{
    if (c.s == -1 || c.dead) return;
    c.out += w.frame();
    while (!c.connecting && !c.out.isEmpty()) {
        int n = lbnet_send(c.s, c.out.constData(), (int)qMin<qsizetype>(c.out.size(), 65536));
        if (n > 0) { c.out.remove(0, n); continue; }
        if (n == -10035) break;
        c.dead = true;
        break;
    }
}
static void d8c_flush(D8Conn &c)
{
    while (c.s != -1 && !c.dead && !c.connecting && !c.out.isEmpty()) {
        int n = lbnet_send(c.s, c.out.constData(), (int)qMin<qsizetype>(c.out.size(), 65536));
        if (n > 0) { c.out.remove(0, n); continue; }
        if (n != -10035) c.dead = true;
        break;
    }
}
/* what came on a connection: whole frames (false: the connection ended) */
static bool d8c_read(D8Conn &c, std::vector<QByteArray> &frames)
{
    char buf[65536];
    for (;;) {
        int n = lbnet_recv(c.s, buf, sizeof buf);
        if (n > 0) { c.in.append(buf, n); continue; }
        if (n == -10035) break;
        c.dead = true;
        break;
    }
    while (c.in.size() >= 4) {
        vb_i32 len; memcpy(&len, c.in.constData(), 4);
        if (len < 0 || len > (64 << 20)) { c.dead = true; break; }
        if (c.in.size() < 4 + len) break;
        frames.push_back(c.in.mid(4, len));
        c.in.remove(0, 4 + len);
    }
    return !c.dead;
}
static QString d8_hosturl(const QString &ip, int port)
{
    return QString("x-directplay:/provider=%7B") + QString(DP8_GUID_TCPIP).mid(1, 36) + "%7D;hostname=" + ip +
           ";port=" + QString::number(port);
}
static QString d8_devurl(int port)
{
    return QString("x-directplay:/provider=%7B") + QString(DP8_GUID_TCPIP).mid(1, 36) + "%7D;port=" + QString::number(port);
}

#include "dx8_dpnet.inc"

/* ---------------------------------------------------------------- DirectPlay8Peer */
DXM8(DirectPlay8Peer, RegisterMessageHandler)(dxif *self, dxif *ev) { return d8p_register(self, ev); }
DXM8(DirectPlay8Peer, UnRegisterMessageHandler)(dxif *self) { return d8p_unregister(self); }
DXM8(DirectPlay8Peer, Close)(dxif *self, vb_i32 f) { (void)f; return d8p_close(self); }
DXM8(DirectPlay8Peer, GetCountServiceProviders)(dxif *self, vb_i32 f, vb_i32 *r) { (void)f; return d8p_spcount(self, r); }
DXM8(DirectPlay8Peer, GetServiceProvider)(dxif *self, vb_i32 i, DX8_DPN_SERVICE_PROVIDER_INFO *r) { return d8p_sp(self, i, r); }
DXM8(DirectPlay8Peer, GetCaps)(dxif *self, vb_i32 f, DX8_DPN_CAPS *r) { (void)f; return d8p_caps(self, r); }
DXM8(DirectPlay8Peer, SetCaps)(dxif *self, DX8_DPN_CAPS *c, vb_i32 f) { (void)c; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Peer, GetSPCaps)(dxif *self, vb_wchar *g, vb_i32 f, DX8_DPN_SP_CAPS *r) { (void)f; return d8p_spcaps(self, g, r); }
DXM8(DirectPlay8Peer, SetSPCaps)(dxif *self, vb_wchar *g, DX8_DPN_SP_CAPS *c, vb_i32 f) { (void)g; (void)c; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Peer, Host)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *a, vb_i32 f) { return d8p_host(self, ad, a, f); }
DXM8(DirectPlay8Peer, Connect)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *a, dxif *dev, vb_i32 f, void *ud, vb_i32 un, vb_i32 *h)
{ return d8p_connect(self, ad, a, f, ud, un, h, dev); }
DXM8(DirectPlay8Peer, EnumHosts)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *a, dxif *dev, vb_i32 n, vb_i32 r, vb_i32 t, vb_i32 f, void *ud, vb_i32 un, vb_i32 *h)
{ return d8p_enum(self, ad, a, n, r, t, f, ud, un, h, dev); }
DXM8(DirectPlay8Peer, CancelAsyncOperation)(dxif *self, vb_i32 h, vb_i32 f) { return d8p_cancel(self, h, f); }
DXM8(DirectPlay8Peer, SendTo)(dxif *self, vb_i32 to, vbvar *b, vb_i32 t, vb_i32 f, vb_i32 *h) { (void)t; return d8p_send(self, to, b, f, h); }
DXM8(DirectPlay8Peer, GetSendQueueInfo)(dxif *self, vb_i32 id, vb_i32 *n, vb_i32 *b, vb_i32 f)
{ (void)id; (void)f; DPCONN(self); if (n) *n = 0; if (b) *b = 0; return DX_OK; }
DXM8(DirectPlay8Peer, GetCountPlayersAndGroups)(dxif *self, vb_i32 f, vb_i32 *r) { return d8p_count(self, f, r); }
DXM8(DirectPlay8Peer, GetPlayerOrGroup)(dxif *self, vb_i32 i, vb_i32 *r) { return d8p_item(self, i, r); }
DXM8(DirectPlay8Peer, GetCountGroupMembers)(dxif *self, vb_i32 g, vb_i32 f, vb_i32 *r) { (void)f; return d8p_members(self, g, r); }
DXM8(DirectPlay8Peer, GetGroupMember)(dxif *self, vb_i32 i, vb_i32 g, vb_i32 *r) { return d8p_member(self, i, g, r); }
DXM8(DirectPlay8Peer, SetPeerInfo)(dxif *self, DX8_DPN_PLAYER_INFO *pi, vb_i32 f, vb_i32 *h) { return d8p_setinfo(self, pi, f, h); }
DXM8(DirectPlay8Peer, GetPeerInfo)(dxif *self, vb_i32 id, vb_i32 f, DX8_DPN_PLAYER_INFO *r) { (void)f; return d8p_getinfo(self, id, r); }
DXM8(DirectPlay8Peer, GetApplicationDesc)(dxif *self, vb_i32 f, DX8_DPN_APPLICATION_DESC *r) { (void)f; return d8p_appdesc(self, r); }
DXM8(DirectPlay8Peer, SetApplicationDesc)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, vb_i32 f) { (void)f; return d8p_setappdesc(self, ad); }
DXM8(DirectPlay8Peer, CreateGroup)(dxif *self, DX8_DPN_GROUP_INFO *gi, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 1, 0, 0, gi, f, h); }
DXM8(DirectPlay8Peer, AddPlayerToGroup)(dxif *self, vb_i32 g, vb_i32 p, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 2, g, p, nullptr, f, h); }
DXM8(DirectPlay8Peer, RemovePlayerFromGroup)(dxif *self, vb_i32 g, vb_i32 p, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 3, g, p, nullptr, f, h); }
DXM8(DirectPlay8Peer, DestroyGroup)(dxif *self, vb_i32 g, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 4, g, 0, nullptr, f, h); }
DXM8(DirectPlay8Peer, SetGroupInfo)(dxif *self, vb_i32 g, DX8_DPN_GROUP_INFO *gi, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 5, g, 0, gi, f, h); }
DXM8(DirectPlay8Peer, GetGroupInfo)(dxif *self, vb_i32 g, vb_i32 f, DX8_DPN_GROUP_INFO *r) { (void)f; return d8p_groupinfo(self, g, r); }
DXM8(DirectPlay8Peer, DestroyPeer)(dxif *self, vb_i32 id, vb_i32 f, void *d, vb_i32 n) { (void)f; return d8p_destroy(self, id, d, n); }
DXM8(DirectPlay8Peer, TerminateSession)(dxif *self, vb_i32 f, void *d, vb_i32 n) { (void)f; return d8p_terminate(self, d, n); }
DXM8(DirectPlay8Peer, ReturnBuffer)(dxif *self, vb_i32 h) { (void)h; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Peer, RegisterLobby)(dxif *self, vb_i32 h, dxif *l, vb_i32 f) { (void)h; (void)l; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Peer, GetConnectionInfo)(dxif *self, vb_i32 id, vb_i32 f, DX8_DPN_CONNECTION_INFO *r) { (void)f; return d8p_conninfo(self, id, r); }
DXM8(DirectPlay8Peer, GetPeerAddress)(dxif *self, vb_i32 id, vb_i32 f, dxif **r) { (void)f; return d8p_addrof(self, id, r, false); }
DXM8(DirectPlay8Peer, GetLocalHostAddress)(dxif *self, vb_i32 f, dxif **r) { (void)f; return d8p_addrof(self, 0, r, true); }

/* ---------------------------------------------------------------- DirectPlay8Client */
DXM8(DirectPlay8Client, RegisterMessageHandler)(dxif *self, dxif *ev) { return d8p_register(self, ev); }
DXM8(DirectPlay8Client, UnRegisterMessageHandler)(dxif *self) { return d8p_unregister(self); }
DXM8(DirectPlay8Client, Close)(dxif *self, vb_i32 f) { (void)f; return d8p_close(self); }
DXM8(DirectPlay8Client, GetCountServiceProviders)(dxif *self, vb_i32 f, vb_i32 *r) { (void)f; return d8p_spcount(self, r); }
DXM8(DirectPlay8Client, GetServiceProvider)(dxif *self, vb_i32 i, DX8_DPN_SERVICE_PROVIDER_INFO *r) { return d8p_sp(self, i, r); }
DXM8(DirectPlay8Client, GetCaps)(dxif *self, vb_i32 f, DX8_DPN_CAPS *r) { (void)f; return d8p_caps(self, r); }
DXM8(DirectPlay8Client, SetCaps)(dxif *self, DX8_DPN_CAPS *c, vb_i32 f) { (void)c; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Client, GetSPCaps)(dxif *self, vb_wchar *g, vb_i32 f, DX8_DPN_SP_CAPS *r) { (void)f; return d8p_spcaps(self, g, r); }
DXM8(DirectPlay8Client, SetSPCaps)(dxif *self, vb_wchar *g, DX8_DPN_SP_CAPS *c, vb_i32 f) { (void)g; (void)c; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Client, EnumHosts)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *a, dxif *dev, vb_i32 n, vb_i32 r, vb_i32 t, vb_i32 f, void *ud, vb_i32 un, vb_i32 *h)
{ return d8p_enum(self, ad, a, n, r, t, f, ud, un, h, dev); }
DXM8(DirectPlay8Client, CancelAsyncOperation)(dxif *self, vb_i32 h, vb_i32 f) { return d8p_cancel(self, h, f); }
DXM8(DirectPlay8Client, Connect)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *a, dxif *dev, vb_i32 f, void *ud, vb_i32 un, vb_i32 *h)
{ return d8p_connect(self, ad, a, f, ud, un, h, dev); }
DXM8(DirectPlay8Client, Send)(dxif *self, vbvar *b, vb_i32 t, vb_i32 f, vb_i32 *h) { (void)t; return d8p_send(self, 0, b, f, h); }
DXM8(DirectPlay8Client, GetSendQueueInfo)(dxif *self, vb_i32 *n, vb_i32 *b, vb_i32 f) { (void)f; DPCONN(self); if (n) *n = 0; if (b) *b = 0; return DX_OK; }
DXM8(DirectPlay8Client, GetApplicationDesc)(dxif *self, vb_i32 f, DX8_DPN_APPLICATION_DESC *r) { (void)f; return d8p_appdesc(self, r); }
DXM8(DirectPlay8Client, SetClientInfo)(dxif *self, DX8_DPN_PLAYER_INFO *pi, vb_i32 f, vb_i32 *h) { return d8p_setinfo(self, pi, f, h); }
DXM8(DirectPlay8Client, GetServerInfo)(dxif *self, vb_i32 f, DX8_DPN_PLAYER_INFO *r)
{
    (void)f; DPCONN(self);
    D8Player *x = d8p_player(P, P->hostid);
    if (!x) return DPNERR_INVALIDPLAYER;
    d8_pinfo_out(r, x->name, x->data, DPNPLAYER_HOST);
    return DX_OK;
}
DXM8(DirectPlay8Client, ReturnBuffer)(dxif *self, vb_i32 h) { (void)h; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Client, RegisterLobby)(dxif *self, vb_i32 h, dxif *l, vb_i32 f) { (void)h; (void)l; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Client, GetConnectionInfo)(dxif *self, vb_i32 f, DX8_DPN_CONNECTION_INFO *r) { (void)f; return d8p_conninfo(self, 0, r); }
DXM8(DirectPlay8Client, GetServerAddress)(dxif *self, vb_i32 f, dxif **r) { (void)f; DPCONN(self); return d8p_addrof(self, P->hostid, r, false); }

/* ---------------------------------------------------------------- DirectPlay8Server */
DXM8(DirectPlay8Server, RegisterMessageHandler)(dxif *self, dxif *ev) { return d8p_register(self, ev); }
DXM8(DirectPlay8Server, UnRegisterMessageHandler)(dxif *self) { return d8p_unregister(self); }
DXM8(DirectPlay8Server, Close)(dxif *self, vb_i32 f) { (void)f; return d8p_close(self); }
DXM8(DirectPlay8Server, GetCountServiceProviders)(dxif *self, vb_i32 f, vb_i32 *r) { (void)f; return d8p_spcount(self, r); }
DXM8(DirectPlay8Server, GetServiceProvider)(dxif *self, vb_i32 i, DX8_DPN_SERVICE_PROVIDER_INFO *r) { return d8p_sp(self, i, r); }
DXM8(DirectPlay8Server, GetCaps)(dxif *self, vb_i32 f, DX8_DPN_CAPS *r) { (void)f; return d8p_caps(self, r); }
DXM8(DirectPlay8Server, SetCaps)(dxif *self, DX8_DPN_CAPS *c, vb_i32 f) { (void)c; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Server, GetSPCaps)(dxif *self, vb_wchar *g, vb_i32 f, DX8_DPN_SP_CAPS *r) { (void)f; return d8p_spcaps(self, g, r); }
DXM8(DirectPlay8Server, SetSPCaps)(dxif *self, vb_wchar *g, DX8_DPN_SP_CAPS *c, vb_i32 f) { (void)g; (void)c; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Server, Host)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, dxif *a, vb_i32 f) { return d8p_host(self, ad, a, f); }
DXM8(DirectPlay8Server, CancelAsyncOperation)(dxif *self, vb_i32 h, vb_i32 f) { return d8p_cancel(self, h, f); }
DXM8(DirectPlay8Server, SendTo)(dxif *self, vb_i32 to, vbvar *b, vb_i32 t, vb_i32 f, vb_i32 *h) { (void)t; return d8p_send(self, to, b, f, h); }
DXM8(DirectPlay8Server, GetSendQueueInfo)(dxif *self, vb_i32 id, vb_i32 *n, vb_i32 *b, vb_i32 f)
{ (void)id; (void)f; DPCONN(self); if (n) *n = 0; if (b) *b = 0; return DX_OK; }
DXM8(DirectPlay8Server, GetCountPlayersAndGroups)(dxif *self, vb_i32 f, vb_i32 *r) { return d8p_count(self, f, r); }
DXM8(DirectPlay8Server, GetPlayerOrGroup)(dxif *self, vb_i32 i, vb_i32 *r) { return d8p_item(self, i, r); }
DXM8(DirectPlay8Server, GetCountGroupMembers)(dxif *self, vb_i32 g, vb_i32 f, vb_i32 *r) { (void)f; return d8p_members(self, g, r); }
DXM8(DirectPlay8Server, GetGroupMember)(dxif *self, vb_i32 i, vb_i32 g, vb_i32 *r) { return d8p_member(self, i, g, r); }
DXM8(DirectPlay8Server, SetServerInfo)(dxif *self, DX8_DPN_PLAYER_INFO *pi, vb_i32 f, vb_i32 *h) { return d8p_setinfo(self, pi, f, h); }
DXM8(DirectPlay8Server, GetClientInfo)(dxif *self, vb_i32 id, vb_i32 f, DX8_DPN_PLAYER_INFO *r) { (void)f; return d8p_getinfo(self, id, r); }
DXM8(DirectPlay8Server, GetApplicationDesc)(dxif *self, vb_i32 f, DX8_DPN_APPLICATION_DESC *r) { (void)f; return d8p_appdesc(self, r); }
DXM8(DirectPlay8Server, SetApplicationDesc)(dxif *self, DX8_DPN_APPLICATION_DESC *ad, vb_i32 f) { (void)f; return d8p_setappdesc(self, ad); }
DXM8(DirectPlay8Server, CreateGroup)(dxif *self, DX8_DPN_GROUP_INFO *gi, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 1, 0, 0, gi, f, h); }
DXM8(DirectPlay8Server, AddPlayerToGroup)(dxif *self, vb_i32 g, vb_i32 p, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 2, g, p, nullptr, f, h); }
DXM8(DirectPlay8Server, RemovePlayerFromGroup)(dxif *self, vb_i32 g, vb_i32 p, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 3, g, p, nullptr, f, h); }
DXM8(DirectPlay8Server, DestroyGroup)(dxif *self, vb_i32 g, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 4, g, 0, nullptr, f, h); }
DXM8(DirectPlay8Server, SetGroupInfo)(dxif *self, vb_i32 g, DX8_DPN_GROUP_INFO *gi, vb_i32 f, vb_i32 *h) { return d8p_groupop(self, 5, g, 0, gi, f, h); }
DXM8(DirectPlay8Server, GetGroupInfo)(dxif *self, vb_i32 g, vb_i32 f, DX8_DPN_GROUP_INFO *r) { (void)f; return d8p_groupinfo(self, g, r); }
DXM8(DirectPlay8Server, DestroyClient)(dxif *self, vb_i32 id, vb_i32 f, void *d, vb_i32 n) { (void)f; return d8p_destroy(self, id, d, n); }
DXM8(DirectPlay8Server, ReturnBuffer)(dxif *self, vb_i32 h) { (void)h; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Server, RegisterLobby)(dxif *self, vb_i32 h, dxif *l, vb_i32 f) { (void)h; (void)l; (void)f; DPINIT(self); return DX_OK; }
DXM8(DirectPlay8Server, GetConnectionInfo)(dxif *self, vb_i32 id, vb_i32 f, DX8_DPN_CONNECTION_INFO *r) { (void)f; return d8p_conninfo(self, id, r); }
DXM8(DirectPlay8Server, GetClientAddress)(dxif *self, vb_i32 id, vb_i32 f, dxif **r) { (void)f; return d8p_addrof(self, id, r, false); }
DXM8(DirectPlay8Server, GetLocalHostAddress)(dxif *self, vb_i32 f, dxif **r) { (void)f; return d8p_addrof(self, 0, r, true); }

/* ---------------------------------------------------------------- lobbies: none here (a program waits for no lobby;
 * the members answer as a computer where no lobby launched it) */
/* (the lobby: dx8_lobby.inc) */

/* (DirectPlay Voice: dx8_voice.inc) */
#include "dx8_voice.inc"
