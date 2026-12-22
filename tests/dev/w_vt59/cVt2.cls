VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "cVt2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' Phase 59 oracle: where the procedures that are not Public (events of the class, Private, Friend) are in the vtable

Private Sub Class_Initialize()
    LogLine "cVt2 Class_Initialize"
End Sub

Public Function G() As Long
    LogLine "cVt2 G"
End Function

Private Function H() As Long
    LogLine "cVt2 H"
End Function

Private Sub Class_Terminate()
    LogLine "cVt2 Class_Terminate"
End Sub

Friend Function K() As Long
    LogLine "cVt2 K"
End Function
