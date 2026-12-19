/* dx_serial.inc - the serial and modem service providers of DirectPlay (Phase 55; part of dx8.inc, before
 * dx8_play.inc): a line of the computer - a serial port of runtime/serial.c (Linux: /dev/ttyS*, ttyUSB*, a pty given
 * by VBRT_COMn; Windows: COMn), and over it, for the modem, the AT commands of a Hayes modem (dial, wait for a call and
 * answer, hang up) - and the frames Microsoft's service providers put on the line, so that a LinBASIC program and a
 * VB6 program on Microsoft's DirectPlay play together over a null modem cable or over a telephone line:
 *   DirectPlay 4 (dpmodemx.dll): 0xAD 0x2B, the length of the frame (a WORD, all of it), the CRC-16 of the message,
 *     the CRC-16 of the 6 bytes before it, then the message of DirectPlay ("play" ... or the ids of a player's message)
 *   DirectPlay 8 (dpnmodem.dll, in dpnet.dll since Windows Vista): 0xCC, the kind (0x60 | n an enumeration query,
 *     0x20 | n its answer, 0x40 the frames of the session), the length of the payload (a WORD), the CRC-16 of the
 *     payload, the CRC-16 of the 6 bytes before it, then the payload
 * (CRC-16/ARC: the polynomial 0x8005 reflected, 0 to start with; the bytes of VB6 oracles over the serial ports of the
 * VMs, VB-TESTS/DEV-55). The settings dialogs of the two service providers, as on Windows, when the address is not
 * complete or the port cannot be opened; LINBASIC_DPLAY_DIALOG=ok|cancel answers them without a window.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QDialog>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFile>
#include <QStandardPaths>

extern "C" int lbser_exists(int n);
extern "C" void lbser_setup(long long h, int in, int out);

/* ---------------------------------------------------------------- CRC-16/ARC */
static quint16 dpl_crc16(const char *p, int n)
{
    static quint16 t[256];
    static bool made = false;
    if (!made) {
        for (int i = 0; i < 256; i++) {
            quint16 c = (quint16)i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? (quint16)((c >> 1) ^ 0xA001) : (quint16)(c >> 1);
            t[i] = c;
        }
        made = true;
    }
    quint16 c = 0;
    for (int i = 0; i < n; i++) c = (quint16)((c >> 8) ^ t[(c ^ (uchar)p[i]) & 0xFF]);
    return c;
}
static void dpl_le16(QByteArray &b, int v) { b.append((char)(v & 255)); b.append((char)((v >> 8) & 255)); }
static int dpl_rd16(const QByteArray &b, int at) { return at + 2 <= b.size() ? (uchar)b[at] | (uchar)b[at + 1] << 8 : 0; }

/* the frames of DirectPlay 4 (sig 0xAD, the second byte 0x2B, the length counts the 8 bytes) and DirectPlay 8 (sig 0xCC,
   the second byte the kind, the length counts the payload) */
static QByteArray dpl_frame(bool dx8, int kind, const QByteArray &body)
{
    QByteArray h;
    h.append((char)(dx8 ? 0xCC : 0xAD));
    h.append((char)(dx8 ? kind : 0x2B));
    dpl_le16(h, dx8 ? (int)body.size() : (int)body.size() + 8);
    dpl_le16(h, dpl_crc16(body.constData(), (int)body.size()));
    dpl_le16(h, dpl_crc16(h.constData(), 6));
    return h + body;
}
/* the next whole frame of in (bytes that are not one skipped, as Microsoft's providers skip them); false: wait for more */
static bool dpl_take(QByteArray &in, bool dx8, int *kind, QByteArray *body)
{
    const uchar sig = dx8 ? 0xCC : 0xAD;
    for (;;) {
        int i = 0;
        while (i < in.size() && (uchar)in[i] != sig) i++;
        if (i) in.remove(0, i);
        if (in.size() < 8) return false;
        bool ok = dpl_rd16(in, 6) == dpl_crc16(in.constData(), 6) && (dx8 || (uchar)in[1] == 0x2B);
        int n = dpl_rd16(in, 2), total = dx8 ? n + 8 : n;
        if (ok && !dx8 && n <= 8) ok = false;
        if (!ok) { in.remove(0, 1); continue; }
        if (in.size() < total) return false;
        QByteArray b = in.mid(8, total - 8);
        if (dpl_rd16(in, 4) != dpl_crc16(b.constData(), (int)b.size())) { in.remove(0, 1); continue; }
        *kind = (uchar)in[1];
        *body = b;
        in.remove(0, total);
        return true;
    }
}

/* ---------------------------------------------------------------- the line: a serial port, a modem on it */
enum { DPL_STOP1 = 0, DPL_STOP15 = 1, DPL_STOP2 = 2 };                  /* (DX7's ONESTOPBIT ...) */
enum { DPL_NOPARITY = 0, DPL_ODD = 1, DPL_EVEN = 2, DPL_MARK = 3, DPL_SPACE = 4 };   /* (NOPARITY ... of Windows) */
enum { DPL_NOFLOW = 0, DPL_XONXOFF = 1, DPL_RTS = 2, DPL_DTR = 3, DPL_RTSDTR = 4 };  /* (DPCPA_*FLOW) */
struct DpLineCfg { int port = 1, baud = 57600, stop = DPL_STOP1, parity = DPL_NOPARITY, flow = DPL_RTSDTR; };
enum { DPL_CLOSED, DPL_OPEN, DPL_INIT, DPL_DIAL, DPL_WAITCALL, DPL_ANSWER, DPL_CONNECTED, DPL_FAILED, DPL_HANGUP };
struct DpLine {
    long long h = -1;
    DpLineCfg cfg;
    bool modem = false;
    int st = DPL_CLOSED;
    QString phone, result;                       /* (the modem: the number dialled, its last answer) */
    QByteArray in, at;                           /* the bytes of the session; the lines of the modem's answers */
    qint64 due = 0;                              /* (the modem: when the step it waits for fails) */
    bool answer = false;
    int step = 0;                                /* (the modem: the first commands, one after the other) */
    int speed = 0;                               /* (the modem: the speed of CONNECT) */
};
static int dpl_tracelevel() { static int t = -1; if (t < 0) { const char *e = getenv("LINBASIC_DPLAY_SERIAL_TRACE"); t = e ? atoi(e) ? atoi(e) : 1 : 0; } return t; }
static qint64 dpl_now() { return (qint64)(vb_u32)dx_ticks(); }
static bool dpl_port_ok(int n) { return n >= 1 && n <= 256 && lbser_exists(n); }
static bool dpl_open(DpLine *L, const DpLineCfg &c)
{
    if (L->h != -1) return true;
    long long h = -1;
    if (c.port < 1 || lbser_open(c.port, &h)) return false;
    static const char par[] = { 'N', 'O', 'E', 'M', 'S' };
    /* (the flow control: XON/XOFF, or the RTS/CTS lines for RTS and RTS/DTR; DTR/DSR alone the port does not do) */
    int hs = c.flow == DPL_XONXOFF ? 1 : (c.flow == DPL_RTS || c.flow == DPL_RTSDTR) ? 2 : 0;
    lbser_config(h, c.baud > 0 ? c.baud : 57600, par[c.parity >= 0 && c.parity <= 4 ? c.parity : 0], 8,
                 c.stop == DPL_STOP2 ? 2.0 : c.stop == DPL_STOP15 ? 1.5 : 1.0, hs);
    lbser_setup(h, 1 << 17, 1 << 17);            /* (Windows: what comes while a long frame is written is kept) */
    lbser_lines(h, 1, 1);
    lbser_flush(h, 1, 0);
    L->h = h; L->cfg = c; L->st = L->modem ? DPL_INIT : DPL_OPEN; L->in.clear(); L->at.clear();
    if (dpl_tracelevel()) fprintf(stderr, "dpline %p open COM%d %d\n", (void *)L, c.port, c.baud);
    return true;
}
static void dpl_write(DpLine *L, const QByteArray &b)
{
    if (L->h == -1 || b.isEmpty()) return;
    if (dpl_tracelevel() > 1) fprintf(stderr, "dpline %p -> %s\n", (void *)L, b.left(96).toHex(' ').constData());
    lbser_write(L->h, b.constData(), (int)b.size());
}
static void dpl_close(DpLine *L)
{
    if (L->h == -1) { L->st = DPL_CLOSED; return; }
    if (L->modem && (L->st == DPL_CONNECTED || L->st == DPL_DIAL || L->st == DPL_ANSWER)) {
        /* hang up: the escape (a second of quiet around +++), ATH, and DTR down */
        QThread::msleep(1100);
        dpl_write(L, "+++");
        QThread::msleep(1100);
        dpl_write(L, "ATH\r");
        QThread::msleep(200);
    }
    lbser_lines(L->h, 0, 0);
    lbser_close(L->h);
    L->h = -1; L->st = DPL_CLOSED; L->in.clear(); L->at.clear();
}
/* the modem's lines of answer (OK, CONNECT ..., RING, NO CARRIER, BUSY, NO DIALTONE, NO ANSWER, ERROR) */
static void dpl_modem_line(DpLine *L, const QString &s)
{
    if (dpl_tracelevel()) fprintf(stderr, "dpline %p modem: %s\n", (void *)L, s.toLatin1().constData());
    L->result = s;
    if (s.startsWith("CONNECT")) {
        if (L->st == DPL_DIAL || L->st == DPL_ANSWER) {
            L->st = DPL_CONNECTED; L->due = 0;
            L->speed = s.mid(7).trimmed().section(' ', 0, 0).section('/', 0, 0).toInt();
            if (L->speed <= 0) L->speed = L->cfg.baud;
        }
        return;
    }
    if (s == "RING") {
        if (L->st == DPL_WAITCALL) { dpl_write(L, "ATA\r"); L->st = DPL_ANSWER; L->due = dpl_now() + 60000; }
        return;
    }
    if (s == "OK") {
        static const char *const init[] = { "AT\r", "ATE0V1\r", "AT\r", "ATS0=0\r" };   /* (as Windows' modem driver) */
        if (L->st == DPL_INIT && ++L->step < 4) { dpl_write(L, init[L->step]); L->due = dpl_now() + 5000; return; }
        if (L->st == DPL_INIT) {
            if (L->answer) { L->st = DPL_WAITCALL; L->due = 0; }
            else { dpl_write(L, ("ATDT" + L->phone + "\r").toLatin1()); L->st = DPL_DIAL; L->due = dpl_now() + 60000; }
        }
        return;
    }
    if (s == "NO CARRIER" || s == "BUSY" || s == "NO DIALTONE" || s == "NO ANSWER" || s == "ERROR" || s == "NO DIAL TONE") {
        if (L->st == DPL_CONNECTED) L->st = DPL_HANGUP;
        else if (L->st != DPL_WAITCALL) L->st = DPL_FAILED;
    }
}
/* reads what came (the session's bytes to in; the modem's words before CONNECT) and runs the modem's steps */
static void dpl_pump(DpLine *L)
{
    if (L->h == -1) return;
    char buf[8192];
    for (int k = 0; k < 64; k++) {
        int n = lbser_read(L->h, buf, (int)sizeof buf);
        if (n <= 0) break;
        if (dpl_tracelevel() > 1) fprintf(stderr, "dpline %p <- %s\n", (void *)L, QByteArray(buf, std::min(n, 96)).toHex(' ').constData());
        if (!L->modem || L->st == DPL_CONNECTED) { L->in.append(buf, n); continue; }
        for (int i = 0; i < n; i++) {
            char c = buf[i];
            if (L->st == DPL_CONNECTED) { L->in.append(buf + i, n - i); break; }
            if (c == '\r' || c == '\n') {
                QString s = QString::fromLatin1(L->at).trimmed();
                L->at.clear();
                if (!s.isEmpty() && !s.startsWith("AT", Qt::CaseInsensitive)) dpl_modem_line(L, s);   /* (an echo: not an answer) */
            } else L->at.append(c);
        }
    }
    if (L->modem && L->due && dpl_now() > L->due && (L->st == DPL_INIT || L->st == DPL_DIAL || L->st == DPL_ANSWER)) {
        L->st = DPL_FAILED; L->due = 0;
    }
}
/* the modem: the first commands, then the number dialled (dial) or the next call waited for (answer) */
static void dpl_modem_start(DpLine *L, bool answer, const QString &phone)
{
    L->answer = answer; L->phone = phone; L->st = DPL_INIT; L->due = dpl_now() + 5000; L->step = 0; L->speed = 0;
    dpl_write(L, "AT\r");
}

/* ---------------------------------------------------------------- the modems of the computer
 * LINBASIC_DPLAY_MODEMS="name=n;name=n" (n: the CommPort the modem is on), otherwise the lines name=n of
 * dplay-modems.ini in LinBASIC Studio's data folder (~/.local/share/linbasic-studio, %LOCALAPPDATA%\linbasic-studio);
 * none: no modems (as a computer of Windows without modems) */
struct DpModem { QString name; int port; };
static std::vector<DpModem> dpl_modems()
{
    std::vector<DpModem> v;
    QStringList items;
    const char *e = getenv("LINBASIC_DPLAY_MODEMS");
    if (e) items = QString::fromUtf8(e).split(';', Qt::SkipEmptyParts);
    else {
        QFile f(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/linbasic-studio/dplay-modems.ini");
        if (f.open(QIODevice::ReadOnly)) items = QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts);
    }
    for (const QString &it0 : items) {
        QString it = it0.trimmed();
        int eq = it.lastIndexOf('=');
        if (eq > 0 && !it.startsWith(';') && !it.startsWith('[')) v.push_back(DpModem{ it.left(eq).trimmed(), it.mid(eq + 1).trimmed().toInt() });
    }
    return v;
}
static int dpl_modem_port(const QString &name)
{
    std::vector<DpModem> v = dpl_modems();
    for (auto &m : v) if (!m.name.compare(name, Qt::CaseInsensitive)) return m.port;
    return name.isEmpty() && !v.empty() ? v[0].port : 0;
}

/* ---------------------------------------------------------------- the dialogs of the service providers
 * (as dpmodemx.dll and dpnmodem.dll show them; LINBASIC_DPLAY_DIALOG=ok / cancel: answered without a window) */
static int dpl_dialog_auto()
{
    const char *e = getenv("LINBASIC_DPLAY_DIALOG");
    if (!e || !*e) return 0;
    return !qstricmp(e, "ok") ? 1 : 2;
}
static QComboBox *dpl_combo(QWidget *p, const QStringList &items, int sel, int x, int y, int w)
{
    QComboBox *c = new QComboBox(p);
    c->addItems(items);
    c->setCurrentIndex(sel >= 0 && sel < items.size() ? sel : 0);
    c->setGeometry(x, y, w, 22);
    return c;
}
static bool dpl_dialog_run(QDialog &d, QPushButton *ok, QPushButton *cancel)
{
    QObject::connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    QObject::connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    ok->setDefault(true);
    d.setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    return d.exec() == QDialog::Accepted;
}
/* DirectPlay 4: "Serial Connection" (the ports COM1-COM4, the speeds of Windows, no Space parity) */
static const int dpl_bauds7[] = { 110, 300, 600, 1200, 2400, 4800, 9600, 14400, 19200, 38400, 56000, 57600, 115200, 128000, 256000 };
static bool dpl_dialog_serial7(DpLineCfg *c)
{
    int a = dpl_dialog_auto();
    DpLineCfg d0;                                /* (the dialog's own first values: COM1, 57600, 1 bit, none, RTS/DTR) */
    if (a) { if (a == 1) *c = d0; return a == 1; }
    QDialog d;
    d.setWindowTitle("Serial Connection");
    d.setFixedSize(318, 233);
    QGroupBox *g = new QGroupBox("Serial Port Settings", &d);
    g->setGeometry(11, 18, 207, 205);
    new QLabel("Port", &d); d.findChildren<QLabel *>().last()->setGeometry(22, 64, 40, 18);
    QStringList ports; for (int i = 1; i <= 4; i++) ports << QString("COM%1").arg(i);
    QComboBox *cp = dpl_combo(&d, ports, 0, 50, 62, 58);
    QStringList bauds; int bs = 11;
    for (int i = 0; i < (int)(sizeof dpl_bauds7 / sizeof *dpl_bauds7); i++) { bauds << QString("%1 baud").arg(dpl_bauds7[i]); if (dpl_bauds7[i] == 57600) bs = i; }
    const char *lab[] = { "Baud Rate", "Stop Bits", "Parity", "Flow Control" };
    for (int i = 0; i < 4; i++) { QLabel *l = new QLabel(lab[i], &d); l->setGeometry(41, 96 + 32 * i, 70, 18); }
    QComboBox *cb = dpl_combo(&d, bauds, bs, 113, 94, 85);
    QComboBox *cs = dpl_combo(&d, { "1 bit", "1.5 bits", "2 bits" }, 0, 113, 126, 85);
    QComboBox *cy = dpl_combo(&d, { "No Parity", "Even Parity", "Odd Parity", "Mark Parity" }, 0, 113, 159, 85);
    QComboBox *cf = dpl_combo(&d, { "None", "Xon/Xoff", "RTS", "DTR", "RTS/DTR" }, 4, 113, 191, 85);
    QPushButton *ok = new QPushButton("OK", &d), *cancel = new QPushButton("Cancel", &d);
    ok->setGeometry(230, 23, 75, 23); cancel->setGeometry(230, 51, 75, 23);
    if (!dpl_dialog_run(d, ok, cancel)) return false;
    c->port = cp->currentIndex() + 1;
    c->baud = dpl_bauds7[cb->currentIndex()];
    c->stop = cs->currentIndex();
    static const int par[] = { DPL_NOPARITY, DPL_EVEN, DPL_ODD, DPL_MARK };
    c->parity = par[cy->currentIndex()];
    c->flow = cf->currentIndex();
    return true;
}
/* DirectPlay 8: "Serial Settings" (the ports there are, the speeds of DPN_BAUD_RATE_*, the parities by name) */
static const int dpl_bauds8[] = { 9600, 14400, 19200, 38400, 56000, 57600, 115200 };
static bool dpl_dialog_serial8(DpLineCfg *c)
{
    std::vector<int> ports;
    for (int n = 1; n <= 16; n++) if (dpl_port_ok(n)) ports.push_back(n);
    int a = dpl_dialog_auto();
    if (a) {
        if (a == 2 || ports.empty()) return false;
        *c = DpLineCfg(); c->port = ports[0];
        return true;
    }
    QDialog d;
    d.setWindowTitle("Serial Settings");
    d.setFixedSize(328, 231);
    QGroupBox *g = new QGroupBox("Serial Port Settings", &d);
    g->setGeometry(11, 12, 220, 210);
    const char *lab[] = { "Device", "Baud", "Stop Bits", "Parity", "Flow Control" };
    for (int i = 0; i < 5; i++) { QLabel *l = new QLabel(lab[i], &d); l->setGeometry(26, 40 + 32 * i, 70, 18); }
    QStringList pl; for (int n : ports) pl << QString("COM%1").arg(n);
    QComboBox *cd = dpl_combo(&d, pl, 0, 100, 38, 112);
    QStringList bauds; for (int b : dpl_bauds8) bauds << QString::number(b);
    QComboBox *cb = dpl_combo(&d, bauds, 5, 100, 70, 112);
    QComboBox *cs = dpl_combo(&d, { "1", "1.5", "2" }, 0, 100, 103, 112);
    QComboBox *cy = dpl_combo(&d, { "Even", "Mark", "None", "Odd", "Space" }, 2, 100, 135, 112);
    QComboBox *cf = dpl_combo(&d, { "None", "Xon/Xoff", "RTS", "DTR", "RTS/DTR" }, 4, 100, 168, 112);
    QPushButton *ok = new QPushButton("OK", &d), *cancel = new QPushButton("Cancel", &d);
    ok->setGeometry(245, 18, 75, 23); cancel->setGeometry(245, 48, 75, 23);
    if (!dpl_dialog_run(d, ok, cancel) || ports.empty()) return false;
    c->port = ports[(size_t)cd->currentIndex()];
    c->baud = dpl_bauds8[cb->currentIndex()];
    c->stop = cs->currentIndex();
    static const int par[] = { DPL_EVEN, DPL_MARK, DPL_NOPARITY, DPL_ODD, DPL_SPACE };
    c->parity = par[cy->currentIndex()];
    c->flow = cf->currentIndex();
    return true;
}
