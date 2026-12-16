VERSION 5.00
Begin VB.UserControl LicCtl 
   ClientHeight    =   1000
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2000
   ScaleHeight     =   1000
   ScaleWidth      =   2000
End
Attribute VB_Name = "LicCtl"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' DEV-LIC: a control of VB6 made with Require License Key (MR on Discord, Innovasys ButtonPlus: a licensed control)
Private m_Caption As String

Public Property Get Caption() As String
    Caption = m_Caption
End Property

Public Property Let Caption(ByVal v As String)
    m_Caption = v
    PropertyChanged "Caption"
    UserControl.Refresh
End Property

Private Sub UserControl_InitProperties()
    m_Caption = "licensed"
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    m_Caption = PropBag.ReadProperty("Caption", "licensed")
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Caption", m_Caption, "licensed"
End Sub

Private Sub UserControl_Paint()
    UserControl.Cls
    UserControl.Print m_Caption
End Sub
