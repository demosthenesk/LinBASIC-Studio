Attribute VB_Name = "Mod1"
Option Explicit
' Phase 57b oracle: module data of an apartment-threaded DLL (one copy per thread under IIS)
Public Declare Sub Sleep Lib "kernel32" (ByVal dwMilliseconds As Long)
Public Count As Long
Public FirstId As String
