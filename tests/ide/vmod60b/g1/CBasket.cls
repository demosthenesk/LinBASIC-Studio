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

'set this to 0 to disable debug code in this class
#Const DebugMode = 1
#If DebugMode Then
    'local variable to hold the serialized class ID that was created in Class_Initialize
    '##ModelId=6B2ABB7A00C6
    Private mlClassDebugID As Long
#End If

'##ModelId=6C0000000042
Public Items As CItems

'##ModelId=6C0000000045
Public Products As Collection

'##ModelId=6C0000000048
Private mBuyer As CCustomer

'##ModelId=6C000000004B
Private Lines(5) As CItem

'##ModelId=6B2ABB7A00D7
Private Sub Class_Terminate()
    #If DebugMode Then
    'the class is being destroyed
    Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " is terminating"
    #End If
End Sub

'##ModelId=6B2ABB7A00D6
Private Sub Class_Initialize()
    #If DebugMode Then
        'get the next available class ID, and print out
        'that the class was created successfully
        mlClassDebugID = GetNextClassDebugID()
        Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " created"
    #End If
End Sub

'##ModelId=6C0000000030
Public Sub AddItem(ByVal ItemName As String, Optional Qty As Integer = 1)
    On Error GoTo AddItemErr

    'your code goes here...

    Exit Sub
AddItemErr:
    Call RaiseError(MyUnhandledError, "CBasket:AddItem Method")
End Sub

#If DebugMode Then
    '##ModelId=6B2ABB7A00C7
    Public Property Get ClassDebugID() As Long
        'if we are in debug mode, surface this property that consumers can query
        ClassDebugID = mlClassDebugID
    End Property
#End If

'##ModelId=6B2ABB7A00B9
Public Property Get Buyer() As CCustomer
    Set Buyer = mBuyer
End Property


'##ModelId=6B2ABB7A00B7
Public Property Set Buyer(ByVal Value As CCustomer)
    Set mBuyer = Value
End Property
