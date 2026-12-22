Attribute VB_Name = "Module1"
Option Explicit
' Phase 59 oracle (VB6 on Windows 7 and LinBASIC Studio): wqweto's InitAddressOfMethod against the vtable of a class
' (the slot of each member), the members called through their vtable slots with DispCallFunc (VB6's convention:
' stdcall, the object first, HRESULT, the value through the last argument), and the MST thunks that call them
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Function DispCallFunc Lib "oleaut32" (ByVal pvInstance As Long, ByVal oVft As Long, ByVal lCc As Long, ByVal vtReturn As VbVarType, ByVal cActuals As Long, prgVt As Any, prgpVarg As Any, pvargResult As Variant) As Long
Private Declare Function GetClassName Lib "user32" Alias "GetClassNameA" (ByVal hWnd As Long, ByVal lpClassName As String, ByVal nMaxCount As Long) As Long
Private Const CC_STDCALL As Long = 4

Public TimerObj As IUnknown
Private m_sOut As String
Private m_vt() As Long

Public Sub LogLine(s As String)
    Dim f As Integer
    f = FreeFile
    If Dir$(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    Open App.Path & "\expected\w_vt59.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Public Function ClassOf(ByVal hWnd As Long) As String
    Dim s As String, n As Long
    s = String$(260, 0)
    n = GetClassName(hWnd, s, 260)
    ClassOf = Left$(s, n)
End Function

Public Function AddrOf(o As cVt, ByVal n As Long) As cVt
    Set AddrOf = InitAddressOfMethod(o, n)
End Function

Private Function SlotOf(ByVal lAddr As Long) As Long
    Dim i As Long
    SlotOf = -1
    For i = 0 To UBound(m_vt)
        If m_vt(i) = lAddr Then SlotOf = i: Exit Function
    Next
End Function

Private Sub Show(sName As String, ByVal lAddr As Long)
    LogLine sName & " -> slot " & SlotOf(lAddr) & IIf(lAddr = 0, " (no address)", "")
End Sub

Sub Main()
    Dim o As cVt, lVt As Long, i As Long, d As Double, s As String, lAddr As Long
    On Error GoTo EH
    Kill App.Path & "\out.txt"
    On Error GoTo EH2
    Set o = New cVt
    CopyMemory lVt, ByVal ObjPtr(o), 4
    ReDim m_vt(0 To 40) As Long
    For i = 0 To 40
        CopyMemory m_vt(i), ByVal lVt + i * 4, 4
    Next
    LogLine "vtable read: " & (lVt <> 0)
    Show "A get", AddrOf(o, 0).A
    Show "P1 get", AddrOf(o, 0).P1
    Show "Fn1", AddrOf(o, 2).Fn1(0, 0)
    Show "FnErr", AddrOf(o, 0).FnErr
    d = AddrOf(o, 4).FnD(0, 0)
    CopyMemory lAddr, d, 4
    Show "FnD", lAddr
    Show "TimerProc", AddrOf(o, 0).TimerProc
    Show "SubclassProc", AddrOf(o, 5).SubclassProc(0, 0, 0, 0, False)
    Show "CbtHookProc", AddrOf(o, 4).CbtHookProc(0, 0, 0, False)
    Show "Count", AddrOf(o, 0).Count
    LogLine "same object, same address: " & (AddrOf(o, 0).Count = AddrOf(o, 0).Count)
    If Command$ = "1" Then Exit Sub
    Calls o
    Form1.Show
    Exit Sub
EH:
    Resume Next
EH2:
    LogLine "error " & Err.Number & " " & Err.Description
End Sub

Private Function VCall(o As Object, ByVal lSlot As Long, ByVal sWhat As String, Args As Variant, Optional ByVal RetPtr As Long) As Long
    Dim vt() As Integer, pv() As Long, a() As Variant, i As Long, n As Long, vRet As Variant, hr As Long
    LogLine "call slot " & lSlot & " (" & sWhat & ")"
    n = 0
    If IsArray(Args) Then n = UBound(Args) + 1
    If RetPtr <> 0 Then n = n + 1
    ReDim vt(0 To n) As Integer: ReDim pv(0 To n) As Long: ReDim a(0 To n) As Variant
    If IsArray(Args) Then
        For i = 0 To UBound(Args)
            If IsObject(Args(i)) Then Set a(i) = Args(i) Else a(i) = Args(i)
            vt(i) = VarType(a(i))
            If vt(i) = vbObject Then vt(i) = 9
            pv(i) = VarPtr(a(i))
        Next
    End If
    If RetPtr <> 0 Then a(n - 1) = RetPtr: vt(n - 1) = vbLong: pv(n - 1) = VarPtr(a(n - 1))
    hr = DispCallFunc(ObjPtr(o), lSlot * 4, CC_STDCALL, vbLong, n, vt(0), pv(0), vRet)
    VCall = vRet
    LogLine "  DispCallFunc " & Hex$(hr) & ", HRESULT " & Hex$(vRet)
End Function

Private Sub Calls(o As cVt)
    Dim r As Long, y As Long, s As String, d As Double, col As Collection, v As Variant
    Set col = New Collection
    VCall o, 8, "A let", Array(42&)
    LogLine "  A = " & o.A
    VCall o, 7, "A get", Empty, VarPtr(r)
    LogLine "  value " & r
    VCall o, 15, "S1", Empty
    VCall o, 18, "P1 let", Array(7&)
    VCall o, 16, "P1 get", Empty, VarPtr(r)
    LogLine "  value " & r
    y = 10
    VCall o, 17, "Fn1", Array(5&, VarPtr(y)), VarPtr(r)
    LogLine "  value " & r & ", y " & y
    VCall o, 27, "F1", Array(21&), VarPtr(r)
    LogLine "  value " & r
    VCall o, 28, "Priv", Empty
    VCall o, 29, "F2", Empty
    VCall o, 20, "Fn2", Array("ab"), VarPtr(s)
    LogLine "  value " & s
    VCall o, 21, "FnErr", Empty, VarPtr(r)
    LogLine "  Err " & Err.Number
    VCall o, 22, "FnD", Array(1.5, 2.25@), VarPtr(d)
    LogLine "  value" & Str$(d)
    VCall o, 19, "PO set", Array(col)
    VCall o, 11, "O set", Array(col)
    LogLine "  O is col: " & (o.O Is col)
    VCall o, 26, "Count", Empty, VarPtr(r)
    LogLine "  value " & r
    v = "vv"
    VCall o, 13, "V let", Array(VarPtr(v))
    LogLine "  V = " & o.V
    Dim o2 As cVt2
    Set o2 = New cVt2
    VCall o2, 7, "cVt2 G", Empty, VarPtr(r)
    VCall o2, 8, "cVt2", Empty
    VCall o2, 9, "cVt2", Empty, VarPtr(r)
    VCall o2, 10, "cVt2", Empty
    VCall o2, 11, "cVt2", Empty, VarPtr(r)
    Set o2 = Nothing
End Sub
