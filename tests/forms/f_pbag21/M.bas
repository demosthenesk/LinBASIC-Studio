Attribute VB_Name = "M"
Option Explicit
' Phase 21: PropertyBag.Contents as msvbvm60 writes it (oracle DEV-21/pbag: pb.bin), and VB6's bytes read back
Private f As Integer

Private Sub P(ByVal s As String)
    Print #f, s
End Sub

Private Sub Show(q As PropertyBag)
    Dim g As StdFont, pic As StdPicture, rb() As Byte
    P "caption: " & q.ReadProperty("Caption") & " " & TypeName(q.ReadProperty("Caption"))
    P "count: " & q.ReadProperty("Count") & " " & TypeName(q.ReadProperty("Count"))
    P "big: " & q.ReadProperty("Big") & " " & TypeName(q.ReadProperty("Big"))
    P "flag: " & q.ReadProperty("Flag") & " " & TypeName(q.ReadProperty("Flag"))
    P "ratio: " & q.ReadProperty("Ratio") & " " & TypeName(q.ReadProperty("Ratio"))
    P "single: " & q.ReadProperty("Single") & " " & TypeName(q.ReadProperty("Single"))
    P "when: " & Format$(q.ReadProperty("When"), "yyyy-mm-dd hh:nn:ss") & " " & TypeName(q.ReadProperty("When"))
    P "money: " & q.ReadProperty("Money") & " " & TypeName(q.ReadProperty("Money"))
    P "byte: " & q.ReadProperty("Byte") & " " & TypeName(q.ReadProperty("Byte"))
    Set g = q.ReadProperty("Font")
    P "font: " & g.Name & " " & g.Size & " " & g.Bold & " " & g.Italic & " " & TypeName(g)
    Set pic = q.ReadProperty("Pic")
    P "pic: " & pic.Width & " " & pic.Height & " " & pic.Type & " " & TypeName(pic)
    P "none: " & TypeName(q.ReadProperty("None", 1))
    P "default: " & q.ReadProperty("Default", 9)
    P "empty: [" & q.ReadProperty("Empty", "x") & "]"
    P "missing: " & q.ReadProperty("Nope", "dflt")
    rb = q.ReadProperty("Bytes")
    P "bytes back: " & LBound(rb) & " " & UBound(rb) & " " & rb(0) & " " & rb(1) & " " & TypeName(q.ReadProperty("Bytes"))
    P "var: " & TypeName(q.ReadProperty("Var"))
    P "neg: " & q.ReadProperty("Neg")
End Sub

Sub Main()
    Dim pb As New PropertyBag, fo As New StdFont, b() As Byte, v() As Byte, q As New PropertyBag, i As Long, n As Integer
    Dim ba() As Byte, la(1 To 2) As Long, sa(1) As String, errs As String
    f = FreeFile
    Open App.Path & "\expected\f_pbag21.txt" For Output As #f
    fo.Name = "Arial": fo.Size = 12: fo.Bold = True: fo.Italic = True
    pb.WriteProperty "Caption", "hello"
    pb.WriteProperty "Count", 7
    pb.WriteProperty "Big", 100000
    pb.WriteProperty "Flag", True
    pb.WriteProperty "Ratio", 1.5
    pb.WriteProperty "Single", CSng(2.25)
    pb.WriteProperty "When", #1/2/2003 4:05:06 AM#
    pb.WriteProperty "Money", CCur(12.3456)
    pb.WriteProperty "Byte", CByte(200)
    pb.WriteProperty "Font", fo
    pb.WriteProperty "Pic", LoadPicture(App.Path & "\p.bmp")
    pb.WriteProperty "None", Nothing
    pb.WriteProperty "Default", 5, 5
    pb.WriteProperty "Empty", ""
    ba = StrConv("AB", vbFromUnicode)
    la(1) = -1: la(2) = 65536
    sa(0) = "x": sa(1) = "yz"
    On Error Resume Next
    pb.WriteProperty "Bytes", ba
    errs = errs & " bytes " & Err.Number: Err.Clear
    pb.WriteProperty "Longs", la
    errs = errs & " longs " & Err.Number: Err.Clear
    pb.WriteProperty "Strs", sa
    errs = errs & " strs " & Err.Number: Err.Clear
    pb.WriteProperty "Var", CVar(ba)
    errs = errs & " var " & Err.Number: Err.Clear
    On Error GoTo 0
    pb.WriteProperty "Neg", -2
    P "write errors:" & errs
    b = pb.Contents
    n = FreeFile
    Open App.Path & "\pb.bin" For Binary As #n
    ReDim v(LOF(n) - 1)
    Get #n, , v
    Close #n
    If UBound(b) <> UBound(v) Then
        P "contents: " & (UBound(b) + 1) & " bytes, VB6's " & (UBound(v) + 1)
    Else
        For i = 0 To UBound(b)
            If b(i) <> v(i) Then Exit For
        Next
        If i > UBound(b) Then P "contents: as VB6's" Else P "contents: differs at " & i
    End If
    q.Contents = b
    P "-- ours read back"
    Show q
    Dim r As New PropertyBag
    r.Contents = v
    P "-- VB6's read"
    Show r
    Close #f
End Sub
