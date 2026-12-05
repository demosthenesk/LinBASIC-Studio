VERSION 5.00
Begin VB.Form Form1
   Caption         =   "rd40"
   ClientHeight    =   3000
   ClientWidth     =   3000
   Begin VB.CheckBox chk
      Caption         =   "k"
      Height          =   255
      Left            =   2100
      Top             =   2400
      Value           =   1  'Checked
      Width           =   800
   End
   Begin VB.Frame fra
      Caption         =   "f"
      Height          =   1275
      Left            =   60
      Top             =   60
      Width           =   2000
      Begin VB.OptionButton optA
         Caption         =   "a"
         Height          =   255
         Left            =   100
         Top             =   300
         Width           =   1000
      End
      Begin VB.OptionButton optB
         Caption         =   "b"
         Height          =   255
         Left            =   100
         Top             =   600
         Value           =   -1  'True
         Width           =   1000
      End
   End
   Begin VB.OptionButton optC
      Caption         =   "c"
      Height          =   255
      Left            =   100
      Top             =   2000
      Value           =   -1  'True
      Width           =   1000
   End
   Begin VB.OptionButton optD
      Caption         =   "d"
      Height          =   255
      Left            =   100
      Top             =   2300
      Width           =   1000
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' Phase 20: the Value of OptionButtons and a CheckBox of the .frm in Form_Load (the DX8 SDK AudTut2)
Private Sub Form_Load()
    Dim fo As Integer
    fo = FreeFile
    Open App.Path & "\expected\f_optval.txt" For Output As #fo
    Print #fo, "load", optA.Value, optB.Value, optC.Value, optD.Value, chk.Value
    optD.Value = True
    Print #fo, "set d", optA.Value, optB.Value, optC.Value, optD.Value
    optA.Value = True
    Print #fo, "set a", optA.Value, optB.Value, optC.Value, optD.Value
    Close #fo
    End
End Sub
