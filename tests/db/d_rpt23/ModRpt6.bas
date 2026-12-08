Attribute VB_Name = "ModRpt6"
Option Explicit

Private Function MakeDb() As String
    Dim e As Object, db As Object, p As String
    p = App.Path & "\rpt1.mdb"
    If Dir(p) <> "" Then Kill p
    Set e = CreateObject("DAO.DBEngine.36")
    Set db = e.CreateDatabase(p, ";LANGID=0x0409;CP=1252;COUNTRY=0", 64)
    db.Execute "CREATE TABLE Customers (CustID TEXT(5) CONSTRAINT PrimaryKey PRIMARY KEY, Name TEXT(30), Country TEXT(15))"
    db.Execute "INSERT INTO Customers VALUES ('ALFKI', 'Alfreds', 'Germany')"
    db.Execute "INSERT INTO Customers VALUES ('BONAP', 'Bon app', 'France')"
    db.Execute "INSERT INTO Customers VALUES ('BLAUS', 'Blauer See', 'Germany')"
    db.Execute "INSERT INTO Customers VALUES ('NOORD', 'Noord', 'Netherlands')"
    db.Execute "CREATE TABLE Orders (OrderID LONG CONSTRAINT PrimaryKey PRIMARY KEY, CustID TEXT(5), Amount CURRENCY, ODate DATETIME)"
    db.Execute "INSERT INTO Orders VALUES (10, 'ALFKI', 100.5, #2026-01-05#)"
    db.Execute "INSERT INTO Orders VALUES (11, 'ALFKI', 1020, #2026-02-01#)"
    db.Execute "INSERT INTO Orders VALUES (12, 'BONAP', 7.25, #2026-02-03#)"
    db.Execute "INSERT INTO Orders VALUES (13, 'BLAUS', 300, #2026-03-01#)"
    db.Execute "INSERT INTO Orders VALUES (14, 'ALFKI', 1, #2026-03-09#)"
    db.Close
    MakeDb = p
End Function

Private Sub Wait()
    Dim t As Single
    t = Timer
    Do While rptTest.AsyncCount > 0
        DoEvents
        If Timer - t > 60 Then Out "  (timeout)": Exit Do
    Loop
End Sub

Private Sub Step(ByVal n As Integer)
    Out "show " & n
    CloseOut
    gF = FreeFile
    Open App.Path & "\expected\d_rpt23.txt" For Append As #gF
End Sub

Sub Main()
    Dim r As Long
    gF = FreeFile
    Open App.Path & "\expected\d_rpt23.txt" For Output As #gF
    On Error Resume Next
    MakeDb
    Out "makedb " & Err.Number
    Err.Clear
    Out "printer " & Printer.DeviceName
    Step 1
    r = rptTest.PrintReport(False)
    Out "back 1 err " & Err.Number & " " & Err.Description & " r<>0=" & (r <> 0) & " async=" & rptTest.AsyncCount
    Err.Clear
    Wait
    Out "after wait 1 async=" & rptTest.AsyncCount & " pages? Printer.Page=" & Printer.Page
    Step 2
    r = rptTest.PrintReport(True, rptRangeFromTo, 1, 1)
    Out "back 2 err " & Err.Number & " " & Err.Description & " r<>0=" & (r <> 0)
    Err.Clear
    Wait
    Step 3
    r = rptTest.PrintReport(True)
    Out "back 3 err " & Err.Number & " " & Err.Description & " r=" & r
    Err.Clear
    Wait
    Step 4
    r = rptTest.PrintReport(False, rptRangeFromTo, 5, 2)
    Out "back 4 err " & Err.Number & " " & Err.Description & " r<>0=" & (r <> 0)
    Err.Clear
    Wait
    Step 5
    r = rptTest.PrintReport(False, 7)
    Out "back 5 err " & Err.Number & " " & Err.Description
    Err.Clear
    Wait
    Out "end"
    CloseOut
    Unload rptTest
End Sub
