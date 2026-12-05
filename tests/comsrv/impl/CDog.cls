VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CDog"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 21 oracle: a class that Implements IAnimal of the same project
Implements IAnimal
Private m_name As String

Private Property Let IAnimal_Name(ByVal RHS As String)
    m_name = RHS
End Property

Private Property Get IAnimal_Name() As String
    IAnimal_Name = m_name
End Property

Private Function IAnimal_Speak(ByVal times As Long) As String
    Dim i As Long
    For i = 1 To times: IAnimal_Speak = IAnimal_Speak & "woof ": Next
End Function

Private Property Get IAnimal_Legs() As Long
    IAnimal_Legs = 4
End Property

Public Function Fetch() As String
    Fetch = "ball of " & m_name
End Function
