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

'set this to 0 to disable debug code in this class
#Const DebugMode = 1
#If DebugMode Then
    'local variable to hold the serialized class ID that was created in Class_Initialize
    '##ModelId=6B2ABB790308
    Private mlClassDebugID As Long
#End If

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

'##ModelId=6B2ABB790329
Private Sub Class_Terminate()
    #If DebugMode Then
    'the class is being destroyed
    Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " is terminating"
    #End If
End Sub

'##ModelId=6B2ABB790328
Private Sub Class_Initialize()
    #If DebugMode Then
        'get the next available class ID, and print out
        'that the class was created successfully
        mlClassDebugID = GetNextClassDebugID()
        Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " created"
    #End If
End Sub

'The price of the item.
'##ModelId=6C0000000010
Public Property Get Price() As Currency
    On Error GoTo PriceGetErr

    'your code goes here...

    Exit Property
PriceGetErr:
    Call RaiseError(MyUnhandledError, "CItem:Price Property Get")
End Property

'##ModelId=6C0000000011
Public Property Let Price(ByVal NewPrice As Currency)
    On Error GoTo PriceLetErr

    'your code goes here...

    Exit Property
PriceLetErr:
    Call RaiseError(MyUnhandledError, "CItem:Price Property Let")
End Property

'##ModelId=6C0000000012
Public Property Set Owner(ByVal NewOwner As Object)
    On Error GoTo OwnerSetErr

    'your code goes here...

    Exit Property
OwnerSetErr:
    Call RaiseError(MyUnhandledError, "CItem:Owner Property Set")
End Property

'##ModelId=6C0000000013
Public Property Get Owner() As Object
    On Error GoTo OwnerGetErr

    'your code goes here...

    Exit Property
OwnerGetErr:
    Call RaiseError(MyUnhandledError, "CItem:Owner Property Get")
End Property

'Empties the item.
'##ModelId=6C0000000014
Public Sub Clear()
'generated Entry Code
Debug.Print "enter"

'your code goes here...

'generated Exit Code
Debug.Print "exit"
End Sub

'##ModelId=6C0000000015
Public Static Function Total(Count As Integer) As Currency
    On Error GoTo TotalErr

    'your code goes here...

    Exit Function
TotalErr:
    Call RaiseError(MyUnhandledError, "CItem:Total Method")
End Function

#If DebugMode Then
    '##ModelId=6B2ABB790309
    Public Property Get ClassDebugID() As Long
        'if we are in debug mode, surface this property that consumers can query
        ClassDebugID = mlClassDebugID
    End Property
#End If

'##ModelId=6B2ABB7902FE
Public Property Get Picture() As Object
    Set Picture = mPicture
End Property

'##ModelId=6B2ABB7902FC
Public Property Set Picture(ByVal Value As Object)
    Set mPicture = Value
End Property

'##ModelId=6B2ABB7902FB
Public Property Get Name() As String
   Let Name = mName
End Property


'##ModelId=6B2ABB7902F9
Public Property Let Name(ByVal Value As String)
    Let mName = Value
End Property
