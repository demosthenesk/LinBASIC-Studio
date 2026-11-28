VERSION 5.00
Object = "{8E27C92E-1264-101C-8A2F-040224009C02}#7.0#0"; "MSCAL.OCX"
Begin VB.Form Form1 
   Caption         =   "OcxCal"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   3600
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   300
      Left            =   4320
      Top             =   3120
   End
   Begin MSACAL.Calendar Calendar1 
      Height          =   2895
      Left            =   240
      TabIndex        =   0
      Tag             =   "cal"
      Top             =   240
      Width           =   4215
      _Version        =   524288
      _ExtentX        =   7435
      _ExtentY        =   5106
      _StockProps     =   1
      BackColor       =   -2147483633
      Year            =   2026
      Month           =   11
      Day             =   28
      DayLength       =   1
      MonthLength     =   2
      DayFontColor    =   255
      FirstDay        =   2
      GridCellEffect  =   1
      GridFontColor   =   10485760
      GridLinesColor  =   -2147483632
      ShowDateSelectors=   0   'False
      ShowDays        =   -1  'True
      ShowHorizontalGrid=   -1  'True
      ShowTitle       =   -1  'True
      ShowVerticalGrid=   -1  'True
      TitleFontColor  =   10485760
      ValueIsNull     =   0   'False
      BeginProperty DayFont {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   8.25
         Charset         =   161
         Weight          =   700
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      BeginProperty GridFont {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   161
         Weight          =   400
         Underline       =   0   'False
         Italic          =   -1   'True
         Strikethrough   =   0   'False
      EndProperty
      BeginProperty TitleFont {0BE35203-8F91-11CE-9DE3-00AA004BB851} 
         Name            =   "Times New Roman"
         Size            =   12
         Charset         =   161
         Weight          =   700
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

Private Sub Out(ByVal s As String)
    Print #1, s
End Sub

Private Function D(ByVal v As Variant) As String
    D = Format$(v, "yyyy-mm-dd")
End Function

Private Sub Form_Load()
    Dim o As Object, dt As Date
    Open App.Path & "\out.txt" For Output As #1
    Out "TypeName " & TypeName(Calendar1) & " " & TypeName(Calendar1.Object)
    Out "Saved " & Calendar1.Year & " " & Calendar1.Month & " " & Calendar1.Day & " " & D(Calendar1.Value)
    Out "Font " & Calendar1.DayFont.Name & " " & Calendar1.DayFont.Size & " " & Calendar1.DayFont.Bold
    Out "Grid " & Calendar1.GridFont.Name & " " & Calendar1.GridFont.Size & " " & Calendar1.GridFont.Italic & " " & Calendar1.GridFont.Charset
    Out "Title " & Calendar1.TitleFont.Name & " " & Calendar1.TitleFont.Size
    Out "Props " & Calendar1.ShowDateSelectors & " " & Calendar1.FirstDay & " " & Calendar1.DayFontColor & " " & Calendar1.GridCellEffect
    Out "Ext " & Calendar1.Left & " " & Calendar1.Top & " " & Calendar1.Width & " " & Calendar1.Height & " " & Calendar1.Name & " " & Calendar1.Tag & " " & Calendar1.Visible & " " & Calendar1.TabIndex
    Calendar1.Year = 2000
    Calendar1.Month = 2
    Calendar1.Day = 29
    Out "Set " & D(Calendar1.Value)
    dt = Calendar1
    Out "Default " & D(dt)
    Calendar1.NextMonth
    Out "NextMonth " & D(Calendar1.Value)
    Calendar1.PreviousYear
    Out "PreviousYear " & D(Calendar1.Value)
    Calendar1.Value = DateSerial(2024, 12, 31)
    Out "Value " & D(Calendar1.Value)
    Calendar1.NextDay
    Out "NextDay " & D(Calendar1.Value)
    Calendar1.Move 120, 120, 4000, 3000
    Out "Moved " & Calendar1.Left & " " & Calendar1.Top & " " & Calendar1.Width & " " & Calendar1.Height
    Calendar1.Tag = "x"
    Calendar1.Visible = False
    Out "Ext2 " & Calendar1.Tag & " " & Calendar1.Visible
    Calendar1.Visible = True
    Set o = Calendar1
    Out "Obj " & TypeName(o) & " " & o.Year
    On Error Resume Next
    o.NoSuchMember = 1
    Out "Err1 " & Err.Number
    Err.Clear
    Calendar1.Month = 13
    Out "Err2 " & Err.Number & " " & D(Calendar1.Value)
    Err.Clear
    On Error GoTo 0
    Calendar1.DayFont.Size = 10
    Out "FontSet " & Calendar1.DayFont.Size
End Sub

Private Sub Calendar1_AfterUpdate()
    Out "  ev AfterUpdate " & D(Calendar1.Value)
End Sub

Private Sub Calendar1_BeforeUpdate(Cancel As Integer)
    Out "  ev BeforeUpdate " & D(Calendar1.Value)
End Sub

Private Sub Calendar1_NewMonth()
    Out "  ev NewMonth " & D(Calendar1.Value)
End Sub

Private Sub Calendar1_NewYear()
    Out "  ev NewYear " & D(Calendar1.Value)
End Sub

Private Sub Calendar1_Click()
    Out "  ev Click"
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    Out "end"
    Close #1
    If Command$ <> "hold" Then Unload Me
End Sub
