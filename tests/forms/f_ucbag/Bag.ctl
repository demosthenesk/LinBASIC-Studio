VERSION 5.00
Begin VB.UserControl Bag 
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1500
   ScaleHeight     =   600
   ScaleWidth      =   1500
End
Attribute VB_Name = "Bag"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' VB6's Make keeps what WriteProperties writes, not the .frm: a value equal to WriteProperty's default is not written,
' and the program's ReadProperty gives its own default (axisdj's vbButton: ThemeColor)
Private mColor As Long
Private mText As String
Private mBig As Double
Public Property Get Color() As Long
    Color = mColor
End Property
Public Property Let Color(ByVal v As Long)
    mColor = v
    PropertyChanged "Color"
End Property
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mColor = PropBag.ReadProperty("Color", 1000)
    mText = PropBag.ReadProperty("Text", "r")
    mBig = PropBag.ReadProperty("Big", 1.5)
    If Ambient.UserMode Then L Ambient.DisplayName & " color=" & mColor & " text=" & mText & " big=" & mBig
End Sub
Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Color", mColor, 4210752
    PropBag.WriteProperty "Text", mText, "w"
    PropBag.WriteProperty "Big", mBig * 2, 3
End Sub
