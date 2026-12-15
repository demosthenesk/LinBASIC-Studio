/* ucdesign.inc - a user control of the program drawn for the form designer of the IDE (issue #5): VB6's designer
 * runs the code of a project's user controls on the forms it shows (oracle DEV-21/ucdes: Initialize, ReadProperties
 * with Ambient.UserMode False, Resize, WriteProperties, Show, Paint; its Timers run). The IDE compiles the project
 * and runs it with LBVC_UC_DESIGN=<request file>: main() calls vbf_uc_design after the user controls are registered,
 * which makes the control as an .ocx's container would (ocxhost.inc: its Ambient and Extender from the designer),
 * writes its picture and ends the program before its startup form or Sub Main.
 *
 * The request (UTF-8, a line each, fields by tabs):
 *   class  Project.UserControl         size  <width> <height> (twips)     out  <the .png>
 *   name   <the control's name>        pos   <left> <top>                 new  1 (InitProperties, not ReadProperties)
 *   wait   <ms of events before the picture>                              prop <name> <typed value: s..., n...>
 * The answer (stdout): "saved <name> <typed value>" for each property of WriteProperties, then "ok <w> <h>"; or
 * "error <number> <description>" (exit 3).
 * Included by vbforms.cpp (after ocxhost.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QElapsedTimer>

struct UcDesign {
    std::string name;
    double x = 0, y = 0, w = 2400, h = 1200;
    vbobj uc = nullptr, ext = nullptr;
};

static int ucd_ambient(void *site, const char *name, vbvar *out)
{
    UcDesign *d = (UcDesign *)site;
    std::string n = lower(name);
    if (n == "usermode") { *out = vb_v_bool(0); return 1; }        /* the designer's */
    if (n == "displayname") { *out = vstr(QString::fromUtf8(d->name.c_str())); return 1; }
    return 0;                                   /* the rest as a form says them */
}
static void ucd_size_req(void *site, double w, double h)
{
    UcDesign *d = (UcDesign *)site;
    d->w = w; d->h = h;
    if (d->uc) vbf_ocx_set_extent(d->uc, w, h);
}
/* the Extender of the designer: the control's name and place */
static vbvar ucd_ext_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    (void)argc;
    UcDesign *d = (UcDesign *)vb_oid(o)->ext;
    std::string n = lower(name);
    *found = 1;
    if (kind == VBM_LET || kind == VBM_SET) {
        vbvar v = argc > 0 ? argv[argc - 1] : vb_v_empty();
        if (n == "width") ucd_size_req(d, vb_v2d(v), d->h);
        else if (n == "height") ucd_size_req(d, d->w, vb_v2d(v));
        else if (n == "left") d->x = vb_v2d(v);
        else if (n == "top") d->y = vb_v2d(v);
        return vb_v_empty();
    }
    if (n == "name") return vstr(QString::fromUtf8(d->name.c_str()));
    if (n == "left") return vb_v_f((float)d->x);
    if (n == "top") return vb_v_f((float)d->y);
    if (n == "width") return vb_v_f((float)d->w);
    if (n == "height") return vb_v_f((float)d->h);
    if (n == "visible" || n == "enabled" || n == "tabstop") return vb_v_bool(-1);
    if (n == "tag" || n == "tooltiptext" || n == "datafield" || n == "datamember") return vstr(QString());
    if (n == "index") { vb_raise(343); return vb_v_empty(); }      /* not an element of an array */
    if (n == "parent" || n == "container" || n == "datasource") return vb_vtmp(vb_v_obj(nullptr));
    if (n == "tabindex" || n == "helpcontextid" || n == "whatsthishelpid" || n == "dragmode") return vb_v_i(0);
    if (n == "move" || n == "zorder" || n == "setfocus" || n == "drag" || n == "showwhatsthis") return vb_v_empty();
    *found = 0;
    return vb_v_empty();
}
static const vb_class CLS_UCDEXT = { "Extender", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                     nullptr, nullptr, nullptr, ucd_ext_member, nullptr };
static int ucd_extender(void *site, vbvar *out)
{
    UcDesign *d = (UcDesign *)site;
    if (!d->ext) { d->ext = vb_onew(&CLS_UCDEXT); d->ext->ext = d; vb_oaddref(d->ext); }
    *out = vb_vtmp(vb_v_obj(d->ext));
    return 1;
}
static const vbf_ocx_cb UCD_CB = { ucd_ambient, ucd_extender, nullptr, ucd_size_req, nullptr };

[[noreturn]] static void ucd_fail()
{
    vb_err_take(0);
    vb_i32 m = vb_mark();
    QString t = QString::fromUtf8(vb_stoutf8(vb_err_description())).replace('\t', ' ').replace('\n', ' ');
    printf("error\t%d\t%s\n", (int)vb_err_number(), t.toUtf8().constData());
    vb_release(m);
    fflush(stdout);
    std::_Exit(3);
}
static void ucd_saved(void *ctx, const char *name, vbvar v)
{
    (void)ctx;
    vb_i32 m = vb_mark();
    if (v.vt == VT_BSTR) {
        QString s = qs(v.u.s);
        if (s.contains('\t') || s.contains('\r') || s.contains('\n'))
            printf("saved\t%s\to\n", name);    /* (lines of its own: the .frm keeps it, in its .frx) */
        else printf("saved\t%s\ts%s\n", name, s.toUtf8().constData());
    } else if (v.vt == VT_DISPATCH || (v.vt & VT_ARRAY))
        printf("saved\t%s\to\n", name);        /* a Font, a Picture, bytes: written - as the .frm has it */
    else if (v.vt == VT_BOOL) printf("saved\t%s\tn%d\n", name, v.u.i ? -1 : 0);
    else if (v.vt != VT_DISPATCH && v.vt != VT_EMPTY && v.vt != VT_NULL && !(v.vt & VT_ARRAY)) {
        double x = vb_v2d(v);
        if (x == (double)(long long)x) printf("saved\t%s\tn%lld\n", name, (long long)x);
        else printf("saved\t%s\tn%.17g\n", name, x);
    }
    vb_release(m);
    vb_err_clear_pending();                     /* (a value it could not give as a number) */
}

/* an object of a Persistable class (Phase 24): "saved P c{CLSID}", then its own properties as "P.X", "P.Child" ...
   (the IDE writes them as BeginProperty P {CLSID}, as VB6's designer does: oracle DEV-24/uc1) */
static void ucd_blob(void *ctx, const char *name, const QByteArray &blob)
{
    if (blob.size() < 16) return;
    QByteArray pre = QByteArray(name).replace('\t', ' ');
    printf("saved\t%s\tc%s\n", pre.constData(), ps_guid_text((const unsigned char *)blob.constData()).toUtf8().constData());
    PropBag tmp;
    tmp.inner = true;
    if (blob.size() > 16) ps_read(&tmp, (const unsigned char *)blob.constData() + 16, blob.size() - 16);
    for (const std::string &k : tmp.order) {
        auto nm = ps_case.find(k);              /* (the stream has the names in lower case) */
        QByteArray sub = pre + "." + QByteArray((nm != ps_case.end() ? nm->second : k).c_str());
        auto bl = tmp.blobs.find(k);
        if (bl != tmp.blobs.end()) { ucd_blob(ctx, sub.constData(), bl->second); continue; }
        auto it = tmp.written.find(k);
        if (it != tmp.written.end()) ucd_saved(ctx, sub.constData(), it->second);
    }
}

/* LBVC_UC_MAKE=<request>: VB6's Make and Run keep the properties of each user control of the project on a form as
 * the control's WriteProperties writes them, not as the .frm has them (oracle VB-TESTS/AXIS-TB2: axisdj's vbButton
 * reads ThemeColor with the default 1000 and writes it with the default 4210752; its 4210752 of the .frm is not
 * written, and VB6's program reads 1000). The compiler (makebags.py) asks the program for them: for each control of
 * the request (blocks apart by a line "next"), Initialize, ReadProperties of the .frm's properties with
 * Ambient.UserMode False, Resize, WriteProperties, Terminate - no window shown, no Paint.
 * The answer: "begin <n>", "saved <name> <typed value>" ... ("o": written, an object or bytes: the .frm's stands),
 * then "ok" or "error <number> <description>" for each block; the program ends. */
/* a run-time error that the user control does not handle (in its Resize, a Property Let ...): the block's answer, then
   on (VB6's Make says it and goes on; an error box here is offscreen and would wait for ever) */
static int ucd_error(vb_i32 n, const char *d)
{
    QString t = QString::fromUtf8(d ? d : "").replace('\t', ' ').replace('\n', ' ');
    printf("error\t%d\t%s\n", (int)n, t.toUtf8().constData());
    fflush(stdout);
    return 1;
}
struct UcMakeBlock {
    std::string cls, name;
    double x = 0, y = 0, w = 2400, h = 1200;
    std::vector<std::string> kv;
    std::vector<const char *> props;
};
static void ucd_make(const char *req)
{
    QFile f(QString::fromUtf8(req));
    if (!f.open(QIODevice::ReadOnly)) { printf("error\t53\tFile not found\n"); fflush(stdout); std::_Exit(3); }
    static std::vector<UcMakeBlock> blocks(1);
    for (const QByteArray &raw : f.readAll().split('\n')) {
        QList<QByteArray> p = raw.split('\t');
        for (QByteArray &x : p) x = x.trimmed();
        if (p.isEmpty()) continue;
        const QByteArray &k = p[0];
        if (k == "next") { blocks.emplace_back(); continue; }
        if (p.size() < 2) continue;
        UcMakeBlock &b = blocks.back();
        if (k == "class") b.cls = p[1].toStdString();
        else if (k == "name") b.name = p[1].toStdString();
        else if (k == "size" && p.size() > 2) { b.w = p[1].toDouble(); b.h = p[2].toDouble(); }
        else if (k == "pos" && p.size() > 2) { b.x = p[1].toDouble(); b.y = p[2].toDouble(); }
        else if (k == "prop" && p.size() > 2) {
            QByteArray v = raw.mid(raw.indexOf('\t', raw.indexOf('\t') + 1) + 1);   /* (its own spaces kept) */
            while (v.endsWith('\r')) v.chop(1);
            b.kv.push_back(p[1].toStdString());
            b.kv.push_back(v.toStdString());
        }
    }
    ensure_app();
    vb_unhandled_hook = ucd_error;
    for (size_t i = 0; i < blocks.size(); i++) {
        UcMakeBlock &b = blocks[i];
        if (b.cls.empty()) continue;
        for (const std::string &s : b.kv) b.props.push_back(s.c_str());
        b.props.push_back(nullptr);
        printf("begin\t%d\n", (int)i);
        fflush(stdout);
        const vb_class *cls = uctl_class(b.cls.c_str());
        if (!cls) { printf("error\t429\tno user control %s\n", b.cls.c_str()); fflush(stdout); continue; }
        UcDesign *d = new UcDesign;             /* (its site: the control may keep its Extender) */
        d->name = b.name; d->x = b.x; d->y = b.y; d->w = b.w; d->h = b.h;
        vb_i32 m = vb_mark();
        vbobj uc = vb_onew(cls);                /* UserControl_Initialize */
        if (uc && !vb_errpend) {
            vb_oaddref(uc);
            d->uc = uc = vb_oid(uc);
            vbf_ocx_attach(uc, d, &UCD_CB);
            FormState *st = fstate(uc);
            st->clientw = d->w; st->clienth = d->h;
            /* VB6's Make: Initialize, Resize, ReadProperties, WriteProperties (VB6 oracle VB-TESTS/DEV-FTA: UCT.ctl
               with VB6.EXE /make) */
            ocx_size_px(uc, (int)std::lround(st->clientw / TPP), (int)std::lround(st->clienth / TPP), true);
            st->ocx_sized = true;
            PropBag *pb = new PropBag;
            pb->props = b.props.data();
            if (!vb_errpend) ocx_load(uc, pb, nullptr, nullptr);   /* ReadProperties (Ambient.UserMode False) */
            st->ocx_sized = false;
            if (!vb_errpend) { ocx_blob_writer = ucd_blob; vbf_ocx_save(uc, ucd_saved, nullptr); }   /* WriteProperties */
        } else uc = nullptr;
        if (vb_errpend) {
            vb_err_take(0);
            vb_i32 m2 = vb_mark();
            QString t = QString::fromUtf8(vb_stoutf8(vb_err_description())).replace('\t', ' ').replace('\n', ' ');
            printf("error\t%d\t%s\n", (int)vb_err_number(), t.toUtf8().constData());
            vb_release(m2);
            vb_err_clear_pending();
        } else printf("ok\n");
        fflush(stdout);
        if (uc) {                               /* the designer lets it go: Terminate */
            vbf_ocx_detach(uc);
            if (d->ext) { d->ext->ext = nullptr; vb_orelease(d->ext); d->ext = nullptr; }
            d->uc = nullptr;
            vb_orelease(uc);
        }
        vb_err_clear_pending();
        vb_release(m);
    }
    fflush(stdout);
    fflush(stderr);
    vb_end();
}

extern "C" void vbf_uc_design(void)
{
    if (const char *mk = getenv("LBVC_UC_MAKE")) if (*mk) ucd_make(mk);
    const char *req = getenv("LBVC_UC_DESIGN");
    if (!req || !*req) return;
    QFile f(QString::fromUtf8(req));
    if (!f.open(QIODevice::ReadOnly)) { printf("error\t53\tFile not found\n"); fflush(stdout); std::_Exit(3); }
    static UcDesign d;
    std::string clsname, out;
    bool fresh = false;
    int wait = 0;
    static std::vector<std::string> keep;       /* the properties as the .frm has them (PropBag.props) */
    for (const QByteArray &raw : f.readAll().split('\n')) {
        QList<QByteArray> p = raw.split('\t');
        for (QByteArray &x : p) x = x.trimmed();
        if (p.size() < 2) continue;
        const QByteArray &k = p[0];
        if (k == "class") clsname = p[1].toStdString();
        else if (k == "name") d.name = p[1].toStdString();
        else if (k == "out") out = p[1].toStdString();
        else if (k == "new") fresh = p[1] == "1";
        else if (k == "wait") wait = p[1].toInt();
        else if (k == "size" && p.size() > 2) { d.w = p[1].toDouble(); d.h = p[2].toDouble(); }
        else if (k == "pos" && p.size() > 2) { d.x = p[1].toDouble(); d.y = p[2].toDouble(); }
        else if (k == "prop" && p.size() > 2) {
            QByteArray v = raw.mid(raw.indexOf('\t', raw.indexOf('\t') + 1) + 1);   /* (its own spaces kept) */
            while (v.endsWith('\r')) v.chop(1);
            keep.push_back(p[1].toStdString());
            keep.push_back(v.toStdString());
        }
    }
    static std::vector<const char *> props;
    for (const std::string &s : keep) props.push_back(s.c_str());
    props.push_back(nullptr);
    const vb_class *cls = uctl_class(clsname.c_str());
    if (!cls) { printf("error\t429\tno user control %s\n", clsname.c_str()); fflush(stdout); std::_Exit(3); }
    ensure_app();
    vb_i32 m = vb_mark();
    vbobj uc = vb_onew(cls);                    /* UserControl_Initialize */
    if (vb_errpend || !uc) ucd_fail();
    vb_oaddref(uc);
    d.uc = uc = vb_oid(uc);
    vbf_ocx_attach(uc, &d, &UCD_CB);
    FormState *st = fstate(uc);
    st->clientw = d.w; st->clienth = d.h;
    /* its size is the designer's before it loads (SetExtent): its Ambient in ReadProperties brings no Resize, which
       comes after (oracle DEV-21/ucdes) */
    st->ocx_sized = true;
    if (fresh) ocx_load(uc, nullptr, nullptr, nullptr);              /* InitProperties */
    else {
        PropBag *pb = new PropBag;
        pb->props = props.data();
        ocx_load(uc, pb, nullptr, nullptr);     /* ReadProperties (the bag is its object's now) */
    }
    if (vb_errpend) ucd_fail();
    st->ocx_sized = false;
    ocx_size_px(uc, (int)std::lround(st->clientw / TPP), (int)std::lround(st->clienth / TPP), true);   /* Resize */
    if (vb_errpend) ucd_fail();
    ocx_blob_writer = ucd_blob;
    vbf_ocx_save(uc, ucd_saved, nullptr);      /* WriteProperties: the designer keeps them (VB6 asks them too) */
    if (vb_errpend) ucd_fail();
    vb_release(m);
    /* on a window nobody sees, as the designer's form: Show, then its Paint as it is drawn */
    QWidget *top = new QWidget(nullptr);
    top->setAttribute(Qt::WA_DontShowOnScreen, true);
    int pw = std::max(1, (int)std::lround(d.w / TPP)), ph = std::max(1, (int)std::lround(d.h / TPP));
    top->resize(pw, ph);
    QWidget *w = st->w;
    w->setParent(top);
    w->setGeometry(0, 0, pw, ph);
    w->show();                                  /* (top is never shown: grab draws it, one Paint as VB6's) */
    st->ocx_shown = true;
    m = vb_mark();
    fire_form(uc, "show");
    vb_release(m);
    if (vb_errpend) ucd_fail();
    QImage img = w->grab().toImage();           /* Paint */
    if (vb_errpend) ucd_fail();
    if (!out.empty() && !img.save(QString::fromUtf8(out.c_str()), "PNG")) {
        printf("error\t75\tcan't write %s\n", out.c_str()); fflush(stdout); std::_Exit(3);
    }
    QElapsedTimer t;                            /* (wait: its Timers run, as in VB6's designer) */
    t.start();
    while (t.elapsed() < wait) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        if (vb_errpend) ucd_fail();
    }
    /* the designer closes: Hide, Terminate */
    vbf_ocx_hide(uc);
    vbf_ocx_detach(uc);
    if (d.ext) { d.ext->ext = nullptr; vb_orelease(d.ext); d.ext = nullptr; }
    d.uc = nullptr;
    vb_orelease(uc);
    vb_err_clear_pending();
    printf("ok\t%d\t%d\n", img.width(), img.height());
    fflush(stdout);
    fflush(stderr);
    vb_end();                                    /* (its files closed, as at the end of a program: exit) */
}
