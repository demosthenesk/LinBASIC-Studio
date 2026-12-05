Attribute VB_Name = "M"
Option Explicit
' Phase 21 oracle: the module of the ActiveX EXE LbExe1
Public Declare Function GetCurrentProcessId Lib "kernel32" () As Long
Public Counter As Long
Public MainRan As Long

Sub Main()
    MainRan = MainRan + 1
End Sub
