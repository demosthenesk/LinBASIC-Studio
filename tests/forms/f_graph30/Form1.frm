VERSION 5.00
Object = "{0842D103-1E19-101B-9AAF-1A1626551E7C}#1.0#0"; "GRAPH32.OCX"
Begin VB.Form Form1
   Caption         =   "Graph"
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
   Begin GraphLib.Graph Graph1 
      Height          =   2775
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   4800
      _Version        =   65536
      _ExtentX        =   8467
      _ExtentY        =   4895
      _StockProps     =   96
      BorderStyle     =   1
      RandomData      =   1
      ColorData       =   0
      ExtraData       =   0
      ExtraData[]     =   0
      FontFamily      =   4
      FontSize        =   4
      FontSize[0]     =   200
      FontSize[1]     =   150
      FontSize[2]     =   100
      FontSize[3]     =   100
      FontStyle       =   4
      GraphData       =   0
      GraphData[]     =   0
      LabelText       =   0
      LegendText      =   0
      PatternData     =   0
      SymbolData      =   0
      XPosData        =   0
      XPosData[]      =   0
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 30 oracle (DEV-30 f_graph30): the Graph (GRAPH32.OCX) at run time: the data (ThisSet / ThisPoint / AutoInc,
' GraphData, Data(), QuickData, the Ascii* strings), the labels and legends, NumSets / NumPoints, DataReset, the axes.
Private Function E() As String
    If Err.Number Then E = "err " & Err.Number & " " & Err.Description Else E = "ok"
    Err.Clear
End Function

Private Function TP() As String
    TP = "set " & Graph1.ThisSet & " point " & Graph1.ThisPoint
End Function

Private Function DA() As String
    Dim s As Integer, p As Integer, r As String, a As Integer, b As Integer
    a = Graph1.ThisSet: b = Graph1.ThisPoint
    For s = 1 To Graph1.NumSets
        For p = 1 To Graph1.NumPoints
            Graph1.ThisSet = s: Graph1.ThisPoint = p: r = r & Graph1.GraphData & " "
        Next
        r = r & "| "
    Next
    Graph1.ThisSet = a: Graph1.ThisPoint = b
    DA = r
End Function

Private Sub Form_Load()
    Dim i As Integer
    On Error Resume Next
    Me.Show
    L "sets " & Graph1.NumSets & " points " & Graph1.NumPoints & " " & TP() & " autoinc " & Graph1.AutoInc & " type " & Graph1.GraphType & " random " & Graph1.RandomData
    L "data " & DA() & " quick [" & Replace(Replace(Replace(Graph1.QuickData, vbTab, "|"), vbCr, "/"), vbLf, "\") & "]"
    Graph1.RandomData = 0
    Graph1.NumSets = 2: Graph1.NumPoints = 3: L "2 x 3 " & E() & " " & TP() & " data " & DA()
    For i = 1 To 7
        Graph1.GraphData = i * 10: L "graphdata " & i * 10 & " " & E() & " -> " & TP()
    Next
    L "data " & DA()
    L "quick [" & Replace(Replace(Replace(Graph1.QuickData, vbTab, "|"), vbCr, "/"), vbLf, "\") & "]"
    L "Data(0) " & Graph1.Data(0) & " Data(4) " & Graph1.Data(4) & " " & E()
    Graph1.Data(1) = 55: L "Data(1)=55 " & E() & " " & DA() & " " & TP()
    L "ascii [" & Graph1.AsciiData & "]"
    Graph1.AsciiData = "1~2~3": L "asciidata set " & E() & " " & DA() & " " & TP()
    Graph1.AutoInc = 0: Graph1.ThisPoint = 2: Graph1.GraphData = 99: L "autoinc 0 " & TP() & " " & DA()
    Graph1.AutoInc = 1
    Graph1.ThisPoint = 1: Graph1.LabelText = "a": L "labeltext " & E() & " " & TP()
    Graph1.LabelText = "b": Graph1.LabelText = "c": L "labeltext x3 " & TP() & " label(1) " & Graph1.Label(1) & " ascii [" & Graph1.AsciiLabel & "]"
    Graph1.ThisSet = 1: Graph1.LegendText = "L1": L "legendtext " & E() & " " & TP()
    Graph1.LegendText = "L2": L "legendtext 2 " & TP() & " [" & Graph1.AsciiLegend & "]"
    Graph1.ThisSet = 1: Graph1.ColorData = 12: L "colordata " & E() & " " & TP() & " color(0) " & Graph1.Color(0) & " [" & Graph1.AsciiColor & "]"
    Graph1.QuickData = "1" & vbTab & "2" & vbCrLf & "3" & vbTab & "4" & vbTab & "5": L "quick set " & E() & " sets " & Graph1.NumSets & " points " & Graph1.NumPoints & " " & DA()
    Graph1.NumPoints = 2: L "points 2 " & E() & " " & DA()
    Graph1.NumPoints = 4: L "points 4 " & E() & " " & DA()
    Graph1.NumSets = 1: L "sets 1 " & E() & " " & DA() & " " & TP()
    Graph1.DataReset = 1: L "reset data " & E() & " " & DA() & " reset reads " & Graph1.DataReset & " labels [" & Graph1.AsciiLabel & "]"
    Graph1.DataReset = 4: L "reset labels " & E() & " [" & Graph1.AsciiLabel & "]"
    Graph1.DataReset = 9: L "reset all " & E() & " [" & Graph1.AsciiLegend & "] [" & Graph1.AsciiColor & "]"
    Graph1.ThisPoint = 5: L "thispoint 5 " & E() & " " & TP()
    Graph1.ThisSet = 2: L "thisset 2 " & E() & " " & TP()
    Graph1.YAxisStyle = 2: Graph1.YAxisMax = 50: Graph1.YAxisMin = -10: L "axis " & E() & " " & Graph1.YAxisMax & " " & Graph1.YAxisMin
    Graph1.YAxisMin = 60: L "min above max " & E() & " " & Graph1.YAxisMin
    Graph1.GraphType = 6: Graph1.GraphStyle = 5: L "style 5 on line " & E() & " " & Graph1.GraphStyle
    Graph1.GraphType = 1: L "pie " & E() & " style " & Graph1.GraphStyle
    Graph1.GraphStyle = 7: L "pie style 7 " & E() & " " & Graph1.GraphStyle
    Graph1.DrawMode = 2: L "drawmode 2 " & E() & " " & Graph1.DrawMode
    Graph1.DrawMode = 1: L "drawmode 1 " & E() & " " & Graph1.DrawMode
    Graph1.GraphTitle = "T": Graph1.BottomTitle = "B": Graph1.LeftTitle = "L": L "titles " & Graph1.GraphTitle & Graph1.BottomTitle & Graph1.LeftTitle
    L "fontsize(0) " & Graph1.FSize(0) & " [" & Graph1.AsciiFSize & "] fontuse " & Graph1.FontUse
    Graph1.FontUse = 0: Graph1.FontSize = 150: L "fontsize " & E() & " " & Graph1.FSize(0) & " " & Graph1.FontSize
    L "picture " & TypeName(Graph1.Picture) & " " & E()
    LogClose
    Unload Me
End Sub
