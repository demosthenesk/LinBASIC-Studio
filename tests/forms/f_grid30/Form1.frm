VERSION 5.00
Object = "{A8B3B723-0B5A-101B-B22E-00AA0037B2FC}#1.0#0"; "GRID32.OCX"
Object = "{BE4F3AC8-AEC9-101A-947B-00DD010F7B46}#1.0#0"; "MSOUTL32.OCX"
Begin VB.Form Form1
   Caption         =   "Grid"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   6000
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Enabled         =   0   'False
      Interval        =   400
      Left            =   5400
      Top             =   2400
   End
   Begin MSGrid.Grid Grid1 
      Height          =   1815
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   3600
      _Version        =   65536
      _ExtentX        =   6350
      _ExtentY        =   3201
      _StockProps     =   77
      BackColor       =   16777215
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Rows            =   6
      Cols            =   4
   End
   Begin MSOutl.Outline Outline1 
      Height          =   1815
      Left            =   3840
      TabIndex        =   1
      Top             =   120
      Width           =   2000
      _Version        =   65536
      _ExtentX        =   3528
      _ExtentY        =   3201
      _StockProps     =   77
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
   Begin MSGrid.Grid Grid2 
      Height          =   735
      Left            =   120
      TabIndex        =   2
      Top             =   2040
      Width           =   1800
      _Version        =   65536
      _ExtentX        =   3175
      _ExtentY        =   1296
      _StockProps     =   77
      BackColor       =   16777215
      BeginProperty Font {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 30 oracle (DEV-30 f_grid30): the Grid (GRID32.OCX) and the Outline (MSOUTL32.OCX) at run time: cells, Clip,
' AddItem / RemoveItem, the sizes, the selection and its events; the items of the outline, their levels, Expand,
' FullPath, RemoveItem; then the keyboard (SendKeys). The form must stay the active window while it runs.
Private gStep As Integer

Private Function E() As String
    If Err.Number Then E = "err " & Err.Number & " " & Err.Description Else E = "ok"
    Err.Clear
End Function

Private Function GS() As String
    GS = "r" & Grid1.Row & "c" & Grid1.Col & " sel " & Grid1.SelStartRow & "," & Grid1.SelStartCol & "-" & Grid1.SelEndRow & "," & Grid1.SelEndCol & " top " & Grid1.TopRow & " left " & Grid1.LeftCol
End Function

Private Function OL() As String
    Dim i As Integer, s As String
    For i = 0 To Outline1.ListCount - 1
        s = s & "[" & Outline1.List(i) & " " & Outline1.Indent(i) & IIf(Outline1.Expand(i), "+", "-") & IIf(Outline1.HasSubItems(i), "s", "") & IIf(Outline1.IsItemVisible(i), "v", "") & "]"
    Next
    OL = Outline1.ListCount & " " & s & " idx " & Outline1.ListIndex
End Function

Private Sub Form_Load()
    Me.Show
    RunAll
    gStep = 0
    Timer1.Enabled = True
End Sub

Private Sub RunAll()
    Dim i As Integer, j As Integer, s As String
    On Error Resume Next
    L "== Grid"
    L "rows " & Grid1.Rows & " cols " & Grid1.Cols & " fixed " & Grid1.FixedRows & "," & Grid1.FixedCols & " " & GS()
    L "colwidth " & Grid1.ColWidth(0) & " " & Grid1.ColWidth(1) & " rowheight " & Grid1.RowHeight(0) & " " & Grid1.RowHeight(1) & " " & E()
    L "colpos " & Grid1.ColPos(0) & " " & Grid1.ColPos(1) & " " & Grid1.ColPos(2) & " rowpos " & Grid1.RowPos(0) & " " & Grid1.RowPos(1) & " " & E()
    L "align " & Grid1.ColAlignment(1) & " fixedalign " & Grid1.FixedAlignment(1) & " " & E()
    L "visible " & Grid1.RowIsVisible(1) & " " & Grid1.RowIsVisible(5) & " " & Grid1.ColIsVisible(3) & " " & E()
    For i = 0 To 5
        For j = 0 To 3
            Grid1.Row = i: Grid1.Col = j: Grid1.Text = "R" & i & "C" & j
        Next
    Next
    L "filled " & E() & " " & GS()
    Grid1.Row = 2: Grid1.Col = 1: L "text " & Grid1.Text & " " & GS()
    Grid1.SelStartRow = 1: Grid1.SelEndRow = 3: Grid1.SelStartCol = 1: Grid1.SelEndCol = 2: L "sel " & E() & " " & GS()
    s = Grid1.Clip: L "clip [" & Replace(Replace(s, vbTab, "|"), vbCr, "/") & "]"
    Grid1.Clip = "a" & vbTab & "b" & vbCr & "c": L "set clip " & E()
    L "after clip " & Cell(1, 1) & " " & Cell(1, 2) & " " & Cell(2, 1) & " " & Cell(2, 2) & " " & Cell(3, 1)
    L "cellselected " & Grid1.CellSelected
    Grid1.FillStyle = 1: Grid1.Text = "F": L "fill " & Cell(1, 1) & " " & Cell(2, 2) & " " & Cell(3, 2) & " " & Cell(4, 2)
    Grid1.FillStyle = 0
    Grid1.AddItem "x" & vbTab & "y" & vbTab & "z": L "additem " & E() & " rows " & Grid1.Rows & " " & Cell(6, 0) & Cell(6, 1) & Cell(6, 2) & Cell(6, 3)
    Grid1.AddItem "ins", 2: L "additem 2 " & E() & " rows " & Grid1.Rows & " " & Cell(2, 0) & " " & Cell(3, 0)
    Grid1.RemoveItem 2: L "removeitem " & E() & " rows " & Grid1.Rows & " " & Cell(2, 0)
    Grid1.RemoveItem 0: L "removeitem 0 " & E() & " rows " & Grid1.Rows
    Grid1.AddItem "bad", 20: L "additem 20 " & E()
    Grid1.ColWidth(1) = 1500: L "colwidth " & E() & " " & Grid1.ColWidth(1) & " colpos2 " & Grid1.ColPos(2)
    Grid1.RowHeight(1) = 600: L "rowheight " & E() & " " & Grid1.RowHeight(1) & " rowpos2 " & Grid1.RowPos(2)
    Grid1.ColAlignment(1) = 2: L "colalign " & E() & " " & Grid1.ColAlignment(1)
    Grid1.ColAlignment(1) = 3: L "colalign 3 " & E() & " " & Grid1.ColAlignment(1)
    Grid1.ColAlignment(9) = 1: L "colalign col 9 " & E()
    Grid1.TopRow = 3: L "toprow " & E() & " " & GS()
    Grid1.Rows = 3: L "rows 3 " & E() & " " & GS()
    Grid1.Cols = 2: L "cols 2 " & E() & " " & GS()
    Grid1.Row = 2: Grid1.Col = 1: Grid1.Text = "keep"
    Grid1.Rows = 4: L "rows 4 " & E() & " [" & Cell(2, 1) & "] [" & Cell(3, 1) & "]"
    L "picture " & TypeName(Grid1.Picture) & " " & E()
    L "== Outline"
    L OL()
    Outline1.AddItem "Root": Outline1.AddItem "A": Outline1.Indent(1) = 1: Outline1.AddItem "A1": Outline1.Indent(2) = 2
    Outline1.AddItem "B": Outline1.Indent(3) = 1: Outline1.AddItem "Root2"
    L "added " & E() & " " & OL()
    Outline1.Expand(0) = True: L "expand 0 " & E() & " " & OL()
    Outline1.Expand(1) = True: L "expand 1 " & E() & " " & OL()
    L "fullpath " & Outline1.FullPath(2) & " sep " & Outline1.PathSeparator
    Outline1.PathSeparator = "/": L "fullpath / " & Outline1.FullPath(2)
    Outline1.Indent(4) = 3: L "indent 3 " & E() & " " & Outline1.Indent(4)
    Outline1.Indent(0) = 0: L "indent 0 " & E() & " " & Outline1.Indent(0)
    Outline1.ListIndex = 2: L "listindex 2 " & E() & " text " & Outline1.Text & " " & OL()
    Outline1.ItemData(2) = 77: L "itemdata " & Outline1.ItemData(2)
    L "picturetype " & Outline1.PictureType(0) & Outline1.PictureType(1) & Outline1.PictureType(2) & Outline1.PictureType(3)
    Outline1.Expand(0) = False: L "collapse 0 " & E() & " " & OL()
    Outline1.ListIndex = 3: L "listindex 3 hidden " & E() & " " & OL()
    Outline1.Expand(0) = True
    Outline1.AddItem "C", 2: L "additem at 2 " & E() & " " & OL()
    Outline1.RemoveItem 1: L "removeitem 1 " & E() & " " & OL()
    Outline1.List(0) = "Top": L "list 0 " & E() & " " & Outline1.List(0)
    Outline1.AddItem "z", 99: L "additem 99 " & E()
End Sub

Private Function Cell(ByVal r As Integer, ByVal c As Integer) As String
    Dim r0 As Integer, c0 As Integer
    r0 = Grid1.Row: c0 = Grid1.Col
    Grid1.Row = r: Grid1.Col = c: Cell = Grid1.Text
    Grid1.Row = r0: Grid1.Col = c0
End Function

Private Sub Timer1_Timer()
    On Error Resume Next
    gStep = gStep + 1
    Select Case gStep
    Case 1
        L "== keyboard"
        Grid1.Row = 1: Grid1.Col = 1
        Grid1.SetFocus: L "grid SetFocus " & E() & " " & Screen.ActiveControl.Name & " " & GS()
        SendKeys "{RIGHT}"
    Case 2
        L "right -> " & GS()
        SendKeys "{DOWN}"
    Case 3
        L "down -> " & GS()
        SendKeys "+{RIGHT}"
    Case 4
        L "shift right -> " & GS()
        SendKeys "{TAB}"
    Case 5
        L "tab -> " & Screen.ActiveControl.Name & " " & OL()
        SendKeys "{DOWN}"
    Case 6
        L "down -> " & OL()
        SendKeys "{ENTER}"
    Case 7
        L "enter -> " & OL()
        SendKeys "{ENTER}"
    Case 8
        L "enter -> " & OL()
        SendKeys "{RIGHT}"
    Case 9
        L "right -> " & OL()
        SendKeys "{END}"
    Case 10
        L "end -> " & OL()
        L "== end"
        Timer1.Enabled = False
        Unload Me
    End Select
End Sub

Private Sub Form_Unload(Cancel As Integer)
    LogClose
End Sub

Private Sub Grid1_RowColChange(): L "  ev Grid1_RowColChange " & Grid1.Row & "," & Grid1.Col: End Sub
Private Sub Grid1_SelChange(): L "  ev Grid1_SelChange " & Grid1.SelStartRow & "," & Grid1.SelStartCol & "-" & Grid1.SelEndRow & "," & Grid1.SelEndCol: End Sub
Private Sub Grid1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev Grid1_KeyDown " & KeyCode & " " & Shift: End Sub
Private Sub Grid1_GotFocus(): L "  ev Grid1_GotFocus": End Sub
Private Sub Outline1_Click(): L "  ev Outline1_Click " & Outline1.ListIndex: End Sub
Private Sub Outline1_Expand(ListIndex As Integer): L "  ev Outline1_Expand " & ListIndex: End Sub
Private Sub Outline1_Collapse(ListIndex As Integer): L "  ev Outline1_Collapse " & ListIndex: End Sub
Private Sub Outline1_KeyDown(KeyCode As Integer, Shift As Integer): L "  ev Outline1_KeyDown " & KeyCode: End Sub
Private Sub Outline1_GotFocus(): L "  ev Outline1_GotFocus": End Sub
