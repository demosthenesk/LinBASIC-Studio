VERSION 5.00
Begin VB.UserControl UC
   BackColor       =   &H00FFFFFF&
   ClientHeight    =   1440
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1920
   ScaleHeight     =   96
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   128
End
Attribute VB_Name = "UC"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Dim m_dx As New DirectX7
Dim m_rm As Direct3DRM3
Dim m_sc As Direct3DRMFrame3
Public Function RM() As Direct3DRM3
    If m_rm Is Nothing Then Set m_rm = m_dx.Direct3DRMCreate()
    Set RM = m_rm
End Function
Public Property Get Scene() As Direct3DRMFrame3
    If m_sc Is Nothing Then Set m_sc = RM.CreateFrame(Nothing)
    Set Scene = m_sc
End Property
Public Function Hw() As Long
    Hw = UserControl.hWnd
End Function
Public Function Dc() As Long
    Dc = UserControl.hDC
End Function
