VERSION 5.00
Begin VB.UserControl UCPage
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   PropertyPages   =   "UCPage.ctx":0000
   ScaleHeight     =   900
   ScaleWidth      =   2400
End
Attribute VB_Name = "UCPage"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 21 oracle: a control with a property page of its own and a Font property kept in the container's stream
Private m_Caption As String
Private m_Font As StdFont
Private m_Pic As StdPicture

Public Property Get Caption() As String
    Caption = m_Caption
End Property

Public Property Let Caption(ByVal s As String)
    m_Caption = s
    PropertyChanged "Caption"
    Refresh
End Property

Public Property Get Font() As StdFont
    Set Font = m_Font
End Property

Public Property Set Font(ByVal f As StdFont)
    Set m_Font = f
    Set UserControl.Font = f
    PropertyChanged "Font"
    Refresh
End Property

Public Property Get Picture() As StdPicture
    Set Picture = m_Pic
End Property

Public Property Set Picture(ByVal p As StdPicture)
    Set m_Pic = p
    PropertyChanged "Picture"
End Property

Public Function PicDesc() As String
    If m_Pic Is Nothing Then PicDesc = "none": Exit Function
    PicDesc = m_Pic.Type & " " & m_Pic.Width & " " & m_Pic.Height
End Function

Public Function FontDesc() As String
    FontDesc = m_Font.Name & " " & m_Font.Size & " " & m_Font.Bold & " " & m_Font.Italic
End Function

Private Sub UserControl_InitProperties()
    m_Caption = Extender.Name
    Set m_Font = Ambient.Font
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    m_Caption = PropBag.ReadProperty("Caption", Extender.Name)
    Set m_Font = PropBag.ReadProperty("Font", Ambient.Font)
    Set UserControl.Font = m_Font
    Set m_Pic = PropBag.ReadProperty("Picture", Nothing)
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Caption", m_Caption, Extender.Name
    PropBag.WriteProperty "Font", m_Font, Ambient.Font
    PropBag.WriteProperty "Picture", m_Pic, Nothing
End Sub

Private Sub UserControl_Paint()
    Cls
    Print m_Caption
End Sub
