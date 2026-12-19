Attribute VB_Name = "ModMain"
Option Explicit
' c_xmlq: selectNodes of MSXML for some 220 queries, good and bad, in msxml3.dll's XSL patterns and XPath and in
' msxml6.dll's XPath - the nodes it finds, or its error (the text, the part of the query it marks) - and the parse errors
' of loadXML: VB6 + Microsoft's MSXML on Win7-32 (VB-TESTS/DEV-COM438b/xmlq, xmlq2); on Linux the runtime's own MSXML
' (runtime/xml.c, xmlqchk.inc) must give the same
Private f As Integer
Private doc As Object
Private Function Vis(ByVal s As String) As String
    s = Replace(s, vbCr, "<CR>"): s = Replace(s, vbLf, "<LF>"): s = Replace(s, vbTab, "<TAB>"): Vis = s
End Function
Private Sub One(d As Object, ByVal tag As String, ByVal q As String)
    Dim l As Object
    On Error Resume Next
    Set l = d.selectNodes(q)
    If Err.Number Then
        Print #f, tag & " [" & q & "]: " & Err.Number & " [" & Vis(Err.Description) & "] " & Err.Source & " " & Err.HelpContext
        Err.Clear
    Else
        Print #f, tag & " [" & q & "]: n=" & l.length
    End If
End Sub
Private Sub Run(ByVal prog As String, ByVal tag As String, ByVal lang As String)
    Dim d As Object, q As Variant
    On Error Resume Next
    Set doc = CreateObject(prog)
    doc.async = False
    doc.loadXML "<a x=""1""><b x=""2""/><c>t</c><!--k--><?p q?></a>"
    If lang <> "" Then doc.setProperty "SelectionLanguage", lang
    If Err.Number Then Print #f, tag & " setProperty: " & Err.Number & " [" & Vis(Err.Description) & "]": Err.Clear
    Set d = doc.documentElement
    For Each q In Array("a[", "a[1", "a[@", "a]", "//", "/", "@@", "", "foo(", "nope()", "a[b", "a/", "a//", "a|", "a|b|", "a=", "1+", "(", "(a", ")", "a)", "'abc", """x", "a b", "a::b", "child::", "@", "a[]", "a[1]]", "count(", "count(a", "count(a,", "x:a", "a[x:b]", "last()", "a!", "$x", "a[.='", "*[", "..[", "text(", "node(", "position()", "a and", "a or", "a=1 and", "a[1][", "-", "a-", "!", "a,b", "1", "'s'", "true()", "a[not(", "a[@x=", "///", "a///b", "a/@", "a/.")
        One d, tag, q
    Next
    For Each q In Array("a/..", ".x", "a[1 2]", "1 2", "a[end()]", "a[index()]", "a[$eq$", "a[@x $eq$ 1]", "a[text()='t']", "ancestor::*", "descendant::b", "a/b[1]/@x", "a[b and c]", "a[position()=1]", "string(a)", "a/text()", "a[0]", "*/@*", "b|c", "c[.='t']", "id('x')", "a[nodeName()='b']", "a/comment()", "a/pi()", "a/processing-instruction()", "a[1]/b", "a[.//b]", "a[@x]", "a/b/@x", "@x", "b/@x", "a[ ]", "a [1]", "a/ b", "a :b", "x:*", "*:a", "a[@*]", "1[", "a#", "a%", "a^", "a&b", "a[1)", "a(", "b(1)", "a[last()-1]", "a[-1]")
        One d, tag, q
    Next
    For Each q In Array("b[@x='2']", "b[@x=2]", "*[1]", "c/text()", "c[text()]", "b | c", "(b|c)[1]", "../a", "./b", ".//b", "//b/..", "//@x", "b/@*", "@*", "a/b/c", "b[1][@x]", "b[@x][1]", "c[.='t' or .='u']", "c[. = 't' and 1]", "b[not(@y)]", "b[@x!='3']", "b[@x>1]", "b[@x<=2]", "b[@x >= 2]", "count(b)", "sum(b/@x)", "b[last()]", "b[position()<2]", "comment()", "processing-instruction('p')", "pi('p')", "node()", "text()", "*[name()='b']", "*[local-name()='c']", "b[starts-with(@x,'2')]", "b[contains(@x,'2')]", "c[string-length(.)=1]", "c[normalize-space(.)='t']", "b[@x=1+1]")
        One d, tag, q
    Next
    For Each q In Array("b[@x=4 div 2]", "b[@x=5 mod 3]", "b[@x=-(-2)]", "b[ @x = '2' ]", "b[@x$eq$'2']", "b[@x $ne$ '3']", "c[. $ieq$ 'T']", "b[$not$ @y]", "b[@x && 1]", "b[@x || @y]", "b[ancestor::a]", "b[../c]", "following-sibling::c", "c/preceding-sibling::b", "self::node()", "child::*", "attribute::x", "descendant-or-self::b", "b[", "b]", "b[@", "b[@x=", "b[@x='", "c[text(]", "b/..[1]", "*/", "@x/", "b|", "|b", "b||c", "b[1", "b[(1]", "b[1)]", "b[@x='2']]", "b/[1]", "b/@", "b/@[1]", "b::c", "foo::b", "b:")
        One d, tag, q
    Next
    For Each q In Array(":b", "b:c:d", "a$b", "b[@x $foo$ 1]", "b[@x $eq]", "&", "b[@x & 1]", "1 | b", "b | 1", "'a' | b", "b[1.5]", "b[.5]", "b[1.]", "b[1e3]", "b[0x1]", "b[@x=""2""]", "id(b)", "b/text()[1]", "b[text]", "string()", "number(1)", "boolean(1)", "concat('a','b')", "b[concat('a')]", "b[substring('abc',1,2)='ab']", "b[translate('a','a','b')='b']", "b[round(1.5)=2]", "b[floor(1)]", "b[ceiling(1)]", "b[true()]", "b[false()]", "b[lang('en')]", "b[nope(1,2)]", "ms:string-compare('a','b')")
        One d, tag, q
    Next
    One doc, tag & "doc", "//"
    One doc, tag & "doc", "a//"
    One doc, tag & "doc", "/"
End Sub
Private Sub Parse(ByVal prog As String, ByVal tag As String, ByVal s As String)
    Dim d As Object, ok As Boolean
    Set d = CreateObject(prog)
    d.async = False
    ok = d.loadXML(s)
    Print #f, tag & " parse [" & Vis(s) & "] " & ok & " " & d.parseError.errorCode & " " & Hex(d.parseError.errorCode) & " [" & Vis(d.parseError.reason) & "] line " & d.parseError.Line & " pos " & d.parseError.linepos & " fpos " & d.parseError.filepos & " src [" & Vis(d.parseError.srcText) & "]"
End Sub
Sub Main()
    Dim s As Variant
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Run "MSXML2.DOMDocument", "3s", ""
    Run "MSXML2.DOMDocument", "3x", "XPath"
    Run "MSXML2.DOMDocument.6.0", "6x", ""
    For Each s In Array("<a>", "<a><b>", "<a><b></b>", "<a>text", "<a></b>", "", "<a/><b/>", "<a x='1' x='2'/>", "<a>&nope;</a>", "<1a/>", "<a", "<a x=1/>", "text", "<a><!-- x</a>", "<?xml version='1.0'?>")
        Parse "MSXML2.DOMDocument", "3", s
        Parse "MSXML2.DOMDocument.6.0", "6", s
    Next
    Close #f
End Sub
