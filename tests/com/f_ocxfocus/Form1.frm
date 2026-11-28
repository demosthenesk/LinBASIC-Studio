VERSION 5.00
Object = "{8E27C92E-1264-101C-8A2F-040224009C02}#7.0#0"; "MSCAL.OCX"
Begin VB.Form Form1 
   Caption         =   "OcxFocus"
   ClientHeight    =   4200
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "Form1"
   ScaleHeight     =   4200
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   400
      Left            =   4320
      Top             =   3720
   End
   Begin VB.TextBox Text1 
      Height          =   285
      Left            =   240
      TabIndex        =   0
      Text            =   "Text1"
      Top             =   120
      Width           =   1500
   End
   Begin MSACAL.Calendar Calendar1 
      Height          =   2895
      Left            =   240
      TabIndex        =   1
      Top             =   480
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
      DayFontColor    =   0
      FirstDay        =   2
      GridCellEffect  =   1
      GridFontColor   =   10485760
      GridLinesColor  =   -2147483632
      ShowDateSelectors=   -1  'True
      ShowDays        =   -1  'True
      ShowHorizontalGrid=   -1  'True
      ShowTitle       =   -1  'True
      ShowVerticalGrid=   -1  'True
      TitleFontColor  =   10485760
      ValueIsNull     =   0   'False
   End
   Begin VB.TextBox Text2 
      Height          =   285
      Left            =   240
      TabIndex        =   2
      Text            =   "Text2"
      Top             =   3480
      Width           =   1500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Phase 15.4 oracle: the focus of an ActiveX control: GotFocus / LostFocus of its Extender, Tab in and out of it,
' SetFocus, ActiveControl, keys typed in it
Private st As Integer, lg As String

Private Sub L(ByVal s As String)
    lg = lg & s & ";"
End Sub

Private Sub Calendar1_GotFocus()
    L "cal+"
End Sub
Private Sub Calendar1_LostFocus()
    L "cal-"
End Sub
Private Sub Calendar1_Click()
    L "calclick"
End Sub
Private Sub Calendar1_KeyDown(KeyCode As Integer, Shift As Integer)
    L "calkey" & KeyCode
End Sub
Private Sub Text1_GotFocus()
    L "t1+"
End Sub
Private Sub Text1_LostFocus()
    L "t1-"
End Sub
Private Sub Text2_GotFocus()
    L "t2+"
End Sub
Private Sub Text2_LostFocus()
    L "t2-"
End Sub

Private Function Act() As String
    On Error Resume Next
    Act = Screen.ActiveControl.Name
    If Err.Number Then Act = "err" & Err.Number
End Function

Private Sub Timer1_Timer()
    st = st + 1
    Select Case st
    Case 1: L "start " & Act()
            SendKeys "{TAB}"
    Case 2: L "tab1 " & Act()
            SendKeys "{RIGHT}"
    Case 3: L "right " & Act() & " " & Format$(Calendar1.Value, "yyyy-mm-dd")
            SendKeys "{TAB}"
    Case 4: L "tab2 " & Act()
            SendKeys "+{TAB}"
    Case 5: L "stab " & Act()
            Text1.SetFocus
    Case 6: L "set1 " & Act()
            Calendar1.SetFocus
    Case 7: L "setcal " & Act()
            Text2.SetFocus
    Case 8: L "set2 " & Act()
            Open App.Path & "\out.txt" For Output As #1
            Print #1, Replace(lg, ";", vbCrLf)
            Close #1
            Unload Me
    End Select
End Sub
