VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 2  'vbComplexBound
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "clsComplexDataConsumer"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' A consumer of the rows of a data source (a data control, a data environment, a data source class).
' DataSource and DataMember say where the rows come from; keep the source and the member here and
' take the rows from it, for instance into
'     Private rsRows As ADODB.Recordset       (Project > References: Microsoft ActiveX Data Objects)
Private mSource As Object
Private mMember As String

Public Property Get DataSource() As Object
    Set DataSource = mSource
End Property

Public Property Set DataSource(ByVal objDataSource As Object)
    Set mSource = objDataSource
    PropertyChanged "DataSource"
End Property

Public Property Get DataMember() As String
    DataMember = mMember
End Property

Public Property Let DataMember(ByVal Member As String)
    mMember = Member
    PropertyChanged "DataMember"
End Property
