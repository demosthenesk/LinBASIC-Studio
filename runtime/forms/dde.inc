/* dde.inc - DDE of the forms (Phase 16): LinkMode, LinkTopic, LinkItem, LinkTimeout; LinkExecute, LinkPoke,
 * LinkRequest, LinkSend; the events LinkOpen, LinkClose, LinkError, LinkNotify, LinkExecute and Change.
 *
 * A destination is a TextBox, a Label or a PictureBox whose LinkTopic is "Application|Topic" and LinkItem the item;
 * a source is a form with LinkMode 1 (Source): its LinkTopic is the topic, its TextBoxes, Labels and PictureBoxes
 * the items (Name or Name(Index)), and the name of the application is App.Title.
 * Windows: DDEML, so the conversations go to and from VB6's programs, Excel, Word ... (CF_TEXT, CF_DIB).
 * Linux: local sockets between the programs of LinBASIC Studio, with the same messages ($XDG_RUNTIME_DIR/linbasic-dde).
 *
 * What VB6 does (VB6 oracle VB-TESTS/DEV-16 dde1, dde2; tests/dde):
 *  - the server answers to App.Title (not EXEName), without case; a form with LinkMode 0 is no topic; a program does
 *    not answer itself (282)
 *  - a destination's LinkOpen comes before the conversation is opened (also when no one answers); the source form's
 *    LinkOpen (Cancel 0) for each conversation: Cancel ends it at once (LinkClose there too), and the destination
 *    finds it gone at its next method: 282, LinkMode 0
 *  - Automatic: the data at once (Text set), then each change; Notify: LinkNotify, no data; Manual: LinkRequest.
 *    Data the destination asked for (the link, LinkRequest) has no Change; data the source sends (a change, the
 *    item of LinkItem, the links of the .frm) has its Change, posted: it comes at the next DoEvents
 *  - a source sends a TextBox or Label when it changes, a PictureBox when its Picture is set and by LinkSend
 *  - an Automatic link to an item the source has not: 285, and it stays as a Manual one (LinkMode 2)
 *  - LinkExecute: the source's LinkExecute(CmdStr, Cancel) with Cancel = True: unless it sets it False, 285
 *  - no conversation: LinkExecute / LinkPoke / LinkRequest 293; LinkMode 4: 380
 *  - LinkTopic or LinkMode 0 of a source form ends its conversations (its LinkClose for each); a conversation the
 *    source ends in a method of the destination (LinkExecute "[quit]" ...): 282, LinkMode 0, no LinkClose
 *  - LinkMode of a form: 1 at run time only if it was 1 in the .frm (382), 2 and 3: 380; LinkMode 0 in its
 *    LinkExecute: its LinkError 6 after it
 *  - LinkItem of a live link: the new item's data at once; LinkTopic the same: nothing; Automatic -> Manual: allowed
 *  - links of the .frm are opened before Form_Load (their LinkOpen before it, the Change after it); one that no one
 *    answers is LinkMode 0, without an error
 *  - the source form's Unload ends its conversations without its LinkClose; the destinations get LinkClose */

enum { DF_TEXT = 1, DF_DIB = 2 };

struct DdeCli {                                 /* a destination control */
    bool inited = false;
    int mode = 0;                               /* 0 None, 1 Automatic, 2 Manual, 3 Notify */
    QString topic, item;
    int timeout = 50;                           /* LinkTimeout: tenths of a second; -1 as long as it takes */
    void *conv = nullptr;                       /* the backend's conversation */
    bool dead = false;                          /* the source ended it while a method of the control ran */
    int busy = 0;                               /* in a method of its own */
};
struct DdeSrc {                                 /* a form */
    bool inited = false;
    int mode = 0;                               /* 0 None, 1 Source */
    bool design = false;                        /* LinkMode 1 in the .frm: it may go 0 -> 1 at run time */
    QString topic;
};
struct DdeSConv {                               /* a conversation a destination opened with a source form */
    FormState *form = nullptr;
    void *h = nullptr;                          /* the backend's handle */
    bool gone = false;
    struct Adv { QString item; int fmt; int how; };   /* how: 1 hot (data), 3 warm (notify) */
    std::map<QString, Adv> adv;                 /* lower item -> its advise loop */
};

static std::map<Ctl *, DdeCli> dde_cli;
static std::map<FormState *, DdeSrc> dde_src;
static std::vector<DdeSConv *> dde_sconvs;
static QString dde_served;                      /* the name the program answers to (empty: none yet) */

/* the backend (Windows: DDEML; Linux: sockets), below */
static void *ddb_connect(const QString &app, const QString &topic, int ms, int *err);
static int ddb_request(void *cv, const QString &item, int fmt, QByteArray *out, int ms);
static int ddb_advise(void *cv, const QString &item, int fmt, bool hot, int ms);
static void ddb_unadvise(void *cv, const QString &item, int fmt, bool hot, int ms);
static int ddb_poke(void *cv, const QString &item, int fmt, const QByteArray &d, int ms);
static int ddb_execute(void *cv, const QString &cmd, int ms);
static void ddb_disconnect(void *cv);
static bool ddb_serve(const QString &app);
static void ddb_post(FormState *st, const QString &item);  /* the data of an item changed: its advise loops */
static void ddb_close(DdeSConv *sc);            /* the source ends a conversation */

static bool dde_loading;                        /* the links of the .frm: their data has its Change (VB6 Cli3) */
static int dde_ms(const DdeCli &cl) { return cl.timeout < 0 ? 24 * 3600 * 1000 : qMax(cl.timeout, 1) * 100; }
static bool dde_client_kind(Ctl *c) { return c->kind == K_TEXT || c->kind == K_LABEL || c->kind == K_PICTURE; }
static int dde_fmt(Ctl *c) { return c->kind == K_PICTURE ? DF_DIB : DF_TEXT; }

static DdeCli &dde_cli_of(Ctl *c)
{
    DdeCli &cl = dde_cli[c];
    if (!cl.inited) {
        cl.inited = true;
        if (c->def) {
            prop(c->def->props, "LinkTopic", &cl.topic);
            prop(c->def->props, "LinkItem", &cl.item);
            cl.timeout = (int)propn(c->def->props, "LinkTimeout", 50);
        }
    }
    return cl;
}
static DdeSrc &dde_src_of(FormState *st)
{
    DdeSrc &s = dde_src[st];
    if (!s.inited) {
        s.inited = true;
        if (st->def) {
            s.mode = propn(st->def->props, "LinkMode", 0) != 0 ? 1 : 0;
            s.design = s.mode == 1;
            prop(st->def->props, "LinkTopic", &s.topic);
        }
    }
    return s;
}

/* ---- pictures: CF_DIB is a .bmp file without its BITMAPFILEHEADER */
static QByteArray dde_dib(const QImage &img)
{
    QByteArray b;
    QBuffer buf(&b);
    buf.open(QIODevice::WriteOnly);
    img.convertToFormat(QImage::Format_RGB32).save(&buf, "BMP");
    return b.size() > 14 ? b.mid(14) : QByteArray();
}
static QImage dde_from_dib(const QByteArray &d)
{
    if (d.size() < 40) return QImage();
    auto u32 = [&](int o) { return (quint32)(uchar)d[o] | (quint32)(uchar)d[o + 1] << 8 | (quint32)(uchar)d[o + 2] << 16 | (quint32)(uchar)d[o + 3] << 24; };
    quint32 hs = u32(0), bits = (uchar)d[14] | (uchar)d[15] << 8, comp = hs >= 20 ? u32(16) : 0;
    quint32 used = hs >= 36 ? u32(32) : 0;
    quint32 pal = used ? used : bits <= 8 ? (1u << bits) : 0;
    quint32 off = 14 + hs + pal * 4 + (comp == 3 && hs == 40 ? 12 : 0);
    QByteArray f(14, 0);                        /* BITMAPFILEHEADER: "BM", the size, 2 reserved words, the offset */
    f[0] = 'B'; f[1] = 'M';
    qToLittleEndian<quint32>(14 + (quint32)d.size(), f.data() + 2);
    qToLittleEndian<quint32>(off, f.data() + 10);
    f.append(d);
    QImage img;
    img.loadFromData(f, "BMP");
    return img;
}

/* ---- the data of a control: what it sends (LinkPoke, a source's item) and what it shows */
static void label_caption(Ctl *c, const QString &s, bool event);
static QByteArray dde_value(Ctl *c)
{
    if (c->kind == K_PICTURE) { Pic *p = pic_of(c->picture); return p && !p->img.isNull() ? dde_dib(p->img) : QByteArray(); }
    return (c->kind == K_LABEL ? c->caption : get_text(c)).toUtf8();
}
static void dde_post_event(Ctl *c, const char *event)    /* at the next DoEvents */
{
    vbobj self = c->self;
    vb_oaddref(self);
    std::string ev = event;
    QTimer::singleShot(0, [self, ev]() {
        Ctl *k = C(self);
        if (k && k->form) fire_ctl(k, ev.c_str());
        vb_orelease(self);
    });
}
/* data that came for a destination: shown at once; its Change (posted) when the source sent it */
static void dde_show(Ctl *c, int fmt, const QByteArray &d, bool change)
{
    if (c->kind == K_PICTURE) {
        if (fmt != DF_DIB) return;
        QImage img = dde_from_dib(d);
        set_picture(c, new_pic(img, img.isNull() ? 0 : 1));
    } else {
        if (fmt != DF_TEXT) return;
        QString s = QString::fromUtf8(d);
        if (c->kind == K_LABEL) label_caption(c, s, false);
        else set_text(c, s, false);
    }
    if (change) dde_post_event(c, "change");
}


/* ---------------------------------------------------------------- the destination (a control) */
static bool dde_split(const QString &t, QString *app, QString *topic)
{
    int i = t.indexOf('|');
    if (i <= 0) return false;
    *app = t.left(i).trimmed(); *topic = t.mid(i + 1).trimmed();
    return !app->isEmpty();
}
static void dde_cli_drop(Ctl *c, DdeCli &cl, bool event)    /* the conversation goes: LinkMode 0 */
{
    void *cv = cl.conv;
    cl.conv = nullptr; cl.mode = 0; cl.dead = false;
    if (cv) ddb_disconnect(cv);
    if (event) fire_ctl(c, "linkclose");
}
/* after a method of the control: the source ended the conversation in it (282: VB6 tries it again, no one answers) */
static bool dde_gone_in(Ctl *c, DdeCli &cl, int r)
{
    if (!cl.dead && r != 282) return false;
    dde_cli_drop(c, cl, false);
    if (r) vb_raise(282);
    return true;
}
static int dde_advise_now(Ctl *c, DdeCli &cl, bool change)   /* Automatic / Notify: the advise loop; Automatic: the data */
{
    int fmt = dde_fmt(c), ms = dde_ms(cl);
    QByteArray d;
    int r = cl.mode == 1 ? ddb_request(cl.conv, cl.item, fmt, &d, ms) : 0;   /* (the data first: Wine's DDEML
                                                   * loses the advise loop of an item asked for after it) */
    if (!r) r = ddb_advise(cl.conv, cl.item, fmt, cl.mode == 1, ms);
    if (!r && cl.mode == 1) dde_show(c, fmt, d, change);
    return r;
}
static void dde_set_mode(Ctl *c, int mode)
{
    if (mode < 0 || mode > 3) { vb_raise(380); return; }
    DdeCli &cl0 = dde_cli_of(c);
    if (!cl0.conv) cl0.mode = 0;
    int old = cl0.mode;
    if (mode == old) return;
    if (mode == 0) { dde_cli_drop(c, cl0, true); return; }
    if (!cl0.conv) {
        /* LinkOpen: before the conversation is opened (VB6: also when no one answers); a link of the .frm: when it
         * is open (VB6 makes the .frm's links that no one answers LinkMode 0 when it makes the program) */
        vbvar a[1] = { vb_v_i(0) };
        if (!dde_loading) {
            fire_ctl(c, "linkopen", 1, a);
            if (vb_errpend || !c->form) return;
            if (vb_v2i(a[0])) return;
        }
        DdeCli &cl = dde_cli_of(c);
        QString app, topic;
        if (!dde_split(cl.topic, &app, &topic)) { vb_raise(282); return; }
        int err = 0;
        cl.busy++;
        void *cv = ddb_connect(app, topic, dde_ms(cl), &err);
        cl.busy--;
        if (!cv) { vb_raise(err ? err : 282); return; }
        cl.conv = cv; cl.dead = false; cl.mode = 2;
        old = 2;
        if (dde_loading) {
            fire_ctl(c, "linkopen", 1, a);
            if (vb_errpend || !c->form) return;
            if (vb_v2i(a[0])) { dde_cli_drop(c, dde_cli_of(c), false); return; }
        }
    }
    DdeCli &cl = dde_cli_of(c);
    if (old == 1 || old == 3) ddb_unadvise(cl.conv, cl.item, dde_fmt(c), old == 1, dde_ms(cl));
    cl.mode = mode;
    if (mode == 2) return;
    cl.busy++;
    int r = dde_advise_now(c, cl, dde_loading);
    cl.busy--;
    if (dde_gone_in(c, cl, r)) return;
    if (r) { cl.mode = 2; vb_raise(r); }        /* an item it has not: 285, a Manual link (VB6 dde1 baditem) */
}
static void dde_set_topic(Ctl *c, const QString &t)
{
    DdeCli &cl = dde_cli_of(c);
    if (t == cl.topic) return;
    cl.topic = t;
    if (!cl.conv || !cl.mode) return;
    int m = cl.mode;                            /* another topic: a new conversation */
    dde_cli_drop(c, cl, false);
    dde_set_mode(c, m);
}
static void dde_set_item(Ctl *c, const QString &it)
{
    DdeCli &cl = dde_cli_of(c);
    QString old = cl.item;
    cl.item = it;
    if (!cl.conv || (cl.mode != 1 && cl.mode != 3) || old == it) return;
    ddb_unadvise(cl.conv, old, dde_fmt(c), cl.mode == 1, dde_ms(cl));
    cl.busy++;
    int r = dde_advise_now(c, cl, true);         /* (VB6 dde2 setitem: the Change of the new item's data) */
    cl.busy--;
    if (dde_gone_in(c, cl, r)) return;
    if (r) { cl.mode = 2; vb_raise(r); }
}
static void dde_method(Ctl *c, int what, const QString &cmd)   /* 1 LinkRequest, 2 LinkPoke, 3 LinkExecute */
{
    DdeCli &cl = dde_cli_of(c);
    if (!cl.conv || !cl.mode) { vb_raise(293); return; }
    int fmt = dde_fmt(c), r;
    QByteArray d;
    cl.busy++;
    if (what == 1) r = ddb_request(cl.conv, cl.item, fmt, &d, dde_ms(cl));
    else if (what == 2) r = ddb_poke(cl.conv, cl.item, fmt, dde_value(c), dde_ms(cl));
    else r = ddb_execute(cl.conv, cmd, dde_ms(cl));
    cl.busy--;
    if (dde_gone_in(c, cl, r)) return;
    if (r) { vb_raise(r); return; }
    if (what == 1) dde_show(c, fmt, d, false);
}

/* from the backend: what the source sent, and the end of a conversation */
static Ctl *dde_cli_by_conv(void *cv)
{
    for (auto &kv : dde_cli) if (kv.second.conv == cv) return kv.first;
    return nullptr;
}
static void dde_c_data(void *cv, int fmt, const QByteArray &d)    /* an Automatic link's data */
{
    Ctl *c = dde_cli_by_conv(cv);
    if (c && c->form && dde_cli[c].mode == 1) dde_show(c, fmt, d, true);
}
static void dde_c_note(void *cv)                /* a Notify link: the data changed */
{
    Ctl *c = dde_cli_by_conv(cv);
    if (c && c->form && dde_cli[c].mode == 3) dde_post_event(c, "linknotify");
}
static void dde_c_gone(void *cv)
{
    Ctl *c = dde_cli_by_conv(cv);
    if (!c) return;
    DdeCli &cl = dde_cli[c];
    if (cl.busy) { cl.dead = true; return; }
    cl.conv = nullptr; cl.mode = 0;
    ddb_disconnect(cv);
    if (c->form) dde_post_event(c, "linkclose");
}

/* ---------------------------------------------------------------- the source (a form) */
static QString dde_item_key(const QString &item, QString *name = nullptr, int *idx = nullptr)
{
    QString n = item.trimmed();
    int i = -1, p = n.indexOf('(');
    if (p > 0 && n.endsWith(')')) {
        bool ok;
        i = n.mid(p + 1, n.size() - p - 2).trimmed().toInt(&ok);
        if (!ok) return QString();
        n = n.left(p).trimmed();
    }
    if (name) *name = n;
    if (idx) *idx = i;
    return i >= 0 ? n.toLower() + "(" + QString::number(i) + ")" : n.toLower();
}
static Ctl *dde_item_ctl(FormState *st, const QString &item)
{
    QString n; int idx;
    if (dde_item_key(item, &n, &idx).isEmpty()) return nullptr;
    auto it = st->byname.find(lower(n.toUtf8().constData()));
    if (it == st->byname.end()) return nullptr;
    vbobj o = it->second;
    if (o->cls == &CLS_ARRAY) {
        if (idx < 0) return nullptr;
        auto *a = (CtlArray *)o->ext;
        auto e = a->elems.find(idx);
        if (e == a->elems.end()) return nullptr;
        o = e->second;
    } else if (idx >= 0) return nullptr;
    Ctl *c = C(o);
    return c && c->form && dde_client_kind(c) ? c : nullptr;
}
static FormState *dde_topic_form(const QString &topic)
{
    for (vbobj f : loaded_forms) {
        FormState *st = fstate(f);
        if (!st->loaded || st->unloading) continue;
        DdeSrc &s = dde_src_of(st);
        if (s.mode == 1 && !s.topic.compare(topic, Qt::CaseInsensitive)) return st;
    }
    return nullptr;
}
static DdeSConv *dde_s_open(const QString &topic, void *h)
{
    FormState *st = dde_topic_form(topic);
    if (!st) return nullptr;
    auto *sc = new DdeSConv;
    sc->form = st; sc->h = h;
    dde_sconvs.push_back(sc);
    return sc;
}
static bool dde_s_confirm(DdeSConv *sc)        /* the form's LinkOpen; false: Cancel */
{
    vbvar a[1] = { vb_v_i(0) };
    fire_form(sc->form->form, "linkopen", 1, a);
    return !vb_v2i(a[0]) && !sc->gone;
}
static void dde_s_gone(DdeSConv *sc, bool event)   /* the conversation ended: the form's LinkClose */
{
    auto it = std::find(dde_sconvs.begin(), dde_sconvs.end(), sc);
    if (it == dde_sconvs.end()) return;
    dde_sconvs.erase(it);
    FormState *st = sc->form;
    delete sc;
    if (event && st->loaded && !st->unloading) fire_form(st->form, "linkclose");
}
static bool dde_s_request(DdeSConv *sc, const QString &item, int fmt, QByteArray *out)
{
    Ctl *c = sc->gone ? nullptr : dde_item_ctl(sc->form, item);
    if (!c || fmt != dde_fmt(c)) return false;
    *out = dde_value(c);
    return true;
}
static bool dde_s_advise(DdeSConv *sc, const QString &item, int fmt, int how)   /* how 0: the loop ends */
{
    QString k = dde_item_key(item);
    if (!how) { sc->adv.erase(k); return true; }
    Ctl *c = sc->gone ? nullptr : dde_item_ctl(sc->form, item);
    if (!c || fmt != dde_fmt(c)) return false;
    sc->adv[k] = DdeSConv::Adv{ item, fmt, how };
    return true;
}
static bool dde_s_poke(DdeSConv *sc, const QString &item, int fmt, const QByteArray &d)
{
    Ctl *c = sc->gone ? nullptr : dde_item_ctl(sc->form, item);
    if (!c || fmt != dde_fmt(c)) return false;
    if (c->kind == K_PICTURE) {
        QImage img = dde_from_dib(d);
        set_picture(c, new_pic(img, img.isNull() ? 0 : 1));
        fire_ctl(c, "change");
    } else if (c->kind == K_LABEL) label_caption(c, QString::fromUtf8(d), true);
    else set_text(c, QString::fromUtf8(d), true);
    return true;
}
static bool dde_s_exec(DdeSConv *sc, const QString &cmd)
{
    if (sc->gone) return false;
    FormState *st = sc->form;
    vb_i32 m = vb_mark();
    vbvar a[2] = { vstr(cmd), vb_v_i(-1) };     /* Cancel is True: the program says it did it */
    fire_form(st->form, "linkexecute", 2, a);
    bool ok = vb_v2i(a[1]) == 0;
    vb_release(m);
    /* LinkMode 0 in it: the conversation of the command went on after it (VB6 dde2 mode0: LinkError 6) */
    if (st->loaded && !st->unloading && dde_src_of(st).mode == 0 &&
        std::find(dde_sconvs.begin(), dde_sconvs.end(), sc) == dde_sconvs.end()) {
        vbvar e[1] = { vb_v_i(6) };
        fire_form(st->form, "linkerror", 1, e);
    }
    return ok;
}
/* the source ends its conversations: LinkMode 0, another LinkTopic (its LinkClose), Unload (none) */
static void dde_src_close(FormState *st, bool event)
{
    std::vector<DdeSConv *> v;
    for (DdeSConv *sc : dde_sconvs) if (sc->form == st) v.push_back(sc);
    for (DdeSConv *sc : v) { sc->gone = true; ddb_close(sc); }
    for (DdeSConv *sc : v) dde_s_gone(sc, event);
}
static void dde_serve()
{
    if (!dde_served.isEmpty()) return;
    QString t = qs(vb_app_title());
    if (t.isEmpty()) return;
    if (ddb_serve(t)) dde_served = t;
}
/* an item of a source changed (its Change event: Text, Caption, a Picture set) or LinkSend (what was drawn in a
 * PictureBox): the advise loops of the destinations (VB6 dde2: two pictures for Picture = Image and LinkSend) */
static void dde_post_item(Ctl *c)
{
    if (dde_sconvs.empty() || !c->form) return;
    auto it = dde_src.find(c->form);
    if (it == dde_src.end() || it->second.mode != 1) return;
    ddb_post(c->form, c->index >= 0 ? QString("%1(%2)").arg(c->name).arg(c->index) : c->name);
}
static void dde_changed(Ctl *c) { if (c->kind == K_TEXT || c->kind == K_LABEL || c->kind == K_PICTURE) dde_post_item(c); }

/* ---------------------------------------------------------------- forms: load, unload; the members */
static void dde_form_loaded(FormState *st)     /* before Form_Load: a source, and the links of the .frm */
{
    if (vb_errpend) return;
    dde_src.erase(st);
    if (dde_src_of(st).mode == 1) dde_serve();
    for (vbobj co : std::vector<vbobj>(st->ctls)) {
        Ctl *c = C(co);
        if (!c || !c->def || !dde_client_kind(c)) continue;
        dde_cli.erase(c);
        int m = (int)propn(c->def->props, "LinkMode", 0);
        if (m < 1 || m > 3) continue;
        dde_loading = true;
        dde_set_mode(c, m);
        dde_loading = false;
        if (vb_errpend) vb_err_clear_pending();  /* no one answers: LinkMode 0, without an error */
    }
}
static void dde_form_unloading(FormState *st)
{
    dde_src_close(st, false);
    dde_src.erase(st);
    for (vbobj co : st->ctls) {
        Ctl *c = C(co);
        auto it = c ? dde_cli.find(c) : dde_cli.end();
        if (it == dde_cli.end()) continue;
        if (it->second.conv) ddb_disconnect(it->second.conv);
        dde_cli.erase(it);
    }
}
static void dde_ctl_gone(Ctl *c)
{
    auto it = dde_cli.find(c);
    if (it == dde_cli.end()) return;
    if (it->second.conv) ddb_disconnect(it->second.conv);
    dde_cli.erase(it);
}

static bool dde_member(Ctl *c, FormState *st, const std::string &n, bool set, vb_i32 argc, vbvar *argv, vbvar *r)
{
    *r = vb_v_empty();
    vbvar val = set && argc ? argv[argc - 1] : vb_v_empty();
    if (!c) {                                   /* a form: LinkMode (0 None, 1 Source), LinkTopic */
        if (n != "linkmode" && n != "linktopic") return false;
        DdeSrc &s = dde_src_of(st);
        if (n == "linkmode") {
            if (!set) { *r = vb_v_i((vb_i16)s.mode); return true; }
            vb_i32 v = vb_v2l(val);
            if (vb_errpend) return true;
            if (v < 0 || v > 1) { vb_raise(380); return true; }
            if (v == 1 && !s.design) { vb_raise(382); return true; }   /* None in the .frm: not at run time */
            if (v == s.mode) return true;
            s.mode = v;
            if (v == 0) dde_src_close(st, true); else dde_serve();
            return true;
        }
        if (!set) { *r = vstr(s.topic); return true; }
        QString t = qs(vb_v2s(val));
        if (t != s.topic) { s.topic = t; dde_src_close(st, true); }
        return true;
    }
    bool meth = n == "linkexecute" || n == "linkpoke" || n == "linkrequest" || n == "linksend";
    if (!meth && n != "linkmode" && n != "linktopic" && n != "linkitem" && n != "linktimeout") return false;
    if (!dde_client_kind(c)) return false;
    DdeCli &cl = dde_cli_of(c);
    if (n == "linkmode") {
        if (!set) { *r = vb_v_i((vb_i16)(cl.conv ? cl.mode : 0)); return true; }
        vb_i32 v = vb_v2l(val);
        if (!vb_errpend) dde_set_mode(c, v);
        return true;
    }
    if (n == "linktopic") { if (!set) { *r = vstr(cl.topic); return true; } dde_set_topic(c, qs(vb_v2s(val))); return true; }
    if (n == "linkitem") { if (!set) { *r = vstr(cl.item); return true; } dde_set_item(c, qs(vb_v2s(val))); return true; }
    if (n == "linktimeout") {
        if (!set) { *r = vb_v_i((vb_i16)cl.timeout); return true; }
        vb_i32 v = vb_v2l(val);
        if (!vb_errpend) cl.timeout = (vb_i16)v;
        return true;
    }
    if (n == "linksend") {                      /* a PictureBox of a source: its picture to the Automatic links */
        if (c->kind != K_PICTURE) { vb_raise(438); return true; }
        dde_post_item(c);
        return true;
    }
    if (n == "linkexecute") {
        if (argc < 1) { vb_raise(449); return true; }
        dde_method(c, 3, qs(vb_v2s(argv[0])));
        return true;
    }
    dde_method(c, n == "linkrequest" ? 1 : 2, QString());
    return true;
}

#ifndef _WIN32
/* ---------------------------------------------------------------- Linux: local sockets
 * A program with a source form listens on <dir>/<App.Title>.<pid> (dir: $XDG_RUNTIME_DIR/linbasic-dde, else
 * /tmp/linbasic-dde-<uid>); a destination connects to each socket of the name but its own (VB6: a program does
 * not answer itself) and opens the topic. One connection is one conversation. A message: its length (4 bytes),
 * the operation (1 byte), then fields (each its length and its bytes); numbers as text. */
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <signal.h>
#include <errno.h>

enum { DO_INIT = 1, DO_REQ, DO_ADV, DO_UNADV, DO_POKE, DO_EXEC, DO_TERM, DO_ACK = 10, DO_NAK, DO_DATA, DO_ADVDATA, DO_ADVNOTE };
struct DdlFrame { int op = 0; QList<QByteArray> f; };
struct DdlConn {
    int fd = -1;
    QByteArray in;
    QSocketNotifier *sn = nullptr;
    bool server = false;                        /* a conversation a destination opened with this program */
    DdeSConv *sc = nullptr;
    bool gone = false;
};
static std::vector<DdlConn *> ddl_conns;
static int ddl_lfd = -1;
static QSocketNotifier *ddl_lsn = nullptr;
static QByteArray ddl_path;

static QString ddl_dir()
{
    QByteArray x = qgetenv("XDG_RUNTIME_DIR");     /* (a long one: the names of sockets have 107 bytes at most) */
    QString d = !x.isEmpty() && x.size() <= 56 && QFileInfo(QString::fromLocal8Bit(x)).isDir()
        ? QString::fromLocal8Bit(x) + "/linbasic-dde" : QString("/tmp/linbasic-dde-%1").arg(getuid());
    QDir().mkpath(d);
    ::chmod(QFile::encodeName(d).constData(), 0700);
    return d;
}
static QString ddl_key(const QString &app)     /* the name in the file name: as it is, or in hex */
{
    QString k = app.trimmed().toLower();
    bool plain = !k.isEmpty();
    for (QChar ch : k) if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) plain = false;
    QString r = plain ? k : "x" + QString::fromLatin1(k.toUtf8().toHex());
    if (r.size() > 48) r = r.left(32) + "-" + QString::number(qHash(k), 16);
    return r;
}
static void ddl_put(QByteArray &b, const QByteArray &s)
{
    char n[4];
    qToLittleEndian<quint32>((quint32)s.size(), n);
    b.append(n, 4);
    b.append(s);
}
static bool ddl_send(DdlConn *c, int op, std::initializer_list<QByteArray> f)
{
    if (c->fd < 0) return false;
    QByteArray body;
    body.append((char)op);
    for (const QByteArray &x : f) ddl_put(body, x);
    QByteArray m(4, 0);
    qToLittleEndian<quint32>((quint32)body.size(), m.data());
    m += body;
    const char *p = m.constData();
    qint64 left = m.size();
    while (left > 0) {
        ssize_t n = ::send(c->fd, p, (size_t)left, MSG_NOSIGNAL);
        if (n > 0) { p += n; left -= n; continue; }
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) { pollfd pf{ c->fd, POLLOUT, 0 }; ::poll(&pf, 1, 1000); continue; }
        return false;
    }
    return true;
}
static int ddl_fill(DdlConn *c)                /* what is there: 1 something, 0 nothing, -1 the other side went */
{
    if (c->fd < 0) return -1;
    char buf[65536];
    int got = 0;
    for (;;) {
        ssize_t n = ::recv(c->fd, buf, sizeof buf, 0);
        if (n > 0) { c->in.append(buf, (int)n); got = 1; continue; }
        if (n == 0) return -1;
        if (errno == EINTR) continue;
        return errno == EAGAIN || errno == EWOULDBLOCK ? got : -1;
    }
}
static bool ddl_take(DdlConn *c, DdlFrame *fr)
{
    if (c->in.size() < 4) return false;
    quint32 len = qFromLittleEndian<quint32>(c->in.constData());
    if (len > 256u * 1024 * 1024) { c->in.clear(); return false; }
    if ((quint32)c->in.size() < 4 + len) return false;
    QByteArray body = c->in.mid(4, (int)len);
    c->in.remove(0, (int)(4 + len));
    fr->op = body.isEmpty() ? 0 : (uchar)body[0];
    fr->f.clear();
    int p = 1;
    while (p + 4 <= body.size()) {
        quint32 n = qFromLittleEndian<quint32>(body.constData() + p);
        p += 4;
        fr->f.append(body.mid(p, (int)n));
        p += (int)n;
    }
    return true;
}
static QByteArray ddl_f(const DdlFrame &fr, int i) { return i < fr.f.size() ? fr.f[i] : QByteArray(); }
static void ddl_release(DdlConn *c)            /* the socket closes; the object goes when the events are done */
{
    c->gone = true;
    if (c->sn) c->sn->setEnabled(false);
    if (c->fd >= 0) ::close(c->fd);
    c->fd = -1;
    auto it = std::find(ddl_conns.begin(), ddl_conns.end(), c);
    if (it == ddl_conns.end()) return;
    ddl_conns.erase(it);
    QTimer::singleShot(0, [c]() { delete c->sn; delete c; });
}

/* ---- the source's side */
static void ddl_server_ended(DdlConn *c, bool event)
{
    DdeSConv *sc = c->sc;
    c->sc = nullptr;
    ddl_release(c);
    if (sc) { sc->h = nullptr; sc->gone = true; dde_s_gone(sc, event); }
}
static void ddl_server_frame(DdlConn *c, const DdlFrame &fr)
{
    QString item = QString::fromUtf8(ddl_f(fr, 0));
    int fmt = ddl_f(fr, 1).toInt();
    bool ok = false;
    switch (fr.op) {
    case DO_INIT: {
        DdeSConv *sc = dde_s_open(item, c);
        if (!sc) { ddl_send(c, DO_NAK, { "282" }); ddl_release(c); return; }
        c->sc = sc;
        ddl_send(c, DO_ACK, {});
        if (!dde_s_confirm(sc) && !c->gone) {   /* LinkOpen Cancel: it ends at once (VB6: LinkClose too) */
            ddl_send(c, DO_TERM, {});
            ddl_server_ended(c, true);
        }
        return;
    }
    case DO_REQ: {
        QByteArray d;
        if (c->sc && dde_s_request(c->sc, item, fmt, &d)) ddl_send(c, DO_DATA, { QByteArray::number(fmt), d });
        else ddl_send(c, DO_NAK, { "285" });
        return;
    }
    case DO_ADV: ok = c->sc && dde_s_advise(c->sc, item, fmt, ddl_f(fr, 2).toInt()); break;
    case DO_UNADV: if (c->sc) dde_s_advise(c->sc, item, 0, 0); ok = true; break;
    case DO_POKE: ok = c->sc && dde_s_poke(c->sc, item, fmt, ddl_f(fr, 2)); break;
    case DO_EXEC: ok = c->sc && dde_s_exec(c->sc, item); break;
    case DO_TERM: ddl_server_ended(c, true); return;
    default: return;
    }
    if (!c->gone) ddl_send(c, ok ? DO_ACK : DO_NAK, { "285" });   /* (ended in the event: no answer, 282 there) */
}
static void ddl_server_read(DdlConn *c)
{
    int r = ddl_fill(c);
    DdlFrame fr;
    while (!c->gone && ddl_take(c, &fr)) ddl_server_frame(c, fr);
    if (r < 0 && !c->gone) ddl_server_ended(c, true);
}
static void ddl_accept()
{
    for (;;) {
        int fd = ::accept4(ddl_lfd, nullptr, nullptr, SOCK_CLOEXEC | SOCK_NONBLOCK);
        if (fd < 0) break;
        auto *c = new DdlConn;
        c->fd = fd; c->server = true;
        ddl_conns.push_back(c);
        c->sn = new QSocketNotifier(fd, QSocketNotifier::Read);
        QObject::connect(c->sn, &QSocketNotifier::activated, [c]() { if (!c->gone) ddl_server_read(c); });
    }
}
static bool ddb_serve(const QString &app)
{
    ensure_app();
    QString path = ddl_dir() + "/" + ddl_key(app) + "." + QString::number(getpid());
    QByteArray p = QFile::encodeName(path);
    sockaddr_un a{};
    if (p.size() >= (int)sizeof a.sun_path) return false;
    int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0) return false;
    a.sun_family = AF_UNIX;
    memcpy(a.sun_path, p.constData(), (size_t)p.size() + 1);
    ::unlink(p.constData());
    if (::bind(fd, (sockaddr *)&a, sizeof a) < 0 || ::listen(fd, 16) < 0) { ::close(fd); return false; }
    ddl_lfd = fd; ddl_path = p;
    atexit([]() { if (!ddl_path.isEmpty()) ::unlink(ddl_path.constData()); });
    ddl_lsn = new QSocketNotifier(fd, QSocketNotifier::Read);
    QObject::connect(ddl_lsn, &QSocketNotifier::activated, []() { ddl_accept(); });
    return true;
}
static void ddb_close(DdeSConv *sc)
{
    auto *c = (DdlConn *)sc->h;
    sc->h = nullptr;
    if (!c) return;
    c->sc = nullptr;
    ddl_send(c, DO_TERM, {});
    ddl_release(c);
}
static void ddb_post(FormState *st, const QString &item)
{
    QString k = dde_item_key(item);
    for (DdeSConv *sc : std::vector<DdeSConv *>(dde_sconvs)) {
        if (sc->form != st || sc->gone || !sc->h) continue;
        auto a = sc->adv.find(k);
        if (a == sc->adv.end()) continue;
        auto *c = (DdlConn *)sc->h;
        QByteArray d;
        if (a->second.how == 3) ddl_send(c, DO_ADVNOTE, { a->second.item.toUtf8() });
        else if (dde_s_request(sc, a->second.item, a->second.fmt, &d))
            ddl_send(c, DO_ADVDATA, { a->second.item.toUtf8(), QByteArray::number(a->second.fmt), d });
    }
}

/* ---- the destination's side */
static void ddl_client_frame(DdlConn *c, const DdlFrame &fr)
{
    if (fr.op == DO_ADVDATA) dde_c_data(c, ddl_f(fr, 1).toInt(), ddl_f(fr, 2));
    else if (fr.op == DO_ADVNOTE) dde_c_note(c);
}
static void ddl_client_ended(DdlConn *c)
{
    if (c->gone) return;
    c->gone = true;
    if (c->sn) c->sn->setEnabled(false);
    if (c->fd >= 0) ::close(c->fd);
    c->fd = -1;
    dde_c_gone(c);                              /* (may release it: nothing of it after this) */
}
static void ddl_client_read(DdlConn *c)
{
    int r = ddl_fill(c);
    DdlFrame fr;
    while (!c->gone && ddl_take(c, &fr)) {
        if (fr.op == DO_TERM) { ddl_client_ended(c); return; }
        ddl_client_frame(c, fr);
    }
    if (r < 0) ddl_client_ended(c);
}
/* the answer of the source; meanwhile this program's own conversations as a source go on (two programs that
 * wait for each other) and the data of this conversation is shown. 0, 282 (it ended), 286 (LinkTimeout) */
static int ddl_wait(DdlConn *c, DdlFrame *reply, int ms)
{
    QElapsedTimer t;
    t.start();
    if (c->sn) c->sn->setEnabled(false);
    bool eof = c->fd < 0;
    int res = -1;
    while (res < 0) {
        DdlFrame fr;
        while (res < 0 && ddl_take(c, &fr)) {
            if (fr.op == DO_ACK || fr.op == DO_NAK || fr.op == DO_DATA) { *reply = fr; res = 0; }
            else if (fr.op == DO_TERM) res = 282;
            else ddl_client_frame(c, fr);
        }
        if (res >= 0) break;
        if (eof) { res = 282; break; }
        qint64 left = ms - t.elapsed();
        if (left <= 0) { res = 286; break; }
        std::vector<pollfd> pf;
        std::vector<DdlConn *> who;
        pf.push_back(pollfd{ c->fd, POLLIN, 0 }); who.push_back(c);
        if (ddl_lfd >= 0) { pf.push_back(pollfd{ ddl_lfd, POLLIN, 0 }); who.push_back(nullptr); }
        for (DdlConn *k : ddl_conns) if (k->server && !k->gone && k->fd >= 0) { pf.push_back(pollfd{ k->fd, POLLIN, 0 }); who.push_back(k); }
        if (::poll(pf.data(), pf.size(), (int)qMin<qint64>(left, 200)) <= 0) continue;
        if (pf[0].revents) { if (ddl_fill(c) < 0) eof = true; }
        for (size_t i = 1; i < pf.size(); i++) {
            if (!pf[i].revents) continue;
            if (!who[i]) ddl_accept();
            else if (!who[i]->gone) ddl_server_read(who[i]);
        }
    }
    if (res == 282) {                           /* ended: the caller drops it (no LinkClose: in a method) */
        c->gone = true;
        if (c->fd >= 0) ::close(c->fd);
        c->fd = -1;
    } else if (c->sn && !c->gone) c->sn->setEnabled(true);
    return res;
}
static int ddl_call(DdlConn *c, int op, std::initializer_list<QByteArray> f, DdlFrame *reply, int ms)
{
    if (c->gone && c->in.isEmpty()) return 282;
    ddl_send(c, op, f);                         /* (a source that went: its TERM is read first) */
    int r = ddl_wait(c, reply, ms);
    if (r) return r;
    if (reply->op == DO_NAK) { int e = ddl_f(*reply, 0).toInt(); return e ? e : 285; }
    return 0;
}
static void *ddb_connect(const QString &app, const QString &topic, int ms, int *err)
{
    *err = 282;
    QString dir = ddl_dir();
    QByteArray pre = QFile::encodeName(ddl_key(app) + ".");
    std::vector<QByteArray> names;
    if (DIR *dp = ::opendir(QFile::encodeName(dir).constData())) {
        while (dirent *e = ::readdir(dp)) if (!strncmp(e->d_name, pre.constData(), (size_t)pre.size())) names.push_back(e->d_name);
        ::closedir(dp);
    }
    for (const QByteArray &nm : names) {
        bool ok;
        long long pid = nm.mid(pre.size()).toLongLong(&ok);
        if (!ok || pid == (long long)getpid()) continue;   /* a program does not answer itself (VB6: 282) */
        QByteArray path = QFile::encodeName(dir) + "/" + nm;
        if (::kill((pid_t)pid, 0) < 0 && errno == ESRCH) { ::unlink(path.constData()); continue; }
        int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (fd < 0) continue;
        sockaddr_un a{};
        a.sun_family = AF_UNIX;
        if (path.size() >= (int)sizeof a.sun_path) { ::close(fd); continue; }
        memcpy(a.sun_path, path.constData(), (size_t)path.size() + 1);
        if (::connect(fd, (sockaddr *)&a, sizeof a) < 0) {
            if (errno == ECONNREFUSED) ::unlink(path.constData());
            ::close(fd);
            continue;
        }
        ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) | O_NONBLOCK);
        auto *c = new DdlConn;
        c->fd = fd;
        ddl_conns.push_back(c);
        DdlFrame fr;
        if (ddl_call(c, DO_INIT, { topic.toUtf8() }, &fr, ms) == 0) {
            c->sn = new QSocketNotifier(fd, QSocketNotifier::Read);
            QObject::connect(c->sn, &QSocketNotifier::activated, [c]() { if (!c->gone) ddl_client_read(c); });
            *err = 0;
            return c;
        }
        ddl_release(c);
    }
    return nullptr;
}
static int ddb_request(void *cv, const QString &item, int fmt, QByteArray *out, int ms)
{
    DdlFrame fr;
    int r = ddl_call((DdlConn *)cv, DO_REQ, { item.toUtf8(), QByteArray::number(fmt) }, &fr, ms);
    if (!r) *out = ddl_f(fr, 1);
    return r;
}
static int ddb_advise(void *cv, const QString &item, int fmt, bool hot, int ms)
{
    DdlFrame fr;
    return ddl_call((DdlConn *)cv, DO_ADV, { item.toUtf8(), QByteArray::number(fmt), hot ? "1" : "3" }, &fr, ms);
}
static void ddb_unadvise(void *cv, const QString &item, int fmt, bool, int ms)
{
    DdlFrame fr;
    ddl_call((DdlConn *)cv, DO_UNADV, { item.toUtf8(), QByteArray::number(fmt) }, &fr, ms);
}
static int ddb_poke(void *cv, const QString &item, int fmt, const QByteArray &d, int ms)
{
    DdlFrame fr;
    return ddl_call((DdlConn *)cv, DO_POKE, { item.toUtf8(), QByteArray::number(fmt), d }, &fr, ms);
}
static int ddb_execute(void *cv, const QString &cmd, int ms)
{
    DdlFrame fr;
    return ddl_call((DdlConn *)cv, DO_EXEC, { cmd.toUtf8() }, &fr, ms);
}
static void ddb_disconnect(void *cv)
{
    auto *c = (DdlConn *)cv;
    if (std::find(ddl_conns.begin(), ddl_conns.end(), c) == ddl_conns.end()) return;
    if (!c->gone) ddl_send(c, DO_TERM, {});
    ddl_release(c);
}
#endif

#ifdef _WIN32
/* ---------------------------------------------------------------- Windows: DDEML
 * A DDEML instance (Unicode) for the source, which registers App.Title (DdeNameService), and one for each
 * conversation of a destination (Wine's DDEML has one conversation of an instance with a topic: "This Conv already
 * exists"; VB6 has a link for each control). Text is CF_TEXT in the ANSI code page, as VB6 sends it; pictures
 * CF_DIB, else CF_BITMAP. */
#include <windows.h>
#include <ddeml.h>

struct DdwConv { DWORD inst = 0; HCONV h = nullptr; UINT pcf = CF_DIB; bool gone = false; };
static std::vector<DdwConv *> ddw_convs;
static DWORD ddw_inst;
static bool ddw_connecting;                     /* a destination of this program is opening a conversation */
static HSZ ddw_app;
static HDDEDATA CALLBACK ddw_cb(UINT type, UINT fmt, HCONV hconv, HSZ hsz1, HSZ hsz2, HDDEDATA hdata, ULONG_PTR d1, ULONG_PTR d2);

static DWORD ddw_new_inst(DWORD flags)
{
    ensure_app();
    DWORD inst = 0;
    if (DdeInitializeW(&inst, (PFNCALLBACK)ddw_cb, flags | CBF_SKIP_REGISTRATIONS | CBF_SKIP_UNREGISTRATIONS, 0)
        != DMLERR_NO_ERROR) return 0;
    return inst;
}
static bool ddw_init()                          /* the source's instance */
{
    if (ddw_inst) return true;
    ddw_inst = ddw_new_inst(APPCLASS_STANDARD);
    if (!ddw_inst) return false;
    atexit([]() { if (ddw_inst) DdeUninitialize(ddw_inst); ddw_inst = 0; });
    return true;
}
struct DdwHsz {
    DWORD inst;
    HSZ h;
    DdwHsz(DWORD in, const QString &s) : inst(in) { h = DdeCreateStringHandleW(inst, (LPCWSTR)s.utf16(), CP_WINUNICODE); }
    ~DdwHsz() { if (h) DdeFreeStringHandle(inst, h); }
};
static QString ddw_str(HSZ h)
{
    wchar_t b[1024];
    DWORD n = DdeQueryStringW(ddw_inst, h, b, 1024, CP_WINUNICODE);
    return QString::fromWCharArray(b, (int)n);
}
static QByteArray ddw_ansi(const QByteArray &utf8)        /* CF_TEXT: the ANSI code page, a NUL at the end */
{
    QString s = QString::fromUtf8(utf8);
    int n = WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)s.utf16(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    QByteArray b(n, 0);
    if (n) WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)s.utf16(), (int)s.size(), b.data(), n, nullptr, nullptr);
    b.append('\0');
    return b;
}
static QByteArray ddw_from_ansi(const QByteArray &b)
{
    int len = b.indexOf('\0');
    if (len < 0) len = b.size();
    int n = MultiByteToWideChar(CP_ACP, 0, b.constData(), len, nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    if (n) MultiByteToWideChar(CP_ACP, 0, b.constData(), len, &w[0], n);
    return QString::fromWCharArray(w.data(), n).toUtf8();
}
static QByteArray ddw_bitmap_dib(HBITMAP hb)    /* CF_BITMAP: the picture as a DIB */
{
    BITMAP bm;
    if (!hb || !GetObjectW(hb, sizeof bm, &bm)) return QByteArray();
    BITMAPINFOHEADER bi{};
    bi.biSize = sizeof bi; bi.biWidth = bm.bmWidth; bi.biHeight = bm.bmHeight; bi.biPlanes = 1; bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    QByteArray d(sizeof bi + bm.bmWidth * 4 * qAbs(bm.bmHeight), 0);
    memcpy(d.data(), &bi, sizeof bi);
    HDC dc = GetDC(nullptr);
    int ok = GetDIBits(dc, hb, 0, (UINT)qAbs(bm.bmHeight), d.data() + sizeof bi, (BITMAPINFO *)d.data(), DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    return ok ? d : QByteArray();
}
static HBITMAP ddw_dib_bitmap(const QByteArray &d)
{
    if (d.size() < (int)sizeof(BITMAPINFOHEADER)) return nullptr;
    auto *bi = (const BITMAPINFOHEADER *)d.constData();
    DWORD pal = bi->biClrUsed ? bi->biClrUsed : bi->biBitCount <= 8 ? (1u << bi->biBitCount) : 0;
    DWORD off = bi->biSize + pal * 4 + (bi->biCompression == BI_BITFIELDS && bi->biSize == 40 ? 12 : 0);
    if ((int)off > d.size()) return nullptr;
    HDC dc = GetDC(nullptr);
    HBITMAP hb = CreateDIBitmap(dc, bi, CBM_INIT, d.constData() + off, (const BITMAPINFO *)d.constData(), DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    return hb;
}
/* the data of a handle in our form (UTF-8 text, a DIB). In DDE a picture is a handle: CF_DIB a global memory block,
 * CF_BITMAP a bitmap, which Windows gives the other program (Wine's DDEML passes the bytes as they are) */
static QByteArray ddw_take(HDDEDATA hd, UINT cf)
{
    DWORD n = DdeGetData(hd, nullptr, 0, 0);
    QByteArray b((int)n, 0);
    if (n) DdeGetData(hd, (LPBYTE)b.data(), n, 0);
    if (cf == CF_TEXT) return ddw_from_ansi(b);
    if (cf == CF_BITMAP) { HBITMAP h = nullptr; if (b.size() >= (int)sizeof h) memcpy(&h, b.constData(), sizeof h); return ddw_bitmap_dib(h); }
    if (cf == CF_DIB && b.size() == (int)sizeof(HGLOBAL)) {
        HGLOBAL g;
        memcpy(&g, b.constData(), sizeof g);
        const char *p = g ? (const char *)GlobalLock(g) : nullptr;
        QByteArray d = p ? QByteArray(p, (int)GlobalSize(g)) : QByteArray();
        if (p) GlobalUnlock(g);
        return d;
    }
    return b;
}
static bool ddw_wine()                          /* Wine's DDEML passes the bytes, not handles */
{
    static int w = -1;
    if (w < 0) w = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") != nullptr;
    return w;
}
static QByteArray ddw_give(const QByteArray &dib, UINT cf)   /* a DIB as the handle DDE passes */
{
    if (ddw_wine() && cf == CF_DIB) return dib;
    if (cf == CF_BITMAP) { HBITMAP hb = ddw_dib_bitmap(dib); return QByteArray((const char *)&hb, sizeof hb); }
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, (SIZE_T)dib.size());
    if (!g) return QByteArray();
    if (void *p = GlobalLock(g)) { memcpy(p, dib.constData(), (size_t)dib.size()); GlobalUnlock(g); }
    return QByteArray((const char *)&g, sizeof g);
}
static int ddw_df(UINT cf) { return cf == CF_TEXT ? DF_TEXT : cf == CF_DIB || cf == CF_BITMAP ? DF_DIB : 0; }
static int ddw_err(DWORD inst)
{
    switch (DdeGetLastError(inst)) {
    case DMLERR_ADVACKTIMEOUT: case DMLERR_DATAACKTIMEOUT: case DMLERR_EXECACKTIMEOUT: case DMLERR_POKEACKTIMEOUT:
    case DMLERR_UNADVACKTIMEOUT: return 286;
    case DMLERR_NO_CONV_ESTABLISHED: case DMLERR_SERVER_DIED: case DMLERR_INVALIDPARAMETER: return 282;
    case DMLERR_BUSY: return 288;
    case DMLERR_MEMORY_ERROR: return 7;
    default: return 285;                       /* DMLERR_NOTPROCESSED ... */
    }
}

/* ---- the destination's side */
static void *ddb_connect(const QString &app, const QString &topic, int, int *err)
{
    *err = 282;
    DWORD inst = ddw_new_inst(APPCMD_CLIENTONLY);
    if (!inst) return nullptr;
    HCONV h;
    {
        DdwHsz a(inst, app), t(inst, topic);
        ddw_connecting = true;                  /* (its INITIATE reaches this program's source at once) */
        h = DdeConnect(inst, a.h, t.h, nullptr);
        ddw_connecting = false;
    }
    if (!h) { DdeUninitialize(inst); return nullptr; }
    auto *c = new DdwConv;
    c->inst = inst; c->h = h;
    ddw_convs.push_back(c);
    *err = 0;
    return c;
}
/* a transaction; a picture tries CF_DIB, then CF_BITMAP (and remembers which one the source gives) */
static int ddw_call(DdwConv *c, const QString &item, int fmt, UINT type, const QByteArray &in, QByteArray *out, int ms)
{
    if (c->gone) return 282;
    DdwHsz it(c->inst, item);
    for (int pass = 0; pass < 2; pass++) {
        UINT cf = fmt == DF_TEXT ? CF_TEXT : pass ? (c->pcf == CF_DIB ? CF_BITMAP : CF_DIB) : c->pcf;
        QByteArray data = type != XTYP_POKE ? QByteArray() : fmt == DF_TEXT ? ddw_ansi(in) : ddw_give(in, cf);
        DWORD res = 0;
        HDDEDATA r = DdeClientTransaction(type == XTYP_POKE ? (LPBYTE)data.data() : nullptr,
                                          type == XTYP_POKE ? (DWORD)data.size() : 0, c->h, it.h, cf, type, (DWORD)ms, &res);
        if (r) {
            if (type == XTYP_REQUEST && out) { *out = ddw_take(r, cf); DdeFreeDataHandle(r); }
            if (fmt == DF_DIB) c->pcf = cf;
            return 0;
        }
        int e = c->gone ? 282 : ddw_err(c->inst);
        if (fmt != DF_DIB || e != 285) return e;
    }
    return 285;
}
static int ddb_request(void *cv, const QString &item, int fmt, QByteArray *out, int ms)
{
    return ddw_call((DdwConv *)cv, item, fmt, XTYP_REQUEST, QByteArray(), out, ms);
}
static int ddb_advise(void *cv, const QString &item, int fmt, bool hot, int ms)
{
    return ddw_call((DdwConv *)cv, item, fmt, hot ? XTYP_ADVSTART : (XTYP_ADVSTART | XTYPF_NODATA), QByteArray(), nullptr, ms);
}
static void ddb_unadvise(void *cv, const QString &item, int fmt, bool hot, int ms)
{
    ddw_call((DdwConv *)cv, item, fmt, hot ? XTYP_ADVSTOP : (XTYP_ADVSTOP | XTYPF_NODATA), QByteArray(), nullptr, ms);
}
static int ddb_poke(void *cv, const QString &item, int fmt, const QByteArray &d, int ms)
{
    return ddw_call((DdwConv *)cv, item, fmt, XTYP_POKE, d, nullptr, ms);
}
static int ddb_execute(void *cv, const QString &cmd, int ms)
{
    auto *c = (DdwConv *)cv;
    if (c->gone) return 282;
    std::wstring w = cmd.toStdWString();        /* (DDEML gives an ANSI program the command in ANSI) */
    DWORD res = 0;
    HDDEDATA r = DdeClientTransaction((LPBYTE)w.c_str(), (DWORD)((w.size() + 1) * sizeof(wchar_t)), c->h, nullptr, 0,
                                      XTYP_EXECUTE, (DWORD)ms, &res);
    return r ? 0 : c->gone ? 282 : ddw_err(c->inst);
}
static void ddb_disconnect(void *cv)
{
    auto *c = (DdwConv *)cv;
    auto it = std::find(ddw_convs.begin(), ddw_convs.end(), c);
    if (it == ddw_convs.end()) return;
    ddw_convs.erase(it);
    if (!c->gone && c->h) DdeDisconnect(c->h);
    DWORD inst = c->inst;
    delete c;
    if (inst) QTimer::singleShot(0, [inst]() { DdeUninitialize(inst); });   /* (not in its own callback) */
}

/* ---- the source's side */
static bool ddb_serve(const QString &app)
{
    if (!ddw_init()) return false;
    ddw_app = DdeCreateStringHandleW(ddw_inst, (LPCWSTR)app.utf16(), CP_WINUNICODE);
    return DdeNameService(ddw_inst, ddw_app, nullptr, DNS_REGISTER) != nullptr;
}
static void ddb_close(DdeSConv *sc)
{
    HCONV h = (HCONV)sc->h;
    sc->h = nullptr;
    if (h) DdeDisconnect(h);
}
/* after the callback that changed it (a LinkExecute, a LinkPoke): DDEML sends the data of an advise loop of the
 * conversation whose transaction has not been answered yet as its answer (Wine: LinkExecute 285) */
static std::vector<std::pair<QString, QString>> ddw_posts;   /* topic, item */
static void ddb_post(FormState *st, const QString &item)
{
    if (!ddw_inst) return;
    bool first = ddw_posts.empty();
    ddw_posts.emplace_back(dde_src_of(st).topic, item);
    if (!first) return;
    QTimer::singleShot(0, []() {
        auto v = std::move(ddw_posts);
        ddw_posts.clear();
        for (auto &p : v) {
            if (!ddw_inst) return;
            DdwHsz t(ddw_inst, p.first), i(ddw_inst, p.second);
            DdePostAdvise(ddw_inst, t.h, i.h);
        }
    });
}
static DdeSConv *ddw_server(HCONV h)
{
    for (DdeSConv *sc : dde_sconvs) if (sc->h == (void *)h && !sc->gone) return sc;
    return nullptr;
}
static DdwConv *ddw_client(HCONV h)
{
    for (DdwConv *c : ddw_convs) if (c->h == h) return c;
    return nullptr;
}

static HDDEDATA CALLBACK ddw_cb(UINT type, UINT fmt, HCONV hconv, HSZ hsz1, HSZ hsz2, HDDEDATA hdata, ULONG_PTR, ULONG_PTR d2)
{
    switch (type) {
    case XTYP_CONNECT:                          /* hsz1 the topic; the client is this program: no (VB6: 282) */
        if (d2 || ddw_connecting) return nullptr;
        return (HDDEDATA)(INT_PTR)(dde_topic_form(ddw_str(hsz1)) ? TRUE : FALSE);
    case XTYP_WILDCONNECT:
        return nullptr;
    case XTYP_CONNECT_CONFIRM: {
        DdeSConv *sc = dde_s_open(ddw_str(hsz1), (void *)hconv);
        if (!sc) { QTimer::singleShot(0, [hconv]() { DdeDisconnect(hconv); }); return nullptr; }
        if (!dde_s_confirm(sc) && !sc->gone) {  /* LinkOpen Cancel: it ends at once (its LinkClose too) */
            sc->gone = true; sc->h = nullptr;
            dde_s_gone(sc, true);
            /* not in this callback (Windows 7: the program stopped working) */
            QTimer::singleShot(0, [hconv]() { DdeDisconnect(hconv); });
        }
        return nullptr;
    }
    case XTYP_DISCONNECT: {
        if (DdwConv *c = ddw_client(hconv)) { c->gone = true; dde_c_gone(c); return nullptr; }
        for (DdeSConv *sc : std::vector<DdeSConv *>(dde_sconvs))
            if (sc->h == (void *)hconv) { sc->h = nullptr; sc->gone = true; dde_s_gone(sc, true); }
        return nullptr;
    }
    case XTYP_REQUEST: case XTYP_ADVREQ: {
        DdeSConv *sc = ddw_server(hconv);
        int df = ddw_df(fmt);
        QByteArray d;
        if (!sc || !df || !dde_s_request(sc, ddw_str(hsz2), df, &d)) return nullptr;
        d = df == DF_TEXT ? ddw_ansi(d) : ddw_give(d, fmt);
        return DdeCreateDataHandle(ddw_inst, (LPBYTE)d.data(), (DWORD)d.size(), 0, hsz2, fmt, 0);
    }
    case XTYP_ADVSTART: {
        DdeSConv *sc = ddw_server(hconv);
        int df = ddw_df(fmt);
        return (HDDEDATA)(INT_PTR)(sc && df && dde_s_advise(sc, ddw_str(hsz2), df, 1) ? TRUE : FALSE);
    }
    case XTYP_ADVSTOP:
        if (DdeSConv *sc = ddw_server(hconv)) dde_s_advise(sc, ddw_str(hsz2), 0, 0);
        return nullptr;
    case XTYP_POKE: {
        DdeSConv *sc = ddw_server(hconv);
        int df = ddw_df(fmt);
        if (!sc || !df || !hdata) return (HDDEDATA)DDE_FNOTPROCESSED;
        return (HDDEDATA)(INT_PTR)(dde_s_poke(sc, ddw_str(hsz2), df, ddw_take(hdata, fmt)) ? DDE_FACK : DDE_FNOTPROCESSED);
    }
    case XTYP_EXECUTE: {
        DdeSConv *sc = ddw_server(hconv);
        if (!sc || !hdata) return (HDDEDATA)DDE_FNOTPROCESSED;
        DWORD n = DdeGetData(hdata, nullptr, 0, 0);
        QByteArray b((int)n, 0);
        if (n) DdeGetData(hdata, (LPBYTE)b.data(), n, 0);
        QString cmd;                            /* Unicode from a Unicode program, ANSI from VB6's */
        if (b.size() >= 2 && b.at(1) == '\0') cmd = QString::fromWCharArray((const wchar_t *)b.constData(), (int)wcsnlen((const wchar_t *)b.constData(), b.size() / 2));
        else cmd = QString::fromUtf8(ddw_from_ansi(b));
        return (HDDEDATA)(INT_PTR)(dde_s_exec(sc, cmd) ? DDE_FACK : DDE_FNOTPROCESSED);
    }
    case XTYP_ADVDATA: {                        /* an Automatic link's data, a Notify link's notice (no data) */
        DdwConv *c = ddw_client(hconv);
        if (!c) return (HDDEDATA)DDE_FNOTPROCESSED;
        if (hdata) dde_c_data(c, ddw_df(fmt), ddw_take(hdata, fmt));
        else dde_c_note(c);
        return (HDDEDATA)DDE_FACK;
    }
    }
    return nullptr;
}
#endif
