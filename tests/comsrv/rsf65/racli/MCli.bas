Attribute VB_Name = "MCli"
Option Explicit
' Phase 65 client: RaCli65.exe MODE [SERVER] [TAG] -> out-TAG.txt next to the program
'   MODE: local (CreateObject of the ProgID: local server, or Remote Automation / DCOM as the registry says),
'         dcom (CreateObject(ProgID, SERVER)), deny / denydcom (the class CDeny65)
Private Declare Function GetComputerName Lib "kernel32" Alias "GetComputerNameA" (ByVal lpBuffer As String, nSize As Long) As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long
Private f As Integer

Private Sub W(ByVal s As String)
    Print #f, s
End Sub

Private Function MachineName() As String
    Dim b As String, n As Long
    b = String$(256, 0): n = 256
    If GetComputerName(b, n) Then MachineName = Left$(b, n)
End Function

Private Sub E(ByVal what As String)
    W what & ": " & Err.Number & " (" & Hex$(Err.Number) & ") " & Err.Source & ": " & Err.Description
    Err.Clear
End Sub

Sub Main()
    Dim a() As String, mode As String, srv As String, tag As String
    a = Split(Trim$(Command$), " ")
    mode = LCase$(a(0))
    If UBound(a) >= 1 Then srv = a(1)
    tag = mode
    If UBound(a) >= 2 Then tag = a(2)
    f = FreeFile
    Open App.Path & "\out-" & tag & ".txt" For Output As #f
    W "mode " & mode
    On Error Resume Next
    Dim c As Object, it As Object, x As Long
    Select Case mode
    Case "dcom": Set c = CreateObject("RaSrv65.CCalc65", srv)
    Case "deny": Set c = CreateObject("RaSrv65.CDeny65")
    Case "denydcom": Set c = CreateObject("RaSrv65.CDeny65", srv)
    Case "dll": Set c = CreateObject("RaDll65.CDll65")
    Case "dlldcom": Set c = CreateObject("RaDll65.CDll65", srv)
    Case Else: Set c = CreateObject("RaSrv65.CCalc65")
    End Select
    E "create"
    If c Is Nothing Then Close #f: Exit Sub
    W "TypeName " & TypeName(c)
    If Left$(mode, 4) = "deny" Then
        W "Hello: " & c.Hello
        E "Hello"
        Close #f: Exit Sub
    End If
    W "Add 5 = " & c.Add(5)
    W "Add 7 = " & c.Add(7)
    W "Total = " & c.Total
    E "calls"
    If Left$(mode, 3) = "dll" Then Close #f: Exit Sub
    W "default = " & c
    c.Add -1
    E "Add -1"
    W "Info: " & c.Info(MachineName(), GetCurrentProcessId())
    E "Info"
    x = 21
    c.Twice x
    W "Twice ByRef: " & x
    E "Twice"
    W "Echo: " & c.Echo(Array(1, "two", 3.5, True))
    W "Echo: " & c.Echo(CDate("2026-12-25 10:30:00"))
    E "Echo"
    c.Mode = 2
    W "Mode: " & c.Mode
    Set it = c.NewItem("abc")
    W "item: " & TypeName(it) & " " & it.Name & " " & it.Upper
    E "item"
    c.NoSuchMember
    E "NoSuchMember"
    Set it = Nothing
    Set c = Nothing
    E "release"
    W "end"
    Close #f
End Sub
