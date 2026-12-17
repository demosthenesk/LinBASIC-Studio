VERSION 5.00
Begin VB.Form FHost
   Caption         =   "ProbeHost"
   ClientHeight    =   1800
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   3600
   LinkTopic       =   "Form1"
   ScaleHeight     =   1800
   ScaleWidth      =   3600
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "FHost"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Function AddCtl() As String
    On Error GoTo E
    Dim c As VBControlExtender
    Set c = Controls.Add("LbProbeC.CLabel", "lbl1")
    c.Visible = True
    AddCtl = TypeName(c) & " " & c.object.Version & " " & c.object.Caption
    Exit Function
E:  AddCtl = "err " & Err.Number
End Function
