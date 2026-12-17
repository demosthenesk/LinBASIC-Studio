/* lbaxhost.c - an ActiveX control of COM for the designer of LinBASIC Studio (Windows; Phase 15.4)
 *
 *   lbaxhost save <CLSID> <props> [<w> <h>]         what the control saves, as VB6's designer writes it into the .frm:
 *                                                   "extent<TAB>width<TAB>height" (twips, the size it wants), then
 *                                                   "name<TAB>typed value" lines (cgen.frm_props: s n c b ...)
 *   lbaxhost draw <CLSID> <props> <w> <h> <out.bmp> its picture, w x h pixels (OleDraw)
 *   lbaxhost lickey <CLSID>                         the runtime licence key of a licensed control, as VB6's Make asks
 *                                                   for it (IClassFactory2::RequestLicKey; this machine needs the
 *                                                   control's design licence): lbvc puts it into the program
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

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "lickey")) {
        static char key[8192];
        vb_init(argc, argv);
        if (!vb_ax_lickey(argv[2], key, (int)sizeof key)) return 1;
        fwrite(key, 1, strlen(key), stdout);
        fflush(stdout);
        return 0;
    }
    if (argc < 4 || (strcmp(argv[1], "save") && strcmp(argv[1], "draw")) || (!strcmp(argv[1], "draw") && argc < 7)) {
        fprintf(stderr, "usage: lbaxhost save <CLSID> <props> | draw <CLSID> <props> <w> <h> <out.bmp>\n");
        return 2;
    }
    vb_init(argc, argv);
    int draw = !strcmp(argv[1], "draw");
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
    if (!draw) {
        double ew = 0, eh = 0;
        if (vb_ax_extent(ax, &ew, &eh)) printf("extent\t%.0f\t%.0f\n", ew, eh);
        printf("invisible\t%d\n", vb_ax_invisible(ax));
        if (vb_ax_save(ax, put, 0) < 0) rc = 3;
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
