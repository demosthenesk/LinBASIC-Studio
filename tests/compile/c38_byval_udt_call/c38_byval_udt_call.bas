Attribute VB_Name = "M"
' Phase 20.6 c38 (rd45): a Declare with a ByVal parameter of a Type, called
Private Type MIXERCAPS
    wMid As Integer
    wPid As Integer
    vDriverVersion As Long
    szPname As String * 32
    fdwSupport As Long
    cDestinations As Long
End Type
Private Declare Function mixerGetDevCaps Lib "winmm.dll" Alias "mixerGetDevCapsA" (ByVal uMxId As Long, ByVal pmxcaps As MIXERCAPS, ByVal cbmxcaps As Long) As Long
Sub Main()
    Dim f As Integer, c As MIXERCAPS, r As Long
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error Resume Next
    r = mixerGetDevCaps(0, c, Len(c))
    Print #f, "call " & r & " " & Err.Number & " " & c.wMid & " [" & Left$(c.szPname, InStr(c.szPname & Chr$(0), Chr$(0)) - 1) & "] " & c.cDestinations
    Close #f
End Sub
