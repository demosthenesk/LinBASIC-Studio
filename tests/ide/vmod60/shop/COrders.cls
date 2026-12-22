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
Option Explicit

Private mCol As Collection

Public Function Add(ByVal Total As Currency) As COrder
    Dim o As New COrder
    o.Total = Total
    o.Number = mCol.Count + 1
    mCol.Add o
    Set Add = o
End Function

Public Property Get Count() As Long
    Count = mCol.Count
End Property

Public Property Get Item(ByVal Index As Variant) As COrder
    Set Item = mCol(Index)
End Property

Private Sub Class_Initialize()
    Set mCol = New Collection
End Sub
