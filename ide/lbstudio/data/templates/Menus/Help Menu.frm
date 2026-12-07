VERSION 5.00
Begin VB.Form frmHelpMenu 
   Caption         =   "Form1"
   ClientHeight    =   3195
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4680
   LinkTopic       =   "Form1"
   ScaleHeight     =   3195
   ScaleWidth      =   4680
   Begin VB.Menu mnuHelp 
      Caption         =   "&Help"
      Begin VB.Menu mnuHelpContents 
         Caption         =   "&Contents"
         Shortcut        =   {F1}
      End
      Begin VB.Menu mnuHelpSearch 
         Caption         =   "&Search..."
      End
      Begin VB.Menu mnuHelpSep1 
         Caption         =   "-"
      End
      Begin VB.Menu mnuHelpAbout 
         Caption         =   "&About..."
      End
   End
End
Attribute VB_Name = "frmHelpMenu"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Private Sub mnuHelpContents_Click()
    ' Help > Contents: open the help of the program here (App.HelpFile)
End Sub

Private Sub mnuHelpSearch_Click()
    ' Help > Search...
End Sub

Private Sub mnuHelpAbout_Click()
    MsgBox App.Title & " " & App.Major & "." & App.Minor & "." & App.Revision, vbInformation, "About " & App.Title
End Sub
