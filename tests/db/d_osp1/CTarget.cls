VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 1  'vbSimpleBound
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CTarget"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mName As String, mBorn As Variant

Public Property Get Name() As String
    Name = mName
End Property
Public Property Let Name(ByVal v As String)
    WriteLog "  let name " & v
    mName = v
    PropertyChanged "Name"
End Property
Public Property Get Born() As Variant
    Born = mBorn
End Property
Public Property Let Born(ByVal v As Variant)
    WriteLog "  let born " & VS(v)
    mBorn = v
    PropertyChanged "Born"
End Property
