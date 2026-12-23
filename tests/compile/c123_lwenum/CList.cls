VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "CList"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' Phase 62c: For Each over the lightweight enumerator, as SimplyVBUnit's lists give it (NewEnum, procid -4)
Public Items As CItems
Public Function NewEnum() As IUnknown
Attribute NewEnum.VB_UserMemId = -4
    Set NewEnum = ModEnum.NewEnum(Items)
End Function
