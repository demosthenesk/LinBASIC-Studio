VERSION 5.00
Begin VB.Form F
   Caption         =   "F"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   4000
   ScaleMode       =   3  'Pixel
   Begin VB.PictureBox P
      AutoRedraw      =   -1  'True
      BorderStyle     =   0  'None
      Height          =   1500
      Left            =   0
      ScaleMode       =   3  'Pixel
      Top             =   0
      Width           =   1500
   End
End
Attribute VB_Name = "F"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Sub Form_Load()
    Dim f As Integer, d As Long
    f = FreeFile
    Open App.Path & "\expected\f_bigar27.txt" For Output As #f
    On Error Resume Next
    ' a picture of 10200 x 11235 pixels (a user control moved in twips on a form in pixels)
    P.Move 0, 0, 10200, 11235
    Print #f, "move "; Err.Number; P.ScaleWidth; P.ScaleHeight: Err.Clear
    d = P.hdc
    Print #f, "hdc "; Err.Number; (d <> 0): Err.Clear
    P.Line (0, 0)-(20, 20), vbRed, BF
    Print #f, "line "; Err.Number: Err.Clear
    Print #f, "point "; Hex$(P.Point(5, 5)); " "; Hex$(P.Point(100, 100)); " "; Hex$(P.Point(9000, 11000))
    d = P.hdc
    Print #f, "getpixel "; Hex$(GetPixel(d, 5, 5))
    P.Line (9000, 9000)-(9010, 9010), vbRed, BF
    Print #f, "far "; Hex$(P.Point(9005, 9005))
    P.Cls
    Print #f, "cls "; Err.Number; " "; Hex$(P.Point(5, 5))
    Close #f
    Unload Me
End Sub
