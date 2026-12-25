VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CCalc65"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Attribute VB_Description = "A calculator that runs on another computer"
Option Explicit
Private Declare Function GetComputerName Lib "kernel32" Alias "GetComputerNameA" (ByVal lpBuffer As String, nSize As Long) As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long

Public Enum Calc65Mode
    cmAdd = 1
    cmMul = 2
End Enum

Public Event Changed(ByVal Total As Long)
Private m_Total As Long
Private m_Mode As Calc65Mode

Public Property Get Total() As Long
Attribute Total.VB_UserMemId = 0
    Total = m_Total
End Property

Public Property Get Mode() As Calc65Mode
    Mode = m_Mode
End Property

Public Property Let Mode(ByVal v As Calc65Mode)
    m_Mode = v
End Property

Public Function Add(ByVal n As Long) As Long
Attribute Add.VB_Description = "Adds a positive number"
    If n < 0 Then Err.Raise vbObjectError + 1, "RaSrv65.CCalc65", "Only positive numbers"
    m_Total = m_Total + n
    RaiseEvent Changed(m_Total)
    Add = m_Total
End Function

Public Sub Twice(ByRef v As Long)
    v = v * 2
End Sub

Public Function Echo(ByVal v As Variant) As String
    Dim i As Long, s As String
    If IsArray(v) Then
        For i = LBound(v) To UBound(v)
            s = s & TypeName(v(i)) & ":" & v(i) & " "
        Next
        Echo = "array(" & LBound(v) & " to " & UBound(v) & ") " & s
    Else
        Echo = TypeName(v) & ":" & v
    End If
End Function

Public Function NewItem(ByVal Name As String) As CItem65
    Set NewItem = New CItem65
    NewItem.Name = Name
End Function

Public Function Info(ByVal ClientMachine As String, ByVal ClientPid As Long) As String
    Dim b As String, n As Long, m As String
    b = String$(256, 0): n = 256
    If GetComputerName(b, n) Then m = Left$(b, n)
    Info = IIf(StrComp(ClientMachine, m, vbTextCompare) = 0, "same machine", "other machine") & ", " & _
        IIf(ClientPid = GetCurrentProcessId(), "same process", "other process") & ", " & App.EXEName & ", [" & Command$ & "]"
End Function
