Attribute VB_Name = "ModMain"
Option Explicit
' Phase 24: a user control with objects of a Persistable class as its properties: VB6's designer wrote them into the
' .frm as BeginProperty P {CLSID} (oracle DEV-24/uc1); the CLSID is the compatible component's (CompatibleEXE32)
Public gRun As Boolean

Public Sub L(ByVal s As String)
    If Not gRun Then Exit Sub                   ' (the designer of VB6 runs the control too)
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\expected\f_ps24u.txt" For Append As #f
    Print #f, s
    Close #f
End Sub

Sub Main()
    gRun = True
    L "== run"
    Load Form1
    Dim pb As New PropertyBag, b() As Byte
    pb.WriteProperty "P", Form1.UC11.P
    b = pb.Contents
    L "P len " & (UBound(b) + 1)
    Unload Form1
    L "done"
End Sub
