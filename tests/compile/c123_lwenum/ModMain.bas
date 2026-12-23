Attribute VB_Name = "ModMain"
Option Explicit
Sub Main()
    Dim l As CList, v As Variant, n As Long
    Set l = New CList
    Set l.Items = New CItems
    l.Items.Add 10: l.Items.Add "abc": l.Items.Add New Collection: l.Items.Add 2.5
    For Each v In l
        n = n + 1
        Log n & " " & TypeName(v)
    Next
    Log "count " & n & " released " & Released
    For Each v In l
        n = n + 1
    Next
    Log "again " & n & " released " & Released
    Set l = Nothing
    Log "released " & Released
    Log "done"
End Sub

Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
