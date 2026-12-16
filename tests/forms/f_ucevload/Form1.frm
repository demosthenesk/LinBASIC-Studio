VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   Begin Project1.Ping Ping1 
      Height          =   600
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1200
      _ExtentX        =   2117
      _ExtentY        =   1058
   End
   Begin VB.TextBox Text1 
      Height          =   285
      Left            =   120
      TabIndex        =   1
      Text            =   "T1"
      Top             =   1000
      Width           =   1200
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Private Sub Lg(s As String)
   Dim f As Integer: f = FreeFile
   Open App.Path & "\expected\f_ucevload.txt" For Append As #f
   Print #f, s
   Close #f
End Sub
Private Sub Form_Initialize()
   Lg "Form_Initialize"
End Sub
Private Sub Form_Load()
   Lg "Form_Load"
   Ping1.Width = 1500
   Lg "after resize in Load"
   Dim c As New C1, r As C1
   On Error Resume Next
   Set r = c.B()
   Lg "SetF err=" & Err.Number & " log=" & c.Log & " rNothing=" & (r Is Nothing)
   Err.Clear: c.Log = ""
   Set r = c.D()
   Lg "SetP err=" & Err.Number & " log=" & c.Log & " rNothing=" & (r Is Nothing)
   On Error GoTo 0
   Unload Me
End Sub
Private Sub Ping1_Pinged(ByVal Where As String)
   On Error Resume Next
   Dim t As String
   t = Text1.Text
   Lg "Pinged " & Where & " text=" & t & " err=" & Err.Number
End Sub
