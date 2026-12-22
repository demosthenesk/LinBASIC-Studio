VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CBasket"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6C0000000002"
'A basket of items.
Option Base 0
Option Explicit

'##ModelId=6C0000000042
Public Items As CItems

'##ModelId=6C0000000045
Public Products As Collection

'##ModelId=6C0000000048
Private mBuyer As CCustomer

'##ModelId=6C000000004B
Private Lines(5) As CItem

'##ModelId=6B2ABD97021C
Private Sub Class_Terminate()
End Sub

'##ModelId=6B2ABD97021B
Private Sub Class_Initialize()
End Sub

'##ModelId=6C0000000030
Public Sub AddItem(ByVal ItemName As String, Optional Qty As Integer = 1)
    On Error GoTo AddItemErr

    Exit Sub
AddItemErr:
    Call RaiseError(MyUnhandledError, "CBasket:AddItem Method")
End Sub

'##ModelId=6B2ABD9701FF
Public Property Get Buyer() As CCustomer
    Set Buyer = mBuyer
End Property


'##ModelId=6B2ABD9701FD
Public Property Set Buyer(ByVal Value As CCustomer)
    Set mBuyer = Value
End Property
