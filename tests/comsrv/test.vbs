' Phase 21 oracle: a VBScript client of LbSrv1 (cscript //nologo test.vbs > vbs.txt)
Dim c, it, v, s, n
Set c = CreateObject("LbSrv1.CCalc")
WScript.Echo "typename: " & TypeName(c)
WScript.Echo "add: " & c.Add(2, 3)
c.Value = 7
WScript.Echo "default: " & c
WScript.Echo "calc: " & c.Calc(1.5) & " " & c.Calc(1.5, 3) & " " & c.Calc(1, 2, 10)
c.Mode = 2
WScript.Echo "mode: " & c.Mode & " " & c.Calc(4, 5)
WScript.Echo "sum: " & c.Sum(1, 2.5, "3")
On Error Resume Next
v = c.MakeArray(4)
WScript.Echo "array: " & LBound(v) & " " & UBound(v) & " " & TypeName(v)
WScript.Echo "array element: " & v(4) & " " & Err.Number & " " & Err.Description
Err.Clear
On Error GoTo 0
On Error Resume Next
c.Fail 2
WScript.Echo "err: " & Hex(Err.Number) & " " & Err.Source & " " & Err.Description
Err.Clear
On Error GoTo 0
WScript.Echo "hidden: " & c.MakeHidden("abc").Upper
Set it = c.Items
it.AddItem "one": it.AddItem "two"
s = ""
For Each v In it
  s = s & v & ","
Next
WScript.Echo "foreach: " & s & " count " & it.Count & " item " & it(2)
n = 21: s = "ab"
On Error Resume Next
c.Twice n, s
WScript.Echo "byref: " & Err.Number & " " & n & " " & s
Err.Clear
c.NoSuchMethod
WScript.Echo "missing: " & Hex(Err.Number) & " " & Err.Description
Err.Clear
Set v = CreateObject("LbSrv1.CGlobal")
WScript.Echo "global: " & v.Square(3) & " " & v.Greeting
WScript.Echo "end"
