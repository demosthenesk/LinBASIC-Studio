Attribute VB_Name = "ModMain"
Option Explicit
Private Type ThunkBytes
    Thunk(0 To 5) As Long
End Type
Private Type PushParamThunk
    pfn As Long
    Code As ThunkBytes
End Type
Private Type PICTDESC
    Size As Long
    Type As Long
    hBmpOrIcon As Long
    hPal As Long
End Type
Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Type POINTAPI
    X As Long
    Y As Long
End Type
Private Type GdiplusStartupInput
    GdiplusVersion As Long
    DebugEventCallback As Long
    SuppressBackgroundThread As Long
    SuppressExternalCodecs As Long
End Type
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function VirtualProtect Lib "kernel32" (lpAddress As Any, ByVal dwSize As Long, ByVal flNewProtect As Long, lpflOldProtect As Long) As Long
Private Declare Function CallWindowProc Lib "user32" Alias "CallWindowProcA" (ByVal lpPrevWndFunc As Long, ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GdiplusStartup Lib "gdiplus" (token As Long, inputbuf As GdiplusStartupInput, Optional ByVal outputbuf As Long = 0) As Long
Private Declare Function GdipLoadImageFromStream Lib "gdiplus" (ByVal pStream As IUnknown, hImage As Long) As Long
Private Declare Function GdipGetImageWidth Lib "gdiplus" (ByVal hImage As Long, w As Long) As Long
Private Declare Function GdipGetImageHeight Lib "gdiplus" (ByVal hImage As Long, h As Long) As Long
Private Declare Function GdipBitmapGetPixel Lib "gdiplus" (ByVal hBitmap As Long, ByVal X As Long, ByVal Y As Long, color As Long) As Long
Private Declare Function GdipDisposeImage Lib "gdiplus" (ByVal hImage As Long) As Long
Private Declare Function SHCreateMemStream Lib "shlwapi" Alias "#12" (pInit As Any, ByVal cbInit As Long) As stdole.IUnknown
Private Declare Function CreateStreamOnHGlobal Lib "ole32" (ByVal hGlobal As Long, ByVal fDeleteOnRelease As Long, ppstm As Any) As Long
Private Declare Function GlobalAlloc Lib "kernel32" (ByVal wFlags As Long, ByVal dwBytes As Long) As Long
Private Declare Function GlobalLock Lib "kernel32" (ByVal hMem As Long) As Long
Private Declare Function GlobalUnlock Lib "kernel32" (ByVal hMem As Long) As Long
Private Declare Function CreateEnhMetaFile Lib "gdi32" Alias "CreateEnhMetaFileW" (ByVal hdcRef As Long, ByVal lpFileName As Long, ByVal lpRect As Long, ByVal lpDescription As Long) As Long
Private Declare Function CloseEnhMetaFile Lib "gdi32" (ByVal hDC As Long) As Long
Private Declare Function DeleteEnhMetaFile Lib "gdi32" (ByVal hemf As Long) As Long
Private Declare Function SetMapMode Lib "gdi32" (ByVal hDC As Long, ByVal nMapMode As Long) As Long
Private Declare Function GetMapMode Lib "gdi32" (ByVal hDC As Long) As Long
Private Declare Function GetStockObject Lib "gdi32" (ByVal nIndex As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal hDC As Long, ByVal hObject As Long) As Long
Private Declare Function CreateSolidBrush Lib "gdi32" (ByVal crColor As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long
Private Declare Function PolyPolygon Lib "gdi32" (ByVal hDC As Long, lpPoint As Any, lpPolyCounts As Any, ByVal nCount As Long) As Long
Private Declare Function FillRect Lib "user32" (ByVal hDC As Long, lpRect As RECT, ByVal hBrush As Long) As Long
Private Declare Function OleCreatePictureIndirect Lib "oleaut32" (lpPictDesc As PICTDESC, riid As Any, ByVal fPictureOwnsHandle As Long, lpvObj As IPicture) As Long

Private m_t As PushParamThunk
Private m_f As Integer

Private Sub Log(ByVal s As String)
    Print #m_f, s
End Sub

Public Function Target(ByVal p As Long, ByVal a As Long, ByVal b As Long, ByVal c As Long, ByVal d As Long) As Long
    Target = p * 10000 + a * 1000 + b * 100 + c * 10 + d
End Function

Private Function Fn(ByVal x As Long) As Long
    Fn = x
End Function

Private Sub PutL(b() As Byte, ByVal i As Long, ByVal v As Long)
    CopyMemory b(i), v, 4
End Sub

Private Sub TestAttr()
    Dim p As String, f As Integer, base As String
    base = Environ$("TEMP")                     ' (NTFS: the shared folder of the VM keeps no attributes;
    '                                             And &H3F: not FILE_ATTRIBUTE_NOT_CONTENT_INDEXED of the folder)
    If Len(base) = 0 Then base = App.Path
    p = base & "\lb_c65_a.txt"
    f = FreeFile
    Open p For Output As #f
    Print #f, "x"
    Close #f
    Log "attr new " & (GetAttr(p) And &H3F)
    SetAttr p, vbNormal
    Log "attr normal " & (GetAttr(p) And &H3F)
    SetAttr p, vbHidden
    Log "attr hidden " & (GetAttr(p) And &H3F)
    SetAttr p, vbArchive Or vbReadOnly
    Log "attr archive ro " & (GetAttr(p) And &H3F)
    SetAttr p, vbNormal
    Kill p
    MkDir base & "\lb_c65_d"
    Log "attr dir " & (GetAttr(base & "\lb_c65_d") And &H3F)
    RmDir base & "\lb_c65_d"
End Sub

Private Function Bmp() As Byte()
    Dim b() As Byte, i As Long
    ReDim b(0 To 77)
    b(0) = 66: b(1) = 77
    PutL b, 2, 78: PutL b, 10, 54: PutL b, 14, 40: PutL b, 18, 2: PutL b, 22, 3
    b(26) = 1: b(28) = 24
    PutL b, 34, 24
    For i = 54 To 77 Step 8
        b(i) = 255: b(i + 1) = 0: b(i + 2) = 0
        b(i + 3) = 0: b(i + 4) = 0: b(i + 5) = 255
    Next
    Bmp = b
End Function

Private Sub TestStream()
    Dim si As GdiplusStartupInput, tok As Long, b() As Byte, s As stdole.IUnknown, h As Long, w As Long, ht As Long
    Dim r As Long, hMem As Long, p As Long, c1 As Long, c2 As Long
    si.GdiplusVersion = 1
    GdiplusStartup tok, si
    b = Bmp()
    Set s = SHCreateMemStream(b(0), UBound(b) + 1)
    r = GdipLoadImageFromStream(s, h)
    GdipGetImageWidth h, w: GdipGetImageHeight h, ht
    GdipBitmapGetPixel h, 0, 0, c1: GdipBitmapGetPixel h, 1, 2, c2
    Log "stream sh " & r & " " & w & "x" & ht & " " & Hex(c1) & " " & Hex(c2)
    GdipDisposeImage h
    Set s = Nothing
    hMem = GlobalAlloc(2, UBound(b) + 1)
    p = GlobalLock(hMem)
    CopyMemory ByVal p, b(0), UBound(b) + 1
    GlobalUnlock hMem
    r = CreateStreamOnHGlobal(hMem, 1, s)
    Log "stream hglobal " & r & " " & (s Is Nothing)
    r = GdipLoadImageFromStream(s, h)
    GdipGetImageWidth h, w: GdipGetImageHeight h, ht
    Log "stream load " & r & " " & w & "x" & ht
    GdipDisposeImage h
End Sub

Private Sub TestEmf()
    Dim hDC As Long, rc As RECT, hBr As Long, hOld As Long, pts(0 To 7) As POINTAPI, n(0 To 1) As Long
    Dim d As PICTDESC, iid(0 To 3) As Long, pic As IPicture, hr As Long, hEmf As Long
    hDC = CreateEnhMetaFile(0, 0, 0, 0)
    Log "emf dc " & (hDC <> 0) & " " & GetMapMode(hDC)
    Log "emf mapmode " & SetMapMode(hDC, 6) & " " & GetMapMode(hDC) & " " & SetMapMode(hDC, 6)
    rc.Right = 1440: rc.Bottom = 1440
    Call FillRect(hDC, rc, GetStockObject(0))
    hBr = CreateSolidBrush(vbRed)
    hOld = SelectObject(hDC, hBr)
    Call SelectObject(hDC, GetStockObject(8))
    pts(0).X = 0: pts(0).Y = 0: pts(1).X = 720: pts(1).Y = 0: pts(2).X = 720: pts(2).Y = -720: pts(3).X = 0: pts(3).Y = -720
    pts(4).X = 180: pts(4).Y = -180: pts(5).X = 540: pts(5).Y = -180: pts(6).X = 540: pts(6).Y = -540: pts(7).X = 180: pts(7).Y = -540
    n(0) = 4: n(1) = 4
    Log "emf polypolygon " & PolyPolygon(hDC, pts(0), n(0), 2)
    Call SelectObject(hDC, hOld)
    hEmf = CloseEnhMetaFile(hDC)
    DeleteObject hBr
    Log "emf close " & (hEmf <> 0)
    d.Size = LenB(d): d.Type = vbPicTypeEMetafile: d.hBmpOrIcon = hEmf
    iid(0) = &H7BF80980: iid(1) = &H101ABF32: iid(2) = &HAA00BB8B: iid(3) = &HAB0C3000
    hr = OleCreatePictureIndirect(d, iid(0), 1, pic)
    Log "emf picture " & hr & " " & pic.Type & " " & (pic.Width > 0) & " " & (pic.Height > 0)
End Sub

Private Sub TestThunk()
    Dim dummy As Long
    With m_t.Code
        .Thunk(0) = &HB82434FF
        .Thunk(1) = 7
        .Thunk(2) = &H4244489
        .Thunk(3) = &HB8909090
        .Thunk(4) = Fn(AddressOf Target)
        .Thunk(5) = &H9090E0FF
        Call VirtualProtect(.Thunk(0), Len(m_t.Code), &H40, dummy)
    End With
    m_t.pfn = VarPtr(m_t.Code)
    Log "thunk " & CallWindowProc(m_t.pfn, 1, 2, 3, 4)
End Sub

Public Sub Main()
    m_f = FreeFile
    Open App.Path & "\out.txt" For Output As #m_f
    On Error GoTo EH
    TestAttr
    TestStream
    TestEmf
    TestThunk
    Log "done"
    Close #m_f
    Exit Sub
EH:
    Log "error " & Err.Number & " " & Err.Description
    Resume Next
End Sub
