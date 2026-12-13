VERSION 5.00
Begin VB.UserControl Counter 
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   900
   ScaleWidth      =   2400
   Begin VB.Label Label1 
      Caption         =   "0"
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Top             =   240
      Width           =   2055
   End
End
Attribute VB_Name = "Counter"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' Phase 45: the user control of the Test Container test (tests/ide t_testcont45)
Public Event Changed(ByVal NewValue As Long)
Public Event Named(ByVal Who As String, Cancel As Boolean)
Private mValue As Long
Private mCaption As String

Public Property Get Value() As Long
    Value = mValue
End Property

Public Property Let Value(ByVal v As Long)
    mValue = v
    Label1.Caption = mCaption & mValue
    PropertyChanged "Value"
    RaiseEvent Changed(mValue)
End Property

Public Property Get Caption() As String
    Caption = mCaption
End Property

Public Property Let Caption(ByVal s As String)
    Dim c As Boolean
    mCaption = s
    Label1.Caption = mCaption & mValue
    PropertyChanged "Caption"
    RaiseEvent Named(s, c)
End Property

Public Sub Increment(ByVal By As Long)
    Value = mValue + By
End Sub

Public Function Twice(ByVal x As Double) As Double
    Twice = x * 2
End Function

Public Sub Fail()
    Err.Raise 1001, "Counter", "The counter failed"
End Sub

Private Sub UserControl_InitProperties()
    mCaption = "N="
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mValue = PropBag.ReadProperty("Value", 0)
    mCaption = PropBag.ReadProperty("Caption", "N=")
    Label1.Caption = mCaption & mValue
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Value", mValue, 0
    PropBag.WriteProperty "Caption", mCaption, "N="
End Sub
