VERSION 5.00
Begin VB.Form FL
   Caption         =   "FL"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2000
   LinkTopic       =   "FL"
   ScaleHeight     =   1000
   ScaleWidth      =   2000
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "FL"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Implements DirectPlay8LobbyEvent
Public Log As String
Private Sub Add(s As String)
    Log = Log & "L:" & s & vbCrLf
End Sub
Private Sub DirectPlay8LobbyEvent_Connect(dlNotify As DxVBLibA.DPL_MESSAGE_CONNECT, fRejectMsg As Boolean)
    Add "Connect " & (dlNotify.ConnectId <> 0) & " " & dlNotify.dplMsgCon.PlayerName & " " & dlNotify.dplMsgCon.ApplicationDescription.SessionName & " " & dlNotify.dplMsgCon.lFlags
End Sub
Private Sub DirectPlay8LobbyEvent_ConnectionSettings(ConnectionSettings As DxVBLibA.DPL_MESSAGE_CONNECTION_SETTINGS)
    Add "ConnectionSettings " & ConnectionSettings.dplConnectionSettings.PlayerName
End Sub
Private Sub DirectPlay8LobbyEvent_Disconnect(ByVal DisconnectID As Long, ByVal lReason As Long)
    Add "Disconnect " & (DisconnectID <> 0) & " " & Hex(lReason)
End Sub
Private Sub DirectPlay8LobbyEvent_Receive(dlNotify As DxVBLibA.DPL_MESSAGE_RECEIVE, fRejectMsg As Boolean)
    Add "Receive " & dlNotify.lBufferSize
End Sub
Private Sub DirectPlay8LobbyEvent_SessionStatus(ByVal status As Long, ByVal lHandle As Long)
    Add "SessionStatus " & status
End Sub
