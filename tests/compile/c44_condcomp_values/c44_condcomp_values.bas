Attribute VB_Name = "ModMain"
Option Explicit
Sub Main()
#If (CLng(ASYNCSOCKET_CAPTURE_TRAFFIC)) & "" = "0" Then
Log "0|" & "0"
#ElseIf (CLng(ASYNCSOCKET_CAPTURE_TRAFFIC)) & "" = "" Then
Log "0|" & ""
#Else
Log "0|?"
#End If
#If (1/3) & "" = "0,333333333333333" Then
Log "1|" & "0,333333333333333"
#ElseIf (1/3) & "" = "0,3333333" Then
Log "1|" & "0,3333333"
#Else
Log "1|?"
#End If
#If (CSng(1)/3) & "" = "0,3333333" Then
Log "2|" & "0,3333333"
#ElseIf (CSng(1)/3) & "" = "0,333333333333333" Then
Log "2|" & "0,333333333333333"
#Else
Log "2|?"
#End If
#If (CInt(3)/2) & "" = "1,5" Then
Log "3|" & "1,5"
#ElseIf (CInt(3)/2) & "" = "1" Then
Log "3|" & "1"
#Else
Log "3|?"
#End If
#If (CSng(1.1)) & "" = "1,1" Then
Log "4|" & "1,1"
#ElseIf (CSng(1.1)) & "" = "1,1000000238418579" Then
Log "4|" & "1,1000000238418579"
#Else
Log "4|?"
#End If
#If (CDbl(CSng(1.1))) & "" = "1,10000002384186" Then
Log "5|" & "1,10000002384186"
#ElseIf (CDbl(CSng(1.1))) & "" = "1,1" Then
Log "5|" & "1,1"
#Else
Log "5|?"
#End If
#If (1E+15) & "" = "1E+15" Then
Log "6|" & "1E+15"
#ElseIf (1E+15) & "" = "1000000000000000" Then
Log "6|" & "1000000000000000"
#Else
Log "6|?"
#End If
#If (1E+14) & "" = "100000000000000" Then
Log "7|" & "100000000000000"
#Else
Log "7|?"
#End If
#If (0.00001) & "" = "0,00001" Then
Log "8|" & "0,00001"
#Else
Log "8|?"
#End If
#If (0.0001) & "" = "0,0001" Then
Log "9|" & "0,0001"
#ElseIf (0.0001) & "" = "1E-04" Then
Log "9|" & "1E-04"
#Else
Log "9|?"
#End If
#If (123456789012345678) & "" = "1,23456789012346E+17" Then
Log "10|" & "1,23456789012346E+17"
#Else
Log "10|?"
#End If
#If (CCur(1.23456)) & "" = "1,2346" Then
Log "11|" & "1,2346"
#ElseIf (CCur(1.23456)) & "" = "1,2345" Then
Log "11|" & "1,2345"
#Else
Log "11|?"
#End If
#If (CCur(2.5)) & "" = "2,5" Then
Log "12|" & "2,5"
#Else
Log "12|?"
#End If
#If (7.5 \ 2) & "" = "4" Then
Log "13|" & "4"
#ElseIf (7.5 \ 2) & "" = "3" Then
Log "13|" & "3"
#Else
Log "13|?"
#End If
#If (6.5 \ 2) & "" = "3" Then
Log "14|" & "3"
#ElseIf (6.5 \ 2) & "" = "4" Then
Log "14|" & "4"
#Else
Log "14|?"
#End If
#If (-7 \ 2) & "" = "-3" Then
Log "15|" & "-3"
#ElseIf (-7 \ 2) & "" = "-4" Then
Log "15|" & "-4"
#Else
Log "15|?"
#End If
#If (-5 Mod 3) & "" = "-2" Then
Log "16|" & "-2"
#ElseIf (-5 Mod 3) & "" = "1" Then
Log "16|" & "1"
#Else
Log "16|?"
#End If
#If (5.5 Mod 2) & "" = "0" Then
Log "17|" & "0"
#ElseIf (5.5 Mod 2) & "" = "1,5" Then
Log "17|" & "1,5"
#Else
Log "17|?"
#End If
#If (CInt(2.5)) & "" = "2" Then
Log "18|" & "2"
#ElseIf (CInt(2.5)) & "" = "3" Then
Log "18|" & "3"
#Else
Log "18|?"
#End If
#If (CInt(3.5)) & "" = "4" Then
Log "19|" & "4"
#ElseIf (CInt(3.5)) & "" = "3" Then
Log "19|" & "3"
#Else
Log "19|?"
#End If
#If (CLng(-2.5)) & "" = "-2" Then
Log "20|" & "-2"
#ElseIf (CLng(-2.5)) & "" = "-3" Then
Log "20|" & "-3"
#Else
Log "20|?"
#End If
#If (CByte(2.5)) & "" = "2" Then
Log "21|" & "2"
#ElseIf (CByte(2.5)) & "" = "3" Then
Log "21|" & "3"
#Else
Log "21|?"
#End If
#If (Int(-2.5)) & "" = "-3" Then
Log "22|" & "-3"
#ElseIf (Int(-2.5)) & "" = "-2" Then
Log "22|" & "-2"
#Else
Log "22|?"
#End If
#If (Fix(-2.5)) & "" = "-2" Then
Log "23|" & "-2"
#ElseIf (Fix(-2.5)) & "" = "-3" Then
Log "23|" & "-3"
#Else
Log "23|?"
#End If
#If (Sgn(-0.1)) & "" = "-1" Then
Log "24|" & "-1"
#Else
Log "24|?"
#End If
#If (2 ^ -1) & "" = "0,5" Then
Log "25|" & "0,5"
#Else
Log "25|?"
#End If
#If (2 ^ 3 ^ 2) & "" = "64" Then
Log "26|" & "64"
#ElseIf (2 ^ 3 ^ 2) & "" = "512" Then
Log "26|" & "512"
#Else
Log "26|?"
#End If
#If (-2 ^ 2) & "" = "-4" Then
Log "27|" & "-4"
#ElseIf (-2 ^ 2) & "" = "4" Then
Log "27|" & "4"
#Else
Log "27|?"
#End If
#If (&HFFFF) & "" = "-1" Then
Log "28|" & "-1"
#ElseIf (&HFFFF) & "" = "65535" Then
Log "28|" & "65535"
#Else
Log "28|?"
#End If
#If (&H8000) & "" = "-32768" Then
Log "29|" & "-32768"
#ElseIf (&H8000) & "" = "32768" Then
Log "29|" & "32768"
#Else
Log "29|?"
#End If
#If (&O177777) & "" = "-1" Then
Log "30|" & "-1"
#ElseIf (&O177777) & "" = "65535" Then
Log "30|" & "65535"
#Else
Log "30|?"
#End If
#If (&H10000) & "" = "65536" Then
Log "31|" & "65536"
#Else
Log "31|?"
#End If
#If (&HFFFFFFFF) & "" = "-1" Then
Log "32|" & "-1"
#ElseIf (&HFFFFFFFF) & "" = "4294967295" Then
Log "32|" & "4294967295"
#Else
Log "32|?"
#End If
#If ("1" + 1) & "" = "2" Then
Log "33|" & "2"
#ElseIf ("1" + 1) & "" = "11" Then
Log "33|" & "11"
#Else
Log "33|?"
#End If
#If ("1" + "1") & "" = "11" Then
Log "34|" & "11"
#ElseIf ("1" + "1") & "" = "2" Then
Log "34|" & "2"
#Else
Log "34|?"
#End If
#If ("1,5" + 1) & "" = "2,5" Then
Log "35|" & "2,5"
#ElseIf ("1,5" + 1) & "" = "16" Then
Log "35|" & "16"
#Else
Log "35|?"
#End If
#If ("1.5" + 1) & "" = "16" Then
Log "36|" & "16"
#ElseIf ("1.5" + 1) & "" = "2,5" Then
Log "36|" & "2,5"
#Else
Log "36|?"
#End If
#If (1 & 2) & "" = "12" Then
Log "37|" & "12"
#Else
Log "37|?"
#End If
#If (True + True) & "" = "-2" Then
Log "38|" & "-2"
#ElseIf (True + True) & "" = "2" Then
Log "38|" & "2"
#Else
Log "38|?"
#End If
#If (True & "") & "" = "True" Then
Log "39|" & "True"
#ElseIf (True & "") & "" = "-1" Then
Log "39|" & "-1"
#Else
Log "39|?"
#End If
#If (Not 0) & "" = "-1" Then
Log "40|" & "-1"
#ElseIf (Not 0) & "" = "True" Then
Log "40|" & "True"
#Else
Log "40|?"
#End If
#If (Not True) & "" = "False" Then
Log "41|" & "False"
#ElseIf (Not True) & "" = "0" Then
Log "41|" & "0"
#Else
Log "41|?"
#End If
#If (Not 1) & "" = "-2" Then
Log "42|" & "-2"
#Else
Log "42|?"
#End If
#If (1 And 3) & "" = "1" Then
Log "43|" & "1"
#Else
Log "43|?"
#End If
#If (True And 1) & "" = "1" Then
Log "44|" & "1"
#ElseIf (True And 1) & "" = "True" Then
Log "44|" & "True"
#Else
Log "44|?"
#End If
#If (True Or False) & "" = "True" Then
Log "45|" & "True"
#ElseIf (True Or False) & "" = "-1" Then
Log "45|" & "-1"
#Else
Log "45|?"
#End If
#If (1 = 1) & "" = "True" Then
Log "46|" & "True"
#ElseIf (1 = 1) & "" = "-1" Then
Log "46|" & "-1"
#Else
Log "46|?"
#End If
#If ("a" = "A") & "" = "True" Then
Log "47|" & "True"
#Else
Log "47|?"
#End If
#If ("a" < "b") & "" = "True" Then
Log "48|" & "True"
#ElseIf ("a" < "b") & "" = "False" Then
Log "48|" & "False"
#Else
Log "48|?"
#End If
#If ("10" = 10) & "" = "True" Then
Log "49|" & "True"
#ElseIf ("10" = 10) & "" = "False" Then
Log "49|" & "False"
#Else
Log "49|?"
#End If
#If (UNDEF1 = 0) & "" = "True" Then
Log "50|" & "True"
#ElseIf (UNDEF1 = 0) & "" = "False" Then
Log "50|" & "False"
#Else
Log "50|?"
#End If
#If (UNDEF1 = "") & "" = "False" Then
Log "51|" & "False"
#Else
Log "51|?"
#End If
#If ("10" > "9") & "" = "False" Then
Log "52|" & "False"
#ElseIf ("10" > "9") & "" = "True" Then
Log "52|" & "True"
#Else
Log "52|?"
#End If
#If (10 > "9") & "" = "True" Then
Log "53|" & "True"
#ElseIf (10 > "9") & "" = "False" Then
Log "53|" & "False"
#Else
Log "53|?"
#End If
#If ("abc" Like "a*") & "" = "True" Then
Log "54|" & "True"
#Else
Log "54|?"
#End If
#If ("aBc" Like "A*") & "" = "True" Then
Log "55|" & "True"
#Else
Log "55|?"
#End If
#If ("a1" Like "a#") & "" = "True" Then
Log "56|" & "True"
#Else
Log "56|?"
#End If
#If ("b" Like "[a-c]") & "" = "True" Then
Log "57|" & "True"
#Else
Log "57|?"
#End If
#If ("x" Like "[!a-c]") & "" = "True" Then
Log "58|" & "True"
#Else
Log "58|?"
#End If
#If (CBool("True")) & "" = "True" Then
Log "59|" & "True"
#Else
Log "59|?"
#End If
#If (CBool("1")) & "" = "True" Then
Log "60|" & "True"
#ElseIf (CBool("1")) & "" = "False" Then
Log "60|" & "False"
#Else
Log "60|?"
#End If
#If (CStr(1.5)) & "" = "1,5" Then
Log "61|" & "1,5"
#ElseIf (CStr(1.5)) & "" = "1.5" Then
Log "61|" & "1.5"
#Else
Log "61|?"
#End If
#If (CStr(CSng(0.1))) & "" = "0,1" Then
Log "62|" & "0,1"
#ElseIf (CStr(CSng(0.1))) & "" = "0,100000001490116" Then
Log "62|" & "0,100000001490116"
#Else
Log "62|?"
#End If
#If (CDate(1)) & "" = "31/12/1899" Then
Log "63|" & "31/12/1899"
#ElseIf (CDate(1)) & "" = "12/31/1899" Then
Log "63|" & "12/31/1899"
#ElseIf (CDate(1)) & "" = "31/12/1899 12:00:00 ðì" Then
Log "63|" & "31/12/1899 12:00:00 ðì"
#Else
Log "63|?"
#End If
#If (CDate(1.5)) & "" = "31/12/1899 12:00:00 ìì" Then
Log "64|" & "31/12/1899 12:00:00 ìì"
#ElseIf (CDate(1.5)) & "" = "31/12/1899 12:00:00 ÌÌ" Then
Log "64|" & "31/12/1899 12:00:00 ÌÌ"
#ElseIf (CDate(1.5)) & "" = "12/31/1899 12:00:00 PM" Then
Log "64|" & "12/31/1899 12:00:00 PM"
#Else
Log "64|?"
#End If
#If (CDate(0)) & "" = "12:00:00 ðì" Then
Log "65|" & "12:00:00 ðì"
#ElseIf (CDate(0)) & "" = "0:00:00" Then
Log "65|" & "0:00:00"
#ElseIf (CDate(0)) & "" = "00:00:00" Then
Log "65|" & "00:00:00"
#ElseIf (CDate(0)) & "" = "12:00:00 AM" Then
Log "65|" & "12:00:00 AM"
#Else
Log "65|?"
#End If
#If (CDate("13:30")) & "" = "1:30:00 ìì" Then
Log "66|" & "1:30:00 ìì"
#ElseIf (CDate("13:30")) & "" = "13:30:00" Then
Log "66|" & "13:30:00"
#Else
Log "66|?"
#End If
#If (CDate("1/2/2000")) & "" = "1/2/2000" Then
Log "67|" & "1/2/2000"
#ElseIf (CDate("1/2/2000")) & "" = "2/1/2000" Then
Log "67|" & "2/1/2000"
#Else
Log "67|?"
#End If
#If (CDate(2.25)) & "" = "1/1/1900 6:00:00 ðì" Then
Log "68|" & "1/1/1900 6:00:00 ðì"
#ElseIf (CDate(2.25)) & "" = "1/1/1900 6:00:00 AM" Then
Log "68|" & "1/1/1900 6:00:00 AM"
#Else
Log "68|?"
#End If
#If (Len(CStr(12))) & "" = "2" Then
Log "69|" & "2"
#Else
Log "69|?"
#End If
#If (Null & "x") & "" = "x" Then
Log "70|" & "x"
#Else
Log "70|?"
#End If
#If (Empty + 1) & "" = "1" Then
Log "71|" & "1"
#Else
Log "71|?"
#End If
#If (Empty & "") & "" = "" Then
Log "72|" & ""
#ElseIf (Empty & "") & "" = "0" Then
Log "72|" & "0"
#Else
Log "72|?"
#End If
#If (3 * 1.5) & "" = "4,5" Then
Log "73|" & "4,5"
#Else
Log "73|?"
#End If
#If (CByte(200) + CByte(55)) & "" = "255" Then
Log "74|" & "255"
#Else
Log "74|?"
#End If
#If (-CByte(5)) & "" = "-5" Then
Log "75|" & "-5"
#Else
Log "75|?"
#End If
#If (100000) & "" = "100000" Then
Log "76|" & "100000"
#Else
Log "76|?"
#End If
#If (2147483648) & "" = "2147483648" Then
Log "77|" & "2147483648"
#ElseIf (2147483648) & "" = "2,147483648E+09" Then
Log "77|" & "2,147483648E+09"
#Else
Log "77|?"
#End If
#If (1.5@ * 2) & "" = "3" Then
Log "78|" & "3"
#Else
Log "78|?"
#End If
#If (CCur(1) / 3) & "" = "0,333333333333333" Then
Log "79|" & "0,333333333333333"
#ElseIf (CCur(1) / 3) & "" = "0,3333" Then
Log "79|" & "0,3333"
#Else
Log "79|?"
#End If
#If (CCur(1) + 0.5) & "" = "1,5" Then
Log "80|" & "1,5"
#Else
Log "80|?"
#End If
#If (CCur(1) * CSng(1.5)) & "" = "1,5" Then
Log "81|" & "1,5"
#Else
Log "81|?"
#End If
#If (Abs(CCur(-1.5))) & "" = "1,5" Then
Log "82|" & "1,5"
#Else
Log "82|?"
#End If
#If (UNDEF1 & "") & "" = "0" Then
Log "83|" & "0"
#Else
Log "83|?"
#End If
#If (Win32 & "") & "" = "1" Then
Log "84|" & "1"
#ElseIf (Win32 & "") & "" = "-1" Then
Log "84|" & "-1"
#Else
Log "84|?"
#End If
#If (Win16 & "") & "" = "0" Then
Log "85|" & "0"
#Else
Log "85|?"
#End If
#If (VBA7 & "") & "" = "0" Then
Log "86|" & "0"
#Else
Log "86|?"
#End If
#If (Win64 & "") & "" = "0" Then
Log "87|" & "0"
#Else
Log "87|?"
#End If
#If (1 Imp 0) & "" = "-2" Then
Log "88|" & "-2"
#Else
Log "88|?"
#End If
#If (1 Eqv 1) & "" = "-1" Then
Log "89|" & "-1"
#Else
Log "89|?"
#End If
#If (3 Xor 5) & "" = "6" Then
Log "90|" & "6"
#Else
Log "90|?"
#End If
#If (CByte(3) And CByte(5)) & "" = "1" Then
Log "91|" & "1"
#Else
Log "91|?"
#End If
#If (Not CByte(5)) & "" = "250" Then
Log "92|" & "250"
#Else
Log "92|?"
#End If
#If (CDbl("1,5")) & "" = "1,5" Then
Log "93|" & "1,5"
#ElseIf (CDbl("1,5")) & "" = "15" Then
Log "93|" & "15"
#Else
Log "93|?"
#End If
#If (CDbl("1.234,5")) & "" = "1234,5" Then
Log "94|" & "1234,5"
#ElseIf (CDbl("1.234,5")) & "" = "1,2345" Then
Log "94|" & "1,2345"
#Else
Log "94|?"
#End If
#If (CLng("&HFFFF")) & "" = "65535" Then
Log "95|" & "65535"
#ElseIf (CLng("&HFFFF")) & "" = "-1" Then
Log "95|" & "-1"
#Else
Log "95|?"
#End If
#If (CInt("&H7FFF")) & "" = "32767" Then
Log "96|" & "32767"
#Else
Log "96|?"
#End If
#If (CStr(1E+20)) & "" = "1E+20" Then
Log "97|" & "1E+20"
#ElseIf (CStr(1E+20)) & "" = "100000000000000000000" Then
Log "97|" & "100000000000000000000"
#Else
Log "97|?"
#End If
#If (CStr(-0.5)) & "" = "-0,5" Then
Log "98|" & "-0,5"
#Else
Log "98|?"
#End If
#If (CSng(1) / CSng(3)) & "" = "0,3333333" Then
Log "99|" & "0,3333333"
#ElseIf (CSng(1) / CSng(3)) & "" = "0,333333333333333" Then
Log "99|" & "0,333333333333333"
#Else
Log "99|?"
#End If
#If (CInt(1) / CSng(3)) & "" = "0,3333333" Then
Log "100|" & "0,3333333"
#ElseIf (CInt(1) / CSng(3)) & "" = "0,333333333333333" Then
Log "100|" & "0,333333333333333"
#Else
Log "100|?"
#End If
#If (CLng(1) / CSng(3)) & "" = "0,333333333333333" Then
Log "101|" & "0,333333333333333"
#ElseIf (CLng(1) / CSng(3)) & "" = "0,3333333" Then
Log "101|" & "0,3333333"
#Else
Log "101|?"
#End If
#If (CByte(1) / CByte(3)) & "" = "0,333333333333333" Then
Log "102|" & "0,333333333333333"
#ElseIf (CByte(1) / CByte(3)) & "" = "0,3333333" Then
Log "102|" & "0,3333333"
#Else
Log "102|?"
#End If
#If (0.1 + 0.2) & "" = "0,3" Then
Log "103|" & "0,3"
#Else
Log "103|?"
#End If
#If (1 / 7 * 7) & "" = "1" Then
Log "104|" & "1"
#Else
Log "104|?"
#End If
#If (2 ^ 0.5) & "" = "1,4142135623731" Then
Log "105|" & "1,4142135623731"
#Else
Log "105|?"
#End If
#If (CSng(2) ^ 0.5) & "" = "1,4142135623731" Then
Log "106|" & "1,4142135623731"
#ElseIf (CSng(2) ^ 0.5) & "" = "1,414214" Then
Log "106|" & "1,414214"
#Else
Log "106|?"
#End If
#If (LenB(UNDEF1)) & "" = "2" Then
Log "107|" & "2"
#Else
Log "107|?"
#End If
#Const LA = 5
#If (Len(LA)) & "" = "1" Then
Log "108|" & "1"
#ElseIf (Len(LA)) & "" = "4" Then
Log "108|" & "4"
#ElseIf (Len(LA)) & "" = "2" Then
Log "108|" & "2"
#Else
Log "108|?"
#End If
#Const LB = CLng(5)
#If (Len(LB)) & "" = "1" Then
Log "109|" & "1"
#ElseIf (Len(LB)) & "" = "2" Then
Log "109|" & "2"
#Else
Log "109|?"
#End If
#Const LC = "abc"
#If (Len(LC)) & "" = "3" Then
Log "110|" & "3"
#Else
Log "110|?"
#End If
#If (LenB(LC)) & "" = "6" Then
Log "111|" & "6"
#Else
Log "111|?"
#End If
#Const LD = 1.5
#If (Len(LD)) & "" = "3" Then
Log "112|" & "3"
#ElseIf (Len(LD)) & "" = "8" Then
Log "112|" & "8"
#Else
Log "112|?"
#End If
#Const LE = True
#If (Len(LE)) & "" = "4" Then
Log "113|" & "4"
#ElseIf (Len(LE)) & "" = "2" Then
Log "113|" & "2"
#Else
Log "113|?"
#End If
#If 0 Then
#Const Q1 = 5
#End If
#If (Q1) & "" = "5" Then
Log "114|" & "5"
#Else
Log "114|?"
#End If
#If (Q2) & "" = "0" Then
Log "115|" & "0"
#ElseIf (Q2) & "" = "7" Then
Log "115|" & "7"
#Else
Log "115|?"
#End If
#Const Q2 = 7
#If (Q2) & "" = "7" Then
Log "116|" & "7"
#Else
Log "116|?"
#End If
#If "1" Then
Log "117|T"
#Else
Log "117|F"
#End If
#If "0" Then
Log "118|T"
#Else
Log "118|F"
#End If
#If "True" Then
Log "119|T"
#Else
Log "119|F"
#End If
#If UNDEF1 Then
Log "120|T"
#Else
Log "120|F"
#End If
#If 0.5 Then
Log "121|T"
#Else
Log "121|F"
#End If
#If " 1 " Then
Log "122|T"
#Else
Log "122|F"
#End If
#If "-1" Then
Log "123|T"
#Else
Log "123|F"
#End If
#If CBool("False") Then
Log "124|T"
#Else
Log "124|F"
#End If
#If Win32 Then
Log "125|T"
#Else
Log "125|F"
#End If
#If Win16 Then
Log "126|T"
#Else
Log "126|F"
#End If
#If VBA7 Then
Log "127|T"
#Else
Log "127|F"
#End If
End Sub
Public Sub Log(ByVal s As String)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\out.txt" For Append As #f
    Print #f, s
    Close #f
End Sub
