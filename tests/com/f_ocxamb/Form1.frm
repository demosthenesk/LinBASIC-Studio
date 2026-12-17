VERSION 5.00
Object = "{1A55A56E-6A0F-4B06-878A-48B94167A5B5}#1.0#0"; "LbAmbTest.ocx"
Object = "{0ECD9B60-23AA-11D0-B351-00A0C9055D8E}#6.0#0"; "MSHFLXGD.OCX"
Object = "{5E9E78A0-531B-11CF-91F6-C2863C385E30}#1.0#0"; "MSFLXGRD.OCX"
Begin VB.Form Form1 
   Caption         =   "AmbHost"
   ClientHeight    =   4200
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   8400
   LinkTopic       =   "Form1"
   ScaleHeight     =   4200
   ScaleWidth      =   8400
   Begin VB.PictureBox Picture1 
      BackColor       =   &H00C0FFC0&
      Height          =   1695
      Left            =   2880
      ScaleHeight     =   1635
      ScaleWidth      =   2715
      TabIndex        =   2
      Top             =   120
      Width           =   2775
      Begin LbAmbTest.CtlAmb CtlAmb2 
         Height          =   1200
         Left            =   120
         TabIndex        =   3
         Top             =   120
         Width           =   2400
         _ExtentX        =   4233
         _ExtentY        =   2117
      End
   End
   Begin LbAmbTest.CtlAmb CtlAmb1 
      Height          =   1200
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2400
      _ExtentX        =   4233
      _ExtentY        =   2117
   End
   Begin LbAmbTest.CtlTr CtlTr1 
      Height          =   1200
      Left            =   120
      TabIndex        =   1
      Top             =   1560
      Width           =   2400
      _ExtentX        =   4233
      _ExtentY        =   2117
   End
   Begin MSHierarchicalFlexGridLib.MSHFlexGrid MSHFlexGrid1 
      Height          =   1335
      Left            =   2880
      TabIndex        =   4
      Top             =   2040
      Width           =   2535
      _ExtentX        =   4471
      _ExtentY        =   2355
      _Version        =   393216
      _NumberOfBands  =   1
      _Band(0).Cols   =   2
   End
   Begin MSFlexGridLib.MSFlexGrid MSFlexGrid1 
      Height          =   1335
      Left            =   5640
      TabIndex        =   5
      Top             =   2040
      Width           =   2535
      _ExtentX        =   4471
      _ExtentY        =   2355
      _Version        =   393216
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private done As Boolean

Private Sub Form_Activate()
    If done Then Exit Sub
    done = True
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Print #f, "form back=" & Hex$(Me.BackColor) & " pic back=" & Hex$(Picture1.BackColor)
    Print #f, "amb1 " & CtlAmb1.Report
    Print #f, "amb2 " & CtlAmb2.Report
    Print #f, "tr1 " & CtlTr1.Report
    Print #f, "hflex bkg=" & Hex$(MSHFlexGrid1.BackColorBkg) & " back=" & Hex$(MSHFlexGrid1.BackColor) & " grid=" & Hex$(MSHFlexGrid1.GridColor)
    Print #f, "flex bkg=" & Hex$(MSFlexGrid1.BackColorBkg) & " back=" & Hex$(MSFlexGrid1.BackColor) & " grid=" & Hex$(MSFlexGrid1.GridColor)
    Print #f, "MSHFlexGrid1 " & G(MSHFlexGrid1)
    Print #f, "MSFlexGrid1 " & G(MSFlexGrid1)
    Close #f
End Sub
Private Function G(o As Object) As String
    On Error Resume Next
    G = "fixedb=" & Hex$(o.BackColorFixed) & " fixedf=" & Hex$(o.ForeColorFixed) & " selb=" & Hex$(o.BackColorSel) & " self=" & Hex$(o.ForeColorSel) & " fore=" & Hex$(o.ForeColor)
    G = G & " gridfixed=" & Hex$(o.GridColorFixed) & " lines=" & o.GridLines & " linesfixed=" & o.GridLinesFixed & " lw=" & o.GridLineWidth
    G = G & " rows=" & o.Rows & " cols=" & o.Cols & " fr=" & o.FixedRows & " fc=" & o.FixedCols & " app=" & o.Appearance & " bs=" & o.BorderStyle
    G = G & " focus=" & o.FocusRect & " hl=" & o.HighLight & " sb=" & o.ScrollBars & " ts=" & o.TextStyle & " tsf=" & o.TextStyleFixed & " wrap=" & o.WordWrap
End Function
