Attribute VB_Name = "M"
' Phase 20.1 oracle rd20: Direct3D 7 IM, transformed and lit vertices (TL) on the RGB device of a 64x48 surface
Dim dx As New DirectX7
Dim dd As DirectDraw7, s As DirectDrawSurface7, d3d As Direct3D7, dev As Direct3DDevice7
Dim fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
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
    dev.Clear 1, rc(), D3DCLEAR_TARGET, c, 1, 0
End Sub
Sub TV(v As D3DTLVERTEX, x As Single, y As Single, z As Single, c As Long)
    dx.CreateD3DTLVertex x, y, z, 1, c, 0, 0, 0, v
End Sub
Sub Main()
    Dim d As DDSURFACEDESC2, vp As D3DVIEWPORT7, v(0 To 7) As D3DTLVERTEX, en As Direct3DEnumDevices, i As Long
    Dim cp As D3DDEVICEDESC7
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Set dd = dx.DirectDrawCreate("")
    dd.SetCooperativeLevel 0, DDSCL_NORMAL
    d.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    d.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN Or DDSCAPS_3DDEVICE Or DDSCAPS_SYSTEMMEMORY
    d.lWidth = 64: d.lHeight = 48
    Set s = dd.CreateSurface(d)
    L "surface " & E()
    Set d3d = dd.GetDirect3D
    L "d3d " & E()
    Set en = d3d.GetDevicesEnum
    L "devices " & en.GetCount & " " & E()
    For i = 1 To en.GetCount
        L "  " & en.GetName(i) & " | " & en.GetGuid(i) & " | " & en.GetDescription(i)
    Next
    Set dev = d3d.CreateDevice("IID_IDirect3DRGBDevice", s)
    L "device " & E() & " guid=" & dev.GetDeviceGuid
    dev.GetCaps cp
    L "caps devcaps=" & Hex(cp.lDevCaps) & " maxtex=" & cp.lMaxTextureWidth & "x" & cp.lMaxTextureHeight & " fvfcaps=" & Hex(cp.lFVFCaps) & " lights=" & cp.lMaxActiveLights & " " & E()
    dev.GetViewport vp
    L "viewport " & vp.lX & " " & vp.lY & " " & vp.lWidth & " " & vp.lHeight & " " & vp.minz & " " & vp.maxz & " " & E()
    Dim rs As Long
    For i = 1 To 152
        rs = -12345
        rs = dev.GetRenderState(i)
        If Err.Number = 0 Then
            If rs <> 0 Then L "rs " & i & " = " & rs
        Else
            Err.Clear
        End If
    Next
    Dim ts As Long, st As Long
    For st = 0 To 1
        For i = 1 To 24
            ts = dev.GetTextureStageState(st, i)
            If Err.Number = 0 Then
                If ts <> 0 Then L "tss " & st & " " & i & " = " & ts
            Else
                Err.Clear
            End If
        Next
    Next
    ' 1 Gouraud triangle (the default)
    Cls1 &H202020
    dev.BeginScene
    TV v(0), 5.5, 3.25, 0.5, &HFF0000: TV v(1), 58.75, 10.5, 0.5, &HFF00: TV v(2), 20.25, 44.5, 0.5, &HFF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    L "draw " & E()
    dev.EndScene
    Dump "gouraud"
    ' 2 flat
    Cls1 &H202020
    dev.SetRenderState D3DRENDERSTATE_SHADEMODE, D3DSHADE_FLAT
    dev.BeginScene
    TV v(0), 5.5, 3.25, 0.5, &HFF0000: TV v(1), 58.75, 10.5, 0.5, &HFF00: TV v(2), 20.25, 44.5, 0.5, &HFF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    TV v(0), 40, 30, 0.5, &H808080: TV v(1), 63, 30, 0.5, &HFFFF00: TV v(2), 50, 47, 0.5, &HFF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.EndScene
    dev.SetRenderState D3DRENDERSTATE_SHADEMODE, D3DSHADE_GOURAUD
    Dump "flat"
    ' 3 cull: counterclockwise (culled by default) and clockwise; cull none
    Cls1 0
    dev.BeginScene
    TV v(0), 2, 2, 0.5, &HFFFFFF: TV v(1), 2, 20, 0.5, &HFFFFFF: TV v(2), 20, 2, 0.5, &HFFFFFF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    TV v(0), 30, 2, 0.5, &HFF8000: TV v(1), 50, 2, 0.5, &HFF8000: TV v(2), 30, 20, 0.5, &HFF8000
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_CULLMODE, D3DCULL_NONE
    TV v(0), 2, 26, 0.5, &H80FF: TV v(1), 2, 46, 0.5, &H80FF: TV v(2), 20, 26, 0.5, &H80FF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_CULLMODE, D3DCULL_CW
    TV v(0), 30, 26, 0.5, &HFF00FF: TV v(1), 50, 26, 0.5, &HFF00FF: TV v(2), 30, 46, 0.5, &HFF00FF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    TV v(0), 40, 26, 0.5, &HFFFF: TV v(1), 40, 46, 0.5, &HFFFF: TV v(2), 60, 26, 0.5, &HFFFF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_CULLMODE, D3DCULL_CCW
    dev.EndScene
    Dump "cull"
    ' 4 strip and fan
    Cls1 0
    dev.SetRenderState D3DRENDERSTATE_CULLMODE, D3DCULL_NONE
    dev.BeginScene
    TV v(0), 2, 20, 0.5, &HFF0000: TV v(1), 2, 4, 0.5, &HFF00: TV v(2), 14, 20, 0.5, &HFF: TV v(3), 14, 4, 0.5, &HFFFF00: TV v(4), 26, 20, 0.5, &HFFFFFF
    dev.DrawPrimitive D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v(0), 5, D3DDP_DEFAULT
    TV v(0), 45, 24, 0.5, &HFFFFFF: TV v(1), 60, 24, 0.5, &HFF0000: TV v(2), 55, 38, 0.5, &HFF00: TV v(3), 40, 44, 0.5, &HFF: TV v(4), 32, 30, 0.5, &HFF00FF
    dev.DrawPrimitive D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, v(0), 5, D3DDP_DEFAULT
    dev.EndScene
    Dump "strip fan"
    ' 5 lines and points
    Cls1 0
    dev.BeginScene
    TV v(0), 1.5, 1.5, 0.5, &HFF0000: TV v(1), 60.5, 10.25, 0.5, &HFF
    TV v(2), 3, 40, 0.5, &HFF00: TV v(3), 30, 6, 0.5, &HFFFF00
    dev.DrawPrimitive D3DPT_LINELIST, D3DFVF_TLVERTEX, v(0), 4, D3DDP_DEFAULT
    TV v(0), 34, 44, 0.5, &HFFFFFF: TV v(1), 44, 20, 0.5, &HFF00FF: TV v(2), 62, 46, 0.5, &HFFFF: TV v(3), 62, 30, 0.5, &H808080
    dev.DrawPrimitive D3DPT_LINESTRIP, D3DFVF_TLVERTEX, v(0), 4, D3DDP_DEFAULT
    TV v(0), 10.4, 30.6, 0.5, &HFFFFFF: TV v(1), 12.5, 32.5, 0.5, &HFF0000: TV v(2), 14.6, 34.4, 0.5, &HFF00: TV v(3), 20, 40, 0.5, &HFF
    dev.DrawPrimitive D3DPT_POINTLIST, D3DFVF_TLVERTEX, v(0), 4, D3DDP_DEFAULT
    dev.EndScene
    Dump "lines points"
    ' 6 wireframe and point fill
    Cls1 0
    dev.BeginScene
    dev.SetRenderState D3DRENDERSTATE_FILLMODE, D3DFILL_WIREFRAME
    TV v(0), 3, 3, 0.5, &HFF0000: TV v(1), 30, 8, 0.5, &HFF00: TV v(2), 10, 40, 0.5, &HFF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_FILLMODE, D3DFILL_POINT
    TV v(0), 35, 3, 0.5, &HFF0000: TV v(1), 60, 8, 0.5, &HFF00: TV v(2), 40, 40, 0.5, &HFF
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID
    dev.EndScene
    Dump "wire point"
    ' 7 alpha blending with the vertex alpha
    Cls1 &H4080C0
    dev.BeginScene
    dev.SetRenderState D3DRENDERSTATE_ALPHABLENDENABLE, 1
    dev.SetRenderState D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA
    dev.SetRenderState D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA
    TV v(0), 2, 2, 0.5, &H80FF0000: TV v(1), 40, 2, 0.5, &H40FF0000: TV v(2), 2, 40, 0.5, &HFFFF0000
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE
    dev.SetRenderState D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE
    TV v(0), 30, 10, 0.5, &H404040: TV v(1), 62, 10, 0.5, &H808080: TV v(2), 30, 46, 0.5, &HC0C0C0
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_SRCBLEND, D3DBLEND_DESTCOLOR
    dev.SetRenderState D3DRENDERSTATE_DESTBLEND, D3DBLEND_ZERO
    TV v(0), 45, 30, 0.5, &HFF8040: TV v(1), 63, 47, 0.5, &HFF8040: TV v(2), 20, 47, 0.5, &HFF8040
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_ALPHABLENDENABLE, 0
    dev.EndScene
    Dump "alpha"
    ' 8 specular
    Cls1 0
    dev.BeginScene
    dev.SetRenderState D3DRENDERSTATE_SPECULARENABLE, 1
    dx.CreateD3DTLVertex 4, 4, 0.5, 1, &H400000, &H40, 0, 0, v(0)
    dx.CreateD3DTLVertex 60, 4, 0.5, 1, &H4000, &H8080, 0, 0, v(1)
    dx.CreateD3DTLVertex 4, 44, 0.5, 1, &H40, &HFFFFFF, 0, 0, v(2)
    dev.DrawPrimitive D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, v(0), 3, D3DDP_DEFAULT
    dev.SetRenderState D3DRENDERSTATE_SPECULARENABLE, 0
    dev.EndScene
    Dump "specular"
    L "end"
    Close #fo
End Sub
