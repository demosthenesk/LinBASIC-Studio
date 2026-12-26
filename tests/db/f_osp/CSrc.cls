VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 1  'vbDataSource
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CSrc"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' a data source whose members are OLE DB Simple Providers
Private mMain As COsp, mAsync As COsp, mBad As COsp, mN As Long

Private Sub Class_Initialize()
    gSrcN = gSrcN + 1
    mN = gSrcN
    WriteLog "  (src" & mN & " made)"
End Sub

Private Sub Class_Terminate()
    WriteLog "  (src" & mN & " ends)"
End Sub

Private Sub Class_GetDataMember(DataMember As String, Data As Object)
    WriteLog "  src" & mN & " getdatamember [" & DataMember & "]"
    Select Case LCase$(DataMember)
        Case "", "main"
            If mMain Is Nothing Then Set mMain = New COsp
            Set Data = mMain
        Case "async"
            If mAsync Is Nothing Then Set mAsync = New COsp: mAsync.Async = True
            Set Data = mAsync
        Case "bad"
            If mBad Is Nothing Then Set mBad = New COsp
            mBad.FailOn = gFail
            Set Data = mBad
        Case "fresh": Set Data = New COsp
        Case "nothing": Set Data = Nothing
        Case "raise": Err.Raise 5001, "CSrc", "no such member"
        Case "string": Set Data = New Collection
        Case "adors"
            Dim r As New ADODB.Recordset
            r.Fields.Append "Name", adVarChar, 20
            r.Open
            r.AddNew "Name", "one": r.Update
            r.AddNew "Name", "two": r.Update
            r.MoveFirst
            Set Data = r
    End Select
End Sub
