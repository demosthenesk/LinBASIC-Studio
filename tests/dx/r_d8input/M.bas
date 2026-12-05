Attribute VB_Name = "M"
' Phase 20.2 rd33: DirectInput 8 - devices, action maps (BuildActionMap fills the DIACTIONs), DirectSound 8 buffers
Public dx As New DirectX8, fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Sub Act(f As DIACTIONFORMAT, n As Long, app As Long, sem As Long, nm As String)
    ReDim Preserve f.ActionArray(n)
    f.ActionArray(n).lAppData = app
    f.ActionArray(n).lSemantic = sem
    f.ActionArray(n).ActionName = nm
    n = n + 1
End Sub
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim di As DirectInput8, en As DirectInputEnumDevices8, i As Long, k As Long
    Set di = dx.DirectInputCreate()
    L "di " & E()
    Set en = di.GetDIDevices(DI8DEVCLASS_KEYBOARD, DIEDFL_ATTACHEDONLY)
    L "kbd " & E() & " " & en.GetCount
    For i = 1 To en.GetCount
        L "  " & Hex(en.GetItem(i).GetDevType) & " " & en.GetItem(i).GetGuidInstance
    Next
    Set en = di.GetDIDevices(DI8DEVCLASS_POINTER, DIEDFL_ATTACHEDONLY)
    L "ptr " & E() & " " & en.GetCount
    For i = 1 To en.GetCount
        L "  " & Hex(en.GetItem(i).GetDevType) & " " & en.GetItem(i).GetGuidInstance
    Next
    Dim f As DIACTIONFORMAT, n As Long
    f.guidActionMap = "{20CAA014-60BC-4399-BDD3-84AD65A38A1C}"
    f.lGenre = DIVIRTUAL_SPACESIM
    f.lBufferSize = 16
    f.lAxisMax = 100: f.lAxisMin = -100
    f.ActionMapName = "rd33"
    Act f, n, 1, DIKEYBOARD_UP, "up"
    Act f, n, 2, DIKEYBOARD_F, "fire"
    Act f, n, 3, DIMOUSE_XAXIS, "turn"
    Act f, n, 4, DIMOUSE_BUTTON0, "shoot"
    Act f, n, 5, DIBUTTON_SPACESIM_FIRE, "gfire"
    f.lActionCount = n
    Set en = di.GetDevicesBySemantics("user", f, 0)
    L "sem " & E() & " " & en.GetCount
    Dim dev As DirectInputDevice8
    For i = 1 To en.GetCount
        L "  " & Hex(en.GetItem(i).GetDevType) & " " & en.GetItem(i).GetProductName
        Set dev = di.CreateDevice(en.GetItem(i).GetGuidInstance)
        dev.BuildActionMap f, "user", 0
        L "  build " & E()
        For k = 0 To n - 1
            With f.ActionArray(k)
                L "    " & .ActionName & " how=" & Hex(.lHow) & " obj=" & Hex(.lObjId) & " g=" & Hex(.guidInstance.data1)
                .lHow = 0: .lObjId = 0: .guidInstance.data1 = 0
            End With
        Next
    Next
    Dim ds As DirectSound8, bd As DSBUFFERDESC, sb As DirectSoundSecondaryBuffer8
    Set ds = dx.DirectSoundCreate("")
    L "ds " & E()
    ds.SetCooperativeLevel 0, DSSCL_PRIORITY
    bd.lFlags = DSBCAPS_CTRLVOLUME Or DSBCAPS_CTRLPAN Or DSBCAPS_CTRLFREQUENCY
    bd.fxFormat.nFormatTag = WAVE_FORMAT_PCM: bd.fxFormat.nChannels = 1: bd.fxFormat.lSamplesPerSec = 22050
    bd.fxFormat.nBitsPerSample = 16: bd.fxFormat.nBlockAlign = 2: bd.fxFormat.lAvgBytesPerSec = 44100
    bd.lBufferBytes = 4410
    Set sb = ds.CreateSoundBuffer(bd)
    L "sb " & E()
    Dim caps As DSBCAPS
    sb.GetCaps caps
    L "caps " & E() & " " & caps.lBufferBytes & " " & Hex(caps.lFlags)
    sb.SetVolume -600: sb.SetPan 300: sb.SetFrequency 11025
    L "vol " & sb.GetVolume & " pan " & sb.GetPan & " freq " & sb.GetFrequency & " " & E()
    Dim wf As WAVEFORMATEX
    sb.GetFormat wf
    L "fmt " & wf.lSamplesPerSec & " " & wf.nChannels & " " & wf.nBitsPerSample & " " & E()
    Dim cd As DSCBUFFERDESC, dsc As DirectSoundCapture8
    Set dsc = dx.DirectSoundCaptureCreate("")
    L "dsc " & E()
    L "end"
    Close #fo
End Sub
