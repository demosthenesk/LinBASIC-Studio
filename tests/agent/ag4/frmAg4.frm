VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg4
   Caption         =   "Ag4"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   20000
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
Attribute VB_Name = "frmAg4"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 17.3 oracle: what comes between an animation and a Speak (stopped / played to the end), the times
' of the Showing / Hiding / Moving animations, the hidden character and MoveTo, Stop of what runs
Dim G As Object, M As Object
Dim RQ(30) As Object, N As Integer, Phase As Integer
Dim T0 As Single

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag4.txt" For Append As #f
    Print #f, Format$(Int((Timer - T0) * 10 + 0.5) / 10, "0.0") & " " & s
    Close #f
End Sub

Private Function W(ByVal r As Object) As String
    Dim i As Integer
    For i = 1 To N
        If RQ(i) Is r Then W = "q" & i & " st=" & r.Status & " n=" & r.Number & " [" & r.Description & "]": Exit Function
    Next
    W = "q?"
End Function

Private Sub K(ByVal what As String, ByVal r As Object)
    N = N + 1
    Set RQ(N) = r
    L "q" & N & " " & what & " id=" & r.ID
End Sub

Private Sub Form_Load()
    Dim q As Object
    On Error Resume Next
    Kill App.Path & "\ag4.txt"
    On Error GoTo 0
    T0 = Timer
    Agent1.Characters.Load "Genie", "genie.acs"
    Agent1.Characters.Load "Merlin", "merlin.acs"
    Set G = Agent1.Characters("Genie")
    Set M = Agent1.Characters("Merlin")
    G.IdleOn = False: M.IdleOn = False
    G.SoundEffectsOn = False: M.SoundEffectsOn = False
    G.MoveTo 100, 300
    M.MoveTo 400, 300
    ' 1: Genie Read stopped while it plays, then Speak
    Set q = G.Show: K "G Show", q
    Set q = G.Play("Read"): K "G Play Read", q
    Set q = G.Speak("After the stopped read."): K "G Speak", q
    ' 2: Merlin Read to its end, then Speak; a hidden MoveTo while things are queued (not Show)
    Set q = M.Play("Read"): K "M Play Read hidden", q
    Set q = M.MoveTo(450, 320): K "M MoveTo hidden queued", q
    L "M after MoveTo L=" & M.Left & " T=" & M.Top
    Set q = M.Show: K "M Show", q
    Set q = M.Play("Read"): K "M Play Read", q
    Set q = M.Speak("After the whole read."): K "M Speak", q
    Set q = M.MoveTo(600, 300): K "M MoveTo", q
    Set q = M.Hide: K "M Hide", q
    Phase = 1
    tmr.Enabled = True
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    L "timeout"
    Fin
End Sub

Private Sub Fin()
    Dim i As Integer, s As String
    For i = 1 To N
        s = s & " " & RQ(i).Status
    Next
    L "fin statuses:" & s & " G Visible=" & G.Visible & " M Visible=" & M.Visible
    Agent1.Characters.Unload "Genie"
    Agent1.Characters.Unload "Merlin"
    L "done"
    Unload Me
End Sub

Private Sub Agent1_RequestStart(ByVal Request As Object)
    L "RequestStart " & W(Request)
    If Request Is RQ(2) Then G.Stop RQ(2): L "G Stop q2 -> st=" & RQ(2).Status
End Sub

Private Sub Agent1_RequestComplete(ByVal Request As Object)
    L "RequestComplete " & W(Request)
    If Request Is RQ(3) Then
        Dim q As Object
        Set q = G.Hide(True): K "G Hide fast", q
    End If
    If Request Is RQ(10) Then Fin
End Sub

Private Sub Agent1_BalloonShow(ByVal CharacterID As String)
    L "BalloonShow " & CharacterID
End Sub

Private Sub Agent1_BalloonHide(ByVal CharacterID As String)
    L "BalloonHide " & CharacterID
End Sub

Private Sub Agent1_Show(ByVal CharacterID As String, ByVal Cause As Integer)
    L "Show " & CharacterID & " " & Cause
End Sub

Private Sub Agent1_Hide(ByVal CharacterID As String, ByVal Cause As Integer)
    L "Hide " & CharacterID & " " & Cause
End Sub

Private Sub Agent1_Move(ByVal CharacterID As String, ByVal x As Integer, ByVal y As Integer, ByVal Cause As Integer)
    L "Move " & CharacterID & " " & x & " " & y & " " & Cause
End Sub
