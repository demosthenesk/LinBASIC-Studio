VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CCallOrd"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Function Bump() As Long
    CoBump0 "B"
    Bump = 6
End Function

Public Function Bump2() As Long
    CoBump0 "X"
    Bump2 = 6
End Function

Public Function Two(ByVal a As Long, ByVal b As Long) As Long
    Two = a * 100 + b
End Function

