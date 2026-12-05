Attribute VB_Name = "M"
' Phase 20.6 c37 (rd44): a Declare with a ByVal parameter of a Type (Invasion's clsVolume), not called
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
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Print #f, "ran"
    Close #f
End Sub
