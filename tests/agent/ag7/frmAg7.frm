VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg7
   Caption         =   "Ag7"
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
Attribute VB_Name = "frmAg7"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 17.6 oracle: voice input. Listen, the listening hot key, ListenStart / ListenComplete, Command from speech
' (UserInput: Voice, Confidence, alternatives), the grammar of Voice ([optional], (a | b)), SRStatus, SpeechInput.
' Driven from outside: step.txt (one command a line) and recorded phrases played into the audio input of the VM.
Dim M As Object, G As Object
Dim T0 As Single
Dim Busy As Boolean

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag7.txt" For Append As #f
    Print #f, Format$(Int((Timer - T0) * 10 + 0.5) / 10, "0.0") & " " & s
    Close #f
End Sub

Private Sub State(ByVal what As String)
    On Error Resume Next
    With Agent1.SpeechInput
        L what & ": SpeechInput Enabled=" & .Enabled & " Installed=" & .Installed & " Language=[" & .Language & "] HotKey=[" & .HotKey & "] Engine=[" & .Engine & "] ListeningTip=" & .ListeningTip
    End With
    If Err.Number Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
    L "  SRModeID=[" & M.SRModeID & "] SRStatus=" & M.SRStatus
    If Err.Number Then L "  err " & Err.Number & " " & Err.Description: Err.Clear
End Sub

Private Sub Form_Load()
    On Error Resume Next
    Kill App.Path & "\ag7.txt"
    Kill App.Path & "\step.txt"
    Err.Clear
    T0 = Timer
    Me.Move 0, 0
    Agent1.Characters.Load "Merlin", "merlin.acs"
    Set M = Agent1.Characters("Merlin")
    M.IdleOn = False
    M.MoveTo 400, 300, 0
    M.Show True
    M.Play "RestPose"
    With M.Commands
        .Caption = "Ag7 Commands"
        .Voice = "ag seven"
        .Add "Hello", "Say &hello", "say hello"
        .Add "First", "&First command", "first command"
        .Add "Color", "&Color", "(red | green | blue) color"
        .Add "Open", "&Open file", "[please] open file"
        .Add "Off", "Disabled", "disabled thing", False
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
    Dim w As String, v As String, r As Variant
    On Error Resume Next
    w = s: v = ""
    If InStr(s, " ") Then w = Left$(s, InStr(s, " ") - 1): v = Mid$(s, InStr(s, " ") + 1)
    L "step " & s
    Select Case w
    Case "state": State "state"
    Case "listen"
        r = M.Listen(v = "1")
        L "  Listen(" & (v = "1") & ") -> " & r & " " & TypeName(r)
    Case "glisten"
        r = G.Listen(v = "1")
        L "  G.Listen(" & (v = "1") & ") -> " & r & " " & TypeName(r)
    Case "show": M.Show True: M.Play "RestPose"
    Case "hide": M.Hide True
    Case "voice": M.Commands.Voice = v
    Case "genie"
        Agent1.Characters.Load "Genie", "genie.acs"
        Set G = Agent1.Characters("Genie")
        G.IdleOn = False
        G.MoveTo 700, 300, 0
        G.Show True
        G.Play "RestPose"
    Case "activate": M.Activate CInt(v)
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
    s = s & " Alt2=[" & UserInput.Alt2Name & "] Alt2Conf=" & UserInput.Alt2Confidence & " Alt2Voice=[" & UserInput.Alt2Voice & "]"
    If Err.Number Then s = s & " err " & Err.Number: Err.Clear
    L s
End Sub
Private Sub Agent1_ListenStart(ByVal CharacterID As String)
    L "ListenStart " & CharacterID
End Sub
Private Sub Agent1_ListenComplete(ByVal CharacterID As String, ByVal Cause As Integer)
    L "ListenComplete " & CharacterID & " cause=" & Cause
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
Private Sub Agent1_RequestStart(ByVal Request As Object)
    L "RequestStart id=" & Request.ID
End Sub
Private Sub Agent1_RequestComplete(ByVal Request As Object)
    L "RequestComplete id=" & Request.ID & " st=" & Request.Status
End Sub
Private Sub Agent1_BalloonShow(ByVal CharacterID As String)
    L "BalloonShow " & CharacterID
End Sub
Private Sub Agent1_BalloonHide(ByVal CharacterID As String)
    L "BalloonHide " & CharacterID
End Sub
Private Sub Agent1_AgentPropertyChange()
    L "AgentPropertyChange"
End Sub
Private Sub Agent1_ActiveClientChange(ByVal CharacterID As String, ByVal Active As Boolean)
    L "ActiveClientChange " & CharacterID & " " & Active
End Sub
