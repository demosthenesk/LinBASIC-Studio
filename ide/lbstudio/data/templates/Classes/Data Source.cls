VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 1  'vbDataSource
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "clsDataSource"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' A data source: the controls whose DataSource is an object of this class get their records from it.
' Keep the recordsets here, for instance:
'     Private rsMain As ADODB.Recordset       (Project > References: Microsoft ActiveX Data Objects)
' and open them in Class_Initialize.

Private Sub Class_GetDataMember(DataMember As String, Data As Object)
    ' the recordset of the member a control asks for ("" is the default one), for instance:
    '     Select Case DataMember
    '     Case ""
    '         Set Data = rsMain
    '     End Select
End Sub
