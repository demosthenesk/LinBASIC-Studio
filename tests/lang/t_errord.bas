Attribute VB_Name = "ModErrOrd"
Option Explicit
' Phase 15.5: Err.Number in an expression with calls is read in its place: a call after it that raises an error
' of its own (On Error Resume Next inside) does not change what the expression shows; the error stays after the
' call (VB6 oracle DEV-15/l_errord: P-code and native code alike).

Private Function EF() As String
    On Error Resume Next
    Err.Raise 5
    EF = "f"
End Function

Private Function EH() As String
    EH = "h"
End Function

Public Sub T_ErrOrd(f As Integer)
    Dim s As String, x As String, fn As Integer
    fn = FreeFile
    Open App.Path & "\errord.bin" For Binary As #fn
    On Error Resume Next
    Err.Raise 9
    s = "1 " & Err.Number & " " & EF()
    Print #f, s
    Err.Clear
    Err.Raise 9
    s = "2 " & Err.Number & " " & EF() & " " & Len("x")
    Print #f, s
    Err.Clear
    Err.Raise 9
    s = "3 " & Err.Number & " " & EF() & " " & Seek(fn)
    Print #f, s
    Err.Clear
    Err.Raise 9
    x = EF()
    Print #f, "4 " & Err.Number
    Err.Clear
    Err.Raise 9
    x = EH()
    Print #f, "5 " & Err.Number
    Err.Clear
    Err.Raise 9
    s = "6 " & Err.Number & " " & EH() & " " & Seek(fn)
    Print #f, s
    Err.Clear
    Close #fn
    Kill App.Path & "\errord.bin"
End Sub
