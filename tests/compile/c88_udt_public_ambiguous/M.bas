Attribute VB_Name = "M"
Option Explicit
Sub Main()
    Dim h As BITMAPINFOHEADER
    h.Size = 3
    Dim ff As Integer
    ff = FreeFile
    Open App.Path & "\out.txt" For Output As #ff
    Print #ff, h.Size
    Close #ff
End Sub
