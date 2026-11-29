Attribute VB_Name = "Mod1"
Option Explicit
' t_namevar (fafalone, Discord 29/11/2026): a parameter called Name (Name.pid = pid) beside the Name statement
Public Type GUIDT
    Data1 As Long
    Data2 As Integer
    Data3 As Integer
    Data4(7) As Byte
End Type
Public Type PROPERTYKEY
    fmtid As GUIDT
    pid As Long
End Type
Public Type Holder
    OldP As String
    NewP As String
End Type

Public Sub DEFINE_PROPERTYKEY(Name As PROPERTYKEY, L As Long, w1 As Integer, w2 As Integer, B0 As Byte, b1 As Byte, b2 As Byte, B3 As Byte, b4 As Byte, b5 As Byte, b6 As Byte, b7 As Byte, pid As Long)
  With Name.fmtid
    .Data1 = L: .Data2 = w1: .Data3 = w2: .Data4(0) = B0: .Data4(1) = b1: .Data4(2) = b2: .Data4(3) = B3: .Data4(4) = b4: .Data4(5) = b5: .Data4(6) = b6: .Data4(7) = b7
  End With
  Name.pid = pid
End Sub

Sub Main()
    Dim k As PROPERTYKEY, f As Integer, h As Holder, p As String
    DEFINE_PROPERTYKEY k, &HF29F85E0, &H4FF9, &H1068, &HAB, &H91, &H8, &H0, &H2B, &H27, &HB3, &HD9, 2
    p = App.Path & "\"
    f = FreeFile
    Open p & "a.tmp" For Output As #f
    Close #f
    h.OldP = p & "a.tmp": h.NewP = p & "b.tmp"
    Name h.OldP As h.NewP
    Name p & "b.tmp" As p & "c.tmp"
    f = FreeFile
    Open p & "out.txt" For Output As #f
    Print #f, Hex$(k.fmtid.Data1), Hex$(k.fmtid.Data2), Hex$(k.fmtid.Data4(7)), k.pid, Dir$(p & "c.tmp")
    Close #f
    Kill p & "c.tmp"
End Sub
