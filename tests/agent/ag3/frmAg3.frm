VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmAg3
   Caption         =   "Ag3"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   Begin VB.Timer tmr
      Enabled         =   0   'False
      Interval        =   4000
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
Attribute VB_Name = "frmAg3"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 17.3 oracle: the errors (Number, Description, Source) of the Agent control and its objects
Dim M As Object, RQ1 As Object, RQ2 As Object, RQ3 As Object

Private Sub L(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\ag3.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Private Sub E(ByVal what As String)
    Dim d As String
    d = Replace(Replace(Err.Description, vbCr, "\r"), vbLf, "\n")
    L what & " -> " & Err.Number & " [" & d & "] src=" & Err.Source
    Err.Clear
End Sub

Private Sub Form_Load()
    Dim r As Object, v As Variant, f As Integer
    On Error Resume Next
    Kill App.Path & "\ag3.txt"
    Err.Clear
    f = FreeFile
    Open App.Path & "\notachar.acs" For Output As #f
    Print #f, "this is not a character"
    Close #f
    Agent1.Characters.Load "X", App.Path & "\notachar.acs": E "Load text file"
    Agent1.Characters.Load "Y", "nobody.acs": E "Load missing"
    Agent1.Characters.Load "Merlin", "merlin.acs": E "Load"
    Agent1.Characters.Load "merlin", "merlin.acs": E "Load again lower"
    Agent1.Characters.Load "M2", "merlin.acs": E "Load same file other id"
    Agent1.Characters.Unload "M2": E "Unload M2"
    Agent1.Characters.Unload "Nobody": E "Unload not loaded"
    Set r = Agent1.Characters("Nobody"): E "Item not loaded"
    Set r = Agent1.Characters.Character("Nobody"): E "Character not loaded"
    Set M = Agent1.Characters("MERLIN"): E "Item upper"
    L "Name=" & M.Name
    Set r = M.Play("NoSuch"): E "Play bad"
    Set r = M.Play(""): E "Play empty"
    Set r = M.Play("greet"): E "Play lower"
    M.Stop
    Set r = M.Get("Animation", "Greet"): E "Get animation"
    Set r = M.Get("State", "Showing"): E "Get state"
    Set r = M.Get("Wave", "x"): E "Get wave"
    Set r = M.Get("Bogus", "x"): E "Get bogus"
    Set r = M.Wait(Nothing): E "Wait Nothing"
    Set r = M.Interrupt(Nothing): E "Interrupt Nothing"
    M.Stop Nothing: E "Stop Nothing"
    M.StopAll "Bogus": E "StopAll Bogus"
    M.StopAll "Play,Move": E "StopAll Play,Move"
    M.Width = 0: E "Width 0"
    M.Width = -5: E "Width -5"
    M.Width = 128
    M.Height = 32767: E "Height 32767"
    M.Height = 128
    M.Balloon.FontSize = 0: E "Balloon.FontSize 0"
    M.Balloon.FontName = "": E "Balloon.FontName empty"
    v = M.Balloon.Style: E "Balloon.Style get"
    M.Balloon.Style = 0: E "Balloon.Style 0"
    M.Balloon.Visible = True: E "Balloon.Visible True (hidden char)"
    M.Commands.Add "A", "Cmd A": E "Commands.Add"
    M.Commands.Add "A", "Cmd A2": E "Commands.Add dup"
    M.Commands.Remove "Zz": E "Commands.Remove missing"
    v = M.Commands("Zz").Caption: E "Commands item missing"
    M.Commands.Insert "B", "Zz", True, "Cmd B": E "Commands.Insert ref missing"
    L "Commands.Count=" & M.Commands.Count
    v = M.Activate(5): E "Activate 5"
    v = M.Activate(2): E "Activate 2 (hidden) =" & v
    M.TTSModeID = "{00000000-0000-0000-0000-000000000000}": E "TTSModeID bogus"
    M.LanguageID = 12345: E "LanguageID 12345"
    v = M.Listen(True): E "Listen True =" & v
    M.Speed = 10: E "Speed let"
    M.Name = "": E "Name empty"
    L "Name now=[" & M.Name & "]"
    M.Name = "Merlin"
    Set r = M.MoveTo(-30000, -30000): E "MoveTo far"
    L "after far L=" & M.Left & " T=" & M.Top
    M.Left = 50: M.Top = 50
    Set r = M.GestureAt(5, 5): E "GestureAt hidden"
    Set r = M.Speak(""): E "Speak empty"
    Set r = M.Speak(): E "Speak no args"
    Set r = M.Speak("hi", "nofile.wav"): E "Speak missing wav"
    Set RQ1 = M.Show
    Set RQ2 = M.Play("NoSuchAgain"): E "Play bad visible"
    Set RQ2 = M.Speak("A test of the request objects.")
    Set RQ3 = M.Play("Wave")
    M.Stop RQ3
    L "RQ3 after Stop " & RQ3.Status & " " & RQ3.Number & " [" & RQ3.Description & "]"
    Set r = M.Hide
    v = Agent1.Connected: E "Connected=" & v
    Agent1.Connected = False: E "Connected False"
    v = Agent1.Suspended: E "Suspended=" & v
    v = Agent1.RaiseRequestErrors: E "RaiseRequestErrors=" & v
    v = Agent1.AudioOutput.Enabled: E "AudioOutput.Enabled=" & v
    v = Agent1.AudioOutput.SoundEffects: E "AudioOutput.SoundEffects=" & v
    v = Agent1.SpeechInput.Enabled: E "SpeechInput.Enabled=" & v
    v = Agent1.PropertySheet.Visible: E "PropertySheet.Visible=" & v
    v = Agent1.CommandsWindow.Visible: E "CommandsWindow.Visible=" & v
    v = Agent1.Characters.Count: E "Characters.Count"
    tmr.Enabled = True
End Sub

Private Sub tmr_Timer()
    Dim v As Variant
    On Error Resume Next
    tmr.Enabled = False
    L "RQ1 " & RQ1.Status & " " & RQ1.Number & " [" & RQ1.Description & "]"
    L "RQ2 " & RQ2.Status & " " & RQ2.Number & " [" & RQ2.Description & "]"
    L "RQ3 " & RQ3.Status & " " & RQ3.Number & " [" & RQ3.Description & "]"
    Agent1.Characters.Unload "Merlin": E "Unload"
    v = M.Name: E "M.Name after Unload"
    L "done"
    Unload Me
End Sub

Private Sub Agent1_RequestComplete(ByVal Request As Object)
    L "RequestComplete st=" & Request.Status & " n=" & Request.Number & " [" & Request.Description & "]"
End Sub
