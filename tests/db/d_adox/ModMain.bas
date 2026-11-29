Attribute VB_Name = "ModMain"
Option Explicit
' d_adox: ADOX (Microsoft ADO Ext. 2.8 for DDL and Security) over a Jet 4 .mdb
Dim f As Integer

Sub P(s As String)
    Print #f, s
End Sub

Sub E(lbl As String)
    If Err.Number <> 0 Then P "  err " & lbl & ": " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
    Err.Clear
End Sub

Function V(x As Variant) As String
    If IsNull(x) Then
        V = "Null"
    ElseIf IsEmpty(x) Then
        V = "Empty"
    ElseIf IsObject(x) Then
        V = "obj " & TypeName(x)
    Else
        V = CStr(x) & ":" & VarType(x)
    End If
End Function

Function CS(db As String) As String
    CS = "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & db
End Function

Sub ListTable(t As ADOX.Table)
    Dim c As ADOX.Column, ix As ADOX.Index, k As ADOX.Key, i As Long, s As String
    P "table " & t.Name & " [" & t.Type & "] created " & VarType(t.DateCreated) & " cols " & t.Columns.Count
    For Each c In t.Columns
        s = "  col " & c.Name & " type " & c.Type & " size " & c.DefinedSize & " prec " & c.Precision & " scale " & c.NumericScale & " attr " & c.Attributes
        s = s & " auto " & V(c.Properties("Autoincrement").Value) & " null " & V(c.Properties("Nullable").Value)
        s = s & " def " & V(c.Properties("Default").Value) & " desc " & V(c.Properties("Description").Value)
        s = s & " azl " & V(c.Properties("Jet OLEDB:Allow Zero Length").Value)
        s = s & " vr " & V(c.Properties("Jet OLEDB:Column Validation Rule").Value)
        s = s & " comp " & V(c.Properties("Jet OLEDB:Compressed UNICODE Strings").Value)
        P s
        E "col " & c.Name
    Next
    For Each ix In t.Indexes
        s = "  index " & ix.Name & " pk " & ix.PrimaryKey & " uniq " & ix.Unique & " nulls " & ix.IndexNulls & " clus " & ix.Clustered & " cols"
        For i = 0 To ix.Columns.Count - 1
            s = s & " " & ix.Columns(i).Name & "/" & ix.Columns(i).SortOrder
        Next
        P s
        E "index"
    Next
    For Each k In t.Keys
        s = "  key " & k.Name & " type " & k.Type & " rel [" & k.RelatedTable & "] upd " & k.UpdateRule & " del " & k.DeleteRule & " cols"
        For i = 0 To k.Columns.Count - 1
            s = s & " " & k.Columns(i).Name & ">" & k.Columns(i).RelatedColumn
        Next
        P s
        E "key"
    Next
End Sub

Sub Main()
    Dim db As String, db2 As String, cat As ADOX.Catalog, t As ADOX.Table, c As ADOX.Column
    Dim ix As ADOX.Index, k As ADOX.Key, i As Long, s As String, pr As ADODB.Property
    Dim cmd As ADODB.Command, cn As ADODB.Connection, cn2 As ADODB.Connection, rs As ADODB.Recordset
    Dim vw As ADOX.View, pc As ADOX.Procedure
    f = FreeFile
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    Open App.Path & "\expected\d_adox.txt" For Output As #f
    db = App.Path & "\adox1.mdb"
    db2 = App.Path & "\adox2.mdb"
    If Dir(db) <> "" Then Kill db
    If Dir(db2) <> "" Then Kill db2
    On Error Resume Next

    P "-- closed"
    Set cat = New ADOX.Catalog
    P "conn " & V(cat.ActiveConnection)
    E "conn"
    P "tables " & cat.Tables.Count
    E "tables"

    P "-- create"
    cat.Create CS(db)
    E "create"
    P "file " & (Dir(db) <> "") & " conn " & TypeName(cat.ActiveConnection) & " state " & cat.ActiveConnection.State
    P "provider " & cat.ActiveConnection.Provider
    P "tables " & cat.Tables.Count
    For Each t In cat.Tables
        P "  " & t.Name & " [" & t.Type & "]"
    Next
    cat.Create CS(db)
    E "create again"

    P "-- new table"
    Set t = New ADOX.Table
    P "new name [" & t.Name & "] type [" & t.Type & "] cols " & t.Columns.Count
    E "new"
    P "parent " & (t.ParentCatalog Is Nothing)
    E "parent get"
    Set c = New ADOX.Column
    P "new col [" & c.Name & "] type " & c.Type & " size " & c.DefinedSize & " attr " & c.Attributes & " prec " & c.Precision & " props " & c.Properties.Count
    E "new col"
    Set ix = New ADOX.Index
    P "new index [" & ix.Name & "] pk " & ix.PrimaryKey & " uniq " & ix.Unique & " nulls " & ix.IndexNulls & " clus " & ix.Clustered
    E "new index"
    Set k = New ADOX.Key
    P "new key [" & k.Name & "] type " & k.Type & " upd " & k.UpdateRule & " del " & k.DeleteRule & " rel [" & k.RelatedTable & "]"
    E "new key"
    t.Name = "People"
    Set t.ParentCatalog = cat
    E "parent"
    Set c = New ADOX.Column
    c.Name = "ID"
    c.Type = adInteger
    Set c.ParentCatalog = cat
    c.Properties("Autoincrement") = True
    E "auto"
    t.Columns.Append c
    t.Columns.Append "Name", adVarWChar, 50
    t.Columns("Name").Properties("Nullable") = False
    t.Columns("Name").Properties("Jet OLEDB:Allow Zero Length") = True
    t.Columns("Name").Properties("Description") = "the name"
    E "name props"
    t.Columns.Append "Born", adDate
    t.Columns("Born").Attributes = adColNullable
    t.Columns.Append "Age", adSmallInt
    t.Columns("Age").Properties("Default") = 18
    t.Columns("Age").Properties("Jet OLEDB:Column Validation Rule") = ">=0"
    t.Columns("Age").Properties("Jet OLEDB:Column Validation Text") = "no negative age"
    E "age props"
    t.Columns.Append "Small", adUnsignedTinyInt
    t.Columns.Append "Sng", adSingle
    t.Columns.Append "Dbl", adDouble
    t.Columns.Append "Money", adCurrency
    t.Columns.Append "Flag", adBoolean
    t.Columns.Append "Notes", adLongVarWChar
    t.Columns.Append "Pic", adLongVarBinary
    t.Columns.Append "G", adGUID
    t.Columns.Append "Code", adWChar, 10
    t.Columns.Append "Num", adNumeric
    t.Columns("Num").Precision = 10
    t.Columns("Num").NumericScale = 2
    t.Columns.Append "Bin", adVarBinary, 20
    E "append cols"
    t.Keys.Append "PrimaryKey", adKeyPrimary, "ID"
    E "pk"
    P "before append cols " & t.Columns.Count & " keys " & t.Keys.Count
    cat.Tables.Append t
    E "append table"
    P "after append [" & t.Type & "] count " & cat.Tables.Count

    Set t = New ADOX.Table
    t.Name = "Pets"
    t.Columns.Append "PetID", adInteger
    t.Columns.Append "Owner", adInteger
    t.Columns.Append "PetName", adVarWChar, 30
    t.Keys.Append "PK_Pets", adKeyPrimary, "PetID"
    t.Keys.Append "FK_Owner", adKeyForeign, "Owner", "People", "ID"
    t.Keys("FK_Owner").UpdateRule = adRICascade
    t.Keys("FK_Owner").DeleteRule = adRICascade
    E "fk"
    t.Keys.Append "UQ_Name", adKeyUnique, "PetName"
    E "uq"
    cat.Tables.Append t
    E "append pets"

    Set ix = New ADOX.Index
    ix.Name = "ByName"
    ix.Columns.Append "Name"
    ix.Columns("Name").SortOrder = adSortDescending
    ix.IndexNulls = adIndexNullsIgnore
    cat.Tables("People").Indexes.Append ix
    E "index"
    Set ix = New ADOX.Index
    ix.Name = "UBorn"
    ix.Unique = True
    ix.Columns.Append "Born"
    ix.Columns.Append "Age"
    cat.Tables("People").Indexes.Append ix
    E "index2"
    cat.Tables("People").Indexes.Append "ByAge", "Age"
    E "index3"

    P "-- list"
    cat.Tables.Refresh
    P "tables " & cat.Tables.Count
    For Each t In cat.Tables
        If t.Type <> "SYSTEM TABLE" And t.Type <> "ACCESS TABLE" Then ListTable t Else P "table " & t.Name & " [" & t.Type & "]"
    Next
    E "list"

    P "-- properties"
    Set c = cat.Tables("People").Columns("Name")
    P "col props " & c.Properties.Count
    For Each pr In c.Properties
        P "  " & pr.Name & " = " & V(pr.Value) & " type " & pr.Type & " attr " & pr.Attributes
    Next
    E "col props"
    P "table props " & cat.Tables("People").Properties.Count
    For Each pr In cat.Tables("People").Properties
        P "  " & pr.Name & " = " & V(pr.Value) & " type " & pr.Type
    Next
    E "table props"
    P "index props " & cat.Tables("People").Indexes("ByName").Properties.Count
    For Each pr In cat.Tables("People").Indexes("ByName").Properties
        P "  " & pr.Name & " = " & V(pr.Value)
    Next
    E "index props"

    P "-- views and procedures"
    Set cmd = New ADODB.Command
    cmd.CommandText = "SELECT Name, Age FROM People WHERE Age > 20"
    cat.Views.Append "Adults", cmd
    E "view"
    Set cmd = New ADODB.Command
    cmd.CommandText = "PARAMETERS [MinAge] Short; SELECT * FROM People WHERE Age >= [MinAge]"
    cat.Procedures.Append "OlderThan", cmd
    E "proc"
    Set cmd = New ADODB.Command
    cmd.CommandText = "DELETE FROM Pets WHERE PetName = 'x'"
    cat.Procedures.Append "DelX", cmd
    E "proc2"
    cat.Views.Refresh
    cat.Procedures.Refresh
    P "views " & cat.Views.Count
    For Each vw In cat.Views
        P "  view " & vw.Name & " [" & vw.Command.CommandText & "] " & TypeName(vw.Command) & " " & VarType(vw.DateCreated)
    Next
    E "views"
    P "procedures " & cat.Procedures.Count
    For Each pc In cat.Procedures
        P "  proc " & pc.Name & " [" & pc.Command.CommandText & "] params " & pc.Command.Parameters.Count
    Next
    E "procs"
    cat.Tables.Refresh
    P "tables now " & cat.Tables.Count
    For Each t In cat.Tables
        If t.Type <> "SYSTEM TABLE" And t.Type <> "ACCESS TABLE" Then P "  " & t.Name & " [" & t.Type & "]"
    Next
    Set cmd = cat.Procedures("OlderThan").Command
    Dim prm As ADODB.Parameter
    For Each prm In cmd.Parameters
        P "  param [" & prm.Name & "] type " & prm.Type & " dir " & prm.Direction & " size " & prm.Size & " value " & V(prm.Value)
    Next
    E "params"
    P "cmd conn " & TypeName(cmd.ActiveConnection) & " type " & cmd.CommandType & " name [" & cmd.Name & "]"
    E "cmd conn"
    cmd.Parameters(0).Value = 1
    E "param"

    P "-- data"
    Set t = New ADOX.Table
    t.Name = "Kids"
    Set t.ParentCatalog = cat
    t.Columns.Append "KID", adInteger
    t.Columns("KID").Properties("Autoincrement") = True
    t.Columns.Append "KName", adVarWChar, 20
    t.Columns("KName").Attributes = adColNullable
    t.Columns.Append "KAge", adSmallInt
    t.Columns("KAge").Properties("Default") = 7
    t.Columns("KAge").Properties("Jet OLEDB:Column Validation Rule") = ">=0"
    t.Columns("KAge").Properties("Jet OLEDB:Column Validation Text") = "no negative age"
    t.Columns.Append "KNote", adVarWChar, 10
    E "kids cols"
    cat.Tables.Append t
    E "kids"
    Set cn = cat.ActiveConnection
    cn.Execute "INSERT INTO Kids (KName, KAge, KNote) VALUES ('Ann', 30, 'a')"
    cn.Execute "INSERT INTO Kids (KName, KNote) VALUES ('Bob', 'b')"
    cn.Execute "INSERT INTO Kids (KNote) VALUES ('c')"
    E "kids insert"
    cn.Execute "INSERT INTO Kids (KName, KAge, KNote) VALUES ('Neg', -1, 'n')"
    E "kids neg"
    cn.Execute "INSERT INTO Kids (KName, KAge) VALUES ('NoNote', 1)"
    E "kids nonote"
    cn.Execute "INSERT INTO Kids (KName, KAge, KNote) VALUES ('Empty', 1, '')"
    E "kids empty"
    Set rs = cn.Execute("SELECT * FROM Kids ORDER BY KID")
    Do Until rs.EOF
        P "  kid " & rs!KID & " " & V(rs!KName.Value) & " " & V(rs!KAge.Value) & " " & V(rs!KNote.Value)
        rs.MoveNext
    Loop
    rs.Close
    cn.Execute "INSERT INTO People ([Name], [Born], [Age], [Small], [Sng], [Dbl], [Money], [Flag], [G], [Code], [Num], [Notes]) VALUES ('Ann', #1/2/1990#, 30, 1, 1, 1, 1, True, '{00000600-0000-0010-8000-00AA006D2EA4}', 'c', 1, 'n')"
    E "people insert"
    cn.Execute "INSERT INTO People (Name, Born, Age) VALUES ('Ann', #1/2/1990#, 30)"
    cn.Execute "INSERT INTO People (Name, Age) VALUES ('Bob', 10)"
    cn.Execute "INSERT INTO People (Name) VALUES ('Cy')"
    E "insert"
    cn.Execute "INSERT INTO People (Name, Age) VALUES ('Neg', -1)"
    E "insert neg"
    cn.Execute "INSERT INTO People (Name, Age) VALUES ('', 5)"
    E "insert empty"
    Set rs = cn.Execute("SELECT ID, Name, Age FROM People ORDER BY ID")
    Do Until rs.EOF
        P "  row " & rs!ID & " " & rs!Name & " " & V(rs!Age.Value)
        rs.MoveNext
    Loop
    rs.Close
    Set rs = cn.Execute("Adults")
    P "adults " & rs.Fields.Count & " " & rs!Name
    rs.Close
    E "adults"
    Set rs = cmd.Execute
    E "older exec"
    P "older " & rs.State & " " & rs!Name
    rs.Close
    E "older"

    P "-- delete"
    cat.Tables("People").Indexes.Delete "ByAge"
    E "del index"
    cat.Tables("People").Columns.Delete "Bin"
    E "del col"
    cat.Tables("People").Columns.Append "Extra", adInteger
    E "add col"
    cat.Views.Delete "Adults"
    E "del view"
    cat.Procedures.Delete "DelX"
    E "del proc"
    cat.Tables.Delete "People"
    E "del people (fk)"
    P "people cols " & cat.Tables("People").Columns.Count & " indexes " & cat.Tables("People").Indexes.Count
    For Each c In cat.Tables("People").Columns
        s = s & " " & c.Name
    Next
    P " " & s
    P "views " & cat.Views.Count & " procs " & cat.Procedures.Count

    P "-- errors"
    Set t = cat.Tables("Nope")
    E "item"
    Set t = cat.Tables(99)
    E "item 99"
    Set t = New ADOX.Table
    t.Name = "Pets"
    t.Columns.Append "X", adInteger
    cat.Tables.Append t
    E "dup table"
    Set t = New ADOX.Table
    t.Name = "Empty1"
    cat.Tables.Append t
    E "no columns"
    P "empty1 [" & cat.Tables("Empty1").Type & "] " & cat.Tables("Empty1").Columns.Count
    E "empty1"
    Set t = New ADOX.Table
    cat.Tables.Append t
    E "no name"
    Set t = New ADOX.Table
    t.Columns.Append "N1", adInteger
    cat.Tables.Append t
    E "no name col"
    Set t = New ADOX.Table
    t.Name = "NoColName"
    t.Columns.Append "", adVarWChar
    E "empty col name"
    cat.Tables.Append t
    E "empty col name append"
    cat.Tables("Pets").Columns.Append "PetName", adInteger
    E "dup col"
    cat.Tables.Delete "Nope"
    E "del nope"
    cat.Tables("Pets").Name = "Pets2"
    E "rename"
    P "renamed " & cat.Tables("Pets2").Name
    E "renamed"
    cat.Tables("Pets2").Columns("PetName").Name = "PName"
    E "rename col"
    P "renamed col " & cat.Tables("Pets2").Columns("PName").DefinedSize
    E "renamed col"
    Set c = New ADOX.Column
    c.Name = "Q"
    c.Properties("Autoincrement") = True
    E "props no parent"
    P "users " & cat.Users.Count
    E "users"
    P "groups " & cat.Groups.Count
    E "groups"
    P "owner " & cat.GetObjectOwner("Pets2", adPermObjTable)
    E "owner"

    P "-- connection"
    Set cn2 = New ADODB.Connection
    cn2.Open CS(db)
    Dim cat2 As New ADOX.Catalog
    Set cat2.ActiveConnection = cn2
    E "set conn"
    P "same " & (cat2.ActiveConnection Is cn2) & " tables " & cat2.Tables.Count
    E "same"
    Dim cat3 As New ADOX.Catalog
    cat3.ActiveConnection = CS(db)
    E "let conn"
    P "let " & TypeName(cat3.ActiveConnection) & " " & (cat3.ActiveConnection Is cn2) & " " & cat3.Tables("Pets2").Columns.Count
    Set cat3.ActiveConnection = Nothing
    E "conn nothing"
    P "after nothing " & V(cat3.ActiveConnection)
    E "after nothing"
    Dim cat4 As New ADOX.Catalog
    cat4.ActiveConnection = cn2
    E "let conn obj"
    P "let obj " & TypeName(cat4.ActiveConnection) & " " & (cat4.ActiveConnection Is cn2)
    E "let obj"
    cn2.Close
    P "closed conn " & cat2.Tables.Count
    E "closed conn"

    P "-- link"
    Dim catB As New ADOX.Catalog
    catB.Create CS(db2)
    Set t = New ADOX.Table
    t.Name = "Remote"
    t.Columns.Append "R", adInteger
    catB.Tables.Append t
    E "remote"
    Set catB = Nothing
    Set t = New ADOX.Table
    t.Name = "Linked"
    Set t.ParentCatalog = cat
    t.Properties("Jet OLEDB:Create Link") = True
    t.Properties("Jet OLEDB:Link Datasource") = db2
    t.Properties("Jet OLEDB:Remote Table Name") = "Remote"
    cat.Tables.Append t
    E "link"
    cat.Tables.Refresh
    P "linked [" & cat.Tables("Linked").Type & "] " & cat.Tables("Linked").Columns.Count & " remote " & cat.Tables("Linked").Properties("Jet OLEDB:Remote Table Name").Value
    E "linked"

    P "-- all tables"
    cat.Tables.Refresh
    For Each t In cat.Tables
        P "  " & t.Name & " [" & t.Type & "]"
    Next
    cat.Tables("Empty1").Columns.Append "E1", adInteger
    E "empty1 col"
    cat.Tables.Refresh
    P "empty1 now " & cat.Tables("Empty1").Columns.Count & " " & cat.Tables("Empty1").Columns(0).Name
    E "empty1 now"
    P "-- dao"
    Set cat = Nothing
    Dim ddb As DAO.Database, td As DAO.TableDef, fd As DAO.Field
    Set ddb = DBEngine.OpenDatabase(db)
    Set td = ddb.CreateTableDef("DaoT")
    Set fd = td.CreateField("DID", dbLong)
    fd.Attributes = dbAutoIncrField
    td.Fields.Append fd
    td.Fields.Append td.CreateField("DText", dbText, 40)
    Set fd = td.CreateField("DReq", dbText, 5)
    fd.Required = True
    td.Fields.Append fd
    td.Fields.Append td.CreateField("DMemo", dbMemo)
    td.Fields.Append td.CreateField("DByte", dbByte)
    td.Fields.Append td.CreateField("DBool", dbBoolean)
    td.Fields.Append td.CreateField("DDate", dbDate)
    ddb.TableDefs.Append td
    ddb.TableDefs("DaoT").Fields("DText").DefaultValue = "x"
    ddb.Close
    E "dao"
    Set cat = New ADOX.Catalog
    cat.ActiveConnection = CS(db)
    ListTable cat.Tables("DaoT")
    E "dao list"
    P "-- typename"
    P TypeName(cat) & " " & TypeName(cat.Tables) & " " & TypeName(cat.Tables("Pets2")) & " " & TypeName(cat.Tables("Pets2").Columns) & " " & TypeName(cat.Tables("Pets2").Columns(0)) & " " & TypeName(cat.Tables("Pets2").Indexes) & " " & TypeName(cat.Tables("Pets2").Keys) & " " & TypeName(cat.Views) & " " & TypeName(cat.Procedures) & " " & TypeName(cat.Tables("Pets2").Properties)
    Dim o As Object
    Set o = CreateObject("ADOX.Catalog")
    P "createobject " & TypeName(o)
    E "createobject"
    Set cat = Nothing
    P "end"
    Close #f
End Sub
