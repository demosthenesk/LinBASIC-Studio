VERSION 5.00
Begin VB.Form FV
   Caption         =   "FV"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2000
   LinkTopic       =   "FV"
   ScaleHeight     =   1000
   ScaleWidth      =   2000
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "FV"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Implements DirectPlayVoiceEvent8
Public Log As String, MeId As Long
Private Sub Add(s As String)
    Log = Log & s & vbCrLf
End Sub
Private Sub DirectPlayVoiceEvent8_ConnectResult(ByVal ResultCode As Long)
    Add "ConnectResult " & Hex(ResultCode)
End Sub
Private Sub DirectPlayVoiceEvent8_CreateVoicePlayer(ByVal playerID As Long, ByVal flags As Long)
    Add "CreateVoicePlayer " & Me8(playerID) & " " & flags
End Sub
Private Sub DirectPlayVoiceEvent8_DeleteVoicePlayer(ByVal playerID As Long)
    Add "DeleteVoicePlayer " & Me8(playerID)
End Sub
Private Sub DirectPlayVoiceEvent8_DisconnectResult(ByVal ResultCode As Long)
    Add "DisconnectResult " & Hex(ResultCode)
End Sub
Private Sub DirectPlayVoiceEvent8_HostMigrated(ByVal NewHostID As Long, ByVal NewServer As DxVBLibA.DirectPlayVoiceServer8)
    Add "HostMigrated " & Me8(NewHostID) & " " & (NewServer Is Nothing)
End Sub
Private Sub DirectPlayVoiceEvent8_InputLevel(ByVal PeakLevel As Long, ByVal RecordVolume As Long)
End Sub
Private Sub DirectPlayVoiceEvent8_OutputLevel(ByVal PeakLevel As Long, ByVal OutputVolume As Long)
End Sub
Private Sub DirectPlayVoiceEvent8_PlayerOutputLevel(ByVal playerID As Long, ByVal PeakLevel As Long)
End Sub
Private Sub DirectPlayVoiceEvent8_PlayerVoiceStart(ByVal playerID As Long)
    Add "PlayerVoiceStart " & Me8(playerID)
End Sub
Private Sub DirectPlayVoiceEvent8_PlayerVoiceStop(ByVal playerID As Long)
    Add "PlayerVoiceStop " & Me8(playerID)
End Sub
Private Sub DirectPlayVoiceEvent8_RecordStart(ByVal PeakVolume As Long)
    Add "RecordStart"
End Sub
Private Sub DirectPlayVoiceEvent8_RecordStop(ByVal PeakVolume As Long)
    Add "RecordStop"
End Sub
Private Sub DirectPlayVoiceEvent8_SessionLost(ByVal ResultCode As Long)
    Add "SessionLost " & Hex(ResultCode)
End Sub
