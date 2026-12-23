/* apimenu.inc - the menus of user32 for the Declares on Linux (Phase 20.20.2; part of winapi_gui.inc, after
 * winapi_ctl.inc): CreatePopupMenu / CreateMenu, AppendMenu, InsertMenu, InsertMenuItem, ModifyMenu, Set /
 * GetMenuItemInfo, RemoveMenu / DeleteMenu, Check / Enable / SetMenuDefaultItem, GetMenuItemCount / ID / State /
 * String, GetSubMenu and TrackPopupMenu(Ex): a menu is a list of items kept here (as user32 keeps it), shown as a
 * QMenu when it pops up. The owner window gets WM_INITMENUPOPUP, WM_MENUSELECT (the item under the mouse: fafalone's
 * ucShellBrowse shows the help text of a shell verb with it) and, without TPM_RETURNCMD, WM_COMMAND of the chosen
 * item. The menus of the forms (GetMenu, GetSubMenu of a menu bar) stay vbforms.cpp's.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifndef _WIN32
#include <QActionGroup>

struct AMItem {
    vb_u32 id = 0, type = 0, state = 0;         /* MFT_, MFS_ (as MENUITEMINFO has them) */
    QString text;
    vb_i32 sub = 0, data = 0, bmp = 0;
};
struct AMenu { std::vector<AMItem> items; bool popup = true; };
static std::map<vb_i32, AMenu> amenus;
static vb_i32 amenu_next = 0x000A0010;
static AMenu *amenu_of(vb_i32 h)
{
    auto it = amenus.find(h);
    return it == amenus.end() ? nullptr : &it->second;
}
static vb_i32 amenu_new(bool popup)
{
    vb_i32 h = amenu_next; amenu_next += 4;
    amenus[h].popup = popup;
    return h;
}
static void amenu_destroy(vb_i32 h)
{
    AMenu *m = amenu_of(h);
    if (!m) return;
    std::vector<vb_i32> subs;
    for (auto &i : m->items) if (i.sub) subs.push_back(i.sub);
    amenus.erase(h);
    for (vb_i32 s : subs) amenu_destroy(s);     /* (DestroyMenu destroys the submenus too) */
}
/* a string of the program's memory at a number (StrPtr, a pointer of a Type): UTF-16 or ANSI, n characters at most */
static QString am_wstr_at(vb_i64 p, int n = -1)
{
    const vb_wchar *w = p ? (const vb_wchar *)vb_ptr_try(p, 2) : nullptr;
    if (!w) return QString();
    int k = 0; while ((n < 0 || k < n) && w[k]) k++;
    return QString::fromUtf16((const char16_t *)w, k);
}
static QString am_astr_at(vb_i64 p, int n = -1)
{
    const char *c = p ? (const char *)vb_ptr_try(p, 1) : nullptr;
    if (!c) return QString();
    int k = 0; while ((n < 0 || k < n) && c[k]) k++;
    vb_i32 mk = vb_mark();
    QString r = qs(vb_sfromansi(c, k));
    vb_release(mk);
    return r;
}
/* an item by its command or its position; the menu it is in (by command: in the submenus too, as user32) */
static AMItem *am_find(vb_i32 h, vb_u32 item, bool bypos, vb_i32 *owner = nullptr, int *index = nullptr)
{
    AMenu *m = amenu_of(h);
    if (!m) return nullptr;
    if (bypos) {
        if (item >= m->items.size()) return nullptr;
        if (owner) *owner = h;
        if (index) *index = (int)item;
        return &m->items[item];
    }
    for (size_t i = 0; i < m->items.size(); i++)
        if (!m->items[i].sub && m->items[i].id == item && !(m->items[i].type & 0x800)) {
            if (owner) *owner = h;
            if (index) *index = (int)i;
            return &m->items[i];
        }
    for (size_t i = 0; i < m->items.size(); i++)
        if (m->items[i].sub) {
            if (AMItem *r = am_find(m->items[i].sub, item, false, owner, index)) return r;
            AMenu *mm = amenu_of(h);
            if (!mm) return nullptr;            /* (the vector of this menu stays: nothing inserted meanwhile) */
        }
    for (size_t i = 0; i < m->items.size(); i++)     /* (a submenu by its ID, as MF_POPUP items keep it) */
        if (m->items[i].sub && m->items[i].id == item) {
            if (owner) *owner = h;
            if (index) *index = (int)i;
            return &m->items[i];
        }
    return nullptr;
}
/* MF_ flags of AppendMenu / InsertMenu / ModifyMenu into an item */
static void am_from_flags(AMItem &it, vb_u32 fl, vb_i64 idnew, vb_i64 newitem, bool wide)
{
    it.type = fl & (0x800 | 0x4 | 0x100 | 0x20 | 0x40 | 0x200 | 0x4000);   /* SEPARATOR, BITMAP, OWNERDRAW, BREAKs, RADIO, RIGHTJUSTIFY */
    it.state = fl & (0x1 | 0x2 | 0x8 | 0x80 | 0x1000);   /* GRAYED, DISABLED, CHECKED, HILITE, DEFAULT */
    if (fl & 0x10) { it.sub = (vb_i32)idnew; it.id = (vb_u32)idnew; }   /* MF_POPUP */
    else { it.sub = 0; it.id = (vb_u32)(vb_u16)idnew; }
    it.text.clear(); it.bmp = 0; it.data = 0;
    if (fl & 0x800) return;
    if (fl & 0x4) it.bmp = (vb_i32)newitem;    /* MF_BITMAP: the handle */
    else if (fl & 0x100) it.data = (vb_i32)newitem;   /* MF_OWNERDRAW: the item's data */
    else it.text = wide ? am_wstr_at(newitem) : am_astr_at(newitem);
}
/* the text argument of AppendMenu / InsertMenu: a String (A) or a number (StrPtr, W) */
static vb_i64 am_text_num(vb_dllarg *a, bool wide, QString *direct)
{
    if (a->kind == VBD_STR) { *direct = astr(a); return 0; }
    if (a->kind == VBD_PTR && a->p) { *direct = wide ? QString::fromUtf16((const char16_t *)a->p) : QString::fromLocal8Bit((const char *)a->p); return 0; }
    return A(a);
}
static vb_i64 am_append(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 3) return 0;
    AMenu *m = amenu_of((vb_i32)A(&a[0]));
    if (!m) return 0;
    vb_u32 fl = (vb_u32)A(&a[1]);
    QString direct;
    vb_i64 t = argc > 3 ? am_text_num(&a[3], wide, &direct) : 0;
    AMItem it;
    am_from_flags(it, fl, A(&a[2]), t, wide);
    if (!direct.isEmpty() && !(fl & (0x800 | 0x4 | 0x100))) it.text = direct;
    m->items.push_back(it);
    return 1;
}
static vb_i64 u_AppendMenuA(vb_i32 argc, vb_dllarg *a) { return am_append(argc, a, false); }
static vb_i64 u_AppendMenuW(vb_i32 argc, vb_dllarg *a) { return am_append(argc, a, true); }
/* InsertMenu(hMenu, uPosition, uFlags, uIDNewItem, lpNewItem), ModifyMenu (the same arguments) */
static vb_i64 am_insert(vb_i32 argc, vb_dllarg *a, bool wide, bool modify)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    AMenu *m = amenu_of(h);
    if (!m) return 0;
    vb_u32 pos = (vb_u32)A(&a[1]), fl = (vb_u32)A(&a[2]);
    bool bypos = (fl & 0x400) != 0;
    QString direct;
    vb_i64 t = argc > 4 ? am_text_num(&a[4], wide, &direct) : 0;
    AMItem it;
    am_from_flags(it, fl & ~0x400u, A(&a[3]), t, wide);
    if (!direct.isEmpty() && !(fl & (0x800 | 0x4 | 0x100))) it.text = direct;
    if (modify) {
        AMItem *o = am_find(h, pos, bypos);
        if (!o) return 0;
        *o = it;
        return 1;
    }
    vb_i32 owner = h; int idx = -1;
    if (bypos) idx = pos == 0xFFFFFFFFu || pos > m->items.size() ? (int)m->items.size() : (int)pos;
    else if (!am_find(h, pos, false, &owner, &idx)) { owner = h; idx = (int)m->items.size(); }
    AMenu *om = amenu_of(owner);
    om->items.insert(om->items.begin() + idx, it);
    return 1;
}
static vb_i64 u_InsertMenuA(vb_i32 argc, vb_dllarg *a) { return am_insert(argc, a, false, false); }
static vb_i64 u_InsertMenuW(vb_i32 argc, vb_dllarg *a) { return am_insert(argc, a, true, false); }
static vb_i64 u_ModifyMenuA(vb_i32 argc, vb_dllarg *a) { return am_insert(argc, a, false, true); }
static vb_i64 u_ModifyMenuW(vb_i32 argc, vb_dllarg *a) { return am_insert(argc, a, true, true); }
/* MENUITEMINFO (VB6 / 32-bit): cbSize, fMask, fType, fState, wID, hSubMenu, hbmpChecked, hbmpUnchecked, dwItemData,
   dwTypeData, cch, hbmpItem (cbSize 48) */
static void am_read_mii(const unsigned char *p, bool wide, AMItem &it)
{
    vb_u32 v[12]; memcpy(v, p, 44);
    vb_u32 cb = v[0], mask = v[1];
    if (cb >= 48) memcpy(&v[11], p + 44, 4); else v[11] = 0;
    if (mask & 0x10) {                          /* MIIM_TYPE: fType and dwTypeData (a string, a bitmap) */
        it.type = v[2];
        if (v[2] & 0x800) it.text.clear();
        else if (v[2] & 0x4) it.bmp = (vb_i32)v[9];
        else if (!(v[2] & 0x100)) it.text = wide ? am_wstr_at((vb_i32)v[9]) : am_astr_at((vb_i32)v[9]);
    }
    if (mask & 0x100) it.type = v[2];           /* MIIM_FTYPE */
    if (mask & 0x40) it.text = v[9] ? (wide ? am_wstr_at((vb_i32)v[9]) : am_astr_at((vb_i32)v[9])) : QString();   /* MIIM_STRING */
    if (mask & 0x1) it.state = v[3];            /* MIIM_STATE */
    if (mask & 0x2) it.id = v[4];               /* MIIM_ID */
    if (mask & 0x4) it.sub = (vb_i32)v[5];      /* MIIM_SUBMENU */
    if (mask & 0x20) it.data = (vb_i32)v[8];    /* MIIM_DATA */
    if (mask & 0x80) it.bmp = (vb_i32)v[11];    /* MIIM_BITMAP */
}
/* InsertMenuItem(hMenu, item, fByPosition, lpmii) */
static vb_i64 am_insertitem(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    AMenu *m = amenu_of(h);
    const unsigned char *p = (const unsigned char *)vb_dllarg_ptr(&a[3], 44);
    if (!m || !p) return 0;
    AMItem it;
    am_read_mii(p, wide, it);
    vb_u32 item = (vb_u32)A(&a[1]);
    vb_i32 owner = h; int idx = -1;
    if (A(&a[2])) idx = item == 0xFFFFFFFFu || item > m->items.size() ? (int)m->items.size() : (int)item;
    else if (!am_find(h, item, false, &owner, &idx)) { owner = h; idx = (int)m->items.size(); }
    AMenu *om = amenu_of(owner);
    om->items.insert(om->items.begin() + idx, it);
    return 1;
}
static vb_i64 u_InsertMenuItemA(vb_i32 argc, vb_dllarg *a) { return am_insertitem(argc, a, false); }
static vb_i64 u_InsertMenuItemW(vb_i32 argc, vb_dllarg *a) { return am_insertitem(argc, a, true); }
static vb_i64 am_setitem(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 4) return 0;
    AMItem *it = am_find((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), A(&a[2]) != 0);
    const unsigned char *p = (const unsigned char *)vb_dllarg_ptr(&a[3], 44);
    if (!it || !p) return 0;
    am_read_mii(p, wide, *it);
    return 1;
}
static vb_i64 u_SetMenuItemInfoA(vb_i32 argc, vb_dllarg *a) { return am_setitem(argc, a, false); }
static vb_i64 u_SetMenuItemInfoW(vb_i32 argc, vb_dllarg *a) { return am_setitem(argc, a, true); }
static vb_i64 am_getitem(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 4) return 0;
    AMItem *it = am_find((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), A(&a[2]) != 0);
    unsigned char *p = (unsigned char *)vb_dllarg_ptr(&a[3], 44);
    if (!it || !p) return 0;
    vb_u32 v[12]; memcpy(v, p, 44);
    vb_u32 cb = v[0], mask = v[1];
    if (mask & (0x10 | 0x100)) v[2] = it->type;
    if (mask & 0x1) v[3] = it->state;
    if (mask & 0x2) v[4] = it->id;
    if (mask & 0x4) v[5] = (vb_u32)it->sub;
    if (mask & 0x20) v[8] = (vb_u32)it->data;
    if (mask & (0x10 | 0x40)) {                 /* the text into dwTypeData (cch: its room), cch: its length */
        if (it->type & 0x4) { if (mask & 0x10) v[9] = (vb_u32)it->bmp; }
        else {
            vb_u32 room = v[10];
            if (v[9] && room) {
                if (wide) { vb_wchar *w = (vb_wchar *)vb_ptr_try((vb_i32)v[9], (vb_i32)room * 2); if (w) wstr_put(w, (int)room, it->text); }
                else {
                    char *c = (char *)vb_ptr_try((vb_i32)v[9], (vb_i32)room);
                    if (c) { vb_i32 mk = vb_mark(); int an = 0; char *t = vb_stoansi(vs(it->text), &an); int k = std::min(an, (int)room - 1); memcpy(c, t, (size_t)k); c[k] = 0; vb_release(mk); }
                }
            }
            v[10] = (vb_u32)it->text.size();
        }
    }
    if ((mask & 0x80) && cb >= 48) v[11] = (vb_u32)it->bmp;
    memcpy(p, v, 44);
    if (cb >= 48) memcpy(p + 44, &v[11], 4);
    return 1;
}
static vb_i64 u_GetMenuItemInfoA(vb_i32 argc, vb_dllarg *a) { return am_getitem(argc, a, false); }
static vb_i64 u_GetMenuItemInfoW(vb_i32 argc, vb_dllarg *a) { return am_getitem(argc, a, true); }
static vb_i64 am_remove(vb_i32 argc, vb_dllarg *a, bool destroy)
{
    if (argc < 3) return 0;
    vb_i32 owner = 0; int idx = -1;
    if (!am_find((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (A(&a[2]) & 0x400) != 0, &owner, &idx)) return 0;
    AMenu *m = amenu_of(owner);
    vb_i32 sub = m->items[(size_t)idx].sub;
    m->items.erase(m->items.begin() + idx);
    if (destroy && sub) amenu_destroy(sub);
    return 1;
}
static vb_i64 u_RemoveMenu(vb_i32 argc, vb_dllarg *a) { return amenu_of(argc ? (vb_i32)A(&a[0]) : 0) ? am_remove(argc, a, false) : 1; }
static vb_i64 u_DeleteMenu(vb_i32 argc, vb_dllarg *a) { return amenu_of(argc ? (vb_i32)A(&a[0]) : 0) ? am_remove(argc, a, true) : 1; }
static vb_i64 u_CreatePopupMenu(vb_i32, vb_dllarg *) { return amenu_new(true); }
static vb_i64 u_CreateMenu(vb_i32, vb_dllarg *) { return amenu_new(false); }
static vb_i64 u_DestroyMenu(vb_i32 argc, vb_dllarg *a) { if (argc) amenu_destroy((vb_i32)A(&a[0])); return 1; }
static vb_i64 u_IsMenu(vb_i32 argc, vb_dllarg *a)
{
    vb_i32 h = argc ? (vb_i32)A(&a[0]) : 0;
    return amenu_of(h) || menu_handles.count(h) ? 1 : 0;
}
/* CheckMenuItem(hMenu, uIDCheckItem, uCheck): the state before (MF_CHECKED or 0), -1 for no such item */
static vb_i64 u_CheckMenuItem(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return -1;
    vb_u32 fl = (vb_u32)A(&a[2]);
    AMItem *it = am_find((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (fl & 0x400) != 0);
    if (!it) return -1;
    vb_u32 was = it->state & 0x8;
    if (fl & 0x8) it->state |= 0x8; else it->state &= ~0x8u;
    return was;
}
/* CheckMenuRadioItem(hmenu, first, last, check, flags) */
static vb_i64 u_CheckMenuRadioItem(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 5) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    AMenu *m = amenu_of(h);
    if (!m) return 0;
    vb_u32 first = (vb_u32)A(&a[1]), last = (vb_u32)A(&a[2]), chk = (vb_u32)A(&a[3]);
    bool bypos = (A(&a[4]) & 0x400) != 0;
    bool any = false;
    for (size_t i = 0; i < m->items.size(); i++) {
        AMItem &it = m->items[i];
        vb_u32 key = bypos ? (vb_u32)i : it.id;
        if (key < first || key > last) continue;
        any = true;
        if (key == chk) { it.state |= 0x8; it.type |= 0x200; } else it.state &= ~0x8u;
    }
    return any;
}
/* EnableMenuItem(hMenu, uIDEnableItem, uEnable): the state before (MF_GRAYED | MF_DISABLED), -1 for none */
static vb_i64 u_EnableMenuItem(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return -1;
    vb_u32 fl = (vb_u32)A(&a[2]);
    AMItem *it = am_find((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (fl & 0x400) != 0);
    if (!it) return -1;
    vb_u32 was = it->state & 3;
    it->state = (it->state & ~3u) | (fl & 3);
    return was;
}
/* SetMenuDefaultItem(hMenu, uItem, fByPos): -1 none */
static vb_i64 u_SetMenuDefaultItem(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    AMenu *m = amenu_of(h);
    if (!m) return 1;
    vb_u32 item = (vb_u32)A(&a[1]);
    for (auto &it : m->items) it.state &= ~0x1000u;
    if (item == 0xFFFFFFFFu) return 1;
    AMItem *it = am_find(h, item, A(&a[2]) != 0);
    if (!it) return 0;
    it->state |= 0x1000;
    return 1;
}
static vb_i64 u_GetMenuDefaultItem(vb_i32 argc, vb_dllarg *a)
{
    AMenu *m = argc ? amenu_of((vb_i32)A(&a[0])) : nullptr;
    if (!m) return -1;
    for (size_t i = 0; i < m->items.size(); i++)
        if ((m->items[i].state & 0x1000) && !(m->items[i].state & 3)) return argc > 1 && A(&a[1]) ? (vb_i64)i : (vb_i64)m->items[i].id;
    return -1;
}
static vb_i64 u_GetMenuItemCount2(vb_i32 argc, vb_dllarg *a)
{
    AMenu *m = argc ? amenu_of((vb_i32)A(&a[0])) : nullptr;
    if (m) return (vb_i64)m->items.size();
    return u_GetMenuItemCount(argc, a);
}
static vb_i64 u_GetMenuItemID2(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 2) return -1;
    AMenu *m = amenu_of((vb_i32)A(&a[0]));
    vb_u32 pos = (vb_u32)A(&a[1]);
    vb_i64 fr;
    if (!m && fm_menu_id((vb_i32)A(&a[0]), pos, &fr)) return fr;   /* (a menu of a form: vbforms.cpp, Phase 62b) */
    if (!m || pos >= m->items.size()) return -1;
    return m->items[pos].sub ? -1 : (vb_i64)m->items[pos].id;
}
static vb_i64 u_GetSubMenu2(vb_i32 argc, vb_dllarg *a)
{
    AMenu *m = argc ? amenu_of((vb_i32)A(&a[0])) : nullptr;
    if (!m) return u_GetSubMenu(argc, a);
    vb_u32 pos = argc > 1 ? (vb_u32)A(&a[1]) : 0;
    return pos < m->items.size() ? m->items[pos].sub : 0;
}
/* GetMenuState(hMenu, uId, uFlags): its MF_ flags (a popup: the count of its items in the high byte) */
static vb_i64 u_GetMenuState(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 3) return -1;
    AMItem *it = am_find((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (A(&a[2]) & 0x400) != 0);
    vb_i64 fr;
    if (!it && fm_menu_state((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (A(&a[2]) & 0x400) != 0, &fr)) return fr;
    if (!it) return -1;
    vb_u32 r = (it->state & (0x1 | 0x2 | 0x8 | 0x80 | 0x1000)) | (it->type & (0x800 | 0x4 | 0x100 | 0x20 | 0x40 | 0x200));
    if (it->sub) { AMenu *s = amenu_of(it->sub); r = (r & 0xFF) | 0x10 | ((vb_u32)(s ? s->items.size() : 0) << 8); }
    return r;
}
/* GetMenuString(hMenu, uIDItem, lpString, nMaxCount, uFlag): the length */
static vb_i64 am_getstring(vb_i32 argc, vb_dllarg *a, bool wide)
{
    if (argc < 5) return 0;
    AMItem *it = am_find((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (A(&a[4]) & 0x400) != 0);
    QString ft;                                 /* (a menu of a form: vbforms.cpp, Phase 62b) */
    if (!it && !fm_menu_text((vb_i32)A(&a[0]), (vb_u32)A(&a[1]), (A(&a[4]) & 0x400) != 0, &ft)) return 0;
    const QString &text = it ? it->text : ft;
    vb_i64 n = A(&a[3]);
    if (n > 0) {
        if (wide) { vb_wchar *w = (vb_wchar *)vb_dllarg_ptr(&a[2], (vb_i32)n * 2); if (w) wstr_put(w, (int)n, text); }
        else put_astr(&a[2], n, text);
    }
    return n > 0 ? std::min((vb_i64)text.size(), n - 1) : (vb_i64)text.size();
}
static vb_i64 u_GetMenuStringA(vb_i32 argc, vb_dllarg *a) { return am_getstring(argc, a, false); }
static vb_i64 u_GetMenuStringW(vb_i32 argc, vb_dllarg *a) { return am_getstring(argc, a, true); }

/* ---- TrackPopupMenu(Ex): the menu as a QMenu */
static vb_i64 am_send(vb_i32 h, vb_u32 msg, vb_i64 wp, vb_i64 lp)
{
    if (!h) return 0;
    vb_dllarg d[4];
    memset(d, 0, sizeof d);
    for (int i = 0; i < 4; i++) d[i].kind = VBD_INT;
    d[0].i = h; d[1].i = msg; d[2].i = wp; d[3].i = lp;
    return u_SendMessageA(4, d);
}
static QMenu *am_build(vb_i32 h, vb_i32 owner, QWidget *parent, std::map<QAction *, vb_u32> &ids, int depth)
{
    AMenu *m = amenu_of(h);
    QMenu *qm = new QMenu(parent);
    if (!m || depth > 16) return qm;
    std::vector<AMItem> items = m->items;       /* (a copy: WM_INITMENUPOPUP may change the menu) */
    QActionGroup *radio = nullptr;
    for (size_t i = 0; i < items.size(); i++) {
        const AMItem &it = items[i];
        if (it.type & 0x800) { qm->addSeparator(); radio = nullptr; continue; }
        QString t = it.text;
        QIcon icon;
        if (it.bmp && it.bmp != -1 && (vb_u32)it.bmp > 11) {   /* (HBMMENU_ values 1..11: none) */
            if (GdiObj *g = gdi_of(it.bmp)) if (g->type == 3 && g->bmp) icon = QIcon(QPixmap::fromImage(g->bmp->img));
        }
        if (it.sub) {
            QMenu *sm = am_build(it.sub, owner, qm, ids, depth + 1);
            sm->setTitle(t);
            if (!icon.isNull()) sm->setIcon(icon);
            sm->setEnabled(!(it.state & 3));
            vb_i32 subh = it.sub; int pos = (int)i;
            QObject::connect(sm, &QMenu::aboutToShow, [owner, subh, pos]() { am_send(owner, 0x117, subh, pos); });   /* WM_INITMENUPOPUP */
            QAction *sa = qm->addMenu(sm);
            QObject::connect(sa, &QAction::hovered, [owner, h, pos]() { am_send(owner, 0x11F, (vb_u32)pos | (0x10u | 0x80u) << 16, h); });
            radio = nullptr;
            continue;
        }
        if (t.isEmpty() && (it.type & 0x100)) t = QString(" ");   /* (owner-drawn: the program draws it on Windows) */
        QAction *ac = qm->addAction(icon, t);
        ac->setEnabled(!(it.state & 3));
        if (it.state & 0x8 || (it.type & 0x200)) {
            ac->setCheckable(true);
            ac->setChecked((it.state & 0x8) != 0);
            if (it.type & 0x200) { if (!radio) { radio = new QActionGroup(qm); radio->setExclusive(true); } radio->addAction(ac); }
        } else radio = nullptr;
        if (it.state & 0x1000) { QFont f = ac->font(); f.setBold(true); ac->setFont(f); }
        ids[ac] = it.id;
        vb_u32 id = it.id; vb_u32 fl = (it.state & 0x8) | 0x80 | ((it.state & 3) ? 0x3 : 0);
        QObject::connect(ac, &QAction::hovered, [owner, h, id, fl]() { am_send(owner, 0x11F, (vb_u16)id | (fl << 16), h); });   /* WM_MENUSELECT */
    }
    return qm;
}
static vb_i64 am_track(vb_i32 h, vb_u32 fl, int x, int y, vb_i32 owner)
{
    flush_pending();
    if (!(fl & 0x80)) am_send(owner, 0x117, h, 0);   /* WM_INITMENUPOPUP (not TPM_NONOTIFY) */
    QWidget *ow = widget_of_hwnd(owner);
    std::map<QAction *, vb_u32> ids;
    QMenu *qm = am_build(h, (fl & 0x80) ? 0 : owner, ow ? ow->window() : nullptr, ids, 0);
    QSize z = qm->sizeHint();
    QPoint at(x, y);
    if (fl & 0x8) at.rx() -= z.width(); else if (fl & 0x4) at.rx() -= z.width() / 2;   /* TPM_RIGHTALIGN, CENTERALIGN */
    if (fl & 0x20) at.ry() -= z.height(); else if (fl & 0x10) at.ry() -= z.height() / 2;   /* TPM_BOTTOMALIGN, VCENTERALIGN */
    QAction *got = qm->exec(at);
    vb_u32 id = 0;
    if (got) { auto it = ids.find(got); if (it != ids.end()) id = it->second; }
    delete qm;
    if (!(fl & 0x80)) am_send(owner, 0x11F, 0xFFFF0000, 0);   /* WM_MENUSELECT: the menu closed */
    if (fl & 0x100) return id;                  /* TPM_RETURNCMD */
    if (id && !(fl & 0x80) && owner) {          /* WM_COMMAND to the owner, as user32 posts it */
        vb_dllarg d[4];
        memset(d, 0, sizeof d);
        for (int i = 0; i < 4; i++) d[i].kind = VBD_INT;
        d[0].i = owner; d[1].i = 0x111; d[2].i = (vb_u16)id; d[3].i = 0;
        u_PostMessageA(4, d);
    }
    return 1;
}
/* TrackPopupMenu(hMenu, uFlags, x, y, nReserved, hWnd, prcRect), TrackPopupMenuEx(hMenu, uFlags, x, y, hWnd, lptpm) */
static vb_i64 u_TrackPopupMenu2(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    if (!amenu_of(h)) return u_TrackPopupMenu(argc, a);
    return am_track(h, (vb_u32)A(&a[1]), (int)A(&a[2]), (int)A(&a[3]), argc > 5 ? (vb_i32)A(&a[5]) : 0);
}
static vb_i64 u_TrackPopupMenuEx(vb_i32 argc, vb_dllarg *a)
{
    if (argc < 4) return 0;
    vb_i32 h = (vb_i32)A(&a[0]);
    if (!amenu_of(h)) return u_TrackPopupMenu(argc, a);
    return am_track(h, (vb_u32)A(&a[1]), (int)A(&a[2]), (int)A(&a[3]), argc > 4 ? (vb_i32)A(&a[4]) : 0);
}
#endif
