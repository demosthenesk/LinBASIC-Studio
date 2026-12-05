Attribute VB_Name = "M"
Dim dx As New DirectX7
Dim rm As Direct3DRM3
Sub L(t As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, t
    Close #f
End Sub
Function F3(v As Single) As String
    F3 = Replace(Format(v, "0.0000"), ",", ".")
End Function
Function V3(v As D3DVECTOR) As String
    V3 = F3(v.x) & " " & F3(v.y) & " " & F3(v.z)
End Function
Sub Main()
    Dim sc As Direct3DRMFrame3, a As Direct3DRMFrame3, b As Direct3DRMFrame3, v As D3DVECTOR, w As D3DVECTOR
    Dim i As Long, c As Long, tx As Single, ty As Single, tz As Single
    On Error Resume Next
    Kill App.Path & "\out.txt"
    Set rm = dx.Direct3DRMCreate()
    Set sc = rm.CreateFrame(Nothing)
    Set a = rm.CreateFrame(sc)
    Set b = rm.CreateFrame(sc)
    For c = 0 To 2
        For i = 0 To 3
            tx = Choose(i + 1, 3, 0, -2, 1): ty = Choose(i + 1, 4, 5, 1, -1): tz = Choose(i + 1, 5, 1, -3, 0.5)
            a.AddRotation D3DRMCOMBINE_REPLACE, 0, 1, 0, 0
            b.SetPosition Nothing, tx, ty, tz
            a.LookAt b, Nothing, c
            a.GetOrientation Nothing, v, w
            L "c" & c & " t" & i & " id " & V3(v) & " / " & V3(w)
            a.AddRotation D3DRMCOMBINE_REPLACE, 1, 0, 0, 0.5
            a.LookAt b, Nothing, c
            a.GetOrientation Nothing, v, w
            L "c" & c & " t" & i & " rx " & V3(v) & " / " & V3(w)
            a.AddRotation D3DRMCOMBINE_REPLACE, 0, 0, 1, 0.7
            a.LookAt b, Nothing, c
            a.GetOrientation Nothing, v, w
            L "c" & c & " t" & i & " rz " & V3(v) & " / " & V3(w)
        Next
    Next
    ' frames as visuals
    Dim f2 As Direct3DRMFrame3, f3 As Direct3DRMFrame3
    Set f2 = rm.CreateFrame(Nothing)
    Err.Clear: sc.AddVisual f2: L "add parentless frame err=" & Hex(Err.Number) & " n=" & sc.GetVisualCount
    Set f3 = rm.CreateFrame(f2)
    Err.Clear: sc.AddVisual f3: L "add frame with other parent err=" & Hex(Err.Number) & " n=" & sc.GetVisualCount
    Err.Clear: sc.AddVisual a: L "add own child err=" & Hex(Err.Number) & " n=" & sc.GetVisualCount
    Err.Clear: a.AddVisual sc: L "add parent err=" & Hex(Err.Number) & " n=" & a.GetVisualCount
    Err.Clear: f2.AddVisual f2: L "add itself err=" & Hex(Err.Number) & " n=" & f2.GetVisualCount
    Err.Clear: L "typeof visual0=" & (TypeOf sc.GetVisual(0) Is Direct3DRMFrame3) & " err=" & Hex(Err.Number)
    ' animation defaults
    Dim an As Direct3DRMAnimation2
    Set an = rm.CreateAnimation
    L "anim opts=" & an.GetOptions
    Dim mt As Direct3DRMMaterial2, r As Single, g As Single, bb As Single
    Set mt = rm.CreateMaterial(5)
    Dim tex As Direct3DRMTexture3
    L "done"
End Sub
