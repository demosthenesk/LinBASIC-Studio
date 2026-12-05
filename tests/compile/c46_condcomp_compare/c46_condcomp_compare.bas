Attribute VB_Name = "ModMain"
Option Explicit
Sub Main()
#If (Win32 = True) & "" = "False" Then
Log "0|" & "False"
#ElseIf (Win32 = True) & "" = "True" Then
Log "0|" & "True"
#Else
Log "0|?"
#End If
#If (Win32 = 1) & "" = "True" Then
Log "1|" & "True"
#ElseIf (Win32 = 1) & "" = "False" Then
Log "1|" & "False"
#Else
Log "1|?"
#End If
#If (Win32 = -1) & "" = "False" Then
Log "2|" & "False"
#ElseIf (Win32 = -1) & "" = "True" Then
Log "2|" & "True"
#Else
Log "2|?"
#End If
#If (CBool(Win32)) & "" = "True" Then
Log "3|" & "True"
#Else
Log "3|?"
#End If
#If (Win32 + 0) & "" = "1" Then
Log "4|" & "1"
#Else
Log "4|?"
#End If
#If (Not Win32) & "" = "-2" Then
Log "5|" & "-2"
#ElseIf (Not Win32) & "" = "False" Then
Log "5|" & "False"
#Else
Log "5|?"
#End If
#If (Win32 And True) & "" = "1" Then
Log "6|" & "1"
#ElseIf (Win32 And True) & "" = "True" Then
Log "6|" & "True"
#Else
Log "6|?"
#End If
#Const BT = True
#If (BT & "") & "" = "True" Then
Log "7|" & "True"
#ElseIf (BT & "") & "" = "-1" Then
Log "7|" & "-1"
#Else
Log "7|?"
#End If
#If (BT = True) & "" = "True" Then
Log "8|" & "True"
#ElseIf (BT = True) & "" = "False" Then
Log "8|" & "False"
#Else
Log "8|?"
#End If
#If (BT + 0) & "" = "-1" Then
Log "9|" & "-1"
#Else
Log "9|?"
#End If
#Const BIG = 32767
#If (BIG + 1) & "" = "32768" Then
Log "10|" & "32768"
#Else
Log "10|?"
#End If
#If (BIG * BIG) & "" = "1073676289" Then
Log "11|" & "1073676289"
#Else
Log "11|?"
#End If
#Const BIGL = 2147483647
#If (BIGL + 1) & "" = "2147483648" Then
Log "12|" & "2147483648"
#Else
Log "12|?"
#End If
#If (-BIG - 2) & "" = "-32769" Then
Log "13|" & "-32769"
#Else
Log "13|?"
#End If
#Const NEGI = -32768
#If (-NEGI) & "" = "32768" Then
Log "14|" & "32768"
#Else
Log "14|?"
#End If
#If (Abs(NEGI)) & "" = "32768" Then
Log "15|" & "32768"
#Else
Log "15|?"
#End If
#If (NEGI \ -1) & "" = "32768" Then
Log "16|" & "32768"
#Else
Log "16|?"
#End If
#Const N5 = 5
#If (N5 < "a") & "" = "True" Then
Log "17|" & "True"
#ElseIf (N5 < "a") & "" = "False" Then
Log "17|" & "False"
#Else
Log "17|?"
#End If
#If ("a" < N5) & "" = "False" Then
Log "18|" & "False"
#ElseIf ("a" < N5) & "" = "True" Then
Log "18|" & "True"
#Else
Log "18|?"
#End If
#If (N5 > "10") & "" = "True" Then
Log "19|" & "True"
#ElseIf (N5 > "10") & "" = "False" Then
Log "19|" & "False"
#Else
Log "19|?"
#End If
#If (N5 = CVar("5")) & "" = "False" Then
Log "20|" & "False"
#ElseIf (N5 = CVar("5")) & "" = "True" Then
Log "20|" & "True"
#Else
Log "20|?"
#End If
#If (CVar(5) = CVar(5)) & "" = "True" Then
Log "21|" & "True"
#Else
Log "21|?"
#End If
#Const SA = "a"
#If (SA = "A") & "" = "True" Then
Log "22|" & "True"
#ElseIf (SA = "A") & "" = "False" Then
Log "22|" & "False"
#Else
Log "22|?"
#End If
#If (SA = N5) & "" = "False" Then
Log "23|" & "False"
#ElseIf (SA = N5) & "" = "True" Then
Log "23|" & "True"
#Else
Log "23|?"
#End If
#If (SA > N5) & "" = "True" Then
Log "24|" & "True"
#ElseIf (SA > N5) & "" = "False" Then
Log "24|" & "False"
#Else
Log "24|?"
#End If
#If (UNDEF2 = Empty) & "" = "True" Then
Log "25|" & "True"
#ElseIf (UNDEF2 = Empty) & "" = "False" Then
Log "25|" & "False"
#Else
Log "25|?"
#End If
#If (Empty = "") & "" = "True" Then
Log "26|" & "True"
#ElseIf (Empty = "") & "" = "False" Then
Log "26|" & "False"
#Else
Log "26|?"
#End If
#If (Empty = 0) & "" = "True" Then
Log "27|" & "True"
#ElseIf (Empty = 0) & "" = "False" Then
Log "27|" & "False"
#Else
Log "27|?"
#End If
#If (Empty = UNDEF2) & "" = "True" Then
Log "28|" & "True"
#ElseIf (Empty = UNDEF2) & "" = "False" Then
Log "28|" & "False"
#Else
Log "28|?"
#End If
#If ("&H10" + 0) & "" = "16" Then
Log "29|" & "16"
#Else
Log "29|?"
#End If
#If (CDbl("&HFFFF")) & "" = "65535" Then
Log "30|" & "65535"
#ElseIf (CDbl("&HFFFF")) & "" = "-1" Then
Log "30|" & "-1"
#Else
Log "30|?"
#End If
#If (CDbl("&H8000")) & "" = "32768" Then
Log "31|" & "32768"
#Else
Log "31|?"
#End If
#If (CSng("&HFFFF")) & "" = "65535" Then
Log "32|" & "65535"
#Else
Log "32|?"
#End If
#If (CByte("&HFF")) & "" = "255" Then
Log "33|" & "255"
#Else
Log "33|?"
#End If
#If (CCur("&HFFFF")) & "" = "65535" Then
Log "34|" & "65535"
#Else
Log "34|?"
#End If
#If (0.000001) & "" = "0,000001" Then
Log "35|" & "0,000001"
#ElseIf (0.000001) & "" = "1E-06" Then
Log "35|" & "1E-06"
#Else
Log "35|?"
#End If
#If (0.0000001) & "" = "0,0000001" Then
Log "36|" & "0,0000001"
#ElseIf (0.0000001) & "" = "1E-07" Then
Log "36|" & "1E-07"
#Else
Log "36|?"
#End If
#If (1E-15) & "" = "0,000000000000001" Then
Log "37|" & "0,000000000000001"
#ElseIf (1E-15) & "" = "1E-15" Then
Log "37|" & "1E-15"
#Else
Log "37|?"
#End If
#If (1E-16) & "" = "1E-16" Then
Log "38|" & "1E-16"
#Else
Log "38|?"
#End If
#If (1.23E-14) & "" = "1,23E-14" Then
Log "39|" & "1,23E-14"
#ElseIf (1.23E-14) & "" = "0,0000000000000123" Then
Log "39|" & "0,0000000000000123"
#Else
Log "39|?"
#End If
#If (0.1234567890123456) & "" = "0,123456789012346" Then
Log "40|" & "0,123456789012346"
#Else
Log "40|?"
#End If
#If (-0.000015) & "" = "-0,000015" Then
Log "41|" & "-0,000015"
#Else
Log "41|?"
#End If
#If (CSng(0.000001)) & "" = "0,000001" Then
Log "42|" & "0,000001"
#ElseIf (CSng(0.000001)) & "" = "1E-06" Then
Log "42|" & "1E-06"
#Else
Log "42|?"
#End If
#If (CSng(1.5E-07)) & "" = "1,5E-07" Then
Log "43|" & "1,5E-07"
#Else
Log "43|?"
#End If
#If (CSng(0.1234567)) & "" = "0,1234567" Then
Log "44|" & "0,1234567"
#Else
Log "44|?"
#End If
#If (123456789012345.6) & "" = "123456789012346" Then
Log "45|" & "123456789012346"
#Else
Log "45|?"
#End If
#If (1.5 * 3) & "" = "4,5" Then
Log "46|" & "4,5"
#Else
Log "46|?"
#End If
#Const CVA = CVar(1.5)
#If (CVA * 2) & "" = "3" Then
Log "47|" & "3"
#Else
Log "47|?"
#End If
#If (Len(CVA)) & "" = "3" Then
Log "48|" & "3"
#ElseIf (Len(CVA)) & "" = "8" Then
Log "48|" & "8"
#Else
Log "48|?"
#End If
#If (Len(BT)) & "" = "4" Then
Log "49|" & "4"
#ElseIf (Len(BT)) & "" = "2" Then
Log "49|" & "2"
#Else
Log "49|?"
#End If
#If (SA & N5) & "" = "a5" Then
Log "50|" & "a5"
#Else
Log "50|?"
#End If
#If (N5 + "1") & "" = "6" Then
Log "51|" & "6"
#ElseIf (N5 + "1") & "" = "51" Then
Log "51|" & "51"
#Else
Log "51|?"
#End If
#If (N5 & SA) & "" = "5a" Then
Log "52|" & "5a"
#Else
Log "52|?"
#End If
#If (UNDEF2 + "1") & "" = "1" Then
Log "53|" & "1"
#ElseIf (UNDEF2 + "1") & "" = "01" Then
Log "53|" & "01"
#Else
Log "53|?"
#End If
#If (UNDEF2 & 1) & "" = "01" Then
Log "54|" & "01"
#Else
Log "54|?"
#End If
#If (CStr(UNDEF2)) & "" = "0" Then
Log "55|" & "0"
#Else
Log "55|?"
#End If
#If (CBool(UNDEF2)) & "" = "False" Then
Log "56|" & "False"
#Else
Log "56|?"
#End If
#If UNDEF2 Then
Log "57|T"
#Else
Log "57|F"
#End If
#If N5 Then
Log "58|T"
#Else
Log "58|F"
#End If
#If SA = "A" Then
Log "59|T"
#Else
Log "59|F"
#End If
#If Win32 = True Then
Log "60|T"
#Else
Log "60|F"
#End If
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
