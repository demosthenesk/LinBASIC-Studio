/* ocxhost.inc - a user control of an .ocx made by LinBASIC Studio (Phase 21.7): its container is a program of COM
 * (a form of VB6, of LinBASIC, a page ...), which talks to it through the OLE interfaces of runtime/ocxsrv.c.
 *
 * The user control is the object of its class (made by the server's class factory: UserControl_Initialize), with its
 * window and controls (uctl_load). It has no Ctl of a form around it: its FormState keeps the site of its container
 * (st->ocx) and the calls that ask the container (vbf_ocx_cb): Extender is the container's extended control,
 * Ambient its ambient properties, PropertyChanged tells it the control has changed. Its size comes from the
 * container (SetExtent, SetObjectRects); InitProperties, or ReadProperties with the properties the container kept
 * (IPersistStreamInit, IPersistPropertyBag) come when it loads it; WriteProperties when it saves it. Its window of
 * Qt goes into the container's window (a foreign QWindow) when the container activates it in place.
 * Included by vbforms.cpp (after uctl.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QWindow>

/* the size in pixels: ScaleWidth, ScaleHeight, then its Resize (once it is loaded) */
static void ocx_size_px(vbobj uc, int pw, int ph, bool event)
{
    FormState *us = fstate(uc);
    pw = std::max(0, pw); ph = std::max(0, ph);
    double cw = pw * TPP, ch = ph * TPP;
    bool changed = cw != us->clientw || ch != us->clienth || !us->ocx_sized;
    us->clientw = cw; us->clienth = ch;
    if (us->w && (us->w->width() != pw || us->w->height() != ph)) us->w->resize(pw, ph);
    if (us->g.pw != pw || us->g.ph != ph) gfx_resize(&us->g, pw, ph);
    if (us->g.scalemode == 1) { us->g.sw = cw; us->g.sh = ch; }
    else if (us->g.scalemode != 0) gfx_rescale(&us->g);
    if (event && changed) { us->ocx_sized = true; fire_form(uc, "resize"); }
}

static vbvar ocx_self_member(vbobj o, FormState *st, const std::string &n, bool set, vbvar val, vb_i32 argc, vbvar *argv,
                             int *found)
{
    const vbf_ocx_cb *cb = st->ocx_cb;
    *found = 1;
    if (n == "extender" || n == "parent") {
        vbvar e = vb_v_empty();
        if (!cb || !cb->extender || !cb->extender(st->ocx, &e)) {
            if (!vb_errpend) vb_raise(398);     /* Client Site not available */
            return vb_v_empty();
        }
        if (n == "extender") return e;
        if (e.vt != VT_DISPATCH || !e.u.o) { vb_raise(398); return vb_v_empty(); }
        return vb_late_o(e.u.o, "Parent", VBM_GET, 0, nullptr);
    }
    if (n == "ambient") {
        if (st->ocx_loading && !st->ocx_sized) ocx_size_px(o, (int)(st->clientw / TPP), (int)(st->clienth / TPP), true);
        vbobj a = vb_onew(&CLS_AMBIENT);
        a->ext = o;
        return vb_vtmp(vb_v_obj(a));
    }
    if (n == "width" || n == "height") {
        if (!set) return vb_v_f((float)(n == "width" ? st->clientw : st->clienth));
        double w = n == "width" ? vb_v2d(val) : st->clientw, h = n == "height" ? vb_v2d(val) : st->clienth;
        if (cb && cb->size_req) cb->size_req(st->ocx, w, h);
        return vb_v_empty();
    }
    if (n == "size") {
        if (argc < 2) { vb_raise(450); return vb_v_empty(); }
        if (cb && cb->size_req) cb->size_req(st->ocx, vb_v2d(argv[0]), vb_v2d(argv[1]));
        return vb_v_empty();
    }
    if (n == "propertychanged") {
        std::string p = argc > 0 ? std::string(vb_stoutf8(vb_v2s(argv[0]))) : std::string();
        if (cb && cb->changed) cb->changed(st->ocx, p.c_str());
        if (argc > 0) drep_prop_changed(o, argv[0]);
        return vb_v_empty();
    }
    if (n == "containerhwnd") {
        if (set) { vb_raise(383); return vb_v_empty(); }
        return vb_v_l((vb_i32)(intptr_t)(cb && cb->container_hwnd ? cb->container_hwnd(st->ocx) : nullptr));
    }
    if (n == "eventsfrozen") return vb_v_bool(st->ocx_loading ? -1 : 0);
    if (n == "setfocus") { if (st->w) st->w->setFocus(); return vb_v_empty(); }
    if (n == "parentcontrols" || n == "containedcontrols") { vb_raise(438); return vb_v_empty(); }
    *found = 0;
    return vb_v_empty();
}

extern "C" void vbf_ocx_attach(vbobj uc, void *site, const vbf_ocx_cb *cb)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    st->ocx = site; st->ocx_cb = cb;
    uctl_load(uc);
}

/* InitProperties, or ReadProperties with the properties of the container (a reader of its property bag, or the
   properties of VB6's stream read before: pb) */
static int ocx_load(vbobj uc, PropBag *pb, vbf_ocx_reader rd, void *ctx)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    int pw = (int)(st->clientw / TPP), ph = (int)(st->clienth / TPP);
    ocx_size_px(uc, pw, ph, false);             /* its size, without the event yet */
    st->ocx_loading = true;
    vb_i32 m = vb_mark();
    if (rd || pb) {
        vbobj bag = vb_onew(&CLS_BAG);
        PropBag *b = pb ? pb : new PropBag;
        b->ext_read = rd; b->ext_ctx = ctx;
        b->font = st->font;
        bag->ext = b;
        vbvar a[1] = { vb_v_obj(bag) };
        fire_form(uc, "readproperties", 1, a);
    } else {
        fire_form(uc, "initproperties");
    }
    vb_release(m);
    st->ocx_loading = false;
    st->ocx_ready = true;
    if (!vb_errpend) ocx_size_px(uc, (int)(st->clientw / TPP), (int)(st->clienth / TPP), true);
    return vb_errpend ? 1 : 0;
}
extern "C" int vbf_ocx_load(vbobj uc, vbf_ocx_reader rd, void *ctx) { return ocx_load(uc, nullptr, rd, ctx); }

/* VB6's stream of the control's properties (IPersistStreamInit, propstream.inc): read (the bag for
   vbf_ocx_load_parsed, its _ExtentX / _ExtentY in HIMETRIC), and written */
extern "C" void *vbf_ocx_stream_parse(const void *d, int n, vb_i32 *extx, vb_i32 *exty)
{
    PropBag *b = new PropBag;
    if (!ps_read(b, (const unsigned char *)d, n)) { delete b; return nullptr; }
    auto ext = [&](const char *k, vb_i32 *out) {
        auto it = b->written.find(k);
        if (it != b->written.end() && out) { vb_i32 m = vb_mark(); *out = vb_v2l(it->second); vb_release(m); }
    };
    ext("_extentx", extx); ext("_extenty", exty);
    return b;
}
extern "C" void vbf_ocx_bag_free(void *b) { delete (PropBag *)b; }
extern "C" int vbf_ocx_load_parsed(vbobj uc, void *bag) { return ocx_load(uc, (PropBag *)bag, nullptr, nullptr); }
extern "C" int vbf_ocx_stream_save(vbobj uc, vb_i32 extx, vb_i32 exty, void **out, int *n)
{
    uc = vb_oid(uc);
    *out = nullptr; *n = 0;
    vb_i32 m = vb_mark();
    vbobj bag = vb_onew(&CLS_BAG);
    PropBag *b = new PropBag;
    b->font = fstate(uc)->font;
    bag->ext = b;
    vb_oaddref(bag);
    vbvar a[1] = { vb_v_obj(bag) };
    fire_form(uc, "writeproperties", 1, a);
    int err = 0;
    if (!vb_errpend) {
        QByteArray o = ps_write(b, &extx, &exty, &err);
        *out = malloc((size_t)o.size());
        if (*out) { memcpy(*out, o.constData(), (size_t)o.size()); *n = o.size(); }
    }
    vb_orelease(bag);
    vb_release(m);
    if (err && !vb_errpend) vb_raise(err);
    return vb_errpend ? 1 : 0;
}

/* a Font / Picture of the program as COM wants them (a property bag of the container: StdFont, StdPicture) */
extern "C" int vbf_font_desc(vbvar v, char *name, int nn, double *size, int *weight, int *italic, int *underline,
                             int *strike, int *charset)
{
    if (v.vt != VT_DISPATCH || !v.u.o) return 0;
    VFont *f = font_in(vb_oid(v.u.o));
    if (!f) return 0;
    snprintf(name, (size_t)nn, "%s", f->name.toUtf8().constData());
    *size = f->size; *weight = f->bold ? (f->weight > 400 ? f->weight : 700) : f->weight; *italic = f->italic;
    *underline = f->underline; *strike = f->strike; *charset = f->charset;
    return 1;
}
extern "C" vbvar vbf_font_make(const char *name, double size, int weight, int italic, int underline, int strike, int charset)
{
    VFont f;
    f.name = QString::fromUtf8(name); f.size = size; f.weight = weight; f.bold = weight >= 600;
    f.italic = italic; f.underline = underline; f.strike = strike; f.charset = charset; f.cs_given = true;
    vbobj fo = vb_onew(&CLS_FONT);
    ((FontRef *)fo->ext)->own = f;
    return vb_vtmp(vb_v_obj(fo));
}
/* a Picture as VB6 persists it ("lt", the size, a BMP): for StdPicture's IPersistStream, and back */
extern "C" int vbf_pic_bytes(vbvar v, void **out, int *n)
{
    if (v.vt != VT_DISPATCH || !v.u.o) return 0;
    Pic *p = pic_of(vb_oid(v.u.o));
    if (!p) return 0;
    QByteArray b = ps_picture_bytes(p);
    *out = malloc((size_t)b.size());
    if (!*out) return 0;
    memcpy(*out, b.constData(), (size_t)b.size()); *n = b.size();
    return 1;
}
extern "C" vbvar vbf_pic_make(const void *d, int n) { return vb_vtmp(vb_v_obj(ps_picture_parse((const unsigned char *)d, n))); }

/* the IDE's designer (ucdesign.inc): an object of a Persistable class the control wrote (its CLSID and stream) */
static void (*ocx_blob_writer)(void *ctx, const char *name, const QByteArray &blob);
extern "C" void vbf_ocx_save(vbobj uc, vbf_ocx_writer wr, void *ctx)
{
    uc = vb_oid(uc);
    vb_i32 m = vb_mark();
    vbobj bag = vb_onew(&CLS_BAG);
    PropBag *b = new PropBag;
    b->font = fstate(uc)->font;
    bag->ext = b;
    vb_oaddref(bag);
    vbvar a[1] = { vb_v_obj(bag) };
    fire_form(uc, "writeproperties", 1, a);
    if (!vb_errpend)
        for (const std::string &k : b->order) {             /* (in the order WriteProperties wrote them, as VB6) */
            auto it = b->written.find(k);
            if (it == b->written.end()) continue;
            auto nm = b->names.find(k);
            auto bl = b->blobs.find(k);
            if (bl != b->blobs.end()) {         /* (Phase 24) */
                if (ocx_blob_writer) ocx_blob_writer(ctx, nm != b->names.end() ? nm->second.c_str() : k.c_str(), bl->second);
                continue;
            }
            wr(ctx, nm != b->names.end() ? nm->second.c_str() : k.c_str(), it->second);
        }
    vb_orelease(bag);
    vb_release(m);
}

extern "C" void vbf_ocx_extent(vbobj uc, double *w, double *h)
{
    FormState *st = fstate(vb_oid(uc));
    *w = st->clientw; *h = st->clienth;
}
extern "C" void vbf_ocx_set_extent(vbobj uc, double w, double h)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    ocx_size_px(uc, (int)(w / TPP + 0.5), (int)(h / TPP + 0.5), st->ocx_ready);
}

/* in place: its window inside the container's window (parent), at x, y (pixels of that window) */
extern "C" void *vbf_ocx_show(vbobj uc, void *parent, int x, int y, int w, int h)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    QWidget *wd = st->w;
    if (!wd) return nullptr;
    static std::map<quintptr, QPointer<QWindow>> foreign;   /* the container's windows, as windows of Qt */
    QVariant ph = QVariant::fromValue((WId)(quintptr)parent);
    if (!wd->internalWinId()) {
        /* its native window made a child of the container's from the start (as ActiveQt's servers): a window of its
           own first would take the activation from the container's form (VB6: no Form_Activate then) */
        if (!wd->isWindow()) {
            wd->setParent(nullptr);
            wd->setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        }
        wd->setAttribute(Qt::WA_ShowWithoutActivating);
        wd->setWindowTitle(QString::fromUtf8(st->def && st->def->name ? st->def->name : "UserControl"));   /* (its QWindow) */
        if (QWindow *qw = wd->windowHandle()) qw->setProperty("_q_embedded_native_parent_handle", ph);
        wd->setAttribute(Qt::WA_NativeWindow);
        wd->winId();
    }
    QWindow *qw = wd->windowHandle();
    if (qw && parent && qw->property("_q_embedded_native_parent_handle") != ph) {   /* (another window of the container) */
        QPointer<QWindow> &fw = foreign[(quintptr)parent];
        if (!fw) fw = QWindow::fromWinId((WId)(quintptr)parent);
        qw->setProperty("_q_embedded_native_parent_handle", ph);
        qw->setParent(fw);
    }
    wd->setGeometry(x, y, std::max(0, w), std::max(0, h));
    ocx_size_px(uc, w, h, st->ocx_ready);
    wd->show();
    if (!st->ocx_shown) {                       /* Show, from the message queue (as a form's user control) */
        st->ocx_shown = true;
        vb_oaddref(uc);
        post([uc]() {
            FormState *s = fstate(uc);
            if (s->ocx && s->ocx_shown) fire_form(uc, "show");
            vb_orelease(uc);
        });
    }
    return (void *)(quintptr)wd->winId();
}
extern "C" void vbf_ocx_move(vbobj uc, int x, int y, int w, int h)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    if (st->w) st->w->setGeometry(x, y, std::max(0, w), std::max(0, h));
    ocx_size_px(uc, w, h, st->ocx_ready);
}
extern "C" void vbf_ocx_hide(vbobj uc)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    if (st->w) st->w->hide();                   /* (a child of the container's window still: never a window of its own) */
    if (st->ocx_shown) {
        st->ocx_shown = false;
        vb_i32 m = vb_mark(); fire_form(uc, "hide"); vb_release(m);
    }
}
extern "C" void vbf_ocx_focus(vbobj uc)
{
    FormState *st = fstate(vb_oid(uc));
    if (st->w) st->w->setFocus();
}
/* its native window goes with its container's site: the container's window may go before the object (Qt:
   "External WM_DESTROY received" otherwise) */
struct OcxWidgetDestroyer : QWidget { using QWidget::destroy; };
static void ocx_drop_native(FormState *st)
{
    if (st->w && st->w->internalWinId()) static_cast<OcxWidgetDestroyer *>(st->w.data())->destroy(true, true);
}
/* its wrapper goes (the container released it): no site any more */
extern "C" void vbf_ocx_detach(vbobj uc)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    if (st->ocx_shown) vbf_ocx_hide(uc);
    async_cancel_all(uc);
    ocx_drop_native(st);
    st->ocx = nullptr; st->ocx_cb = nullptr;
}
extern "C" void vbf_ocx_ambient_changed(vbobj uc, const char *name)
{
    uc = vb_oid(uc);
    vbvar a[1] = { vstr(QString::fromUtf8(name)) };
    vb_i32 m = vb_mark();
    fire_form(uc, "ambientchanged", 1, a);
    vb_release(m);
}
/* its picture (IViewObject2::Draw): 32-bit pixels, rows from the top */
extern "C" int vbf_ocx_image(vbobj uc, int *w, int *h, const unsigned char **bits)
{
    static QImage img;
    FormState *st = fstate(vb_oid(uc));
    if (!st->w) return 0;
    img = st->w->grab().toImage().convertToFormat(QImage::Format_RGB32);
    *w = img.width(); *h = img.height(); *bits = img.constBits();
    return !img.isNull();
}
