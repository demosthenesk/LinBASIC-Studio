Attribute VB_Name = "M"
' Phase 20.2 oracle rd31: the D3DX math of DirectX 8 for VB (the modules of dx8vb.dll)
Public fo As Integer
Sub L(t As String)
    Print #fo, t
End Sub
Function F4(x As Single) As String
    F4 = Replace(Format(x, "0.0000"), ",", ".")
End Function
Sub M4(nm As String, m As D3DMATRIX)
    L nm & " " & F4(m.m11) & " " & F4(m.m12) & " " & F4(m.m13) & " " & F4(m.m14) & " | " & F4(m.m21) & " " & F4(m.m22) & " " & F4(m.m23) & " " & F4(m.m24) & " | " & _
        F4(m.m31) & " " & F4(m.m32) & " " & F4(m.m33) & " " & F4(m.m34) & " | " & F4(m.m41) & " " & F4(m.m42) & " " & F4(m.m43) & " " & F4(m.m44)
End Sub
Function vec(x As Single, y As Single, z As Single) As D3DVECTOR
    vec.x = x: vec.y = y: vec.z = z
End Function
Function V3(v As D3DVECTOR) As String
    V3 = F4(v.x) & " " & F4(v.y) & " " & F4(v.z)
End Function
Sub Main()
    fo = FreeFile
    Open App.Path & "\out.txt" For Output As #fo
    On Error Resume Next
    Dim m As D3DMATRIX, m2 As D3DMATRIX, v As D3DVECTOR, v2 As D3DVECTOR, q As D3DQUATERNION, q2 As D3DQUATERNION, q3 As D3DQUATERNION
    Dim p As D3DPLANE, v4 As D3DVECTOR4, c As D3DCOLORVALUE, c2 As D3DCOLORVALUE, vv As D3DVECTOR2, vp As D3DVIEWPORT8, det As Single, ang As Single
    D3DXMatrixLookAtRH m, vec(1, 3, -5), vec(0, 0, 0), vec(0, 1, 0): M4 "lookatRH", m
    D3DXMatrixPerspectiveFovRH m, 1, 0.75, 1, 50: M4 "fovRH", m
    D3DXMatrixPerspectiveLH m, 2, 1.5, 1, 50: M4 "perspLH", m
    D3DXMatrixPerspectiveRH m, 2, 1.5, 1, 50: M4 "perspRH", m
    D3DXMatrixPerspectiveOffCenterLH m, -1, 2, -1, 1, 1, 50: M4 "offLH", m
    D3DXMatrixOrthoLH m, 4, 3, 1, 50: M4 "orthoLH", m
    D3DXMatrixOrthoRH m, 4, 3, 1, 50: M4 "orthoRH", m
    D3DXMatrixOrthoOffCenterLH m, -1, 3, -2, 1, 1, 50: M4 "orthoOffLH", m
    D3DXMatrixRotationAxis m, vec(1, 1, 0), 0.7: M4 "axis", m
    D3DXQuaternionRotationAxis q, vec(0, 1, 1), 0.9: L "qaxis " & F4(q.x) & " " & F4(q.y) & " " & F4(q.z) & " " & F4(q.w)
    D3DXMatrixRotationQuaternion m, q: M4 "rotq", m
    D3DXQuaternionRotationMatrix q2, m: L "qmat " & F4(q2.x) & " " & F4(q2.y) & " " & F4(q2.z) & " " & F4(q2.w)
    D3DXQuaternionRotationYawPitchRoll q2, 0.4, 0.1, -0.2
    D3DXQuaternionMultiply q3, q, q2: L "qmul " & F4(q3.x) & " " & F4(q3.y) & " " & F4(q3.z) & " " & F4(q3.w)
    D3DXQuaternionSlerp q3, q, q2, 0.3: L "slerp " & F4(q3.x) & " " & F4(q3.y) & " " & F4(q3.z) & " " & F4(q3.w)
    D3DXQuaternionToAxisAngle q, v, ang: L "toaxis " & V3(v) & " " & F4(ang)
    D3DXMatrixTransformation m, vec(1, 0, 0), q2, vec(2, 2, 2), vec(0, 1, 0), q, vec(5, 6, 7): M4 "transformation", m
    D3DXMatrixAffineTransformation m, 2, vec(0, 1, 0), q, vec(5, 6, 7): M4 "affine", m
    p.a = 0: p.b = 1: p.c = 0: p.d = 0
    v4.x = 1: v4.y = 4: v4.z = 2: v4.w = 1
    D3DXMatrixShadow m, v4, p: M4 "shadow", m
    p.a = 1: p.b = 1: p.c = 0: p.d = -2
    D3DXMatrixReflect m, p: M4 "reflect", m
    D3DXPlaneFromPoints p, vec(0, 0, 0), vec(1, 0, 0), vec(0, 0, 1): L "plane3 " & F4(p.a) & " " & F4(p.b) & " " & F4(p.c) & " " & F4(p.d)
    D3DXPlaneFromPointNormal p, vec(0, 2, 0), vec(0, 2, 0): L "planepn " & F4(p.a) & " " & F4(p.b) & " " & F4(p.c) & " " & F4(p.d)
    L "dotcoord " & F4(D3DXPlaneDotCoord(p, vec(1, 3, 1)))
    D3DXMatrixRotationZ m, 0.5
    D3DXPlaneTransform p, p, m: L "planexf " & F4(p.a) & " " & F4(p.b) & " " & F4(p.c) & " " & F4(p.d)
    D3DXVec3Hermite v, vec(0, 0, 0), vec(1, 0, 0), vec(1, 1, 0), vec(0, 1, 0), 0.4: L "hermite " & V3(v)
    D3DXVec3CatmullRom v, vec(0, 0, 0), vec(1, 0, 0), vec(1, 1, 0), vec(0, 1, 1), 0.4: L "catmull " & V3(v)
    D3DXVec3BaryCentric v, vec(0, 0, 0), vec(4, 0, 0), vec(0, 4, 0), 0.25, 0.5: L "bary " & V3(v)
    D3DXMatrixRotationY m, 0.3
    D3DXVec3Transform v4, vec(1, 2, 3), m: L "vtrans " & F4(v4.x) & " " & F4(v4.y) & " " & F4(v4.z) & " " & F4(v4.w)
    D3DXVec3TransformNormal v, vec(1, 2, 3), m: L "vnormal " & V3(v)
    vp.x = 0: vp.y = 0: vp.Width = 640: vp.Height = 480: vp.MinZ = 0: vp.MaxZ = 1
    D3DXMatrixPerspectiveFovLH m2, 0.8, 0.75, 1, 100
    D3DXMatrixIdentity m
    Dim mv As D3DMATRIX
    D3DXMatrixLookAtLH mv, vec(0, 0, -10), vec(0, 0, 0), vec(0, 1, 0)
    D3DXVec3Project v, vec(1, 2, 3), vp, m2, mv, m: L "project " & V3(v)
    D3DXVec3Unproject v2, v, vp, m2, mv, m: L "unproject " & V3(v2)
    D3DXMatrixRotationYawPitchRoll m, 0.3, 0.2, 0.1
    L "det " & F4(D3DXMatrixfDeterminant(m)) & " " & D3DXMatrixIsIdentity(m)
    D3DXMatrixTranspose m2, m: M4 "transpose", m2
    c.r = 0.2: c.g = 0.5: c.b = 0.9: c.a = 1
    D3DXColorAdjustSaturation c2, c, 0.5: L "sat " & F4(c2.r) & " " & F4(c2.g) & " " & F4(c2.b) & " " & F4(c2.a)
    D3DXColorAdjustContrast c2, c, 1.5: L "con " & F4(c2.r) & " " & F4(c2.g) & " " & F4(c2.b) & " " & F4(c2.a)
    D3DXColorNegative c2, c: L "neg " & F4(c2.r) & " " & F4(c2.g) & " " & F4(c2.b) & " " & F4(c2.a)
    L "make " & Hex(D3DColorMake(0.2, 0.5, 0.9, 0.5))
    vv.x = 3: vv.y = 4
    L "v2 " & F4(D3DXVec2Length(vv)) & " " & F4(D3DXVec2CCW(vv, vv))
    q.x = 0.1: q.y = 0.2: q.z = 0.3: q.w = 0.9
    D3DXQuaternionLn q2, q: L "ln " & F4(q2.x) & " " & F4(q2.y) & " " & F4(q2.z) & " " & F4(q2.w)
    D3DXQuaternionExp q3, q2: L "exp " & F4(q3.x) & " " & F4(q3.y) & " " & F4(q3.z) & " " & F4(q3.w)
    D3DXQuaternionInverse q3, q: L "inv " & F4(q3.x) & " " & F4(q3.y) & " " & F4(q3.z) & " " & F4(q3.w)
    L "end"
    Close #fo
End Sub
