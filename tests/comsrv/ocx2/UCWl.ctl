VERSION 5.00
Begin VB.UserControl UCWl
   BackStyle       =   0  'Transparent
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   600
   ScaleWidth      =   1800
   Windowless      =   -1  'True
End
Attribute VB_Name = "UCWl"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 21 oracle: a windowless user control
Public Event Clicked()
Private m_Caption As String
Private m_Paints As Long

Public Property Get Caption() As String
    Caption = m_Caption
End Property

Public Property Let Caption(ByVal s As String)
    m_Caption = s
    PropertyChanged "Caption"
End Property

Public Function HwndNow() As Long
    HwndNow = UserControl.hWnd
End Function

Public Function Paints() As Long
    Paints = m_Paints
End Function

Private Sub UserControl_Click()
    RaiseEvent Clicked
End Sub

Private Sub UserControl_InitProperties()
    m_Caption = Extender.Name
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    m_Caption = PropBag.ReadProperty("Caption", Extender.Name)
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Caption", m_Caption, Extender.Name
End Sub

Private Sub UserControl_Paint()
    m_Paints = m_Paints + 1
    Print m_Caption
End Sub
