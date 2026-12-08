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

Public Property Get P() As CPoint
    Set P = m_P
End Property

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    Set m_P = PropBag.ReadProperty("P", Nothing)
    If m_P Is Nothing And Not Ambient.UserMode Then     ' (the designer: a new one, saved with the form)
        Set m_P = New CPoint
        m_P.X = 5: m_P.Name = "pp"
        Set m_P.Child = New CPoint
        m_P.Child.X = 6
    End If
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "P", m_P, Nothing
End Sub
