VERSION 5.00
Begin VB.Form FS
   Caption         =   "FS"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2000
   LinkTopic       =   "FS"
   ScaleHeight     =   1000
   ScaleWidth      =   2000
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "FS"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Implements DirectPlay8Event
Public Tg As String, Log As String, Reject As Boolean
Public P As DirectPlay8Peer, Host As Boolean, Kind As Integer, SV As DirectPlay8Server, CL As DirectPlay8Client
Private Sub Add(s As String)
    Log = Log & Tg & ":" & s & vbCrLf
End Sub
Private Function Nm(ByVal id As Long) As String
    Nm = PName(id)
End Function
Private Sub DirectPlay8Event_AddRemovePlayerGroup(ByVal lMsgID As Long, ByVal lPlayerID As Long, ByVal lGroupID As Long, fRejectMsg As Boolean)
    Add "AddRemovePlayerGroup " & Hex(lMsgID) & " " & Nm(lPlayerID) & " " & Nm(lGroupID)
End Sub
Private Sub DirectPlay8Event_AppDesc(fRejectMsg As Boolean)
    Add "AppDesc"
End Sub
Private Sub DirectPlay8Event_AsyncOpComplete(dpnotify As DxVBLibA.DPNMSG_ASYNC_OP_COMPLETE, fRejectMsg As Boolean)
    Add "AsyncOpComplete " & dpnotify.lSize & " " & (dpnotify.AsyncOpHandle <> 0) & " " & Hex(dpnotify.hResultCode)
End Sub
Private Sub DirectPlay8Event_ConnectComplete(dpnotify As DxVBLibA.DPNMSG_CONNECT_COMPLETE, fRejectMsg As Boolean)
    Dim s As String
    On Error Resume Next
    s = UBound(dpnotify.ReplyData)
    If Err.Number Then s = "err" & Err.Number
    Add "ConnectComplete " & dpnotify.lSize & " " & (dpnotify.AsyncOpHandle <> 0) & " " & Hex(dpnotify.hResultCode) & " " & s
End Sub
Private Sub DirectPlay8Event_CreateGroup(ByVal lGroupID As Long, ByVal lOwnerID As Long, fRejectMsg As Boolean)
    Dim g As DPN_GROUP_INFO
    On Error Resume Next
    If Kind = 0 Then g = P.GetGroupInfo(lGroupID, 0) Else g = SV.GetGroupInfo(lGroupID, 0)
    SetName lGroupID, g.Name
    Add "CreateGroup " & g.Name & " " & Nm(lOwnerID) & " " & Err.Number
End Sub
Private Sub DirectPlay8Event_CreatePlayer(ByVal lPlayerID As Long, fRejectMsg As Boolean)
    Dim pi As DPN_PLAYER_INFO
    On Error Resume Next
    If Kind = 0 Then pi = P.GetPeerInfo(lPlayerID, 0)
    If Kind = 1 Then pi = SV.GetClientInfo(lPlayerID, 0)
    If Kind = 2 Then pi = CL.GetServerInfo(0)
    If Err.Number = 0 Then SetName lPlayerID, pi.Name
    Add "CreatePlayer " & pi.Name & " " & pi.lPlayerFlags & " " & pi.lInfoFlags & " " & Hex(Err.Number)
End Sub
Private Sub DirectPlay8Event_DestroyGroup(ByVal lGroupID As Long, ByVal lReason As Long, fRejectMsg As Boolean)
    Add "DestroyGroup " & Nm(lGroupID) & " " & lReason
End Sub
Private Sub DirectPlay8Event_DestroyPlayer(ByVal lPlayerID As Long, ByVal lReason As Long, fRejectMsg As Boolean)
    Add "DestroyPlayer " & Nm(lPlayerID) & " " & lReason
End Sub
Private Sub DirectPlay8Event_EnumHostsQuery(dpnotify As DxVBLibA.DPNMSG_ENUM_HOSTS_QUERY, fRejectMsg As Boolean)
    Dim s As String
    On Error Resume Next
    s = UBound(dpnotify.ReceivedData)
    If Err.Number Then s = "err" & Err.Number
    Add "EnumHostsQuery " & dpnotify.lSize & " " & dpnotify.lMaxResponseDataSize & " " & s & " " & (Len(dpnotify.AddressSenderUrl) > 0) & " " & (Len(dpnotify.AddressDeviceUrl) > 0)
End Sub
Private Sub DirectPlay8Event_EnumHostsResponse(dpnotify As DxVBLibA.DPNMSG_ENUM_HOSTS_RESPONSE, fRejectMsg As Boolean)
    If Found Then Exit Sub
    Found = True
    HostUrl = dpnotify.AddressSenderUrl
    DevUrl = dpnotify.AddressDeviceUrl
    With dpnotify.ApplicationDescription
        Add "EnumHostsResponse " & dpnotify.lSize & " " & .SessionName & " " & .lCurrentPlayers & "/" & .lMaxPlayers & " " & .lFlags & " " & .guidApplication & " " & (Len(.guidInstance) = 38) & " " & .lSize & " [" & .Password & "] " & (dpnotify.lRoundTripLatencyMS >= 0)
    End With
    Add "  sender " & dpnotify.AddressSenderUrl
    Add "  device " & dpnotify.AddressDeviceUrl
End Sub
Private Sub DirectPlay8Event_HostMigrate(ByVal lNewHostID As Long, fRejectMsg As Boolean)
    Add "HostMigrate " & Nm(lNewHostID)
End Sub
Private Sub DirectPlay8Event_IndicateConnect(dpnotify As DxVBLibA.DPNMSG_INDICATE_CONNECT, fRejectMsg As Boolean)
    Dim s As String
    On Error Resume Next
    s = UBound(dpnotify.UserData)
    If Err.Number Then s = "err" & Err.Number
    Add "IndicateConnect " & dpnotify.lSize & " " & s & " " & dpnotify.dwReplyDataSize & " " & (Len(dpnotify.AddressPlayerUrl) > 0) & " " & (Len(dpnotify.AddressDeviceUrl) > 0)
    If Reject Then fRejectMsg = True
End Sub
Private Sub DirectPlay8Event_IndicatedConnectAborted(fRejectMsg As Boolean)
    Add "IndicatedConnectAborted"
End Sub
Private Sub DirectPlay8Event_InfoNotify(ByVal lMsgID As Long, ByVal lNotifyID As Long, fRejectMsg As Boolean)
    Add "InfoNotify " & Hex(lMsgID) & " " & Nm(lNotifyID)
End Sub
Private Sub DirectPlay8Event_Receive(dpnotify As DxVBLibA.DPNMSG_RECEIVE, fRejectMsg As Boolean)
    Dim o As Long, n As Long, s As String
    On Error Resume Next
    GetDataFromBuffer dpnotify.ReceivedData, n, 4, o
    s = GetStringFromBuffer(dpnotify.ReceivedData, o)
    Add "Receive " & dpnotify.lSize & " " & Nm(dpnotify.idSender) & " " & dpnotify.lDataSize & " " & LBound(dpnotify.ReceivedData) & ".." & UBound(dpnotify.ReceivedData) & " " & n & " " & s & " " & Err.Number
End Sub
Private Sub DirectPlay8Event_SendComplete(dpnotify As DxVBLibA.DPNMSG_SEND_COMPLETE, fRejectMsg As Boolean)
    Add "SendComplete " & dpnotify.lSize & " " & (dpnotify.AsyncOpHandle <> 0) & " " & Hex(dpnotify.hResultCode)
End Sub
Private Sub DirectPlay8Event_TerminateSession(dpnotify As DxVBLibA.DPNMSG_TERMINATE_SESSION, fRejectMsg As Boolean)
    Dim s As String
    On Error Resume Next
    s = UBound(dpnotify.TerminateData)
    If Err.Number Then s = "err" & Err.Number
    Add "TerminateSession " & dpnotify.lSize & " " & Hex(dpnotify.hResultCode) & " " & s
End Sub
