VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CCustomer"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Name As String
Public Orders As COrders
Private mBalance As Currency

Public Property Get Balance() As Currency
    Balance = mBalance
End Property

Public Property Let Balance(ByVal NewValue As Currency)
    mBalance = NewValue
End Property

Public Function AddOrder(ByVal Total As Currency) As COrder
    Dim o As COrder
    Set o = Orders.Add(Total)
    Set o.Customer = Me
    Set AddOrder = o
End Function

Private Sub Class_Initialize()
    Set Orders = New COrders
End Sub
