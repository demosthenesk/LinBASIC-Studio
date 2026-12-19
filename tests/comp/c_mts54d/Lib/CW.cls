VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 2  'RequiresTransaction
END
Attribute VB_Name = "CW"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 54 (LinBASIC Studio): the databases of the runtime in one transaction of COM+ - a Jet file, a SQLite file, a
' dBASE folder (an installable ISAM), an ODBC data source; DAO; a child writing the same file; OLE DB Services -4

' a row of K in each connection string of cs (Chr(1) between them), then the vote
Public Function Put(ByVal cs As String, ByVal k As String, ByVal how As String) As String
    Dim v As Variant
    For Each v In Split(cs, Chr(1))
        PutRow CStr(v), k
    Next
    Vote how
    Put = "ok"
End Function

' the row of DAO (OpenDatabase of the Jet file)
Public Function PutDao(ByVal file As String, ByVal k As String, ByVal how As String) As String
    Dim e As Object, db As Object
    Set e = CreateObject("DAO.DBEngine.36")
    Set db = e.OpenDatabase(file)
    db.Execute "INSERT INTO T (K, V) VALUES ('" & k & "', 1)"
    db.Close
    Vote how
    PutDao = "ok"
End Function

' the root and a child write the same database
Public Function Both(ByVal cs As String, ByVal k As String, ByVal how As String) As String
    Dim c As Object
    PutRow cs, k
    Set c = GetObjectContext.CreateInstance("Dtc54.CC")
    Both = c.Put(cs, k, "complete")
    PutRow cs, k
    Vote how
End Function
