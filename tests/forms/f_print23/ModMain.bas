Attribute VB_Name = "ModMain"
Option Explicit
Dim F As Integer

Sub W(ByVal s As String)
    Print #F, s
End Sub

Function G(p As Printer, ByVal n As String) As String
    Dim v As Variant
    On Error GoTo E
    Select Case n
    Case "DeviceName": v = p.DeviceName
    Case "DriverName": v = p.DriverName
    Case "Port": v = p.Port
    Case "Copies": v = p.Copies
    Case "Orientation": v = p.Orientation
    Case "PaperSize": v = p.PaperSize
    Case "PaperBin": v = p.PaperBin
    Case "Duplex": v = p.Duplex
    Case "ColorMode": v = p.ColorMode
    Case "PrintQuality": v = p.PrintQuality
    Case "Zoom": v = p.Zoom
    Case "Width": v = p.Width
    Case "Height": v = p.Height
    Case "ScaleMode": v = p.ScaleMode
    Case "ScaleLeft": v = p.ScaleLeft
    Case "ScaleTop": v = p.ScaleTop
    Case "ScaleWidth": v = p.ScaleWidth
    Case "ScaleHeight": v = p.ScaleHeight
    Case "TwipsPerPixelX": v = p.TwipsPerPixelX
    Case "TwipsPerPixelY": v = p.TwipsPerPixelY
    Case "Page": v = p.Page
    Case "hDC": v = (p.hDC <> 0)
    Case "TrackDefault": v = p.TrackDefault
    Case "FontName": v = p.FontName
    Case "FontSize": v = p.FontSize
    Case "FontCount": v = (p.FontCount > 0)
    Case "CurrentX": v = p.CurrentX
    Case "CurrentY": v = p.CurrentY
    Case "DrawWidth": v = p.DrawWidth
    Case "DrawMode": v = p.DrawMode
    Case "DrawStyle": v = p.DrawStyle
    Case "FillStyle": v = p.FillStyle
    Case "FillColor": v = p.FillColor
    Case "ForeColor": v = p.ForeColor
    Case "FontTransparent": v = p.FontTransparent
    Case "RightToLeft": v = p.RightToLeft
    Case "TextHeightX": v = p.TextHeight("X")
    Case "TextWidthHello": v = p.TextWidth("Hello")
    Case Else: v = "?"
    End Select
    G = TypeName(v) & " " & CStr(v)
    Exit Function
E:
    G = "ERR " & Err.Number & " " & Err.Description
End Function

Function S(p As Printer, ByVal n As String, v As Variant) As String
    On Error GoTo E
    Select Case n
    Case "Copies": p.Copies = v
    Case "Orientation": p.Orientation = v
    Case "PaperSize": p.PaperSize = v
    Case "PaperBin": p.PaperBin = v
    Case "Duplex": p.Duplex = v
    Case "ColorMode": p.ColorMode = v
    Case "PrintQuality": p.PrintQuality = v
    Case "Zoom": p.Zoom = v
    Case "Width": p.Width = v
    Case "Height": p.Height = v
    Case "TrackDefault": p.TrackDefault = v
    Case "ScaleMode": p.ScaleMode = v
    Case "FontName": p.FontName = v
    Case "FontSize": p.FontSize = v
    End Select
    S = "ok"
    Exit Function
E:
    S = "ERR " & Err.Number & " " & Err.Description
End Function

Function AllProps() As Variant
    AllProps = Array("DeviceName", "DriverName", "Port", "Copies", "Orientation", "PaperSize", "PaperBin", "Duplex", _
        "ColorMode", "PrintQuality", "Zoom", "Width", "Height", "ScaleMode", "ScaleLeft", "ScaleTop", "ScaleWidth", _
        "ScaleHeight", "TwipsPerPixelX", "TwipsPerPixelY", "Page", "hDC", "TrackDefault", "FontName", "FontSize", _
        "FontCount", "CurrentX", "CurrentY", "DrawWidth", "DrawMode", "DrawStyle", "FillStyle", "FillColor", "ForeColor", _
        "FontTransparent", "RightToLeft", "TextHeightX")
End Function

Sub Dump(p As Printer, ByVal tag As String)
    Dim a As Variant, i As Integer
    a = AllProps()
    For i = 0 To UBound(a)
        W tag & "." & a(i) & " = " & G(p, a(i))
    Next
End Sub

Sub Dims(ByVal tag As String)
    W "  " & tag & ": W=" & G(Printer, "Width") & " H=" & G(Printer, "Height") & " SW=" & G(Printer, "ScaleWidth") & _
      " SH=" & G(Printer, "ScaleHeight") & " PS=" & G(Printer, "PaperSize") & " O=" & G(Printer, "Orientation")
End Sub

Sub Try(ByVal n As String, v As Variant)
    W "set " & n & " = " & CStr(v) & " -> " & S(Printer, n, v) & " ; read " & G(Printer, n)
End Sub

Sub Main()
    Dim i As Integer, p As Printer, xps As Integer, r As String
    F = FreeFile
    Open App.Path & "\expected\f_print23.txt" For Output As #F
    On Error Resume Next
    W "Printers.Count = " & Printers.Count
    W "Printer.DeviceName = " & Printer.DeviceName
    For i = 0 To Printers.Count - 1
        W "---- Printers(" & i & ")"
        Dump Printers(i), "P" & i
    Next
    Err.Clear
    Set p = Printers(Printers.Count)
    W "Printers(Count): " & Err.Number & " " & Err.Description
    Err.Clear
    Set p = Printers(-1)
    W "Printers(-1): " & Err.Number & " " & Err.Description
    Err.Clear
    Set p = Printers("Microsoft XPS Document Writer")
    W "Printers(name): " & Err.Number & " " & Err.Description
    Err.Clear
    i = 0
    For Each p In Printers
        i = i + 1
    Next
    W "For Each: " & i & " err " & Err.Number
    Err.Clear
    W "---- Printer (default)"
    Dump Printer, "D"
    xps = -1
    For i = 0 To Printers.Count - 1
        If InStr(Printers(i).DeviceName, "XPS") > 0 Then xps = i
    Next
    W "xps index = " & xps
    If xps >= 0 Then
        Err.Clear
        Set Printer = Printers(xps)
        W "Set Printer = Printers(xps): " & Err.Number & " " & Err.Description & " -> " & Printer.DeviceName
    End If
    W "---- Printer (xps)"
    Dump Printer, "X"
    W "---- sets"
    Try "Orientation", 2: Dims "after O=2"
    Try "Orientation", 1: Dims "after O=1"
    Try "Orientation", 0
    Try "Orientation", 3
    Try "PaperSize", 1: Dims "Letter"
    Try "PaperSize", 5: Dims "Legal"
    Try "PaperSize", 8: Dims "A3"
    Try "PaperSize", 11: Dims "A5"
    Try "PaperSize", 256: Dims "256"
    Try "PaperSize", 999: Dims "999"
    Try "PaperSize", 0
    Try "PaperSize", -1
    Try "PaperSize", 9: Dims "A4"
    Try "Width", 10000: Dims "W=10000"
    Try "Height", 15000: Dims "H=15000"
    Try "Width", 100: Dims "W=100"
    Try "PaperSize", 9: Dims "A4 again"
    Try "Orientation", 2: Try "PaperSize", 1: Dims "landscape letter"
    Try "Orientation", 1: Try "PaperSize", 9
    Try "Copies", 2
    Try "Copies", 0
    Try "Copies", -1
    Try "Copies", 1000
    Try "Copies", 32767
    Try "Copies", 1
    Try "Duplex", 2
    Try "Duplex", 3
    Try "Duplex", 0
    Try "Duplex", 4
    Try "Duplex", 1
    Try "ColorMode", 1
    Try "ColorMode", 0
    Try "ColorMode", 3
    Try "ColorMode", 2
    Try "PrintQuality", -1: Dims "PQ-1"
    Try "PrintQuality", -2
    Try "PrintQuality", -3
    Try "PrintQuality", 300: Dims "PQ300"
    Try "PrintQuality", 600: Dims "PQ600"
    Try "PrintQuality", 0
    Try "PrintQuality", -5
    Try "PrintQuality", -4: Dims "PQ-4"
    Try "PaperBin", 1
    Try "PaperBin", 7
    Try "PaperBin", 0
    Try "PaperBin", 999
    Try "PaperBin", 15
    Try "Zoom", 50: Dims "Z50"
    Try "Zoom", 0
    Try "Zoom", -1
    Try "Zoom", 1000
    Try "Zoom", 100
    Try "TrackDefault", True
    Try "TrackDefault", False
    Try "ScaleMode", 3: Dims "pixels"
    Try "ScaleMode", 6: Dims "mm"
    Try "ScaleMode", 1
    W "---- in a page"
    W "Page before = " & Printer.Page
    Err.Clear
    Printer.Print "Hello"
    W "Print: " & Err.Number & " Page=" & Printer.Page & " CurrentY=" & Printer.CurrentY & " CurrentX=" & Printer.CurrentX
    Try "Orientation", 2
    Try "PaperSize", 1
    Try "Copies", 2
    Try "Duplex", 2
    Try "ColorMode", 1
    Try "PrintQuality", -1
    Try "PaperBin", 7
    Try "Zoom", 50
    Try "Width", 10000
    Try "Height", 15000
    Try "FontSize", 20
    Dims "in page"
    Err.Clear
    If Printers.Count > 1 Then
        Set Printer = Printers(IIf(xps = 0, 1, 0))
        W "Set Printer in page: " & Err.Number & " " & Err.Description & " -> " & Printer.DeviceName
        Err.Clear
        If xps >= 0 Then Set Printer = Printers(xps)
    End If
    Err.Clear
    Printer.NewPage
    W "NewPage: " & Err.Number & " Page=" & Printer.Page & " CurrentY=" & Printer.CurrentY
    Err.Clear
    Printer.KillDoc
    W "KillDoc: " & Err.Number & " " & Err.Description & " Page=" & Printer.Page
    Err.Clear
    Printer.KillDoc
    W "KillDoc again: " & Err.Number & " " & Err.Description
    Err.Clear
    Printer.NewPage
    W "NewPage w/o doc: " & Err.Number & " Page=" & Printer.Page
    Err.Clear
    Printer.KillDoc
    W "KillDoc 3: " & Err.Number
    Err.Clear
    Printer.EndDoc
    W "EndDoc w/o doc: " & Err.Number & " " & Err.Description
    Err.Clear
    W "Fonts(-1): " & Printer.Fonts(-1) & " err " & Err.Number
    Err.Clear
    W "Fonts(FontCount): " & Printer.Fonts(Printer.FontCount) & " err " & Err.Number
    Err.Clear
    Dump Printer, "E"
    W "end"
    Close #F
End Sub
