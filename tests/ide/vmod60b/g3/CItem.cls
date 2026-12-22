VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CItem"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6C0000000001"
'An item of a basket.
Option Compare Text
Option Base 1
Option Explicit

'The name of the item.
'##ModelId=6C0000000020
Private mName As String

'How many.
'##ModelId=6C0000000021
Private Qty As Integer

'##ModelId=6C0000000022
Private Const MaxQty As Integer = 10

'##ModelId=6C0000000023
Private Tags(1 To 5) As String

'##ModelId=6C0000000024
Private mPicture As Object

'##ModelId=6C0000000016
Event Changed(ByVal What As String)

'The price of the item.
'##ModelId=6C0000000010
Public Property Get Price() As Currency
    On Error GoTo PriceGetErr

    Exit Property
PriceGetErr:
    Call RaiseError(MyUnhandledError, "CItem:Price Property Get")
End Property

'##ModelId=6C0000000011
Public Property Let Price(ByVal NewPrice As Currency)
    On Error GoTo PriceLetErr

    Exit Property
PriceLetErr:
    Call RaiseError(MyUnhandledError, "CItem:Price Property Let")
End Property

'##ModelId=6C0000000012
Public Property Set Owner(ByVal NewOwner As Object)
    On Error GoTo OwnerSetErr

    Exit Property
OwnerSetErr:
    Call RaiseError(MyUnhandledError, "CItem:Owner Property Set")
End Property

'##ModelId=6C0000000013
Public Property Get Owner() As Object
    On Error GoTo OwnerGetErr

    Exit Property
OwnerGetErr:
    Call RaiseError(MyUnhandledError, "CItem:Owner Property Get")
End Property

'Empties the item.
'##ModelId=6C0000000014
Public Sub Clear()
Debug.Print "enter"

Debug.Print "exit"
End Sub

'##ModelId=6C0000000015
Public Static Function Total(Count As Integer) As Currency
    On Error GoTo TotalErr

    Exit Function
TotalErr:
    Call RaiseError(MyUnhandledError, "CItem:Total Method")
End Function

'##ModelId=6B2ABD9701B6
Public Property Get Picture() As Object
    Set Picture = mPicture
End Property

'##ModelId=6B2ABD9701B4
Public Property Set Picture(ByVal Value As Object)
    Set mPicture = Value
End Property

'##ModelId=6B2ABD9701B3
Public Property Get Name() As String
   Let Name = mName
End Property


'##ModelId=6B2ABD9701B1
Public Property Let Name(ByVal Value As String)
    Let mName = Value
End Property
