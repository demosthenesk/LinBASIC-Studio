Attribute VB_Name = "M"
' Phase 20.6: DirectPlay 8 - RegisterMessageHandler with an object of a private class that implements DirectPlay8Event
' (VB6: error 98, a property or method call cannot include a reference to a private object); a form is accepted (rd46)
Public dx As New DirectX8, fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Sub Main()
    Dim pe As DirectPlay8Peer, cl As DirectPlay8Client, sv As DirectPlay8Server, c As New CEv, e As DirectPlay8Event
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Set pe = dx.DirectPlayPeerCreate
    Set cl = dx.DirectPlayClientCreate
    Set sv = dx.DirectPlayServerCreate
    Err.Clear: pe.RegisterMessageHandler c
    L "peer class " & Err.Number & " " & Err.Description
    Err.Clear: cl.RegisterMessageHandler c
    L "client class " & Err.Number
    Err.Clear: sv.RegisterMessageHandler c
    L "server class " & Err.Number
    Set e = c
    Err.Clear: pe.RegisterMessageHandler e
    L "peer iface " & Err.Number
    Err.Clear: pe.UnRegisterMessageHandler
    L "unregister " & Err.Number
    Err.Clear: pe.Close
    L "close " & Err.Number
    Close #fo
End Sub
