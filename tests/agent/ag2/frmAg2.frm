VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg2
   Caption         =   "Ag2"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   500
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
Attribute VB_Name = "frmAg2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 17.3 oracle: the queue of requests (all kept), Stop / Wait / Interrupt, bookmarks, Status while
' queued, Show/Hide twice, Left/Top/Width/Height, MoveTo speed 0, two characters, times in tenths of a second
Dim M As Object, G As Object, Q As Object
Dim RS(40) As Object, N As Integer
Dim T0 As Single, Phase As Integer, Ticks As Integer

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag2.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function T() As String
    T = Format$(Int((Timer - T0) * 10 + 0.5) / 10, "0.0")
End Function

Private Function RQ(ByVal r As Object) As String
    On Error Resume Next
    RQ = "id=" & r.ID & " st=" & r.Status & " n=" & r.Number
    If Err.Number <> 0 Then RQ = "err " & Err.Number
End Function

Private Sub Keep(ByVal what As String, ByVal r As Object)
    N = N + 1
    Set RS(N) = r
    L "q" & N & " " & what & " " & RQ(r)
End Sub

Private Function Which(ByVal r As Object) As String
    Dim i As Integer
    For i = 1 To N
        If RS(i) Is r Then Which = "q" & i: Exit Function
    Next
    Which = "q?"
End Function

Private Function St() As String
    Dim i As Integer, s As String
    For i = 1 To N
        s = s & " " & RS(i).Status
    Next
    St = s
End Function

Private Sub Form_Load()
    On Error Resume Next
    Kill App.Path & "\ag2.txt"
    On Error GoTo 0
    T0 = Timer
    Agent1.Characters.Load "Merlin", "merlin.acs"
    Agent1.Characters.Load "Genie", "genie.acs"
    Set M = Agent1.Characters("Merlin")
    Set G = Agent1.Characters("Genie")
    M.IdleOn = False: G.IdleOn = False
    M.SoundEffectsOn = False: G.SoundEffectsOn = False
    L "start Left=" & M.Left & " Top=" & M.Top
    M.Left = 100: M.Top = 150
    L "set Left=" & M.Left & " Top=" & M.Top
    M.Width = 64: L "Width 64 -> W=" & M.Width & " H=" & M.Height
    M.Width = 128: M.Height = 128
    G.MoveTo 400, 150, 0
    L "G MoveTo speed0 hidden L=" & G.Left & " T=" & G.Top
    Set Q = M.Show: Keep "Show", Q
    Set Q = M.Play("Greet"): Keep "Play Greet", Q
    Set Q = M.Speak("One \mrk=11\ two \mrk=22\ three."): Keep "Speak bm", Q
    Set Q = M.Play("Pleased"): Keep "Play Pleased", Q
    Set Q = M.Play("Surprised"): Keep "Play Surprised", Q
    Set Q = M.MoveTo(200, 150, 0): Keep "MoveTo 0", Q
    Set Q = M.Show: Keep "Show again", Q
    L "queued at " & T()
    Phase = 1
    tmr.Enabled = True
End Sub

Private Sub tmr_Timer()
    Ticks = Ticks + 1
    If Phase = 1 And Ticks = 1 Then
        L "t1 " & T() & " statuses:" & St()
        M.Stop RS(5)
        L "Stop q5 -> " & RQ(RS(5))
    End If
    If Ticks > 60 Then L "timeout " & T(): Fin
End Sub

Private Sub Phase2()
    Phase = 2
    L "phase2 " & T()
    Set Q = G.Show: Keep "G Show", Q
    Set Q = G.Play("Explain"): Keep "G Play Explain", Q
    Set Q = M.Wait(RS(N)): Keep "M Wait G", Q
    Set Q = M.Play("Wave"): Keep "M Play Wave", Q
    Set Q = G.Play("Read"): Keep "G Play Read", Q
    Set Q = G.Speak("Interrupt me."): Keep "G Speak", Q
    Set Q = M.Interrupt(RS(N - 1)): Keep "M Interrupt G", Q
    Set Q = M.Play("Think"): Keep "M Play Think", Q
    Set Q = G.Hide: Keep "G Hide", Q
    Set Q = M.Hide(True): Keep "M Hide fast", Q
    Set Q = M.Hide: Keep "M Hide again", Q
End Sub

Private Sub Fin()
    tmr.Enabled = False
    L "fin " & T() & " statuses:" & St()
    L "M Visible=" & M.Visible & " L=" & M.Left & " T=" & M.Top & " G Visible=" & G.Visible
    Agent1.Characters.Unload "Merlin"
    Agent1.Characters.Unload "Genie"
    L "done"
    Unload Me
End Sub

Private Sub Agent1_RequestStart(ByVal Request As Object)
    L T() & " RequestStart " & Which(Request) & " " & RQ(Request)
End Sub

Private Sub Agent1_RequestComplete(ByVal Request As Object)
    Dim w As String
    w = Which(Request)
    L T() & " RequestComplete " & w & " " & RQ(Request)
    If Phase = 1 And w = "q7" Then Phase2
    If Phase = 2 And w = "q18" Then Fin
End Sub

Private Sub Agent1_Bookmark(ByVal BookmarkID As Long)
    L T() & " Bookmark " & BookmarkID
End Sub

Private Sub Agent1_Show(ByVal CharacterID As String, ByVal Cause As Integer)
    L T() & " Show " & CharacterID & " " & Cause
End Sub

Private Sub Agent1_Hide(ByVal CharacterID As String, ByVal Cause As Integer)
    L T() & " Hide " & CharacterID & " " & Cause
End Sub

Private Sub Agent1_Move(ByVal CharacterID As String, ByVal x As Integer, ByVal y As Integer, ByVal Cause As Integer)
    L T() & " Move " & CharacterID & " " & x & " " & y & " " & Cause
End Sub

Private Sub Agent1_Size(ByVal CharacterID As String, ByVal Width As Integer, ByVal Height As Integer)
    L T() & " Size " & CharacterID & " " & Width & " " & Height
End Sub

Private Sub Agent1_BalloonShow(ByVal CharacterID As String)
    L T() & " BalloonShow " & CharacterID
End Sub

Private Sub Agent1_BalloonHide(ByVal CharacterID As String)
    L T() & " BalloonHide " & CharacterID
End Sub

Private Sub Agent1_ActivateInput(ByVal CharacterID As String)
    L T() & " ActivateInput " & CharacterID
End Sub

Private Sub Agent1_DeactivateInput(ByVal CharacterID As String)
    L T() & " DeactivateInput " & CharacterID
End Sub

Private Sub Agent1_ActiveClientChange(ByVal CharacterID As String, ByVal Active As Boolean)
    L T() & " ActiveClientChange " & CharacterID & " " & Active
End Sub
