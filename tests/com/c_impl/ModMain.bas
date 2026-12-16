Attribute VB_Name = "ModMain"
Option Explicit
' Implements of an interface of a type library whose members take an ADODB.Connection, a ParamArray, an object
' ByVal and ByRef (Property Set), return an array, and have optional parameters with defaults (task #60; LbImplTest.dll
' is a VB6 ActiveX DLL with the interface IReportDriver, VB-TESTS/DEV-IMPL/lib; VB6 oracle VB-TESTS/DEV-IMPL/c_impl)
Public Sub OutLine(ByVal s As String)
    Dim f As Integer: f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
Sub Main()
    Dim d As IReportDriver, cn As ADODB.Connection, cat As Object, p As String, b As Boolean
    Dim a() As String, i As Long, c As Collection, o As Object
    On Error Resume Next
    Kill App.Path & "\out.txt"
    Err.Clear
    Set d = New Drv
    p = App.Path & "\impl_test.mdb"
    Kill p: Err.Clear
    Set cat = CreateObject("ADOX.Catalog")
    cat.Create "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p
    OutLine "ADOX Create err " & Err.Number: Err.Clear
    Set cat = Nothing
    Set cn = New ADODB.Connection
    cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & p
    OutLine "cn.Open err " & Err.Number & " state " & cn.State: Err.Clear
    OutLine "Count=" & d.Count & " Code=" & d.GetCode & " Name=" & d.GetName & " Title=" & d.GetTitle & " err " & Err.Number: Err.Clear
    b = d.Init(cn, "Target1", "Head", "Foot", True, "Cap", 5)
    OutLine "Init=" & b & " err " & Err.Number: Err.Clear
    b = d.Render(1, "two", True)
    OutLine "Render=" & b & " err " & Err.Number: Err.Clear
    b = d.Render()
    OutLine "Render()=" & b & " err " & Err.Number: Err.Clear
    d.Save cn
    a = d.Items
    OutLine "Items: " & LBound(a) & " To " & UBound(a) & " " & Join(a, ",") & " err " & Err.Number: Err.Clear
    Set c = New Collection
    c.Add "x"
    Set o = c
    Set d.Channel = o
    OutLine "Set Channel err " & Err.Number & " o=" & TypeName(o) & " " & o.Count: Err.Clear
    OutLine "Channel Is o: " & (d.Channel Is o) & " err " & Err.Number: Err.Clear
    Set o = Nothing
    Set c = Nothing
    OutLine "Channel after release: " & TypeName(d.Channel) & " " & d.Channel.Count & " err " & Err.Number: Err.Clear
    OutLine "Pages()=" & d.Pages() & " Pages(5)=" & d.Pages(5) & " Pages(3, ""X"")=" & d.Pages(3, "X") & " err " & Err.Number: Err.Clear
    d.Term
    cn.Close
    Set cn = Nothing
    Kill p
End Sub
