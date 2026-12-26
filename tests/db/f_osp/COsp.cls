VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "COsp"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
' an OLE DB Simple Provider that writes each call made to it
Implements OLEDBSimpleProvider

Private mData() As Variant
Private mRows As Long, mCols As Long
Private mListeners As New Collection
Private mPolls As Long
Public Tag As String
Public Async As Boolean
Public FailOn As String
Public Quiet As Boolean

Private Sub Class_Initialize()
    gOspN = gOspN + 1
    Tag = CStr(gOspN)
    gOsps.Add Me
    WriteLog "    (osp" & Tag & " made)"
    mCols = 3
    ReDim mData(0 To 40, 0 To mCols)
    mData(0, 1) = "ID": mData(0, 2) = "Name": mData(0, 3) = "Born"
    Put1 1, 1, "Anna", #5/1/1990#
    Put1 2, 2, "Bill", #11/23/1985#
    Put1 3, 3, "Cleo", #2/14/2001#
    mRows = 3
End Sub

Private Sub Put1(ByVal r As Long, ByVal id As Long, ByVal nm As String, ByVal born As Date)
    mData(r, 1) = id: mData(r, 2) = nm: mData(r, 3) = born
End Sub

Private Sub L(ByVal s As String)
    If Quiet Then Exit Sub
    If gQuiet Then
        If Left$(s, 3) = "get" Or Left$(s, 4) = "find" Or Left$(s, 2) = "is" Then Exit Sub
    End If
    WriteLog "    osp" & Tag & "." & s
End Sub

Private Sub Fail(ByVal what As String)
    If LCase$(FailOn) = LCase$(what) Then
        L what & " raises 5000"
        Err.Raise 5000, "COsp", "provider failed in " & what
    End If
End Sub

Private Function VS(v As Variant) As String
    If IsNull(v) Then
        VS = "Null"
    ElseIf IsEmpty(v) Then
        VS = "Empty"
    ElseIf IsObject(v) Then
        VS = "<" & TypeName(v) & ">"
    Else
        VS = TypeName(v) & ":" & CStr(v)
    End If
End Function

Public Property Get Rows() As Long
    Rows = mRows
End Property

Public Function Cell(ByVal r As Long, ByVal c As Long) As Variant
    Cell = mData(r, c)
End Function

Public Function ListenerCount() As Long
    ListenerCount = mListeners.Count
End Function

' a change of the provider's own (not asked by the consumer): the listeners hear of it
Public Sub Poke(ByVal r As Long, ByVal c As Long, ByVal nv As Variant)
    Dim x As OLEDBSimpleProviderListener, v As Variant
    L "poke " & r & "," & c & " " & VS(nv)
    For Each v In mListeners
        Set x = v: x.aboutToChangeCell r, c
    Next
    mData(r, c) = nv
    For Each v In mListeners
        Set x = v: x.cellChanged r, c
    Next
    L "poke done"
End Sub

' rows of the provider's own: removed / added with the listeners told
Public Sub PokeDelete(ByVal r As Long)
    Dim x As OLEDBSimpleProviderListener, v As Variant, i As Long, c As Long
    L "pokedelete " & r
    For Each v In mListeners
        Set x = v: x.aboutToDeleteRows r, 1
    Next
    For i = r To mRows - 1
        For c = 1 To mCols
            mData(i, c) = mData(i + 1, c)
        Next
    Next
    mRows = mRows - 1
    For Each v In mListeners
        Set x = v: x.deletedRows r, 1
    Next
    L "pokedelete done"
End Sub

' an asynchronous provider: n more rows become available
Public Sub Arrive(ByVal n As Long)
    Dim x As OLEDBSimpleProviderListener, v As Variant, i As Long, r As Long
    For Each v In mListeners
        Set x = v: x.aboutToInsertRows mRows + 1, n
    Next
    For i = 1 To n
        r = mRows + 1
        Put1 r, r, "Row" & r, DateSerial(2000, 1, r)
        mRows = r
    Next
    L "arrive " & n & " rows=" & mRows
    For Each v In mListeners
        Set x = v: x.insertedRows mRows - n + 1, n
    Next
    For Each v In mListeners
        Set x = v: x.rowsAvailable mRows - n + 1, n
    Next
    L "arrive done"
End Sub

' an asynchronous download: n more rows, only rowsAvailable
Public Sub Grow(ByVal n As Long)
    Dim x As OLEDBSimpleProviderListener, v As Variant, i As Long, r As Long
    For i = 1 To n
        r = mRows + 1
        Put1 r, r, "Row" & r, DateSerial(2000, 1, r)
        mRows = r
    Next
    L "grow " & n & " rows=" & mRows
    For Each v In mListeners
        Set x = v: x.rowsAvailable mRows - n + 1, n
    Next
    L "grow done"
End Sub

Public Sub Complete(ByVal how As Long)
    Dim x As OLEDBSimpleProviderListener, v As Variant
    L "complete " & how
    Async = False
    For Each v In mListeners
        Set x = v: x.transferComplete how
    Next
    L "complete done"
End Sub

Public Function Dump() As String
    Dim r As Long, c As Long, s As String
    For r = 1 To mRows
        s = s & " ["
        For c = 1 To mCols
            s = s & IIf(c > 1, "|", "") & CStr(mData(r, c) & "")
        Next
        s = s & "]"
    Next
    Dump = mRows & ":" & s
End Function

Private Sub OLEDBSimpleProvider_addOLEDBSimpleProviderListener(ByVal pospIListener As MSDAOSP.OLEDBSimpleProviderListener)
    L "addOLEDBSimpleProviderListener " & (pospIListener Is Nothing)
    Fail "addOLEDBSimpleProviderListener"
    If Not pospIListener Is Nothing Then mListeners.Add pospIListener
End Sub

Private Sub OLEDBSimpleProvider_removeOLEDBSimpleProviderListener(ByVal pospIListener As MSDAOSP.OLEDBSimpleProviderListener)
    Dim i As Long
    L "removeOLEDBSimpleProviderListener " & (pospIListener Is Nothing)
    For i = mListeners.Count To 1 Step -1
        If mListeners(i) Is pospIListener Then mListeners.Remove i
    Next
End Sub

Private Function OLEDBSimpleProvider_getRowCount() As Long
    Fail "getRowCount"
    If Async Then
        mPolls = mPolls + 1
        If mPolls Mod 3 = 0 And mRows < 6 Then Grow 1
        If mRows >= 6 Or mPolls > 60 Then Complete IIf(mRows >= 6, 0, 1)
    End If
    OLEDBSimpleProvider_getRowCount = mRows
    L "getRowCount -> " & mRows
End Function

Private Function OLEDBSimpleProvider_getColumnCount() As Long
    Fail "getColumnCount"
    OLEDBSimpleProvider_getColumnCount = mCols
    L "getColumnCount -> " & mCols
End Function

Private Function OLEDBSimpleProvider_getRWStatus(ByVal iRow As Long, ByVal iColumn As Long) As MSDAOSP.OSPRW
    Dim r As OSPRW
    If iColumn = 1 Then r = OSPRW_READONLY Else r = OSPRW_READWRITE
    If iColumn = -1 Then r = OSPRW_MIXED
    OLEDBSimpleProvider_getRWStatus = r
    L "getRWStatus " & iRow & "," & iColumn & " -> " & r
End Function

Private Function OLEDBSimpleProvider_getVariant(ByVal iRow As Long, ByVal iColumn As Long, ByVal format As MSDAOSP.OSPFORMAT) As Variant
    Fail "getVariant"
    If iRow < 0 Or iRow > mRows Or iColumn < 1 Or iColumn > mCols Then
        L "getVariant " & iRow & "," & iColumn & "," & format & " -> out of range"
        Err.Raise 9
    End If
    If format = OSPFORMAT_FORMATTED Then
        OLEDBSimpleProvider_getVariant = CStr(mData(iRow, iColumn) & "")
    Else
        OLEDBSimpleProvider_getVariant = mData(iRow, iColumn)
    End If
    L "getVariant " & iRow & "," & iColumn & "," & format & " -> " & VS(mData(iRow, iColumn))
End Function

Private Sub OLEDBSimpleProvider_setVariant(ByVal iRow As Long, ByVal iColumn As Long, ByVal format As MSDAOSP.OSPFORMAT, ByVal Var As Variant)
    Dim x As OLEDBSimpleProviderListener, v As Variant
    L "setVariant " & iRow & "," & iColumn & "," & format & " " & VS(Var)
    Fail "setVariant"
    For Each v In mListeners
        Set x = v: x.aboutToChangeCell iRow, iColumn
    Next
    mData(iRow, iColumn) = Var
    For Each v In mListeners
        Set x = v: x.cellChanged iRow, iColumn
    Next
End Sub

Private Function OLEDBSimpleProvider_getLocale() As String
    L "getLocale"
    OLEDBSimpleProvider_getLocale = ""
End Function

Private Function OLEDBSimpleProvider_deleteRows(ByVal iRow As Long, ByVal cRows As Long) As Long
    Dim x As OLEDBSimpleProviderListener, v As Variant, r As Long, c As Long
    L "deleteRows " & iRow & "," & cRows
    Fail "deleteRows"
    For Each v In mListeners
        Set x = v: x.aboutToDeleteRows iRow, cRows
    Next
    For r = iRow To mRows - cRows
        For c = 1 To mCols
            mData(r, c) = mData(r + cRows, c)
        Next
    Next
    mRows = mRows - cRows
    For Each v In mListeners
        Set x = v: x.deletedRows iRow, cRows
    Next
    OLEDBSimpleProvider_deleteRows = cRows
End Function

Private Function OLEDBSimpleProvider_insertRows(ByVal iRow As Long, ByVal cRows As Long) As Long
    Dim x As OLEDBSimpleProviderListener, v As Variant, r As Long, c As Long
    L "insertRows " & iRow & "," & cRows
    Fail "insertRows"
    If iRow > mRows + 1 Then iRow = mRows + 1
    For Each v In mListeners
        Set x = v: x.aboutToInsertRows iRow, cRows
    Next
    For r = mRows To iRow Step -1
        For c = 1 To mCols
            mData(r + cRows, c) = mData(r, c)
        Next
    Next
    For r = iRow To iRow + cRows - 1
        For c = 1 To mCols
            mData(r, c) = Empty
        Next
    Next
    mRows = mRows + cRows
    For Each v In mListeners
        Set x = v: x.insertedRows iRow, cRows
    Next
    OLEDBSimpleProvider_insertRows = cRows
End Function

Private Function OLEDBSimpleProvider_find(ByVal iRowStart As Long, ByVal iColumn As Long, ByVal val As Variant, ByVal findFlags As MSDAOSP.OSPFIND, ByVal compType As MSDAOSP.OSPCOMP) As Long
    Dim r As Long, found As Long, ok As Boolean, cmp As Long
    found = -1
    For r = IIf(iRowStart < 1, 1, iRowStart) To mRows
        If VarType(val) = vbString Then
            cmp = StrComp(CStr(mData(r, iColumn) & ""), val, IIf(findFlags And OSPFIND_CASESENSITIVE, vbBinaryCompare, vbTextCompare))
        Else
            cmp = Sgn(mData(r, iColumn) - val)
        End If
        Select Case compType
            Case OSPCOMP_EQ: ok = (cmp = 0)
            Case OSPCOMP_LT: ok = (cmp < 0)
            Case OSPCOMP_LE: ok = (cmp <= 0)
            Case OSPCOMP_GE: ok = (cmp >= 0)
            Case OSPCOMP_GT: ok = (cmp > 0)
            Case OSPCOMP_NE: ok = (cmp <> 0)
        End Select
        If ok Then found = r: Exit For
    Next
    OLEDBSimpleProvider_find = found
    L "find " & iRowStart & "," & iColumn & "," & VS(val) & "," & findFlags & "," & compType & " -> " & found
End Function

Private Function OLEDBSimpleProvider_isAsync() As Long
    OLEDBSimpleProvider_isAsync = Async
    L "isAsync -> " & CLng(Async)
End Function

Private Function OLEDBSimpleProvider_getEstimatedRows() As Long
    If Async Then OLEDBSimpleProvider_getEstimatedRows = 10 Else OLEDBSimpleProvider_getEstimatedRows = mRows
    L "getEstimatedRows -> " & IIf(Async, 10, mRows)
End Function

Private Sub OLEDBSimpleProvider_stopTransfer()
    L "stopTransfer"
End Sub
