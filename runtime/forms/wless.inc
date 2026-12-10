/* LinBASIC Studio - forms runtime: the Windowless Controls (MSWLESS.OCX, "Microsoft Windowless Controls 6.0")
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
 *
 * Phase 29. WLText, WLFrame, WLCommand, WLCheck, WLOption, WLCombo, WLList, WLHScroll and WLVScroll are the
 * intrinsic controls of this runtime (kind_of: MSWLess.WLText -> K_TEXT ...) with what the .ocx does otherwise
 * (VB6 oracles DEV-29 w1, w2):
 *   - no hWnd (438); RightToLeft cannot be read (394) nor set (387); Set .Container = ... 425 (the WLFrame is
 *     no container: only a box with a caption);
 *   - the WLOptions are grouped by their Group property, not by their container;
 *   - MultiLine, ScrollBars of a WLText, Style of the buttons, the WLCombo and the WLList, Sorted, MultiSelect,
 *     Appearance can be set at run time;
 *   - a WLCombo's Text = "a" does not choose the item "a"; Text of a Dropdown List chooses the item with a Click;
 *     a WLList's Text = chooses its item; ListIndex / Selected / Text move the list (Scroll) before the Click;
 *   - Selected of a WLList with check boxes (Style 1) is the check box (no events), SelCount the chosen item;
 *   - NewIndex is 0 before an AddItem; the values are checked as the .ocx checks them (380).
 */
#include <QRegularExpressionValidator>

/* MaxLength of a WLText: what the user types, and Text = (the text it has stays: VB6 oracle DEV-29 w3) */
static void wl_maxlen(Ctl *c)
{
    auto *le = qobject_cast<QLineEdit *>(c->w.data());
    if (!le) return;
    int n = (int)wl_num(c, "MaxLength", 0);
    if (le->maxLength() != 32767) { int at = le->cursorPosition(); QSignalBlocker b(le); le->setMaxLength(32767); le->setCursorPosition(at); }
    le->setValidator(n > 0 ? new QRegularExpressionValidator(QRegularExpression(QString(".{0,%1}").arg(n)), le) : nullptr);
}

/* the errors the .ocx raises itself, with its own texts (VB6 oracles DEV-29 w1, w2) */
static void wl_raise(int n)
{
    const char *d = n == 394 ? "Property is write-only" : n == 383 ? "Property is read-only" :
                    n == 5 ? "Invalid procedure call" : n == 387 ? "Property can't be set on this control" : nullptr;
    if (!d) { vb_raise(n); return; }
    vb_raise_full(n, vb_sfromutf8(""), vb_sfromutf8(d));
}

static double wl_num(Ctl *c, const char *name, double dflt)
{
    auto it = c->misc.find(lower(name));
    if (it != c->misc.end()) return it->second;
    return c->def ? propn(c->def->props, name, dflt) : dflt;
}

/* the TopIndex of a WLList: its own (the .ocx scrolls by itself, even past the last page: VB6 oracle DEV-29 w3);
 * the list of Qt shows it as it can */
static void wl_list_top(Ctl *c, int top, bool event)
{
    QListWidget *lw = LW(c);
    if ((int)wl_num(c, "TopIndex", 0) == top) return;
    c->misc["topindex"] = top;
    if (lw && top >= 0 && top < lw->count()) {
        QSignalBlocker b(lw->verticalScrollBar());
        lw->doItemsLayout();
        lw->scrollToItem(lw->item(top), QAbstractItemView::PositionAtTop);
    }
    if (event) fire_ctl(c, "scroll");
}

/* a WLList chooses item i (-1: none); by Selected and Text the item goes to the top (Scroll), not by ListIndex
 * (w1, w3); then Click */
static void wl_list_choose(Ctl *c, int i, bool to_top)
{
    QListWidget *lw = LW(c);
    if (!lw) return;
    if (to_top && i >= 0) wl_list_top(c, i, true);
    {
        QSignalBlocker b(lw);
        QSignalBlocker bs(lw->verticalScrollBar());
        if (i < 0) { lw->clearSelection(); lw->setCurrentRow(-1); }
        else lw->setCurrentRow(i);
        int top = (int)wl_num(c, "TopIndex", 0);       /* the list stays where it was (ListIndex: w3) */
        if (top >= 0 && top < lw->count()) lw->scrollToItem(lw->item(top), QAbstractItemView::PositionAtTop);
    }
    fire_ctl(c, "click");
}

static int wl_sorted_at(Ctl *c, const QString &item)
{
    int n = list_count(c);
    for (int i = 0; i < n; i++) {
        QString s = LW(c) ? LW(c)->item(i)->text() : CB(c)->itemText(i);
        if (item.compare(s, Qt::CaseInsensitive) < 0) return i;
    }
    return n;
}

static void wl_sort(Ctl *c)
{
    int n = list_count(c);
    std::vector<std::pair<QString, long>> v;
    for (int i = 0; i < n; i++) v.push_back({ LW(c) ? LW(c)->item(i)->text() : CB(c)->itemText(i), i < (int)c->itemdata.size() ? c->itemdata[i] : 0 });
    std::stable_sort(v.begin(), v.end(), [](const std::pair<QString, long> &a, const std::pair<QString, long> &b) {
        return a.first.compare(b.first, Qt::CaseInsensitive) < 0; });
    for (int i = 0; i < n; i++) {
        if (auto *lw = LW(c)) lw->item(i)->setText(v[i].first);
        else { QSignalBlocker b(CB(c)); CB(c)->setItemText(i, v[i].first); }
        if (i < (int)c->itemdata.size()) c->itemdata[i] = v[i].second;
    }
}

static void wl_list_style(Ctl *c)
{
    QListWidget *lw = LW(c);
    if (!lw) return;
    bool check = wl_num(c, "Style", 0) == 1;
    QSignalBlocker b(lw);
    for (int i = 0; i < lw->count(); i++) {
        QListWidgetItem *it = lw->item(i);
        if (check) { it->setFlags(it->flags() | Qt::ItemIsUserCheckable); if (it->data(Qt::CheckStateRole).isNull()) it->setCheckState(Qt::Unchecked); }
        else { it->setFlags(it->flags() & ~Qt::ItemIsUserCheckable); it->setData(Qt::CheckStateRole, QVariant()); }
    }
}

static void wl_list_mode(Ctl *c)
{
    QListWidget *lw = LW(c);
    if (!lw) return;
    int ms = (int)wl_num(c, "MultiSelect", 0);
    lw->setSelectionMode(ms == 1 ? QAbstractItemView::MultiSelection : ms == 2 ? QAbstractItemView::ExtendedSelection
                                                                              : QAbstractItemView::SingleSelection);
}

/* the group of a WLOption: the WLOptions of its form (and container) with the same Group */
static void wl_option_others(Ctl *c)
{
    if (!c->form) return;
    for (vbobj o : c->form->ctls) {
        Ctl *d = C(o);
        if (!d || d == c || !d->wl || d->kind != K_OPTION || d->container != c->container || d->wlgroup != c->wlgroup) continue;
        if (auto *rb = qobject_cast<QRadioButton *>(d->w.data())) { QSignalBlocker bl(rb); rb->setChecked(false); }
    }
}

static void wl_option_clicked(Ctl *c)
{
    auto *rb = qobject_cast<QRadioButton *>(c->w.data());
    if (!rb) return;
    { QSignalBlocker bl(rb); rb->setChecked(true); }   /* a click does not take it off */
    wl_option_others(c);
    fire_ctl(c, "click");
}

/* MultiLine / ScrollBars of a WLText set at run time: a new box with the text */
static void wl_remake(Ctl *c)
{
    if (!c->w) return;
    QString t = get_text(c);
    auto *le0 = qobject_cast<QLineEdit *>(c->w.data());
    auto *pe0 = qobject_cast<QPlainTextEdit *>(c->w.data());
    bool ro = (le0 && le0->isReadOnly()) || (pe0 && pe0->isReadOnly());
    QWidget *par = c->w->parentWidget();
    bool had = c->w->hasFocus();
    QPointer<QWidget> old = c->w;
    old->hide();
    old->setProperty(PROP_KEY, QVariant());
    make_widget(c, par);
    { QSignalBlocker b(c->w); set_text(c, t, false); }
    if (auto *le = qobject_cast<QLineEdit *>(c->w.data())) le->setReadOnly(ro);
    wl_maxlen(c);
    if (auto *pe = qobject_cast<QPlainTextEdit *>(c->w.data())) pe->setReadOnly(ro);
    if (c->w) c->w->stackUnder(old);
    old->deleteLater();
    if (c->form) set_tab_order(c->form);
    if (had && c->w) c->w->setFocus();
}

static void wl_after(Ctl *c)
{
    if (c->def) prop(c->def->props, "Group", &c->wlgroup);
    if (c->kind == K_COMBO) if (auto *cb = CB(c)) if (cb->lineEdit()) cb->lineEdit()->setCursorPosition(0);
    if (c->kind == K_LIST) {
        wl_list_mode(c); wl_list_style(c);
        if (auto *lw = LW(c)) {                  /* ItemCheck: the user changed a check box (Style 1) */
            vbobj self = c->self;
            /* the user scrolls (the scroll bar, the wheel; not the layout of the list when it is shown: Wine) */
            QObject::connect(lw->verticalScrollBar(), &QScrollBar::actionTriggered, lw, [self, lw](int) {
                QPointer<QListWidget> pl(lw);
                QTimer::singleShot(0, lw, [self, pl]() {   /* (the value comes after the action) */
                    Ctl *x = pl ? C(self) : nullptr; QListWidget *l = x ? LW(x) : nullptr;
                    if (!l) return;
                    QListWidgetItem *t = l->itemAt(2, 2);
                    int top = t ? l->row(t) : 0;
                    if ((int)wl_num(x, "TopIndex", 0) != top) { x->misc["topindex"] = top; fire_ctl(x, "scroll"); }
                });
            });
            QObject::connect(lw, &QListWidget::itemChanged, [self](QListWidgetItem *it) {
                Ctl *x = C(self); QListWidget *l = x ? LW(x) : nullptr;
                if (!l || !(it->flags() & Qt::ItemIsUserCheckable)) return;
                int now = (int)it->checkState(), was = it->data(Qt::UserRole + 1).toInt();
                if (now == was) return;
                { QSignalBlocker b(l); it->setData(Qt::UserRole + 1, now); }
                vbvar a[1] = { vb_v_i((vb_i16)l->row(it)) };
                fire_ctl(x, "itemcheck", 1, a);
            });
        }
    }
    if (c->kind == K_TEXT) wl_maxlen(c);
}

static vbvar wl_member(Ctl *c, const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found)
{
    *found = 1;
    if (n == "hwnd" || n == "hdc") { vb_raise(438); return vb_v_empty(); }
    if (n == "righttoleft") { wl_raise(set ? 387 : 394); return vb_v_empty(); }
    if (n == "object") { if (set) { vb_raise(383); return vb_v_empty(); } return vb_vtmp(vb_v_obj(c->self)); }
    if (n == "container" && set) { vb_raise(425); return vb_v_empty(); }
    if (n == "aboutbox" || n == "oledrag") return vb_v_empty();
    if (n == "appearance" && c->kind != K_HSCROLL && c->kind != K_VSCROLL) {
        if (!set) return vb_v_i((vb_i16)wl_num(c, "Appearance", 1));
        long v = vb_v2l(val);
        if (vb_errpend) return vb_v_empty();
        if (v < 0 || v > 1) { vb_raise(380); return vb_v_empty(); }
        c->misc["appearance"] = v;
        return vb_v_empty();
    }
    auto num = [&](const char *name, long lo, long hi, double dflt) -> vbvar {   /* a number kept, checked */
        if (!set) return vb_v_i((vb_i16)wl_num(c, name, dflt));
        long v = vb_v2l(val);
        if (vb_errpend) return vb_v_empty();
        if (v < lo || v > hi) { vb_raise(380); return vb_v_empty(); }
        c->misc[lower(name)] = v;
        return vb_v_empty();
    };
    auto flag = [&](const char *name, bool dflt) -> vbvar {                      /* a Boolean kept */
        if (!set) return vb_v_bool(wl_num(c, name, dflt ? -1 : 0) != 0 ? -1 : 0);
        c->misc[lower(name)] = vb_v2bool(val) ? -1 : 0;
        return vb_v_empty();
    };
    switch (c->kind) {
    case K_TEXT: {
        auto *le = qobject_cast<QLineEdit *>(c->w.data());
        if (n == "hideselection") return flag("HideSelection", true);
        if (n == "text" && set && wl_num(c, "MultiLine", 0) != 0) {   /* MultiLine: no Change from code (w3) */
            set_text(c, qs(vb_v2s(val)), false);
            return vb_v_empty();
        }
        if (n == "text" && set) {                /* as long as MaxLength lets it (w1: "abcdefg" -> "abcd") */
            QString t = qs(vb_v2s(val));
            int ml = (int)wl_num(c, "MaxLength", 0);
            set_text(c, ml > 0 ? t.left(ml) : t, true);
            return vb_v_empty();
        }
        if (n == "borderstyle") { vbvar r = num("BorderStyle", 0, 1, 0); c->borderstyle = (int)wl_num(c, "BorderStyle", 0); return r; }
        if (n == "maxlength") {
            if (!set) return vb_v_l((vb_i32)wl_num(c, "MaxLength", 0));
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < 0) { vb_raise(380); return vb_v_empty(); }
            c->misc["maxlength"] = v;
            wl_maxlen(c);
            return vb_v_empty();
        }
        if ((n == "selstart" || n == "sellength") && set) {
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < 0) { vb_raise(380); return vb_v_empty(); }
            if (le && n == "selstart") { le->setCursorPosition((int)std::min<long>(v, le->text().size())); return vb_v_empty(); }
            if (le) {
                int start = le->hasSelectedText() ? le->selectionStart() : le->cursorPosition();
                le->setSelection(start, (int)std::min<long>(v, le->text().size() - start));
                return vb_v_empty();
            }
            break;
        }
        if (n == "passwordchar" && set && qs(vb_v2s(val)).size() > 1) { vb_raise(380); return vb_v_empty(); }
        if (n == "multiline" || n == "scrollbars") {
            bool ml = n == "multiline";
            if (!set) return ml ? vb_v_bool(wl_num(c, "MultiLine", 0) != 0 ? -1 : 0) : vb_v_i((vb_i16)wl_num(c, "ScrollBars", 0));
            long v = ml ? (vb_v2bool(val) ? -1 : 0) : vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (!ml && (v < 0 || v > 3)) { vb_raise(380); return vb_v_empty(); }
            long was = (long)wl_num(c, ml ? "MultiLine" : "ScrollBars", 0);
            c->misc[n] = v;
            if (v != was && (ml || wl_num(c, "MultiLine", 0) != 0)) wl_remake(c);
            if (ml && v != was && !v) fire_ctl(c, "change");      /* back to one line: Change (w3) */
            return vb_v_empty();
        }
        break;
    }
    case K_COMMAND:
        if (n == "doclick") { fire_ctl(c, "click"); return vb_v_empty(); }
        if (n == "style") return num("Style", 0, 1, 0);
        break;
    case K_CHECK:
        if (n == "style") return num("Style", 0, 1, 0);
        break;
    case K_OPTION:
        if (n == "style") return num("Style", 0, 1, 0);
        if (n == "group") { if (!set) return vstr(c->wlgroup); c->wlgroup = qs(vb_v2s(val)); return vb_v_empty(); }
        if (n == "value") {
            auto *rb = qobject_cast<QRadioButton *>(c->w.data());
            if (!set) return vb_v_bool(rb && rb->isChecked() ? -1 : 0);
            bool on = vb_v2bool(val) != 0;
            if (!rb || rb->isChecked() == on) return vb_v_empty();
            { QSignalBlocker bl(rb); rb->setChecked(on); }
            if (on) { wl_option_others(c); fire_ctl(c, "click"); }
            return vb_v_empty();
        }
        break;
    case K_FRAME:
        if (n == "clipcontrols") return flag("ClipControls", false);
        if (n == "borderstyle") return num("BorderStyle", 0, 1, 0);
        break;
    case K_COMBO: case K_LIST: {
        bool combo = c->kind == K_COMBO;
        if (n == "additem" || n == "removeitem") {    /* the place checked by the .ocx (its own text) */
            int cnt = list_count(c), at = (int)arg_l(argc, argv, n == "additem" ? 1 : 0, cnt);
            if (vb_errpend) return vb_v_empty();
            if (at < 0 || at > cnt || (n == "removeitem" && at == cnt)) { wl_raise(5); return vb_v_empty(); }
        }
        if (n == "clear" && combo) {             /* its text goes too, without Change */
            vbvar r = list_member(c, n, kind, argc, argv, found);
            if (auto *cb = CB(c)) { QSignalBlocker b(cb); if (cb->lineEdit()) { QSignalBlocker b2(cb->lineEdit()); cb->setEditText(QString()); } }
            return r;
        }
        if (n == "newindex" && !set) return vb_v_i((vb_i16)(c->newindex < 0 ? 0 : c->newindex));
        if (n == "integralheight") return flag("IntegralHeight", true);
        if (n == "sorted") {
            vbvar r = flag("Sorted", false);
            if (set && wl_num(c, "Sorted", 0) != 0) wl_sort(c);
            return r;
        }
        if (n == "additem" && argc < 2 && wl_num(c, "Sorted", 0) != 0) {
            QString item = arg_s(argc, argv, 0);
            vbvar a[2] = { vstr(item), vb_v_l(wl_sorted_at(c, item)) };
            vbvar r = list_member(c, n, kind, 2, a, found);
            if (!combo) wl_list_style(c);
            return r;
        }
        if (n == "additem" && !combo) {
            vbvar r = list_member(c, n, kind, argc, argv, found);
            wl_list_style(c);
            return r;
        }
        if (combo) {
            if (n == "topindex") { if (!set) return vb_v_i(0); return vb_v_empty(); }
            if (n == "style") {
                vbvar r = num("Style", 0, 2, 0);
                if (set && !vb_errpend) if (auto *cb = CB(c)) { QSignalBlocker b(cb); cb->setEditable(wl_num(c, "Style", 0) != 2); }
                return r;
            }
            bool list_only = CB(c) && !CB(c)->isEditable();
            if (n == "seltext" && set && list_only) { vb_raise(380); return vb_v_empty(); }
            if (n == "text" && set) {
                auto *cb = CB(c);
                QString t = qs(vb_v2s(val));
                if (!cb) return vb_v_empty();
                if (list_only) {
                    int i = cb->findText(t, Qt::MatchFixedString);
                    if (i < 0) { wl_raise(383); return vb_v_empty(); }
                    if (i == cb->currentIndex()) return vb_v_empty();
                    { QSignalBlocker b(cb); cb->setCurrentIndex(i); }
                    fire_ctl(c, "click");
                    return vb_v_empty();
                }
                if (cb->currentText() == t && cb->currentIndex() < 0) return vb_v_empty();
                { QSignalBlocker b(cb); QSignalBlocker b2(cb->lineEdit()); cb->setCurrentIndex(-1); cb->setEditText(t); }
                fire_ctl(c, "change");
                return vb_v_empty();
            }
            break;
        }
        QListWidget *lw = LW(c);
        if (!lw) break;
        bool check = wl_num(c, "Style", 0) == 1;
        if (n == "style") { vbvar r = num("Style", 0, 1, 0); if (set) wl_list_style(c); return r; }
        if (n == "topindex") {
            if (!set) return vb_v_i((vb_i16)wl_num(c, "TopIndex", 0));
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (v < 0 || v >= lw->count()) { if (v == 0) return vb_v_empty(); vb_raise(380); return vb_v_empty(); }
            wl_list_top(c, (int)v, true);
            return vb_v_empty();
        }
        if (n == "multiselect") { vbvar r = num("MultiSelect", 0, 2, 0); if (set) wl_list_mode(c); return r; }
        if (n == "columns" && set) {
            long v = vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if ((wl_num(c, "Columns", 0) == 0) != (v == 0)) { vb_raise(380); return vb_v_empty(); }
            break;
        }
        if (n == "selected") {
            int i = (int)arg_l(argc, argv, 0);
            if (i < 0 || i >= lw->count()) { vb_raise(381); return vb_v_empty(); }
            QListWidgetItem *it = lw->item(i);
            if (check) {
                if (!set) return vb_v_bool(it->checkState() == Qt::Checked ? -1 : 0);
                QSignalBlocker b(lw);
                it->setCheckState(vb_v2bool(argv[argc - 1]) ? Qt::Checked : Qt::Unchecked);
                it->setData(Qt::UserRole + 1, (int)it->checkState());
                return vb_v_empty();
            }
            if (!set || wl_num(c, "MultiSelect", 0) != 0) break;
            bool on = vb_v2bool(argv[argc - 1]) != 0;
            if (on && lw->currentRow() != i) wl_list_choose(c, i, true);
            else if (!on && it->isSelected()) wl_list_choose(c, -1, false);
            return vb_v_empty();
        }
        if (n == "listindex" && set) {
            int i = (int)vb_v2l(val);
            if (vb_errpend) return vb_v_empty();
            if (i < -1 || i >= lw->count()) { vb_raise(380); return vb_v_empty(); }
            if (i == lw->currentRow()) return vb_v_empty();
            wl_list_choose(c, i, false);
            return vb_v_empty();
        }
        if (n == "text" && set) {
            QString t = qs(vb_v2s(val));
            for (int i = 0; i < lw->count(); i++)
                if (lw->item(i)->text().compare(t, Qt::CaseInsensitive) == 0) { if (i != lw->currentRow()) wl_list_choose(c, i, true); break; }
            return vb_v_empty();
        }
        break;
    }
    default: break;
    }
    *found = 0;
    return vb_v_empty();
}
