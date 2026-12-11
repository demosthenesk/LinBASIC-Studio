VERSION 5.00
Begin VB.UserControl EarlyH 
   ClientHeight    =   2400
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   3600
   ScaleHeight     =   160
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   240
End
Attribute VB_Name = "EarlyH"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mV As Long
Private Sub UserControl_Initialize()
    Dim h As Long
    h = hWnd
    L "  EarlyH initialize"
End Sub
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    L "  EarlyH readproperties begin"
    mV = PropBag.ReadProperty("V", 1)
    L "  EarlyH readproperties end " & mV
End Sub
Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "V", mV, 1
End Sub
Private Sub UserControl_Resize()
    L "  EarlyH resize " & ScaleWidth & "x" & ScaleHeight & " v=" & mV
End Sub
