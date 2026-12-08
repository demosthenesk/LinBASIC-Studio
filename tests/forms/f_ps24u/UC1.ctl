VERSION 5.00
Begin VB.UserControl UC1
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   1200
   ScaleWidth      =   2400
End
Attribute VB_Name = "UC1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Dim m_P As CPoint
Dim m_Q As CPoint
Dim m_N As CPoint

Public Property Get P() As CPoint
    Set P = m_P
End Property
Public Property Set P(ByVal v As CPoint)
    Set m_P = v
    PropertyChanged "P"
End Property
Public Property Get Q() As CPoint
    Set Q = m_Q
End Property

Private Sub UserControl_InitProperties()
    L "UC InitProperties"
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    L "UC ReadProperties"
    Set m_P = PropBag.ReadProperty("P", Nothing)
    Set m_Q = PropBag.ReadProperty("Q", Nothing)
    Set m_N = PropBag.ReadProperty("N", Nothing)
    L "UC read P=" & TypeName(m_P) & " Q=" & TypeName(m_Q) & " N=" & TypeName(m_N)
End Sub

Private Sub UserControl_Show()
    If Not Ambient.UserMode Then
        If m_P Is Nothing Then
            Set m_P = New CPoint
            m_P.X = 5: m_P.Name = "pp": m_P.D = 1.25
            Set m_P.Child = New CPoint
            m_P.Child.X = 6
            Set m_Q = New CPoint
            m_Q.X = 0
            PropertyChanged "P"
        End If
    End If
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "P", m_P, Nothing
    PropBag.WriteProperty "Q", m_Q, Nothing
    PropBag.WriteProperty "N", m_N
    PropBag.WriteProperty "V", 7
End Sub
