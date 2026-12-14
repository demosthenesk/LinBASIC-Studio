VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   3030
   ClientLeft      =   120
   ClientTop       =   450
   ClientWidth     =   4560
   LinkTopic       =   "Form1"
   ScaleHeight     =   3030
   ScaleWidth      =   4560
   StartUpPosition =   3  'Windows Default
   Tag             =   "1"
   Begin VB.CommandButton Command1 
      Caption         =   "Command1"
      Height          =   855
      Left            =   1200
      TabIndex        =   0
      Tag             =   "btn"
      Top             =   840
      Width           =   1935
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' The Tag of a form in its .frm (MR's TagTest: Me.Tag was empty), and the Tag of a form loaded again
Option Explicit
Private Sub Form_Load()
    Dim fo As Integer, iTag As Integer
    fo = FreeFile
    Open App.Path & "\expected\f_formtag.txt" For Output As #fo
    Print #fo, "Me.Tag [" & Me.Tag & "]"
    Print #fo, "Tag [" & Tag & "]"
    iTag = Me.Tag
    Print #fo, "iTag"; iTag + 1
    Print #fo, "Command1.Tag [" & Command1.Tag & "]"
    Print #fo, "Form2.Tag [" & Form2.Tag & "]"
    Form2.Tag = "changed"
    Print #fo, "Form2.Tag set [" & Form2.Tag & "]"
    Unload Form2
    Print #fo, "Form2.Tag again [" & Form2.Tag & "]"
    Unload Form2
    Print #fo, "Form3.Tag [" & Form3.Tag & "]"
    Unload Form3
    Me.Tag = "me"
    Print #fo, "Me.Tag set [" & Me.Tag & "]"
    Close #fo
    Unload Me
End Sub
