Attribute VB_Name = "ModMain"
Option Explicit
Sub Main()
    Dim ps As ILbPersist, g As LBGUID, n As Long
    On Error Resume Next
    g = ps.GetClassID()
    n = CLSIDFromString("{F6D90F11-9C73-11D3-B32E-00C04F990BB4}", g)
    Open App.Path & "\out.txt" For Output As #1
    Print #1, "main", Len(g)
    Q
    Close #1
End Sub
