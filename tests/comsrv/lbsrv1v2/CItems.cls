VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CItems"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' For Each over the items (NewEnum, DISPID -4), an Item default method, Count
Private m_c As New Collection

Public Sub AddItem(ByVal s As String)
    m_c.Add s
End Sub

Public Function Item(ByVal i As Variant) As String
Attribute Item.VB_UserMemId = 0
    Item = m_c(i)
End Function

Public Property Get Count() As Long
    Count = m_c.Count
End Property

Public Function NewEnum() As IUnknown
Attribute NewEnum.VB_UserMemId = -4
Attribute NewEnum.VB_MemberFlags = "40"
    Set NewEnum = m_c.[_NewEnum]
End Function
