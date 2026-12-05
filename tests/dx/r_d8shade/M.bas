Attribute VB_Name = "M"
' Phase 20.2 rd35: shaders on a device of Direct3D 8 (Phase 20.6: the VM with 3D acceleration) - a vertex shader
' (m4x4, the colors of the vertices), pixel shaders (tex, mov, mul, lrp, add, the constants), the pixels dumped
Public dx As New DirectX8, d3dx As New D3DX8, fo As Integer
Public dev As Direct3DDevice8
Private Type TLV
    x As Single
    y As Single
    z As Single
    rhw As Single
    c0 As Long
    c1 As Long
    u As Single
    v As Single
End Type
Private Type PV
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
Function Shader(src As String, ps As Boolean) As Long
    Dim b As D3DXBuffer, n As Long, a() As Long
    Set b = d3dx.AssembleShader(src, 0, Nothing)
    n = b.GetBufferSize() \ 4
    ReDim a(n - 1)
    d3dx.BufferGetData b, 0, 4, n, a(0)
    If ps Then Shader = dev.CreatePixelShader(a(0)) Else Shader = a(0)
End Function
Sub Dump(nm As String)
    Dim bb As Direct3DSurface8, lr As D3DLOCKED_RECT, px(63) As Long, y As Long, x As Long, s As String
    Set bb = dev.GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO)
    bb.LockRect lr, ByVal 0, 0
    L "== " & nm & " " & E()
    For y = 2 To 46 Step 4
        DXCopyMemory px(0), ByVal lr.pBits + y * lr.Pitch, 256
        s = ""
        For x = 2 To 63 Step 4
            s = s & Right$("00000" & Hex(px(x) And &HFFFFFF), 6) & " "
        Next
        L s
    Next
    bb.UnlockRect
End Sub
Sub Quad(q() As TLV, c0 As Long, c1 As Long)
    Dim i As Long
    For i = 0 To 3
        q(i).z = 0.5: q(i).rhw = 1
    Next
    q(0).x = 0: q(0).y = 0: q(0).u = 0: q(0).v = 0: q(0).c0 = c0: q(0).c1 = c1
    q(1).x = 64: q(1).y = 0: q(1).u = 1: q(1).v = 0: q(1).c0 = c1: q(1).c1 = c0
    q(2).x = 64: q(2).y = 48: q(2).u = 1: q(2).v = 1: q(2).c0 = c0: q(2).c1 = c1
    q(3).x = 0: q(3).y = 48: q(3).u = 0: q(3).v = 1: q(3).c0 = c1: q(3).c1 = c0
End Sub
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim d3d As Direct3D8, pp As D3DPRESENT_PARAMETERS, dm As D3DDISPLAYMODE
    Set d3d = dx.Direct3DCreate()
    d3d.GetAdapterDisplayMode 0, dm
    Form1.Show
    pp.Windowed = 1: pp.SwapEffect = D3DSWAPEFFECT_COPY: pp.BackBufferFormat = dm.Format
    pp.BackBufferWidth = 64: pp.BackBufferHeight = 48: pp.flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER
    Set dev = d3d.CreateDevice(0, D3DDEVTYPE_HAL, Form1.hWnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, pp)
    L "device " & E()
    Dim caps As D3DCAPS8
    dev.GetDeviceCaps caps
    L "caps vs=" & Hex(caps.VertexShaderVersion) & " ps=" & Hex(caps.PixelShaderVersion) & " consts=" & caps.MaxVertexShaderConst
    ' a texture of our own: 4 x 4 texels, red / green / blue / white
    Dim tx As Direct3DTexture8, lr As D3DLOCKED_RECT, row(3) As Long, i As Long, j As Long
    Set tx = dev.CreateTexture(4, 4, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED)
    L "tex " & E()
    tx.LockRect 0, lr, ByVal 0, 0
    For j = 0 To 3
        For i = 0 To 3
            row(i) = Choose(((i \ 2) + 2 * (j \ 2)) + 1, &HFFFF0000, &H8000FF00, &H400000FF, &HFFFFFFFF)
        Next
        DXCopyMemory ByVal lr.pBits + j * lr.Pitch, row(0), 16
    Next
    tx.UnlockRect 0
    dev.SetTexture 0, tx
    dev.SetRenderState D3DRS_LIGHTING, 0
    dev.SetRenderState D3DRS_CULLMODE, D3DCULL_NONE
    Dim q(3) As TLV
    Quad q, &HFF204060, &H80C0A080
    Dim fvf As Long
    fvf = D3DFVF_XYZRHW Or D3DFVF_DIFFUSE Or D3DFVF_SPECULAR Or D3DFVF_TEX1
    dev.SetVertexShader fvf
    Dim k(7) As Single
    k(0) = 0.5: k(1) = 1: k(2) = 0.25: k(3) = 1
    k(4) = 0.75: k(5) = 0.5: k(6) = 0.25: k(7) = 0.5
    dev.SetPixelShaderConstant 0, k(0), 2
    Dim src(6) As String, h As Long
    src(0) = "ps.1.1 tex t0 mov r0, t0"
    src(1) = "ps.1.1 mov r0, v0"
    src(2) = "ps.1.1 tex t0 mul r0, t0, c0"
    src(3) = "ps.1.1 tex t0 mov r1, v1 lrp r0, c1, t0, r1"
    src(4) = "ps.1.1 tex t0 add r0, t0, v0_bias"
    src(5) = "ps.1.1 tex t0 mul_x2 r0.rgb, t0, v0 +mov r0.a, t0.a"
    src(6) = "ps.1.1 tex t0 dp3_sat r0, t0_bx2, v0_bx2"
    For i = 0 To 6
        h = Shader(src(i), True)
        L "ps" & i & " " & E() & " " & (h <> 0)
        dev.Clear 0, ByVal 0, D3DCLEAR_TARGET, &H202020, 1, 0
        dev.BeginScene
        dev.SetPixelShader h
        dev.DrawPrimitiveUP D3DPT_TRIANGLEFAN, 2, q(0), Len(q(0))
        dev.EndScene
        dev.SetPixelShader 0
        Dump "ps" & i
        dev.DeletePixelShader h
    Next
    ' a vertex shader: the position by c0..c3 (a matrix of our own), the color of the vertex
    Dim decl(3) As Long, vsh As Long, fn() As Long, b As D3DXBuffer, n As Long
    decl(0) = &H20000000                       ' D3DVSD_STREAM(0)
    decl(1) = &H40020000                       ' D3DVSD_REG(D3DVSDE_POSITION, D3DVSDT_FLOAT3)
    decl(2) = &H40040005                       ' D3DVSD_REG(D3DVSDE_DIFFUSE, D3DVSDT_D3DCOLOR)
    decl(3) = -1                               ' D3DVSD_END()
    Set b = d3dx.AssembleShader("vs.1.1 m4x4 oPos, v0, c0 mul oD0, v5, c4", 0, Nothing)
    n = b.GetBufferSize() \ 4
    ReDim fn(n - 1)
    d3dx.BufferGetData b, 0, 4, n, fn(0)
    dev.CreateVertexShader decl(0), fn(0), vsh, 0
    L "vs " & E() & " " & ((vsh And 1) = 1)
    Dim m(19) As Single
    m(0) = 1: m(5) = 1: m(10) = 1: m(15) = 1           ' (rows of the matrix: x' = dp4(v, c0) ...)
    m(3) = 0: m(7) = 0
    m(16) = 1: m(17) = 0.5: m(18) = 1: m(19) = 1
    dev.SetVertexShaderConstant 0, m(0), 5
    Dim t(2) As PV
    t(0).x = -1: t(0).y = -1: t(0).z = 0.5: t(0).c = &HFFFF0000
    t(1).x = 0: t(1).y = 1: t(1).z = 0.5: t(1).c = &HFF00FF00
    t(2).x = 1: t(2).y = -1: t(2).z = 0.5: t(2).c = &HFF0000FF
    dev.SetTexture 0, Nothing
    dev.SetVertexShader vsh
    dev.Clear 0, ByVal 0, D3DCLEAR_TARGET, &H202020, 1, 0
    dev.BeginScene
    dev.DrawPrimitiveUP D3DPT_TRIANGLELIST, 1, t(0), Len(t(0))
    L "drawvs " & E()
    dev.EndScene
    Dump "vs"
    dev.DeleteVertexShader vsh
    L "end"
    Close #fo
    Unload Form1
End Sub
