VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg15
   Caption         =   "Ag15"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   15000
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
Attribute VB_Name = "frmAg15"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 17.2 oracle: does Agent 2 (6.1, Windows 7) load a character of Agent 1.5 (an OLE storage .acs)?
Dim M As Object, RLast As Object

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag15.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub Form_Load()
    Dim r As Object, a As Variant, n As Long, s As String
    On Error Resume Next
    Kill App.Path & "\ag15.txt"
    Err.Clear
    Set r = Agent1.Characters.Load("M15", App.Path & "\merlin15.acs")
    L "Load -> " & Err.Number & " [" & Err.Description & "] " & TypeName(r)
    If Err.Number <> 0 Then L "done": Unload Me: Exit Sub
    Err.Clear
    Set M = Agent1.Characters("M15")
    L "Name=" & M.Name & " W=" & M.Width & " H=" & M.Height & " Ver=" & M.Version & " Lang=" & M.LanguageID
    L "GUID=" & M.GUID & " Speed=" & M.Speed & " Pitch=" & M.Pitch & " TTS=" & M.TTSModeID
    L "Balloon Enabled=" & M.Balloon.Enabled & " Lines=" & M.Balloon.NumberOfLines & " CPL=" & M.Balloon.CharsPerLine & " Font=" & M.Balloon.FontName & "/" & M.Balloon.FontSize
    L "Desc len=" & Len(M.Description) & " Extra len=" & Len(M.ExtraData)
    n = 0: s = ""
    For Each a In M.AnimationNames
        n = n + 1
        If n <= 6 Then s = s & a & ","
    Next
    L "AnimationNames n=" & n & " first=" & s
    If Err.Number <> 0 Then L "props err " & Err.Number & " [" & Err.Description & "]": Err.Clear
    M.IdleOn = False
    M.MoveTo 300, 200
    Set r = M.Show
    Set r = M.Play("Greet")
    Set r = M.Speak("Hello from Agent one point five.")
    Set RLast = M.Hide
    If Err.Number <> 0 Then L "queue err " & Err.Number & " [" & Err.Description & "]": Err.Clear
    tmr.Enabled = True
End Sub

Private Sub tmr_Timer()
    L "timeout"
    Fin
End Sub

Private Sub Fin()
    tmr.Enabled = False
    L "final Visible=" & M.Visible
    Agent1.Characters.Unload "M15"
    L "done"
    Unload Me
End Sub

Private Sub Agent1_RequestComplete(ByVal Request As Object)
    L "RequestComplete st=" & Request.Status & " n=" & Request.Number
    If Request Is RLast Then Fin
End Sub
