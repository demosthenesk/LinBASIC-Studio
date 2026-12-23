/* ole.inc - the OLE container control (VB.OLE) of the forms runtime (Phase 15.5; included by vbforms.cpp)
 *
 * Decision 28/11/2026: the basic scope. The object itself lives in com.c (vb_ole_*: OleCreateFromFile, OleCreate,
 * OleCreateLinkToFile, OleLoad / OleSave on a docfile in memory, OleDraw); here: its properties as VB6 keeps them,
 * its picture on the form (SizeMode, DisplayType), DoVerb (the server edits it in its own window; a double click
 * with AutoActivate = 2), SaveToFile / ReadFromFile (VB6's layout: a header of 32 bytes - its size, the size of the
 * docfile, two FILETIMEs, 8 zero bytes - then the docfile; the position of the file stays: VB6 oracle f_olep), the
 * object of the .frx (OleObjectBlob: a header of 24 bytes, then the docfile), Updated.
 * Phase 62 (Windows; VB6 oracle VB-TESTS/DEV-62/ole62 with Word 2000, WordPad and Paint of Windows 7): in-place
 * activation (the object's window in the control, the server's menus on a form that has none of its own; the object
 * leaves when another control of the form takes the focus), Resize and GotFocus / LostFocus of the control, Object
 * runs the server, Copy / Paste / PasteOK (Action 4 / 5), InsertObjDlg / PasteSpecialDlg (Action 14 / 15: the dialogs
 * of Windows), the Updated events only for what the server does by itself, Class kept after Delete.
 * On Linux: no OLE (the box; CreateEmbed 31023, the rest 31004). */

struct OleState {
    void *ole = nullptr;
    QString cls, sourcedoc, sourceitem, format, hostname;
    QString cls_set;                            /* the Class the program (or the .frm) gave: Delete goes back to it */
    int typeallowed = 2, autoactivate = 2, display = 0, sizemode = 0, updateoptions = 0, verb = 0, misc = 0;
    int filenumber = 0;
    bool inplace = false;                       /* the object's own window is in the control (in-place active) */
    bool open = false;                          /* the server shows it in its own window: hatched, as VB6 */
    std::vector<QPointer<QAction>> menu_items;  /* the form's menus as sent to the shared menu (ole_send_menus) */
};
static std::vector<Ctl *> g_ole_inplace;      /* the controls whose object is in place now */

class OleWidget : public QWidget {
public:
    Ctl *ctl;
    explicit OleWidget(Ctl *c, QWidget *parent) : QWidget(parent), ctl(c) {}
protected:
    void paintEvent(QPaintEvent *) override;
};

static void ole_place(Ctl *c);
static void ole_event(void *ctx, int what, int code)
{
    Ctl *c = (Ctl *)ctx;
    if (!c || !c->form) return;
    if (what == 1) { if (c->w) c->w->update(); return; }
    if (what == 3) {                            /* the server's own window shown (1) or hidden (0) */
        if (c->ole_st) c->ole_st->open = code != 0;
        if (c->w) c->w->update();
        return;
    }
    if (what == 2) {                            /* in place (1) or not (0) */
        if (!c->ole_st) return;
        c->ole_st->inplace = code != 0;
        auto it = std::find(g_ole_inplace.begin(), g_ole_inplace.end(), c);
        if (code && it == g_ole_inplace.end()) g_ole_inplace.push_back(c);
        if (!code && it != g_ole_inplace.end()) g_ole_inplace.erase(it);
        if (c->w) c->w->update();
        return;
    }
    if (what == 4) {                            /* the shared menu on the form (1) or off (0): its own bar goes / comes */
        FormState *fs = c->form;
        if (!fs->menubar || fs->mdi || fs->mdichild || !fs->w) return;
        /* (the native bar of the shared menu takes the place of the form's: the canvas keeps its size - VB6's ScaleHeight
           stays, no Resize, oracle olemenu; the window's resizes of this change are not the program's) */
        fs->sizing = true;
        fs->menubar->setVisible(code ? false : menu_shown(fs));
        if (fs->w->layout()) fs->w->layout()->activate();
        /* (the controls moved up by the bar's height in the native window: the object's rectangle again, after the
           server's call that brought the shared menu - Word's ruler then falls on the form's top as in VB6) */
        if (code && c->w) QTimer::singleShot(0, c->w, [c]() { ole_place(c); });
        vbobj fo = fs->form;
        QTimer::singleShot(250, fs->w, [fo]() {
            FormState *s = fstate(fo);
            s->sizing = false;
            for (Ctl *oc : g_ole_inplace) if (oc->form == s) ole_place(oc);   /* (the window's new size: the clip) */
            if (!s->canvas) return;
            double cw = s->canvas->width() * TPP, ch = s->canvas->height() * TPP;
            if (cw == s->clientw && ch == s->clienth) return;
            s->clientw = cw; s->clienth = ch;   /* (a bar of another height: the size it has now, with its Resize) */
            align_layout(s);
            if (s->loaded && s->visible && s->shown_once) fire_form(fo, "resize");
        });
        return;
    }
    if (what == 5 || what == 6) {               /* a menu of the form chosen (5) or opened (6) in the shared menu: Click */
        OleState *st = c->ole_st;
        if (!st || code < 0 || code >= (int)st->menu_items.size() || !st->menu_items[code]) return;
        vbobj self = (vbobj)(quintptr)st->menu_items[code]->property("vbmenu").toULongLong();
        if (self) fire_ctl(C(self), "click");
        return;
    }
    vbvar a[1] = { vb_v_i((vb_i16)code) };     /* Updated(Code As Integer) */
    fire_ctl(c, "updated", 1, a);
}

static void ole_raise(int err, vb_i32 hr = 0) { if (err) vb_ole_raise(err, hr); }

/* the .frx: a header of 24 bytes (its size, the size of the docfile, two FILETIMEs), then the docfile */
static void ole_from_frx(Ctl *c, const QString &hex)
{
    QByteArray b = QByteArray::fromHex(hex.toLatin1());
    if (b.size() > 4) {                         /* (cgen: the bytes of the .frx, a 4-byte length before them) */
        quint32 l = qFromLittleEndian<quint32>(reinterpret_cast<const uchar *>(b.constData()));
        if ((qint64)l == b.size() - 4) b = b.mid(4);
    }
    if (b.size() < 6) return;
    int hdr = qFromLittleEndian<quint16>(reinterpret_cast<const uchar *>(b.constData()));
    quint32 len = qFromLittleEndian<quint32>(reinterpret_cast<const uchar *>(b.constData()) + 2);
    if (hdr < 6 || hdr + (qint64)len > b.size()) return;
    vb_ole_load(c->ole_st->ole, reinterpret_cast<const unsigned char *>(b.constData()) + hdr, (long)len);
}

static QWidget *ole_make(Ctl *c, QWidget *parent)
{
    auto *st = c->ole_st = new OleState;
    const char *const *p = c->def ? c->def->props : nullptr;
    prop(p, "Class", &st->cls);
    st->cls_set = st->cls;
    prop(p, "SourceDoc", &st->sourcedoc);
    prop(p, "SourceItem", &st->sourceitem);
    prop(p, "Format", &st->format);
    st->typeallowed = (int)propn(p, "OLETypeAllowed", 2);
    st->autoactivate = (int)propn(p, "AutoActivate", 2);
    st->display = (int)propn(p, "DisplayType", 0);
    st->sizemode = (int)propn(p, "SizeMode", 0);
    st->updateoptions = (int)propn(p, "UpdateOptions", 0);
    st->misc = (int)propn(p, "MiscFlags", 0);
    auto *w = new OleWidget(c, parent);
    w->setFocusPolicy(Qt::StrongFocus);         /* (the control takes the focus: GotFocus, VB6 oracle ole62) */
    st->ole = vb_ole_new(nullptr, ole_event, c);
    QString blob;
    if (st->ole && prop(p, "OleObjectBlob", &blob)) ole_from_frx(c, blob);
    if (st->ole && vb_ole_type(st->ole) != 3 && st->cls.isEmpty()) st->cls = QString::fromUtf8(vb_ole_class(st->ole));
    return w;
}

static void ole_free(Ctl *c)
{
    if (!c->ole_st) return;
    auto it = std::find(g_ole_inplace.begin(), g_ole_inplace.end(), c);
    if (it != g_ole_inplace.end()) g_ole_inplace.erase(it);
    vb_ole_free(c->ole_st->ole);
    delete c->ole_st;
    c->ole_st = nullptr;
}

void OleWidget::paintEvent(QPaintEvent *)
{
    QPainter pt(this);
    QColor back = ctl ? qcolor(ctl->back) : palette().color(QPalette::Window);
    pt.fillRect(rect(), back);
    int b = ctl && ctl->borderstyle ? 2 : 0;   /* BorderStyle 1: sunken, as VB6 draws the control (f_ole3) */
    if (b) {
        QRect rr = rect().adjusted(0, 0, -1, -1);
        pt.setPen(QColor(160, 160, 160)); pt.drawLine(rr.topLeft(), rr.topRight()); pt.drawLine(rr.topLeft(), rr.bottomLeft());
        pt.setPen(QColor(255, 255, 255)); pt.drawLine(rr.bottomLeft(), rr.bottomRight()); pt.drawLine(rr.topRight(), rr.bottomRight());
        rr.adjust(1, 1, -1, -1);
        pt.setPen(QColor(105, 105, 105)); pt.drawLine(rr.topLeft(), rr.topRight()); pt.drawLine(rr.topLeft(), rr.bottomLeft());
        pt.setPen(QColor(227, 227, 227)); pt.drawLine(rr.bottomLeft(), rr.bottomRight()); pt.drawLine(rr.topRight(), rr.bottomRight());
    }
    OleState *st = ctl ? ctl->ole_st : nullptr;
    if (!st || !st->ole || vb_ole_type(st->ole) == 3 || st->inplace) return;   /* (in place: the server draws it) */
    qreal r = devicePixelRatioF();
    int w = std::max(1, (int)std::lround((width() - 2 * b) * r)), h = std::max(1, (int)std::lround((height() - 2 * b) * r));
    int x = 0, y = 0, cw = w, ch = h;
    double ew, eh;
    int icon = st->display == 1;
    if (st->sizemode != 1 && vb_ole_extent(st->ole, icon, &ew, &eh)) {   /* 0 clip, 2 autosize: its own size; 3 zoom */
        int ow = std::max(1, (int)std::lround(ew / 15.0 * r)), oh = std::max(1, (int)std::lround(eh / 15.0 * r));
        if (st->sizemode == 3) {
            double k = std::min((double)w / ow, (double)h / oh);
            cw = std::max(1, (int)(ow * k)); ch = std::max(1, (int)(oh * k));
        } else { cw = ow; ch = oh; }
    }
    QImage img(w, h, QImage::Format_ARGB32);
    QRgb bk = back.rgb();
    if (vb_ole_render(st->ole, icon, w, h, x, y, cw, ch, (unsigned)(bk & 0xFFFFFF), reinterpret_cast<unsigned *>(img.bits()))) {
        img.setDevicePixelRatio(r);
        pt.drawImage(b, b, img);
    }
    if (st->open && vb_ole_running(st->ole)) {   /* open in the server's window: VB6 hatches the object (its shot ole62 insdlg) */
        pt.fillRect(rect().adjusted(b, b, -b, -b), QBrush(QColor(0, 0, 0), Qt::BDiagPattern));
    }
}

/* the site of in-place activation: the native window the control is in (the form's: VB6 puts the object's window in
   the form, where Word draws its ruler and hatching around the control) and the control's rectangle in it */
static void ole_place(Ctl *c)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole || !c->w) return;
    QWidget *np = c->w->nativeParentWidget();
    if (!np) np = c->w->window();
    qreal r = np->devicePixelRatioF();
    QPoint p = c->w->mapTo(np, QPoint(0, 0));
    /* the object's rectangle by SizeMode, as its picture: 0 Clip and 2 AutoSize its own size (Word at 100%, the hatching
       around its text - VB6 oracle ole62 "show"), 1 Stretch the control, 3 Zoom the control's size kept in proportion */
    int w = (int)std::lround(c->w->width() * r), h = (int)std::lround(c->w->height() * r);
    double ew, eh;
    if (st->sizemode != 1 && vb_ole_extent(st->ole, 0, &ew, &eh) && ew > 0 && eh > 0) {
        int ow = std::max(1, (int)std::lround(ew / 15.0 * r)), oh = std::max(1, (int)std::lround(eh / 15.0 * r));
        if (st->sizemode == 3) {
            double k = std::min((double)w / ow, (double)h / oh);
            w = std::max(1, (int)(ow * k)); h = std::max(1, (int)(oh * k));
        } else { w = ow; h = oh; }
    }
    vb_ole_place(st->ole, (void *)np->winId(), (int)std::lround(p.x() * r), (int)std::lround(p.y() * r), w, h,
                 (int)std::lround(np->width() * r), (int)std::lround(np->height() * r));
}

/* Phase 62b: the form's menus for the shared menu of the object in place, as VB6 merges them (oracle
   VB-TESTS/DEV-62b/olemenu with Word 2000): the top menus by their NegotiatePosition (1 Left, 2 Middle, 3 Right; 0 and
   hidden ones not there), their items as the form has them now ("&New\tCtrl+N", checked, disabled); the menus are read
   from the form's menu bar (menus loaded at run time too) */
static QString ole_menu_text(Ctl *m)
{
    QString t = m->caption;
    if (!m->shortcut.isEmpty()) t += "\t" + shortcut_of(m->shortcut).toString(QKeySequence::PortableText);
    return t;
}
struct OleMenuSpec { std::vector<int> lv, fl, gr; std::vector<QByteArray> tx; };
static void ole_menu_walk(QWidget *w, int level, OleState *st, OleMenuSpec &s)
{
    for (QAction *a : w->actions()) {
        vbobj self = (vbobj)(quintptr)a->property("vbmenu").toULongLong();
        if (!self) continue;
        Ctl *m = C(self);
        int f = (m->checked ? 1 : 0) | (m->enabled ? 0 : 2) | (a->isSeparator() ? 4 : 0) | (a->menu() ? 8 : 0) | (m->visible ? 0 : 16);
        s.lv.push_back(level); s.fl.push_back(f);
        s.gr.push_back(level == 0 && m->def ? (int)propn(m->def->props, "NegotiatePosition", 0) : 0);
        s.tx.push_back(ole_menu_text(m).toUtf8());
        st->menu_items.push_back(a);
        if (a->menu()) ole_menu_walk(a->menu(), level + 1, st, s);
    }
}
static void ole_send_menus(Ctl *c)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) return;
    OleMenuSpec s;
    st->menu_items.clear();
    if (c->form && c->form->menubar) ole_menu_walk(c->form->menubar, 0, st, s);
    std::vector<const char *> t;
    for (auto &b : s.tx) t.push_back(b.constData());
    vb_ole_menus(st->ole, (int)s.lv.size(), s.lv.data(), s.fl.data(), s.gr.data(), t.data());
}
/* a menu of the form changed (menu_apply): the shared menu of an object in place follows, as VB6's */
static void ole_menus_changed(FormState *fs)
{
    for (Ctl *c : g_ole_inplace) if (c->form == fs) ole_send_menus(c);
}

/* the HostName, NegotiateMenus of the form (False: its own menus stay, the server's are not shown) and its menus */
static void ole_options(Ctl *c)
{
    OleState *st = c->ole_st;
    bool nego = !(c->form && c->form->def && propn(c->form->def->props, "NegotiateMenus", -1) == 0);
    vb_ole_options(st->ole, st->hostname.isEmpty() ? nullptr : st->hostname.toUtf8().constData(), nego);
    ole_send_menus(c);
}

static void ole_doverb(Ctl *c, int verb)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(31004, 0); return; }
    if (vb_ole_type(st->ole) == 3) { vb_ole_raise(31004, 0); return; }
    /* the control's own window: the site of in-place activation (Word in the form); the focus to the control first, as
       VB6 (the object leaves when another control takes it: ole_focus_moved) */
    if (c->w && c->w->isVisible() && c->w->window()->isActiveWindow()) c->w->setFocus(Qt::OtherFocusReason);
    ole_place(c);
    ole_options(c);
    ole_raise(vb_ole_doverb(st->ole, verb, nullptr, 0, 0));
}

static void ole_resized(Ctl *c)
{
    OleState *st = c->ole_st;
    if (st && st->inplace) ole_place(c);
}

static void ole_focus_moved(QWidget *now)
{
    if (g_ole_inplace.empty() || !now) return;
    std::vector<Ctl *> cs = g_ole_inplace;
    for (Ctl *c : cs) {
        if (!c->w || !c->ole_st || now == c->w || c->w->isAncestorOf(now) || now->window() != c->w->window()) continue;
        vb_ole_deactivate(c->ole_st->ole);
    }
}

/* Resize(HeightNew, WidthNew): the size the new object wants, in the container's units (VB6 oracle ole62: during
   CreateEmbed / CreateLink / ReadFromFile / Paste, before they return) */
static void ole_fire_resize(Ctl *c)
{
    OleState *st = c->ole_st;
    double ew = c->width, eh = c->height;
    if (st && st->ole) vb_ole_extent(st->ole, st->display == 1, &ew, &eh);
    vbvar a[2] = { vb_v_f((float)from_twips(c, eh, true, false)), vb_v_f((float)from_twips(c, ew, false, false)) };
    fire_ctl(c, "resize", 2, a);
}

static void ole_dblclick(Ctl *c)
{
    if (c->ole_st && c->ole_st->autoactivate == 2 && vb_ole_type(c->ole_st->ole) != 3) ole_doverb(c, 0);
}

static void ole_changed(Ctl *c)
{
    OleState *st = c->ole_st;
    if (st->sizemode == 2 && st->ole) {        /* AutoSize: the control takes the size of the object */
        double ew, eh;
        if (vb_ole_extent(st->ole, st->display == 1, &ew, &eh)) { c->width = std::round(ew); c->height = std::round(eh); ctl_geometry(c); }
    }
    if (c->w) c->w->update();
}

/* a new object came (CreateEmbed, CreateLink, ReadFromFile, Paste, Paste Special; Insert Object: no Resize, VB6 oracle
   ole62 insdlg) */
static void ole_new_object(Ctl *c, bool resize = true)
{
    OleState *st = c->ole_st;
    st->cls = QString::fromUtf8(vb_ole_class(st->ole));
    st->open = false;
    if (!st->hostname.isEmpty()) ole_options(c);
    if (resize) ole_fire_resize(c);
    ole_changed(c);
}

static void ole_embed(Ctl *c, const QString &doc, const QString &cls)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(31023, 0); return; }
    vb_i32 hr = 0;
    int e = vb_ole_create_embed(st->ole, doc.toUtf8().constData(), cls.toUtf8().constData(), &hr);
    if (e) { ole_raise(e, hr); return; }
    if (!doc.isEmpty()) st->sourcedoc = doc;
    ole_new_object(c);
}

static void ole_link(Ctl *c, const QString &doc, const QString &item)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(31023, 0); return; }
    vb_i32 hr = 0;
    int e = vb_ole_create_link(st->ole, doc.toUtf8().constData(), item.toUtf8().constData(), &hr);
    if (e) { ole_raise(e, hr); return; }
    st->sourcedoc = doc;
    ole_new_object(c);
}

static void le32(unsigned char *p, quint32 v) { qToLittleEndian<quint32>(v, p); }

static void ole_save_file(Ctl *c, vb_i32 fileno)
{
    OleState *st = c->ole_st;
    unsigned char *data = nullptr; long n = 0;
    int e = st && st->ole ? vb_ole_save(st->ole, &data, &n) : 31004;
    if (e) { ole_raise(e); return; }
    QByteArray out(32, 0);
    unsigned char *h = reinterpret_cast<unsigned char *>(out.data());
    le32(h, 32); le32(h + 4, (quint32)n);
    quint64 ft = (quint64)(QDateTime::currentMSecsSinceEpoch() + 11644473600000LL) * 10000ULL;   /* FILETIME */
    le32(h + 8, (quint32)ft); le32(h + 12, (quint32)(ft >> 32)); le32(h + 16, (quint32)ft); le32(h + 20, (quint32)(ft >> 32));
    out.append(reinterpret_cast<const char *>(data), (int)n);
    free(data);
    vb_file_rawio(fileno, 1, out.data(), out.size());
}

static void ole_read_file(Ctl *c, vb_i32 fileno)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(31023, 0); return; }
    unsigned char h[8];
    /* (VB6 oracle f_ole2: an empty file, or what is not one of SaveToFile: 31037 Error loading from file) */
    if (vb_file_rawio(fileno, 0, h, 8) != 8) { if (!vb_errpend) vb_ole_raise(31037, 0); return; }
    quint32 hdr = qFromLittleEndian<quint32>(h), len = qFromLittleEndian<quint32>(h + 4);
    if (hdr < 8 || hdr > 4096 || len > 0x7FFFFFF) { vb_ole_raise(31037, 0); return; }
    QByteArray all((int)(hdr + len), 0);
    if (vb_file_rawio(fileno, 0, all.data(), all.size()) != all.size()) { if (!vb_errpend) vb_ole_raise(31037, 0); return; }
    int e = vb_ole_load(st->ole, reinterpret_cast<const unsigned char *>(all.constData()) + hdr, (long)len);
    if (e) { ole_raise(e); return; }
    ole_new_object(c);
}

/* Copy / Paste (Action 4 / 5) and the dialogs (InsertObjDlg, PasteSpecialDlg; Action 14 / 15) */
static void ole_copy(Ctl *c) { OleState *st = c->ole_st; ole_raise(st && st->ole ? vb_ole_copy(st->ole) : 31004); }
static void ole_paste(Ctl *c)
{
    OleState *st = c->ole_st;
    int e = st && st->ole ? vb_ole_paste(st->ole, st->typeallowed) : 31007;
    if (e) { ole_raise(e); if (c->w) c->w->update(); return; }
    ole_new_object(c);
}
static void ole_dialog(Ctl *c, bool paste)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(paste ? 31007 : 31023, 0); return; }
    ole_place(c);                               /* (the site of the new object's first verb) */
    void *hwnd = nullptr;
    int icon = st->display == 1;
    ole_options(c);
    int e = paste ? vb_ole_pastedlg(st->ole, hwnd, st->typeallowed, &icon) : vb_ole_insertdlg(st->ole, hwnd, st->typeallowed, &icon);
    if (e < 0) return;                          /* Cancel: no error, the object before stays */
    if (e) { ole_raise(e); return; }
    st->display = icon;
    ole_new_object(c, paste);                   /* (Paste Special: Resize, Insert Object: none - VB6 oracles DEV-62b/oledlg
                                                   pasteword, DEV-62/ole62 insdlg) */
}

static vbvar ole_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found)
{
    OleState *st = c->ole_st;
    *found = 1;
    if (!st) { *found = 0; return vb_v_empty(); }
    auto has = [&]() { return st->ole && vb_ole_type(st->ole) != 3; };
    auto sprop = [&](QString &v) -> vbvar { if (set) { v = qs(vb_v2s(val)); return vb_v_empty(); } return vstr(v); };
    auto iprop = [&](int &v) -> vbvar { if (set) { v = (int)vb_v2l(val); if (c->w) c->w->update(); return vb_v_empty(); } return vb_v_i((vb_i16)v); };
    if (n == "class") { vbvar r = sprop(st->cls); if (set) st->cls_set = st->cls; return r; }
    if (n == "sourcedoc") return sprop(st->sourcedoc);
    if (n == "sourceitem") return sprop(st->sourceitem);
    if (n == "format") return sprop(st->format);
    if (n == "oletypeallowed") return iprop(st->typeallowed);
    if (n == "autoactivate") return iprop(st->autoactivate);
    if (n == "displaytype") return iprop(st->display);
    if (n == "sizemode") { vbvar r = iprop(st->sizemode); if (set) ole_changed(c); return r; }
    if (n == "updateoptions") return iprop(st->updateoptions);
    if (n == "verb") return iprop(st->verb);
    if (n == "miscflags") return iprop(st->misc);
    if (n == "filenumber") return iprop(st->filenumber);
    if (n == "oletype") { if (set) { vb_raise(383); return vb_v_empty(); } return vb_v_i((vb_i16)(st->ole ? vb_ole_type(st->ole) : 3)); }
    if (n == "appisrunning") {
        if (set) { if (vb_v2bool(val) && has()) ole_doverb(c, -1 /* OLEIVERB_SHOW */); return vb_v_empty(); }
        return vb_v_bool(has() && vb_ole_running(st->ole) ? -1 : 0);
    }
    if (n == "pasteok") return vb_v_bool(vb_ole_pasteok(st->ole, st->typeallowed) ? -1 : 0);
    if (n == "hostname") { vbvar r = sprop(st->hostname); if (set && st->ole) ole_options(c); return r; }
    if (n == "data" || n == "datatext") { vb_ole_raise(31008, 0); return vb_v_empty(); }
    if (n == "objectverbscount") {
        int k = st->ole ? vb_ole_verbs(st->ole) : -1;
        if (k < 0) { vb_ole_raise(31004, 0); return vb_v_empty(); }
        return vb_v_l(k);
    }
    if (n == "objectverbs" || n == "objectverbflags") {
        int k = st->ole ? vb_ole_verbs(st->ole) : -1, fl = 0;
        if (k < 0) { vb_ole_raise(31004, 0); return vb_v_empty(); }
        long i = arg_l(argc, argv, 0, 0);
        const char *v = vb_ole_verb(st->ole, (int)i, &fl);
        if (!v) { vb_raise(381); return vb_v_empty(); }   /* Invalid property array index */
        return n == "objectverbs" ? vstr(QString::fromUtf8(v)) : vb_v_l(fl);
    }
    if (n == "object" || n == "lpoleobject") {
        if (!has()) { vb_ole_raise(31004, 0); return vb_v_empty(); }   /* No object */
        if (n == "lpoleobject") return vb_v_l(0);
        vbobj o = vb_ole_object(st->ole);
        return vb_vtmp(vb_v_obj(o));
    }
    if (n == "createembed") { ole_embed(c, argc > 0 ? arg_s(argc, argv, 0) : st->sourcedoc, argc > 1 ? arg_s(argc, argv, 1) : st->cls); return vb_v_empty(); }
    if (n == "createlink") { ole_link(c, argc > 0 ? arg_s(argc, argv, 0) : st->sourcedoc, argc > 1 ? arg_s(argc, argv, 1) : st->sourceitem); return vb_v_empty(); }
    if (n == "doverb") { ole_doverb(c, (int)arg_l(argc, argv, 0, st->verb)); return vb_v_empty(); }
    if (n == "close") { if (st->ole) ole_raise(vb_ole_close(st->ole)); return vb_v_empty(); }
    /* Delete: Class goes back to the one the program gave (VB6 oracles: ole62 "action" keeps the Class it set,
       DEV-62b/oledlg pasteok2 - the class of an object made from a file - is "" after Delete) */
    if (n == "delete") { if (st->ole) vb_ole_delete(st->ole); st->cls = st->cls_set; if (c->w) c->w->update(); return vb_v_empty(); }
    if (n == "copy") { ole_copy(c); return vb_v_empty(); }   /* (Phase 62b: the methods, as Action 4 / 5) */
    if (n == "paste") { ole_paste(c); if (c->w) c->w->update(); return vb_v_empty(); }
    if (n == "insertobjdlg") { ole_dialog(c, false); return vb_v_empty(); }
    if (n == "pastespecialdlg") { ole_dialog(c, true); return vb_v_empty(); }
    if (n == "update") { ole_raise(st->ole ? vb_ole_update(st->ole) : 31004); if (c->w) c->w->update(); return vb_v_empty(); }
    if (n == "savetofile") { ole_save_file(c, (vb_i32)arg_l(argc, argv, 0, 0)); return vb_v_empty(); }
    if (n == "readfromfile") { ole_read_file(c, (vb_i32)arg_l(argc, argv, 0, 0)); return vb_v_empty(); }
    if (n == "fetchverbs") return vb_v_empty();
    if (n == "action") {                        /* the old way: Action = n (VB3) */
        if (!set) { vb_raise(394); return vb_v_empty(); }   /* write-only (VB6 oracle f_olep) */
        switch ((int)vb_v2l(val)) {
        case 0: ole_embed(c, st->sourcedoc, st->cls); break;
        case 1: ole_link(c, st->sourcedoc, st->sourceitem); break;
        case 4: ole_copy(c); break;
        case 5: ole_paste(c); break;
        case 6: ole_raise(st->ole ? vb_ole_update(st->ole) : 31004); break;
        case 7: ole_doverb(c, st->verb); break;
        case 9: if (st->ole) ole_raise(vb_ole_close(st->ole)); break;
        case 10: if (st->ole) vb_ole_delete(st->ole); st->cls = st->cls_set; break;
        case 11: ole_save_file(c, st->filenumber); break;
        case 12: ole_read_file(c, st->filenumber); break;
        case 14: ole_dialog(c, false); break;
        case 15: ole_dialog(c, true); break;
        default: break;                         /* 17 FetchVerbs: the verbs are always fetched; 18 SaveToOle1File */
        }
        if (c->w) c->w->update();
        return vb_v_empty();
    }
    (void)kind;
    *found = 0;
    return vb_v_empty();
}
