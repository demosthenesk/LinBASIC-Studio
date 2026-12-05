/* ppghost.inc - a property page (.pag) of an .ocx made by LinBASIC Studio (Phase 21, open items): the page a
 * designer (VB6's IDE, Access, a container of OLE) shows for the user controls that name it in their PropertyPages.
 *
 * The page is an object of its class (vbf_formdef.mdi == 3), made by the server's class factory by its CLSID:
 * its window and controls are built as a user control's (uctl_load). runtime/ocxsrv.c gives it to the designer as
 * IPropertyPage: SetObjects -> SelectedControls and its SelectionChanged; Activate -> its window inside the
 * designer's (vbf_ocx_show); Apply -> its ApplyChanges, then Changed = False; Changed = True tells the designer
 * (IPropertyPageSite::OnStatusChange, PROPPAGESTATUS_DIRTY). The order is VB6's (oracle DEV-21/axocx2, ppcli.c).
 * Also here: a windowless user control (Windowless = True in a site of IOleInPlaceSiteWindowless): no window of its
 * own, its picture by IViewObject::Draw, the mouse by IOleInPlaceObjectWindowless::OnWindowMessage.
 * Included by vbforms.cpp (after ocxhost.inc).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* SelectedControls: the controls the designer gave the page (Count, Item(i), For Each through Item) */
static vbvar selctls_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    vbobj pg = (vbobj)vb_oid(o)->ext;
    std::string n = lower(name);
    *found = 1;
    if (kind == VBM_LET || kind == VBM_SET) { vb_raise(383); return vb_v_empty(); }
    static const std::vector<vbvar> none;
    const std::vector<vbvar> &sel = pg ? fstate(pg)->ppg_sel : none;
    if (n == "count") return vb_v_l((vb_i32)sel.size());
    if (n == "item" || n.empty()) {
        if (argc < 1) { vb_raise(450); return vb_v_empty(); }
        vb_i32 i = vb_v2l(argv[0]);
        if (vb_errpend) return vb_v_empty();
        if (i < 0 || i >= (vb_i32)sel.size()) { vb_raise(9); return vb_v_empty(); }
        vbvar r = vb_v_empty();
        vb_vset(&r, sel[(size_t)i]);
        return vb_vtmp(r);
    }
    *found = 0;
    return vb_v_empty();
}
static const vb_class CLS_SELCTLS = { "SelectedControls", (vb_i32)sizeof(vbobjh), nullptr, nullptr, nullptr, nullptr, 0, nullptr,
                                      nullptr, nullptr, nullptr, selctls_member, nullptr };

static void ppg_set_changed(vbobj o, FormState *st, bool on)
{
    (void)o;
    st->ppg_changed = on;
    if (on && st->ppg && st->ppg_cb && st->ppg_cb->status) st->ppg_cb->status(st->ppg, 1);   /* PROPPAGESTATUS_DIRTY */
}

static vbvar ppg_self_member(vbobj o, FormState *st, const std::string &n, bool set, vbvar val, vb_i32 argc, vbvar *argv,
                             int *found)
{
    (void)argc; (void)argv;
    *found = 1;
    if (n == "changed") {
        if (!set) return vb_v_bool(st->ppg_changed ? -1 : 0);
        bool on = vb_v2l(val) != 0;
        if (!vb_errpend) ppg_set_changed(o, st, on);
        return vb_v_empty();
    }
    if (n == "selectedcontrols") {
        if (set) { vb_raise(383); return vb_v_empty(); }
        if (argc > 0) {                         /* SelectedControls(0): its item */
            int f = 0;
            vbobj s = vb_onew(&CLS_SELCTLS);
            s->ext = o;
            vb_oaddref(s);
            vbvar r = selctls_member(s, "item", VBM_GET, argc, argv, &f);
            vb_orelease(s);
            return r;
        }
        vbobj s = vb_onew(&CLS_SELCTLS);
        s->ext = o;                             /* weak: the page outlives it */
        return vb_vtmp(vb_v_obj(s));
    }
    if (n == "standardsize") {                  /* (the designer's frame: the page keeps its own size) */
        if (set) return vb_v_empty();
        return vb_v_i(0);
    }
    *found = 0;
    return vb_v_empty();
}

static void ppg_clear(FormState *st)
{
    for (vbvar &v : st->ppg_sel) vb_vfree(&v);
    st->ppg_sel.clear();
}

extern "C" void vbf_ppg_attach(vbobj pg, void *site, const vbf_ppg_cb *cb)
{
    pg = vb_oid(pg);
    FormState *st = fstate(pg);
    st->ppg = site; st->ppg_cb = cb;
    uctl_load(pg);
    if (st->def && !prop(st->def->props, "Caption", &st->caption)) st->caption = QString::fromUtf8(st->def->name);
}
extern "C" void vbf_ppg_detach(vbobj pg)
{
    pg = vb_oid(pg);
    FormState *st = fstate(pg);
    if (st->ocx_shown) vbf_ocx_hide(pg);
    ocx_drop_native(st);
    ppg_clear(st);
    st->ppg = nullptr; st->ppg_cb = nullptr;
}
/* SetObjects: the controls of the designer's selection (n: 0, none), then SelectionChanged */
extern "C" void vbf_ppg_select(vbobj pg, vb_i32 n, const vbvar *objs)
{
    pg = vb_oid(pg);
    FormState *st = fstate(pg);
    ppg_clear(st);
    for (vb_i32 i = 0; i < n; i++) {
        vbvar v = vb_v_empty();
        vb_vset(&v, objs[i]);
        st->ppg_sel.push_back(v);
    }
    if (n > 0) {
        vb_i32 m = vb_mark();
        fire_form(pg, "selectionchanged");
        vb_release(m);
    }
}
/* Apply: ApplyChanges, then Changed = False (VB6: IsPageDirty is S_FALSE after it) */
extern "C" int vbf_ppg_apply(vbobj pg)
{
    pg = vb_oid(pg);
    FormState *st = fstate(pg);
    vb_i32 m = vb_mark();
    fire_form(pg, "applychanges");
    vb_release(m);
    if (vb_errpend) return 1;
    st->ppg_changed = false;
    return 0;
}
extern "C" int vbf_ppg_dirty(vbobj pg) { return fstate(vb_oid(pg))->ppg_changed ? 1 : 0; }
/* EditProperty (IPropertyPage2): the property the designer asked for */
extern "C" void vbf_ppg_edit(vbobj pg, const char *prop)
{
    vbvar a[1] = { vstr(QString::fromUtf8(prop)) };
    vb_i32 m = vb_mark();
    fire_form(vb_oid(pg), "editproperty", 1, a);
    vb_release(m);
}
/* GetPageInfo: its Caption, its size in pixels (ClientWidth x ClientHeight) */
extern "C" void vbf_ppg_info(vbobj pg, char *title, int n, int *w, int *h)
{
    pg = vb_oid(pg);
    FormState *st = fstate(pg);
    snprintf(title, (size_t)n, "%s", st->caption.toUtf8().constData());
    *w = (int)(propn(st->def ? st->def->props : nullptr, "ClientWidth", 4800) / TPP + 0.5);
    *h = (int)(propn(st->def ? st->def->props : nullptr, "ClientHeight", 3600) / TPP + 0.5);
}

/* ---------------------------------------------------------------- a windowless user control */
extern "C" void vbf_ocx_windowless(vbobj uc, int x, int y, int w, int h)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    st->ocx_windowless = true;
    QWidget *wd = st->w;
    if (!wd) return;
    /* in its hidden holder (never on the screen): painted by IViewObject::Draw into the container's DC */
    QWidget *holder = wd->parentWidget();
    if (holder && !holder->isVisible()) { holder->setAttribute(Qt::WA_DontShowOnScreen, true); holder->show(); }
    wd->move(x, y);
    ocx_size_px(uc, w, h, st->ocx_ready);
    wd->show();
    if (!st->ocx_shown) {
        st->ocx_shown = true;
        vb_oaddref(uc);
        post([uc]() {
            FormState *s = fstate(uc);
            if (s->ocx && s->ocx_shown) fire_form(uc, "show");
            vb_orelease(uc);
        });
    }
}
/* a point of a windowless control (pixels of the control): in it, and on what it drew when it is transparent
   (BackStyle = 0: VB6 gives it the mouse only where something is drawn: OcxCli5, a click beside the Caption of UCWl) */
static int ocx_alpha_at(FormState *st, int x, int y);
extern "C" int vbf_ocx_hit(vbobj uc, int x, int y)
{
    FormState *st = fstate(vb_oid(uc));
    if (!st->w || x < 0 || y < 0 || x >= st->w->width() || y >= st->w->height()) return 0;
    if (!st->canvas || !st->canvas->transparent) return 1;
    return ocx_alpha_at(st, x, y) > 0;
}
/* the mouse of a windowless control (OnWindowMessage): kind 0 move, 1 down, 2 up, 3 double click, 4 up without its
   Click (the button was not held by the container's capture: a message the container made up, ppcli.c); x, y pixels
   of the control. Its MouseDown, MouseUp, then Click (the button went down and up on it), DblClick, MouseMove, as
   VB6's (oracle DEV-21/axocx2 OcxCli5 and ppcli: a real click on UCWo: [down 1 0 300 150][up 1 0 300 150][click]).
   0: not on it */
extern "C" int vbf_ocx_mouse(vbobj uc, int kind, int button, int shift, int x, int y)
{
    uc = vb_oid(uc);
    FormState *st = fstate(uc);
    bool no_click = kind == 4;
    if (no_click) kind = 2;
    bool on = vbf_ocx_hit(uc, x, y) != 0;
    if (!on && !(kind == 2 && st->ocx_down)) { if (kind == 2) st->ocx_down = false; return 0; }
    double sx = st->g.sl + un_w(&st->g, x), sy = st->g.st + un_h(&st->g, y);
    vbvar a[4] = { vb_v_i((vb_i16)button), vb_v_i((vb_i16)shift), vb_v_f((float)sx), vb_v_f((float)sy) };
    vb_i32 m = vb_mark();
    static const char *const ev[] = { "mousemove", "mousedown", "mouseup", "dblclick" };
    if (kind >= 0 && kind <= 3) fire_form(uc, ev[kind], kind == 3 ? 0 : 4, a);
    if (kind == 1 && button == 1) st->ocx_down = true;
    if (kind == 2 && button == 1) {
        bool click = st->ocx_down && on && !no_click;
        st->ocx_down = false;
        if (click && !vb_errpend) fire_form(uc, "click");
    }
    vb_release(m);
    return 1;
}
/* the alpha of its picture at a point (its Paint not raised: the picture as it is) */
static int ocx_alpha_at(FormState *st, int x, int y)
{
    std::function<void()> keep;
    if (st->canvas) { keep = st->canvas->on_paint; st->canvas->on_paint = nullptr; }
    QImage img(st->w->size(), QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    st->w->render(&img, QPoint(), QRegion(), QWidget::DrawChildren);
    if (st->canvas) st->canvas->on_paint = keep;
    return qAlpha(img.pixel(x, y));
}
/* its picture with its transparency (BackStyle = 0): 32-bit premultiplied pixels, rows from the top */
extern "C" int vbf_ocx_image_alpha(vbobj uc, int *w, int *h, const unsigned char **bits)
{
    static QImage img;
    FormState *st = fstate(vb_oid(uc));
    if (!st->w) return 0;
    /* each Draw is a Paint of the control, as VB6's (its Paint draws into its picture first; Qt's own painting of the
       hidden widget would come or not, by its timing) */
    std::function<void()> keep;
    if (st->canvas && st->canvas->on_paint && !st->g.autoredraw) {
        keep = st->canvas->on_paint;
        st->canvas->on_paint = nullptr;
        vb_i32 m = vb_mark();
        keep();
        vb_release(m);
    }
    QPixmap pm(st->w->size());
    pm.fill(Qt::transparent);
    st->w->render(&pm, QPoint(), QRegion(), QWidget::DrawChildren);
    if (keep && st->canvas) st->canvas->on_paint = keep;
    img = pm.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    *w = img.width(); *h = img.height(); *bits = img.constBits();
    return !img.isNull();
}
