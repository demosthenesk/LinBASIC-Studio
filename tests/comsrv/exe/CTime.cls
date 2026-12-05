VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CTime"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' MultiUse: every object in the one process of the server
Public Event Tick(ByVal n As Long)

Public Function Pid() As Long
    Pid = GetCurrentProcessId()
End Function

Public Function Bump() As Long
    Counter = Counter + 1
    Bump = Counter
    RaiseEvent Tick(Counter)
End Function

Public Property Get Started() As Long
    Started = MainRan
End Property

Public Function Fail() As Long
    Err.Raise vbObjectError + 600, "LbExe1.CTime", "Out of process failure"
End Function

Public Function Echo(ByVal s As String, ByRef n As Long) As String
    n = n + 1
    Echo = "[" & s & "]"
End Function

Public Function CmdLine() As String
    CmdLine = Command$()
End Function
