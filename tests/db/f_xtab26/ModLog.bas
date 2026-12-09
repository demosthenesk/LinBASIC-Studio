Attribute VB_Name = "ModLog"
Option Explicit
' crosstab queries (LinBASIC Studio, phase 26): the Data control, MSFlexGrid bound to it, the ADO Data control
' with DataGrid and a command of a Data Environment over TRANSFORM ... PIVOT

Public Function LogPath() As String
    LogPath = App.Path & "\expected\f_xtab26.txt"
End Function

Public Sub WriteLog(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open LogPath For Append As #f
    Print #f, s
    Close #f
End Sub

Public Function DbPath() As String
    DbPath = App.Path & "\xtabf.mdb"
End Function

' the database of the test, made with DAO without a reference (Jet 3: the Data control of VB6 is DAO 3.51)
Private Sub MakeDb()
    Dim e As Object, db As Object, r As Variant, i As Integer
    If Dir(DbPath) <> "" Then Kill DbPath
    Set e = CreateObject("DAO.DBEngine.36")
    Set db = e.CreateDatabase(DbPath, ";LANGID=0x0409;CP=1252;COUNTRY=0", 32)
    db.Execute "CREATE TABLE Sales (ID COUNTER PRIMARY KEY, Region TEXT(20), Product TEXT(20), Qty LONG)"
    r = Array("'East','Apple',10", "'East','Pear',5", "'West','Apple',7", "'west','Plum',3", "'East','Apple',4", _
              "'North','Pear',8", "'North',Null,2", "Null,'Apple',6", "'South','Plum',9", "'East','plum',1")
    For i = 0 To UBound(r)
        db.Execute "INSERT INTO Sales (Region, Product, Qty) VALUES (" & r(i) & ")"
    Next
    db.CreateQueryDef "qXtab", "TRANSFORM Sum(Qty) AS SumQty SELECT Product FROM Sales GROUP BY Product PIVOT Region"
    db.Execute "CREATE TABLE Req (ID COUNTER, N LONG, M TEXT(10) NOT NULL)"
    db.Close
End Sub

Sub Main()
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    If Dir(LogPath) <> "" Then Kill LogPath
    MakeDb
    WriteLog "db made"
    Form1.Show
End Sub
