/* spy.inc - Phase 45: the Spy and the ActiveX Control Test Container of LinBASIC Studio, inside the program.
 * When the environment variable VBRT_SPY names the server of the IDE (a Unix socket; the named pipe of QLocalServer,
 * \\.\pipe\<name>, on Windows), the program connects to it and answers a line protocol (UTF-8, fields split by TAB):
 *
 *   program -> IDE   hello <pid> <exe>
 *                    w <id> <parent> <hwnd> <kind> <type> <name> <caption> <left> <top> <width> <height> <visible>
 *                      <enabled> <winid>   ... end                     (tree; kind F form, C control, U user control)
 *                    p <name> <value> ... end                          (props)
 *                    b <name> <value> <VT> ... end                     (bag: the WriteProperties of a user control)
 *                    ok <value> <VT> | err <number> <description> <source>   (get, let, call)
 *                    m <seq> <hwnd> <S|P> <message> <parameters>       (watch: the messages of a window, as Spy++
 *                                                                       names them, from the events of Qt)
 *                    e <seq> <id> <object> <event> <arguments split by \x1f>   (events 1: every event the runtime
 *                                                                       fires, handled or not; ~propchange <name>: the
 *                                                                       PropertyChanged of a user control)
 *   IDE -> program   tree | props <id> | watch <hwnd> (0: all) | unwatch | events 0|1
 *                    get <id> <member> [<arg>...] | let <id> <member> <arg> | call <id> <member> [<arg>...]
 *                    bag <id>
 *   an argument: <T>:<text>, T = I Integer, L Long, S String, D Double, F Single, B Boolean, C Currency,
 *                T Date, Y Byte, E Empty
 *
 * The commands are read on a timer of the program's event loop, so they run between its events, as a click would. */

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#endif
#ifdef _WIN32
static HANDLE spy_h = INVALID_HANDLE_VALUE;
#else
static int spy_fd = -1;
#endif
static QTimer *spy_timer = nullptr;
static QByteArray spy_in;
static vb_i32 spy_watch_h = 0;
static int spy_seq = 0;
struct SpyObj { vbobj form = nullptr; vbobj ctl = nullptr; };   /* weak: checked against the live forms */
static std::map<int, SpyObj> spy_ids;
static std::map<void *, int> spy_idof;
static int spy_next = 1;

static bool spy_connected()
{
#ifdef _WIN32
    return spy_h != INVALID_HANDLE_VALUE;
#else
    return spy_fd >= 0;
#endif
}
static void spy_close()
{
#ifdef _WIN32
    if (spy_h != INVALID_HANDLE_VALUE) CloseHandle(spy_h);
    spy_h = INVALID_HANDLE_VALUE;
#else
    if (spy_fd >= 0) ::close(spy_fd);
    spy_fd = -1;
#endif
    spy_watch = false; spy_events = false;
    if (spy_timer) spy_timer->stop();
}
static void spy_send(const QByteArray &line)
{
    if (!spy_connected()) return;
    QByteArray b = line + "\n";
    const char *s = b.constData();
    qint64 n = b.size();
    while (n > 0) {
#ifdef _WIN32
        DWORD k = 0;
        if (!WriteFile(spy_h, s, (DWORD)n, &k, NULL) || !k) { spy_close(); return; }
#else
        ssize_t k = ::write(spy_fd, s, (size_t)n);
        if (k <= 0) { spy_close(); return; }
#endif
        s += k; n -= k;
    }
}
static QByteArray spy_field(QString s)          /* (TABs and new lines out of a field) */
{
    s.replace('\t', ' ').replace('\r', ' ').replace('\n', ' ');
    return s.toUtf8();
}
static QByteArray spy_join(const QList<QByteArray> &f) { return f.join('\t'); }
static bool spy_open(const char *path)
{
#ifdef _WIN32
    for (int i = 0; i < 50; i++) {
        spy_h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (spy_h != INVALID_HANDLE_VALUE) return true;
        if (GetLastError() != ERROR_PIPE_BUSY) return false;
        WaitNamedPipeA(path, 200);
    }
    return false;
#else
    int s = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s < 0) return false;
    struct sockaddr_un a;
    memset(&a, 0, sizeof a);
    a.sun_family = AF_UNIX;
    strncpy(a.sun_path, path, sizeof a.sun_path - 1);
    if (::connect(s, (struct sockaddr *)&a, sizeof a) != 0) { ::close(s); return false; }
    fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);
    spy_fd = s;
    return true;
#endif
}
static bool spy_read()                          /* what came, without waiting; false: the IDE went */
{
    char buf[4096];
    for (;;) {
#ifdef _WIN32
        DWORD avail = 0, k = 0;
        if (!PeekNamedPipe(spy_h, NULL, 0, NULL, &avail, NULL)) return false;
        if (!avail) return true;
        if (!ReadFile(spy_h, buf, avail < sizeof buf ? avail : (DWORD)sizeof buf, &k, NULL) || !k) return false;
        spy_in.append(buf, (int)k);
#else
        ssize_t k = ::read(spy_fd, buf, sizeof buf);
        if (k == 0) return false;
        if (k < 0) return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
        spy_in.append(buf, (int)k);
#endif
    }
}

/* ---------------------------------------------------------------- the objects: ids for the IDE */
static int spy_id(vbobj form, vbobj ctl)
{
    void *key = ctl ? (void *)ctl : (void *)form;
    auto it = spy_idof.find(key);
    if (it != spy_idof.end()) return it->second;
    int id = spy_next++;
    spy_idof[key] = id;
    spy_ids[id] = { form, ctl };
    return id;
}
/* the object of an id, if it is still there: a loaded form, a control of one (or of a user control in one) */
static bool spy_find(int id, FormState **fst, Ctl **ctl)
{
    *fst = nullptr; *ctl = nullptr;
    auto it = spy_ids.find(id);
    if (it == spy_ids.end()) return false;
    std::function<bool(FormState *)> look = [&](FormState *st) -> bool {
        if (!it->second.ctl && st->form == it->second.form) { *fst = st; return true; }
        for (vbobj co : st->ctls) {
            Ctl *c = C(co);
            if (!c) continue;
            if (co == it->second.ctl) { *fst = st; *ctl = c; return true; }
            if (c->uc && look(fstate(c->uc))) return true;
        }
        return false;
    };
    for (vbobj o : loaded_forms) if (look(fstate(o))) return true;
    return false;
}
static QString spy_ctl_name(Ctl *c) { return c->index >= 0 ? QString("%1(%2)").arg(c->name).arg(c->index) : c->name; }
static QString spy_ctl_text(Ctl *c)
{
    if (auto *le = qobject_cast<QLineEdit *>(c->w.data())) return le->text();
    if (auto *te = qobject_cast<QPlainTextEdit *>(c->w.data())) return te->toPlainText().left(80);
    return c->caption;
}
static void spy_tree_of(FormState *st, int parent, const char *kind)
{
    for (vbobj co : st->ctls) {
        Ctl *c = C(co);
        if (!c || c->kind == K_MENU) continue;
        int id = spy_id(st->form, co);
        vb_i32 h = c->w ? hwnd_of(c->w) : 0;
        int pid = parent;
        if (c->container) { Ctl *k = C(c->container); if (k) pid = spy_id(st->form, c->container); }
        QWidget *w = c->w.data();
        spy_send(spy_join({ "w", QByteArray::number(id), QByteArray::number(pid), QByteArray::number(h), c->uc ? "U" : kind,
                            spy_field(QString::fromStdString(c->type)), spy_field(spy_ctl_name(c)), spy_field(spy_ctl_text(c)),
                            QByteArray::number(c->left), QByteArray::number(c->top), QByteArray::number(c->width),
                            QByteArray::number(c->height), c->visible ? "1" : "0", c->enabled ? "1" : "0",
                            QByteArray::number(w && w->isWindow() ? (qulonglong)w->winId() : 0) }));
        if (c->uc) spy_tree_of(fstate(c->uc), id, "C");
    }
}
static void spy_tree()
{
    for (vbobj o : loaded_forms) {
        FormState *st = fstate(o);
        int id = spy_id(o, nullptr);
        vb_i32 h = st->w ? hwnd_of(st->w) : 0;
        QWidget *top = st->w ? st->w->window() : nullptr;
        spy_send(spy_join({ "w", QByteArray::number(id), "0", QByteArray::number(h), "F", st->mdi ? "MDIForm" : "Form",
                            spy_field(st->def && st->def->name ? QString::fromUtf8(st->def->name) : QString()), spy_field(st->caption),
                            QByteArray::number(st->left), QByteArray::number(st->top), QByteArray::number(st->winw),
                            QByteArray::number(st->winh), st->visible ? "1" : "0", st->enabled ? "1" : "0",
                            QByteArray::number(top && top->isVisible() ? (qulonglong)top->winId() : 0) }));
        spy_tree_of(st, id, "C");
    }
    spy_send("end");
}
static QByteArray spy_color(long c) { return QString("&H%1&").arg((qulonglong)(c & 0xFFFFFFFF), 8, 16, QChar('0')).toUpper().toUtf8(); }
static void spy_props(int id)
{
    FormState *st; Ctl *c;
    if (!spy_find(id, &st, &c)) { spy_send("end"); return; }
    auto p = [](const char *n, const QString &v) { spy_send(spy_join({ "p", n, spy_field(v) })); };
    QWidget *w = c ? c->w.data() : st->w.data();
    if (c) {
        p("Name", c->name);
        if (c->index >= 0) p("Index", QString::number(c->index));
        p("Type", QString::fromStdString(c->type));
        p("hWnd", w ? QString("%1").arg(hwnd_of(w), 8, 16, QChar('0')).toUpper() : "(windowless)");
        p("Caption", spy_ctl_text(c));
        p("Left", QString::number(c->left)); p("Top", QString::number(c->top));
        p("Width", QString::number(c->width)); p("Height", QString::number(c->height));
        p("Visible", c->visible ? "True" : "False"); p("Enabled", c->enabled ? "True" : "False");
        p("TabIndex", QString::number(c->tabindex));
        p("Tag", c->tag); p("ToolTipText", c->tooltip);
        p("BackColor", QString::fromUtf8(spy_color(c->back))); p("ForeColor", QString::fromUtf8(spy_color(c->fore)));
        if (c->container) { Ctl *k = C(c->container); if (k) p("Container", k->name); }
        else p("Container", st->def && st->def->name ? QString::fromUtf8(st->def->name) : QString());
    } else {
        p("Name", st->def && st->def->name ? QString::fromUtf8(st->def->name) : QString());
        p("Type", st->mdi ? "MDIForm" : st->mdichild ? "Form (MDIChild)" : "Form");
        p("hWnd", w ? QString("%1").arg(hwnd_of(w), 8, 16, QChar('0')).toUpper() : QString());
        p("Caption", st->caption);
        p("Left", QString::number(st->left)); p("Top", QString::number(st->top));
        p("Width", QString::number(st->winw)); p("Height", QString::number(st->winh));
        p("ScaleWidth", QString::number(st->clientw)); p("ScaleHeight", QString::number(st->clienth));
        p("Visible", st->visible ? "True" : "False"); p("Enabled", st->enabled ? "True" : "False");
        p("BorderStyle", QString::number(st->bstyle)); p("WindowState", QString::number(st->wstate));
        p("Tag", st->tag);
    }
    if (w) {
        QRect g(w->mapToGlobal(QPoint(0, 0)), w->size());
        p("Window Class", QString::fromUtf8(w->metaObject()->className()));
        p("Rectangle", QString("(%1, %2)-(%3, %4) %5x%6").arg(g.left()).arg(g.top()).arg(g.right() + 1).arg(g.bottom() + 1)
                           .arg(g.width()).arg(g.height()));
        p("Client Rect", QString("(0, 0)-(%1, %2) %1x%2").arg(w->width()).arg(w->height()));
        p("Has Focus", w->hasFocus() ? "True" : "False");
        if (w->isWindow()) p("Window Id", QString::number((qulonglong)w->winId()));
    }
    spy_send("end");
}

/* ---------------------------------------------------------------- values, the members of a control */
static const char *spy_vtname(vb_u16 vt)
{
    if (vt & VT_ARRAY) return "VT_ARRAY";
    switch (vt) {
    case VT_EMPTY: return "VT_EMPTY"; case VT_NULL: return "VT_NULL"; case VT_I2: return "VT_I2"; case VT_I4: return "VT_I4";
    case VT_R4: return "VT_R4"; case VT_R8: return "VT_R8"; case VT_CY: return "VT_CY"; case VT_DATE: return "VT_DATE";
    case VT_BSTR: return "VT_BSTR"; case VT_DISPATCH: return "VT_DISPATCH"; case VT_ERROR: return "VT_ERROR";
    case VT_BOOL: return "VT_BOOL"; case VT_VARIANT: return "VT_VARIANT"; case VT_DECIMAL: return "VT_DECIMAL";
    case VT_UI1: return "VT_UI1"; case VT_I8: return "VT_I8";
    }
    return "VT_UNKNOWN";
}
static QString spy_text(vbvar v)
{
    if (v.vt & VT_ARRAY) return "Unable to represent";
    switch (v.vt) {
    case VT_EMPTY: return QString();
    case VT_NULL: return "Null";
    case VT_DISPATCH: return v.u.o ? QString("Unable to represent") : QString("Nothing");
    case VT_RECORD: return "Unable to represent";
    case VT_BOOL: return v.u.i ? "True" : "False";
    }
    vb_i32 m = vb_mark();
    QString s = QString::fromUtf8(vb_stoutf8(vb_v2s(v)));
    if (vb_errpend) { vb_err_clear_pending(); s = "Unable to represent"; }
    vb_release(m);
    return s;
}
static vbvar spy_arg(const QByteArray &a)
{
    char t = a.size() >= 2 && a[1] == ':' ? a[0] : 'S';
    QString s = QString::fromUtf8(a.size() >= 2 && a[1] == ':' ? a.mid(2) : a);
    bool ok = true;
    switch (t) {
    case 'I': return vb_v_i((vb_i16)s.toInt(&ok));
    case 'L': return vb_v_l((vb_i32)s.toLongLong(&ok));
    case 'D': return vb_v_d(s.toDouble(&ok));
    case 'F': return vb_v_f(s.toFloat(&ok));
    case 'B': return vb_v_bool(s.compare("true", Qt::CaseInsensitive) == 0 || s == "-1" || s == "1" ? -1 : 0);
    case 'Y': return vb_v_byte((vb_u8)s.toInt(&ok));
    case 'C': return vb_v_c((vb_cy)std::llround(s.toDouble(&ok) * 10000.0));
    case 'T': return vb_v_date(s.toDouble(&ok));
    case 'E': return vb_v_empty();
    }
    return vb_v_s(vb_sfromutf8(s.toUtf8().constData()));
}
static void spy_member(int id, const QList<QByteArray> &f, vb_i32 calltype)
{
    FormState *st; Ctl *c;
    if (f.size() < 3 || !spy_find(id, &st, &c)) { spy_send("err\t91\tObject variable or With block variable not set\t"); return; }
    vbobj target = c ? c->self : st->form;
    vb_i32 m = vb_mark();
    std::vector<vbvar> args;
    for (int i = 3; i < f.size(); i++) args.push_back(spy_arg(f[i]));
    vbvar r = vb_callbyname(target, vb_sfromutf8(f[2].constData()), calltype, (vb_i32)args.size(), args.data());
    if (vb_errpend) {
        vb_err_take(0);
        QByteArray num = QByteArray::number(vb_err_number()), desc = spy_field(QString::fromUtf8(vb_stoutf8(vb_err_description())));
        QByteArray src = spy_field(QString::fromUtf8(vb_stoutf8(vb_err_source())));
        vb_err_clear();
        spy_send(spy_join({ "err", num, desc, src }));
    } else spy_send(spy_join({ "ok", spy_field(spy_text(r)), spy_vtname(calltype & 1 || calltype & 2 ? r.vt : VT_EMPTY) }));
    vb_vfree(&r);
    vb_release(m);
}
/* the WriteProperties of a user control (its property bag, as the Test Container shows it) */
static void spy_bag(int id)
{
    FormState *st; Ctl *c;
    if (spy_find(id, &st, &c) && c && c->uc) {
        vbobj bag = uctl_copy_bag(c);
        if (bag) {
            PropBag *b = (PropBag *)bag->ext;
            for (const std::string &k : b->order) {
                auto it = b->written.find(k);
                if (it == b->written.end()) continue;
                auto nm = b->names.find(k);
                spy_send(spy_join({ "b", spy_field(QString::fromStdString(nm != b->names.end() ? nm->second : k)),
                                    spy_field(spy_text(it->second)), spy_vtname(it->second.vt) }));
            }
            vb_orelease(bag);
        }
    }
    spy_send("end");
}

/* ---------------------------------------------------------------- the messages (Spy++'s names) */
static QByteArray spy_keys(Qt::KeyboardModifiers k, Qt::MouseButtons b)
{
    QStringList s;
    if (b & Qt::LeftButton) s << "MK_LBUTTON";
    if (b & Qt::RightButton) s << "MK_RBUTTON";
    if (b & Qt::MiddleButton) s << "MK_MBUTTON";
    if (k & Qt::ShiftModifier) s << "MK_SHIFT";
    if (k & Qt::ControlModifier) s << "MK_CONTROL";
    return s.isEmpty() ? QByteArray("0000") : s.join('|').toUtf8();
}
class SpyFilter : public QObject {
public:
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (!spy_watch || !o->isWidgetType()) return false;
        QWidget *w = static_cast<QWidget *>(o);
        vb_i32 h = hwnd_known(w);
        if (!h || (spy_watch_h && h != spy_watch_h)) return false;
        QWidget *hw = widget_of_hwnd(h);
        if (hw != w && e->type() != QEvent::MouseButtonPress && e->type() != QEvent::MouseButtonRelease &&
            e->type() != QEvent::MouseButtonDblClick && e->type() != QEvent::MouseMove && e->type() != QEvent::KeyPress &&
            e->type() != QEvent::KeyRelease && e->type() != QEvent::Wheel)
            return false;                       /* (the inner widgets of a control: only its input) */
        QByteArray msg, par, code = "S";
        auto pos = [&](QMouseEvent *me) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            QPoint gp = me->globalPosition().toPoint(), lp = me->position().toPoint();
#else                                           /* (Qt 5.15 of the Windows programs) */
            QPoint gp = me->globalPos(), lp = me->pos();
#endif
            QPoint p = hw ? hw->mapFromGlobal(gp) : lp;
            return QByteArray("fwKeys:") + spy_keys(me->modifiers(), me->buttons()) + " xPos:" + QByteArray::number(p.x()) +
                   " yPos:" + QByteArray::number(p.y());
        };
        switch (e->type()) {
        case QEvent::MouseButtonPress: case QEvent::MouseButtonRelease: case QEvent::MouseButtonDblClick: {
            auto *me = static_cast<QMouseEvent *>(e);
            const char *b = me->button() == Qt::RightButton ? "R" : me->button() == Qt::MiddleButton ? "M" : "L";
            const char *a = e->type() == QEvent::MouseButtonPress ? "BUTTONDOWN" : e->type() == QEvent::MouseButtonRelease ? "BUTTONUP" : "BUTTONDBLCLK";
            msg = QByteArray("WM_") + b + a; par = pos(me); code = "P";
            break;
        }
        case QEvent::MouseMove: msg = "WM_MOUSEMOVE"; par = pos(static_cast<QMouseEvent *>(e)); code = "P"; break;
        case QEvent::Wheel: {
            auto *we = static_cast<QWheelEvent *>(e);
            msg = "WM_MOUSEWHEEL"; code = "P";
            par = "fwKeys:" + spy_keys(we->modifiers(), we->buttons()) + " zDelta:" + QByteArray::number(we->angleDelta().y());
            break;
        }
        case QEvent::KeyPress: case QEvent::KeyRelease: {
            auto *ke = static_cast<QKeyEvent *>(e);
            msg = e->type() == QEvent::KeyPress ? "WM_KEYDOWN" : "WM_KEYUP"; code = "P";
            par = "nVirtKey:" + QByteArray::number(vk_of_qt(ke->key(), ke->text())) + " cRepeat:1 fUp:" + (e->type() == QEvent::KeyPress ? "0" : "1");
            if (e->type() == QEvent::KeyPress && !ke->text().isEmpty() && ke->text()[0].unicode() >= 32) {
                spy_send(spy_join({ "m", QByteArray::number(++spy_seq), QByteArray::number(h), "P", msg, par }));
                msg = "WM_CHAR"; par = "chCharCode:'" + ke->text().left(1).toUtf8() + "' (" + QByteArray::number(ke->text()[0].unicode()) + ")";
            }
            break;
        }
        case QEvent::FocusIn: msg = "WM_SETFOCUS"; break;
        case QEvent::FocusOut: msg = "WM_KILLFOCUS"; break;
        case QEvent::Resize: {
            auto *re = static_cast<QResizeEvent *>(e);
            msg = "WM_SIZE"; par = "fwSizeType:SIZE_RESTORED nWidth:" + QByteArray::number(re->size().width()) + " nHeight:" +
                                   QByteArray::number(re->size().height());
            break;
        }
        case QEvent::Move: {
            auto *mv = static_cast<QMoveEvent *>(e);
            msg = "WM_MOVE"; par = "xPos:" + QByteArray::number(mv->pos().x()) + " yPos:" + QByteArray::number(mv->pos().y());
            break;
        }
        case QEvent::Paint: msg = "WM_PAINT"; par = "hdc:00000000"; code = "P"; break;
        case QEvent::Show: msg = "WM_SHOWWINDOW"; par = "fShow:True"; break;
        case QEvent::Hide: msg = "WM_SHOWWINDOW"; par = "fShow:False"; break;
        case QEvent::Close: msg = "WM_CLOSE"; break;
        case QEvent::EnabledChange: msg = "WM_ENABLE"; par = QByteArray("fEnabled:") + (w->isEnabled() ? "True" : "False"); break;
        case QEvent::WindowTitleChange: msg = "WM_SETTEXT"; par = "lpsz:\"" + spy_field(w->windowTitle()) + "\""; break;
        case QEvent::Enter: msg = "WM_MOUSEHOVER"; code = "P"; break;
        case QEvent::Leave: msg = "WM_MOUSELEAVE"; code = "P"; break;
        default: return false;
        }
        spy_send(spy_join({ "m", QByteArray::number(++spy_seq), QByteArray::number(h), code, msg, par }));
        return false;
    }
};
/* every event the runtime fires (fire: Command1_Click, Form_Load, the RaiseEvent of a user control ...) */
static void spy_event(vbobj form, const std::string &name, int argc, vbvar *argv)
{
    if (!spy_events || !spy_connected()) return;
    FormState *st = fstate(form);
    std::string n = name, obj;
    size_t u = n.rfind('_');
    if (u != std::string::npos) { obj = n.substr(0, u); n = n.substr(u + 1); }
    int id = spy_id(form, nullptr);
    for (vbobj co : st->ctls) { Ctl *c = C(co); if (c && lower(c->name.toUtf8().constData()) == obj) { id = spy_id(form, co); obj = c->name.toStdString(); break; } }
    if (obj == "form" || obj == "usercontrol" || obj == "mdiform") obj = st->def && st->def->name ? st->def->name : obj;
    QList<QByteArray> args;
    for (int i = 0; i < argc; i++) args << spy_field(spy_text(argv[i]));
    spy_send(spy_join({ "e", QByteArray::number(++spy_seq), QByteArray::number(id), spy_field(QString::fromStdString(obj)),
                        spy_field(QString::fromStdString(n)), args.join('\x1f') }));
}
/* PropertyChanged "Value" in a user control: "Property Change: Value", as the container hears it */
static void spy_propchange(Ctl *c, vbvar name)
{
    if (!spy_connected() || !c->form) return;
    spy_send(spy_join({ "e", QByteArray::number(++spy_seq), QByteArray::number(spy_id(c->form->form, c->self)),
                        spy_field(spy_ctl_name(c)), "~propchange", spy_field(spy_text(name)) }));
}
static void spy_command(const QByteArray &line)
{
    QList<QByteArray> f = line.split('\t');
    const QByteArray &c = f[0];
    int id = f.size() > 1 ? f[1].toInt() : 0;
    if (c == "tree") spy_tree();
    else if (c == "props") spy_props(id);
    else if (c == "watch") { spy_watch_h = (vb_i32)(f.size() > 1 ? f[1].toLongLong() : 0); spy_watch = true; }
    else if (c == "unwatch") spy_watch = false;
    else if (c == "events") spy_events = f.size() > 1 && f[1] != "0";
    else if (c == "get") spy_member(id, f, 2);
    else if (c == "let") spy_member(id, f, 4);
    else if (c == "call") spy_member(id, f, 1);
    else if (c == "bag") spy_bag(id);
}
static void spy_start()
{
    static bool tried = false;
    if (tried || !app) return;
    tried = true;
    const char *path = getenv("VBRT_SPY");
    if (!path || !*path || !spy_open(path)) return;
    qApp->installEventFilter(new SpyFilter(qApp));
    spy_send(spy_join({ "hello", QByteArray::number((qlonglong)QCoreApplication::applicationPid()),
                        spy_field(QCoreApplication::applicationFilePath()) }));
    spy_timer = new QTimer(qApp);
    QObject::connect(spy_timer, &QTimer::timeout, []() {
        if (!spy_read()) { spy_close(); return; }
        int nl;
        while ((nl = spy_in.indexOf('\n')) >= 0) {
            QByteArray l = spy_in.left(nl);
            spy_in.remove(0, nl + 1);
            if (l.endsWith('\r')) l.chop(1);
            if (!l.isEmpty()) spy_command(l);
            if (!spy_connected()) return;
        }
    });
    spy_timer->start(30);
}
