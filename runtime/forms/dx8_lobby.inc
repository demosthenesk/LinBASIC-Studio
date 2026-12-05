/* dx8_lobby.inc - the lobby of DirectPlay 8 (Phase 20.6; part of dx8.inc): DirectPlay8LobbiedApplication and
 * DirectPlay8LobbyClient between programs of LinBASIC on one computer.
 *
 * The programs a lobby can start (RegisterProgram) are kept in a file of their own (the data folder of LinBASIC
 * Studio: dplay8-applications.ini, as dpnet keeps them in the registry); GetCountLocalPrograms / GetLocalProgram list
 * them, with the processes of each program that run (lNumRunning) and those that wait for a lobby (SetAppAvailable:
 * lNumWaiting). ConnectApplication starts the program (or takes one that waits) and the two talk over a connection
 * of TCP on 127.0.0.1: the program's LobbiedApplication finds the lobby client in LINBASIC_DPLOBBY
 * ("port:handle"), RegisterMessageHandler connects and gets Connect with the connection settings before it returns;
 * then Send (Receive), UpdateStatus (SessionStatus), SetConnectionSettings (ConnectionSettings), ReleaseApplication
 * and Close (Disconnect). What dx8vb does with the registry and the errors: VB6 oracle DEV-20 rd56. */

#include <QSettings>
#include <QStandardPaths>
#include <QProcess>
#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#endif
extern "C" { extern const char *vb_project_title; }   /* (core.c: the name of the project) */
#define DPNERR_NOTREGISTERED DPNHR(0x520)
#define DPNERR_TIMEDOUT DPNHR(0x620)
#define DPLCONNECT_LAUNCHNEW 1
#define DPLCONNECT_LAUNCHNOTFOUND 2
enum { D8L_HELLO = 1, D8L_CONNECT, D8L_DATA, D8L_STATUS, D8L_SETTINGS, D8L_BYE };

struct D8LSettings { vb_i32 flags = 0; D8Desc desc; QString player, host, dev; bool set = false; };
static void d8l_put(D8W &w, const D8LSettings &s) { w.i32(s.flags); d8_putdesc(w, s.desc); w.str(s.player).str(s.host).str(s.dev); }
static D8LSettings d8l_get(D8R &r) { D8LSettings s; s.flags = r.i32(); s.desc = d8_getdesc(r); s.player = r.str(); s.host = r.str(); s.dev = r.str(); s.set = true; return s; }
static D8LSettings d8l_in(const DX8_DPL_CONNECTION_SETTINGS *c)
{
    D8LSettings s;
    if (!c) return s;
    s.flags = c->lFlags; s.desc = d8_desc_in(&c->ApplicationDescription);
    s.player = d8_rs(c->PlayerName); s.host = d8_rs(c->AddressSenderUrl); s.dev = d8_rs(c->AddressDeviceUrl);
    s.set = true;
    return s;
}
static void d8l_out(DX8_DPL_CONNECTION_SETTINGS *c, const D8LSettings &s)
{
    c->lSize = 0; c->lFlags = s.flags;
    d8_desc_out(&c->ApplicationDescription, s.desc, true);
    d8_ws(&c->PlayerName, s.player); d8_ws(&c->AddressSenderUrl, s.host); d8_ws(&c->AddressDeviceUrl, s.dev);
}

/* ---------------------------------------------------------------- the programs of the lobby */
static QString d8l_store()
{
    QString d = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/linbasic-studio";
    QDir().mkpath(d);
    return d;
}
struct D8LProg { QString guid, name, cmd, curdir, desc, exe, path, lexe, lpath; };
static std::vector<D8LProg> d8l_progs()
{
    std::vector<D8LProg> v;
    QSettings st(d8l_store() + "/dplay8-applications.ini", QSettings::IniFormat);
    for (const QString &g : st.childGroups()) {
        st.beginGroup(g);
        D8LProg p;
        p.guid = st.value("Guid").toString(); p.name = st.value("ApplicationName").toString();
        p.cmd = st.value("CommandLine").toString(); p.curdir = st.value("CurrentDirectory").toString();
        p.desc = st.value("Description").toString(); p.exe = st.value("ExecutableFilename").toString();
        p.path = st.value("ExecutablePath").toString(); p.lexe = st.value("LauncherFilename").toString();
        p.lpath = st.value("LauncherPath").toString();
        st.endGroup();
        if (!p.guid.isEmpty()) v.push_back(p);
    }
    return v;
}
static QString d8l_key(const QString &g) { QString k = g.toUpper(); k.remove('{').remove('}'); return k; }
/* the processes of a program that run (its executable, without .exe), and those that wait for a lobby */
static vb_i32 d8l_running(const D8LProg &p)
{
    QString want = p.exe;
    if (want.endsWith(".exe", Qt::CaseInsensitive)) want.chop(4);
    vb_i32 n = 0;
#ifndef _WIN32
    for (const QString &pid : QDir("/proc").entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        bool ok; pid.toInt(&ok);
        if (!ok) continue;
        QString exe = QFileInfo(QFile::symLinkTarget("/proc/" + pid + "/exe")).fileName();
        if (exe.endsWith(" (deleted)")) exe.chop(10);
        bool self = pid.toLongLong() == (qint64)QCoreApplication::applicationPid();
        if (self) {                              /* (this program: its App.EXEName too, the name of its project) */
            vb_i32 mk = vb_mark();
            QString en = QString::fromUtf8(vb_stoutf8(vb_app_exename()));
            vb_release(mk);
            QString pn = vb_project_title ? QString::fromUtf8(vb_project_title) : QString();
            if (!en.compare(want, Qt::CaseInsensitive) || !pn.compare(want, Qt::CaseInsensitive)) { n++; continue; }
        }
        if (!exe.isEmpty() && (!exe.compare(want, Qt::CaseInsensitive) || !exe.compare(p.exe, Qt::CaseInsensitive))) n++;
    }
#else
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    DWORD me = GetCurrentProcessId();
    for (BOOL more = Process32FirstW(snap, &pe); more; more = Process32NextW(snap, &pe)) {
        QString exe = QString::fromWCharArray(pe.szExeFile);
        if (exe.endsWith(".exe", Qt::CaseInsensitive)) exe.chop(4);
        if (pe.th32ProcessID == me) {            /* (this program: its App.EXEName too, the name of its project) */
            vb_i32 mk = vb_mark();
            QString en = QString::fromUtf8(vb_stoutf8(vb_app_exename()));
            vb_release(mk);
            QString pn = vb_project_title ? QString::fromUtf8(vb_project_title) : QString();
            if (!en.compare(want, Qt::CaseInsensitive) || !pn.compare(want, Qt::CaseInsensitive)) { n++; continue; }
        }
        if (!exe.isEmpty() && !exe.compare(want, Qt::CaseInsensitive)) n++;
    }
    CloseHandle(snap);
#endif
    return n;
}
#ifdef _WIN32
static bool d8l_alive(DWORD pid)
{
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return false;
    DWORD code = 0; bool alive = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return alive;
}
#endif
static QStringList d8l_waiting(const QString &guid)
{
    QStringList out;
    QDir d(d8l_store() + "/dplay8-waiting");
    for (const QString &f : d.entryList(QStringList() << d8l_key(guid) + "-*", QDir::Files)) {
        QString pid = f.section('-', -1);
#ifndef _WIN32
        if (!QFileInfo::exists("/proc/" + pid)) { d.remove(f); continue; }   /* (one that ended) */
#else
        if (!d8l_alive((DWORD)pid.toULong())) { d.remove(f); continue; }
#endif
        out << d.filePath(f);
    }
    return out;
}

/* ---------------------------------------------------------------- the objects */
struct D8LConn { D8Conn c; vb_i32 h = 0; bool ready = false; D8LSettings cs; };
struct D8Lobby : DxImpl {
    bool client = false;
    vbobj sink = nullptr;
    long long ls = -1;                           /* the lobby client: where the programs it starts connect; a program
                                                    that waits (SetAppAvailable): where a lobby client connects */
    int port = 0;
    QString waitfile;
    std::vector<D8LConn> conns;
    std::vector<D8LProg> listed;                 /* (GetCountLocalPrograms: GetLocalProgram reads it) */
    std::map<vb_i32, D8LSettings> pending;       /* (the lobby client: the settings of a program it started, by handle) */
    vb_i32 nexth = 0x00500001;
    QTimer *tm = nullptr;
    int delivering = 0;
    ~D8Lobby() override;
};
static const char *const D8_LOBBY_IID = "{F794A01F-2A0D-46A8-9CEF-D5678A413BEF}";
static void d8l_tick(D8Lobby *L);
static void d8l_start(D8Lobby *L)
{
    if (L->tm) return;
    L->tm = new QTimer;
    L->tm->setInterval(5);
    QObject::connect(L->tm, &QTimer::timeout, [L]() { d8l_tick(L); });
    L->tm->start();
}
static void d8l_close(D8Lobby *L, bool tell)
{
    for (auto &k : L->conns) {
        if (tell && k.c.s != -1) { D8W w; w.u8(D8L_BYE); d8c_send(k.c, w); d8c_flush(k.c); }
        lbnet_close(k.c.s);
    }
    L->conns.clear();
    lbnet_close(L->ls); L->ls = -1;
    if (!L->waitfile.isEmpty()) { QFile::remove(L->waitfile); L->waitfile.clear(); }
}
D8Lobby::~D8Lobby()
{
    d8l_close(this, true);
    if (tm) { tm->stop(); tm->deleteLater(); tm = nullptr; }
    if (sink) { vbobj s = sink; sink = nullptr; vb_orelease(s); }
}
static D8LConn *d8l_conn(D8Lobby *L, vb_i32 h) { for (auto &k : L->conns) if (k.h == h && k.c.s != -1) return &k; return nullptr; }
/* a message of DirectPlay8LobbyEvent to the program (from the loop, or inside RegisterMessageHandler) */
static void d8l_fire(D8Lobby *L, const char *name, int kind, vb_i32 a, vb_i32 b, const D8LSettings *cs = nullptr, const QByteArray *data = nullptr)
{
    if (!L->sink) return;
    vb_i32 mk = vb_mark();
    vbvar av[3];
    int n = 0;
    if (kind == 1) {                             /* Connect */
        D8Rec r("DPL_MESSAGE_CONNECT");
        r.l("ConnectId", a);
        if (cs) {
            r.l("dplMsgCon.lFlags", cs->flags); r.desc("dplMsgCon.ApplicationDescription", cs->desc);
            r.s("dplMsgCon.PlayerName", cs->player); r.s("dplMsgCon.AddressSenderUrl", cs->host); r.s("dplMsgCon.AddressDeviceUrl", cs->dev);
        }
        av[n++] = r.var(); av[n++] = vb_v_bool(0);
    } else if (kind == 2) {                      /* Receive */
        D8Rec r("DPL_MESSAGE_RECEIVE");
        r.l("Sender", a); if (data) { r.bytes("Buffer", *data); r.l("lBufferSize", (vb_i32)data->size()); }
        av[n++] = r.var(); av[n++] = vb_v_bool(0);
    } else if (kind == 3) {                      /* ConnectionSettings */
        D8Rec r("DPL_MESSAGE_CONNECTION_SETTINGS");
        r.l("hSender", a);
        if (cs) {
            r.l("dplConnectionSettings.lFlags", cs->flags); r.desc("dplConnectionSettings.ApplicationDescription", cs->desc);
            r.s("dplConnectionSettings.PlayerName", cs->player); r.s("dplConnectionSettings.AddressSenderUrl", cs->host);
            r.s("dplConnectionSettings.AddressDeviceUrl", cs->dev);
        }
        av[n++] = r.var();
    } else { av[n++] = vb_v_l(a); av[n++] = vb_v_l(b); }   /* Disconnect (id, reason), SessionStatus (status, handle) */
    for (int i = 0; i < n; i++) { vbvar t = av[i]; av[i] = vb_v_empty(); vb_vset(&av[i], t); }
    L->delivering++;
    d8_event_call(L->sink, D8_LOBBY_IID, name, n, av);
    L->delivering--;
    for (int i = 0; i < n; i++) vb_vfree(&av[i]);
    vb_release(mk);
}
/* the frames of a connection: what the other side sent */
static void d8l_frame(D8Lobby *L, D8LConn &k, const QByteArray &f)
{
    D8R r(f);
    int t = r.u8();
    switch (t) {
    case D8L_HELLO: {                            /* (the lobby client: a program it started, with its handle; 0: one that
                                                    waited, on the connection the lobby client made to it) */
        vb_i32 h = r.i32();
        if (r.bad) return;
        if (h) {
            k.h = h;
            auto it = L->pending.find(h);
            if (it != L->pending.end()) { k.cs = it->second; L->pending.erase(it); }
        } else if (!k.h) k.h = L->nexth++;
        k.ready = true;
        D8W w; w.u8(D8L_CONNECT).i32(k.h); d8l_put(w, k.cs);
        d8c_send(k.c, w);
        break;
    }
    case D8L_CONNECT: {                          /* (the program: the lobby client's settings) */
        vb_i32 h = r.i32();
        D8LSettings cs = d8l_get(r);
        if (r.bad) return;
        k.h = h; k.ready = true; k.cs = cs;
        d8l_fire(L, "connect", 1, h, 0, &cs);
        break;
    }
    case D8L_DATA: { QByteArray d = r.bytes(); if (!r.bad) d8l_fire(L, "receive", 2, k.h, 0, nullptr, &d); break; }
    case D8L_STATUS: { vb_i32 st = r.i32(); if (!r.bad) d8l_fire(L, "sessionstatus", 0, st, k.h); break; }
    case D8L_SETTINGS: {
        D8LSettings cs = d8l_get(r);
        if (r.bad) return;
        k.cs = cs;
        d8l_fire(L, "connectionsettings", 3, k.h, 0, &cs);
        break;
    }
    case D8L_BYE: k.c.dead = true; break;
    default: break;
    }
}
static void d8l_io(D8Lobby *L)
{
    for (;;) {                                   /* (a program that waits: a lobby client connects) */
        long long s = L->ls == -1 ? -1 : lbnet_accept(L->ls);
        if (s == -1) break;
        D8LConn k; k.c.s = s;
        L->conns.push_back(k);
        if (!L->client) { D8W w; w.u8(D8L_HELLO).i32(0); d8c_send(L->conns.back().c, w); }
    }
    for (size_t i = 0; i < L->conns.size(); i++) {
        if (L->conns[i].c.s == -1) continue;
        std::vector<QByteArray> fr;
        bool alive = d8c_read(L->conns[i].c, fr);
        for (auto &f : fr) d8l_frame(L, L->conns[i], f);
        d8c_flush(L->conns[i].c);
        if (!alive || L->conns[i].c.dead) {
            vb_i32 h = L->conns[i].h;
            bool was = L->conns[i].ready;
            lbnet_close(L->conns[i].c.s); L->conns[i].c.s = -1;
            if (was) d8l_fire(L, "disconnect", 0, h, 0);
        }
    }
    L->conns.erase(std::remove_if(L->conns.begin(), L->conns.end(), [](const D8LConn &k) { return k.c.s == -1; }), L->conns.end());
}
static void d8l_tick(D8Lobby *L) { if (!L->delivering) d8l_io(L); }
static D8Lobby *d8_lobby(dxif *p) { return dx_impl<D8Lobby>(p); }
#define DPLOBBY(self) D8Lobby *L = d8_lobby(self); if (!L) return DXE_INVALIDARG

DXM8(IDirectX8, DirectPlayLobbiedApplicationCreate)(dxif *self, dxif **ret)
{ (void)self; *ret = dx8_new("DirectPlay8LobbiedApplication", new D8Lobby); return *ret ? DX_OK : DXE_OUTOFMEMORY; }
DXM8(IDirectX8, DirectPlayLobbyClientCreate)(dxif *self, dxif **ret)
{ (void)self; D8Lobby *L = new D8Lobby; L->client = true; *ret = dx8_new("DirectPlay8LobbyClient", L); return *ret ? DX_OK : DXE_OUTOFMEMORY; }

/* ---------------------------------------------------------------- DirectPlay8LobbiedApplication */
DXM8(DirectPlay8LobbiedApplication, RegisterMessageHandler)(dxif *self, dxif *ev, vb_i32 *h)
{
    DPLOBBY(self);
    if (L->sink) return DPNERR_ALREADYINITIALIZED;
    if (ev && ev->owner) { vb_oaddref(ev->owner); L->sink = ev->owner; }
    if (h) *h = 0;
    d8l_start(L);
    /* started by a lobby client: connect to it, its settings come as Connect before this returns (the handle) */
    QString env = QString::fromLatin1(qgetenv("LINBASIC_DPLOBBY"));
    int port = env.section(':', 0, 0).toInt();
    vb_i32 hh = (vb_i32)env.section(':', 1, 1).toLongLong();
    if (port <= 0) return DX_OK;
    long long s = lbnet_open(0);
    if (s == -1) return DX_OK;
    lbnet_connect(s, "127.0.0.1", port);
    D8LConn k; k.c.s = s; k.c.connecting = true;
    L->conns.push_back(k);
    qint64 end = d8_now() + 3000;
    bool hello = false;
    while (d8_now() < end) {
        D8LConn &c = L->conns.back();
        if (c.c.s == -1) break;
        if (c.c.connecting) {
            int rd, wr, ex;
            lbnet_poll(c.c.s, &rd, &wr, &ex);
            if (ex) break;
            if (wr) c.c.connecting = false;
        }
        if (!c.c.connecting && !hello) { D8W w; w.u8(D8L_HELLO).i32(hh); d8c_send(c.c, w); hello = true; }
        d8l_io(L);
        if (!L->conns.empty() && L->conns.back().ready) { if (h) *h = L->conns.back().h; break; }
        QThread::msleep(2);
    }
    return DX_OK;
}
DXM8(DirectPlay8LobbiedApplication, UnRegisterMessageHandler)(dxif *self)
{
    DPLOBBY(self);
    if (L->sink) { vbobj s = L->sink; L->sink = nullptr; vb_orelease(s); }
    return DX_OK;
}
DXM8(DirectPlay8LobbiedApplication, RegisterProgram)(dxif *self, DX8_DPL_PROGRAM_DESC *d, vb_i32 f)
{
    (void)self; (void)f;
    if (!d) return DXE_INVALIDARG;
    QString g = d8_guidstr(d8_rs(d->guidApplication)), exe = d8_rs(d->ExecutableFilename), name = d8_rs(d->ApplicationName);
    if (g.isEmpty() || exe.isEmpty() || name.isEmpty()) return DXE_INVALIDARG;   /* (rd56: no executable, error 5) */
    QSettings st(d8l_store() + "/dplay8-applications.ini", QSettings::IniFormat);
    st.beginGroup(d8l_key(g));
    st.setValue("Guid", g); st.setValue("ApplicationName", name);
    st.setValue("CommandLine", d8_rs(d->CommandLine)); st.setValue("CurrentDirectory", d8_rs(d->CurrentDirectory));
    st.setValue("Description", d8_rs(d->Description)); st.setValue("ExecutableFilename", exe);
    st.setValue("ExecutablePath", d8_rs(d->ExecutablePath)); st.setValue("LauncherFilename", d8_rs(d->LauncherFilename));
    st.setValue("LauncherPath", d8_rs(d->LauncherPath));
    st.endGroup();
    return DX_OK;
}
DXM8(DirectPlay8LobbiedApplication, UnRegisterProgram)(dxif *self, vb_wchar *guid, vb_i32 f)
{
    (void)self; (void)f;
    QSettings st(d8l_store() + "/dplay8-applications.ini", QSettings::IniFormat);
    QString k = d8l_key(dx_str(guid));
    if (!st.childGroups().contains(k)) return DPNERR_NOTREGISTERED;   /* (rd56) */
    st.remove(k);
    return DX_OK;
}
static DXHR d8l_send(D8Lobby *L, vb_i32 t, vbvar *b, vb_i32 n)
{
    D8LConn *k = d8l_conn(L, t);
    if (!k) return DPNERR_INVALIDHANDLE;
    QByteArray d;
    if (b && (b->vt & VT_ARRAY) && b->u.a && b->u.a->data) {
        vb_i32 all = b->u.a->n * b->u.a->esz;
        d = QByteArray(b->u.a->data, n >= 0 && n < all ? n : all);
    }
    D8W w; w.u8(D8L_DATA).bytes(d);
    d8c_send(k->c, w);
    return DX_OK;
}
DXM8(DirectPlay8LobbiedApplication, Send)(dxif *self, vb_i32 t, vbvar *b, vb_i32 n, vb_i32 f) { (void)f; DPLOBBY(self); return d8l_send(L, t, b, n); }
/* a program that waits for a lobby client (lNumWaiting; ConnectApplication with DPLCONNECT_LAUNCHNOTFOUND takes it) */
DXM8(DirectPlay8LobbiedApplication, SetAppAvailable)(dxif *self, vb_i16 avail, vb_i32 f)
{
    (void)f; DPLOBBY(self);
    if (!avail) { if (!L->waitfile.isEmpty()) { QFile::remove(L->waitfile); L->waitfile.clear(); } return DX_OK; }
    if (L->ls == -1) {
        long long ls = lbnet_open(0);
        if (ls == -1) return DX_OK;
        if (lbnet_bind(ls, "127.0.0.1", 0) || lbnet_listen(ls)) { lbnet_close(ls); return DX_OK; }
        char ip[16]; int pt = 0;
        lbnet_name(ls, 0, ip, &pt);
        L->ls = ls; L->port = pt;
    }
    QString guid = QFileInfo(QCoreApplication::applicationFilePath()).fileName();
    for (const D8LProg &p : d8l_progs()) {       /* (the program it is: by its executable) */
        QString e = p.exe; if (e.endsWith(".exe", Qt::CaseInsensitive)) e.chop(4);
        if (!e.compare(guid, Qt::CaseInsensitive) || !p.exe.compare(guid, Qt::CaseInsensitive)) {
            QDir().mkpath(d8l_store() + "/dplay8-waiting");
            L->waitfile = d8l_store() + "/dplay8-waiting/" + d8l_key(p.guid) + "-" + QString::number(QCoreApplication::applicationPid());
            QFile w(L->waitfile);
            if (w.open(QIODevice::WriteOnly)) w.write(QByteArray::number(L->port));
            break;
        }
    }
    d8l_start(L);
    return DX_OK;
}
DXM8(DirectPlay8LobbiedApplication, UpdateStatus)(dxif *self, vb_i32 c, vb_i32 st)
{
    DPLOBBY(self);
    D8LConn *k = d8l_conn(L, c);
    if (!k) return DPNERR_INVALIDHANDLE;
    D8W w; w.u8(D8L_STATUS).i32(st);
    d8c_send(k->c, w);
    return DX_OK;
}
DXM8(DirectPlay8LobbiedApplication, Close)(dxif *self)
{
    DPLOBBY(self);
    d8l_close(L, true);
    if (L->sink) { vbobj s = L->sink; L->sink = nullptr; vb_orelease(s); }
    return DX_OK;
}
static DXHR d8l_getcs(D8Lobby *L, vb_i32 c, DX8_DPL_CONNECTION_SETTINGS *s)
{
    D8LConn *k = d8l_conn(L, c);
    if (!k || !k->cs.set) return DPNERR_INVALIDHANDLE;
    d8l_out(s, k->cs);
    return DX_OK;
}
static DXHR d8l_setcs(D8Lobby *L, vb_i32 c, DX8_DPL_CONNECTION_SETTINGS *s, dxif *host, dxif *dev)
{
    D8LConn *k = d8l_conn(L, c);
    if (!k) return DPNERR_INVALIDHANDLE;
    D8LSettings cs = d8l_in(s);
    if (D8Addr *a = d8_addr(host)) cs.host = d8_url(a);
    if (D8Addr *a = d8_addr(dev)) cs.dev = d8_url(a);
    k->cs = cs;
    D8W w; w.u8(D8L_SETTINGS); d8l_put(w, cs);
    d8c_send(k->c, w);
    return DX_OK;
}
DXM8(DirectPlay8LobbiedApplication, GetConnectionSettings)(dxif *self, vb_i32 c, vb_i32 f, DX8_DPL_CONNECTION_SETTINGS *s) { (void)f; DPLOBBY(self); return d8l_getcs(L, c, s); }
DXM8(DirectPlay8LobbiedApplication, SetConnectionSettings)(dxif *self, vb_i32 c, vb_i32 f, DX8_DPL_CONNECTION_SETTINGS *s, dxif *h, dxif *d)
{ (void)f; DPLOBBY(self); return d8l_setcs(L, c, s, h, d); }

/* ---------------------------------------------------------------- DirectPlay8LobbyClient */
DXM8(DirectPlay8LobbyClient, RegisterMessageHandler)(dxif *self, dxif *ev)
{
    DPLOBBY(self);
    if (L->sink) return DPNERR_ALREADYINITIALIZED;
    if (ev && ev->owner) { vb_oaddref(ev->owner); L->sink = ev->owner; }
    d8l_start(L);
    return DX_OK;
}
DXM8(DirectPlay8LobbyClient, UnRegisterMessageHandler)(dxif *self)
{
    DPLOBBY(self);
    if (L->sink) { vbobj s = L->sink; L->sink = nullptr; vb_orelease(s); }
    return DX_OK;
}
/* the programs registered (of one application: its GUID, or all with ""): none of the GUID, DPNERR_DOESNOTEXIST (rd56) */
DXM8(DirectPlay8LobbyClient, GetCountLocalPrograms)(dxif *self, vb_wchar *guid, vb_i32 *n)
{
    DPLOBBY(self);
    QString g = dx_str(guid);
    L->listed.clear();
    for (const D8LProg &p : d8l_progs()) if (g.isEmpty() || !d8l_key(p.guid).compare(d8l_key(g))) L->listed.push_back(p);
    *n = (vb_i32)L->listed.size();
    if (!g.isEmpty() && L->listed.empty()) return DPNERR_DOESNOTEXIST;
    return DX_OK;
}
DXM8(DirectPlay8LobbyClient, GetLocalProgram)(dxif *self, vb_i32 i, DX8_DPL_APPLICATION_INFO *a)
{
    DPLOBBY(self);
    if (i < 1 || i > (vb_i32)L->listed.size()) return DXE_INVALIDARG;   /* (from 1: rd56) */
    const D8LProg &p = L->listed[(size_t)i - 1];
    d8_ws(&a->guidApplication, p.guid); d8_ws(&a->ApplicationName, p.name);
    a->lNumRunning = d8l_running(p); a->lNumWaiting = (vb_i32)d8l_waiting(p.guid).size(); a->lFlags = 0;
    return DX_OK;
}
/* start the program (or take one that waits) and connect to it: the handle of the connection */
DXM8(DirectPlay8LobbyClient, ConnectApplication)(dxif *self, DX8_DPL_CONNECT_INFO *ci, vb_i32 timeout, vb_i32 flags, vb_i32 *h)
{
    DPLOBBY(self);
    if (h) *h = 0;
    if (!ci) return DXE_INVALIDARG;
    QString g = d8_rs(ci->guidApplication);
    const D8LProg *prog = nullptr;
    std::vector<D8LProg> all = d8l_progs();
    for (const D8LProg &p : all) if (!d8l_key(p.guid).compare(d8l_key(g))) prog = &p;
    if (!prog) return DPNERR_DOESNOTEXIST;
    d8l_start(L);
    D8LConn k;
    k.cs = d8l_in(&ci->ConnectionSettings);
    k.h = L->nexth++;
    QStringList waiting = (ci->lFlags & DPLCONNECT_LAUNCHNEW) ? QStringList() : d8l_waiting(prog->guid);
    if (!waiting.isEmpty()) {                    /* a program that waits */
        QFile wf(waiting[0]);
        int port = wf.open(QIODevice::ReadOnly) ? wf.readAll().trimmed().toInt() : 0;
        wf.close();
        QFile::remove(waiting[0]);
        long long s = port > 0 ? lbnet_open(0) : -1;
        if (s == -1) return DPNERR_DOESNOTEXIST;
        lbnet_connect(s, "127.0.0.1", port);
        k.c.s = s;
        L->conns.push_back(k);                   /* (the program says HELLO 0 on it) */
    } else {
        if (L->ls == -1) {
            long long ls = lbnet_open(0);
            if (ls == -1 || lbnet_bind(ls, "127.0.0.1", 0) || lbnet_listen(ls)) { lbnet_close(ls); return DPNERR_DOESNOTEXIST; }
            char ip[16]; int pt = 0;
            lbnet_name(ls, 0, ip, &pt);
            L->ls = ls; L->port = pt;
        }
        QString exe = QDir(prog->path).filePath(prog->exe);
        if (!QFileInfo::exists(exe) && exe.endsWith(".exe", Qt::CaseInsensitive)) exe.chop(4);   /* (a program of LinBASIC: no .exe) */
        if (!QFileInfo::exists(exe)) return DPNERR_DOESNOTEXIST;
        QProcess pr;
        pr.setProgram(exe);
        pr.setArguments(QProcess::splitCommand(prog->cmd));
        pr.setWorkingDirectory(prog->curdir.isEmpty() ? prog->path : prog->curdir);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("LINBASIC_DPLOBBY", QString("%1:%2").arg(L->port).arg(k.h));
        pr.setProcessEnvironment(env);
        if (!pr.startDetached()) return DPNERR_DOESNOTEXIST;
        L->pending[k.h] = k.cs;                  /* (its connection: when the program says HELLO with the handle) */
    }
    vb_i32 want = k.h;
    qint64 end = d8_now() + (timeout > 0 ? timeout : 60000);
    while (d8_now() < end) {                     /* the program connects, then it has the settings */
        d8l_io(L);
        for (auto &c : L->conns) if (c.ready && c.h == want) { if (h) *h = want; return DX_OK; }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QThread::msleep(2);
    }
    L->pending.erase(want);
    L->conns.erase(std::remove_if(L->conns.begin(), L->conns.end(), [want](const D8LConn &c) { return c.h == want && !c.ready; }), L->conns.end());
    return DPNERR_TIMEDOUT;
}
DXM8(DirectPlay8LobbyClient, Send)(dxif *self, vb_i32 t, vbvar *b, vb_i32 n, vb_i32 f) { (void)f; DPLOBBY(self); return d8l_send(L, t, b, n); }
DXM8(DirectPlay8LobbyClient, ReleaseApplication)(dxif *self, vb_i32 a)
{
    DPLOBBY(self);
    D8LConn *k = d8l_conn(L, a);
    if (!k) return DPNERR_INVALIDHANDLE;
    D8W w; w.u8(D8L_BYE);
    d8c_send(k->c, w); d8c_flush(k->c);
    lbnet_close(k->c.s); k->c.s = -1;
    L->conns.erase(std::remove_if(L->conns.begin(), L->conns.end(), [](const D8LConn &c) { return c.c.s == -1; }), L->conns.end());
    return DX_OK;
}
DXM8(DirectPlay8LobbyClient, Close)(dxif *self)
{
    DPLOBBY(self);
    d8l_close(L, true);
    if (L->sink) { vbobj s = L->sink; L->sink = nullptr; vb_orelease(s); }
    return DX_OK;
}
DXM8(DirectPlay8LobbyClient, GetConnectionSettings)(dxif *self, vb_i32 c, vb_i32 f, DX8_DPL_CONNECTION_SETTINGS *s) { (void)f; DPLOBBY(self); return d8l_getcs(L, c, s); }
DXM8(DirectPlay8LobbyClient, SetConnectionSettings)(dxif *self, vb_i32 c, vb_i32 f, DX8_DPL_CONNECTION_SETTINGS *s, dxif *h, dxif *d)
{ (void)f; DPLOBBY(self); return d8l_setcs(L, c, s, h, d); }
