VERSION 5.00
Begin VB.Form frmMoverListBox 
   Caption         =   "Form1"
   ClientHeight    =   2400
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   2400
   ScaleWidth      =   6000
   Begin VB.ListBox lstAvailable 
      Height          =   1815
      Left            =   120
      TabIndex        =   1
      Top             =   360
      Width           =   2040
   End
   Begin VB.CommandButton cmdAdd 
      Caption         =   ">"
      Height          =   375
      Left            =   2280
      TabIndex        =   2
      Top             =   360
      Width           =   615
   End
   Begin VB.CommandButton cmdAddAll 
      Caption         =   ">>"
      Height          =   375
      Left            =   2280
      TabIndex        =   3
      Top             =   810
      Width           =   615
   End
   Begin VB.CommandButton cmdRemove 
      Caption         =   "<"
      Height          =   375
      Left            =   2280
      TabIndex        =   4
      Top             =   1260
      Width           =   615
   End
   Begin VB.CommandButton cmdRemoveAll 
      Caption         =   "<<"
      Height          =   375
      Left            =   2280
      TabIndex        =   5
      Top             =   1710
      Width           =   615
   End
   Begin VB.ListBox lstSelected 
      Height          =   1815
      Left            =   3015
      TabIndex        =   7
      Top             =   360
      Width           =   2040
   End
   Begin VB.CommandButton cmdUp 
      Height          =   435
      Left            =   5280
      Picture         =   "Mover ListBox.frx":0000
      Style           =   1  'Graphical
      TabIndex        =   8
      ToolTipText     =   "Move Up"
      Top             =   720
      Width           =   435
   End
   Begin VB.CommandButton cmdDown 
      Height          =   435
      Left            =   5280
      Picture         =   "Mover ListBox.frx":0102
      Style           =   1  'Graphical
      TabIndex        =   9
      ToolTipText     =   "Move Down"
      Top             =   1320
      Width           =   435
   End
   Begin VB.Label lblAvailable 
      Caption         =   "&Available:"
      Height          =   255
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2040
   End
   Begin VB.Label lblSelected 
      Caption         =   "&Selected:"
      Height          =   255
      Left            =   3015
      TabIndex        =   6
      Top             =   120
      Width           =   2040
   End
End
Attribute VB_Name = "frmMoverListBox"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' Two lists: the items of lstAvailable go to lstSelected and back; cmdUp / cmdDown change the order of lstSelected.

Private Sub MoveItem(ByVal src As ListBox, ByVal dst As ListBox)
    If src.ListIndex < 0 Then Exit Sub
    dst.AddItem src.List(src.ListIndex)
    src.RemoveItem src.ListIndex
End Sub

Private Sub MoveAll(ByVal src As ListBox, ByVal dst As ListBox)
    Do While src.ListCount > 0
        dst.AddItem src.List(0)
        src.RemoveItem 0
    Loop
End Sub

Private Sub cmdAdd_Click()
    MoveItem lstAvailable, lstSelected
End Sub

Private Sub cmdAddAll_Click()
    MoveAll lstAvailable, lstSelected
End Sub

Private Sub cmdRemove_Click()
    MoveItem lstSelected, lstAvailable
End Sub

Private Sub cmdRemoveAll_Click()
    MoveAll lstSelected, lstAvailable
End Sub

Private Sub lstAvailable_DblClick()
    cmdAdd_Click
End Sub

Private Sub lstSelected_DblClick()
    cmdRemove_Click
End Sub

Private Sub cmdUp_Click()
    Dim i As Integer, s As String
    i = lstSelected.ListIndex
    If i < 1 Then Exit Sub
    s = lstSelected.List(i)
    lstSelected.RemoveItem i
    lstSelected.AddItem s, i - 1
    lstSelected.ListIndex = i - 1
End Sub

Private Sub cmdDown_Click()
    Dim i As Integer, s As String
    i = lstSelected.ListIndex
    If i < 0 Or i >= lstSelected.ListCount - 1 Then Exit Sub
    s = lstSelected.List(i)
    lstSelected.RemoveItem i
    lstSelected.AddItem s, i + 1
    lstSelected.ListIndex = i + 1
End Sub
