VERSION 5.00
Begin VB.Form frmFilePicker 
   Caption         =   "Form1"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   6000
   Begin VB.TextBox txtFile 
      Height          =   315
      Left            =   120
      TabIndex        =   1
      Top             =   360
      Width           =   2655
   End
   Begin VB.FileListBox filFiles 
      Height          =   2430
      Left            =   120
      TabIndex        =   2
      Top             =   780
      Width           =   2655
   End
   Begin VB.DirListBox dirFolders 
      Height          =   2340
      Left            =   2940
      TabIndex        =   4
      Top             =   360
      Width           =   2895
   End
   Begin VB.DriveListBox drvDrives 
      Height          =   315
      Left            =   2940
      TabIndex        =   5
      Top             =   2820
      Width           =   2895
   End
   Begin VB.Label lblFile 
      Caption         =   "File &name:"
      Height          =   255
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2655
   End
   Begin VB.Label lblFolders 
      Caption         =   "&Folders:"
      Height          =   255
      Left            =   2940
      TabIndex        =   3
      Top             =   120
      Width           =   2895
   End
End
Attribute VB_Name = "frmFilePicker"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' A file name from a folder: the drive changes the folders, the folder the files, a file the name.

Private Sub drvDrives_Change()
    On Error Resume Next
    dirFolders.Path = drvDrives.Drive
End Sub

Private Sub dirFolders_Change()
    filFiles.Path = dirFolders.Path
End Sub

Private Sub filFiles_Click()
    txtFile.Text = filFiles.FileName
End Sub
