VERSION 2.00
Begin Form Form1 
   Caption         =   "VB2 style"
   FormName        =   "Form1"
   Height          =   3000
   Left            =   1000
   LinkTopic       =   "Form1"
   ScaleHeight     =   2595
   ScaleWidth      =   4380
   Top             =   1000
   Width           =   4500
   Begin CommandButton Command1 
      Caption         =   "Go"
      CtlName         =   "Command1"
      Height          =   495
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   1215
   End
   Begin Label Label1 
      Caption         =   "two"
      CtlName         =   "lblTwo"
      Height          =   495
      Left            =   1680
      TabIndex        =   1
      Top             =   240
      Width           =   1215
   End
End
Sub Form_Load ()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\t2out.txt" For Output As #f
    Print #f, "Caption="; Me.Caption; " Name="; Me.Name
    Print #f, "Command1="; Command1.Caption
    Close #f
    End
End Sub
