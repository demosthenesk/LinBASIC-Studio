Attribute VB_Name = "ModMain"
Option Explicit
' c_js: the ScriptControl with Language = "JScript" - the language and the object model, as VB6 with Microsoft's
' msscript.ocx / jscript.dll gives them (Win7-32); LinBASIC's own engine (runtime/jscript.inc) must give the same.
' (No local time zone or locale in what it prints: the dates are UTC.)
Private f As Integer
Private sc As Object

Private Sub Out(ByVal s As String)
    Print #f, s
End Sub

' a value as text: its type and the value, without the regional settings
Private Function V(x As Variant) As String
    If IsObject(x) Then
        If x Is Nothing Then V = "Nothing" Else V = "O" & TypeName(x)
        Exit Function
    End If
    Select Case VarType(x)
    Case vbNull: V = "Null"
    Case vbEmpty: V = "Empty"
    Case vbString: V = "S'" & x & "'"
    Case vbBoolean: V = "B" & IIf(x, "T", "F")
    Case vbDate: V = "D" & Format$(x, "yyyy-mm-dd hh:nn:ss")
    Case vbInteger, vbLong, vbByte: V = Left$(TypeName(x), 1) & Trim$(Str$(x))
    Case vbSingle, vbDouble: V = Left$(TypeName(x), 2) & Trim$(Str$(x))
    Case vbCurrency: V = "C" & Trim$(Str$(x))
    Case Else
        If (VarType(x) And vbArray) <> 0 Then V = "A" & VarType(x) & "(" & LBound(x) & " To " & UBound(x) & ")" Else V = "?" & VarType(x)
    End Select
End Function

Private Sub ShowErr(ByVal what As String)
    If Err.Number <> 0 Then
        Out "  ! " & what & ": " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
        On Error Resume Next
        Out "    sc.Error " & sc.Error.Number & " [" & sc.Error.Description & "] [" & sc.Error.Source & "] line " & _
            sc.Error.Line & " text [" & sc.Error.Text & "]"
        Err.Clear
    End If
End Sub

Private Sub Ev(ByVal expr As String)
    Dim r As Variant
    On Error Resume Next
    r = sc.Eval(expr)
    If Err.Number = 0 Then Out expr & " => " & V(r)
    ShowErr expr
End Sub

Private Sub Ex(ByVal stmt As String)
    On Error Resume Next
    sc.ExecuteStatement stmt
    If Err.Number = 0 Then Out "ok: " & stmt
    ShowErr stmt
End Sub

Private Sub AddJs(ByVal code As String)
    On Error Resume Next
    sc.AddCode code
    If Err.Number = 0 Then Out "added " & Len(code)
    ShowErr "AddCode"
End Sub

' "ab`c`" -> ab"c": the double quotes of JScript in the code of this test
Private Function Qt(ByVal s As String) As String
    Qt = Replace(s, "`", Chr$(34))
End Function

Sub Main()
    Dim h As New Host, p As Object, m As Object, o As Object, doc As Object, r As Variant, nl As String
    Dim arr(2) As Variant
    nl = vbCrLf
    f = FreeFile
    Open App.Path & "\out.txt" For Output As #f
    Set sc = CreateObject("MSScriptControl.ScriptControl")
    sc.Language = "JScript"
    Out "lang " & sc.Language & " state " & sc.State & " modules " & sc.Modules.Count & " " & sc.Modules(1).Name
    On Error Resume Next
    sc.Language = "javascript"
    Out "javascript: " & Err.Number & " [" & sc.Language & "]"
    Err.Clear
    On Error GoTo 0
    sc.Language = "JScript"

    Out "== numbers"
    Ev "1 + 2 * 3"
    Ev "7 / 2"
    Ev "7 % 3"
    Ev "-7 % 3"
    Ev "2147483647 + 1"
    Ev "-2147483648"
    Ev "0.1 + 0.2"
    Ev "1e21 + ''"
    Ev "1 / 3"
    Ev "1 / 0"
    Ev "0 / 0"
    Ev "100 / 3 + ''"
    Ev "123456789012345680000 + ''"
    Ev "5e-7 + '|' + 0.000001 + '|' + 1e-7"
    Ev "'a' + 1 + 2"
    Ev "1 + 2 + 'a'"
    Ev "'3' * '4'"
    Ev "true + 1"
    Ev "null + 1"
    Ev "undefined + 1"
    Ev "5 & 3 | 8 ^ 1"
    Ev "~5"
    Ev "-16 >> 2"
    Ev "-16 >>> 28"
    Ev "1 << 31"
    Ev "(255).toString(16) + ' ' + (255).toString(2) + ' ' + (-255).toString(36)"
    Ev "(3.14159).toFixed(2) + ' ' + (1234.5678).toFixed(1) + ' ' + (0).toFixed(3)"
    Ev "(0.000123).toExponential(2) + ' ' + (123456).toExponential()"
    Ev "(123.456).toPrecision(4) + ' ' + (0.00001).toPrecision(1) + ' ' + (123456).toPrecision(2)"
    Ev "parseInt('42px') + ' ' + parseInt('0x1F') + ' ' + parseInt('101', 2) + ' ' + parseInt('z', 36) + ' ' + parseInt('x')"
    Ev "parseFloat('3.5e2abc') + ' ' + parseFloat('.5') + ' ' + parseFloat('-Infinity')"
    Ev "isNaN('abc') + ',' + isFinite('12') + ',' + Number('') + ',' + Number(' 12 ') + ',' + Number('1e3') + ',' + Number('0x10') + ',' + Number('1,5')"
    Ev "Number.MAX_VALUE + ' ' + Number.MIN_VALUE"
    Ev "Math.max(1, 5, 3) + Math.min(4, 2) + Math.abs(-2) + Math.floor(-1.5) + Math.ceil(1.1) + Math.sqrt(16) + Math.pow(2, 10)"
    Ev "Math.round(2.5) + ',' + Math.round(-2.5) + ',' + Math.round(-0.4)"
    Ev "Math.PI + ' ' + Math.E"
    Ev "Math.random() < 1 && Math.random() >= 0"
    Ev "Math.atan2(1, 1) * 4"

    Out "== comparisons"
    Ev "typeof 1 + typeof 'a' + typeof true + typeof undefined + typeof null + typeof {} + typeof [] + typeof function(){} + typeof nothing_here"
    Ev "(1 == '1') + ' ' + (1 === '1') + ' ' + (null == undefined) + ' ' + (null === undefined) + ' ' + (NaN == NaN)"
    Ev "('abc' < 'abd') + ' ' + ('10' < '9') + ' ' + (10 < 9) + ' ' + ('10' < 9) + ' ' + (null >= 0)"
    Ev "(0 == '') + ' ' + (false == '0') + ' ' + (null == 0) + ' ' + ([1] == 1) + ' ' + ('1' == [1])"

    Out "== strings"
    Ev "'hello'.charAt(1) + 'hello'.charCodeAt(1) + 'hello'.indexOf('l') + 'hello'.lastIndexOf('l') + 'hello'.indexOf('z')"
    Ev "'hello'.substring(3, 1) + '|' + 'hello'.substr(-3, 2) + '|' + 'hello'.slice(-3) + '|' + 'hello'.slice(1, -1)"
    Ev "'a,b,,c'.split(',').length + '|' + 'abc'.split('').join('.') + '|' + 'a1b2c3'.split(/\d/).join('_') + '|' + 'abc'.split().length"
    Ev "'a1b2c3'.split(/(\d)/).join('_') + '|' + 'a,b,c'.split(',', 2).join()"
    Ev "'Hello World'.toUpperCase() + 'ABC'.toLowerCase()"
    Ev "'aaa'.replace('a', 'b') + ' ' + 'aaa'.replace(/a/g, 'b') + ' ' + 'John Smith'.replace(/(\w+)\s(\w+)/, '$2, $1')"
    Ev "'abc'.replace(/b/, function (m, i) { return m.toUpperCase() + i; }) + ' ' + 'a-b'.replace('-', '$&$&') + ' ' + 'xyz'.replace(/y/, '[$`]')"
    Ev Qt("'xyz'.replace(/y/, `[$'$$]`) + 'a1b2'.replace(/(\d)/g, '<$1>') + 'ab'.replace(/(a)(b)?/, '$2$3$10')")
    Ev "'x1y22z333'.match(/\d+/g).join() + '|' + 'abc'.match(/(b)(c)/).join() + '|' + 'abc'.match(/(b)(c)/).index + '|' + 'abc'.match(/z/)"
    Ev "'abcabc'.search(/ca/) + ' ' + 'abc'.search('z')"
    Ev "String.fromCharCode(72, 105) + 'abc'.length + ' x '.length + 'a'.concat('b', 1)"
    Ev "'b'.localeCompare('a') + ' ' + 'a'.localeCompare('b') + ' ' + 'a'.localeCompare('a')"
    Ev "'abc'.bold() + 'x'.link('u') + 'y'.fontcolor('red')"
    Ev "escape('a b&+/@*') + ' ' + escape(String.fromCharCode(252, 8364)) + ' ' + unescape('%41%u20AC%zz')"
    Ev "encodeURIComponent('a b&/?' + String.fromCharCode(252)) + ' ' + encodeURI('http://x/a b?c=d#e')"
    Ev "decodeURIComponent('%E2%82%AC%20x').charCodeAt(0) + ' ' + decodeURI('%3B%20')"
    Ev "decodeURIComponent('%E2%82')"
    Ev Qt("`tab\there` + `\x41\u0042\103` + 'it\'s'.length")
    Ev "'line1\nline2'.length"

    Out "== regular expressions"
    Ev "/^\s*(\d{2,3})-(\d+)$/.exec(' 123-45').join(';')"
    Ev "/a.c/i.test('xAbC') + ' ' + /a.c/.test('xAbC') + ' ' + /^b/m.test('a\nb') + ' ' + /^b/.test('a\nb')"
    Ev "/(a)|(b)/.exec('b').length + ':' + /(a)|(b)/.exec('b').join(',')"
    Ev "/x*/.exec('yyy').index + ' ' + /(?:ab)+/.exec('ababab')[0] + ' ' + /a(?=b)/.exec('acab').index + ' ' + /a(?!b)/.exec('abac').index"
    Ev "/(\w)\1/.exec('abccd')[0] + ' ' + /[^a-c]+/.exec('abcdef')[0] + ' ' + /a{2}/.test('caab') + ' ' + /\bfoo\b/.test('a foo b')"
    Ev "/a+?/.exec('aaa')[0] + ' ' + /a{2,}/.exec('aaaa')[0] + ' ' + /[\d.]+/.exec('v1.25x')[0] + ' ' + /\W+/.exec('ab, cd')[0].length"
    Ev "(function () { /(\d+)-(\d+)/.test('tel 12-345'); return RegExp.$1 + '/' + RegExp.$2 + '/' + RegExp.lastMatch + '/' + RegExp.index; })()"
    Ev "(function () { var re = /o/g, n = 0, s = ''; while (re.exec('foo boo')) { n++; s += re.lastIndex + ','; } return n + ':' + s; })()"
    Ev "/ab+c/gi + ' ' + new RegExp('a+', 'g').source + ' ' + new RegExp('a+', 'g').global + ' ' + RegExp('x', 'im').ignoreCase"
    Ev "new RegExp('a(')"
    Ev "new RegExp('[b-a]')"

    Out "== arrays"
    Ev "[1, 2, 3].join('-') + ' ' + [1, [2, 3]].toString() + ' ' + [].length + ' ' + [, , ].length + ' ' + new Array(3).length + ' ' + new Array(3, 4).length"
    Ev "[3, 1, 10, 2].sort().join() + ' ' + [3, 1, 10, 2].sort(function (a, b) { return a - b; }).join() + ' ' + ['b', undefined, 'a'].sort().join()"
    Ev "[1, 2, 3].reverse().join() + ' ' + [1, 2, 3, 4, 5].slice(1, -1).join() + ' ' + [1, 2].concat([3, 4], 5).join()"
    Ev "(function () { var a = [1, 2, 3, 4, 5]; var r = a.splice(1, 2, 'x', 'y', 'z'); return a.join() + '|' + r.join(); })()"
    Ev "(function () { var a = []; a.push(1, 2); a.unshift(0); var p = a.pop(); var s = a.shift(); return a.join() + '|' + p + '|' + s + '|' + a.length; })()"
    Ev "(function () { var a = [1, 2]; a[5] = 6; var n = 0; for (var k in a) n++; a.length = 1; return n + ' ' + a.length + ' ' + a[5] + ' ' + (1 in a) + ' ' + (0 in a); })()"
    Ev "[null, undefined, 1].join() + '|' + [1, 2, 3] + '|' + ({}) + '|' + (null + '')"
    Ev "new Array(-1)"

    Out "== objects and functions"
    Ev "(function () { var o = { a: 1, 'b c': 2, 3: 'three' }; o.d = 4; delete o.a; var s = ''; for (var k in o) s += k + '=' + o[k] + ';'; return s; })()"
    Ev "({ x: 1 }).hasOwnProperty('x') + ',' + ({}).hasOwnProperty('toString') + ',' + ('x' in { x: 1 }) + ',' + ({ y: 2 }).propertyIsEnumerable('y')"
    Ev "Object.prototype.toString.call([]) + Object.prototype.toString.call(new Date(0)) + Object.prototype.toString.call(/a/) + ({}).toString()"
    Ev "(function () { function P(n) { this.n = n; } P.prototype.get = function () { return this.n * 2; }; var p = new P(21); return p.get() + ',' + (p instanceof P) + ',' + (p.constructor == P) + ',' + P.prototype.isPrototypeOf(p); })()"
    Ev "(function () { function mk() { var c = 0; return function () { return ++c; }; } var f = mk(); f(); f(); return f(); })()"
    Ev "(function () { return arguments.length + ':' + arguments[1] + ':' + typeof arguments; })(1, 'two', 3)"
    Ev "(function () { function f(a, b) { return this.v + a + b; } return f.call({ v: 1 }, 2, 3) + ',' + f.apply({ v: 10 }, [20, 30]) + ',' + f.length; })()"
    Ev "(function f(n) { return n <= 1 ? 1 : n * f(n - 1); })(5)"
    Ev "(function (a, b) { return a; }).toString()"
    Ev "new Function('a', 'b', 'return a * b')(6, 7)"
    Ev "(new Function('a', 'b', 'return a * b')).toString()"
    Ev "(function () { var x = 5; return eval('x * 2'); })() + eval('1 + 2')"
    Ev "(function () { eval('var q = 7'); return q; })()"
    Ev "(function () { var o = { a: 1, b: 2 }; with (o) { return a + b; } })()"
    Ev "[] instanceof Array"
    Ev "new Error() instanceof Error"
    Ev "new Error('x').toString() + ' ' + new Error(7, 'seven').number + ' ' + new Error('m').message + ' ' + new TypeError('t').name"
    Ev "(1, 2, 3) + ' ' + (void 0) + ' ' + (true ? 'y' : 'n')"
    Ev "Math.max.length + ' ' + parseInt.length + ' ' + typeof Math.max"

    Out "== statements"
    Ev "(function () { var s = 0; for (var i = 0; i < 10; i++) { if (i == 3) continue; if (i == 7) break; s += i; } return s; })()"
    Ev "(function () { var r = ''; outer: for (var i = 0; i < 3; i++) { for (var j = 0; j < 3; j++) { if (j == 1) continue outer; if (i == 2) break outer; r += i + '' + j + ' '; } } return r; })()"
    Ev "(function (x) { var r = ''; switch (x) { case 1: r += 'one'; case 'b': r += 'b'; case 'c': r += 'c'; break; default: r += 'other'; } return r; })('b')"
    Ev "(function (x) { switch (x) { default: return 'd'; case 2: return 'two'; } })(5)"
    Ev "(function () { var i = 0; do { i += 2; } while (i < 5); var j = 10; while (j > 3) j -= 4; return i + ',' + j; })()"
    Ev "(function () { var r = ''; try { r += 'a'; throw new Error(5, 'boom'); } catch (e) { r += e.number + ':' + e.description + ':' + e.message + ':' + e.name; } finally { r += '|f'; } return r; })()"
    Ev "(function () { try { undefinedfn(); } catch (e) { return (e.number & 0xFFFF) + ' ' + e.description + ' ' + e.name + ' ' + (e instanceof TypeError); } })()"
    Ev "(function () { try { var n = null; n.x = 1; } catch (e) { return (e.number & 0xFFFF) + ' ' + e.description; } })()"
    Ev "(function () { try { var o = {}; o.f(); } catch (e) { return (e.number & 0xFFFF) + ' ' + e.description; } })()"
    Ev "(function () { try { var o = { f: 1 }; o.f(); } catch (e) { return (e.number & 0xFFFF) + ' ' + e.description; } })()"
    Ev "(function () { try { throw 'str'; } catch (e) { return typeof e + e; } })()"
    Ev "(function () { function f() { try { return 1; } finally { gfin = 2; } } return f() + ',' + gfin; })()"
    Ev "(function () { try { try { throw 1; } finally { fin2 = 'f'; } } catch (e) { return e + fin2; } })()"

    Out "== dates (UTC)"
    Ev "Date.UTC(2020, 1, 29)"
    Ev "new Date(Date.UTC(2020, 1, 29, 13, 5, 7)).toUTCString()"
    Ev "new Date(Date.UTC(2020, 1, 29)).getUTCDay() + ' ' + new Date(Date.UTC(1969, 11, 31, 23, 59)).getUTCFullYear()"
    Ev "(function () { var d = new Date(Date.UTC(2020, 0, 31)); d.setUTCMonth(1); return d.getUTCMonth() + '/' + d.getUTCDate(); })()"
    Ev "(function () { var d = new Date(0); d.setUTCFullYear(2001, 2, 4); d.setUTCHours(5, 6, 7, 8); return d.getTime(); })()"
    Ev "new Date(2020, 0, 1).getFullYear() + ' ' + new Date(2020, 0, 1, 10, 20).getHours() + ' ' + new Date(99, 0).getFullYear() + ' ' + new Date(2020, 13, 1).getMonth()"
    Ev "Date.parse('Sat, 29 Feb 2020 13:05:07 UTC') + ' ' + Date.parse('Sat Feb 29 13:05:07 UTC 2020')"
    Ev "isNaN(new Date('garbage')) + ' ' + new Date(NaN)"
    Ev "typeof new Date() + ' ' + typeof Date() + ' ' + (new Date(5) - new Date(2))"

    Out "== values to the program"
    Ev "1"
    Ev "1.5"
    Ev "2147483648"
    Ev "-0"
    Ev "'s'"
    Ev "true"
    Ev "null"
    Ev "undefined"
    Ev "[1, 2]"
    Ev "({ a: 1 })"
    Ev "nothing_defined"
    Ev "x = 5"
    Ev "x.y.z"
    Ev "(1)()"
    Ev "new 5"
    Ev "1 +"
    Ev "var"
    Ev "'unterminated"
    Ev "a b"
    Ev "return 1"
    Ev "break"
    Ev "/* x"
    Ev "throw new Error(42, 'custom')"
    Ev "throw 'abc'"
    Ev "throw new Error('msg only')"
    Ev "ScriptEngine() + ' ' + ScriptEngineMajorVersion() + '.' + ScriptEngineMinorVersion()"

    Out "== statements and AddCode"
    Ex "var gv = 10"
    Ex "gv++"
    Ex "gv += 5; gw = gv * 2"
    Ev "gv + ' ' + gw"
    AddJs "function Fact(n) {" & nl & "  return n <= 1 ? 1 : n * Fact(n - 1);" & nl & "}"
    Ev "Fact(10)"
    AddJs "function Twice(a, b) { return a * 2 + b; }" & nl & "function NoRet() { }" & nl & "var counter = 0;" & nl & "function Count() { return ++counter; }"
    AddJs "function Bad( {"
    AddJs "var x = ;"
    AddJs "function Thrower() {" & nl & "  var a = 1;" & nl & "  null.f();" & nl & "}"
    On Error Resume Next
    Out "run " & V(sc.Run("Twice", 4, 1))
    ShowErr "run"
    Out "run sub " & V(sc.Run("NoRet"))
    ShowErr "run sub"
    sc.Run "Nope"
    ShowErr "run nope"
    Out "run few args " & V(sc.Run("Twice", 1))
    ShowErr "run few args"
    Out "run count " & V(sc.Run("Count")) & V(sc.Run("Count"))
    ShowErr "run count"
    sc.Run "Thrower"
    ShowErr "run thrower"
    On Error GoTo 0
    Out "procedures " & sc.Procedures.Count
    For Each p In sc.Procedures
        Out "  " & p.Name & " " & p.NumArgs & " " & p.HasReturnValue
    Next
    Out "proc by name " & sc.Procedures("Twice").NumArgs

    Out "== objects of the program"
    h.Name = "vb"
    sc.AddObject "host", h
    Ex "host.Name = host.Name + '+s'"
    Out "host name " & h.Name
    Ev "host.Hello('a', 2)"
    Ev "typeof host + ' ' + typeof host.Hello"
    Ex "host.Fail(3)"
    sc.AddObject "H2", h, True
    Ev "Hello('direct', 1)"
    Ev "Name"
    Set doc = CreateObject("Msxml2.DOMDocument.3.0")
    doc.loadXML "<r><i>a</i><i n='2'>b</i><i>c</i></r>"
    sc.AddObject "doc", doc
    Ev "(function () { var e = new Enumerator(doc.documentElement.childNodes), s = ''; for (; !e.atEnd(); e.moveNext()) s += e.item().text + ','; return s + doc.documentElement.childNodes.length; })()"
    Ev "doc.selectSingleNode('//i[@n]').getAttribute('n') + ' ' + doc.documentElement.nodeName + ' ' + doc.selectNodes('//i').item(2).text"
    AddJs "function vbaSum(a) { var v = new VBArray(a); return v.toArray().join('+') + '=' + v.ubound(1) + ',' + v.lbound(1) + ',' + v.dimensions() + ',' + v.getItem(1); }"
    arr(0) = 10: arr(1) = "x": arr(2) = 30
    On Error Resume Next
    Out "vbarray " & V(sc.Run("vbaSum", arr))
    ShowErr "vbarray"
    AddJs "function dt(d) { return typeof d + ' ' + new Date(d).getFullYear() + ' ' + (new Date(d)).getMonth(); }"
    Out "date " & V(sc.Run("dt", DateSerial(2020, 1, 2)))
    ShowErr "date"
    Out "vartype " & V(sc.Run("Twice", 2.5, "1"))
    ShowErr "vartype"
    On Error GoTo 0
    Set o = sc.Eval("({ a: 1, b: 'x', f: function (n) { return n * 2 + this.a; }, nested: { deep: true } })")
    Out "object " & TypeName(o) & " " & o.a & " " & o.b & " " & o.f(21) & " " & o.nested.deep
    o.a = 100
    Out "object a " & o.a & " " & sc.Eval("1") & " " & o.f(1)
    Set o = sc.Eval("[10, 20, 30]")
    Out "array " & TypeName(o) & " " & o.length & " " & o.pop() & " " & o.length
    Ev "(function (a, b) { return a + '/' + b; })"
    Ev "fx = function (a, b) { return a + '/' + b; }"
    On Error Resume Next
    Set o = sc.Eval("fx")
    Out "function " & TypeName(o) & " [" & o & "]"
    ShowErr "function"
    Out "codeobject " & sc.CodeObject.Fact(5) & " " & TypeName(sc.CodeObject) & " " & sc.CodeObject.gv
    ShowErr "codeobject"
    ' the names go to JScript as they are written (VB6: one spelling of a name for the whole project); JScript tells
    ' them apart by their case
    Out "case run " & V(sc.Run("Fact", 3))
    ShowErr "case run"
    Out "case run lower " & V(sc.Run("fact", 3))
    ShowErr "case run lower"
    Out "case codeobject " & V(sc.CodeObject.twice(1, 2))
    ShowErr "case codeobject"
    Out "case codeobject set " & V(sc.CodeObject.counter)
    ShowErr "case codeobject set"
    sc.CodeObject.Counter = 7
    ShowErr "case codeobject let"
    Out "case counter " & V(sc.Eval("counter + '/' + typeof Counter"))
    ShowErr "case counter"
    sc.AddObject "host", h
    Out "add again: " & Err.Number & " " & Err.Description
    Err.Clear
    On Error GoTo 0

    Out "== modules"
    Set m = sc.Modules.Add("Second")
    m.AddCode "function inSecond() { return 'in second ' + Fact(3); }"
    Out "modules " & sc.Modules.Count & " " & sc.Modules(2).Name
    On Error Resume Next
    Out "m.run " & m.Run("inSecond")
    ShowErr "m.run"
    Out "m.eval " & m.Eval("inSecond() + '!'")
    ShowErr "m.eval"
    On Error GoTo 0

    Out "== reset"
    sc.Reset
    Out "after reset: state " & sc.State & " procs " & sc.Procedures.Count & " modules " & sc.Modules.Count & " lang " & sc.Language
    Ev "gv"
    Ev "Fact(3)"
    Ev "typeof host"

    Out "== timeout"
    sc.Timeout = 300
    sc.AllowUI = False
    Ex "while (true) { }"
    Out "timeout " & sc.Timeout
    Close #f
End Sub
