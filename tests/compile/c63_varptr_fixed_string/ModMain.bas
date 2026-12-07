Attribute VB_Name = "ModMain"
Option Explicit
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (ByVal Dst As Long, ByVal Src As Long, ByVal n As Long)
Private Type LOGFONTW
    lfHeight As Long
    lfWidth As Long
    lfEscapement As Long
    lfOrientation As Long
    lfWeight As Long
    lfItalic As Byte
    lfUnderline As Byte
    lfStrikeOut As Byte
    lfCharSet As Byte
    lfOutPrecision As Byte
    lfClipPrecision As Byte
    lfQuality As Byte
    lfPitchAndFamily As Byte
    lfFaceName As String * 32
End Type
Sub Main()
    Dim u As LOGFONTW, s As String, t As String
    s = "Tahoma"
    u.lfWeight = 400
    CopyMemory VarPtr(u) + 28, StrPtr(s), LenB(s) + 2
    CopyMemory VarPtr(u), VarPtr(u) + 16, 4
    t = u.lfFaceName
    Log LenB(u) & " " & u.lfHeight & " [" & Left$(t, InStr(t & vbNullChar, vbNullChar) - 1) & "]"
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
