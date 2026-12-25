Attribute VB_Name = "ModErrRaise"
Option Explicit
' Err.Raise: what it takes from Err when arguments are left out
Private ff As Integer

Private Sub W(ByVal s As String)
    Print #ff, s
End Sub

Private Function ES() As String
    Dim s As String
    s = Err.Source
    If s = App.Title Then s = "<app>"
    ES = Err.Number & "|" & s & "|" & Err.Description & "|" & Err.HelpFile & "|" & Err.HelpContext
End Function

Private Sub SetFull()
    On Error Resume Next
    Err.Raise 1234, "MySrc", "MyDesc", "my.hlp", 77
End Sub

Public Sub T_ErrRaise(f As Integer)
    Dim x As Integer
    ff = f
    On Error Resume Next
    Err.Clear: Err.Raise 6, , "": W "e1 " & ES()
    Err.Clear: Err.Raise 1001, , "given": W "e2 " & ES()
    Err.Clear: Err.Raise 60000, , "x": W "e3 " & ES()
    Err.Clear: Err.Raise 5, , "x": W "e4 " & ES()
    Err.Clear: Err.Raise vbObjectError + 7, , "x": W "e5 " & ES()
    Err.Clear: Err.Raise 1001, "S": W "e6 " & ES()
    Err.Clear: Err.Raise 1001, , , "h.hlp": W "e7 " & ES()
    Err.Clear: Err.Raise 1001, , , , 0: W "e8 " & ES()
    Err.Clear: Err.Raise 1001, , , , 5: W "e9 " & ES()
    Err.Clear: Err.Description = "pre": Err.Raise vbObjectError + 7: W "e10 " & ES()
    Err.Clear: Err.Description = "pre": Err.Raise 60000: W "e11 " & ES()
    Err.Clear: x = 1 / 0: Err.Raise 1001, , , , 0: W "e12 " & ES()
    Err.Clear: Err.HelpContext = 55: Err.Raise 1001: W "e13 " & ES()
    Err.Clear: Err.Source = "S": Err.Raise vbObjectError + 7: W "e14 " & ES()
    Call SetFull: Error 1001: W "e15 " & ES()
    Err.Clear: x = 1 / 0: Err.Description = "": Err.Raise 5: W "e16 " & ES()
    Call SetFull: Err.Raise Number:=5, Description:="x": W "e17 " & ES()
    Call SetFull: Err.Raise 0: W "e18 " & ES()
    Call SetFull: Err.Raise 70000: W "e19 " & ES()
    Call SetFull: Err.Raise -5: W "e20 " & ES()
    Call SetFull: Err.Raise &H80070057: W "e21 " & ES()
    Err.Clear: Err.Raise &H80070057: W "e22 " & ES()
    Err.Clear: Err.Raise &H80004005: W "e23 " & ES()
    Call SetFull: Err.Raise &H80004005: W "e24 " & ES()
    Err.Clear: Err.Raise 1001, , , , -1: W "e25 " & ES()
    Err.Clear: Err.Raise 0, , "zero": W "e26 " & ES()
    Err.Clear: Err.Raise 1001, , , "": W "e27 " & ES()
    Call SetFull: Err.Raise 1001, , , "": W "e28 " & ES()
    Err.Clear: Err.Raise 440: W "e29 " & ES()
    Err.Clear: Err.Raise 746: W "e30 " & ES()
    Err.Clear: Err.Raise 747, , "d": W "e31 " & ES()
    Err.Clear: Err.Raise 32767, , "d": W "e32 " & ES()
    Err.Clear: Err.Raise 65535, , "d": W "e33 " & ES()
    Err.Clear: Err.Raise vbObjectError + 513, , "d": W "e34 " & ES()
    Err.Clear: Err.Raise &H800A0005, , "d": W "e35 " & ES()
    Err.Clear: Err.Raise &H800A0005: W "e36 " & ES()
    Err.Clear: Err.Raise &H800A1001: W "e37 " & ES()
    Err.Clear: Err.Description = "pre": Err.Raise 5: Err.Raise 1001: W "e38 " & ES()
    Err.Clear: Err.Raise 1001: Err.Raise 5: W "e39 " & ES()
    Err.Clear: Err.Raise 5: Err.Raise 1001: W "e40 " & ES()
    Err.Clear: Err.Raise vbObjectError + 7: Err.Raise 5: W "e41 " & ES()
End Sub

