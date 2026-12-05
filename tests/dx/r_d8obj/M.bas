Attribute VB_Name = "M"
' Phase 20.2 oracle rd30: DirectX 8 for VB - the objects, Direct3D8 (adapters, caps, devices), D3DX8 math
Public dx As New DirectX8
Public fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function F4(x As Single) As String
    F4 = Replace(Format(x, "0.0000"), ",", ".")
End Function
Sub M4(nm As String, m As D3DMATRIX)
    L nm & " " & F4(m.m11) & " " & F4(m.m12) & " " & F4(m.m13) & " " & F4(m.m14) & " | " & F4(m.m21) & " " & F4(m.m22) & " " & F4(m.m23) & " " & F4(m.m24) & " | " & _
        F4(m.m31) & " " & F4(m.m32) & " " & F4(m.m33) & " " & F4(m.m34) & " | " & F4(m.m41) & " " & F4(m.m42) & " " & F4(m.m43) & " " & F4(m.m44)
End Sub
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim d3d As Direct3D8, n As Long, id As D3DADAPTER_IDENTIFIER8, dm As D3DDISPLAYMODE, caps As D3DCAPS8, i As Long, s As String
    L "typename " & TypeName(dx)
    Set d3d = dx.Direct3DCreate()
    L "create " & E() & " " & TypeName(d3d)
    n = d3d.GetAdapterCount
    L "adapters " & n & " " & E()
    d3d.GetAdapterIdentifier 0, 0, id
    s = ""
    For i = 0 To 511
        If id.Description(i) = 0 Then Exit For
        s = s & Chr$(id.Description(i))
    Next
    L "identifier " & E() & " desc=" & (Len(s) > 0) & " vendor=" & (id.VendorId <> 0)
    d3d.GetAdapterDisplayMode 0, dm
    L "mode " & E() & " " & (dm.Width > 0) & " " & (dm.Height > 0) & " fmt=" & dm.Format
    n = d3d.GetAdapterModeCount(0)
    L "modecount " & (n > 0) & " " & E()
    d3d.GetDeviceCaps 0, D3DDEVTYPE_HAL, caps
    L "caps hal " & E() & " type=" & caps.DeviceType & " maxtex=" & caps.MaxTextureWidth & " lights=" & caps.MaxActiveLights & " fvf=" & Hex(caps.FVFCaps) & " vs=" & Hex(caps.VertexShaderVersion)
    d3d.GetDeviceCaps 0, D3DDEVTYPE_REF, caps
    L "caps ref " & E() & " type=" & caps.DeviceType
    L "check hal " & d3d.CheckDeviceType(0, D3DDEVTYPE_HAL, dm.Format, dm.Format, 1) & " " & E()
    L "check fmt " & d3d.CheckDeviceFormat(0, D3DDEVTYPE_HAL, dm.Format, 0, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8) & " " & E()
    L "check depth " & d3d.CheckDepthStencilMatch(0, D3DDEVTYPE_HAL, dm.Format, dm.Format, D3DFMT_D16) & " " & E()
    Form1.Show
    DoEvents
    Dim pp As D3DPRESENT_PARAMETERS, dev As Direct3DDevice8
    pp.Windowed = 1
    pp.SwapEffect = D3DSWAPEFFECT_COPY_VSYNC
    pp.BackBufferFormat = dm.Format
    pp.EnableAutoDepthStencil = 1
    pp.AutoDepthStencilFormat = D3DFMT_D16
    Set dev = d3d.CreateDevice(0, D3DDEVTYPE_HAL, Form1.hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, pp)
    L "device hal " & E() & " " & (dev Is Nothing)
    If dev Is Nothing Then
        Set dev = d3d.CreateDevice(0, D3DDEVTYPE_REF, Form1.hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, pp)
        L "device ref " & E() & " " & (dev Is Nothing)
    End If
    ' D3DX8 math
    Dim m As D3DMATRIX, m2 As D3DMATRIX, v As D3DVECTOR, v2 As D3DVECTOR, q As D3DQUATERNION
    D3DXMatrixIdentity m: M4 "identity", m
    D3DXMatrixRotationY m, 0.5: M4 "rotY", m
    D3DXMatrixRotationX m2, 0.3: M4 "rotX", m2
    D3DXMatrixMultiply m, m, m2: M4 "mul", m
    D3DXMatrixLookAtLH m, vec(0, 3, -5), vec(0, 0, 0), vec(0, 1, 0): M4 "lookatLH", m
    D3DXMatrixPerspectiveFovLH m, 3.14159 / 4, 1.333, 1, 100: M4 "persp", m
    D3DXMatrixTranslation m, 1, 2, 3: M4 "trans", m
    D3DXMatrixScaling m, 2, 3, 4: M4 "scale", m
    D3DXMatrixRotationYawPitchRoll m, 0.1, 0.2, 0.3: M4 "ypr", m
    D3DXMatrixInverse m2, 0, m: M4 "inverse", m2
    v = vec(1, 2, 2)
    L "len " & F4(D3DXVec3Length(v)) & " dot " & F4(D3DXVec3Dot(v, vec(3, 0, 1)))
    D3DXVec3Normalize v2, v: L "norm " & F4(v2.x) & " " & F4(v2.y) & " " & F4(v2.z)
    D3DXVec3Cross v2, v, vec(0, 0, 1): L "cross " & F4(v2.x) & " " & F4(v2.y) & " " & F4(v2.z)
    D3DXMatrixRotationY m, 0.5
    D3DXVec3TransformCoord v2, v, m: L "tcoord " & F4(v2.x) & " " & F4(v2.y) & " " & F4(v2.z)
    D3DXQuaternionRotationYawPitchRoll q, 0.1, 0.2, 0.3: L "quat " & F4(q.x) & " " & F4(q.y) & " " & F4(q.z) & " " & F4(q.w)
    L "argb " & Hex(D3DColorARGB(128, 255, 64, 32)) & " rgba " & Hex(D3DColorRGBA(255, 64, 32, 128)) & " xrgb " & Hex(D3DColorXRGB(1, 2, 3))
    Dim dxx As New D3DX8
    L "d3dx " & TypeName(dxx) & " " & E()
    L "end"
    Close #fo
    Unload Form1
End Sub
Function vec(x As Single, y As Single, z As Single) As D3DVECTOR
    vec.x = x: vec.y = y: vec.z = z
End Function
