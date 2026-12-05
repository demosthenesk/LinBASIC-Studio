Attribute VB_Name = "M"
Option Explicit
' Phase 21: the Charset of a StdFont in PropertyBag.Contents: given as 0, VB6 writes 0 and reads 0 back (DEFAULT_CHARSET,
' 1, and a font left as it was are realized by the system: 161 in a Greek Windows - not here)
Private f As Integer

Private Function CsOf(fo As StdFont) As String
    Dim pb As New PropertyBag, q As New PropertyBag, b() As Byte, i As Long, g As StdFont
    pb.WriteProperty "F", fo
    b = pb.Contents
    For i = 0 To UBound(b) - 20
        If b(i) = 3 And b(i + 1) = &H52 And b(i + 2) = &HE3 And b(i + 3) = &HB Then Exit For
    Next
    q.Contents = b
    Set g = q.ReadProperty("F")
    CsOf = "stream " & (b(i + 17) + 256& * b(i + 18)) & ", back " & g.Charset & " " & g.Name
End Function

Sub Main()
    Dim c As New StdFont, e As New StdFont, t As New StdFont
    f = FreeFile
    Open App.Path & "\expected\f_cs21.txt" For Output As #f
    c.Name = "Arial": c.Charset = 0
    Print #f, "arial 0: " & c.Charset & ", " & CsOf(c)
    e.Name = "Arial": e.Charset = 161
    Print #f, "arial 161: " & e.Charset & ", " & CsOf(e)
    t.Name = "Times New Roman": t.Charset = 0: t.Bold = True
    Print #f, "times 0: " & t.Charset & ", " & CsOf(t)
    Close #f
End Sub
