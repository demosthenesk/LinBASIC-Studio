Attribute VB_Name = "M"
' Phase 20.2 rd34: the shader assembler of D3DX8 (the tokens of vs.1.1 / ps.1.x, as dx8vb.dll's D3DXAssembleShader)
Public d3dx As New D3DX8, fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function E() As String
    E = Err.Number & IIf(Err.Number <> 0, " " & Hex(Err.Number), "")
    Err.Clear
End Function
Sub Asm(nm As String, src As String)
    Dim b As D3DXBuffer, n As Long, a() As Long, i As Long, s As String, er As String, cb As D3DXBuffer
    On Error Resume Next
    Err.Clear
    Set b = d3dx.AssembleShader(src, 0, cb, er)
    s = nm & " " & E()
    If Not b Is Nothing Then
        n = b.GetBufferSize() \ 4
        ReDim a(n - 1)
        d3dx.BufferGetData b, 0, 4, n, a(0)
        s = s & " n=" & n & ":"
        For i = 0 To n - 1
            s = s & " " & Hex(a(i))
        Next
    Else
        s = s & " (" & Len(er) & ")"
    End If
    If Not cb Is Nothing Then
        n = cb.GetBufferSize() \ 4
        ReDim a(n - 1)
        d3dx.BufferGetData cb, 0, 4, n, a(0)
        s = s & " consts:"
        For i = 0 To n - 1
            s = s & " " & Hex(a(i))
        Next
    End If
    L s
End Sub
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Asm "ps0", "ps.1.0 tex t0 mov r0,t0"
    Asm "ps1", "ps.1.1 tex t0 tex t1 lrp r0,v1,r1,t0"
    Asm "ps2", "ps.1.1 tex t0 tex t1 mad r0,t1,r1,v1"
    Asm "ps3", "ps.1.1 tex t0 mul r1,c0,t0 add r0, r1, v0"
    Asm "ps4", "ps.1.1" & vbCrLf & "def c2, 1.0, 0.5, 0.25, 0" & vbCrLf & "tex t0" & vbCrLf & "mul_x2 r0.rgb, t0, c2" & vbCrLf & "+mov r0.a, v0.a"
    Asm "ps5", "ps.1.1 tex t0 tex t1 dp3_sat r0, t0_bx2, t1_bx2"
    Asm "ps6", "ps.1.1 tex t0 sub r0, 1-t0, v0_bias"
    Asm "ps7", "ps.1.1 tex t0 cnd r0, r0.a, t0, v0"
    Asm "vs0", "vs.1.1" & vbCrLf & "dp4 oPos.x, v0, c0" & vbCrLf & "dp4 oPos.y, v0, c1" & vbCrLf & "dp4 oPos.z, v0, c2" & vbCrLf & "dp4 oPos.w, v0, c3" & vbCrLf & "mov oD0, v5"
    Asm "vs1", "vs.1.0" & vbCrLf & "; a comment" & vbCrLf & "mov r0.x, v0.x" & vbCrLf & "mov r0.yw, c4.w" & vbCrLf & "add r4.x, r4.x, -c7.x" & vbCrLf & "frc r4.xy, r4.x" & vbCrLf & "m4x4 oPos, r0, c0" & vbCrLf & "mul oD0, r5.x, c4.z"
    Asm "vs2", "vs.1.1 mov a0.x, v1.x" & vbCrLf & "mov r1, c[a0.x + 10]" & vbCrLf & "rsq r2.w, r1.w" & vbCrLf & "lit r3, r1" & vbCrLf & "mov oT0.xy, v7" & vbCrLf & "mov oFog.x, r2.w" & vbCrLf & "mov oPos, v0"
    Asm "vs3", "vs.1.1 def c5, 1, 2, 3, 4 mov oPos, c5 expp r1, v0.w logp r2, v0.x dst r3, r1, r2 sge r4, r1, r2 slt r5, r1, -r2.yzwx"
    Asm "vs4", "vs.1.1 def c3, 0.5, -1, 0, 1 def c9, 2, 2, 2, 2 mov oPos, c3 mov oD0, c9"
    Asm "bad1", "ps.1.1 tex t0 foo r0, t0"
    Asm "bad2", "vs.1.1 mov r0"
    L "end"
    Close #fo
End Sub
