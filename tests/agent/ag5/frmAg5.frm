VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg5
   Caption         =   "Ag5"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   40000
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
Attribute VB_Name = "frmAg5"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 17.4 oracle: speech. The times of Speak, the bookmarks (\Mrk\ and SAPI 5 XML), the speed tag, a recorded
' .wav, Speak of a hidden character, two characters that speak at once, TTSModeID
Dim G As Object, M As Object
Dim RQ(40) As Object, N As Integer
Dim T0 As Single

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag5.txt" For Append As #f
    Print #f, Format$(Int((Timer - T0) * 10 + 0.5) / 10, "0.0") & " " & s
    Close #f
End Sub

Private Function W(ByVal r As Object) As String
    Dim i As Integer
    For i = 1 To N
        If RQ(i) Is r Then W = "q" & i & " st=" & r.Status & " n=" & r.Number: Exit Function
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
    Kill App.Path & "\ag5.txt"
    Err.Clear
    T0 = Timer
    Agent1.Characters.Load "Genie", "genie.acs"
    Agent1.Characters.Load "Merlin", "merlin.acs"
    Set G = Agent1.Characters("Genie")
    Set M = Agent1.Characters("Merlin")
    G.IdleOn = False: M.IdleOn = False
    L "TTS M=[" & M.TTSModeID & "] G=[" & G.TTSModeID & "]"
    G.TTSModeID = "Microsoft Lili - Chinese (China)": L "set Lili -> " & Err.Number & " G=[" & G.TTSModeID & "]": Err.Clear
    G.TTSModeID = "Microsoft Anna - English (United States)": L "set Anna -> " & Err.Number & " G=[" & G.TTSModeID & "]": Err.Clear
    G.TTSModeID = "{CA141FD0-AC7F-11D1-97A3-006008273000}": L "set guid -> " & Err.Number & " G=[" & G.TTSModeID & "]": Err.Clear
    G.TTSModeID = "Nobody": L "set Nobody -> " & Err.Number & " G=[" & G.TTSModeID & "]": Err.Clear
    Set q = G.Speak("Hidden genie speaks."): K "G Speak hidden", q
    M.MoveTo 300, 300
    G.MoveTo 600, 300
    Set q = M.Show(True): K "M Show fast", q
    Set q = M.Speak("One two three four five six seven eight nine ten."): K "M Speak ten", q
    Set q = M.Speak("Alpha \Mrk=11\ beta \Mrk=12\ gamma."): K "M Speak mrk", q
    Set q = M.Speak("Delta <bookmark mark=""21""/> epsilon <bookmark mark=""22""/> zeta."): K "M Speak xml", q
    Set q = M.Speak("\Spd=300\One two three four five six seven eight nine ten."): K "M Speak spd300", q
    Set q = M.Speak("Recorded.", App.Path & "\voice.wav"): K "M Speak wav", q
    Set q = M.Speak("Nofile.", App.Path & "\nofile.wav"): K "M Speak nofile", q
    Set q = M.Think("A short thought."): K "M Think", q
    Set q = G.Show(True): K "G Show fast", q
    Set q = G.Wait(RQ(N - 1)): K "G Wait M Think", q
    Set q = G.Speak("Genie and Merlin speak at the same time now."): K "G Speak both", q
    Set q = M.Speak("Merlin speaks while Genie speaks too."): K "M Speak both", q
    Set q = M.Hide(True): K "M Hide fast", q
    Set q = G.Hide(True): K "G Hide fast", q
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
    L "fin statuses:" & s
    Agent1.Characters.Unload "Genie"
    Agent1.Characters.Unload "Merlin"
    L "done"
    Unload Me
End Sub

Private Sub Agent1_RequestStart(ByVal Request As Object)
    L "RequestStart " & W(Request)
End Sub

Private Sub Agent1_RequestComplete(ByVal Request As Object)
    Dim d As String
    d = Replace(Replace(Request.Description, vbCr, "\r"), vbLf, "\n")
    L "RequestComplete " & W(Request) & " [" & d & "]"
    If W(Request) Like "q" & N & " *" Then Fin
End Sub

Private Sub Agent1_Bookmark(ByVal BookmarkID As Long)
    L "Bookmark " & BookmarkID
End Sub

Private Sub Agent1_BalloonShow(ByVal CharacterID As String)
    L "BalloonShow " & CharacterID
End Sub

Private Sub Agent1_BalloonHide(ByVal CharacterID As String)
    L "BalloonHide " & CharacterID
End Sub
