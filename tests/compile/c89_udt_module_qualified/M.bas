Attribute VB_Name = "M"
Option Explicit
Public Type BITMAPINFOHEADER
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
Sub Main()
    Dim h As A1.BITMAPINFOHEADER
    Dim k As BITMAPINFOHEADER
    h.Size = 3
    k.biBitCount = 32
    Dim ff As Integer
    ff = FreeFile
    Open App.Path & "\out.txt" For Output As #ff
    Print #ff, h.Size; k.biBitCount; Len(h); Len(k)
    Close #ff
End Sub
