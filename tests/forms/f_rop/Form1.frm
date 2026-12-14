VERSION 5.00
Begin VB.Form Form1
   Caption         =   "f_rop"
   ClientHeight    =   3000
   ClientWidth     =   3000
   ScaleMode       =   3  'Pixel
   Begin VB.PictureBox pic
      AutoRedraw      =   -1  'True
      BorderStyle     =   0  'None
      FillColor       =   &H00336699&
      FillStyle       =   0  'Solid
      Height          =   600
      Left            =   0
      ScaleHeight     =   40
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   40
      Top             =   0
      Width           =   600
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' The raster operations of BitBlt / StretchBlt: GDI reads only the ROP index (the byte 16-23 of dwRop), so
' vbBlackness (1, the DrawMode constant) clears as BLACKNESS (MR's EGL25 cleared its back buffer so), and
' the operations with the brush (P) use the brush selected into the destination DC
Option Explicit
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" (ByVal hdc As Long, ByVal nWidth As Long, ByVal nHeight As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal hdc As Long, ByVal hObject As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function CreateSolidBrush Lib "gdi32" (ByVal crColor As Long) As Long
Private Declare Function BitBlt Lib "gdi32" (ByVal hDestDC As Long, ByVal X As Long, ByVal Y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal hSrcDC As Long, ByVal xSrc As Long, ByVal ySrc As Long, ByVal dwRop As Long) As Long
Private Declare Function StretchBlt Lib "gdi32" (ByVal hdc As Long, ByVal X As Long, ByVal Y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal hSrcDC As Long, ByVal xSrc As Long, ByVal ySrc As Long, ByVal nSrcWidth As Long, ByVal nSrcHeight As Long, ByVal dwRop As Long) As Long
Private Declare Function SetPixel Lib "gdi32" (ByVal hdc As Long, ByVal X As Long, ByVal Y As Long, ByVal crColor As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal X As Long, ByVal Y As Long) As Long

Private dD As Long, dS As Long, bD As Long, bS As Long, oD As Long, oS As Long
Private fo As Integer

Private Const CD As Long = &H563412
Private Const CS As Long = &HC30FA5
Private Const CP As Long = &H66993C

Private Function H(ByVal c As Long) As String
    H = Right$("00000" & Hex$(c), 6)
End Function

' the destination pixel set to CD, the source to CS, then the operation; the result at (1, 1)
Private Sub One(ByVal nm As String, ByVal rop As Long, Optional ByVal stretch As Boolean)
    SetPixel dD, 1, 1, CD
    SetPixel dS, 1, 1, CS
    If stretch Then
        StretchBlt dD, 1, 1, 1, 1, dS, 1, 1, 1, 1, rop
    Else
        BitBlt dD, 1, 1, 1, 1, dS, 1, 1, rop
    End If
    Print #fo, nm; " "; H(GetPixel(dD, 1, 1))
End Sub

Private Sub Form_Load()
    Dim br As Long, ob As Long
    fo = FreeFile
    Open App.Path & "\expected\f_rop.txt" For Output As #fo
    dD = CreateCompatibleDC(pic.hdc): bD = CreateCompatibleBitmap(pic.hdc, 4, 4): oD = SelectObject(dD, bD)
    dS = CreateCompatibleDC(pic.hdc): bS = CreateCompatibleBitmap(pic.hdc, 4, 4): oS = SelectObject(dS, bS)
    br = CreateSolidBrush(CP)
    ob = SelectObject(dD, br)
    One "vbBlackness", vbBlackness
    One "vbWhiteness", vbWhiteness
    One "BLACKNESS", &H42
    One "WHITENESS", &HFF0062
    One "vbSrcCopy", vbSrcCopy
    One "index CC", &HCC0000
    One "vbSrcPaint", vbSrcPaint
    One "vbSrcAnd", vbSrcAnd
    One "vbSrcInvert", vbSrcInvert
    One "vbSrcErase", vbSrcErase
    One "vbNotSrcCopy", vbNotSrcCopy
    One "vbNotSrcErase", vbNotSrcErase
    One "vbMergePaint", vbMergePaint
    One "vbDstInvert", vbDstInvert
    One "vbPatCopy", vbPatCopy
    One "vbPatInvert", vbPatInvert
    One "vbMergeCopy", vbMergeCopy
    One "vbPatPaint", vbPatPaint
    One "PSDPxax", &HB8074A
    One "DSPDxax", &HE20746
    One "stretch vbBlackness", vbBlackness, True
    One "stretch vbPatCopy", vbPatCopy, True
    ' no source DC for an operation without a source
    SetPixel dD, 2, 2, CD
    BitBlt dD, 2, 2, 1, 1, 0, 0, 0, vbPatInvert
    Print #fo, "no source PATINVERT "; H(GetPixel(dD, 2, 2))
    ' a memory DC without a brush of the program: WHITE_BRUSH
    SelectObject dD, ob
    SetPixel dD, 2, 2, CD
    BitBlt dD, 2, 2, 1, 1, 0, 0, 0, vbPatCopy
    Print #fo, "default brush PATCOPY "; H(GetPixel(dD, 2, 2))
    ' the PictureBox's hDC itself
    pic.PSet (4, 4), CD
    BitBlt pic.hdc, 4, 4, 1, 1, pic.hdc, 4, 4, vbBlackness
    Print #fo, "PictureBox vbBlackness "; H(GetPixel(pic.hdc, 4, 4))
    pic.PSet (5, 5), CD
    BitBlt pic.hdc, 5, 5, 1, 1, pic.hdc, 5, 5, vbDstInvert
    Print #fo, "PictureBox vbDstInvert "; H(GetPixel(pic.hdc, 5, 5))
    DeleteObject br
    SelectObject dD, oD: DeleteObject bD: DeleteDC dD
    SelectObject dS, oS: DeleteObject bS: DeleteDC dS
    Close #fo
    Unload Me
End Sub
