VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CObj"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Public Prefix As String
Public Calls As Long
Public Function Twice(ByVal v As Variant) As Variant
    Calls = Calls + 1
    Twice = v * 2
End Function
Public Function Hello(ByVal s As String) As String
    Calls = Calls + 1
    Hello = Prefix & s
End Function
Public Function Count(ByVal nl As Object) As Long
    Calls = Calls + 1
    Count = nl.length
End Function
Public Function Kind(ByVal v As Variant) As String
    Kind = TypeName(v) & ":" & VarType(v)
End Function
