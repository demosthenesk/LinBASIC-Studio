Attribute VB_Name = "modResStrings"
' Gives a form and its controls their texts from the string table of the project's .res file: the number of the string
' in the Tag of the form or of a control, or in the Caption of a menu (for example Tag = 101).
'   LoadFormStrings Me

Public Sub LoadFormStrings(ByVal frm As Form)
    Dim c As Object
    On Error Resume Next
    If IsNumeric(frm.Tag) Then frm.Caption = LoadResString(CLng(frm.Tag))
    For Each c In frm.Controls
        If TypeOf c Is Menu Then
            If IsNumeric(c.Caption) Then c.Caption = LoadResString(CLng(c.Caption))
        ElseIf IsNumeric(c.Tag) Then
            Select Case TypeName(c)
            Case "TextBox", "ComboBox"
                c.Text = LoadResString(CLng(c.Tag))
            Case Else
                c.Caption = LoadResString(CLng(c.Tag))
            End Select
        End If
    Next
End Sub
