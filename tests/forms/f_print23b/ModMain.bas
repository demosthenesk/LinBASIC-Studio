Attribute VB_Name = "ModMain"
Option Explicit
Dim F As Integer

Sub W(ByVal s As String)
    Print #F, s
End Sub

Sub Main()
    Dim i As Integer
    F = FreeFile
    Open App.Path & "\expected\f_print23b.txt" For Output As #F
    W "dev " & Printer.DeviceName & " W=" & Printer.Width & " H=" & Printer.Height & " tpp=" & Printer.TwipsPerPixelX
    ' page 1: text, fonts, positions
    Printer.FontName = "Arial"
    Printer.FontSize = 12
    Printer.Print "Line one at the top"
    W "after line1 CurrentY=" & Printer.CurrentY & " TH=" & Printer.TextHeight("Ay")
    Printer.Print "Tab"; Tab(20); "col20"; Spc(3); "spc3"
    Printer.Print "A", "B", "C"
    W "after tabs CurrentX=" & Printer.CurrentX & " CurrentY=" & Printer.CurrentY
    Printer.CurrentX = 1440: Printer.CurrentY = 1440
    Printer.FontName = "Times New Roman": Printer.FontSize = 24: Printer.FontBold = True
    Printer.Print "Times 24 bold at 1in,1in"
    ' (the line height of Times New Roman: the fonts of Linux are not those of Windows)
    Printer.FontBold = False: Printer.FontItalic = True: Printer.FontSize = 10: Printer.FontName = "Courier New"
    Printer.CurrentX = 1440
    Printer.Print "Courier 10 italic"
    Printer.FontItalic = False
    ' graphics in twips
    Printer.DrawWidth = 1
    Printer.Line (1440, 4320)-(10440, 4320)
    Printer.DrawWidth = 5
    Printer.Line (1440, 4800)-(5000, 7000), vbRed, B
    Printer.Line (6000, 4800)-(9000, 7000), RGB(0, 0, 255), BF
    Printer.DrawWidth = 2
    Printer.Circle (3000, 9000), 1000
    Printer.FillStyle = 0: Printer.FillColor = vbGreen
    Printer.Circle (7000, 9000), 1000, vbBlack
    Printer.FillStyle = 1
    Printer.PSet (5000, 11000), vbBlack
    W "page1 DrawWidth=" & Printer.DrawWidth & " CurrentX=" & Printer.CurrentX & " CurrentY=" & Printer.CurrentY
    ' bottom of the page
    Printer.FontName = "Arial": Printer.FontSize = 8
    Printer.CurrentX = 0: Printer.CurrentY = Printer.ScaleHeight - Printer.TextHeight("X")
    Printer.Print "bottom left"
    Printer.NewPage
    W "page2 Page=" & Printer.Page & " CurrentX=" & Printer.CurrentX & " CurrentY=" & Printer.CurrentY & " FontSize=" & Printer.FontSize
    ' page 2: ScaleMode and user scale
    Printer.ScaleMode = vbMillimeters
    Printer.Line (10, 10)-(200, 287), , B
    Printer.CurrentX = 20: Printer.CurrentY = 20
    Printer.FontSize = 14
    Printer.Print "mm scale, box 10..200 x 10..287"
    Printer.Scale (0, 0)-(100, 100)
    Printer.Line (0, 0)-(100, 100)
    Printer.Line (0, 100)-(100, 0)
    W "page2 scale SW=" & Printer.ScaleWidth & " SH=" & Printer.ScaleHeight
    For i = 1 To 5
        Printer.CurrentX = 50: Printer.CurrentY = 40 + i * 5
        Printer.Print "row " & i
    Next
    Printer.EndDoc
    W "after EndDoc Page=" & Printer.Page & " CurrentY=" & Printer.CurrentY & " FontSize=" & Printer.FontSize & " SM=" & Printer.ScaleMode & " FontName=" & Printer.FontName
    W "end"
    Close #F
End Sub
