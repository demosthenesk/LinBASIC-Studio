Attribute VB_Name = "ModMain"
' Error 384 (a form can't be moved or sized while minimized or maximized) only once the form is shown: a hidden
' form with WindowState 2 can be moved (DX7 SDK fire sample; VB6 oracle DEV-18/ws384)
Sub Main()
    Dim o As Integer
    On Error Resume Next
    MkDir App.Path & "\expected"
    Kill App.Path & "\expected\f_ws384.txt"
    o = FreeFile
    Open App.Path & "\expected\f_ws384.txt" For Output As #o
    Load F
    Err.Clear: F.Left = 0: Print #o, "hidden Left err="; Err.Number
    Err.Clear: F.Height = 9600: Print #o, "hidden Height err="; Err.Number
    Err.Clear: F.Move 0, 0, 7200, 7200: Print #o, "hidden Move err="; Err.Number
    F.Show
    DoEvents
    Err.Clear: F.Left = 0: Print #o, "shown Left err="; Err.Number
    Err.Clear: F.Width = 7200: Print #o, "shown Width err="; Err.Number
    Err.Clear: F.Move 0, 0: Print #o, "shown Move err="; Err.Number
    Print #o, "ws="; F.WindowState
    Unload F
    F.WindowState = 2
    Err.Clear: F.Top = 0: Print #o, "ws set hidden Top err="; Err.Number
    Close #o
    Unload F
End Sub
