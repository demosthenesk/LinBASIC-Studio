/* winui.c - for Windows (Phase 20.11, GitHub issue #10): MsgBox and InputBox of a GUI program without forms (the
 * MessageBox of Windows, and a dialog of InputBox made in memory as VB6's: a prompt, OK and Cancel at the right, the
 * text box under them; a console program, or one with forms - the forms runtime has its own -, does not come here),
 * and the real procedures of AddressOf (vb_win_thunk).
 * Apart from vbrt.h (windows.h names VT_EMPTY too).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifdef _WIN32
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

/* the program was linked for the GUI subsystem (its PE header) */
int lbw_gui(void)
{
    static int k = -1;
    if (k < 0) {
        const unsigned char *b = (const unsigned char *)GetModuleHandleW(NULL);
        const IMAGE_DOS_HEADER *d = (const IMAGE_DOS_HEADER *)b;
        const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(b + d->e_lfanew);
        k = nt->OptionalHeader.Subsystem == IMAGE_SUBSYSTEM_WINDOWS_GUI;
    }
    return k;
}

int lbw_hinstance(void)
{
    ULONG_PTR h = (ULONG_PTR)GetModuleHandleW(NULL);
    return (int)(DWORD)h;                       /* (64-bit above 4 GB: its low 32 bits, as GetModuleHandle gives a Long;
                                                   winui.c's procedures of 64-bit Windows take it for the module) */
}
int lbw_threadid(void) { return (int)GetCurrentThreadId(); }   /* App.ThreadID (core.c) */

int lbw_msgbox(const WCHAR *prompt, const WCHAR *title, unsigned flags)
{
    return MessageBoxW(GetActiveWindow(), prompt, title, flags);
}

/* ---------------------------------------------------------------- InputBox */
enum { ID_PROMPT = 100, ID_TEXT = 101 };
struct ib { const WCHAR *prompt, *title, *def; WCHAR *out; int cap, ok, x, y; };

static INT_PTR CALLBACK ib_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    struct ib *b = (struct ib *)GetWindowLongPtrW(h, DWLP_USER);
    switch (m) {
    case WM_INITDIALOG:
        b = (struct ib *)l;
        SetWindowLongPtrW(h, DWLP_USER, (LONG_PTR)b);
        SetWindowTextW(h, b->title);
        SetDlgItemTextW(h, ID_PROMPT, b->prompt);
        SetDlgItemTextW(h, ID_TEXT, b->def);
        SendDlgItemMessageW(h, ID_TEXT, EM_SETSEL, 0, -1);
        if (b->x != INT_MIN && b->y != INT_MIN)      /* xpos, ypos: twips from the top left (at 96 points an inch) */
            SetWindowPos(h, NULL, MulDiv(b->x, 96, 1440), MulDiv(b->y, 96, 1440), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        SetFocus(GetDlgItem(h, ID_TEXT));
        return FALSE;
    case WM_COMMAND:
        if (LOWORD(w) == IDOK) {
            GetDlgItemTextW(h, ID_TEXT, b->out, b->cap);
            b->ok = 1;
            EndDialog(h, IDOK);
            return TRUE;
        }
        if (LOWORD(w) == IDCANCEL) { EndDialog(h, IDCANCEL); return TRUE; }
        break;
    }
    return FALSE;
}

/* a DLGTEMPLATE item: x y cx cy in dialog units */
static WORD *ib_item(WORD *p, DWORD style, short x, short y, short cx, short cy, WORD id, WORD cls, const WCHAR *text)
{
    p = (WORD *)(((ULONG_PTR)p + 3) & ~(ULONG_PTR)3);   /* (each item on a DWORD) */
    DLGITEMTEMPLATE *it = (DLGITEMTEMPLATE *)p;
    it->style = style | WS_CHILD | WS_VISIBLE; it->dwExtendedStyle = 0;
    it->x = x; it->y = y; it->cx = cx; it->cy = cy; it->id = id;
    p = (WORD *)(it + 1);
    *p++ = 0xFFFF; *p++ = cls;                          /* 0x80 button, 0x81 edit, 0x82 static */
    size_t n = wcslen(text);
    memcpy(p, text, (n + 1) * sizeof(WCHAR)); p += n + 1;
    *p++ = 0;                                           /* (no creation data) */
    return p;
}

/* returns 1 with out set (OK), 0 (Cancel: VB6 gives "") */
int lbw_inputbox(const WCHAR *prompt, const WCHAR *title, const WCHAR *def, WCHAR *out, int cap, int x, int y)
{
    WORD *buf = (WORD *)calloc(1, 4096);
    if (!buf) return 0;
    DLGTEMPLATE *t = (DLGTEMPLATE *)buf;
    t->style = DS_MODALFRAME | DS_SETFONT | WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_CENTER;
    t->cdit = 4; t->x = 0; t->y = 0; t->cx = 248; t->cy = 92;   /* (VB6's InputBox: 4785 x 2205 twips) */
    if (x != INT_MIN && y != INT_MIN) t->style &= ~DS_CENTER;
    WORD *p = (WORD *)(t + 1);
    *p++ = 0; *p++ = 0; *p++ = 0;                       /* no menu, the dialog class, the title set later */
    *p++ = 8;                                           /* the font: 8 points */
    const WCHAR *face = L"MS Shell Dlg";
    memcpy(p, face, (wcslen(face) + 1) * sizeof(WCHAR)); p += wcslen(face) + 1;
    p = ib_item(p, SS_LEFT | SS_NOPREFIX, 7, 7, 172, 56, ID_PROMPT, 0x82, L"");
    p = ib_item(p, BS_DEFPUSHBUTTON | WS_TABSTOP, 186, 7, 55, 14, IDOK, 0x80, L"OK");
    p = ib_item(p, BS_PUSHBUTTON | WS_TABSTOP, 186, 25, 55, 14, IDCANCEL, 0x80, L"Cancel");
    p = ib_item(p, ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 7, 70, 234, 13, ID_TEXT, 0x81, L"");
    struct ib b = { prompt, title, def, out, cap, 0, x, y };
    if (cap > 0) out[0] = 0;
    DialogBoxIndirectParamW(GetModuleHandleW(NULL), t, GetActiveWindow(), ib_proc, (LPARAM)&b);
    free(buf);
    return b.ok;
}

/* ---------------------------------------------------------------- AddressOf
 * a procedure of Windows' calling convention for a callback of the program (vb_cbfn: argc, argv of Long values):
 *   32-bit: __stdcall, its nargs words on the stack are argv; ret 4 * nargs
 *   64-bit: the four registers and the stack into an array of 32-bit values on its own stack; the result (a Long)
 *           sign-extended into RAX. Its code lies in the low 2 GB, so that its address fits in a Long. It calls
 *           lbw_cb64, which keeps the four 64-bit registers for DefWindowProc and CallWindowProc. */
typedef int (*lbw_cbfn)(int argc, int *argv);
static unsigned char *th_mem, *th_end;

static unsigned char *th_alloc(size_t n)
{
    if (!th_mem || th_mem + n > th_end) {
        const size_t sz = 65536;
        unsigned char *m = NULL;
#if defined(_WIN64)
        for (ULONG_PTR a = 0x20000000; !m && a < 0x7FF00000; a += sz)
            m = (unsigned char *)VirtualAlloc((void *)a, sz, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
#else
        m = (unsigned char *)VirtualAlloc(NULL, sz, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
#endif
        if (!m) return NULL;
        th_mem = m; th_end = m + sz;
    }
    unsigned char *r = th_mem;
    th_mem += (n + 15) & ~(size_t)15;
    return r;
}


/* ---------------------------------------------------------------- 64-bit Windows: the Types of 32-bit Windows
 * (Phase 20.13 c) A VB6 program declares the structures of user32 with Long members (WNDCLASSEX of 48 bytes, MSG of
 * 28, PAINTSTRUCT of 64), the window procedure with four Longs. 64-bit Windows has pointers of 8 bytes in them, so
 * the procedures below take the program's 32-bit layout and give Windows its own (and back): RegisterClass(Ex),
 * GetClassInfoEx, GetMessage, PeekMessage, TranslateMessage, DispatchMessage, IsDialogMessage, TranslateAccelerator,
 * BeginPaint, EndPaint; Get/SetWindowLong of GWL_WNDPROC, GWL_HINSTANCE, GWL_HWNDPARENT (64-bit Windows refuses
 * them: *LongPtr); App.hInstance of a program above 4 GB (lbw_hinstance) as the real module; DefWindowProc and
 * CallWindowProc with the full wParam and lParam of the message the window procedure was called with (a pointer in
 * lParam of WM_NCCREATE, WM_CREATE ... does not fit in a Long: lbw_cb64 keeps the 64-bit arguments of each call of
 * a procedure of AddressOf). A program whose Types are 64-bit (PtrSafe, LongPtr) has other sizes: not touched. */
#if defined(_WIN64)
static ULONG_PTR *cb_frames[64];
static int cb_depth;
int lbw_cb64(lbw_cbfn f, int nargs, int *argv, ULONG_PTR *r64)
{
    if (cb_depth < 64) cb_frames[cb_depth] = r64;
    cb_depth++;
    int r = f(nargs, argv);
    cb_depth--;
    return r;
}
/* the full arguments of a message whose low 32 bits the program passes on */
static void x_restore(HWND *h, UINT m, WPARAM *wp, LPARAM *lp)
{
    for (int k = (cb_depth < 64 ? cb_depth : 64) - 1; k >= 0; k--) {
        ULONG_PTR *a = cb_frames[k];
        if ((DWORD)a[0] == (DWORD)(ULONG_PTR)*h && (UINT)a[1] == m) {
            *h = (HWND)a[0];
            if ((DWORD)a[2] == (DWORD)*wp) *wp = (WPARAM)a[2];
            if ((DWORD)a[3] == (DWORD)*lp) *lp = (LPARAM)a[3];
            return;
        }
    }
}
/* the messages GetMessage / PeekMessage gave: their full wParam and lParam for DispatchMessage */
static MSG x_last[16];
static int x_nlast;
static void msg_to32(const MSG *m, unsigned char *d)
{
    int v[7] = { (int)(LONG_PTR)m->hwnd, (int)m->message, (int)m->wParam, (int)m->lParam, (int)m->time, m->pt.x, m->pt.y };
    memcpy(d, v, 28);
    x_last[x_nlast++ & 15] = *m;
}
static void msg_from32(const unsigned char *d, MSG *m)
{
    int v[7]; memcpy(v, d, 28);
    memset(m, 0, sizeof *m);
    m->hwnd = (HWND)(LONG_PTR)v[0]; m->message = (UINT)v[1];
    m->wParam = (WPARAM)(LONG_PTR)v[2]; m->lParam = (LPARAM)v[3];
    m->time = (DWORD)v[4]; m->pt.x = v[5]; m->pt.y = v[6];
    for (int k = 0; k < 16; k++) {
        const MSG *l = &x_last[(x_nlast - 1 - k) & 15];
        if (l->message == m->message && (DWORD)(ULONG_PTR)l->hwnd == (DWORD)v[0] && (DWORD)l->wParam == (DWORD)v[2] &&
            (DWORD)l->lParam == (DWORD)v[3]) {
            m->hwnd = l->hwnd; m->wParam = l->wParam; m->lParam = l->lParam;
            break;
        }
    }
}
/* procedures above 4 GB (the window procedures of Windows' classes): a number of their own for the program */
static ULONG_PTR x_procs[256];
static int x_nprocs;
#define X_PROC_BASE 0x7D000000
static LONG x_proc_token(ULONG_PTR p)
{
    if (p <= 0x7FFFFFFF) return (LONG)p;
    for (int i = 0; i < x_nprocs; i++) if (x_procs[i] == p) return X_PROC_BASE + i;
    if (x_nprocs >= 256) return (LONG)p;
    x_procs[x_nprocs] = p;
    return X_PROC_BASE + x_nprocs++;
}
static ULONG_PTR x_proc_real(LONG v)
{
    if (v >= X_PROC_BASE && v < X_PROC_BASE + x_nprocs) return x_procs[v - X_PROC_BASE];
    return (ULONG_PTR)(LONG_PTR)v;
}
static HINSTANCE x_hinst(LONG_PTR v)
{
    if ((int)v == lbw_hinstance() || (int)v == 0x400000) return GetModuleHandleW(NULL);
    return (HINSTANCE)v;
}
typedef void *(*lbw_res)(int addr);
static const char *x_str(lbw_res res, int v) { return (unsigned)v < 0x10000 ? (const char *)(ULONG_PTR)(unsigned)v : (const char *)res(v); }
static PAINTSTRUCT x_ps[16]; static HWND x_psw[16];
/* the mixer of winmm: MIXERLINE (168 bytes in 32-bit Windows, 172: dwUser), MIXERLINECONTROLS (24, 28), MIXERCONTROLDETAILS
   (24, 32); a MIXERCONTROL has no pointer (the same layout) */
static int x64_winmm(const char *e, int argc, long long *q, const int *sz, lbw_res res, long long *ret)
{
    unsigned char *p1 = argc > 1 ? (unsigned char *)(ULONG_PTR)q[1] : NULL;
    if (!p1 || argc != 3) return 0;
    if ((!strcmp(e, "mixerGetLineInfoA") || !strcmp(e, "mixerGetLineInfo")) && sz[1] == 168) {
        int v[10]; memcpy(v, p1, 40);           /* (mmsystem's structures are packed: field by field) */
        MIXERLINEA l; memset(&l, 0, sizeof l);
        l.cbStruct = sizeof l; l.dwDestination = (DWORD)v[1]; l.dwSource = (DWORD)v[2]; l.dwLineID = (DWORD)v[3];
        l.fdwLine = (DWORD)v[4]; l.dwUser = (DWORD_PTR)(LONG_PTR)v[5]; l.dwComponentType = (DWORD)v[6];
        l.cChannels = (DWORD)v[7]; l.cConnections = (DWORD)v[8]; l.cControls = (DWORD)v[9];
        memcpy(l.szShortName, p1 + 40, 16); memcpy(l.szName, p1 + 56, 64);
        memcpy(&l.Target.dwType, p1 + 120, 4); memcpy(&l.Target.dwDeviceID, p1 + 124, 4);
        memcpy(&l.Target.wMid, p1 + 128, 2); memcpy(&l.Target.wPid, p1 + 130, 2);
        memcpy(&l.Target.vDriverVersion, p1 + 132, 4); memcpy(l.Target.szPname, p1 + 136, 32);
        *ret = mixerGetLineInfoA((HMIXEROBJ)(ULONG_PTR)q[0], &l, (DWORD)q[2]);
        v[1] = (int)l.dwDestination; v[2] = (int)l.dwSource; v[3] = (int)l.dwLineID; v[4] = (int)l.fdwLine;
        v[5] = (int)l.dwUser; v[6] = (int)l.dwComponentType; v[7] = (int)l.cChannels; v[8] = (int)l.cConnections;
        v[9] = (int)l.cControls;
        memcpy(p1 + 4, v + 1, 36);
        memcpy(p1 + 40, l.szShortName, 16); memcpy(p1 + 56, l.szName, 64);
        memcpy(p1 + 120, &l.Target.dwType, 4); memcpy(p1 + 124, &l.Target.dwDeviceID, 4);
        memcpy(p1 + 128, &l.Target.wMid, 2); memcpy(p1 + 130, &l.Target.wPid, 2);
        memcpy(p1 + 132, &l.Target.vDriverVersion, 4); memcpy(p1 + 136, l.Target.szPname, 32);
        return 1;
    }
    if ((!strcmp(e, "mixerGetLineControlsA") || !strcmp(e, "mixerGetLineControls")) && sz[1] == 24) {
        int v[6]; memcpy(v, p1, 24);
        MIXERLINECONTROLSA c; memset(&c, 0, sizeof c);
        c.cbStruct = sizeof c; c.dwLineID = (DWORD)v[1]; c.dwControlID = (DWORD)v[2]; c.cControls = (DWORD)v[3];
        c.cbmxctrl = (DWORD)v[4]; c.pamxctrl = (MIXERCONTROLA *)res(v[5]);
        *ret = mixerGetLineControlsA((HMIXEROBJ)(ULONG_PTR)q[0], &c, (DWORD)q[2]);
        v[1] = (int)c.dwLineID; v[2] = (int)c.dwControlID; v[3] = (int)c.cControls;
        memcpy(p1 + 4, v + 1, 12);
        return 1;
    }
    int get = !strcmp(e, "mixerGetControlDetailsA") || !strcmp(e, "mixerGetControlDetails");
    if ((get || !strcmp(e, "mixerSetControlDetails")) && sz[1] == 24) {
        int v[6]; memcpy(v, p1, 24);
        MIXERCONTROLDETAILS c; memset(&c, 0, sizeof c);
        c.cbStruct = sizeof c; c.dwControlID = (DWORD)v[1]; c.cChannels = (DWORD)v[2];
        c.hwndOwner = (HWND)(LONG_PTR)v[3];       /* (the union: cMultipleItems in its low 32 bits) */
        c.cbDetails = (DWORD)v[4]; c.paDetails = res(v[5]);
        *ret = get ? mixerGetControlDetailsA((HMIXEROBJ)(ULONG_PTR)q[0], &c, (DWORD)q[2])
                   : mixerSetControlDetails((HMIXEROBJ)(ULONG_PTR)q[0], &c, (DWORD)q[2]);
        return 1;
    }
    return 0;
}
/* GetObject of gdi32 in the layout of 32-bit Windows, as a VB6 program reads it (oracle w_gdidib in Win7 64-bit):
   BITMAP 24 bytes (bmBits a Long), DIBSECTION 84 (dshSection a Long), LOGBRUSH 12 (lbHatch a Long); the size asked
   with no buffer is the 32-bit one; LOGPEN, LOGFONT, the palette: the same layout, the real call */
static int x64_gdi32(const char *e, int argc, long long *q, const int *sz, long long *ret)
{
    (void)sz;
    if (!(!strcmp(e, "GetObjectA") || !strcmp(e, "GetObjectW") || !strcmp(e, "GetObject")) || argc != 3) return 0;
    HMODULE g = GetModuleHandleA("gdi32.dll");  /* (vbrt.dll does not link gdi32) */
    if (!g) g = LoadLibraryA("gdi32.dll");
    int (WINAPI *GetObjectW)(HANDLE, int, void *) = g ? (int (WINAPI *)(HANDLE, int, void *))(void *)GetProcAddress(g, "GetObjectW") : 0;
    DWORD (WINAPI *GetObjectType)(HGDIOBJ) = g ? (DWORD (WINAPI *)(HGDIOBJ))(void *)GetProcAddress(g, "GetObjectType") : 0;
    if (!GetObjectW || !GetObjectType) return 0;
    HGDIOBJ h = (HGDIOBJ)(LONG_PTR)(LONG)q[0];
    int cb = (int)q[1];
    unsigned char *out = (unsigned char *)(ULONG_PTR)q[2];
    DWORD t = GetObjectType(h);
    if (t == OBJ_BITMAP) {
        DIBSECTION ds; memset(&ds, 0, sizeof ds);
        if (!out) { int n = GetObjectW(h, 0, NULL); *ret = n == (int)sizeof(DIBSECTION) ? 84 : n == (int)sizeof(BITMAP) ? 24 : n; return 1; }
        int n = GetObjectW(h, cb >= 84 ? (int)sizeof ds : (int)sizeof(BITMAP), &ds);
        if (!n || cb < 24) { *ret = n ? 0 : n; return 1; }
        unsigned char b[84]; memset(b, 0, sizeof b);
        int v4[4] = { (int)ds.dsBm.bmType, (int)ds.dsBm.bmWidth, (int)ds.dsBm.bmHeight, (int)ds.dsBm.bmWidthBytes };
        memcpy(b, v4, 16);
        WORD w2[2] = { ds.dsBm.bmPlanes, ds.dsBm.bmBitsPixel }; memcpy(b + 16, w2, 4);
        int bits = (int)(LONG_PTR)ds.dsBm.bmBits;   /* (as a ByRef Long of CreateDIBSection gives the address) */
        memcpy(b + 20, &bits, 4);
        int m = 24;
        if (n == (int)sizeof(DIBSECTION) && cb >= 84) {
            memcpy(b + 24, &ds.dsBmih, 40);
            memcpy(b + 64, ds.dsBitfields, 12);
            int sec = (int)(LONG_PTR)ds.dshSection, off = (int)ds.dsOffset;
            memcpy(b + 76, &sec, 4); memcpy(b + 80, &off, 4);
            m = 84;
        }
        memcpy(out, b, (size_t)m);
        *ret = m;
        return 1;
    }
    if (t == OBJ_BRUSH) {
        if (!out) { *ret = 12; return 1; }
        LOGBRUSH lb; memset(&lb, 0, sizeof lb);
        int n = GetObjectW(h, sizeof lb, &lb);
        if (!n) { *ret = 0; return 1; }
        int v[3] = { (int)lb.lbStyle, (int)lb.lbColor, (int)lb.lbHatch };
        int m = cb < 12 ? cb : 12;
        if (m > 0) memcpy(out, v, (size_t)m);
        *ret = m > 0 ? m : 0;
        return 1;
    }
    return 0;
}

/* GDI+'s encoders / decoders (ImageCodecInfo: 104 bytes on 64-bit Windows, 76 on 32-bit, with 7 pointers) in the
   layout of 32-bit Windows, the strings and signatures after the array as GDI+ puts them, their addresses VarPtr
   numbers of the program's buffer (oracle w_gdip in Win7 64-bit: the PNG encoder by its MIME type at +48) */
/* GDI+'s startup and locked bits in the layout of 32-bit Windows (Phase 58b: VBD3D11's tutorials load their textures
   so - GdiplusStartup(token, input, output), GdipBitmapLockBits / GdipBitmapUnlockBits(bitmap, ..., BitmapData)):
   GdiplusStartupInput of 16 bytes there (24 here: its callback a pointer), the token a ULONG_PTR the program keeps in
   a Long, BitmapData of 24 bytes (32 here: Scan0 and Reserved pointers) - Scan0 a VarPtr number of the bits (CopyMemory
   ByVal uData.Scan0), the 64-bit record kept for the unlock (its Reserved is GDI+'s) */
static struct { unsigned key; unsigned char bd[32]; } gp_locks[64];
static struct { unsigned t32; ULONG_PTR t64; } gp_tokens[16];
static int x64_gdiplus_more(HMODULE m, const char *e, int argc, long long *q, const int *sz, long long *ret)
{
    extern int vb_varptr(const void *p, int size);   /* (dll.c) */
    if (!strcmp(e, "GdiplusStartup") && argc >= 2 && q[0] && q[1]) {
        typedef int (WINAPI *fn)(ULONG_PTR *, const void *, void *);
        fn f = (fn)(void *)GetProcAddress(m, "GdiplusStartup");
        if (!f) return 0;
        const unsigned char *in32 = (const unsigned char *)(ULONG_PTR)q[1];
        unsigned char in64[24] = { 0 };
        int cb = 0;
        memcpy(in64, in32, 4);                  /* GdiplusVersion */
        memcpy(&cb, in32 + 4, 4);               /* (DebugEventCallback: an AddressOf of the program - none here) */
        (void)cb;
        memcpy(in64 + 16, in32 + 8, 8);         /* SuppressBackgroundThread, SuppressExternalCodecs */
        unsigned char out64[16] = { 0 };
        ULONG_PTR tok = 0;
        *ret = f(&tok, in64, argc > 2 && q[2] ? out64 : NULL);
        unsigned t32 = (unsigned)tok;
        for (int i = 0; i < 16; i++) if (!gp_tokens[i].t64 || gp_tokens[i].t32 == t32) { gp_tokens[i].t32 = t32; gp_tokens[i].t64 = tok; break; }
        memcpy((void *)(ULONG_PTR)q[0], &t32, 4);
        if (argc > 2 && q[2]) {                  /* (the hooks: their low words, as a 32-bit program cannot call them) */
            memcpy((unsigned char *)(ULONG_PTR)q[2], out64, 4);
            memcpy((unsigned char *)(ULONG_PTR)q[2] + 4, out64 + 8, 4);
        }
        return 1;
    }
    if (!strcmp(e, "GdiplusShutdown") && argc >= 1) {
        typedef void (WINAPI *fn)(ULONG_PTR);
        fn f = (fn)(void *)GetProcAddress(m, "GdiplusShutdown");
        if (!f) return 0;
        ULONG_PTR tok = (ULONG_PTR)(unsigned)q[0];
        for (int i = 0; i < 16; i++) if (gp_tokens[i].t64 && gp_tokens[i].t32 == (unsigned)q[0]) { tok = gp_tokens[i].t64; gp_tokens[i].t64 = 0; break; }
        f(tok);
        *ret = 0;
        return 1;
    }
    if (!strcmp(e, "GdipBitmapLockBits") && argc == 5 && q[4] && sz[4] == 24) {
        typedef int (WINAPI *fn)(void *, const void *, unsigned, int, void *);
        fn f = (fn)(void *)GetProcAddress(m, "GdipBitmapLockBits");
        if (!f) return 0;
        unsigned char *bd32 = (unsigned char *)(ULONG_PTR)q[4], bd64[32] = { 0 };
        memcpy(bd64, bd32, 16);                 /* Width, Height, Stride, PixelFormat */
        int s32; memcpy(&s32, bd32 + 16, 4);
        if (s32) { extern void *vb_ptr_try(long long a, int size); void *r = vb_ptr_try((unsigned)s32, 1); void *sp = r ? r : (void *)(ULONG_PTR)(unsigned)s32; memcpy(bd64 + 16, &sp, 8); }
        *ret = f((void *)(LONG_PTR)(LONG)q[0], (const void *)(ULONG_PTR)q[1], (unsigned)q[2], (int)q[3], bd64);
        if (*ret == 0) {
            int h, st; void *scan;
            memcpy(&h, bd64 + 4, 4); memcpy(&st, bd64 + 8, 4); memcpy(&scan, bd64 + 16, 8);
            long long n = (long long)(st < 0 ? -st : st) * (h > 0 ? h : 1);
            int num = scan ? vb_varptr(st < 0 ? (const char *)scan + (long long)st * (h - 1) : scan, (int)(n > 0x7FFF0000 ? 0x7FFF0000 : n)) : 0;
            if (st < 0 && num) num -= st * (h - 1);
            memcpy(bd32, bd64, 16);
            memcpy(bd32 + 16, &num, 4);
            int rz = 0; memcpy(bd32 + 20, &rz, 4);
            for (int i = 0; i < 64; i++) if (!gp_locks[i].key || gp_locks[i].key == (unsigned)num) { gp_locks[i].key = (unsigned)num; memcpy(gp_locks[i].bd, bd64, 32); break; }
        }
        return 1;
    }
    if (!strcmp(e, "GdipBitmapUnlockBits") && argc == 2 && q[1] && sz[1] == 24) {
        typedef int (WINAPI *fn)(void *, void *);
        fn f = (fn)(void *)GetProcAddress(m, "GdipBitmapUnlockBits");
        if (!f) return 0;
        unsigned char *bd32 = (unsigned char *)(ULONG_PTR)q[1], bd64[32] = { 0 };
        unsigned key; memcpy(&key, bd32 + 16, 4);
        int found = 0;
        for (int i = 0; i < 64; i++) if (gp_locks[i].key && gp_locks[i].key == key) { memcpy(bd64, gp_locks[i].bd, 32); gp_locks[i].key = 0; found = 1; break; }
        if (!found) return 0;
        memcpy(bd64, bd32, 16);
        *ret = f((void *)(LONG_PTR)(LONG)q[0], bd64);
        return 1;
    }
    return 0;
}
static int x64_gdiplus(const char *e, int argc, long long *q, const int *sz, long long *ret)
{
    extern int vb_varptr(const void *p, int size);   /* (dll.c) */
    {
        HMODULE gm = GetModuleHandleA("gdiplus.dll");
        if (!gm) gm = GetModuleHandleA("gdiplus");
        if (gm && x64_gdiplus_more(gm, e, argc, q, sz, ret)) return 1;
    }
    int dec = !strncmp(e, "GdipGetImageDecoders", 20);
    if (strncmp(e, "GdipGetImageEncoders", 20) && !dec) return 0;
    HMODULE m = GetModuleHandleA("gdiplus.dll");
    if (!m) return 0;
    typedef int (WINAPI *sizefn)(UINT *, UINT *);
    typedef int (WINAPI *getfn)(UINT, UINT, void *);
    int sizes = !strcmp(e + 20, "Size");
    if (sizes && argc == 2 && q[0] && q[1]) {
        sizefn f = (sizefn)(void *)GetProcAddress(m, dec ? "GdipGetImageDecodersSize" : "GdipGetImageEncodersSize");
        if (!f) return 0;
        UINT n = 0, s = 0;
        *ret = f(&n, &s);
        *(UINT *)(ULONG_PTR)q[0] = n;
        *(UINT *)(ULONG_PTR)q[1] = s >= n * 28 ? s - n * 28 : s;
        return 1;
    }
    if (e[20] || argc != 3 || !q[2]) return 0;
    getfn f = (getfn)(void *)GetProcAddress(m, dec ? "GdipGetImageDecoders" : "GdipGetImageEncoders");
    if (!f) return 0;
    UINT n = (UINT)q[0], s32 = (UINT)q[1], s64 = s32 + n * 28;
    unsigned char *t = (unsigned char *)calloc(1, s64 ? s64 : 1), *out = (unsigned char *)(ULONG_PTR)q[2];
    if (!t) return 0;
    *ret = f(n, s64, t);
    if (*ret == 0) {
        unsigned char *rest = t + (size_t)n * 104;   /* the strings and signatures */
        size_t nrest = s64 - (size_t)n * 104;
        int base = vb_varptr(out, (int)s32);
        memcpy(out + (size_t)n * 76, rest, nrest);
        for (UINT i = 0; i < n; i++) {
            unsigned char *a = t + (size_t)i * 104, *b = out + (size_t)i * 76;
            memcpy(b, a, 32);                   /* Clsid, FormatID */
            static const int pf64[7] = { 32, 40, 48, 56, 64, 88, 96 }, pf32[7] = { 32, 36, 40, 44, 48, 68, 72 };
            for (int k = 0; k < 7; k++) {
                unsigned char *p; memcpy(&p, a + pf64[k], 8);
                int v = 0;
                if (p >= rest && p < rest + nrest) v = base + (int)((size_t)n * 76 + (size_t)(p - rest));
                else if (p) v = (int)(LONG_PTR)p;
                memcpy(b + pf32[k], &v, 4);
            }
            memcpy(b + 52, a + 72, 16);         /* Flags, Version, SigCount, SigSize */
        }
    }
    free(t);
    return 1;
}

/* lib: the library in lower case without .dll; q: the 64-bit arguments as the call would give them (a Type: the
   address of its 32-bit layout, sz its size); 1 with *ret: done here */
int lbw_x64(const char *lib, const char *e, int argc, long long *q, const int *sz, lbw_res res, long long *ret)
{
    if (!strcmp(lib, "winmm")) return x64_winmm(e, argc, q, sz, res, ret);
    if (!strcmp(lib, "ws2_32") || !strcmp(lib, "wsock32") || !strcmp(lib, "iphlpapi")) {   /* (ws64.c, Phase 50) */
        extern int lbw_ws64(const char *lib, const char *e, int argc, long long *q, const int *sz, long long *ret);
        return lbw_ws64(lib, e, argc, q, sz, ret);
    }
    if (!strcmp(lib, "crypt32") || !strcmp(lib, "ncrypt") || (!strcmp(lib, "kernel32") && !strcmp(e, "LocalFree"))) {
        /* (crypt64.c, Phase 50: the structures of crypt32 in the 32-bit layout) */
        extern int lbw_crypt64(const char *lib, const char *e, int argc, long long *q, const int *sz, lbw_res res, long long *ret);
        if (lbw_crypt64(lib, e, argc, q, sz, res, ret)) return 1;
        if (strcmp(lib, "kernel32")) return 0;
    }
    if (!strcmp(lib, "kernel32")) {
        /* IsWow64Process of the program itself: TRUE - a VB6 program is a 32-bit one on 64-bit Windows, and its
           Types and Longs are (fafalone's EventTrace: "This program is only compatible with 64 bit Windows.") */
        if (!strcmp(e, "IsWow64Process") && argc == 2 && q[1]) {
            HANDLE h = (HANDLE)(LONG_PTR)(LONG)q[0];
            if (h == GetCurrentProcess() || GetProcessId(h) == GetCurrentProcessId()) {
                *(int *)(ULONG_PTR)q[1] = 1;
                *ret = 1;
                return 1;
            }
        }
        return 0;
    }
    if (!strcmp(lib, "comctl32")) {
        /* the subclasses of comctl32 6 (Alias "#410" ... #413: fafalone's ucDriveCombo, ucSimplePlayer): the
           procedure of the program by its real address, DefSubclassProc with the message's full arguments */
        int ord = e[0] == '#' ? atoi(e + 1) : !strcmp(e, "SetWindowSubclass") ? 410 : !strcmp(e, "GetWindowSubclass") ? 411
                : !strcmp(e, "RemoveWindowSubclass") ? 412 : !strcmp(e, "DefSubclassProc") ? 413 : 0;
        if (ord < 410 || ord > 413) return 0;
        HMODULE m = GetModuleHandleA("comctl32.dll");
        if (!m) m = LoadLibraryA("comctl32.dll");
        FARPROC fp = m ? GetProcAddress(m, (LPCSTR)(ULONG_PTR)ord) : NULL;
        if (!fp) return 0;
        if (ord == 413 && argc == 4) {
            HWND h = (HWND)q[0]; WPARAM wp = (WPARAM)q[2]; LPARAM lp = (LPARAM)q[3];
            x_restore(&h, (UINT)q[1], &wp, &lp);
            *ret = (long long)((LRESULT (WINAPI *)(HWND, UINT, WPARAM, LPARAM))(void *)fp)(h, (UINT)q[1], wp, lp);
            return 1;
        }
        if (ord == 410 && argc >= 3) {          /* SetWindowSubclass(hWnd, pfn, uId, [dwRefData]) */
            *ret = ((BOOL (WINAPI *)(HWND, void *, UINT_PTR, DWORD_PTR))(void *)fp)((HWND)q[0],
                       (void *)x_proc_real((LONG)q[1]), (UINT_PTR)(ULONG)q[2], argc > 3 ? (DWORD_PTR)(ULONG)q[3] : 0);
            return 1;
        }
        if (ord == 412 && argc == 3) {          /* RemoveWindowSubclass(hWnd, pfn, uId) */
            *ret = ((BOOL (WINAPI *)(HWND, void *, UINT_PTR))(void *)fp)((HWND)q[0], (void *)x_proc_real((LONG)q[1]),
                                                                          (UINT_PTR)(ULONG)q[2]);
            return 1;
        }
        return 0;
    }
    if (!strcmp(lib, "gdi32")) return x64_gdi32(e, argc, q, sz, ret);
    if (!strcmp(lib, "gdiplus")) return x64_gdiplus(e, argc, q, sz, ret);
    if (strcmp(lib, "user32")) return 0;
    if (!strcmp(e, "CreateIconIndirect") && argc == 1 && q[0] && sz[0] == 20) {
        /* ICONINFO of 32-bit Windows (20 bytes: fIcon, the hot spot, the two bitmaps); oracle w_gdidib "icon True" */
        int v[5]; memcpy(v, (void *)(ULONG_PTR)q[0], 20);
        ICONINFO ii; ii.fIcon = v[0]; ii.xHotspot = (DWORD)v[1]; ii.yHotspot = (DWORD)v[2];
        ii.hbmMask = (HBITMAP)(LONG_PTR)v[3]; ii.hbmColor = (HBITMAP)(LONG_PTR)v[4];
        *ret = (long long)(LONG)(LONG_PTR)CreateIconIndirect(&ii);
        return 1;
    }
    if (!strcmp(e, "GetIconInfo") && argc == 2 && q[1] && sz[1] == 20) {
        ICONINFO ii; memset(&ii, 0, sizeof ii);
        *ret = GetIconInfo((HICON)(LONG_PTR)(LONG)q[0], &ii);
        if (*ret) {
            int v[5] = { ii.fIcon, (int)ii.xHotspot, (int)ii.yHotspot, (int)(LONG_PTR)ii.hbmMask, (int)(LONG_PTR)ii.hbmColor };
            memcpy((void *)(ULONG_PTR)q[1], v, 20);
        }
        return 1;
    }
    /* the module of the program as App.hInstance gives it (LoadIcon, LoadCursor, LoadImage ...): the real one */
    if (argc > 0 && (!strncmp(e, "Load", 4) || !strncmp(e, "CreateDialog", 12) || !strncmp(e, "DialogBox", 9)))
        q[0] = (long long)(LONG_PTR)x_hinst(q[0]);
    unsigned char *p0 = argc > 0 ? (unsigned char *)(ULONG_PTR)q[0] : NULL, *p1 = argc > 1 ? (unsigned char *)(ULONG_PTR)q[1] : NULL;
    if (!strcmp(e, "RegisterClassExA") && argc == 1 && p0 && sz[0] == 48) {
        int v[12]; memcpy(v, p0, 48);
        if (v[0] != 48) return 0;
        WNDCLASSEXA c; memset(&c, 0, sizeof c);
        c.cbSize = sizeof c; c.style = (UINT)v[1]; c.lpfnWndProc = (WNDPROC)x_proc_real(v[2]);
        c.cbClsExtra = v[3]; c.cbWndExtra = v[4]; c.hInstance = x_hinst(v[5]);
        c.hIcon = (HICON)(LONG_PTR)v[6]; c.hCursor = (HCURSOR)(LONG_PTR)v[7]; c.hbrBackground = (HBRUSH)(LONG_PTR)v[8];
        c.lpszMenuName = v[9] ? x_str(res, v[9]) : NULL; c.lpszClassName = x_str(res, v[10]); c.hIconSm = (HICON)(LONG_PTR)v[11];
        *ret = RegisterClassExA(&c);
        return 1;
    }
    if (!strcmp(e, "RegisterClassA") && argc == 1 && p0 && sz[0] == 40) {
        int v[10]; memcpy(v, p0, 40);
        WNDCLASSA c; memset(&c, 0, sizeof c);
        c.style = (UINT)v[0]; c.lpfnWndProc = (WNDPROC)x_proc_real(v[1]); c.cbClsExtra = v[2]; c.cbWndExtra = v[3];
        c.hInstance = x_hinst(v[4]); c.hIcon = (HICON)(LONG_PTR)v[5]; c.hCursor = (HCURSOR)(LONG_PTR)v[6];
        c.hbrBackground = (HBRUSH)(LONG_PTR)v[7]; c.lpszMenuName = v[8] ? x_str(res, v[8]) : NULL; c.lpszClassName = x_str(res, v[9]);
        *ret = RegisterClassA(&c);
        return 1;
    }
    if (!strcmp(e, "GetClassInfoExA") && argc == 3 && sz[2] == 48) {
        WNDCLASSEXA c; memset(&c, 0, sizeof c); c.cbSize = sizeof c;
        *ret = GetClassInfoExA(x_hinst(q[0]), (const char *)(ULONG_PTR)q[1], &c);
        if (*ret) {
            unsigned char *d = (unsigned char *)(ULONG_PTR)q[2];
            int v[9] = { 48, (int)c.style, (int)x_proc_token((ULONG_PTR)c.lpfnWndProc), c.cbClsExtra, c.cbWndExtra,
                         (int)(LONG_PTR)c.hInstance, (int)(LONG_PTR)c.hIcon, (int)(LONG_PTR)c.hCursor, (int)(LONG_PTR)c.hbrBackground };
            memcpy(d, v, 36);                   /* (the names: the program's own Strings stay) */
            int sm = (int)(LONG_PTR)c.hIconSm; memcpy(d + 44, &sm, 4);
        }
        return 1;
    }
    if ((!strcmp(e, "UnregisterClassA") || !strcmp(e, "UnregisterClassW")) && argc == 2) {
        *ret = e[15] == 'A' ? UnregisterClassA((const char *)(ULONG_PTR)q[0], x_hinst(q[1]))
                            : UnregisterClassW((const WCHAR *)(ULONG_PTR)q[0], x_hinst(q[1]));
        return 1;
    }
    if ((!strcmp(e, "CreateWindowExA") || !strcmp(e, "CreateWindowExW")) && argc == 12) {
        if (e[14] == 'A')
            *ret = (long long)(LONG_PTR)CreateWindowExA((DWORD)q[0], (const char *)(ULONG_PTR)q[1], (const char *)(ULONG_PTR)q[2],
                       (DWORD)q[3], (int)q[4], (int)q[5], (int)q[6], (int)q[7], (HWND)q[8], (HMENU)q[9], x_hinst(q[10]), (void *)q[11]);
        else
            *ret = (long long)(LONG_PTR)CreateWindowExW((DWORD)q[0], (const WCHAR *)(ULONG_PTR)q[1], (const WCHAR *)(ULONG_PTR)q[2],
                       (DWORD)q[3], (int)q[4], (int)q[5], (int)q[6], (int)q[7], (HWND)q[8], (HMENU)q[9], x_hinst(q[10]), (void *)q[11]);
        return 1;
    }
    if ((!strcmp(e, "GetMessageA") || !strcmp(e, "GetMessageW")) && argc == 4 && p0 && sz[0] == 28) {
        MSG m;
        BOOL r = e[10] == 'A' ? GetMessageA(&m, (HWND)q[1], (UINT)q[2], (UINT)q[3]) : GetMessageW(&m, (HWND)q[1], (UINT)q[2], (UINT)q[3]);
        if (r != -1) msg_to32(&m, p0);
        *ret = r;
        return 1;
    }
    if ((!strcmp(e, "PeekMessageA") || !strcmp(e, "PeekMessageW")) && argc == 5 && p0 && sz[0] == 28) {
        MSG m;
        BOOL r = e[11] == 'A' ? PeekMessageA(&m, (HWND)q[1], (UINT)q[2], (UINT)q[3], (UINT)q[4])
                              : PeekMessageW(&m, (HWND)q[1], (UINT)q[2], (UINT)q[3], (UINT)q[4]);
        if (r) msg_to32(&m, p0);
        *ret = r;
        return 1;
    }
    if (!strcmp(e, "TranslateMessage") && argc == 1 && p0 && sz[0] == 28) {
        MSG m; msg_from32(p0, &m); *ret = TranslateMessage(&m); return 1;
    }
    if ((!strcmp(e, "DispatchMessageA") || !strcmp(e, "DispatchMessageW")) && argc == 1 && p0 && sz[0] == 28) {
        MSG m; msg_from32(p0, &m);
        *ret = (int)(e[15] == 'A' ? DispatchMessageA(&m) : DispatchMessageW(&m));
        return 1;
    }
    if ((!strcmp(e, "IsDialogMessageA") || !strcmp(e, "IsDialogMessageW")) && argc == 2 && p1 && sz[1] == 28) {
        MSG m; msg_from32(p1, &m);
        *ret = e[15] == 'A' ? IsDialogMessageA((HWND)q[0], &m) : IsDialogMessageW((HWND)q[0], &m);
        return 1;
    }
    if ((!strcmp(e, "TranslateAcceleratorA") || !strcmp(e, "TranslateAcceleratorW")) && argc == 3 && sz[2] == 28) {
        MSG m; msg_from32((unsigned char *)(ULONG_PTR)q[2], &m);
        *ret = e[20] == 'A' ? TranslateAcceleratorA((HWND)q[0], (HACCEL)q[1], &m) : TranslateAcceleratorW((HWND)q[0], (HACCEL)q[1], &m);
        return 1;
    }
    if (!strcmp(e, "BeginPaint") && argc == 2 && p1 && sz[1] == 64) {
        PAINTSTRUCT ps; memset(&ps, 0, sizeof ps);
        HDC dc = BeginPaint((HWND)q[0], &ps);
        int v[8] = { (int)(LONG_PTR)ps.hdc, ps.fErase, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right, ps.rcPaint.bottom,
                     ps.fRestore, ps.fIncUpdate };
        memcpy(p1, v, 32); memcpy(p1 + 32, ps.rgbReserved, 32);
        int k = 0;
        while (k < 15 && x_psw[k] && x_psw[k] != (HWND)q[0]) k++;
        x_psw[k] = (HWND)q[0]; x_ps[k] = ps;
        *ret = (long long)(LONG_PTR)dc;
        return 1;
    }
    if (!strcmp(e, "EndPaint") && argc == 2 && p1 && sz[1] == 64) {
        PAINTSTRUCT ps; memset(&ps, 0, sizeof ps);
        int k = 0;
        while (k < 16 && x_psw[k] != (HWND)q[0]) k++;
        if (k < 16) { ps = x_ps[k]; x_psw[k] = 0; }
        else { int v[8]; memcpy(v, p1, 32); ps.hdc = (HDC)(LONG_PTR)v[0]; ps.fErase = v[1];
               ps.rcPaint.left = v[2]; ps.rcPaint.top = v[3]; ps.rcPaint.right = v[4]; ps.rcPaint.bottom = v[5]; }
        *ret = EndPaint((HWND)q[0], &ps);
        return 1;
    }
    if ((!strcmp(e, "DefWindowProcA") || !strcmp(e, "DefWindowProcW")) && argc == 4) {
        HWND h = (HWND)q[0]; WPARAM wp = (WPARAM)q[2]; LPARAM lp = (LPARAM)q[3];
        x_restore(&h, (UINT)q[1], &wp, &lp);
        *ret = e[13] == 'A' ? DefWindowProcA(h, (UINT)q[1], wp, lp) : DefWindowProcW(h, (UINT)q[1], wp, lp);
        return 1;
    }
    int gw = !strcmp(e, "GetWindowLongA") || !strcmp(e, "GetWindowLongW");
    int sw = !strcmp(e, "SetWindowLongA") || !strcmp(e, "SetWindowLongW");
    if ((gw && argc == 2) || (sw && argc == 3)) {
        int idx = (int)q[1];
        if (idx != GWLP_WNDPROC && idx != GWLP_HINSTANCE && idx != GWLP_HWNDPARENT) return 0;
        int wide = e[13] == 'W';
        LONG_PTR old;
        if (gw) old = wide ? GetWindowLongPtrW((HWND)q[0], idx) : GetWindowLongPtrA((HWND)q[0], idx);
        else {
            LONG_PTR nv = idx == GWLP_WNDPROC ? (LONG_PTR)x_proc_real((LONG)q[2]) : (LONG_PTR)(LONG)q[2];
            old = wide ? SetWindowLongPtrW((HWND)q[0], idx, nv) : SetWindowLongPtrA((HWND)q[0], idx, nv);
        }
        *ret = idx == GWLP_WNDPROC ? x_proc_token((ULONG_PTR)old) : (int)old;
        return 1;
    }
    return 0;
}
/* CallWindowProc to a procedure that is no AddressOf of the program (dll.c): the real one, the full arguments */
long long lbw_callwndproc(int wide, long long proc, long long h, long long m, long long wp, long long lp)
{
    HWND hw = (HWND)h; WPARAM w = (WPARAM)wp; LPARAM l = (LPARAM)lp;
    x_restore(&hw, (UINT)m, &w, &l);
    WNDPROC f = (WNDPROC)x_proc_real((LONG)proc);
    return wide ? CallWindowProcW(f, hw, (UINT)m, w, l) : CallWindowProcA(f, hw, (UINT)m, w, l);
}
#endif

void *vb_win_thunk(lbw_cbfn f, int nargs)
{
    if (nargs < 0) nargs = 0;
    if (nargs > 32) nargs = 32;
    unsigned char *c = th_alloc(64 + 16 * (size_t)nargs), *p = c;
    if (!c) return NULL;
#define B(x) (*p++ = (unsigned char)(x))
#define D32(x) do { unsigned v_ = (unsigned)(x); memcpy(p, &v_, 4); p += 4; } while (0)
#if defined(_WIN64)
    /* below rbp: the 32-bit arguments (A bytes), the four registers as they came (32 bytes: lbw_cb64), the space
       of the callee's registers (32) */
    int A = (4 * nargs + 15) & ~15, S = A + 64;
    B(0x55); B(0x48); B(0x89); B(0xE5);                              /* push rbp; mov rbp, rsp */
    B(0x48); B(0x81); B(0xEC); D32(S);                               /* sub rsp, S */
    B(0x48); B(0x89); B(0x8D); D32(-A - 32);                         /* mov [rbp-A-32], rcx */
    B(0x48); B(0x89); B(0x95); D32(-A - 24);                         /* mov [rbp-A-24], rdx */
    B(0x4C); B(0x89); B(0x85); D32(-A - 16);                         /* mov [rbp-A-16], r8 */
    B(0x4C); B(0x89); B(0x8D); D32(-A - 8);                          /* mov [rbp-A-8], r9 */
    static const unsigned char reg[4][3] = { { 0x89, 0x8D, 0 }, { 0x89, 0x95, 0 }, { 0x44, 0x89, 0x85 }, { 0x44, 0x89, 0x8D } };
    for (int i = 0; i < nargs; i++) {
        int dst = -A + 4 * i;
        if (i < 4) {                                                 /* mov [rbp+dst], ecx / edx / r8d / r9d */
            if (reg[i][2]) { B(reg[i][0]); B(reg[i][1]); B(reg[i][2]); } else { B(reg[i][0]); B(reg[i][1]); }
            D32(dst);
        } else {                                                     /* mov eax, [rbp+48+8(i-4)]; mov [rbp+dst], eax */
            B(0x8B); B(0x85); D32(48 + 8 * (i - 4));
            B(0x89); B(0x85); D32(dst);
        }
    }
    B(0x48); B(0xB9); { ULONG_PTR a = (ULONG_PTR)f; memcpy(p, &a, 8); p += 8; }   /* mov rcx, f */
    B(0xBA); D32(nargs);                                             /* mov edx, nargs */
    B(0x4C); B(0x8D); B(0x85); D32(-A);                              /* lea r8, [rbp-A] */
    B(0x4C); B(0x8D); B(0x8D); D32(-A - 32);                         /* lea r9, [rbp-A-32] */
    B(0x48); B(0xB8); { ULONG_PTR a = (ULONG_PTR)lbw_cb64; memcpy(p, &a, 8); p += 8; }   /* mov rax, lbw_cb64 */
    B(0xFF); B(0xD0);                                                /* call rax: lbw_cb64(f, nargs, argv, r64) */
    B(0x48); B(0x63); B(0xC0);                                       /* movsxd rax, eax */
    B(0xC9); B(0xC3);                                                /* leave; ret */
#else
    B(0x55); B(0x89); B(0xE5);                                       /* push ebp; mov ebp, esp */
    B(0x8D); B(0x45); B(0x08);                                       /* lea eax, [ebp+8]: argv */
    B(0x50);                                                         /* push eax */
    B(0x68); D32(nargs);                                             /* push nargs */
    B(0xB8); D32((ULONG_PTR)f);                                      /* mov eax, f */
    B(0xFF); B(0xD0);                                                /* call eax (cdecl) */
    B(0x83); B(0xC4); B(0x08);                                       /* add esp, 8 */
    B(0x5D);                                                         /* pop ebp */
    B(0xC2); B((4 * nargs) & 0xFF); B((4 * nargs) >> 8);             /* ret 4 * nargs */
#endif
#undef B
#undef D32
    FlushInstructionCache(GetCurrentProcess(), c, (SIZE_T)(p - c));
    return c;
}
#endif

/* the vtable of VB6 of a form / user control (Phase 20.17, cgen vt6_code): each slot a real procedure that starts with
 * jmp (&HE9, the signature the self-subclassers of Paul Caton / LaVolpe look for: GetAddressOfEx, zProbe) to the
 * procedure of vb_win_thunk of its vb_cbfn; a 0 after the last */
void vb_vt6_fill(void **vt, const lbw_cbfn *fns, const unsigned char *na, int n)
{
    unsigned char *c = th_alloc(8 * (size_t)(n > 0 ? n : 1));
    for (int i = 0; i < n; i++) {
        void *t = vb_win_thunk(fns[i], na[i]);
        unsigned char *s = c ? c + 8 * (size_t)i : NULL;
        if (!s || !t) { vt[i] = NULL; continue; }
        int rel = (int)((unsigned char *)t - (s + 5));
        s[0] = 0xE9; memcpy(s + 1, &rel, 4); s[5] = s[6] = s[7] = 0xCC;
        vt[i] = s;
    }
    vt[n] = NULL;
}

/* the bytes readable from p to the end of its region of committed memory (0: none) - the forms runtime reads a string
   a program gave by number with it (winapi_ext.inc wstr_arg) */
long long lbw_readable(const void *p)
{
    MEMORY_BASIC_INFORMATION mb;
    if (!p || !VirtualQuery(p, &mb, sizeof mb) || mb.State != MEM_COMMIT || (mb.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !mb.Protect)
        return 0;
    return (long long)((const char *)mb.BaseAddress + mb.RegionSize - (const char *)p);
}

/* the address of a member of an object (wqweto's InitAddressOfMethod; component.c, Phase 49): __stdcall code that
   the x86 thunks of a program can call, its arguments pop bytes - fn(slot, code, the arguments) (cdecl) */
#if defined(__i386__)
void *lbw_method_stub(int slot, int code, int pop, void *fn)
{
    static unsigned char *page; static int used;
    if (!page || used + 32 > 4096) {
        page = (unsigned char *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        used = 0;
        if (!page) return NULL;
    }
    unsigned char *p = page + used, *q = p;
    unsigned short r = (unsigned short)pop;
    used += 32;
    *q++ = 0x8D; *q++ = 0x44; *q++ = 0x24; *q++ = 0x04;     /* lea eax, [esp+4]: the arguments */
    *q++ = 0x50;                                            /* push eax */
    *q++ = 0x68; memcpy(q, &code, 4); q += 4;               /* push code */
    *q++ = 0x68; memcpy(q, &slot, 4); q += 4;               /* push slot */
    *q++ = 0xB8; memcpy(q, &fn, 4); q += 4;                 /* mov eax, fn */
    *q++ = 0xFF; *q++ = 0xD0;                               /* call eax */
    *q++ = 0x83; *q++ = 0xC4; *q++ = 0x0C;                  /* add esp, 12 */
    *q++ = 0xC2; memcpy(q, &r, 2); q += 2;                  /* ret pop */
    FlushInstructionCache(GetCurrentProcess(), p, (SIZE_T)(q - p));
    return p;
}
#endif

/* a number that is the address of executable memory: a procedure of machine code the program made (component.c) */
int lbw_native_proc(long long h)
{
    MEMORY_BASIC_INFORMATION mb;
    if (h < 0x10000 || h > 0x7FFFFFFFLL) return 0;
    if (!VirtualQuery((void *)(intptr_t)h, &mb, sizeof mb) || mb.State != MEM_COMMIT) return 0;
    return (mb.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}

/* VBRT_TRACE: a crash of the program (an access violation in a DLL, a bad pointer of a Declare) printed with the
   module and offset of the address, then the addresses in code that are on the stack (a backtrace without symbols:
   nm of the unstripped build, LBVC_NOSTRIP=1, gives the procedures) */
#include <stdio.h>
static void crash_where(const char *what, ULONG_PTR a)
{
    HMODULE m = NULL; char n[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)a, &m) && m) {
        GetModuleFileNameA(m, n, sizeof n);
        const char *b = strrchr(n, '\\');
        fprintf(stderr, "%s %p %s+0x%lx\n", what, (void *)a, b ? b + 1 : n, (unsigned long)(a - (ULONG_PTR)m));
    } else fprintf(stderr, "%s %p\n", what, (void *)a);
}
static LONG WINAPI crash_filter(EXCEPTION_POINTERS *e)
{
    { extern void vb_dll_ring_dump(void); vb_dll_ring_dump(); }
    fprintf(stderr, "crash: code %08lx\n", (unsigned long)e->ExceptionRecord->ExceptionCode);
    if (e->ExceptionRecord->ExceptionCode == 0xC0000005 && e->ExceptionRecord->NumberParameters >= 2)
        fprintf(stderr, "crash: %s of %p\n", e->ExceptionRecord->ExceptionInformation[0] == 1 ? "write" :
                e->ExceptionRecord->ExceptionInformation[0] == 8 ? "execution" : "read",
                (void *)e->ExceptionRecord->ExceptionInformation[1]);
    crash_where("crash: at", (ULONG_PTR)e->ExceptionRecord->ExceptionAddress);
#ifdef _WIN64
    ULONG_PTR *sp = (ULONG_PTR *)e->ContextRecord->Rsp;
#else
    ULONG_PTR *sp = (ULONG_PTR *)e->ContextRecord->Esp;
#endif
    int k = 0;
    for (int i = 0; i < 2048 && k < 40; i++) {
        MEMORY_BASIC_INFORMATION mb;
        if (!VirtualQuery(sp + i, &mb, sizeof mb) || mb.State != MEM_COMMIT) break;
        ULONG_PTR v = sp[i];
        if (v < 0x10000 || !VirtualQuery((void *)v, &mb, sizeof mb) || mb.State != MEM_COMMIT || mb.Type != MEM_IMAGE ||
            !(mb.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
            continue;
        crash_where("crash: stack", v);
        k++;
    }
    fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}
void lbw_trace_addr(const char *what, void *a)
{
    crash_where(what, (ULONG_PTR)a);
    if (getenv("VBRT_TRACE_STACK")) {           /* (with VBRT_TRACE) the code addresses on the stack too: nm of an unstripped build */
        volatile ULONG_PTR here = 0;
        ULONG_PTR *sp = (ULONG_PTR *)&here;
        int k = 0;
        for (int i = 0; i < 1024 && k < 24; i++) {
            MEMORY_BASIC_INFORMATION mb;
            if (!VirtualQuery(sp + i, &mb, sizeof mb) || mb.State != MEM_COMMIT) break;
            ULONG_PTR v = sp[i];
            if (v < 0x10000 || !VirtualQuery((void *)v, &mb, sizeof mb) || mb.State != MEM_COMMIT || mb.Type != MEM_IMAGE ||
                !(mb.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
                continue;
            crash_where("  stack", v);
            k++;
        }
    }
    fflush(stderr);
}
/* VBRT_PROF=file: a sampling profiler of the program's thread for a slow program on Windows (Phase 59b). Each ms
   the thread is stopped and its instruction address counted ("S", self), and each code address of the program's
   .exe that is on its stack once ("I", inclusive: the procedures that are running); "C": in a DLL, the nearest
   return address into the .exe on the stack (its caller), "K": the 3 nearest; the file is written again every 2 s as "S|I|C address count" / "K count a1 a2 a3" lines, for nm of an unstripped build (LBVC_NOSTRIP=1). */
#define PROF_N 65536
static struct { ULONG_PTR a; unsigned n; } prof_s[PROF_N], prof_i[PROF_N], prof_c[PROF_N];
static HANDLE prof_th; static ULONG_PTR prof_top, prof_lo, prof_hi, prof_tlo, prof_thi; static unsigned prof_total;
static struct { ULONG_PTR a[3]; unsigned n; } prof_k[PROF_N];   /* (in a DLL: the 3 nearest callers in the .exe) */
/* a return address: after a call (E8 rel32, FF /2 with a ModRM of 1, 2, 5 or 6 bytes in all) */
static int prof_isret(const unsigned char *v)
{
    if (v[-5] == 0xE8) return 1;
    for (int k = 2; k <= 7; k++) if (v[-k] == 0xFF && ((v[-k + 1] >> 3) & 7) == 2) return 1;
    return 0;
}
static void prof_chain(const ULONG_PTR *c, int n)
{
    ULONG_PTR a[3] = { n > 0 ? c[0] : 0, n > 1 ? c[1] : 0, n > 2 ? c[2] : 0 };
    unsigned k = (unsigned)(((a[0] * 2654435761u) ^ (a[1] * 40503u) ^ a[2]) >> 5) & (PROF_N - 1);
    for (int i = 0; i < PROF_N; i++, k = (k + 1) & (PROF_N - 1)) {
        if (prof_k[k].a[0] == a[0] && prof_k[k].a[1] == a[1] && prof_k[k].a[2] == a[2] && prof_k[k].n) { prof_k[k].n++; return; }
        if (!prof_k[k].n) { memcpy(prof_k[k].a, a, sizeof a); prof_k[k].n = 1; return; }
    }
}
static void prof_add(void *t, ULONG_PTR a)
{
    typeof(prof_s[0]) *h = t;
    unsigned k = (unsigned)((a * 2654435761u) >> 7) & (PROF_N - 1);
    for (int i = 0; i < PROF_N; i++, k = (k + 1) & (PROF_N - 1)) {
        if (h[k].a == a) { h[k].n++; return; }
        if (!h[k].a) { h[k].a = a; h[k].n = 1; return; }
    }
}
static void prof_dump(const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "T %u\nB %p\n", prof_total, (void *)prof_lo);
    { extern void vb_dll_stats(int *, int *); int a = 0, b = 0; vb_dll_stats(&a, &b); fprintf(f, "N slots %d maps %d\n", a, b); }
    for (int i = 0; i < PROF_N; i++) if (prof_s[i].a) {
        ULONG_PTR a = prof_s[i].a; HMODULE m = NULL; char n[MAX_PATH] = "?";
        if (a >= prof_lo && a < prof_hi) { fprintf(f, "S %p %u\n", (void *)a, prof_s[i].n); continue; }
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)a, &m) && m) GetModuleFileNameA(m, n, sizeof n);
        const char *b = strrchr(n, '\\');
        fprintf(f, "S %p %u %s+0x%lx\n", (void *)a, prof_s[i].n, b ? b + 1 : n, (unsigned long)(a - (ULONG_PTR)m));
    }
    for (int i = 0; i < PROF_N; i++) if (prof_i[i].a) fprintf(f, "I %p %u\n", (void *)prof_i[i].a, prof_i[i].n);
    for (int i = 0; i < PROF_N; i++) if (prof_c[i].a) fprintf(f, "C %p %u\n", (void *)prof_c[i].a, prof_c[i].n);
    for (int i = 0; i < PROF_N; i++) if (prof_k[i].n)
        fprintf(f, "K %u %p %p %p\n", prof_k[i].n, (void *)prof_k[i].a[0], (void *)prof_k[i].a[1], (void *)prof_k[i].a[2]);
    fclose(f);
}
static DWORD WINAPI prof_run(void *p)
{
    const char *path = p;
    static ULONG_PTR seen[256];
    DWORD last = GetTickCount();
    timeBeginPeriod(1);
    for (;;) {
        Sleep(1);
        if (SuspendThread(prof_th) == (DWORD)-1) break;
        CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_CONTROL;
        if (GetThreadContext(prof_th, &c)) {
#ifdef _WIN64
            ULONG_PTR ip = c.Rip, *sp = (ULONG_PTR *)c.Rsp;
#else
            ULONG_PTR ip = c.Eip, *sp = (ULONG_PTR *)c.Esp;
#endif
            prof_total++;
            prof_add(prof_s, ip);
            int ns = 0;
            if (ip >= prof_lo && ip < prof_hi) seen[ns++] = ip;
            for (ULONG_PTR *q = sp; (ULONG_PTR)q < prof_top && ns < 256; q++) {
                ULONG_PTR v = *q;
                if (v < prof_tlo + 8 || v >= prof_thi || !prof_isret((const unsigned char *)v)) continue;
                int dup = 0;
                for (int j = 0; j < ns; j++) if (seen[j] == v) { dup = 1; break; }
                if (!dup) seen[ns++] = v;
            }
            for (int j = 0; j < ns; j++) prof_add(prof_i, seen[j]);
            if (ip < prof_lo || ip >= prof_hi) { if (ns) prof_add(prof_c, seen[0]); prof_chain(seen, ns); }   /* (in a DLL: the .exe's callers) */
        }
        ResumeThread(prof_th);
        if (GetTickCount() - last >= 2000) { last = GetTickCount(); prof_dump(path); }
    }
    return 0;
}
static void prof_init(void)
{
    const char *path = getenv("VBRT_PROF");
    if (!path || !*path) return;
    HMODULE m = GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)((char *)m + ((IMAGE_DOS_HEADER *)m)->e_lfanew);
    prof_lo = (ULONG_PTR)m; prof_hi = prof_lo + nt->OptionalHeader.SizeOfImage;
    IMAGE_SECTION_HEADER *sh = IMAGE_FIRST_SECTION(nt);   /* (the return addresses: in .text only) */
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        if (sh[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) {
            ULONG_PTR a = prof_lo + sh[i].VirtualAddress, e = a + sh[i].Misc.VirtualSize;
            if (!prof_tlo || a < prof_tlo) prof_tlo = a;
            if (e > prof_thi) prof_thi = e;
        }
    prof_top = (ULONG_PTR)((NT_TIB *)NtCurrentTeb())->StackBase;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &prof_th,
                    THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, 0);
    CloseHandle(CreateThread(NULL, 0, prof_run, (void *)path, 0, NULL));
}
void lbw_crash_init(void) { if (getenv("VBRT_TRACE")) SetUnhandledExceptionFilter(crash_filter); prof_init(); }
