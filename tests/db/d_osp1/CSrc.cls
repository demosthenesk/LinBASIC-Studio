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
Attribute VB_Exposed = False
Option Explicit
' a data source whose members are OLE DB Simple Providers
Private mMain As COsp, mAsync As COsp, mBad As COsp

Private Sub Class_Initialize()
    Set mMain = New COsp
    Set mAsync = New COsp
    mAsync.Tag = "A"
    mAsync.Async = True
    Set mBad = New COsp
    mBad.Tag = "F"
End Sub

Public Function Osp(ByVal member As String) As COsp
    Select Case LCase$(member)
        Case "async": Set Osp = mAsync
        Case "bad": Set Osp = mBad
        Case Else: Set Osp = mMain
    End Select
End Function

Private Sub Class_GetDataMember(DataMember As String, Data As Object)
    WriteLog "  getdatamember [" & DataMember & "]"
    Select Case LCase$(DataMember)
        Case "", "main": Set Data = mMain
        Case "async": Set Data = mAsync
        Case "bad": Set Data = mBad
        Case "fresh"
            Dim o As New COsp
            o.Tag = "N"
            Set Data = o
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
