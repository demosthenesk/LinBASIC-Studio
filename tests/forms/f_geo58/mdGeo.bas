Attribute VB_Name = "mdGeo"
' Phase 58: the client area of a form of the .frm in pixels - VB6 rounds its corners (ClientLeft / ClientTop and
' those plus ClientWidth / ClientHeight), not its size (forms made at 120 DPI: wqweto's VBD3D11 tutorials).
' VB6 oracle: VB-TESTS/DEV-58/geo58, Windows 7 (Win7-32bit-DEVEL), 96 DPI
Option Explicit
Private m_f As Integer
Public Sub G_Out(ByVal s As String)
    Print #m_f, s
End Sub
Sub Main()
    m_f = FreeFile
    If Dir(App.Path & "\expected", vbDirectory) = "" Then MkDir App.Path & "\expected"
    Open App.Path & "\expected\f_geo58.txt" For Output As #m_f
    G_Out "tpp " & Screen.TwipsPerPixelX & " " & Screen.TwipsPerPixelY
    Load fa00: G_Out "fa00 loaded " & fa00.ScaleWidth & " " & fa00.ScaleHeight: fa00.Show: DoEvents: G_Out "fa00 shown " & fa00.ScaleWidth & " " & fa00.ScaleHeight & " " & fa00.Width & " " & fa00.Height: Unload fa00
    Load fa01: G_Out "fa01 loaded " & fa01.ScaleWidth & " " & fa01.ScaleHeight: fa01.Show: DoEvents: G_Out "fa01 shown " & fa01.ScaleWidth & " " & fa01.ScaleHeight & " " & fa01.Width & " " & fa01.Height: Unload fa01
    Load fa02: G_Out "fa02 loaded " & fa02.ScaleWidth & " " & fa02.ScaleHeight: fa02.Show: DoEvents: G_Out "fa02 shown " & fa02.ScaleWidth & " " & fa02.ScaleHeight & " " & fa02.Width & " " & fa02.Height: Unload fa02
    Load fa03: G_Out "fa03 loaded " & fa03.ScaleWidth & " " & fa03.ScaleHeight: fa03.Show: DoEvents: G_Out "fa03 shown " & fa03.ScaleWidth & " " & fa03.ScaleHeight & " " & fa03.Width & " " & fa03.Height: Unload fa03
    Load fa04: G_Out "fa04 loaded " & fa04.ScaleWidth & " " & fa04.ScaleHeight: fa04.Show: DoEvents: G_Out "fa04 shown " & fa04.ScaleWidth & " " & fa04.ScaleHeight & " " & fa04.Width & " " & fa04.Height: Unload fa04
    Load fa05: G_Out "fa05 loaded " & fa05.ScaleWidth & " " & fa05.ScaleHeight: fa05.Show: DoEvents: G_Out "fa05 shown " & fa05.ScaleWidth & " " & fa05.ScaleHeight & " " & fa05.Width & " " & fa05.Height: Unload fa05
    Load fa06: G_Out "fa06 loaded " & fa06.ScaleWidth & " " & fa06.ScaleHeight: fa06.Show: DoEvents: G_Out "fa06 shown " & fa06.ScaleWidth & " " & fa06.ScaleHeight & " " & fa06.Width & " " & fa06.Height: Unload fa06
    Load fa07: G_Out "fa07 loaded " & fa07.ScaleWidth & " " & fa07.ScaleHeight: fa07.Show: DoEvents: G_Out "fa07 shown " & fa07.ScaleWidth & " " & fa07.ScaleHeight & " " & fa07.Width & " " & fa07.Height: Unload fa07
    Load fa08: G_Out "fa08 loaded " & fa08.ScaleWidth & " " & fa08.ScaleHeight: fa08.Show: DoEvents: G_Out "fa08 shown " & fa08.ScaleWidth & " " & fa08.ScaleHeight & " " & fa08.Width & " " & fa08.Height: Unload fa08
    Load fa09: G_Out "fa09 loaded " & fa09.ScaleWidth & " " & fa09.ScaleHeight: fa09.Show: DoEvents: G_Out "fa09 shown " & fa09.ScaleWidth & " " & fa09.ScaleHeight & " " & fa09.Width & " " & fa09.Height: Unload fa09
    Load fa10: G_Out "fa10 loaded " & fa10.ScaleWidth & " " & fa10.ScaleHeight: fa10.Show: DoEvents: G_Out "fa10 shown " & fa10.ScaleWidth & " " & fa10.ScaleHeight & " " & fa10.Width & " " & fa10.Height: Unload fa10
    Load fa11: G_Out "fa11 loaded " & fa11.ScaleWidth & " " & fa11.ScaleHeight: fa11.Show: DoEvents: G_Out "fa11 shown " & fa11.ScaleWidth & " " & fa11.ScaleHeight & " " & fa11.Width & " " & fa11.Height: Unload fa11
    Load fa12: G_Out "fa12 loaded " & fa12.ScaleWidth & " " & fa12.ScaleHeight: fa12.Show: DoEvents: G_Out "fa12 shown " & fa12.ScaleWidth & " " & fa12.ScaleHeight & " " & fa12.Width & " " & fa12.Height: Unload fa12
    Load fa13: G_Out "fa13 loaded " & fa13.ScaleWidth & " " & fa13.ScaleHeight: fa13.Show: DoEvents: G_Out "fa13 shown " & fa13.ScaleWidth & " " & fa13.ScaleHeight & " " & fa13.Width & " " & fa13.Height: Unload fa13
    Load fa14: G_Out "fa14 loaded " & fa14.ScaleWidth & " " & fa14.ScaleHeight: fa14.Show: DoEvents: G_Out "fa14 shown " & fa14.ScaleWidth & " " & fa14.ScaleHeight & " " & fa14.Width & " " & fa14.Height: Unload fa14
    Load fb1: G_Out "fb1 loaded " & fb1.ScaleWidth & " " & fb1.ScaleHeight: fb1.Show: DoEvents: G_Out "fb1 shown " & fb1.ScaleWidth & " " & fb1.ScaleHeight & " " & fb1.Width & " " & fb1.Height: Unload fb1
    Load fb2: G_Out "fb2 loaded " & fb2.ScaleWidth & " " & fb2.ScaleHeight: fb2.Show: DoEvents: G_Out "fb2 shown " & fb2.ScaleWidth & " " & fb2.ScaleHeight & " " & fb2.Width & " " & fb2.Height: Unload fb2
    Load fb3: G_Out "fb3 loaded " & fb3.ScaleWidth & " " & fb3.ScaleHeight: fb3.Show: DoEvents: G_Out "fb3 shown " & fb3.ScaleWidth & " " & fb3.ScaleHeight & " " & fb3.Width & " " & fb3.Height: Unload fb3
    Load fc00: G_Out "fc00 loaded " & fc00.ScaleWidth & " " & fc00.ScaleHeight: fc00.Show: DoEvents: G_Out "fc00 shown " & fc00.ScaleWidth & " " & fc00.ScaleHeight & " " & fc00.Width & " " & fc00.Height: Unload fc00
    Load fc05: G_Out "fc05 loaded " & fc05.ScaleWidth & " " & fc05.ScaleHeight: fc05.Show: DoEvents: G_Out "fc05 shown " & fc05.ScaleWidth & " " & fc05.ScaleHeight & " " & fc05.Width & " " & fc05.Height: Unload fc05
    Load fc07: G_Out "fc07 loaded " & fc07.ScaleWidth & " " & fc07.ScaleHeight: fc07.Show: DoEvents: G_Out "fc07 shown " & fc07.ScaleWidth & " " & fc07.ScaleHeight & " " & fc07.Width & " " & fc07.Height: Unload fc07
    Load fc08: G_Out "fc08 loaded " & fc08.ScaleWidth & " " & fc08.ScaleHeight: fc08.Show: DoEvents: G_Out "fc08 shown " & fc08.ScaleWidth & " " & fc08.ScaleHeight & " " & fc08.Width & " " & fc08.Height: Unload fc08
    Load fc09: G_Out "fc09 loaded " & fc09.ScaleWidth & " " & fc09.ScaleHeight: fc09.Show: DoEvents: G_Out "fc09 shown " & fc09.ScaleWidth & " " & fc09.ScaleHeight & " " & fc09.Width & " " & fc09.Height: Unload fc09
    Load fc10: G_Out "fc10 loaded " & fc10.ScaleWidth & " " & fc10.ScaleHeight: fc10.Show: DoEvents: G_Out "fc10 shown " & fc10.ScaleWidth & " " & fc10.ScaleHeight & " " & fc10.Width & " " & fc10.Height: Unload fc10
    Load fc14: G_Out "fc14 loaded " & fc14.ScaleWidth & " " & fc14.ScaleHeight: fc14.Show: DoEvents: G_Out "fc14 shown " & fc14.ScaleWidth & " " & fc14.ScaleHeight & " " & fc14.Width & " " & fc14.Height: Unload fc14
    Load fd00: G_Out "fd00 loaded " & fd00.ScaleWidth & " " & fd00.ScaleHeight: fd00.Show: DoEvents: G_Out "fd00 shown " & fd00.ScaleWidth & " " & fd00.ScaleHeight & " " & fd00.Width & " " & fd00.Height: Unload fd00
    Load fd05: G_Out "fd05 loaded " & fd05.ScaleWidth & " " & fd05.ScaleHeight: fd05.Show: DoEvents: G_Out "fd05 shown " & fd05.ScaleWidth & " " & fd05.ScaleHeight & " " & fd05.Width & " " & fd05.Height: Unload fd05
    Load fd08: G_Out "fd08 loaded " & fd08.ScaleWidth & " " & fd08.ScaleHeight: fd08.Show: DoEvents: G_Out "fd08 shown " & fd08.ScaleWidth & " " & fd08.ScaleHeight & " " & fd08.Width & " " & fd08.Height: Unload fd08
    Load fd09: G_Out "fd09 loaded " & fd09.ScaleWidth & " " & fd09.ScaleHeight: fd09.Show: DoEvents: G_Out "fd09 shown " & fd09.ScaleWidth & " " & fd09.ScaleHeight & " " & fd09.Width & " " & fd09.Height: Unload fd09
    Load fd10: G_Out "fd10 loaded " & fd10.ScaleWidth & " " & fd10.ScaleHeight: fd10.Show: DoEvents: G_Out "fd10 shown " & fd10.ScaleWidth & " " & fd10.ScaleHeight & " " & fd10.Width & " " & fd10.Height: Unload fd10
    Load fd14: G_Out "fd14 loaded " & fd14.ScaleWidth & " " & fd14.ScaleHeight: fd14.Show: DoEvents: G_Out "fd14 shown " & fd14.ScaleWidth & " " & fd14.ScaleHeight & " " & fd14.Width & " " & fd14.Height: Unload fd14
    Close #m_f
End Sub
