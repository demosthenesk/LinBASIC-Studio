Attribute VB_Name = "M"
Option Explicit
Public Type BITMAPINFO
    Header As BITMAPINFOHEADER
    Bits() As RGBQUAD
End Type
Private BackBmp As BITMAPINFO
Sub Main()
    Dim Tmp As Long
    Tmp = 10
    '[Create a Context - Copy the Backgroung - Get Background pixels]
    With BackBmp.Header
        .biBitCount = 4 * 8
        .biPlanes = 1
        .biSize = 40
        .biWidth = Tmp
        .biHeight = -Tmp
    End With
    Dim ff As Integer
    ff = FreeFile
    Open App.Path & "\out.txt" For Output As #ff
    Print #ff, BackBmp.Header.biBitCount; BackBmp.Header.biHeight; Len(BackBmp.Header)
    Close #ff
End Sub
