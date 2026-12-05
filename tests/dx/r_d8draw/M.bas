Attribute VB_Name = "M"
' Phase 20.2 rd32: a Direct3D 8 device draws (Phase 20.6: the VM with 3D acceleration, its card) - buffers, transforms, a dump
Public dx As New DirectX8, d3dx As New D3DX8, fo As Integer
Private Type CV
    x As Single
    y As Single
    z As Single
    c As Long
End Type
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function vec(x As Single, y As Single, z As Single) As D3DVECTOR
    vec.x = x: vec.y = y: vec.z = z
End Function
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim d3d As Direct3D8, dev As Direct3DDevice8, pp As D3DPRESENT_PARAMETERS, dm As D3DDISPLAYMODE
    Set d3d = dx.Direct3DCreate()
    d3d.GetAdapterDisplayMode 0, dm
    Form1.Show
    pp.Windowed = 1: pp.SwapEffect = D3DSWAPEFFECT_COPY: pp.BackBufferFormat = dm.Format
    pp.BackBufferWidth = 64: pp.BackBufferHeight = 48: pp.flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER
    Set dev = d3d.CreateDevice(0, D3DDEVTYPE_HAL, Form1.hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, pp)
    L "device " & E()
    Dim v(2) As CV, w(2) As CV, vb As Direct3DVertexBuffer8, n As Long
    v(0).x = -1: v(0).y = -1: v(0).c = &HFFFF0000
    v(1).x = 0: v(1).y = 1: v(1).c = &HFF00FF00
    v(2).x = 1: v(2).y = -1: v(2).c = &HFF0000FF
    n = Len(v(0))
    Set vb = dev.CreateVertexBuffer(n * 3, 0, D3DFVF_XYZ Or D3DFVF_DIFFUSE, D3DPOOL_DEFAULT)
    L "vb " & E() & " len " & n
    L "setdata " & D3DVertexBuffer8SetData(vb, 0, n * 3, 0, v(0)) & " " & E()
    L "getdata " & D3DVertexBuffer8GetData(vb, 0, n * 3, 0, w(0)) & " " & E() & " " & w(1).y & " " & Hex(w(2).c)
    Dim m As D3DMATRIX
    D3DXMatrixIdentity m
    dev.SetTransform D3DTS_WORLD, m
    D3DXMatrixLookAtLH m, vec(0, 0, -3), vec(0, 0, 0), vec(0, 1, 0)
    dev.SetTransform D3DTS_VIEW, m
    D3DXMatrixPerspectiveFovLH m, 3.14159 / 4, 1, 1, 100
    dev.SetTransform D3DTS_PROJECTION, m
    dev.SetRenderState D3DRS_CULLMODE, D3DCULL_NONE
    dev.SetRenderState D3DRS_LIGHTING, 0
    dev.Clear 0, ByVal 0, D3DCLEAR_TARGET, &H202020, 1, 0
    L "clear " & E()
    dev.BeginScene
    dev.SetStreamSource 0, vb, n
    dev.SetVertexShader D3DFVF_XYZ Or D3DFVF_DIFFUSE
    dev.DrawPrimitive D3DPT_TRIANGLELIST, 0, 1
    L "draw " & E()
    dev.DrawPrimitiveUP D3DPT_TRIANGLELIST, 1, v(0), n
    L "drawup " & E()
    dev.EndScene
    Dim bb As Direct3DSurface8, lr As D3DLOCKED_RECT, px(63) As Long, y As Long, x As Long, s As String
    Set bb = dev.GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO)
    bb.LockRect lr, ByVal 0, 0
    L "lock " & E() & " pitch " & lr.Pitch
    For y = 0 To 47 Step 4
        DXCopyMemory px(0), ByVal lr.pBits + y * lr.Pitch, 256
        s = ""
        For x = 0 To 63 Step 4
            s = s & Right$("00000" & Hex(px(x) And &HFFFFFF), 6) & " "
        Next
        L s
    Next
    bb.UnlockRect
    dev.Present ByVal 0, ByVal 0, 0, ByVal 0
    L "present " & E()
    L "end"
    Close #fo
    Unload Form1
End Sub
