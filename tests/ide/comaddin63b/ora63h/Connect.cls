VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Connect"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements IDTExtensibility2

Private Type BITMAP
    bmType As Long
    bmWidth As Long
    bmHeight As Long
    bmWidthBytes As Long
    bmPlanes As Integer
    bmBitsPixel As Integer
    bmBits As Long
End Type
Private Declare Function GetObjectA Lib "gdi32" (ByVal h As Long, ByVal n As Long, b As Any) As Long
Private Declare Function GetDC Lib "user32" (ByVal h As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal h As Long, ByVal hdc As Long) As Long
Private Declare Function GetDeviceCaps Lib "gdi32" (ByVal hdc As Long, ByVal i As Long) As Long
Private Declare Function OpenClipboard Lib "user32" (ByVal h As Long) As Long
Private Declare Function CloseClipboard Lib "user32" () As Long
Private Declare Function GetClipboardData Lib "user32" (ByVal f As Long) As Long
Private Declare Function IsClipboardFormatAvailable Lib "user32" (ByVal f As Long) As Long

Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal hdc As Long, ByVal h As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function GetSysColor Lib "user32" (ByVal i As Long) As Long

Private VBI As VBIDE.VBE
Private mBtns As New Collection

Private Function Pixels() As String
    Dim h As Long, dc As Long, old As Long, s As String
    If OpenClipboard(0) = 0 Then Pixels = "not opened": Exit Function
    h = GetClipboardData(2)
    s = Bpp(h)
    If h Then
        dc = CreateCompatibleDC(0)
        old = SelectObject(dc, h)
        s = s & " sel=" & (old <> 0) & " px(0,0)=" & Hex$(GetPixel(dc, 0, 0)) & " px(0,15)=" & Hex$(GetPixel(dc, 0, 15)) & " px(8,8)=" & Hex$(GetPixel(dc, 8, 8)) & " px(2,2)=" & Hex$(GetPixel(dc, 2, 2))
        SelectObject dc, old
        DeleteDC dc
    End If
    CloseClipboard
    Pixels = s
End Function

Private Sub CopyTest(ByVal tag As String, src As Object)
    Dim b As Office.CommandBarButton
    On Error Resume Next
    Clipboard.Clear
    src.CopyFace
    L "H " & tag & " CopyFace err=" & Err.Number & " " & Pixels()
    Err.Clear
    Set b = VBI.CommandBars("Add-Ins").Controls.Add(1)
    b.Caption = "H " & tag
    mBtns.Add b
    b.PasteFace
    L "H   PasteFace err=" & Err.Number
    Err.Clear
End Sub

Private Function Bpp(ByVal h As Long) As String
    Dim b As BITMAP
    If h = 0 Then Bpp = "none": Exit Function
    If GetObjectA(h, Len(b), b) = 0 Then Bpp = "noobj" Else Bpp = b.bmWidth & "x" & b.bmHeight & "x" & b.bmBitsPixel
End Function

Private Function ClipInfo() As String
    Dim s As String
    If OpenClipboard(0) Then
        s = "CF_BITMAP=" & IsClipboardFormatAvailable(2) & " CF_DIB=" & IsClipboardFormatAvailable(8) & " bitmap=" & Bpp(GetClipboardData(2))
        CloseClipboard
    Else
        s = "not opened"
    End If
    ClipInfo = s
End Function

Private Sub AddBtn(ByVal cap As String, pic As StdPicture, ByVal clear As Boolean)
    Dim b As Office.CommandBarButton
    On Error Resume Next
    Set b = VBI.CommandBars("Add-Ins").Controls.Add(1)
    b.Caption = cap
    mBtns.Add b
    L "H " & cap & " pic Type=" & pic.Type & " " & Bpp(pic.Handle) & " err=" & Err.Number
    Err.Clear
    If clear Then Clipboard.Clear
    Clipboard.SetData pic
    L "H   SetData err=" & Err.Number & " clipboard " & ClipInfo
    Err.Clear
    b.PasteFace
    L "H   PasteFace err=" & Err.Number & " " & Err.Description
    Err.Clear
End Sub

Private Sub IDTExtensibility2_OnConnection(ByVal Application As Object, ByVal ConnectMode As AddInDesignerObjects.ext_ConnectMode, ByVal AddInInst As Object, custom() As Variant)
    Dim hdc As Long, b As Office.CommandBarButton, src As Object
    On Error Resume Next
    Set VBI = Application
    hdc = GetDC(0)
    L "H OnConnection " & ConnectMode & " screen bpp=" & GetDeviceCaps(hdc, 12) & " planes=" & GetDeviceCaps(hdc, 14)
    ReleaseDC 0, hdc
    AddBtn "H Res24", LoadResPicture(101, vbResBitmap), True
    AddBtn "H Res8", LoadResPicture(102, vbResBitmap), True
    AddBtn "H File24", LoadPicture(App.Path & "\face.bmp"), True
    AddBtn "H NoClear", LoadResPicture(101, vbResBitmap), False
    Set src = VBI.CommandBars("Standard").Controls(1)
    L "H CopyFace source " & src.Caption & " err=" & Err.Number
    Err.Clear
    Clipboard.Clear
    src.CopyFace
    L "H   CopyFace err=" & Err.Number & " clipboard " & ClipInfo
    Err.Clear
    Set b = VBI.CommandBars("Add-Ins").Controls.Add(1)
    b.Caption = "H CopyFace"
    mBtns.Add b
    b.PasteFace
    L "H   PasteFace err=" & Err.Number
    Err.Clear
    L "H COLOR_BTNFACE=" & Hex$(GetSysColor(15)) & " COLOR_MENU=" & Hex$(GetSysColor(4))
    Set b = VBI.CommandBars("Add-Ins").Controls.Add(1)
    b.Caption = "H BlankSrc"
    mBtns.Add b
    CopyTest "Blank", b
    CopyTest "Copy24", mBtns(1)
    CopyTest "Copy8", mBtns(2)
End Sub

Private Sub IDTExtensibility2_OnDisconnection(ByVal RemoveMode As AddInDesignerObjects.ext_DisconnectMode, custom() As Variant)
    Dim b As Object
    On Error Resume Next
    For Each b In mBtns
        b.Delete
    Next
    Set VBI = Nothing
End Sub

Private Sub IDTExtensibility2_OnStartupComplete(custom() As Variant)
End Sub

Private Sub IDTExtensibility2_OnAddInsUpdate(custom() As Variant)
End Sub

Private Sub IDTExtensibility2_OnBeginShutdown(custom() As Variant)
End Sub
