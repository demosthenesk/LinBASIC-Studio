/* ole.inc - the OLE container control (VB.OLE) of the forms runtime (Phase 15.5; included by vbforms.cpp)
 *
 * Decision 28/11/2026: the basic scope. The object itself lives in com.c (vb_ole_*: OleCreateFromFile, OleCreate,
 * OleCreateLinkToFile, OleLoad / OleSave on a docfile in memory, OleDraw); here: its properties as VB6 keeps them,
 * its picture on the form (SizeMode, DisplayType), DoVerb (the server edits it in its own window; a double click
 * with AutoActivate = 2), SaveToFile / ReadFromFile (VB6's layout: a header of 32 bytes - its size, the size of the
 * docfile, two FILETIMEs, 8 zero bytes - then the docfile; the position of the file stays: VB6 oracle f_olep), the
 * object of the .frx (OleObjectBlob: a header of 24 bytes, then the docfile), Updated. No in-place activation and
 * no menus of the server. On Linux: no OLE (the box; CreateEmbed 31023, the rest 31004). */

struct OleState {
    void *ole = nullptr;
    QString cls, sourcedoc, sourceitem, format, hostname;
    int typeallowed = 2, autoactivate = 2, display = 0, sizemode = 0, updateoptions = 0, verb = 0, misc = 0;
    int filenumber = 0;
};

class OleWidget : public QWidget {
public:
    Ctl *ctl;
    explicit OleWidget(Ctl *c, QWidget *parent) : QWidget(parent), ctl(c) {}
protected:
    void paintEvent(QPaintEvent *) override;
};

static void ole_event(void *ctx, int what, int code)
{
    Ctl *c = (Ctl *)ctx;
    if (!c || !c->form) return;
    if (what == 1) { if (c->w) c->w->update(); return; }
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
    st->ole = vb_ole_new(nullptr, ole_event, c);
    QString blob;
    if (st->ole && prop(p, "OleObjectBlob", &blob)) ole_from_frx(c, blob);
    if (st->ole && vb_ole_type(st->ole) != 3 && st->cls.isEmpty()) st->cls = QString::fromUtf8(vb_ole_class(st->ole));
    return w;
}

static void ole_free(Ctl *c)
{
    if (!c->ole_st) return;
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
    if (!st || !st->ole || vb_ole_type(st->ole) == 3) return;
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
}

static void ole_doverb(Ctl *c, int verb)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(31004, 0); return; }
    void *hwnd = c->w ? (void *)c->w->window()->winId() : nullptr;
    ole_raise(vb_ole_doverb(st->ole, verb, hwnd, c->w ? c->w->width() : 0, c->w ? c->w->height() : 0));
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

static void ole_embed(Ctl *c, const QString &doc, const QString &cls)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(31023, 0); return; }
    vb_i32 hr = 0;
    int e = vb_ole_create_embed(st->ole, doc.toUtf8().constData(), cls.toUtf8().constData(), &hr);
    if (e) { ole_raise(e, hr); return; }
    st->cls = QString::fromUtf8(vb_ole_class(st->ole));
    if (!doc.isEmpty()) st->sourcedoc = doc;
    ole_changed(c);
}

static void ole_link(Ctl *c, const QString &doc, const QString &item)
{
    OleState *st = c->ole_st;
    if (!st || !st->ole) { vb_ole_raise(31023, 0); return; }
    vb_i32 hr = 0;
    int e = vb_ole_create_link(st->ole, doc.toUtf8().constData(), item.toUtf8().constData(), &hr);
    if (e) { ole_raise(e, hr); return; }
    st->cls = QString::fromUtf8(vb_ole_class(st->ole));
    st->sourcedoc = doc;
    ole_changed(c);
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
    st->cls = QString::fromUtf8(vb_ole_class(st->ole));
    ole_changed(c);
}

static vbvar ole_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found)
{
    OleState *st = c->ole_st;
    *found = 1;
    if (!st) { *found = 0; return vb_v_empty(); }
    auto has = [&]() { return st->ole && vb_ole_type(st->ole) != 3; };
    auto sprop = [&](QString &v) -> vbvar { if (set) { v = qs(vb_v2s(val)); return vb_v_empty(); } return vstr(v); };
    auto iprop = [&](int &v) -> vbvar { if (set) { v = (int)vb_v2l(val); if (c->w) c->w->update(); return vb_v_empty(); } return vb_v_i((vb_i16)v); };
    if (n == "class") return sprop(st->cls);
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
    if (n == "pasteok") return vb_v_bool(0);
    if (n == "hostname") return sprop(st->hostname);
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
    if (n == "delete") { if (st->ole) vb_ole_delete(st->ole); if (c->w) c->w->update(); st->cls.clear(); return vb_v_empty(); }
    if (n == "update") { ole_raise(st->ole ? vb_ole_update(st->ole) : 31004); if (c->w) c->w->update(); return vb_v_empty(); }
    if (n == "savetofile") { ole_save_file(c, (vb_i32)arg_l(argc, argv, 0, 0)); return vb_v_empty(); }
    if (n == "readfromfile") { ole_read_file(c, (vb_i32)arg_l(argc, argv, 0, 0)); return vb_v_empty(); }
    if (n == "fetchverbs") return vb_v_empty();
    if (n == "action") {                        /* the old way: Action = n (VB3) */
        if (!set) { vb_raise(394); return vb_v_empty(); }   /* write-only (VB6 oracle f_olep) */
        switch ((int)vb_v2l(val)) {
        case 0: ole_embed(c, st->sourcedoc, st->cls); break;
        case 1: ole_link(c, st->sourcedoc, st->sourceitem); break;
        case 6: ole_raise(st->ole ? vb_ole_update(st->ole) : 31004); break;
        case 7: ole_doverb(c, st->verb); break;
        case 9: if (st->ole) ole_raise(vb_ole_close(st->ole)); break;
        case 10: if (st->ole) vb_ole_delete(st->ole); st->cls.clear(); break;
        case 11: ole_save_file(c, st->filenumber); break;
        case 12: ole_read_file(c, st->filenumber); break;
        default: break;                         /* Copy / Paste / the dialogs: not in the basic scope */
        }
        if (c->w) c->w->update();
        return vb_v_empty();
    }
    (void)kind;
    *found = 0;
    return vb_v_empty();
}
