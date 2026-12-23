Attribute VB_Name = "ModEnum"
Option Explicit
' Phase 62c: a lightweight object of COM made in memory of CoTaskMemAlloc (Matthew Curland's technique, as
' SimplyVBUnit's modIEnumerator): IEnumVARIANT whose vtable is AddressOf procedures, put into an object variable with
' CopyMemory, gone over by For Each; Release frees the block (CoTaskMemFree VarPtr(This))
Private Declare Function CoTaskMemAlloc Lib "ole32" (ByVal cb As Long) As Long
Private Declare Sub CoTaskMemFree Lib "ole32" (ByVal pv As Long)
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Sub ZeroMemory Lib "kernel32" Alias "RtlZeroMemory" (Destination As Any, ByVal Length As Long)
Private Declare Function VariantCopyInd Lib "oleaut32" (pvarDest As Any, pvargSrc As Any) As Long
Private Type GUIDT
    Data1 As Long
    Data2 As Integer
    Data3 As Integer
    Data4(0 To 7) As Byte
End Type
Private Type Wrapper
    pVTable As Long
    cRefs As Long
    Items As CItems
End Type
Private Type VTable
    Fn(0 To 6) As Long
End Type
Private mVT As VTable
Private mpVT As Long
Public Released As Long
Private Function FA(ByVal p As Long) As Long
    FA = p
End Function
Public Function NewEnum(ByVal Items As CItems) As IUnknown
    If mpVT = 0 Then
        mVT.Fn(0) = FA(AddressOf QI): mVT.Fn(1) = FA(AddressOf AddRef): mVT.Fn(2) = FA(AddressOf Release)
        mVT.Fn(3) = FA(AddressOf ENext): mVT.Fn(4) = FA(AddressOf ESkip): mVT.Fn(5) = FA(AddressOf EReset)
        mVT.Fn(6) = FA(AddressOf EClone)
        mpVT = VarPtr(mVT.Fn(0))
    End If
    Items.Reset
    Dim w As Wrapper, p As Long
    Set w.Items = Items
    w.cRefs = 1
    w.pVTable = mpVT
    p = CoTaskMemAlloc(12)
    CopyMemory ByVal p, ByVal VarPtr(w), 12
    ZeroMemory ByVal VarPtr(w), 12
    CopyMemory NewEnum, p, 4
End Function
Private Function QI(This As Wrapper, riid As GUIDT, pvObj As Long) As Long
    If riid.Data1 = 0 Or riid.Data1 = &H20404 Then
        pvObj = VarPtr(This)
        This.cRefs = This.cRefs + 1
    Else
        pvObj = 0
        QI = &H80004002
    End If
End Function
Private Function AddRef(This As Wrapper) As Long
    This.cRefs = This.cRefs + 1
    AddRef = This.cRefs
End Function
Private Function Release(This As Wrapper) As Long
    This.cRefs = This.cRefs - 1
    Release = This.cRefs
    If This.cRefs = 0 Then
        Released = Released + 1
        Set This.Items = Nothing
        CoTaskMemFree VarPtr(This)
    End If
End Function
Private Function ENext(This As Wrapper, ByVal celt As Long, prgVar As Variant, ByVal pceltFetched As Long) As Long
    If This.Items.MoveNext Then
        VariantCopyInd prgVar, This.Items.Current
        If pceltFetched <> 0 Then CopyMemory ByVal pceltFetched, 1&, 4
    Else
        ENext = 1
    End If
End Function
Private Function ESkip(This As Wrapper, ByVal celt As Long) As Long
    ESkip = 1
End Function
Private Function EReset(This As Wrapper) As Long
    This.Items.Reset
End Function
Private Function EClone(This As Wrapper, ppenum As Long) As Long
    EClone = &H80004001
End Function
