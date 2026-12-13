Option Explicit
Global G As Integer

Function Shout (s As String) As String
    G = G + 1
    Shout = UCase$(s) & "!"
End Function
