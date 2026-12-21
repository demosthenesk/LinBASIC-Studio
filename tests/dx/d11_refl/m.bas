Attribute VB_Name = "M"
' Phase 58b: D3DReflect - ID3D11ShaderReflection and its constant buffers, variables and types - called as a VB6
' program calls interfaces no type library of it has: through DispCallFunc of oleaut32 (VBD3D11 has no reflection).
' The shaders: those of VBD3D11's tutorials (2, 3, 4, 8, 10) and refl.hlsl / cs.hlsl / gs.hlsl. First the bytecode of
' d3dcompiler_47 (<name>.dxbc, made by "d11_refl make" in Windows 7: VB-TESTS/DEV-58b/refl), then the same shaders
' compiled by the program itself (lines "rt"). VB6 oracle: Windows 7 with D3DCompiler_47.dll.
Option Explicit

Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function lstrlenA Lib "kernel32" (ByVal lpString As Long) As Long
Private Declare Function DispCallFunc Lib "oleaut32" (ByVal pvInstance As Long, ByVal oVft As Long, ByVal lCc As Long, _
    ByVal vtReturn As VbVarType, ByVal cActuals As Long, prgVt As Any, prgpVarg As Any, pvargResult As Variant) As Long
Private Declare Function D3DReflect Lib "d3dcompiler_47" (ByVal pSrcData As Long, ByVal SrcDataSize As Long, _
    pInterface As Any, ppReflector As Long) As Long
Private Declare Function D3DReadFileToBlob Lib "d3dcompiler_47" (ByVal pFileName As Long, ppContents As ID3DBlob) As Long
Private Declare Function D3DWriteBlobToFile Lib "d3dcompiler_47" (ByVal pBlob As ID3DBlob, ByVal pFileName As Long, _
    ByVal bOverwrite As Long) As Long
Private Declare Function D3DReflectUnk Lib "d3dcompiler_47" Alias "D3DReflect" (ByVal pSrcData As Long, _
    ByVal SrcDataSize As Long, pInterface As Any, ppReflector As IUnknown) As Long

Private Type GUIDB
    b(0 To 15) As Byte
End Type
Private Type BUFFER_DESC
    Name As Long
    BType As Long
    Variables As Long
    Size As Long
    uFlags As Long
End Type
Private Type VARIABLE_DESC
    Name As Long
    StartOffset As Long
    Size As Long
    uFlags As Long
    DefaultValue As Long
    StartTexture As Long
    TextureSize As Long
    StartSampler As Long
    SamplerSize As Long
End Type
Private Type TYPE_DESC
    Class As Long
    TType As Long
    Rows As Long
    Columns As Long
    Elements As Long
    Members As Long
    Offset As Long
    Name As Long
End Type
Private Type BIND_DESC
    Name As Long
    BType As Long
    BindPoint As Long
    BindCount As Long
    uFlags As Long
    ReturnType As Long
    Dimension As Long
    NumSamples As Long
End Type
Private Type SIGNATURE_DESC
    SemanticName As Long
    SemanticIndex As Long
    Register As Long
    SystemValueType As Long
    ComponentType As Long
    Mask As Byte
    ReadWriteMask As Byte
    Stream As Long
    MinPrecision As Long
End Type

Private Const CC_STDCALL As Long = 4
Private m_pre As String

' a member of an interface: the slot of its vtable, the arguments as Longs
Private Function VCall(ByVal pThis As Long, ByVal lSlot As Long, ParamArray A() As Variant) As Long
    Dim vArgs() As Variant, vt() As Integer, vp() As Long, i As Long, n As Long, hr As Long, vRet As Variant
    vArgs = A
    n = UBound(vArgs) + 1
    If n > 0 Then
        ReDim vt(0 To n - 1)
        ReDim vp(0 To n - 1)
        For i = 0 To n - 1
            vt(i) = VarType(vArgs(i))
            vp(i) = VarPtr(vArgs(i))
        Next
        hr = DispCallFunc(pThis, lSlot * 4, CC_STDCALL, vbLong, n, vt(0), vp(0), vRet)
    Else
        hr = DispCallFunc(pThis, lSlot * 4, CC_STDCALL, vbLong, 0, ByVal 0&, ByVal 0&, vRet)
    End If
    If hr <> 0 Then Err.Raise hr, "DispCallFunc"
    VCall = vRet
End Function

Private Function SZ(ByVal p As Long) As String
    Dim n As Long, b() As Byte
    If p = 0 Then SZ = "(null)": Exit Function
    n = lstrlenA(p)
    If n = 0 Then Exit Function
    ReDim b(0 To n - 1)
    CopyMemory b(0), ByVal p, n
    SZ = StrConv(b, vbUnicode)
End Function

Private Function HexBytes(ByVal p As Long, ByVal n As Long) As String
    Dim b() As Byte, i As Long, s As String
    If p = 0 Or n <= 0 Then Exit Function
    ReDim b(0 To n - 1)
    CopyMemory b(0), ByVal p, n
    For i = 0 To n - 1
        s = s & Right$("0" & Hex$(b(i)), 2)
    Next
    HexBytes = s
End Function

Private Function AnsiZ(ByVal s As String) As Byte()
    AnsiZ = StrConv(s & vbNullChar, vbFromUnicode)
End Function

Private Sub Out(ByVal s As String)
    Print #1, m_pre & s
End Sub

Private Function Guid(ByVal s As String) As GUIDB
    Dim g As GUIDB, i As Long, h As String
    h = Replace(Replace(Replace(s, "{", ""), "}", ""), "-", "")
    ' Data1 (4 bytes), Data2, Data3 little endian, then the 8 bytes as they are
    g.b(0) = CByte("&H" & Mid$(h, 7, 2)): g.b(1) = CByte("&H" & Mid$(h, 5, 2))
    g.b(2) = CByte("&H" & Mid$(h, 3, 2)): g.b(3) = CByte("&H" & Mid$(h, 1, 2))
    g.b(4) = CByte("&H" & Mid$(h, 11, 2)): g.b(5) = CByte("&H" & Mid$(h, 9, 2))
    g.b(6) = CByte("&H" & Mid$(h, 15, 2)): g.b(7) = CByte("&H" & Mid$(h, 13, 2))
    For i = 0 To 7
        g.b(8 + i) = CByte("&H" & Mid$(h, 17 + i * 2, 2))
    Next
    Guid = g
End Function

Private Function LoadFile(ByVal sFile As String) As Byte()
    Dim f As Integer, b() As Byte
    f = FreeFile
    Open App.Path & "\" & sFile For Binary Access Read As #f
    ReDim b(0 To LOF(f) - 1)
    Get #f, , b
    Close #f
    LoadFile = b
End Function

Private Function Compile(ByVal sFile As String, ByVal sEntry As String, ByVal sProf As String, b() As Byte) As Long
    Dim blob As ID3DBlob, errs As ID3DBlob, hr As Long, n As Long
    hr = D3DCompileFromFile(App.Path & "\" & sFile, ByVal 0, ByVal 0, sEntry, sProf, 0, 0, blob, errs)
    Compile = hr
    If blob Is Nothing Then Exit Function
    n = blob.GetBufferSize()
    ReDim b(0 To n - 1)
    CopyMemory b(0), ByVal blob.GetBufferPointer(), n
End Function

Private Sub MakeOne(ByVal sTag As String, ByVal sFile As String, ByVal sEntry As String, ByVal sProf As String)
    Dim b() As Byte, hr As Long, f As Integer
    hr = Compile(sFile, sEntry, sProf, b)
    Print #1, "make " & sTag & " " & Hex$(hr)
    If hr < 0 Then Exit Sub
    f = FreeFile
    Open App.Path & "\" & sTag & ".dxbc" For Binary As #f
    Put #f, , b
    Close #f
End Sub

' the type of a variable or member, and its members
Private Sub DumpType(ByVal pT As Long, ByVal sInd As String, ByVal depth As Long)
    Dim td As TYPE_DESC, hr As Long, i As Long, pm As Long, pm2 As Long, sName As String
    hr = VCall(pT, 0, VarPtr(td))
    If hr < 0 Then Out sInd & "type desc " & Hex$(hr): Exit Sub
    Out sInd & "type class " & td.Class & " type " & td.TType & " rows " & td.Rows & " cols " & td.Columns & _
        " elements " & td.Elements & " members " & td.Members & " offset " & td.Offset & " name " & SZ(td.Name)
    Out sInd & "  sub " & (VCall(pT, 5) <> 0) & " base " & (VCall(pT, 6) <> 0) & " interfaces " & VCall(pT, 7) & _
        " equal self " & Hex$(VCall(pT, 4, pT))
    If depth > 4 Then Exit Sub
    For i = 0 To td.Members - 1
        pm = VCall(pT, 1, i)
        sName = SZ(VCall(pT, 3, i))
        Dim bn() As Byte
        bn = AnsiZ(sName)
        pm2 = VCall(pT, 2, VarPtr(bn(0)))
        Out sInd & "  member " & i & " " & sName & " byname same " & (pm = pm2)
        DumpType pm, sInd & "    ", depth + 1
    Next
    pm = VCall(pT, 1, td.Members + 5)
    If pm <> 0 Then
        Dim td2 As TYPE_DESC
        Out sInd & "  member past the end: " & Hex$(VCall(pm, 0, VarPtr(td2))) & " name " & SZ(VCall(pT, 3, td.Members + 5))
    Else
        Out sInd & "  member past the end: none, name " & SZ(VCall(pT, 3, td.Members + 5))
    End If
End Sub

Private Sub DumpVar(ByVal pV As Long, ByVal pCB As Long, ByVal sInd As String)
    Dim vd As VARIABLE_DESC, hr As Long, pT As Long
    hr = VCall(pV, 0, VarPtr(vd))
    If hr < 0 Then Out sInd & "var desc " & Hex$(hr): Exit Sub
    Out sInd & "var " & SZ(vd.Name) & " offset " & vd.StartOffset & " size " & vd.Size & " flags " & vd.uFlags & _
        " default " & IIf(vd.DefaultValue <> 0, HexBytes(vd.DefaultValue, vd.Size), "none") & " tex " & vd.StartTexture & _
        " " & vd.TextureSize & " samp " & vd.StartSampler & " " & vd.SamplerSize
    Out sInd & "  buffer same " & (VCall(pV, 2) = pCB) & " slot " & VCall(pV, 3, 0&)
    pT = VCall(pV, 1)
    DumpType pT, sInd & "  ", 0
End Sub

Private Sub DumpCB(ByVal pR As Long, ByVal i As Long)
    Dim pCB As Long, bd As BUFFER_DESC, hr As Long, j As Long, pV As Long, pV2 As Long, pCB2 As Long
    pCB = VCall(pR, 4, i)
    hr = VCall(pCB, 0, VarPtr(bd))
    If hr < 0 Then Out "cb " & i & " desc " & Hex$(hr): Exit Sub
    Out "cb " & i & " " & SZ(bd.Name) & " type " & bd.BType & " vars " & bd.Variables & " size " & bd.Size & " flags " & bd.uFlags
    Dim bn() As Byte
    bn = AnsiZ(SZ(bd.Name))
    pCB2 = VCall(pR, 5, VarPtr(bn(0)))
    Out "  byname same " & (pCB = pCB2)
    For j = 0 To bd.Variables - 1
        pV = VCall(pCB, 1, j)
        Dim vd As VARIABLE_DESC
        VCall pV, 0, VarPtr(vd)
        Dim vn() As Byte
        vn = AnsiZ(SZ(vd.Name))
        pV2 = VCall(pCB, 2, VarPtr(vn(0)))
        Out "  var " & j & " byname same " & (pV = pV2) & " reflection byname same " & (VCall(pR, 10, VarPtr(vn(0))) = pV)
        DumpVar pV, pCB, "    "
    Next
    pV = VCall(pCB, 1, bd.Variables + 3)
    Out "  var past the end " & (pV <> 0) & " desc " & Hex$(VCall(pV, 0, VarPtr(vd)))
    vn = AnsiZ("nosuchvar")
    pV = VCall(pCB, 2, VarPtr(vn(0)))
    Out "  var no such " & (pV <> 0) & " desc " & Hex$(VCall(pV, 0, VarPtr(vd)))
    If pV <> 0 Then
        Dim pT As Long, td As TYPE_DESC
        pT = VCall(pV, 1)
        Out "  its type " & (pT <> 0) & " desc " & Hex$(VCall(pT, 0, VarPtr(td))) & " its buffer " & (VCall(pV, 2) <> 0)
    End If
End Sub

Private Sub DumpSig(ByVal pR As Long, ByVal lSlot As Long, ByVal sWhat As String, ByVal n As Long)
    Dim sd As SIGNATURE_DESC, i As Long, hr As Long
    For i = 0 To n
        hr = VCall(pR, lSlot, i, VarPtr(sd))
        If hr < 0 Then
            Out sWhat & " " & i & " " & Hex$(hr)
        Else
            Out sWhat & " " & i & " " & SZ(sd.SemanticName) & " " & sd.SemanticIndex & " reg " & sd.Register & " sv " & _
                sd.SystemValueType & " comp " & sd.ComponentType & " mask " & sd.Mask & " rw " & sd.ReadWriteMask & _
                " stream " & sd.Stream & " minprec " & sd.MinPrecision
        End If
    Next
End Sub

Private Sub Dump(b() As Byte)
    Dim iid As GUIDB, pR As Long, hr As Long, d(0 To 37) As Long, i As Long, s As String, q As Long, g As GUIDB
    Dim bd As BIND_DESC, bn() As Byte, x As Long, y As Long, z As Long
    iid = Guid("{8d536ca1-0cca-4956-a837-786963755584}")
    hr = D3DReflect(VarPtr(b(0)), UBound(b) + 1, iid, pR)
    Out "reflect " & Hex$(hr) & " " & (pR <> 0)
    If hr < 0 Or pR = 0 Then Exit Sub
    ' IUnknown
    g = Guid("{00000000-0000-0000-C000-000000000046}")
    Out "qi unknown " & Hex$(VCall(pR, 0, VarPtr(g), VarPtr(q))) & " same " & (q = pR) & " release " & VCall(q, 2)
    Out "qi reflection " & Hex$(VCall(pR, 0, VarPtr(iid), VarPtr(q))) & " same " & (q = pR) & " release " & VCall(q, 2)
    g = Guid("{c530ad7d-9b16-4395-a979-ba2ecff83add}")       ' (ID3D10ShaderReflection1)
    q = 1
    Out "qi other " & Hex$(VCall(pR, 0, VarPtr(g), VarPtr(q))) & " " & q
    Out "addref " & VCall(pR, 1) & " release " & VCall(pR, 2)
    ' the description
    hr = VCall(pR, 3, VarPtr(d(0)))
    s = ""
    For i = 0 To 37
        If i <> 1 Then s = s & " " & d(i)
    Next
    Out "desc " & Hex$(hr) & " version " & Hex$(d(0)) & " creator " & SZ(d(1))
    Out "desc" & s
    Out "counts mov " & VCall(pR, 12) & " movc " & VCall(pR, 13) & " conv " & VCall(pR, 14) & " bitwise " & VCall(pR, 15)
    q = 0
    hr = VCall(pR, 19, VarPtr(q))
    Out "gsin " & VCall(pR, 16) & " samplefreq " & VCall(pR, 17) & " islots " & VCall(pR, 18) & " minfl " & Hex$(hr) & " " & Hex$(q)
    x = -1: y = -1: z = -1
    q = VCall(pR, 20, VarPtr(x), VarPtr(y), VarPtr(z))
    Out "threads " & q & " " & x & " " & y & " " & z & " requires " & Hex$(VCall(pR, 21))
    ' the constant buffers
    For i = 0 To d(3) - 1
        DumpCB pR, i
    Next
    q = VCall(pR, 4, d(3) + 2)
    Dim bd0 As BUFFER_DESC
    Out "cb past the end " & (q <> 0) & " desc " & Hex$(VCall(q, 0, VarPtr(bd0)))
    bn = AnsiZ("nosuchcb")
    q = VCall(pR, 5, VarPtr(bn(0)))
    Out "cb no such " & (q <> 0) & " desc " & Hex$(VCall(q, 0, VarPtr(bd0)))
    q = VCall(pR, 10, VarPtr(bn(0)))
    Dim vd As VARIABLE_DESC
    Out "var no such " & (q <> 0) & " desc " & Hex$(VCall(q, 0, VarPtr(vd)))
    ' the resources
    For i = 0 To d(4)
        hr = VCall(pR, 6, i, VarPtr(bd))
        If hr < 0 Then
            Out "bind " & i & " " & Hex$(hr)
        Else
            Out "bind " & i & " " & SZ(bd.Name) & " type " & bd.BType & " point " & bd.BindPoint & " count " & bd.BindCount & _
                " flags " & bd.uFlags & " ret " & bd.ReturnType & " dim " & bd.Dimension & " samples " & bd.NumSamples
            bn = AnsiZ(SZ(bd.Name))
            Dim bd2 As BIND_DESC
            hr = VCall(pR, 11, VarPtr(bn(0)), VarPtr(bd2))
            Out "  byname " & Hex$(hr) & " " & (bd2.BindPoint = bd.BindPoint And bd2.BType = bd.BType)
        End If
    Next
    bn = AnsiZ("nosuchres")
    Out "bind no such " & Hex$(VCall(pR, 11, VarPtr(bn(0)), VarPtr(bd)))
    DumpSig pR, 7, "in", d(5)
    DumpSig pR, 8, "out", d(6)
    DumpSig pR, 9, "patch", d(29)
    Out "release " & VCall(pR, 2)
End Sub

Private Sub One(ByVal sTag As String, ByVal sFile As String, ByVal sEntry As String, ByVal sProf As String, ByVal bHere As Boolean)
    Dim b() As Byte, hr As Long
    m_pre = ""
    Out "== " & sTag & " (" & sFile & " " & sEntry & " " & sProf & ")"
    b = LoadFile(sTag & ".dxbc")
    Dump b
    If Not bHere Then Exit Sub
    m_pre = "rt "
    hr = Compile(sFile, sEntry, sProf, b)
    Out "compile " & Hex$(hr)
    If hr >= 0 Then Dump b
    m_pre = ""
End Sub

Private Sub Errors()
    Dim iid As GUIDB, pR As Long, hr As Long, b(0 To 63) As Byte, i As Long, u As IUnknown, c() As Byte
    iid = Guid("{8d536ca1-0cca-4956-a837-786963755584}")
    For i = 0 To 63: b(i) = i: Next
    pR = 7
    hr = D3DReflect(VarPtr(b(0)), 64, iid, pR)
    Out "garbage " & Hex$(hr) & " " & pR
    pR = 7
    hr = D3DReflect(0, 0, iid, pR)
    Out "null " & Hex$(hr) & " " & pR
    c = LoadFile("t04vs.dxbc")
    pR = 7
    Dim g As GUIDB
    g = Guid("{0a233719-3960-4578-9d7c-203b8b1d9cc1}")     ' (ID3D11ShaderReflection of d3dcompiler_43)
    hr = D3DReflect(VarPtr(c(0)), UBound(c) + 1, g, pR)
    Out "iid43 " & Hex$(hr) & " " & pR
    pR = 7
    g = Guid("{00000000-0000-0000-C000-000000000046}")
    hr = D3DReflect(VarPtr(c(0)), UBound(c) + 1, g, pR)
    Out "iidunknown " & Hex$(hr) & " " & (pR <> 0)
    If hr >= 0 And pR <> 0 Then Out "  release " & VCall(pR, 2)
    pR = 7
    hr = D3DReflect(VarPtr(c(0)), 20, iid, pR)
    Out "short " & Hex$(hr) & " " & pR
    ' into an object variable: ObjPtr is the interface
    hr = D3DReflectUnk(VarPtr(c(0)), UBound(c) + 1, iid, u)
    Out "object " & Hex$(hr) & " " & (Not u Is Nothing) & " " & TypeName(u)
    If Not u Is Nothing Then
        Dim d(0 To 37) As Long
        hr = VCall(ObjPtr(u), 3, VarPtr(d(0)))
        Dim ra As Long, rr As Long
        ra = VCall(ObjPtr(u), 1)
        rr = VCall(ObjPtr(u), 2)
        Out "  desc " & Hex$(hr) & " cbs " & d(3) & " in " & d(5) & " addref - release " & (ra - rr)
        Set u = Nothing
        Out "  released " & (u Is Nothing)
    End If
    ' D3DReadFileToBlob, D3DWriteBlobToFile
    Dim blob As ID3DBlob, blob2 As ID3DBlob, sw As String, k As Long, same As Boolean, bb() As Byte
    sw = App.Path & "\written.dxbc"
    If Dir(sw) <> "" Then Kill sw
    hr = D3DReadFileToBlob(StrPtr(App.Path & "\t04vs.dxbc"), blob)
    Out "readfile " & Hex$(hr) & " " & (Not blob Is Nothing)
    If Not blob Is Nothing Then
        ReDim bb(0 To blob.GetBufferSize() - 1)
        CopyMemory bb(0), ByVal blob.GetBufferPointer(), blob.GetBufferSize()
        same = (UBound(bb) = UBound(c))
        If same Then
            For k = 0 To UBound(c)
                If bb(k) <> c(k) Then same = False
            Next
        End If
        Out "  size " & blob.GetBufferSize() & " same " & same
        Out "writefile " & Hex$(D3DWriteBlobToFile(blob, StrPtr(sw), 1)) & " " & FileLen(sw)
        Out "writefile again, no overwrite " & Hex$(D3DWriteBlobToFile(blob, StrPtr(sw), 0)) & " " & FileLen(sw)
        Out "writefile again, overwrite " & Hex$(D3DWriteBlobToFile(blob, StrPtr(sw), 1)) & " " & FileLen(sw)
        hr = D3DReadFileToBlob(StrPtr(sw), blob2)
        Out "readfile written " & Hex$(hr) & " " & blob2.GetBufferSize()
        Kill sw
    End If
    Set blob2 = Nothing
    hr = D3DReadFileToBlob(StrPtr(App.Path & "\nosuchfile.dxbc"), blob2)
    Out "readfile missing " & Hex$(hr) & " " & (blob2 Is Nothing)
End Sub

Sub Main()
    Open App.Path & "\out.txt" For Output As #1
    If Command$ = "make" Then
        MakeOne "t02vs", "t02.hlsl", "vs_main", "vs_5_0": MakeOne "t02ps", "t02.hlsl", "ps_main", "ps_5_0"
        MakeOne "t03vs", "t03.hlsl", "vs_main", "vs_5_0": MakeOne "t03ps", "t03.hlsl", "ps_main", "ps_5_0"
        MakeOne "t04vs", "t04.hlsl", "vs_main", "vs_4_0": MakeOne "t04ps", "t04.hlsl", "ps_main", "ps_4_0"
        MakeOne "t08vs", "t08.hlsl", "vs_main", "vs_5_0": MakeOne "t08ps", "t08.hlsl", "ps_main", "ps_5_0"
        MakeOne "bpvs", "bp.hlsl", "vs_main", "vs_5_0": MakeOne "bpps", "bp.hlsl", "ps_main", "ps_5_0"
        MakeOne "livs", "li.hlsl", "vs_main", "vs_5_0": MakeOne "lips", "li.hlsl", "ps_main", "ps_5_0"
        MakeOne "reflvs", "refl.hlsl", "vs_main", "vs_5_0": MakeOne "reflps", "refl.hlsl", "ps_main", "ps_5_0"
        MakeOne "reflps4", "refl.hlsl", "ps_main", "ps_4_0"
        MakeOne "cs", "cs.hlsl", "cs_main", "cs_5_0"
        MakeOne "gs", "gs.hlsl", "gs_main", "gs_5_0"
        MakeOne "edps", "ed.hlsl", "ps_main", "ps_5_0": MakeOne "edps41", "ed.hlsl", "ps_low", "ps_4_1"
        MakeOne "edps93", "ed.hlsl", "ps_low", "ps_4_0_level_9_3": MakeOne "edps91", "ed.hlsl", "ps_low", "ps_4_0_level_9_1"
        MakeOne "dbl", "dbl.hlsl", "cs_main", "cs_5_0"
        MakeOne "hs", "tess.hlsl", "hs_main", "hs_5_0": MakeOne "ds", "tess.hlsl", "ds_main", "ds_5_0"
        Close #1
        Exit Sub
    End If
    On Error GoTo EH
    One "t02vs", "t02.hlsl", "vs_main", "vs_5_0", True: One "t02ps", "t02.hlsl", "ps_main", "ps_5_0", True
    One "t03vs", "t03.hlsl", "vs_main", "vs_5_0", True: One "t03ps", "t03.hlsl", "ps_main", "ps_5_0", True
    One "t04vs", "t04.hlsl", "vs_main", "vs_4_0", True: One "t04ps", "t04.hlsl", "ps_main", "ps_4_0", True
    One "t08vs", "t08.hlsl", "vs_main", "vs_5_0", True: One "t08ps", "t08.hlsl", "ps_main", "ps_5_0", True
    One "bpvs", "bp.hlsl", "vs_main", "vs_5_0", True: One "bpps", "bp.hlsl", "ps_main", "ps_5_0", True
    One "livs", "li.hlsl", "vs_main", "vs_5_0", True: One "lips", "li.hlsl", "ps_main", "ps_5_0", True
    One "reflvs", "refl.hlsl", "vs_main", "vs_5_0", True: One "reflps", "refl.hlsl", "ps_main", "ps_5_0", True
    One "reflps4", "refl.hlsl", "ps_main", "ps_4_0", True
    ' (cs.hlsl only as d3dcompiler_47 made it: vkd3d 2.2 has no InterlockedAdd of a RWByteAddressBuffer)
    One "cs", "cs.hlsl", "cs_main", "cs_5_0", False
    One "gs", "gs.hlsl", "gs_main", "gs_5_0", True
    One "edps", "ed.hlsl", "ps_main", "ps_5_0", False: One "edps41", "ed.hlsl", "ps_low", "ps_4_1", False
    One "edps93", "ed.hlsl", "ps_low", "ps_4_0_level_9_3", False: One "edps91", "ed.hlsl", "ps_low", "ps_4_0_level_9_1", False
    One "dbl", "dbl.hlsl", "cs_main", "cs_5_0", False
    One "hs", "tess.hlsl", "hs_main", "hs_5_0", False: One "ds", "tess.hlsl", "ds_main", "ds_5_0", False
    m_pre = ""
    Out "== errors"
    Errors
    Close #1
    Exit Sub
EH:
    Print #1, "error " & Err.Number & " " & Err.Description & " (" & Err.Source & ")"
    Close #1
End Sub
