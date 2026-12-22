VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "cVt"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' Phase 59 oracle: the order of VB6's vtable for the members of a class, and the methods called as VB6 calls them

Public A As Long
Public O As Object
Public V As Variant
Private m_p As Long
Private m_n As Long
Public Event E1(ByVal x As Long)

Public Sub S1()
    LogLine "S1"
End Sub

Friend Function F1(ByVal x As Long) As Long
    LogLine "F1 " & x
    F1 = x * 2
End Function

Public Property Get P1() As Long
    LogLine "P1 get"
    P1 = m_p
End Property

Public Function Fn1(ByVal x As Long, y As Long) As Long
    LogLine "Fn1 " & x & " " & y
    y = y + 1
    Fn1 = x + 100
End Function

Public Property Let P1(ByVal v As Long)
    LogLine "P1 let " & v
    m_p = v
End Property

Private Sub Priv()
    LogLine "Priv"
End Sub

Public Property Set PO(ByVal v As Object)
    LogLine "PO set " & TypeName(v)
End Property

Friend Sub F2()
    LogLine "F2"
End Sub

Public Function Fn2(ByVal s As String) As String
    LogLine "Fn2 " & s
    Fn2 = s & "!"
End Function

Public Function FnErr() As Long
    Err.Raise 5, "cVt", "Bad call"
End Function

Public Function FnD(ByVal d As Double, ByVal c As Currency) As Double
    LogLine "FnD" & Str$(d) & Str$(c)
    FnD = d + c
End Function

Public Function TimerProc() As Long
    m_n = m_n + 1
    LogLine "TimerProc " & m_n
    If m_n < 3 Then Set TimerObj = InitFireOnceTimerThunk(Me, AddrOf(Me, 0).TimerProc, 30)
End Function

Public Function SubclassProc(ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long, Handled As Boolean) As Long
    If wMsg = &H400 + 77 Then
        LogLine "SubclassProc " & wParam & " " & lParam
        If wParam = 1 Then
            Handled = True
            SubclassProc = 1234
        End If
    End If
End Function

Public Function CbtHookProc(ByVal nCode As Long, ByVal wParam As Long, ByVal lParam As Long, Handled As Boolean) As Long
    Dim s As String
    If nCode = 3 Then
        s = ClassOf(wParam)
        If Left$(s, 7) = "Thunder" Or s = "ComboLBox" Or s = "Edit" Then LogLine "CbtHookProc create " & s
    End If
End Function

Public Property Get Count() As Long
    Count = m_n
End Property
