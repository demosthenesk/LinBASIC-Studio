Attribute VB_Name = "ModMain"
Option Explicit
Sub Main()
#If (UNDEF1 & "") & "" = "0" Then
Log "0|" & "0"
#ElseIf (UNDEF1 & "") & "" = "Empty" Then
Log "0|" & "Empty"
#ElseIf (UNDEF1 & "") & "" = "False" Then
Log "0|" & "False"
#Else
Log "0|?"
#End If
#If (Win32 & "") & "" = "1" Then
Log "1|" & "1"
#ElseIf (Win32 & "") & "" = "-1" Then
Log "1|" & "-1"
#ElseIf (Win32 & "") & "" = "True" Then
Log "1|" & "True"
#ElseIf (Win32 & "") & "" = "0" Then
Log "1|" & "0"
#Else
Log "1|?"
#End If
#If (Win16 & "") & "" = "0" Then
Log "2|" & "0"
#ElseIf (Win16 & "") & "" = "False" Then
Log "2|" & "False"
#Else
Log "2|?"
#End If
#If (VBA7 & "") & "" = "0" Then
Log "3|" & "0"
#Else
Log "3|?"
#End If
#If (Win64 & "") & "" = "0" Then
Log "4|" & "0"
#Else
Log "4|?"
#End If
#If (Len(UNDEF1)) & "" = "1" Then
Log "5|" & "1"
#ElseIf (Len(UNDEF1)) & "" = "0" Then
Log "5|" & "0"
#ElseIf (Len(UNDEF1)) & "" = "2" Then
Log "5|" & "2"
#Else
Log "5|?"
#End If
#If (LenB(UNDEF1)) & "" = "2" Then
Log "6|" & "2"
#ElseIf (LenB(UNDEF1)) & "" = "0" Then
Log "6|" & "0"
#ElseIf (LenB(UNDEF1)) & "" = "4" Then
Log "6|" & "4"
#Else
Log "6|?"
#End If
#If (CLng("&HFFFF")) & "" = "65535" Then
Log "7|" & "65535"
#ElseIf (CLng("&HFFFF")) & "" = "-1" Then
Log "7|" & "-1"
#Else
Log "7|?"
#End If
#If (CInt("&HFFFF")) & "" = "-1" Then
Log "8|" & "-1"
#Else
Log "8|?"
#End If
#If (CLng("&H8000")) & "" = "32768" Then
Log "9|" & "32768"
#ElseIf (CLng("&H8000")) & "" = "-32768" Then
Log "9|" & "-32768"
#Else
Log "9|?"
#End If
#If (CLng("&HFFFFFFFF")) & "" = "-1" Then
Log "10|" & "-1"
#Else
Log "10|?"
#End If
#If (Q3) & "" = "0" Then
Log "11|" & "0"
#ElseIf (Q3) & "" = "" Then
Log "11|" & ""
#Else
Log "11|?"
#End If
#Const Q3 = 7
#If (UNDEF1 = 0) & "" = "True" Then
Log "12|" & "True"
#Else
Log "12|?"
#End If
#If (UNDEF1 = "") & "" = "False" Then
Log "13|" & "False"
#Else
Log "13|?"
#End If
#If (UNDEF1 = "0") & "" = "True" Then
Log "14|" & "True"
#ElseIf (UNDEF1 = "0") & "" = "False" Then
Log "14|" & "False"
#Else
Log "14|?"
#End If
#If (UNDEF1 + 1) & "" = "1" Then
Log "15|" & "1"
#Else
Log "15|?"
#End If
#If (UNDEF1 & UNDEF1) & "" = "00" Then
Log "16|" & "00"
#Else
Log "16|?"
#End If
#If (Len(Win32)) & "" = "1" Then
Log "17|" & "1"
#ElseIf (Len(Win32)) & "" = "2" Then
Log "17|" & "2"
#ElseIf (Len(Win32)) & "" = "4" Then
Log "17|" & "4"
#Else
Log "17|?"
#End If
#Const S10 = "10"
#If (S10 = 10) & "" = "True" Then
Log "18|" & "True"
#ElseIf (S10 = 10) & "" = "False" Then
Log "18|" & "False"
#Else
Log "18|?"
#End If
#If (S10 = CVar(10)) & "" = "False" Then
Log "19|" & "False"
#ElseIf (S10 = CVar(10)) & "" = "True" Then
Log "19|" & "True"
#Else
Log "19|?"
#End If
#If ("10" = CVar(10)) & "" = "True" Then
Log "20|" & "True"
#ElseIf ("10" = CVar(10)) & "" = "False" Then
Log "20|" & "False"
#Else
Log "20|?"
#End If
#If (CVar("10") = 10) & "" = "True" Then
Log "21|" & "True"
#ElseIf (CVar("10") = 10) & "" = "False" Then
Log "21|" & "False"
#Else
Log "21|?"
#End If
#If (S10 & 1) & "" = "101" Then
Log "22|" & "101"
#Else
Log "22|?"
#End If
#If (S10 + 1) & "" = "11" Then
Log "23|" & "11"
#ElseIf (S10 + 1) & "" = "101" Then
Log "23|" & "101"
#Else
Log "23|?"
#End If
#If ("10" + 1) & "" = "11" Then
Log "24|" & "11"
#Else
Log "24|?"
#End If
#If (CVar("10") + 1) & "" = "11" Then
Log "25|" & "11"
#Else
Log "25|?"
#End If
#Const N5 = 5
#If (N5 & "") & "" = "5" Then
Log "26|" & "5"
#Else
Log "26|?"
#End If
#If (N5 = "5") & "" = "True" Then
Log "27|" & "True"
#ElseIf (N5 = "5") & "" = "False" Then
Log "27|" & "False"
#Else
Log "27|?"
#End If
#If (N5 = "5,0") & "" = "False" Then
Log "28|" & "False"
#ElseIf (N5 = "5,0") & "" = "True" Then
Log "28|" & "True"
#Else
Log "28|?"
#End If
#If ("B" > "a") & "" = "True" Then
Log "29|" & "True"
#ElseIf ("B" > "a") & "" = "False" Then
Log "29|" & "False"
#Else
Log "29|?"
#End If
#If ("b" > "A") & "" = "True" Then
Log "30|" & "True"
#ElseIf ("b" > "A") & "" = "False" Then
Log "30|" & "False"
#Else
Log "30|?"
#End If
#If ("ב" = "ֱ") & "" = "True" Then
Log "31|" & "True"
#ElseIf ("ב" = "ֱ") & "" = "False" Then
Log "31|" & "False"
#Else
Log "31|?"
#End If
#If ("ab" < "aC") & "" = "True" Then
Log "32|" & "True"
#ElseIf ("ab" < "aC") & "" = "False" Then
Log "32|" & "False"
#Else
Log "32|?"
#End If
#If ("[" < "a") & "" = "True" Then
Log "33|" & "True"
#ElseIf ("[" < "a") & "" = "False" Then
Log "33|" & "False"
#Else
Log "33|?"
#End If
#If ("_" < "a") & "" = "True" Then
Log "34|" & "True"
#ElseIf ("_" < "a") & "" = "False" Then
Log "34|" & "False"
#Else
Log "34|?"
#End If
#If ("a" Like "[A-C]") & "" = "True" Then
Log "35|" & "True"
#ElseIf ("a" Like "[A-C]") & "" = "False" Then
Log "35|" & "False"
#Else
Log "35|?"
#End If
#If ("B" Like "[a-c]") & "" = "True" Then
Log "36|" & "True"
#ElseIf ("B" Like "[a-c]") & "" = "False" Then
Log "36|" & "False"
#Else
Log "36|?"
#End If
#If (0.000001) & "" = "0,000001" Then
Log "37|" & "0,000001"
#ElseIf (0.000001) & "" = "1E-06" Then
Log "37|" & "1E-06"
#Else
Log "37|?"
#End If
#If (0.0000001) & "" = "0,0000001" Then
Log "38|" & "0,0000001"
#ElseIf (0.0000001) & "" = "1E-07" Then
Log "38|" & "1E-07"
#Else
Log "38|?"
#End If
#If (1.5E-05) & "" = "0,000015" Then
Log "39|" & "0,000015"
#Else
Log "39|?"
#End If
#If (1.5E-06) & "" = "0,0000015" Then
Log "40|" & "0,0000015"
#Else
Log "40|?"
#End If
#If (1.5E-07) & "" = "0,00000015" Then
Log "41|" & "0,00000015"
#Else
Log "41|?"
#End If
#If (0.000123456789012345) & "" = "1,23456789012345E-04" Then
Log "42|" & "1,23456789012345E-04"
#Else
Log "42|?"
#End If
#If (1E+15) & "" = "1E+15" Then
Log "43|" & "1E+15"
#ElseIf (1E+15) & "" = "1000000000000000" Then
Log "43|" & "1000000000000000"
#Else
Log "43|?"
#End If
#If (999999999999999) & "" = "999999999999999" Then
Log "44|" & "999999999999999"
#ElseIf (999999999999999) & "" = "9,99999999999999E+14" Then
Log "44|" & "9,99999999999999E+14"
#Else
Log "44|?"
#End If
#If (1234567890123456) & "" = "1,23456789012346E+15" Then
Log "45|" & "1,23456789012346E+15"
#Else
Log "45|?"
#End If
#If (CSng(1E-05)) & "" = "0,00001" Then
Log "46|" & "0,00001"
#Else
Log "46|?"
#End If
#If (CSng(1E+07)) & "" = "1E+07" Then
Log "47|" & "1E+07"
#ElseIf (CSng(1E+07)) & "" = "10000000" Then
Log "47|" & "10000000"
#Else
Log "47|?"
#End If
#If (CSng(12345678)) & "" = "1,234568E+07" Then
Log "48|" & "1,234568E+07"
#Else
Log "48|?"
#End If
#If (CSng(1234567)) & "" = "1234567" Then
Log "49|" & "1234567"
#Else
Log "49|?"
#End If
#If (CCur(1E+14)) & "" = "100000000000000" Then
Log "50|" & "100000000000000"
#ElseIf (CCur(1E+14)) & "" = "1E+14" Then
Log "50|" & "1E+14"
#Else
Log "50|?"
#End If
#If (CDate(-1)) & "" = "29/12/1899" Then
Log "51|" & "29/12/1899"
#Else
Log "51|?"
#End If
#If (CDate(-1.5)) & "" = "29/12/1899 12:00:00 לל" Then
Log "52|" & "29/12/1899 12:00:00 לל"
#Else
Log "52|?"
#End If
#If (CDate(0.5)) & "" = "12:00:00 לל" Then
Log "53|" & "12:00:00 לל"
#Else
Log "53|?"
#End If
#If (CDate(36526)) & "" = "1/1/2000" Then
Log "54|" & "1/1/2000"
#Else
Log "54|?"
#End If
#If (CDate("1/1/2000 10:00")) & "" = "1/1/2000 10:00:00 נל" Then
Log "55|" & "1/1/2000 10:00:00 נל"
#Else
Log "55|?"
#End If
#If (CDate("31/12/2000")) & "" = "31/12/2000" Then
Log "56|" & "31/12/2000"
#ElseIf (CDate("31/12/2000")) & "" = "12/31/2000" Then
Log "56|" & "12/31/2000"
#Else
Log "56|?"
#End If
#If 0 Then
#Const Q4 = 9
#Else
#Const Q5 = 8
#End If
#If (Q4) & "" = "9" Then
Log "57|" & "9"
#Else
Log "57|?"
#End If
#If (Q5) & "" = "8" Then
Log "58|" & "8"
#Else
Log "58|?"
#End If
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
