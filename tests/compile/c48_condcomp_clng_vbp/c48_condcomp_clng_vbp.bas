Attribute VB_Name = "ModMain"
Option Explicit
#Const ImplUseShared = (ASYNCSOCKET_USE_SHARED <> 0)
#Const ImplCaptureTraffic = CLng(ASYNCSOCKET_CAPTURE_TRAFFIC) '--- bitmask
#Const ImplLogLevel = CInt(ASYNCSOCKET_LOG) + Abs(Win32)
Sub Main()
#If ImplUseShared Then
    Log "shared"
#Else
    Log "not shared"
#End If
#If (ImplCaptureTraffic And 1) <> 0 Then
    Log "capture 1"
#End If
#If (ImplCaptureTraffic And 2) <> 0 Then
    Log "capture 2"
#End If
#If ImplCaptureTraffic = 0 Then
    Log "no capture"
#End If
#If ImplLogLevel > 1 Then
    Log "log > 1"
#ElseIf ImplLogLevel = 1 Then
    Log "log 1"
#End If
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
