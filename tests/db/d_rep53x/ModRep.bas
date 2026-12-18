Attribute VB_Name = "ModRep"
Option Explicit
' d_rep53x (Phase 53 part 3): db.Close twice (and the other ways an object of DAO is closed twice); Jet 3.5 replicas
' (m3.mdb, r3.mdb: a Design Master of Jet 3.5 and its replica) with indirect, Internet and direct exchanges through JRO
' (Jet 4's provider), DAO 3.6 and DAO 3.51 (DBEngine.35). Expected: the output of VB6 (VB-TESTS/DEV-53/d_rep53x).
Private gF As Integer
Private P As String

Private Sub L(ByVal s As String)
    Print #gF, s
End Sub

Private Sub E(ByVal lbl As String)
    If Err.Number <> 0 Then L "  err " & lbl & ": " & Err.Number & " [" & Err.Description & "] " & Err.Source Else L "  ok " & lbl
    Err.Clear
End Sub

Sub Main()
    Dim db As DAO.Database, db2 As DAO.Database, ws As DAO.Workspace, rs As DAO.Recordset, qd As DAO.QueryDef, r As Object, e35 As Object, d35 As Object
    On Error Resume Next
    P = App.Path & "\"
    MkDir P & "expected"
    gF = FreeFile
    Open P & "expected\d_rep53x.txt" For Output As #gF
    Kill P & "a.mdb"
    Err.Clear
    L "== close twice"
    Set db = DBEngine.CreateDatabase(P & "a.mdb", dbLangGeneral)
    db.Execute "CREATE TABLE T (ID LONG)"
    db.Close
    E "close 1"
    db.Close
    E "close 2"
    db.Close
    E "close 3"
    L "  name: " & db.Name
    E "name after close"
    Set db = DBEngine.OpenDatabase(P & "a.mdb")
    Set rs = db.OpenRecordset("T")
    db.Close
    E "close db with rs open"
    rs.Close
    E "rs.Close after db.Close"
    Set db = DBEngine.OpenDatabase(P & "a.mdb")
    Set rs = db.OpenRecordset("T")
    rs.Close
    E "rs close 1"
    rs.Close
    E "rs close 2"
    db.Close
    Set ws = DBEngine.CreateWorkspace("w2", "admin", "")
    Set db = ws.OpenDatabase(P & "a.mdb")
    ws.Close
    E "ws.Close"
    db.Close
    E "db.Close after ws.Close"
    ws.Close
    E "ws.Close twice"
    Set db = DBEngine.OpenDatabase(P & "a.mdb")
    Set db2 = db
    db.Close
    db2.Close
    E "close through a second variable"
    Set db = DBEngine.OpenDatabase(P & "a.mdb")
    Set qd = db.CreateQueryDef("", "SELECT * FROM T")
    qd.Close
    E "qd close 1"
    qd.Close
    E "qd close 2"
    db.Close
    Set db = DBEngine.Workspaces(0).OpenDatabase(P & "a.mdb")
    DBEngine.Workspaces(0).Close
    E "Workspaces(0).Close"
    db.Close
    E "db.Close after Workspaces(0).Close"
    L "== Jet 3.5 replicas: indirect, Internet"
    Set r = CreateObject("JRO.Replica")
    r.ActiveConnection = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & P & "m3.mdb"
    E "jro connect m3"
    L "  ReplicaType " & r.ReplicaType
    E "jro ReplicaType"
    r.Synchronize "WIN7-32B-DEVEL", 3, 1
    E "jro indirect"
    r.Synchronize "http://192.168.1.12/repdrop/s.mdb", 3, 3
    E "jro internet"
    r.Synchronize P & "r3.mdb", 3, 2
    E "jro direct m3 r3"
    Set r = Nothing
    Set db = DBEngine.OpenDatabase(P & "m3.mdb")
    E "dao36 open m3"
    db.Synchronize "http://192.168.1.12/repdrop/s.mdb", dbRepImpExpChanges + dbRepSyncInternet
    E "dao36 internet"
    db.Synchronize P & "r3.mdb", dbRepImpExpChanges
    E "dao36 direct"
    db.Close
    Set e35 = CreateObject("DAO.DBEngine.35")
    E "DBEngine.35"
    Set d35 = e35.OpenDatabase(P & "m3.mdb")
    E "dao351 open m3"
    d35.Synchronize "http://192.168.1.12/repdrop/s.mdb", 4 + 16
    E "dao351 internet"
    d35.Synchronize "http://nosuch53/repdrop/s.mdb", 4 + 16
    E "dao351 internet other server"
    d35.Synchronize "WIN7-32B-DEVEL", 4
    E "dao351 a name"
    d35.Close
    d35.Close
    E "dao351 close twice"
    L "== end"
    Close #gF
End Sub
