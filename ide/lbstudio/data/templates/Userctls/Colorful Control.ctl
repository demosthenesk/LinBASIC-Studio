VERSION 5.00
Begin VB.UserControl ctlColorful 
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   1200
   ScaleWidth      =   2400
End
Attribute VB_Name = "ctlColorful"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit

' A control that paints itself from one colour to another, with its caption in the middle. StartColor, EndColor
' and Caption are kept with the form (ReadProperties / WriteProperties).

Private m_StartColor As OLE_COLOR
Private m_EndColor As OLE_COLOR
Private m_Caption As String

Public Event Click()

Public Property Get StartColor() As OLE_COLOR
    StartColor = m_StartColor
End Property
Public Property Let StartColor(ByVal v As OLE_COLOR)
    m_StartColor = v
    PropertyChanged "StartColor"
    UserControl.Refresh
End Property

Public Property Get EndColor() As OLE_COLOR
    EndColor = m_EndColor
End Property
Public Property Let EndColor(ByVal v As OLE_COLOR)
    m_EndColor = v
    PropertyChanged "EndColor"
    UserControl.Refresh
End Property

Public Property Get Caption() As String
    Caption = m_Caption
End Property
Public Property Let Caption(ByVal v As String)
    m_Caption = v
    PropertyChanged "Caption"
    UserControl.Refresh
End Property

Private Sub UserControl_InitProperties()
    m_StartColor = vbBlue
    m_EndColor = vbWhite
    m_Caption = Ambient.DisplayName
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    m_StartColor = PropBag.ReadProperty("StartColor", vbBlue)
    m_EndColor = PropBag.ReadProperty("EndColor", vbWhite)
    m_Caption = PropBag.ReadProperty("Caption", Ambient.DisplayName)
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "StartColor", m_StartColor, vbBlue
    PropBag.WriteProperty "EndColor", m_EndColor, vbWhite
    PropBag.WriteProperty "Caption", m_Caption, Ambient.DisplayName
End Sub

Private Sub UserControl_Paint()
    Dim i As Long, n As Long, r1 As Long, g1 As Long, b1 As Long, r2 As Long, g2 As Long, b2 As Long
    UserControl.ScaleMode = vbPixels
    n = UserControl.ScaleWidth
    If n < 1 Then Exit Sub
    r1 = m_StartColor And &HFF&: g1 = (m_StartColor \ &H100&) And &HFF&: b1 = (m_StartColor \ &H10000) And &HFF&
    r2 = m_EndColor And &HFF&: g2 = (m_EndColor \ &H100&) And &HFF&: b2 = (m_EndColor \ &H10000) And &HFF&
    For i = 0 To n - 1
        UserControl.Line (i, 0)-(i, UserControl.ScaleHeight), _
            RGB(r1 + (r2 - r1) * i \ n, g1 + (g2 - g1) * i \ n, b1 + (b2 - b1) * i \ n)
    Next
    UserControl.CurrentX = (UserControl.ScaleWidth - UserControl.TextWidth(m_Caption)) / 2
    UserControl.CurrentY = (UserControl.ScaleHeight - UserControl.TextHeight(m_Caption)) / 2
    UserControl.Print m_Caption
End Sub

Private Sub UserControl_Resize()
    UserControl.Refresh
End Sub

Private Sub UserControl_Click()
    RaiseEvent Click
End Sub
