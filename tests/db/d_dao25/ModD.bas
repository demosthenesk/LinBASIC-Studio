Attribute VB_Name = "ModD"
Option Explicit
Dim F As Integer
Dim db As Database, rs As Recordset, o As Object, qd As QueryDef, v As Variant, t As Object, d As Object, n As Object
Dim Data0 As Object

Sub L(s As String)
    Print #F, s
End Sub

Sub ListRs(lab As String, r As Object)
    Dim n As Long, s As String
    On Error Resume Next
    L lab & ": " & TypeName(r) & " type " & r.Type & " fields " & r.Fields.Count & " upd " & r.Updatable
    For n = 0 To r.Fields.Count - 1
        L "  f " & r.Fields(n).Name & " " & r.Fields(n).Type & " " & r.Fields(n).Size & " " & r.Fields(n).Attributes
    Next
    Do Until r.EOF
        s = "  r"
        For n = 0 To r.Fields.Count - 1
            If Left$(r.Fields(0).Value & "", 4) = "MSys" Then Exit For
            If IsNull(r.Fields(n).Value) Then
                s = s & " Null"
            ElseIf VarType(r.Fields(n).Value) = vbDate Then
                s = s & " <date>"
            Else
                s = s & " " & r.Fields(n).Value
            End If
        Next
        If n > 0 Then L s
        r.MoveNext
    Loop
    If Err.Number Then L "  err " & Err.Number & " " & Err.Description
End Sub

Sub TypesTest(db As Database)
    Dim ds As Dynaset, sn As Snapshot, tb As Table, rs As Recordset, ob As Object, v As Variant
    On Error Resume Next
    Set ds = db.CreateDynaset("T")
    Err.Clear
    v = Empty: v = TypeName(ds)
    If Err.Number Then L "ds TypeName: err " & Err.Number & " " & Err.Description Else L "ds TypeName = " & CStr(v)
    Err.Clear
    v = Empty: v = ds.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    v = Empty: v = ds.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    v = Empty: v = ds!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    ds.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = ds.RecordCount
    If Err.Number Then L " count2: err " & Err.Number & " " & Err.Description Else L " count2 = " & CStr(v)
    Err.Clear
    ds.Edit
    If Err.Number Then L " edit: err " & Err.Number & " " & Err.Description Else L " edit: ok"
    Err.Clear
    ds!Nm = "three"
    If Err.Number Then L " set: err " & Err.Number & " " & Err.Description Else L " set: ok"
    Err.Clear
    ds.Update
    If Err.Number Then L " update: err " & Err.Number & " " & Err.Description Else L " update: ok"
    Set sn = db.CreateSnapshot("T")
    Err.Clear
    v = Empty: v = TypeName(sn)
    If Err.Number Then L "sn TypeName: err " & Err.Number & " " & Err.Description Else L "sn TypeName = " & CStr(v)
    Err.Clear
    v = Empty: v = sn.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    sn.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = sn.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Set tb = db.OpenTable("T")
    Err.Clear
    v = Empty: v = TypeName(tb)
    If Err.Number Then L "tb TypeName: err " & Err.Number & " " & Err.Description Else L "tb TypeName = " & CStr(v)
    Err.Clear
    v = Empty: v = tb.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    tb.Index = "PK"
    If Err.Number Then L " index: err " & Err.Number & " " & Err.Description Else L " index: ok"
    Err.Clear
    tb.Seek ">=", 2
    If Err.Number Then L " seek: err " & Err.Number & " " & Err.Description Else L " seek: ok"
    Err.Clear
    v = Empty: v = tb!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear: Set sn = ds.CreateSnapshot
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "sn2 err: err " & Err.Number & " " & Err.Description Else L "sn2 err = " & CStr(v)
    Err.Clear
    v = Empty: v = sn.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear: Set ds = Nothing: Set ds = db.OpenRecordset("T", dbOpenDynaset)
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "ds=OpenRecordset dyn err: err " & Err.Number & " " & Err.Description Else L "ds=OpenRecordset dyn err = " & CStr(v)
    Err.Clear: Set ds = Nothing: Set ds = db.OpenRecordset("T", dbOpenSnapshot)
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "ds=snapshot err: err " & Err.Number & " " & Err.Description Else L "ds=snapshot err = " & CStr(v)
    Err.Clear
    v = Empty: v = ds.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear: Set ds = Nothing: Set ds = db.OpenRecordset("T", dbOpenTable)
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "ds=table err: err " & Err.Number & " " & Err.Description Else L "ds=table err = " & CStr(v)
    Err.Clear: Set tb = Nothing: Set tb = db.CreateDynaset("T")
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "tb=dynaset err: err " & Err.Number & " " & Err.Description Else L "tb=dynaset err = " & CStr(v)
    Err.Clear
    v = Empty: v = tb.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear: Set ob = db.CreateDynaset("T"): Set ds = ob
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "ds=object err: err " & Err.Number & " " & Err.Description Else L "ds=object err = " & CStr(v)
    Err.Clear
    v = Empty: v = TypeName(ob)
    If Err.Number Then L " ob TypeName: err " & Err.Number & " " & Err.Description Else L " ob TypeName = " & CStr(v)
    Err.Clear: Set rs = ds
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "rs=ds err: err " & Err.Number & " " & Err.Description Else L "rs=ds err = " & CStr(v)
    Err.Clear
    v = Empty: v = TypeName(rs)
    If Err.Number Then L " TypeName: err " & Err.Number & " " & Err.Description Else L " TypeName = " & CStr(v)
    Err.Clear
    v = Empty: v = (ds Is rs)
    If Err.Number Then L "ds is rs: err " & Err.Number & " " & Err.Description Else L "ds is rs = " & CStr(v)
    Err.Clear
    ds.Close
    If Err.Number Then L "ds.Close: err " & Err.Number & " " & Err.Description Else L "ds.Close: ok"
    Err.Clear: Set ds = Nothing: Set ds = Data0
    Err.Clear
    v = Empty: v = Err.Number
    If Err.Number Then L "nothing err: err " & Err.Number & " " & Err.Description Else L "nothing err = " & CStr(v)
End Sub

Sub Part1()
    On Error Resume Next
    Set t = db.OpenTable("T")
    Set d = db.CreateDynaset("SELECT * FROM T WHERE ID > 1")
    Set n = db.CreateSnapshot("T")
    Err.Clear
    v = Empty: v = t.Type
    If Err.Number Then L "t.Type: err " & Err.Number & " " & Err.Description Else L "t.Type = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Updatable
    If Err.Number Then L "t.Updatable: err " & Err.Number & " " & Err.Description Else L "t.Updatable = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Bookmarkable
    If Err.Number Then L "t.Bookmarkable: err " & Err.Number & " " & Err.Description Else L "t.Bookmarkable = " & CStr(v)
    Err.Clear
    v = Empty: v = t.LockEdits
    If Err.Number Then L "t.LockEdits: err " & Err.Number & " " & Err.Description Else L "t.LockEdits = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Filter
    If Err.Number Then L "t.Filter: err " & Err.Number & " " & Err.Description Else L "t.Filter = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Sort
    If Err.Number Then L "t.Sort: err " & Err.Number & " " & Err.Description Else L "t.Sort = " & CStr(v)
    Err.Clear
    v = Empty: v = t.RecordCount
    If Err.Number Then L "t.RecordCount: err " & Err.Number & " " & Err.Description Else L "t.RecordCount = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Name
    If Err.Number Then L "t.Name: err " & Err.Number & " " & Err.Description Else L "t.Name = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Index
    If Err.Number Then L "t.Index: err " & Err.Number & " " & Err.Description Else L "t.Index = " & CStr(v)
    Err.Clear
    v = Empty: v = t.NoMatch
    If Err.Number Then L "t.NoMatch: err " & Err.Number & " " & Err.Description Else L "t.NoMatch = " & CStr(v)
    Err.Clear
    v = Empty: v = t.EOF
    If Err.Number Then L "t.EOF: err " & Err.Number & " " & Err.Description Else L "t.EOF = " & CStr(v)
    Err.Clear
    v = Empty: v = t.BOF
    If Err.Number Then L "t.BOF: err " & Err.Number & " " & Err.Description Else L "t.BOF = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Transactions
    If Err.Number Then L "t.Transactions: err " & Err.Number & " " & Err.Description Else L "t.Transactions = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(t.DateCreated)
    If Err.Number Then L "t.DateCreated vartype: err " & Err.Number & " " & Err.Description Else L "t.DateCreated vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(t.LastUpdated)
    If Err.Number Then L "t.LastUpdated vartype: err " & Err.Number & " " & Err.Description Else L "t.LastUpdated vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Fields.Count
    If Err.Number Then L "t.Fields.Count: err " & Err.Number & " " & Err.Description Else L "t.Fields.Count = " & CStr(v)
    Err.Clear
    v = Empty: v = t.AbsolutePosition
    If Err.Number Then L "t.AbsolutePosition: err " & Err.Number & " " & Err.Description Else L "t.AbsolutePosition = " & CStr(v)
    Err.Clear
    v = Empty: v = t.PercentPosition
    If Err.Number Then L "t.PercentPosition: err " & Err.Number & " " & Err.Description Else L "t.PercentPosition = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Restartable
    If Err.Number Then L "t.Restartable: err " & Err.Number & " " & Err.Description Else L "t.Restartable = " & CStr(v)
    Err.Clear
    v = Empty: v = t.CacheSize
    If Err.Number Then L "t.CacheSize: err " & Err.Number & " " & Err.Description Else L "t.CacheSize = " & CStr(v)
    Err.Clear
    v = Empty: v = t.EditMode
    If Err.Number Then L "t.EditMode: err " & Err.Number & " " & Err.Description Else L "t.EditMode = " & CStr(v)
    Err.Clear
    v = Empty: v = t.ValidationRule
    If Err.Number Then L "t.ValidationRule: err " & Err.Number & " " & Err.Description Else L "t.ValidationRule = " & CStr(v)
    Err.Clear
    v = Empty: v = t.ValidationText
    If Err.Number Then L "t.ValidationText: err " & Err.Number & " " & Err.Description Else L "t.ValidationText = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(t.Properties.Count)
    If Err.Number Then L "t.Properties.Count vartype: err " & Err.Number & " " & Err.Description Else L "t.Properties.Count vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = t.RecordStatus
    If Err.Number Then L "t.RecordStatus: err " & Err.Number & " " & Err.Description Else L "t.RecordStatus = " & CStr(v)
    Err.Clear
    v = Empty: v = t.BatchSize
    If Err.Number Then L "t.BatchSize: err " & Err.Number & " " & Err.Description Else L "t.BatchSize = " & CStr(v)
    Err.Clear
    v = Empty: v = t.StillExecuting
    If Err.Number Then L "t.StillExecuting: err " & Err.Number & " " & Err.Description Else L "t.StillExecuting = " & CStr(v)
    Err.Clear
    v = Empty: v = t.UpdateOptions
    If Err.Number Then L "t.UpdateOptions: err " & Err.Number & " " & Err.Description Else L "t.UpdateOptions = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Fields(0).Name
    If Err.Number Then L "t.Fields(0).Name: err " & Err.Number & " " & Err.Description Else L "t.Fields(0).Name = " & CStr(v)
End Sub

Sub Part2()
    On Error Resume Next
    Err.Clear
    v = Empty: v = t.Fields(0).Type
    If Err.Number Then L "t.Fields(0).Type: err " & Err.Number & " " & Err.Description Else L "t.Fields(0).Type = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Fields(0).Attributes
    If Err.Number Then L "t.Fields(0).Attributes: err " & Err.Number & " " & Err.Description Else L "t.Fields(0).Attributes = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Fields(0).SourceTable
    If Err.Number Then L "t.Fields(0).SourceTable: err " & Err.Number & " " & Err.Description Else L "t.Fields(0).SourceTable = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Fields(0).Size
    If Err.Number Then L "t.Fields(0).Size: err " & Err.Number & " " & Err.Description Else L "t.Fields(0).Size = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Fields(1).Attributes
    If Err.Number Then L "t.Fields(1).Attributes: err " & Err.Number & " " & Err.Description Else L "t.Fields(1).Attributes = " & CStr(v)
    Err.Clear
    v = Empty: v = t.Fields(0).DataUpdatable
    If Err.Number Then L "t.Fields(0).DataUpdatable: err " & Err.Number & " " & Err.Description Else L "t.Fields(0).DataUpdatable = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Type
    If Err.Number Then L "d.Type: err " & Err.Number & " " & Err.Description Else L "d.Type = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Updatable
    If Err.Number Then L "d.Updatable: err " & Err.Number & " " & Err.Description Else L "d.Updatable = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Bookmarkable
    If Err.Number Then L "d.Bookmarkable: err " & Err.Number & " " & Err.Description Else L "d.Bookmarkable = " & CStr(v)
    Err.Clear
    v = Empty: v = d.LockEdits
    If Err.Number Then L "d.LockEdits: err " & Err.Number & " " & Err.Description Else L "d.LockEdits = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Filter
    If Err.Number Then L "d.Filter: err " & Err.Number & " " & Err.Description Else L "d.Filter = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Sort
    If Err.Number Then L "d.Sort: err " & Err.Number & " " & Err.Description Else L "d.Sort = " & CStr(v)
    Err.Clear
    v = Empty: v = d.RecordCount
    If Err.Number Then L "d.RecordCount: err " & Err.Number & " " & Err.Description Else L "d.RecordCount = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Name
    If Err.Number Then L "d.Name: err " & Err.Number & " " & Err.Description Else L "d.Name = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Index
    If Err.Number Then L "d.Index: err " & Err.Number & " " & Err.Description Else L "d.Index = " & CStr(v)
    Err.Clear
    v = Empty: v = d.NoMatch
    If Err.Number Then L "d.NoMatch: err " & Err.Number & " " & Err.Description Else L "d.NoMatch = " & CStr(v)
    Err.Clear
    v = Empty: v = d.EOF
    If Err.Number Then L "d.EOF: err " & Err.Number & " " & Err.Description Else L "d.EOF = " & CStr(v)
    Err.Clear
    v = Empty: v = d.BOF
    If Err.Number Then L "d.BOF: err " & Err.Number & " " & Err.Description Else L "d.BOF = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Transactions
    If Err.Number Then L "d.Transactions: err " & Err.Number & " " & Err.Description Else L "d.Transactions = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(d.DateCreated)
    If Err.Number Then L "d.DateCreated vartype: err " & Err.Number & " " & Err.Description Else L "d.DateCreated vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(d.LastUpdated)
    If Err.Number Then L "d.LastUpdated vartype: err " & Err.Number & " " & Err.Description Else L "d.LastUpdated vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields.Count
    If Err.Number Then L "d.Fields.Count: err " & Err.Number & " " & Err.Description Else L "d.Fields.Count = " & CStr(v)
    Err.Clear
    v = Empty: v = d.AbsolutePosition
    If Err.Number Then L "d.AbsolutePosition: err " & Err.Number & " " & Err.Description Else L "d.AbsolutePosition = " & CStr(v)
    Err.Clear
    v = Empty: v = d.PercentPosition
    If Err.Number Then L "d.PercentPosition: err " & Err.Number & " " & Err.Description Else L "d.PercentPosition = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Restartable
    If Err.Number Then L "d.Restartable: err " & Err.Number & " " & Err.Description Else L "d.Restartable = " & CStr(v)
    Err.Clear
    v = Empty: v = d.CacheSize
    If Err.Number Then L "d.CacheSize: err " & Err.Number & " " & Err.Description Else L "d.CacheSize = " & CStr(v)
    Err.Clear
    v = Empty: v = d.EditMode
    If Err.Number Then L "d.EditMode: err " & Err.Number & " " & Err.Description Else L "d.EditMode = " & CStr(v)
    Err.Clear
    v = Empty: v = d.ValidationRule
    If Err.Number Then L "d.ValidationRule: err " & Err.Number & " " & Err.Description Else L "d.ValidationRule = " & CStr(v)
    Err.Clear
    v = Empty: v = d.ValidationText
    If Err.Number Then L "d.ValidationText: err " & Err.Number & " " & Err.Description Else L "d.ValidationText = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(d.Properties.Count)
    If Err.Number Then L "d.Properties.Count vartype: err " & Err.Number & " " & Err.Description Else L "d.Properties.Count vartype = " & CStr(v)
End Sub

Sub Part3()
    On Error Resume Next
    Err.Clear
    v = Empty: v = d.RecordStatus
    If Err.Number Then L "d.RecordStatus: err " & Err.Number & " " & Err.Description Else L "d.RecordStatus = " & CStr(v)
    Err.Clear
    v = Empty: v = d.BatchSize
    If Err.Number Then L "d.BatchSize: err " & Err.Number & " " & Err.Description Else L "d.BatchSize = " & CStr(v)
    Err.Clear
    v = Empty: v = d.StillExecuting
    If Err.Number Then L "d.StillExecuting: err " & Err.Number & " " & Err.Description Else L "d.StillExecuting = " & CStr(v)
    Err.Clear
    v = Empty: v = d.UpdateOptions
    If Err.Number Then L "d.UpdateOptions: err " & Err.Number & " " & Err.Description Else L "d.UpdateOptions = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields(0).Name
    If Err.Number Then L "d.Fields(0).Name: err " & Err.Number & " " & Err.Description Else L "d.Fields(0).Name = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields(0).Type
    If Err.Number Then L "d.Fields(0).Type: err " & Err.Number & " " & Err.Description Else L "d.Fields(0).Type = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields(0).Attributes
    If Err.Number Then L "d.Fields(0).Attributes: err " & Err.Number & " " & Err.Description Else L "d.Fields(0).Attributes = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields(0).SourceTable
    If Err.Number Then L "d.Fields(0).SourceTable: err " & Err.Number & " " & Err.Description Else L "d.Fields(0).SourceTable = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields(0).Size
    If Err.Number Then L "d.Fields(0).Size: err " & Err.Number & " " & Err.Description Else L "d.Fields(0).Size = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields(1).Attributes
    If Err.Number Then L "d.Fields(1).Attributes: err " & Err.Number & " " & Err.Description Else L "d.Fields(1).Attributes = " & CStr(v)
    Err.Clear
    v = Empty: v = d.Fields(0).DataUpdatable
    If Err.Number Then L "d.Fields(0).DataUpdatable: err " & Err.Number & " " & Err.Description Else L "d.Fields(0).DataUpdatable = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Type
    If Err.Number Then L "n.Type: err " & Err.Number & " " & Err.Description Else L "n.Type = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Updatable
    If Err.Number Then L "n.Updatable: err " & Err.Number & " " & Err.Description Else L "n.Updatable = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Bookmarkable
    If Err.Number Then L "n.Bookmarkable: err " & Err.Number & " " & Err.Description Else L "n.Bookmarkable = " & CStr(v)
    Err.Clear
    v = Empty: v = n.LockEdits
    If Err.Number Then L "n.LockEdits: err " & Err.Number & " " & Err.Description Else L "n.LockEdits = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Filter
    If Err.Number Then L "n.Filter: err " & Err.Number & " " & Err.Description Else L "n.Filter = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Sort
    If Err.Number Then L "n.Sort: err " & Err.Number & " " & Err.Description Else L "n.Sort = " & CStr(v)
    Err.Clear
    v = Empty: v = n.RecordCount
    If Err.Number Then L "n.RecordCount: err " & Err.Number & " " & Err.Description Else L "n.RecordCount = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Name
    If Err.Number Then L "n.Name: err " & Err.Number & " " & Err.Description Else L "n.Name = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Index
    If Err.Number Then L "n.Index: err " & Err.Number & " " & Err.Description Else L "n.Index = " & CStr(v)
    Err.Clear
    v = Empty: v = n.NoMatch
    If Err.Number Then L "n.NoMatch: err " & Err.Number & " " & Err.Description Else L "n.NoMatch = " & CStr(v)
    Err.Clear
    v = Empty: v = n.EOF
    If Err.Number Then L "n.EOF: err " & Err.Number & " " & Err.Description Else L "n.EOF = " & CStr(v)
    Err.Clear
    v = Empty: v = n.BOF
    If Err.Number Then L "n.BOF: err " & Err.Number & " " & Err.Description Else L "n.BOF = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Transactions
    If Err.Number Then L "n.Transactions: err " & Err.Number & " " & Err.Description Else L "n.Transactions = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(n.DateCreated)
    If Err.Number Then L "n.DateCreated vartype: err " & Err.Number & " " & Err.Description Else L "n.DateCreated vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(n.LastUpdated)
    If Err.Number Then L "n.LastUpdated vartype: err " & Err.Number & " " & Err.Description Else L "n.LastUpdated vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields.Count
    If Err.Number Then L "n.Fields.Count: err " & Err.Number & " " & Err.Description Else L "n.Fields.Count = " & CStr(v)
    Err.Clear
    v = Empty: v = n.AbsolutePosition
    If Err.Number Then L "n.AbsolutePosition: err " & Err.Number & " " & Err.Description Else L "n.AbsolutePosition = " & CStr(v)
    Err.Clear
    v = Empty: v = n.PercentPosition
    If Err.Number Then L "n.PercentPosition: err " & Err.Number & " " & Err.Description Else L "n.PercentPosition = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Restartable
    If Err.Number Then L "n.Restartable: err " & Err.Number & " " & Err.Description Else L "n.Restartable = " & CStr(v)
End Sub

Sub Part4()
    On Error Resume Next
    Err.Clear
    v = Empty: v = n.CacheSize
    If Err.Number Then L "n.CacheSize: err " & Err.Number & " " & Err.Description Else L "n.CacheSize = " & CStr(v)
    Err.Clear
    v = Empty: v = n.EditMode
    If Err.Number Then L "n.EditMode: err " & Err.Number & " " & Err.Description Else L "n.EditMode = " & CStr(v)
    Err.Clear
    v = Empty: v = n.ValidationRule
    If Err.Number Then L "n.ValidationRule: err " & Err.Number & " " & Err.Description Else L "n.ValidationRule = " & CStr(v)
    Err.Clear
    v = Empty: v = n.ValidationText
    If Err.Number Then L "n.ValidationText: err " & Err.Number & " " & Err.Description Else L "n.ValidationText = " & CStr(v)
    Err.Clear
    v = Empty: v = VarType(n.Properties.Count)
    If Err.Number Then L "n.Properties.Count vartype: err " & Err.Number & " " & Err.Description Else L "n.Properties.Count vartype = " & CStr(v)
    Err.Clear
    v = Empty: v = n.RecordStatus
    If Err.Number Then L "n.RecordStatus: err " & Err.Number & " " & Err.Description Else L "n.RecordStatus = " & CStr(v)
    Err.Clear
    v = Empty: v = n.BatchSize
    If Err.Number Then L "n.BatchSize: err " & Err.Number & " " & Err.Description Else L "n.BatchSize = " & CStr(v)
    Err.Clear
    v = Empty: v = n.StillExecuting
    If Err.Number Then L "n.StillExecuting: err " & Err.Number & " " & Err.Description Else L "n.StillExecuting = " & CStr(v)
    Err.Clear
    v = Empty: v = n.UpdateOptions
    If Err.Number Then L "n.UpdateOptions: err " & Err.Number & " " & Err.Description Else L "n.UpdateOptions = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields(0).Name
    If Err.Number Then L "n.Fields(0).Name: err " & Err.Number & " " & Err.Description Else L "n.Fields(0).Name = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields(0).Type
    If Err.Number Then L "n.Fields(0).Type: err " & Err.Number & " " & Err.Description Else L "n.Fields(0).Type = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields(0).Attributes
    If Err.Number Then L "n.Fields(0).Attributes: err " & Err.Number & " " & Err.Description Else L "n.Fields(0).Attributes = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields(0).SourceTable
    If Err.Number Then L "n.Fields(0).SourceTable: err " & Err.Number & " " & Err.Description Else L "n.Fields(0).SourceTable = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields(0).Size
    If Err.Number Then L "n.Fields(0).Size: err " & Err.Number & " " & Err.Description Else L "n.Fields(0).Size = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields(1).Attributes
    If Err.Number Then L "n.Fields(1).Attributes: err " & Err.Number & " " & Err.Description Else L "n.Fields(1).Attributes = " & CStr(v)
    Err.Clear
    v = Empty: v = n.Fields(0).DataUpdatable
    If Err.Number Then L "n.Fields(0).DataUpdatable: err " & Err.Number & " " & Err.Description Else L "n.Fields(0).DataUpdatable = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = t.ListIndexes
    If Err.Number Then L "t.ListIndexes: err " & Err.Number & " " & Err.Description Else ListRs "t.ListIndexes", o
    Err.Clear
    Set o = Nothing: Set o = t.ListFields
    If Err.Number Then L "t.ListFields: err " & Err.Number & " " & Err.Description Else ListRs "t.ListFields", o
    Err.Clear
    Set o = Nothing: Set o = d.ListFields
    If Err.Number Then L "d.ListFields: err " & Err.Number & " " & Err.Description Else ListRs "d.ListFields", o
    Err.Clear
    Set o = Nothing: Set o = n.ListFields
    If Err.Number Then L "n.ListFields: err " & Err.Number & " " & Err.Description Else ListRs "n.ListFields", o
    Err.Clear
    Set o = Nothing: Set o = d.ListIndexes
    If Err.Number Then L "d.ListIndexes: err " & Err.Number & " " & Err.Description Else ListRs "d.ListIndexes", o
    Err.Clear
    Set o = Nothing: Set o = t.CreateDynaset()
    If Err.Number Then L "t.CreateDynaset: err " & Err.Number & " " & Err.Description Else L "t.CreateDynaset: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Name
    If Err.Number Then L " name: err " & Err.Number & " " & Err.Description Else L " name = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = t.CreateSnapshot()
    If Err.Number Then L "t.CreateSnapshot: err " & Err.Number & " " & Err.Description Else L "t.CreateSnapshot: " & TypeName(o)
    Err.Clear
    o.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    d.Filter = "ID = 3"
    Err.Clear
    Set o = Nothing: Set o = d.CreateDynaset()
    If Err.Number Then L "d.CreateDynaset filter: err " & Err.Number & " " & Err.Description Else L "d.CreateDynaset filter: " & TypeName(o)
    Err.Clear
    o.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
End Sub

Sub Part5()
    On Error Resume Next
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Name
    If Err.Number Then L " name: err " & Err.Number & " " & Err.Description Else L " name = " & CStr(v)
    d.Filter = "": d.Sort = "Nm DESC"
    Err.Clear
    Set o = Nothing: Set o = d.CreateSnapshot()
    If Err.Number Then L "d.CreateSnapshot sort: err " & Err.Number & " " & Err.Description Else L "d.CreateSnapshot sort: " & TypeName(o)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Name
    If Err.Number Then L " name: err " & Err.Number & " " & Err.Description Else L " name = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = d.OpenRecordset()
    If Err.Number Then L "d.OpenRecordset: err " & Err.Number & " " & Err.Description Else L "d.OpenRecordset: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = d.Clone()
    If Err.Number Then L "d.Clone: err " & Err.Number & " " & Err.Description Else L "d.Clone: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = t.OpenRecordset(dbOpenDynaset)
    If Err.Number Then L "t.OpenRecordset: err " & Err.Number & " " & Err.Description Else L "t.OpenRecordset: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = n.CreateDynaset()
    If Err.Number Then L "n.CreateDynaset: err " & Err.Number & " " & Err.Description Else L "n.CreateDynaset: " & TypeName(o)
    Err.Clear
    Set o = Nothing: Set o = n.CreateSnapshot()
    If Err.Number Then L "n.CreateSnapshot: err " & Err.Number & " " & Err.Description Else L "n.CreateSnapshot: " & TypeName(o)
    Err.Clear
    o.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    L "--- ListTables all"
    Err.Clear
    Set o = Nothing: Set o = db.ListTables
    If Err.Number Then L "lt: err " & Err.Number & " " & Err.Description Else L "lt: " & TypeName(o)
    Do Until o.EOF: L "  " & o!Name & " " & IIf(Left$(o!Name, 4) = "MSys", "", o!RecordCount) & " " & o!Attributes & " " & o!TableType: o.MoveNext: Loop
    Err.Clear
    Set o = Nothing: Set o = db.ListTables
    If Err.Number Then L "lt sorted?: err " & Err.Number & " " & Err.Description Else L "lt sorted?: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    o.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count2: err " & Err.Number & " " & Err.Description Else L " count2 = " & CStr(v)
    db.Execute "CREATE TABLE Z (A LONG)": db.Execute "CREATE TABLE AA (A LONG)"
    Err.Clear
    Set o = Nothing: Set o = db.ListTables
    If Err.Number Then L "lt2: err " & Err.Number & " " & Err.Description Else L "lt2: " & TypeName(o)
    Do Until o.EOF: L "  " & o!Name & " " & o!TableType: o.MoveNext: Loop
    Set qd = db.CreateQueryDef("QA", "PARAMETERS P Long; SELECT * FROM T WHERE ID = P")
    Err.Clear
    qd.Parameters("P") = 2
    If Err.Number Then L " p: err " & Err.Number & " " & Err.Description Else L " p: ok"
    Err.Clear
    Set o = Nothing: Set o = qd.CreateDynaset()
    If Err.Number Then L "qd.CreateDynaset params: err " & Err.Number & " " & Err.Description Else L "qd.CreateDynaset params: " & TypeName(o)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = qd.CreateSnapshot()
    If Err.Number Then L "qd.CreateSnapshot params: err " & Err.Number & " " & Err.Description Else L "qd.CreateSnapshot params: " & TypeName(o)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("QA")
    If Err.Number Then L "db.CreateDynaset qa: err " & Err.Number & " " & Err.Description Else L "db.CreateDynaset qa: " & TypeName(o)
End Sub

Sub Part6()
    On Error Resume Next
    Err.Clear
    Set o = Nothing: Set o = db.OpenTable("Q0")
    If Err.Number Then L "db.OpenTable query: err " & Err.Number & " " & Err.Description Else L "db.OpenTable query: " & TypeName(o)
    Err.Clear
    Set o = Nothing: Set o = db.CreateSnapshot("Q0")
    If Err.Number Then L "db.CreateSnapshot q0: err " & Err.Number & " " & Err.Description Else L "db.CreateSnapshot q0: " & TypeName(o)
    Err.Clear
    v = Empty: v = o!NX
    If Err.Number Then L " nx: err " & Err.Number & " " & Err.Description Else L " nx = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("Q0").ListFields
    If Err.Number Then L "q0 ListFields: err " & Err.Number & " " & Err.Description Else L "q0 ListFields: " & TypeName(o)
    Do Until o.EOF: L "  r " & o!Name & " " & o!Type & " " & o!Size & " " & o!CollatingOrder & " " & o!Attributes: o.MoveNext: Loop
    Err.Clear
    Set o = Nothing: Set o = db.CreateSnapshot("T")
    If Err.Number Then L "rs ro edit: err " & Err.Number & " " & Err.Description Else L "rs ro edit: " & TypeName(o)
    Err.Clear
    o.Edit
    If Err.Number Then L " edit: err " & Err.Number & " " & Err.Description Else L " edit: ok"
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("T", dbReadOnly)
    If Err.Number Then L "ds ro edit: err " & Err.Number & " " & Err.Description Else L "ds ro edit: " & TypeName(o)
    Err.Clear
    o.Edit
    If Err.Number Then L " edit: err " & Err.Number & " " & Err.Description Else L " edit: ok"
    Err.Clear
    Set o = Nothing: Set o = db.OpenTable("T", dbReadOnly)
    If Err.Number Then L "tb ro edit: err " & Err.Number & " " & Err.Description Else L "tb ro edit: " & TypeName(o)
    Err.Clear
    o.Edit
    If Err.Number Then L " edit: err " & Err.Number & " " & Err.Description Else L " edit: ok"
    Err.Clear
    Set o = Nothing: Set o = db.CreateSnapshot("T", dbSQLPassThrough)
    If Err.Number Then L "sqlpass: err " & Err.Number & " " & Err.Description Else L "sqlpass: " & TypeName(o)
    L "engine " & DBEngine.Version
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("SELECT * FROM T ORDER BY ID")
    If Err.Number Then L "CreateDynaset sql: err " & Err.Number & " " & Err.Description Else L "CreateDynaset sql: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Name
    If Err.Number Then L " name: err " & Err.Number & " " & Err.Description Else L " name = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Updatable
    If Err.Number Then L " upd: err " & Err.Number & " " & Err.Description Else L " upd = " & CStr(v)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("T", dbReadOnly)
    If Err.Number Then L "CreateDynaset ro: err " & Err.Number & " " & Err.Description Else L "CreateDynaset ro: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Updatable
    If Err.Number Then L " upd: err " & Err.Number & " " & Err.Description Else L " upd = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("T", 0, True)
    If Err.Number Then L "CreateDynaset opt2: err " & Err.Number & " " & Err.Description Else L "CreateDynaset opt2: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("T", dbInconsistent)
    If Err.Number Then L "CreateDynaset inc: err " & Err.Number & " " & Err.Description Else L "CreateDynaset inc: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("T", dbAppendOnly)
    If Err.Number Then L "CreateDynaset appendonly: err " & Err.Number & " " & Err.Description Else L "CreateDynaset appendonly: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateSnapshot("SELECT Nm FROM T WHERE ID > 1")
    If Err.Number Then L "CreateSnapshot: err " & Err.Number & " " & Err.Description Else L "CreateSnapshot: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    o.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
End Sub

Sub Part7()
    On Error Resume Next
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Updatable
    If Err.Number Then L " upd: err " & Err.Number & " " & Err.Description Else L " upd = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.CreateSnapshot("T", dbForwardOnly)
    If Err.Number Then L "CreateSnapshot fwd: err " & Err.Number & " " & Err.Description Else L "CreateSnapshot fwd: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.OpenTable("T")
    If Err.Number Then L "OpenTable: err " & Err.Number & " " & Err.Description Else L "OpenTable: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    o.Index = "PK"
    If Err.Number Then L " index: err " & Err.Number & " " & Err.Description Else L " index: ok"
    Err.Clear
    o.Seek "=", 2
    If Err.Number Then L " seek: err " & Err.Number & " " & Err.Description Else L " seek: ok"
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Name
    If Err.Number Then L " name: err " & Err.Number & " " & Err.Description Else L " name = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.OpenTable("T", dbReadOnly)
    If Err.Number Then L "OpenTable ro: err " & Err.Number & " " & Err.Description Else L "OpenTable ro: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Updatable
    If Err.Number Then L " upd: err " & Err.Number & " " & Err.Description Else L " upd = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.OpenTable("SELECT * FROM T")
    If Err.Number Then L "OpenTable sql: err " & Err.Number & " " & Err.Description Else L "OpenTable sql: " & TypeName(o)
    Err.Clear
    Set o = Nothing: Set o = db.OpenTable("NoSuch")
    If Err.Number Then L "OpenTable none: err " & Err.Number & " " & Err.Description Else L "OpenTable none: " & TypeName(o)
    Err.Clear
    Set o = Nothing: Set o = db.CreateDynaset("NoSuch")
    If Err.Number Then L "CreateDynaset none: err " & Err.Number & " " & Err.Description Else L "CreateDynaset none: " & TypeName(o)
    Err.Clear
    Set o = Nothing: Set o = db.CreateSnapshot("T", 99)
    If Err.Number Then L "CreateSnapshot bad opt: err " & Err.Number & " " & Err.Description Else L "CreateSnapshot bad opt: " & TypeName(o)
    Err.Clear
    Set o = Nothing: Set o = db.ListTables
    If Err.Number Then L "ListTables: err " & Err.Number & " " & Err.Description Else ListRs "ListTables", o
    Err.Clear
    Set o = Nothing: Set o = db.ListFields("T")
    If Err.Number Then L "db.ListFields: err " & Err.Number & " " & Err.Description Else ListRs "db.ListFields", o
    Err.Clear
    Set o = Nothing: Set o = db.ListFields("Q0")
    If Err.Number Then L "db.ListFields q: err " & Err.Number & " " & Err.Description Else L "db.ListFields q: " & TypeName(o)
    Do Until o.EOF: L "  r " & o!Name & " " & o!Type & " " & o!Size & " " & o!CollatingOrder & " " & o!Attributes: o.MoveNext: Loop
    Err.Clear
    Set o = Nothing: Set o = db.ListFields("NoSuch")
    If Err.Number Then L "db.ListFields none: err " & Err.Number & " " & Err.Description Else L "db.ListFields none: " & TypeName(o)
    Err.Clear
    v = Empty: v = db.ExecuteSQL("UPDATE T SET Amt = Amt + 1 WHERE ID < 3")
    If Err.Number Then L "ExecuteSQL: err " & Err.Number & " " & Err.Description Else L "ExecuteSQL = " & CStr(v)
    Err.Clear
    v = Empty: v = db.ExecuteSQL("SELECT * FROM T")
    If Err.Number Then L "ExecuteSQL select: err " & Err.Number & " " & Err.Description Else L "ExecuteSQL select = " & CStr(v)
    Err.Clear
    v = Empty: v = db.ExecuteSQL("CREATE TABLE T2 (A LONG)")
    If Err.Number Then L "ExecuteSQL ddl: err " & Err.Number & " " & Err.Description Else L "ExecuteSQL ddl = " & CStr(v)
    Set rs = db.OpenRecordset("T", dbOpenDynaset)
    Err.Clear
    Set o = Nothing: Set o = rs.ListFields
    If Err.Number Then L "rs.ListFields: err " & Err.Number & " " & Err.Description Else ListRs "rs.ListFields", o
    Err.Clear
    Set o = Nothing: Set o = rs.ListIndexes
    If Err.Number Then L "rs.ListIndexes dyn: err " & Err.Number & " " & Err.Description Else ListRs "rs.ListIndexes dyn", o
    Err.Clear
    Set o = Nothing: Set o = rs.CreateDynaset()
    If Err.Number Then L "rs.CreateDynaset: err " & Err.Number & " " & Err.Description Else L "rs.CreateDynaset: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = rs.CreateSnapshot()
    If Err.Number Then L "rs.CreateSnapshot: err " & Err.Number & " " & Err.Description Else L "rs.CreateSnapshot: " & TypeName(o)
End Sub

Sub Part8()
    On Error Resume Next
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    o.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    rs.Filter = "ID > 1"
    Err.Clear
    Set o = Nothing: Set o = rs.CreateDynaset()
    If Err.Number Then L "rs.CreateDynaset filter: err " & Err.Number & " " & Err.Description Else L "rs.CreateDynaset filter: " & TypeName(o)
    Err.Clear
    o.MoveLast
    If Err.Number Then L " movelast: err " & Err.Number & " " & Err.Description Else L " movelast: ok"
    Err.Clear
    v = Empty: v = o.RecordCount
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    rs.Sort = "Nm"
    Err.Clear
    Set o = Nothing: Set o = rs.CreateSnapshot()
    If Err.Number Then L "rs.CreateSnapshot sort: err " & Err.Number & " " & Err.Description Else L "rs.CreateSnapshot sort: " & TypeName(o)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    rs.Close
    Set rs = db.OpenRecordset("T", dbOpenTable)
    Err.Clear
    Set o = Nothing: Set o = rs.ListIndexes
    If Err.Number Then L "rs.ListIndexes: err " & Err.Number & " " & Err.Description Else ListRs "rs.ListIndexes", o
    Err.Clear
    Set o = Nothing: Set o = rs.ListFields
    If Err.Number Then L "rs.ListFields table: err " & Err.Number & " " & Err.Description Else ListRs "rs.ListFields table", o
    Err.Clear
    Set o = Nothing: Set o = rs.CreateDynaset()
    If Err.Number Then L "table.CreateDynaset: err " & Err.Number & " " & Err.Description Else L "table.CreateDynaset: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = rs.Indexes
    If Err.Number Then L "rs.Indexes: err " & Err.Number & " " & Err.Description Else L "rs.Indexes: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Count
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    v = Empty: v = o(0).Name
    If Err.Number Then L " 0: err " & Err.Number & " " & Err.Description Else L " 0 = " & CStr(v)
    rs.Close
    Set qd = db.CreateQueryDef("Q1", "SELECT * FROM T WHERE ID = 3")
    Err.Clear
    Set o = Nothing: Set o = qd.CreateDynaset()
    If Err.Number Then L "qd.CreateDynaset: err " & Err.Number & " " & Err.Description Else L "qd.CreateDynaset: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = qd.CreateSnapshot()
    If Err.Number Then L "qd.CreateSnapshot: err " & Err.Number & " " & Err.Description Else L "qd.CreateSnapshot: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.Type
    If Err.Number Then L " type: err " & Err.Number & " " & Err.Description Else L " type = " & CStr(v)
    Err.Clear
    v = Empty: v = o!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = qd.ListParameters
    If Err.Number Then L "qd.ListParameters 0: err " & Err.Number & " " & Err.Description Else ListRs "qd.ListParameters 0", o
    Set qd = Nothing
    Err.Clear
    Set o = Nothing: Set o = db.OpenQueryDef("Q1")
    If Err.Number Then L "OpenQueryDef: err " & Err.Number & " " & Err.Description Else L "OpenQueryDef: " & TypeName(o)
    Err.Clear
    v = Empty: v = o.SQL
    If Err.Number Then L " sql: err " & Err.Number & " " & Err.Description Else L " sql = " & CStr(v)
    Err.Clear
    v = Empty: v = o.Name
    If Err.Number Then L " name: err " & Err.Number & " " & Err.Description Else L " name = " & CStr(v)
    Err.Clear
    Set o = Nothing: Set o = db.OpenQueryDef("NoQ")
    If Err.Number Then L "OpenQueryDef none: err " & Err.Number & " " & Err.Description Else L "OpenQueryDef none: " & TypeName(o)
    Err.Clear
    db.DeleteQueryDef "Q1"
    If Err.Number Then L "DeleteQueryDef: err " & Err.Number & " " & Err.Description Else L "DeleteQueryDef: ok"
    Err.Clear
    v = Empty: v = db.QueryDefs.Count
    If Err.Number Then L " qds: err " & Err.Number & " " & Err.Description Else L " qds = " & CStr(v)
End Sub

Sub Part9()
    On Error Resume Next
    Err.Clear
    db.DeleteQueryDef "NoQ"
    If Err.Number Then L "DeleteQueryDef none: err " & Err.Number & " " & Err.Description Else L "DeleteQueryDef none: ok"
    Set qd = db.CreateQueryDef("Q2", "PARAMETERS [P1] Long, [P2] Text; SELECT * FROM T WHERE ID = [P1]")
    Err.Clear
    Set o = Nothing: Set o = qd.ListParameters
    If Err.Number Then L "qd.ListParameters: err " & Err.Number & " " & Err.Description Else ListRs "qd.ListParameters", o
    qd.Close: db.DeleteQueryDef "Q2"
    Err.Clear
    db.BeginTrans
    If Err.Number Then L "BeginTrans: err " & Err.Number & " " & Err.Description Else L "BeginTrans: ok"
    Err.Clear
    db.Execute "DELETE FROM T WHERE ID = 3"
    If Err.Number Then L " delete: err " & Err.Number & " " & Err.Description Else L " delete: ok"
    Err.Clear
    db.Rollback
    If Err.Number Then L " Rollback: err " & Err.Number & " " & Err.Description Else L " Rollback: ok"
    Err.Clear
    v = Empty: v = db.OpenRecordset("SELECT COUNT(*) AS N FROM T")!N
    If Err.Number Then L " count: err " & Err.Number & " " & Err.Description Else L " count = " & CStr(v)
    Err.Clear
    db.BeginTrans
    If Err.Number Then L "BeginTrans 2: err " & Err.Number & " " & Err.Description Else L "BeginTrans 2: ok"
    Err.Clear
    db.Execute "UPDATE T SET Nm = 'TWO' WHERE ID = 2"
    If Err.Number Then L " update: err " & Err.Number & " " & Err.Description Else L " update: ok"
    Err.Clear
    db.CommitTrans
    If Err.Number Then L " CommitTrans: err " & Err.Number & " " & Err.Description Else L " CommitTrans: ok"
    Err.Clear
    v = Empty: v = db.OpenRecordset("SELECT Nm FROM T WHERE ID = 2")!Nm
    If Err.Number Then L " nm: err " & Err.Number & " " & Err.Description Else L " nm = " & CStr(v)
    Err.Clear
    db.Rollback
    If Err.Number Then L "Rollback none: err " & Err.Number & " " & Err.Description Else L "Rollback none: ok"
    Err.Clear
    DBEngine.FreeLocks
    If Err.Number Then L "FreeLocks: err " & Err.Number & " " & Err.Description Else L "FreeLocks: ok"
    Err.Clear
    DBEngine.SetDataAccessOption 1, App.Path
    If Err.Number Then L "SetDataAccessOption: err " & Err.Number & " " & Err.Description Else L "SetDataAccessOption: ok"
    Err.Clear
    DBEngine.SetDataAccessOption 99, 1
    If Err.Number Then L "SetDataAccessOption bad: err " & Err.Number & " " & Err.Description Else L "SetDataAccessOption bad: ok"
    Err.Clear
    DBEngine.SetDefaultWorkspace "admin", ""
    If Err.Number Then L "SetDefaultWorkspace: err " & Err.Number & " " & Err.Description Else L "SetDefaultWorkspace: ok"
    TypesTest db
    Err.Clear
    v = Empty: v = Str$(db.CreateDynaset("SELECT * FROM T WHERE ID = 2")!Amt)
    If Err.Number Then L "find: err " & Err.Number & " " & Err.Description Else L "find = " & CStr(v)
End Sub

Sub Main()
    F = FreeFile
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    Open App.Path & "\expected\d_dao25.txt" For Output As #F
    On Error Resume Next
    Kill App.Path & "\c.mdb"
    Err.Clear
    Set db = DBEngine.CreateDatabase(App.Path & "\c.mdb", dbLangGeneral)
    db.Execute "CREATE TABLE T (ID LONG, Nm TEXT(20), Amt CURRENCY, Memo1 MEMO)"
    db.Execute "CREATE UNIQUE INDEX PK ON T (ID) WITH PRIMARY"
    db.Execute "CREATE INDEX NmAmt ON T (Nm DESC, Amt)"
    db.Execute "INSERT INTO T (ID, Nm, Amt) VALUES (1, 'one', 1.5)"
    db.Execute "INSERT INTO T (ID, Nm, Amt) VALUES (2, 'two', 2.5)"
    db.Execute "INSERT INTO T (ID, Nm, Amt) VALUES (3, 'three', 3.5)"
    db.CreateQueryDef "Q0", "SELECT ID, Nm & 'x' AS NX, Amt * 2 AS A2 FROM T"
    If Err.Number Then L "setup: err " & Err.Number & " " & Err.Description
    Part1
    Part2
    Part3
    Part4
    Part5
    Part6
    Part7
    Part8
    Part9
    db.Close
    L "done"
    Close #F
End Sub
