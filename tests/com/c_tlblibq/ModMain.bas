Attribute VB_Name = "ModMain"
Option Explicit
' fafalone (Discord): the library before a function, a constant or a Sub of its modules (LbApi.MulDiv); VB-TESTS/DEV-17/libq
Sub Main()
    Dim f As Integer, t As Long
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Dim st0 As LBSYSTIME
    t = GetTickCount
    Print #f, "tick", t <> 0
    Print #f, "lenA", lstrlenA("hello"), Kernel.lstrlenA("abc"), StrLenA("xy"), lstrlenA("")
    Print #f, "lenW", lstrlenW("hello"), lstrlenW("")
    Print #f, "muldiv", MulDiv(10, 7, 2), Kernel.MulDiv(3, 4, 5)
    Print #f, "libq", LbApi.MulDiv(10, 7, 2), LbApi.lstrlenA("abcd"), LbApi.LBAPI_VERSION
    LbApi.GetSystemTime st0
    Print #f, "libq2", st0.wYear > 2000
    Print #f, "const", LBAPI_VERSION
    Dim st As LBSYSTIME
    GetSystemTime st
    Print #f, "time", st.wYear > 2000, st.wMonth >= 1 And st.wMonth <= 12, st.wDay >= 1
    Dim r As LBRECT
    Print #f, "setrect", SetRect(r, 1, 2, 30, 40), r.Left, r.Top, r.Right, r.Bottom
    Print #f, "offset", User.OffsetRect(r, 5, 5), r.Left, r.Bottom, IsRectEmpty(r)
    Dim r2 As LbApi.LBRECT
    r2 = r
    Print #f, "qualified", r2.Right
    Dim n As LBNAMED
    n.Size = 16
    n.Name(3) = 65
    Print #f, "named", n.Size, n.Name(3), LBound(n.Name), UBound(n.Name)
    Print #f, "len", Len(r), Len(st), Len(n)
    Close #f
End Sub
