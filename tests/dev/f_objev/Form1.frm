VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "f_objev"
   ClientHeight    =   5000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   7000
   LinkTopic       =   "Form1"
   ScaleHeight     =   5000
   ScaleWidth      =   7000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   200
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private WithEvents mB As VBControlExtender
Private needp3 As Boolean, nb As Long, fin As Boolean, t0 As Single, base As String

Private Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_objev.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function Tail(ByVal u As String) As String
    Tail = Mid$(u, InStrRev(Replace(u, "\", "/"), "/") + 1)
End Function

Private Function VT(p As EventParameter) As String
    Dim v As Integer
    On Error Resume Next
    v = VarType(p.Value)
    If Err.Number Then VT = "E" & Hex(Err.Number): Exit Function
    VT = v
    If v = vbString Then VT = VT & "(" & Tail(p.Value) & ")"
    If v = vbBoolean Then VT = VT & "(" & p.Value & ")"
End Function

Private Sub Form_Load()
    t0 = Timer
    On Error Resume Next
    Kill App.Path & "\expected\f_objev.txt"
    On Error GoTo 0
    Dim i As Integer, f As Integer
    base = Environ$("TEMP")
    If base = "" Then base = App.Path
    For i = 1 To 3
        f = FreeFile
        Open base & "\p" & i & ".html" For Output As #f
        Print #f, "<html><head><title>Page " & i & "</title></head><body>page " & i & "</body></html>"
        Close #f
    Next
    Set mB = Me.Controls.Add("Shell.Explorer.2", "webRuntime", Me)
    Log "type " & TypeName(mB.Object) & " " & mB.Name & " " & mB.Visible & " " & VarType(mB.Object)
    With mB
        .Move 300, 300, 6000, 4000
        .Visible = True
    End With
    Log "nav1"
    mB.Object.Navigate base & "\p1.html"
    Log "nav1 back"
End Sub

Private Sub mB_GotFocus()
    Log "GotFocus"
End Sub

Private Sub mB_ObjectEvent(Info As EventInfo)
    Dim p As EventParameter, s As String, ps As EventParameters, st As Integer
    On Error GoTo bad
    st = 1
    Select Case Info.Name
    Case "BeforeNavigate2", "NavigateComplete2", "DocumentComplete", "TitleChange"
    Case Else
        Exit Sub
    End Select
    st = 2
    Set ps = Info.EventParameters
    st = 3
    s = Info.Name & " " & TypeName(Info) & " " & TypeName(ps) & " " & ps.Count & ":"
    For Each p In ps
        s = s & " " & p.Name
        If p.Name <> "PostData" Then s = s & "=" & VT(p)   ' (IE: 80070057 reading it; LinBASIC Studio: Empty)
    Next
    st = 4
    Log s
    If Info.Name = "BeforeNavigate2" Then
        nb = nb + 1
        If nb = 1 Then
            On Error Resume Next
            s = "": s = ps(0).Name: Log "item0 " & Err.Number & " " & s: Err.Clear
            s = "": s = ps(1).Name: Log "item1 " & Err.Number & " " & s: Err.Clear
            s = "": s = ps(ps.Count).Name: Log "itemN " & Err.Number & " " & s: Err.Clear
            s = "": s = ps("URL").Name: Log "itemURL " & Err.Number & " " & s: Err.Clear
            s = "": s = ps.Item(6).Name: Log "item6 " & Err.Number & " " & s: Err.Clear
            s = "": s = TypeName(ps(6)): Log "tn6 " & Err.Number & " " & s: Err.Clear
            s = "": s = VarType(ps(6)): Log "def6 " & Err.Number & " " & s: Err.Clear
            s = "": s = Info: Log "infodef " & Err.Number & " " & s: Err.Clear
            On Error GoTo 0
        End If
        If InStr(ps(1).Value, "p2.html") > 0 Then
            ps(6).Value = True
            Log "cancel p2 " & ps(6).Value
            needp3 = True
        End If
    End If
    If Info.Name = "DocumentComplete" Then
        If nb = 1 Then
            mB.Object.Navigate base & "\p2.html"
            Log "after p2 " & Tail(mB.Object.LocationURL)
        ElseIf InStr(ps(1).Value, "p3.html") = 0 Then
            Log "unexpected " & Tail(ps(1).Value)
        Else
            Log "url " & Tail(mB.Object.LocationURL)
            fin = True
        End If
    End If
    Exit Sub
bad:
    Log "err " & Info.Name & " " & st & " " & Hex(Err.Number) & " " & Err.Description
End Sub

Private Sub Timer1_Timer()
    If needp3 Then
        needp3 = False
        Log "timer " & Tail(mB.Object.LocationURL)
        mB.Object.Navigate base & "\p3.html"
    End If
    If fin Or Timer - t0 > 20 Then
        If Not fin Then Log "timeout"
        Log "done"
        Timer1.Enabled = False
        Unload Me
    End If
End Sub
