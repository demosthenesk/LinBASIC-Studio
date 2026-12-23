VERSION 5.00
Object = "{22D6F304-B0F6-11D0-94AB-0080C74C7E95}#1.0#0"; "msdxm.ocx"
Object = "{6BF52A50-394A-11D3-B153-00C04F79FAA6}#1.0#0"; "wmp.dll"
Begin VB.Form Form1 
   Caption         =   "XMedia"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6600
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6600
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   1000
      Left            =   6000
      Top             =   3960
   End
   Begin MediaPlayerCtl.MediaPlayer MediaPlayer1 
      Height          =   1935
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   3015
      AutoStart       =   0   'False
      ShowControls    =   -1  'True
      Volume          =   -600
   End
   Begin WMPLibCtl.WindowsMediaPlayer WindowsMediaPlayer1 
      Height          =   1935
      Left            =   3360
      TabIndex        =   1
      Top             =   120
      Width           =   3015
      URL             =   ""
      rate            =   1
      balance         =   0
      currentPosition =   0
      defaultFrame    =   ""
      playCount       =   1
      autoStart       =   0   'False
      currentMarker   =   0
      invokeURLs      =   -1  'True
      baseURL         =   ""
      volume          =   50
      mute            =   0   'False
      uiMode          =   "full"
      stretchToFit    =   0   'False
      windowlessVideo =   0   'False
      enabled         =   -1  'True
      enableContextMenu=   -1  'True
      fullScreen      =   0   'False
      SAMIStyle       =   ""
      SAMILang        =   ""
      SAMIFilename    =   ""
      captioningID    =   ""
      enableErrorDialogs=   0   'False
      _cx             =   5318
      _cy             =   3413
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62 oracle: the Windows Media Player controls of the robot's projects - MediaPlayer (msdxm.ocx, WMP 6.4) and
' WindowsMediaPlayer (wmp.dll) - on Windows 7: properties of the .frm, members, the events (each kind once). out.txt
Private mStep As Integer, mSeen As String

Private Sub Out(ByVal s As String)
    If Err.Number Then s = s & " !E" & Err.Number: Err.Clear
    Print #1, s
End Sub
Private Sub Once(ByVal s As String)
    If InStr(mSeen, "|" & s & "|") = 0 Then mSeen = mSeen & "|" & s & "|": Out "  ev " & s
End Sub
Private Sub MediaPlayer1_PlayStateChange(ByVal OldState As Long, ByVal NewState As Long)
    Once "MP PlayStateChange " & NewState
End Sub
Private Sub MediaPlayer1_OpenStateChange(ByVal OldState As Long, ByVal NewState As Long)
    Once "MP OpenStateChange " & NewState
End Sub
Private Sub WindowsMediaPlayer1_PlayStateChange(ByVal NewState As Long)
    Once "WMP PlayStateChange " & NewState
End Sub
Private Sub WindowsMediaPlayer1_OpenStateChange(ByVal NewState As Long)
    Once "WMP OpenStateChange " & NewState
End Sub

Private Sub Form_Load()
    On Error Resume Next
    Open App.Path & "\out.txt" For Output As #1
    Out "load"
    Out "mp " & MediaPlayer1.AutoStart & " " & MediaPlayer1.ShowControls & " " & MediaPlayer1.Volume & " [" & MediaPlayer1.FileName & "] " & TypeName(MediaPlayer1.Object)
    Out "wmp " & WindowsMediaPlayer1.settings.autoStart & " " & WindowsMediaPlayer1.settings.volume & " " & WindowsMediaPlayer1.uiMode & " [" & WindowsMediaPlayer1.URL & "] " & TypeName(WindowsMediaPlayer1.Object) & " " & WindowsMediaPlayer1.playState
    MediaPlayer1.FileName = "C:\Windows\Media\chord.wav"
    WindowsMediaPlayer1.URL = "C:\Windows\Media\ding.wav"
    Out "set " & Mid$(MediaPlayer1.FileName, InStrRev(MediaPlayer1.FileName, "\") + 1) & " " & Mid$(WindowsMediaPlayer1.URL, InStrRev(WindowsMediaPlayer1.URL, "\") + 1)
    Me.Show
    Timer1.Enabled = True
End Sub

Private Sub Timer1_Timer()
    On Error Resume Next
    mStep = mStep + 1
    Select Case mStep
    Case 2
        Out "opened " & Format$(MediaPlayer1.Duration, "0.0") & " " & MediaPlayer1.PlayState & " " & WindowsMediaPlayer1.currentMedia.Name & " " & Format$(WindowsMediaPlayer1.currentMedia.duration, "0.0") & " " & WindowsMediaPlayer1.playState
        MediaPlayer1.Play
        WindowsMediaPlayer1.Controls.play
    Case 3
        Out "playing " & MediaPlayer1.PlayState & " " & WindowsMediaPlayer1.playState
        MediaPlayer1.Stop
        WindowsMediaPlayer1.Controls.stop
    Case 4
        Out "stopped " & MediaPlayer1.PlayState & " " & WindowsMediaPlayer1.playState & " " & MediaPlayer1.Left & " " & WindowsMediaPlayer1.Width
    Case 5
        Close #1
        Unload Me
    End Select
End Sub
