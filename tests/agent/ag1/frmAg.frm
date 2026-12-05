VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg
   Caption         =   "Ag1"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   30000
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
Attribute VB_Name = "frmAg"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim M As Object
Dim RLast As Object

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag1.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Function RQ(ByVal r As Object) As String
    On Error Resume Next
    RQ = "id=" & r.ID & " st=" & r.Status & " n=" & r.Number & " d=[" & r.Description & "]"
    If Err.Number <> 0 Then RQ = "err " & Err.Number
End Function

Private Sub Form_Load()
    Dim r As Object, a As Variant, n As Long, s As String
    On Error Resume Next
    Kill App.Path & "\ag1.txt"
    On Error GoTo 0
    L "load connected=" & Agent1.Connected & " name=" & Agent1.Name
    On Error Resume Next
    Set r = Agent1.Characters.Load("Merlin", "merlin.acs")
    L "Load -> " & Err.Number & " " & TypeName(r) & " " & RQ(r)
    Err.Clear
    Agent1.Characters.Load "Nobody", "nobody.acs"
    L "Load missing -> " & Err.Number & " [" & Err.Description & "]"
    Err.Clear
    Set r = Agent1.Characters("Ghost")
    L "Item missing -> " & Err.Number & " [" & Err.Description & "]"
    Err.Clear
    Agent1.Characters.Load "Merlin", "merlin.acs"
    L "Load again -> " & Err.Number & " [" & Err.Description & "]"
    Err.Clear
    Set M = Agent1.Characters("Merlin")
    L "TypeName(M)=" & TypeName(M) & " TypeName(Characters)=" & TypeName(Agent1.Characters)
    L "Name=" & M.Name & " Desc=[" & M.Description & "] Visible=" & M.Visible
    L "W=" & M.Width & " H=" & M.Height & " OW=" & M.OriginalWidth & " OH=" & M.OriginalHeight
    L "Speed=" & M.Speed & " Pitch=" & M.Pitch & " Lang=" & M.LanguageID & " Ver=" & M.Version
    L "GUID=" & M.GUID & " TTS=" & M.TTSModeID & " SR=" & M.SRModeID
    L "IdleOn=" & M.IdleOn & " Sound=" & M.SoundEffectsOn & " AutoPopup=" & M.AutoPopupMenu & " Active=" & M.Active
    L "Balloon Enabled=" & M.Balloon.Enabled & " Lines=" & M.Balloon.NumberOfLines & " CPL=" & M.Balloon.CharsPerLine & " Font=" & M.Balloon.FontName & "/" & M.Balloon.FontSize & " Style=" & M.Balloon.Style
    L "Commands Count=" & M.Commands.Count & " Caption=[" & M.Commands.Caption & "]"
    L "HelpFile=[" & M.HelpFile & "] ExtraData=[" & M.ExtraData & "] HasOther=" & M.HasOtherClients
    n = 0: s = ""
    For Each a In M.AnimationNames
        n = n + 1
        If n <= 8 Then s = s & a & ","
    Next
    L "AnimationNames n=" & n & " first=" & s
    If Err.Number <> 0 Then L "props err " & Err.Number & " [" & Err.Description & "]": Err.Clear
    M.IdleOn = False
    M.Commands.Caption = "Ag1"
    M.Commands.Add "Hello", "Say &hello", "hello"
    M.Commands.Add "Bye", "Say &bye", "bye"
    L "Commands Count=" & M.Commands.Count & " Hello.Caption=" & M.Commands("Hello").Caption & " Voice=" & M.Commands("Hello").Voice
    M.MoveTo 300, 200
    L "after MoveTo hidden L=" & M.Left & " T=" & M.Top
    Set r = M.Show: L "Show -> " & RQ(r)
    Set r = M.Play("Greet"): L "Play -> " & RQ(r)
    Set r = M.Play("NoSuchAnim"): L "Play bad -> " & Err.Number & " " & RQ(r): Err.Clear
    Set r = M.Speak("Hello from VB6."): L "Speak -> " & RQ(r)
    Set r = M.Think("Hmm..."): L "Think -> " & RQ(r)
    Set r = M.MoveTo(500, 250): L "MoveTo -> " & RQ(r)
    Set r = M.GestureAt(0, 0): L "GestureAt -> " & RQ(r)
    Set RLast = M.Hide: L "Hide -> " & RQ(RLast)
    If Err.Number <> 0 Then L "queue err " & Err.Number & " [" & Err.Description & "]": Err.Clear
    tmr.Enabled = True
    L "end load"
End Sub

Private Sub tmr_Timer()
    L "timeout"
    Finish
End Sub

Private Sub Finish()
    Dim r As Object
    On Error Resume Next
    tmr.Enabled = False
    L "final Visible=" & M.Visible & " L=" & M.Left & " T=" & M.Top & " last=" & RQ(RLast)
    Agent1.Characters.Unload "Merlin"
    L "Unload -> " & Err.Number
    Err.Clear
    Set r = Agent1.Characters("Merlin")
    L "Item after unload -> " & Err.Number
    L "done"
    Unload Me
End Sub

Private Sub Agent1_RequestStart(ByVal Request As Object)
    L "ev RequestStart " & RQ(Request)
End Sub

Private Sub Agent1_RequestComplete(ByVal Request As Object)
    L "ev RequestComplete " & RQ(Request)
    If Request Is RLast Then Finish
End Sub

Private Sub Agent1_Show(ByVal CharacterID As String, ByVal Cause As Integer)
    L "ev Show " & CharacterID & " " & Cause
End Sub

Private Sub Agent1_Hide(ByVal CharacterID As String, ByVal Cause As Integer)
    L "ev Hide " & CharacterID & " " & Cause
End Sub

Private Sub Agent1_Move(ByVal CharacterID As String, ByVal x As Integer, ByVal y As Integer, ByVal Cause As Integer)
    L "ev Move " & CharacterID & " " & x & " " & y & " " & Cause
End Sub

Private Sub Agent1_Size(ByVal CharacterID As String, ByVal Width As Integer, ByVal Height As Integer)
    L "ev Size " & CharacterID & " " & Width & " " & Height
End Sub

Private Sub Agent1_BalloonShow(ByVal CharacterID As String)
    L "ev BalloonShow " & CharacterID
End Sub

Private Sub Agent1_BalloonHide(ByVal CharacterID As String)
    L "ev BalloonHide " & CharacterID
End Sub

Private Sub Agent1_ActivateInput(ByVal CharacterID As String)
    L "ev ActivateInput " & CharacterID
End Sub

Private Sub Agent1_DeactivateInput(ByVal CharacterID As String)
    L "ev DeactivateInput " & CharacterID
End Sub

Private Sub Agent1_IdleStart(ByVal CharacterID As String)
    L "ev IdleStart " & CharacterID
End Sub

Private Sub Agent1_IdleComplete(ByVal CharacterID As String)
    L "ev IdleComplete " & CharacterID
End Sub

Private Sub Agent1_Bookmark(ByVal BookmarkID As Long)
    L "ev Bookmark " & BookmarkID
End Sub

Private Sub Agent1_ActiveClientChange(ByVal CharacterID As String, ByVal Active As Boolean)
    L "ev ActiveClientChange " & CharacterID & " " & Active
End Sub
