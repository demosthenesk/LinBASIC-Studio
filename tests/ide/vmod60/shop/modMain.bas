Attribute VB_Name = "modMain"
Option Explicit

Public Const SHOP_NAME As String = "Shop"

Public Function NewCustomer(ByVal Name As String) As CCustomer
    Set NewCustomer = New CCustomer
    NewCustomer.Name = Name
End Function
