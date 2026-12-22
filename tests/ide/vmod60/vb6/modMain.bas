Attribute VB_Name = "modMain"
Attribute VB_Ext_KEY = "RVB_UniqueId" ,"6B2AA4D3036B"
'
Option Base 0

Option Explicit

'##ModelId=6B2AA4D30398
Public Const SHOP_NAME As String = "Shop"

'##ModelId=6B2AA4D303A7
Public Function NewCustomer(ByVal Name As String) As CCustomer
    Set NewCustomer = New CCustomer
    NewCustomer.Name = Name
End Function
