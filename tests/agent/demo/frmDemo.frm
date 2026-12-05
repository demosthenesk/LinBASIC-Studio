VERSION 5.00
Object = "{F5BE8BC2-7DE6-11D0-91FE-00C04FD701A5}#2.0#0"; "AgentCtl.dll"
Begin VB.Form frmDemo
   Caption         =   "Demo"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   450
   ClientWidth     =   2000
   Begin AgentObjectsCtl.Agent Agent1
      Left            =   120
      Top             =   120
   End
End
Attribute VB_Name = "frmDemo"
Option Explicit
Private Sub Form_Load()
    Dim M As IAgentCtlCharacterEx, G As IAgentCtlCharacterEx
    Agent1.Characters.Load "Merlin", "merlin.acs"
    Agent1.Characters.Load "Peedy", "peedy.acs"
    Set M = Agent1.Characters("Merlin")
    Set G = Agent1.Characters("Peedy")
    M.MoveTo 300, 250
    G.MoveTo 600, 280
    M.Show
    G.Show
    M.Play "Greet"
    M.Speak "Hello! I am Merlin, running on LinBASIC Studio. This balloon should wrap over two lines."
    G.Think "I wonder what he is saying..."
End Sub
