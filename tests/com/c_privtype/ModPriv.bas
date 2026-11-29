Attribute VB_Name = "ModPriv"
Option Explicit
' c_privtype (fafalone, Discord 29/11/2026): a Private Type and a Private Function of a module have the names of a
' record and a module function of LbVt.tlb: they hide them in this module only (VB6 oracle DEV-15/privtype)
Private Type LBGUID
    x As Byte
End Type
Private Function CLSIDFromString(ByVal a As Long) As Long
End Function
Sub Q()
    Dim p As LBGUID
    p.x = 1
    Print #1, "priv", Len(p), CLSIDFromString(1)
End Sub
