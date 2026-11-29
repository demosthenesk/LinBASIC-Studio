Attribute VB_Name = "ModMain"
Option Explicit
' c_vtbl (issue #2): members of interfaces of a type library that only a Declare can call, as VB6 calls them: through
' the vtable, with records, void * (As Any), BSTR * out, [out, retval] BSTR and records, IFoo **, a result that is no
' HRESULT; a BSTR parameter of a module function; Set of an object without the interface. LbVt.tlb (c_tlbapi/mktlb.c /vtbl) gives them the IIDs of IDispatch, ITypeInfo, ITypeLib and IPersistStream,
' so the DOMDocument of MSXML answers them. A Windows program: on Linux the objects are in Wine, another process.
Dim f As Integer

Sub P(ParamArray a() As Variant)
    Dim i As Integer, s As String
    For i = 0 To UBound(a)
        s = s & a(i) & " "
    Next
    Print #f, RTrim$(s)
End Sub

Sub Main()
    Dim d As Object, ps As ILbPersist, g As LBGUID, di As ILbDispatch, n As Long, ti As Object
    Dim t As ILbTypeInfo, tl As ILbTypeLib, ix As Long, nm As String, ds As String, hc As Long, hf As String
    Dim t2 As Object, z As ILbPersist
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    On Error GoTo bad
    Set d = CreateObject("MSXML2.DOMDocument")
    Set ps = d
    g = ps.GetClassID()                                   ' [out, retval] a record
    P "clsid", Hex$(g.Data1), Hex$(g.Data2), Hex$(g.Data3), Hex$(g.Data4a), Hex$(g.Data4b)
    Set di = d
    di.TypeInfoCount n                                 ' Long * out
    P "count", n
    di.TypeInfo 0, 0, ti                               ' void * (As Any): the object
    P "typeinfo", ti Is Nothing
    Set t = ti
    nm = "x": hf = "y"
    t.GetDocumentation -1, nm, ds, hc, hf                 ' BSTR * out
    P "doc", "[" & nm & "]", hc
    t.GetContainingTypeLib tl, ix                         ' ILbTypeLib ** out
    P "lib", tl Is Nothing, ix >= 0
    P "types", tl.GetTypeInfoCount() > 10                 ' UINT, no HRESULT
    tl.GetTypeInfoOfGuid g, t2                            ' a record in, void * (As Any) out
    Set t = t2
    t.GetDocumentation -1, nm, ds, hc, hf
    P "coclass", "[" & nm & "]"
    On Error Resume Next
    P "mops", "[" & t.GetMops(-1) & "]", Err.Number      ' [out, retval] BSTR
    Err.Clear
    g = z.GetClassID()
    P "nothing", Err.Number
    Err.Clear
    Set t = d                                             ' DOMDocument is no ITypeInfo
    P "settype", Err.Number
    Err.Clear
    Set ps = New Collection                               ' an object of VB without the interface
    P "setprog", Err.Number
    Err.Clear
    Dim g2 As LBGUID                                      ' a BSTR parameter of a module function
    P "bstrmod", Hex$(CLSIDFromString("{F6D90F11-9C73-11D3-B32E-00C04F990BB4}", g2)), Hex$(g2.Data1)
    Close #f
    Exit Sub
bad:
    P "bad", Err.Number, Err.Description
    Close #f
End Sub
