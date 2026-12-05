Attribute VB_Name = "M"
' Phase 20.1 oracle rd21: Direct3D 7 IM, transforms, lights, materials, the z-buffer, lit vertices (64x48)
Dim dx As New DirectX7
Dim dd As DirectDraw7, s As DirectDrawSurface7, z As DirectDrawSurface7, d3d As Direct3D7, dev As Direct3DDevice7
Dim fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Function F3(v As Single) As String
    F3 = Replace(Format(v, "0.0000"), ",", ".")
End Function
Sub Dump(nm As String)
    Dim d As DDSURFACEDESC2, r As RECT, x As Long, y As Long, ln As String, v As Long
    s.Lock r, d, DDLOCK_WAIT, 0
    L "== " & nm
    For y = 0 To 47
        ln = ""
        For x = 0 To 63
            v = s.GetLockedPixel(x, y) And &HFFFFFF
            ln = ln & Right$("00000" & Hex(v), 6) & " "
        Next
        L RTrim$(ln)
    Next
    s.Unlock r
End Sub
Sub Cls1(c As Long)
    Dim rc(0) As D3DRECT
    rc(0).x1 = 0: rc(0).y1 = 0: rc(0).x2 = 64: rc(0).y2 = 48
    dev.Clear 1, rc(), D3DCLEAR_TARGET Or D3DCLEAR_ZBUFFER, c, 1, 0
End Sub
Sub M4(nm As String, m As D3DMATRIX)
    L nm & " " & F3(m.rc11) & " " & F3(m.rc12) & " " & F3(m.rc13) & " " & F3(m.rc14) & " | " & F3(m.rc21) & " " & F3(m.rc22) & " " & F3(m.rc23) & " " & F3(m.rc24) & " | " & F3(m.rc31) & " " & F3(m.rc32) & " " & F3(m.rc33) & " " & F3(m.rc34) & " | " & F3(m.rc41) & " " & F3(m.rc42) & " " & F3(m.rc43) & " " & F3(m.rc44)
End Sub
Sub Quad(v() As D3DVERTEX, i As Long, x0 As Single, y0 As Single, x1 As Single, y1 As Single, zz As Single)
    ' a quad facing -z (towards a camera at -z) as two triangles, normal (0, 0, -1)
    dx.CreateD3DVertex x0, y0, zz, 0, 0, -1, 0, 1, v(i)
    dx.CreateD3DVertex x0, y1, zz, 0, 0, -1, 0, 0, v(i + 1)
    dx.CreateD3DVertex x1, y0, zz, 0, 0, -1, 1, 1, v(i + 2)
    dx.CreateD3DVertex x1, y0, zz, 0, 0, -1, 1, 1, v(i + 3)
    dx.CreateD3DVertex x0, y1, zz, 0, 0, -1, 0, 0, v(i + 4)
    dx.CreateD3DVertex x1, y1, zz, 0, 0, -1, 1, 0, v(i + 5)
End Sub
Sub Grid(v() As D3DVERTEX, n As Long, zz As Single)
    ' n x n quads over -1..1
    Dim i As Long, j As Long, k As Long, a As Single, b As Single, st As Single
    st = 2 / n
    k = 0
    For j = 0 To n - 1
        For i = 0 To n - 1
            a = -1 + i * st: b = -1 + j * st
            Quad v(), k, a, b, a + st, b + st, zz
            k = k + 6
        Next
    Next
End Sub
Sub Main()
    Dim d As DDSURFACEDESC2, vp As D3DVIEWPORT7, en As Direct3DEnumPixelFormats, i As Long, pf As DDPIXELFORMAT
    Dim mw As D3DMATRIX, mv As D3DMATRIX, mp As D3DMATRIX, m As D3DMATRIX, mat As D3DMATERIAL7, lt As D3DLIGHT7
    Dim v(0 To 6 * 64 - 1) As D3DVERTEX, lv(0 To 5) As D3DLVERTEX, vis As Long, cen As D3DVECTOR, r As Single
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Set dd = dx.DirectDrawCreate("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 64: d.lHeight = 48
    Set s = dd.CreateSurface(d)
    Set d3d = dd.GetDirect3D
    Set en = d3d.GetEnumZBufferFormats("IID_IDirect3DRGBDevice")
    L "zformats " & en.GetCount & " " & E()
    For i = 1 To en.GetCount
        en.GetItem i, pf
        L "  flags=" & Hex(pf.lFlags) & " bits=" & pf.lZBufferBitDepth & " rgbbits=" & pf.lRGBBitCount & " mask=" & Hex(pf.lZBitMask)
    Next
    en.GetItem 1, pf
    Dim zd As DDSURFACEDESC2
    zd.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT Or DDSD_PIXELFORMAT
    zd.ddsCaps.lCaps = DDSCAPS_ZBUFFER Or DDSCAPS_SYSTEMMEMORY
    zd.lWidth = 64: zd.lHeight = 48
    zd.ddpfPixelFormat = pf
    Set z = dd.CreateSurface(zd)
    L "zsurface " & E()
    s.AddAttachedSurface z
    L "attach " & E()
    Set dev = d3d.CreateDevice("IID_IDirect3DRGBDevice", s)
    L "device " & E() & " zenable=" & dev.GetRenderState(D3DRENDERSTATE_ZENABLE)
    ' transforms
    dx.IdentityMatrix mw
    dx.ViewMatrix mv, MakeVector(0, 0, -3), MakeVector(0, 0, 0), MakeVector(0, 1, 0), 0
    dx.ProjectionMatrix mp, 1, 10, 3.14159 / 3
    M4 "view", mv
    M4 "proj", mp
    dev.SetTransform D3DTRANSFORMSTATE_WORLD, mw
    dev.SetTransform D3DTRANSFORMSTATE_VIEW, mv
    dev.SetTransform D3DTRANSFORMSTATE_PROJECTION, mp
    dx.RotateZMatrix m, 0.5
    dev.MultiplyTransform D3DTRANSFORMSTATE_WORLD, m
    dev.GetTransform D3DTRANSFORMSTATE_WORLD, m
    M4 "world*rz", m
    dev.SetTransform D3DTRANSFORMSTATE_WORLD, mw
    cen.x = 0: cen.y = 0: cen.z = 0: r = 0.5
    vis = dev.ComputeSphereVisibility(cen, r)
    L "visible center " & Hex(vis) & " " & E()
    cen.x = 50: vis = dev.ComputeSphereVisibility(cen, r)
    L "visible right " & Hex(vis) & " " & E()
    cen.x = 0: cen.z = -10: vis = dev.ComputeSphereVisibility(cen, r)
    L "visible behind " & Hex(vis) & " " & E()
    ' 1 a quad, no lights (black but ambient 0): lighting on, material red, ambient render state gray
    mat.diffuse.r = 1: mat.diffuse.g = 0.2: mat.diffuse.b = 0.1: mat.diffuse.a = 1
    mat.ambient.r = 0.5: mat.ambient.g = 0.5: mat.ambient.b = 1
    dev.SetMaterial mat
    dev.SetRenderState D3DRENDERSTATE_AMBIENT, &H404040
    Grid v(), 1, 0
    Cls1 &H102030
    dev.BeginScene
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_VERTEX, v(0), 6, D3DDP_DEFAULT
    L "draw ambient " & E()
    dev.EndScene
    Dump "ambient"
    ' 2 a directional light from the upper left front, the grid 4x4
    lt.dltType = D3DLIGHT_DIRECTIONAL
    lt.diffuse.r = 1: lt.diffuse.g = 1: lt.diffuse.b = 1
    lt.direction.x = 0.5: lt.direction.y = -0.5: lt.direction.z = 1
    dev.SetLight 0, lt
    dev.LightEnable 0, True
    L "light " & E()
    Dim lt2 As D3DLIGHT7
    dev.GetLight 0, lt2
    L "getlight " & lt2.dltType & " " & F3(lt2.direction.x) & " " & F3(lt2.range) & " " & F3(lt2.attenuation0) & " " & E()
    Grid v(), 4, 0
    Cls1 &H102030
    dev.BeginScene
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_VERTEX, v(0), 6 * 16, D3DDP_DEFAULT
    dev.EndScene
    Dump "directional"
    ' 3 a point light in front, attenuation, the grid 8x8, ambient 0
    dev.LightEnable 0, False
    dev.SetRenderState D3DRENDERSTATE_AMBIENT, 0
    Dim lp As D3DLIGHT7
    lp.dltType = D3DLIGHT_POINT
    lp.diffuse.r = 1: lp.diffuse.g = 1: lp.diffuse.b = 1
    lp.position.x = 0.3: lp.position.y = 0.2: lp.position.z = -0.6
    lp.range = 5: lp.attenuation0 = 0.2: lp.attenuation1 = 0.5: lp.attenuation2 = 0
    dev.SetLight 1, lp
    dev.LightEnable 1, True
    Grid v(), 8, 0
    Cls1 &H102030
    dev.BeginScene
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_VERTEX, v(0), 6 * 64, D3DDP_DEFAULT
    dev.EndScene
    Dump "point"
    ' 4 specular (power 10) of the point light
    mat.specular.r = 1: mat.specular.g = 1: mat.specular.b = 1: mat.power = 10
    dev.SetMaterial mat
    dev.SetRenderState D3DRENDERSTATE_SPECULARENABLE, 1
    lp.specular.r = 1: lp.specular.g = 1: lp.specular.b = 1
    dev.SetLight 1, lp
    Cls1 &H102030
    dev.BeginScene
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_VERTEX, v(0), 6 * 64, D3DDP_DEFAULT
    dev.EndScene
    Dump "specular"
    dev.SetRenderState D3DRENDERSTATE_SPECULARENABLE, 0
    ' 5 a spot light
    dev.LightEnable 1, False
    Dim ls As D3DLIGHT7
    ls.dltType = D3DLIGHT_SPOT
    ls.diffuse.r = 1: ls.diffuse.g = 1: ls.diffuse.b = 0.5
    ls.position.x = 0: ls.position.y = 0: ls.position.z = -1.5
    ls.direction.x = 0.2: ls.direction.y = 0.1: ls.direction.z = 1
    ls.range = 10: ls.attenuation0 = 1: ls.falloff = 1: ls.theta = 0.3: ls.phi = 0.8
    dev.SetLight 2, ls
    dev.LightEnable 2, True
    Cls1 &H102030
    dev.BeginScene
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_VERTEX, v(0), 6 * 64, D3DDP_DEFAULT
    dev.EndScene
    Dump "spot"
    dev.LightEnable 2, False
    ' 6 the z-buffer: two quads crossing, rotated; lighting off (vertex color white: D3DVERTEX has no color)
    dev.SetRenderState D3DRENDERSTATE_LIGHTING, 0
    Cls1 &H102030
    dev.BeginScene
    dx.CreateD3DLVertex -1, -1, 0.5, &HFF0000, 0, 0, 0, lv(0)
    dx.CreateD3DLVertex -1, 1, -0.5, &HFF0000, 0, 0, 0, lv(1)
    dx.CreateD3DLVertex 1, -1, 0.5, &HFFFF00, 0, 0, 0, lv(2)
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_LVERTEX, lv(0), 3, D3DDP_DEFAULT
    dx.CreateD3DLVertex -1, -0.8, -0.3, &HFF, 0, 0, 0, lv(0)
    dx.CreateD3DLVertex -0.2, 1, 0.6, &HFF, 0, 0, 0, lv(1)
    dx.CreateD3DLVertex 1, -0.5, 0.2, &HFFFF, 0, 0, 0, lv(2)
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_LVERTEX, lv(0), 3, D3DDP_DEFAULT
    L "draw lvertex " & E()
    dev.EndScene
    Dump "zbuffer"
    ' 7 the same without the z-buffer test; clipping by the near plane
    dev.SetRenderState D3DRENDERSTATE_ZENABLE, 0
    Cls1 &H102030
    dev.BeginScene
    dx.CreateD3DLVertex -1, -1, 0.5, &HFF0000, 0, 0, 0, lv(0)
    dx.CreateD3DLVertex -1, 1, -0.5, &HFF0000, 0, 0, 0, lv(1)
    dx.CreateD3DLVertex 1, -1, 0.5, &HFFFF00, 0, 0, 0, lv(2)
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_LVERTEX, lv(0), 3, D3DDP_DEFAULT
    dx.CreateD3DLVertex -0.5, -0.5, -2.5, &HFFFFFF, 0, 0, 0, lv(0)
    dx.CreateD3DLVertex 0, 0.8, 1, &HFF00FF, 0, 0, 0, lv(1)
    dx.CreateD3DLVertex 0.8, -0.4, 1, &HFF00, 0, 0, 0, lv(2)
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_LVERTEX, lv(0), 3, D3DDP_DEFAULT
    dev.EndScene
    Dump "noz clip"
    dev.SetRenderState D3DRENDERSTATE_ZENABLE, 1
    ' 8 a viewport in the middle
    vp.lX = 16: vp.lY = 12: vp.lWidth = 32: vp.lHeight = 24: vp.minz = 0: vp.maxz = 1
    Cls1 &H102030
    dev.SetViewport vp
    L "setviewport " & E()
    Dim rc(0) As D3DRECT
    dev.Clear 0, rc(), D3DCLEAR_TARGET, &H404040, 1, 0
    L "clear 0 " & E()
    dev.BeginScene
    dx.CreateD3DLVertex -1.5, -1, 0, &HFF0000, 0, 0, 0, lv(0)
    dx.CreateD3DLVertex 0, 1.5, 0, &HFF00, 0, 0, 0, lv(1)
    dx.CreateD3DLVertex 1.5, -1, 0, &HFF, 0, 0, 0, lv(2)
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_LVERTEX, lv(0), 3, D3DDP_DEFAULT
    dev.EndScene
    Dump "viewport"
    L "end"
    Close #fo
End Sub
Function MakeVector(x As Single, y As Single, z As Single) As D3DVECTOR
    MakeVector.x = x: MakeVector.y = y: MakeVector.z = z
End Function
