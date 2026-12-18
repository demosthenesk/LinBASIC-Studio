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
    mc
End Enum
Private myMode As Long
Private Sub Form_Load()
    Dim i As Integer, z As myMode
    For i = 0 To 9
        Select Case i
            Case Is = myMode.ma: W i & " ma"
            Case Is = myMode.mb: W i & " mb"
            Case Is = myMode.mc: W i & " mc"
            Case Is > 4: W i & " >4"
        End Select
    Next
    z = myMode.mc
    W "z " & z & " " & TypeName(z) & " " & (myMode.ma + myMode.mb)
    Unload Me
End Sub
