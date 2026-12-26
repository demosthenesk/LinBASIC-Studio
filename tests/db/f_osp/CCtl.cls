VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CCtl"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' the test's hold on the providers MSDAOSP made

Public Function Count() As Long
    Count = gOsps.Count
End Function

Public Function Last() As COsp
    If gOsps.Count > 0 Then Set Last = gOsps(gOsps.Count)
End Function

Public Function Item(ByVal i As Long) As COsp
    Set Item = gOsps(i)
End Function

Public Property Let Fail(ByVal what As String)
    gFail = what
End Property

Public Property Let Quiet(ByVal q As Boolean)
    gQuiet = q
End Property
