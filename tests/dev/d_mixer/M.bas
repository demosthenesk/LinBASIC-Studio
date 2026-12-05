Attribute VB_Name = "M"
' Phase 20.6 d_mixer (VB6 oracle DEV-20 rd47): the mixer of winmm (Invasion's clsVolume): open, lines by component type, one control by type,
' the details of a volume and a mute set and read again, the errors
Private Type MIXERCONTROL
    cbStruct As Long
    dwControlID As Long
    dwControlType As Long
    fdwControl As Long
    cMultipleItems As Long
    szShortName As String * 16
    szName As String * 64
    lMinimum As Long
    lMaximum As Long
    Reserved(10) As Long
End Type
Private Type MIXERCONTROLDETAILS
    cbStruct As Long
    dwControlID As Long
    cChannels As Long
    item As Long
    cbDetails As Long
    paDetails As Long
End Type
Private Type MIXERLINE
    cbStruct As Long
    dwDestination As Long
    dwSource As Long
    dwLineID As Long
    fdwLine As Long
    dwUser As Long
    dwComponentType As Long
    cChannels As Long
    cConnections As Long
    cControls As Long
    szShortName As String * 16
    szName As String * 64
    dwType As Long
    dwDeviceID As Long
    wMid  As Integer
    wPid As Integer
    vDriverVersion As Long
    szPname As String * 32
End Type
Private Type MIXERLINECONTROLS
    cbStruct As Long
    dwLineID As Long
    dwControl As Long
    cControls As Long
    cbmxctrl As Long
    pamxctrl As Long
End Type
Private Declare Function mixerGetNumDevs Lib "winmm.dll" () As Long
Private Declare Function mixerOpen Lib "winmm.dll" (phmx As Long, ByVal uMxId As Long, ByVal dwCallback As Long, ByVal dwInstance As Long, ByVal fdwOpen As Long) As Long
Private Declare Function mixerClose Lib "winmm.dll" (ByVal hmx As Long) As Long
Private Declare Function mixerGetLineInfo Lib "winmm.dll" Alias "mixerGetLineInfoA" (ByVal hmxobj As Long, pmxl As MIXERLINE, ByVal fdwInfo As Long) As Long
Private Declare Function mixerGetLineControls Lib "winmm.dll" Alias "mixerGetLineControlsA" (ByVal hmxobj As Long, pmxlc As MIXERLINECONTROLS, ByVal fdwControls As Long) As Long
Private Declare Function mixerGetControlDetails Lib "winmm.dll" Alias "mixerGetControlDetailsA" (ByVal hmxobj As Long, pMxcd As MIXERCONTROLDETAILS, ByVal fdwDetails As Long) As Long
Private Declare Function mixerSetControlDetails Lib "winmm.dll" (ByVal hmxobj As Long, pMxcd As MIXERCONTROLDETAILS, ByVal fdwDetails As Long) As Long
Private Declare Sub CopyStructFromPtr Lib "kernel32" Alias "RtlMoveMemory" (struct As Any, ByVal ptr As Long, ByVal cb As Long)
Private Declare Sub CopyPtrFromStruct Lib "kernel32" Alias "RtlMoveMemory" (ByVal ptr As Long, struct As Any, ByVal cb As Long)
Private Declare Function GlobalAlloc Lib "kernel32" (ByVal wFlags As Long, ByVal dwBytes As Long) As Long
Private Declare Function GlobalLock Lib "kernel32" (ByVal hmem As Long) As Long
Private Declare Function GlobalFree Lib "kernel32" (ByVal hmem As Long) As Long
Dim fo As Integer, hm As Long

Function Ctl(ByVal comp As Long, ByVal ctype As Long, mxc As MIXERCONTROL) As Long
    Dim mxl As MIXERLINE, mxlc As MIXERLINECONTROLS, h As Long, rc As Long
    mxl.cbStruct = Len(mxl)
    mxl.dwComponentType = comp
    rc = mixerGetLineInfo(hm, mxl, 3)
    Print #fo, "line " & Hex$(comp) & " rc " & rc & " type " & Hex$(mxl.dwComponentType) & " src " & ((mxl.fdwLine And &H80000000) <> 0) & " ctls>0 " & (mxl.cControls > 0)
    If rc <> 0 Then Ctl = rc: Exit Function
    mxlc.cbStruct = Len(mxlc)
    mxlc.dwLineID = mxl.dwLineID
    mxlc.dwControl = ctype
    mxlc.cControls = 1
    mxlc.cbmxctrl = Len(mxc)
    h = GlobalAlloc(&H40, Len(mxc))
    mxlc.pamxctrl = GlobalLock(h)
    rc = mixerGetLineControls(hm, mxlc, 2)
    If rc = 0 Then CopyStructFromPtr mxc, mxlc.pamxctrl, Len(mxc)
    GlobalFree h
    Print #fo, "  control " & Hex$(ctype) & " rc " & rc & " type " & Hex$(mxc.dwControlType) & " min " & mxc.lMinimum & " max " & mxc.lMaximum
    Ctl = rc
End Function

Function Detail(mxc As MIXERCONTROL, ByVal setit As Boolean, ByVal v As Long) As Long
    Dim mxcd As MIXERCONTROLDETAILS, h As Long, rc As Long, r As Long
    mxcd.cbStruct = Len(mxcd)
    mxcd.dwControlID = mxc.dwControlID
    mxcd.cChannels = 1
    mxcd.cbDetails = 4
    h = GlobalAlloc(&H40, 4)
    mxcd.paDetails = GlobalLock(h)
    If setit Then
        CopyPtrFromStruct mxcd.paDetails, v, 4
        rc = mixerSetControlDetails(hm, mxcd, 0)
        r = rc
    Else
        rc = mixerGetControlDetails(hm, mxcd, 0)
        CopyStructFromPtr r, mxcd.paDetails, 4
        If rc <> 0 Then r = -rc
    End If
    GlobalFree h
    Detail = r
End Function

Sub Main()
    Dim c As MIXERCONTROL, m As MIXERCONTROL, rc As Long, old As Long, oldm As Long, bad As Long
    fo = FreeFile
    Open App.Path & "\expected\d_mixer.txt" For Output As #fo
    Print #fo, "devs>0 " & (mixerGetNumDevs() > 0)
    Print #fo, "open bad " & mixerOpen(bad, 77, 0, 0, 0)
    rc = mixerOpen(hm, 0, 0, 0, 0)
    Print #fo, "open " & rc & " h<>0 " & (hm <> 0)
    rc = Ctl(4, &H50030001, c)
    If rc = 0 Then
        old = Detail(c, False, 0)
        Print #fo, "  set " & Detail(c, True, 12345) & " get " & Detail(c, False, 0)
        Print #fo, "  set " & Detail(c, True, 0) & " get " & Detail(c, False, 0)
        Detail c, True, old
    End If
    rc = Ctl(4, &H20010002, m)
    If rc = 0 Then
        oldm = Detail(m, False, 0)
        Print #fo, "  set " & Detail(m, True, 1) & " get " & Detail(m, False, 0)
        Detail m, True, oldm
    End If
    rc = Ctl(&H1008, &H50030001, c)
    rc = Ctl(4, &H50030003, c)
    rc = Ctl(&H100A, &H50030001, c)
    c.dwControlID = 9999
    Print #fo, "bad control " & Detail(c, False, 0)
    Print #fo, "close " & mixerClose(hm) & " again " & mixerClose(hm)
    Close #fo
End Sub
