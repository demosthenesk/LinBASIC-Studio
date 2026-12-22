VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "COrders"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6B2AA4D401C3"
'
Option Base 0

Option Explicit

'##ModelId=6B2AA4D40201
Private mCol As Collection

'##ModelId=6B2AA6EA0211
Private Sub Class_Terminate()
    #If DebugMode Then
    'the class is being destroyed
    Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " is terminating"
    #End If
End Sub

'##ModelId=6B2AA4D40221
Public Function Add(ByVal Total As Currency) As COrder
    Dim o As New COrder
    o.Total = Total
    o.Number = mCol.Count + 1
    mCol.Add o
    Set Add = o
End Function

'##ModelId=6B2AA4D4024F
Public Property Get Count() As Long
    Count = mCol.Count
End Property

'##ModelId=6B2AA4D4026F
Public Property Get Item(ByVal Index As Variant) As COrder
    Set Item = mCol(Index)
End Property

'##ModelId=6B2AA4D402AD
Private Sub Class_Initialize()
    Set mCol = New Collection
End Sub
