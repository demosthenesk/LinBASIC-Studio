Attribute VB_Name = "M"
' w_gdidib - DIB sections, GetObject, image lists and icons (Phase 20.17): CreateDIBSection of 32 (top-down), 24
' (bottom-up) and 8 bits with a color table - the program's bits and GDI's drawing in them, SetDIBColorTable /
' GetDIBColorTable; GetObject of a DIB section (DIBSECTION), a pen, a brush, a font; GetObjectType; ImageList_Create,
' AddMasked, Draw, GetIcon, ReplaceIcon, Remove, SetBkColor; CreateIconIndirect, GetIconInfo, DrawIconEx.
Option Explicit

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
Private Type BITMAPINFO8
    bmiHeader As BITMAPINFOHEADER
    bmiColors(0 To 3) As Long
End Type
Private Type DIBSECTION
    bmType As Long
    bmWidth As Long
    bmHeight As Long
    bmWidthBytes As Long
    bmPlanes As Integer
    bmBitsPixel As Integer
    bmBits As Long
    dsBmih As BITMAPINFOHEADER
    dsBitfields(0 To 2) As Long
    dshSection As Long
    dsOffset As Long
End Type
Private Type LOGPEN
    lopnStyle As Long
    lopnWidthX As Long
    lopnWidthY As Long
    lopnColor As Long
End Type
Private Type LOGBRUSH
    lbStyle As Long
    lbColor As Long
    lbHatch As Long
End Type
Private Type LOGFONT
    lfHeight As Long
    lfWidth As Long
    lfEscapement As Long
    lfOrientation As Long
    lfWeight As Long
    lfItalic As Byte
    lfUnderline As Byte
    lfStrikeOut As Byte
    lfCharSet As Byte
    lfOutPrecision As Byte
    lfClipPrecision As Byte
    lfQuality As Byte
    lfPitchAndFamily As Byte
    lfFaceName(0 To 31) As Byte
End Type
Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Type ICONINFO
    fIcon As Long
    xHotspot As Long
    yHotspot As Long
    hbmMask As Long
    hbmColor As Long
End Type

Private Declare Function CreateDIBSection Lib "gdi32" (ByVal hdc As Long, pBitmapInfo As Any, ByVal un As Long, lplpVoid As Long, ByVal handle As Long, ByVal dw As Long) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" (ByVal hdc As Long, ByVal nWidth As Long, ByVal nHeight As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal hdc As Long, ByVal hObject As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long
Private Declare Function GetObject Lib "gdi32" Alias "GetObjectA" (ByVal hObject As Long, ByVal nCount As Long, lpObject As Any) As Long
Private Declare Function GetObjectType Lib "gdi32" (ByVal hgdiobj As Long) As Long
Private Declare Function CreateSolidBrush Lib "gdi32" (ByVal crColor As Long) As Long
Private Declare Function CreatePen Lib "gdi32" (ByVal nPenStyle As Long, ByVal nWidth As Long, ByVal crColor As Long) As Long
Private Declare Function CreateFontIndirect Lib "gdi32" Alias "CreateFontIndirectA" (lpLogFont As LOGFONT) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function SetPixelV Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long, ByVal crColor As Long) As Long
Private Declare Function SetDIBColorTable Lib "gdi32" (ByVal hdc As Long, ByVal un1 As Long, ByVal un2 As Long, pcRGBQuad As Long) As Long
Private Declare Function GetDIBColorTable Lib "gdi32" (ByVal hdc As Long, ByVal un1 As Long, ByVal un2 As Long, pRGBQuad As Long) As Long
Private Declare Function FillRect Lib "user32" (ByVal hdc As Long, lpRect As RECT, ByVal hBrush As Long) As Long
Private Declare Function SetRect Lib "user32" (lpRect As RECT, ByVal x1 As Long, ByVal y1 As Long, ByVal x2 As Long, ByVal y2 As Long) As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function ImageList_Create Lib "comctl32" (ByVal cx As Long, ByVal cy As Long, ByVal flags As Long, ByVal cInitial As Long, ByVal cGrow As Long) As Long
Private Declare Function ImageList_AddMasked Lib "comctl32" (ByVal himl As Long, ByVal hbmImage As Long, ByVal crMask As Long) As Long
Private Declare Function ImageList_GetImageCount Lib "comctl32" (ByVal himl As Long) As Long
Private Declare Function ImageList_GetIconSize Lib "comctl32" (ByVal himl As Long, cx As Long, cy As Long) As Long
Private Declare Function ImageList_Draw Lib "comctl32" (ByVal himl As Long, ByVal i As Long, ByVal hdcDst As Long, ByVal x As Long, ByVal y As Long, ByVal fStyle As Long) As Long
Private Declare Function ImageList_GetIcon Lib "comctl32" (ByVal himl As Long, ByVal i As Long, ByVal flags As Long) As Long
Private Declare Function ImageList_ReplaceIcon Lib "comctl32" (ByVal himl As Long, ByVal i As Long, ByVal hIcon As Long) As Long
Private Declare Function ImageList_Remove Lib "comctl32" (ByVal himl As Long, ByVal i As Long) As Long
Private Declare Function ImageList_SetBkColor Lib "comctl32" (ByVal himl As Long, ByVal clrBk As Long) As Long
Private Declare Function ImageList_Destroy Lib "comctl32" (ByVal himl As Long) As Long
Private Declare Function CreateIconIndirect Lib "user32" (piconinfo As ICONINFO) As Long
Private Declare Function GetIconInfo Lib "user32" (ByVal hIcon As Long, piconinfo As ICONINFO) As Long
Private Declare Function DrawIconEx Lib "user32" (ByVal hdc As Long, ByVal xLeft As Long, ByVal yTop As Long, ByVal hIcon As Long, ByVal cxWidth As Long, ByVal cyWidth As Long, ByVal istepIfAniCur As Long, ByVal hbrFlickerFreeDraw As Long, ByVal diFlags As Long) As Long
Private Declare Function DestroyIcon Lib "user32" (ByVal hIcon As Long) As Long

Private f As Integer

Private Sub L(ByVal s As String)
    Print #f, s
End Sub

Private Function Hx(ByVal v As Long) As String
    Hx = Right$("00000000" & Hex$(v), 8)
End Function

Private Function Bytes(ByVal p As Long, ByVal n As Long) As String
    Dim b() As Byte, i As Long, s As String
    ReDim b(n - 1)
    CopyMemory b(0), ByVal p, n
    For i = 0 To n - 1: s = s & Right$("0" & Hex$(b(i)), 2) & " ": Next
    Bytes = RTrim$(s)
End Function

Private Function Dib(ByVal w As Long, ByVal h As Long, ByVal bpp As Integer, pBits As Long, Optional pal As Boolean) As Long
    Dim bi As BITMAPINFO8
    With bi.bmiHeader
        .biSize = 40: .biWidth = w: .biHeight = h: .biPlanes = 1: .biBitCount = bpp
    End With
    If pal Then
        bi.bmiHeader.biClrUsed = 4
        bi.bmiColors(0) = &H0&: bi.bmiColors(1) = &HFF0000: bi.bmiColors(2) = &HFF00&: bi.bmiColors(3) = &HFF&
    End If
    Dib = CreateDIBSection(0, bi, 0, pBits, 0, 0)
End Function

Sub Main()
    f = FreeFile
    Open App.Path & "\expected\w_gdidib.txt" For Output As #f
    Dim hdc As Long, hbm As Long, old As Long, p As Long, r As RECT, br As Long, v As Long, ds As DIBSECTION, n As Long

    ' 32 bits, top-down 4 x 3
    hdc = CreateCompatibleDC(0)
    hbm = Dib(4, -3, 32, p)
    L "dib32 " & (hbm <> 0) & " " & (p <> 0)
    old = SelectObject(hdc, hbm)
    L "zero " & Bytes(p, 8)
    v = &H11223344: CopyMemory ByVal p + 4, v, 4
    L "getpixel " & Hx(GetPixel(hdc, 1, 0))
    br = CreateSolidBrush(RGB(10, 20, 30))
    SetRect r, 2, 1, 4, 3
    FillRect hdc, r, br
    L "row1 " & Bytes(p + 16, 16)
    L "row0 " & Bytes(p, 16)
    SetPixelV hdc, 0, 2, RGB(200, 100, 50)
    L "row2 " & Bytes(p + 32, 8)
    n = GetObject(hbm, Len(ds), ds)
    L "getobject " & n & " " & ds.bmWidth & " " & ds.bmHeight & " " & ds.bmWidthBytes & " " & ds.bmBitsPixel & " " & (ds.bmBits = p) & " " & ds.dsBmih.biHeight & " " & ds.dsBmih.biBitCount & " " & ds.dsBmih.biSizeImage
    L "getobject24 " & GetObject(hbm, 24, ds)
    L "getobject0 " & GetObject(hbm, 0, ByVal 0&)
    L "types " & GetObjectType(hbm) & " " & GetObjectType(hdc) & " " & GetObjectType(br)
    SelectObject hdc, old
    DeleteObject hbm

    ' 24 bits, bottom-up 2 x 2: the first row of the picture is the last in memory
    hbm = Dib(2, 2, 24, p)
    old = SelectObject(hdc, hbm)
    SetRect r, 0, 0, 2, 1
    FillRect hdc, r, br
    L "dib24 " & Bytes(p, 16)
    SelectObject hdc, old
    DeleteObject hbm

    ' 8 bits, 4 colors
    Dim q(0 To 3) As Long, b2 As Long
    hbm = Dib(4, -1, 8, p, True)
    old = SelectObject(hdc, hbm)
    b2 = CreateSolidBrush(RGB(0, 255, 0))
    SetRect r, 1, 0, 3, 1
    FillRect hdc, r, b2
    L "dib8 " & Bytes(p, 4)
    v = &H303: CopyMemory ByVal p, v, 2
    L "pixel8 " & Hx(GetPixel(hdc, 0, 0)) & " " & Hx(GetPixel(hdc, 2, 0))
    L "gettable " & GetDIBColorTable(hdc, 0, 4, q(0)) & " " & Hx(q(1)) & " " & Hx(q(3))
    q(3) = &H808080
    L "settable " & SetDIBColorTable(hdc, 3, 1, q(3))
    L "pixel8b " & Hx(GetPixel(hdc, 0, 0))
    SelectObject hdc, old
    DeleteObject hbm
    DeleteObject b2

    ' pen, brush, font
    Dim lp As LOGPEN, lb As LOGBRUSH, lf As LOGFONT, lf2 As LOGFONT, hp As Long, hf As Long, i As Long, s As String
    hp = CreatePen(0, 3, RGB(1, 2, 3))
    L "pen " & GetObject(hp, Len(lp), lp) & " " & lp.lopnStyle & " " & lp.lopnWidthX & " " & Hx(lp.lopnColor) & " " & GetObjectType(hp)
    L "brush " & GetObject(br, Len(lb), lb) & " " & lb.lbStyle & " " & Hx(lb.lbColor)
    lf.lfHeight = -13: lf.lfWeight = 700: lf.lfItalic = 1
    s = "Arial"
    For i = 1 To Len(s): lf.lfFaceName(i - 1) = Asc(Mid$(s, i, 1)): Next
    hf = CreateFontIndirect(lf)
    n = GetObject(hf, Len(lf2), lf2)
    s = ""
    For i = 0 To 31
        If lf2.lfFaceName(i) = 0 Then Exit For
        s = s & Chr$(lf2.lfFaceName(i))
    Next
    L "font " & n & " " & lf2.lfHeight & " " & lf2.lfWeight & " " & lf2.lfItalic & " " & s & " " & GetObjectType(hf)
    DeleteObject hp: DeleteObject hf

    ' an image list of 4 x 4 masked images from a 12 x 4 bitmap: magenta is the mask
    Dim himl As Long, src As Long, cx As Long, cy As Long, hi As Long
    src = Dib(12, -4, 32, p)
    old = SelectObject(hdc, src)
    SetRect r, 0, 0, 12, 4: FillRect hdc, r, br
    b2 = CreateSolidBrush(RGB(255, 0, 255))
    SetRect r, 4, 0, 6, 4: FillRect hdc, r, b2
    SelectObject hdc, old
    himl = ImageList_Create(4, 4, &H21, 0, 4)          ' ILC_MASK | ILC_COLOR32
    L "iml add " & ImageList_AddMasked(himl, src, RGB(255, 0, 255)) & " count " & ImageList_GetImageCount(himl)
    ImageList_GetIconSize himl, cx, cy
    L "iml size " & cx & " " & cy
    L "iml bk " & ImageList_SetBkColor(himl, RGB(255, 255, 255))
    L "iml bk2 " & Hx(ImageList_SetBkColor(himl, -1))
    hbm = Dib(4, -1, 32, p)
    old = SelectObject(hdc, hbm)
    v = &HFFFFFF: For i = 0 To 3: CopyMemory ByVal p + 4 * i, v, 4: Next
    L "iml draw " & ImageList_Draw(himl, 1, hdc, 0, 0, 1)
    L "drawn " & Hx(GetPixel(hdc, 0, 0)) & " " & Hx(GetPixel(hdc, 1, 0)) & " " & Hx(GetPixel(hdc, 2, 0)) & " " & Hx(GetPixel(hdc, 3, 0))
    hi = ImageList_GetIcon(himl, 1, 0)
    L "geticon " & (hi <> 0)
    L "replaceicon " & ImageList_ReplaceIcon(himl, -1, hi) & " count " & ImageList_GetImageCount(himl)
    L "remove " & ImageList_Remove(himl, 0) & " count " & ImageList_GetImageCount(himl)
    L "remove all " & ImageList_Remove(himl, -1) & " count " & ImageList_GetImageCount(himl)
    L "destroy " & ImageList_Destroy(himl)

    ' an icon: its colors and mask
    Dim ii As ICONINFO, ii2 As ICONINFO, hmask As Long, hcol As Long, pm As Long, pc As Long, ic As Long
    hcol = Dib(2, -1, 32, pc)
    v = &HFF0000: CopyMemory ByVal pc, v, 4
    v = &HFF: CopyMemory ByVal pc + 4, v, 4
    hmask = Dib(2, -1, 32, pm)
    v = &H0: CopyMemory ByVal pm, v, 4
    v = &HFFFFFF: CopyMemory ByVal pm + 4, v, 4
    ii.fIcon = 1: ii.hbmColor = hcol: ii.hbmMask = hmask
    ic = CreateIconIndirect(ii)
    L "icon " & (ic <> 0)
    v = &H808080: For i = 0 To 3: CopyMemory ByVal p + 4 * i, v, 4: Next
    L "drawiconex " & DrawIconEx(hdc, 1, 0, ic, 2, 1, 0, 0, 3)
    L "drawn " & Hx(GetPixel(hdc, 0, 0)) & " " & Hx(GetPixel(hdc, 1, 0)) & " " & Hx(GetPixel(hdc, 2, 0)) & " " & Hx(GetPixel(hdc, 3, 0))
    L "iconinfo " & GetIconInfo(ic, ii2) & " " & ii2.fIcon & " " & (ii2.hbmColor <> 0) & " " & (ii2.hbmMask <> 0)
    DeleteObject ii2.hbmColor: DeleteObject ii2.hbmMask
    L "destroyicon " & DestroyIcon(ic) & " " & DestroyIcon(hi)
    SelectObject hdc, old
    DeleteObject hbm: DeleteObject hcol: DeleteObject hmask: DeleteObject src
    DeleteObject br: DeleteObject b2
    DeleteDC hdc
    L "end"
    Close #f
End Sub
