Attribute VB_Name = "M"
' w_gdip - a subset of GDI+ (Phase 20.17): GdiplusStartup, GdipCreateBitmapFromScan0, the size and pixels of a
' bitmap, a Graphics of the bitmap (FillRectangleI, DrawLineI, Clear), LockBits, GdipCreateHBITMAPFromBitmap, a
' Graphics of a memory DC (DrawImageRectI), the encoders (PNG by its MIME type), GdipSaveImageToFile and
' GdipLoadImageFromFile back.
Option Explicit

Private Type GdiplusStartupInput
    GdiplusVersion As Long
    DebugEventCallback As Long
    SuppressBackgroundThread As Long
    SuppressExternalCodecs As Long
End Type
Private Type BitmapData
    Width As Long
    Height As Long
    Stride As Long
    PixelFormat As Long
    Scan0 As Long
    Reserved As Long
End Type
Private Type RECTL
    Left As Long
    Top As Long
    Width As Long
    Height As Long
End Type
Private Type GUID
    Data1 As Long
    Data2 As Integer
    Data3 As Integer
    Data4(0 To 7) As Byte
End Type
Private Type BITMAPINFOHEADER
    biSize As Long
    biWidth As Long
    biHeight As Long
    biPlanes As Integer
    biBitCount As Integer
    biCompression As Long
    biSizeImage As Long
    biXPelsPerMeter As Long
    biYPelsPerMeter As Long
    biClrUsed As Long
    biClrImportant As Long
End Type
Private Type BITMAP
    bmType As Long
    bmWidth As Long
    bmHeight As Long
    bmWidthBytes As Long
    bmPlanes As Integer
    bmBitsPixel As Integer
    bmBits As Long
End Type

Private Declare Function GdiplusStartup Lib "gdiplus" (token As Long, inputbuf As GdiplusStartupInput, ByVal outputbuf As Long) As Long
Private Declare Function GdiplusShutdown Lib "gdiplus" (ByVal token As Long) As Long
Private Declare Function GdipCreateBitmapFromScan0 Lib "gdiplus" (ByVal Width As Long, ByVal Height As Long, ByVal Stride As Long, ByVal PixelFormat As Long, scan0 As Any, BITMAP As Long) As Long
Private Declare Function GdipGetImageWidth Lib "gdiplus" (ByVal Image As Long, Width As Long) As Long
Private Declare Function GdipGetImageHeight Lib "gdiplus" (ByVal Image As Long, Height As Long) As Long
Private Declare Function GdipGetImagePixelFormat Lib "gdiplus" (ByVal Image As Long, PixelFormat As Long) As Long
Private Declare Function GdipBitmapGetPixel Lib "gdiplus" (ByVal BITMAP As Long, ByVal x As Long, ByVal y As Long, color As Long) As Long
Private Declare Function GdipBitmapSetPixel Lib "gdiplus" (ByVal BITMAP As Long, ByVal x As Long, ByVal y As Long, ByVal color As Long) As Long
Private Declare Function GdipGetImageGraphicsContext Lib "gdiplus" (ByVal Image As Long, graphics As Long) As Long
Private Declare Function GdipCreateFromHDC Lib "gdiplus" (ByVal hdc As Long, graphics As Long) As Long
Private Declare Function GdipDeleteGraphics Lib "gdiplus" (ByVal graphics As Long) As Long
Private Declare Function GdipGraphicsClear Lib "gdiplus" (ByVal graphics As Long, ByVal lColor As Long) As Long
Private Declare Function GdipCreateSolidFill Lib "gdiplus" (ByVal argb As Long, brush As Long) As Long
Private Declare Function GdipDeleteBrush Lib "gdiplus" (ByVal brush As Long) As Long
Private Declare Function GdipCreatePen1 Lib "gdiplus" (ByVal color As Long, ByVal Width As Single, ByVal unit As Long, pen As Long) As Long
Private Declare Function GdipDeletePen Lib "gdiplus" (ByVal pen As Long) As Long
Private Declare Function GdipFillRectangleI Lib "gdiplus" (ByVal graphics As Long, ByVal brush As Long, ByVal x As Long, ByVal y As Long, ByVal Width As Long, ByVal Height As Long) As Long
Private Declare Function GdipDrawRectangleI Lib "gdiplus" (ByVal graphics As Long, ByVal pen As Long, ByVal x As Long, ByVal y As Long, ByVal Width As Long, ByVal Height As Long) As Long
Private Declare Function GdipDrawImageRectI Lib "gdiplus" (ByVal graphics As Long, ByVal Image As Long, ByVal x As Long, ByVal y As Long, ByVal Width As Long, ByVal Height As Long) As Long
Private Declare Function GdipBitmapLockBits Lib "gdiplus" (ByVal BITMAP As Long, RECT As RECTL, ByVal flags As Long, ByVal PixelFormat As Long, lockedBitmapData As BitmapData) As Long
Private Declare Function GdipBitmapUnlockBits Lib "gdiplus" (ByVal BITMAP As Long, lockedBitmapData As BitmapData) As Long
Private Declare Function GdipCreateHBITMAPFromBitmap Lib "gdiplus" (ByVal BITMAP As Long, hbmReturn As Long, ByVal background As Long) As Long
Private Declare Function GdipDisposeImage Lib "gdiplus" (ByVal Image As Long) As Long
Private Declare Function GdipGetImageEncodersSize Lib "gdiplus" (numEncoders As Long, Size As Long) As Long
Private Declare Function GdipGetImageEncoders Lib "gdiplus" (ByVal numEncoders As Long, ByVal Size As Long, encoders As Any) As Long
Private Declare Function GdipSaveImageToFile Lib "gdiplus" (ByVal Image As Long, ByVal FileName As Long, clsidEncoder As GUID, encoderParams As Any) As Long
Private Declare Function GdipLoadImageFromFile Lib "gdiplus" (ByVal FileName As Long, Image As Long) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function CreateDIBSection Lib "gdi32" (ByVal hdc As Long, pBitmapInfo As Any, ByVal un As Long, lplpVoid As Long, ByVal handle As Long, ByVal dw As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal hdc As Long, ByVal hObject As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function GetObject Lib "gdi32" Alias "GetObjectA" (ByVal hObject As Long, ByVal nCount As Long, lpObject As Any) As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function lstrlenW Lib "kernel32" (ByVal lpString As Long) As Long

Private f As Integer

Private Sub L(ByVal s As String)
    Print #f, s
End Sub

Private Function Hx(ByVal v As Long) As String
    Hx = Right$("00000000" & Hex$(v), 8)
End Function

Private Function WStr(ByVal p As Long) As String
    Dim n As Long, s As String
    n = lstrlenW(p)
    If n = 0 Then Exit Function
    s = String$(n, 0)
    CopyMemory ByVal StrPtr(s), ByVal p, n * 2
    WStr = s
End Function

Sub Main()
    f = FreeFile
    Open App.Path & "\expected\w_gdip.txt" For Output As #f
    Dim si As GdiplusStartupInput, tok As Long, st As Long, bmp As Long, w As Long, h As Long, c As Long
    Dim px(0 To 7) As Long, g As Long, br As Long, pen As Long, i As Long
    si.GdiplusVersion = 1
    st = GdiplusStartup(tok, si, 0)
    L "startup " & st & " " & (tok <> 0)
    For i = 0 To 7: px(i) = &HFF000000 Or (i * &H10101): Next
    px(5) = &H80FF0000
    st = GdipCreateBitmapFromScan0(4, 2, 16, &H26200A, px(0), bmp)
    L "scan0 " & st & " " & (bmp <> 0)
    GdipGetImageWidth bmp, w: GdipGetImageHeight bmp, h
    GdipGetImagePixelFormat bmp, c
    L "size " & w & " " & h & " " & Hx(c)
    GdipBitmapGetPixel bmp, 1, 0, c: L "pixel 1,0 " & Hx(c)
    GdipBitmapGetPixel bmp, 1, 1, c: L "pixel 1,1 " & Hx(c)
    L "setpixel " & GdipBitmapSetPixel(bmp, 3, 1, &HFF123456)
    GdipBitmapGetPixel bmp, 3, 1, c: L "pixel 3,1 " & Hx(c)
    L "context " & GdipGetImageGraphicsContext(bmp, g)
    GdipCreateSolidFill &HFF00FF00, br
    L "fill " & GdipFillRectangleI(g, br, 0, 0, 2, 1)
    GdipBitmapGetPixel bmp, 0, 0, c: L "pixel 0,0 " & Hx(c)
    GdipBitmapGetPixel bmp, 1, 0, c: L "pixel 1,0 " & Hx(c)
    GdipBitmapGetPixel bmp, 2, 0, c: L "pixel 2,0 " & Hx(c)
    GdipDeleteGraphics g

    Dim r As RECTL, bd As BitmapData, b(0 To 31) As Byte, s As String
    r.Width = 4: r.Height = 2
    L "lock " & GdipBitmapLockBits(bmp, r, 1, &H26200A, bd) & " " & bd.Width & " " & bd.Height & " " & bd.Stride & " " & Hx(bd.PixelFormat)
    CopyMemory b(0), ByVal bd.Scan0, 32
    For i = 0 To 31: s = s & Right$("0" & Hex$(b(i)), 2) & " ": Next
    L "bits " & RTrim$(s)
    L "unlock " & GdipBitmapUnlockBits(bmp, bd)
    r.Left = 2: r.Top = 0: r.Width = 1: r.Height = 1
    GdipBitmapLockBits bmp, r, 3, &H26200A, bd
    c = &HFFABCDEF: CopyMemory ByVal bd.Scan0, c, 4
    GdipBitmapUnlockBits bmp, bd
    GdipBitmapGetPixel bmp, 2, 0, c: L "written 2,0 " & Hx(c)

    Dim hbm As Long, bm As BITMAP
    L "hbitmap " & GdipCreateHBITMAPFromBitmap(bmp, hbm, &HFFFFFFFF) & " " & (hbm <> 0)
    L "getobject " & GetObject(hbm, Len(bm), bm) & " " & bm.bmWidth & " " & bm.bmHeight
    Dim hdc As Long, old As Long
    hdc = CreateCompatibleDC(0)
    old = SelectObject(hdc, hbm)
    L "hbm 1,1 " & Hx(GetPixel(hdc, 1, 1)) & " 0,0 " & Hx(GetPixel(hdc, 0, 0))
    SelectObject hdc, old
    DeleteObject hbm

    ' a Graphics of a memory DC with a DIB section
    Dim bi As BITMAPINFOHEADER, p As Long, dib As Long
    bi.biSize = 40: bi.biWidth = 8: bi.biHeight = -4: bi.biPlanes = 1: bi.biBitCount = 32
    dib = CreateDIBSection(0, bi, 0, p, 0, 0)
    old = SelectObject(hdc, dib)
    L "fromhdc " & GdipCreateFromHDC(hdc, g)
    L "clear " & GdipGraphicsClear(g, &HFF0000FF)
    L "drawimage " & GdipDrawImageRectI(g, bmp, 4, 0, 4, 2)
    GdipCreatePen1 &HFFFF0000, 1, 2, pen
    L "drawrect " & GdipDrawRectangleI(g, pen, 0, 2, 3, 1)
    GdipDeleteGraphics g
    L "dc 0,0 " & Hx(GetPixel(hdc, 0, 0)) & " 4,0 " & Hx(GetPixel(hdc, 4, 0)) & " 7,1 " & Hx(GetPixel(hdc, 7, 1))
    L "dc rect " & Hx(GetPixel(hdc, 0, 2)) & " " & Hx(GetPixel(hdc, 3, 3)) & " " & Hx(GetPixel(hdc, 1, 2)) & " " & Hx(GetPixel(hdc, 4, 3))
    SelectObject hdc, old
    DeleteObject dib
    DeleteDC hdc

    ' the encoders: PNG by its MIME type, save, load
    Dim n As Long, sz As Long, buf() As Byte, k As Long, mime As String, clsid As GUID, found As Boolean, pm As Long
    GdipGetImageEncodersSize n, sz
    L "encoders " & (n >= 5) & " " & (sz > 76 * n)
    ReDim buf(sz - 1)
    L "getencoders " & GdipGetImageEncoders(n, sz, buf(0))
    For k = 0 To n - 1
        CopyMemory pm, buf(k * 76 + 48), 4
        mime = WStr(pm)
        If mime = "image/png" Then CopyMemory clsid, buf(k * 76), 16: found = True
    Next
    L "png " & found & " " & Hex$(clsid.Data1)
    Dim fn As String, bmp2 As Long
    fn = App.Path & "\gdip_out.png"
    If Dir(fn) <> "" Then Kill fn
    L "save " & GdipSaveImageToFile(bmp, StrPtr(fn), clsid, ByVal 0&) & " " & (Dir(fn) <> "")
    L "load " & GdipLoadImageFromFile(StrPtr(fn), bmp2)
    GdipGetImageWidth bmp2, w: GdipGetImageHeight bmp2, h
    GdipBitmapGetPixel bmp2, 3, 1, c
    L "loaded " & w & " " & h & " " & Hx(c)
    L "load missing " & GdipLoadImageFromFile(StrPtr(App.Path & "\nothere.png"), bmp2)
    GdipDisposeImage bmp2
    L "dispose " & GdipDisposeImage(bmp)
    GdipDeleteBrush br: GdipDeletePen pen
    GdiplusShutdown tok
    L "end"
    Close #f
End Sub
