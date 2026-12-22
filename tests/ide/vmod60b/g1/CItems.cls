VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "CItems"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6B2ABB79032A"
'Collection class CItems (generated)


'local variable to hold collection
'##ModelId=6B2ABB790347
Private mCol As Collection

'used when referencing an element in the collection
'vntIndexKey contains either the Index or Key, which is why
'it is declared as a Variant
'Syntax: Set foo = x.Item(xyz) or Set foo = x.Item(5)
'##ModelId=6B2ABB7A0068
Public Property Get Item(vntIndexKey As Variant) As CItem
Attribute Item.VB_UserMemId = 0
   Set Item = mCol(vntIndexKey)
End Property

'used when removing an element from the collection
'vntIndexKey contains either the Index or Key, which is why
'it is declared as a Variant
'Syntax: x.Remove
'##ModelId=6B2ABB7A003A
Public Sub Remove(vntIndexKey As Variant)
   mCol.Remove vntIndexKey
End Sub

'used when adding a new item to the collection.
'Syntax: x.Add xyz
'##ModelId=6B2ABB7903B4
Public Sub Add(Item As CItem, Optional Key As String, Optional Before As Variant, Optional After As Variant)
    If IsMissing(Key) Then
        mCol.Add Item
    Else
        mCol.Add Item, Key
    End If

End Sub

'used when retrieving the number of elements in the collection.
'Syntax: Debug.Print x.Count
'##ModelId=6B2ABB7903A5
Public Property Get Count() As Long
   Count = mCol.Count
End Property

'this property allows you to enumerate
'this collection with the For...Each syntax
'##ModelId=6B2ABB790385
Public Property Get NewEnum() As IUnknown
Attribute NewEnum.VB_UserMemId = -4
   Set NewEnum = mCol.[_NewEnum]
End Property

'creates the collection when this class is created
'##ModelId=6B2ABB790376
Private Sub Class_Initialize()
   Set mCol = New Collection
End Sub

'destroys collection when this class is terminated
'##ModelId=6B2ABB790369
Private Sub Class_Terminate()
   Set mCol = Nothing
End Sub
