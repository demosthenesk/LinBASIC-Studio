/* lbaxhost.c - an ActiveX control of COM for the designer of LinBASIC Studio (Windows; Phase 15.4)
 *
 *   lbaxhost save <CLSID> <props> [<w> <h>]         what the control saves, as VB6's designer writes it into the .frm:
 *                                                   "extent<TAB>width<TAB>height" (twips, the size it wants), then
 *                                                   "name<TAB>typed value" lines (cgen.frm_props: s n c b ...)
 *   lbaxhost draw <CLSID> <props> <w> <h> <out.bmp> its picture, w x h pixels (OleDraw)
 *   lbaxhost lickey <CLSID>                         the runtime licence key of a licensed control, as VB6's Make asks
 *                                                   for it (IClassFactory2::RequestLicKey; this machine needs the
 *                                                   control's design licence): lbvc puts it into the program
 * Phase 62 (the designer of the Windows IDE):
 *   lbaxhost pages <CLSID> <props> <w> <h>          its property pages (OleCreatePropertyFrame), then what it saves (as
 *                                                   "save"); exit 4 when it has no pages
 *   lbaxhost olenew <out.frx> <out.bmp> <w> <h> [<OLETypeAllowed> <SizeMode>]
 *                                                   the Insert Object dialog of an OLE container control (VB6's designer
 *                                                   shows it when the control is drawn); a new object is shown in its
 *                                                   server until that closes; then the OleObjectBlob of the .frx (24 bytes,
 *                                                   then the docfile) and its picture; stdout "class", "type", "display",
 *                                                   "extent"; exit 5 on Cancel
 *   lbaxhost oledraw <in.frx> <out.bmp> <w> <h> [<SizeMode> <DisplayType>]   its picture
 *   lbaxhost register <file>                        DllRegisterServer of an .ocx (the Components dialog's Browse...)
 *   lbaxhost oleedit <in.frx> <out.frx> <out.bmp> <w> <h> [<verb> <SizeMode> <DisplayType>]
 *                                                   the object edited in its server (Open), saved when that closes
 *
 * <props>: a file of "name<TAB>typed value" lines (UTF-8): the properties it has now ("-": a new control, InitNew).
 * The control is made by the runtime (com.c: vb_ax_create, the property bag, AtlAxWin) in a window nobody sees.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vbrt.h"

static const char **read_props(const char *path)
{
    size_t n = 0, cap = 16;
    const char **p = (const char **)calloc(cap, sizeof *p);
    if (!p) return 0;
    FILE *f = strcmp(path, "-") ? fopen(path, "rb") : 0;
    char line[65536];
    while (f && fgets(line, sizeof line, f)) {
        size_t l = strlen(line);
        while (l && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = 0;
        if (n + 3 >= cap) { cap *= 2; const char **q = (const char **)realloc(p, cap * sizeof *p); if (!q) break; p = q; }
        p[n++] = _strdup(line);
        p[n++] = _strdup(tab + 1);
    }
    if (f) fclose(f);
    p[n] = 0; p[n + 1] = 0;
    return p;
}

static void put(void *ctx, const char *name, const char *value)
{
    (void)ctx;
    printf("%s\t%s\n", name, value);
}

static int write_bmp(const char *path, const void *bits, int w, int h)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    DWORD size = (DWORD)w * (DWORD)h * 4;
    BITMAPFILEHEADER fh = { 0 };
    BITMAPINFOHEADER ih = { 0 };
    fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + size;
    ih.biSize = sizeof ih; ih.biWidth = w; ih.biHeight = h; ih.biPlanes = 1; ih.biBitCount = 32;
    ih.biCompression = BI_RGB; ih.biSizeImage = size;
    fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f); fwrite(bits, 1, size, f);
    fclose(f);
    return 1;
}

/* ---- the OLE container control (Phase 62) */
static volatile int ole_closed;
static void ole_cb(void *ctx, int what, int code) { (void)ctx; if (what == 0 && code == 2) ole_closed = 1; }

static unsigned char *read_file(const char *path, long *n)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *b = (unsigned char *)malloc(*n > 0 ? (size_t)*n : 1);
    if (b && fread(b, 1, (size_t)*n, f) != (size_t)*n) { free(b); b = 0; }
    fclose(f);
    return b;
}
/* the object of an OleObjectBlob of the .frx: a header (u16 its size, u32 the size of the docfile), then the docfile */
static int ole_from_blob(void *o, const char *path)
{
    long n = 0;
    unsigned char *b = read_file(path, &n);
    if (!b || n < 6) { free(b); return 0; }
    unsigned hdr = b[0] | (b[1] << 8);
    unsigned long len = b[2] | (b[3] << 8) | ((unsigned long)b[4] << 16) | ((unsigned long)b[5] << 24);
    int ok = hdr >= 6 && hdr + len <= (unsigned long)n && !vb_ole_load(o, b + hdr, (long)len);
    free(b);
    return ok;
}
/* the OleObjectBlob as VB6 writes it into the .frx: u16 24, u32 the size of the docfile, two FILETIMEs, u16 0, docfile */
static int ole_to_blob(void *o, const char *path)
{
    unsigned char *data = 0; long n = 0;
    if (vb_ole_save(o, &data, &n) || !data) return 0;
    unsigned char h[24] = { 0 };
    FILETIME ft; GetSystemTimeAsFileTime(&ft);
    h[0] = 24; h[2] = (unsigned char)n; h[3] = (unsigned char)(n >> 8); h[4] = (unsigned char)(n >> 16); h[5] = (unsigned char)(n >> 24);
    memcpy(h + 6, &ft, 8); memcpy(h + 14, &ft, 8);
    FILE *f = fopen(path, "wb");
    int ok = f && fwrite(h, 1, 24, f) == 24 && fwrite(data, 1, (size_t)n, f) == (size_t)n;
    if (f) fclose(f);
    free(data);
    return ok;
}
/* its picture as the control shows it (SizeMode 0 clip / 1 stretch / 2 autosize / 3 zoom; DisplayType 1 the icon) */
static int ole_picture(void *o, const char *path, int w, int h, int sizemode, int icon)
{
    int x = 0, y = 0, cw = w, ch = h;
    double ew, eh;
    if (sizemode != 1 && vb_ole_extent(o, icon, &ew, &eh) && ew > 0 && eh > 0) {
        int ow = (int)(ew / 15.0 + 0.5), oh = (int)(eh / 15.0 + 0.5);
        if (ow < 1) ow = 1;
        if (oh < 1) oh = 1;
        if (sizemode == 3) {
            double k = (double)w / ow < (double)h / oh ? (double)w / ow : (double)h / oh;
            cw = (int)(ow * k); ch = (int)(oh * k);
        } else { cw = ow; ch = oh; }
    }
    unsigned *pix = (unsigned *)calloc((size_t)w * (size_t)h, 4);
    if (!pix) return 0;
    int ok = vb_ole_render(o, icon, w, h, x, y, cw, ch, 0xFFFFFF, pix);
    /* (write_bmp writes the rows from the bottom: the rows of vb_ole_render are from the top) */
    unsigned *flip = (unsigned *)malloc((size_t)w * (size_t)h * 4);
    if (flip) for (int r = 0; r < h; r++) memcpy(flip + (size_t)(h - 1 - r) * w, pix + (size_t)r * w, (size_t)w * 4);
    ok = write_bmp(path, flip ? flip : pix, w, h) && ok;
    free(flip); free(pix);
    return ok;
}
static void ole_wait_closed(void *o)
{
    MSG m;
    for (int i = 0; !ole_closed && i < 20 * 60 * 60 * 4; i++) {   /* (at most 4 hours) */
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (i > 40 && !vb_ole_running(o)) break;
        Sleep(50);
    }
}
static void ole_report(void *o, int icon)
{
    double ew = 0, eh = 0;
    printf("class\t%s\ntype\t%d\ndisplay\t%d\n", vb_ole_class(o), vb_ole_type(o), icon);
    if (vb_ole_extent(o, icon, &ew, &eh)) printf("extent\t%.0f\t%.0f\n", ew, eh);
}
static int ole_main(int argc, char **argv)
{
    vb_init(argc, argv);
    const char *cmd = argv[1];
    HWND top = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"lbaxhost", WS_POPUP, -32000, -32000, 10, 10, 0, 0,
                               GetModuleHandleW(0), 0);
    void *o = vb_ole_new(top, ole_cb, 0);
    if (!o) { fprintf(stderr, "lbaxhost: no OLE\n"); return 1; }
    int rc = 0;
    if (!strcmp(cmd, "olenew")) {             /* olenew out.frx out.bmp w h [typeallowed sizemode] */
        int w = atoi(argv[4]), h = atoi(argv[5]), ta = argc > 6 ? atoi(argv[6]) : 2, sm = argc > 7 ? atoi(argv[7]) : 0, icon = 0;
        vb_ole_place(o, 0, 0, 0, w, h, w, h);
        int e = vb_ole_insertdlg(o, 0, ta, &icon);
        if (e < 0) return 5;
        if (e) { fprintf(stderr, "lbaxhost: error %d\n", e); return 1; }
        ole_wait_closed(o);
        if (!ole_to_blob(o, argv[2])) rc = 3;
        ole_picture(o, argv[3], w > 0 ? w : 1, h > 0 ? h : 1, sm, icon);
        ole_report(o, icon);
    } else if (!strcmp(cmd, "oledraw")) {     /* oledraw in.frx out.bmp w h [sizemode display] */
        int w = atoi(argv[4]), h = atoi(argv[5]), sm = argc > 6 ? atoi(argv[6]) : 0, icon = argc > 7 ? atoi(argv[7]) : 0;
        if (!ole_from_blob(o, argv[2])) return 3;
        if (!ole_picture(o, argv[3], w > 0 ? w : 1, h > 0 ? h : 1, sm, icon == 1)) rc = 3;
        ole_report(o, icon == 1);
    } else {                                  /* oleedit in.frx out.frx out.bmp w h [verb sizemode display] */
        int w = atoi(argv[5]), h = atoi(argv[6]), verb = argc > 7 ? atoi(argv[7]) : -2, sm = argc > 8 ? atoi(argv[8]) : 0,
            icon = argc > 9 ? atoi(argv[9]) : 0;
        if (!ole_from_blob(o, argv[2])) return 3;
        vb_ole_place(o, 0, 0, 0, w, h, w, h);
        if (vb_ole_doverb(o, verb, 0, 0, 0)) return 3;
        ole_wait_closed(o);
        if (!ole_to_blob(o, argv[3])) rc = 3;
        ole_picture(o, argv[4], w > 0 ? w : 1, h > 0 ? h : 1, sm, icon == 1);
        ole_report(o, icon == 1);
    }
    fflush(stdout);
    vb_ole_free(o);
    DestroyWindow(top);
    return rc;
}

/* register <file>: DllRegisterServer of an .ocx / .dll, as VB6's Components dialog does for a file it browses to */
static int register_main(const char *path)
{
    WCHAR w[MAX_PATH];
    MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH);
    HRESULT (WINAPI *oi)(LPVOID) = 0;
    HMODULE o32 = LoadLibraryA("ole32.dll");
    FARPROC fo = o32 ? GetProcAddress(o32, "OleInitialize") : 0;
    memcpy(&oi, &fo, sizeof fo);
    if (oi) oi(0);
    HMODULE m = LoadLibraryW(w);
    if (!m) { fprintf(stderr, "lbaxhost: %s: not loaded (%lu)\n", path, (unsigned long)GetLastError()); return 1; }
    HRESULT (STDAPICALLTYPE *reg)(void) = 0;
    FARPROC fp = GetProcAddress(m, "DllRegisterServer");
    memcpy(&reg, &fp, sizeof fp);
    if (!reg) { fprintf(stderr, "lbaxhost: %s: no DllRegisterServer\n", path); return 1; }
    HRESULT hr = reg();
    if (FAILED(hr)) { fprintf(stderr, "lbaxhost: %s: DllRegisterServer %08lx\n", path, (unsigned long)hr); return 1; }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "register")) return register_main(argv[2]);
    if (argc >= 6 && (!strcmp(argv[1], "olenew") || !strcmp(argv[1], "oledraw"))) return ole_main(argc, argv);
    if (argc >= 7 && !strcmp(argv[1], "oleedit")) return ole_main(argc, argv);
    if (argc == 3 && !strcmp(argv[1], "lickey")) {
        static char key[8192];
        vb_init(argc, argv);
        if (!vb_ax_lickey(argv[2], key, (int)sizeof key)) return 1;
        fwrite(key, 1, strlen(key), stdout);
        fflush(stdout);
        return 0;
    }
    if (argc < 4 || (strcmp(argv[1], "save") && strcmp(argv[1], "draw") && strcmp(argv[1], "pages")) ||
        (!strcmp(argv[1], "draw") && argc < 7)) {
        fprintf(stderr, "usage: lbaxhost save <CLSID> <props> | draw <CLSID> <props> <w> <h> <out.bmp>\n");
        return 2;
    }
    vb_init(argc, argv);
    int draw = !strcmp(argv[1], "draw"), pages = !strcmp(argv[1], "pages");
    int w = draw || argc > 5 ? atoi(argv[4]) : 200, h = draw || argc > 5 ? atoi(argv[5]) : 150;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    vb_ax_design_ambient(getenv("LBAX_AMBIENT"));  /* (VB6's designer: UserMode False, the control's name ...) */
    const char **props = read_props(argv[3]);
    HWND top = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"lbaxhost", WS_POPUP, -32000, -32000, w, h, 0, 0,
                               GetModuleHandleW(0), 0);
    void *ax = vb_ax_create(argv[2], props, top, w, h);
    if (!ax) { fprintf(stderr, "lbaxhost: %s: the control could not be made\n", argv[2]); return 1; }
    int rc = 0;
    if (pages && !vb_ax_pages(ax, 0, getenv("LBAX_CAPTION"))) rc = 4;   /* (no pages: what it saves all the same) */
    if (!draw) {
        double ew = 0, eh = 0;
        if (vb_ax_extent(ax, &ew, &eh)) printf("extent\t%.0f\t%.0f\n", ew, eh);
        printf("invisible\t%d\n", vb_ax_invisible(ax));
        if (vb_ax_save(ax, put, 0) < 0 && !rc) rc = 3;
    } else {
        BITMAPINFO bi = { 0 };
        bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = h;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void *bits = 0;
        HDC sdc = GetDC(0), dc = CreateCompatibleDC(sdc);
        HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
        HGDIOBJ old = SelectObject(dc, bm);
        RECT r = { 0, 0, w, h };
        FillRect(dc, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
        if (!vb_ax_draw(ax, dc, w, h)) rc = 3;
        GdiFlush();
        if (!write_bmp(argv[6], bits, w, h)) rc = 1;
        SelectObject(dc, old); DeleteObject(bm); DeleteDC(dc); ReleaseDC(0, sdc);
    }
    fflush(stdout);
    vb_ax_destroy(ax);
    DestroyWindow(top);
    return rc;
}
