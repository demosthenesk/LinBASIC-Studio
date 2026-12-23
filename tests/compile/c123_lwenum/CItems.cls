VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "CItems"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' Phase 62c: the source of a lightweight enumerator (SimplyVBUnit's IEnumerator idea)
Private mItems As Collection
Private mPos As Long
Private Sub Class_Initialize()
    Set mItems = New Collection
End Sub
Public Sub Add(ByVal v As Variant)
    mItems.Add v
End Sub
Public Function MoveNext() As Boolean
    mPos = mPos + 1
    MoveNext = mPos <= mItems.Count
End Function
Public Property Get Current() As Variant
    If IsObject(mItems(mPos)) Then Set Current = mItems(mPos) Else Current = mItems(mPos)
End Property
Public Sub Reset()
    mPos = 0
End Sub
Private Sub Class_Terminate()
    Log "items terminate"
End Sub
