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
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Private Sub Form_Load()
   Dim f As Integer: f = FreeFile
   Open App.Path & "\expected\f_nocap.txt" For Output As #f
   Load Form2
   Print #f, "cap=[" & Form2.Caption & "] dh=" & (Form2.Height - Form2.ScaleHeight) & " dw=" & (Form2.Width - Form2.ScaleWidth)
   Form2.Move 1500, 1500
   Form2.Show , Me
   Print #f, "shown dh=" & (Form2.Height - Form2.ScaleHeight) & " dw=" & (Form2.Width - Form2.ScaleWidth)
   Close #f
   Unload Form2
   Unload Me
End Sub
