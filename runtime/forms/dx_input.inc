/* dx_input.inc - DirectInput of DirectX 7 for VB (part of dx.inc): the system keyboard and mouse, joysticks, the
 * state of a device and its buffered data, the event of a device (DXCallback).
 *
 * The keys: the keyboard of X (XQueryKeymap, libX11 loaded when first used: the keys of the whole display, as
 * DirectInput reads them) - the key codes of evdev are the scan codes of DirectInput (DIK_*) for the main block, a
 * table for the rest; Windows: GetAsyncKeyState of each scan code; elsewhere (Wayland) the keys of the program's
 * windows. The mouse: the cursor's moves (relative), the buttons, the wheel (120 a notch). Joysticks: the joystick
 * devices of Linux (/dev/input/js*), joyGetPosEx on Windows. */
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/joystick.h>
#endif

#define DIERR_NOTINITIALIZED ((DXHR)0x80070015)
#define DIERR_ACQUIRED ((DXHR)0x800700AA)
#define DIERR_NOTACQUIRED ((DXHR)0x8007000C)
#define DIERR_NOTBUFFERED ((DXHR)0x80040207)
#define DISCL_EXCLUSIVE 1
#define DISCL_FOREGROUND 4

/* ---------------------------------------------------------------- the keys */
#ifndef _WIN32
static void *dx_x11;                             /* Display * */
static int (*dx_XQueryKeymap)(void *, char *);
static bool dx_x11_open()
{
    static int tried = 0;
    if (tried) return dx_x11 != nullptr;
    tried = 1;
    if (QGuiApplication::platformName() != "xcb") return false;
    void *h = dlopen("libX11.so.6", RTLD_NOW);
    if (!h) return false;
    void *(*open)(const char *) = (void *(*)(const char *))dlsym(h, "XOpenDisplay");
    dx_XQueryKeymap = (int (*)(void *, char *))dlsym(h, "XQueryKeymap");
    if (!open || !dx_XQueryKeymap) return false;
    dx_x11 = open(nullptr);
    return dx_x11 != nullptr;
}
/* a key code of evdev (X: the code of Linux + 8) -> the scan code of DirectInput */
static int dx_dik_of_linux(int k)
{
    if (k >= 1 && k <= 88 && k != 84) return k;  /* ESC .. F12: the same codes */
    switch (k) {
    case 96: return 0x9C; case 97: return 0x9D; case 98: return 0xB5; case 99: return 0xB7; case 100: return 0xB8;
    case 102: return 0xC7; case 103: return 0xC8; case 104: return 0xC9; case 105: return 0xCB; case 106: return 0xCD;
    case 107: return 0xCF; case 108: return 0xD0; case 109: return 0xD1; case 110: return 0xD2; case 111: return 0xD3;
    case 113: return 0xA0; case 114: return 0xAE; case 115: return 0xB0; case 116: return 0xDE; case 117: return 0x8D;
    case 119: return 0xC5; case 125: return 0xDB; case 126: return 0xDC; case 127: return 0xDD; case 142: return 0xDF;
    case 143: return 0xE3; case 183: return 0x64; case 184: return 0x65; case 185: return 0x66;
    default: return 0;
    }
}
#endif
/* the scan code of DirectInput -> the virtual key of Windows (the keys of the program's windows, as a last resort) */
static int dx_vk_of_dik(int d)
{
    static const unsigned char t[0x59] = {
        0, 0x1B, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0xBD, 0xBB, 0x08, 0x09,
        'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', 0xDB, 0xDD, 0x0D, 0xA2, 'A', 'S',
        'D', 'F', 'G', 'H', 'J', 'K', 'L', 0xBA, 0xDE, 0xC0, 0xA0, 0xDC, 'Z', 'X', 'C', 'V',
        'B', 'N', 'M', 0xBC, 0xBE, 0xBF, 0xA1, 0x6A, 0xA4, 0x20, 0x14, 0x70, 0x71, 0x72, 0x73, 0x74,
        0x75, 0x76, 0x77, 0x78, 0x79, 0x90, 0x91, 0x67, 0x68, 0x69, 0x6D, 0x64, 0x65, 0x66, 0x6B, 0x61,
        0x62, 0x63, 0x60, 0x6E, 0, 0, 0xE2, 0x7A, 0x7B };
    if (d >= 0 && d < 0x59) return t[d];
    switch (d) {
    case 0x9C: return 0x0D; case 0x9D: return 0xA3; case 0xB5: return 0x6F; case 0xB7: return 0x2C; case 0xB8: return 0xA5;
    case 0xC5: return 0x13; case 0xC7: return 0x24; case 0xC8: return 0x26; case 0xC9: return 0x21; case 0xCB: return 0x25;
    case 0xCD: return 0x27; case 0xCF: return 0x23; case 0xD0: return 0x28; case 0xD1: return 0x22; case 0xD2: return 0x2D;
    case 0xD3: return 0x2E; case 0xDB: return 0x5B; case 0xDC: return 0x5C; case 0xDD: return 0x5D;
    default: return 0;
    }
}
/* the 256 keys now: 0x80 when down */
static void dx_keys(vb_u8 *k)
{
    memset(k, 0, 256);
#ifdef _WIN32
    /* the keys of the letters, digits ... through the layout (MapVirtualKey: AZERTY ...); the keypad and the
     * extended keys through the table, because MapVirtualKey gives VK_LEFT for both 0x4B and 0xE04B (and VK_SPACE
     * for 0xE039 in Wine): one key would be two DIK codes. The keypad's Enter (0x9C) is VK_RETURN too: left out,
     * so Enter is DIK_RETURN only (Wine, tests/dx d_input1) */
    for (int d = 1; d < 256; d++) {
        UINT vk;
        if (d >= 0x80 || (d >= 0x47 && d <= 0x53)) vk = d == 0x9C ? 0 : (UINT)dx_vk_of_dik(d);
        else { vk = MapVirtualKeyW((UINT)d, 3 /* MAPVK_VSC_TO_VK_EX */); if (!vk) vk = (UINT)dx_vk_of_dik(d); }
        if (vk && (GetAsyncKeyState((int)vk) & 0x8000)) k[d] = 0x80;
    }
#else
    if (dx_x11_open()) {
        char m[32];
        dx_XQueryKeymap(dx_x11, m);
        for (int c = 8; c < 256; c++)
            if (m[c / 8] & (1 << (c % 8))) { int d = dx_dik_of_linux(c - 8); if (d) k[d] = 0x80; }
        return;
    }
    for (int d = 1; d < 256; d++) { int vk = dx_vk_of_dik(d); if (vk && vk_is_down(vk)) k[d] = 0x80; }
#endif
}

/* ---------------------------------------------------------------- the mouse: its moves and its wheel */
struct DxWheel : public QObject {
    vb_i32 z = 0;
    bool eventFilter(QObject *, QEvent *e) override
    {
        if (e->type() == QEvent::Wheel) z += ((QWheelEvent *)e)->angleDelta().y();
        return false;
    }
};
static DxWheel *dx_wheel;
static void dx_wheel_watch() { if (!dx_wheel) { dx_wheel = new DxWheel; qApp->installEventFilter(dx_wheel); } }

/* ---------------------------------------------------------------- joysticks */
struct DxJoy { QString name, path; int axes = 0, buttons = 0, fd = -1; vb_i32 ax[8] = { 0 }; vb_u8 bt[32] = { 0 }; };
static std::vector<DxJoy> dx_joys;
static void dx_joys_find()
{
    static bool found = false;
    if (found) return;
    found = true;
#ifdef _WIN32
    for (UINT i = 0; i < 16; i++) {
        JOYCAPSW c;
        JOYINFOEX ji; ji.dwSize = sizeof ji; ji.dwFlags = JOY_RETURNALL;
        if (joyGetDevCapsW(i, &c, sizeof c) != JOYERR_NOERROR || joyGetPosEx(i, &ji) != JOYERR_NOERROR) continue;
        DxJoy j; j.name = QString::fromWCharArray(c.szPname); j.path = QString::number(i); j.axes = (int)c.wNumAxes; j.buttons = (int)c.wNumButtons;
        dx_joys.push_back(j);
    }
#else
    for (int i = 0; i < 16; i++) {
        QString p = QString("/dev/input/js%1").arg(i);
        int fd = ::open(QFile::encodeName(p).constData(), O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;
        char name[128] = "Joystick"; unsigned char ax = 0, bt = 0;
        ioctl(fd, JSIOCGNAME(sizeof name), name); ioctl(fd, JSIOCGAXES, &ax); ioctl(fd, JSIOCGBUTTONS, &bt);
        DxJoy j; j.name = QString::fromLocal8Bit(name); j.path = p; j.axes = ax; j.buttons = bt; j.fd = fd;
        dx_joys.push_back(j);
    }
#endif
}
static void dx_joy_poll(DxJoy &j)
{
#ifdef _WIN32
    JOYINFOEX ji; ji.dwSize = sizeof ji; ji.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx((UINT)j.path.toInt(), &ji) != JOYERR_NOERROR) return;
    DWORD v[6] = { ji.dwXpos, ji.dwYpos, ji.dwZpos, ji.dwRpos, ji.dwUpos, ji.dwVpos };
    for (int i = 0; i < 6; i++) j.ax[i] = (vb_i32)v[i] - 32768;
    for (int i = 0; i < 32; i++) j.bt[i] = (ji.dwButtons >> i) & 1 ? 0x80 : 0;
#else
    struct js_event e;
    while (j.fd >= 0 && read(j.fd, &e, sizeof e) == (ssize_t)sizeof e) {
        int t = e.type & ~JS_EVENT_INIT;
        if (t == JS_EVENT_AXIS && e.number < 8) j.ax[e.number] = e.value;
        else if (t == JS_EVENT_BUTTON && e.number < 32) j.bt[e.number] = e.value ? 0x80 : 0;
    }
#endif
}

/* ---------------------------------------------------------------- devices */
struct DxDevInst : DxImpl { QString product, instance, guidi, guidp; vb_i32 type = 0; };
struct DxDevList : DxImpl { std::vector<DxDevInst> items; };
struct DxInput : DxImpl {};
struct DxDiEv { vb_i32 ofs, data, time, seq; };
struct DxDev : DxImpl {
    int kind = 0;                                /* 1 keyboard, 2 mouse, 3 joystick */
    int joy = -1;
    vb_i32 format = 0, coop = 0, hwnd = 0, bufsize = 0, event = 0;
    bool acquired = false;
    vb_i32 rmin = 0, rmax = 65535;               /* DIPROP_RANGE of the axes of a joystick */
    vb_u8 last[256] = { 0 };                     /* the keys / buttons seen last (buffered data) */
    QPoint lastpos; vb_i32 lastz = 0; bool haspos = false;
    std::vector<DxDiEv> buf; bool overflow = false;
    std::vector<std::pair<vb_i32, vb_i32>> amap;  /* the action map (DirectX 8 SetActionMap): offset, app data */
    QTimer *poll = nullptr;
    ~DxDev() override { delete poll; if (kind == 2 && acquired && (coop & DISCL_EXCLUSIVE)) QApplication::restoreOverrideCursor(); }
    void sample();
};
static vb_i32 dx_di_seq;
static void dx_di_push(DxDev *d, vb_i32 ofs, vb_i32 data)
{
    if (d->bufsize <= 0) return;
    if ((vb_i32)d->buf.size() >= d->bufsize) { d->overflow = true; return; }
    d->buf.push_back({ ofs, data, dx_ticks(), ++dx_di_seq });
    if (d->event) dx_event_set(d->event);
}
/* what changed since the last look: into the buffer of the device (DIDEVICEOBJECTDATA) */
void DxDev::sample()
{
    if (!acquired) return;
    if (kind == 1) {
        vb_u8 k[256];
        dx_keys(k);
        for (int i = 1; i < 256; i++) if (k[i] != last[i]) dx_di_push(this, i, k[i]);
        memcpy(last, k, 256);
    } else if (kind == 2) {
        vb_u8 b[4] = { (vb_u8)(vk_is_down(1) ? 0x80 : 0), (vb_u8)(vk_is_down(2) ? 0x80 : 0), (vb_u8)(vk_is_down(4) ? 0x80 : 0), 0 };
        for (int i = 0; i < 4; i++) if (b[i] != last[i]) dx_di_push(this, 12 + i, b[i]);
        memcpy(last, b, 4);
        if (bufsize > 0) {                       /* the axes: how far the mouse went (relative) */
            QPoint p = QCursor::pos();
            if (haspos) {
                if (p.x() != lastpos.x()) dx_di_push(this, 0, p.x() - lastpos.x());
                if (p.y() != lastpos.y()) dx_di_push(this, 4, p.y() - lastpos.y());
            }
            if ((coop & DISCL_EXCLUSIVE) && QApplication::activeWindow()) {
                QWidget *w = QApplication::activeWindow();
                p = w->mapToGlobal(w->rect().center());
                QCursor::setPos(p);
            }
            lastpos = p; haspos = true;
        }
    }
}
static void dx_di_add(DxDevList *l, const char *product, const char *gi, const char *gp, vb_i32 type)
{
    DxDevInst i; i.product = i.instance = product; i.guidi = gi; i.guidp = gp; i.type = type;
    l->items.push_back(i);
}
DXM(IDirectX7, DirectInputCreate)(dxif *self, dxif **ret)
{
    (void)self;
    *ret = dx_new("DirectInput", new DxInput);
    return *ret ? DX_OK : DXE_OUTOFMEMORY;
}
static const char *const DX_GUID_MOUSE = "{6F1D2B60-D5A0-11CF-BFC7-444553540000}";
static const char *const DX_GUID_KEYBOARD = "{6F1D2B61-D5A0-11CF-BFC7-444553540000}";
DXM(DirectInput, GetDIEnumDevices)(dxif *self, vb_i32 deviceType, vb_i32 flags, dxif **retval)
{
    (void)self; (void)flags;
    DxDevList *l = new DxDevList;
    if (deviceType == 0 || deviceType == 2) dx_di_add(l, "Mouse", "GUID_SysMouse", DX_GUID_MOUSE, 0x102);
    if (deviceType == 0 || deviceType == 3) dx_di_add(l, "Keyboard", "GUID_SysKeyboard", DX_GUID_KEYBOARD, 0x403);
    if (deviceType == 0 || deviceType == 4) {
        dx_joys_find();
        for (size_t i = 0; i < dx_joys.size(); i++) {
            QByteArray g = QString("{%1-0000-0000-0000-504944564944}").arg(0x5A3A0000u + (unsigned)i, 8, 16, QChar('0')).toUpper().toLatin1();
            DxDevInst it; it.product = it.instance = dx_joys[i].name; it.guidi = g; it.guidp = g; it.type = 0x10214;
            l->items.push_back(it);
        }
    }
    *retval = dx_new("DirectInputEnumDevices", l);
    return *retval ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectInputEnumDevices, GetCount)(dxif *self, vb_i32 *count) { DxDevList *l = dx_impl<DxDevList>(self); *count = l ? (vb_i32)l->items.size() : 0; return DX_OK; }
DXM(DirectInputEnumDevices, GetItem)(dxif *self, vb_i32 index, dxif **info)
{
    DxDevList *l = dx_impl<DxDevList>(self);
    *info = nullptr;
    if (!l || index < 1 || index > (vb_i32)l->items.size()) return DXE_FAIL;   /* (dx7vb: E_FAIL) */
    *info = dx_new("DirectInputDeviceInstance", new DxDevInst(l->items[(size_t)index - 1]));
    return *info ? DX_OK : DXE_OUTOFMEMORY;
}
static DXHR dx_inst_str(dxif *self, int what, vb_wchar **ret)
{
    DxDevInst *i = dx_impl<DxDevInst>(self);
    if (!i) return DDERR_INVALIDOBJECT;
    *ret = dx_bstr(what == 0 ? i->product : what == 1 ? i->instance : what == 2 ? i->guidi : what == 3 ? i->guidp : QString("{00000000-0000-0000-0000-000000000000}"));
    return DX_OK;
}
DXM(DirectInputDeviceInstance, GetProductName)(dxif *self, vb_wchar **ret) { return dx_inst_str(self, 0, ret); }
DXM(DirectInputDeviceInstance, GetInstanceName)(dxif *self, vb_wchar **ret) { return dx_inst_str(self, 1, ret); }
DXM(DirectInputDeviceInstance, GetGuidInstance)(dxif *self, vb_wchar **ret) { return dx_inst_str(self, 2, ret); }
DXM(DirectInputDeviceInstance, GetGuidProduct)(dxif *self, vb_wchar **ret) { return dx_inst_str(self, 3, ret); }
DXM(DirectInputDeviceInstance, GetGuidFFDriver)(dxif *self, vb_wchar **ret) { return dx_inst_str(self, 4, ret); }
DXM(DirectInputDeviceInstance, GetDevType)(dxif *self, vb_i32 *ret) { DxDevInst *i = dx_impl<DxDevInst>(self); *ret = i ? i->type : 0; return DX_OK; }
DXM(DirectInputDeviceInstance, GetUsagePage)(dxif *self, vb_i16 *ret) { (void)self; *ret = 0; return DX_OK; }
DXM(DirectInputDeviceInstance, GetUsage)(dxif *self, vb_i16 *ret) { (void)self; *ret = 0; return DX_OK; }
DXM(DirectInput, CreateDevice)(dxif *self, vb_wchar *guid, dxif **dev)
{
    (void)self;
    *dev = nullptr;
    QString g = dx_str(guid);
    DxDev *d = new DxDev;
    if (!g.compare("GUID_SysKeyboard", Qt::CaseInsensitive) || !g.compare(DX_GUID_KEYBOARD, Qt::CaseInsensitive)) d->kind = 1;
    else if (!g.compare("GUID_SysMouse", Qt::CaseInsensitive) || !g.compare(DX_GUID_MOUSE, Qt::CaseInsensitive)) d->kind = 2;
    else {
        dx_joys_find();
        for (size_t i = 0; i < dx_joys.size(); i++) {
            QString jg = QString("{%1-0000-0000-0000-504944564944}").arg(0x5A3A0000u + (unsigned)i, 8, 16, QChar('0'));
            if (!g.compare(jg, Qt::CaseInsensitive) || (!g.compare("GUID_Joystick", Qt::CaseInsensitive) && i == 0)) { d->kind = 3; d->joy = (int)i; break; }
        }
    }
    if (!d->kind) { delete d; return DXE_INVALIDARG; }
    *dev = dx_new("DirectInputDevice", d);
    return *dev ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectInput, GetDeviceStatus)(dxif *self, vb_wchar *guid, vb_i16 *status) { (void)self; (void)guid; *status = -1; return DX_OK; }
DXM(DirectInput, RunControlPanel)(dxif *self, vb_i32 hwndOwner) { (void)self; (void)hwndOwner; return DX_OK; }

static DxDev *dx_dev(dxif *p) { return dx_impl<DxDev>(p); }
DXM(DirectInputDevice, SetCommonDataFormat)(dxif *self, vb_i32 format)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (d->acquired) return DIERR_ACQUIRED;
    if (format < 1 || format > 4) return DXE_INVALIDARG;
    d->format = format;
    return DX_OK;
}
DXM(DirectInputDevice, SetCooperativeLevel)(dxif *self, vb_i32 hwnd, vb_i32 flags)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (d->acquired) return DIERR_ACQUIRED;
    if (!(flags & 3) || (flags & 3) == 3 || !(flags & 12) || (flags & 12) == 12) return DXE_INVALIDARG;
    d->hwnd = hwnd; d->coop = flags;
    return DX_OK;
}
DXM(DirectInputDevice, Acquire)(dxif *self)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (d->acquired) return DX_OK;
    d->acquired = true;
    d->haspos = false;
    if (d->kind == 1) dx_keys(d->last);
    if (d->kind == 2) {
        dx_wheel_watch(); d->lastz = dx_wheel->z;
        if (d->coop & DISCL_EXCLUSIVE) QApplication::setOverrideCursor(Qt::BlankCursor);
    }
    if (!d->poll && (d->bufsize > 0 || d->event)) {   /* the buffered data: a look every 10 ms */
        d->poll = new QTimer;
        QObject::connect(d->poll, &QTimer::timeout, [d]() { d->sample(); });
    }
    if (d->poll) d->poll->start(10);
    return DX_OK;
}
DXM(DirectInputDevice, Unacquire)(dxif *self)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (d->acquired && d->kind == 2 && (d->coop & DISCL_EXCLUSIVE)) QApplication::restoreOverrideCursor();
    d->acquired = false;
    if (d->poll) d->poll->stop();
    return DX_OK;
}
DXM(DirectInputDevice, Poll)(dxif *self) { DxDev *d = dx_dev(self); if (!d) return DDERR_INVALIDOBJECT; if (!d->acquired) return DIERR_NOTACQUIRED; return DX_OK; }
static DXHR dx_dev_ready(DxDev *d, int fmt)
{
    if (!d) return DDERR_INVALIDOBJECT;
    if (!d->format) return DIERR_NOTINITIALIZED;
    if (!d->acquired) return DIERR_NOTACQUIRED;
    if (fmt && d->format != fmt && !(fmt == 3 && d->format == 4)) return DXE_INVALIDARG;
    if ((d->coop & DISCL_FOREGROUND) && !QApplication::activeWindow()) { d->acquired = false; return DIERR_NOTACQUIRED; }
    return DX_OK;
}
DXM(DirectInputDevice, GetDeviceStateKeyboard)(dxif *self, DX_DIKEYBOARDSTATE *state)
{
    DxDev *d = dx_dev(self);
    DXHR hr = dx_dev_ready(d, 1);
    if (hr < 0) return hr;
    dx_keys(state->key);
    return DX_OK;
}
DXM(DirectInputDevice, GetDeviceStateMouse)(dxif *self, DX_DIMOUSESTATE *state)
{
    DxDev *d = dx_dev(self);
    DXHR hr = dx_dev_ready(d, 2);
    if (hr < 0) return hr;
    QPoint p = QCursor::pos();
    memset(state, 0, sizeof *state);
    if (d->haspos) { state->x = p.x() - d->lastpos.x(); state->y = p.y() - d->lastpos.y(); }
    if ((d->coop & DISCL_EXCLUSIVE) && QApplication::activeWindow()) {   /* (the cursor kept in the window: moves without end) */
        QWidget *w = QApplication::activeWindow();
        QPoint c = w->mapToGlobal(w->rect().center());
        QCursor::setPos(c);
        p = c;
    }
    d->lastpos = p; d->haspos = true;
    dx_wheel_watch();
    state->z = dx_wheel->z - d->lastz; d->lastz = dx_wheel->z;
    state->buttons[0] = vk_is_down(1) ? 0x80 : 0; state->buttons[1] = vk_is_down(2) ? 0x80 : 0;
    state->buttons[2] = vk_is_down(4) ? 0x80 : 0;
    return DX_OK;
}
static vb_i32 dx_axis(DxDev *d, vb_i32 v) { return d->rmin + (vb_i32)((vb_i64)(v + 32767) * (d->rmax - d->rmin) / 65534); }
DXM(DirectInputDevice, GetDeviceStateJoystick)(dxif *self, DX_DIJOYSTATE *state)
{
    DxDev *d = dx_dev(self);
    DXHR hr = dx_dev_ready(d, 3);
    if (hr < 0) return hr;
    memset(state, 0, sizeof *state);
    if (d->joy < 0 || d->joy >= (int)dx_joys.size()) return DXE_FAIL;
    DxJoy &j = dx_joys[(size_t)d->joy];
    dx_joy_poll(j);
    vb_i32 *ax[6] = { &state->x, &state->y, &state->z, &state->rx, &state->ry, &state->rz };
    for (int i = 0; i < 6; i++) *ax[i] = i < j.axes ? dx_axis(d, j.ax[i]) : 0;
    for (int i = 0; i < 4; i++) state->POV[i] = -1;
    memcpy(state->buttons, j.bt, 32);
    return DX_OK;
}
DXM(DirectInputDevice, GetDeviceStateJoystick2)(dxif *self, DX_DIJOYSTATE2 *state)
{
    DX_DIJOYSTATE s;
    DXHR hr = dxm_DirectInputDevice_GetDeviceStateJoystick(self, &s);
    if (hr < 0) return hr;
    memset(state, 0, sizeof *state);
    state->x = s.x; state->y = s.y; state->z = s.z; state->rx = s.rx; state->ry = s.ry; state->rz = s.rz;
    memcpy(state->POV, s.POV, sizeof s.POV);
    memcpy(state->buttons, s.buttons, 32);
    return DX_OK;
}
DXM(DirectInputDevice, GetDeviceState)(dxif *self, vb_i32 cb, void *state)
{
    DxDev *d = dx_dev(self);
    if (!state || cb <= 0) return DXE_INVALIDARG;
    if (d && d->kind == 1) { DX_DIKEYBOARDSTATE k; DXHR hr = dxm_DirectInputDevice_GetDeviceStateKeyboard(self, &k); if (hr >= 0) memcpy(state, &k, (size_t)std::min<vb_i32>(cb, 256)); return hr; }
    if (d && d->kind == 2) { DX_DIMOUSESTATE m; DXHR hr = dxm_DirectInputDevice_GetDeviceStateMouse(self, &m); if (hr >= 0) memcpy(state, &m, (size_t)std::min<vb_i32>(cb, (vb_i32)sizeof m)); return hr; }
    DX_DIJOYSTATE j; DXHR hr = dxm_DirectInputDevice_GetDeviceStateJoystick(self, &j);
    if (hr >= 0) memcpy(state, &j, (size_t)std::min<vb_i32>(cb, (vb_i32)sizeof j));
    return hr;
}
/* GetDeviceData od(), flags: the events of the buffer into the array (DIDEVICEOBJECTDATA: lOfs, lData, lTimeStamp,
   lSequence), as many as it holds; DIGDD_PEEK leaves them */
DXM(DirectInputDevice, GetDeviceData)(dxif *self, vbvar *arr, vb_i32 flags, vb_i32 *c)
{
    DxDev *d = dx_dev(self);
    DXHR hr = dx_dev_ready(d, 0);
    if (hr < 0) return hr;
    if (d->bufsize <= 0) return DIERR_NOTBUFFERED;
    d->sample();
    *c = 0;
    if (!arr || !(arr->vt & VT_ARRAY) || !arr->u.a || !arr->u.a->data) return DXE_INVALIDARG;
    vbarr *a = arr->u.a;
    if (!d->amap.empty())                        /* an action map: only the objects of its actions */
        d->buf.erase(std::remove_if(d->buf.begin(), d->buf.end(), [d](const DxDiEv &e) {
            for (auto &m : d->amap) if (m.first == e.ofs) return false;
            return true; }), d->buf.end());
    vb_i32 n = std::min<vb_i32>((vb_i32)d->buf.size(), a->n);
    for (vb_i32 i = 0; i < n; i++) {
        DxDiEv &e = d->buf[(size_t)i];
        vb_i32 v[5] = { e.ofs, e.data, e.time, e.seq, 0 };
        for (auto &m : d->amap) if (m.first == e.ofs) { v[4] = m.second; break; }   /* (DirectX 8: lUserData) */
        memcpy(a->data + (size_t)i * a->esz, v, (size_t)std::min<vb_i32>(20, a->esz));
    }
    if (!(flags & 1)) d->buf.erase(d->buf.begin(), d->buf.begin() + n);
    *c = n;
    return DX_OK;
}
DXM(DirectInputDevice, SetEventNotification)(dxif *self, vb_i32 hEvent)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (d->acquired) return DIERR_ACQUIRED;
    d->event = hEvent;
    return DX_OK;
}
/* DIPROPLONG / DIPROPRANGE (lSize, lHeaderSize, lObj, lHow, then lData / lMin, lMax) of DIPROP_BUFFERSIZE,
   DIPROP_RANGE, DIPROP_DEADZONE ... */
DXM(DirectInputDevice, SetProperty)(dxif *self, vb_wchar *guid, void *propertyInfo)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (!propertyInfo) return DXE_INVALIDARG;
    QString g = dx_str(guid).toUpper();
    vb_i32 *p = (vb_i32 *)propertyInfo;
    if (g == "DIPROP_BUFFERSIZE") {
        if (d->acquired) return DIERR_ACQUIRED;
        d->bufsize = p[4];
        return DX_OK;
    }
    if (g == "DIPROP_RANGE") { d->rmin = p[4]; d->rmax = p[5]; return DX_OK; }
    if (g == "DIPROP_DEADZONE" || g == "DIPROP_SATURATION" || g == "DIPROP_AXISMODE" || g == "DIPROP_AUTOCENTER" || g == "DIPROP_FFGAIN") return DX_OK;
    return DXE_INVALIDARG;
}
DXM(DirectInputDevice, GetProperty)(dxif *self, vb_wchar *guid, void *propertyInfo)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    if (!propertyInfo) return DXE_INVALIDARG;
    QString g = dx_str(guid).toUpper();
    vb_i32 *p = (vb_i32 *)propertyInfo;
    if (g == "DIPROP_BUFFERSIZE") { p[4] = d->bufsize; return DX_OK; }
    if (g == "DIPROP_RANGE") { p[4] = d->rmin; p[5] = d->rmax; return DX_OK; }
    if (g == "DIPROP_AXISMODE") { p[4] = 0; return DX_OK; }
    if (g == "DIPROP_DEADZONE" || g == "DIPROP_SATURATION") { p[4] = g == "DIPROP_SATURATION" ? 10000 : 0; return DX_OK; }
    return DXE_INVALIDARG;
}
DXM(DirectInputDevice, GetCapabilities)(dxif *self, DX_DIDEVCAPS *caps)
{
    DxDev *d = dx_dev(self);
    if (!d) return DDERR_INVALIDOBJECT;
    memset(caps, 0, sizeof *caps);
    caps->lSize = (vb_i32)sizeof *caps;
    caps->lFlags = 5;                            /* DIDC_ATTACHED | DIDC_EMULATED */
    if (d->kind == 1) { caps->lDevType = 0x403; caps->lButtons = 128; }
    else if (d->kind == 2) { caps->lDevType = 0x102; caps->lAxes = 3; caps->lButtons = 5; }
    else if (d->joy >= 0 && d->joy < (int)dx_joys.size()) {
        caps->lDevType = 0x10214; caps->lAxes = dx_joys[(size_t)d->joy].axes; caps->lButtons = dx_joys[(size_t)d->joy].buttons;
    }
    return DX_OK;
}
DXM(DirectInputDevice, GetDeviceInfo)(dxif *self, dxif **deviceInstance)
{
    DxDev *d = dx_dev(self);
    *deviceInstance = nullptr;
    if (!d) return DDERR_INVALIDOBJECT;
    DxDevInst *i = new DxDevInst;
    if (d->kind == 1) { i->product = i->instance = "Keyboard"; i->guidi = "GUID_SysKeyboard"; i->guidp = DX_GUID_KEYBOARD; i->type = 0x403; }
    else if (d->kind == 2) { i->product = i->instance = "Mouse"; i->guidi = "GUID_SysMouse"; i->guidp = DX_GUID_MOUSE; i->type = 0x102; }
    else { i->product = i->instance = d->joy >= 0 && d->joy < (int)dx_joys.size() ? dx_joys[(size_t)d->joy].name : QString("Joystick"); i->type = 0x10214; }
    *deviceInstance = dx_new("DirectInputDeviceInstance", i);
    return *deviceInstance ? DX_OK : DXE_OUTOFMEMORY;
}
DXM(DirectInputDevice, RunControlPanel)(dxif *self, vb_i32 hwnd) { (void)self; (void)hwnd; return DX_OK; }
DXM(DirectInputDevice, GetForceFeedbackState)(dxif *self, vb_i32 *state) { (void)self; *state = 0; return DX_OK; }
