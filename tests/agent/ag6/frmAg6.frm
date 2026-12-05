VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg6
   Caption         =   "Ag6"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Interval        =   200
      Left            =   3400
      Top             =   1400
   End
   Begin AgentObjectsCtl.Agent Agent1
      Left            =   120
      Top             =   120
      _cx             =   847
      _cy             =   847
   End
End
Attribute VB_Name = "frmAg6"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 17.5 oracle: the Commands of a character, the popup menu (right click on the character), the Command event
' (UserInput), Hide from the menu, AutoPopupMenu, Commands.Visible, DefaultCommand, the Commands window.
' Driven from outside: the mouse of the VM, and step.txt (one command a line) that the timer reads.
Dim M As Object, G As Object
Dim T0 As Single
Dim Busy As Boolean

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag6.txt" For Append As #f
    Print #f, Format$(Int((Timer - T0) * 10 + 0.5) / 10, "0.0") & " " & s
    Close #f
End Sub

Private Sub State(ByVal what As String)
    Dim c As Object, s As String
    On Error Resume Next
    s = what & ": Count=" & M.Commands.Count & " Caption=[" & M.Commands.Caption & "] Voice=[" & M.Commands.Voice & "]"
    s = s & " Visible=" & M.Commands.Visible & " Default=[" & M.Commands.DefaultCommand & "] Auto=" & M.AutoPopupMenu
    L s
    Dim nm As Variant
    For Each nm In Array("First", "Hello", "Off", "Inv", "NoCap", "Quit", "Added")
        Set c = Nothing
        Set c = M.Commands(nm)
        If c Is Nothing Then
            Err.Clear
        Else
            L "  " & nm & " cap=[" & c.Caption & "] voice=[" & c.Voice & "] en=" & c.Enabled & " vis=" & c.Visible
        End If
    Next
    For Each c In M.Commands
        Exit For
    Next
    If Err.Number Then L "  For Each: err " & Err.Number: Err.Clear
    With Agent1.CommandsWindow
        L "  CommandsWindow Visible=" & .Visible & " L=" & .Left & " T=" & .Top & " W=" & .Width & " H=" & .Height
    End With
    If Err.Number Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Sub Form_Load()
    On Error Resume Next
    Kill App.Path & "\ag6.txt"
    Kill App.Path & "\step.txt"
    Err.Clear
    T0 = Timer
    Me.Move 0, 0
    Agent1.Characters.Load "Merlin", "merlin.acs"
    Set M = Agent1.Characters("Merlin")
    M.IdleOn = False
    M.MoveTo 400, 300, 0
    M.Show True
    With M.Commands
        .Caption = "Ag6 Commands"
        .Voice = "ag six"
        .Add "Hello", "Say &hello", "hello"
        .Add "Off", "Disabled one", "off", False
        .Add "Inv", "Invisible one", "inv", True, False
        .Add "NoCap", "", "no caption"
        .Insert "First", "Hello", True, "&First command", "first"
        .Add "Quit", "&Quit", "quit"
    End With
    If Err.Number Then L "load err " & Err.Number & " " & Err.Description: Err.Clear
    State "start"
End Sub

Private Sub tmr_Timer()
    Dim f As Integer, s As String, a() As String, i As Integer, j As Integer
    If Busy Then Exit Sub
    If Dir$(App.Path & "\step.txt") = "" Then Exit Sub
    Busy = True
    On Error Resume Next
    f = FreeFile
    Open App.Path & "\step.txt" For Input As #f
    Do While Not EOF(f)
        Line Input #f, s
        If s <> "" Then ReDim Preserve a(i): a(i) = s: i = i + 1
    Loop
    Close #f
    Kill App.Path & "\step.txt"
    For j = 0 To i - 1
        Run a(j)
    Next
    Busy = False
End Sub

Private Sub Run(ByVal s As String)
    Dim w As String, v As String
    On Error Resume Next
    w = s: v = ""
    If InStr(s, " ") Then w = Left$(s, InStr(s, " ") - 1): v = Mid$(s, InStr(s, " ") + 1)
    L "step " & s
    Select Case w
    Case "state": State "state"
    Case "vis": M.Commands.Visible = (v = "1")
    Case "auto": M.AutoPopupMenu = (v = "1")
    Case "default": M.Commands.DefaultCommand = v
    Case "caption": M.Commands.Caption = v
    Case "cw": Agent1.CommandsWindow.Visible = (v = "1")
    Case "show": M.Show True
    Case "showslow": M.Show
    Case "play": M.Play v
    Case "gplay": G.Play v
    Case "vcap": M.Commands(v).VoiceCaption = "Spoken " & v
    Case "cvcap": M.Commands.VoiceCaption = v
    Case "idle": M.IdleOn = (v = "1")
    Case "speak": M.Speak v
    Case "visible": L "  Visible=" & M.Visible & " L=" & M.Left & " T=" & M.Top & " W=" & M.Width & " H=" & M.Height
    Case "hide": M.Hide True
    Case "genie"
        Agent1.Characters.Load "Genie", "genie.acs"
        Set G = Agent1.Characters("Genie")
        G.IdleOn = False
        G.MoveTo 700, 300, 0
        G.Show True
        G.Commands.Caption = "Genie cmds"
        G.Commands.Add "Wish", "Make a &wish", "wish"
    Case "remove": M.Commands.Remove v
    Case "add": M.Commands.Add "Added", v, "added"
    Case "enable": M.Commands(v).Enabled = True
    Case "disable": M.Commands(v).Enabled = False
    Case "removeall": M.Commands.RemoveAll
    Case "quit"
        L "quit"
        Agent1.Characters.Unload "Merlin"
        If Not G Is Nothing Then Agent1.Characters.Unload "Genie"
        Unload Me
        Exit Sub
    End Select
    If Err.Number Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Sub Agent1_Command(ByVal UserInput As Object)
    Dim s As String
    On Error Resume Next
    s = "Command Name=[" & UserInput.Name & "] Char=[" & UserInput.CharacterID & "] Conf=" & UserInput.Confidence
    s = s & " Voice=[" & UserInput.Voice & "] Count=" & UserInput.Count
    s = s & " Alt1=[" & UserInput.Alt1Name & "] Alt1Conf=" & UserInput.Alt1Confidence & " Alt1Voice=[" & UserInput.Alt1Voice & "]"
    s = s & " Alt2=[" & UserInput.Alt2Name & "] Type=" & TypeName(UserInput)
    If Err.Number Then s = s & " err " & Err.Number: Err.Clear
    L s
End Sub
Private Sub Agent1_Click(ByVal CharacterID As String, ByVal Button As Integer, ByVal Shift As Integer, ByVal x As Integer, ByVal y As Integer)
    L "Click " & CharacterID & " b=" & Button & " s=" & Shift & " x=" & x & " y=" & y
End Sub
Private Sub Agent1_DblClick(ByVal CharacterID As String, ByVal Button As Integer, ByVal Shift As Integer, ByVal x As Integer, ByVal y As Integer)
    L "DblClick " & CharacterID & " b=" & Button & " s=" & Shift & " x=" & x & " y=" & y
End Sub
Private Sub Agent1_Show(ByVal CharacterID As String, ByVal Cause As Integer)
    L "Show " & CharacterID & " cause=" & Cause
End Sub
Private Sub Agent1_Hide(ByVal CharacterID As String, ByVal Cause As Integer)
    L "Hide " & CharacterID & " cause=" & Cause
End Sub
Private Sub Agent1_ActivateInput(ByVal CharacterID As String)
    L "ActivateInput " & CharacterID
End Sub
Private Sub Agent1_DeactivateInput(ByVal CharacterID As String)
    L "DeactivateInput " & CharacterID
End Sub
Private Sub Agent1_ActiveClientChange(ByVal CharacterID As String, ByVal Active As Boolean)
    L "ActiveClientChange " & CharacterID & " " & Active
End Sub
Private Sub Agent1_RequestStart(ByVal Request As Object)
    L "RequestStart id=" & Request.ID
End Sub
Private Sub Agent1_RequestComplete(ByVal Request As Object)
    L "RequestComplete id=" & Request.ID & " st=" & Request.Status
End Sub
Private Sub Agent1_Move(ByVal CharacterID As String, ByVal x As Integer, ByVal y As Integer, ByVal Cause As Integer)
    L "Move " & CharacterID & " " & x & "," & y & " cause=" & Cause
End Sub
Private Sub Agent1_DragStart(ByVal CharacterID As String, ByVal Button As Integer, ByVal Shift As Integer, ByVal x As Integer, ByVal y As Integer)
    L "DragStart " & CharacterID
End Sub
Private Sub Agent1_DragComplete(ByVal CharacterID As String, ByVal Button As Integer, ByVal Shift As Integer, ByVal x As Integer, ByVal y As Integer)
    L "DragComplete " & CharacterID
End Sub
Private Sub Agent1_ListenStart(ByVal CharacterID As String)
    L "ListenStart " & CharacterID
End Sub
Private Sub Agent1_ListenComplete(ByVal CharacterID As String, ByVal Cause As Integer)
    L "ListenComplete " & CharacterID & " cause=" & Cause
End Sub
Private Sub Agent1_HelpComplete(ByVal CharacterID As String, ByVal Name As String, ByVal Cause As Integer)
    L "HelpComplete " & CharacterID & " " & Name & " cause=" & Cause
End Sub
Private Sub Agent1_AgentPropertyChange()
    L "AgentPropertyChange"
End Sub
Private Sub Agent1_IdleStart(ByVal CharacterID As String)
    L "IdleStart " & CharacterID
End Sub
Private Sub Agent1_BalloonShow(ByVal CharacterID As String)
    L "BalloonShow " & CharacterID
End Sub
Private Sub Agent1_BalloonHide(ByVal CharacterID As String)
    L "BalloonHide " & CharacterID
End Sub
