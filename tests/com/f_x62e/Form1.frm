VERSION 5.00
Object = "{E910F8E1-8996-4EE9-90F1-3E7C64FA9829}#1.1#0"; "vbaListView6.ocx"
Object = "{1C4D3904-8E59-437B-A010-B3CE69588807}#1.0#0"; "vbalColumnTreeView6.ocx"
Object = "{4A3A29A4-F2E3-11D3-B06C-00500427A693}#3.0#0"; "vbalDDFm6.ocx"
Begin VB.Form Form1 
   Caption         =   "X62e"
   ClientHeight    =   5400
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   7200
   LinkTopic       =   "Form1"
   ScaleHeight     =   5400
   ScaleWidth      =   7200
   StartUpPosition =   0  'Manual
   Begin vbalDropDownForm6.vbalDropDownClient ddcTop 
      Align           =   1  'Align Top
      Height          =   135
      Left            =   0
      Top             =   0
      Width           =   7200
      _ExtentX        =   12700
      _ExtentY        =   238
      Caption         =   "Drop"
   End
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   500
      Left            =   6600
      Top             =   4800
   End
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   120
      TabIndex        =   2
      Text            =   "Text1"
      Top             =   4800
      Width           =   1815
   End
   Begin vbalListViewLib6.vbalListViewCtl lvw 
      Height          =   2175
      Left            =   120
      TabIndex        =   0
      Top             =   240
      Width           =   3375
      _ExtentX        =   5953
      _ExtentY        =   3836
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      View            =   3
      FullRowSelect   =   -1  'True
      HideSelection   =   0   'False
   End
   Begin vbalCTreeViewLib6.vbalColumnTreeView tvw 
      Height          =   2175
      Left            =   3600
      TabIndex        =   1
      Top             =   240
      Width           =   3375
      _ExtentX        =   5953
      _ExtentY        =   3836
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin vbalDropDownForm6.vbalTitleBarModifier tbm 
      Left            =   2160
      Top             =   4800
      _ExtentX        =   1058
      _ExtentY        =   1058
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62b (62e) oracle: vbaListView6, vbalColumnTreeView6, vbalDDFm6. Command$: "<scenario> [seconds]"
Private mScen As String, mLeft As Integer

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Sub lvw_ItemClick(Item As vbalListViewLib6.cListItem)
    Out "  ev lvw_ItemClick " & Item.Text
End Sub

Private Sub lvw_ColumnClick(Column As vbalListViewLib6.cColumn)
    Out "  ev lvw_ColumnClick " & Column.Text
End Sub

Private Sub lvw_KeyDown(KeyCode As Integer, Shift As Integer)
    Out "  ev lvw_KeyDown " & KeyCode & " " & Shift
End Sub

Private Sub lvw_GotFocus()
    Out "  ev lvw_GotFocus"
End Sub

Private Sub tvw_Expand(node As vbalCTreeViewLib6.cCTreeViewNode)
    Out "  ev tvw_Expand " & node.Text
End Sub

Private Sub tvw_Collapse(node As vbalCTreeViewLib6.cCTreeViewNode)
    Out "  ev tvw_Collapse " & node.Text
End Sub

Private Sub tvw_NodeClick(node As vbalCTreeViewLib6.cCTreeViewNode)
    Out "  ev tvw_NodeClick " & node.Text
End Sub

Private Sub Timer1_Timer()
    mLeft = mLeft - 1
    If mLeft > 0 Then Exit Sub
    Timer1.Enabled = False
    On Error Resume Next
    Out "selected " & lvw.SelectedItem.Text & " " & Err.Number: Err.Clear
    Out "active " & Screen.ActiveControl.Name
    Close #1
    Unload Me
End Sub

Private Sub Form_Load()
    Dim a() As String, i As Long, n As Object, c As Object
    a = Split(Command$ & " ", " ")
    mScen = a(0): mLeft = Val(a(1)) * 2: If mLeft <= 0 Then mLeft = 10
    Open App.Path & "\out-" & mScen & ".txt" For Output As #1
    Out "scenario " & mScen
    On Error Resume Next
    lvw.Columns.Add , "NAME", "Name", , 1500
    lvw.Columns.Add , "SIZE", "Size", , 900
    Out "columns " & lvw.Columns.Count & " " & lvw.Columns(1).Text & " " & lvw.Columns("SIZE").Text & " " & Err.Number: Err.Clear
    For i = 1 To 5
        lvw.ListItems.Add , "K" & i, "Item " & i
        lvw.ListItems(i).SubItems(1).Caption = CStr(i * 10)
    Next
    Out "items " & lvw.ListItems.Count & " " & lvw.ListItems("K3").Text & " " & lvw.ListItems(2).SubItems(1).Caption & " " & lvw.ListItems.Exists("K9") & " " & Err.Number: Err.Clear
    lvw.ListItems.Remove "K5"
    Out "remove " & lvw.ListItems.Count & " view " & lvw.View & " " & (lvw.hwnd <> 0) & " " & TypeName(lvw.Object) & " " & Err.Number: Err.Clear
    Set n = tvw.Nodes.Add(, , "R", "Root")
    n.AddChildNode "C1", "Child 1"
    tvw.Nodes.Add n, 4, "C2", "Child 2"
    tvw.Columns.Add "COL1", "Column 1", , 1200
    Out "tree " & tvw.Nodes.Count & " " & tvw.NodeCount & " " & tvw.Nodes("C2").Text & " " & n.Children.Count & " " & tvw.Columns.Count & " " & Err.Number: Err.Clear
    n.Expanded = True
    Out "expanded " & n.Expanded & " " & Err.Number: Err.Clear
    n.Expanded = False
    Out "ddc " & TypeName(ddcTop.Object) & " [" & ddcTop.Caption & "] " & Err.Number: Err.Clear
    Out "tbm " & TypeName(tbm.Object) & " " & Err.Number: Err.Clear
    Me.Show
    DoEvents
    If mScen = "keys" Then lvw.SetFocus: Out "setfocus " & Err.Number: Err.Clear
    Timer1.Enabled = True
End Sub
