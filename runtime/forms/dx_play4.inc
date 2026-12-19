/* dx_play4.inc - DirectPlay 4 of DirectX 7 for VB (dx7vb.dll; Phase 35; part of dx8.inc, after dx8_play.inc):
 * DirectPlay4, DirectPlayLobby3, DirectPlayAddress, DirectPlaySessionData, DirectPlayMessage, DirectPlayLobbyConnection
 * and the enumerations. On the wire the protocol of Microsoft's dplayx.dll and its Winsock service provider
 * ([MC-DPL4CS]: the 20 bytes of the service provider, "play", the commands; the enumerations on UDP 47624, the
 * links of TCP and UDP on a port of 2300-2400): a program of LinBASIC and a program of Windows join each other's
 * sessions. The sockets are those of runtime/net.c; a timer of the forms runtime reads them, and the members that
 * wait (Open, CreatePlayer, GetDPEnumSessions ...) read them as they wait, those of all the objects of the program
 * (a host and a client in one program talk over the sockets too).
 * What the VB6 oracles showed (VB-TESTS/DEV-35 d1 on Windows XP): TypeName "Unknown"; the errors before
 * InitializeConnection (DPERR_UNINITIALIZED), again (DPERR_ALREADYINITIALIZED), Close of no session
 * (DPERR_NOSESSIONS); the layouts of the system messages and which local players get them; the players and the
 * groups newest first; the bytes of the addresses and of DirectPlayMessage (a String: its length in bytes, the
 * characters, a 0, room for as many again).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

#include <functional>
#define DPHR(c) ((DXHR)(0x88770000u | (c)))
#define DPERR_ALREADYINITIALIZED DPHR(5)
#define DPERR_ACCESSDENIED       DPHR(10)
#define DPERR_CANTCREATEPLAYER   DPHR(60)
#define DPERR_INVALIDFLAGS       DPHR(120)
#define DPERR_INVALIDPLAYER      DPHR(150)
#define DPERR_INVALIDGROUP       DPHR(155)
#define DPERR_NOCONNECTION       DPHR(170)
#define DPERR_NOMESSAGES         DPHR(190)
#define DPERR_NONAMESERVERFOUND  DPHR(200)
#define DPERR_NOSESSIONS         DPHR(220)
#define DPERR_TIMEOUT            DPHR(240)
#define DPERR_UNAVAILABLE        DPHR(250)
#define DPERR_SESSIONLOST        DPHR(310)
#define DPERR_UNINITIALIZED      DPHR(320)
#define DPERR_NONEWPLAYERS       DPHR(330)
#define DPERR_INVALIDPASSWORD    DPHR(340)
#define DPERR_CANTCREATEPROCESS  DPHR(1010)
#define DPERR_USERCANCEL         DPHR(280)
#define DPERR_UNKNOWNAPPLICATION DPHR(1050)
#define DPERR_NOTLOBBIED         DPHR(1070)
#define DPERR_NOTREGISTERED      DPHR(1100)

#define DP4_SP_TCPIP  "{36E95EE0-8577-11CF-960C-0080C7534E82}"
#define DP4_SP_IPX    "{685BC400-9D2C-11CF-A9CD-00AA006886E3}"
#define DP4_SP_MODEM  "{44EAA760-CB68-11CF-9C4E-00A0C905425E}"
#define DP4_SP_SERIAL "{0F1D6860-88D9-11CF-9C4E-00A0C905425E}"
#define DPAID_TOTALSIZE "{1318F560-912C-11D0-9DAA-00A0C90A43CB}"
#define DPAID_SP        "{07D916C0-E0AF-11CF-9C4E-00A0C905425E}"
#define DPAID_LOBBYPROV "{59B95640-9667-11D0-A77D-0000F803ABFC}"
#define DPAID_INET      "{C4A54DA0-E0AF-11CF-9C4E-00A0C905425E}"
#define DPAID_INETW     "{E63232A0-9DBF-11D0-9CC1-00A0C905425E}"
#define DPAID_INETPORT  "{E4524541-8EA5-11D1-8A96-006097B01411}"
#define DPAID_COMPORT   "{F2F0CE00-E0AF-11CF-9C4E-00A0C905425E}"
#define DPAID_PHONEW    "{BA5A7A70-9DBF-11D0-9CC1-00A0C905425E}"
#define DPAID_PHONE     "{78EC89A0-E0AF-11CF-9C4E-00A0C905425E}"
#define DPAID_MODEM     "{F6DCC200-A2FE-11D0-9C4F-00A0C905425E}"
#define DPAID_MODEMW    "{01FD92E0-A2FF-11D0-9C4F-00A0C905425E}"
#define DP4_ZGUID "{00000000-0000-0000-0000-000000000000}"

/* the flags of the API */
#define DPSESSION_NEWPLAYERSDISABLED 0x1
#define DPSESSION_MIGRATEHOST        0x4
#define DPSESSION_NOMESSAGEID        0x8
#define DPSESSION_JOINDISABLED       0x20
#define DPSESSION_KEEPALIVE          0x40
#define DPSESSION_NODATAMESSAGES     0x80
#define DPSESSION_PRIVATE            0x200
#define DPSESSION_PASSWORDREQUIRED   0x400
#define DPSESSION_NOSESSIONDESCMESSAGES 0x20000
#define DPOPEN_JOIN   1
#define DPOPEN_CREATE 2
#define DPENUMSESSIONS_AVAILABLE 1
#define DPENUMSESSIONS_ALL 2
#define DPENUMSESSIONS_ASYNC 0x10
#define DPENUMSESSIONS_STOPASYNC 0x20
#define DPENUMSESSIONS_PASSWORDREQUIRED 0x40
#define DPRECEIVE_ALL 1
#define DPRECEIVE_TOPLAYER 2
#define DPRECEIVE_FROMPLAYER 4
#define DPRECEIVE_PEEK 8
#define DPSEND_GUARANTEED 1
#define DPSEND_ASYNC 0x200
#define DPSEND_NOSENDCOMPLETEMSG 0x400
#define DPSET_LOCAL 1
#define DPGET_LOCAL 1
#define DPENUMPLAYERS_LOCAL 0x8
#define DPENUMPLAYERS_REMOTE 0x10
#define DPENUMPLAYERS_GROUP 0x20
#define DPLCONNECTION_CREATESESSION 2
#define DPLCONNECTION_JOINSESSION 1
#define DPLMSG_SYSTEM 1
#define DPLMSG_STANDARD 2
#define DPLSYS_CONNECTIONSETTINGSREAD 1
#define DPLSYS_DPLAYCONNECTFAILED 2
#define DPLSYS_DPLAYCONNECTSUCCEEDED 3
#define DPLSYS_APPTERMINATED 4
/* the system messages (DPMSG_*: dwType) */
#define DPSYS_CREATEPLAYERORGROUP 3
#define DPSYS_DESTROYPLAYERORGROUP 5
#define DPSYS_ADDPLAYERTOGROUP 7
#define DPSYS_DELETEPLAYERFROMGROUP 0x21
#define DPSYS_SESSIONLOST 0x31
#define DPSYS_HOST 0x101
#define DPSYS_SETPLAYERORGROUPDATA 0x102
#define DPSYS_SETPLAYERORGROUPNAME 0x103
#define DPSYS_SETSESSIONDESC 0x104
#define DPSYS_ADDGROUPTOGROUP 0x105
#define DPSYS_DELETEGROUPFROMGROUP 0x106
#define DPSYS_CHAT 0x109
#define DPSYS_SETGROUPOWNER 0x10A
#define DPSYS_SENDCOMPLETE 0x10D
/* the wire: the commands of DPSP_MSG_HEADER, the flags of the players (DPLAYI_PLAYER_*) */
enum {
    DPSP_ENUMSESSIONSREPLY = 1, DPSP_ENUMSESSIONS = 2, DPSP_ENUMPLAYERSREPLY = 3, DPSP_ENUMPLAYER = 4,
    DPSP_REQUESTPLAYERID = 5, DPSP_REQUESTGROUPID = 6, DPSP_REQUESTPLAYERREPLY = 7, DPSP_CREATEPLAYER = 8,
    DPSP_CREATEGROUP = 9, DPSP_DELETEPLAYER = 0xB, DPSP_DELETEGROUP = 0xC, DPSP_ADDPLAYERTOGROUP = 0xD,
    DPSP_DELETEPLAYERFROMGROUP = 0xE, DPSP_PLAYERDATACHANGED = 0xF, DPSP_PLAYERNAMECHANGED = 0x10,
    DPSP_GROUPDATACHANGED = 0x11, DPSP_GROUPNAMECHANGED = 0x12, DPSP_ADDFORWARDREQUEST = 0x13, DPSP_PACKET = 0x15,
    DPSP_PING = 0x16, DPSP_PINGREPLY = 0x17, DPSP_YOUAREDEAD = 0x18, DPSP_PLAYERWRAPPER = 0x19,
    DPSP_SESSIONDESCCHANGED = 0x1A, DPSP_ADDFORWARDREPLY = 0x24, DPSP_ADDSHORTCUTTOGROUP = 0x27,
    DPSP_DELETEGROUPFROMGROUP = 0x28, DPSP_SUPERENUMPLAYERSREPLY = 0x29, DPSP_CHAT = 0x2D, DPSP_ADDFORWARD = 0x2E,
    DPSP_ADDFORWARDACK = 0x2F, DPSP_PACKET2_DATA = 0x30, DPSP_PACKET2_ACK = 0x31, DPSP_IAMNAMESERVER = 0x35,
    DPSP_CREATEPLAYERVERIFY = 0x38
};
#define DPLAYI_SYSPLAYER 1
#define DPLAYI_NAMESRVR 2
#define DPLAYI_INGROUP 4
#define DPLAYI_LOCAL 8
#define DP4_VERSION 14                           /* DX9VERSION (the dialect of the protocol) */
#define DP4_ENUMPORT 47624
#define DP4_TOKEN 0xFAB00000u

/* the members the macros of this file define (for dxgen.py, which looks for their names):
 * DXM(DirectPlaySessionData, SetMaxPlayers) DXM(DirectPlaySessionData, GetMaxPlayers)
 * DXM(DirectPlaySessionData, SetCurrentPlayers) DXM(DirectPlaySessionData, GetCurrentPlayers)
 * DXM(DirectPlaySessionData, SetUser1) DXM(DirectPlaySessionData, GetUser1) DXM(DirectPlaySessionData, SetUser2)
 * DXM(DirectPlaySessionData, GetUser2) DXM(DirectPlaySessionData, SetUser3) DXM(DirectPlaySessionData, GetUser3)
 * DXM(DirectPlaySessionData, SetUser4) DXM(DirectPlaySessionData, GetUser4) DXM(DirectPlaySessionData, SetFlags)
 * DXM(DirectPlaySessionData, GetFlags) DXM(DirectPlayMessage, WriteLong) DXM(DirectPlayMessage, ReadLong)
 * DXM(DirectPlayMessage, WriteShort) DXM(DirectPlayMessage, ReadShort) DXM(DirectPlayMessage, WriteSingle)
 * DXM(DirectPlayMessage, ReadSingle) DXM(DirectPlayMessage, WriteDouble) DXM(DirectPlayMessage, ReadDouble)
 * DXM(DirectPlayMessage, WriteByte) DXM(DirectPlayMessage, ReadByte) DXM(DirectPlay4, GetPlayerFriendlyName)
 * DXM(DirectPlay4, GetPlayerFormalName) DXM(DirectPlay4, GetPlayerFlags) DXM(DirectPlay4, GetGroupShortName)
 * DXM(DirectPlay4, GetGroupLongName) DXM(DirectPlay4, GetGroupFlags) DXM(DirectPlay4, GetGroupParent)
 * DXM(DirectPlay4, GetGroupOwner) */

/* ---------------------------------------------------------------- bytes */
static void dp4_le16(QByteArray &b, int v) { b.append((char)(v & 255)); b.append((char)((v >> 8) & 255)); }
static vb_u32 dp4_rd(const QByteArray &b, int at) { return d8_rd(b, at); }
static int dp4_rd16(const QByteArray &b, int at)
{
    if (at < 0 || at + 2 > b.size()) return 0;
    return (uchar)b[at] | (uchar)b[at + 1] << 8;
}
static QByteArray dp4_wz(const QString &s)       /* UTF-16 and its 0 (an empty String: the 0 alone) */
{
    QByteArray b((const char *)s.utf16(), (qsizetype)s.size() * 2);
    b.append(2, '\0');
    return b;
}
static QString dp4_qs(const char *p, int n)      /* n characters of UTF-16 as they are (no BOM taken away) */
{
    QString s(n, QChar(0));
    if (n > 0) memcpy((void *)s.data(), p, 2 * (size_t)n);
    return s;
}
static QString dp4_wzat(const QByteArray &b, int at)   /* a String of UTF-16 up to its 0 (or the end) */
{
    if (at < 0 || at >= b.size()) return QString();
    int n = 0;
    while (at + 2 * n + 1 < b.size() && (b[at + 2 * n] || b[at + 2 * n + 1])) n++;
    return dp4_qs(b.constData() + at, n);
}
static QString dp4_guid(const QByteArray &b) { return b.size() >= 16 ? d8_guidtxt(b.left(16)) : QString(DP4_ZGUID); }
/* a GUID of the API: "{...}" (or without braces); false: not one */
static bool dp4_guidin(const QString &s, QByteArray &out)
{
    QString t = s.trimmed();
    QUuid u(t);
    if (u.isNull()) {
        out = QByteArray(16, 0);
        return t.isEmpty() || !t.compare(DP4_ZGUID, Qt::CaseInsensitive);
    }
    out = d8_guidbin(u.toString(QUuid::WithBraces));
    return true;
}
static QByteArray dp4_gb(const char *g) { return d8_guidbin(QString::fromLatin1(g)); }
static vb_u32 dp4_rand32() { return QRandomGenerator::global()->generate(); }
static qint64 dp4_now() { return (qint64)(vb_u32)dx_ticks(); }

/* ---------------------------------------------------------------- the description of a session (DPSESSIONDESC2) */
struct Dp4Desc {
    vb_i32 flags = 0, max = 0, cur = 0, r1 = 0, r2 = 0, u[4] = { 0, 0, 0, 0 };
    QByteArray inst = QByteArray(16, 0), app = QByteArray(16, 0);
    QString name, pw;
};
static QByteArray dp4_desc_bytes(const Dp4Desc &d)    /* the 80 bytes (the Strings' pointers 0) */
{
    QByteArray b;
    d8_le(b, 80); d8_le(b, (vb_u32)d.flags);
    b += d.inst.left(16); b += d.app.left(16);
    d8_le(b, (vb_u32)d.max); d8_le(b, (vb_u32)d.cur); d8_le(b, 0); d8_le(b, 0);
    d8_le(b, (vb_u32)d.r1); d8_le(b, (vb_u32)d.r2);
    for (int i = 0; i < 4; i++) d8_le(b, (vb_u32)d.u[i]);
    return b;
}
static Dp4Desc dp4_desc_from(const QByteArray &b, int at)
{
    Dp4Desc d;
    if (at < 0 || at + 80 > b.size()) return d;
    d.flags = (vb_i32)dp4_rd(b, at + 4);
    d.inst = b.mid(at + 8, 16); d.app = b.mid(at + 24, 16);
    d.max = (vb_i32)dp4_rd(b, at + 40); d.cur = (vb_i32)dp4_rd(b, at + 44);
    d.r1 = (vb_i32)dp4_rd(b, at + 56); d.r2 = (vb_i32)dp4_rd(b, at + 60);
    for (int i = 0; i < 4; i++) d.u[i] = (vb_i32)dp4_rd(b, at + 64 + 4 * i);
    return d;
}

/* ---------------------------------------------------------------- the objects without a session */
struct Dp4Addr : DxImpl { QByteArray b; };                       /* DirectPlayAddress: the chunks of DPADDRESS */
struct Dp4Sd : DxImpl { Dp4Desc d; };                            /* DirectPlaySessionData */
struct Dp4Msg : DxImpl { QByteArray b; int pos = 0; };           /* DirectPlayMessage */
struct Dp4Conn : DxImpl {                                        /* DirectPlayLobbyConnection (DPLCONNECTION) */
    vb_i32 flags = 0; Dp4Desc d; bool hasd = false; QByteArray sp = QByteArray(16, 0), addr; QString sname, lname;
};
struct Dp4EnumConn : DxImpl { struct E { QString name, guid; vb_i32 flags; QByteArray addr; }; std::vector<E> v; };
struct Dp4EnumPl : DxImpl { struct E { vb_i32 id, type, flags; QString sname, lname; }; std::vector<E> v; };
struct Dp4EnumSess : DxImpl { std::vector<Dp4Desc> v; };
struct Dp4EnumApps : DxImpl { struct E { QString name, guid; }; std::vector<E> v; };

static dxif *dp4_newmsg(const QByteArray &b) { Dp4Msg *m = new Dp4Msg; m->b = b; return dx_new("DirectPlayMessage", m); }
static dxif *dp4_newsd(const Dp4Desc &d) { Dp4Sd *s = new Dp4Sd; s->d = d; return dx_new("DirectPlaySessionData", s); }
static dxif *dp4_newaddr(const QByteArray &b) { Dp4Addr *a = new Dp4Addr; a->b = b; return dx_new("DirectPlayAddress", a); }

/* ---------------------------------------------------------------- addresses (the chunks: GUID, size, data) */
static void dp4_chunk(QByteArray &b, const char *guid, const QByteArray &data)
{
    b += dp4_gb(guid); d8_le(b, (vb_u32)data.size()); b += data;
}
static QByteArray dp4_address(const char *sp, const QByteArray &more, bool term = false)
{
    QByteArray body;
    dp4_chunk(body, DPAID_SP, dp4_gb(sp));
    body += more;
    if (term) { body += QByteArray(16, 0); d8_le(body, 0); }   /* (the addresses of EnumConnections: a chunk of 0s) */
    QByteArray b, n; d8_le(n, (vb_u32)(24 + body.size()));
    dp4_chunk(b, DPAID_TOTALSIZE, n);
    b += body;
    return b;
}
static QByteArray dp4_chunk_find(const QByteArray &b, const char *guid, bool *found = nullptr)
{
    QByteArray g = dp4_gb(guid);
    int at = 0;
    if (found) *found = false;
    while (at + 20 <= b.size()) {
        vb_u32 n = dp4_rd(b, at + 16);
        if (at + 20 + (qint64)n > b.size()) break;
        if (b.mid(at, 16) == g) { if (found) *found = true; return b.mid(at + 20, (int)n); }
        at += 20 + (int)n;
    }
    return QByteArray();
}
static QString dp4_addr_sp(const QByteArray &b) { QByteArray g = dp4_chunk_find(b, DPAID_SP); return g.size() == 16 ? dp4_guid(g) : QString(); }
/* the host of an address of TCP/IP (DPAID_INetW / DPAID_INet) and its port (DPAID_INetPort; 0 none) */
static QString dp4_addr_host(const QByteArray &b, int *port)
{
    bool f = false;
    QByteArray p = dp4_chunk_find(b, DPAID_INETPORT, &f);
    *port = f && p.size() >= 2 ? dp4_rd16(p, 0) : 0;
    QByteArray w = dp4_chunk_find(b, DPAID_INETW, &f);
    if (f) return dp4_wzat(w, 0).trimmed();
    QByteArray a = dp4_chunk_find(b, DPAID_INET, &f);
    if (f) { int z = a.indexOf('\0'); return QString::fromLatin1(z >= 0 ? a.left(z) : a).trimmed(); }
    return QString();
}
static QByteArray dp4_inet_address(const QString &host, int port)
{
    QByteArray more;
    dp4_chunk(more, DPAID_INETW, dp4_wz(host));
    if (port) { QByteArray p; dp4_le16(p, port); dp4_chunk(more, DPAID_INETPORT, p); }
    return dp4_address(DP4_SP_TCPIP, more);
}

DXM(DirectPlayAddress, GetAddress)(dxif *self, vb_i32 *pAddress, vb_i32 *length)
{
    Dp4Addr *a = dx_impl<Dp4Addr>(self);
    if (!a) return DXE_INVALIDARG;
    a->b.detach();
    *pAddress = a->b.isEmpty() ? 0 : vb_varptr(a->b.constData(), (vb_i32)a->b.size());
    *length = (vb_i32)a->b.size();
    return DX_OK;
}
DXM(DirectPlayAddress, SetAddress)(dxif *self, vb_i32 pAddress, vb_i32 length)
{
    Dp4Addr *a = dx_impl<Dp4Addr>(self);
    if (!a || length < 0) return DXE_INVALIDARG;
    if (!length) { a->b.clear(); return DX_OK; }
    const char *p = (const char *)vb_ptr_resolve(pAddress, length);
    if (!p) return DXE_INVALIDARG;
    a->b = QByteArray(p, length);
    return DX_OK;
}

/* ---------------------------------------------------------------- DirectPlaySessionData */
static Dp4Sd *dp4_sd(dxif *p) { return dx_impl<Dp4Sd>(p); }
#define DP4SD_SETL(F) DXM(DirectPlaySessionData, Set##F)(dxif *self, vb_i32 val) \
    { Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; s->d.DP4SD_FIELD_##F = val; return DX_OK; } \
    DXM(DirectPlaySessionData, Get##F)(dxif *self, vb_i32 *val) \
    { Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; *val = s->d.DP4SD_FIELD_##F; return DX_OK; }
#define DP4SD_FIELD_MaxPlayers max
#define DP4SD_FIELD_CurrentPlayers cur
#define DP4SD_FIELD_User1 u[0]
#define DP4SD_FIELD_User2 u[1]
#define DP4SD_FIELD_User3 u[2]
#define DP4SD_FIELD_User4 u[3]
#define DP4SD_FIELD_Flags flags
DP4SD_SETL(MaxPlayers)
DP4SD_SETL(CurrentPlayers)
DP4SD_SETL(User1)
DP4SD_SETL(User2)
DP4SD_SETL(User3)
DP4SD_SETL(User4)
DP4SD_SETL(Flags)
DXM(DirectPlaySessionData, SetGuidInstance)(dxif *self, vb_wchar *guid)
{
    Dp4Sd *s = dp4_sd(self);
    if (!s) return DXE_INVALIDARG;
    return dp4_guidin(dx_str(guid), s->d.inst) ? DX_OK : DXE_INVALIDARG;   /* (a bad one: 0s and error 5, as dx7vb) */
}
DXM(DirectPlaySessionData, GetGuidInstance)(dxif *self, vb_wchar **guid)
{ Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; *guid = dx_bstr(dp4_guid(s->d.inst)); return DX_OK; }
DXM(DirectPlaySessionData, SetGuidApplication)(dxif *self, vb_wchar *guid)
{
    Dp4Sd *s = dp4_sd(self);
    if (!s) return DXE_INVALIDARG;
    return dp4_guidin(dx_str(guid), s->d.app) ? DX_OK : DXE_INVALIDARG;
}
DXM(DirectPlaySessionData, GetGuidApplication)(dxif *self, vb_wchar **guid)
{ Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; *guid = dx_bstr(dp4_guid(s->d.app)); return DX_OK; }
DXM(DirectPlaySessionData, SetSessionName)(dxif *self, vb_wchar *val)
{ Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; s->d.name = dx_str(val); return DX_OK; }
DXM(DirectPlaySessionData, GetSessionName)(dxif *self, vb_wchar **val)
{ Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; *val = dx_bstr(s->d.name); return DX_OK; }
DXM(DirectPlaySessionData, SetSessionPassword)(dxif *self, vb_wchar *val)
{ Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; s->d.pw = dx_str(val); return DX_OK; }
DXM(DirectPlaySessionData, GetSessionPassword)(dxif *self, vb_wchar **val)
{ Dp4Sd *s = dp4_sd(self); if (!s) return DXE_INVALIDARG; *val = dx_bstr(s->d.pw); return DX_OK; }
DXM(DirectPlaySessionData, GetData)(dxif *self, void *val)
{
    Dp4Sd *s = dp4_sd(self);
    if (!s || !val) return DXE_INVALIDARG;
    QByteArray b = dp4_desc_bytes(s->d);
    memcpy(val, b.constData(), (size_t)b.size());
    return DX_OK;
}

/* ---------------------------------------------------------------- DirectPlayMessage
 * WriteString: the length in bytes (a Long), the characters, a 0, and room for as many bytes again (dx7vb: "HiΩ"
 * takes 16 bytes, "" 4); ReadString: the characters up to a 0 (SysAllocString), the position past the length and
 * twice the length; past the end: E_FAIL. The numbers past the end: what is there (0s here). */
static Dp4Msg *dp4_msg(dxif *p) { return dx_impl<Dp4Msg>(p); }
static void dp4_mput(Dp4Msg *m, const void *p, int n) { m->b.append((const char *)p, n); }
static void dp4_mget(Dp4Msg *m, void *p, int n)
{
    memset(p, 0, (size_t)n);
    int k = std::max(0, std::min(n, (int)m->b.size() - m->pos));
    if (k > 0 && m->pos >= 0) memcpy(p, m->b.constData() + m->pos, (size_t)k);
    m->pos += n;
}
DXM(DirectPlayMessage, WriteGuid)(dxif *self, vb_wchar *val)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m) return DXE_INVALIDARG;
    QByteArray g;
    if (!dp4_guidin(dx_str(val), g)) return DXE_INVALIDARG;
    m->b += g;
    return DX_OK;
}
DXM(DirectPlayMessage, ReadGuid)(dxif *self, vb_wchar **val)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m) return DXE_INVALIDARG;
    char g[16];
    dp4_mget(m, g, 16);
    *val = dx_bstr(dp4_guid(QByteArray(g, 16)));
    return DX_OK;
}
DXM(DirectPlayMessage, WriteString)(dxif *self, vb_wchar *val)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m) return DXE_INVALIDARG;
    QString s = dx_str(val);
    vb_i32 n = (vb_i32)s.size() * 2;
    dp4_mput(m, &n, 4);
    if (n) {
        QByteArray c = dp4_wz(s);
        c.append(n - 2, '\0');
        m->b += c;
    }
    return DX_OK;
}
DXM(DirectPlayMessage, ReadString)(dxif *self, vb_wchar **val)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m) return DXE_INVALIDARG;
    if (m->pos < 0 || m->pos + 4 > m->b.size()) return DXE_FAIL;
    vb_i32 n = (vb_i32)dp4_rd(m->b, m->pos);
    *val = dx_bstr(dp4_wzat(m->b, m->pos + 4));
    m->pos += 4 + 2 * std::max(0, n);
    return DX_OK;
}
#define DP4MSG_RW(T, N) DXM(DirectPlayMessage, Write##N)(dxif *self, T val) \
    { Dp4Msg *m = dp4_msg(self); if (!m) return DXE_INVALIDARG; dp4_mput(m, &val, (int)sizeof val); return DX_OK; } \
    DXM(DirectPlayMessage, Read##N)(dxif *self, T *val) \
    { Dp4Msg *m = dp4_msg(self); if (!m) return DXE_INVALIDARG; dp4_mget(m, val, (int)sizeof *val); return DX_OK; }
DP4MSG_RW(vb_i32, Long)
DP4MSG_RW(vb_i16, Short)
DP4MSG_RW(float, Single)
DP4MSG_RW(double, Double)
DP4MSG_RW(vb_u8, Byte)
DXM(DirectPlayMessage, MoveToTop)(dxif *self) { Dp4Msg *m = dp4_msg(self); if (!m) return DXE_INVALIDARG; m->pos = 0; return DX_OK; }
DXM(DirectPlayMessage, Clear)(dxif *self) { Dp4Msg *m = dp4_msg(self); if (!m) return DXE_INVALIDARG; m->b.clear(); m->pos = 0; return DX_OK; }
DXM(DirectPlayMessage, GetMessageSize)(dxif *self, vb_i32 *ret)
{ Dp4Msg *m = dp4_msg(self); if (!m) return DXE_INVALIDARG; *ret = (vb_i32)m->b.size(); return DX_OK; }
DXM(DirectPlayMessage, GetMessageData)(dxif *self, void *userDefinedType)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m || !userDefinedType) return DXE_INVALIDARG;
    if (!m->b.isEmpty()) memcpy(userDefinedType, m->b.constData(), (size_t)m->b.size());
    return DX_OK;
}
DXM(DirectPlayMessage, SetMessageData)(dxif *self, void *userDefinedType, vb_i32 size)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m || size < 0 || (size && !userDefinedType)) return DXE_INVALIDARG;
    m->b = QByteArray((const char *)userDefinedType, size);
    m->pos = 0;
    return DX_OK;
}
DXM(DirectPlayMessage, GetPointer)(dxif *self, vb_i32 *ret)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m) return DXE_INVALIDARG;
    m->b.detach();
    *ret = m->b.isEmpty() ? 0 : vb_varptr(m->b.constData(), (vb_i32)m->b.size());
    return DX_OK;
}
DXM(DirectPlayMessage, MoveToSecureMessage)(dxif *self) { (void)self; return DX_OK; }
/* the system messages: the data of DPMSG_CREATEPLAYERORGROUP (at 48: the data, then the names), the String of
   DPMSG_CHAT (after the 24 bytes of the message and the 12 of DPCHAT), the description of DPMSG_SETSESSIONDESC */
DXM(DirectPlayMessage, ReadSysMsgData)(dxif *self, vb_wchar **ret)
{
    Dp4Msg *m = dp4_msg(self);
    /* dx7vb (VB6 oracle e5): of the creation of a group and of the change of a group's data, an empty String; of the
       other messages (a player's), E_FAIL */
    if (!m) return DXE_INVALIDARG;
    vb_u32 k = dp4_rd(m->b, 0);
    if (m->b.size() < 20 || (k != DPSYS_CREATEPLAYERORGROUP && k != DPSYS_SETPLAYERORGROUPDATA) || dp4_rd(m->b, 4) != 0) return DXE_FAIL;
    *ret = dx_bstr(QString());
    return DX_OK;
}
DXM(DirectPlayMessage, ReadSysChatString)(dxif *self, vb_wchar **ret)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m) return DXE_INVALIDARG;
    if (m->b.size() < 36 || dp4_rd(m->b, 0) != DPSYS_CHAT) return DXE_FAIL;
    *ret = dx_bstr(dp4_wzat(m->b, 36));
    return DX_OK;
}
DXM(DirectPlayMessage, ReadSysMsgSessionDesc)(dxif *self, dxif **ret)
{
    Dp4Msg *m = dp4_msg(self);
    if (!m) return DXE_INVALIDARG;
    if (m->b.size() < 84 || dp4_rd(m->b, 0) != DPSYS_SETSESSIONDESC) return DXE_FAIL;
    Dp4Desc d = dp4_desc_from(m->b, 4);
    if (vb_u32 at = dp4_rd(m->b, 4 + 48)) d.name = dp4_wzat(m->b, (int)at);   /* (the "pointers": offsets) */
    if (vb_u32 at = dp4_rd(m->b, 4 + 52)) d.pw = dp4_wzat(m->b, (int)at);
    *ret = dp4_newsd(d);
    return DX_OK;
}

/* ---------------------------------------------------------------- DirectPlay4: the session
 * The name table holds the players and the groups of the session, the system players (one for each computer, the
 * host's with DPLAYI_NAMESRVR) among them; a system player knows where its computer listens (the SOCKADDR_INs of
 * the service provider's data: the address 0.0.0.0 is the computer that sent it). The host gives the ids:
 * (a counter << 16 | an index not in use) ^ Reserved1 of the description. */
struct Dp4Ent {
    vb_i32 id = 0; bool group = false;
    vb_i32 flags = 0;                            /* DPLAYI_SYSPLAYER, NAMESRVR, INGROUP, LOCAL */
    vb_i32 api = 0;                              /* the flags of CreatePlayer / CreateGroup (spectator, staging area ...) */
    vb_i32 sys = 0;                              /* the system player of its computer */
    vb_i32 ver = DP4_VERSION;
    QString sname, lname; QByteArray rdata, ldata;
    vb_i32 parent = 0, owner = 0;
    std::vector<vb_i32> members, shortcuts;      /* a group: its players, the groups added to it (in their order) */
    QString ip; int tport = 0, uport = 0;        /* a system player: its computer */
    vb_i32 event = 0;
    qint64 born = 0;
    bool local() const { return (flags & DPLAYI_LOCAL) != 0; }
    bool sysp() const { return (flags & DPLAYI_SYSPLAYER) != 0; }
};
struct Dp4Link { long long s = -1; QString ip; int rport = 0; bool up = false, dead = false; QByteArray in, out; qint64 t0 = 0; };
struct Dp4Item { vb_i32 from = 0, to = 0; QByteArray b; };       /* a message of the queue (from 0: a system message) */
struct Dp4Found { Dp4Desc d; QString ip; int port = 0; };
struct Dp4Frag { QByteArray buf; int got = 0, total = 0, next = 0; };
struct Dp4Join { vb_i32 sys = 0; std::set<vb_i32> acks; qint64 due = 0; QString ip; };
struct Dp4Lobbied;
struct Dp4 : DxImpl {
    int sp = 0;                                  /* 0 not initialized, 1 TCP/IP, 2 another service provider */
    QByteArray initaddr; QString addrhost; int addrport = 0;
    bool open = false, host = false, lost = false;
    Dp4Desc d;
    vb_i32 me = 0, hostsys = 0;
    std::vector<Dp4Ent> nt;
    long long ls = -1, us = -1; int port = 0;
    std::vector<std::unique_ptr<Dp4Link>> lk;
    std::deque<Dp4Item> q;
    vb_u32 idcount = 0; std::set<vb_i32> resv;   /* the host: the counter of the ids, the ids given and not yet created */
    int wait = 0; vb_i32 gotid = 0; DXHR gothr = 0; bool got = false;   /* a request to the host and its answer */
    QString hostip; int hostport = 0;
    std::vector<Dp4Found> found; bool enumasync = false; qint64 enumnext = 0; QByteArray enumapp; QString enumpw;
    vb_i32 enumflags = 0, enumms = 0;
    std::map<QByteArray, Dp4Frag> frags;
    std::vector<Dp4Join> joins;
    vb_i32 sendid = 0;
    qint64 pingnext = 0;
    vb_i32 lobbyapp = 0;                         /* (opened by DirectPlayLobby3.Connect: the lobby is told how it went) */
    DpLine *line = nullptr;                      /* the serial / modem provider (sp 3 / 4): its line (Phase 55) */
    DpLineCfg lcfg; bool lcfgset = false; QString lphone, lmodem;
    enum { P2CHUNK = 65000 };                    /* (PACKET2: the most data in one packet) */
    struct P2Out { QByteArray guid, msg; int idx = 0, total = 1, tries = 0; qint64 next = 0, first = 0, sent = 0; };
    std::vector<P2Out> p2out; std::deque<QByteArray> p2done; qint64 p2rtt = 0;
    ~Dp4() override;
};
static std::set<Dp4 *> &dp4_all() { static std::set<Dp4 *> s; return s; }
static Dp4 *dp4_of(dxif *p) { return dx_impl<Dp4>(p); }
static Dp4Ent *dp4_ent(Dp4 *P, vb_i32 id)
{
    if (!id) return nullptr;
    for (auto &e : P->nt) if (e.id == id) return &e;
    return nullptr;
}
static Dp4Ent *dp4_player(Dp4 *P, vb_i32 id) { Dp4Ent *e = dp4_ent(P, id); return e && !e->group && !e->sysp() ? e : nullptr; }
static Dp4Ent *dp4_group(Dp4 *P, vb_i32 id) { Dp4Ent *e = dp4_ent(P, id); return e && e->group ? e : nullptr; }
static int dp4_count(Dp4 *P)                     /* the players of the session (not the system players) */
{
    int n = 0;
    for (auto &e : P->nt) if (!e.group && !e.sysp()) n++;
    return n;
}
static void dp4_recount(Dp4 *P) { P->d.cur = dp4_count(P); }

/* ---------------------------------------------------------------- the messages of the local players */
static bool dp4_trace();
static void dp4_queue(Dp4 *P, vb_i32 from, vb_i32 to, const QByteArray &b)
{
    if (dp4_trace()) fprintf(stderr, "dp4 %p queue %x -> %x (%d) %d\n", (void *)P, (unsigned)from, (unsigned)to, from ? -1 : (int)dp4_rd(b, 0), dx_ticks());
    P->q.push_back(Dp4Item{ from, to, b });
    Dp4Ent *e = dp4_ent(P, to);
    if (e && e->event) dx_event_set(e->event);
}
/* a system message to the local players (newest first), but one */
static void dp4_sys(Dp4 *P, const QByteArray &m, vb_i32 except = 0)
{
    std::vector<vb_i32> to;
    for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it)
        if (!it->group && !it->sysp() && it->local() && it->id != except) to.push_back(it->id);
    for (vb_i32 id : to) dp4_queue(P, 0, id, m);
}
/* the bytes of the system messages: the "pointers" of their Strings and data are offsets in the message */
static void dp4_name(QByteArray &head, QByteArray &tail, int base, const Dp4Ent &e)
{
    /* (dplayx: the long name first for a group in a group - VB6 oracle d1) */
    QByteArray sn = e.sname.isEmpty() ? QByteArray() : dp4_wz(e.sname), ln = e.lname.isEmpty() ? QByteArray() : dp4_wz(e.lname);
    int at = base + (int)tail.size();
    int so = sn.isEmpty() ? 0 : e.parent ? at + (int)ln.size() : at, lo = ln.isEmpty() ? 0 : e.parent ? at : at + (int)sn.size();
    d8_le(head, 16); d8_le(head, 0); d8_le(head, (vb_u32)so); d8_le(head, (vb_u32)lo);
    tail += e.parent ? ln + sn : sn + ln;
}
static vb_i32 dp4_apiflags(const Dp4Ent &e) { return (e.local() ? 8 : 0) | e.api; }
static QByteArray dp4_m_create(Dp4 *P, const Dp4Ent &e)
{
    QByteArray h, t;
    d8_le(h, DPSYS_CREATEPLAYERORGROUP); d8_le(h, e.group ? 0 : 1); d8_le(h, (vb_u32)e.id); d8_le(h, (vb_u32)P->d.cur);
    d8_le(h, e.rdata.isEmpty() ? 0 : 48); d8_le(h, (vb_u32)e.rdata.size());
    t += e.rdata;
    dp4_name(h, t, 48, e);
    d8_le(h, (vb_u32)e.parent); d8_le(h, (vb_u32)dp4_apiflags(e));
    return h + t;
}
static QByteArray dp4_m_destroy(const Dp4Ent &e)
{
    QByteArray h, t;
    d8_le(h, DPSYS_DESTROYPLAYERORGROUP); d8_le(h, e.group ? 0 : 1); d8_le(h, (vb_u32)e.id);
    d8_le(h, e.ldata.isEmpty() ? 0 : 52); d8_le(h, (vb_u32)e.ldata.size()); t += e.ldata;
    d8_le(h, e.rdata.isEmpty() ? 0 : (vb_u32)(52 + t.size())); d8_le(h, (vb_u32)e.rdata.size()); t += e.rdata;
    dp4_name(h, t, 52, e);
    d8_le(h, (vb_u32)e.parent); d8_le(h, (vb_u32)dp4_apiflags(e));
    return h + t;
}
static QByteArray dp4_m_3(vb_u32 type, vb_i32 a, vb_i32 b) { QByteArray m; d8_le(m, type); d8_le(m, (vb_u32)a); d8_le(m, (vb_u32)b); return m; }
static QByteArray dp4_m_data(const Dp4Ent &e)
{
    QByteArray m;
    d8_le(m, DPSYS_SETPLAYERORGROUPDATA); d8_le(m, e.group ? 0 : 1); d8_le(m, (vb_u32)e.id);
    d8_le(m, e.rdata.isEmpty() ? 0 : 20); d8_le(m, (vb_u32)e.rdata.size());
    return m + e.rdata;
}
static QByteArray dp4_m_name(const Dp4Ent &e)
{
    QByteArray h, t;
    d8_le(h, DPSYS_SETPLAYERORGROUPNAME); d8_le(h, e.group ? 0 : 1); d8_le(h, (vb_u32)e.id);
    dp4_name(h, t, 28, e);
    return h + t;
}
static QByteArray dp4_m_desc(Dp4 *P)
{
    QByteArray h, t;
    d8_le(h, DPSYS_SETSESSIONDESC);
    QByteArray d = dp4_desc_bytes(P->d);
    if (!P->d.name.isEmpty()) { vb_u32 at = 84 + (vb_u32)t.size(); memcpy(d.data() + 48, &at, 4); t += dp4_wz(P->d.name); }
    if (!P->d.pw.isEmpty()) { vb_u32 at = 84 + (vb_u32)t.size(); memcpy(d.data() + 52, &at, 4); t += dp4_wz(P->d.pw); }
    return h + d + t;
}
static QByteArray dp4_m_chat(vb_i32 from, vb_i32 to, vb_i32 group, const QString &s)
{
    QByteArray m;
    d8_le(m, DPSYS_CHAT); d8_le(m, 0); d8_le(m, (vb_u32)from); d8_le(m, (vb_u32)to); d8_le(m, (vb_u32)group); d8_le(m, 24);
    d8_le(m, 12); d8_le(m, 0); d8_le(m, 36);
    return m + dp4_wz(s);
}
static QByteArray dp4_m_1(vb_u32 type) { QByteArray m; d8_le(m, type); return m; }

/* ---------------------------------------------------------------- the wire: the header of the service provider
 * size | 0xFAB << 20, the SOCKADDR_IN of our stream (the address 0.0.0.0), then "play", the command, the version
 * (a WORD each: the command first, as dplayx of Windows XP sends them) */
static QByteArray dp4_sockaddr(int port, const QString &ip = QString())
{
    QByteArray b;
    dp4_le16(b, 2);
    b.append((char)((port >> 8) & 255)); b.append((char)(port & 255));
    quint32 a = 0;
    if (!ip.isEmpty()) { QStringList p = ip.split('.'); if (p.size() == 4) for (int i = 0; i < 4; i++) a |= (quint32)(p[i].toUInt() & 255) << (8 * i); }
    d8_le(b, a);
    b.append(8, '\0');
    return b;
}
static void dp4_sockaddr_get(const QByteArray &b, int at, QString &ip, int &port)
{
    if (at < 0 || at + 16 > b.size()) { ip.clear(); port = 0; return; }
    port = (uchar)b[at + 2] << 8 | (uchar)b[at + 3];
    vb_u32 a = dp4_rd(b, at + 4);
    ip = a ? QString("%1.%2.%3.%4").arg(a & 255).arg((a >> 8) & 255).arg((a >> 16) & 255).arg(a >> 24) : QString();
}
static QByteArray dp4_frame(Dp4 *P, int cmd, const QByteArray &payload)
{
    QByteArray b;
    d8_le(b, 0);
    b += dp4_sockaddr(P->port);
    b += "play";
    dp4_le16(b, cmd); dp4_le16(b, DP4_VERSION);   /* (the command first: dplayx of Windows XP) */
    b += payload;
    vb_u32 n = (vb_u32)b.size() | DP4_TOKEN;
    memcpy(b.data(), &n, 4);
    return b;
}
static QByteArray dp4_pframe(Dp4 *P, vb_i32 from, vb_i32 to, const QByteArray &data)   /* DPSP_MSG_PLAYERMESSAGE */
{
    QByteArray b;
    d8_le(b, 0);
    b += dp4_sockaddr(P->port);
    if (!(P->d.flags & DPSESSION_NOMESSAGEID)) { d8_le(b, (vb_u32)from); d8_le(b, (vb_u32)to); }
    else if (data.size() >= 4 && data.left(4) == "play") {         /* (the data would look like a command: wrapped) */
        QByteArray w = dp4_frame(P, DPSP_PLAYERWRAPPER, b.mid(20) + data);
        return w;
    }
    b += data;
    vb_u32 n = (vb_u32)b.size() | DP4_TOKEN;
    memcpy(b.data(), &n, 4);
    return b;
}

/* ---------------------------------------------------------------- sockets */
static void dp4_link_close(Dp4Link *l) { if (l->s != -1) lbnet_close(l->s); l->s = -1; l->dead = true; }
static void dp4_sockets_close(Dp4 *P)
{
    for (auto &l : P->lk) dp4_link_close(l.get());
    P->lk.clear();
    lbnet_close(P->ls); lbnet_close(P->us);
    P->ls = P->us = -1; P->port = 0;
}
/* a port of 2300-2400 for TCP (listening) and UDP */
static bool dp4_sockets(Dp4 *P)
{
    if (P->ls != -1) return true;
    for (int p = 2300; p <= 2400; p++) {
        long long t = lbnet_open(0);
        if (t == -1) return false;
        if (lbnet_bind(t, "", p) || lbnet_listen(t)) { lbnet_close(t); continue; }
        long long u = lbnet_open(1);
        if (u == -1 || lbnet_bind(u, "", p)) { lbnet_close(t); lbnet_close(u); continue; }
        P->ls = t; P->us = u; P->port = p;
        return true;
    }
    return false;
}
static QString dp4_peerip(const QString &ip) { return ip.isEmpty() ? QString("127.0.0.1") : ip; }
/* a message to a computer over TCP: a link to it that is there (one we made, or one it made with its port), or a
   new one */
static bool dp4_trace();
static void dp4_dump(const QByteArray &b);
static void dp4_line_send(Dp4 *P, const QByteArray &b, bool reliable);
static void dp4_tcp(Dp4 *P, const QString &ip0, int port, const QByteArray &b)
{
    if (P->line) { dp4_line_send(P, b, true); return; }     /* (the serial and modem providers: their line) */
    QString ip = dp4_peerip(ip0);
    if (dp4_trace()) fprintf(stderr, "dp4 %p -> %s:%d cmd %d (%d bytes)\n", (void *)P, ip.toLatin1().constData(), port, b.mid(20, 4) == "play" ? dp4_rd16(b, 24) : -1, (int)b.size());
    dp4_dump(b);
    if (!port || !dp4_sockets(P)) return;
    for (auto &l : P->lk)
        if (!l->dead && l->rport == port && (l->ip == ip || (ip.startsWith("127.") && l->ip.startsWith("127.")))) { l->out += b; return; }
    auto l = std::make_unique<Dp4Link>();
    l->s = lbnet_open(0);
    if (l->s == -1) return;
    int e = lbnet_connect(l->s, ip.toLatin1().constData(), port);
    if (e && e != 10035 && e != 10036 && e != 115 && e != 10037) { lbnet_close(l->s); return; }
    l->up = !e;
    l->ip = ip; l->rport = port; l->t0 = dp4_now();
    l->out = b;
    P->lk.push_back(std::move(l));
}
/* a datagram: without the 20 bytes of the service provider (dplayx of Windows XP sends the messages of the players'
   datagram ports so: idFrom, idTo, the data / "play" ...); those to the port of the enumerations (47624) with them */
static void dp4_udp(Dp4 *P, const QString &ip, int port, const QByteArray &b0, bool hdr = false)
{
    if (P->line) { if (!hdr) dp4_line_send(P, b0, false); return; }
    if (!port || !dp4_sockets(P)) return;
    QByteArray b = hdr ? b0 : b0.mid(20);
    if (dp4_trace()) { fprintf(stderr, "dp4 %p -> %s:%d/udp (%d bytes)\n", (void *)P, dp4_peerip(ip).toLatin1().constData(), port, (int)b.size()); dp4_dump(b); }
    lbnet_sendto(P->us, dp4_peerip(ip).toLatin1().constData(), port, b.constData(), (int)b.size());
}
/* to a computer of the session (its system player), to all of them but ours */
static void dp4_to_sys(Dp4 *P, vb_i32 sys, const QByteArray &b)
{
    Dp4Ent *e = dp4_ent(P, sys);
    if (!e || sys == P->me) return;
    dp4_tcp(P, e->ip, e->tport, b);
}
static void dp4_to_all(Dp4 *P, const QByteArray &b, vb_i32 except = 0)
{
    std::vector<vb_i32> s;
    for (auto &e : P->nt) if (e.sysp() && e.id != P->me && e.id != except) s.push_back(e.id);
    for (vb_i32 id : s) dp4_to_sys(P, id, b);
}

/* ---------------------------------------------------------------- the name table on the wire
 * DPLAYI_PACKEDPLAYER (48 bytes, the names, the data of the service provider, the player's data, the ids of a
 * group) and DPLAYI_SUPERPACKEDPLAYER (16 bytes, the parts PlayerInfoMask says) */
static QByteArray dp4_spdata(Dp4 *P, const Dp4Ent *sys, const QString &forip)
{
    if (!sys || P->line) return QByteArray();   /* (dpmodemx: no data of its own in the players) */
    QString ip = sys->id == P->me ? QString() : dp4_peerip(sys->ip);
    if (ip.startsWith("127.") && !forip.startsWith("127.") && !forip.isEmpty()) { char l[16]; lbnet_localip(l); ip = QString::fromLatin1(l); }
    if (sys->id == P->me) return dp4_sockaddr(P->port) + dp4_sockaddr(P->port);
    return dp4_sockaddr(sys->tport, ip) + dp4_sockaddr(sys->uport, ip);
}
static QByteArray dp4_packed(Dp4 *P, const Dp4Ent &e, const QString &forip)
{
    QByteArray sn = e.sname.isEmpty() ? QByteArray() : dp4_wz(e.sname), ln = e.lname.isEmpty() ? QByteArray() : dp4_wz(e.lname);
    QByteArray spd = e.group ? QByteArray() : dp4_spdata(P, dp4_ent(P, e.sysp() ? e.id : e.sys), forip);
    QByteArray b;
    vb_i32 fl = e.flags & (DPLAYI_SYSPLAYER | DPLAYI_NAMESRVR | DPLAYI_INGROUP);
    if (e.local()) fl |= DPLAYI_LOCAL;
    d8_le(b, (vb_u32)(48 + sn.size() + ln.size() + spd.size() + e.rdata.size()));
    d8_le(b, (vb_u32)fl); d8_le(b, (vb_u32)e.id);
    d8_le(b, (vb_u32)sn.size()); d8_le(b, (vb_u32)ln.size()); d8_le(b, (vb_u32)spd.size()); d8_le(b, (vb_u32)e.rdata.size());
    d8_le(b, (vb_u32)e.members.size()); d8_le(b, (vb_u32)(e.sysp() ? e.id : e.sys)); d8_le(b, 48); d8_le(b, (vb_u32)e.ver);
    d8_le(b, (vb_u32)e.parent);
    b += sn; b += ln; b += spd; b += e.rdata;
    for (vb_i32 m : e.members) d8_le(b, (vb_u32)m);
    return b;
}
/* the name table's entry of a packed player (its length in *len); ip: the computer that sent it */
static Dp4Ent dp4_unpacked(const QByteArray &b, int at, bool group, const QString &ip, int *len)
{
    Dp4Ent e;
    e.group = group;
    e.flags = (vb_i32)dp4_rd(b, at + 4) & (DPLAYI_SYSPLAYER | DPLAYI_NAMESRVR | DPLAYI_INGROUP);
    e.id = (vb_i32)dp4_rd(b, at + 8);
    int sn = (int)dp4_rd(b, at + 12), ln = (int)dp4_rd(b, at + 16), spd = (int)dp4_rd(b, at + 20), pd = (int)dp4_rd(b, at + 24);
    int np = (int)dp4_rd(b, at + 28);
    e.sys = (vb_i32)dp4_rd(b, at + 32);
    int fixed = (int)dp4_rd(b, at + 36);
    if (fixed < 48) fixed = 48;
    e.ver = (vb_i32)dp4_rd(b, at + 40); e.parent = (vb_i32)dp4_rd(b, at + 44);
    if (sn < 0 || ln < 0 || spd < 0 || pd < 0 || np < 0 || np > 65536) { *len = -1; return e; }
    int p = at + fixed;
    if (sn) e.sname = dp4_wzat(b, p);
    p += sn;
    if (ln) e.lname = dp4_wzat(b, p);
    p += ln;
    if (spd >= 32) { dp4_sockaddr_get(b, p, e.ip, e.tport); QString u; dp4_sockaddr_get(b, p + 16, u, e.uport); }
    if (e.ip.isEmpty()) e.ip = ip;
    p += spd;
    e.rdata = b.mid(p, pd); p += pd;
    for (int i = 0; i < np; i++) e.members.push_back((vb_i32)dp4_rd(b, p + 4 * i));
    p += 4 * np;
    if (e.sysp()) e.sys = e.id;
    *len = p > b.size() ? -1 : p - at;
    return e;
}
static void dp4_vlen(QByteArray &b, vb_u32 v, int code) { if (code == 1) b.append((char)v); else if (code == 2) dp4_le16(b, (int)v); else d8_le(b, v); }
static int dp4_vcode(vb_u32 v) { return v < 256 ? 1 : v < 65536 ? 2 : 3; }
static vb_u32 dp4_vget(const QByteArray &b, int &p, int code)
{
    vb_u32 v = 0;
    if (code == 1) { v = p < b.size() ? (uchar)b[p] : 0; p += 1; }
    else if (code == 2) { v = (vb_u32)dp4_rd16(b, p); p += 2; }
    else if (code == 3) { v = dp4_rd(b, p); p += 4; }
    return v;
}
static QByteArray dp4_superpacked(Dp4 *P, const Dp4Ent &e, const QString &forip, bool shortcut)
{
    QByteArray b, t;
    vb_u32 mask = 0;
    if (!shortcut) {
        if (!e.sname.isEmpty()) { mask |= 1; t += dp4_wz(e.sname); }
        if (!e.lname.isEmpty()) { mask |= 2; t += dp4_wz(e.lname); }
        if (!e.rdata.isEmpty()) { int c = dp4_vcode((vb_u32)e.rdata.size()); mask |= (vb_u32)c << 4; dp4_vlen(t, (vb_u32)e.rdata.size(), c); t += e.rdata; }
        QByteArray spd = e.group ? QByteArray() : dp4_spdata(P, dp4_ent(P, e.sysp() ? e.id : e.sys), forip);
        if (!spd.isEmpty()) { mask |= 1u << 2; dp4_vlen(t, (vb_u32)spd.size(), 1); t += spd; }
        if (!e.members.empty()) {
            int c = dp4_vcode((vb_u32)e.members.size()); mask |= (vb_u32)c << 6;
            dp4_vlen(t, (vb_u32)e.members.size(), c);
            for (vb_i32 m : e.members) d8_le(t, (vb_u32)m);
        }
        if (e.parent) { mask |= 0x100; d8_le(t, (vb_u32)e.parent); }
    } else {
        int c = dp4_vcode((vb_u32)e.shortcuts.size()); mask |= (vb_u32)c << 9;
        dp4_vlen(t, (vb_u32)e.shortcuts.size(), c);
        for (vb_i32 m : e.shortcuts) d8_le(t, (vb_u32)m);
    }
    vb_i32 fl = e.flags & (DPLAYI_SYSPLAYER | DPLAYI_NAMESRVR | DPLAYI_INGROUP);
    if (e.local()) fl |= DPLAYI_LOCAL;
    d8_le(b, 16); d8_le(b, (vb_u32)fl); d8_le(b, (vb_u32)e.id); d8_le(b, mask);
    d8_le(b, (vb_u32)(e.sysp() ? e.ver : e.sys));
    return b + t;
}
static Dp4Ent dp4_unsuperpacked(const QByteArray &b, int at, bool group, const QString &ip, int *len)
{
    Dp4Ent e;
    e.group = group;
    int hs = (int)dp4_rd(b, at);
    if (hs < 16) hs = 16;
    e.flags = (vb_i32)dp4_rd(b, at + 4) & (DPLAYI_SYSPLAYER | DPLAYI_NAMESRVR | DPLAYI_INGROUP);
    e.id = (vb_i32)dp4_rd(b, at + 8);
    vb_u32 mask = dp4_rd(b, at + 12);
    vb_i32 vs = (vb_i32)dp4_rd(b, at + 16);
    if (e.sysp()) { e.ver = vs; e.sys = e.id; } else e.sys = vs;
    int p = at + hs + 4;
    if (mask & 1) { e.sname = dp4_wzat(b, p); p += 2 * (int)e.sname.size() + 2; }
    if (mask & 2) { e.lname = dp4_wzat(b, p); p += 2 * (int)e.lname.size() + 2; }
    if ((mask >> 4) & 3) { vb_u32 n = dp4_vget(b, p, (mask >> 4) & 3); e.rdata = b.mid(p, (int)n); p += (int)n; }
    if ((mask >> 2) & 3) {
        vb_u32 n = dp4_vget(b, p, (mask >> 2) & 3);
        if (n >= 32) { dp4_sockaddr_get(b, p, e.ip, e.tport); QString u; dp4_sockaddr_get(b, p + 16, u, e.uport); }
        p += (int)n;
    }
    if (e.ip.isEmpty()) e.ip = ip;
    if ((mask >> 6) & 3) {
        vb_u32 n = dp4_vget(b, p, (mask >> 6) & 3);
        if (n > 65536) { *len = -1; return e; }
        for (vb_u32 i = 0; i < n; i++) e.members.push_back((vb_i32)dp4_rd(b, p + 4 * (int)i));
        p += 4 * (int)n;
    }
    if (mask & 0x100) { e.parent = (vb_i32)dp4_rd(b, p); p += 4; }
    if ((mask >> 9) & 3) {
        vb_u32 n = dp4_vget(b, p, (mask >> 9) & 3);
        if (n > 65536) { *len = -1; return e; }
        for (vb_u32 i = 0; i < n; i++) e.shortcuts.push_back((vb_i32)dp4_rd(b, p + 4 * (int)i));
        p += 4 * (int)n;
    }
    *len = p > b.size() ? -1 : p - at;
    return e;
}

/* ---------------------------------------------------------------- the host: ids, the enumerations of the program
 * One UDP socket (and one of TCP) on port 47624 for the program, while one of its objects hosts: an enumeration is
 * answered for each session the program hosts (DirectPlay Helper does this on Windows) */
static vb_i32 dp4_newid(Dp4 *P)
{
    std::set<int> used;
    for (auto &e : P->nt) used.insert((int)(((vb_u32)e.id ^ (vb_u32)P->d.r1) & 0xFFFF));
    for (vb_i32 r : P->resv) used.insert((int)(((vb_u32)r ^ (vb_u32)P->d.r1) & 0xFFFF));
    int idx = 0;
    while (used.count(idx)) idx++;
    for (int k = 0; k < 70000; k++) {
        P->idcount = (P->idcount + 1) & 0xFFFF;
        vb_i32 id = (vb_i32)((((vb_u32)P->idcount << 16) | (vb_u32)idx) ^ (vb_u32)P->d.r1);
        if (id != 0 && id != -1 && !dp4_ent(P, id)) return id;
    }
    return 0;
}
static long long dp4_es = -1, dp4_et = -1;
static std::vector<std::unique_ptr<Dp4Link>> &dp4_elinks() { static std::vector<std::unique_ptr<Dp4Link>> v; return v; }
static void dp4_es_open()
{
    if (dp4_es == -1) {
        dp4_es = lbnet_open(1);
        if (dp4_es != -1 && (lbnet_udp_share(dp4_es) || lbnet_bind(dp4_es, "", DP4_ENUMPORT))) { lbnet_close(dp4_es); dp4_es = -1; }
    }
    if (dp4_et == -1) {
        dp4_et = lbnet_open(0);
        if (dp4_et != -1 && (lbnet_bind(dp4_et, "", DP4_ENUMPORT) || lbnet_listen(dp4_et))) { lbnet_close(dp4_et); dp4_et = -1; }
    }
}
static void dp4_es_check()                       /* (closed when no object of the program hosts) */
{
    for (Dp4 *P : dp4_all()) if (P->open && P->host) return;
    lbnet_close(dp4_es); lbnet_close(dp4_et);
    dp4_es = dp4_et = -1;
    for (auto &l : dp4_elinks()) dp4_link_close(l.get());
    dp4_elinks().clear();
}
/* DPSP_MSG_ENUMSESSIONS: a DPSP_MSG_ENUMSESSIONSREPLY of each session that fits, over TCP to the port of its header */
static void dp4_enum_reply(Dp4 *H, const QByteArray &b, const std::function<void(const QByteArray &)> &send)
{
    const int S = 20;
    if (b.size() < S + 32) return;
    QByteArray app = b.mid(S + 8, 16);
    int pwoff = (int)dp4_rd(b, S + 24);
    vb_i32 fl = (vb_i32)dp4_rd(b, S + 28);
    QString pw = pwoff ? dp4_wzat(b, S + pwoff) : QString();
    if (!H->open || !H->host || H->lost) return;
    if (!d8_guidnull(app) && app != H->d.app) return;
    bool full = (H->d.max && H->d.cur >= H->d.max) || (H->d.flags & (DPSESSION_NEWPLAYERSDISABLED | DPSESSION_JOINDISABLED));
    if ((fl & DPENUMSESSIONS_AVAILABLE) && !(fl & DPENUMSESSIONS_ALL) && full) return;
    if (!H->d.pw.isEmpty() && pw != H->d.pw && ((H->d.flags & DPSESSION_PRIVATE) || !(fl & DPENUMSESSIONS_PASSWORDREQUIRED))) return;
    QByteArray p = dp4_desc_bytes(H->d);
    d8_le(p, H->d.name.isEmpty() ? 0 : 8 + 80 + 4);
    if (!H->d.name.isEmpty()) p += dp4_wz(H->d.name);
    send(dp4_frame(H, DPSP_ENUMSESSIONSREPLY, p));
}
static void dp4_enum_answer(const QByteArray &b, const QString &ip)
{
    QString hip; int hport;
    dp4_sockaddr_get(b, 4, hip, hport);
    std::vector<Dp4 *> hosts(dp4_all().begin(), dp4_all().end());
    for (Dp4 *H : hosts)
        if (!H->line && H->sp == 1) dp4_enum_reply(H, b, [H, ip, hport](const QByteArray &r) { dp4_tcp(H, ip, hport, r); });
}
static Dp4Ent *dp4_sys_by(Dp4 *P, const QString &ip, int port)
{
    for (auto &e : P->nt) if (e.sysp() && e.tport == port && (dp4_peerip(e.ip) == dp4_peerip(ip) || (ip.startsWith("127.") && dp4_peerip(e.ip).startsWith("127.")))) return &e;
    return nullptr;
}

/* ---------------------------------------------------------------- the name table changes (from here or the wire) */
static void dp4_remove(Dp4 *P, vb_i32 id)
{
    for (auto &g : P->nt) {
        g.members.erase(std::remove(g.members.begin(), g.members.end(), id), g.members.end());
        g.shortcuts.erase(std::remove(g.shortcuts.begin(), g.shortcuts.end(), id), g.shortcuts.end());
    }
    P->nt.erase(std::remove_if(P->nt.begin(), P->nt.end(), [id](const Dp4Ent &e) { return e.id == id; }), P->nt.end());
    P->q.erase(std::remove_if(P->q.begin(), P->q.end(), [id](const Dp4Item &m) { return m.to == id && m.to; }), P->q.end());
    dp4_recount(P);
}
static void dp4_player_gone(Dp4 *P, vb_i32 id, bool wire)
{
    Dp4Ent *e = dp4_player(P, id);
    if (!e) return;
    for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it)
        if (it->group && std::find(it->members.begin(), it->members.end(), id) != it->members.end()) {
            it->members.erase(std::remove(it->members.begin(), it->members.end(), id), it->members.end());
            dp4_sys(P, dp4_m_3(DPSYS_DELETEPLAYERFROMGROUP, it->id, id), id);
            if (wire) { QByteArray p; d8_le(p, 0); d8_le(p, (vb_u32)id); d8_le(p, (vb_u32)it->id); d8_le(p, 0); d8_le(p, 0); dp4_to_all(P, dp4_frame(P, DPSP_DELETEPLAYERFROMGROUP, p)); }
            e = dp4_player(P, id);
        }
    QByteArray m = dp4_m_destroy(*e);
    if (wire) { QByteArray p; d8_le(p, 0); d8_le(p, (vb_u32)id); d8_le(p, 0); d8_le(p, 0); d8_le(p, 0); dp4_to_all(P, dp4_frame(P, DPSP_DELETEPLAYER, p)); }
    dp4_remove(P, id);
    dp4_sys(P, m, id);
}
static void dp4_group_gone(Dp4 *P, vb_i32 g, bool wire)
{
    Dp4Ent *e = dp4_group(P, g);
    if (!e) return;
    std::vector<vb_i32> mem(e->members.rbegin(), e->members.rend());
    for (vb_i32 m : mem) {
        Dp4Ent *ge = dp4_group(P, g);
        if (!ge) return;
        ge->members.erase(std::remove(ge->members.begin(), ge->members.end(), m), ge->members.end());
        dp4_sys(P, dp4_m_3(DPSYS_DELETEPLAYERFROMGROUP, g, m));
        if (wire) { QByteArray p; d8_le(p, 0); d8_le(p, (vb_u32)m); d8_le(p, (vb_u32)g); d8_le(p, 0); d8_le(p, 0); dp4_to_all(P, dp4_frame(P, DPSP_DELETEPLAYERFROMGROUP, p)); }
    }
    std::vector<vb_i32> subs;
    for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it) if (it->group && it->parent == g) subs.push_back(it->id);
    for (vb_i32 s : subs) dp4_group_gone(P, s, wire);
    e = dp4_group(P, g);
    if (!e) return;
    QByteArray m = dp4_m_destroy(*e);
    if (wire) { QByteArray p; d8_le(p, 0); d8_le(p, 0); d8_le(p, (vb_u32)g); d8_le(p, 0); d8_le(p, 0); dp4_to_all(P, dp4_frame(P, DPSP_DELETEGROUP, p)); }
    dp4_remove(P, g);
    dp4_sys(P, m);
}
static void dp4_send_iamhost(Dp4 *P)
{
    std::vector<vb_i32> s;
    for (auto &e : P->nt) if (e.sysp() && e.id != P->me) s.push_back(e.id);
    for (vb_i32 id : s) {
        QByteArray p;
        d8_le(p, (vb_u32)id); d8_le(p, (vb_u32)P->me); d8_le(p, DPLAYI_SYSPLAYER | DPLAYI_NAMESRVR | DPLAYI_INGROUP);
        d8_le(p, 32); p += dp4_sockaddr(P->port) + dp4_sockaddr(P->port);
        dp4_to_sys(P, id, dp4_frame(P, DPSP_IAMNAMESERVER, p));
    }
}
/* a computer left (its system player was deleted): its players go; the host: another takes its place
   (DPSESSION_MIGRATEHOST: the system player of the lowest id), or the session is lost */
static void dp4_computer_gone(Dp4 *P, vb_i32 sys)
{
    std::vector<vb_i32> pls, grs;
    for (auto &e : P->nt) if (!e.sysp() && e.sys == sys) (e.group ? grs : pls).push_back(e.id);
    for (vb_i32 id : pls) dp4_player_gone(P, id, false);
    dp4_remove(P, sys);
    if (sys != P->hostsys || P->host) return;
    if (P->d.flags & DPSESSION_MIGRATEHOST) {
        vb_i32 lo = 0;
        for (auto &e : P->nt) if (e.sysp() && (!lo || (vb_u32)e.id < (vb_u32)lo)) lo = e.id;
        P->hostsys = lo;
        if (lo == P->me) {
            P->host = true;
            if (Dp4Ent *m = dp4_ent(P, P->me)) m->flags |= DPLAYI_NAMESRVR;
            dp4_es_open();
            dp4_send_iamhost(P);
            dp4_sys(P, dp4_m_1(DPSYS_HOST));
        }
    } else {
        P->lost = true;
        dp4_sys(P, dp4_m_1(DPSYS_SESSIONLOST));
    }
}
/* a player's message to the local players: to one, to the players of a group, to all (but the sender) */
static void dp4_deliver(Dp4 *P, vb_i32 from, vb_i32 to, const QByteArray &data)
{
    Dp4Ent *t = dp4_ent(P, to);
    if (t && !t->group) { if (t->local() && !t->sysp()) dp4_queue(P, from, to, data); return; }
    std::vector<vb_i32> v;
    if (t) { for (auto it = t->members.rbegin(); it != t->members.rend(); ++it) v.push_back(*it); }
    else if (!to) { for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it) if (!it->group && !it->sysp()) v.push_back(it->id); }
    for (vb_i32 id : v) {
        Dp4Ent *p = dp4_player(P, id);
        if (p && p->local() && id != from) dp4_queue(P, from, id, data);
    }
}
static void dp4_chat_in(Dp4 *P, vb_i32 from, vb_i32 to, const QString &s)
{
    Dp4Ent *t = dp4_ent(P, to);
    if (t && !t->group) { if (t->local()) dp4_queue(P, 0, to, dp4_m_chat(from, to, 0, s)); return; }
    std::vector<vb_i32> v;
    if (t) { for (auto it = t->members.rbegin(); it != t->members.rend(); ++it) v.push_back(*it); }
    else if (!to) { for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it) if (!it->group && !it->sysp()) v.push_back(it->id); }
    for (vb_i32 id : v) {
        Dp4Ent *p = dp4_player(P, id);
        if (p && p->local() && id != from) dp4_queue(P, 0, id, dp4_m_chat(from, id, t ? to : 0, s));
    }
}
static QByteArray dp4_superenum(Dp4 *P, const QString &forip)
{
    QByteArray ents, t;
    int pc = 0, gc = 0, sc = 0;
    for (auto &e : P->nt) if (!e.group) { ents += dp4_superpacked(P, e, forip, false); pc++; }
    for (auto &e : P->nt) if (e.group) { ents += dp4_superpacked(P, e, forip, false); gc++; }
    for (auto &e : P->nt) if (e.group && !e.shortcuts.empty()) { ents += dp4_superpacked(P, e, forip, true); sc++; }
    const int base = 8 + 28;
    int nameoff = 0, pwoff = 0;
    QByteArray d = dp4_desc_bytes(P->d);
    if (!P->d.name.isEmpty()) { nameoff = base + 80 + (int)t.size(); t += dp4_wz(P->d.name); }
    if (!P->d.pw.isEmpty()) { pwoff = base + 80 + (int)t.size(); t += dp4_wz(P->d.pw); }
    QByteArray p;
    d8_le(p, (vb_u32)pc); d8_le(p, (vb_u32)gc); d8_le(p, (vb_u32)(base + 80 + t.size())); d8_le(p, (vb_u32)sc);
    d8_le(p, base); d8_le(p, (vb_u32)nameoff); d8_le(p, (vb_u32)pwoff);
    return p + d + t + ents;
}
static void dp4_join_done(Dp4 *P, size_t i)
{
    Dp4Join j = P->joins[i];
    P->joins.erase(P->joins.begin() + (long)i);
    Dp4Ent *e = dp4_ent(P, j.sys);
    if (e) dp4_to_sys(P, j.sys, dp4_frame(P, DPSP_SUPERENUMPLAYERSREPLY, dp4_superenum(P, e->ip)));
}

/* ---------------------------------------------------------------- a message from the wire */
static void dp4_handle(Dp4 *P, const QByteArray &b, const QString &ip, Dp4Link *lk);
static int dp4_tracelevel() { static int t = -1; if (t < 0) { const char *e = getenv("LINBASIC_DP4_TRACE"); t = e ? atoi(e) ? atoi(e) : 1 : 0; } return t; }
static bool dp4_trace() { return dp4_tracelevel() > 0; }
static void dp4_dump(const QByteArray &b)
{
    if (dp4_tracelevel() < 2) return;
    for (int i = 0; i < b.size(); i += 32) fprintf(stderr, "    %04x %s\n", i, b.mid(i, 32).toHex(' ').constData());
}
static void dp4_handle_sys(Dp4 *P, const QByteArray &b, const QString &ip, Dp4Link *lk)
{
    const int S = 20;
    int cmd = dp4_rd16(b, S + 4);
    if (dp4_trace()) fprintf(stderr, "dp4 %p <- %s cmd %d (%d bytes) %d\n", (void *)P, ip.toLatin1().constData(), cmd, (int)b.size(), dx_ticks());
    dp4_dump(b);
    QString hip; int hport;
    dp4_sockaddr_get(b, 4, hip, hport);
    QString from = hip.isEmpty() ? ip : hip;
    if (lk && !lk->rport && hport) lk->rport = hport;
    auto reply = [&](int c, const QByteArray &p) { dp4_tcp(P, from, hport, dp4_frame(P, c, p)); };
    switch (cmd) {
    case DPSP_ENUMSESSIONS: dp4_enum_answer(b, ip); break;
    case DPSP_ENUMSESSIONSREPLY: {
        Dp4Found f;
        f.d = dp4_desc_from(b, S + 8);
        if (vb_u32 no = dp4_rd(b, S + 88)) f.d.name = dp4_wzat(b, S + (int)no);
        f.ip = from; f.port = hport;
        bool have = false;
        for (auto &x : P->found) if (x.d.inst == f.d.inst) { x = f; have = true; }
        if (!have) P->found.push_back(f);
        break;
    }
    case DPSP_REQUESTPLAYERID: case DPSP_REQUESTGROUPID: {
        if (!P->open || !P->host) break;
        vb_i32 fl = (vb_i32)dp4_rd(b, S + 8);
        DXHR hr = DX_OK;
        if (cmd == DPSP_REQUESTPLAYERID && (fl & DPLAYI_SYSPLAYER)) {
            if ((P->d.flags & DPSESSION_JOINDISABLED) || (P->d.max && P->d.cur >= P->d.max)) hr = DPERR_NONEWPLAYERS;
        } else if (cmd == DPSP_REQUESTPLAYERID) {
            if ((P->d.flags & DPSESSION_NEWPLAYERSDISABLED) || (P->d.max && P->d.cur >= P->d.max)) hr = DPERR_NONEWPLAYERS;
        }
        vb_i32 id = hr ? 0 : dp4_newid(P);
        if (id) P->resv.insert(id);
        QByteArray p;
        d8_le(p, (vb_u32)id); p += QByteArray(24, 0); d8_le(p, 0); d8_le(p, 0); d8_le(p, (vb_u32)hr);
        reply(DPSP_REQUESTPLAYERREPLY, p);
        break;
    }
    case DPSP_REQUESTPLAYERREPLY:
        if (P->wait == 1) { P->gotid = (vb_i32)dp4_rd(b, S + 8); P->gothr = (DXHR)dp4_rd(b, S + 44); P->got = true; }
        break;
    case DPSP_ADDFORWARDREQUEST: {
        if (!P->open || !P->host) break;
        int len;
        Dp4Ent e = dp4_unpacked(b, S + (int)dp4_rd(b, S + 20), false, from, &len);
        if (len < 0) break;
        int pwoff = (int)dp4_rd(b, S + 24);
        QString pw = pwoff ? dp4_wzat(b, S + pwoff) : QString();
        if (!P->d.pw.isEmpty() && pw != P->d.pw) { QByteArray p; d8_le(p, (vb_u32)DPERR_INVALIDPASSWORD); reply(DPSP_ADDFORWARDREPLY, p); break; }
        e.flags = DPLAYI_SYSPLAYER | DPLAYI_INGROUP; e.sys = e.id; e.ip = from;
        if (!e.tport) e.tport = hport;
        if (!e.uport) e.uport = e.tport;
        P->resv.erase(e.id);
        if (dp4_ent(P, e.id)) break;
        P->nt.push_back(e);
        Dp4Join j; j.sys = e.id; j.due = dp4_now() + 15000; j.ip = from;
        std::vector<Dp4Ent> others;
        for (auto &o : P->nt) if (o.sysp() && o.id != P->me && o.id != e.id) others.push_back(o);
        for (auto &o : others) {
            QByteArray p;
            d8_le(p, (vb_u32)o.id); d8_le(p, (vb_u32)e.id); d8_le(p, 0); d8_le(p, 28); d8_le(p, 0);
            p += dp4_packed(P, *dp4_ent(P, e.id), o.ip);
            dp4_to_sys(P, o.id, dp4_frame(P, DPSP_ADDFORWARD, p));
            j.acks.insert(o.id);
        }
        P->joins.push_back(j);
        if (j.acks.empty()) dp4_join_done(P, P->joins.size() - 1);
        break;
    }
    case DPSP_ADDFORWARD: {
        int len;
        Dp4Ent e = dp4_unpacked(b, S + (int)dp4_rd(b, S + 20), false, from, &len);
        if (len < 0 || !e.sysp()) break;
        e.flags = DPLAYI_SYSPLAYER | DPLAYI_INGROUP;
        if (!dp4_ent(P, e.id)) P->nt.push_back(e);
        QByteArray p; d8_le(p, (vb_u32)e.id);
        dp4_to_sys(P, P->hostsys, dp4_frame(P, DPSP_ADDFORWARDACK, p));
        break;
    }
    case DPSP_ADDFORWARDACK: {
        vb_i32 id = (vb_i32)dp4_rd(b, S + 8);
        Dp4Ent *who = dp4_sys_by(P, from, hport);
        for (size_t i = 0; i < P->joins.size(); i++)
            if (P->joins[i].sys == id) {
                if (who) P->joins[i].acks.erase(who->id); else if (!P->joins[i].acks.empty()) P->joins[i].acks.erase(P->joins[i].acks.begin());
                if (P->joins[i].acks.empty()) dp4_join_done(P, i);
                break;
            }
        break;
    }
    case DPSP_ADDFORWARDREPLY:
        if (P->wait == 2) { P->gothr = (DXHR)dp4_rd(b, S + 8); P->got = true; }
        break;
    case DPSP_SUPERENUMPLAYERSREPLY: case DPSP_ENUMPLAYERSREPLY: {
        if (P->wait != 2) break;
        int pc = (int)dp4_rd(b, S + 8), gc = (int)dp4_rd(b, S + 12), po = (int)dp4_rd(b, S + 16), sc = (int)dp4_rd(b, S + 20);
        int dof = (int)dp4_rd(b, S + 24), nof = (int)dp4_rd(b, S + 28), pof = (int)dp4_rd(b, S + 32);
        if (cmd == DPSP_ENUMPLAYERSREPLY) sc = 0;
        if (pc < 0 || gc < 0 || sc < 0 || pc + gc + sc > 100000) break;
        Dp4Desc d = dp4_desc_from(b, S + dof);
        if (nof) d.name = dp4_wzat(b, S + nof);
        if (pof) d.pw = dp4_wzat(b, S + pof);
        std::vector<Dp4Ent> v;
        int at = S + po;
        bool bad = false;
        for (int i = 0; i < pc + gc + sc && !bad; i++) {
            int len;
            Dp4Ent e = cmd == DPSP_SUPERENUMPLAYERSREPLY ? dp4_unsuperpacked(b, at, i >= pc, from, &len) : dp4_unpacked(b, at, i >= pc, from, &len);
            if (len <= 0) { bad = true; break; }
            at += len;
            if (i >= pc + gc) { for (auto &g : v) if (g.id == e.id) g.shortcuts = e.shortcuts; continue; }
            if (e.id == P->me) continue;
            v.push_back(e);
        }
        if (bad) break;
        Dp4Ent mine = P->nt.empty() ? Dp4Ent() : P->nt[0];
        P->nt = v;
        P->nt.push_back(mine);
        for (auto &e : P->nt) if (e.flags & DPLAYI_NAMESRVR) P->hostsys = e.id;
        d.cur = 0;
        P->d = d;
        dp4_recount(P);
        P->gothr = DX_OK; P->got = true;
        break;
    }
    case DPSP_CREATEPLAYER: case DPSP_CREATEGROUP: case DPSP_CREATEPLAYERVERIFY: {
        if (!P->open) break;
        int len;
        Dp4Ent e = dp4_unpacked(b, S + (int)dp4_rd(b, S + 20), cmd == DPSP_CREATEGROUP, from, &len);
        if (len < 0 || !e.id) break;
        P->resv.erase(e.id);
        if (dp4_ent(P, e.id)) break;
        if (e.sysp()) { e.flags = DPLAYI_SYSPLAYER | DPLAYI_INGROUP; P->nt.push_back(e); break; }
        e.born = dp4_now();
        P->nt.push_back(e);
        dp4_recount(P);
        dp4_sys(P, dp4_m_create(P, e));
        break;
    }
    case DPSP_DELETEPLAYER: {
        vb_i32 id = (vb_i32)dp4_rd(b, S + 12);
        Dp4Ent *e = dp4_ent(P, id);
        if (!e) break;
        if (e->sysp()) dp4_computer_gone(P, id); else if (!e->group) dp4_player_gone(P, id, false);
        break;
    }
    case DPSP_DELETEGROUP: dp4_group_gone(P, (vb_i32)dp4_rd(b, S + 16), false); break;
    case DPSP_ADDPLAYERTOGROUP: case DPSP_DELETEPLAYERFROMGROUP: {
        vb_i32 pl = (vb_i32)dp4_rd(b, S + 12), g = (vb_i32)dp4_rd(b, S + 16);
        Dp4Ent *ge = dp4_group(P, g), *pe = dp4_ent(P, pl);
        if (!ge || !pe) break;
        bool in = std::find(ge->members.begin(), ge->members.end(), pl) != ge->members.end();
        if (cmd == DPSP_ADDPLAYERTOGROUP && !in) { ge->members.push_back(pl); pe->flags |= DPLAYI_INGROUP; dp4_sys(P, dp4_m_3(DPSYS_ADDPLAYERTOGROUP, g, pl)); }
        if (cmd == DPSP_DELETEPLAYERFROMGROUP && in) {
            ge->members.erase(std::remove(ge->members.begin(), ge->members.end(), pl), ge->members.end());
            dp4_sys(P, dp4_m_3(DPSYS_DELETEPLAYERFROMGROUP, g, pl));
        }
        break;
    }
    case DPSP_ADDSHORTCUTTOGROUP: case DPSP_DELETEGROUPFROMGROUP: {
        vb_i32 c = (vb_i32)dp4_rd(b, S + 12), pa = (vb_i32)dp4_rd(b, S + 16);
        Dp4Ent *pe = dp4_group(P, pa);
        if (!pe || !dp4_group(P, c)) break;
        bool in = std::find(pe->shortcuts.begin(), pe->shortcuts.end(), c) != pe->shortcuts.end();
        if (cmd == DPSP_ADDSHORTCUTTOGROUP && !in) { pe->shortcuts.push_back(c); dp4_sys(P, dp4_m_3(DPSYS_ADDGROUPTOGROUP, pa, c)); }
        if (cmd == DPSP_DELETEGROUPFROMGROUP && in) {
            pe->shortcuts.erase(std::remove(pe->shortcuts.begin(), pe->shortcuts.end(), c), pe->shortcuts.end());
            dp4_sys(P, dp4_m_3(DPSYS_DELETEGROUPFROMGROUP, pa, c));
        }
        break;
    }
    case DPSP_PLAYERDATACHANGED: case DPSP_GROUPDATACHANGED: {
        Dp4Ent *e = dp4_ent(P, (vb_i32)dp4_rd(b, S + 12));
        if (!e || (cmd == DPSP_GROUPDATACHANGED) != e->group) break;
        e->rdata = b.mid(S + (int)dp4_rd(b, S + 20), (int)dp4_rd(b, S + 16));
        dp4_sys(P, dp4_m_data(*e));
        break;
    }
    case DPSP_PLAYERNAMECHANGED: case DPSP_GROUPNAMECHANGED: {
        Dp4Ent *e = dp4_ent(P, (vb_i32)dp4_rd(b, S + 12));
        if (!e || (cmd == DPSP_GROUPNAMECHANGED) != e->group) break;
        vb_u32 so = dp4_rd(b, S + 16), lo = dp4_rd(b, S + 20);
        e->sname = so ? dp4_wzat(b, S + (int)so) : QString();
        e->lname = lo ? dp4_wzat(b, S + (int)lo) : QString();
        dp4_sys(P, dp4_m_name(*e));
        break;
    }
    case DPSP_SESSIONDESCCHANGED: {
        if (!P->open) break;
        vb_u32 no = dp4_rd(b, S + 12), po = dp4_rd(b, S + 16);
        Dp4Desc d = dp4_desc_from(b, S + 20);
        d.name = no ? dp4_wzat(b, S + (int)no) : QString();
        d.pw = po ? dp4_wzat(b, S + (int)po) : QString();
        d.cur = P->d.cur;
        P->d = d;
        dp4_sys(P, dp4_m_desc(P));
        break;
    }
    case DPSP_CHAT: {
        vb_u32 mo = dp4_rd(b, S + 20);
        dp4_chat_in(P, (vb_i32)dp4_rd(b, S + 8), (vb_i32)dp4_rd(b, S + 12), mo ? dp4_wzat(b, S + (int)mo) : QString());
        break;
    }
    case DPSP_PING: {
        vb_i32 id = (vb_i32)dp4_rd(b, S + 8);
        Dp4Ent *e = dp4_ent(P, id);
        if (!e) { if (P->host) reply(DPSP_YOUAREDEAD, QByteArray()); break; }
        QByteArray p; d8_le(p, (vb_u32)id); d8_le(p, dp4_rd(b, S + 12));
        Dp4Ent *s = dp4_ent(P, e->sysp() ? e->id : e->sys);
        if (s && s->uport && !lk) dp4_udp(P, s->ip, s->uport, dp4_frame(P, DPSP_PINGREPLY, p)); else reply(DPSP_PINGREPLY, p);
        break;
    }
    case DPSP_YOUAREDEAD:
        if (P->open && !P->lost) { P->lost = true; dp4_sys(P, dp4_m_1(DPSYS_SESSIONLOST)); }
        break;
    case DPSP_IAMNAMESERVER: {
        vb_i32 h = (vb_i32)dp4_rd(b, S + 12);
        if (P->host && h != P->me) { reply(DPSP_YOUAREDEAD, QByteArray()); break; }
        for (auto &e : P->nt) e.flags &= ~DPLAYI_NAMESRVR;
        if (Dp4Ent *e = dp4_ent(P, h)) e->flags |= DPLAYI_NAMESRVR;
        P->hostsys = h;
        break;
    }
    case DPSP_PLAYERWRAPPER: {
        QByteArray in = b.mid(S + 8);
        if (P->d.flags & DPSESSION_NOMESSAGEID) dp4_deliver(P, 0, 0, in);
        else dp4_deliver(P, (vb_i32)dp4_rd(in, 0), (vb_i32)dp4_rd(in, 4), in.mid(8));
        break;
    }
    case DPSP_PACKET: case DPSP_PACKET2_DATA: {
        QByteArray g = b.mid(S + 8, 16);
        int idx = (int)dp4_rd(b, S + 24), n = (int)dp4_rd(b, S + 28), off = (int)dp4_rd(b, S + 32), total = (int)dp4_rd(b, S + 36);
        int size = (int)dp4_rd(b, S + 40), po = (int)dp4_rd(b, S + 44);
        if (cmd == DPSP_PACKET2_DATA && !P->line) { QByteArray p = b.mid(S + 8, 20); reply(DPSP_PACKET2_ACK, p); }
        if (size <= 0 || size > (1 << 22) || off < 0 || n < 0 || off + n > size || total <= 0) break;
        Dp4Frag &f = P->frags[g];
        if (f.buf.size() != size) { f.buf = QByteArray(size, 0); f.got = 0; f.total = total; f.next = 0; }
        if (idx != f.next) break;
        memcpy(f.buf.data() + off, b.constData() + S + (po ? po : 48), (size_t)std::min(n, (int)b.size() - S - (po ? po : 48)));
        f.next++; f.got++;
        if (f.got >= f.total) {
            QByteArray whole = f.buf;
            P->frags.erase(g);
            if (whole.size() >= 4 && (int)(dp4_rd(whole, 0) & 0xFFFFF) == whole.size()) dp4_handle(P, whole, ip, nullptr);
            else { QByteArray h; d8_le(h, (vb_u32)(whole.size() + 20) | DP4_TOKEN); h += dp4_sockaddr(hport, hip); dp4_handle(P, h + whole, ip, nullptr); }
        }
        break;
    }
    default: break;
    }
}
static void dp4_handle(Dp4 *P, const QByteArray &b, const QString &ip, Dp4Link *lk)
{
    if (dp4_trace() && !(b.size() >= 28 && b.mid(20, 4) == "play")) { fprintf(stderr, "dp4 %p <- %s player message (%d bytes)\n", (void *)P, ip.toLatin1().constData(), (int)b.size()); dp4_dump(b); }
    if (b.size() < 20) return;
    if (b.size() >= 28 && b.mid(20, 4) == "play") { dp4_handle_sys(P, b, ip, lk); return; }
    if (!P->open) return;
    if (P->d.flags & DPSESSION_NOMESSAGEID) dp4_deliver(P, 0, 0, b.mid(20));
    else if (b.size() >= 28) dp4_deliver(P, (vb_i32)dp4_rd(b, 20), (vb_i32)dp4_rd(b, 24), b.mid(28));
}

/* ---------------------------------------------------------------- reading the sockets */
static bool dp4_link_pump(Dp4Link *l, const std::function<void(const QByteArray &)> &on)
{
    if (l->dead) return false;
    int rd, wr, ex;
    if (lbnet_poll(l->s, &rd, &wr, &ex)) { dp4_link_close(l); return false; }
    if (!l->up) {
        if (ex || (wr && lbnet_sockerr(l->s))) { dp4_link_close(l); return false; }
        if (!wr) { if (dp4_now() - l->t0 > 8000) dp4_link_close(l); return false; }
        l->up = true;
    }
    while (!l->out.isEmpty()) {
        int n = lbnet_send(l->s, l->out.constData(), (int)std::min<qsizetype>(l->out.size(), 65536));
        if (n > 0) l->out.remove(0, n);
        else if (n == -10035 || n == 0) break;
        else { dp4_link_close(l); return false; }
    }
    if (!rd) return true;
    bool closed = false;
    static char buf[65536];
    for (;;) {
        int n = lbnet_recv(l->s, buf, (int)sizeof buf);
        if (n > 0) { l->in.append(buf, n); if (l->in.size() > (1 << 22)) { closed = true; break; } continue; }
        if (n == 0 || n != -10035) closed = true;
        break;
    }
    while (l->in.size() >= 4) {
        int sz = (int)(dp4_rd(l->in, 0) & 0xFFFFF);
        if (sz < 4) { closed = true; break; }
        if (l->in.size() < sz) break;
        QByteArray f = l->in.left(sz);
        l->in.remove(0, sz);
        on(f);
        if (l->dead) return false;
    }
    if (closed) dp4_link_close(l);
    return !closed;
}
static void dp4_enum_send(Dp4 *P);
static void dp4_line_pump(Dp4 *P);
static void dp4_pump(Dp4 *P)
{
    if (P->line) { dp4_line_pump(P); return; }
    if (P->ls == -1) return;
    for (;;) {
        long long s = lbnet_accept(P->ls);
        if (s == -1) break;
        auto l = std::make_unique<Dp4Link>();
        l->s = s; l->up = true; l->t0 = dp4_now();
        char ip[16]; int pt;
        lbnet_name(s, 1, ip, &pt);
        l->ip = QString::fromLatin1(ip);
        P->lk.push_back(std::move(l));
    }
    for (size_t i = 0; i < P->lk.size(); i++) {
        Dp4Link *l = P->lk[i].get();
        QString ip = l->ip;
        dp4_link_pump(l, [P, l, ip](const QByteArray &f) { dp4_handle(P, f, ip, l); });
    }
    P->lk.erase(std::remove_if(P->lk.begin(), P->lk.end(), [](const std::unique_ptr<Dp4Link> &l) { return l->dead; }), P->lk.end());
    for (int k = 0; k < 256 && P->us != -1; k++) {
        static char buf[65536];
        char ip[16]; int pt;
        int n = lbnet_recvfrom(P->us, buf, (int)sizeof buf, ip, &pt);
        if (n <= 0) break;
        QByteArray d(buf, n);
        bool hdr = n >= 28 && d.mid(20, 4) == "play" && (int)(dp4_rd(d, 0) & 0xFFFFF) == n;
        if (!hdr) {                              /* (a datagram without the 20 bytes: as if it had them) */
            QByteArray h; d8_le(h, (vb_u32)(n + 20) | DP4_TOKEN); h += dp4_sockaddr(0);
            d = h + d;
        }
        dp4_handle(P, d, QString::fromLatin1(ip), nullptr);
    }
    qint64 now = dp4_now();
    for (size_t i = 0; i < P->joins.size(); i++) if (now >= P->joins[i].due) { dp4_join_done(P, i); break; }
    if (P->enumasync && now >= P->enumnext) {
        P->enumnext = now + (P->enumms > 0 ? P->enumms : 5000);
        dp4_enum_send(P);
    }
    if (P->open && !P->host && !P->lost && (P->d.flags & DPSESSION_KEEPALIVE) && now >= P->pingnext) {
        P->pingnext = now + 35000;
        QByteArray p; d8_le(p, (vb_u32)P->me); d8_le(p, (vb_u32)now);
        if (Dp4Ent *h = dp4_ent(P, P->hostsys)) dp4_udp(P, h->ip, h->uport ? h->uport : h->tport, dp4_frame(P, DPSP_PING, p));
    }
}
static void dp4_pump_es()
{
    if (dp4_es != -1)
        for (int k = 0; k < 64; k++) {
            static char buf[65536];
            char ip[16]; int pt;
            int n = lbnet_recvfrom(dp4_es, buf, (int)sizeof buf, ip, &pt);
            if (n <= 0) break;
            QByteArray b(buf, n);
            if (dp4_trace()) { fprintf(stderr, "dp4 47624/udp <- %s:%d (%d bytes)\n", ip, pt, n); dp4_dump(b); }
            if (b.size() >= 28 && b.mid(20, 4) == "play" && dp4_rd16(b, 24) == DPSP_ENUMSESSIONS) dp4_enum_answer(b, QString::fromLatin1(ip));
        }
    if (dp4_et != -1) {
        for (;;) {
            long long s = lbnet_accept(dp4_et);
            if (s == -1) break;
            auto l = std::make_unique<Dp4Link>();
            l->s = s; l->up = true; l->t0 = dp4_now();
            char ip[16]; int pt;
            lbnet_name(s, 1, ip, &pt);
            l->ip = QString::fromLatin1(ip);
            dp4_elinks().push_back(std::move(l));
        }
        auto &v = dp4_elinks();
        for (size_t i = 0; i < v.size(); i++) {
            QString ip = v[i]->ip;
            dp4_link_pump(v[i].get(), [ip](const QByteArray &b) {
                if (b.size() >= 28 && b.mid(20, 4) == "play" && dp4_rd16(b, 24) == DPSP_ENUMSESSIONS) dp4_enum_answer(b, ip);
            });
            if (dp4_now() - v[i]->t0 > 30000) dp4_link_close(v[i].get());
        }
        v.erase(std::remove_if(v.begin(), v.end(), [](const std::unique_ptr<Dp4Link> &l) { return l->dead; }), v.end());
    }
}
static void dp4_lobby_pump();
static void dp4_pump_all()
{
    static int busy = 0;
    if (busy) return;
    busy++;
    std::vector<Dp4 *> v(dp4_all().begin(), dp4_all().end());
    for (Dp4 *P : v) if (dp4_all().count(P)) dp4_pump(P);
    dp4_pump_es();
    dp4_lobby_pump();
    busy--;
}
static QTimer *dp4_tm = nullptr;
static void dp4_timer()
{
    if (dp4_tm) return;
    dp4_tm = new QTimer;
    dp4_tm->setInterval(10);
    QObject::connect(dp4_tm, &QTimer::timeout, []() { dp4_pump_all(); });
    dp4_tm->start();
}
/* waits (reading the sockets of all the objects) until done() or ms */
static bool dp4_wait(int ms, const std::function<bool()> &done)
{
    qint64 t0 = dp4_now();
    for (;;) {
        dp4_pump_all();
        if (done()) return true;
        if (dp4_now() - t0 >= ms) return false;
        QThread::msleep(1);
    }
}
static bool dp4_flush(Dp4 *P, int ms)            /* (the links' messages gone; the line's acknowledged) */
{
    return dp4_wait(ms, [P]() { for (auto &l : P->lk) if (!l->dead && !l->out.isEmpty()) return false; return P->p2out.empty(); });
}

/* ---------------------------------------------------------------- the serial and modem service providers (Phase 55)
 * One line (a serial port, or a modem on one) joins this computer to the one other computer of the session; the
 * frames of dpmodemx.dll carry the messages without the 20 bytes of Winsock's provider. dplayx sends its guaranteed
 * messages of the session in DPSP_MSG_PACKET2_DATA, each acknowledged by a DPSP_MSG_PACKET2_ACK and sent again until
 * it is (the provider is not reliable); the enumerations, chat, the data and the names of the players and the messages
 * of the players go as they are (VB6 oracle DEV-55 s7a: what dplayx of Windows 7 sent over the null modem). */
static bool dp4_line_direct(int cmd)
{
    switch (cmd) {
    case DPSP_ENUMSESSIONSREPLY: case DPSP_ENUMSESSIONS: case DPSP_PLAYERDATACHANGED: case DPSP_PLAYERNAMECHANGED:
    case DPSP_GROUPDATACHANGED: case DPSP_GROUPNAMECHANGED: case DPSP_PING: case DPSP_PINGREPLY: case DPSP_CHAT:
    case DPSP_PACKET2_DATA: case DPSP_PACKET2_ACK:
        return true;
    }
    return false;
}
static void dp4_p2_send(Dp4 *P, Dp4::P2Out &o)
{
    int n = (int)std::min<qsizetype>(o.msg.size() - (qsizetype)o.idx * Dp4::P2CHUNK, Dp4::P2CHUNK);
    QByteArray f = "play";
    dp4_le16(f, DPSP_PACKET2_DATA); dp4_le16(f, DP4_VERSION);
    f += o.guid;
    d8_le(f, (vb_u32)o.idx); d8_le(f, (vb_u32)n); d8_le(f, (vb_u32)(o.idx * Dp4::P2CHUNK)); d8_le(f, (vb_u32)o.total);
    d8_le(f, (vb_u32)o.msg.size()); d8_le(f, 0);
    f += o.msg.mid((qsizetype)o.idx * Dp4::P2CHUNK, n);
    o.tries++;
    o.sent = dp4_now();
    o.next = o.sent + (P->p2rtt ? std::max<qint64>(38, P->p2rtt * 3 / 2) : 900);
    dpl_write(P->line, dpl_frame(false, 0, f));
}
/* b: a message with the 20 bytes of Winsock's provider (dp4_frame, dp4_pframe) */
static void dp4_line_send(Dp4 *P, const QByteArray &b, bool reliable)
{
    if (!P->line || P->line->h == -1 || b.size() < 20) return;
    QByteArray m = b.mid(20);
    bool sys = m.size() >= 8 && m.left(4) == "play";
    if (dp4_trace()) fprintf(stderr, "dp4 %p -> line cmd %d (%d bytes)%s\n", (void *)P, sys ? dp4_rd16(m, 4) : -1, (int)m.size(), reliable && sys && !dp4_line_direct(dp4_rd16(m, 4)) ? " in PACKET2" : "");
    dp4_dump(m);
    if (!reliable || !sys || dp4_line_direct(dp4_rd16(m, 4))) { dpl_write(P->line, dpl_frame(false, 0, m)); return; }
    Dp4::P2Out o;
    o.guid = d8_guidbin(QUuid::createUuid().toString(QUuid::WithBraces));
    o.msg = m;
    o.total = (int)((m.size() + Dp4::P2CHUNK - 1) / Dp4::P2CHUNK);
    o.first = dp4_now();
    P->p2out.push_back(o);
    dp4_p2_send(P, P->p2out.back());
}
static void dp4_enum_reply(Dp4 *H, const QByteArray &b, const std::function<void(const QByteArray &)> &send);
/* a frame of the line (the message without the 20 bytes) */
static void dp4_line_in(Dp4 *P, const QByteArray &m)
{
    QByteArray b;
    d8_le(b, (vb_u32)(m.size() + 20) | DP4_TOKEN);
    b += dp4_sockaddr(0);
    b += m;
    bool sys = m.size() >= 8 && m.left(4) == "play";
    int cmd = sys ? dp4_rd16(m, 4) : -1;
    if (cmd == DPSP_PACKET2_DATA && m.size() >= 48) {
        QByteArray g = m.mid(8, 16);
        QByteArray a = "play";                   /* (each packet acknowledged, a packet sent again too) */
        dp4_le16(a, DPSP_PACKET2_ACK); dp4_le16(a, DP4_VERSION);
        a += g; a += m.mid(24, 4);
        dpl_write(P->line, dpl_frame(false, 0, a));
        if (std::find(P->p2done.begin(), P->p2done.end(), g) != P->p2done.end()) return;
        auto fr = P->frags.find(g);
        int idx = (int)dp4_rd(m, 24), total = (int)dp4_rd(m, 36);
        if (fr != P->frags.end() && idx < fr->second.next) return;
        if (idx + 1 >= total) { P->p2done.push_back(g); if (P->p2done.size() > 256) P->p2done.pop_front(); }
    } else if (cmd == DPSP_PACKET2_ACK && m.size() >= 28) {
        QByteArray g = m.mid(8, 16);
        int idx = (int)dp4_rd(m, 24);
        for (size_t i = 0; i < P->p2out.size(); i++) {
            Dp4::P2Out &o = P->p2out[i];
            if (o.guid != g || o.idx != idx) continue;
            qint64 rtt = dp4_now() - o.sent;
            if (o.tries == 1) P->p2rtt = rtt;
            if (++o.idx >= o.total) P->p2out.erase(P->p2out.begin() + (long)i);
            else { o.tries = 0; dp4_p2_send(P, o); }
            break;
        }
        return;
    } else if (cmd == DPSP_ENUMSESSIONS) {
        if (P->open && P->host && !P->lost)
            dp4_enum_reply(P, b, [P](const QByteArray &r) { dp4_line_send(P, r, false); });
        return;
    }
    if (dp4_trace() && sys) fprintf(stderr, "dp4 %p <- line cmd %d (%d bytes)\n", (void *)P, cmd, (int)m.size());
    dp4_handle(P, b, QStringLiteral("serial"), nullptr);
}
static void dp4_line_lost(Dp4 *P)                /* (the modem hung up: the other computer is gone) */
{
    if (!P->open || P->lost) return;
    std::vector<vb_i32> s;
    for (auto &e : P->nt) if (e.sysp() && e.id != P->me) s.push_back(e.id);
    if (!P->host) { P->lost = true; dp4_sys(P, dp4_m_1(DPSYS_SESSIONLOST)); return; }
    for (vb_i32 id : s) dp4_computer_gone(P, id);
}
static void dp4_line_pump(Dp4 *P)
{
    DpLine *L = P->line;
    if (!L || L->h == -1) return;
    dpl_pump(L);
    if (L->modem && L->st == DPL_HANGUP) { L->st = DPL_FAILED; dp4_line_lost(P); return; }
    int kind;
    QByteArray body;
    while (P->line && P->line->h != -1 && dpl_take(P->line->in, false, &kind, &body)) dp4_line_in(P, body);
    qint64 now = dp4_now();
    for (size_t i = 0; i < P->p2out.size(); ) {
        Dp4::P2Out &o = P->p2out[i];
        if (now < o.next) { i++; continue; }
        if (o.tries >= 16 && now - o.first > 60000) { P->p2out.erase(P->p2out.begin() + (long)i); continue; }
        dp4_p2_send(P, o);
        i++;
    }
}
/* the settings of the address of InitializeConnection: DPAID_ComPort; DPAID_Phone(W), DPAID_Modem(W) */
static void dp4_line_cfg(Dp4 *P, const QByteArray &addr)
{
    bool have = false;
    QByteArray c = dp4_chunk_find(addr, DPAID_COMPORT, &have);
    P->lcfgset = have && c.size() >= 20;
    if (P->lcfgset) {
        P->lcfg.port = (int)dp4_rd(c, 0); P->lcfg.baud = (int)dp4_rd(c, 4); P->lcfg.stop = (int)dp4_rd(c, 8);
        P->lcfg.parity = (int)dp4_rd(c, 12); P->lcfg.flow = (int)dp4_rd(c, 16);
    }
    QByteArray ph = dp4_chunk_find(addr, DPAID_PHONEW, &have);
    if (have) P->lphone = dp4_wzat(ph, 0);
    else { ph = dp4_chunk_find(addr, DPAID_PHONE, &have); if (have) P->lphone = QString::fromLocal8Bit(ph.constData()); }
    QByteArray mo = dp4_chunk_find(addr, DPAID_MODEMW, &have);
    if (have) P->lmodem = dp4_wzat(mo, 0);
    else { mo = dp4_chunk_find(addr, DPAID_MODEM, &have); if (have) P->lmodem = QString::fromLocal8Bit(mo.constData()); }
}
static bool dp4_dialog_modem7(Dp4 *P, bool answer);
/* the line opened (the dialog of the provider when the address is not complete or its port cannot be opened); the
   modem: told to dial (a client) or to wait for a call (the host) */
static DXHR dp4_line(Dp4 *P, bool host)
{
    if (P->line && P->line->h != -1) return DX_OK;
    if (!P->line) { P->line = new DpLine; P->line->modem = P->sp == 4; }
    if (P->sp == 3) {
        DpLineCfg c = P->lcfg;
        if (P->lcfgset && dpl_open(P->line, c)) return DX_OK;
        if (!dpl_dialog_serial7(&c)) return DPERR_USERCANCEL;
        if (!dpl_open(P->line, c)) return DPERR_UNAVAILABLE;
        P->lcfg = c; P->lcfgset = true;
        return DX_OK;
    }
    if ((!host && P->lphone.isEmpty()) || (!P->lmodem.isEmpty() && !dpl_modem_port(P->lmodem)) || dpl_modems().empty())
        if (!dp4_dialog_modem7(P, host)) return DPERR_USERCANCEL;
    DpLineCfg c;
    c.port = dpl_modem_port(P->lmodem);
    c.flow = DPL_RTSDTR;
    if (!c.port || !dpl_open(P->line, c)) return DPERR_UNAVAILABLE;
    dpl_modem_start(P->line, host, P->lphone);
    return DX_OK;
}
/* a client of a modem: waits until the call is made (CONNECT) */
static DXHR dp4_line_ready(Dp4 *P)
{
    if (!P->line || !P->line->modem) return DX_OK;
    DpLine *L = P->line;
    dp4_wait(90000, [L]() { return L->st == DPL_CONNECTED || L->st == DPL_FAILED || L->h == -1; });
    if (L->st == DPL_CONNECTED) return DX_OK;
    dpl_close(L);
    return DPERR_NOCONNECTION;
}
static void dp4_line_close(Dp4 *P)
{
    if (!P->line) return;
    dpl_close(P->line);
    delete P->line;
    P->line = nullptr;
    P->p2out.clear(); P->p2done.clear(); P->p2rtt = 0;
}


/* ---------------------------------------------------------------- DirectPlay4: the members */
Dp4::~Dp4()
{
    dp4_all().erase(this);
    dp4_line_close(this);
    dp4_sockets_close(this);
    open = false;
    dp4_es_check();
}
static DXHR dp4_need(Dp4 *P) { return !P ? DXE_INVALIDARG : !P->sp ? DPERR_UNINITIALIZED : DX_OK; }
static DXHR dp4_needopen(Dp4 *P)
{
    DXHR h = dp4_need(P);
    if (h) return h;
    if (!P->open) return DXE_INVALIDARG;            /* (VB6 oracle d1: CreatePlayer after Close, error 5) */
    return P->lost ? DPERR_SESSIONLOST : DX_OK;
}
static dxif *dp4_create(Dp4 *P)
{
    dp4_all().insert(P);
    dp4_timer();
    return dx_new("DirectPlay4", P);
}
static bool dp4_init_sp(Dp4 *P, const QString &sp, DXHR *hr)
{
    if (!sp.compare(DP4_SP_TCPIP, Qt::CaseInsensitive)) { P->sp = 1; return true; }
    if (!sp.compare(DP4_SP_SERIAL, Qt::CaseInsensitive)) { P->sp = 3; return true; }
    if (!sp.compare(DP4_SP_MODEM, Qt::CaseInsensitive)) { P->sp = 4; return true; }
    *hr = DPERR_UNAVAILABLE;                     /* (IPX: not here) */
    return false;
}
DXM(IDirectX7, DirectPlayCreate)(dxif *self, vb_wchar *guid, dxif **ret)
{
    (void)self;
    QString g = dx_str(guid).trimmed();
    Dp4 *P = new Dp4;
    if (!g.isEmpty()) {
        QByteArray b;
        if (!dp4_guidin(g, b)) { delete P; return DXE_INVALIDARG; }
        DXHR hr = DX_OK;
        if (!d8_guidnull(b) && !dp4_init_sp(P, dp4_guid(b), &hr)) { delete P; return hr; }
        if (P->sp) P->initaddr = dp4_address(dp4_guid(b).toLatin1().constData(), QByteArray());
    }
    *ret = dp4_create(P);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectPlay4, InitializeConnection)(dxif *self, dxif *address)
{
    Dp4 *P = dp4_of(self);
    if (!P) return DXE_INVALIDARG;
    if (P->sp) return DPERR_ALREADYINITIALIZED;
    Dp4Addr *a = dx_impl<Dp4Addr>(address);
    if (!a) return DXE_INVALIDARG;
    DXHR hr = DX_OK;
    if (!dp4_init_sp(P, dp4_addr_sp(a->b), &hr)) return hr;
    P->initaddr = a->b;
    P->addrhost = dp4_addr_host(a->b, &P->addrport);
    if (P->sp >= 3) dp4_line_cfg(P, a->b);
    return DX_OK;
}
/* ---------------------------------------------------------------- the connections, the enumeration of sessions */
DXM(DirectPlay4, GetDPEnumConnections)(dxif *self, vb_wchar *guid, vb_i32 flags, dxif **retval)
{
    (void)guid;
    Dp4 *P = dp4_of(self);
    if (!P || (flags & ~1)) return DXE_INVALIDARG;   /* (DPCONNECTION_DIRECTPLAYLOBBY: error 5, VB6 oracle d1) */
    Dp4EnumConn *e = new Dp4EnumConn;
    static const char *const sp[4][3] = {
        { DP4_SP_SERIAL, "Serial Connection For DirectPlay", "DPSPGUID_SERIAL" },
        { DP4_SP_MODEM, "Modem Connection For DirectPlay", "DPSPGUID_MODEM" },
        { DP4_SP_IPX, "IPX Connection For DirectPlay", "DPSPGUID_IPX" },
        { DP4_SP_TCPIP, "Internet TCP/IP Connection For DirectPlay", "DPSPGUID_TCPIP" } };
    for (auto &s : sp) e->v.push_back(Dp4EnumConn::E{ QString::fromLatin1(s[1]), QString::fromLatin1(s[2]), 1, dp4_address(s[0], QByteArray(), true) });
    *retval = dx_new("DirectPlayEnumConnections", e);
    return DX_OK;
}
static Dp4EnumConn::E *dp4_conn_at(dxif *self, vb_i32 i)
{
    Dp4EnumConn *e = dx_impl<Dp4EnumConn>(self);
    return e && i >= 1 && i <= (vb_i32)e->v.size() ? &e->v[(size_t)i - 1] : nullptr;
}
DXM(DirectPlayEnumConnections, GetCount)(dxif *self, vb_i32 *count) { Dp4EnumConn *e = dx_impl<Dp4EnumConn>(self); *count = e ? (vb_i32)e->v.size() : 0; return DX_OK; }
DXM(DirectPlayEnumConnections, GetName)(dxif *self, vb_i32 index, vb_wchar **retV)
{ auto *c = dp4_conn_at(self, index); if (!c) return DXE_INVALIDARG; *retV = dx_bstr(c->name); return DX_OK; }
DXM(DirectPlayEnumConnections, GetGuid)(dxif *self, vb_i32 index, vb_wchar **retV)
{ auto *c = dp4_conn_at(self, index); if (!c) return DXE_INVALIDARG; *retV = dx_bstr(c->guid); return DX_OK; }
DXM(DirectPlayEnumConnections, GetFlags)(dxif *self, vb_i32 index, vb_i32 *retV)
{ auto *c = dp4_conn_at(self, index); if (!c) return DXE_INVALIDARG; *retV = c->flags; return DX_OK; }
DXM(DirectPlayEnumConnections, GetAddress)(dxif *self, vb_i32 index, dxif **retV)
{ auto *c = dp4_conn_at(self, index); if (!c) return DXE_INVALIDARG; *retV = dp4_newaddr(c->addr); return DX_OK; }

/* where the host of a session listens (from the enumerations of the program's objects) */
static bool dp4_found(const QByteArray &inst, Dp4Found *out)
{
    for (Dp4 *P : dp4_all()) for (auto &f : P->found) if (f.d.inst == inst) { *out = f; return true; }
    return false;
}
static void dp4_enum_send(Dp4 *P)
{
    QByteArray p = P->enumapp.left(16);
    if (p.size() < 16) p = QByteArray(16, 0);
    d8_le(p, P->enumpw.isEmpty() ? 0 : 32); d8_le(p, (vb_u32)(P->enumflags & (DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_ALL | DPENUMSESSIONS_PASSWORDREQUIRED)));
    if (!P->enumpw.isEmpty()) p += dp4_wz(P->enumpw);
    QByteArray f = dp4_frame(P, DPSP_ENUMSESSIONS, p);
    if (P->line) { dp4_line_send(P, f, false); return; }
    int port = P->addrport ? P->addrport : DP4_ENUMPORT;
    if (!P->addrhost.isEmpty()) {
        char ip[16];
        if (!lbnet_resolve(P->addrhost.toLatin1().constData(), ip)) {
            long long s = lbnet_open(1);         /* (from a port of its own, as dplayx sends it) */
            if (dp4_trace()) { fprintf(stderr, "dp4 %p -> %s:%d/udp enum (%d bytes)\n", (void *)P, ip, port, (int)f.size()); dp4_dump(f); }
            if (s != -1) { lbnet_sendto(s, ip, port, f.constData(), (int)f.size()); lbnet_close(s); }
        }
        return;
    }
    long long s = lbnet_open(1);                 /* broadcast (and this computer) */
    if (s == -1) return;
    lbnet_udp_share(s);
    lbnet_sendto(s, "255.255.255.255", port, f.constData(), (int)f.size());
    lbnet_close(s);
    dp4_udp(P, "127.0.0.1", port, f, true);
}
DXM(DirectPlay4, GetDPEnumSessions)(dxif *self, dxif *sessionDesc, vb_i32 timeOut, vb_i32 flags, dxif **retval)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    Dp4Sd *s = dp4_sd(sessionDesc);
    if (!s || timeOut < 0) return DXE_INVALIDARG;
    if (P->sp == 2) return DPERR_UNAVAILABLE;
    if (flags & DPENUMSESSIONS_STOPASYNC) { P->enumasync = false; *retval = dx_new("DirectPlayEnumSessions", new Dp4EnumSess); return DX_OK; }
    if (P->sp >= 3) {                            /* (the serial / modem provider: the line, the call made) */
        if (P->open && P->host) return DPERR_UNAVAILABLE;
        DXHR hr = dp4_line(P, false);
        if (!hr) hr = dp4_line_ready(P);
        if (hr) return hr;
    } else if (!dp4_sockets(P)) return DPERR_UNAVAILABLE;
    bool again = !(flags & DPENUMSESSIONS_ASYNC) || !P->enumasync || P->enumapp != s->d.app;
    P->enumapp = s->d.app; P->enumpw = s->d.pw; P->enumflags = flags;
    vb_i32 ms = timeOut ? timeOut : 5000;
    if (again) {
        if (!(flags & DPENUMSESSIONS_ASYNC) || !P->enumasync) P->found.clear();
        dp4_enum_send(P);
    }
    if (flags & DPENUMSESSIONS_ASYNC) { P->enumasync = true; P->enumms = ms; P->enumnext = dp4_now() + ms; dp4_wait(50, []() { return false; }); }
    else dp4_wait(ms, []() { return false; });
    Dp4EnumSess *e = new Dp4EnumSess;
    for (auto &f : P->found) if (d8_guidnull(P->enumapp) || f.d.app == P->enumapp) e->v.push_back(f.d);
    *retval = dx_new("DirectPlayEnumSessions", e);
    return DX_OK;
}
DXM(DirectPlayEnumSessions, GetCount)(dxif *self, vb_i32 *count) { Dp4EnumSess *e = dx_impl<Dp4EnumSess>(self); *count = e ? (vb_i32)e->v.size() : 0; return DX_OK; }
DXM(DirectPlayEnumSessions, GetItem)(dxif *self, vb_i32 index, dxif **retval)
{
    Dp4EnumSess *e = dx_impl<Dp4EnumSess>(self);
    if (!e || index < 1 || index > (vb_i32)e->v.size()) return DXE_INVALIDARG;
    *retval = dp4_newsd(e->v[(size_t)index - 1]);
    return DX_OK;
}

/* ---------------------------------------------------------------- Open, Close */
static void dp4_reset(Dp4 *P)
{
    P->open = P->host = P->lost = false;
    P->nt.clear(); P->q.clear(); P->resv.clear(); P->joins.clear(); P->frags.clear();
    P->me = P->hostsys = 0; P->wait = 0;
    P->d = Dp4Desc();
}
static DXHR dp4_request_id(Dp4 *P, int cmd, vb_i32 fl, vb_i32 *id)   /* REQUESTPLAYERID / REQUESTGROUPID to the host */
{
    if (P->host) { *id = dp4_newid(P); return *id ? DX_OK : DPERR_CANTCREATEPLAYER; }
    Dp4Ent *h = dp4_ent(P, P->hostsys);
    if (!h) return DPERR_NONAMESERVERFOUND;
    QByteArray p; d8_le(p, (vb_u32)fl);
    P->wait = 1; P->got = false;
    dp4_to_sys(P, P->hostsys, dp4_frame(P, cmd, p));
    bool ok = dp4_wait(5000, [P]() { return P->got; });
    P->wait = 0;
    if (!ok) return DPERR_TIMEOUT;
    if (P->gothr) return P->gothr;
    *id = P->gotid;
    return DX_OK;
}
static DXHR dp4_open(Dp4 *P, Dp4Sd *s, vb_i32 flags)
{
    if (P->open) return DPERR_ALREADYINITIALIZED;
    if (P->sp == 2) return DPERR_UNAVAILABLE;
    if (flags & DPOPEN_CREATE) {
        if (P->sp >= 3) {                        /* (the serial / modem provider: the line; the modem waits for a call) */
            DXHR hr = dp4_line(P, true);
            if (hr) return hr;
        } else if (!dp4_sockets(P)) return DPHR(70);    /* DPERR_CANTCREATESESSION */
        dp4_reset(P);
        P->d = s->d;
        P->d.inst = d8_guidbin(QUuid::createUuid().toString(QUuid::WithBraces));
        P->d.cur = 0; P->d.r1 = (vb_i32)(dp4_rand32() | 0x01000000u); P->d.r2 = 0;
        P->idcount = dp4_rand32() & 0xFFFF;
        P->host = true; P->open = true;
        P->me = dp4_newid(P);
        Dp4Ent e; e.id = P->me; e.sys = P->me; e.flags = DPLAYI_SYSPLAYER | DPLAYI_NAMESRVR | DPLAYI_INGROUP | DPLAYI_LOCAL;
        e.born = dp4_now();
        P->nt.push_back(e);
        P->hostsys = P->me;
        if (!P->line) dp4_es_open();
        return DX_OK;
    }
    if (!(flags & DPOPEN_JOIN)) return DPERR_INVALIDFLAGS;
    Dp4Found f;
    if (!dp4_found(s->d.inst, &f)) return DPERR_NOSESSIONS;
    if (P->sp >= 3) {
        DXHR hr = dp4_line(P, false);
        if (!hr) hr = dp4_line_ready(P);
        if (hr) return hr;
    } else if (!dp4_sockets(P)) return DPERR_UNAVAILABLE;
    dp4_reset(P);
    P->hostip = f.ip; P->hostport = f.port;
    /* the system player of this computer: an id from the host */
    Dp4Ent hs; hs.id = -1; hs.sys = -1; hs.flags = DPLAYI_SYSPLAYER | DPLAYI_NAMESRVR | DPLAYI_INGROUP; hs.ip = f.ip; hs.tport = f.port;
    P->nt.push_back(hs);
    P->hostsys = -1;
    QByteArray p; d8_le(p, DPLAYI_SYSPLAYER | DPLAYI_LOCAL);
    P->wait = 1; P->got = false;
    dp4_tcp(P, f.ip, f.port, dp4_frame(P, DPSP_REQUESTPLAYERID, p));
    bool ok = dp4_wait(5000, [P]() { return P->got; });
    P->wait = 0;
    if (!ok || P->gothr) { DXHR hr = ok ? P->gothr : DPERR_TIMEOUT; dp4_reset(P); return hr; }
    P->me = P->gotid;
    P->nt.clear();
    Dp4Ent me; me.id = P->me; me.sys = P->me; me.flags = DPLAYI_SYSPLAYER | DPLAYI_INGROUP | DPLAYI_LOCAL; me.born = dp4_now();
    P->nt.push_back(me);
    QByteArray pk = dp4_packed(P, me, f.ip);
    { QByteArray fl; d8_le(fl, DPLAYI_SYSPLAYER | DPLAYI_LOCAL); pk.replace(4, 4, fl); }   /* (Microsoft's: 9) */
    QByteArray a;
    d8_le(a, 0); d8_le(a, (vb_u32)P->me); d8_le(a, 0); d8_le(a, 28); d8_le(a, s->d.pw.isEmpty() ? 0 : (vb_u32)(28 + pk.size()));
    a += pk;
    if (!s->d.pw.isEmpty()) a += dp4_wz(s->d.pw);
    d8_le(a, (vb_u32)dx_ticks());
    P->wait = 2; P->got = false;
    dp4_tcp(P, f.ip, f.port, dp4_frame(P, DPSP_ADDFORWARDREQUEST, a));
    ok = dp4_wait(20000, [P]() { return P->got; });
    P->wait = 0;
    if (!ok || P->gothr) { DXHR hr = ok ? P->gothr : DPERR_TIMEOUT; dp4_reset(P); return hr; }
    if (Dp4Ent *h = dp4_ent(P, P->hostsys)) { if (h->ip.isEmpty()) h->ip = f.ip; if (!h->tport) h->tport = f.port; }
    P->open = true;
    return DX_OK;
}
DXM(DirectPlay4, Open)(dxif *self, dxif *sessionDesc, vb_i32 flags)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    Dp4Sd *s = dp4_sd(sessionDesc);
    if (!s) return DXE_INVALIDARG;
    return dp4_open(P, s, flags);
}
DXM(DirectPlay4, SecureOpen)(dxif *self, dxif *sessionDesc, vb_i32 flags, DX_DPSECURITYDESC *security, DX_DPCREDENTIALS *credentials)
{
    (void)security; (void)credentials;           /* (no secure sessions: an open one) */
    return dxm_DirectPlay4_Open(self, sessionDesc, flags);
}
static void dp4_close(Dp4 *P)
{
    if (!P->open) return;
    if (!P->lost) {
        std::vector<vb_i32> mine;
        for (auto &e : P->nt) if (e.local() && !e.group && !e.sysp()) mine.push_back(e.id);
        for (vb_i32 id : mine) { QByteArray p; d8_le(p, 0); d8_le(p, (vb_u32)id); d8_le(p, 0); d8_le(p, 0); d8_le(p, 0); dp4_to_all(P, dp4_frame(P, DPSP_DELETEPLAYER, p)); }
        QByteArray p; d8_le(p, 0); d8_le(p, (vb_u32)P->me); d8_le(p, 0); d8_le(p, 0); d8_le(p, 0);
        dp4_to_all(P, dp4_frame(P, DPSP_DELETEPLAYER, p));
        dp4_flush(P, P->line ? 2000 : 1000);
    }
    dp4_reset(P);
    dp4_line_close(P);
    dp4_sockets_close(P);
    dp4_es_check();
}
DXM(DirectPlay4, Close)(dxif *self)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    if (!P->open) return DPERR_NOSESSIONS;
    dp4_close(P);
    return DX_OK;
}

/* ---------------------------------------------------------------- the description of the session, the caps */
DXM(DirectPlay4, CreateSessionData)(dxif *self, dxif **sessionDesc) { (void)self; *sessionDesc = dp4_newsd(Dp4Desc()); return DX_OK; }
DXM(DirectPlay4, CreateMessage)(dxif *self, dxif **msg) { (void)self; *msg = dp4_newmsg(QByteArray()); return DX_OK; }
DXM(DirectPlay4, GetSessionDesc)(dxif *self, dxif **sessionDesc)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    if (!P->open) return DPERR_NOSESSIONS;
    dp4_pump_all();
    dp4_recount(P);
    if (Dp4Sd *s = *sessionDesc ? dp4_sd(*sessionDesc) : nullptr) s->d = P->d;   /* (the object given, filled) */
    else *sessionDesc = dp4_newsd(P->d);
    return DX_OK;
}
DXM(DirectPlay4, SetSessionDesc)(dxif *self, dxif *sessionDesc)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Sd *s = dp4_sd(sessionDesc);
    if (!s) return DXE_INVALIDARG;
    if (!P->host) return DPERR_ACCESSDENIED;
    Dp4Desc d = s->d;
    d.inst = P->d.inst; d.app = P->d.app; d.r1 = P->d.r1; d.r2 = P->d.r2; d.cur = P->d.cur;
    P->d = d;
    if (!(P->d.flags & DPSESSION_NOSESSIONDESCMESSAGES)) {
        QByteArray p, t;
        const int base = 8 + 12 + 80;
        vb_u32 no = 0, po = 0;
        if (!d.name.isEmpty()) { no = base + (vb_u32)t.size(); t += dp4_wz(d.name); }
        if (!d.pw.isEmpty()) { po = base + (vb_u32)t.size(); t += dp4_wz(d.pw); }
        d8_le(p, 0); d8_le(p, no); d8_le(p, po);
        dp4_to_all(P, dp4_frame(P, DPSP_SESSIONDESCCHANGED, p + dp4_desc_bytes(d) + t));
    }
    dp4_sys(P, dp4_m_desc(P));
    return DX_OK;
}
#define DPGETCAPS_GUARANTEED 1
static void dp4_caps(Dp4 *P, DX_DPCAPS *c, vb_i32 flags, bool player)
{
    c->lSize = 40;
    if (P->sp >= 3) {                            /* (dpmodemx: VB6 oracle DEV-55 s7a, the same with DPGETCAPS_GUARANTEED) */
        c->lFlags = P->host ? 2 : 0;             /* DPCAPS_ISHOST */
        c->lMaxBufferSize = 65519; c->lMaxQueueSize = 0; c->lMaxPlayers = 65536;
        c->lHundredBaud = !P->line || P->line->h == -1 ? 0 : !P->line->modem ? P->line->cfg.baud / 100
                          : P->line->st == DPL_CONNECTED ? P->line->speed / 100 : 0;   /* (a modem: CONNECT's, r_dpmdm) */
        c->lLatency = 250; c->lMaxLocalPlayers = 65536; c->lHeaderLength = 8; c->lTimeout = 2500;
        return;
    }
    c->lFlags = P->host ? 0x10062 : 0x10060;
    bool g = (flags & DPGETCAPS_GUARANTEED) != 0;
    c->lMaxBufferSize = g ? 1048547 : 65479;
    c->lMaxQueueSize = 0;
    c->lMaxPlayers = g ? 64 : 65536;
    c->lHundredBaud = 0;
    c->lLatency = player ? 0 : 500;
    c->lMaxLocalPlayers = 65536;
    c->lHeaderLength = 20;
    c->lTimeout = player ? 0 : 5000;
}
DXM(DirectPlay4, GetCaps)(dxif *self, DX_DPCAPS *caps, vb_i32 flags)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    if (!caps) return DXE_INVALIDARG;
    dp4_caps(P, caps, flags, false);
    return DX_OK;
}
DXM(DirectPlay4, GetPlayerCaps)(dxif *self, vb_i32 playerId, DX_DPCAPS *caps, vb_i32 flags)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_ent(P, playerId);
    if (!e || e->group || !caps) return DPERR_INVALIDPLAYER;
    dp4_caps(P, caps, flags, true);
    if (P->sp >= 3) { caps->lFlags |= e->local() ? 0x800 : 0; return DX_OK; }   /* (the caps of this computer: DEV-55 s7a) */
    Dp4Ent *s = dp4_ent(P, e->sysp() ? e->id : e->sys);
    caps->lFlags = (s && (s->flags & DPLAYI_NAMESRVR) ? 0x10062 : 0x10060) | (e->local() ? 0x800 : 0);
    return DX_OK;
}

/* ---------------------------------------------------------------- players and groups */
static void dp4_wire_ids(Dp4 *P, int cmd, vb_i32 a, vb_i32 b)    /* (IDTo, the player / child, the group / parent) */
{
    QByteArray p; d8_le(p, 0); d8_le(p, (vb_u32)a); d8_le(p, (vb_u32)b); d8_le(p, 0); d8_le(p, 0);
    dp4_to_all(P, dp4_frame(P, cmd, p));
}
static DXHR dp4_new_ent(Dp4 *P, bool group, const QString &sn, const QString &ln, vb_i32 event, vb_i32 flags, vb_i32 parent, vb_i32 *out)
{
    if (group && parent && !dp4_group(P, parent)) return DPERR_INVALIDGROUP;
    vb_i32 id = 0;
    DXHR hr = dp4_request_id(P, group ? DPSP_REQUESTGROUPID : DPSP_REQUESTPLAYERID, DPLAYI_LOCAL, &id);
    if (hr) return hr;
    P->resv.erase(id);
    Dp4Ent e;
    e.id = id; e.group = group; e.flags = DPLAYI_LOCAL; e.api = flags & (group ? 0x1800 : 0x300);   /* (DPGROUP_STAGINGAREA, HIDDEN; DPPLAYER_SERVERPLAYER, SPECTATOR) */ e.sys = P->me;
    e.sname = sn; e.lname = ln; e.event = event; e.parent = group ? parent : 0; e.born = dp4_now();
    P->nt.push_back(e);
    dp4_recount(P);
    QByteArray p;
    d8_le(p, 0); d8_le(p, (vb_u32)id); d8_le(p, 0); d8_le(p, 28); d8_le(p, 0);
    p += dp4_packed(P, e, QString());
    if (group) { QByteArray fl; d8_le(fl, DPLAYI_LOCAL | 0x40); p.replace(20 + 4, 4, fl); }   /* (Microsoft's groups: 0x48) */
    p.append(2, '\0'); d8_le(p, 0);
    dp4_to_all(P, dp4_frame(P, group ? DPSP_CREATEGROUP : DPSP_CREATEPLAYER, p));
    dp4_sys(P, dp4_m_create(P, e), group ? 0 : id);
    *out = id;
    return DX_OK;
}
DXM(DirectPlay4, CreatePlayer)(dxif *self, vb_wchar *friendlyName, vb_wchar *formalName, vb_i32 receiveEvent, vb_i32 flags, vb_i32 *v1)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    return dp4_new_ent(P, false, dx_str(friendlyName), dx_str(formalName), receiveEvent, flags, 0, v1);
}
DXM(DirectPlay4, CreateGroup)(dxif *self, vb_wchar *friendlyName, vb_wchar *formalName, vb_i32 flags, vb_i32 *v1)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    return dp4_new_ent(P, true, dx_str(friendlyName), dx_str(formalName), 0, flags, 0, v1);
}
DXM(DirectPlay4, CreateGroupInGroup)(dxif *self, vb_i32 parentid, vb_wchar *friendlyName, vb_wchar *formalName, vb_i32 flags, vb_i32 *v1)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    if (!dp4_group(P, parentid)) return DPERR_INVALIDGROUP;
    return dp4_new_ent(P, true, dx_str(friendlyName), dx_str(formalName), 0, flags, parentid, v1);
}
DXM(DirectPlay4, DestroyPlayer)(dxif *self, vb_i32 playerId)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_player(P, playerId);
    if (!e) return DPERR_INVALIDPLAYER;
    if (!e->local()) return DPERR_ACCESSDENIED;
    dp4_player_gone(P, playerId, true);
    return DX_OK;
}
DXM(DirectPlay4, DestroyGroup)(dxif *self, vb_i32 GroupId)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    if (!dp4_group(P, GroupId)) return DPERR_INVALIDGROUP;
    dp4_group_gone(P, GroupId, true);
    return DX_OK;
}
DXM(DirectPlay4, AddPlayerToGroup)(dxif *self, vb_i32 GroupId, vb_i32 playerId)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *g = dp4_group(P, GroupId), *p = dp4_player(P, playerId);
    if (!g) return DPERR_INVALIDGROUP;
    if (!p) return DPERR_INVALIDPLAYER;
    if (std::find(g->members.begin(), g->members.end(), playerId) != g->members.end()) return DPHR(40);   /* DPERR_CANTADDPLAYER */
    g->members.push_back(playerId);
    p->flags |= DPLAYI_INGROUP;
    dp4_wire_ids(P, DPSP_ADDPLAYERTOGROUP, playerId, GroupId);
    dp4_sys(P, dp4_m_3(DPSYS_ADDPLAYERTOGROUP, GroupId, playerId));
    return DX_OK;
}
DXM(DirectPlay4, DeletePlayerFromGroup)(dxif *self, vb_i32 GroupId, vb_i32 playerId)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *g = dp4_group(P, GroupId);
    if (!g) return DPERR_INVALIDGROUP;
    auto it = std::find(g->members.begin(), g->members.end(), playerId);
    if (it == g->members.end()) return DPERR_INVALIDPLAYER;
    g->members.erase(it);
    dp4_wire_ids(P, DPSP_DELETEPLAYERFROMGROUP, playerId, GroupId);
    dp4_sys(P, dp4_m_3(DPSYS_DELETEPLAYERFROMGROUP, GroupId, playerId));
    return DX_OK;
}
DXM(DirectPlay4, AddGroupToGroup)(dxif *self, vb_i32 ParentGroupId, vb_i32 GroupId)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *pa = dp4_group(P, ParentGroupId);
    if (!pa || !dp4_group(P, GroupId) || ParentGroupId == GroupId) return DPERR_INVALIDGROUP;
    if (std::find(pa->shortcuts.begin(), pa->shortcuts.end(), GroupId) != pa->shortcuts.end()) return DPERR_INVALIDGROUP;
    pa->shortcuts.push_back(GroupId);
    dp4_wire_ids(P, DPSP_ADDSHORTCUTTOGROUP, GroupId, ParentGroupId);
    dp4_sys(P, dp4_m_3(DPSYS_ADDGROUPTOGROUP, ParentGroupId, GroupId));
    return DX_OK;
}
DXM(DirectPlay4, DeleteGroupFromGroup)(dxif *self, vb_i32 groupParentId, vb_i32 GroupId)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *pa = dp4_group(P, groupParentId);
    if (!pa) return DPERR_INVALIDGROUP;
    auto it = std::find(pa->shortcuts.begin(), pa->shortcuts.end(), GroupId);
    if (it == pa->shortcuts.end()) return DPERR_INVALIDGROUP;
    pa->shortcuts.erase(it);
    dp4_wire_ids(P, DPSP_DELETEGROUPFROMGROUP, GroupId, groupParentId);
    dp4_sys(P, dp4_m_3(DPSYS_DELETEGROUPFROMGROUP, groupParentId, GroupId));
    return DX_OK;
}
/* the data and the names (the data of a String: its characters, without a 0) */
static QByteArray dp4_sbytes(const QString &s) { return QByteArray((const char *)s.utf16(), (qsizetype)s.size() * 2); }
static QString dp4_bstring(const QByteArray &b) { return dp4_qs(b.constData(), (int)b.size() / 2); }
static DXHR dp4_setdata(Dp4 *P, Dp4Ent *e, const QString &data, vb_i32 flags)
{
    if (!e->local()) return DPERR_ACCESSDENIED;
    if (flags & DPSET_LOCAL) { e->ldata = dp4_sbytes(data); return DX_OK; }
    e->rdata = dp4_sbytes(data);
    if (!(P->d.flags & DPSESSION_NODATAMESSAGES)) {
        QByteArray p; d8_le(p, 0); d8_le(p, (vb_u32)e->id); d8_le(p, (vb_u32)e->rdata.size()); d8_le(p, 24);
        dp4_to_all(P, dp4_frame(P, e->group ? DPSP_GROUPDATACHANGED : DPSP_PLAYERDATACHANGED, p + e->rdata));
    }
    dp4_sys(P, dp4_m_data(*e));
    return DX_OK;
}
static DXHR dp4_setname(Dp4 *P, Dp4Ent *e, const QString &sn, const QString &ln)
{
    if (!e->local()) return DPERR_ACCESSDENIED;
    e->sname = sn; e->lname = ln;
    QByteArray p, t;
    vb_u32 so = 0, lo = 0;
    if (!sn.isEmpty()) { so = 24 + (vb_u32)t.size(); t += dp4_wz(sn); }
    if (!ln.isEmpty()) { lo = 24 + (vb_u32)t.size(); t += dp4_wz(ln); }
    d8_le(p, 0); d8_le(p, (vb_u32)e->id); d8_le(p, so); d8_le(p, lo);
    dp4_to_all(P, dp4_frame(P, e->group ? DPSP_GROUPNAMECHANGED : DPSP_PLAYERNAMECHANGED, p + t));
    dp4_sys(P, dp4_m_name(*e));                   /* (the player too: VB6 oracle e5) */
    return DX_OK;
}
DXM(DirectPlay4, SetPlayerData)(dxif *self, vb_i32 playerId, vb_wchar *data, vb_i32 flags)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_player(P, playerId);
    if (!e) return DPERR_INVALIDPLAYER;
    return dp4_setdata(P, e, dx_str(data), flags);
}
DXM(DirectPlay4, SetGroupData)(dxif *self, vb_i32 GroupId, vb_wchar *data, vb_i32 flags)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_group(P, GroupId);
    if (!e) return DPERR_INVALIDGROUP;
    return dp4_setdata(P, e, dx_str(data), flags);
}
DXM(DirectPlay4, SetPlayerName)(dxif *self, vb_i32 playerId, vb_wchar *friendlyName, vb_wchar *formalName, vb_i32 flags)
{
    (void)flags;
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_player(P, playerId);
    if (!e) return DPERR_INVALIDPLAYER;
    return dp4_setname(P, e, dx_str(friendlyName), dx_str(formalName));
}
DXM(DirectPlay4, SetGroupName)(dxif *self, vb_i32 GroupId, vb_wchar *friendlyName, vb_wchar *formalName, vb_i32 flags)
{
    (void)flags;
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_group(P, GroupId);
    if (!e) return DPERR_INVALIDGROUP;
    return dp4_setname(P, e, dx_str(friendlyName), dx_str(formalName));
}
#define DP4_GET(NAME, KIND, ERR, EXPR, T) DXM(DirectPlay4, NAME)(dxif *self, vb_i32 id, T out) \
    { Dp4 *P = dp4_of(self); DXHR h = dp4_needopen(P); if (h) return h; dp4_pump_all(); \
      Dp4Ent *e = KIND(P, id); if (!e) return ERR; EXPR; return DX_OK; }
DP4_GET(GetPlayerFriendlyName, dp4_player, DPERR_INVALIDPLAYER, *out = dx_bstr(e->sname), vb_wchar **)
DP4_GET(GetPlayerFormalName, dp4_player, DPERR_INVALIDPLAYER, *out = dx_bstr(e->lname), vb_wchar **)
DP4_GET(GetPlayerFlags, dp4_player, DPERR_INVALIDPLAYER, *out = dp4_apiflags(*e), vb_i32 *)
DP4_GET(GetGroupShortName, dp4_group, DPERR_INVALIDGROUP, *out = dx_bstr(e->sname), vb_wchar **)
DP4_GET(GetGroupLongName, dp4_group, DPERR_INVALIDGROUP, *out = dx_bstr(e->lname), vb_wchar **)
DP4_GET(GetGroupFlags, dp4_group, DPERR_INVALIDGROUP, *out = dp4_apiflags(*e), vb_i32 *)
DP4_GET(GetGroupParent, dp4_group, DPERR_INVALIDGROUP, *out = e->parent, vb_i32 *)
DP4_GET(GetGroupOwner, dp4_group, DPERR_INVALIDGROUP, *out = e->owner, vb_i32 *)
DXM(DirectPlay4, GetPlayerData)(dxif *self, vb_i32 playerId, vb_i32 flags, vb_wchar **ret)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    dp4_pump_all();
    Dp4Ent *e = dp4_player(P, playerId);
    if (!e) return DPERR_INVALIDPLAYER;
    *ret = dx_bstr(dp4_bstring((flags & DPGET_LOCAL) ? e->ldata : e->rdata));
    return DX_OK;
}
DXM(DirectPlay4, GetGroupData)(dxif *self, vb_i32 GroupId, vb_i32 flags, vb_wchar **ret)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    dp4_pump_all();
    Dp4Ent *e = dp4_group(P, GroupId);
    if (!e) return DPERR_INVALIDGROUP;
    *ret = dx_bstr(dp4_bstring((flags & DPGET_LOCAL) ? e->ldata : e->rdata));
    return DX_OK;
}
DXM(DirectPlay4, SetGroupOwner)(dxif *self, vb_i32 GroupId, vb_i32 ownerId)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_group(P, GroupId);
    if (!e) return DPERR_INVALIDGROUP;
    if (ownerId && !dp4_player(P, ownerId)) return DPERR_INVALIDPLAYER;
    QByteArray m; d8_le(m, DPSYS_SETGROUPOWNER); d8_le(m, (vb_u32)GroupId); d8_le(m, (vb_u32)ownerId); d8_le(m, (vb_u32)e->owner);
    e->owner = ownerId;
    dp4_sys(P, m);
    return DX_OK;
}
DXM(DirectPlay4, GetPlayerAddress)(dxif *self, vb_i32 playerId, dxif **ret)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *e = dp4_ent(P, playerId);
    if (!e || e->group) return DPERR_INVALIDPLAYER;
    if (P->sp == 3) {                            /* (the serial provider: the port of this computer, for every player) */
        QByteArray c;
        d8_le(c, (vb_u32)P->lcfg.port); d8_le(c, (vb_u32)P->lcfg.baud); d8_le(c, (vb_u32)P->lcfg.stop); d8_le(c, (vb_u32)P->lcfg.parity); d8_le(c, (vb_u32)P->lcfg.flow);
        QByteArray more; dp4_chunk(more, DPAID_COMPORT, c);
        *ret = dp4_newaddr(dp4_address(DP4_SP_SERIAL, more));
        return DX_OK;
    }
    if (P->sp == 4) {                            /* (the modem: the number called; nothing before the call, r_dpmdm) */
        if (!P->line || P->line->st != DPL_CONNECTED) return DXE_FAIL;
        QByteArray more;
        if (!P->line->answer) {
            QByteArray a = P->lphone.toLocal8Bit(); a.append('\0');
            dp4_chunk(more, DPAID_PHONE, a);
            dp4_chunk(more, DPAID_PHONEW, dp4_wz(P->lphone));
        }
        *ret = dp4_newaddr(dp4_address(DP4_SP_MODEM, more));
        return DX_OK;
    }
    Dp4Ent *s = dp4_ent(P, e->sysp() ? e->id : e->sys);
    QString ip;
    if (!s || s->id == P->me) { char l[16]; lbnet_localip(l); ip = QString::fromLatin1(l); }
    else ip = dp4_peerip(s->ip);
    *ret = dp4_newaddr(dp4_inet_address(ip, 0));
    return DX_OK;
}

/* ---------------------------------------------------------------- the enumerations of players and groups */
static dxif *dp4_enum_pl(const std::vector<const Dp4Ent *> &v)
{
    Dp4EnumPl *e = new Dp4EnumPl;
    for (const Dp4Ent *x : v) e->v.push_back(Dp4EnumPl::E{ x->id, x->group ? 0 : 1, 0, x->sname, x->lname });
    return dx_new("DirectPlayEnumPlayers", e);
}
static DXHR dp4_enum_need(Dp4 *P)
{
    DXHR h = dp4_need(P);
    if (h) return h;
    if (!P->open) return DPERR_NOSESSIONS;
    dp4_pump_all();
    return DX_OK;
}
static bool dp4_enum_fits(const Dp4Ent &e, vb_i32 flags)
{
    if ((flags & DPENUMPLAYERS_LOCAL) && !e.local()) return false;
    if ((flags & DPENUMPLAYERS_REMOTE) && e.local()) return false;
    return true;
}
DXM(DirectPlay4, GetDPEnumPlayers)(dxif *self, vb_wchar *sessionGuid, vb_i32 flags, dxif **retval)
{
    (void)sessionGuid;
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_enum_need(P);
    if (h) return h;
    std::vector<const Dp4Ent *> v;
    for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it)
        if (!it->sysp() && (!it->group || (flags & DPENUMPLAYERS_GROUP)) && dp4_enum_fits(*it, flags)) v.push_back(&*it);
    *retval = dp4_enum_pl(v);
    return DX_OK;
}
DXM(DirectPlay4, GetDPEnumGroups)(dxif *self, vb_wchar *sessionGuid, vb_i32 flags, dxif **retval)
{
    (void)sessionGuid;
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_enum_need(P);
    if (h) return h;
    std::vector<const Dp4Ent *> v;
    for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it) if (it->group && !it->parent && dp4_enum_fits(*it, flags)) v.push_back(&*it);
    *retval = dp4_enum_pl(v);
    return DX_OK;
}
DXM(DirectPlay4, GetDPEnumGroupPlayers)(dxif *self, vb_i32 GroupId, vb_wchar *sessionGuid, vb_i32 flags, dxif **retval)
{
    (void)sessionGuid;
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_enum_need(P);
    if (h) return h;
    Dp4Ent *g = dp4_group(P, GroupId);
    if (!g) return DPERR_INVALIDGROUP;
    std::vector<const Dp4Ent *> v;
    for (auto it = g->members.rbegin(); it != g->members.rend(); ++it)
        if (Dp4Ent *p = dp4_player(P, *it)) if (dp4_enum_fits(*p, flags)) v.push_back(p);
    *retval = dp4_enum_pl(v);
    return DX_OK;
}
DXM(DirectPlay4, GetDPEnumGroupsInGroup)(dxif *self, vb_i32 GroupId, vb_wchar *sessionGuid, vb_i32 flags, dxif **retval)
{
    (void)sessionGuid;
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_enum_need(P);
    if (h) return h;
    Dp4Ent *g = dp4_group(P, GroupId);
    if (!g) return DPERR_INVALIDGROUP;
    std::vector<const Dp4Ent *> v;
    for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it) if (it->group && it->parent == GroupId && dp4_enum_fits(*it, flags)) v.push_back(&*it);
    std::vector<vb_i32> sc = g->shortcuts;
    for (auto it = sc.rbegin(); it != sc.rend(); ++it) if (Dp4Ent *x = dp4_group(P, *it)) v.push_back(x);
    *retval = dp4_enum_pl(v);
    return DX_OK;
}
static Dp4EnumPl::E *dp4_pl_at(dxif *self, vb_i32 i)
{
    Dp4EnumPl *e = dx_impl<Dp4EnumPl>(self);
    return e && i >= 1 && i <= (vb_i32)e->v.size() ? &e->v[(size_t)i - 1] : nullptr;
}
DXM(DirectPlayEnumPlayers, GetCount)(dxif *self, vb_i32 *count) { Dp4EnumPl *e = dx_impl<Dp4EnumPl>(self); *count = e ? (vb_i32)e->v.size() : 0; return DX_OK; }
DXM(DirectPlayEnumPlayers, GetFlags)(dxif *self, vb_i32 index, vb_i32 *count) { auto *x = dp4_pl_at(self, index); if (!x) return DXE_INVALIDARG; *count = x->flags; return DX_OK; }
DXM(DirectPlayEnumPlayers, GetType)(dxif *self, vb_i32 index, vb_i32 *count) { auto *x = dp4_pl_at(self, index); if (!x) return DXE_INVALIDARG; *count = x->type; return DX_OK; }
DXM(DirectPlayEnumPlayers, GetDPID)(dxif *self, vb_i32 index, vb_i32 *count) { auto *x = dp4_pl_at(self, index); if (!x) return DXE_INVALIDARG; *count = x->id; return DX_OK; }
DXM(DirectPlayEnumPlayers, GetShortName)(dxif *self, vb_i32 index, vb_wchar **retV) { auto *x = dp4_pl_at(self, index); if (!x) return DXE_INVALIDARG; *retV = dx_bstr(x->sname); return DX_OK; }
DXM(DirectPlayEnumPlayers, GetLongName)(dxif *self, vb_i32 index, vb_wchar **retV) { auto *x = dp4_pl_at(self, index); if (!x) return DXE_INVALIDARG; *retV = dx_bstr(x->lname); return DX_OK; }

/* ---------------------------------------------------------------- messages */
static DXHR dp4_send(Dp4 *P, vb_i32 from, vb_i32 to, vb_i32 flags, const QByteArray &data)
{
    Dp4Ent *f = dp4_player(P, from);
    if (!f || !f->local()) return DPERR_INVALIDPLAYER;
    Dp4Ent *t = to ? dp4_ent(P, to) : nullptr;
    if (to && (!t || t->sysp())) return DPERR_INVALIDPLAYER;
    std::vector<vb_i32> v;
    if (t && !t->group) v.push_back(to);
    else if (t) { for (auto it = t->members.rbegin(); it != t->members.rend(); ++it) if (*it != from) v.push_back(*it); }
    else for (auto it = P->nt.rbegin(); it != P->nt.rend(); ++it) if (!it->group && !it->sysp() && it->id != from) v.push_back(it->id);
    for (vb_i32 id : v) {
        Dp4Ent *p = dp4_player(P, id);
        if (!p) continue;
        if (p->local()) { dp4_queue(P, from, id, data); continue; }
        Dp4Ent *s = dp4_ent(P, p->sys);
        if (!s) continue;
        QByteArray fr = dp4_pframe(P, from, id, data);
        if ((flags & DPSEND_GUARANTEED) || fr.size() > 1400 || !s->uport) dp4_tcp(P, s->ip, s->tport, fr);
        else dp4_udp(P, s->ip, s->uport, fr);
    }
    dp4_pump_all();
    return DX_OK;
}
DXM(DirectPlay4, Send)(dxif *self, vb_i32 fromPlayerId, vb_i32 toPlayerId, vb_i32 flags, dxif *msg)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Msg *m = dp4_msg(msg);
    if (!m) return DXE_INVALIDARG;
    return dp4_send(P, fromPlayerId, toPlayerId, flags, m->b);
}
DXM(DirectPlay4, SendEx)(dxif *self, vb_i32 fromPlayerId, vb_i32 toPlayerId, vb_i32 flags, dxif *msg, vb_i32 priority, vb_i32 timeOut, vb_i32 context, vb_i32 *messageid)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Msg *m = dp4_msg(msg);
    if (!m) return DXE_INVALIDARG;
    DXHR hr = dp4_send(P, fromPlayerId, toPlayerId, flags, m->b);
    *messageid = 0;
    if (hr || !(flags & DPSEND_ASYNC)) return hr;
    *messageid = ++P->sendid;
    if (!(flags & DPSEND_NOSENDCOMPLETEMSG)) {   /* DPMSG_SENDCOMPLETE */
        QByteArray c;
        d8_le(c, DPSYS_SENDCOMPLETE); d8_le(c, (vb_u32)fromPlayerId); d8_le(c, (vb_u32)toPlayerId); d8_le(c, (vb_u32)flags);
        d8_le(c, (vb_u32)priority); d8_le(c, (vb_u32)timeOut); d8_le(c, (vb_u32)context); d8_le(c, (vb_u32)*messageid); d8_le(c, 0); d8_le(c, 0);
        dp4_queue(P, 0, fromPlayerId, c);
    }
    return DX_OK;
}
DXM(DirectPlay4, SendChatMessage)(dxif *self, vb_i32 fromPlayerId, vb_i32 toPlayerId, vb_i32 flags, vb_wchar *message)
{
    (void)flags;
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_needopen(P);
    if (h) return h;
    Dp4Ent *f = dp4_player(P, fromPlayerId);
    if (!f || !f->local()) return DPERR_INVALIDPLAYER;
    Dp4Ent *t = toPlayerId ? dp4_ent(P, toPlayerId) : nullptr;
    if (toPlayerId && (!t || t->sysp())) return DPERR_INVALIDPLAYER;
    QString s = dx_str(message);
    dp4_chat_in(P, fromPlayerId, toPlayerId, s);  /* (the local players) */
    std::set<vb_i32> comps;                       /* one to each computer with a player it is for */
    if (t && !t->group) { if (!t->local()) comps.insert(t->sys); }
    else if (t) { for (vb_i32 id : t->members) if (Dp4Ent *p = dp4_player(P, id)) if (!p->local()) comps.insert(p->sys); }
    else for (auto &e : P->nt) if (!e.group && !e.sysp() && !e.local()) comps.insert(e.sys);
    QByteArray p;
    d8_le(p, (vb_u32)fromPlayerId); d8_le(p, (vb_u32)toPlayerId); d8_le(p, (flags & DPSEND_GUARANTEED) ? 1 : 0); d8_le(p, 24);
    p += dp4_wz(s);
    for (vb_i32 c : comps) dp4_to_sys(P, c, dp4_frame(P, DPSP_CHAT, p));
    dp4_pump_all();
    return DX_OK;
}
static bool dp4_match(const Dp4Item &m, vb_i32 from, vb_i32 to, vb_i32 flags)
{
    if ((flags & DPRECEIVE_TOPLAYER) && m.to != to) return false;
    if ((flags & DPRECEIVE_FROMPLAYER) && m.from != from) return false;
    return true;
}
static DXHR dp4_take(Dp4 *P, vb_i32 *from, vb_i32 *to, vb_i32 flags, QByteArray *b)
{
    dp4_pump_all();
    for (auto it = P->q.begin(); it != P->q.end(); ++it)
        if (dp4_match(*it, *from, *to, flags)) {
            *from = it->from; *to = it->to; *b = it->b;
            if (!(flags & DPRECEIVE_PEEK)) P->q.erase(it);
            return DX_OK;
        }
    return DPERR_NOMESSAGES;
}
DXM(DirectPlay4, Receive)(dxif *self, vb_i32 *fromPlayerId, vb_i32 *toPlayerId, vb_i32 flags, dxif **ret)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    QByteArray b;
    h = dp4_take(P, fromPlayerId, toPlayerId, flags, &b);
    if (dp4_trace() && !h) fprintf(stderr, "dp4 %p receive %x -> %x %d\n", (void *)P, (unsigned)*fromPlayerId, (unsigned)*toPlayerId, dx_ticks());
    if (h) return h;
    *ret = dp4_newmsg(b);
    return DX_OK;
}
DXM(DirectPlay4, ReceiveSize)(dxif *self, vb_i32 *fromPlayerId, vb_i32 *toPlayerId, vb_i32 flags, vb_i32 *dataSize)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    QByteArray b;
    vb_i32 f = *fromPlayerId, t = *toPlayerId;
    h = dp4_take(P, &f, &t, flags | DPRECEIVE_PEEK, &b);
    if (h) return h;
    *dataSize = (vb_i32)b.size();
    return DX_OK;
}
DXM(DirectPlay4, GetMessageCount)(dxif *self, vb_i32 playerId, vb_i32 *count)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    dp4_pump_all();
    vb_i32 n = 0;
    for (auto &m : P->q) if (m.to == playerId) n++;
    *count = n;
    return DX_OK;
}
DXM(DirectPlay4, GetMessageQueue)(dxif *self, vb_i32 from, vb_i32 to, vb_i32 flags, vb_i32 *nMessage, vb_i32 *nBytes)
{
    Dp4 *P = dp4_of(self);
    DXHR h = dp4_need(P);
    if (h) return h;
    dp4_pump_all();
    vb_i32 n = 0, b = 0;
    if (!(flags & 1))                            /* (DPMESSAGEQUEUE_SEND: nothing waits to go) */
        for (auto &m : P->q) if ((!from || m.from == from) && (!to || m.to == to)) { n++; b += (vb_i32)m.b.size(); }
    *nMessage = n; *nBytes = b;
    return DX_OK;
}
DXM(DirectPlay4, CancelMessage)(dxif *self, vb_i32 msgid) { (void)msgid; Dp4 *P = dp4_of(self); return dp4_need(P); }
DXM(DirectPlay4, CancelPriority)(dxif *self, vb_i32 minPrority, vb_i32 maxPriority) { (void)minPrority; (void)maxPriority; Dp4 *P = dp4_of(self); return dp4_need(P); }

/* ---------------------------------------------------------------- DirectPlayLobbyConnection (DPLCONNECTION) */
static Dp4Conn *dp4_conn(dxif *p) { return dx_impl<Dp4Conn>(p); }
DXM(DirectPlayLobbyConnection, SetFlags)(dxif *self, vb_i32 flags) { Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; c->flags = flags; return DX_OK; }
DXM(DirectPlayLobbyConnection, GetFlags)(dxif *self, vb_i32 *ret) { Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; *ret = c->flags; return DX_OK; }
DXM(DirectPlayLobbyConnection, SetSessionDesc)(dxif *self, dxif *sessionDesc)
{
    Dp4Conn *c = dp4_conn(self);
    Dp4Sd *s = dp4_sd(sessionDesc);
    if (!c || !s) return DXE_INVALIDARG;
    c->d = s->d; c->hasd = true;
    return DX_OK;
}
DXM(DirectPlayLobbyConnection, GetSessionDesc)(dxif *self, dxif **sessionDesc)
{ Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; *sessionDesc = dp4_newsd(c->d); return DX_OK; }
DXM(DirectPlayLobbyConnection, SetGuidSP)(dxif *self, vb_wchar *guid)
{
    Dp4Conn *c = dp4_conn(self);
    if (!c) return DXE_INVALIDARG;
    QString g = dx_str(guid).trimmed();
    if (!g.compare("DPSPGUID_TCPIP", Qt::CaseInsensitive)) g = DP4_SP_TCPIP;
    else if (!g.compare("DPSPGUID_IPX", Qt::CaseInsensitive)) g = DP4_SP_IPX;
    else if (!g.compare("DPSPGUID_MODEM", Qt::CaseInsensitive)) g = DP4_SP_MODEM;
    else if (!g.compare("DPSPGUID_SERIAL", Qt::CaseInsensitive)) g = DP4_SP_SERIAL;
    return dp4_guidin(g, c->sp) ? DX_OK : DXE_INVALIDARG;
}
static QString dp4_spname(const QString &g)     /* (dx7vb gives the names of the service providers it knows) */
{
    if (!g.compare(DP4_SP_TCPIP, Qt::CaseInsensitive)) return "DPSPGUID_TCPIP";
    if (!g.compare(DP4_SP_IPX, Qt::CaseInsensitive)) return "DPSPGUID_IPX";
    if (!g.compare(DP4_SP_MODEM, Qt::CaseInsensitive)) return "DPSPGUID_MODEM";
    if (!g.compare(DP4_SP_SERIAL, Qt::CaseInsensitive)) return "DPSPGUID_SERIAL";
    return g;
}
DXM(DirectPlayLobbyConnection, GetGuidSP)(dxif *self, vb_wchar **guid)
{ Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; *guid = dx_bstr(dp4_spname(dp4_guid(c->sp))); return DX_OK; }
DXM(DirectPlayLobbyConnection, SetAddress)(dxif *self, dxif *address)
{
    Dp4Conn *c = dp4_conn(self);
    Dp4Addr *a = dx_impl<Dp4Addr>(address);
    if (!c || !a) return DXE_INVALIDARG;
    c->addr = a->b;
    return DX_OK;
}
DXM(DirectPlayLobbyConnection, GetAddress)(dxif *self, dxif **address)
{ Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; *address = dp4_newaddr(c->addr); return DX_OK; }
DXM(DirectPlayLobbyConnection, SetPlayerShortName)(dxif *self, vb_wchar *name) { Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; c->sname = dx_str(name); return DX_OK; }
DXM(DirectPlayLobbyConnection, GetPlayerShortName)(dxif *self, vb_wchar **name) { Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; *name = dx_bstr(c->sname); return DX_OK; }
DXM(DirectPlayLobbyConnection, SetPlayerLongName)(dxif *self, vb_wchar *name) { Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; c->lname = dx_str(name); return DX_OK; }
DXM(DirectPlayLobbyConnection, GetPlayerLongName)(dxif *self, vb_wchar **name) { Dp4Conn *c = dp4_conn(self); if (!c) return DXE_INVALIDARG; *name = dx_bstr(c->lname); return DX_OK; }

/* ---------------------------------------------------------------- DirectPlayLobby3
 * The applications a lobby can start (RegisterApplication) are kept in dplay4-applications.ini of the data folder of
 * LinBASIC Studio (dplayx keeps them in the registry). RunApplication starts one; the two talk over TCP on
 * 127.0.0.1 (the program finds the lobby in LINBASIC_DP4LOBBY, "port:application id"): the connection settings,
 * the lobby messages both ways, the system messages of the lobby (DPLSYS_CONNECTIONSETTINGSREAD,
 * DPLAYCONNECTSUCCEEDED / FAILED, APPTERMINATED). */
enum { DP4L_HELLO = 1, DP4L_SETTINGS, DP4L_MSG, DP4L_BYE };
struct Dp4LMsg { vb_i32 flags = 0; QByteArray b; };
struct Dp4LApp { vb_i32 id = 0; Dp4Link l; bool linked = false, gone = false; Dp4Conn conn; std::deque<Dp4LMsg> q; vb_i32 event = 0; };
struct Dp4Lobby : DxImpl {
    long long ls = -1; int port = 0;
    std::vector<std::unique_ptr<Dp4LApp>> apps;
    std::vector<std::unique_ptr<Dp4Link>> pend;   /* (links that have not said who they are) */
    ~Dp4Lobby() override;
};
struct Dp4Lobbied {                              /* this program, started by a lobby */
    bool tried = false; Dp4Link l; vb_i32 app = 0;
    Dp4Conn conn; bool has = false; std::deque<Dp4LMsg> q; vb_i32 event = 0;
};
static Dp4Lobbied &dp4_lobbied() { static Dp4Lobbied x; return x; }
static std::set<Dp4Lobby *> &dp4_lobbies() { static std::set<Dp4Lobby *> s; return s; }
Dp4Lobby::~Dp4Lobby()
{
    dp4_lobbies().erase(this);
    for (auto &a : apps) dp4_link_close(&a->l);
    for (auto &l : pend) dp4_link_close(l.get());
    lbnet_close(ls);
}
static QByteArray dp4_conn_bytes(const Dp4Conn &c)
{
    D8W w;
    w.i32(c.flags).i32(c.hasd ? 1 : 0).bytes(dp4_desc_bytes(c.d)).str(c.d.name).str(c.d.pw).bytes(c.sp).bytes(c.addr).str(c.sname).str(c.lname);
    return w.b;
}
static Dp4Conn dp4_conn_from(const QByteArray &b)
{
    Dp4Conn c;
    D8R r(b);
    c.flags = r.i32(); c.hasd = r.i32() != 0;
    QByteArray d = r.bytes();
    c.d = dp4_desc_from(d, 0);
    c.d.name = r.str(); c.d.pw = r.str();
    c.sp = r.bytes(); if (c.sp.size() != 16) c.sp = QByteArray(16, 0);
    c.addr = r.bytes(); c.sname = r.str(); c.lname = r.str();
    return c;
}
static void dp4_lsend(Dp4Link &l, int type, const QByteArray &p)
{
    if (dp4_trace()) fprintf(stderr, "dp4 lobby link -> type %d (%d bytes)%s\n", type, (int)p.size(), l.dead ? " (dead)" : "");
    QByteArray f;
    d8_le(f, (vb_u32)(p.size() + 1));
    f.append((char)type);
    f += p;
    l.out += f;
}
/* the frames of a link of the lobby: 4 bytes of length, the type, the data */
static void dp4_lread(Dp4Link &l, const std::function<void(int, const QByteArray &)> &on)
{
    if (l.dead) return;
    int rd, wr, ex;
    if (lbnet_poll(l.s, &rd, &wr, &ex)) { dp4_link_close(&l); return; }
    if (!l.up) { if (ex || (wr && lbnet_sockerr(l.s))) { dp4_link_close(&l); return; } if (!wr) return; l.up = true; }
    while (!l.out.isEmpty()) {
        int n = lbnet_send(l.s, l.out.constData(), (int)l.out.size());
        if (n > 0) l.out.remove(0, n); else if (n == -10035 || n == 0) break; else { dp4_link_close(&l); return; }
    }
    char buf[16384];
    bool closed = false;
    for (; rd;) {
        int n = lbnet_recv(l.s, buf, (int)sizeof buf);
        if (n > 0) { l.in.append(buf, n); continue; }
        if (n == 0 || n != -10035) closed = true;
        break;
    }
    while (l.in.size() >= 5) {                   /* (and those already read: a link taken over keeps them) */
        int n = (int)dp4_rd(l.in, 0);
        if (n < 1 || n > (1 << 24)) { closed = true; break; }
        if (l.in.size() < 4 + n) break;
        int type = (uchar)l.in[4];
        QByteArray p = l.in.mid(5, n - 1);
        l.in.remove(0, 4 + n);
        if (dp4_trace()) fprintf(stderr, "dp4 lobby link <- type %d (%d bytes)\n", type, (int)p.size());
        on(type, p);
        if (l.dead) return;
    }
    if (closed) dp4_link_close(&l);
}
static QByteArray dp4_lsysmsg(vb_u32 type, const QByteArray &inst)
{
    QByteArray m; d8_le(m, type); m += inst.size() == 16 ? inst : QByteArray(16, 0);
    return m;
}
static void dp4_lobby_pump()
{
    for (Dp4Lobby *L : std::vector<Dp4Lobby *>(dp4_lobbies().begin(), dp4_lobbies().end())) {
        if (!dp4_lobbies().count(L)) continue;
        for (;;) {
            long long s = L->ls == -1 ? -1 : lbnet_accept(L->ls);
            if (s == -1) break;
            auto l = std::make_unique<Dp4Link>(); l->s = s; l->up = true; l->t0 = dp4_now();
            L->pend.push_back(std::move(l));
        }
        for (auto &pl : L->pend) {
            Dp4Link *lk = pl.get();
            dp4_lread(*lk, [L, lk](int type, const QByteArray &p) {
                if (type != DP4L_HELLO || lk->dead) return;
                vb_i32 id = (vb_i32)dp4_rd(p, 0);
                for (auto &a : L->apps)
                    if (a->id == id && !a->linked) {
                        a->l = *lk; a->linked = true;
                        lk->s = -1; lk->dead = true;      /* (the socket is the application's now) */
                        dp4_lsend(a->l, DP4L_SETTINGS, dp4_conn_bytes(a->conn));
                    }
            });
        }
        L->pend.erase(std::remove_if(L->pend.begin(), L->pend.end(), [](const std::unique_ptr<Dp4Link> &l) { return l->dead; }), L->pend.end());
        for (auto &a : L->apps) {
            if (!a->linked || a->gone) continue;
            Dp4LApp *ap = a.get();
            dp4_lread(a->l, [ap](int type, const QByteArray &p) {
                if (type == DP4L_MSG) {
                    if ((dp4_rd(p, 0) & DPLMSG_SYSTEM) && p.size() >= 24 && dp4_rd(p, 4) == DPLSYS_DPLAYCONNECTSUCCEEDED)
                        ap->conn.d.inst = p.mid(8, 16);   /* (the session the application made or joined: APPTERMINATED names it too) */
                    ap->q.push_back(Dp4LMsg{ (vb_i32)dp4_rd(p, 0), p.mid(4) });
                    if (ap->event) dx_event_set(ap->event);
                } else if (type == DP4L_SETTINGS) ap->conn = dp4_conn_from(p);
            });
            if (a->l.dead) {
                a->gone = true;
                a->q.push_back(Dp4LMsg{ DPLMSG_SYSTEM | DPLMSG_STANDARD, dp4_lsysmsg(DPLSYS_APPTERMINATED, a->conn.d.inst) });
                if (a->event) dx_event_set(a->event);
            }
        }
    }
    Dp4Lobbied &me = dp4_lobbied();
    if (me.l.s != -1 && !me.l.dead)
        dp4_lread(me.l, [&me](int type, const QByteArray &p) {
            if (type == DP4L_SETTINGS) { me.conn = dp4_conn_from(p); me.has = true; }
            else if (type == DP4L_MSG) { me.q.push_back(Dp4LMsg{ (vb_i32)dp4_rd(p, 0), p.mid(4) }); if (me.event) dx_event_set(me.event); }
        });
}
/* this program, started by a lobby: the link to it (LINBASIC_DP4LOBBY) and the settings it sends */
static bool dp4_lobbied_link()
{
    Dp4Lobbied &me = dp4_lobbied();
    if (me.tried) return me.l.s != -1 && !me.l.dead;
    me.tried = true;
    QString env = QString::fromLatin1(qgetenv("LINBASIC_DP4LOBBY"));
    int port = env.section(':', 0, 0).toInt();
    me.app = env.section(':', 1, 1).toInt();
    if (!port) return false;
    me.l.s = lbnet_open(0);
    if (me.l.s == -1) return false;
    int e = lbnet_connect(me.l.s, "127.0.0.1", port);
    if (e && e != 10035 && e != 10036 && e != 115) { dp4_link_close(&me.l); return false; }
    me.l.up = !e; me.l.t0 = dp4_now();
    QByteArray p; d8_le(p, (vb_u32)me.app);
    dp4_lsend(me.l, DP4L_HELLO, p);
    dp4_timer();
    dp4_wait(5000, [&me]() { return me.has || me.l.dead; });
    return me.has;
}
static void dp4_lobbied_sys(vb_u32 type)
{
    Dp4Lobbied &me = dp4_lobbied();
    if (me.l.s == -1 || me.l.dead) return;
    QByteArray p; d8_le(p, DPLMSG_SYSTEM | DPLMSG_STANDARD); p += dp4_lsysmsg(type, me.conn.d.inst);   /* (3: VB6 oracle l1) */
    dp4_lsend(me.l, DP4L_MSG, p);
    dp4_pump_all();
}
static Dp4Lobby *dp4_lob(dxif *p) { return dx_impl<Dp4Lobby>(p); }
DXM(IDirectX7, DirectPlayLobbyCreate)(dxif *self, dxif **ret)
{
    (void)self;
    Dp4Lobby *L = new Dp4Lobby;
    dp4_lobbies().insert(L);
    dp4_timer();
    *ret = dx_new("DirectPlayLobby3", L);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectPlayLobby3, CreateMessage)(dxif *self, dxif **msg) { (void)self; *msg = dp4_newmsg(QByteArray()); return DX_OK; }
DXM(DirectPlayLobby3, CreateConnectionData)(dxif *self, dxif **connection) { (void)self; *connection = dx_new("DirectPlayLobbyConnection", new Dp4Conn); return DX_OK; }
DXM(DirectPlayLobby3, CreateINetAddress)(dxif *self, vb_wchar *addr, vb_i32 port, dxif **ret)
{ (void)self; if (port < 0 || port > 65535) return DXE_INVALIDARG; *ret = dp4_newaddr(dp4_inet_address(dx_str(addr), port)); return DX_OK; }
DXM(DirectPlayLobby3, CreateServiceProviderAddress)(dxif *self, vb_wchar *guid, dxif **ret)
{
    (void)self;
    QByteArray g;
    if (!dp4_guidin(dx_str(guid), g)) return DXE_INVALIDARG;
    QByteArray body; dp4_chunk(body, DPAID_SP, g);
    QByteArray b, n; d8_le(n, (vb_u32)(24 + body.size())); dp4_chunk(b, DPAID_TOTALSIZE, n);
    *ret = dp4_newaddr(b + body);
    return DX_OK;
}
DXM(DirectPlayLobby3, CreateLobbyProviderAddress)(dxif *self, vb_wchar *guid, dxif **ret)
{
    (void)self;
    QByteArray g;
    if (!dp4_guidin(dx_str(guid), g)) return DXE_INVALIDARG;
    QByteArray body; dp4_chunk(body, DPAID_LOBBYPROV, g);
    QByteArray b, n; d8_le(n, (vb_u32)(24 + body.size())); dp4_chunk(b, DPAID_TOTALSIZE, n);
    *ret = dp4_newaddr(b + body);
    return DX_OK;
}
DXM(DirectPlayLobby3, CreateIPXAddress)(dxif *self, dxif **ret) { (void)self; *ret = dp4_newaddr(dp4_address(DP4_SP_IPX, QByteArray())); return DX_OK; }
DXM(DirectPlayLobby3, CreateComPortAddress)(dxif *self, vb_i32 port, vb_i32 baudRate, vb_i32 stopBits, vb_i32 parity, vb_i32 flowcontrol, dxif **ret)
{
    (void)self;
    QByteArray c;
    d8_le(c, (vb_u32)port); d8_le(c, (vb_u32)baudRate); d8_le(c, (vb_u32)stopBits); d8_le(c, (vb_u32)parity); d8_le(c, (vb_u32)flowcontrol);
    QByteArray more; dp4_chunk(more, DPAID_COMPORT, c);
    *ret = dp4_newaddr(dp4_address(DP4_SP_SERIAL, more));
    return DX_OK;
}
DXM(DirectPlayLobby3, CreateModemAddress)(dxif *self, vb_wchar *modem, vb_wchar *phone, dxif **ret)
{
    (void)self;
    QByteArray more;
    if (!dx_str(modem).isEmpty()) dp4_chunk(more, DPAID_MODEMW, dp4_wz(dx_str(modem)));   /* (the modem first: VB6 oracle DEV-55 s7a) */
    if (!dx_str(phone).isEmpty()) dp4_chunk(more, DPAID_PHONEW, dp4_wz(dx_str(phone)));
    *ret = dp4_newaddr(dp4_address(DP4_SP_MODEM, more));
    return DX_OK;
}
DXM(DirectPlayLobby3, CreateCustomAddress)(dxif *self, vb_i32 size, void *data, dxif **ret)
{
    (void)self;
    if (size < 0 || (size && !data)) return DXE_INVALIDARG;
    *ret = dp4_newaddr(QByteArray((const char *)data, size));
    return DX_OK;
}
/* the modems of the computer (dx_serial.inc: LINBASIC_DPLAY_MODEMS or dplay-modems.ini, none otherwise); GetModemName
 * from 1 */
DXM(DirectPlayLobby3, GetModemCount)(dxif *self, vb_i32 *count) { (void)self; *count = (vb_i32)dpl_modems().size(); return DX_OK; }
DXM(DirectPlayLobby3, GetModemName)(dxif *self, vb_i32 index, vb_wchar **name)
{
    (void)self;
    std::vector<DpModem> v = dpl_modems();
    if (index < 1 || index > (vb_i32)v.size()) return DXE_INVALIDARG;
    *name = dx_bstr(v[(size_t)index - 1].name);
    return DX_OK;
}
/* the dialog of the modem provider: the number to call (a client) and the modem (dpmodemx.dll's "Modem Connection") */
static bool dp4_dialog_modem7(Dp4 *P, bool answer)
{
    std::vector<DpModem> v = dpl_modems();
    int a = dpl_dialog_auto();
    if (a) {
        if (a == 2 || v.empty() || (!answer && P->lphone.isEmpty())) return false;
        if (!dpl_modem_port(P->lmodem)) P->lmodem = v[0].name;
        return true;
    }
    QDialog d;
    d.setWindowTitle("Modem Connection");
    d.setFixedSize(332, answer ? 120 : 160);
    QLabel *lp = new QLabel("Phone Number", &d); lp->setGeometry(16, 16, 100, 18);
    QLineEdit *ph = new QLineEdit(P->lphone, &d); ph->setGeometry(16, 36, 200, 22);
    if (answer) { lp->hide(); ph->hide(); }
    QLabel *lm = new QLabel("Modem", &d); lm->setGeometry(16, answer ? 16 : 68, 100, 18);
    QStringList names; int sel = 0;
    for (size_t i = 0; i < v.size(); i++) { names << v[i].name; if (!v[i].name.compare(P->lmodem, Qt::CaseInsensitive)) sel = (int)i; }
    QComboBox *cm = dpl_combo(&d, names, sel, 16, answer ? 36 : 88, 200);
    QPushButton *ok = new QPushButton(answer ? "Answer" : "Connect", &d), *cancel = new QPushButton("Cancel", &d);
    ok->setGeometry(240, 16, 75, 23); cancel->setGeometry(240, 46, 75, 23);
    if (!dpl_dialog_run(d, ok, cancel) || v.empty()) return false;
    P->lphone = ph->text().trimmed();
    P->lmodem = cm->currentText();
    return answer || !P->lphone.isEmpty();
}
/* the registered applications */
static QString dp4_store()
{
    QString d = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/linbasic-studio";
    QDir().mkpath(d);
    return d + "/dplay4-applications.ini";
}
static QString dp4_key(const QString &g) { return QString(g).remove('{').remove('}').toUpper(); }
DXM(DirectPlayLobby3, RegisterApplication)(dxif *self, DX_DPAPPLICATIONDESC2 *a)
{
    (void)self;
    if (!a) return DXE_INVALIDARG;
    QByteArray g;
    QString name = d8_rs(a->strApplicationName), gs = d8_rs(a->strGuid);
    if (name.isEmpty() || gs.isEmpty() || !dp4_guidin(gs, g) || d8_guidnull(g)) return DXE_INVALIDARG;
    QSettings st(dp4_store(), QSettings::IniFormat);
    st.beginGroup(dp4_key(dp4_guid(g)));
    st.setValue("name", name); st.setValue("guid", dp4_guid(g));
    st.setValue("file", d8_rs(a->strFilename)); st.setValue("cmd", d8_rs(a->strCommandLine));
    st.setValue("path", d8_rs(a->strPath)); st.setValue("curdir", d8_rs(a->strCurrentDirectory));
    st.setValue("desc", d8_rs(a->strDescription)); st.setValue("launcher", d8_rs(a->strAppLauncherName));
    st.setValue("flags", a->lFlags);
    st.endGroup();
    return DX_OK;
}
DXM(DirectPlayLobby3, UnregisterApplication)(dxif *self, vb_wchar *guidApplication)
{
    (void)self;
    QByteArray g;
    if (!dp4_guidin(dx_str(guidApplication), g)) return DXE_INVALIDARG;
    QSettings st(dp4_store(), QSettings::IniFormat);
    QString k = dp4_key(dp4_guid(g));
    if (!st.childGroups().contains(k)) return DPERR_UNKNOWNAPPLICATION;
    st.remove(k);
    return DX_OK;
}
DXM(DirectPlayLobby3, GetDPEnumLocalApplications)(dxif *self, dxif **retval)
{
    (void)self;
    Dp4EnumApps *e = new Dp4EnumApps;
    QSettings st(dp4_store(), QSettings::IniFormat);
    for (const QString &k : st.childGroups()) {
        st.beginGroup(k);
        e->v.push_back(Dp4EnumApps::E{ st.value("name").toString(), st.value("guid").toString() });
        st.endGroup();
    }
    *retval = dx_new("DirectPlayEnumLocalApplications", e);
    return DX_OK;
}
static Dp4EnumApps::E *dp4_app_at(dxif *self, vb_i32 i)
{
    Dp4EnumApps *e = dx_impl<Dp4EnumApps>(self);
    return e && i >= 1 && i <= (vb_i32)e->v.size() ? &e->v[(size_t)i - 1] : nullptr;
}
DXM(DirectPlayEnumLocalApplications, GetCount)(dxif *self, vb_i32 *count) { Dp4EnumApps *e = dx_impl<Dp4EnumApps>(self); *count = e ? (vb_i32)e->v.size() : 0; return DX_OK; }
DXM(DirectPlayEnumLocalApplications, GetName)(dxif *self, vb_i32 index, vb_wchar **ret) { auto *x = dp4_app_at(self, index); if (!x) return DXE_INVALIDARG; *ret = dx_bstr(x->name); return DX_OK; }
DXM(DirectPlayEnumLocalApplications, GetGuid)(dxif *self, vb_i32 index, vb_wchar **ret) { auto *x = dp4_app_at(self, index); if (!x) return DXE_INVALIDARG; *ret = dx_bstr(x->guid); return DX_OK; }
/* RunApplication: the application of the connection's session (its GUID), started with the link to the lobby */
DXM(DirectPlayLobby3, RunApplication)(dxif *self, dxif *connection, vb_i32 receiveEvent, vb_i32 *applicationId)
{
    Dp4Lobby *L = dp4_lob(self);
    Dp4Conn *c = dp4_conn(connection);
    if (!L || !c) return DXE_INVALIDARG;
    QSettings st(dp4_store(), QSettings::IniFormat);
    QString k = dp4_key(dp4_guid(c->d.app));
    if (!st.childGroups().contains(k)) return DPERR_UNKNOWNAPPLICATION;
    st.beginGroup(k);
    QString file = st.value("file").toString(), path = st.value("path").toString(), cmd = st.value("cmd").toString();
    QString cur = st.value("curdir").toString(), launcher = st.value("launcher").toString();
    st.endGroup();
    if (L->ls == -1) {
        L->ls = lbnet_open(0);
        if (L->ls == -1 || lbnet_bind(L->ls, "127.0.0.1", 0) || lbnet_listen(L->ls)) { lbnet_close(L->ls); L->ls = -1; return DPERR_CANTCREATEPROCESS; }
        char ip[16]; lbnet_name(L->ls, 0, ip, &L->port);
    }
    static vb_i32 next = 0x00D90001;
    auto a = std::make_unique<Dp4LApp>();
    a->id = next++; a->conn = *c; a->event = receiveEvent;
    QString prog = QDir(path).filePath(launcher.isEmpty() ? file : launcher);
    QProcess pr;
    pr.setProgram(prog);
    pr.setArguments(QProcess::splitCommand(cmd));
    if (!cur.isEmpty()) pr.setWorkingDirectory(cur); else if (!path.isEmpty()) pr.setWorkingDirectory(path);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LINBASIC_DP4LOBBY", QString("%1:%2").arg(L->port).arg(a->id));
    pr.setProcessEnvironment(env);
    if (!pr.startDetached()) {
        if (dp4_trace()) fprintf(stderr, "dp4 lobby RunApplication: %s (%s) [%s] in %s: %s\n", prog.toLocal8Bit().constData(),
                                 QFileInfo(prog).exists() ? "exists" : "missing", cmd.toLocal8Bit().constData(),
                                 pr.workingDirectory().toLocal8Bit().constData(), pr.errorString().toLocal8Bit().constData());
        return DPERR_CANTCREATEPROCESS;
    }
    *applicationId = a->id;
    L->apps.push_back(std::move(a));
    return DX_OK;
}
static Dp4LApp *dp4_lapp(Dp4Lobby *L, vb_i32 id)
{
    for (auto &a : L->apps) if (a->id == id) return a.get();
    return nullptr;
}
DXM(DirectPlayLobby3, GetConnectionSettings)(dxif *self, vb_i32 applicationId, dxif **connection)
{
    Dp4Lobby *L = dp4_lob(self);
    if (!L) return DXE_INVALIDARG;
    if (applicationId) {
        Dp4LApp *a = dp4_lapp(L, applicationId);
        if (!a) return DXE_INVALIDARG;
        dp4_pump_all();
        Dp4Conn *c = new Dp4Conn(a->conn);
        *connection = dx_new("DirectPlayLobbyConnection", c);
        return DX_OK;
    }
    if (!dp4_lobbied_link()) return DPERR_NOTLOBBIED;
    Dp4Conn *c = new Dp4Conn(dp4_lobbied().conn);
    *connection = dx_new("DirectPlayLobbyConnection", c);
    dp4_lobbied_sys(DPLSYS_CONNECTIONSETTINGSREAD);
    return DX_OK;
}
DXM(DirectPlayLobby3, SetConnectionSettings)(dxif *self, vb_i32 applicationId, dxif *connection)
{
    Dp4Lobby *L = dp4_lob(self);
    Dp4Conn *c = dp4_conn(connection);
    if (!L || !c) return DXE_INVALIDARG;
    if (!applicationId) {
        Dp4Lobbied &me = dp4_lobbied();
        me.conn = *c; me.has = true;
        if (me.l.s != -1 && !me.l.dead) dp4_lsend(me.l, DP4L_SETTINGS, dp4_conn_bytes(*c));
        dp4_pump_all();
        return DX_OK;
    }
    Dp4LApp *a = dp4_lapp(L, applicationId);
    if (!a) return DXE_INVALIDARG;
    a->conn = *c;
    if (a->linked && !a->gone) dp4_lsend(a->l, DP4L_SETTINGS, dp4_conn_bytes(*c));
    dp4_pump_all();
    return DX_OK;
}
DXM(DirectPlayLobby3, SendLobbyMessage)(dxif *self, vb_i32 flags, vb_i32 applicationId, dxif *msg)
{
    Dp4Lobby *L = dp4_lob(self);
    Dp4Msg *m = dp4_msg(msg);
    if (!L || !m) return DXE_INVALIDARG;
    QByteArray p; d8_le(p, (vb_u32)(flags & ~(DPLMSG_SYSTEM | DPLMSG_STANDARD))); p += m->b;
    if (!applicationId) {
        if (!dp4_lobbied_link()) return DPERR_NOTLOBBIED;
        dp4_lsend(dp4_lobbied().l, DP4L_MSG, p);
    } else {
        Dp4LApp *a = dp4_lapp(L, applicationId);
        if (!a || a->gone) return DXE_INVALIDARG;
        if (!a->linked) dp4_wait(5000, [a]() { return a->linked; });
        if (!a->linked) return DPERR_TIMEOUT;
        dp4_lsend(a->l, DP4L_MSG, p);
    }
    dp4_pump_all();
    return DX_OK;
}
static std::deque<Dp4LMsg> *dp4_lqueue(Dp4Lobby *L, vb_i32 applicationId)
{
    if (!applicationId) return dp4_lobbied_link() ? &dp4_lobbied().q : nullptr;
    Dp4LApp *a = dp4_lapp(L, applicationId);
    return a ? &a->q : nullptr;
}
DXM(DirectPlayLobby3, ReceiveLobbyMessage)(dxif *self, vb_i32 applicationId, vb_i32 *messageFlags, dxif **data)
{
    Dp4Lobby *L = dp4_lob(self);
    if (!L) return DXE_INVALIDARG;
    dp4_pump_all();
    std::deque<Dp4LMsg> *q = dp4_lqueue(L, applicationId);
    if (!q) return applicationId ? DXE_INVALIDARG : DPERR_NOTLOBBIED;
    if (q->empty()) return DPERR_NOMESSAGES;
    *messageFlags = q->front().flags;
    *data = dp4_newmsg(q->front().b);
    q->pop_front();
    return DX_OK;
}
DXM(DirectPlayLobby3, ReceiveLobbyMessageSize)(dxif *self, vb_i32 applicationId, vb_i32 *messageFlags, vb_i32 *dataSize)
{
    Dp4Lobby *L = dp4_lob(self);
    if (!L) return DXE_INVALIDARG;
    dp4_pump_all();
    std::deque<Dp4LMsg> *q = dp4_lqueue(L, applicationId);
    if (!q) return applicationId ? DXE_INVALIDARG : DPERR_NOTLOBBIED;
    if (q->empty()) return DPERR_NOMESSAGES;
    *messageFlags = q->front().flags;
    *dataSize = (vb_i32)q->front().b.size();
    return DX_OK;
}
DXM(DirectPlayLobby3, SetLobbyMessageEvent)(dxif *self, vb_i32 applicationId, vb_i32 receiveEvent)
{
    Dp4Lobby *L = dp4_lob(self);
    if (!L) return DXE_INVALIDARG;
    if (!applicationId) { dp4_lobbied().event = receiveEvent; return DX_OK; }
    Dp4LApp *a = dp4_lapp(L, applicationId);
    if (!a) return DXE_INVALIDARG;
    a->event = receiveEvent;
    return DX_OK;
}
DXM(DirectPlayLobby3, WaitForConnectionSettings)(dxif *self, vb_i32 flags) { (void)self; (void)flags; return DX_OK; }
/* Connect: the program started by a lobby joins or creates the session of its settings */
DXM(DirectPlayLobby3, connect)(dxif *self, vb_i32 flags, dxif **directPlay)
{
    (void)self; (void)flags;
    if (!dp4_lobbied_link()) return DPERR_NOTLOBBIED;
    Dp4Conn c = dp4_lobbied().conn;
    Dp4 *P = new Dp4;
    dxif *dp = dp4_create(P);
    if (!dp) return DXE_OUTOFMEMORY;
    DXHR hr = DX_OK;
    QString sp = dp4_guid(c.sp);
    if (!d8_guidnull(c.sp) && dp4_addr_sp(c.addr).isEmpty()) c.addr = dp4_address(sp.toLatin1().constData(), QByteArray());
    if (!dp4_init_sp(P, dp4_addr_sp(c.addr), &hr)) { dp4_lobbied_sys(DPLSYS_DPLAYCONNECTFAILED); dx_release(dp); return hr; }
    P->initaddr = c.addr;
    P->addrhost = dp4_addr_host(c.addr, &P->addrport);
    Dp4Sd sd; sd.d = c.d;
    if (c.flags & DPLCONNECTION_CREATESESSION) hr = dp4_open(P, &sd, DPOPEN_CREATE);
    else {
        Dp4Found f;
        if (!dp4_found(c.d.inst, &f)) {
            dp4_sockets(P);
            P->enumapp = c.d.app; P->enumpw = c.d.pw; P->enumflags = DPENUMSESSIONS_ALL;
            dp4_enum_send(P);
            QByteArray inst = c.d.inst;
            dp4_wait(5000, [P, inst]() { for (auto &x : P->found) if (x.d.inst == inst) return true; return false; });
        }
        hr = dp4_open(P, &sd, DPOPEN_JOIN);
    }
    if (!hr && P->d.inst.size() == 16) dp4_lobbied().conn.d.inst = P->d.inst;   /* (the instance of the session: in the system messages from now on) */
    dp4_lobbied_sys(hr ? DPLSYS_DPLAYCONNECTFAILED : DPLSYS_DPLAYCONNECTSUCCEEDED);
    if (hr) { dx_release(dp); return hr; }
    *directPlay = dp;
    return DX_OK;
}
