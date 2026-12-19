Attribute VB_Name = "M2"
Option Explicit
Public BETATWO As Long
Public Const THETA8 As Long = 8
Public Enum EKappa
    Kappa10 = 1
End Enum
Public Declare Function Lambda11 Lib "kernel32" Alias "GetTickCount" () As Long
Public Declare Function Sleep2 Lib "kernel32" Alias "Sleep" (ByVal OmegaParam As Long) As Long

Public Sub Epsilon5()
End Sub

Public Sub Labelled()
ZLabel:
    Exit Sub
End Sub

Public Sub Decls()
    ReDim SIGMAARR(2) As Long
    Static TAUSTAT As Long
    Const UPS1 = 1, Ups2 = 2
End Sub

Public Sub Part2()
    Dim RHOONE As Long, x As Variant
    Out "k print " & o.print
    Out "k close " & o.CLOSE
    Out "k open " & o.open
    Out "k type " & o.TYPE
    Out "k input " & o.input
    Out "k line " & o.line
    Out "k get " & o.get
    Out "k error " & o.error
    Out "k date " & o.date
    Out "k string " & o.STRING
    Out "k end " & o.end
    Out "k seek " & o.seek
    Out "k lock " & o.LOCK
    Out "k me " & o.me
    Out "k new " & o.new
    Out "d sigmaarr " & o.sigmaarr
    Out "d taustat " & o.taustat
    Out "d ups1 " & o.ups1
    Out "d ups2 " & o.UPS2
    x = trim$(" a ")
    x = Err.Number
    Out "r mid m2 " & o.mId
    Out "a1 m2 " & o.alphaone
    Out "a2 m2 " & o.BetaTwo
    Out "a3 m2 " & o.GAMMATHREE
    Out "a7 m2 " & o.ETASEVEN
    Out "a4 m2 " & o.delta4
    Out "a13 m2 " & o.nu13
    Out "a15 m2 " & o.OmicronFifteen
End Sub
