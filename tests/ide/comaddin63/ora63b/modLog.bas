Attribute VB_Name = "modLog"
Option Explicit
Public gLog As String

Public Sub L(ByVal s As String)
    Dim f As Integer
    If gLog = "" Then gLog = App.Path & "\log.txt"
    f = FreeFile
    Open gLog For Append As #f
    Print #f, s
    Close #f
End Sub

Public Function CustomInfo(custom() As Variant) As String
    Dim lb As Long, ub As Long
    On Error GoTo bad
    lb = LBound(custom)
    ub = UBound(custom)
    CustomInfo = lb & ".." & ub
    Exit Function
bad:
    CustomInfo = "err " & Err.Number
End Function

Public Function TN(o As Object) As String
    On Error GoTo bad
    TN = TypeName(o)
    Exit Function
bad:
    TN = "err " & Err.Number
End Function

Public Function B(ByVal v As Boolean) As String
    B = IIf(v, "True", "False")
End Function

Public Function FileOf(ByVal s As String) As String
    Dim i As Long
    i = InStrRev(s, "\")
    FileOf = Mid$(s, i + 1)
End Function
