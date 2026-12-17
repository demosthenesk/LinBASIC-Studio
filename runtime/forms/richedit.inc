/* richedit.inc - the RichEdit class of msftedit.dll / riched20.dll for CreateWindowEx (RICHEDIT50W, RichEdit20W / A:
 * Krool's VBCCR RichTextBox, issue #5): a QTextEdit behind its SysWnd, driven by the EM_ messages - the selection
 * (EM_EXSETSEL ...), the text (WM_SETTEXT, EM_GETTEXTEX, EM_GETTEXTRANGE ...), CHARFORMAT2 / PARAFORMAT of the selection,
 * EM_STREAMIN / EM_STREAMOUT through the program's EDITSTREAM callback (RTF of ocx_rich.inc's reader and writer, or text),
 * the lines, undo - and EN_CHANGE / EN_SELCHANGE / EN_VSCROLL as its event mask asks.
 * Included by comctl2.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QTextEdit>
#include <QTextBlock>
#include <QScrollBar>
#include <QTextFrame>
static bool rtf_read(QTextDocument *doc, const QByteArray &data, QTextCursor at);   /* (ocx_rich.inc) */
static QByteArray rtf_write(QTextDocument *doc, int a, int b, bool whole, const QString &deflt = QString());

class RichEditCtl : public CcBase {
public:
    QTextEdit *e;
    vb_i32 mask = 0, opts = 0, textmode = 0, limit = 0x7FFFFFFF;
    bool quiet = false;
    explicit RichEditCtl(SysWnd *sw) : CcBase(sw)
    {
        e = new QTextEdit(this);
        e->setAcceptRichText(false);
        e->setFrameShape((s->exstyle & 0x200) || (s->style & 0x800000) ? QFrame::StyledPanel : QFrame::NoFrame);   /* WS_EX_CLIENTEDGE, WS_BORDER */
        e->setReadOnly(s->style & 0x800);
        e->setLineWrapMode((s->style & 0x80) && !(s->style & 4) ? QTextEdit::NoWrap : QTextEdit::WidgetWidth);   /* ES_AUTOHSCROLL single line */
        setFocusProxy(e);
        setFocusPolicy(Qt::StrongFocus);
        QPointer<RichEditCtl> me(this);
        QObject::connect(e, &QTextEdit::textChanged, this, [me]() {
            if (!me || me->quiet || !(me->mask & 1)) return;      /* ENM_CHANGE */
            sys_command(me->s, 0x300);                            /* EN_CHANGE */
        });
        QObject::connect(e, &QTextEdit::cursorPositionChanged, this, [me]() { if (me) me->selchange(); });
        QObject::connect(e, &QTextEdit::selectionChanged, this, [me]() { if (me) me->selchange(); });
        QObject::connect(e->verticalScrollBar(), &QScrollBar::valueChanged, this, [me](int) {
            if (me && !me->quiet && (me->mask & 4)) sys_command(me->s, 0x602);   /* ENM_SCROLL: EN_VSCROLL */
        });
    }
    void selchange()
    {
        if (quiet || !(mask & 0x80000)) return;                   /* ENM_SELCHANGE */
        static unsigned char b[24];
        memset(b, 0, sizeof b);
        QTextCursor c = e->textCursor();
        cc_put32(b + 12, c.selectionStart()); cc_put32(b + 16, c.selectionEnd());
        vb_u16 t = c.hasSelection() ? 1 : 0; memcpy(b + 20, &t, 2);   /* SEL_TEXT / SEL_EMPTY */
        sys_notify(s, 0x702, b, sizeof b);                        /* EN_SELCHANGE */
    }
    int len() const { return std::max(0, e->document()->characterCount() - 1); }
    QString plain() const { return e->document()->toPlainText(); }
    void select(int a, int b)
    {
        int n = len();
        if (a < 0) { QTextCursor c = e->textCursor(); c.clearSelection(); e->setTextCursor(c); return; }   /* -1: none */
        if (b < 0 || b > n) b = n;
        a = std::min(a, n);
        QTextCursor c(e->document());
        c.setPosition(a); c.setPosition(b, QTextCursor::KeepAnchor);
        e->setTextCursor(c);
    }
    QTextCharFormat fmt_in(const unsigned char *p, int size, QTextCharFormat f)
    {
        vb_i32 m = cc_get32(p + 4), fx = cc_get32(p + 8);
        if (m & 1) f.setFontWeight((fx & 1) ? QFont::Bold : QFont::Normal);
        if (m & 2) f.setFontItalic(fx & 2);
        if (m & 4) f.setFontUnderline(fx & 4);
        if (m & 8) f.setFontStrikeOut(fx & 8);
        if (m & 0x80000000) { vb_i32 h = cc_get32(p + 12); if (h > 0) f.setFontPointSize(h / 20.0); }   /* CFM_SIZE: twips */
        if (m & 0x40000000) {                                     /* CFM_COLOR */
            if (fx & 0x40000000) f.clearForeground();             /* CFE_AUTOCOLOR */
            else { vb_i32 c = cc_get32(p + 20); f.setForeground(QColor(c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF)); }
        }
        if ((m & 0x20000000) && size >= 90) {                     /* CFM_FACE */
            QString face = QString::fromUtf16((const char16_t *)(p + 26), 32);
            face.truncate(face.indexOf(QChar(0)) < 0 ? 32 : face.indexOf(QChar(0)));
            if (!face.isEmpty()) f.setFontFamilies({ face });
        }
        if ((m & 0x04000000) && size >= 100) {                    /* CFM_BACKCOLOR */
            vb_i32 c = cc_get32(p + 96);
            if (fx & 0x04000000) f.clearBackground(); else f.setBackground(QColor(c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF));
        }
        return f;
    }
    void fmt_out(const QTextCharFormat &f, unsigned char *p, int size)
    {
        vb_i32 fx = 0;
        if (f.fontWeight() >= QFont::Bold) fx |= 1;
        if (f.fontItalic()) fx |= 2;
        if (f.fontUnderline()) fx |= 4;
        if (f.fontStrikeOut()) fx |= 8;
        if (!f.foreground().style()) fx |= 0x40000000;
        cc_put32(p + 4, 0xF800000F | 0x04000000);
        cc_put32(p + 8, fx);
        double pt = f.fontPointSize() > 0 ? f.fontPointSize() : e->font().pointSizeF();
        cc_put32(p + 12, (vb_i32)std::lround(pt * 20));
        QColor c = f.foreground().style() ? f.foreground().color() : palette().color(QPalette::Text);
        cc_put32(p + 20, c.red() | (c.green() << 8) | (c.blue() << 16));
        p[24] = 1;                                                /* bCharSet: DEFAULT_CHARSET */
        if (size >= 90) {
            QStringList fams = f.fontFamilies().toStringList();
            QString face = fams.isEmpty() ? e->font().family() : fams[0];
            wstr_put((vb_wchar *)(p + 26), 32, face);
        }
    }
    vb_i64 stream_in(vb_i64 wp, vb_dllarg *lpa)
    {
        unsigned char *es = sys_lp(lpa, 12);
        if (!es) return 0;
        vb_i32 cookie = cc_get32(es), cb = cc_get32(es + 8);
        if (!vb_callback_fn(cb)) return 0;
        static unsigned char buf[4096];
        static vb_i32 got;
        QByteArray data;
        for (int k = 0; k < 100000; k++) {
            got = 0;
            vb_i32 a[4] = { cookie, vb_varptr(buf, sizeof buf), (vb_i32)sizeof buf, vb_varptr(&got, 4) };
            vb_i32 r = vb_callback(cb, 4, a);
            if (vb_errpend || r) { cc_put32(es + 4, r); break; }
            if (got <= 0) break;
            data.append((const char *)buf, std::min(got, (vb_i32)sizeof buf));
        }
        quiet = true;
        QTextCursor c = e->textCursor();
        bool sel = wp & 0x8000;                                   /* SFF_SELECTION */
        if (!sel) { e->clear(); c = QTextCursor(e->document()); }
        else c.removeSelectedText();
        if ((wp & 3) == 2 && data.startsWith("{\\rtf")) rtf_read(e->document(), data, c);   /* SF_RTF */
        else c.insertText((wp & 0x10) ? QString::fromUtf16((const char16_t *)data.constData(), data.size() / 2)
                                      : QString::fromLocal8Bit(data));
        quiet = false;
        if (mask & 1) sys_command(s, 0x300);
        return data.size();
    }
    vb_i64 stream_out(vb_i64 wp, vb_dllarg *lpa)
    {
        unsigned char *es = sys_lp(lpa, 12);
        if (!es) return 0;
        vb_i32 cookie = cc_get32(es), cb = cc_get32(es + 8);
        if (!vb_callback_fn(cb)) return 0;
        QTextCursor c = e->textCursor();
        bool sel = wp & 0x8000;
        int a = sel ? c.selectionStart() : 0, b = sel ? c.selectionEnd() : len();
        QByteArray data;
        if ((wp & 3) == 2) data = rtf_write(e->document(), a, b, !sel);
        else {
            QString t = plain().mid(a, b - a).replace(QChar(0x2029), "\r\n").replace("\n", "\r\n").replace("\r\r\n", "\r\n");
            data = (wp & 0x10) ? QByteArray((const char *)t.utf16(), t.size() * 2) : t.toLocal8Bit();
        }
        static unsigned char buf[4096];
        static vb_i32 put;
        for (int at = 0; at < data.size();) {
            int n = std::min((int)sizeof buf, (int)(data.size() - at));
            memcpy(buf, data.constData() + at, (size_t)n);
            put = 0;
            vb_i32 args[4] = { cookie, vb_varptr(buf, sizeof buf), n, vb_varptr(&put, 4) };
            vb_i32 r = vb_callback(cb, 4, args);
            if (vb_errpend || r) { cc_put32(es + 4, r); break; }
            at += put > 0 ? put : n;
        }
        return data.size();
    }
    vb_i64 msg(vb_u32 m, vb_i64 wp, vb_dllarg *lpa) override
    {
        vb_i64 lp = lpa ? A(lpa) : 0;
        QTextCursor c = e->textCursor();
        switch (m) {
        case 0x0C: {                                              /* WM_SETTEXT */
            QString t = s->wide && lpa && (lpa->kind == VBD_INT || lpa->kind == VBD_PTR) ? wstr_arg(lpa) : sys_lptext(lpa);
            quiet = true;
            if (t.startsWith("{\\rtf")) { e->clear(); rtf_read(e->document(), t.toLatin1(), QTextCursor(e->document())); }
            else e->setPlainText(t);
            quiet = false;
            if (mask & 1) sys_command(s, 0x300);
            return 1;
        }
        case 0x0D: { QString t = plain(); t.replace(QChar(0x2029), "\r\n"); return lpa ? (s->wide ? (wstr_put((vb_wchar *)vb_dllarg_ptr(lpa, (int)wp * 2), (int)wp, t), std::min((int)t.size(), (int)wp - 1)) : put_astr(lpa, wp, t)) : 0; }   /* WM_GETTEXT */
        case 0x0E: return plain().size();                         /* WM_GETTEXTLENGTH */
        case 0xB0: {                                              /* EM_GETSEL */
            if (wp) if (vb_i32 *p = (vb_i32 *)vb_ptr_try(wp, 4)) *p = c.selectionStart();
            if (unsigned char *p = sys_lp(lpa, 4)) cc_put32(p, c.selectionEnd());
            return (vb_i64)(vb_u32)((c.selectionStart() & 0xFFFF) | (c.selectionEnd() << 16));
        }
        case 0xB1: select((int)wp, (int)lp); return 0;            /* EM_SETSEL */
        case 0x434: { if (unsigned char *p = sys_lp(lpa, 8)) { cc_put32(p, c.selectionStart()); cc_put32(p + 4, c.selectionEnd()); } return 0; }   /* EM_EXGETSEL */
        case 0x437: { unsigned char *p = sys_lp(lpa, 8); if (p) select(cc_get32(p), cc_get32(p + 4)); return e->textCursor().selectionEnd(); }   /* EM_EXSETSEL */
        case 0xC2: {                                              /* EM_REPLACESEL */
            QString t = s->wide && lpa && (lpa->kind == VBD_INT || lpa->kind == VBD_PTR) ? wstr_arg(lpa) : sys_lptext(lpa);
            c.insertText(t); e->setTextCursor(c);
            return 0;
        }
        case 0x43E: {                                             /* EM_GETSELTEXT */
            QString t = c.selectedText();
            if (lpa) { if (s->wide) wstr_put((vb_wchar *)vb_dllarg_ptr(lpa, (t.size() + 1) * 2), t.size() + 1, t); else put_astr(lpa, 0x7FFFFFFF, t); }
            return t.size();
        }
        case 0x442: return c.hasSelection() ? 1 : 0;              /* EM_SELECTIONTYPE: SEL_TEXT / SEL_EMPTY */
        case 0x45F: return plain().size();                        /* EM_GETTEXTLENGTHEX */
        case 0x45E: {                                             /* EM_GETTEXTEX (GETTEXTEX: cb, flags, codepage ...) */
            unsigned char *g = wp ? (unsigned char *)vb_ptr_try(wp, 8) : nullptr;
            vb_i32 cb = g ? cc_get32(g) : 0, cp = g ? cc_get32(g + 8) : 1200;
            QString t = plain(); t.replace(QChar(0x2029), "\r");
            if (g && (cc_get32(g + 4) & 2)) t = c.selectedText().replace(QChar(0x2029), "\r");   /* GT_SELECTION */
            if (!lp || cb <= 0) return t.size();
            if (cp == 1200) { int n = std::min((int)t.size(), cb / 2 - 1); wstr_put((vb_wchar *)vb_ptr_resolve(lp, cb), n + 1, t.left(n)); return n; }
            sys_ptext_out((vb_i32)lp, cb, t, false);
            return std::min((int)t.size(), cb - 1);
        }
        case 0x461: {                                             /* EM_SETTEXTEX (SETTEXTEX: flags ST_SELECTION 2, codepage) */
            unsigned char *g = wp ? (unsigned char *)vb_ptr_try(wp, 8) : nullptr;
            vb_i32 fl = g ? cc_get32(g) : 0, cp = g ? cc_get32(g + 4) : 1200;
            QString t = cp == 1200 ? wstr_arg(lpa) : sys_lptext(lpa);
            quiet = true;
            if (fl & 2) { if (t.startsWith("{\\rtf")) { c.removeSelectedText(); rtf_read(e->document(), t.toLatin1(), c); } else c.insertText(t); }
            else if (t.startsWith("{\\rtf")) { e->clear(); rtf_read(e->document(), t.toLatin1(), QTextCursor(e->document())); }
            else e->setPlainText(t);
            quiet = false;
            if (mask & 1) sys_command(s, 0x300);
            return 1;
        }
        case 0x44B: {                                             /* EM_GETTEXTRANGE (TEXTRANGE: chrg, lpstrText) */
            unsigned char *p = sys_lp(lpa, 12);
            if (!p) return 0;
            int a = cc_get32(p), b = cc_get32(p + 4);
            QString t = plain();
            if (b < 0 || b > t.size()) b = t.size();
            t = t.mid(a, std::max(0, b - a)).replace(QChar(0x2029), "\r");
            if (s->wide) wstr_put((vb_wchar *)vb_ptr_resolve(cc_get32(p + 8), (t.size() + 1) * 2), t.size() + 1, t);
            else sys_ptext_out(cc_get32(p + 8), t.size() + 1, t, false);
            return t.size();
        }
        case 0x449: return stream_in(wp, lpa);                    /* EM_STREAMIN */
        case 0x44A: return stream_out(wp, lpa);                   /* EM_STREAMOUT */
        case 0x43A: {                                             /* EM_GETCHARFORMAT (SCF_SELECTION 1 / default 0) */
            unsigned char *p = sys_lp(lpa, 60);
            if (!p) return 0;
            int size = cc_get32(p);
            if (size >= 92 && !(p = sys_lp(lpa, size))) p = sys_lp(lpa, 60);
            fmt_out(wp ? c.charFormat() : e->currentCharFormat(), p, size);
            return cc_get32(p + 4);
        }
        case 0x444: {                                             /* EM_SETCHARFORMAT (SCF_SELECTION 1, SCF_ALL 4, default 0) */
            unsigned char *p = sys_lp(lpa, 60);
            if (!p) return 0;
            int size = cc_get32(p);
            if (size > 60) { unsigned char *q = sys_lp(lpa, size); if (q) p = q; else size = 60; }
            if (wp & 4) {
                QTextCursor all(e->document()); all.select(QTextCursor::Document);
                all.mergeCharFormat(fmt_in(p, size, QTextCharFormat()));
            } else if (wp & 1) {
                if (c.hasSelection()) c.mergeCharFormat(fmt_in(p, size, QTextCharFormat()));
                e->mergeCurrentCharFormat(fmt_in(p, size, QTextCharFormat()));
            } else {                                              /* the default: the font of new text and of the widget */
                QTextCharFormat f = fmt_in(p, size, e->currentCharFormat());
                e->setCurrentCharFormat(f);
                if (!len()) e->document()->setDefaultFont(f.font());
            }
            return 1;
        }
        case 0x43D: {                                             /* EM_GETPARAFORMAT */
            unsigned char *p = sys_lp(lpa, 28);
            if (!p) return 0;
            Qt::Alignment al = c.blockFormat().alignment();
            vb_u16 a = (al & Qt::AlignRight) ? 2 : (al & Qt::AlignHCenter) ? 3 : (al & Qt::AlignJustify) ? 4 : 1;
            cc_put32(p + 4, 0x8000003F);
            memcpy(p + 24, &a, 2);
            vb_u16 num = c.currentList() ? 1 : 0; memcpy(p + 8, &num, 2);
            cc_put32(p + 12, (vb_i32)(c.blockFormat().leftMargin() * 15)); cc_put32(p + 16, (vb_i32)(c.blockFormat().rightMargin() * 15));
            return cc_get32(p + 4);
        }
        case 0x447: {                                             /* EM_SETPARAFORMAT */
            unsigned char *p = sys_lp(lpa, 28);
            if (!p) return 0;
            vb_i32 pm = cc_get32(p + 4);
            QTextBlockFormat bf;
            if (pm & 8) { vb_u16 a; memcpy(&a, p + 24, 2); bf.setAlignment(a == 2 ? Qt::AlignRight : a == 3 ? Qt::AlignHCenter : a == 4 ? Qt::AlignJustify : Qt::AlignLeft); }
            if (pm & 1) bf.setLeftMargin(cc_get32(p + 12) / 15.0);   /* PFM_STARTINDENT */
            if (pm & 2) bf.setRightMargin(cc_get32(p + 16) / 15.0);  /* PFM_RIGHTINDENT */
            c.mergeBlockFormat(bf);
            if (pm & 0x20) {                                      /* PFM_NUMBERING: PFN_BULLET 1 */
                vb_u16 num; memcpy(&num, p + 8, 2);
                if (num && !c.currentList()) c.createList(QTextListFormat::ListDisc);
                else if (!num && c.currentList()) { QTextBlockFormat f = c.blockFormat(); f.setObjectIndex(-1); c.setBlockFormat(f); }
            }
            return 1;
        }
        case 0x445: { vb_i32 o = mask; mask = (vb_i32)lp; return o; }   /* EM_SETEVENTMASK */
        case 0x43B: return mask;                                  /* EM_GETEVENTMASK */
        case 0x443: {                                             /* EM_SETBKGNDCOLOR (wp: the system color) */
            QPalette p = e->palette();
            p.setColor(QPalette::Base, wp ? QApplication::palette().color(QPalette::Base) : QColor(lp & 0xFF, (lp >> 8) & 0xFF, (lp >> 16) & 0xFF));
            e->setPalette(p);
            return 0;
        }
        case 0xCF: e->setReadOnly(wp != 0); return 1;             /* EM_SETREADONLY */
        case 0x435: case 0xC5: limit = lp > 0 ? (vb_i32)lp : wp > 0 ? (vb_i32)wp : 0x7FFFFFFF; return 0;   /* EM_EXLIMITTEXT, EM_LIMITTEXT */
        case 0xBA: return e->document()->blockCount();            /* EM_GETLINECOUNT */
        case 0xBB: {                                              /* EM_LINEINDEX (-1: the caret's) */
            QTextBlock b = wp < 0 ? c.block() : e->document()->findBlockByNumber((int)wp);
            return b.isValid() ? b.position() : -1;
        }
        case 0xC1: { QTextBlock b = e->document()->findBlock((int)std::max<vb_i64>(0, wp)); return b.isValid() ? b.length() - 1 : 0; }   /* EM_LINELENGTH */
        case 0x436: return e->document()->findBlock((int)std::max<vb_i64>(0, lp)).blockNumber();   /* EM_EXLINEFROMCHAR */
        case 0xC9: return e->document()->findBlock(wp < 0 ? c.position() : (int)wp).blockNumber();   /* EM_LINEFROMCHAR */
        case 0xC4: {                                              /* EM_GETLINE (wp line; lp buffer, its first WORD the size) */
            QTextBlock b = e->document()->findBlockByNumber((int)wp);
            QString t = b.isValid() ? b.text() : QString();
            unsigned char *p = sys_lp(lpa, 2);
            if (!p) return 0;
            vb_u16 cap; memcpy(&cap, p, 2);
            int n = std::min((int)t.size(), (int)cap);
            if (s->wide) { vb_wchar *w = (vb_wchar *)vb_ptr_resolve(lp, std::max(2, n * 2)); if (w) for (int i = 0; i < n; i++) w[i] = t[i].unicode(); }
            else { char *a = (char *)vb_ptr_resolve(lp, std::max(1, n)); QByteArray l = t.toLatin1(); if (a) memcpy(a, l.constData(), (size_t)n); }
            return n;
        }
        case 0xCE: return e->cursorForPosition(QPoint(2, 2)).block().blockNumber();   /* EM_GETFIRSTVISIBLELINE */
        case 0xB7: e->ensureCursorVisible(); return 1;            /* EM_SCROLLCARET */
        case 0xB6: { QScrollBar *v = e->verticalScrollBar(); v->setValue(v->value() + (int)lp * e->fontMetrics().height()); return 1; }   /* EM_LINESCROLL */
        case 0xC6: return e->document()->isUndoAvailable();       /* EM_CANUNDO */
        case 0xC7: case 0x304: e->undo(); return 1;               /* EM_UNDO, WM_UNDO */
        case 0x454: e->redo(); return 1;                          /* EM_REDO */
        case 0x455: return e->document()->isRedoAvailable();      /* EM_CANREDO */
        case 0xCD: e->document()->clearUndoRedoStacks(); return 0;   /* EM_EMPTYUNDOBUFFER */
        case 0x456: case 0x457: return 0;                         /* EM_GETUNDONAME / REDONAME: UID_UNKNOWN */
        case 0x452: return lp;                                    /* EM_SETUNDOLIMIT */
        case 0x458: return 0;                                     /* EM_STOPGROUPTYPING */
        case 0xB8: return e->document()->isModified();            /* EM_GETMODIFY */
        case 0xB9: e->document()->setModified(wp != 0); return 0; /* EM_SETMODIFY */
        case 0x44D: { vb_i32 o = opts; opts = wp == 1 ? (opts | (vb_i32)lp) : wp == 2 ? (opts | (vb_i32)lp) : wp == 3 ? (opts & ~(vb_i32)lp) : wp == 4 ? (opts ^ (vb_i32)lp) : (vb_i32)lp; (void)o; if (opts & 0x800) e->setReadOnly(true); return opts; }   /* EM_SETOPTIONS */
        case 0x44E: return opts;                                  /* EM_GETOPTIONS */
        case 0x459: textmode = (vb_i32)wp; e->setAcceptRichText(!(wp & 1)); return 0;   /* EM_SETTEXTMODE (TM_PLAINTEXT 1) */
        case 0x45A: return textmode ? textmode : 2 | 4 | 0x20;    /* EM_GETTEXTMODE */
        case 0x43C: { if (unsigned char *p = sys_lp(lpa, 4)) cc_put32(p, 0); return 0; }   /* EM_GETOLEINTERFACE: none */
        case 0x446: return 1;                                     /* EM_SETOLECALLBACK */
        case 0xD3: {                                              /* EM_SETMARGINS (EC_LEFTMARGIN 1, EC_RIGHTMARGIN 2): the root frame's */
            QTextFrameFormat ff = e->document()->rootFrame()->frameFormat();
            if (wp & 1) ff.setLeftMargin((int)(lp & 0xFFFF));
            if (wp & 2) ff.setRightMargin((int)((lp >> 16) & 0xFFFF));
            e->document()->rootFrame()->setFrameFormat(ff);
            return 0;
        }
        case 0xD4: { QTextFrameFormat ff = e->document()->rootFrame()->frameFormat(); return ((int)ff.leftMargin() & 0xFFFF) | ((int)ff.rightMargin() << 16); }   /* EM_GETMARGINS */
        case 0x4E0: {                                             /* EM_GETZOOM (numerator, denominator) */
            if (wp) if (vb_i32 *p = (vb_i32 *)vb_ptr_try(wp, 4)) *p = 0;
            if (unsigned char *p = sys_lp(lpa, 4)) cc_put32(p, 0);
            return 1;
        }
        case 0x4E1: return 1;                                     /* EM_SETZOOM */
        case 0x43F: return 0;                                     /* EM_HIDESELECTION */
        case 0x45B: case 0x45C: return 0;                         /* EM_AUTOURLDETECT, EM_GETAUTOURLDETECT */
        case 0xD7: {                                              /* EM_CHARFROMPOS (POINTL) */
            unsigned char *p = sys_lp(lpa, 8);
            if (!p) return 0;
            return e->cursorForPosition(e->viewport()->mapFrom(this, QPoint(cc_get32(p), cc_get32(p + 4)))).position();
        }
        case 0xD6: {                                              /* EM_POSFROMCHAR (POINTL *, char) */
            QTextCursor k(e->document()); k.setPosition(std::max(0, std::min((int)lp, len())));
            QRect r = e->cursorRect(k);
            QPoint pt = e->viewport()->mapTo(this, r.topLeft());
            if (wp) if (vb_i32 *p = (vb_i32 *)vb_ptr_try(wp, 8)) { p[0] = pt.x(); p[1] = pt.y(); }
            return 0;
        }
        case 0x47C: case 0x44F: {                                 /* EM_FINDTEXTEXW, EM_FINDTEXT (wp: FR_DOWN 1, FR_WHOLEWORD 2, FR_MATCHCASE 4) */
            unsigned char *p = sys_lp(lpa, 12);
            if (!p) return -1;
            int a = cc_get32(p), b = cc_get32(p + 4);
            QString what = m == 0x47C || s->wide ? sys_ptext(cc_get32(p + 8), true) : sys_ptext(cc_get32(p + 8), false);
            QTextDocument::FindFlags ff;
            if (wp & 2) ff |= QTextDocument::FindWholeWords;
            if (wp & 4) ff |= QTextDocument::FindCaseSensitively;
            if (!(wp & 1)) ff |= QTextDocument::FindBackward;
            QTextCursor k(e->document()); k.setPosition(std::max(0, std::min(a, len())));
            QTextCursor f = e->document()->find(what, k, ff);
            if (f.isNull() || (b >= 0 && f.selectionEnd() > std::max(a, b))) return -1;
            if (m == 0x47C) { cc_put32(p + 12, f.selectionStart()); cc_put32(p + 16, f.selectionEnd()); }
            return f.selectionStart();
        }
        case 0x432: return QApplication::clipboard()->mimeData() && QApplication::clipboard()->mimeData()->hasText();   /* EM_CANPASTE */
        case 0x440: case 0x302: e->paste(); return 0;             /* EM_PASTESPECIAL, WM_PASTE */
        case 0x300: e->cut(); return 0;                           /* WM_CUT */
        case 0x301: e->copy(); return 0;                          /* WM_COPY */
        case 0x303: c.removeSelectedText(); return 0;             /* WM_CLEAR */
        case 0x439: return 0;                                     /* EM_FORMATRANGE (printing: none) */
        case 0x4CC: case 0x4CA: return 0;                         /* EM_SETEDITSTYLE, EM_SETTYPOGRAPHYOPTIONS */
        case 0xCC: return 0;                                      /* EM_SETPASSWORDCHAR */
        case 0xD2: return 0;                                      /* EM_GETPASSWORDCHAR */
        case 0x4DD: {                                             /* EM_GETSCROLLPOS (POINT *) */
            if (unsigned char *p = sys_lp(lpa, 8)) { cc_put32(p, e->horizontalScrollBar()->value()); cc_put32(p + 4, e->verticalScrollBar()->value()); }
            return 1;
        }
        case 0x4DE: {                                             /* EM_SETSCROLLPOS */
            if (unsigned char *p = sys_lp(lpa, 8)) { e->horizontalScrollBar()->setValue(cc_get32(p)); e->verticalScrollBar()->setValue(cc_get32(p + 4)); }
            return 1;
        }
        case 0x30: {                                              /* WM_SETFONT: the default font */
            if (GdiObj *f = gdi_of((vb_i32)wp)) if (f->type == 5) { e->setFont(f->font); e->document()->setDefaultFont(f->font); }
            s->font = (vb_i32)wp;
            return 0;
        }
        }
        return -2;
    }
protected:
    void resizeEvent(QResizeEvent *) override { e->setGeometry(rect()); }
};
