/* picbits.h - the pixels of a StdPicture of COM (IPicture): rendered at 96 dpi on black and on white, which give the
 * alpha of each pixel (an icon's mask, an EMF's untouched background). Windows only: com.c (a picture of an in-process
 * object: Set UserControl.Picture = RC6's cCairoSurface.Picture) and lbcomhost.c (CH_PICBITS: the same in Wine for a
 * program on Linux). The result: *w, *h and w * h premultiplied ARGB pixels (malloc; the caller frees).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#ifndef PICBITS_H
#define PICBITS_H
#include <windows.h>
#include <ole2.h>
#include <olectl.h>

static unsigned *picbits_render(IUnknown *unk, int *w, int *h)
{
    static const GUID iid_ipicture = { 0x7BF80980, 0xBF32, 0x101A, { 0x8B, 0xBB, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };
    IPicture *pic = 0;
    *w = *h = 0;
    if (!unk || FAILED(unk->lpVtbl->QueryInterface(unk, &iid_ipicture, (void **)&pic)) || !pic) return 0;
    OLE_XSIZE_HIMETRIC hw = 0; OLE_YSIZE_HIMETRIC hh = 0;
    pic->lpVtbl->get_Width(pic, &hw); pic->lpVtbl->get_Height(pic, &hh);
    int pw = MulDiv((int)hw, 96, 2540), ph = MulDiv((int)hh, 96, 2540);
    if (pw <= 0 || ph <= 0 || pw > 16384 || ph > 16384) { pic->lpVtbl->Release(pic); return 0; }
    unsigned *out = (unsigned *)malloc((size_t)pw * ph * 4), *bits[2] = { 0, 0 };
    HBITMAP bm[2] = { 0, 0 };
    HDC dc = CreateCompatibleDC(0);
    BITMAPINFO bi; memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = pw; bi.bmiHeader.biHeight = -ph;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    int ok = out && dc;
    for (int k = 0; k < 2 && ok; k++) {
        bm[k] = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void **)&bits[k], 0, 0);
        if (!bm[k] || !bits[k]) { ok = 0; break; }
        memset(bits[k], k ? 0xFF : 0x00, (size_t)pw * ph * 4);
        HGDIOBJ old = SelectObject(dc, bm[k]);
        HRESULT hr = pic->lpVtbl->Render(pic, dc, 0, 0, pw, ph, 0, hh, hw, -hh, 0);
        GdiFlush();
        SelectObject(dc, old);
        if (FAILED(hr)) ok = 0;
    }
    if (ok)
        for (size_t i = 0, n = (size_t)pw * ph; i < n; i++) {
            unsigned b = bits[0][i], wt = bits[1][i];
            int a = 0;
            for (int s = 0; s < 24; s += 8) { int d = 255 - (int)(((wt >> s) & 255) - ((b >> s) & 255)); if (d > a) a = d; }
            a = a < 0 ? 0 : a > 255 ? 255 : a;
            unsigned r = (b >> 16) & 255, g = (b >> 8) & 255, bl = b & 255;
            r = r > (unsigned)a ? (unsigned)a : r;
            g = g > (unsigned)a ? (unsigned)a : g;
            bl = bl > (unsigned)a ? (unsigned)a : bl;
            out[i] = ((unsigned)a << 24) | (r << 16) | (g << 8) | bl;
        }
    for (int k = 0; k < 2; k++) if (bm[k]) DeleteObject(bm[k]);
    if (dc) DeleteDC(dc);
    pic->lpVtbl->Release(pic);
    if (!ok) { free(out); return 0; }
    *w = pw; *h = ph;
    return out;
}
#endif
