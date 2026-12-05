VERSION 5.00
Begin VB.UserControl UCDemo
   BackColor       =   &H00C0FFFF&
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   3000
   ScaleHeight     =   1200
   ScaleWidth      =   3000
   Begin VB.Label lblCap
      BackStyle       =   0  'Transparent
      Caption         =   "UCDemo"
      Height          =   300
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2700
   End
End
Attribute VB_Name = "UCDemo"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 21 oracle: an ActiveX control (LbCtl1.ocx)
Public Event Click()
Public Event Changed(ByVal NewValue As Long)
Private m_Value As Long
Private m_Caption As String
Public Log As String

Public Property Get Caption() As String
    Caption = m_Caption
End Property

Public Property Let Caption(ByVal s As String)
    m_Caption = s
    lblCap.Caption = s
    PropertyChanged "Caption"
End Property

Public Property Get Value() As Long
Attribute Value.VB_UserMemId = 0
    Value = m_Value
End Property

Public Property Let Value(ByVal v As Long)
    m_Value = v
    PropertyChanged "Value"
    RaiseEvent Changed(v)
End Property

Public Property Get BackColor() As OLE_COLOR
    BackColor = UserControl.BackColor
End Property

Public Property Let BackColor(ByVal c As OLE_COLOR)
    UserControl.BackColor = c
    PropertyChanged "BackColor"
End Property

Public Sub Increment(Optional ByVal by As Long = 1)
    Value = m_Value + by
End Sub

Public Function UserModeNow() As Boolean
    UserModeNow = Ambient.UserMode
End Function

Public Function AmbientFont() As String
    AmbientFont = Ambient.Font.Name
End Function

Private Sub UserControl_Click()
    RaiseEvent Click
End Sub

Private Sub UserControl_InitProperties()
    Log = Log & "[init]"
    m_Caption = Extender.Name
    lblCap.Caption = m_Caption
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    Log = Log & "[read]"
    m_Caption = PropBag.ReadProperty("Caption", Extender.Name)
    m_Value = PropBag.ReadProperty("Value", 0)
    UserControl.BackColor = PropBag.ReadProperty("BackColor", &HC0FFFF)
    lblCap.Caption = m_Caption
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Caption", m_Caption, Extender.Name
    PropBag.WriteProperty "Value", m_Value, 0
    PropBag.WriteProperty "BackColor", UserControl.BackColor, &HC0FFFF
End Sub

Private Sub UserControl_Resize()
    lblCap.Width = ScaleWidth
End Sub
