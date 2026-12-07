Attribute VB_Name = "modCenterForm"
' Puts a form in the middle of the screen, or in the middle of another form.
'   CenterForm Me
'   CenterForm frmOptions, frmMain

Public Sub CenterForm(ByVal frm As Form, Optional ByVal owner As Form)
    If owner Is Nothing Then
        frm.Move (Screen.Width - frm.Width) \ 2, (Screen.Height - frm.Height) \ 2
    Else
        frm.Move owner.Left + (owner.Width - frm.Width) \ 2, owner.Top + (owner.Height - frm.Height) \ 2
    End If
End Sub
