VERSION 5.00
Begin VB.Form F 
   Caption         =   "F"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   300
   ClientWidth     =   2000
   ScaleHeight     =   1000
   ScaleWidth      =   2000
End
Attribute VB_Name = "F"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Private Enum myMode
    ma = 3
    mb = 8
End Enum
Private Sub Form_Load()
    W "a " & myMode.ma
    myMode = 7
    W "b " & myMode & " " & myMode.mb
    Select Case 3
        Case Is = myMode.ma: W "c case ma"
        Case Else: W "c else"
    End Select
    Dim z As myMode
    z = myMode.mb
    W "d " & z & " " & TypeName(myMode)
    Unload Me
End Sub
