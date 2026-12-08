VERSION 5.00
Begin VB.Form frmTip 
   BorderStyle     =   3  'Fixed Dialog
   Caption         =   "Tip of the Day"
   ClientHeight    =   3285
   ClientLeft      =   2370
   ClientTop       =   2400
   ClientWidth     =   5415
   LinkTopic       =   "Form1"
   MaxButton       =   0   'False
   MinButton       =   0   'False
   ScaleHeight     =   3285
   ScaleWidth      =   5415
   ShowInTaskbar   =   0   'False
   StartUpPosition =   2  'CenterScreen
   Begin VB.CheckBox chkShowAtStartup 
      Caption         =   "&Show Tips at Startup"
      Height          =   315
      Left            =   120
      TabIndex        =   3
      Top             =   2940
      Width           =   2655
   End
   Begin VB.PictureBox picTip 
      BackColor       =   &H80000005&
      Height          =   2715
      Left            =   120
      ScaleHeight     =   2655
      ScaleWidth      =   3675
      TabIndex        =   0
      Top             =   120
      Width           =   3735
      Begin VB.Label lblHeading 
         BackStyle       =   0  'Transparent
         Caption         =   "Did you know..."
         Height          =   255
         Left            =   180
         TabIndex        =   4
         Top             =   180
         Width           =   3255
      End
      Begin VB.Label lblTipText 
         BackStyle       =   0  'Transparent
         Height          =   1935
         Left            =   180
         TabIndex        =   5
         Top             =   540
         Width           =   3255
      End
   End
   Begin VB.CommandButton cmdOK 
      Caption         =   "OK"
      Cancel          =   -1  'True
      Default         =   -1  'True
      Height          =   375
      Left            =   4080
      TabIndex        =   1
      Top             =   120
      Width           =   1215
   End
   Begin VB.CommandButton cmdNextTip 
      Caption         =   "&Next Tip"
      Height          =   375
      Left            =   4080
      TabIndex        =   2
      Top             =   600
      Width           =   1215
   End
End
Attribute VB_Name = "frmTip"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' Tips from TIPOFDAY.TXT next to the program (one a line), or the ones below. "Show Tips at Startup" is kept with
' SaveSetting; the program shows the form when ShowTipsAtStartup says so.

Private Tips As New Collection
Private CurrentTip As Long

Public Function ShowTipsAtStartup() As Boolean
    ShowTipsAtStartup = GetSetting(App.Title, "Options", "Show Tips at Startup", "1") = "1"
End Function

Private Sub LoadTips()
    Dim f As Integer, s As String, file As String
    file = App.Path & "\TIPOFDAY.TXT"
    On Error GoTo NoFile
    If Len(Dir$(file)) > 0 Then
        f = FreeFile
        Open file For Input As #f
        Do While Not EOF(f)
            Line Input #f, s
            If Len(Trim$(s)) > 0 Then Tips.Add s
        Loop
        Close #f
    End If
NoFile:
    If Tips.Count = 0 Then
        Tips.Add "Press F1 on a keyword of the code for its help."
        Tips.Add "Ctrl+Space completes the word you are typing."
        Tips.Add "F8 runs the program one line at a time."
    End If
End Sub

Private Sub DoNextTip()
    CurrentTip = CurrentTip + 1
    If CurrentTip > Tips.Count Then CurrentTip = 1
    lblTipText.Caption = Tips(CurrentTip)
End Sub

Private Sub Form_Load()
    LoadTips
    chkShowAtStartup.Value = IIf(ShowTipsAtStartup(), vbChecked, vbUnchecked)
    Randomize
    CurrentTip = Int(Rnd * Tips.Count)
    DoNextTip
End Sub

Private Sub cmdNextTip_Click()
    DoNextTip
End Sub

Private Sub cmdOK_Click()
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    SaveSetting App.Title, "Options", "Show Tips at Startup", IIf(chkShowAtStartup.Value = vbChecked, "1", "0")
End Sub
