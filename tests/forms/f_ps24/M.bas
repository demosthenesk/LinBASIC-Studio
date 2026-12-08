Attribute VB_Name = "M"
Option Explicit
' Phase 24: objects of Persistable classes in a PropertyBag (oracle DEV-24/ps1, ps4): the events, the bytes of
' Contents (the CLSIDs of the compatible component: CompatibleEXE32), reading them back, the errors
Public gN As Long
Public gCM As Long
Dim F As Integer

Public Sub P(ByVal s As String)
    Print #F, s
End Sub

Sub Hx(ByVal tag As String, b() As Byte)
    Dim i As Long, s As String
    P tag & " len=" & (UBound(b) - LBound(b) + 1)
    For i = LBound(b) To UBound(b)
        If (i - LBound(b)) Mod 16 = 0 Then
            If s <> "" Then P s
            s = "  " & Right$("0000" & Hex$(i - LBound(b)), 4) & ":"
        End If
        s = s & " " & Right$("0" & Hex$(b(i)), 2)
    Next
    If s <> "" Then P s
End Sub

Sub E(ByVal what As String)
    P what & ": err " & Err.Number & " " & Err.Description
    Err.Clear
End Sub

Sub Main()
    Dim pb As PropertyBag, pb2 As PropertyBag, pt As CPoint, q As CPoint, q2 As CPoint, b() As Byte
    Dim v As Variant, o As Object, c As CPlain, ce As CEmpty, pv As CPriv
    F = FreeFile
    Open App.Path & "\expected\f_ps24.txt" For Output As #F
    On Error Resume Next
    P "== New"
    Set pt = New CPoint
    pt.X = 10: pt.Y = 20: pt.Name = "pt": pt.Tag = 3.5
    P "== one object"
    Set pb = New PropertyBag
    pb.WriteProperty "P", pt
    E "write"
    b = pb.Contents: Hx "P", b
    P "== defaults"
    Set q = New CPoint
    q.X = 0: q.Y = 7
    Set pb = New PropertyBag
    pb.WriteProperty "Q", q, Nothing
    b = pb.Contents: Hx "Q", b
    Set q = Nothing
    P "== nested"
    Set pt.Child = New CPoint
    pt.Child.X = 1: pt.Child.Name = "kid"
    Set pb = New PropertyBag
    pb.WriteProperty "P", pt
    pb.WriteProperty "Z", 5
    b = pb.Contents: Hx "P nested", b
    P "== read back"
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set q = pb2.ReadProperty("P")
    E "read"
    P "q " & TypeName(q) & " X=" & q.X & " Y=" & q.Y & " Name=" & q.Name & " Tag=" & q.Tag & " child X=" & q.Child.X & " Name=" & q.Child.Name & " same=" & (q Is pt)
    P "Z=" & pb2.ReadProperty("Z")
    Set q = Nothing
    P "== read again"
    Set q = pb2.ReadProperty("P")
    P "Id " & q.Id
    Set q = Nothing
    P "== the same object twice"
    Set pb = New PropertyBag
    pb.WriteProperty "P1", pt
    pb.WriteProperty "P2", pt
    b = pb.Contents: Hx "P1 P2", b
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set q = pb2.ReadProperty("P1")
    Set q2 = pb2.ReadProperty("P2")
    P "P1 is P2: " & (q Is q2)
    Set q = Nothing: Set q2 = Nothing
    P "== child written without a default (gCM 1)"
    gCM = 1
    Set q = New CPoint
    Set pb = New PropertyBag
    pb.WriteProperty "Q", q
    b = pb.Contents: Hx "Q gCM1", b
    Set q = Nothing
    gCM = 0
    P "== Object and Variant"
    Set o = pt
    Set pb = New PropertyBag
    pb.WriteProperty "O", o
    Set v = pt
    pb.WriteProperty "V", v
    Set v = Nothing: Set o = Nothing
    b = pb.Contents
    P "O V len=" & (UBound(b) + 1) & " vt " & b(8) & " " & b(9)
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set v = pb2.ReadProperty("V")
    P "v " & TypeName(v) & " " & VarType(v)
    Set v = Nothing
    Set o = pb2.ReadProperty("O")
    P "o " & TypeName(o)
    Set o = Nothing
    P "== wrong types"
    Dim pl As CPlain, n As Long
    Set pl = pb2.ReadProperty("V")
    E "Set CPlain"
    n = pb2.ReadProperty("V")
    E "Let Long"
    P "== missing"
    Set q = pb2.ReadProperty("Nope", Nothing)
    E "default Nothing"
    P TypeName(q)
    Set q = pb2.ReadProperty("Nope")
    E "no default"
    P "== Nothing"
    Set pb = New PropertyBag
    pb.WriteProperty "N", Nothing
    b = pb.Contents: Hx "N", b
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set q = pb2.ReadProperty("N")
    E "read N"
    P TypeName(q)
    P "== not persistable"
    Set c = New CPlain
    Set pb = New PropertyBag
    pb.WriteProperty "C", c
    E "CPlain"
    b = pb.Contents: Hx "after", b
    Dim col As New Collection
    Set pb = New PropertyBag
    pb.WriteProperty "Col", col
    E "Collection"
    P "== a class without events"
    Set ce = New CEmpty
    ce.V = 9
    Set pb = New PropertyBag
    pb.WriteProperty "CE", ce
    b = pb.Contents: Hx "CE", b
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set ce = pb2.ReadProperty("CE")
    P "ce.V=" & ce.V
    P "== objects in an object's bag (gCM 2)"
    gCM = 2
    Set pb = New PropertyBag
    pb.WriteProperty "P", pt
    b = pb.Contents: Hx "P gCM2", b
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set q = pb2.ReadProperty("P")
    Set q = Nothing
    P "== Empty in an object's bag (gCM 3)"
    gCM = 3
    Set q = New CPoint
    q.Name = "e"
    Set pb = New PropertyBag
    pb.WriteProperty "Q", q
    Set q = Nothing
    b = pb.Contents: Hx "Q gCM3", b
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set q = pb2.ReadProperty("Q")
    Set q = Nothing
    gCM = 0
    P "== a Private class"
    Set pv = New CPriv
    pv.S = "priv"
    Set pb = New PropertyBag
    pb.WriteProperty "PV", pv
    Set pv = Nothing
    Set pb2 = New PropertyBag
    pb2.Contents = pb.Contents
    Set pv = pb2.ReadProperty("PV")
    P "read PV: err " & Err.Number    ' (713 with the CLSID of the class, a new one in each build of VB6)
    Err.Clear
    P TypeName(pv)
    P "pv.S=" & pv.S
    Set pv = Nothing
    P "== cut short, a CLSID of no class"
    b = pb2.Contents
    ReDim Preserve b(20)
    Set pb = New PropertyBag
    pb.Contents = b
    E "cut"
    Set pb = New PropertyBag
    pb.WriteProperty "P", pt
    b = pb.Contents
    b(22) = b(22) Xor &HFF
    Set pb2 = New PropertyBag
    pb2.Contents = b
    Set q = pb2.ReadProperty("P")
    E "CLSID"
    P TypeName(q)
    P "== CreateObject"
    Set q = CreateObject("f_ps24.CPoint")
    E "CreateObject"
    Set q = Nothing
    P "== a default that is the object, a bag never written"
    Set pb = New PropertyBag
    pb.WriteProperty "P", pt, pt
    b = pb.Contents
    P "len " & (UBound(b) - LBound(b) + 1)
    P "== PropertyChanged"
    pt.Changed
    P "== the bytes in a file, VB6's bytes (vb6pb.bin: pb24.bin of VB6)"
    Set pb = New PropertyBag
    pb.WriteProperty "P", pt
    b = pb.Contents
    n = FreeFile
    Open App.Path & "\pb24.bin" For Binary Access Write As #n
    Put #n, , b
    Close #n
    If Dir(App.Path & "\vb6pb.bin") <> "" Then
        n = FreeFile
        Open App.Path & "\vb6pb.bin" For Binary Access Read As #n
        ReDim b(LOF(n) - 1)
        Get #n, , b
        Close #n
        Set pb2 = New PropertyBag
        pb2.Contents = b
        Set q = pb2.ReadProperty("P")
        P "vb6pb: X=" & q.X & " Name=" & q.Name & " Child=" & q.Child.Name
        Set q = Nothing
    End If
    P "== end"
    Set pt = Nothing
    P "done"
    Close #F
End Sub
