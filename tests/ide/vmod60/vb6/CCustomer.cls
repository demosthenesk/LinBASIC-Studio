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
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6B2AA4D303D6"
'
Option Base 0

Option Explicit

'##ModelId=6B2AA4D4000D
Public Name As String
'##ModelId=6B2AA4D4004E
Public Orders As COrders
'##ModelId=6B2AA4D4005B
Private mBalance As Currency

'##ModelId=6B2AA6EA0175
Private Sub Class_Terminate()
    #If DebugMode Then
    'the class is being destroyed
    Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " is terminating"
    #End If
End Sub

'##ModelId=6B2AA4D400B9
Public Property Get Balance() As Currency
    Balance = mBalance
End Property

'##ModelId=6B2AA4D4007B
Public Property Let Balance(ByVal NewValue As Currency)
    mBalance = NewValue
End Property

'##ModelId=6B2AA4D400D8
Public Function AddOrder(ByVal Total As Currency) As COrder
    Dim o As COrder
    Set o = Orders.Add(Total)
    Set o.Customer = Me
    Set AddOrder = o
End Function

'##ModelId=6B2AA4D40117
Private Sub Class_Initialize()
    Set Orders = New COrders
End Sub
