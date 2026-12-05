VERSION 5.00
Begin VB.UserControl UcLog 
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   1200
   ScaleWidth      =   2400
   Begin VB.Timer Timer1 
      Interval        =   400
      Left            =   1800
      Top             =   600
   End
End
Attribute VB_Name = "UcLog"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mCaption As String
Private nTimer As Long
Private Sub L(ByVal S As String)
    Dim F As Integer
    F = FreeFile
    Open App.Path & "/log.txt" For Append As #F
    Print #F, S
    Close #F
End Sub
Private Sub UserControl_Initialize()
    L "Initialize"
End Sub
Private Sub UserControl_InitProperties()
    mCaption = "new"
    L "InitProperties usermode " & Ambient.UserMode
End Sub
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mCaption = PropBag.ReadProperty("Caption", "?")
    L "ReadProperties " & mCaption & " usermode " & Ambient.UserMode & " name " & Ambient.DisplayName
End Sub
Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Caption", mCaption, "?"
    L "WriteProperties"
End Sub
Private Sub UserControl_Resize()
    L "Resize " & ScaleWidth & "x" & ScaleHeight
End Sub
Private Sub UserControl_Show()
    L "Show"
End Sub
Private Sub UserControl_Hide()
    L "Hide"
End Sub
Private Sub UserControl_Paint()
    L "Paint"
    Cls
    Print "UC: " & mCaption
End Sub
Private Sub UserControl_Terminate()
    L "Terminate"
End Sub
Private Sub Timer1_Timer()
    nTimer = nTimer + 1
    If nTimer <= 2 Then L "Timer usermode " & Ambient.UserMode
End Sub
Public Property Get Caption() As String
    Caption = mCaption
End Property
Public Property Let Caption(ByVal V As String)
    mCaption = V
    PropertyChanged "Caption"
    Refresh
End Property
