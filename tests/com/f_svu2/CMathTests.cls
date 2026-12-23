VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CMathTests"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit

Public Sub Setup()
    Print #1, "  setup"
End Sub

Public Sub Teardown()
    Print #1, "  teardown"
End Sub

Public Sub AddsTwoNumbers()
    Print #1, "  test AddsTwoNumbers"
    Assert.That 1 + 1, Iz.EqualTo(2)
End Sub

Public Sub FailsOnPurpose()
    Print #1, "  test FailsOnPurpose"
    Assert.That "abc", Iz.EqualTo("abd")
End Sub

Public Sub RaisesAnError()
    Print #1, "  test RaisesAnError"
    Err.Raise 5
End Sub
