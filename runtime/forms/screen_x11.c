/* screen_x11.c - the screen of X11 for the forms runtime on Linux (Phase 59, wqweto's VbVncServer): a picture of the
 * screen (BitBlt from the desktop's DC) by MIT-SHM - XShmGetImage, or XGetImage on a display without it -, the
 * cursor's picture and place (XFixes: GetCursorInfo / GetIconInfo), and input into the whole screen as Windows'
 * mouse_event / keybd_event / SendInput give it (XTEST: the pointer, its buttons, the keys of a keysym - a keycode of
 * its own for a keysym the keyboard has none of, given back after). Xlib, Xext, Xfixes and Xtst are opened with dlopen,
 * so a program needs none of them (no X11: 0, the forms runtime does without). Its own connection to the display of
 * $DISPLAY; only the thread of the forms.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#if defined(__has_include)
#if __has_include(<X11/extensions/XShm.h>) && __has_include(<X11/extensions/Xfixes.h>)
#define LBX_X11 1
#endif
#endif
#ifdef LBX_X11
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <X11/extensions/Xfixes.h>

static struct {
    Display *(*OpenDisplay)(const char *);
    Window (*fDefaultRootWindow)(Display *);
    int (*fDefaultScreen)(Display *);
    Visual *(*fDefaultVisual)(Display *, int);
    int (*fDefaultDepth)(Display *, int);
    int (*fDisplayWidth)(Display *, int);
    int (*fDisplayHeight)(Display *, int);
    XImage *(*GetImage)(Display *, Drawable, int, int, unsigned, unsigned, unsigned long, int);
    int (*Sync)(Display *, Bool);
    int (*Flush)(Display *);
    KeyCode (*KeysymToKeycode)(Display *, KeySym);
    KeySym *(*GetKeyboardMapping)(Display *, KeyCode, int, int *);
    int (*ChangeKeyboardMapping)(Display *, int, int, KeySym *, int);
    int (*DisplayKeycodes)(Display *, int *, int *);
    int (*Free)(void *);
    int (*QueryPointer)(Display *, Window, Window *, Window *, int *, int *, int *, int *, unsigned *);
    Bool (*ShmQueryExtension)(Display *);
    XImage *(*ShmCreateImage)(Display *, Visual *, unsigned, int, char *, XShmSegmentInfo *, unsigned, unsigned);
    Bool (*ShmAttach)(Display *, XShmSegmentInfo *);
    Bool (*ShmDetach)(Display *, XShmSegmentInfo *);
    Bool (*ShmGetImage)(Display *, Drawable, XImage *, int, int, unsigned long);
    Bool (*FixesQueryExtension)(Display *, int *, int *);
    XFixesCursorImage *(*FixesGetCursorImage)(Display *);
    int (*TestFakeMotionEvent)(Display *, int, int, int, unsigned long);
    int (*TestFakeButtonEvent)(Display *, unsigned, Bool, unsigned long);
    int (*TestFakeKeyEvent)(Display *, unsigned, Bool, unsigned long);
    int (*TestFakeRelativeMotionEvent)(Display *, int, int, unsigned long);
} X;
static Display *dpy;
static int scr, shm_ok, fixes_ok, xtest_ok, tried;
static XShmSegmentInfo shm;
static XImage *shm_img;
static int shm_w, shm_h;

#define SYM(h, f, n) (*(void **)&X.f = dlsym(h, n))
int lbx_open(void)
{
    if (tried) return dpy != 0;
    tried = 1;
    const char *d = getenv("DISPLAY");
    if (!d || !*d || getenv("LBVC_NO_X11")) return 0;
    void *xl = dlopen("libX11.so.6", RTLD_NOW | RTLD_GLOBAL);
    if (!xl) return 0;
    SYM(xl, OpenDisplay, "XOpenDisplay"); SYM(xl, fDefaultRootWindow, "XDefaultRootWindow");
    SYM(xl, fDefaultScreen, "XDefaultScreen"); SYM(xl, fDefaultVisual, "XDefaultVisual");
    SYM(xl, fDefaultDepth, "XDefaultDepth"); SYM(xl, fDisplayWidth, "XDisplayWidth"); SYM(xl, fDisplayHeight, "XDisplayHeight");
    SYM(xl, GetImage, "XGetImage"); SYM(xl, Sync, "XSync"); SYM(xl, Flush, "XFlush");
    SYM(xl, KeysymToKeycode, "XKeysymToKeycode"); SYM(xl, GetKeyboardMapping, "XGetKeyboardMapping");
    SYM(xl, ChangeKeyboardMapping, "XChangeKeyboardMapping"); SYM(xl, DisplayKeycodes, "XDisplayKeycodes");
    SYM(xl, Free, "XFree"); SYM(xl, QueryPointer, "XQueryPointer");
    if (!X.OpenDisplay || !X.GetImage || !X.fDefaultRootWindow) return 0;
    dpy = X.OpenDisplay(d);
    if (!dpy) return 0;
    scr = X.fDefaultScreen(dpy);
    void *xe = dlopen("libXext.so.6", RTLD_NOW | RTLD_GLOBAL);
    if (xe) {
        SYM(xe, ShmQueryExtension, "XShmQueryExtension"); SYM(xe, ShmCreateImage, "XShmCreateImage");
        SYM(xe, ShmAttach, "XShmAttach"); SYM(xe, ShmDetach, "XShmDetach"); SYM(xe, ShmGetImage, "XShmGetImage");
        shm_ok = X.ShmQueryExtension && X.ShmCreateImage && X.ShmAttach && X.ShmGetImage && X.ShmQueryExtension(dpy) &&
                 !getenv("LBVC_NO_XSHM");
    }
    void *xf = dlopen("libXfixes.so.3", RTLD_NOW | RTLD_GLOBAL);
    if (xf) {
        int ev, er;
        SYM(xf, FixesQueryExtension, "XFixesQueryExtension"); SYM(xf, FixesGetCursorImage, "XFixesGetCursorImage");
        fixes_ok = X.FixesQueryExtension && X.FixesGetCursorImage && X.FixesQueryExtension(dpy, &ev, &er);
    }
    void *xt = dlopen("libXtst.so.6", RTLD_NOW | RTLD_GLOBAL);
    if (xt) {
        SYM(xt, TestFakeMotionEvent, "XTestFakeMotionEvent"); SYM(xt, TestFakeButtonEvent, "XTestFakeButtonEvent");
        SYM(xt, TestFakeKeyEvent, "XTestFakeKeyEvent"); SYM(xt, TestFakeRelativeMotionEvent, "XTestFakeRelativeMotionEvent");
        xtest_ok = X.TestFakeMotionEvent && X.TestFakeButtonEvent && X.TestFakeKeyEvent;
    }
    if (getenv("VBRT_TRACE")) {
        fprintf(stderr, "x11: %s, MIT-SHM %d, XFIXES %d, XTEST %d\n", d, shm_ok, fixes_ok, xtest_ok);
        fflush(stderr);
    }
    return 1;
}
int lbx_screen_size(int *w, int *h)
{
    if (!lbx_open()) return 0;
    *w = X.fDisplayWidth(dpy, scr); *h = X.fDisplayHeight(dpy, scr);
    return 1;
}
static void shm_free(void)
{
    if (!shm_img) return;
    X.ShmDetach(dpy, &shm);
    shm_img->f.destroy_image(shm_img);
    shmdt(shm.shmaddr);
    shm_img = 0;
}
static int shm_make(int w, int h)
{
    if (shm_img && shm_w == w && shm_h == h) return 1;
    shm_free();
    memset(&shm, 0, sizeof shm);
    shm_img = X.ShmCreateImage(dpy, X.fDefaultVisual(dpy, scr), (unsigned)X.fDefaultDepth(dpy, scr), ZPixmap, 0, &shm,
                               (unsigned)w, (unsigned)h);
    if (!shm_img) return 0;
    shm.shmid = shmget(IPC_PRIVATE, (size_t)shm_img->bytes_per_line * (size_t)h, IPC_CREAT | 0600);
    if (shm.shmid < 0) { shm_img->f.destroy_image(shm_img); shm_img = 0; return 0; }
    shm.shmaddr = shm_img->data = (char *)shmat(shm.shmid, 0, 0);
    shm.readOnly = False;
    int ok = shm.shmaddr != (char *)-1 && X.ShmAttach(dpy, &shm);
    X.Sync(dpy, False);
    shmctl(shm.shmid, IPC_RMID, 0);             /* (gone with the last detach) */
    if (!ok) { if (shm.shmaddr != (char *)-1) shmdt(shm.shmaddr); shm_img->data = 0; shm_img->f.destroy_image(shm_img); shm_img = 0; return 0; }
    shm_w = w; shm_h = h;
    return 1;
}
static void put_rows(const XImage *im, int w, int h, unsigned char *dst)
{
    for (int y = 0; y < h; y++) {
        const unsigned char *s = (const unsigned char *)im->data + (size_t)y * (size_t)im->bytes_per_line;
        unsigned char *d = dst + (size_t)y * (size_t)w * 4;
        if (im->bits_per_pixel == 32) memcpy(d, s, (size_t)w * 4);
        else for (int x = 0; x < w; x++) {      /* (another depth: its pixels one by one) */
            unsigned long p = XGetPixel((XImage *)im, x, y);
            d[4 * x] = (unsigned char)(p & 0xFF); d[4 * x + 1] = (unsigned char)((p >> 8) & 0xFF);
            d[4 * x + 2] = (unsigned char)((p >> 16) & 0xFF); d[4 * x + 3] = 0xFF;
        }
    }
}
/* the screen's pixels x, y, w, h as B, G, R, X bytes into dst (w * 4 a row); the part outside the screen black */
int lbx_grab(int x, int y, int w, int h, unsigned char *dst)
{
    if (!lbx_open() || w <= 0 || h <= 0) return 0;
    int sw = X.fDisplayWidth(dpy, scr), sh = X.fDisplayHeight(dpy, scr);
    memset(dst, 0, (size_t)w * (size_t)h * 4);
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > sw ? sw : x + w, y1 = y + h > sh ? sh : y + h;
    if (x1 <= x0 || y1 <= y0) return 1;
    int cw = x1 - x0, ch = y1 - y0;
    unsigned char *at = dst + ((size_t)(y0 - y) * (size_t)w + (size_t)(x0 - x)) * 4;
    if (shm_ok && shm_make(cw, ch) && X.ShmGetImage(dpy, X.fDefaultRootWindow(dpy), shm_img, x0, y0, AllPlanes)) {
        if (cw == w) put_rows(shm_img, cw, ch, at);
        else for (int r = 0; r < ch; r++) {
            if (shm_img->bits_per_pixel == 32)
                memcpy(at + (size_t)r * (size_t)w * 4, shm_img->data + (size_t)r * (size_t)shm_img->bytes_per_line, (size_t)cw * 4);
        }
        return 1;
    }
    XImage *im = X.GetImage(dpy, X.fDefaultRootWindow(dpy), x0, y0, (unsigned)cw, (unsigned)ch, AllPlanes, ZPixmap);
    if (!im) return 0;
    for (int r = 0; r < ch; r++) {
        if (im->bits_per_pixel == 32)
            memcpy(at + (size_t)r * (size_t)w * 4, im->data + (size_t)r * (size_t)im->bytes_per_line, (size_t)cw * 4);
        else for (int c = 0; c < cw; c++) {
            unsigned long p = XGetPixel(im, c, r);
            unsigned char *d = at + ((size_t)r * (size_t)w + (size_t)c) * 4;
            d[0] = (unsigned char)(p & 0xFF); d[1] = (unsigned char)((p >> 8) & 0xFF); d[2] = (unsigned char)((p >> 16) & 0xFF);
        }
    }
    im->f.destroy_image(im);
    return 1;
}
/* the cursor: its place, hot spot, size, ARGB pixels (malloc'ed: the caller frees) and serial (a new shape: another) */
int lbx_cursor(int *x, int *y, int *hx, int *hy, int *w, int *h, unsigned int **argb, unsigned long *serial)
{
    if (!lbx_open()) return 0;
    if (fixes_ok) {
        XFixesCursorImage *c = X.FixesGetCursorImage(dpy);
        if (c) {
            *x = c->x; *y = c->y; *hx = c->xhot; *hy = c->yhot; *w = c->width; *h = c->height; *serial = c->cursor_serial;
            *argb = (unsigned int *)malloc((size_t)c->width * c->height * 4 + 4);
            if (*argb) for (int i = 0; i < c->width * c->height; i++) (*argb)[i] = (unsigned int)c->pixels[i];
            X.Free(c);
            return 1;
        }
    }
    Window r, ch; int rx, ry, wx, wy; unsigned m;
    if (!X.QueryPointer || !X.QueryPointer(dpy, X.fDefaultRootWindow(dpy), &r, &ch, &rx, &ry, &wx, &wy, &m)) return 0;
    *x = rx; *y = ry; *hx = *hy = *w = *h = 0; *argb = 0; *serial = 0;
    return 1;
}
int lbx_input_ok(void) { return lbx_open() && xtest_ok; }
int lbx_motion(int x, int y)
{
    if (!lbx_input_ok()) return 0;
    X.TestFakeMotionEvent(dpy, scr, x, y, 0);
    X.Flush(dpy);
    return 1;
}
int lbx_motion_rel(int dx, int dy)
{
    if (!lbx_input_ok() || !X.TestFakeRelativeMotionEvent) return 0;
    X.TestFakeRelativeMotionEvent(dpy, dx, dy, 0);
    X.Flush(dpy);
    return 1;
}
/* button 1 left, 2 middle, 3 right, 4 / 5 the wheel up / down */
int lbx_button(int b, int press)
{
    if (!lbx_input_ok()) return 0;
    X.TestFakeButtonEvent(dpy, (unsigned)b, press ? True : False, 0);
    X.Flush(dpy);
    return 1;
}
/* a key by its keysym: its keycode, or a keycode of no symbol that gets the keysym while the key is down. exact (a
   character of KEYEVENTF_UNICODE: Windows types it whatever the Shift keys are): Shift with it when the keysym is the
   key's second one, a keycode of its own when it is a third or fourth (AltGr) */
int lbx_key(unsigned long ks, int press);
static struct { KeySym ks; int kc; } remap[8];
static int shift_held;
static int key_column(int kc, KeySym ks)
{
    int per = 0;
    KeySym *m = X.GetKeyboardMapping ? X.GetKeyboardMapping(dpy, (KeyCode)kc, 1, &per) : 0;
    int col = -1;
    for (int j = 0; m && j < per && col < 0; j++) if (m[j] == ks) col = j;
    if (m) X.Free(m);
    return col;
}
int lbx_key_exact(unsigned long ks, int press)
{
    if (!lbx_input_ok()) return 0;
    int kc = X.KeysymToKeycode(dpy, (KeySym)ks);
    int col = kc ? key_column(kc, (KeySym)ks) : -1;
    if (kc && col == 1 && !shift_held) {
        int sk = X.KeysymToKeycode(dpy, 0xFFE1);   /* Shift_L */
        if (press && sk) X.TestFakeKeyEvent(dpy, (unsigned)sk, True, 0);
        X.TestFakeKeyEvent(dpy, (unsigned)kc, press ? True : False, 0);
        if (press && sk) X.TestFakeKeyEvent(dpy, (unsigned)sk, False, 0);
        X.Sync(dpy, False);
        return 1;
    }
    if (kc && col == 0 && shift_held) {         /* (a small letter while Shift is down: without it) */
        int sk = X.KeysymToKeycode(dpy, 0xFFE1);
        if (press && sk) X.TestFakeKeyEvent(dpy, (unsigned)sk, False, 0);
        X.TestFakeKeyEvent(dpy, (unsigned)kc, press ? True : False, 0);
        if (press && sk) X.TestFakeKeyEvent(dpy, (unsigned)sk, True, 0);
        X.Sync(dpy, False);
        return 1;
    }
    if (kc && col >= 2) {                       /* (AltGr's: a key of its own) */
        unsigned long u = ks;
        return lbx_key(u | 0x80000000ul, press);
    }
    return lbx_key(ks, press);
}
int lbx_key(unsigned long ks, int press)
{
    if (!lbx_input_ok()) return 0;
    int own = (ks & 0x80000000ul) != 0;
    ks &= 0x7FFFFFFFul;
    if (ks == 0xFFE1 || ks == 0xFFE2) shift_held = press;
    int kc = own ? 0 : X.KeysymToKeycode(dpy, (KeySym)ks);
    int slot = -1;
    if (!kc) {
        for (int i = 0; i < 8; i++) if (remap[i].ks == (KeySym)ks && remap[i].kc) { kc = remap[i].kc; slot = i; }
        if (!kc && press && X.GetKeyboardMapping && X.ChangeKeyboardMapping && X.DisplayKeycodes) {
            int lo = 8, hi = 255, per = 0;
            X.DisplayKeycodes(dpy, &lo, &hi);
            KeySym *map = X.GetKeyboardMapping(dpy, (KeyCode)lo, hi - lo + 1, &per);
            for (int c = hi; map && c >= lo && !kc; c--) {
                int empty = 1;
                for (int j = 0; j < per; j++) if (map[(c - lo) * per + j]) empty = 0;
                int used = 0;
                for (int i = 0; i < 8; i++) if (remap[i].kc == c) used = 1;
                if (empty && !used) kc = c;
            }
            if (map) X.Free(map);
            if (kc) {
                KeySym k2[2] = { (KeySym)ks, (KeySym)ks };
                X.ChangeKeyboardMapping(dpy, kc, 2, k2, 1);
                X.Sync(dpy, False);
                for (int i = 0; i < 8 && slot < 0; i++) if (!remap[i].kc) { remap[i].ks = (KeySym)ks; remap[i].kc = kc; slot = i; }
            }
        }
    }
    if (!kc) return 0;
    X.TestFakeKeyEvent(dpy, (unsigned)kc, press ? True : False, 0);
    X.Sync(dpy, False);
    if (!press && slot >= 0) {                  /* (the keycode borrowed: no symbol again) */
        KeySym none[2] = { 0, 0 };
        X.ChangeKeyboardMapping(dpy, remap[slot].kc, 2, none, 1);
        X.Sync(dpy, False);
        remap[slot].kc = 0; remap[slot].ks = 0;
    }
    return 1;
}
#else
int lbx_open(void) { return 0; }
int lbx_screen_size(int *w, int *h) { (void)w; (void)h; return 0; }
int lbx_grab(int x, int y, int w, int h, unsigned char *dst) { (void)x; (void)y; (void)w; (void)h; (void)dst; return 0; }
int lbx_cursor(int *x, int *y, int *hx, int *hy, int *w, int *h, unsigned int **argb, unsigned long *serial)
{ (void)x; (void)y; (void)hx; (void)hy; (void)w; (void)h; (void)argb; (void)serial; return 0; }
int lbx_input_ok(void) { return 0; }
int lbx_motion(int x, int y) { (void)x; (void)y; return 0; }
int lbx_motion_rel(int dx, int dy) { (void)dx; (void)dy; return 0; }
int lbx_button(int b, int press) { (void)b; (void)press; return 0; }
int lbx_key(unsigned long ks, int press) { (void)ks; (void)press; return 0; }
int lbx_key_exact(unsigned long ks, int press) { (void)ks; (void)press; return 0; }
#endif
