VERSION 5.00
Begin VB.UserControl Ping 
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1200
   ScaleHeight     =   600
   ScaleWidth      =   1200
End
Attribute VB_Name = "Ping"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Public Event Pinged(ByVal Where As String)
Private Sub UserControl_InitProperties()
   RaiseEvent Pinged("InitProperties")
End Sub
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
   RaiseEvent Pinged("ReadProperties")
End Sub
Private Sub UserControl_Resize()
   RaiseEvent Pinged("Resize")
End Sub
Private Sub UserControl_Show()
   RaiseEvent Pinged("Show")
End Sub
