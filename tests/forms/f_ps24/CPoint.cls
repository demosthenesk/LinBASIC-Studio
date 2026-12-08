VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 1  'Persistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CPoint"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 24: a Persistable class (oracle DEV-24/ps1)
Public X As Long
Public Y As Long
Public Name As String
Public Tag As Variant
Public Child As CPoint
Public Id As Long

Private Sub Class_Initialize()
    gN = gN + 1
    Id = gN
    P "  CPoint" & Id & " Initialize"
End Sub

Private Sub Class_InitProperties()
    P "  CPoint" & Id & " InitProperties"
    X = -1
End Sub

Private Sub Class_ReadProperties(PropBag As PropertyBag)
    P "  CPoint" & Id & " ReadProperties " & TypeName(PropBag)
    On Error GoTo E
    X = PropBag.ReadProperty("X", 0)
    Y = PropBag.ReadProperty("Y", 7)
    Name = PropBag.ReadProperty("Name", "")
    Tag = PropBag.ReadProperty("Tag", Empty)
    Set Child = PropBag.ReadProperty("Child", Nothing)
    If gCM = 2 Then
        Dim o As Object
        Set o = PropBag.ReadProperty("E1")
        P "  E1 " & TypeName(o) & " " & o.V
        Set o = PropBag.ReadProperty("N2", Nothing)
        P "  N2 " & TypeName(o)
        Set o = PropBag.ReadProperty("N1")
        P "  N1 " & TypeName(o)
    End If
    If gCM = 3 Then
        P "  E3 " & TypeName(PropBag.ReadProperty("E3")) & " E4 " & TypeName(PropBag.ReadProperty("E4"))
    End If
    P "  CPoint" & Id & " read X=" & X & " Y=" & Y & " Name=" & Name & " Tag=" & TypeName(Tag) & ":" & Tag & " Child=" & TypeName(Child)
    Exit Sub
E:
    P "  CPoint" & Id & " ReadProperties ERR " & Err.Number & " " & Err.Description
End Sub

Private Sub Class_WriteProperties(PropBag As PropertyBag)
    P "  CPoint" & Id & " WriteProperties " & TypeName(PropBag)
    On Error GoTo E
    PropBag.WriteProperty "X", X, 0
    PropBag.WriteProperty "Y", Y, 7
    PropBag.WriteProperty "Name", Name, ""
    PropBag.WriteProperty "Tag", Tag
    If gCM = 0 Then PropBag.WriteProperty "Child", Child, Nothing Else PropBag.WriteProperty "Child", Child
    If gCM = 2 Then
        Dim ee As CEmpty, oo As Object, vv As Variant
        Set ee = New CEmpty: ee.V = 4
        PropBag.WriteProperty "N1", Nothing
        PropBag.WriteProperty "E1", ee
        Set oo = ee: PropBag.WriteProperty "O1", oo
        Set vv = ee: PropBag.WriteProperty "V1", vv
        PropBag.WriteProperty "N2", Nothing, Nothing
    End If
    If gCM = 3 Then
        Dim ve As Variant
        PropBag.WriteProperty "E3", ve
        PropBag.WriteProperty "E4", Empty
    End If
    Exit Sub
E:
    P "  CPoint" & Id & " WriteProperties ERR " & Err.Number & " " & Err.Description
End Sub

Private Sub Class_Terminate()
    P "  CPoint" & Id & " Terminate"
End Sub

Public Sub Changed()
    On Error Resume Next
    PropertyChanged "X"
    P "  CPoint" & Id & " PropertyChanged err " & Err.Number
End Sub
