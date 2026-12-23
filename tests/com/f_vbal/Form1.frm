VERSION 5.00
Object = "{396F7AC0-A0DD-11D3-93EC-00C0DFE7442A}#1.0#0"; "vbalIml6.ocx"
Object = "{DE8CE233-DD83-481D-844C-C07B96589D3A}#1.1#0"; "vbalSGrid6.ocx"
Begin VB.Form Form1 
   Caption         =   "XVbal"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6600
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6600
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   500
      Left            =   6000
      Top             =   3960
   End
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   3480
      TabIndex        =   1
      Text            =   "Text1"
      Top             =   3960
      Width           =   1815
   End
   Begin vbAcceleratorSGrid6.vbalGrid vbalGrid1 
      Height          =   3615
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   6255
      _ExtentX        =   11033
      _ExtentY        =   6376
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      GridLines       =   -1  'True
   End
   Begin vbalIml6.vbalImageList vbalImageList1 
      Left            =   5400
      Top             =   3960
      _ExtentX        =   953
      _ExtentY        =   953
      IconSizeX       =   24
      IconSizeY       =   24
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 62 oracle: vbAccelerator's ImageList (vbalIml6.ocx) and S-Grid (vbalSGrid6.ocx), the .ocx of the robot's
' projects - properties of the .frm, members, events, the keyboard. out.txt
Private mStep As Integer

Private Sub Out(ByVal s As String)
    If Err.Number Then s = s & " !E" & Err.Number: Err.Clear
    Print #1, s
End Sub

Private Sub vbalGrid1_SelectionChange(ByVal lRow As Long, ByVal lCol As Long)
    Out "  ev SelectionChange " & lRow & " " & lCol
End Sub
Private Sub vbalGrid1_ColumnClick(ByVal lCol As Long)
    Out "  ev ColumnClick " & lCol
End Sub
Private Sub vbalGrid1_KeyDown(KeyCode As Integer, Shift As Integer, bDoDefault As Boolean)
    Out "  ev KeyDown " & KeyCode & " " & Shift & " " & bDoDefault
End Sub
Private Sub vbalGrid1_GotFocus()
    Out "  ev Grid GotFocus"
End Sub
Private Sub vbalGrid1_LostFocus()
    Out "  ev Grid LostFocus"
End Sub

Private Sub Form_Load()
    Dim i As Long
    On Error Resume Next
    Open App.Path & "\out.txt" For Output As #1
    Out "load"
    Out "iml " & vbalImageList1.IconSizeX & " " & vbalImageList1.IconSizeY & " " & vbalImageList1.ImageCount & " " & TypeName(vbalImageList1) & " " & TypeName(vbalImageList1.Object)
    i = vbalImageList1.AddFromFile(App.Path & "\pic.bmp", 0, "k1")
    Out "add " & i & " " & vbalImageList1.ImageCount
    vbalImageList1.AddFromFile App.Path & "\pic.bmp", 0, "k2"
    Out "keys " & vbalImageList1.ImageCount & " " & vbalImageList1.KeyExists("k1") & " " & vbalImageList1.KeyExists("zz") & " " & vbalImageList1.ItemIndex("k2") & " " & vbalImageList1.ItemKey(1) & " " & (vbalImageList1.hIml <> 0)
    Out "pic " & TypeName(vbalImageList1.ItemPicture("k1"))
    vbalImageList1.RemoveImage "k1"
    Out "removed " & vbalImageList1.ImageCount & " " & vbalImageList1.ItemKey(1)
    Out "iml ext " & vbalImageList1.Name & " " & vbalImageList1.Tag
    Out "grid " & vbalGrid1.Rows & " " & vbalGrid1.Columns & " " & vbalGrid1.GridLines & " " & vbalGrid1.Font.Name & " " & vbalGrid1.Header & " " & TypeName(vbalGrid1.Object) & " " & (vbalGrid1.hwnd <> 0)
    vbalGrid1.AddColumn "c1", "Name", , , 1500
    vbalGrid1.AddColumn "c2", "Value", , , 1200
    vbalGrid1.AddColumn "c3", "Extra"
    Out "cols " & vbalGrid1.Columns & " " & vbalGrid1.ColumnHeader("c2") & " " & vbalGrid1.ColumnIndex("c3") & " " & vbalGrid1.ColumnKey(1)
    vbalGrid1.Rows = 4
    For i = 1 To 4
        vbalGrid1.CellText(i, 1) = "row" & i
        vbalGrid1.CellText(i, 2) = i * 10
    Next
    Out "rows " & vbalGrid1.Rows & " " & vbalGrid1.CellText(2, 1) & " " & vbalGrid1.CellText(3, 2) & " " & TypeName(vbalGrid1.CellText(3, 2))
    vbalGrid1.SelectedRow = 2
    vbalGrid1.SelectedCol = 1
    Out "sel " & vbalGrid1.SelectedRow & " " & vbalGrid1.SelectedCol
    vbalGrid1.AddRow
    Out "addrow " & vbalGrid1.Rows
    vbalGrid1.RemoveColumn "c3"
    Out "remcol " & vbalGrid1.Columns
    vbalGrid1.Move 120, 120, 6255, 3615
    Out "ext " & vbalGrid1.Left & " " & vbalGrid1.Top & " " & vbalGrid1.Width & " " & vbalGrid1.Height & " " & vbalGrid1.TabIndex
    Me.Show
    vbalGrid1.SetFocus
    Timer1.Enabled = True
End Sub

Private Sub Timer1_Timer()
    On Error Resume Next
    mStep = mStep + 1
    Select Case mStep
    Case 1
        Out "active " & Me.ActiveControl.Name
        SendKeys "{DOWN}", True
    Case 2
        Out "after down " & vbalGrid1.SelectedRow & " " & vbalGrid1.SelectedCol
        SendKeys "{TAB}", True
    Case 3
        Out "after tab " & Me.ActiveControl.Name
    Case 4
        Out "end " & vbalGrid1.Rows
        Close #1
        Unload Me
    End Select
End Sub
