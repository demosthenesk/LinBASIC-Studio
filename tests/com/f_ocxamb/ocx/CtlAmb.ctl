VERSION 5.00
Begin VB.UserControl CtlAmb 
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   1200
   ScaleWidth      =   2400
   Begin VB.CommandButton cmdA 
      Caption         =   "A"
      Height          =   495
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   615
   End
End
Attribute VB_Name = "CtlAmb"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Private mInit As Long, mRead As Long, mChanged As String

Private Sub UserControl_InitProperties()
    mInit = Ambient.BackColor
    UserControl.BackColor = Ambient.BackColor
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mRead = Ambient.BackColor
    UserControl.BackColor = PropBag.ReadProperty("BackColor", Ambient.BackColor)
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "BackColor", UserControl.BackColor, Ambient.BackColor
End Sub

Private Sub UserControl_AmbientChanged(PropertyName As String)
    mChanged = mChanged & PropertyName & ";"
End Sub

Public Property Get Report() As String
    Report = "init=" & Hex$(mInit) & " read=" & Hex$(mRead) & " now=" & Hex$(Ambient.BackColor) & " fore=" & Hex$(Ambient.ForeColor) & " back=" & Hex$(UserControl.BackColor) & " user=" & Ambient.UserMode & " font=" & Ambient.Font.Name & " changed=" & mChanged
End Property
