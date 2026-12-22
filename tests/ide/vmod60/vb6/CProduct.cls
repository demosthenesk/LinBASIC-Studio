VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CProduct"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6B2AA62001D2"
'A product the shop sells.
Option Base 0
Option Explicit
Implements IPrintable


'set this to 0 to disable debug code in this class
#Const DebugMode = 1
#If DebugMode Then
    'local variable to hold the serialized class ID that was created in Class_Initialize
    '##ModelId=6B2AA6EA03C6
    Private mlClassDebugID As Long
#End If

'The price of one unit.
'##ModelId=6B2AA62001D4
Public Price As Variant

'local superclass object (generated)
'##ModelId=6B2AA6EB004C
Private mIPrintableObject As New IPrintable

'##ModelId=6B2AA6EB0117
Private Sub Class_Terminate()
    #If DebugMode Then
    'the class is being destroyed
    Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " is terminating"
    #End If
End Sub

'##ModelId=6B2AA6EB00F8
Private Sub Class_Initialize()
    #If DebugMode Then
        'get the next available class ID, and print out
        'that the class was created successfully
        mlClassDebugID = GetNextClassDebugID()
        Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " created"
    #End If
End Sub

'Returns the price less the discount.
'##ModelId=6B2AA62001E2
Public Function Discount(Percent As Integer) As Currency
    On Error GoTo DiscountErr

    'your code goes here...

    Exit Function
DiscountErr:
    Call RaiseError(MyUnhandledError, "CProduct:Discount Method")
End Function

'##ModelId=6B2AA6EB008A
Private Sub IPrintable_PrintOut(ByVal Copies As Integer)
    mIPrintableObject.PrintOut Copies
End Sub

#If DebugMode Then
    '##ModelId=6B2AA6EB000D
    Public Property Get ClassDebugID() As Long
        'if we are in debug mode, surface this property that consumers can query
        ClassDebugID = mlClassDebugID
    End Property
#End If
