VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CInvoice"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6B2AA4D4033A"
'
Option Base 0

Option Explicit
Implements IPrintable

'##ModelId=6B2AA4D4038A
Public Order As COrder
'##ModelId=6B2AA4D403C6
Event Printed(ByVal Copies As Integer)

'local superclass object (generated)
'##ModelId=6B2AA6EA029E
Private mIPrintableObject As New IPrintable

'##ModelId=6B2AA6EA0369
Private Sub Class_Terminate()
    #If DebugMode Then
    'the class is being destroyed
    Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " is terminating"
    #End If
End Sub

'##ModelId=6B2AA6EA033A
Private Sub Class_Initialize()
    #If DebugMode Then
        'get the next available class ID, and print out
        'that the class was created successfully
        mlClassDebugID = GetNextClassDebugID()
        Debug.Print "'" & TypeName(Me) & "' instance " & CStr(mlClassDebugID) & " created"
    #End If
End Sub

'##ModelId=6B2AA4D40398
Private Sub IPrintable_PrintOut(ByVal Copies As Integer)
    RaiseEvent Printed(Copies)
End Sub
