# LinBASIC Studio

<p align="center"><img src="ide/lbstudio/res/logo.png" alt="LinBASIC Studio" width="720"></p>

**A Visual Basic 6 compatible development environment for Linux and Windows.**

> **2.1.14: `TypeOf … Is` of a Variant that holds no object** (a Discord user's project, Kinex's Visia Compiler): as in VB6,
> `If TypeOf arg Is cString Then` with `arg As Variant` holding a String, a number, Empty, Null, an Error value or an
> array is False (it was run-time error 424 "Object required"), so a method that takes either a string or an object
> of its own class works - also `Not TypeOf`, a `ByVal` Variant, an element of a Variant array, `Is Object`, `Is
> Collection`. A Variant or an object variable that holds Nothing is error 91, as in VB6, and `TypeOf` of a String or
> a numeric variable is VB6's compile error "Type mismatch". Also: the [Windows](#windows) notes now name the Visual
> C++ 2015 runtime and KB3063858 for Windows 7 SP1 (how a Discord user got the IDE running there). New tests
> `tests/compile/c124`-`c126` (VB6 oracle).
>
> **2.1.13: Remote Server Files and Remote Automation** (Phase 65, VB6 Enterprise on Windows 7 the oracle).
> Project → Properties → Component → **Remote Server Files** now works: File → Make of an ActiveX EXE, DLL or control
> writes the `.VBR` and the `.TLB` next to the component, byte for byte as VB6 writes them (the same GUIDs given -
> Binary Compatibility against VB6's file - on Linux and Windows, 32 and 64-bit). The type libraries of all COM servers
> are now VB6's byte for byte too: the order of VB6's names, GUIDs and strings, VB6's custom data, `VB_HelpID`, the help
> file and context, the Enums and Types class by class (and no Enums of standard modules, which VB6 keeps private).
> New tools in the Tools menu (and on their own): **Client Registration** (`python3 -m lbstudio.clireg`, as VB6's
> CLIREG32, the same switches and the same registry) and the **Remote Automation Connection Manager**
> (`python3 -m lbstudio.racmgr`, as RACMGR32). The Package and Deployment Wizard puts the `.VBR` and `.TLB` of a remote
> server into the package with a **Remote Servers** page and a `register.cmd` that does what VB6's setup does with
> CLIREG32. On Windows the programs and servers of LinBASIC Studio talk to VB6's across computers through Remote
> Automation and DCOM with VB6's results (Windows 7 32 and 64-bit; `CreateObject(class, "SERVER")` now always asks that
> computer). Also fixed: Binary Compatibility of a win64 build against VB6's (win32) component.
> **On Linux too** (Phase 65 part 2): a program is a client of Remote Automation and of DCOM - `CreateObject` of a
> class registered for another computer (Client Registration, the Connection Manager) or `CreateObject(class,
> "SERVER")` reaches VB6's servers on Windows, with our own DCE/RPC, NTLMv2 (signing and sealing) and the packing of
> VB6's Automation proxy, and VB6's results; the account comes from a file of yours (see
> [Credentials on Linux](#credentials-on-linux)). New tool **Automation Manager** (Tools menu, `python3 -m
> lbstudio.automgr`): our own server of Remote Automation, as VB6's AUTMGR32 - on Windows `lbautmgr.exe` serves VB6's
> clients and ours with the COM classes of the computer, as the Connection Manager's policy allows; on Linux it serves
> the components of LinBASIC Studio. `/regserver` and `regsvr32` of a server of LinBASIC Studio now give a class's
> ProgID and CLSID its description (`VB_Description`), as VB6. On Windows, late-bound calls now pass their arguments
> as VB6 does (a variable by reference with its own type, a Variant variable as a Variant, anything else by value; an
> array never dimensioned as no array), and the classes of a server of LinBASIC Studio take named arguments, give
> the help file and context of an error and check the number of arguments as VB6's (errors 449, 450, 451).
> **Late binding and `Err.Raise` as VB6** (Phase 65 part 3, on every target): a variable given to a late-bound call
> (an element of an array and a field of a Type too) is passed by reference - the member writes into it at once, the
> same variable given twice is one, and what the member wrote stays when it fails; a ByRef parameter given a variable
> of another type, or a Variant variable, is error 13, and a value is converted as VB6's late binding converts it
> (Null is 13, `(obj)` is the object's default member). In native code the other operands of an expression with a
> late-bound call are evaluated before the call, as VB6's native code does (`x = o.F(a) + a` adds the old `a`); in
> P-code everything goes from left to right, and a variable is read in its place (also after an early-bound function
> that changes it). `Err.Raise` takes what it leaves out from `Err` when that was not cleared (the description,
> source, help file and context of an earlier error), and an error a server's member raises stays in the server's
> `Err`. The Automation Manager of Linux and the servers of LinBASIC Studio give VB6's error 13 for a ByRef argument of
> another type. See [Remote Server Files and Remote Automation](#remote-server-files-and-remote-automation).
> **The OLE DB Simple Provider** (Phase 66, VB6 and Microsoft's MSDAOSP on Windows 7 the oracle): a class that does
> `Implements OLEDBSimpleProvider` (Project → References → Microsoft OLE DB Simple Provider 1.5 Library, now the
> runtime's own - no file of it is needed - and the OLE DB Errors Type Library for `E_FAIL` ...) gives its data to ADO
> with `Provider=MSDAOSP;Data Source=Project.Class` - a data source class (`DataSourceBehavior = vbDataSource`) whose
> `GetDataMember` returns the provider - and through it to the ADO Data control and the bound controls (TextBox,
> DataGrid, MSHFlexGrid, DataList ...). The recordset asks the provider what Microsoft's MSDAOSP asks, in the same
> order (`getRowCount`, `getColumnCount`, `isAsync`, `addOLEDBSimpleProviderListener`, the columns, `getVariant` for
> each value read, `setVariant` at once, `insertRows` / `deleteRows` for AddNew / Delete, the provider's `find` for Find,
> `getEstimatedRows` and `transferComplete` of an asynchronous provider ...), with VB6's cursor types, field types and
> errors; the provider's listener events (`cellChanged`, `deletedRows`, `insertedRows`, `rowsAvailable`,
> `transferComplete`) reach the recordset and its bound controls. On Windows an ActiveX DLL of LinBASIC Studio is
> such a provider for VB6's programs and Microsoft's ADO (its data source classes answer msdatsrc's `DataSource`), and
> VB6's ActiveX DLLs are providers for the programs of LinBASIC Studio. The code window lists an implemented
> interface in its Object box and its members in the Procedure box, and writes the procedure VB6 writes. The new tests
> `tests/db` `d_osp1`, `d_osp2`, `f_osp` give VB6's output on Linux and on Windows 7 32 and 64-bit; `tests/ide`
> `t_osp66`. See [The OLE DB Simple Provider (MSDAOSP)](#the-ole-db-simple-provider-msdaosp).
> **Message Queuing - MSMQ** (Phase 67, VB6 and MSMQ of Windows 7 32 and 64-bit the oracle): Project → References →
> Microsoft Message Queue 4.0 Object Library is now the runtime's own (no file of it is needed; References, the
> Object Browser and IntelliSense have its classes, members and constants). On Windows the programs use the
> system's MSMQ through COM - early and late bound, the events of `MSMQEvent` (DoEvents of a program without forms
> now dispatches the messages of the thread, as VB6's), the errors as VB6 gets them. On Linux the runtime has the
> library itself: private queues of the computer in files of the user (several programs at once, every change
> atomic), transactional queues and transactions (`MSMQTransactionDispenser`, `MSMQCoordinatedTransactionDispenser`,
> `MQ_SINGLE_MESSAGE`, and the transaction of COM+ with `MQ_MTS_TRANSACTION`), `Send`, `Receive`, `Peek`,
> `PeekNext`, `PeekCurrent`, `ReceiveCurrent` and the cursor as MSMQ moves it, timeouts, `EnableNotification` with
> `Arrived` / `ArrivedError`, acknowledgements to an administration queue, `MaxTimeToReceive`, the dead-letter queue
> and the journals, `MSMQApplication`, `MSMQManagement`; a message's `Body` of every type MSMQ takes (a String, the
> numbers, a Byte array, an object of a Persistable class, an ADO Recordset) in MSMQ's own bytes; the errors with
> MSMQ's numbers, sources and texts; public queues and `MSMQQuery.LookupQueue` give the errors of an MSMQ of a
> workgroup. Error Lookup knows the MQ_ERROR_* values. Queues of other computers on Linux (Phase 67 part 2): a
> message sent to `DIRECT=TCP:address\private$\queue` or `DIRECT=OS:name\...` goes there over MSMQ's own protocol
> (TCP port 1801, as Windows' MSMQ sends it - express, recoverable and transactional messages, exactly once and in
> order), and with `LINBASIC_MSMQ_LISTEN` the runtime receives what the MSMQ of Windows (or another Linux computer)
> sends into the computer's own queues. On Windows an object of a Persistable class of a LinBASIC ActiveX DLL and
> the runtime's ADO Recordset can be a message's `Body` and come back (their `IPersistStream`), and
> `MSMQApplication.BytesInAllQueues` gives VB6's error 458 when it is used. The new tests `tests/comp` `c_mq67basic`,
> `c_mq67msg`, `c_mq67tx`, `c_mq67evt`, `c_mq67ack`, `c_mq67late`, `c_mq67obj`, `c_mq67net` give VB6's output on
> Linux and on Windows 7 32-bit (64-bit: the same but for MSMQ's own 64-bit differences, see Known differences);
> `tests/ide` `t_msmq67`. The code window now lists the WithEvents variables of a module in its Object box with
> their events (also those of a class of a type library). See
> [Message Queuing (MSMQ)](#message-queuing-msmq).
> **The Visual Component Manager writes VB6's `VCM.MDB`** (Phase 68, VB6's own VCM on Windows 7 the oracle): with
> Tools → Options → "Visual Component Manager: write to VB6's VCM.MDB" a VB6 repository opened in the VCM (Open
> Repository...) is no longer read-only - New Folder, Rename, Delete, Publish and Republish, Properties (description,
> keywords, annotations), Cut / Copy / Paste and Add to project (Usage Count) write the rows of the Microsoft
> Repository as VB6's VCM writes them (a new site per session, the objects, versions and relationships, the item's
> type, keywords - a keyword no item has any longer is deleted, as VB6 does -, the files and their cabinet), and items
> go between a `.lbvcm` and a `VCM.MDB` both ways with Copy and Paste. The rows are written by the runtime's own Jet
> engine (new: `lbdbinfo -jet-edit`): each action is one transaction - the file is written anew, read back and checked,
> and only then put in the place of the old one, so a failure leaves it as it was; while it works no other program
> can open it (on Windows VB6, Access and Jet get "file already in use", and a file they have open is not written).
> Before the first change of each session the file is copied to `vcm-backups` in the folder of the IDE's settings.
> VB6's VCM shows what LinBASIC Studio wrote, adds it to a project, and Jet's CompactDatabase accepts the file; the
> rows of ten actions (folders, publish, properties, rename, copy, cut and paste, delete) are VB6's VCM's row for row.
> A COM component (ActiveX Control, COM Server Library or Application: a LinBASIC Studio server or anyone's `.dll`,
> `.ocx`, `.exe`, `.tlb`) is published with the model of its type library that VB6's VCM adds - the library, its
> interfaces, coclasses, enums and records, every member, property, parameter and type, in the Repository's Type
> Information Model, numbered and related as VB6 does it -, so VB6's Browse Item Details shows it and VB6's Add to
> project extracts, registers and references the server from LinBASIC Studio's file; Republish and Cut / Paste of a
> folder are VB6's too (the publish of four servers, a republish and a folder moved: VB6's rows, but two values VB6's
> importer leaves unset). Without the option the `VCM.MDB` stays read-only, as before. `tests/ide` `t_vcm68`,
> `t_vcm68b`. See the Visual Component Manager in [Add-Ins and wizards](#add-ins-and-wizards).
>
> **The vtables of the classes of a COM server are VB6's** (VB6 on Windows 7 the oracle): a class of an ActiveX DLL,
> EXE or control now lays out its interface exactly as VB6 does - after IDispatch's (a user control's own) functions
> the Public variables in the order of their declarations (Get and Let; a Variant also Set; an object Get, an unused
> place, Set), then three places for each `Implements` line, then every Public procedure in the order of the source,
> each Property Get / Let / Set at its own place (Friend, Private and the procedures that implement an interface take
> none). Before, a class with `Implements`, an object variable or Property procedures not side by side put its members
> at other places than VB6, so a client compiled against VB6's type library of the same component (an early-bound
> VB6 client of a server rebuilt with LinBASIC Studio, a `.tlb` from VB6) called the wrong functions. The type
> library also takes VB6's DISPIDs of an empty `Class_Initialize` / `Class_Terminate` (not numbered), the spelling of
> each name VB6 keeps (the last one written in the project's code), a Variant variable's Let / Set taking a
> `VARIANT *`, and a referenced library's interface a class implements in its coclass. Two things a client of a server
> gets are VB6's now too: a `Collection` (`Public C As New Collection`) is VBA's `_Collection` (`Item`, `Add`,
> `Count`, `Remove`, `_NewEnum` by its vtable), and an object typed with a class of the server (`Public G As IShape`)
> is that interface. VB6 clients built by VB6 against VB6's servers of some 30 test classes give line for line the same
> output with LinBASIC Studio's servers on Windows 7 32-bit and 64-bit (32-bit servers), and a 64-bit client finds the
> same places in a 64-bit server. Binary Compatibility with a component an earlier LinBASIC Studio made keeps its
> places. `tests/comsrv` `vt`.
>
> **2.1.12: DHTML Applications** (Phase 61): File → New Project → DHTML Application and Project → Add DHTML
> Page, the DHTML Page Designer of VB6 - the page edited where it is shown (Qt WebEngine in design mode), the tree of
> its elements, VB6's toolbars and the 16 tools of the HTML tab with an ID of their own, the Properties window of the
> page and of an element, Save Mode (the HTML in the project or in an external file) -, `.Dsr` and `.dsx` files as VB6 and its
> designer write them (VB6 opens and makes LinBASIC Studio's projects; a page VB6 saved is kept byte for
> byte), the code window with the events of the page and its elements (a `Function ... As Boolean` where MSHTML's event
> returns a value), F5 and Make. At run time the page's class has VB6's `Document`, `BaseWindow`, `DHTMLEvent` and
> its elements by their IDs, and VB6's events: `Initialize`, `Load` while the page loads, the events of the elements,
> of `Document` and of `BaseWindow` with bubbling and cancelling, `Unload` and `Terminate` when the browser leaves
> the page; `PutProperty` / `GetProperty` (a `modDHTML` of LinBASIC Studio's own). On Linux the project is a program
> that shows its pages with Chromium and an emulation of Internet Explorer 11's DOM for the VB code; for Windows it is
> the ActiveX DLL VB6 makes, which Internet Explorer loads from the page, 32-bit and 64-bit. The new tests
> `tests/dhtml` give the lines of VB6's DLL in Internet Explorer 11 on Linux and from LinBASIC's DLLs in Internet
> Explorer 11 on Windows 7 32-bit and 64-bit; `tests/ide` `t_dhtml61`. Then (Phase 61 part 2, VB6 and its designer
> observed on Windows XP with IE 7 and on Windows 7 with IE 11): the tools insert VB6's own HTML and IDs, the tree
> labels its elements as VB6 (`Button1 INPUT ()`), the Properties window of an element and of the document is VB6's
> (`(Id)` and every property of the element's dispinterface that VB6 lists, changed as VB6 changes them), the page is
> saved as MSHTML saves it - the text of each start tag kept - as IE 11 or as IE 7 saves it (Tools → Options →
> Environment → DHTML Page Designer), an external `SourceFile` is handled as VB6 SP6 handles it, F5 of an ActiveX
> Document project works in the IDE of Windows and the 64-bit IDE shows the page in IE 11's 64-bit process; on Linux
> the focus events come after the code as in IE, cookies with `Expires` are kept from run to run and the pages have
> more of IE's DOM (`sourceIndex`, `uniqueID`, `removeNode`, `swapNode`, `replaceNode`, `pixelLeft` ...); new tests
> `tests/dhtml` `d61b_ie`, `tests/ide` `t_udoc61w`, `t_dhtml61w64`. And (Phase 61 part 3) the designer is WYSIWYG in
> the AppImage and in the IDE of Windows too (it edited the HTML text there): the AppImage carries PyQt6-WebEngine,
> the Python module of the Qt WebEngine it already had, and the win32 / win64 packages Qt WebEngine 5.15 for their
> PyQt5 (PyQtWebEngine), Windows 7 included. See [DHTML Applications](#dhtml-applications).
>
> **2.1.12: ActiveX controls of other `.ocx` files and the OLE container on Windows** (Phase 62, VB6 on
> Windows 7 the oracle). In the programs made for Windows (`win32`, `win64`) a foreign control is hosted as VB6
> hosts it: windowless when the control can be (the Forms 2.0 controls of `FM20.DLL` are drawn and get the mouse
> and the keys), Tab and Enter between it and the other controls, its properties saved in the `.frx` as a property
> bag, a stream or a storage - whichever the control writes - and read back from VB6's `.frx`. The **OLE container**
> edits its object in place inside the form (Word, WordPad, Paint: the server's toolbars and its menus, merged with
> the form's own), or in the window of its program (`DoVerb vbOLEOpen`, the object hatched), and has the
> **Insert Object** and **Paste Special** dialogs (`InsertObjDlg`, `PasteSpecialDlg`, `Action` 14 and 15),
> `Copy`, `Paste`, `PasteOK`, `HostName`, `Resize`, `Updated`, and the `.frx` of VB6 both ways. In the **IDE on
> Windows** the designer draws the real control, **Properties** on its context menu opens the control's own
> property pages, **Components → Browse** registers an `.ocx` that is not registered yet, and an OLE container drawn
> on a form opens Insert Object (its context menu: Insert Object, Edit, Open). **On Linux nothing changes:** a
> foreign ActiveX control and the OLE container are a box with the control's name and are not run; their `.frx`
> data is kept byte for byte, so a project made on Windows can be edited on Linux and built for Windows. To use
> them, build for Windows. New tests: `tests/ide` `t_frx62` (Linux) and `t_ax62w` (Windows); the Windows tests
> `tests/com` `f_ole62`, `f_olefrx`, `f_fm20`, `f_vbal`, `f_wmp` are run on Windows 7 against VB6. Then (Phase 62,
> part 2): an object in place on a form **with its own menus** merges them as VB6 does (`NegotiateMenus` of the form,
> `NegotiatePosition` of its top menus: Left, Middle, Right; the form's menu commands keep working while merged); the
> **keys** go to the object or control as in VB6 (the `TranslateAccelerator` of an in-process object in place - the
> Calendar control in an OLE container -, the access keys of ActiveX controls: a Forms 2.0 `Accelerator`); the
> **Insert Object** and **Paste Special** dialogs open where VB6 opens them and Paste Special lists the object on the
> clipboard; `Copy` / `Paste` as methods, `PasteOK` as VB6's; **lbvc** refuses at compile time a member a control of
> another `.ocx` does not have, as VB6 ("Method or data member not found": `vbalImageList1.Left`), when it has the
> control's type library; `UserControl.Parent` inside such a control is the form; vbAccelerator's ListView, Column
> TreeView and Drop-Down Form controls work. New Windows tests `tests/com` `f_olemenu`, `f_oledlg`, `f_axkeys`,
> `f_x62e`, `f_frxvb` and `tests/ide` `t_axreg62w` (Components → Browse registers an `.ocx`). Then (Phase 62,
> part 3): a control made with VB6 gets the program's **`App`** as VB6's own (`UIRunner1.Init(App)` of SimplyVBUnit's
> `.ocx`, which takes it `As App`, runs the program's tests as in VB6); the **`Err`** a VB6-made control leaves with its
> own error handling is the program's `Err` after the call, as with VB6 (they share one `Err` there: vbaListView6's
> `ListItems.Exists` leaves 9); SimplyVBUnit **compiled from its source** into a 32-bit Windows program no longer
> crashes (its lightweight enumerator, a block of `CoTaskMemAlloc` with a vtable of `AddressOf` procedures, is now
> the same object on Windows as on Linux); an ActiveX EXE started by the user keeps running while its forms are
> loaded; `For Each` lets its enumerator go when the loop ends, as VB6. New tests `tests/compile` `c123_lwenum`
> and the Windows test `tests/com` `f_svu2`. See
> [ActiveX controls of other .ocx files](#activex-controls-of-other-ocx-files) and
> [The OLE container control](#the-ole-container-control).
>
> **2.1.12: add-ins compiled by VB6 in the Windows IDE** (Phase 63, VB6 on Windows 7 the oracle). The IDE of the
> `win32` and `win64` packages lists the add-ins of the registry (`HKEY_CURRENT_USER\Software\Microsoft\Visual
> Basic\6.0\Addins`) and of `VBADDIN.INI` in the Add-In Manager, as VB6 does, and loads them: COM DLL add-ins made
> with VB6 (a Connect designer, or a class that `Implements IDTExtensibility2`) or with other tools, and ActiveX EXE
> add-ins. Such an add-in runs in a helper of the runtime, `lbaddinhost.exe`, which gives it the objects of VBIDE and
> the command bars as real COM objects - slot for slot as VB6's `VB6EXT.OLB` and the Office 8.0 library define them,
> so an add-in that binds early calls the right member - IDispatch for late binding, connection points for its
> `WithEvents` variables, the custom() arrays and the connect / disconnect modes of VB6, its forms modeless and modal,
> and its **tool windows** (`Windows.CreateToolWindow`: its user document in a dockable window of the IDE). VB6's own
> compiled add-ins - Wizard Manager, Resource Editor, Template Manager, the Class Builder and the other wizards, API
> Viewer, Add-In Toolbar, T-SQL Debugger, Visual Modeler, DTC Framework Registrar - load and add the same commands as
> in VB6; VB6's Class Builder also reads and updates the project (the members and attributes of the classes:
> `Member.Description`, `HelpContextID`, `StandardMethod`, `Hidden` ..., `VBComponent.ReadProperty` /
> `WriteProperty` as the `VB_Ext_KEY` lines of the file, as VB6 writes them). An add-in's dialogs and forms come to
> the front. A 32-bit add-in (all VB6 add-ins are) runs in the 32-bit helper from the 64-bit IDE too. **On Linux**
> these add-ins are not listed: they are Windows COM DLLs; use the add-ins of LinBASIC Studio (written in BASIC, see
> [Add-ins of your own](#add-ins-of-your-own)). New tests: `tests/ide` `t_comaddin63` and `t_members63` (all
> systems), `t_comaddin63w` and `t_msaddins63w` (Windows). See
> [Add-ins compiled by VB6](#add-ins-compiled-by-vb6-windows).
>
> And (Phase 63, part 2): all the add-ins of one bitness run in **one** `lbaddinhost.exe`, as VB6 has them all in its
> own process, so one add-in uses the object another gives its `AddIn.Object`; **VB4-style add-ins** (a class with
> `ConnectAddIn` / `DisconnectAddIn`) are connected as VB6 connects them - VB6's question "could not be loaded. Remove
> it from the list of available Add-Ins?", `VBIDE.Application` with its `AddInMenu` (`MenuItems`, `MenuLine`,
> `SubMenu`, `AfterClick`); `CodeModule` counts the lines as VB6 does, **without the members' `Attribute` lines**
> (`CountOfLines`, `Lines`, `Find`, `ProcStartLine` ..., the code pane's selection; the attributes follow their member
> through `InsertLines`, `ReplaceLine`, `DeleteLines`), and `VBComponent.SaveAs` is there; a **tool window comes back
> where it was** (docked or floating, its size) - floating the first time, as in VB6; the pictures VB6's own add-ins put
> on their commands (Wizard Manager, T-SQL Debugger) are **coloured** as in VB6 (`CopyFace` / `PasteFace` as Office does
> them in VB6's process); `VBBuildEvents` as VB6 fires them (`EnterRunMode` once a run, `EnterDesignMode` at its end,
> `BeginCompile` for File → Make). New tests: `t_codemodule63b`, `t_addins63b` (all systems), `t_comaddin63bw`
> (Windows; VB6 oracles DEV-63b).
>
> And (Phase 63, part 3): **the code window hides the members' `Attribute` lines** as VB6's does (Linux and
> Windows) - the file keeps them, written as they were read; the compiler's error lines, the debugger (the yellow line,
> breakpoints, Run to Cursor, Set Next Statement, the call stack), bookmarks, Find, Add Procedure, Tools → Procedure
> Attributes, the code pane of an add-in and Print use the lines the window shows, and an edit moves the attributes as
> VB6's code window does (a procedure cut and pasted, dragged or deleted loses them, also when Undo brings it back; a
> deleted `Property Get` gives them to its `Let`; a header typed over with another name keeps them under the new name);
> Tools → Options → Editor → "Show member Attribute lines" shows them again. **VB4-style add-ins** get VB4's
> `FileControl` events as VB6 fires them (`BeforeLoadFile`, `AfterNewProject`, `AfterAddFile`, `RequestWriteFile`,
> `AfterCloseFile` ...), and VB4's `FormTemplate` / `ControlTemplate` objects (`ProjectTemplate.ActiveForm`,
> `AddFormTemplate`, `ControlTemplates.Add`, `AddMenuTemplate`, `Properties`, `InsertFile`); `Member.StandardMethod`
> numbers the members as VB6 does (the procedures and properties together, lazily). New tests: `t_codewin63c`,
> `t_vb4tpl63c`, `t_dispid63c` (all systems), `t_vb4ev63cw` (Windows; VB6 oracles DEV-63c).
>
> And (third-party add-ins): **Smart Indenter for VB6** (free, Office Automation Ltd) works in the Windows IDE as in
> VB6 - its Smart Indent menu after Edit → Outdent and on the code window's context menu, its line in the Add-Ins menu,
> Indent on the Project window's context menus, Indent Procedure / Module / Project (the text VB6 gives, byte for byte),
> Undo Indenting, its options and its hot-keys (Ctrl+Shift+P / Ctrl+Shift+M). For that the IDE's own commands have
> **VB6's command bar Ids** (`Id`, `FindControl` - also `CommandBars.FindControl` and `Recursive` -, the Edit menu
> 30003, Outdent 14, Add-Ins 30038 ...), `FaceId` gives an add-in's command the picture of the IDE's command with that
> Id, `VBE.ActiveWindow` / `ActiveCodePane` stay the window in front while a menu or an add-in's hot-key has the
> focus, `InsertLines` / `ReplaceLine` keep a line label or line number at column 1 with the indent after it (as VB6),
> `CodeModule.Members(i)` counts as VB6 (the variables first, the events last - the other way round from `For Each`)
> and `Member.CodeLocation` counts a continued line as one, as VB6. An add-in's **`vbNullString`** (a NULL string)
> reaches the IDE as such: `Member.Description = vbNullString` leaves the description as it is (VB6 does; `""`
> deletes it), `ReplaceLine` / `InsertLines` refuse it and `AddFromString` does nothing with it, as in VB6; a
> late-bound call's arguments are changed to the types of the parameters first, as VB6's type library does
> (`Member.HelpContextID = "7"` is 7, `= "abc"` is error 13), and `InsertLines` / `ReplaceLine` / `DeleteLines` out of
> range give VB6's errors. New tests: `t_cmdbars3p` (all systems), `t_smartind3pw` (Windows, when the add-in is
> installed; VB6 oracles DEV-ADDINS). See [Tested third-party add-ins](#tested-third-party-add-ins).
>
> And (Phase 64): **the T-SQL Debugger** of VB6's Enterprise Edition, for the stored procedures of Microsoft SQL
> Server 7.0 and later, on Linux and Windows. The add-in "VB T-SQL Debugger" of the Add-In Manager gives Add-Ins →
> T-SQL Debugger... (VB6's "Visual Basic Batch T-SQL Debugger": Settings, Stored Procedure, Batch Query) and Tools →
> T-SQL Debugging Options...; the Data View's Debug... of a procedure, the Debug button of the SQL editor and the
> UserConnection designer's Debug Stored Procedure open the debugger too (with "Enter Unassigned Parameters" first).
> Its window is VB6's: the procedure and the procedures it calls in the combo box, breakpoints, Go, Step, Step Over,
> Run to Cursor, Stop, Restart, Local Variables (they can be changed), Global Variables and watches, the Call Stack,
> Temp Table Dump, the output of each statement (rows, PRINT, errors, "Return Value"), Safe (AutoRollback) Mode. With
> "Automatically step into Stored Procedures through RDO and ADO connections", **F8 on a line of the program that calls
> a stored procedure** through ADO or RDO opens the debugger on that call. VB6's debugger needs SQL Server's `SDI.DLL`
> and a DCOM call from the server back to the client; LinBASIC Studio's can work that way too (Phase 64 part 3, below)
> or need nothing on the server: it steps the procedure itself on its own connection (a TDS client of its own). New tests: `t_tsql64` (all systems), `t_tsql64s`
> and `t_tsql64d` (against a SQL Server: `LBVC_SQLSERVER`). See [The T-SQL Debugger](#the-t-sql-debugger).
>
> And (Phase 64 part 2): **ADO's `Recordset.NextRecordset`** (it gave Nothing before), as VB6's ADO 2.x gives it with
> SQL Server (VB6 oracles on Windows XP and Windows 7 against SQL Server 7.0): every result set of a batch or of a
> stored procedure, the closed recordsets of statements without rows with their `RecordsAffected`, Nothing after the
> last one (`Errors` then holds 265929 "No more results."), a new recordset object each time, the old one closed (a
> client cursor's stays open), error 3251 for a recordset that has no results to come (Jet, a recordset of the program,
> one closed or set apart from its connection) and 3219 during an edit. SQLOLEDB gives a closed result for each PRINT
> of a batch and the row counts of the statements in a procedure; MSDASQL gives what its ODBC 2 driver gives (an error
> after a rowset comes at the MoveNext that reaches its end). The messages of each result (PRINT, RAISERROR) are in
> `Connection.Errors` and the **InfoMessage** event (new); `Command` parameters `adParamOutput`, `adParamInputOutput`
> and `adParamReturnValue` work through ODBC (the values come when the recordset of `Execute` is closed, with
> `adExecuteNoRecords`, or at once for a procedure without rows - never through NextRecordset, as in VB6); a server
> cursor of SQLOLEDB over a batch fails at Open (SQL Server's 16938) as in VB6; another statement while results are
> pending works (MSDASQL: "Connection is busy" while a Command object is bound to the connection, as VB6's).
> `RecordsAffected` of an empty SELECT is 0, of a SELECT through Jet's OLE DB provider 0. The T-SQL Debugger's
> connection of a Windows login (the runtime's ADO) now shows every result set and the PRINT messages too. The Data
> View of the Windows IDE no longer lists an Access view under Stored Procedures. New tests: `tests/db` `d_nextrs64`
> (SQLOLEDB and MSDASQL against a SQL Server), `d_nextrsw64` (Windows only), `d_nextrsj64` (Jet, the Access driver).
>
> And (Phase 64 part 3): **the T-SQL Debugger through SQL Server's own debugging** (`sp_sdidebug`, `SDI.DLL`), as VB6's
> (VB6's own debugger the oracle, run on Windows XP against SQL Server 7.0): SQL Server steps the procedure and calls
> back a COM object of LinBASIC Studio's own (`lbsdicli.exe`, written from what the calls of VB6's debugger showed, no
> file of Microsoft's) for every statement; it then steps into **triggers** too, and the procedure runs once. The
> object can be registered on the SQL Server computer and pass the calls on over TCP, so **the Linux IDE** uses this
> mode as well (no Wine, no DCOM on the client). Tools → T-SQL Debugging Options... chooses the mode: Automatic (SQL
> Server's when it can, else LinBASIC Studio's own stepper, as before), SQL Server, or LinBASIC Studio. The output,
> the Call Stack, the Local Variables and the colours of the window are now VB6's ("Executing Query:", "SQLSTATE: text",
> fixed-width columns, "Return Value =  n"; a program's call stepped into: "Runtime Mode", no output, the window closes
> at the end). And **ADO's `Recordset.Save`** and **MSPersist** (VB6 oracle on Windows 7): `adPersistADTG` and
> `adPersistXML` to a file or to an `ADODB.Stream`, `Recordset.Open` of such a file or Stream (`Provider=MSPersist`, or
> no connection at all) with the changes it carries (Status, `Filter`, `CancelBatch`); the XML and the ADTG are
> written byte for byte as ADO's (in the tests' cases). A recordset of the program's own (`Fields.Append`) now has ADO's `Precision`,
> `NumericScale` and `Attributes`, `adNumeric` fields keep their decimals, `adChar` fields are padded, and its changes
> in batch mode are kept until `UpdateBatch`. New tests: `t_tsql64r` (the server mode, against a SQL Server that has
> `SDI.DLL`), `tests/db` `d_save64`; `d_nextrsj64` now saves and opens again too. See
> [The T-SQL Debugger](#the-t-sql-debugger) and [Saved recordsets](#saved-recordsets-recordsetsave-and-mspersist).
>
> And (Phase 64 part 4): **a program's call is debugged as VB6 debugs it** - with SQL Server's debugging the program's
> own connection runs `sp_sdidebug 'on'` (as VB6's add-in does, seen in an ODBC trace of VB6), SQL Server stops in the
> program's own call and the program gets its own results: the procedure no longer runs twice (LinBASIC Studio's own
> stepper still rehearses it, rolled back); and, as in VB6, the debugger opens on **any** stored procedure call of a
> program run from the IDE, not only on F8. **`UpdateBatch` of a saved recordset** sends its changes to the base table
> the file names once it has an `ActiveConnection` (Jet, SQL Server; conflicts as ADO's: error -2147217864, Status
> 2050, `adFilterConflictingRecords`), and opened with `Provider=MSPersist` it takes them as ADO does. A client cursor
> of Jet in batch mode keeps its changes until `UpdateBatch`; a SQL Server recordset's file has SQLOLEDB's metadata
> (`rs:basecatalog` ...). **`CancelBatch` with `Filter` / `Sort`**: a deleted row comes back where the view shows it;
> `adFilterPendingRecords` shows deleted rows, `CancelBatch adAffectGroup` / `adAffectCurrent` as ADO's. New tests:
> `t_tsql64e`, `tests/db` `d_save64b`, `d_save64s` (VB6 oracles: VB6 on Windows XP for the debugger, VB6 on Windows 7
> for ADO).
>
> **2.1.11**: **the Visual Component Manager and the Visual Modeler** (Phase 60), the two add-ins of VB6's
> Enterprise Edition that were grey in the Add-In Manager. The **Visual Component Manager** (View → Visual Component
> Manager, the toolbar button, loaded on startup as in VB6) keeps forms, classes, modules, user controls, projects
> and any other files in a repository with their descriptions, keywords and files: Publish (the wizard of VB6, also
> Project → Publish → Source Files / Build Outputs), Find, Add to project, Save to disk, folders, Cut / Copy /
> Paste. Its repository is a file of LinBASIC Studio's own (`.lbvcm`, SQLite); the `VCM.MDB` of VB6 opens too
> (read-only), with the files inside its cabinets. The **Visual Modeler** (load "Visual Modeler Add-In" and "Visual
> Modeler Menus Add-In" in the Add-In Manager, as in VB6; then Add-Ins → Visual Modeler) makes UML class
> diagrams of a project as VB6's does: the Reverse Engineering Wizard (classes, modules, forms, their members, the
> associations of members typed with a class, `Implements`), the Class Wizard, the class specifications, and the
> Code Generation Wizard, which writes the code with VB6's tags (`'##ModelId=`, `RVB_UniqueId`, `RelatedDoc`) and
> templates (our own text); models are saved as Rational Rose `.mdl` files that VB6's Visual Modeler opens, the
> `.mdl` files of VB6's Visual Modeler open here, and a diagram is exported as PNG or SVG. On Linux and Windows (also
> the 32-bit and 64-bit packages on Windows 7). New IDE tests `t_vcm60` and `t_vmod60` (VB6 oracle). See
> [Add-Ins and wizards](#add-ins-and-wizards). **Phase 60, part 2** closes what differed: Add to project of a COM
> server or an ActiveX control registers the files the Publish Wizard's COM page checked (on Windows with `regsvr32`,
> on Linux in LinBASIC Studio's folders of type libraries, which References, Components and the compiler read) and
> adds the reference or the control with VB6's messages; the Reverse Engineering Wizard assigns items by dragging
> them into a package; the Code Generation Wizard has VB6's Preview (Class, Property, Role and Method Options) and
> its four General Options with their effects, checked line for line against VB6's Visual Modeler for four
> combinations: Property Get / Let / Set of attributes and roles, VB6's error handlers of property procedures,
> Entry / Exit Code, `Static`, `Option Compare` / `Option Base`, arrays and collections of roles with a multiplicity,
> and "Generate new collection classes"; the class diagram has VB6's three columns (Unassigned classes on their
> package's diagram), and there are the Package Overview, component and deployment diagrams; a `.mdl`'s `properties`
> section is kept as it was. New IDE tests `t_vcm60b`, `t_vmod60b`. Also: on Windows, saving a file tries again
> for up to two seconds when another program (the search indexer, a virus scanner) holds it for a moment, where it
> failed with "Access is denied".
>
> **`Len()` / `LenB()` of a variable in the bounds of a `Dim`** (a Discord user's project): as in VB6, inside a
> procedure `Dim byBuffer(Len(ArtPollReply)) As Byte` takes the size of a variable of a Type at compile time (where
> it was "Constant expression required") - also `Static`, an expression (`Len(pk) + 2`, with a `Const`), numeric
> variables, parameters, an element of an array, a field (`pk.op`, `x.p.op`), `LenB()` of a fixed-length string and
> string literals and constants. Where VB6 refuses, the error is VB6's: "Constant expression required" for `Const X =
> Len(v)`, `Len()` of a fixed-length string or of a String, Variant or Object variable, a function or a local
> declared later; "Variable required" for a whole array or a numeric constant; VB6's own "Unexpected error (32809)"
> in a module-level `Dim` and in the bounds of a Type's field. New tests `tests/compile/c90`-`c122` (VB6 oracle).
>
> **2.1.10**: **wqweto's `InitAddressOfMethod` and VbVncServer** (Phase 59). An object of a class has VB6's
> vtable now - the slots of IDispatch, then the Public variables (two slots each, three for an Object or a Variant),
> the Public procedures in the order of the source, then all the others - so wqweto's Modern Subclassing Thunk finds
> a method's address where VB6 has it, and machine code, `DispCallFunc` and the thunks call it as VB6 calls it
> (stdcall, the object first, the HRESULT of an error and the value through the last argument; a `Friend` member
> through `InitAddressOfMethod` is error 97, as in VB6). The thunks that call such methods run on Linux and on
> 64-bit Windows - `InitFireOnceTimerThunk` (both versions), `InitSubclassingThunk`, `InitHookingThunk` - and on
> 32-bit Windows for the program's own forms, with `WH_CBT` that sees the program's windows being made with VB6's
> classes (`ThunderRT6FormDC`, `ThunderRT6ComboBox`, its `ComboLBox` and `Edit`). **VbVncServer** serves the desktop
> of Linux to any VNC client: the screen of X11 (XShm, the cursor of XFixes) or of Wayland (the ScreenCast portal
> and PipeWire, asked once: the portal's restore token), the pointer and the keys through XTEST or the RemoteDesktop
> portal, Raw, CopyRect, Zlib and Tight JPEG (WIC's JPEG / PNG encoders and wqweto's ZipArchive thunk done by the
> runtime). On Windows 7 it runs as VB6's build (GDI, no Desktop Duplication there): the picture, the click and the
> keys are the same. Also: `cHttpRequest`, `cHttpDownload` and `cRateLimiter` of VbAsyncSocket give VB6's lines on
> Linux and on Windows 7 32-bit and 64-bit (`UrlEscape`, `SHCreateStreamOnFile`); wqweto's PrintersCombo lists the
> printers on Linux (the item lists of the shell are memory a program can copy, and `DispCallFunc` reaches the
> Printers folder's `IShellFolder`, `IEnumIDList`, `IDataObject` and `IQueryInfo`); on Windows `CreateDC` of the
> display, `BitBlt` from it, `SetCursorPos`, `GetCursorPos` and `mouse_event` are Windows' own, and 64-bit Windows
> converts VB6's `INPUT`s for `SendInput`. See [Machine code (thunks)](#machine-code-thunks) and
> [The screen and the input of the desktop](#the-screen-and-the-input-of-the-desktop).
> Then (Phase 59 part 2): **wqweto's cWebView2** runs on 32-bit Windows as VB6's build - VBA's `Collection` answers
> through the vtable of `IVBCollection` (`_Collection`: `Item`, `Add`, `Count`, `Remove`, with VB6's errors), the
> type information of a program's object is an `ITypeInfo2` (WebView2's host objects ask `GetFuncIndexOfMemId`),
> what the program posts to its own windows waits for its own `PeekMessage` / `GetMessage` / `DispatchMessage`
> (and for the end of a call of a DLL), and an `IDispatch::Invoke` of the program gets its Variants as `VARIANT`s of
> 16 bytes (`VarPtr(v(0))` of an array of Variants). **VbVncServer** made for 64-bit Windows sends whole pictures,
> the pointer and the keys (a number of Winsock that is no address - `FIONREAD`, a length, a flag - stays a
> number; the numbers of `VarPtr` keep away from the memory of Windows and come back when the memory is freed), and
> the 32-bit one shows the first full picture as fast as VB6's (0.6 - 1 s against 0.8 s on Windows 7: `ArrPtr` of
> an array in a Type, the object variables a DLL may write, the map of `VarPtr` numbers). A **VB `ComboBox` made
> owner-drawn** by `SetWindowLong(GWL_STYLE, ... Or CBS_OWNERDRAWFIXED)` (wqweto's PrintersCombo) is drawn by its
> parent as in Windows: `WM_MEASUREITEM`, `WM_DRAWITEM` of its face and of its dropped list, `CB_SETITEMHEIGHT` /
> `CB_GETITEMHEIGHT`, `WM_COMMAND` with `CBN_DROPDOWN`, `CBN_CLOSEUP` and `CBN_SELCHANGE`; PrintersCombo shows the
> icons and the status line of each printer on Linux and on 32-bit Windows (where `GetClassNameW` now names the
> program's windows, `ImageList_Draw` draws the system's image lists on the program's DCs, and the `VarPtr` of an
> object variable is no longer taken for a place in the Type before it). Also: `WH_CBT` sees the controls of a
> UserControl too (a hook set in its `Initialize`), the events of a UserControl reach the `WithEvents` variables of
> classes, `DrawFocusRect` and `GetTextExtentPoint32W` work on the program's DCs, and `VBRT_PROF=file` profiles a
> slow program on Windows (see
> [Running compiled programs](#running-compiled-programs)).
>
> **The same Public Type in several modules** (a Discord user's project): a module that declares a Public Type
> uses its own, also for the Types of its fields and in `With BackBmp.Header` (LinBASIC took the first module's
> Type of that name, so `.biBitCount` was "method or data member not found"); `Module1.TypeName` names the Type of
> that module; another module that uses the bare name gets VB6's "Ambiguous name detected" when the Types differ
> (when they are alike, the first one, as before). New tests `tests/compile/c85`-`c89` (VB6 oracle).
>
> **2.1.9**: **Direct3D 11 on Linux** (Phase 58): programs that use Direct3D 11 - `d3d11.dll`, `dxgi.dll`
> and `d3dcompiler_47.dll` through `Declare` or through wqweto's type library VBD3D11 - run on Linux too, on
> DXVK (Direct3D 11 and DXGI over Vulkan) with vkd3d's HLSL compiler. The swap chain presents into the window the
> program gives (`Me.hWnd`, `Picture1.hWnd`) on X11 and on Wayland, the mouse and the keys go through the picture
> to the form, multisampling works where the Vulkan device lacks the count asked for (2 samples: the next one it
> has), and `D3D_DRIVER_TYPE_WARP` is the software rasterizer of Vulkan (lavapipe). VBD3D11's tutorials 1 to 10
> give the picture VB6 gives with WARP on Windows 7, read back from the render target and compared pixel for pixel
> (see [Direct3D 11](#direct3d-11)). Then (Phase 58b): **`D3DReflect`** - its `ID3D11ShaderReflection` and the
> constant buffers, variables and types of it, called through `DispCallFunc` as a VB6 program calls them (VBD3D11
> has no interface for them) - gives VB6's lines for the shaders of `d3dcompiler_47.dll`; `D3D11_CREATE_DEVICE_DEBUG`,
> the driver types, `ID3D11InfoQueue` and `DXGIGetDebugInterface1` answer as on Windows 7 without the SDK (VBD3D11's
> tutorials as shipped stop with `E_FAIL` there and here); the click and the key through the picture work under
> Wayland too; and the Direct3D 11 programs made for **Windows** (32-bit and 64-bit: VBD3D11's 32-bit records
> converted for the 64-bit DLLs, GDI+'s `BitmapData` of the texture loading in VB6's layout) give VB6's pictures
> pixel for pixel with WARP on Windows 7, the input and the reflection too. On the way: **ADODB.Stream** (text and
> binary, its character sets, as ADO's); `VarPtr` of an element of an array of Types with a fixed array or a String
> in them gives the array in VB6's layout (the vertex buffer of tutorial 9: `pSysMem = VarPtr(obj.vertexBuffer(0))`);
> a fixed array of two dimensions in a Type of a type library has VB6's bounds (C's `FLOAT m[3][4]` is
> `m(0 To 3, 0 To 2)`); a form made at another DPI gets VB6's size in pixels (VB6 rounds the corners of its client
> area: 2316 twips at `ClientTop` 456 are 155 pixels); `GetClientRect` of a control with a border gives the area
> inside it, and on Windows a DLL given the `hWnd` of such a control draws inside the border, as in VB6; 32-bit
> Windows: `DispCallFunc` given the `VarPtr` of a Type with a fixed array (an IID of 16 bytes) gets it in VB6's
> layout, an object passed `ByRef` to a method of an interface is that interface, and `TypeName` of a COM object
> with no type information is "Unknown"; 64-bit Windows: the byte count of `CopyMemory` / `ZeroMemory` /
> `FillMemory` is never taken for a `VarPtr` number (1048576 is one).
> Then: **the theme of a program's windows is the project's**, `Theme=Light|Dark|System` in the `[LinBASIC]`
> section at the end of the `.vbp` (as `Subsystem` and `CodePage`; VB6 opens, makes and saves such a project and
> keeps the section), chosen in **Project → Properties → Make → Theme**. **Light is the default**: a program shows
> the colors of Windows, as VB6 shows them, also on a dark desktop (before, every program followed a dark theme of
> the system); Dark is a dark set of the same system colors; System follows the theme of the computer where it runs.
> `LBVC_THEME=light|dark|system` still decides at run time. **A very big AutoRedraw picture** (a user control moved
> in twips on a form in pixels: 10200 x 11235 pixels, 458 MB) no longer fails with 480 "Can't create AutoRedraw
> image" in a 32-bit program where VB6 runs it (VB6 keeps the picture as a bitmap of GDI, outside the program's
> 2 GB): when there is no memory for all of it, the picture covers the size of the whole desktop - what can be on the
> screen at once - and drawing past that is clipped; its real hDC on Windows needs only the picture and the bits
> (no more copies of them); 480 stays for a picture that can't be made even so.
>
> **2.1.8**: **ActiveX Documents** (Phase 56): ActiveX Document DLL and EXE projects with their user
> documents (`.dob`), as VB6 makes them. On Linux the program is a document host of its own that opens the `.vbd`
> files, navigates between documents and web pages (Back, Forward) and asks "save changes?"; for Windows the
> project is also made as the COM server that Internet Explorer opens, as VB6's (32-bit and 64-bit). The events,
> `Hyperlink`, `Parent`, `PropertyChanged`, `AsyncRead`, the scroll bars and viewport, the menus and the `.vbd`
> file (the same bytes as VB6's) follow VB6; in the IDE the user document designer, Project → Add User Document,
> F5 into the host, the project templates and the ActiveX Document Migration Wizard, which makes the same `.dob`
> files as VB6's add-in. The tests give VB6's lines on Linux, Windows 7 32-bit and 64-bit and in Internet Explorer
> (see [ActiveX Documents](#activex-documents)). Then, checked against VB6 again: the document's menus are merged
> into Internet Explorer's menu bar by `NegotiatePosition`, as VB6's in IE 11; the data of a document project
> lives as long as its documents (VB6's server starts again between documents: the module-level variables, `Sub
> Main` again, `Class_Terminate` of the objects the modules held); the ActiveX Document EXE raises VB6's
> `ExitFocus` / `EnterFocus` around IE's "save changes?"; the documents open in Office Binder (Office 2000) with
> VB6's events (`Parent` is the Binder's `Section`); File → Make of a document project on Linux makes the host
> and the `.vbd` files as `lbvc` does; the Migration Wizard has VB6's own texts and Summary Report, and a new user
> document is saved with the same bytes as VB6's.
>
> Also since 2.1.7: **IIS Applications (WebClasses)** (Phase 57): the WebClass designer of VB6 (HTML Template and
> Custom WebItems, the tags of a template connected to WebItems and to custom events, `.Dsr` files as VB6 writes
> them), the IIS Application project template, and the WebClass at run time - `Request`, `Response`, `Session`,
> `Application`, `Server`, `BrowserType`, `ProcessTag` and the `WC@` tags, `URLFor`, `URLData`, `NextItem`,
> `BeginRequest` / `EndRequest`, `FatalErrorResponse`, `wcRetainInstance`, the errors of VB6's WebClass runtime and
> ASP's error pages. On Linux the project is a web server program of its own (HTTP, or FastCGI behind Apache or
> nginx); for Windows it is the COM DLL that IIS runs with VB6's `.asp` files, as VB6's. 75 requests to VB6's DLL
> under IIS 7.5 give the same responses, byte for byte, from LinBASIC's server on Linux and on Windows 7 and from
> LinBASIC's DLL under the same IIS (see [IIS Applications (WebClasses)](#iis-applications-webclasses)). Then
> (Phase 57b): requests at once, as IIS runs them - LinBASIC's DLL gives each thread of IIS its own copy of the
> project's data (one image of the DLL for each thread, as VB6's apartment-threaded DLL), and its own server serves
> them in worker processes with one `Application`; the 32-bit and the **64-bit** DLL under 64-bit IIS (a 64-bit
> `WebClassRuntime.WebClassManager` of LinBASIC's own where VB6's 32-bit `mswcrun.dll` cannot be loaded); the
> designer writes the template copy as VB6's does through MSHTML, with VB6's `TagType` of every kind of tag, Cut /
> Copy / Paste of Custom WebItems and Start IIS / Stop IIS; F5 in the IDE of Windows.
> **The form designer shows the controls inside a user control whose `ControlContainer` is True** (a user's library
> of modern controls on Discord: its cards and frames showed empty in the IDE, with only the containers drawn): the
> controls the `.frm` has inside its `Begin ... End` are in it, drawn on its picture, a new control drawn on it goes
> into it, and Save keeps them there, as VB6's designer (also in a container control of an `.ocx`). **A 32-bit
> Windows program no longer crashes** when a picture with `AutoRedraw` is made very big (a user control sized in
> twips on a form in pixels: 10200 x 11235 pixels) and the real device context of its `hDC` can't be made: the
> program's own one is used; when the picture itself can't grow, its `hDC` gives VB6's error 480 "Can't create
> AutoRedraw image".
>
> **2.1.7**: **MTS / COM+: real transactions, roles and object pooling** in the programs of LinBASIC Studio
> (Linux and Windows). The ADO connections and DAO databases that an object of a transaction opens - Jet files,
> SQLite files, the installable ISAMs, ODBC data sources - are enlisted in it, as SQL Server's under MSDTC, and the
> end of the transaction commits them all in two phases or rolls them all back: an aborted transaction leaves no
> change in any of them (a coordinator's log and the prepared copy of each Jet file finish a commit a program left
> between its phases). `BeginTrans` of an enlisted connection gives `XACT_E_XTIONEXISTS`, an object activated in a
> doomed transaction `CONTEXT_E_ABORTING`, `ContextInfo.GetTransaction` an object. The applications of COM+ - roles
> and their members, access checks, Just-In-Time activation, object pooling - are kept in `<Component>.complus` next
> to the program, which `lbvc --complus-admin` edits as Component Services edits the catalog and `lbvc --complus`
> turns into the same application in COM+ itself: `IsSecurityEnabled`, `IsCallerInRole` (and
> `CONTEXT_E_ROLENOTFOUND`), `SecurityProperty`, the `SecurityCallContext` with its identities, error 70 for a caller
> in no role of a component; `ObjectControl_CanBePooled`, `MinPoolSize` objects made when the application starts,
> `MaxPoolSize` and `CreationTimeout` (`CO_E_ACTIVATIONFAILED_TIMEOUT`). Checked against VB6 under COM+ 1.0 (Windows
> XP, with SQL Server 7 under MSDTC) and COM+ 1.5 (Windows 7), line for line, on Linux, 32-bit Windows 7 and XP and
> 64-bit Windows 7 (see [MTS and COM+](#mts-and-com)).
>
> **DirectPlay over a serial cable or a modem** (DirectX 7 and 8): the serial and modem connections of DirectPlay
> 4 and the serial and modem service providers of DirectPlay 8, with the frames of Microsoft's `dpmodemx.dll` and
> `dpnmodem.dll` on the line, over a serial port of the computer (Linux: `/dev/ttyS*`, `/dev/ttyUSB*` or the device
> in `VBRT_COMn`; Windows: `COMn`) and, for a modem, with the AT commands of a Hayes modem (dial, answer, hang up).
> Windows' dialogs (*Serial Connection*, *Serial Settings*, *Modem Settings* …), the service providers, devices,
> addresses, caps, errors and messages are dpnet's and dplayx's: a LinBASIC program and a VB6 program on Windows
> were host and client of each other over a null-modem cable and over two modems, and the tests give the lines of VB6
> (on Windows XP and 7) on Linux, 32-bit Windows 7 and 64-bit Windows 7 (see
> [serial and modem](#directplay-over-a-serial-cable-or-a-modem)).
>
> **JScript in the Script Control**: `Language = "JScript"` (or `"JavaScript"`, `"ECMAScript"`) works again, now
> with LinBASIC's own JScript engine - no jscript.dll, no Wine - on Linux and 64-bit Windows, as VBScript does since
> 2.1.0 (2.1.0 to 2.1.6 gave error 380 there, and with it MSXML's `msxsl:script` blocks in JScript). The language of
> JScript 5.8 (ECMAScript 3: closures, prototypes, `try` / `catch` / `finally`, labels, `with`, regular expressions,
> `Date`, `Math`, `eval`, `new Function`, the global functions) and JScript's own `ActiveXObject`, `GetObject`,
> `Enumerator` and `VBArray`; `AddObject` (with `AddMembers`), `AddCode`, `Eval`, `Run`, `ExecuteStatement`,
> `Procedures`, `CodeObject`, the `Error` object, `Timeout` and `Reset` as msscript.ocx gives them; a JScript
> object, array or function given to the program is a `JScriptTypeInfo` object whose members are its properties and
> methods. Checked against VB6 with Microsoft's msscript.ocx and jscript.dll (Windows 7) line for line, JScript's
> own ways included (its error numbers and texts, `[1,].length` = 2, `substr(-3)` from the start, `split` by a regular
> expression without empty strings, a named function expression that also declares its name).
>
> **The names and the errors of late binding, as VB6's**: a late-bound call gives `IDispatch::GetIDsOfNames` the name
> as VB6 spells it - VB6 keeps one spelling of each name for the whole project, that of its last declaration, else of
> its last occurrence - so a server that tells names apart by their case finds it (`sc.CodeObject.Fact(5)` of
> Microsoft's JScript on 32-bit Windows; LinBASIC's own JScript is case-sensitive now too: `sc.Run "fact"` and
> `sc.CodeObject.fact` of a function `Fact` are error 438, as in VB6). The error of a late-bound call is VB6's in
> every detail: only the `EXCEPINFO` of `DISP_E_EXCEPTION` counts (not `IErrorInfo`, not a deferred fill-in); its
> `scode` (else `wCode`) without a description becomes VB6's error for it (`DISP_E_UNKNOWNNAME` 438, so `sc.Run
> "Nope"` is 438 now), with a description it stays as it is; an HRESULT VB6 has no number for says "Method '~' of
> object '~' failed" when the object's type information knows the member, else "Automation error" and Windows'
> text; `HelpFile` / `HelpContext` come from the `EXCEPINFO`, else VB6's (1000000 + the number up to 746, 1000095
> above it, 1000440 for an HRESULT); `CallByName` gives 440 for an HRESULT VB6 has no number for. Checked against
> VB6 with a COM object that fails in each of these ways, the Script Control and MSXML (Windows 7, 32 and 64 bits;
> see [Errors](#errors)).
>
> **`TypeOf`, `TypeName` and MSXML's errors, as VB6's**: `TypeOf x Is MSXML2.Name` asks a COM object for the interface
> (`QueryInterface`), for a coclass its default interface, as VB6 does (`TypeOf doc Is DOMDocument` of Windows' MSXML
> is True now; `TypeOf doc Is FreeThreadedDOMDocument` too, as in VB6). An object of the program given to COM gives a
> COM client type information with its class's name, as VB6's objects do, so `TypeName(host)` in Microsoft's VBScript
> of the Script Control is "Host". A late-bound call asks `GetIDsOfNames` at every call, as VB6 does (an object whose
> names change - expando objects of JScript and of Internet Explorer's DOM - is called correctly; the cost is not
> measurable). The runtime's own MSXML (Linux) gives MSXML's errors as VB6 gets them: `HelpContext` 1000440, the
> texts and the marked part of a bad query of `selectNodes` as msxml3.dll's XSL patterns, msxml3.dll's XPath and
> msxml6.dll's XPath each give them (`Expected token ']' found 'eof'.`, `NodeTest expected here.`, `Invalid number of
> arguments.` ...), `msxml6.dll`'s own texts and source for a document of version 6.0, `transformNode(Nothing)` error
> 5, the parse errors of an unfinished document (`The following tags were not closed: a, b.`) - checked against VB6
> with Microsoft's MSXML on Windows 7 (some 1500 lines of tests).
> **The resource file of the project is in the program, as VB6 links it** (GitHub issue #14). A Windows program made
> by the bundled Tiny C Compiler (LinBASIC Studio on Windows, the AppImage without mingw-w64) had no resources at all,
> so `DialogBoxParam(App.hInstance, 101, ...)` of a dialog of the `.res` (`ResFile32`) gave -1 and error 1812: every
> resource of the `.res` is now in the `.exe` with its type, name and language (also in an ActiveX DLL / OCX, beside
> its type library), as in the builds of mingw-w64. On Linux the program's module (`App.hInstance`,
> `GetModuleHandle(vbNullString)`) has them too: `FindResource` / `FindResourceEx` / `LoadResource` /
> `LockResource` / `SizeofResource` / `LoadString`, and the **dialog boxes of user32** - `DialogBoxParam`,
> `DialogBoxIndirectParam`, `CreateDialogParam`, `CreateDialogIndirectParam` (A and W) of a `DIALOG` or `DIALOGEX`
> template (by number, name or "#105"), the program's dialog procedure (`AddressOf`) with `WM_INITDIALOG` (its
> lParam, the focus on the first tab stop, an Edit's text selected), the notifications of the controls
> (`EN_UPDATE` / `EN_CHANGE` / `EN_SETFOCUS` / `EN_KILLFOCUS`, `BN_CLICKED`), Enter (the default push button), Esc
> and closing the window (`WM_COMMAND IDCANCEL` of `DefDlgProc`), `EndDialog`'s result, `GetDlgItemText` /
> `SetDlgItemText`, `GetDlgItemInt` / `SetDlgItemInt`, `CheckDlgButton` / `IsDlgButtonChecked` /
> `CheckRadioButton`, `MapDialogRect` (MS Shell Dlg 8: 6 x 13 pixels per 4 x 8 dialog units, as Windows 7),
> `IsDialogMessage`, `DefDlgProc`; a missing dialog gives -1 and error 1814, as Windows. Checked against VB6 on
> Windows 7 (test `tests/forms/f_resdlg`). VB6 itself does not align the data of the resources it links: a dialog
> whose data lands on a 2-byte boundary fails in VB6's `.exe` (-1); LinBASIC aligns them, so it opens. Fixed on the
> way (Linux): `DestroyWindow` / `InvalidateRect` / `UpdateWindow` of a window of the program's class that has
> controls of the classes of Windows (an Edit, a Button made by `CreateWindowEx`) wrote past those controls.

> **2.1.6**: **Replication: the changes of the design reach the replicas.** A Design Master records each change
> of its design in `MSysSchChange` as Jet 4 records it - a new table, a table made replicable or local later
> (`Replicable = "T"` / `"F"` on a TableDef), a field added (`ALTER TABLE ... ADD`, `Fields.Append`), dropped or
> changed (`ALTER COLUMN`), a field or table renamed, an index created or dropped, a relationship, the properties
> `DefaultValue`, `Required`, `ValidationRule`, `Description` - and `Synchronize` carries them to the replicas in both
> directions (and from a replica to a replica of it), as VB6 does: Jet opens the replicas LinBASIC changed and its
> design changes reach LinBASIC's replicas. A new field gets Jet's `OrdinalPosition` (the next after the fields there,
> also after a dropped one), a Memo or OLE Object field its generation field `Gen_<field>`, and a replica refuses
> design changes with 3452. **`PartialReplica` of a relation**: in a partial replica, `Relation.PartialReplica = True`
> brings the records of the related table that belong to the records of the filter (through several relations too);
> `PopulatePartial` and `Synchronize` follow it; a full replica gives 3478. `dbRepSyncInternet` without an Internet
> Synchronizer gives Jet's 3685 ("Invalid HTTP address."), and an `http://` address without it 3125. New tests
> `tests/db/d_rep53`, `d_rep53b` (VB6 oracles; the same output from win32 and win64 builds on Windows 7 and win32 on
> Windows XP). **JRO** (Microsoft Jet and Replication Objects 2.6): `JRO.Replica` (`CreateReplica`, `MakeReplicable`,
> `Synchronize` direct and indirect, `PopulatePartial`, `Filters`, `GetObjectReplicability` /
> `SetObjectReplicability`, `ConflictTables`, `ReplicaType`, `Visibility`, `Priority`, `RetentionPeriod`,
> `DesignMasterId`) and `JRO.JetEngine` (`CompactDatabase`, `RefreshCache`), with the provider's errors VB6 gets.
> **Indirect synchronization**: `Synchronize "<Synchronizer>", , jrSyncModeIndirect` exchanges the changes with a
> replica managed by Microsoft's Synchronizer (Replication Manager 4.0) through the dropboxes, in the messages that
> Synchronizer writes and reads (`repXXXX.msg` + `repXXXX.mdb`), and `lbrdsd -Y replica.mdb` is LinBASIC's
> Synchronizer for the exchanges the Synchronizers of others begin. **The replication of Jet 3.5** (DAO 3.51,
> `dbVersion30`): `Replicable` on a Jet 3 database, `MakeReplica`, `Synchronize` with Jet 3.5's system tables,
> fields, lineages, record-level conflicts and design changes; VB6 and LinBASIC Studio synchronize each other's Jet 3
> replicas. Setting `Attributes` of a field already in an index's `Fields` gives 3219, as in VB6. New tests
> `tests/db/d_rep53j`, `d_rep53e` (VB6 oracles; the same output on Windows 7 win32 and win64 and Windows XP win32).
> **Internet synchronization**: `dbRepSyncInternet` / `jrSyncModeInternet` exchange the changes over `http://`
> with the Internet Synchronizer of Replication Manager 4.0 on IIS (the dropbox by HTTP or anonymous FTP, the
> messages with their CRC, the databases MSZIP-compressed, the first contact of a replica the server does not know),
> and **`lbrdsd -Y -w PORT`** is an Internet Synchronizer that VB6 (Jet 4) and LinBASIC programs synchronize with.
> **Schedules**: `lbrdsd -Y` begins the exchanges of the schedules of `MSysSchedule` as Microsoft's Synchronizer
> does (`Scheduled`, `ExchangeType` 131076, `LastScheduledExchange`). Indirect exchanges make one generation for
> each generation they bring and log them as Jet does, a conflict goes in the next generation of the replica that
> recorded it, `MakeReplica` keeps the conflict tables, and `lbrdsd` writes a replica back only when it changed.
> Jet 3.5 replicas give Jet's errors in indirect and Internet exchanges and through Jet 4 (3703),
> `CreateObject("DAO.DBEngine.35")` is DAO 3.51's engine, and `db.Close` twice (and the other objects of DAO closed
> twice or after their workspace) gives 3420, as in VB6. The test runner starts the Synchronizers a test names
> (`sync.txt`). New tests `tests/db/d_rep53n` (Internet), `d_rep53i` (indirect), `d_rep53s` (schedule), `d_rep53x`
> (closed objects, Jet 3.5) - VB6 oracles with Replication Manager 4.0's Synchronizers on Windows 7 (IIS 7.5) and
> XP; the same output from lbrdsd on Linux and from win32 and win64 builds on Windows 7 and win32 on Windows XP.
> **VbAsyncSocket's TLS on 64-bit Windows is about as fast as on 32-bit Windows.** The runtime's own cryptography,
> which answers the x86 thunk of `mdTlsThunks` there (and on Linux with `VBRT_TLS_OWN=1`), now works in 64-bit words,
> with windows of 4 bits for its exponents and scalars, tables of the generator's multiples for P-256 / P-384, the
> CRT for RSA's private key (`RsaCrtModExp`), X25519 in radix 2^51, AES with T-tables and GHASH with 4-bit tables, and
> gives the same bytes as before (checked against the old code and OpenSSL). On 64-bit Windows 7 in-memory handshakes
> went from 25 to 260 a second with RSA-2048 and from 186 to 427 with P-256, and the data of a connection from 6 to
> 38 MB/s. Fixed: a 64-bit program could crash in `CertCloseStore` now and then (test/Secure): a certificate store
> whose address fell in the range of the runtime's numbers for `VarPtr` was taken for one of them; the handles that
> crypt32, ncrypt, advapi32 and bcrypt give a program now stay handles.

> **2.1.5**: **New workgroup files, and Jet's HTML and Lotus 1-2-3 ISAMs.** ADOX's `Catalog.Create` with
> `Jet OLEDB:Create System Database=True` makes a workgroup file (`.mdw`) as Jet 4 makes it: the accounts `admin`,
> `Creator` and `Engine`, the groups `Admins` and `Users`, the queries `MSysUserList`, `MSysGroupList` ..., with Jet's
> errors (-2147217897 when the file is there, a folder that is not there, an `Engine Type` of Jet 3); VB6 (DAO 3.6)
> logs in to it and sees its accounts, and DAO (`SystemDB`, `CreateWorkspace`, `Users`, `Groups`) uses it. The Visual
> Data Manager has **Utility > Workgroup Administrator** (Create..., Join...). DAO's `Users`, `Groups`, `User.Groups`
> and `Group.Users` are read once per workspace and in the order Jet gives them (by name; an `Append` at the end), and
> deleting the built-in `admin` is error 3032, as in VB6. **`HTML Import;` and `HTML Export;`**: the tables of an
> HTML file are read as Jet reads them (by `<CAPTION>` / `<TITLE>`, header rows, `colspan` / `rowspan`, Jet's guess
> of the types over 25 rows, read-only: 3073 / 3086 / 3370), and `SELECT INTO` / `CREATE TABLE` write HTML files and
> `schema.ini` byte for byte as Jet writes them (the numbers, currency and dates of the regional settings, write-once
> tables, 3251 / 3027 / 3370 as Jet). **`Lotus WK1;`, `Lotus WK3;`, `Lotus WK4;`**: worksheets and named ranges are
> tables; WK1 and WK3 files are read and written (new tables, `INSERT`, `DROP TABLE`, the `.INI` of the types Jet
> keeps beside them) as Jet writes them, `UPDATE` / `Edit` give 3164, `DELETE` 3617, a named range with cells below
> it 3434, and WK4 is read-only (3251), as in Jet 4. **Paradox 7.x** gives Jet 4's errors without the Borland Database
> Engine (3044 for a folder that is not there, then 3219). All of it through DAO (`OpenDatabase`, linked tables,
> `[Lotus WK1;DATABASE=...]` in SQL) and ADO (`Extended Properties`). VB6/Jet opens the files LinBASIC writes and
> LinBASIC reads Jet's with the same results. New tests `tests/db/d_mdw52`, `d_html52`, `d_lotus52`, `d_isam52`,
> `d_rev52` (VB6 oracles; the same output from win32 and win64 builds on Windows 7 and win32 on Windows XP).
> **An Enum and a variable of the same name in one module** (`Private Enum Mode` beside `Private Mode As Long`)
> compile as in VB6: the name is the Enum, so `Mode.First` is its member (in `Select Case` too); `Mode = 1` is
> "Expected variable or procedure, not enum type" and `"x" & Mode` a type mismatch, as VB6's Make gives them. An Enum
> of the module wins over a Public variable of another module; a local or form-level variable hides an Enum of a wider
> scope (`Invalid qualifier`). A procedure that is not defined is "Sub or Function not defined" also without
> `Option Explicit`, as VB6 says. **Choosing an item of a ComboBox** with a text box (Style 0) selects its text, as
> Windows does. New tests `tests/compile/c75`–`c84` (VB6 oracle).

> **2.1.4**: wqweto's **VbAsyncSocket on 64-bit Windows**, as on 32-bit Windows and Linux: `cAsyncSocket`
> (its Modern Subclassing Thunk, its `ObjPtr` in `GWL_USERDATA`, its events and `Sync...` calls) and `cTlsSocket`
> with each of its TLS modules, as a client and as a server. A 64-bit program gives the 64-bit `ws2_32` and `crypt32`
> the layouts they need from the Types of VB6 (32-bit `WSADATA`, `HOSTENT`, `FD_SET`, `ADDRINFO`, `CERT_CONTEXT`,
> `CERT_CHAIN_CONTEXT`, `CRYPT_DATA_BLOB` ... and back), and the x86 thunk of `mdTlsThunks` (X25519, P-256 / P-384,
> ChaCha20-Poly1305, AES-GCM / CBC, RSA) is done by the runtime itself. `test/Secure` downloads over TLS on 64-bit
> Windows 7 and the `Winsock-simple` server and client talk over http and https, with the output of VB6. Window,
> GDI and other handles in the `Long` arguments of a `Declare` of a 64-bit program stay the handles they are. On
> Windows the cleanup thunk of a `cAsyncSocket` closes its socket when the object goes, as wqweto's thunk does (the
> runtime called `DestroyWindow` with it).
> Fixed: VbAsyncSocket on Linux stopped with error 5 in 2.1.3 (`GetProcAddress` by ordinal), and on 32-bit Windows
> its TLS server test crashed when an object was given through `ObjPtr` (`__vbaObjSetAddref`).
> **Remote Data Services: `https://`, the handler of the server, asynchronous `Refresh` and business objects**, with
> the output of VB6 against IIS 7.5 and `msadcs.dll` (Windows 7): `RDS.DataSpace` and `RDS.DataControl` reach
> `https://` servers (Linux: OpenSSL; Windows: WinINet, as MDAC), with MDAC's errors for a certificate the computer
> does not trust (12045), one of another name (12038) and a server that is not there. `DataControl.Handler`
> (`"MSDFMAP.Handler,rds.ini"`) goes to the server; `Connect` goes as MDAC sends it, and an `SQL` the server refuses as
> a command is tried again as `{ call ... }` and `select * from ...` (a table or a saved query by its name).
> `ExecuteOptions = adcExecAsync` (the default) makes `Refresh` return at once with `ReadyState` 2: the rows come with
> `onreadystatechange` (4) when the program calls `DoEvents` or waits in its forms, a failure with `onerror`; while it
> waits the other members give error 4113, and `Cancel` gives it up. `DataSpace.CreateObject` of a business object
> calls its methods on the server, with `ByRef` arguments given back, recordsets both ways and the object's errors.
> The server **`lbrdsd`** speaks https (`-s PORT -c cert.pem -k key.pem`), has MSDFMAP.Handler with its customization
> files (`-i FOLDER`: `msdfmap.ini`, `[connect]`, `[sql]`, `[userlist]`, `[logs]`) and IIS's safe mode (`-S`), and
> **`lbvc --rdsd MyObjects.vbp`** makes a server with the classes of an ActiveX DLL as its business objects. VB6
> programs and LinBASIC programs work with it as with IIS. New tests `tests/db/d_rds51`, `d_rds51s` (VB6 oracle).
> Fixed: a disconnected ADO recordset that gets its `ActiveConnection` again writes its changes with `UpdateBatch`
> (they were lost); a connection string with no `Provider` is MSDASQL's, its `Data Source` the name of a DSN, as in VB6
> (it opened a file); Jet's text for `WHERE ID =` with nothing after the `=`.
> **Components from folders, without registration**: `CreateObject`, `New Lib.Class` and `Controls.Add` also find a
> class in the components of the program's folders - its own folder, `bin` and `plugins` in it, or the folders a file
> `<program>.components` next to it lists - so libraries can be shipped and updated without registering them or
> making the program again, and a folder per version chooses the version. On Windows (32 and 64 bits) these are the
> DLL / OCX files themselves, VB6's or LinBASIC's: the type library inside each names its classes, made through
> `DllGetClassObject` - late bound, through an interface they implement, with `New` and as controls of
> `Controls.Add`. On Linux they are **plug-ins**: an ActiveX DLL or control project built with `lbvc --plugin`
> (`<Project>.so`), which a program built with `lbvc --plugin-host` (`[LinBASIC] PluginHost=1`; Project Properties >
> Make > Linux Plug-ins) loads the first time one of its classes is asked for. `CreateObject("LinBASIC.Components")`
> sets the folders from the program; `LBVC_PROBE_TRACE=1` shows where each class comes from (see
> [Components from folders, and plug-ins](#components-from-folders-and-plug-ins)). **A call through a variable
> `As Comp.Class` of a component** to an object of another class that implements it reaches its implementation, as
> in VB6 (it was error 438). New tests `tests/com/f_probe` (VB6 oracle, Windows) and `tests/plugin` (Linux).

> **2.1.3**: **ActiveX controls on Windows get the ambient properties of their form**, as VB6 gives them:
> `Ambient.BackColor`, `ForeColor` and `Font` are the form's while the control reads its properties and after it is put
> in its window (they were 0 and the font of the dialogs), with no `AmbientChanged` at load. Around a VB6 user control
> whose `BackStyle` is 0 (transparent) the control's container is seen, not whatever was behind the window. The IDE
> designer draws the buttons inside VB6 user controls (they were black boxes) and gives them `Ambient.UserMode = False`
> and the control's name. **MSHFlexGrid / MSFlexGrid** have VB6's own defaults (`BackColorBkg`, `GridColor`,
> `GridColorFixed`, `BorderStyle`, `FocusRect`, `GridLinesFixed`), and the grid properties that were missing. A
> ButtonPlus without a `Caption` in the .frm shows its name, as the control does. New test `tests/com/f_ocxamb`
> (VB6 oracle, a VB6-made OCX of its own, `LbAmbTest`). **The fonts "MS Sans Serif" and "MS Shell Dlg" on Windows**
> are drawn with Microsoft Sans Serif, as Windows 7 gives them to VB6 (`TextWidth` and `TextHeight` now equal VB6's
> in every size; "MS Sans Serif" 8.25 was drawn one size too big, so a **RichTextBox** wrapped its text a word
> earlier than VB6); the program still sees the name it gave (`Font.Name`, `SelFontName`, the font table of
> `TextRTF`). `GetLineFromChar` of a RichTextBox in `Form_Load` counts the lines as the text will wrap, as VB6. New
> test `tests/forms/f_rtffont` (VB6 oracle).
> **Data Link files (.udl) in ADO**: a connection string `File Name=C:\config\db.udl` (in `Connection.Open`,
> `ConnectionString`, `Recordset.Open`, `Command.ActiveConnection`, the ADO Data Control, the Data Environment and RDS)
> reads the file as MDAC does: a Unicode file of `[oledb]`, a comment line and the init string, whose keys are used
> with the other keys of the string (`Data Source=` given beside `File Name` wins; a `Provider` beside it is error
> 3748); a missing file is error 432, a file that is not a Data Link file "The file is not a valid compound file."
> (-2147286789), as VB6. After `Open`, `ConnectionString` is the connection's own string, without `File Name`. The
> ODBC provider with the Access driver in `Extended Properties` (`DRIVER={Microsoft Access Driver (*.mdb)};DBQ=…`)
> opens the file of `DBQ`. SQL Server: `Data Source=.` or `(local)` is the server of this computer (on Linux
> `localhost`); `Integrated Security=SSPI` is a trusted connection, which on Linux needs Kerberos set up for the SQL
> Server ODBC driver (a SQL Server login works as usual). New test `tests/db/d_udl` (VB6 oracle).
> **The SQL Server providers through ODBC** (`Provider=SQLOLEDB`, `SQLNCLI`, `MSOLEDBSQL`, in a .udl or in the string):
> the connection keeps the provider's name (`Provider` is `SQLOLEDB.1`), `ConnectionString` after `Open` is the one
> MDAC gives (the given keys in their order, the password left out unless `Persist Security Info=True`, then `Use
> Procedure for Prepare`, `Auto Translate`, `Packet Size`, `Workstation ID` …), and the errors are the provider's: its
> texts without the `[Microsoft][ODBC SQL Server Driver]` prefixes, its `Source`, the SQLSTATEs of OLE DB (`42000`,
> `42S02`), every item of `Errors` with the number of the first, a failed login at `Open` -2147217843 and any other
> error at `Open` -2147467259, a missing table -2147217865. Tested against SQL Server 7.0 on Windows XP (Windows and SQL
> login): the same output as VB6. **A program without forms built for win32 runs on Windows XP** (the runtime
> no longer imports `inet_pton`, `inet_ntop` and `GetTickCount64`, which XP lacks). New test `tests/db/d_udlsql`
> (VB6 oracle; it needs a SQL Server, `LBVC_SQLSERVER="<Data Source>;<user>;<password>"`, else it is skipped).
> **On Linux the SQL Server providers also work through FreeTDS** (`sudo apt install tdsodbc`), used when no Microsoft
> ODBC driver for SQL Server is installed: the port is given apart from the host (`Data Source=host,port`, else 1433;
> a server named in `freetds.conf` or `host\INSTANCE` as FreeTDS finds it), and when FreeTDS's automatic TDS version
> does not reach the server (SQL Server 7.0) the connection is tried again with TDS 7.0 (`TDSVER` or a `TDS_Version`
> key are kept as they are). Its errors at `Open` are those of SQLOLEDB (FreeTDS's own "Unable to connect to data
> source" is left out). `Integrated Security=SSPI` through FreeTDS needs a Kerberos ticket (`kinit`) and a server in
> the domain; without one `Open` gives SQL Server's 18452 "Not associated with a trusted SQL Server connection", as
> on a Windows computer the server does not trust (use a SQL Server login, or FreeTDS's NTLM with
> `User ID=DOMAIN\user` and its password, without `Integrated Security`). `tests/db/d_udl` and `tests/db/d_udlsql`
> give VB6's output on Linux against SQL Server 7.0 on Windows XP.

> **2.1.2**: **COM calls of a LinBASIC program**: `Set obj.Property = x` whose value parameter is an object
> `ByRef` (an `[in, out]` `IDispatch **`) no longer gives the object back a second time (a VB6 object given this way
> crashed the program when it was released later); a call that returns an array (`Property Get Items() As String()`)
> gives the array (it was Empty). **`App.Path` in an ActiveX DLL** is the folder of the DLL, as VB6 (it was the folder
> of its client). **Implements of every interface of a large type library of a real project** (dual interfaces with
> enums of the library and of VBA, objects `ByVal` and `ByRef`, optional parameters with defaults, `ParamArray`, arrays,
> ADO objects) checked against VB6 both ways: a VB6 program calling a LinBASIC DLL and a LinBASIC program calling a
> VB6 DLL give the same results. The tests of Implements use a type library of their own (`LbImplTest`).

> **2.1.1**: **Innovasys FramePlus** (`FraPlus1.ocx`, the frame of the Innovasys Freeware Component Suite) on
> every target: its nine styles (default, header, themed header, tab, themed tab, the two gradients, inner wedge),
> borders, background picture, the checkbox of the caption with `Check` / `AfterCheck` and `AutoChildManagement`
> (the controls in it are disabled while it is not checked), `InvokeEvent`, and the controls of the form inside it;
> on 32-bit Windows too, since the controls of a program cannot go inside the window of the .ocx. **Innovasys
> ScrollbarPlus** (`ScBrPls1.ocx`) on Linux and 64-bit Windows: `Min` / `Max` / `Value` / `SetValue` / `Increment`
> / `SilentErrors` / `HitTest`, the flat and 3D track looks, `Change` and `Scroll`; a 32-bit program keeps the .ocx.
> Defaults, errors and events as the .ocx under VB6. **An early-bound call of a COM object passes the String and
> Variant [defaultvalue]s** of the optional parameters it leaves out, as VB6 (the demonstrations of the suite:
> `MenuItems.Add` was error 5). **The size of an ActiveX control made with VB6** on 32-bit Windows: a control that
> sizes itself (`AutoSize`, `UserControl.Height = …`) gets the size it asks for on a form whose `ScaleMode` is not
> twips too, as under VB6 (the HTML label of the suite's demonstrations was 15 times too tall on a form in pixels
> and covered the controls below it). **Implements of an interface of a type library whose members take objects of
> ADO, DAO, RDO …** (`Init(ByVal Conn As ADODB.Connection, …)`): it compiles, and the class gets the
> `Connection` a VB6 program gives it (MDAC's own object, used as it is); an interface that is a class of an ActiveX
> DLL of VB6 (`Implements LbImplTest.IReportDriver`) uses its default interface, as VB6; a `ParamArray` member
> of such an interface (`Render(ParamArray Params())`) works both ways; an error of an `Implements` names the
> class's own file. A LinBASIC program that gives its own ADO object to code of VB6 behind such an interface gets
> error 13 (Type mismatch): MDAC's interfaces are not those of LinBASIC's ADO.

> **2.1.0**: **Edit and Continue in a group of projects and in
> the Run of an ActiveX DLL.** In a group (a Standard EXE with an ActiveX DLL), the code of the DLL stops at its
> break points and changes in break mode, and the program goes on with the change. In the Run of an ActiveX DLL
> ("Wait for components to be created", or "Start program"), the program that calls it stops in its code and takes
> the change too: on Linux a LinBASIC program compiled while the DLL runs, on Windows any program of COM (the DLL is
> made as a COM server, with the names a change imports). A new Private member variable of a class goes on as in
> VB6; a Public member, a Friend procedure, an Event, Implements or new parameters ask to reset, as VB6 asks (see
> [The IDE](#the-ide)). **On 32-bit Windows, the machine-code thunks of wqweto's controls** (InitSubclassingThunk,
> InitHookingThunk, InitFireOnceTimerThunk of PrintersCombo) run: the address of a method they call is real code, the
> object they make is an object of COM, and an interface pointer a DLL writes into an object variable through `VarPtr`
> makes it that object, as in VB6. **A project of big user controls compiles in about a minute** the first time (the
> program that asks the controls for their properties is built without optimization: fafalone's ucShellBrowse demos
> took more than 40 minutes). **Make compiles a unit of C of more than 24 MB without optimization** (the 107 MB of a
> registered ucShellBrowse; Linux and mingw): about five minutes instead of twenty, or of more than forty with mingw.
> **On Windows, an interface pointer a DLL writes into an object variable passed `As Any`**
> (`PSGetPropertyDescription(key, riid, ppd)`, `SHGetImageList(..., imlSys16)`) makes it that object of COM, as in
> VB6: fafalone's ucPrinterComboEx and all eleven demos of his ShellControls (ucShellBrowse, ucShellTree) start on
> 32-bit Windows 7 (some of their lists stay empty there yet).
> **A user control gets its own mouse and keys**: `UserControl_MouseDown`, `MouseUp`, `Click`, `KeyDown`, `KeyPress`
> and `KeyUp` (before, they went to the form as events of the Extender), a click gives it the focus, the controls
> inside it get their keys, and the form's `KeyPreview`, `EnterFocus` / `ExitFocus` and a `TextBox`'s `Click` come
> as in VB6. **`ObjPtr` of an object as an interface it `Implements`** (`ObjPtr(oHandler)` of
> `x As Lib.IFace`) is that interface of COM on Windows, which a DLL can call, as in VB6 - czWebview's handlers
> passed to WebView2 crashed - and a method of its own named `Invoke` of an interface on `IUnknown` is part of it.
> **`CopyMemory` of an interface pointer into an object variable** makes it that object (`CreateInstance` of a class
> factory). **An ActiveX DLL / OCX made on Windows (tcc) has its type library inside** (`TYPELIB 1`, as VB6's), so a
> program can load it without registration (`LoadTypeLibEx`, `DllGetClassObject`), and it stays loaded once loaded
> (its classes are in the runtime a LinBASIC program shares with it). **Make** asks a user control `Resize` before
> `ReadProperties`, as VB6, and **a startup form** goes at the end, with its `Form_Terminate` and the `Terminate` of
> its user controls. **The Script Control is LinBASIC's own** (`MSScriptControl.ScriptControl`, by
> `CreateObject`, `New` or as a control on a form): its own VBScript engine in the runtime, with the object model of
> msscript.ocx (`Language`, `AddObject` with `AddMembers`, `AddCode`, `Eval`, `Run`, `ExecuteStatement`, `Modules`,
> `Procedures`, `CodeObject`, the `Error` object with `Line` and `Column`, the `Error` and `Timeout` events, `Reset`,
> `Timeout`) and the objects of the program called by its late binding - no Wine on Linux, and on 64-bit Windows,
> where Microsoft never made a 64-bit msscript.ocx; a 32-bit program of Windows keeps Microsoft's, as VB6.
> (Since 2.1.7 also `Language = "JScript"`, with its own JScript engine.)
> **Innovasys ButtonPlus** (`BtnPlus1.ocx`) on Linux and 64-bit Windows: its styles, borders, drop down menus and
> events, as its demo on Windows 7. **Michael Wallner's MDIActiveX**: a form of an ActiveX DLL opens as an MDI child
> of the program's MDIForm, with its own menus, and `Arrange vbCascade` cascades as Windows. **vbAccelerator's
> controls compiled from their source** - vbalListView, vbalColumnTreeView, vbalDDFrm, SGrid 2, vbalImageList - run
> on Linux: the custom draw of list and tree views, a stand-alone `SysHeader32`, the scroll bars of a window
> (`SetScrollInfo`, `FlatSB_*`), `DrawStateA`, `SHGetMalloc`, `Set F = x` on another function as VB6 (it calls it,
> then 438), a form without a title bar when it has no caption or buttons. **ADO over ODBC reads a forward-only,
> read-only recordset as it goes**: 1,000 rows at a time instead of all of them first (`Connection.Execute`, the
> default `Recordset.Open`, `Command.Execute`) - a loop over 50,000 rows of SQLite in half a second instead of
> twelve - and `MoveLast` of such a cursor and `Connection.Close` under an open server recordset as VB6. **The IDE
> sees a file changed outside it**: a form, module, project or group changed by another editor or by version
> control asks to be reloaded (Reload, Reload All, Ignore, Ignore All; Tools → Options → Environment turns it off),
> and a file that is gone is marked changed. **Open Containing Folder** and **Copy Full Path** are in the menus of
> the Project Explorer and of the code window, and References and Components show the full path of a library
> with Copy and Open Folder buttons (for a library LinBASIC Studio carries itself, the runtime file that holds it);
> Components has VB6's **Selected Items Only**. **A licensed ActiveX control** (`IClassFactory2`) gets its run-time
> licence key in the program at Make on Windows, as VB6 embeds it, from the control on that computer or from a file
> named by `LBVC_LICKEYS` (`{CLSID}<Tab>key` lines), and `Controls.Add` of such a control takes its key from the
> `Licenses` collection; without a key it is error 429, as in VB6. **Jet reads `[Table.Field]`**, a table and a
> field inside one pair of brackets, as Access writes them in saved queries (`[tblStudents.LastName] & ", " & ...`):
> the column of that table, and as the name of a column of the result without `AS`, as Jet (before, every `SELECT`
> of such a query gave "Cannot execute a select query"); the views of an older `.lbdb` are made again when it is
> opened. **A property given a value it cannot take keeps its value**: `Toolbar1.Visible = ""` under
> `On Error Resume Next` is error 13 and the toolbar stays visible, as in VB6 (it was hidden), and so for the other
> properties of controls, forms and menus; `Align = 0` of a control on an MDIForm is ignored, as in VB6.

> **2.0.0**: **the new icon** of LinBASIC Studio, everywhere: the windows of the IDE and its About box,
> the tools that run on their own, the AppImage (in every size of the desktop's icon theme) and
> `LinBASIC Studio.exe` of the Windows editions (16 to 256 pixels). And the robot over the 7,156 projects of
> Planet Source Code with 1.10.0, every difference checked against VB6: **5,061 run without an error** (4,887 before),
> 59 fewer that do not compile; the fixes of all it found - a DIB section as a `Picture`, `SetWindowRgn` during a
> paint, an owner form unloaded unloads the forms it owns (`QueryUnload` with `vbFormOwner`), `v(i)` of a `Variant`
> holding an array passed `ByRef`, `ReDim Preserve` of such a `Variant`, `Property Get` ended by `End Sub`, ADO
> `Open` with a bare `.mdb` path, `HtmlHelp` of `hhctrl.ocx`, `FindWindowEx` over the forms, and more.
> **Bookmarks and breakpoints that stay:** the IDE keeps them in `<project>.lbw` next to the `.vbp`, and they come
> back when the project opens again (see [The IDE](#the-ide)).

> **1.10.0**: **the help files of WinHelp 3.0** (1990) are read on Linux
> too, and the help window has the **hotspots of the pictures** of SHED (`.shg`: jumps, pop-ups, macros, the frames
> of the visible ones, the hand cursor, Ctrl+Tab and Tab as WinHelp shows them) and **annotations** (Edit →
> Annotate…, the green paper clip, the `.ann` files written byte for byte as WinHelp writes them, so WinHelp reads
> them and the other way round; see [Forms and controls](#forms-and-controls)). **The tools of the Visual Studio 6 CD**,
> our own, in the Tools menu and on their own (`python3 -m lbstudio.<tool>`): the **ActiveX Control Test Container**
> (a user control in a program of its own: Invoke Methods, the log of its events, its property bag, Save / Load
> State), **Error Lookup** (the texts of a number as Visual Basic, Jet, ADO and Windows give them), the **Spy** (the
> windows of a program that runs, their properties, their messages and events) and the **Image Editor** of the
> Resource Editor (icons with their device images, cursors with their hot spot, bitmaps; see [The IDE](#the-ide)).
> **Edit and Continue:** code changed in break mode goes into the program that runs, and it goes on
> (F5, F8, Set Next Statement), as in VB6. The variables keep their values. Only the changes that VB6
> itself does not take ask "This action will reset your project" (see [The IDE](#the-ide)).
> **1.10.0 also fixes:** a Linux program that the AppImage builds with its Tiny C Compiler computed a Single or
> Double expression such as `(a * b) - (c * d)` as 0 (its 80-bit `long double` was lost across a call); such a
> program now computes in a double, as a program of the Tiny C Compiler on Windows does. `BitBlt` and `StretchBlt`
> read the raster operation as Windows does, by its index (bits 16 to 23): `vbBlackness` (1, a DrawMode constant)
> clears as `BLACKNESS`, and the 256 operations with the brush of the DC (`vbPatCopy`, `vbPatInvert`, `vbMergeCopy`,
> `vbPatPaint` ...) work (see [Windows API](#windows-api)). The `Tag` of a form in its .frm is read (`Me.Tag` was
> empty), and a form loaded again starts from it, as in VB6.
>
> **1.9.0** has **the windows of other programs** on Linux (X11):
> `FindWindow`, `EnumWindows`, `GetWindow`, `GetForegroundWindow` and `AppActivate` (a title or `Shell`'s task ID)
> find the top-level windows of other programs, and `GetWindowText`, `GetClassName`, `GetWindowRect`,
> `GetWindowThreadProcessId`, `ShowWindow`, `MoveWindow`, `SetWindowPos`, `SetForegroundWindow` and `PostMessage`
> `WM_CLOSE` read and change them, as on Windows (see [Windows of other programs](#windows-of-other-programs)).
> **The workgroup security of Jet**: `DBEngine.SystemDB` (a `SYSTEM.MDW`), `DefaultUser` / `DefaultPassword`,
> `CreateWorkspace` with a user and a password, `Users` / `Groups` with their PIDs and passwords, the `Containers` and
> `Documents` with `Permissions`, `AllPermissions` and `Owner`, the permissions checked when a database is opened and
> read or changed (3112, 3107, 3108, 3109, 3033), ADO's `Jet OLEDB:System database` with a `User ID`, ADOX's
> `Users` / `Groups` / `GetPermissions` / `SetPermissions`, and Groups/Users of the Visual Data Manager (see
> [Workgroup security](#workgroup-security)).
> **MTS / COM+**: the classes of an ActiveX DLL with `MTSTransactionMode` have the context of COM+ as a library
> application gives it, on Linux and Windows: `GetObjectContext` (`SetComplete`, `SetAbort`, `EnableCommit`,
> `DisableCommit`, `IsInTransaction`, `CreateInstance`, `ContextInfo`, `Security`), `Implements ObjectControl`,
> Just-In-Time activation, the votes of the transactions (`mtsErrCtxAborted`), `SafeRef`, the Shared Property Manager
> and `TransactionContext`; for Windows an ActiveX DLL carries its transactions for COM+ and `lbvc --complus` installs
> it in a COM+ application (see [MTS and COM+](#mts-and-com)).
> **Remote Data Services (RDS)**: `RDS.DataControl` (`Server`, `Connect`, `SQL`, `Refresh`, `SubmitChanges`,
> `CancelUpdate`, `SourceRecordset`, `SortColumn` / `FilterColumn` with `Reset`, `ReadyState`, `onreadystatechange`,
> `onerror`), `RDS.DataSpace` and `RDSServer.DataFactory` (`Query`, `SubmitChanges`, `CreateRecordSet`), in the
> program or over HTTP with Microsoft's RDS Transport Protocol and Advanced Data TableGram: a program reaches the
> `msadcs.dll` of an IIS, and the new server `lbrdsd` serves the RDS clients of LinBASIC and of VB6 (see
> [Remote Data Services (RDS)](#remote-data-services-rds)).
> **Addresses in a `LongLong`** on 64-bit (issue #13): a `ByVal ... As LongLong` of a `Declare` whose name says it is
> a pointer (`lpString2`, `pData`, `SrcPtr`) gets the real address of a `VarPtr`, `StrPtr` or `AddressOf` number, as
> a `Long` does (see [Data in object files](#data-in-object-files)).
>
> **1.9.1** has **the replication of Jet** (DAO 3.6, Jet 4) on
> Linux and Windows: `Replicable = "T"`, `MakeReplica` (full, partial, read-only), `ReplicaID` / `DesignMasterID`,
> `Synchronize` (both ways, export, import), the version of each record and field as Jet tracks it, conflicts with
> `<table>_Conflict`, `ConflictTable` and `MSysConflicts`, `ReplicaFilter` and `PopulatePartial`, in Jet's own
> fields and system tables, so Jet and Access synchronize with the replicas of LinBASIC Studio and the other way
> round (see [Replication](#replication)). **Projects of VB3 and VB4** (16-bit): File → Open Project opens a
> `.MAK` of VB3 and a `.VBP` of VB4-16 as VB6 does: the same questions (binary forms, missing `.VBX` files, the Custom
> Control Upgrade dialog, the DAO 2.5 library), the `.VBX` controls upgraded to their `.ocx` (the others to
> PictureBoxes), the forms of VB2, VB3 and VB4 saved in VB6's format with their `.log` files, byte for byte as VB6
> writes them; `lbvc` compiles a `.MAK` too, and the **DAO 2.5/3.51 Compatibility Library** (`CreateDynaset`,
> `CreateSnapshot`, `OpenTable`, `ListTables`, `ListFields`, `Dynaset`, `Snapshot`, `Table` ...) runs the code of
> VB3 that uses them (see [Projects of VB3 and VB4](#projects-of-vb3-and-vb4)).
> wqweto's **VbAsyncSocket on 32-bit Windows**: the runtime does what his Modern Subclassing Thunk does there too, as
> on Linux (its `cAsyncSocket` stopped with error 91 in `Class_Initialize`), and `PeekMessage` of a window of Windows
> gives what Windows posted to it; `test/Secure` downloads over TLS on Windows 7 as with VB6. On Linux
> `CertGetCertificateChain` looks in the certificate's own store too and ends at a root of the system first (a server
> that sends its root cross-signed by an older one: "The certificate chain is not complete" before; see
> [Machine code (thunks)](#machine-code-thunks)). `Err.LastDllError` follows the Compile tab as VB6 does: native code
> starts each `Declare` call from 0, P-code keeps what the call before left (on Windows every program cleared it
> since 1.8.0, on Linux none; see [Windows API](#windows-api)).
>
> **1.8.0** has **DirectPlay of DirectX 7** (`DirectPlay4`,
> `DirectPlayLobby3`): sessions over TCP/IP with players, groups, messages, chat and the system messages, on one
> computer or on a network, and with Windows programs that use `dx7vb.dll`: on the wire it is Microsoft's
> DirectPlay 4 protocol, so a LinBASIC program joins a session of a VB6 program on Windows and the other way round
> (see [DirectX 7](#directx-7)). **Winsock through `Declare` on Linux** (`ws2_32` / `wsock32`: sockets, `select`,
> names and addresses, `WSAAsyncSelect` messages to a window, with the errors of Windows; see
> [Winsock through Declare](#winsock-through-declare)), and wqweto's **Modern Subclassing Thunk**, so his
> VbAsyncSocket (`cAsyncSocket`) runs on Linux (see [Machine code (thunks)](#machine-code-thunks)). **The
> cryptography of Windows on Linux** with OpenSSL 3: CryptoAPI of `advapi32` (providers, keys, hashes, signatures,
> encryption), the certificates of `crypt32` (stores, self-signed certificates, PFX files, chains), `bcrypt`,
> `ncrypt` and SChannel of `secur32` (TLS 1.0 to 1.3 for clients and servers), so VbAsyncSocket's `cTlsSocket` runs
> on Linux with each of its TLS modules, a TLS server with its own certificate too (see
> [Cryptography](#cryptography)). **Data in object files** (issue #13): `AddressOf` of a `Declare` of an object file
> gives the address of its symbol, a block of data too (bin2coff, `objcopy -I binary`), as `EXTERN` of MASM / POASM,
> and an object of data alone made for one system links into the programs of the others (see
> [Data in object files](#data-in-object-files)).
>
> **1.7.0** has the **Windowless Controls** of MSWLESS.OCX and
> the old controls of the VB6 CD (Threed, Gauge, Graph, Grid, Outline, Spin, AniButton, KeyState; see
> [Forms and controls](#forms-and-controls)), the **UserConnection designer** of RDO (see [The IDE](#the-ide)), and
> the **Visual Database Tools** of VB6 Enterprise in the Data View: Database Diagrams, the Table Designer, stored
> procedures and triggers, and Save Change Script, for SQL Server, Jet, SQLite, MySQL / MariaDB and PostgreSQL (see
> [The Visual Database Tools](#the-visual-database-tools)), and MSXML's **XSLT and validation** on Linux without
> Wine: `transformNode`, `transformNodeToObject`, `XSLTemplate`, `msxsl:script`, and DTD, XSD (`XMLSchemaCache`)
> and XDR validation with `validate`, `validateNode`, `errorXPath` and `allErrors` (see
> [XML: MSXML's DOM](#xml-msxmls-dom)), and the **full WebBrowser** on Linux: pages with JavaScript on Qt
> WebEngine, `Navigate2` with `PostData` and `Headers`, `ExecWB` (print, Save As, zoom), all the events of IE
> (`NavigateError`, `NewWindow2` …), the DOM of MSHTML through `Document` (`getElementById`, `forms`,
> `innerHTML`, `click`, `parentWindow.execScript` …) and `CreateObject("InternetExplorer.Application")`; on
> Windows a program has Internet Explorer's own control (see [The WebBrowser control](#the-webbrowser-control)).
> `Form.Show vbModal` disables the other forms of the program while the modal form is open, as VB6 does (they
> could still be clicked before); the form stays over its owner (`Show vbModal, Me`, `Show 0, Me`), and showing a
> visible form modally or another form modelessly gives VB6's errors 400 and 401. A form's window is where
> `Left`, `Top` and `Move` put it, as in VB6 (on Windows it was 8 px right and 30 px lower), the fixed BorderStyles
> have the thin frame of Windows and cannot be resized, and `Left` / `Top` follow a window moved by the user or by
> `MoveWindow`. A form with menus and `BorderStyle` 0 gets the frame and title bar of a Fixed Single one, as in VB6;
> when no menu of its top is visible there is no menu bar, and a top menu shown or hidden keeps `Height` and changes
> `ScaleHeight`. A disabled ListBox shows its items in gray. A .frm with an empty line after `VERSION 5.00` opens (it
> was read as code), and the Existing tab of New Project shows the .vbp / .vbg / .mak files of any folder.
> The user controls of a project get their properties as VB6's Make and Run give them: what the control's
> `WriteProperties` writes, not the .frm as it is (a value equal to `WriteProperty`'s default is not written, and the
> program's `ReadProperty` gives its own default); the compiler asks the project's program for them and keeps the
> answers (`LBVC_MAKE_BAGS=0` leaves it out). A user control's first `Resize` comes after `ReadProperties`, or before
> it when its `Initialize` used the UserControl, as in VB6. A program that uses only a global object of a type
> library (RC6's `Cairo`) gets `lbcomhost.exe` next to it on Linux.
> **1.6.0** opens the files of Jet's **installable ISAMs**: text files, dBASE and FoxPro tables, Excel workbooks
> and Paradox tables are read and written as Jet does it, through DAO, ADO, linked tables and Jet SQL, and in the
> Visual Data Manager (see [Text, dBASE, FoxPro, Excel and Paradox files](#text-dbase-foxpro-excel-and-paradox-files)).
> Object files of the assembler and C can call procedures of DLLs by the decorated names of 32-bit Windows
> (`_MessageBoxA@16` of POASM's `invoke`), and **import libraries** (the `.lib` of a DLL: Visual C++, Pelles C,
> llvm-dlltool, mingw-w64's dlltool) can be named in a `Declare` on 32-bit and 64-bit Windows (issue #12; see
> [What an object file can call](#what-an-object-file-can-call)).
> **1.5.2** runs user controls of VB6 `.ocx` files that ask their Extender for their size, such as Krool's
> VBFlexGrid, also when `Controls.Add` makes them (they ended the program before). It also has **crosstab queries**
> (`TRANSFORM … PIVOT`, see [Crosstab queries](#crosstab-queries)) and **one `.mdb` open in several programs at
> once**, with Jet's `.ldb` file, locks and errors (see [One database, several programs](#one-database-several-programs)).
> **1.5.1** keeps all the temporary files of the IDE and the compiler in one folder of their own:
> `%TEMP%\LinBASIC Studio` on Windows, or another folder set in Tools → Options → Environment → Temporary folder.
> An antivirus can then be told to leave that one folder alone (see [The IDE](#the-ide)). A `WithEvents x As
> VBControlExtender` gets the events of a control that `Controls.Add` made in `x_ObjectEvent(Info As EventInfo)`,
> and `Controls.Add("Shell.Explorer.2")` makes a WebBrowser on Linux too (see
> [ActiveX controls of other .ocx files](#activex-controls-of-other-ocx-files)). `VarType` of an object that has a
> default property gives the type of that property, as in VB6.
> **1.5.0** prints on real printers: the **Printer** object and the **Printers** collection, `PrintForm`,
> `CommonDialog.ShowPrinter` and `DataReport.PrintReport` on the printers of CUPS (Linux) and of Windows, and to
> PDF (see [Printing](#printing)). **Persistable** classes save themselves into a `PropertyBag` with the bytes of
> VB6 (see [Persistable classes](#com-servers-activex-dll-exe-and-ocx)). New Project and Add Form, Module,
> Class… have VB6's dialogs and templates, with LinBASIC Studio's own templates (About Dialog, Splash Screen, Data
> Project …; see [Add-Ins and wizards](#add-ins-and-wizards)). Variadic C procedures (`wsprintf`, `printf`) can be
> declared with `ByVal ParamArray Args() As Any`, as in twinBASIC, on 32-bit and 64-bit Windows and on Linux
> (issue #11; see [Calling conventions and names](#calling-conventions-and-names)).
> **1.4.1** fixes `App.ThreadID`: it returns the id of the running thread (`GetCurrentThreadId` on Windows, the
> thread id of the kernel on Linux), as VB6, and no longer always 1.
> **1.4.0** adds three add-ins of VB6: the **Add-In Toolbar** (a button for each add-in you choose), the
> **Template Manager** (Tools → Add Code Snippet, Add Menu and Add Control Set) and the **Wizard Manager**
> (a new wizard project and its steps); Make of an add-in works on Windows too (see
> [Add-Ins and wizards](#add-ins-and-wizards)). The add-ins of VB6 that LinBASIC Studio does not have stay in
> the Add-In Manager, grey, as VB6 lists them.
> **1.3.2** runs console programs: with F5 a program without forms that reads and writes the console opens
> in a terminal window on Linux and in a console window on Windows, and `Open "/dev/stdout"`, `"CON"` and
> `GetStdHandle` work on both, in any language (see [Console programs](#console-programs)). A project keeps
> its code page in the `.vbp` when its code needs one, and a save never leaves an empty file. It builds 72 of
> wqweto's 80 public VB6 projects on Linux, with TLI, memory streams, enhanced metafiles kept as vectors, Raw
> Input, the running object table, Paul Caton's and Matthew Curland's thunks and VB6's whole twips (see
> [Advanced VB6 code](#advanced-vb6-code)); user controls that draw with vbRichClient 6 (RC6) look as in VB6;
> and the launcher of the Windows editions says why the IDE could not start (see [Windows](#windows)).
> **1.3.1** runs Krool's VBCCR controls (the common controls written in VB6, MIT) from their source on Linux
> as on Windows: his whole `ComCtlsDemo` builds and runs on Linux as in VB6 (issue #5), with what it makes with
> `CreateWindowEx` - the ListView's groups, tiles, virtual mode and custom draw, the ReBar, the Pager, the rich
> edit, owner-drawn list and combo boxes and superclassed windows (see
> [Krool's VBCCR controls from their source](#krools-vbccr-controls-from-their-source)). User controls are drawn
> in the designer by their own code, as in VB6. `#Const` and `#If` take the expressions of VB6 and give its
> errors, `GetDlgItem` works in 64-bit programs, and a ListView sort callback that returns a negative `Long`
> sorts as in VB6.
> **1.3.0** made ActiveX DLL, ActiveX EXE and ActiveX Control projects real COM servers for Windows:
> `.dll`, `.exe` and `.ocx` files that VB6, VBScript, Office and C programs use, with VB6's type library,
> registry and streams, and with break points in them from the IDE (see
> [COM servers](#com-servers-activex-dll-exe-and-ocx)). It added the Microsoft Agent control and DirectX 7 and 8
> for VB of LinBASIC Studio itself, on Linux and Windows without Microsoft's files: DirectDraw, DirectSound,
> DirectInput, Direct3D Retained and Immediate Mode, Direct3D 8 with D3DX, DirectMusic and DirectPlay 8 with
> voice and lobbies (see [Microsoft Agent](#microsoft-agent), [DirectX 7](#directx-7), [DirectX 8](#directx-8)).
> On Linux a program has MSXML's DOM and SAX without Wine, and the windows, common controls, GDI+, menus and
> shell of Windows for what it calls with `Declare` and type libraries (see
> [The windows and the shell of Windows on Linux](#the-windows-and-the-shell-of-windows-on-linux)). The language
> has LongLong, LongPtr and `PtrSafe` of VBA 7.
> **1.2.2** added DDE: links between programs with the `Link…` properties, methods and events of VB6, with
> VB6's programs on Windows, and between LinBASIC Studio's programs on Linux (see [DDE](#dde)). It also
> fixes `ReDim F(n)` inside a function `F` that returns an array, a `Private Type` or `Function` that hid a
> name of a type library, `Name.x = …` with a variable called `Name`, and the colour of `#If` lines.
> **1.2.1** takes custom type libraries further (issue #2): records, `void *` and BSTRs in the members of their
> interfaces, types one library takes from another, and the checks of VB6 on `Set` and on `void **`.
> **1.2.0** added COM and OLE: references to type libraries, COM objects with early and late binding,
> their events and `Implements`, the ActiveX controls of other `.ocx` files and the OLE container control
> on Windows, and COM objects on Linux through Wine (see [COM and OLE](#com-and-ole)). It added its own
> ADOX, and it links object files of C and assembler into the program, with `CDecl` (see
> [Your own C and assembler code](#your-own-c-and-assembler-code-object-files)). **1.1.0** read and wrote
> Access `.mdb` files itself (Jet 3 and Jet 4), so Access and VB6 can still open them (see
> [Databases](#databases)). 1.0.0 was the first stable release, with the wizards and add-ins of VB6,
> portable packages, the help of the programs, the Data View, the Query Designer and the Visual Data
> Manager. Please report what does not work as in VB6.

LinBASIC Studio opens, edits, runs and compiles projects written in Visual Basic 6:
`.vbp`, `.vbg`, `.frm`, `.frx`, `.bas`, `.cls`, `.ctl`, `.pag` and `.dsr` files. Programs are built
as native executables for Linux or Windows. The IDE has the layout of the VB6 IDE: a form
designer, the Toolbox, the Properties window, IntelliSense and a debugger. The editor is the one of
[Linpad++](https://github.com/demosthenesk/Linpad-plus-plus).

Its behaviour was reverse engineered (REA) from Microsoft's VB6, MSVBVM60 and the type libraries
of its controls. It was checked against programs compiled by VB6 itself, so old projects run the way
they did on Windows: the same events in the same order, the same numbers and dates, the same files.

![The form designer of LinBASIC Studio with the Hello example](docs/screenshots/ide-designer.png)

* **`lbvc`, the compiler:** VB6 → C → machine code, with the Tiny C Compiler that comes with
  LinBASIC Studio, so nothing else has to be installed.
* **`libvbrt`, the runtime:** the VB6 language and the VBA library, forms and controls on Qt, the
  controls of the common `.ocx` libraries, DAO and ADO databases, files, printing and multimedia.
* **Access databases:** `.mdb` files of Jet 3 and Jet 4 are read and written by LinBASIC Studio itself,
  with their tables, indexes, relations, queries and sort orders (see [Databases](#databases)).
* **COM and OLE:** references to type libraries, COM objects with early and late binding, events and
  `Implements`, the ActiveX controls of other `.ocx` files and the OLE container control on Windows; on
  Linux the COM objects run in Wine (see [COM and OLE](#com-and-ole)).
* **COM servers for Windows:** ActiveX DLL, ActiveX EXE and ActiveX Control projects become real `.dll`,
  `.exe` and `.ocx` COM servers, 32-bit and 64-bit, with the type library, registry entries and DISPIDs of
  VB6, so VB6, VBScript, Office and other programs of Windows use them (see
  [COM servers](#com-servers-activex-dll-exe-and-ocx)).
* **Microsoft Agent and DirectX:** the Agent control and DirectX 7 / 8 for VB are LinBASIC Studio's own, on
  Linux and on Windows, with the pictures, sounds and network messages of Microsoft's (see
  [Microsoft Agent](#microsoft-agent), [DirectX 7](#directx-7) and [DirectX 8](#directx-8)).
* **The Windows API on Linux:** window classes and message loops, subclassing, GDI and GDI+, the common
  controls of comctl32, menus of user32, task dialogs and the shell of Windows (folders, file operations,
  context menus, thumbnails, searches, previews) for the programs that call them (see
  [Windows API](#windows-api)).
* **Advanced VB6 code:** typed `#Const` expressions, machine-code thunks, message-only windows, memory
  streams with GDI+, enhanced metafiles kept as vectors, Raw Input, the running object table, TLI and
  windowless transparent user controls, checked against wqweto's public projects (see
  [Advanced VB6 code](#advanced-vb6-code)).
* **C and assembler:** `Declare` calls procedures of object files that are linked into the program:
  Microsoft COFF `.obj` / `.lib` (Pelles C, Visual C++, POASM, MASM, NASM, mingw-w64) and ELF `.o` / `.a`,
  with `CDecl` for C procedures (see [Your own C and assembler code](#your-own-c-and-assembler-code-object-files)).
* **Windows programs:** the same project becomes a Windows `.exe` (32-bit or 64-bit) that runs on
  Windows 7 to 11 without installing anything.
* **Runs on Windows too:** portable 32-bit and 64-bit editions of the IDE and the compiler for
  Windows 7 or later (see [Windows](#windows)).
* **The IDE:**
  * the form designer, Toolbox, Properties window, Project Explorer and Menu Editor
  * the property pages of the ActiveX controls (CommonDialog, ListView, Toolbar, MSChart, the grids ...)
  * the code window with IntelliSense, the debugger, and refactoring
  * Make for Linux, Windows 32-bit and Windows 64-bit
  * the wizards and add-ins of VB6: Application, Data Form, Data Object, ActiveX Control Interface and
    Property Page Wizards, the Class Builder, the API Viewer, and the Package and Deployment Wizard for
    portable packages (an AppImage, a folder or an archive)
  * View → Toolbars → Customize: toolbars, menus and shortcut menus of your own, as in VB6
  * the Data View and the Query Designer (SQL Builder), and the Visual Data Manager
  * the Visual Database Tools of VB6 Enterprise: Database Diagrams, the Table Designer, stored procedures
    and triggers, Save Change Script - for SQL Server, Jet, SQLite, MySQL / MariaDB and PostgreSQL
  * add-ins written in BASIC, as in VB6: the Addin project, its Connect designer and the VBIDE objects
    (without COM: the add-in is a program of its own that talks to the IDE); on Windows also the add-ins compiled by
    VB6 and other tools (COM DLLs, VB6's own among them), from the registry and `VBADDIN.INI` as in VB6
  * F1 help from your own MSDN Library (see [Help](#help): how to copy its files and connect them)

## Contents

* [Screenshots](#screenshots)
* [Download](#download)
* [Quick start](#quick-start)
* [Windows](#windows)
* [Console programs](#console-programs)
* [Examples](#examples)
* [The IDE](#the-ide)
* [Projects of VB3 and VB4](#projects-of-vb3-and-vb4)
* [Add-Ins and wizards](#add-ins-and-wizards)
* [The language](#the-language)
* [Forms and controls](#forms-and-controls)
* [Databases](#databases)
* [Windows API](#windows-api)
* [Advanced VB6 code](#advanced-vb6-code)
* [Your own C and assembler code](#your-own-c-and-assembler-code-object-files)
* [COM and OLE](#com-and-ole)
* [IIS Applications (WebClasses)](#iis-applications-webclasses)
* [DHTML Applications](#dhtml-applications)
* [DDE](#dde)
* [Microsoft Agent](#microsoft-agent)
* [DirectX 7](#directx-7)
* [DirectX 8](#directx-8)
* [Direct3D 11](#direct3d-11)
* [Help](#help)
* [The compiler](#the-compiler)
* [Running compiled programs](#running-compiled-programs)
* [Known differences](#known-differences)
* [Building from source](#building-from-source)
* [How it was reverse engineered (REA)](#how-it-was-reverse-engineered-rea)
* [Layout of the source](#layout-of-the-source)
* [License](#license)

## Screenshots

### The code window

The code window has the Object and Procedure boxes of VB6: choosing an event of a control writes
its procedure, with the parameters from the type library. After a dot, IntelliSense lists the
properties and methods of the object, with Parameter Info and Quick Info as you type.

![The code window with the IntelliSense list](docs/screenshots/ide-code.png)

### The debugger

**F5** runs the project under the debugger:

* breakpoints and the yellow line of the next statement
* Step Into, Step Over, Step Out and Run To Cursor
* the Locals, Watches and Call Stack windows
* the Immediate window, for `? expression` and statements in break mode

![The debugger stopped at a breakpoint, with the Locals window](docs/screenshots/ide-debugger.png)

### Controls of the .ocx libraries

Project → Components adds the controls of the common `.ocx` libraries to the Toolbox. The
designer draws them as the program will show them. Below are MSChart and MSFlexGrid.

![MSChart and MSFlexGrid in the form designer](docs/screenshots/ide-designer-ocx.png)

### File → Make

File → Make builds the executable of the project for Linux, Windows 32-bit or Windows 64-bit.

![The Make dialog](docs/screenshots/ide-make.png)

### The Query Designer and the Data View

The Data View lists the tables, views and columns of a database. The Query Designer (the SQL Builder of
a Data Environment command) has the four panes of VB6: tables and their joins, the grid of columns and
criteria, the SQL as VB6 writes it for Jet, and the results.

![The Query Designer with two tables, a join, criteria and the SQL](docs/screenshots/ide-querydesigner.png)

### The Visual Database Tools

The tools of VB6 Enterprise work inside the Data View, for SQL Server and also for Jet, SQLite, MySQL /
MariaDB and PostgreSQL:

* **Table Designer:** New Table and Design of a table. One row per column: Column Name, Datatype,
  Length, Precision, Scale, Allow Nulls, Default Value, Identity (seed and increment) and Is RowGuid.
  Set Primary Key, Insert Column and Delete Column, and the Tables, Relationships and Indexes/Keys tabs.
* **Database Diagrams:** drag tables from the Data View. To make a relationship, drag a column onto a
  column of another table. Tables can be shown as Column Names, Keys, Name Only, Column Properties or
  Custom.
* **Stored procedures and triggers:** an editor with colours, for New Stored Procedure, New Trigger and
  Design. Run runs a procedure with its parameters.
* **Saving:** Save runs the DDL of the database. File → Save Change Script writes it to a `.sql` file
  first, as VB6 does.

### The Visual Data Manager

Add-Ins → Visual Data Manager opens the VisData of VB6 for the databases of LinBASIC Studio and ODBC:
the Database Window, SQL statements, the record forms, table structures, the Query Builder and the
Data Form Designer.

![The Visual Data Manager with the Database Window and a Dynaset form](docs/screenshots/ide-visdata.png)

### Programs made with LinBASIC Studio

Each program below is one of the [examples](#examples), compiled with `lbvc` and running on Linux.

**Hello**: a form, its controls (TextBox, Frame, OptionButton array, CheckBox, Timer) and their
events.

![Hello](docs/screenshots/example-hello.png)

**Notepad**: menus with shortcuts, the CommonDialog control (Open, Save, Font), a multi-line
TextBox and the Clipboard.

![Notepad](docs/screenshots/example-notepad.png)

**Shapes**: graphics on a PictureBox (`Line`, `Circle`, `FillStyle`, `Print`) and a Timer
animation of user-defined types.

![Shapes](docs/screenshots/example-shapes.png)

**Explorer**: DriveListBox and DirListBox, and the ListView and StatusBar of the Common Controls.
The files are listed with `Dir$`, `FileLen` and `FileDateTime`.

![Explorer](docs/screenshots/example-explorer.png)

**Chart**: MSFlexGrid and MSChart, with a two-dimensional array as `ChartData`.

![Chart](docs/screenshots/example-chart.png)

**Address Book**: a DAO database made by the program (`CreateDatabase`, a TableDef, an index),
with a Data control and TextBoxes bound to its fields.

![Address Book](docs/screenshots/example-addressbook.png)

## Download

Every release has a folder `LinBASIC-Studio-<version>` with these files:

| File | Contents |
|---|---|
| `LinBASIC-Studio-<version>-linux-x86_64.zip` | Linux: the AppImage (IDE + compiler + Tiny C Compiler) |
| `LinBASIC-Studio-<version>-win32.zip` | Windows 7 or later, 32- or 64-bit: the portable IDE + compiler |
| `LinBASIC-Studio-<version>-win64.zip` | Windows 7 or later, 64-bit: the portable IDE + compiler |
| `SHA256SUMS` | the checksums of the zips |

Each zip also has `README.md`, `LICENSE` and `licenses/`, the licenses of the third-party software
it carries. The AppImage runs on Ubuntu 24.04 and other current x86-64 Linux distributions:

```sh
unzip LinBASIC-Studio-2.1.14-linux-x86_64.zip
cd LinBASIC-Studio-2.1.14-linux-x86_64
chmod +x LinBASIC-Studio-2.1.14-x86_64.AppImage
./LinBASIC-Studio-2.1.14-x86_64.AppImage
```

## Quick start

**In the IDE**

1. Start the AppImage, or `LinBASIC Studio.exe` on Windows.
2. Choose **File → Open Project…** and open `examples/Hello/Hello.vbp`, or start a new Standard
   EXE project with **File → New Project**.
3. Press **F5** (*Run → Start*). The project is compiled and runs, and `Debug.Print` writes to the
   Immediate window.
4. To keep the program, choose **File → Make Hello…**, pick the target system and press **OK**.

**On the command line**

```sh
./LinBASIC-Studio-2.1.14-x86_64.AppImage --lbvc examples/Hello/Hello.vbp -o hello                        # Linux
./hello
./LinBASIC-Studio-2.1.14-x86_64.AppImage --lbvc examples/Notepad/Notepad.vbp --target win64 -o out/Notepad.exe   # Windows
```

A program with forms gets `libvbforms.so` next to it and uses the Qt 6 of the computer when it runs on
its own (`sudo apt install libqt6widgets6`).

## Windows

The Windows editions are portable. Extract the zip anywhere you can write to, such as your
Documents folder or a USB stick (not *Program Files*), and start `LinBASIC Studio.exe`. Nothing is
installed, and the settings stay in the `settings` folder next to it.

```
LinBASIC-Studio-2.1.14-win64\
  LinBASIC Studio.exe   the IDE
  lbvc.cmd              the compiler:  lbvc MyProject.vbp -o MyProject.exe
  python\               Python 3.8 with PyQt5 and QScintilla (the IDE)
  ide\, compiler\, data\vb6\
  runtime\              the runtime as DLLs, the Tiny C Compiler, Qt 5 for the forms
  portable.ini          keeps the settings in settings\ (without it: %APPDATA%\linbasic-studio)
```

* The IDE works as on Linux: **F5** runs the program under the debugger, and **File → Make** builds
  a Windows `.exe`. The 32-bit edition makes 32-bit programs, which run on every Windows from 7 on.
  The 64-bit edition makes 64-bit programs.
* A program with forms goes into a folder with the DLLs it needs (`vbrt.dll`, `vbforms.dll`, Qt 5.15).
  The folder runs on Windows 7, 8, 10 and 11 without installing anything.
* A Windows program is a GUI program, as VB6 makes it, also when it has no forms: `MsgBox` and `InputBox`
  show the dialogs of Windows. **Project → Properties → Make → Windows Program** can make it a console
  program instead (its standard input and output in a console window; LinBASIC Studio keeps the choice as
  `Subsystem=Console` under `[LinBASIC]` at the end of the `.vbp`, which VB6 leaves alone; `lbvc --console`
  does the same). **F5** runs a console program in a console window of its own (see
  [Console programs](#console-programs)).
* On Windows, `Declare` calls the real DLLs (kernel32, user32 and your own, `__stdcall` on 32-bit).
  `AddressOf` gives a real procedure that Windows calls back: a window procedure in a `WNDCLASSEX` for
  `RegisterClassEx`, `SetWindowLong`, `SetTimer`, `EnumWindows` … So a program without forms can make its
  own windows with `CreateWindowEx` and run its own message loop. Its Types are those of 32-bit Windows
  (a `Long` for a handle or a pointer): the 64-bit edition gives `RegisterClassEx`, `GetMessage`,
  `DispatchMessage`, `BeginPaint`, `GetWindowLong(GWL_WNDPROC)` … Windows' own 64-bit structures and
  takes them back, and `DefWindowProc` gets the whole `lParam` of the message.
  The code page and the regional settings are those of Windows.
* On Linux the same program runs too: LinBASIC Studio has the window classes of `user32` itself
  (`RegisterClassEx`, `CreateWindowEx`, the window procedure with `WM_CREATE`, `WM_PAINT`, `WM_SIZE`, the
  mouse and the keys, `WM_TIMER`, `WM_CLOSE`, `WM_DESTROY` …, `DefWindowProc`, `GetMessage`, `PeekMessage`,
  `DispatchMessage`, `PostMessage`, `BeginPaint` with the GDI procedures on the window, `SetWindowLong`
  subclassing with `CallWindowProc`).
* Windows 7 needs SP1 with the Universal C Runtime update KB2999226, which Windows Update installs.
  A Windows 7 SP1 that does not get its updates needs two installs from Microsoft's downloads: the
  **Visual C++ 2015 Redistributable** (`vc_redist.x86.exe` for the 32-bit edition, `vc_redist.x64.exe` for the
  64-bit one) and the update **KB3063858** (`Windows6.1-KB3063858-x86.msu` or `-x64.msu`, the update of the
  loading of DLLs that Python 3.8 asks for); then the IDE starts (reported by a Discord user).
* When `LinBASIC Studio.exe` cannot start the IDE it shows why, and what Python wrote is in
  `LinBASIC Studio.log` next to it (or in `%TEMP%` when that folder cannot be written).
* **Antivirus:** F5 builds a new `.exe` and runs it from the temporary folder of LinBASIC Studio
  (`%TEMP%\LinBASIC Studio`, or the one set in Tools → Options → Environment → Temporary folder). An
  antivirus that blocks or slows this down can be told to leave that one folder alone (see
  [The IDE](#the-ide)).
* **Known issue, Windows 7 (issue #10):** a hidden `api-ms-win-core-path-l1-1-0.dll` in
  `C:\Windows\System32` (Windows 7 has no such file: another program put it there) breaks the paths of
  Python 3.8, so the 64-bit IDE stops with *No module named 'encodings'*. The launcher names the file when it
  is there; rename it in a Command Prompt run as administrator:
  `ren C:\Windows\System32\api-ms-win-core-path-l1-1-0.dll api-ms-win-core-path-l1-1-0.dll.bak`
* Qt 6 needs Windows 10, so the Windows IDE and the Windows programs use Qt 5.15 and Python 3.8, the
  last versions for Windows 7. The IDE is written for PyQt6 and runs on PyQt5 under the names of PyQt6.

## Console programs

A Standard EXE without forms that starts in `Sub Main` is a console program when it reads and writes the
console. VB6 has no console object; LinBASIC Studio opens the standard streams as files, on Linux and on
Windows:

```vb
Sub Main()
    Dim fo As Integer, fi As Integer, s As String
    fo = FreeFile: Open "/dev/stdout" For Output As #fo
    fi = FreeFile: Open "/dev/stdin" For Input As #fi
    Print #fo, "What is your name?"
    Line Input #fi, s
    Print #fo, "Hello, "; s
    Close #fi, #fo
End Sub
```

* `"/dev/stdout"`, `"/dev/stdin"`, `"/dev/stderr"`, `"CON"` (for input the standard input, else the standard
  output), `"CONIN$"` and `"CONOUT$"` work on both systems, also when the output goes to a pipe or a file
  (`./prog | less`, `./prog > out.txt`). The text is UTF-8 on Linux and Unicode in the console of Windows, so
  Greek or any other language shows as it was typed. `Do While Not EOF(fi)` reads all of the input, as a filter.
* `GetStdHandle` with `WriteFile` / `ReadFile` (and `WriteConsoleA` / `ReadConsoleA`), as VB6 programs do it,
  work too; on Linux LinBASIC Studio has these procedures itself.
* **F5** runs a console program in a window of its own: a terminal on Linux (GNOME Terminal, Konsole, Xfce
  Terminal, MATE Terminal, Tilix, Terminator, kitty, Alacritty or xterm), a console window on Windows.
  `Debug.Print` still goes to the Immediate window and run-time errors to the IDE; the window waits for a key
  at the end, and **Run → End** closes it. The IDE takes a project for a console program when
  **Project → Properties → Make** says *Console program*, or when its code opens one of the names above or
  calls `GetStdHandle`, `ReadConsole` or `WriteConsole`. A program without forms that only shows `MsgBox`
  gets no window.
* **File → Make:** on Linux the program uses the terminal it is started from. For Windows choose
  **Project → Properties → Make → Console program**: a Windows program (the default, as in VB6) has no
  console, and Make says so in the Output window.
* **The code page:** VB6 keeps the files of a project in one ANSI code page. When the code has characters that
  the project's code page has not (Greek text in a project of cp1252), the IDE offers the code page that has
  them all and keeps it in the `.vbp` as `CodePage=cp1253` under `[LinBASIC]`; the compiler reads the files
  with it, and on Linux the program uses it as its ANSI code page (files, `Declare`s). A save goes through a
  temporary file, so an error never leaves an empty file.

## Examples

The [`examples/`](examples) folder has small VB6 projects that show the main parts of LinBASIC
Studio, written in the file format of VB6.

| Project | What it shows |
|---|---|
| [`Hello`](examples/Hello) | a form and its controls: Label, TextBox, CommandButton (Default, Cancel), Frame, an OptionButton array, CheckBox, Timer, MsgBox |
| [`Notepad`](examples/Notepad) | menus and shortcuts, the CommonDialog control, a multi-line TextBox, the Clipboard, text files, `Form_QueryUnload` |
| [`Shapes`](examples/Shapes) | ScaleMode in pixels, `Line` (B, BF), `Circle` (ellipses, fills), `Print`, AutoRedraw, a Timer, a `Type` array and `With` |
| [`Explorer`](examples/Explorer) | DriveListBox, DirListBox, ListView (report view, sorting by column) and StatusBar of MSCOMCTL.OCX, `Dir$` |
| [`Chart`](examples/Chart) | MSFlexGrid and MSChart, `ChartData` from an array, the chart types, a Dropdown List ComboBox |
| [`AddressBook`](examples/AddressBook) | DAO: `CreateDatabase`, TableDef, Index, `Execute`, a Data control, bound TextBoxes, AddNew and Delete |

### Hello, LinBASIC Studio

```vb
Private Sub cmdSay_Click()
    Dim msg As String
    If Trim$(txtName.Text) = "" Then
        MsgBox "Please type your name first.", vbExclamation, App.Title
        txtName.SetFocus
        Exit Sub
    End If
    msg = optGreeting(IIf(optGreeting(0).Value, 0, 1)).Caption & ", " & txtName.Text & "!"
    If chkCapitals.Value = vbChecked Then msg = UCase$(msg)
    MsgBox msg, vbInformation, App.Title
End Sub

Private Sub tmrClock_Timer()
    lblClock.Caption = Format$(Now, "hh:nn:ss")
End Sub
```

### A database made by the program

```vb
Private Sub MakeDatabase(ByVal file As String)
    Dim db As DAO.Database, td As DAO.TableDef
    Set db = DBEngine.Workspaces(0).CreateDatabase(file, dbLangGeneral)
    Set td = db.CreateTableDef("Contacts")
    td.Fields.Append td.CreateField("ID", dbLong)
    td.Fields("ID").Attributes = dbAutoIncrField
    td.Fields.Append td.CreateField("FullName", dbText, 60)
    td.Fields.Append td.CreateField("Phone", dbText, 30)
    db.TableDefs.Append td
    db.Execute "INSERT INTO Contacts (FullName, Phone) VALUES ('Ada Lovelace', '+44 20 7946 0001')"
    db.Close
End Sub
```

Your own VB6 projects should open and compile the same way. Their files are saved in the layout
VB6 writes, so the projects go on working in VB6.

## The IDE

* **Projects:**
  * Standard EXE, ActiveX EXE, ActiveX DLL and ActiveX Control projects, and project groups (`.vbg`)
    with File → Make Project Group
  * Project → References and Components, Add Form / MDI Form / Module / Class / User Control /
    Property Page / Data Environment / Data Report
  * Project → Properties with the General, Make, Compile, Component and Debugging tabs, written to
    the `.vbp` as VB6 writes them
  * the Resource Editor (Add-Ins → Add-In Manager → VB 6 Resource Editor): string tables, bitmaps,
    icons, cursors and custom resources in a `.res` file, byte for byte as VB6 writes it; its **Image
    Editor** (Edit Image..., New Icon / New Cursor / New Bitmap) draws them pixel by pixel: the device
    images of an icon (16x16 to 256x256; monochrome, 16, 256 colours, true colour, 32-bit with alpha), the
    Screen colour (transparent), the hot spot of a cursor; Pencil, Line, Rectangle, Ellipse, Fill, Eraser,
    Pick Color, Undo / Redo
* **The tools of the Visual Studio 6 CD** (Tools menu; on their own with `python3 -m lbstudio.<tool>` from the
  `ide` folder), our own:
  * **ActiveX Control Test Container** (`testcont`, as TSTCON32): Edit → Insert New Control takes a user control of
    the project (or a `.ctl` file) and runs it in a small program of its own, inside the window where X11 or
    Windows allow it; Control → Invoke Methods ("Value (PropGet)", "Value (PropPut)", "Refresh (Method)", the
    parameters and their types, the Return Value "5 (VT_I4)", the Exception Description and Source), the log of
    its events ("Counter: Changed {NewValue=5}", "Counter: Property Change: Value"), Save to Property Bag (what
    its WriteProperties writes), Save State / Load State
  * **Error Lookup** (`errlook`, as ERRLOOK): a number (5, -2147467259, `0x80004005`, `&H800A0009&`) and every text it
    has: an error of Visual Basic, of Jet / DAO, of ADO, of Windows, an HRESULT (FACILITY_WIN32 and
    FACILITY_CONTROL taken apart); `python3 -m lbstudio.errlook 3021` prints them
  * **Spy** (`spy`, as Spy++): the tree of the windows of the program the IDE runs (or of one it starts:
    `python3 -m lbstudio.spy <program>`), the Properties of a window (General, and those of VB), the log of its
    messages with the names of Windows (WM_LBUTTONDOWN, WM_SIZE ...) and of the events the program fires
  * **Client Registration** (`clireg`, as CLIREG32) and the **Remote Automation Connection Manager** (`racmgr`, as
    RACMGR32) of VB6 Enterprise (see [Remote Server Files and Remote Automation](#remote-server-files-and-remote-automation))
  * the files are read and written in the layout of VB6: a file you did not change is saved byte
    for byte, in the code page of your system or the one set in Tools → Options
* **The form designer:**
  * the 20 intrinsic controls and those of the `.ocx` libraries; draw a control with the mouse, or
    double-click a tool
  * move and size on the grid, select with a rubber band or Ctrl+click, arrow keys, Cut / Copy /
    Paste (with control arrays) and Undo
  * the Format menu: Align, Make Same Size, Size to Grid, Horizontal / Vertical Spacing, Center
    in Form, Order, Lock Controls; the grid settings in Tools → Options
  * the Form Layout window (StartUpPosition) and the Color Palette
  * the position and size of the selected control in the Standard toolbar
  * double-clicking a control opens the code of its default event
  * the property pages of the `.ocx` controls, as VB6 shows them: (Custom) in the Properties
    window, Properties in the menu of the control, or Shift+F4. The General pages, Color, Font and
    Picture, the lists (the Tabs of a TabStrip, the Panels of a StatusBar, the Buttons and
    ButtonMenus of a Toolbar, the Column Headers of a ListView, the Images of an ImageList, the
    Bands of a CoolBar), the Columns, Layout, Splits and Format pages of the DataGrid and the
    DBGrid, and the eight pages of the MSChart; what they set is written to the `.frm` and the
    `.frx` as VB6 writes it
* **The Properties window (F4):**
  * every property of the forms and controls, Alphabetic and Categorized, with the value lists of
    VB6, the Palette / System colors and the Font dialog
  * pictures, lists and long texts go to the `.frx` in the byte layout of VB6
* **The Menu Editor (Ctrl+E):** with the checks of VB6.
* **The code window:**
  * the Object and Procedure boxes, folding, light and dark themes
  * IntelliSense: List Members, Parameter Info, Quick Info, List Constants and Complete Word, with
    the shortcuts of VB6 (Ctrl+J, Ctrl+Shift+J, Ctrl+I, Ctrl+Shift+I, Ctrl+Space)
  * Comment / Uncomment Block, Bookmarks, Window → Split, Insert File, Add Procedure and
    Procedure Attributes
  * the bookmarks and the breakpoints stay with the project: unlike VB6, they come back when the
    project opens again, from `<project>.lbw` next to the `.vbp` (written when the project is saved or
    closed; a mark finds its line by its text when the file changed outside the IDE)
  * File → Print with the options of VB6 (code, Form Image, Form As Text; Print to File as PDF)
* **The Object Browser (F2):** the libraries, classes and members of VB / VBA / VBRUN, of the
  References and Components and of your own project, with Search and View Definition.
* **The debugger:** breakpoints (F9), Step Into (F8), Step Over (Shift+F8), Step Out
  (Ctrl+Shift+F8), Run To Cursor (Ctrl+F8), Set Next Statement (Ctrl+F9), Break (Ctrl+Break),
  Locals, Watches (also Break When Value Is True / Changes), Quick Watch (Shift+F9), Call Stack
  (Ctrl+L), Error Trapping, the values under the mouse and the Immediate window.
* **Edit and Continue:** in break mode the code changes and the program goes on with it, as in VB6.
  F5, F8 and Set Next Statement first compile the procedures that changed into a library the program
  loads (a `.so` on Linux, a `.dll` on Windows). The call that runs continues in its new version, with
  the values of its variables and its On Error, from the same line. The edited line of a run-time error
  runs again. Changes that VB6 cannot continue with ask the same question VB6 asks, "This action will
  reset your project, proceed anyway?", when the line is left: anything Public, a Type or an Enum, a
  procedure's name or parameters, a changed declaration of a procedure on the call stack. Cancel puts
  the code back (the rules come from the VB6 IDE itself; see the tests in `tests/ec`). In a group of
  projects the code of its ActiveX DLLs changes too, and so does the code of an ActiveX DLL in its own Run, while a
  program calls it (Linux: a program of LinBASIC compiled while the DLL runs; Windows: the DLL is a COM server, any
  program can call it). A new Private member variable of a class is kept beside the objects made before the change.
* **Refactoring:**
  * Definition (Shift+F2), Last Position (Ctrl+Shift+F2) and Find References (Shift+F12)
  * Rename Symbol (Ctrl+Shift+R): variables, procedures, properties, Types, Enums, controls with
    their event procedures, forms, classes and modules
  * Extract Procedure (Ctrl+Shift+M)
* **The designers of the Data Environment and the Data Report.**
* **The UserConnection designer of RDO:** Project → More ActiveX Designers → Microsoft UserConnection.
  The connection is a DSN or a DSN-less connect string, with its user, prompt, timeouts and cursor library.
  Its queries are SQL with parameters or stored procedures (Insert Query, Insert Multiple Queries).
  The `.dsr` is written as VB6 writes it. VB6 rebuilds the `.DCA` cache next to it, so LinBASIC Studio
  removes the cache of a designer it changes.
  Debug Stored Procedure opens the [T-SQL Debugger](#the-t-sql-debugger) on a query based on a stored procedure.
* **Output:** compile errors and run-time errors go to the Output tab at the bottom (with
  Immediate, Locals, Watches and References), and a double click opens the code at the line.
* **Temporary files:** everything the IDE writes for a while goes into one folder of its own: the program
  that **Run (F5)** builds and runs, the work of **File → Make** and of the compiler, and the user controls
  that the designer draws. By default that folder is `%TEMP%\LinBASIC Studio` on Windows and
  `/tmp/linbasic-studio-<uid>` on Linux. **Tools → Options → Environment → Temporary folder** can name
  another one. What a run that ended badly left there is removed a day later. The programs you run keep the
  `TEMP` folder of the system, as in VB6.
  If an antivirus stops or slows down F5, exclude this one folder from scanning rather than all of
  `%TEMP%`. Use a folder that only LinBASIC Studio writes to, because nothing in it is scanned. The `.exe`
  that **File → Make** writes goes next to the project, so that folder may need the exclusion too.
* **The window layout of VB6:** the menus and toolbars (Standard, Edit, Debug, Form Editor) of VB6;
  each tool window has its context menu with Dockable and Hide, and Tools → Options → Docking says
  which ones dock.
* **View → Toolbars → Customize:** the Toolbars, Commands and Options tabs of VB6. New toolbars, commands
  dragged onto the toolbars and menus (Ctrl+drag copies, dragging off removes), Modify Selection, Change
  Button Image and the Button Editor, the Shortcut Menus of the IDE, Reset; what you change is kept.
* **The Data View (View → Data View Window):** Data Links (the Data Link Properties of Jet and ODBC) and
  the connections of the Data Environments, with their tables, views, stored procedures and columns. Open
  shows the rows of a table, which can be changed.
* **The Query Designer:** Design of a Data Environment command, or its SQL Builder. The Diagram, Grid,
  SQL and Results panes, joins from the relations, Sort, Group By, the Select, Insert, Insert Values,
  Update, Delete and Make Table queries, Verify SQL Syntax and Run, with the Query, Diagram and View menus
  of VB6. The SQL goes back to the command.
* **The Visual Database Tools (VB6 Enterprise):** the Data View of a connection to SQL Server, Jet,
  SQLite, MySQL / MariaDB or PostgreSQL shows Database Diagrams, Tables (their columns and triggers),
  Views and Stored Procedures. The commands of VB6 are on their menus: New Table, Design, New Trigger,
  New Diagram, Open, New View, New Stored Procedure, Delete ("Delete 'Pubs'?"), Rename, Save As Text and
  Filter by Owner.
  * **Table Designer** ("Design Table:Books", "New Table:" after Choose Name):
    * the grid of the columns, with the key of the primary key on its row
    * the row menu: Set Primary Key, Insert Column, Delete Column, Properties
    * the messages of VB6, such as "The setting for Length must be from 1 to 4000."
    * File → Save Books runs the DDL of the database
    * File → Save Change Script asks as VB6 does, then saves the script as `DbDgmN.sql`
  * **The change scripts:**
    * SQL Server's scripts are the same as VB6's, byte for byte after the header: in-place `ALTER TABLE`
      changes, or the table made again through `Tmp_<table>` (`IDENTITY_INSERT`, `CONVERT` and
      `sp_rename`, with its key, indexes, checks, relationships and triggers made again)
    * the other databases get the same changes in their own SQL
    * checked on SQL Server 7.0 (the scripts were run there) and on MySQL 8
  * **Database Diagrams:**
    * tables dragged from the Data View; their columns shown as Column Names, Keys, Name Only, Column
      Properties or Custom
    * a relationship made by dragging a column onto another table (Create Relationship)
    * the menus of a table, a relationship and the diagram as VB6 has them, with the Diagram menu and
      View → Table / Zoom
    * Properties: the Tables (CHECK constraints), Relationships and Indexes/Keys tabs
    * Save: the tables it changed, then the diagram
    * a diagram is kept in the database, in a table `lb_diagrams`. In SQL Server, the diagrams that VB6
      saved (`dtproperties`) are read too: their tables, and where they are on the page
  * **Stored procedures and triggers:**
    * New Stored Procedure and New Trigger start from VB6's templates (for SQL Server)
    * Design shows the text, with `CREATE` turned into `Alter` for SQL Server
    * the toolbar has New, Open Text File, Save To Database, Save As Text, Print, Find, Cut, Copy and Paste
    * Run runs a procedure with its parameters; for SQL Server, Debug... opens the
      [T-SQL Debugger](#the-t-sql-debugger) on it, as in VB6
    * Line and Column in the status bar
  * **Jet:** no CHECK constraints, triggers or Filter by Owner. Its stored procedures and views are its
    queries

## Projects of VB3 and VB4

File → Open Project (and `lbvc`) opens a project of Visual Basic 3.0 (`.MAK`) or of Visual Basic 4.0 16-bit (`.VBP`)
the way VB6 does, and asks what VB6 asks, in its order:

* a form saved in the **binary format** of VB3 cannot be loaded ("... is in binary format and cannot be loaded into
  VB6"): Yes leaves it out of the project. Save it as text in VB3 first (File → Save As, *Save as Text*)
* a `.VBX` that is not there: "File not found" (or "Path not found"), Continue Loading Project? `MSOLE2.VBX` is left
  out; a `.VBX` that is a text file becomes a module, as in VB6
* the **Custom Control Upgrade** dialog, for the `.VBX` files that are there: the controls that are upgraded to their
  32-bit `.ocx` (CMDIALOG, GRID, GAUGE, MSCOMM, MSMASKED, MSOUTLIN, SPIN, THREED, GRAPH, PICCLIP, MCI, MSMAPI, ANIBUTON,
  KEYSTAT: the `[VBX Conversions32]` of VB6's `VB.INI`) and those that have no upgrade, which become **PictureBoxes**
* "This file was saved in a previous version of Visual Basic", OK / OK For All, for each form
* the **DAO 2.5** question (Add / Don't Add, *Don't display this dialog in the future*, which LinBASIC Studio remembers)
* "Errors during load. Refer to '...log' for details"

The project is then the one VB6 makes: the `.MAK` is saved as a `.vbp` under its own name, the forms (of VB2, VB3 and
VB4) in VB6's format: `VERSION 5.00`, the `VB.` classes, `Appearance`, `BackColor`, `ForeColor`, the font of VB3
(MS Sans Serif 8.25 bold), `ClientLeft` / `ClientTop` / `ClientWidth` / `ClientHeight` in whole pixels, `TabIndex`,
the `Object =` lines of the `.ocx` files with the properties of each control as the `.ocx` writes them, `Private`
event procedures; and a `.log` file for each form with the lines VB6 writes (a class that was not loaded, a property
name that is invalid). A project of VB4-16 gets its 16-bit `.ocx` files as their 32-bit ones, and its references in
VB6's order. All these files are byte for byte the ones VB6 writes (checked with VB6 on the forms, projects and
controls of the tests).

`lbvc` compiles a `.MAK` itself (it converts it first, in a temporary folder, as the IDE does, with VB6's answers
to the questions and *Add* to the DAO 2.5 one).

**The DAO 2.5/3.51 Compatibility Library.** The *Add* of the DAO question references it, as in VB6. It is DAO 3.51
(Jet 3.5) with the members of DAO 2.x that DAO 3.x keeps hidden:

* `Database.CreateDynaset`, `CreateSnapshot`, `OpenTable`, `ListTables`, `ListFields`, `ExecuteSQL` (ODBC
  databases only: on Jet it is error 3001, as in DAO), `OpenQueryDef`, `DeleteQueryDef`, `BeginTrans`, `CommitTrans`,
  `Rollback`
* `QueryDef.CreateDynaset`, `CreateSnapshot`, `ListParameters`; `DBEngine.FreeLocks`, `SetDefaultWorkspace`,
  `SetDataAccessOption` (also without `DBEngine.`)
* `Recordset.CreateDynaset`, `CreateSnapshot` (with its `Filter` and `Sort`), `ListFields`, `ListIndexes`, `Indexes`
* the types `Dynaset`, `Snapshot` and `Table` (a `Recordset`)

The recordsets these members give are those of DAO 2.x, as in VB6: `Type`, `AbsolutePosition`, `EditMode` and the
other properties DAO 2.x did not have are error 3251 on them, and `ListTables`, `ListFields`, `ListIndexes` and
`ListParameters` give the snapshots of DAO 2.x with their fields. Without the library (a reference to DAO 3.51 or
3.6) these members are a compile error ("Function or interface marked as restricted ..."), as in VB6.

## Add-Ins and wizards

Add-Ins → Add-In Manager loads them as in VB6 (Loaded, Load on Startup); each one then has its
command in the Add-Ins menu. Their pages follow VB6's; the code they write, their texts and their
pictures are LinBASIC Studio's own.

* **Application Wizard** (also File → New Project → VB Application Wizard): a new application with an
  MDI, SDI or Explorer main form, its menus, toolbar and status bar, resources, a web browser, the
  standard forms (Splash, Login, Options, About and the form templates) and data forms; profiles
  (`.rwp`) and the Toolbar Wizard.
* **Data Form Wizard:** forms bound to an Access or ODBC database: a single record (ADO code, a
  class or the ADO Data control), a grid, master / detail, an MSHFlexGrid or an MSChart.
* **Class Builder Utility:** the classes and collections of a project with their properties, methods,
  events and enums.
* **ActiveX Control Interface Wizard** and **Property Page Wizard:** the interface of a user control
  (properties, methods, events mapped to its controls) and its property pages.
* **ActiveX Document Migration Wizard:** makes user documents (`.dob`) of the forms of a project and the
  project an ActiveX DLL or EXE, as VB6's add-in does - the same `.dob` files, line for line: the properties a
  document has not left out, `NegotiatePosition` for the menus, `UserDocument_Initialize` calling `Form_Load`,
  `Form_` events renamed, and with "Comment out invalid code?" `Me.` made `UserDocument.`, the statements a
  document cannot run commented out and the doubtful ones marked (search on `[AXDW]`); VB6's pages and texts, and
  its Summary Report; see [ActiveX Documents](#activex-documents).
* **Data Object Wizard:** classes that are a source of data from the commands of a Data Environment,
  and user controls bound to them (single record, ListBox, ComboBox, DataGrid).
* **Visual Data Manager:** the VisData of VB6 (Add-Ins → Visual Data Manager): Access `.mdb` databases
  (Jet 3 and Jet 4) and ODBC sources; the Database Window with properties, tables, indexes
  and queries; the SQL Statement window; record forms (Table, Dynaset, Snapshot; with or without a Data
  control, or a grid) with Find and Seek; Table Structure (Add Field, Add Index, Print Structure); Copy
  Structure, Query Builder, Data Form Designer (a form added to the project), Global Replace,
  Attachments, Import / Export, transactions, Compact and Repair. The ISAM formats (dBASE, FoxPro,
  Paradox, Excel, Text) open and are made from the menus, through Jet 3.5 as VB6's VisData opens them
  (Btrieve gives Jet's message, as on a computer without it); Utility > SYSTEM.MD? and Groups/Users: the users,
  groups and permissions of a workgroup (see [Workgroup security](#workgroup-security)).
* **Package and Deployment Wizard** (and `lbvc --package`): a portable package of the program with
  everything it needs: on Linux an AppImage, a folder or a `.tar.gz`; for Windows a folder or a `.zip`
  (no setup program).
* **API Viewer:** the Constants, Declares and Types of the Windows API for VB6 (32 bits), copied into
  the code (Insert) or to the clipboard. Its database, `LBAPI.TXT` (4342 Declares, 26318 Constants,
  2351 Types), is made by `tools/mkapi.py` from the headers and import libraries of MinGW-w64; the
  status bar tells which procedures the runtime carries out itself on Linux. It also runs on its own:
  `python3 -m lbstudio.apiviewer`.

* **Add-In Toolbar:** a toolbar under the Standard one with a button for each add-in you choose
  (Add/Remove Toolbar Items, also the add-ins you made); a button starts its add-in without loading it in the
  Add-In Manager (an add-in of your own gets `ext_cm_External`).
* **Template Manager:** Tools → Add Code Snippet, Add Menu and Add Control Set put code, menus or a set of
  controls of a template into the form or module in front: a snippet goes in at the caret, menus after the
  form's own, controls at its top left (as Paste: "create a control array?"), each with its code. The templates
  are LinBASIC Studio's own (code: Center Form, INI Files, Resource Strings; menus: File, Edit, View, Window,
  Help; controls: File Picker, Mover ListBox, OK Cancel Buttons); Tools → Options → Environment → Templates
  folder can name another one, such as the `VB98\Template` of your VB6.
* **Wizard Manager:** Add-Ins → Wizard Manager... makes a wizard project (an add-in: the form `frmWizard` with
  the steps Introduction Screen, Step 1–4 and Finished!, Help, Cancel, Back, Next, Finish) and manages its steps:
  a click puts a step in view, Add New Step, Insert Step, Move Up / Down, Move All Steps Off Screen; `NUM_STEPS` in
  the code follows.
* **Templates of New Project and Add Form, Module, Class…:** the dialogs of VB6. When LinBASIC Studio starts,
  New Project has the tabs New, Existing and Recent and "Don't show this dialog in the future"; File → New Project
  and File → Add Project list the project types, the wizards (`.vbz`) and the project templates. Project → Add Form,
  Add MDI Form, Add Module, Add Class Module, Add User Control, Add Property Page and Add User Document have New
  (the plain module, the wizards and the templates) and Existing. The templates are LinBASIC Studio's own, with their
  own code: forms About Dialog, Dialog, Log in Dialog, ODBC Log In, Options Dialog, Splash Screen, Tip of the Day,
  Web Browser; classes Complex Data Consumer and Data Source; user controls Colorful Control and Control Events;
  projects Addin, Data Project (a Data Environment, a Data Report and a form), ActiveX Document Dll and ActiveX
  Document Exe (a project with one user document) and VB Enterprise Edition Controls (the toolbox of the Enterprise
  Edition). A template added twice gets a new name (`frmAbout`, `frmAbout1`), as in VB6, and the add-ins
  see it as a new component (ItemAdded, ItemSelected). Tools → Options → Environment: When Visual Basic starts
  (Prompt for project / Create default project), When a program starts (Save Changes / Prompt To Save Changes /
  Don't Save Changes), Show Templates For (unchecked: Add Form adds a form at once) and the Templates Directory,
  which can be the `VB98\Template` of your VB6.
* **Visual Component Manager** (View → Visual Component Manager or its toolbar button; loaded on startup, as in VB6):
  the window of VB6's VCM with the toolbar (repositories, Up One Level, New Folder, Publish, Find, Cut / Copy /
  Paste, Show Folders, Properties), the Folders tree (the folders of VB6: Templates with Classes, Forms, Modules,
  Projects, User Controls, ..., and your own), the contents of a folder and the details of an item (description,
  keywords, author, files). **Publish** (the toolbar, the context menu of a folder, or Project → Publish → Source
  Files / Build Outputs in the Project Explorer) is VB6's Publish Wizard: the folder, the name, type and
  description, the keywords and the annotation, the files (the project's files in the order of the `.vbp`, with
  their `.frx`, `.ctx`, `.res` and `RelatedDoc` files), and "'X' already exists, Republish?" for an item of the same
  name. **Find** searches the names, descriptions, keywords and annotations by type ("N items(s) found").
  **Add to project** puts a form, class, module, user control, ... into the project (its files into the project's
  folder), and a project item opens as the project (or is added to the group); of a COM server or an ActiveX control
  it asks for a folder, puts the item's files there, registers the files the Publish Wizard's COM registration page
  checked (Windows: `regsvr32`, or `/regserver` for an `.exe`; Linux: the folder of the type library joins the folders
  of type libraries of Tools → Options, which Project → References / Components and the compiler read; an ActiveX
  project's `.vbp` goes into the compiler's registry of components; "Unable to register 'X'!" otherwise), then adds a
  reference to the server ("A Reference to the 'X' Server has been successfully added to your Project.", the
  `Reference=` line as VB6 writes it) or puts the control into the toolbox; **Save to disk** writes an item's files
  to a folder. The first time, the local repository asks whether to import the templates of the New Project and Add
  dialogs, as VB6's asks. The repository is a file of LinBASIC Studio's own (`.lbvcm`, SQLite; "Local Database" is
  `vcm.lbvcm` in the folder of the IDE's settings; New Repository... / Open Repository... in the context menu of a
  folder, as VB6); a `VCM.MDB` of
  VB6 (Microsoft Repository 2.0) opens with its folders, items, keywords and the files of its cabinets - read-only,
  unless Tools → Options → "Visual Component Manager: write to VB6's VCM.MDB" is checked (Phase 68). Then the VCM
  writes it as VB6's VCM does: New Folder, Rename, Delete (a folder with everything in it), Publish and Republish,
  the Properties of an item, Cut / Copy / Paste (also between a `.lbvcm` and the `VCM.MDB`, both ways) and the Usage
  Count of Add to project; VB6's VCM shows and uses what was written. The publish of a COM component (ActiveX Control,
  COM Server Library / Application) writes the model of its primary file's type library as VB6's VCM does (Browse
  Item Details in VB6 shows its interfaces and members), and a registered file gets the class id and version of its
  library. Each change is one transaction of the runtime's
  Jet engine (`lbdbinfo -jet-edit FILE.mdb OPERATIONS`): the new file is written next to the old one, read back and
  checked, then renamed over it; if anything fails, or another program has the file open (VB6, Access, a program of
  LinBASIC Studio), nothing is written and the message says why ("Could not use '...'; file already in use."). The
  first change of a session copies the file to `vcm-backups` in the folder of the IDE's settings (`VCM-<date>-<time>.MDB`);
  close VB6 (or at least its VCM) before you change its repository from LinBASIC Studio.
* **Visual Modeler:** load "Visual Modeler Add-In" (the connection to the projects) and "Visual Modeler Menus
  Add-In" (Add-Ins → Visual Modeler → Reverse Engineering Wizard, Browse Class Diagram, About Visual Modeler AddIn)
  in the Add-In Manager, as in VB6. The **Reverse Engineering Wizard** makes a model of the project: its classes,
  modules (`<<Module>>`) and forms (`<<Form>>`, with their controls) in the tiers User Services, Business Services and
  Data Services (drag the items into a package, as in VB6; the context menu of an item assigns it too), their members (Public variables, constants, events, properties - a `Get` / `Let`
  pair is one -, Subs, Functions, Declares), the associations of the members typed with a class of the project, and
  the realizations of `Implements`; it gives VB6's estimate ("N members. Estimated to less than one minute.") and its
  log. The Visual Modeler window has the model's browser, the documentation of an element and the class diagram
  (the three tiers, the classes with their attributes and operations, the associations with their roles,
  realizations; drag to move, Tools → Layout Diagram), the **Class Wizard** (a new class: name, documentation, tier,
  the class it implements, methods and properties) and the class specifications. The **Code Generation Wizard**
  (Tools → Generate Code) writes the classes of the model into the project as VB6's does: `Attribute VB_Ext_KEY =
  "RVB_UniqueId"`, a `'##ModelId=` line above each member, the documentation and `Option Base 0` at the top, the
  members a class gets from the interfaces it implements, the debug code of `Class_Initialize` / `Class_Terminate`,
  new classes from VB6's template with their error handler, the modules `modErrorHandling` and `modClassIDGenerator`
  (LinBASIC Studio's own text) and `RelatedDoc=` in the `.vbp`. **Preview...** shows VB6's pages for a class: Class
  Options (Instancing, Collection Class), Property Options and Role Options (Generate Variable, Constant, New,
  WithEvents, Array bounds, Property Get / Set / Let, with the lines they make) and Method Options (Method Type,
  Static, Library / Alias Name); the General Options (debug code, `Err.Raise`, comments, new collection classes)
  change the code as VB6's do. An attribute or a role with property procedures becomes `m<Name>` with `Property Get`
  / `Let` / `Set` at the end of the class; a role with the multiplicity `n` is a variable of the collection class of
  its class (`Collection`, or the class its Class Options name, which the wizard then generates with VB6's `Item`,
  `Add`, `Remove`, `Count`, `NewEnum`), a bounded one an array. A model is saved as a Rational Rose 4.2 `.mdl` file
  (Petal text, as VB6 writes it, with its tiers and class views, the options of its elements and the component
  diagram, so VB6's Visual Modeler opens it; a `properties` section of a file read is written back as it was); the
  `.mdl` files of VB6's Visual Modeler open, and File → Export Diagram writes a PNG or an SVG. The diagram has the
  three tiers side by side as VB6's: each one as wide as its classes need, a new class under the others of its tier;
  the classes of no tier are on the Package Overview of Unassigned. The browser opens the Package Overview of each
  package, the component diagram Main (the project's component) and the Deployment View, each in its window.

The add-ins of VB6 that are not in LinBASIC Studio stay in the Add-In Manager, grey: DTC Framework Registrar and
Source Code Control (SourceSafe) - on Windows, when VB6 is installed, they are its compiled
add-ins instead (see below). On Linux, add-ins are written in BASIC in LinBASIC Studio.

### Add-ins compiled by VB6 (Windows)

In the IDE of the `win32` and `win64` packages the Add-In Manager also lists the add-ins of the registry and of
`VBADDIN.INI`, as VB6 does: `HKEY_CURRENT_USER\Software\Microsoft\Visual Basic\6.0\Addins\<ProgID>` with
`FriendlyName` (a `#<number>` is the string of the add-in's satellite DLL), `Description`, `LoadBehavior` and
`CommandLineSafe`, and the `[Add-Ins32]` lines of `C:\Windows\vbaddin.ini` (named by their class's description), one
row for each name, in VB6's order. Check Loaded/Unloaded, Load on Startup or Command Line as in VB6; OK writes
`LoadBehavior` back as VB6 does (1 Load on Startup, 2 loaded now, 4 Command Line), so VB6 and LinBASIC Studio share
the setting. The add-ins of VB6 that LinBASIC Studio has itself (Resource Editor, the wizards, API Viewer, Add-In
Toolbar, Template Manager, Wizard Manager, VCM, Visual Modeler) keep their rows of LinBASIC Studio.

To install an add-in made with VB6 (or a free one such as MZ-Tools 3), install or register it as for VB6
(`regsvr32 TheAddIn.dll`, the add-in's own setup, or the `Addins` key its documentation gives); it then appears in
Add-Ins → Add-In Manager. An add-in you make with VB6 itself registers its key when VB6 builds it (the Connect
designer). The add-in runs in `runtime\win32\lbaddinhost.exe` (a 64-bit add-in in `runtime\win64\lbaddinhost.exe`),
which the IDE starts for it; its menus and buttons appear in the IDE's menus and toolbars (and context menus such as
the Project Explorer's), its forms and message boxes on top of the IDE, its tool windows (`Windows.CreateToolWindow`)
dockable in the IDE. It sees the IDE through VBIDE as in VB6: VBE, VBProjects, VBComponents, CodeModule (also
Members), CodePanes and the selection, Windows, CommandBars, Addins, References, Properties, VBForm and VBControls,
and the events of the command bars, projects, components, references, files, controls and builds. `CodeModule`
gives VB6's lines: VB6 keeps the members' `Attribute` lines (`Attribute Foo.VB_Description = ...`) apart from the code,
so `CountOfLines`, `Lines`, `Find`, `ProcOfLine`, `ProcStartLine` / `ProcBodyLine` / `ProcCountLines`,
`CountOfDeclarationLines`, `Member.CodeLocation` and the code pane's `SetSelection` / `GetSelection` / `TopLine` count
the lines without them, and an edit moves them as VB6 does (the attributes of a deleted `Property Get` go to its `Let`;
a procedure whose header is replaced or renamed loses them; an `Attribute` line an add-in inserts is an ordinary line
until the module is loaded again). The code window does not show them either, as VB6's (see
[The code window and the members' Attribute lines](#the-code-window-and-the-members-attribute-lines)). The members of a
module (`CodeModule.Members`) come in VB6's order with their attributes - `Description`, `HelpContextID`,
`StandardMethod` (the Procedure ID, or the number VB6 gives the member), `Hidden`, `Browsable`, `UIDefault`, the data
binding flags, `PropertyPage` - and setting them writes the `Attribute` lines VB6 writes (setting a member's
`Description` clears its `HelpContextID`, as VB6 does); `VBComponent.Description`,
`HelpContextID` and `ReadProperty` / `WriteProperty` (the `VB_Ext_KEY` lines of the header) likewise. The add-ins of
VB6's own Visual Studio 6 were tried this way: they load and add the same commands as in VB6, and the Class Builder
reads and updates the classes of the project.

All the add-ins of one bitness run in one `lbaddinhost.exe` (the IDE starts it with the first one and ends it with the
last), as VB6 has them all in its process: an add-in's `AddIn.Object` is seen by the others (`VBE.Addins("X.Connect")
.Object`), one add-in's events can come while another's call waits, and a crash of one add-in ends the others too, as
in VB6. `LBSTUDIO_ADDIN_ISOLATE=1` in the environment gives each add-in a process of its own (then `AddIn.Object` is
seen only by its own add-in). A **VB4-style add-in** - a class of `VBADDIN.INI` or of the registry with `ConnectAddIn`
and `DisconnectAddIn` and no `IDTExtensibility` - is treated as VB6 treats one: it is connected with
`ConnectAddIn(VBIDE.Application)`, then VB6's question "'X' could not be loaded. Remove it from the list of available
Add-Ins?" comes (Yes takes its line out of the list; it stays connected until the IDE closes); its menu lines
(`Application.AddInMenu.MenuItems.Add` / `AddMenu`) go into the Add-Ins menu after Add-In Manager, in a group of their
own, and call its object's `AfterClick` (`MenuLine.ConnectEvents`); `ActiveProject` is VB4's `ProjectTemplate`
(`FileName`, `Components` ...). The Add-In Manager does not show it loaded, its line is written 0 when the IDE closes
and its `DisconnectAddIn` is not called - as in VB6. The object it gives `FileControl.ConnectEvents` gets VB4's file
events by name, each right after its VB5/6 twin `FileControlEvents` event and with its arguments less the project
(`RequestWriteFile`, `AfterWriteFile`, `DoGetNewFileName`, `RequestChangeFileName`, `AfterChangeFileName`,
`AfterAddFile`, `AfterRemoveFile`), and VB4's own: `BeforeLoadFile` (the `.vbp`, then its files, when a project is
opened - also the project of the command line, after `ConnectAddIn` - and the file of Add File), `DoGetAddFileName`
before the Add File dialog, `DoGetOpenProjectName` before the Open Project dialog, `AfterNewProject` (a project opened
or new) and `AfterCloseFile` (the project's files in one `String()`, then its `.vbp`). `ProjectTemplate.Components`
and `Component.FileNames` count from 0 as in VB6; `ActiveForm` is the `FormTemplate` of the form designer in front
and `AddFormTemplate` / `AddMDIFormTemplate` add a form; a `FormTemplate` has `Properties` (in VB6's order: Name,
Caption, BackColor ...), `ControlTemplates` (from 0, the menus too, a submenu's `Container` its menu), the
`SelectedControlTemplates`, `AddMenuTemplate` and `InsertFile`; `ControlTemplates.Add("VB.CommandButton")` puts the
control in the middle of the form; a `ControlTemplate` has `ClassName`, `Container`, `Properties` (its `Index` -1 when
it is not in an array) and `ZOrder` (VB6 oracle DEV-63c). A **tool window** (`Windows.CreateToolWindow`) comes hidden until
the add-in shows it, floating at the top left of the IDE and of its document's size the first time; then it comes
back where it was left - docked or floating, its place and size, kept by its `GuidPosition` (VB6 keeps the same in
its registry). The picture an add-in puts on its command with `CopyFace` / `PasteFace` is shown as VB6 shows it
(opaque; `CopyFace` of a command without a picture gives a bitmap of the button face's colour, which VB6's Wizard
Manager draws its icon into). `VBBuildEvents` (through `Events2`, as VB6 gives it - late bound the name is not there)
fires `EnterRunMode` when a run starts (not after a break), `EnterDesignMode` when it ends and `BeginCompile` (its
project `Nothing`) when File → Make starts.

On Linux these add-ins are not listed: they are COM DLLs of Windows (there is no COM, and no Wine is used); the
add-ins of LinBASIC Studio itself are written in BASIC (below), and a project can be moved between the two systems.

#### Tested third-party add-ins

Free add-ins for VB6 tried in the Windows IDE (Windows 7, VB6 on the same computer the oracle; none of them is part
of LinBASIC Studio - install them with their own setup):

* **Smart Indenter for VB6** 3.5 (Office Automation Ltd, free from its publisher's site): works as in VB6 - Edit →
  Smart Indent (after Outdent) and the same menu on the code window's context menu: Indent Procedure, Indent Module,
  Indent Project (the indented text is VB6's, byte for byte), Undo Indenting, Indenting Options (its dialog in front);
  Add-Ins → About Smart Indenter; Indent on the Project window's context menus; the hot-keys Ctrl+Shift+P (procedure)
  and Ctrl+Shift+M (module) of its options. Its hot-keys are global (`RegisterHotKey`) while it is loaded, in VB6 too,
  so LinBASIC Studio's Ctrl+Shift+M (Extract Procedure) goes to the add-in then. Undo Indenting after Indent Project
  gives back the files as they were, the members' attributes too, as in VB6 (the add-in puts back on a class property
  the attributes it saved of a constant of another module on the same line - among them an unset String,
  `vbNullString`, for its `Description`, which VB6 ignores, and so does LinBASIC Studio). Tested with the 32-bit and
  the 64-bit Windows IDE (the 64-bit IDE runs this 32-bit add-in in `runtime\win32\lbaddinhost.exe`). It is made
  with VB6's Add-In designer, so it needs VB6's Add-In Designer runtime (`MSAddnDr.dll`, installed with VB6) on the
  computer: without it its setup reports "Could not Self-Register" in its `INSTALL.LOG`, writes no Add-Ins key, and
  the add-in cannot be created (error 713, Class not registered; LinBASIC Studio then asks, as VB6 does, whether to
  remove it from the list).
* **MZ-Tools 3.0** and Microsoft's **VB6 Mouse Wheel** add-in (KB 837910) could not be tried: their publishers no longer
  offer them (MZ-Tools now offers only its commercial version 8; Microsoft's download is gone). The Mouse Wheel
  add-in subclasses VB6's code window to scroll it with the wheel - out of the IDE's process that cannot work (see
  [Known differences](#known-differences)), and it is not needed: LinBASIC Studio's code window scrolls with the
  mouse wheel by itself.

### The code window and the members' Attribute lines

VB6 keeps the attributes of the members - `Attribute Foo.VB_Description = "..."`, `VB_HelpID`, `VB_UserMemId`,
`VB_ProcData`, `VB_MemberFlags`, `VB_VarDescription` ..., written in the file under the member's procedure header or
variable declaration - apart from the code: its code window does not show them. LinBASIC Studio's code window does the
same: the file keeps them (written back as they were read, and the compiler gets them), the window shows the code
without them and keeps a map between its lines and the file's. The compiler's errors, the debugger (the yellow line
of the next statement, breakpoints, Run to Cursor, Set Next Statement, the call stack, Edit and Continue), the
bookmarks and breakpoints kept in the `.lbw` file, Find and Replace, Add Procedure, Tools → Procedure Attributes
(which writes those lines), the Class Builder and the Visual Modeler, an add-in's `CodeModule` and `CodePane`, and
File → Print use the lines the window shows. An edit moves the attributes as VB6's code window does (VB6 oracle
DEV-63c): a procedure that is cut and pasted, dragged to another place or deleted loses them - also when Undo brings
it back -, a deleted `Property Get` gives them to its `Let`, a header whose scope changes keeps them, and a header
typed over with another name keeps them under the new name (VB6 renames the member); copying a procedure does not copy
them. Tools → Procedure Attributes changes are not undone by Edit → Undo, as in VB6. Rename Symbol takes a member's
attributes with its new name. Tools → Options → Editor → **Show member Attribute lines** (off by default, not a VB6
setting) shows them in the code window again, as ordinary lines, for looking at them.

### Add-ins of your own

File → New Project → Addin makes an add-in project as VB6 does: the Connect designer (General and Advanced
tabs: display name, description, Initial Load Behavior, command-line safe) and a form. The add-in is written
in BASIC with the objects of VBIDE: VBE, VBProjects, VBComponents, CodeModule, CodePanes, Windows,
CommandBars, References, and the events of the projects, components, references, files and controls
(`AddinInstance_OnConnection`, `OnDisconnection`, `OnStartupComplete`, `OnAddInsUpdate`,
`OnBeginShutdown`). File → Make registers it, and the Add-In Manager loads it (Loaded, Load on Startup,
Command Line). There is no COM: the add-in is a program of its own (Linux or Windows) that talks to the
IDE, and it gets the events and values of VB6 in the same order.

## The language

The whole VB6 language is compiled:

* **Types:**
  * Integer, Long, Single, Double, Currency, Boolean, Byte, Date, String (UTF-16, as in VB6),
    `String * n` and Variant
  * user-defined types (nested, with arrays, `As New`) and Enum
  * **LongLong** of VBA 7, which VB6 does not have: a whole number of 8 bytes (±9,223,372,036,854,775,807),
    on Linux and on 32-bit and 64-bit Windows. `As LongLong`, the suffix `^` (`Dim n^`, `5^`, `&HFF^`),
    `CLngLng`, `DefLngLng`, `VarType` 20 (`vbLongLong`), `TypeName` "LongLong". Its arithmetic is exact and
    gives error 6 (Overflow) outside its range, also in a Variant; `\`, `Mod`, `And`, `Or`, `Not`, `Hex$`
    and `Oct$` work on all 64 bits; with a Single or a Double it gives a Double, with a Currency a
    Currency. It goes into Types, arrays, `Get` / `Put` (8 bytes), `Declare` (`ByVal` and `ByRef`, a
    LongLong result) and Variants (`VT_I8` for COM).
  * `LongPtr`, `CLngPtr` and `Declare PtrSafe` of VBA 7 are accepted. `LongPtr` is a Long, as in 32-bit
    Office: the addresses a program sees (`VarPtr`, `StrPtr`, `ObjPtr`, `AddressOf`) are numbers of 32
    bits on every system. Write `x^ ^ 2` (with spaces) for the power of a LongLong: `x^2` is `x ^ 2`.
  * fixed and dynamic arrays of all of them (`ReDim Preserve`, `Erase`, `LBound`/`UBound`), arrays as
    values (functions returning arrays, arrays in Variants, `Array`, `Split`, `Join`, `Filter`); inside a
    function that returns an array its name is its result, as in VB6 (`ReDim LoadIcoFile(LOF(f))`,
    `Get #f, , LoadIcoFile`)
* **Procedures:**
  * Sub, Function and Property Get / Let / Set, with ByRef / ByVal, Optional with defaults
  * names as VB6 scopes them: a `Private` Type or procedure of a module hides a name of a type library
    only in that module; types and procedures keep separate names; `Name` can be a variable
    (`Name.pid = pid`) beside the `Name … As …` statement
  * conditional compilation: `#If` / `#ElseIf` / `#Else` / `#End If`, `#Const` and the arguments of
    Project Properties (`Win32` is True, `Win16` False, names not defined are False, as in VB6)
  * named arguments, ParamArray, Static, recursion, GoSub, `On … GoTo`, `AddressOf`
* **Classes:**
  * Class_Initialize / Class_Terminate at the same moment as in VB6 (objects are reference counted)
  * default members, `For Each` over your own collections, the Collection object
  * Implements, Event / RaiseEvent / WithEvents (also of forms and controls)
  * late binding of Object and Variant, `CallByName`, `TypeOf … Is` (False for a Variant that holds no object, as in VB6)
* **Errors:** On Error GoTo / Resume / Resume Next, Err.Raise, Err.Number / Description / Source /
  HelpContext, with the error numbers and messages of VB6 (measured on VB6 SP6). Some details:
  * `Error$(n)` and `Err.Raise n` know only the 87 texts of VBA. Other numbers get "Application-defined
    or object-defined error".
  * `Err.Raise 0` (or a number above 65535) is error 5. An HRESULT becomes its VB error (`&H80070005`
    is 70) or "Automation error".
  * `Err.Raise` takes the arguments it leaves out from `Err` when it was not cleared (by `Err.Clear`, an `On Error`
    statement or leaving a handler): the description and source (also set to ""), the help file and a help context
    other than 0 - `Err.Raise Err.Number` in a handler, or `Err.Raise 5` after an error, keeps the earlier texts. The
    `Error` statement keeps nothing.
  * An endless recursion is a trappable "Out of stack space" (28).
  * ReDim / Erase of an array whose element was passed ByRef to the running procedure gives error 10.
  * A file already open can be opened again only in the same Input, Binary or Random mode. Kill or Name
    of an open file gives error 55.
* **International text** (measured on VB6 SP6):
  * The ANSI code pages of Windows: 874, 1250–1258, and the double-byte 932, 936, 949 and 950. A
    character a code page does not have becomes its "best fit" (é → e) or `?`.
  * `StrConv(s, conv, LocaleID)` converts through the code page of that locale. vbWide and vbNarrow
    work for Chinese, Japanese and Korean locales, vbKatakana and vbHiragana for Japanese. Elsewhere
    they give error 5, as in VB6.
  * `UCase` / `LCase` change a letter only when the pair goes both ways, as Windows does (ς, ı, İ stay).
  * `StrComp` and `Option Compare Text` compare as Windows does: case, kana and width are ignored, ß =
    ss, accents count only between the same letters, and hyphens count last. `InStr`, `Replace` and
    `Filter` with vbTextCompare ignore case only.
  * `RightToLeft` behaves as on a Windows that is not BiDi: it can be set, and it stays False.
* **Files:** Open for Input / Output / Append / Binary / Random, `Get` / `Put` with the byte layout of
  VB6, `Print #`, `Write #`, `Input #`, `Line Input #`, `Seek`, `Loc`, and FileCopy, Kill, MkDir,
  Dir$, GetAttr / SetAttr, FileDateTime. Paths written with backslashes (`App.Path & "\data.txt"`)
  work on Linux.
* **The VBA library:**
  * the string, math, date and conversion functions; `Format$` with the regional settings; DateAdd,
    DateDiff, DatePart
  * Replace, StrConv, the byte functions (AscB, MidB, InStrB…)
  * the financial functions (Pmt, FV, PV, NPer, IPmt, PPmt), CVErr / IsError
  * Shell, Environ, SendKeys, SaveSetting / GetSetting, and the Scripting runtime (FileSystemObject,
    Dictionary, TextStream)
* **Numbers and dates** behave as in VB6: overflow checks, banker's rounding, and the decimal
  separator and date order of the regional settings (`CStr`, `Print`, `CDate`). `Str`, `Val` and
  `Write #` always use the invariant format.
* **ActiveX components** are compiled into the program that uses them, without COM or registration:
  * ActiveX DLL and EXE projects, with Instancing (including SingleUse and GlobalMultiUse); for other
    programs of Windows the same projects become COM servers (see
    [COM servers](#com-servers-activex-dll-exe-and-ocx))
  * user controls (`.ctl`) with PropertyBag, Extender and Ambient, and property pages
  * Persistable classes: objects that save themselves into a PropertyBag (Class_InitProperties,
    Class_ReadProperties, Class_WriteProperties), with the bytes of VB6 (see
    [Persistable classes](#com-servers-activex-dll-exe-and-ocx))
  * AsyncRead / CancelAsyncRead in user controls, with the events AsyncReadProgress and
    AsyncReadComplete and the AsyncProperty object of VB6 (files, `file:`, `http:`, `https:` and `ftp:`
    addresses, as a file, a byte array or a picture; the status codes of VB6), and UserControl.Hyperlink
    (NavigateTo opens an address in the browser of the system, a file with the program of its type)

## Forms and controls

* **Forms:**
  * Load / Show / Hide / Unload with the events of VB6 in the same order, default instances, the
    Forms and Controls collections
  * MDI forms, several instances of a form, modal forms, PopupMenu
  * the window properties with the frame sizes of Windows 7
* **The intrinsic controls:** CommandButton, Label, TextBox, CheckBox, OptionButton, ListBox,
  ComboBox, Timer, Frame, PictureBox, Image, Shape, Line, the scroll bars, DriveListBox, DirListBox,
  FileListBox, Menu, the Data control.
* **Control behaviour:** control arrays with Load / Unload, `Controls.Add`, keyboard and mouse events,
  focus and Validate, drag and drop, MousePointer, ToolTipText.
* **The help of the programs** (`.chm` and `.hlp` help files): App.HelpFile and HelpContextID (F1 on a
  control, its container, the form, an open menu), What's This (WhatsThisHelp, WhatsThisButton,
  WhatsThisMode, ShowWhatsThis, WhatsThisHelpID, the text pop-ups of `cshelp.txt`), the Help button of
  MsgBox, Err.HelpFile, CommonDialog.ShowHelp. On Linux a help window of the runtime (Contents, Index, Back,
  Print as PDF); on Windows HTML Help. The `.chm` files that chmcmd of Free Pascal 3.2.2 makes are read too.
  The `.hlp` files of WinHelp 3.0, 3.1 and 4 (all their compressions) are shown on Linux by a reader of the
  runtime, a window as WinHelp 4: Help Topics (Contents of the `.cnt` file, Index, Find), the
  non-scrolling region, jumps and pop-ups, bitmaps and metafiles, the common macros (JumpId, PopupId,
  ExecFile, CreateButton, BrowseButtons, CopyDialog …); on Windows by WinHelp, as VB6. The pictures with
  hotspots (`.shg` of SHED) work as in WinHelp: the hand over a hotspot, a jump, a pop-up under the hotspot or a
  macro on a click, a frame around the visible hotspots (a line for a jump or a macro, dots for a pop-up),
  Ctrl+Tab held shows every hotspot inverted, Tab moves through them. **Edit → Annotate…** keeps a note of a topic
  (the green paper clip before the topic opens it again) in `<NAME>.ANN`, in WinHelp's own format and bytes
  (`$XDG_DATA_HOME/linbasic-studio/Help`, where WinHelp has `%APPDATA%\Help`).
* **Graphics:** `Print`, `Cls`, `PSet`, `Line`, `Circle`, `Point`, `PaintPicture`, Scale and ScaleMode,
  AutoRedraw, the Paint event, LoadPicture / SavePicture, the Screen, Clipboard and App objects.
  The Printer object prints on the printers of the computer (see [Printing](#printing)).
* **The controls of the `.ocx` libraries**, drawn and run by the runtime itself, with the members,
  events and error numbers of VB6:

| Library | Controls |
|---|---|
| MSCOMCTL.OCX | ImageList, ProgressBar, Slider, StatusBar, Toolbar, TabStrip, TreeView, ListView, ImageCombo |
| MSCOMCT2.OCX | UpDown, DTPicker, MonthView, FlatScrollBar, Animation |
| COMDLG32.OCX | CommonDialog (Open, Save, Color, Font, Help) |
| RICHTX32.OCX | RichTextBox (RTF read and written as VB6 does) |
| MSFLXGRD.OCX, MSHFLXGD.OCX | MSFlexGrid |
| MSCHRT20.OCX | MSChart (bar, line, area, step, pie, XY) |
| TABCTL32.OCX | SSTab |
| PICCLP32.OCX | PictureClip |
| MCI32.OCX | Multimedia control (MMControl) |
| MSCOMM32.OCX | MSComm (the serial ports of the computer) |
| SYSINFO.OCX | SysInfo |
| MSADODC.OCX, MSDATGRD.OCX, MSDATLST.OCX | ADO Data Control, DataGrid, DataList, DataCombo |
| DBGRID32.OCX, DBLIST32.OCX | DBGrid, DBList, DBCombo (bound to the Data control) |
| MSDATREP.OCX | DataRepeater |
| MSRDC20.OCX | RemoteData (RDO) |
| COMCT332.OCX | CoolBar |
| MSMASK32.OCX | Masked Edit (MaskEdBox) |
| MSWINSCK.OCX | Winsock (TCP and UDP) |
| MSINET.OCX | Internet Transfer control (Inet: HTTP, HTTPS, FTP) |
| MSMAPI32.OCX | MAPISession, MAPIMessages (Linux: sends through SMTP / sendmail or the mail program, reads a local Maildir; Windows: the system's Simple MAPI) |
| MSWLESS.OCX | Windowless Controls: WLText, WLFrame, WLCommand, WLCheck, WLOption, WLCombo, WLList, WLHScroll, WLVScroll (no hWnd; WLOption grouped by its Group property; the WLFrame is not a container) |
| THREED32.OCX | Sheridan 3D Controls (VB6 CD, Common\Tools\VB\Controls): SSCheck, SSOption, SSCommand, SSRibbon, SSFrame, SSPanel (bevels, Font3D, the flood of SSPanel; SSFrame and SSPanel are containers; SSRibbon groups by GroupNumber) |
| GAUGE32.OCX, SPIN32.OCX, KEYSTA32.OCX, ANIBTN32.OCX | Gauge (bars and needles), SpinButton (SpinUp / SpinDown while held), MhState (the lock keys), AniPushButton |
| GRID32.OCX, MSOUTL32.OCX | Grid (cells, Clip, AddItem / RemoveItem, the selection and its events), Outline (levels, Expand / Collapse, FullPath) |
| GRAPH32.OCX | Graph: the data by ThisSet / ThisPoint / AutoInc, QuickData and the Ascii* strings, labels, legends, colours; Pie 2D / 3D, Bar 2D / 3D, Gantt, Line, Log/Lin, Area, Scatter, Polar, High-Low-Close |

* **Multimedia:** `mciSendString` and the MCI devices waveaudio, sequencer (MIDI), avivideo,
  mpegvideo and cdaudio. On Linux they play through GStreamer. The mixer API of winmm (`mixerOpen`,
  `mixerGetLineInfo`, `mixerGetLineControls`, `mixerGetControlDetails`, `mixerSetControlDetails` …) sees one
  mixer with lines and controls laid out as on Windows 7 (speakers and recording, with the wave, SW synth,
  CD audio and line-in sources; volume, mute and peak meter controls); the volumes a
  program sets are kept but do not change the system's.

## Databases

LinBASIC Studio reads and writes the Access database files of VB6 (`.mdb`) itself. It does not
need Microsoft's Jet, DAO or ADO DLLs, on Linux or on Windows. A program opens a `.mdb` file with
DAO, ADO, RDO or a Data control as it did in VB6. Changes go back into the same `.mdb` file, so
Access, VB6 and other programs can still open it.

* [Access .mdb files](#access-mdb-files)
* [How a .mdb file is opened and saved](#how-a-mdb-file-is-opened-and-saved)
* [What you should know](#what-you-should-know)
* [Sort orders and international text](#sort-orders-and-international-text)
* [The object libraries](#the-object-libraries)
* [Other databases: ODBC and linked tables](#other-databases-odbc-and-linked-tables)
* [Crosstab queries](#crosstab-queries)
* [One database, several programs](#one-database-several-programs)
* [Remote Data Services (RDS)](#remote-data-services-rds)
* [Saved recordsets (Recordset.Save and MSPersist)](#saved-recordsets-recordsetsave-and-mspersist)
* [The OLE DB Simple Provider (MSDAOSP)](#the-ole-db-simple-provider-msdaosp)
* [Text, dBASE, FoxPro, Excel and Paradox files](#text-dbase-foxpro-excel-and-paradox-files)
* [Databases in the IDE](#databases-in-the-ide)
* [The T-SQL Debugger](#the-t-sql-debugger)
* [Database limits](#database-limits)

### Access .mdb files

| Format | Made by | In DAO |
|---|---|---|
| Jet 3 | Access 97, VB5 / VB6 | `dbVersion30` |
| Jet 4 | Access 2000, 2002 and 2003, VB6 with DAO 3.6 | `dbVersion40` (the default of `CreateDatabase`) |

Everything in the file is read, and what the program changes is written back the way Jet writes it:

* **Tables:**
  * every field type of Jet: Yes/No, Byte, Integer, Long, AutoNumber, Currency, Single, Double,
    Date/Time, Text, Memo, OLE Object (Long Binary), Replication ID (GUID) and Decimal
  * the field properties: Required, AllowZeroLength, DefaultValue, ValidationRule and ValidationText,
    OrdinalPosition, and the next AutoNumber value
* **Indexes:** primary keys, unique indexes, IgnoreNulls and Required, fields in descending order, and
  several fields in one index.
* **Relations:** enforced or not, Cascade Update and Cascade Delete, one-to-many and one-to-one.
* **Queries (QueryDefs):**
  * select, action (append, update, delete, make-table), union and parameter queries, with their
    joins, sorting and grouping
  * a query that is changed or new is stored in the layout Jet uses (`MSysQueries`), so Access shows it
    in its designer
* **Properties:** the properties of the database, tables, fields, indexes and queries. This includes
  the ones Access keeps (Description, Caption, Format, Input Mask, Column Width …) and your own
  (`CreateProperty`).
* **Validation rules:** checked when Jet checks them. A field rule is checked when a value is written
  to that field. A table rule is checked for every new or changed row. A broken rule gives error 3316
  with your ValidationText, or 3317 with the text of Jet.
* **Passwords and encryption:**
  * a database password (`;pwd=` in `OpenDatabase` and `CreateDatabase`, `NewPassword`)
  * an encrypted file (`dbEncrypt`) stays encrypted when it is written
* **Access objects:**
  * the forms, reports, macros, modules and pages of Access stay in the file unchanged, so Access can
    still use them
  * a VB program cannot run them, in VB6 or in LinBASIC Studio
* **Linked tables:** links to tables of other `.mdb` files are kept and used, and new links can be made
  (`TableDef.Connect`, `SourceTableName`).
* **New and compacted files:**
  * `CreateDatabase` makes a real Jet file, Jet 4 or (with `dbVersion30`) Jet 3, with the sort order of
    its locale (`dbLangGeneral`, `dbLangGreek` …) and an optional password
  * `CompactDatabase` and `RepairDatabase` write the file again: compacted, in another sort order, with
    another password, or as Jet 4. Jet 4 → Jet 3 gives error 3301, as in VB6
* **Jet SQL:**
  * the SQL of Jet, with its functions, `*` and `?` in `LIKE` (`%` and `_` with ADO), `#dates#` and
    parameters
  * `CREATE TABLE`, `ALTER TABLE`, `CREATE INDEX`, `DROP` and `SELECT … INTO` through
    `Database.Execute`
  * `DEFAULT` in `CREATE TABLE` and `ALTER TABLE … ADD`, and `ALTER COLUMN … SET DEFAULT` / `DROP
    DEFAULT`, as Jet 4 has them. `ALTER COLUMN` without `NULL` or `NOT NULL` keeps Required
  * the errors are the error numbers and messages of Jet

These were checked against VB6 with DAO 3.6. 72 real databases from Planet Source Code were opened,
changed in every query and written back. Jet then read the same tables, rows, indexes, relations,
queries and properties as in the original file, and compacted it without errors.

### How a .mdb file is opened and saved

When a program opens `Data.mdb`, the runtime reads it into a **working copy** next to it, named
`Data.mdb.lbdb`. This is an SQLite file. The program works on the copy, and the runtime writes
`Data.mdb` again from the copy:

* when the database is closed (`db.Close` in DAO, `cn.Close` in ADO)
* when the outermost transaction is committed (`CommitTrans`)
* when the program ends

The `.mdb` file is written only if something changed. It is written to a temporary file first and
then put in place of the old one, so a failed write never leaves half a file.

The next time the database is opened, the copy is used as it is, so opening is fast. If the `.mdb` is
newer than the copy, the copy is made again. This happens when Access or another program changed it,
or when you replaced it.

### What you should know

* **The folder of the `.mdb` must be writable:** the working copy is made next to the file. A
  database in a read-only folder gives error 3343. On Windows this includes *Program Files*. Keep
  the data next to the program in a folder you can write to, such as the portable folder, or in the
  user's documents.
* **Close your databases:** `db.Close` (or `Set db = Nothing` after `Close`) writes the file at once.
  Without it, the file is written when the program ends normally.
* **If the program is killed or crashes:** the changes stay in the working copy, and the program uses
  them the next time. They reach the `.mdb` file with the next change that is written.
* **If the `.mdb` cannot be written:** for example, when it is read-only or locked by another program.
  The changes are kept in the working copy, and the program prints a line on its error output:
  `LinBASIC: Data.mdb was not written: … (the changes are kept in Data.mdb.lbdb)`.
* **Several programs:** a `.mdb` can be open in several programs at the same time, with Jet's `.ldb`
  file, locks and errors (see [One database, several programs](#one-database-several-programs)).
  Several databases, and several `Database` objects of the same file in one program, work as in VB6.
* **Opened read-only:** `OpenDatabase(file, , True)` never writes the file.
* **The `.lbdb` files:**
  * next to `Data.mdb.lbdb` there is also an empty `Data.mdb.lbdb-journal`, the journal of SQLite
  * you can delete them when no program has the database open; they are made again from the `.mdb`
  * do not ship them with your program, and do not keep them in version control (`*.lbdb` belongs in
    `.gitignore`)
* **Paths from Windows programs:**
  * on Linux, file names are found whatever their case (`biblio.mdb` finds `BIBLIO.MDB`), and
    backslashes work
  * a Windows path that does not exist (`C:\Program Files\…\NWind.mdb`) finds the file of that name
    next to the program
* **Databases of LinBASIC Studio 1.0.0 and earlier:** those versions made SQLite files, also with the
  name `.mdb`. They still open and work as before.
* **The sample databases of VB6** (BIBLIO.MDB, NWIND.MDB) are Microsoft's and are not part of LinBASIC
  Studio. Copy them from your own VB6 if your programs need them.

### Sort orders and international text

* **Jet 4:**
  * a database has a sort order, set by the locale of `CreateDatabase` (`dbLangGeneral`,
    `dbLangGreek`, `dbLangCzech`, `dbLangJapanese` …)
  * all 33 sort orders of Jet 4 were measured on Jet itself: the index keys written into the file,
    `ORDER BY`, comparisons in SQL, `Seek`, and the order of a table-type Recordset with an `Index`
  * this includes the letters a language sorts in its own way (Czech *ch*, Spanish *ll*, Danish
    *aa*, Hungarian *cs* …), accents, Japanese kana, Thai, and the characters Jet ignores
  * `CollatingOrder` gives the order of the database and its fields
* **Jet 3:**
  * the texts are in the code page of the system, as Jet stores them
  * a Jet 3 database in a sort order other than General is written in General order, as
    `CompactDatabase … dbLangGeneral` does; its texts stay as they are
* **Unicode:** Jet 4 texts are Unicode. Unicode compression is used for the fields that have it, as
  in Access.

### The object libraries

* **DAO 3.51 / 3.6:**
  * DBEngine, Workspace, Database, TableDef, Field, Index, Relation, QueryDef, Parameter, Property,
    Container and Document
  * Recordset: Table, Dynaset, Snapshot and ForwardOnly; Seek, Find, Bookmark, Filter, Sort, Clone,
    transactions
  * the error numbers of Jet
* **ADO 2.x:**
  * Connection, Recordset (server and client cursors, disconnected and fabricated, Filter, Sort, Find,
    events), Command and Parameters, Field and Property
  * a `.mdb` file opens through `Provider=Microsoft.Jet.OLEDB.4.0` (or 3.51), with
    `Jet OLEDB:Database Password`
  * the Access ODBC driver (`DRIVER={Microsoft Access Driver (*.mdb)};DBQ=…`) opens it too
  * the errors are the HRESULTs and native errors of the Jet provider
  * ADO can make `DECIMAL(p, s)` fields with Jet SQL in ANSI mode; DAO cannot, as in VB6
* **ADOX 2.x (Microsoft ADO Ext. for DDL and Security):**
  * Catalog (`Create` of a new `.mdb`, `ActiveConnection` as an ADO Connection or a connection string),
    Tables, Columns, Indexes, Keys (primary, unique, foreign with cascades), Views and Procedures with
    their ADO Command, and the Properties of the Jet provider (Autoincrement, Nullable, Default,
    Description, Allow Zero Length, validation rules, linked tables)
  * it is LinBASIC Studio's own, like ADO: it needs neither MDAC nor Wine, and an ADO Connection of the
    program can be given to it
  * Users and Groups of the workgroup of a connection with `Jet OLEDB:System database`, `GetPermissions` /
    `SetPermissions` with the rights of ADOX (see [Workgroup security](#workgroup-security)); without a
    workgroup file they give Jet's errors
* **RDS (Remote Data Services of MDAC 2.x):** DataControl, DataSpace and DataFactory, in the program or over HTTP and
  HTTPS, MSDFMAP.Handler, business objects, the server `lbrdsd` (see [Remote Data Services (RDS)](#remote-data-services-rds))
* **RDO 2.0:** rdoEngine, rdoEnvironment, rdoConnection, rdoQuery, rdoResultset and their
  collections, over ODBC, with the error numbers of RDO. The events of an rdoConnection
  (`WithEvents`: BeforeConnect, Connect, Disconnect, WillExecute, QueryComplete) are raised.
* **UserConnection:** each query of the designer is a method of it (`MyConn.qByYear 1960`). The rows
  go to `LastQueryResults`, and the events go to its `UserConnection_` procedures, as in VB6.
* **Data binding:**
  * the Data control, the ADO Data Control, the RemoteData control, bound controls and the
    BindingCollection. The Data control uses DAO 3.51 in VB6, so its errors have the texts of DAO 3.51
    ("Can't update." where DAO 3.6 says "Cannot update.")
  * DBGrid, DataGrid, DBList / DBCombo, DataList / DataCombo, MSHFlexGrid and DataRepeater
  * the DataFormat of the controls (StdDataFormat: number, currency, date, boolean, picture and custom
    formats, the Format / UnFormat events)
* **Data Environment and Data Report:** commands, hierarchies (MSDataShape) and aggregates, and the
  report sections. A report can be previewed, printed to PDF, and exported to HTML or text.

### Other databases: ODBC and linked tables

* **ODBC:** ADO (MSDASQL), RDO and DAO (`OpenDatabase` of an ODBC source, `RegisterDatabase`)
  reach SQL Server, MySQL / MariaDB, PostgreSQL, Oracle, SQLite and other ODBC databases. They go
  through unixODBC on Linux and odbc32.dll on Windows; install the driver of your database.
* **Several results (Phase 64 part 2):** `Recordset.NextRecordset` gives the next result of a batch or a stored
  procedure (rows, a closed recordset for a statement without rows, Nothing at the end), with the messages of each
  result in `Connection.Errors` and the InfoMessage event; `Command` output parameters and return values. SQLOLEDB
  (`Provider=SQLOLEDB`) gives SQL Server's results as Microsoft's provider does (through an ODBC 3 connection), MSDASQL
  as its ODBC 2 driver does - see `tests/db/d_nextrs64` for what VB6 gives.
* **Pass-through queries** and **ODBC linked tables** of a `.mdb` run on the ODBC source.
* **Other `.mdb` files in Jet SQL:** `SELECT … FROM [;database=other.mdb].T` and `IN 'other.mdb'`. A
  file changed this way is written back too.

### Crosstab queries

`TRANSFORM … SELECT … GROUP BY … PIVOT … [IN (…)]` runs as it does in Jet 3 and Jet 4:

* **The columns:** the row headings of the `SELECT`, then one column for each value of the `PIVOT`
  in sorted order (`<>` for Null, first). With `IN (…)` the columns are the listed values, in the
  order of the list, also when no row has them.
* **The rows and values:** one row for each group of the `GROUP BY` (or in the order of `ORDER BY`).
  The value of each cell is the aggregate of the `TRANSFORM` (`Sum`, `Count`, `Avg`, `Min`, `Max`,
  `First`, `Last` …) and has the type Jet gives it. `WHERE` and declared `PARAMETERS` work, also
  when another query reads the crosstab (its parameters are then that query's too).
* **Where they run:** `OpenRecordset` and `Execute` of DAO and ADO, saved queries (`CreateQueryDef`,
  a query of a `.mdb`), a query that reads a saved crosstab (`SELECT * FROM qXtab`), the Data control
  and the controls bound to it (MSFlexGrid, DBGrid), the ADO Data control with DataGrid, the commands
  of a Data Environment, the Visual Data Manager and Run of the Query Designer.
* **A saved crosstab** is a QueryDef of type 0 when it is made and `dbQCrosstab` (16) after
  `QueryDefs.Refresh` or when the database is opened again, as in DAO.
* **Read-only, as in Jet:** `Edit` and `AddNew` give error 3027, and `Requery` gives error 3251.
* **A client-side ADO cursor** of a crosstab can be changed, as with the Cursor Engine of VB6: the
  row headings that are columns of the one table of `FROM` are written to that table (`Update`,
  `Delete`, `AddNew`, `UpdateBatch`), the other columns change only in the cursor, and `Resync`
  gives an error because a crosstab has no key.

### Workgroup security

The users, groups and permissions of Jet (user-level security, Jet 3 and Jet 4) work as in VB6, on Linux and Windows,
from LinBASIC Studio's own code: the workgroup file (`SYSTEM.MDW`) and the secured `.mdb` are those that Access, VB6
and Jet write and read.

* **The workgroup:** `DBEngine.SystemDB`, `DefaultUser` / `DefaultPassword` (the user of `Workspaces(0)`),
  `CreateWorkspace(name, user, password)`: a wrong user or password is error 3029. Without a workgroup file (or with
  a name of none) the default workgroup is used: the user `admin` without a password.
* **Accounts:** `Workspace.Users` and `Groups`, `CreateUser(name, PID, password)` and `CreateGroup(name, PID)` with
  `Append` and `Delete`, `User.Groups` / `Group.Users` (who is in which group), `NewPassword`. The SIDs come from the
  name and the PID and the passwords are encrypted as Jet does it, so an account made here is the same account in
  Access. The errors are DAO's (3304 a PID of 4 to 20 characters, 3030 a bad name, 3390 a name already there).
* **Permissions:** `Database.Containers` (Databases, Tables, Relationships) and their `Documents` with `UserName`,
  `Permissions`, `AllPermissions` (with those of the user's groups) and `Owner`. A change is written into the `.mdb`,
  where other programs see it.
* **Checks:** opening a database needs the permission to open it (3033), and reading, adding, changing and deleting
  rows the permissions of the table (3112, 3107, 3108, 3109); dropping or altering a table needs the permission to
  change its design (3033). Every user has the permissions of the Users group.
* **ADO and ADOX:** `Jet OLEDB:System database=...;User ID=...;Password=...` in the connection string (or the user
  and password of `Connection.Open`), with ADO's errors (-2147217843 a wrong user or password, -2147217911 no
  permission); ADOX's `Catalog.Users` and `Groups` (`Append` name and password: Jet makes the PID), `ChangePassword`,
  `GetPermissions` / `SetPermissions` (adAccessGrant, Set, Deny, Revoke) with the rights of ADOX (`adRightRead`,
  `adRightInsert` ...).
* **A new workgroup file:** ADOX's `Catalog.Create` with `Jet OLEDB:Create System Database=True` makes it as Jet 4
  makes it (the accounts `admin` without a password, `Creator` and `Engine`, the groups `Admins` and `Users`, Jet's
  system tables and queries), so VB6 and Jet use it as one of theirs; error -2147217897 when the file is there,
  -2147467259 when its folder is not, and with `Jet OLEDB:Engine Type` 1 to 3.
* **The Visual Data Manager:** Utility > SYSTEM.MD? chooses the workgroup file, Utility > Groups/Users adds and deletes
  users and groups, sets passwords and memberships, and the permissions and owners of the tables; Utility > Workgroup
  Administrator makes a new workgroup file (Create...) or joins one (Join...).

```vb
DBEngine.SystemDB = App.Path & "\secured.mdw"
Dim ws As Workspace, db As Database
Set ws = DBEngine.CreateWorkspace("", "Clerk", "secret")
Set db = ws.OpenDatabase(App.Path & "\orders.mdb")      ' 3033 if Clerk may not open it
db.Execute "DELETE FROM Orders"                           ' 3109 without the delete permission
```

```vb
Dim cat As New ADOX.Catalog                              ' a new workgroup file, as Jet 4 makes it
cat.Create "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "
ew.mdw;" & _
           "Jet OLEDB:Create System Database=True"
```

DAO reads `Workspace.Users` and `Groups` (and a user's `Groups`, a group's `Users`) once, as DAO does: an account
another workspace adds is seen by a new workspace, and an `Append` goes at the end of the collection. A database that
the program makes with `CreateDatabase` is not secured by the workgroup: it is made as the default workgroup's
`admin` makes it.

### One database, several programs

Several LinBASIC Studio programs can have the same `.mdb` open at the same time, on one computer or
from several computers through a shared folder. They lock it as Jet does, with the same errors as
VB6:

* **Opening:** `OpenDatabase(f, True)` (exclusive) while another program has the file gives error
  3356 ("…already opened exclusively by user 'admin' on machine '…'"), and a shared or read-only open
  while another has it exclusively gives 3045 ("Could not use '…'; file already in use"). A second
  `OpenDatabase` in the same program always opens. ADO's `adModeShareExclusive`, `adModeShareDenyWrite`
  and `adModeRead` work the same way; DAO and ADO in one program count as two users, as in Jet.
* **The `.ldb` file:** next to the `.mdb`, with one 64-byte record (computer name, user name) for
  each program that has it open, as Jet writes it. It is deleted when the last program closes the file.
* **Locks of pages:** a pessimistic `Edit` (`LockEdits = True`, the default) locks the page of the row
  until `Update` or `CancelUpdate`. Another program that edits a row of that page gets error 3260
  ("Could not update; currently locked by user 'admin' on machine '…'"), and another workspace of the
  same program gets 3188. An optimistic `Update` gives error 3197 when another program changed the row
  after the `Edit`. ADO's `adLockPessimistic` locks at the first change of a field, and
  `adLockOptimistic` at `Update`. When ADO is the first to open a file, the locks are of rows.
* **Transactions:** the rows a transaction changed stay locked until `CommitTrans` or `Rollback`, and
  the other programs read them as they were before it. The other programs can still change the other
  pages. If a program ends in the middle of a transaction, the next program to open the file rolls it
  back.
* **`Execute`** skips rows that another program has locked (`RecordsAffected` does not count them).
  With `dbFailOnError` it gives error 3260 instead.
* **Tables:** `dbDenyWrite` and `dbDenyRead` give error 3262 while another program has the table
  open. While they are in force, the other programs get 3027 on `Edit`, 3262 on `Execute` and on a
  table-type recordset, and 3261 for any recordset of a `dbDenyRead` table. `ALTER TABLE`,
  `CREATE INDEX` and `DROP TABLE` on a table another program has open give error 3211.
* **The other programs' changes:** a dynaset reads a row again after `DBEngine.Idle dbRefreshCache` or
  after `PageTimeout` (5 seconds). A row that another program deleted gives error 3167 ("Record is
  deleted") until `Requery`. `SetOption dbPageTimeout`, `dbLockRetry` and `dbLockDelay` and the
  `Jet OLEDB:Page Timeout`, `Lock Retry` and `Lock Delay` properties of ADO set these times.

How it works: the programs share the SQLite copy of the `.mdb` (`file.mdb.lbdb`), and the locks are
byte-range locks of the file `file.mdb.lbdb-lock`. A shared folder must support byte-range locks, as
SMB and NFS shares do; the shared folders of VirtualBox do not. While other programs have the file
open, the `.mdb` is written when a program that changed it closes it; a program that is alone writes
it at each `CommitTrans` too. This works between LinBASIC Studio programs only. A program of VB6 or
Access cannot use the same file at the same time as LinBASIC programs.

### Remote Data Services (RDS)

RDS gives a program the rows of a database on another computer over HTTP or HTTPS, and sends its changes back. A project
references *Microsoft Remote Data Services Library* (`msadco.dll`) and *Microsoft Remote Data Services Server
Library* (`msadcf.dll`), or uses `CreateObject("RDS.DataControl")`, `"RDS.DataSpace"` and
`"RDSServer.DataFactory"`; LinBASIC Studio has the objects itself, on Linux and Windows (no MDAC, no Wine):

```vb
Dim ds As New RDS.DataSpace, df As Object, rs As Object
Set df = ds.CreateObject("RDSServer.DataFactory", "http://server")    ' "" : the data factory in the program
Set rs = df.Query("Provider=Microsoft.Jet.OLEDB.4.0;Data Source=C:\data\shop.mdb", "SELECT * FROM Items")
rs!Price = rs!Price * 1.1
rs.Update
df.SubmitChanges "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=C:\data\shop.mdb", rs
```

* **RDS.DataControl:** `Server`, `Connect`, `SQL`, `Handler`, `ExecuteOptions`, `FetchOptions`, `InternetTimeout`,
  `Refresh` (`AdvancedDataFactory.Execute` on the server, or the query in the program when `Server` is empty), `Recordset`,
  `SourceRecordset`, `SubmitChanges` (`Synchronize`: the changed rows only), `CancelUpdate`, `SortColumn` /
  `SortDirection` and `FilterColumn` / `FilterCriterion` / `FilterValue` with `Reset`, `CreateRecordSet`,
  `ReadyState` and the events `onreadystatechange` and `onerror` (with `CancelDisplay`), with the errors of RDS
  (4116 *One or more arguments are invalid.*, 4115 *Recordset is not open.*, 4113 *Operation cannot be performed while
  async operation is pending.*, the Jet errors of the server, 12029 /
  -2147012867 *Internet Client Error: Cannot Connect to Server.*).
* **Asynchronous Refresh:** with `ExecuteOptions = adcExecAsync` (2, the default of a DataControl) `Refresh` returns at
  once: `ReadyState` 2 (`adcReadyStateLoaded`, `onreadystatechange`), no `Recordset` yet; the answer is taken when the
  program calls `DoEvents` or waits in the event loop of its forms: the recordset, `ReadyState` 4 and
  `onreadystatechange`, or `onerror` for a failure. Until then `Refresh`, `SubmitChanges` and setting `Server`,
  `Connect`, `SQL`, `Handler`, `ExecuteOptions` or `FetchOptions` give error 4113, and `Cancel` gives the request up
  (`ReadyState` 4, no recordset). `SubmitChanges` waits for its answer, as in VB6. `adcExecSync` (1) waits for all.
* **https:** `Server = "https://server"` (and `DataSpace.CreateObject(ProgID, "https://...")`) with TLS 1.0 to 1.3, so
  the IIS of Windows 7 / 2008 R2 too; `http://server:443` is https, as WinINet takes it. The certificate must be one this
  computer trusts (Windows: its certificate stores; Linux: the certificates of the system, or the file `SSL_CERT_FILE`
  names), else error -2147012851 (12045); of the server's name, else -2147012858 (12038); a server that is not there
  -2147012867 (12029), a name not known -2147012889 (12007), as MDAC gives them.
* **The handler:** `Handler = "MSDFMAP.Handler,rds.ini"` goes to the server with each `Refresh` and `SubmitChanges`;
  `Connect` goes as MDAC sends it (its keys trimmed, those of OLE DB after the others; a `Connect` without `=` is
  refused at once with MSDASQL's error), and an `SQL` the server refuses as a command (0x80040E14) is tried again as
  `{ call SQL }` and `select * from SQL`, so `SQL = "Customers"` gives the rows of a table or a saved query; when all
  fail the first error is the one raised.
* **RDS.DataSpace:** `CreateObject(ProgID, "")` gives a data factory in the program (or a business object of this
  computer: an ActiveX DLL the program has), `CreateObject(ProgID, "http[s]://server[:port]")` a proxy whose every
  method call goes to the server; `InternetTimeout`.
* **Business objects:** `Set o = ds.CreateObject("Orders.Customers", "http://server")` - each method call of `o` makes
  the object on the server and calls the method there (an object made for each call, as `msadcs.dll` does): its
  arguments go (numbers, strings, dates, `Null`, arrays, recordsets), what a `ByRef` parameter was left with comes back
  into the variable, the value comes back (a recordset as one of RDS); an error of the method is raised with its
  number, `Source` and `Description`. A method or ProgID the server does not have gives `Empty`, a property error 450,
  a `Decimal` argument -2147024846 and an object that is not a recordset -2147467262, as VB6's proxy.
* **RDSServer.DataFactory:** `Query`, `SubmitChanges`, `CreateRecordSet` (the columns as `Array(Name, Type, Size,
  Nullable)`), `ConvertToString`. A recordset of RDS is a client cursor (static, batch optimistic) that keeps its
  changes until `SubmitChanges`; the server writes them with the key and the changed columns (adCriteriaUpdCols).
* **The wire:** the RDS Transport Protocol of Microsoft (`[MS-ADTG]`): `POST /msadc/msadcs.dll/ProgID.Method`
  with the arguments as `application/x-varg` MIME parts, a recordset as an *Advanced Data TableGram*. A LinBASIC
  program works with the `msadcs.dll` of an IIS on Windows, and VB6 programs work with LinBASIC's server.
* **The server `lbrdsd`** (`runtime/db/lbrdsd`; on Linux the AppImage has it: `LinBASIC-Studio-2.1.14-x86_64.AppImage
  --lbrdsd`): `lbrdsd -p 8080 -m 'C:\data=/srv/data'` answers
  `RDSServer.DataFactory` (`Query`, `SubmitChanges`, `CreateRecordSet`) and `AdvancedDataFactory` (`Execute`,
  `Synchronize`) over the ADO of LinBASIC Studio, so it opens `.mdb` files and ODBC data sources; `-m` puts a folder
  of the clients' connection strings (`Data Source=C:\data\shop.mdb`) on a folder of the server, for every connection
  the server opens. Its options:
  * `-s PORT -c cert.pem -k key.pem`: https on that port too (OpenSSL; TLS 1.0 and later, so VB6 on Windows 7 reaches
    it); `-p 0` without http;
  * `-i FOLDER`: the folder of `msdfmap.ini` and the other customization files of **MSDFMAP.Handler** (`Handler =
    "MSDFMAP.Handler,other.ini"`), read as IIS reads them: `[connect name]` (by the client's `Data Source`: `Access` -
    `NoAccess`, `ReadOnly`, `ReadWrite` - and a `Connect` that replaces the client's), `[connect default]`,
    `[sql name]` (`Name(arg, arg)` -> its `Sql`, each `?` an argument), `[sql default]`, `[userlist name]` (the user
    of an anonymous request is `IUSR`, as IIS's) and `[logs]` (`err=FILE`: a line for each request it denies); a
    denied request gets IIS's error (-2147024891, *RDS Server Error: The server has denied access to the RDS Handler*
    ...), a handler that is not MSDFMAP.Handler *... is not recognized as a safe handler*;
  * `-S`: the safe mode of IIS (`HandlerRequired`): a call without a handler goes through MSDFMAP.Handler and
    `msdfmap.ini`, `RDSServer.DataFactory.Query` too;
  * `-o ProgID`: a business object the server makes (IIS: the `ADCLaunch` key);
  * `-q`: no log on stderr.
* **A server of business objects:** `lbvc --rdsd Orders.vbp [More.vbp ...] [-o orders-rdsd]` (Linux) compiles the
  ActiveX DLL projects into a server: `orders-rdsd -p 8080 -s 8443 -c cert.pem -k key.pem` is `lbrdsd` with the public
  creatable classes of the DLLs as its business objects (on Windows, an ActiveX DLL made by LinBASIC Studio or VB6 is a
  COM server that IIS launches: `regsvr32` and the `ADCLaunch` key).

### Saved recordsets (Recordset.Save and MSPersist)

`Recordset.Save` writes a recordset to a file or to an `ADODB.Stream`, and `Recordset.Open` makes a recordset of such
a file or Stream again, as ADO 2.x does (Phase 64 part 3; VB6 oracle `tests/db/d_save64` on Windows 7):

```vb
rs.Save App.Path & "\items.xml", adPersistXML          ' or adPersistADTG (the default)
...
Dim r2 As New ADODB.Recordset
r2.Open App.Path & "\items.xml", "Provider=MSPersist", adOpenStatic, adLockBatchOptimistic, adCmdFile
r2.Open App.Path & "\items.adtg"                        ' no connection at all: a saved file too
Dim stm As New ADODB.Stream
stm.Open: rs.Save stm, adPersistXML: stm.Position = 0: r2.Open stm
```

* **adPersistXML** is ADO's rowset XML (`s:Schema` with `s:AttributeType` / `s:datatype`, the rows as `z:row`), as
  ADO writes it byte for byte: UTF-8 in a file, UTF-16 in a Stream, the attributes in single quotes, `< & > ' "` as
  `&#x3c;` ..., a field name that is not an XML name as `c1` with `rs:name`, the base table and column of a Jet or SQL
  Server field (`rs:basetable`, `rs:basecolumn`, `rs:keycolumn`), and the changes not sent yet (`rs:update` with
  `rs:original`, `rs:insert`, `rs:delete`). **adPersistADTG** is the Advanced Data TableGram of RDS (`[MS-ADTG]`), the
  same bytes as ADO's.
* Open gives a client cursor of its own (static, batch optimistic): its fields as they were (Type, DefinedSize,
  Precision, NumericScale, Attributes), the rows, and the changes the file carries: `Status` (adRecModified,
  adRecNew ...), `Filter = adFilterPendingRecords`, `CancelBatch`, and Save again with them.
* Save to a file that exists gives error 58 "File already exists" (ADO's); a missing file -2147287038 "File ...
  cannot be found." and a file that is not a recordset -2147467259, both of "Microsoft OLEDB Persistence Provider".
* A recordset of the program's own (`Fields.Append`, then `Open`) has ADO's field properties: `Precision` and
  `NumericScale` as set before Open (`rs.Fields("Num").Precision = 9`), 0 otherwise; `Attributes` with adFldUpdatable
  and adFldFixed; `adNumeric` / `adDecimal` fields keep their decimals (a Variant Decimal); `adChar` / `adWChar` values
  are padded with spaces to DefinedSize; with `adLockBatchOptimistic` its changes are kept until `UpdateBatch` (which
  accepts them) or `CancelBatch` (which undoes them).
* **UpdateBatch of a saved file** (Phase 64 part 4; VB6 oracles `tests/db/d_save64b` with Jet, `d_save64s` with SQL
  Server): opened with `Provider=MSPersist` the recordset's `ActiveConnection` is MSPersist's Connection and
  `UpdateBatch` takes the changes into the recordset (Status adRecUnmodified, nothing sent; setting another
  `ActiveConnection` afterwards sends nothing). Opened without a connection and given `Set rs.ActiveConnection = cn`
  (Jet or SQL Server), `UpdateBatch` sends the changes - those made since and those the file carries - to the base
  table the file names (`rs:basetable`, `rs:basecolumn`, `rs:keycolumn`; SQL Server's `rs:basecatalog`), each row
  found by its key and the old values of the columns changed, as ADO's Cursor Engine does. A row changed in the table
  since: error -2147217864 "Row cannot be located for updating..." of the Cursor Engine, that row keeps its change with
  Status adRecModified + adRecConcurrencyViolation (2050) and `Filter = adFilterConflictingRecords` shows it; the other
  changes are sent.
* A **client cursor of Jet in batch mode** (`CursorLocation = adUseClient`, `adLockBatchOptimistic`) keeps its changes
  until `UpdateBatch` (Save writes them as changes) as ADO does; a SQL Server recordset of SQLOLEDB saved to a file has
  SQLOLEDB's metadata (`rs:writeunknown`, `rs:basecatalog`, the key column flag).
* **CancelBatch with Filter and Sort** (VB6 oracle `d_save64b`): a deleted row comes back where the view shows it (in
  its sorted place, in the filtered rows when it meets the Filter, also when it was deleted under another Filter or
  Sort), the current row stays the current row (EOF stays EOF); `CancelBatch adAffectGroup` with a criteria Filter gives
  3219, `adAffectCurrent` undoes the current row's change only. `Filter = adFilterPendingRecords` lists the changed,
  new and deleted rows in the order of the recordset (not of its Sort): a deleted one has Status adRecDeleted and its
  fields give -2147217885 "Row handle referred to a deleted row or a row marked for deletion." (Microsoft Cursor
  Engine). Deleting the last row the view shows leaves the recordset on that deleted row (neither BOF nor EOF) and
  `MoveFirst` then goes to EOF without an error.

### The OLE DB Simple Provider (MSDAOSP)

An OLE DB Simple Provider is a class that gives a table of values: it does `Implements OLEDBSimpleProvider`
(reference: *Microsoft OLE DB Simple Provider 1.5 Library*; LinBASIC Studio has the library itself, so the reference
is never MISSING) and answers `getRowCount`, `getColumnCount`, `getVariant(row, column, format)` (row 0 gives the
column names), `setVariant`, `getRWStatus`, `insertRows`, `deleteRows`, `find`, `isAsync`, `getEstimatedRows`,
`stopTransfer`, `getLocale` and keeps the listener `addOLEDBSimpleProviderListener` gives it, to tell it about its own
changes (`aboutToChangeCell` / `cellChanged`, `aboutToDeleteRows` / `deletedRows`, `aboutToInsertRows` /
`insertedRows`, `rowsAvailable`, `transferComplete`). A data source class (`DataSourceBehavior = vbDataSource`) gives
providers in `Class_GetDataMember`, and ADO opens them with the provider MSDAOSP:

```vb
Dim rs As New ADODB.Recordset
rs.Open "customers", "Provider=MSDAOSP;Data Source=MyData.CDataSource", adOpenKeyset, adLockOptimistic
' Source is the DataMember; MyData.CDataSource a public class of an ActiveX DLL project
```

As with Microsoft's MSDAOSP (VB6 oracles `tests/db/d_osp2` and `f_osp`, the calls written by the provider itself):

* **a server cursor** (the default) reads a value from the provider each time the program reads a field
  (`getVariant`), writes a value at once (`setVariant`; EditMode stays adEditNone, `Update` has nothing to do),
  `AddNew` is `insertRows(count + 1, 1)`, `Delete` is `deleteRows(row, 1)`, `Find` is the provider's `find` from the
  current row (the value as a string; `LIKE 'x*'` finds from "x" and checks the row), a Filter reads the column it
  needs; the recordset is adOpenDynamic and adLockOptimistic whatever was asked, the fields are Variants (adVariant,
  DefinedSize 16), read-only where `getRWStatus(-1, column)` says so; Sort and Resync are not supported (3251);
* **a client cursor** (adUseClient) reads every value at Open, gives the listener back and keeps the rows: its changes
  stay in the recordset, and Find, Sort, a Filter of criteria and Resync fail as in VB6 (the Cursor Engine has no base
  table);
* **an asynchronous provider** (`isAsync` True): Open asks `getRowCount` and `getEstimatedRows` until the provider calls
  `transferComplete` - a provider that never completes keeps Open waiting, as in VB6;
* the provider's own changes reach the recordset through the listener: a changed cell is shown again by the bound
  controls, deleted rows leave the count, inserted rows are counted as MSDAOSP counts them;
* **errors** are VB6's: a `GetDataMember` that raises (asked four times), returns Nothing or an object that is no
  provider, a provider that fails in `getRowCount` / `getColumnCount` (its number, "Method '~' of object '~'
  failed"), in `addOLEDBSimpleProviderListener` ("Object was open."), in `getVariant` while opening (E_FAIL with its
  Source and Description), in `setVariant` / `deleteRows` (-2147217887) or `insertRows` (E_FAIL; a new row whose value
  could not be set is deleted again); a value the provider cannot give reads as Empty with its error in `Err`;
* a data member is asked of the class once for each connection, as VB6 does.

The classes of the program itself work the same way through MSDAOSP when they are in an ActiveX DLL project of the
program (as every component on Linux, it is compiled into the program; on Windows also a registered COM DLL - of
LinBASIC Studio or of VB6). As in VB6, a provider given directly to `Recordset.DataSource` is refused
(-2147352567 "Exception occurred."), a BindingCollection and a DataGrid bound to the data source class get no rows
(the DataGrid: 7005 "Rowset not available"); a Recordset `GetDataMember` returns is used as it is. On Windows the data
source classes of an ActiveX DLL of LinBASIC Studio answer msdatsrc's `DataSource` interface, so Microsoft's
MSDAOSP and VB6's programs use them (Windows 7 32 and 64-bit: VB6's client `d_osp2` gives the same calls with our
DLL as with VB6's; for its errors see [Known differences](#known-differences)). The code window of a class with `Implements OLEDBSimpleProvider` (or any interface) lists the
interface in the Object box and its members in the Procedure box, and a member chosen gets the procedure VB6 writes
(`Private Function OLEDBSimpleProvider_getRWStatus(ByVal iRow As Long, ByVal iColumn As Long) As MSDAOSP.OSPRW`).
The MSDN sample of VB6 (`SAMPLES\VB98\AxData`, MyOSPObj.cls) compiles and gives VB6's results.

### Replication

Jet's replication works as in VB6 with DAO 3.6 (Jet 4), on Linux and Windows, from LinBASIC Studio's own code, in the
fields and system tables Jet uses: Jet and Access open and synchronize the replicas LinBASIC Studio makes, and
LinBASIC Studio synchronizes the replicas Jet made.

* **A replica set:** the property `Replicable = "T"` makes a database the Design Master of a new replica set. Each
  table gets the fields `s_GUID`, `s_Lineage`, `s_Generation` and `s_ColLineage` (system fields: `Attributes`
  `dbSystemField`, `OrdinalPosition` 255) and the database gets Jet's system tables (`MSysReplicas`, `MSysGenHistory`,
  `MSysOthersHistory`, `MSysTombstone`, `MSysConflicts`, `MSysExchangeLog`, `MSysTableGuids`, `MSysRepInfo` ...). A
  table whose `KeepLocal` is `"T"` stays in that database alone. `ReplicaID` and `DesignMasterID` give the GUIDs of
  the replica and of the Design Master (`{guid {...}}`); `TableDef.Replicable` is `"T"`.
* **Replicas:** `MakeReplica path, description[, dbRepMakePartial | dbRepMakeReadOnly]` (error 3485 for a database
  that is not replicated, 3204 for a file that exists). A read-only replica refuses changes of its replicated tables
  (3073). A replica that is not the Design Master refuses changes of their design (3452) but takes new local tables.
  `DesignMasterID = ReplicaID` makes a replica the Design Master; two Design Masters do not synchronize (3561).
* **Changes:** each change of a replicated table is tracked as Jet tracks it, with a version of the record and of
  each field (the lineages), and a deleted record leaves a tombstone.
* **Synchronize** `path[, dbRepImpExpChanges | dbRepExportChanges | dbRepImportChanges]`: a direct exchange with
  another replica of the set (3024, 3485, 3560, 3561). Changes of different fields of one record in two replicas are
  merged. The same field changed in both, or the same key inserted in both, is a conflict: the version of the
  replica of the higher priority wins (the Design Master's 90, a replica's 90 % of its maker's), and the other goes to
  `<table>_Conflict` (`TableDef.ConflictTable`) and to `MSysConflicts` with Jet's reason (3713, 3715).
* **Partial replicas:** `TableDef.ReplicaFilter` (`False` until set; error 3478 in a full replica) and
  `PopulatePartial path` (from a full replica); then `Synchronize` exchanges the records of the filter.
  `Relation.PartialReplica = True` (in a partial replica; 3478 in a full one) adds the records of the related table
  that belong to the records of the filter, through a chain of relations too.
* **Changes of the design:** in the Design Master a new table (made replicable with `TableDef.Replicable = "T"`, or
  local again with `"F"`), a field added, dropped, changed or renamed, a table renamed, an index, a relationship and
  the properties of fields and tables are recorded in `MSysSchChange` as Jet records them, and `Synchronize` applies
  them to the replicas (both ways, and on to the replicas of a replica) before it exchanges the records. A replica
  refuses changes of the design of its replicated tables (3452). Jet and LinBASIC Studio read each other's changes.
* **JRO:** a project that references Microsoft Jet and Replication Objects 2.6 (or `CreateObject("JRO.Replica")`,
  `"JRO.JetEngine"`) gets `Replica` - `ActiveConnection`, `CreateReplica`, `MakeReplicable`, `Synchronize target,
  jrSyncTypeImpExp | jrSyncTypeExport | jrSyncTypeImport, jrSyncModeDirect | jrSyncModeIndirect`, `PopulatePartial`,
  `Filters` (`Append`, `Delete`, `Item`, `Count`), `GetObjectReplicability`, `SetObjectReplicability`,
  `ConflictTables` (a Recordset of `TABLE_NAME`, `CONFLICT_TABLE_NAME`), `ReplicaId`, `ReplicaType`, `Visibility`
  (global, local, anonymous), `Priority`, `RetentionPeriod`, `DesignMasterId`, `ConflictFunction` - and `JetEngine`
  (`CompactDatabase`, `RefreshCache`), with the errors of the Jet OLE DB provider (`-2147467259`, `-2147024809`
  ...) as VB6 shows them. A replica made with `jrRepVisibilityLocal` or `jrRepVisibilityAnon` has priority 0 and
  synchronizes with its parent only.
* **Indirect synchronization:** `Replica.Synchronize "<Synchronizer>", jrSyncTypeImpExp, jrSyncModeIndirect` names
  the Synchronizer that manages the partner (its `TransporterDescription` in `MSysTranspAddress`; 3687 when it is
  not there). LinBASIC Studio is the Synchronizer of its own replica: it writes the messages of Microsoft's
  Synchronizer (Replication Manager 4.0) - `repXXXX.msg` and the database of the changes `repXXXX.mdb` - into the
  partner's dropbox and waits in its own for the answers (`LINBASIC_SYNC_TIMEOUT` seconds, 120 by default), so a
  replica on Linux exchanges its changes with a replica that Microsoft's Synchronizer manages on Windows, and the
  other way round. Its name and dropbox: the environment variables `LINBASIC_SYNCHRONIZER` and `LINBASIC_DROPBOX`
  (the dropbox as the other computers reach it, `\\server\share\folder`; `LINBASIC_UNCMAP='\\server\share=/folder'`
  is the folder of such a name on Linux); its address goes to the other replicas in `MSysTranspAddress`.
  `lbrdsd -Y replica.mdb...` keeps the dropbox and answers the exchanges that other Synchronizers begin (`-1`: one
  pass). As Microsoft's Synchronizer, each side puts its own changes in a generation before it takes the other's
  and makes one generation of its own for each generation it receives, and each side writes one `MSysExchangeLog`
  row for the exchange (`InitiatedHere` False on the answering side; `TransportType` "YOUPICK"/"FS" where it began,
  "FS"/"FS" at the partner). A conflict a message brings is recorded by the replica whose record lost, in its next
  generation, and goes to the other side with the winning record.
* **Schedules:** the `MSysSchedule` rows Replication Manager writes (`LocalTransporterId`, `RemoteTransporterId`,
  `Schedule`: 84 bytes, one bit for each quarter of an hour of the week from Sunday 00:00, `Disabled`) are read by
  `lbrdsd -Y`: the Synchronizer whose `TransporterId` is `LocalTransporterId` begins an indirect exchange of each
  replica it manages with the partner's Synchronizer when the last quarter of the schedule up to now is later than
  the last scheduled exchange (`MSysReplicas.LastScheduledExchange`; at once when there was none), as Microsoft's
  does: `ExchangeType` 131076 and `Scheduled` True in `MSysExchangeLog` of both sides, `LastScheduledExchange` its
  `StartTime`, and the schedule row replicates with the other rows.
* **Internet synchronization:** `db.Synchronize "http://server/<dropbox>/replica.mdb", dbRepImpExpChanges +
  dbRepSyncInternet` and `Replica.Synchronize "http://...", jrSyncTypeImpExp, jrSyncModeInternet` exchange the
  changes with a replica that an Internet Synchronizer manages: the one of Replication Manager 4.0 on IIS
  (`mstrai40.exe` in the scripts folder, the dropbox for HTTP `PUT` or anonymous FTP), or LinBASIC's. As Jet, the
  program writes the test file and the message (`repXXXXXX.msg`, 836 bytes with its CRC-16) and its database
  (`JetXXXXXX.tmp`, MSZIP-compressed) into the dropbox by HTTP (FTP when the server refuses `PUT`), calls
  `http://server/<scripts>/mstrai40.exe?ERRORCODE=1001&MESSAGEFILE=...&MESSAGEDBFILE=...&` (`ERRORCODE=0` after
  HTTP `PUT`) and takes the answer the server names, until the exchange ends; a server that does not know the replica first sends its generations
  (message 5) and the two sides agree on what each has. The server of the URL must be the `InternetAddress` of the
  Synchronizer in `MSysTranspAddress` (3685) and the file a replica it manages (3686); a replica of Jet 3.5 gives
  3703 (3685 under DAO 3.51). **`lbrdsd -Y -w PORT [-a ADDRESS] replica.mdb...`** is LinBASIC's Internet
  Synchronizer: the dropbox by HTTP `PUT` / `GET` / `DELETE` and `mstrai40.exe` on that port, so VB6 / Jet clients
  and LinBASIC programs synchronize with a replica on Linux over `http://`; the addresses it gives the replicas it
  manages: `LINBASIC_INET_ADDRESS` (the server's name or `name:port`), `LINBASIC_INET_DROPBOX` (`repdrop` by
  default), `LINBASIC_INET_SCRIPTS` (`msrepl`). Jet takes an Internet address without a port only, so for VB6
  clients the server is on port 80 (or behind a proxy of port 80).
* **Jet 3.5:** under DAO 3.51 a Jet 3 database (`dbVersion30`) is made replicable, replicated and synchronized as
  Jet 3.5 does it: its system tables (`MSysErrors`, `MSysReplicas` without priorities, Nicknames of 2 bytes), the
  fields `s_GUID`, `s_Lineage`, `s_Generation` and `Gen_<Memo>` first in the table (`OrdinalPosition` 0), conflicts
  by record (the record of the higher version wins, the other goes to the receiver's `<table>_Conflict`), the design
  changes in `MSysSchChange` as Jet 3.5 writes them, and the system tables of replication not readable by a
  program (3112). VB6 (DAO 3.51) and LinBASIC Studio synchronize each other's Jet 3 replicas. Replication Manager
  4.0 does not manage Jet 3.5 replicas, so their indirect exchanges give Jet's errors (JRO: -2147024809 "Could not
  find Synchronizer in the MSysTranspAddress table."), and through Jet 4 (DAO 3.6, JRO) a Jet 3 replica is not
  synchronized at all (3703 / -2147467259), as in VB6; `CreateObject("DAO.DBEngine.35")` in a program of DAO 3.6
  gives DAO 3.51's engine (its databases have Jet 3.5's rules and texts).

```vb
Dim db As DAO.Database
Set db = DBEngine.OpenDatabase(App.Path & "\shop.mdb", True)
db.Properties.Append db.CreateProperty("Replicable", dbText, "T")   ' the Design Master
db.Close
Set db = DBEngine.OpenDatabase(App.Path & "\shop.mdb")
db.MakeReplica App.Path & "\laptop.mdb", "Laptop"
db.Execute "UPDATE Prices SET Price = 12 WHERE ID = 1"
db.Synchronize App.Path & "\laptop.mdb", dbRepImpExpChanges    ' both ways
Debug.Print db.TableDefs("Prices").ConflictTable                ' "Prices_Conflict" after a conflict
```

This is the test `tests/db/d_rep42`, whose expected output is VB6's.

### Text, dBASE, FoxPro, Excel and Paradox files

Jet's installable ISAMs are built in. A program opens a folder of text, dBASE, FoxPro or Paradox
files, or an Excel workbook, as VB6 did. The program gives the format's name as the Connect
argument of `OpenDatabase`, in a linked table, in Jet SQL or in ADO's `Extended Properties`.
LinBASIC Studio reads and writes the files itself, the way Jet writes them. Jet and the programs
of these formats can open what LinBASIC writes.

| Connect | The database | A table |
|---|---|---|
| `Text;` | a folder | a `.txt`, `.csv`, `.tab` or `.asc` file, named `people#csv`; `schema.ini` describes it |
| `dBASE III;`, `dBASE IV;`, `dBASE 5.0;` | a folder | a `.dbf` file, with its `.dbt` memo file and its `.ndx` / `.mdx` indexes |
| `FoxPro 2.0;`, `2.5;`, `2.6;`, `3.0;` (DAO 3.51) | a folder | a `.dbf` file, with its `.fpt` memo file and its `.cdx` index |
| `Excel 3.0;`, `4.0;`, `5.0;`, `8.0;` | a `.xls` workbook | a worksheet (`Sheet1$`), a named range, or a range by address (`Sheet1$A1:C9`) |
| `Paradox 3.x;`, `4.x;`, `5.x;` | a folder | a `.DB` file, with its `.MB` memos and its `.PX` / `.Xnn` / `.Ynn` indexes |
| `HTML Import;` | an `.htm` / `.html` file | a `<TABLE>`, named by its `<CAPTION>` (or the page's `<TITLE>`, or `Table`) |
| `HTML Export;` | a folder | an `.htm` / `.html` file (`[Orders.htm]`), described in `schema.ini` |
| `Lotus WK1;`, `WK3;`, `WK4;` | a `.wk1` / `.wk3` / `.wk4` file (WK1: or a folder) | a worksheet (`t:`, `A:`), or a named range |

```vb
Dim db As DAO.Database, rs As DAO.Recordset
Set db = DBEngine.OpenDatabase(App.Path & "\data", False, False, "dBASE IV;")
db.Execute "CREATE TABLE People (ID INTEGER, Name TEXT(30), Born DATETIME)"
db.Execute "INSERT INTO People VALUES (1, 'Alpha', #2024-01-15#)"
Set rs = db.OpenRecordset("SELECT * FROM People ORDER BY Name")

' a worksheet, and a text file joined to a table of an .mdb
Set db = DBEngine.OpenDatabase(App.Path & "\book.xls", False, False, "Excel 8.0;HDR=Yes;")
Set rs = db.OpenRecordset("SELECT * FROM [Sheet1$]")
Set db = DBEngine.OpenDatabase(App.Path & "\shop.mdb")
Set rs = db.OpenRecordset("SELECT o.* FROM Orders AS o INNER JOIN [Text;DATABASE=" & App.Path & _
                          "\in].[new#csv] AS n ON o.ID = n.ID")

' ADO
Dim cn As New ADODB.Connection
cn.Open "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "\pdx;Extended Properties=""Paradox 5.x"""
```

What each format allows is what Jet allows, with Jet's errors:

* **Text:** rows are read and added; changing or deleting one gives errors 3616 and 3617. The types of
  the fields come from `schema.ini`, or are guessed from the first rows, as Jet guesses them. Numbers
  and dates follow the regional settings, so in a locale whose decimal separator is a comma a
  comma-separated file needs a `schema.ini` with another delimiter (error 3441 otherwise).
* **dBASE and FoxPro:** all the operations of a table, its indexes, Seek on them, and deleted rows
  kept with their mark, as dBASE keeps them. Text is in the DOS (OEM) code page of the locale.
* **Excel:** rows are read, added and changed; a row cannot be deleted (error 3617). The type of a
  field is the one Jet recorded when it made the table, or is guessed from the first eight rows.
  `CREATE TABLE` adds a worksheet and a named range; `DROP TABLE` empties it.
* **Paradox:** a table without a primary key that has records is read-only (error 3073 and its
  relatives). Under Jet 4 (DAO 3.6) a new table has no key; under Jet 3.5 (DAO 3.51) a table has
  a key when its constraint is named `PrimaryKey`, and then it can have other indexes.
* **HTML:** an HTML file is read only (errors 3073, 3086, 3370). Its tables are read as Jet reads them: the header
  row gives the names of the fields (`HDR=No`: F1, F2 ...), `colspan` / `rowspan` repeat a cell, `<BR>` is a line
  break, and the types are guessed from the first 25 rows (Text, Long, Double, Currency, Date) as Jet guesses them.
  `HTML Export;` writes a new file with `SELECT ... INTO [Orders.htm]` or `CREATE TABLE` (then `INSERT` while the
  database is open): the same bytes and `schema.ini` as Jet, with the numbers, currency and dates of the regional
  settings. A file Jet has written cannot be written again (error 3251), as in Jet.
* **Lotus 1-2-3:** a WK1 or WK3 file is read and written (`CREATE TABLE`, `SELECT INTO`, `INSERT`, `DROP TABLE`),
  with the `.INI` file in which Jet keeps the types of the tables it made; other files have their types guessed from
  the first eight rows and the cells' formats. A row cannot be changed (3164) or deleted (3617), and WK4 files are
  read only (3251), as in Jet 4. Jet writes the file when the database is closed, and so does LinBASIC.
* **DAO 3.51:** a program whose project references DAO 3.51 gets the ISAMs of Jet 3.5, as in VB6:
  FoxPro (Jet 4 has none: error 3170), and the ways in which Jet 3.5 differs from Jet 4 (its
  messages, the names of tables, keyed Paradox tables).

Not included: Btrieve, Exchange / Outlook, Lotus WKS and Paradox 7. They give the errors Jet gives when the ISAM is
not installed (3170; Paradox 7.x under Jet 4 needs the Borland Database Engine: error 3219, as Jet without it).

### Databases in the IDE

The database tools of the IDE work through the same runtime as the programs, so they read and write
`.mdb` files the same way. These are the Visual Data Manager, the Data View, the Query Designer, the
Data Form Wizard, the Data Object Wizard, the Data Environment designer, and the DataSource / DataField
lists of the Properties window. A database you change in the Visual Data Manager is a `.mdb` file
that Access opens.

### The T-SQL Debugger

The T-SQL Debugger (Phase 64) steps through the stored procedures of Microsoft SQL Server 7.0 and later, as VB6
Enterprise's does. Load "VB T-SQL Debugger" in the Add-In Manager, then:

* **Add-Ins → T-SQL Debugger...** - "Visual Basic Batch T-SQL Debugger": on **Settings** a DSN (its server, database
  and last user come from the ODBC configuration) or a server and a database, the user and the password; on **Stored
  Procedure** the procedures of the database, their parameters with their data type and the value you give each (the
  call `{CALL name (...)}` shown as you type); on **Batch Query** any batch of T-SQL. **Execute** opens the debugger.
* **Data View**: Debug... on a procedure of a SQL Server connection; the **SQL editor** of a procedure: Debug (the
  procedure is saved first); the **UserConnection designer**: Debug Stored Procedure on a query based on a stored
  procedure. Each asks the values of the parameters first ("Enter Unassigned Parameters").
* **Tools → T-SQL Debugging Options...**: Automatically step into Stored Procedures through RDO and ADO connections,
  Use Safe Mode (transaction rollback) for Stored Procedure calls, the number of rows of each result set in the
  output (500), the login timeout; and (LinBASIC Studio's own) **Debugging done by**: *Automatic* (SQL Server's
  debugging when the server has it, else LinBASIC Studio's stepper), *SQL Server (sp_sdidebug)* or *LinBASIC Studio*,
  where `lbsdicli.exe` is registered (*The SQL Server computer* or *This computer*), its port (47164) and the machine
  name given to `sp_sdidebug` (empty: found by itself). See *How it works* below.

The window "T-SQL Debugger" has VB6's menus and toolbar: File → Exit; Edit → ClearAll Breakpoints (Ctrl+Shift+F9),
Toggle Breakpoint (F9 or a click in the margin), Add Watch...; Debug → Go (F5), Stop Debugging (Alt+F5), Restart
(Shift+F5), Step (F8, into a procedure the statement calls), Run to Cursor (Ctrl+F8); Step Over (Shift+F8, the
toolbar); View → Output Window, Temp Table Dump, Call Stack (double-click a procedure to see where it is and its
variables); Options → Font..., Colors, Safe (AutoRollback) Mode. The combo box lists the procedure and the procedures it
calls (`sysdepends`): choose one to set breakpoints in it before it runs. The yellow arrow and line are the statement
that runs next. **Local Variables** are the parameters and the variables declared so far - double-click a value to
change it; in **Global Variables** type `@@ROWCOUNT`, `@@ERROR`, `@@TRANCOUNT`, `@@FETCH_STATUS` ... or any expression
of the procedure's variables (a watch). The output is VB6's: `Executing Query: {?= CALL name (...)}`, the messages
as `SQLSTATE: text` (`01000: ...` for PRINT), each result set in fixed-width columns (the server's column sizes) under a
line of dashes, and at the end `Return Value =  n`. The Call Stack lists `<object id>, <name> (<line>)`; the next
statement is on cyan; a NULL variable is an empty cell. Breakpoints are kept from session to session. In Safe
Mode (VB6's AutoRollback, on by default) the session runs with `SET IMPLICIT_TRANSACTIONS ON` and ends with
`IF @@TRANCOUNT > 0 ROLLBACK TRAN`, so what the procedure changed is undone.

**From the program**: with "Automatically step into Stored Procedures" on and the add-in loaded, a program run from
the IDE that calls a stored procedure through ADO (`Connection.Execute`, `Command.Execute`, `Recordset.Open`) or RDO
(`EXEC name ...`, `{CALL name(?)}`) opens the debugger on that procedure with the values of the call - on any call, as
VB6 does (no F8 needed; F8 on such a line too). As in VB6 the window says "Runtime Mode", stops at the first statement,
shows no output and closes itself at the end of the procedure; the program then goes on. With SQL Server's debugging
(Phase 64 part 4) it is **the program's own call** that is debugged, as VB6's: the IDE has the program run `select
@@SPID`, `select @@SERVERNAME` and `sp_sdidebug 'on', ...` on its own connection (what VB6's add-in does, seen in an
ODBC trace of VB6), SQL Server stops in the program's call, and after it the program's connection runs `sp_sdidebug
'off'`; the program gets its own results (nothing is rolled back) and the procedure runs once. With LinBASIC Studio's
stepper (no `SDI.DLL` on the server, a Windows login, or *LinBASIC Studio* in the options) the procedure runs first in
the debugger on a connection of its own, always rolled back, and when the debugging ends the program makes its own
call (the procedure runs twice: see [Known differences](#known-differences)).

**How it works.** VB6's debugger asks the server to debug its connection (`sp_sdidebug 'on', 'SDI', <the client's
computer>, ...`); SQL Server then loads its `SDI.DLL` and calls the client back for every statement through DCOM or
Remote Automation (VB6's `vbsdicli.exe`). That needs `SDI.DLL` installed on the server, the MSSQLServer service
running under a user account (not LocalSystem), DCOM rights for that account on the client, and the client's RPC
endpoint mapper (TCP port 135) - which an ordinary user cannot open on Linux. LinBASIC Studio has two ways:

* **SQL Server's debugging** (Phase 64 part 3), as VB6's: `sp_sdidebug 'on'` names LinBASIC Studio's own COM class
  (`lbsdicli.exe`, in the program's folder, written for LinBASIC Studio from the calls VB6's debugger was seen to get
  - no file of Visual Basic or SQL Server). SQL Server stops before each statement and sends the variables; Step, Step
  Over, Go, Run to Cursor and the breakpoints are the IDE's (it lets the server go on where it does not stop, as VB6
  does), a changed variable goes back with SQL Server's own call. It steps into the procedures a procedure calls and
  into **triggers**, and the procedure runs once. Set it up once on the SQL Server computer (Windows): `SDI.DLL` in
  SQL Server's `Binn` folder (from SQL Server's setup: "Development Tools / Debugger Interface"), the MSSQLServer
  service under a user account (Services → MSSQLServer → Log On), and **`lbsdicli.exe /regserver /machine`** there
  (as an administrator; `/port N` for another port). Then `lbsdicli.exe` listens on TCP port 47164 of that computer
  (let it through its firewall) and the IDE - on Linux or on Windows - connects to it: no DCOM to the client. Or, with
  the Windows IDE only, register it on the client (`lbsdicli.exe /regserver /machine /interactive`, *This computer* in
  the options) and give the server's account the DCOM launch and access rights there, as VB6's debugger needs.
  `lbsdicli.exe /unregserver /machine` removes it. When the server cannot (no `SDI.DLL`, LocalSystem, no
  `lbsdicli.exe`) *Automatic* uses the second way, and *SQL Server* says why.
* **LinBASIC Studio's stepper** needs nothing on the server: it reads the procedure's text (`syscomments`), splits it into statements, follows `IF` / `ELSE` / `WHILE` /
`BREAK` / `CONTINUE` / `GOTO` / `RETURN` itself, and sends each statement to the server as a batch of its own, with the
procedure's parameters and variables kept in a temporary table of the session (`#lbtsql_1`, `#lbtsql_2` ... one for
each level of the call stack) and `@@ROWCOUNT` / `@@ERROR` of the statement before; `EXEC` of another procedure is
stepped into (its parameters bound, its OUTPUT parameters and return status given back), a system procedure runs as
it is. The procedure's own `ANSI_NULLS` / `QUOTED_IDENTIFIER` are used, its `#temp` tables and cursors end with it. The
connection is LinBASIC Studio's own TDS 7.0 client (`ide/lbstudio/tdsclient.py`, written from Microsoft's published
TDS specification): it gives every result set of a statement, the PRINT messages with their line numbers and the
return status. It needs a SQL Server login (user and password); a Windows login (`Integrated Security=SSPI`,
`Trusted_Connection=yes`) goes through the runtime's ADO instead (Phase 64 part 2): every result set through
`Recordset.NextRecordset`, the PRINT and RAISERROR messages from `Connection.Errors` (without line numbers), and after
an error of a statement - whose following results ADO does not give - the frame is read again, so a statement that
fails without ending the batch goes on as with the TDS client. See [Known differences](#known-differences).

### Database limits

* **Not supported:**
  * a new workgroup file (`Jet OLEDB:Create System Database` of ADOX: Access's Workgroup Administrator makes one)
  * the ISAM formats Lotus 1-2-3, Btrieve, HTML, Exchange / Outlook and Paradox 7, which give error
    3170 ("Couldn't find installable ISAM"); see
    [Text, dBASE, FoxPro, Excel and Paradox files](#text-dbase-foxpro-excel-and-paradox-files)
* **Access 2007 and later** `.accdb` files (the ACE engine) are not a format of VB6 and are not
  supported.
* **ODBC linked tables:** the flags LinBASIC Studio writes for a new ODBC link (`Connect = "ODBC;…"`
  on a TableDef) follow Access. They could not be checked against VB6, because the Jet of the test
  machine refuses these links. Links that Access made are kept as they are.
* **Size:** a `.mdb` file can be up to 2 GB, the limit of Jet. Writing it needs about as much memory
  as the largest table holds. A 150 MB database is written in about one second.

## Windows API

`Declare` statements of the Windows API work on Linux too. Add-Ins → API Viewer gives the `Declare`,
`Const` and `Type` lines of the API (see [Add-Ins and wizards](#add-ins-and-wizards)). The runtime has its own versions of the
procedures that VB6 programs call most. They were chosen from a test run over thousands of Planet
Source Code projects.

* **kernel32:** files and folders, drives and disk space, memory (`CopyMemory`, `GlobalAlloc`), time,
  locale, `GetTickCount`, `Sleep`, processes (`CreateProcess`, `OpenProcess`, `WaitForSingleObject`,
  `GetExitCodeProcess`).
* **advapi32:** the registry, kept in a file.
* **shell32:** `ShellExecute`, the special folders, `SHFileOperation`, `SHBrowseForFolder`,
  `Shell_NotifyIcon` (an icon in the system tray).
* **user32:**
  * `SendMessage` to TextBoxes, ListBoxes, ComboBoxes and buttons
  * `FindWindow`, `Get/SetWindowLong`, `SetWindowPos`, `SetWindowRgn` (forms with a shape),
    `SetLayeredWindowAttributes`, `GetAsyncKeyState`, `GetCursorPos`, `SetTimer`, `CallWindowProc`
  * the windows of other programs, on Linux too: see [Windows of other programs](#windows-of-other-programs)
* **gdi32:** pens, brushes, fonts, memory DCs with `BitBlt` / `StretchBlt`, `GetDIBits` / `StretchDIBits`,
  regions, `TransparentBlt` and `AlphaBlend`. The raster operation of `BitBlt` / `StretchBlt` counts by its index
  (bits 16 to 23), as in Windows, so all 256 of them work, the ones with the brush selected into the DC too, and
  `vbBlackness` / `vbWhiteness` (1 and 16: DrawMode constants) clear to black as in VB6.
* **comdlg32:** `GetOpenFileName`, `GetSaveFileName`, `ChooseColor`.
* **oleaut32:** `SysAllocString`, `SysAllocStringLen`, `SysAllocStringByteLen`, `SysStringLen`,
  `SysStringByteLen`, `SysReAllocString`, `SysFreeString`.
* **ws2_32 / wsock32:** Winsock, on Linux too: see [Winsock through Declare](#winsock-through-declare).
* **advapi32 (CryptoAPI), crypt32, bcrypt, ncrypt, secur32 (SChannel):** on Linux with OpenSSL 3: see
  [Cryptography](#cryptography).
* **wininet:** HTTP, HTTPS and FTP: `InternetOpen`, `InternetOpenUrl`, `InternetReadFile`, `InternetConnect`,
  `HttpOpenRequest`, `HttpAddRequestHeaders`, `HttpSendRequest`, `HttpQueryInfo`, `FtpGetFile`, `FtpPutFile`,
  the other `Ftp…` folder and file procedures, `InternetCloseHandle`, with WinINet's error codes
  (12007, 12029 …) in `Err.LastDllError`.
* **Other libraries:** any other library is loaded as a shared object. `VarPtr`, `StrPtr` and
  `ObjPtr` give 32-bit numbers, so they fit in a Long as in VB6.

Strings, Variants and Types are passed as in VB6 (measured on VB6 SP6):

* A String `ByVal` is an ANSI BSTR: the procedure gets its length too, and `vbNullString` is a null pointer.
  A String `ByRef`, including to `As Any`, is the address of an ANSI BSTR. Whatever the procedure leaves
  there comes back as the String.
* `Declare Function ... As String`: the procedure returns a BSTR that holds ANSI bytes. They become the
  characters of the String, and the BSTR is freed. On Linux, a function of a shared object returns a C
  string instead (it is not freed).
* A Variant `ByRef` is a 16-byte VARIANT. A Variant `ByVal` to `As Any` gives error 49 (Bad DLL calling
  convention), as in VB6.
* A Type gets the layout of VB6: ANSI strings, and each field at a multiple of its size, up to 4.
  `LenB` of a Type is its size in memory, with Unicode fixed-length strings.
* `Err.LastDllError` is `GetLastError` right after the call. As with VB6 it depends on the Compile tab
  (`CompilationType` of the `.vbp`): in native code (the default) each `Declare` call starts from 0, so a
  procedure that sets no error leaves 0; in P-code (and in a run of the IDE, and for `.bas` files given to
  `lbvc`) a call keeps what the call before left (`SetLastError 64: n = GetTickCount` gives 64), except that a
  call with a String argument (not `vbNullString`) or an `As String` result starts from 0.
  `Err.Clear` and a missing DLL also leave 0. On Linux, the procedures of the runtime give the Windows
  error codes (2, 3, 5, 80, 183, 203 ...).

Code of your own in C or assembler is called with `Declare` too, from a DLL or from an object file linked
into the program: see [Your own C and assembler code](#your-own-c-and-assembler-code-object-files).

VB6 makes the calls of `Declare` procedures in an expression before the other calls of it, and LinBASIC Studio
does the same: in `S() & lstrlenW(StrPtr(g))`, `lstrlenW` reads `g` before `S` changes it.

### Winsock through Declare

Programs that use Winsock directly (`Declare ... Lib "ws2_32"` or `"wsock32"`) run on Linux as on Windows. The
runtime gives them what Windows gives (measured with VB6 on Windows 7 and XP):

* `WSAStartup` / `WSACleanup` (the `WSADATA` of Winsock 2.2 and 1.1), `socket`, `WSASocket`, `bind`, `listen`,
  `accept`, `connect`, `send`, `recv`, `sendto`, `recvfrom`, `WSARecvEx`, `shutdown`, `closesocket`, `select`
  (the `FD_SET` of Windows), `ioctlsocket` (`FIONBIO`, `FIONREAD`), `setsockopt` / `getsockopt`, `getsockname` /
  `getpeername`.
* Names and addresses: `gethostbyname`, `gethostbyaddr`, `gethostname`, `getservbyname` / `getservbyport`,
  `getprotobyname` / `getprotobynumber`, `getaddrinfo` / `freeaddrinfo`, `inet_addr` (with the forms Windows
  takes: `1.2.3`, `0x7f.1`, octal), `inet_ntoa`, `inet_pton` / `inet_ntop`, `WSAAddressToString`,
  `WSAStringToAddress`, `htons` and the others. `HOSTENT`, `SERVENT`, `PROTOENT` and `ADDRINFO` are in the
  32-bit layout of Windows, so `CopyMemory` reads them.
* The errors of Windows in `Err.LastDllError` and `WSAGetLastError`: 10093 before `WSAStartup`, 10035 for a
  non-blocking `connect`, 10061, 10048, 10057, 10040 for a datagram bigger than the buffer ... A socket is a
  handle of Windows (0x100, 0x104 ...): a closed one gives 10038.
* The constants of Windows: `SOL_SOCKET` (&HFFFF), `SO_RCVTIMEO` in milliseconds, `SO_LINGER`, `AF_INET6` (23),
  and the different numbers of the IP options of `wsock32` (Winsock 1.1).
* `WSAAsyncSelect`: `FD_READ`, `FD_WRITE`, `FD_ACCEPT`, `FD_CONNECT` and `FD_CLOSE` come as messages to the window,
  each again only after the call that enables it (`recv` for `FD_READ`, `accept` for `FD_ACCEPT` ...), as on
  Windows. `WSAAsyncGetHostByName` and the other `WSAAsyncGetXByY` put their answer in the program's buffer and
  post the message.

```vb
Private Declare Function WSAStartup Lib "ws2_32" (ByVal wVersionRequired As Long, lpWSAData As Any) As Long
Private Declare Function WSAAsyncSelect Lib "ws2_32" (ByVal s As Long, ByVal hWnd As Long, ByVal wMsg As Long, ByVal lEvent As Long) As Long
Private Declare Function socket Lib "ws2_32" (ByVal af As Long, ByVal stype As Long, ByVal protocol As Long) As Long
Private Declare Function connect Lib "ws2_32" (ByVal s As Long, name As SOCKADDR_IN, ByVal namelen As Long) As Long

Private Sub Form_Load()
    Dim wsa(0 To 99) As Long, sa As SOCKADDR_IN
    WSAStartup &H202, wsa(0)
    s = socket(2, 1, 0)                                         ' AF_INET, SOCK_STREAM
    WSAAsyncSelect s, Me.hWnd, WM_SOCKET, FD_CONNECT Or FD_READ Or FD_CLOSE
    sa.sin_family = 2: sa.sin_port = htons(80): sa.sin_addr = inet_addr("127.0.0.1")
    If connect(s, sa, 16) = -1 Then Debug.Print Err.LastDllError   ' 10035: FD_CONNECT will tell
End Sub
' the window procedure (SetWindowLong GWL_WNDPROC): uMsg = WM_SOCKET, wParam = the socket,
' lParam And &HFFFF& = the event, lParam \ &H10000 = its error
```

The `ICMP` (`IcmpSendEcho`) and IP Helper (`iphlpapi`) libraries are not Winsock: on Linux they are not there.

On Windows the program calls Windows' own `ws2_32`. The messages of `WSAAsyncSelect` (and the other messages that
Windows posts to a form or control whose window procedure the program set, from `WM_USER` up) reach that procedure,
as in VB6. A 64-bit program keeps the Types of VB6: the runtime gives the 64-bit `ws2_32` its own layouts of
`WSADATA`, `FD_SET` (`select`), `HOSTENT` (`gethostbyname`, `gethostbyaddr`), `SERVENT`, `PROTOENT`, `ADDRINFO`
(`getaddrinfo` / `freeaddrinfo`), the replies of `WSAAsyncGetHostByName` and the others, and `IP_ADAPTER_INFO` of
`iphlpapi`, and gives the program back the 32-bit ones, so the same code runs on 32-bit and 64-bit Windows and Linux.

### Cryptography

On Linux the runtime does the cryptography of Windows with OpenSSL 3 (`libcrypto.so.3`, `libssl.so.3`, loaded when
a program first needs them: the AppImage of LinBASIC Studio and the packages of programs carry them, with the
`legacy` provider of OpenSSL for MD4, RC2, RC4 and DES). The results are those of Windows 7: the same blobs,
structures, byte orders and error codes (measured with VB6 there).

* **CryptoAPI of advapi32:** `CryptAcquireContext` with the providers of Windows (Base, Strong, Enhanced, RSA and
  AES, DSS / DH names) and key containers kept in `~/.local/share/linbasic-studio/crypto`, `CryptGenKey`,
  `CryptDeriveKey` (Microsoft's key derivation, the 40-bit keys and salt of the Base provider),
  `CryptImportKey` / `CryptExportKey` (`PLAINTEXTKEYBLOB`, `SIMPLEBLOB`, `PUBLICKEYBLOB`, `PRIVATEKEYBLOB`),
  `CryptEncrypt` / `CryptDecrypt` (RC2, RC4, DES, 3DES, AES, RSA PKCS #1 and OAEP), `CryptCreateHash` /
  `CryptHashData` / `CryptGetHashParam` (MD2, MD4, MD5, SHA-1, SHA-2, HMAC), `CryptSignHash` /
  `CryptVerifySignature`, `CryptGenRandom` and the other procedures of the provider.
* **crypt32:** `CertOpenStore` (memory, the system stores `MY`, `ROOT` (with the CAs of the system), `CA`, kept in
  `~/.local/share/linbasic-studio/crypto/stores`), `CertAddEncodedCertificateToStore`,
  `CertFindCertificateInStore`, `CertEnumCertificatesInStore`, the properties of a certificate (its private key
  by `CERT_KEY_PROV_INFO`), `CertCreateSelfSignCertificate`, `PFXImportCertStore` / `PFXExportCertStoreEx`,
  `CryptQueryObject`, `CertGetCertificateChain` / `CertVerifyCertificateChainPolicy`,
  `CryptEncodeObjectEx` / `CryptDecodeObjectEx` of the usual structures, `CertStrToName` / `CertNameToStr`,
  `CryptStringToBinary` / `CryptBinaryToString`.
* **bcrypt (CNG):** hashes and HMAC, AES (CBC, ECB, CFB, GCM), DES, 3DES, RC4, `BCryptDeriveKeyPBKDF2`, RSA
  (PKCS #1, PSS, OAEP), ECDSA and ECDH on P-256, P-384, P-521 and Curve25519, the key blobs of Windows
  (`ECCPUBLICBLOB`, `RSAFULLPRIVATEBLOB`, `CAPIPRIVATEBLOB` ...); **ncrypt:** keys by name (the ECC keys that
  VbAsyncSocket gives SChannel).
* **SChannel of secur32:** `AcquireCredentialsHandle` (`SCHANNEL_CRED`, a certificate with its private key),
  `InitializeSecurityContext` / `AcceptSecurityContext`, `EncryptMessage` / `DecryptMessage`,
  `QueryContextAttributes`, `ApplyControlToken` (the close of a session): TLS 1.0 to 1.3 with OpenSSL's `libssl`,
  ALPN, the certificate of the other side.
* **libsodium:** the functions VbAsyncSocket's `mdTlsSodium` calls (X25519, ChaCha20-Poly1305, AES-GCM) are the
  runtime's, so no `libsodium` is needed.

wqweto's **VbAsyncSocket** `cTlsSocket` runs on Linux with each of its TLS modules: `mdTlsThunks` (its own TLS in an
x86 thunk: the runtime does the thunk's functions), `mdTlsSodium` and `mdTlsNative` (SChannel), as a client and as a
server, with a certificate of its own made by `CertCreateSelfSignCertificate`.

On Windows the programs call Windows' own DLLs. A 64-bit program keeps the Types of VB6 (32-bit pointers in
`CRYPT_DATA_BLOB`, `CERT_CONTEXT`, `CERT_CHAIN_CONTEXT` ...): for the certificates of `crypt32` (contexts, stores,
PFX files, chains and their policies, `CryptDecodeObjectEx` / `CryptEncodeObjectEx` of the usual structures,
`CertGetCertificateContextProperty` ...) and `NCryptSignHash` the runtime gives the 64-bit DLLs their own layouts
and the program 32-bit copies of what they give back (freed with them: `CertFreeCertificateContext`, `LocalFree`
...). The x86 thunk of `mdTlsThunks` cannot run in a 64-bit program, so there the runtime does its functions with
its own code (no OpenSSL on Windows), as it does with OpenSSL on Linux. VbAsyncSocket's `cTlsSocket` runs on 32-bit
and 64-bit Windows with each of its TLS modules.

### Windows of other programs

A program finds the top-level windows of other programs and reads and changes them with the procedures of
`user32`, on Linux too. On Linux with X11 they are the windows of the window manager's list (EWMH: GNOME, KDE,
Xfce, MATE and the other desktops of X11 have it), and the program changes them as a taskbar or a pager does:

* **Finding them:** `FindWindow` (by title and / or class), `FindWindowEx` with the desktop as the parent,
  `EnumWindows`, `GetWindow` (`GetWindow(GetDesktopWindow(), GW_CHILD)`, then `GW_HWNDNEXT` ...),
  `GetForegroundWindow` and `WindowFromPoint`. The program's own windows come first, as before.
* **Reading them:** `GetWindowText` / `GetWindowTextLength` (the title), `GetClassName` (the class of X11's
  `WM_CLASS`, such as `XTerm` or `Gedit`; `FindWindow` takes its other name, `xterm`, too), `GetWindowRect` (with
  the frame of the window manager, as Windows has it) and `GetClientRect`, `IsWindow`, `IsWindowVisible`,
  `IsIconic`, `IsZoomed`, `GetWindowThreadProcessId` (its process), `GetWindowLong(GWL_STYLE)` (`WS_VISIBLE`,
  `WS_MINIMIZE`, `WS_MAXIMIZE`), `GetParent` (0) and `GetWindow(GW_OWNER)`.
* **Changing them:** `ShowWindow` (`SW_HIDE`, `SW_MINIMIZE`, `SW_MAXIMIZE`, `SW_RESTORE`, `SW_SHOW` ...),
  `MoveWindow`, `SetWindowPos` (the place, the size, `HWND_TOPMOST` / `HWND_NOTOPMOST`, `HWND_TOP` / `HWND_BOTTOM`),
  `SetForegroundWindow` / `BringWindowToTop`, `CloseWindow` (minimizes), `FlashWindow`, `SetWindowText`.
* **Messages:** `PostMessage` / `SendMessage` with `WM_CLOSE` (the program is asked to close the window, as when
  its close button is clicked) and `WM_SYSCOMMAND` (`SC_CLOSE`, `SC_MINIMIZE`, `SC_MAXIMIZE`, `SC_RESTORE`);
  `SendMessage` with `WM_GETTEXT`, `WM_GETTEXTLENGTH` and `WM_SETTEXT`; `SendMessageTimeout` with `WM_NULL` (is it
  alive?).
* **AppActivate** with the title of a window of another program, or the beginning of its title, or the task ID
  that `Shell` gave: `Shell` gives the process of the program it started, the one its windows belong to. A title of
  no window gives error 5, as in VB6.

```vb
Private Declare Function FindWindow Lib "user32" Alias "FindWindowA" (ByVal lpClassName As String, _
    ByVal lpWindowName As String) As Long
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal hwnd As Long, _
    ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long

Dim h As Long
h = FindWindow(vbNullString, "Untitled - Notepad")    ' Linux: e.g. "Untitled Document 1 - gedit"
If h <> 0 Then PostMessage h, &H10, 0, 0              ' WM_CLOSE
```

What a window of another program does not do on Linux, because X11 has no messages of Windows between
programs, answers as Windows answers for a window that does not respond or refuses:

* a message with other data (`SendMessage` of `LB_GETTEXT`, `EM_GETLINE` … to another program): `SendMessage`
  gives 0, `SendMessageTimeout` gives 0 with `ERROR_TIMEOUT` (1460) in `Err.LastDllError`;
* its child windows (the buttons, text boxes … of another program are drawn by it, not windows of X11):
  `FindWindowEx` and `EnumChildWindows` of it find none;
* `DestroyWindow`, `SetParent` and `SetWindowLong` of it fail with `ERROR_ACCESS_DENIED` (5), `EnableWindow` does
  nothing.

On Wayland, which lets no program see the windows of another, only the program's own windows are found, as
before. A window of another program has a number of its own in the program (from `&H70000010`), the same for the
same window while the program runs. On Windows these are the real windows of Windows.

### The windows and the shell of Windows on Linux

Programs that go below the forms of VB6, to the windows and the shell of Windows, run on Linux too. LinBASIC
Studio has these parts of Windows itself, made of Qt's windows and events; on Windows the program calls
Windows' own. The programs of fafalone's VB6 projects (ucShellBrowse, ucShellTree, ucPrinterComboEx, ucAniGif)
and the Direct2D demos of The trick's type library were the test.

* **Windows of the program** (user32): `RegisterClassEx`, `CreateWindowEx`, the window procedure (`WM_CREATE`,
  `WM_PAINT`, `WM_SIZE`, the mouse and the keys, `WM_TIMER`, `WM_CLOSE`, `WM_DESTROY` …), `DefWindowProc`,
  `GetMessage` / `PeekMessage` / `DispatchMessage`, `SendMessage` / `PostMessage`, `SetParent`, `SetWindowPos`,
  hooks (`SetWindowsHookEx` with `WH_MOUSE` and `WH_MOUSE_LL`).
* **Subclassing:** `SetWindowLong(GWL_WNDPROC)` with `CallWindowProc`, and `SetWindowSubclass` /
  `DefSubclassProc` / `RemoveWindowSubclass` of comctl32, on forms and controls: the messages are made of Qt's
  events. The machine-code thunks of Paul Caton and LaVolpe (`ssc_Subclass`) work too.
* **Controls of Windows** made with `CreateWindowEx` on a form: `Button`, `Edit`, `Static`, `ComboBox`,
  `ListBox`, and of comctl32 `msctls_progress32`, `msctls_trackbar32` (as comctl32's: its geometry, keys, mouse
  and messages - Krool's VBCCR Slider), `msctls_statusbar32`,
  `SysListView32` (owner data, groups and group subsets, tiles, custom draw, sorting), `SysTreeView32`,
  `SysHeader32`, `ComboBoxEx32`, `SysTabControl32`, `ToolbarWindow32`, `ReBarWindow32`, `SysPager`,
  `msctls_updown32`, `msctls_hotkey32`, `SysAnimate32`, `RichEdit20W` / `RICHEDIT50W`, owner-drawn list and combo
  boxes (`LBS_NODATA`, `WM_DRAWITEM`; also a VB `ComboBox` made `CBS_OWNERDRAWFIXED` by `SetWindowLong` while it is
  created - a `WH_CBT` hook -, whose face and list its parent then draws), a class of the program that superclasses one of Windows
  (`GetClassInfoEx`), `tooltips_class32`, with their messages and notifications (`WM_NOTIFY`, `LVN_GETDISPINFO`,
  `NM_CUSTOMDRAW`, label editing, drag), image lists (`ImageList_*`, `IImageList`) and `TaskDialog` /
  `TaskDialogIndirect`.
* **Menus:** `CreatePopupMenu`, `AppendMenu`, `InsertMenuItem`, `TrackPopupMenu(Ex)` with
  `WM_INITMENUPOPUP`, `WM_MENUSELECT` and `WM_COMMAND`.
* **Drawing:** GDI on the windows of the program (`BeginPaint`, DIB sections, `Set/GetDIBColorTable`, icons with
  their masks) and the flat API of GDI+ (`GdiplusStartup`, `GdipCreateFromHDC`, pens, brushes, lines,
  rectangles, ellipses, polygons, images from files, `GdipSaveImageToFile` in PNG, JPEG, BMP and GIF,
  transforms, smoothing). On Windows a form and a PictureBox have a real `hDC`.
* **The shell:** the folders of the computer as Windows shows them (Desktop, Computer, the drives, the known
  folders, Libraries, the Printers folder from CUPS) through `IShellItem`, `IShellFolder`, `IEnumShellItems`,
  PIDLs (`SHGetFolderLocation`, `ILCombine` …) and the property system (`PSGetPropertyDescription`,
  `PSFormatPropertyValue` …); `SHGetFileInfo` with the icons of the desktop's theme for every type; thumbnails
  (the cache of the desktop and its thumbnailers, so videos too); file operations with the dialogs of Windows 7
  (`SHFileOperation`, `IFileOperation`; a deleted file goes to the Trash); `IContextMenu` (Open, Open with, Cut,
  Copy, Paste, Copy as path, Create shortcut, Delete, Rename, Properties); the clipboard and drag and drop
  between programs (`RegisterDragDrop`, `DoDragDrop`, `DragQueryFile`); change notices; searches with
  `ISearchFolderItemFactory` and the conditions of `IConditionFactory`; preview handlers (text, HTML, PDF,
  pictures, fonts, OpenDocument, video and sound).
* **Strings and the rest:** the W procedures (`…W`) through their A ones, `SysReAllocString`, `lstrlenW`, the
  procedures of kernel32 for resources, FILETIMEs and memory (`VirtualAlloc`) that these programs call.

A form that notices the clicks of the mouse before its controls do, with `SetWindowSubclass`:

```vb
' Module1.bas
Public Declare Function SetWindowSubclass Lib "comctl32" Alias "#410" (ByVal hWnd As Long, _
    ByVal pfnSubclass As Long, ByVal uIdSubclass As Long, ByVal dwRefData As Long) As Long
Public Declare Function RemoveWindowSubclass Lib "comctl32" Alias "#412" (ByVal hWnd As Long, _
    ByVal pfnSubclass As Long, ByVal uIdSubclass As Long) As Long
Public Declare Function DefSubclassProc Lib "comctl32" Alias "#413" (ByVal hWnd As Long, _
    ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Public Const WM_LBUTTONDOWN = &H201

Public Function FormProc(ByVal hWnd As Long, ByVal uMsg As Long, ByVal wParam As Long, ByVal lParam As Long, _
                         ByVal uIdSubclass As Long, ByVal dwRefData As Long) As Long
    If uMsg = WM_LBUTTONDOWN Then
        Form1.Caption = "Click at " & (lParam And &HFFFF&) & ", " & (lParam \ &H10000)
    End If
    FormProc = DefSubclassProc(hWnd, uMsg, wParam, lParam)
End Function

' Form1.frm
Private Sub Form_Load()
    SetWindowSubclass Me.hWnd, AddressOf FormProc, 1, 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    RemoveWindowSubclass Me.hWnd, AddressOf FormProc, 1
End Sub
```

A progress bar of comctl32, a menu of user32 and a task dialog, from the code of a form:

```vb
Private Declare Function CreateWindowEx Lib "user32" Alias "CreateWindowExA" (ByVal dwExStyle As Long, _
    ByVal lpClassName As String, ByVal lpWindowName As String, ByVal dwStyle As Long, ByVal x As Long, _
    ByVal y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal hWndParent As Long, _
    ByVal hMenu As Long, ByVal hInstance As Long, lpParam As Any) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, _
    ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function CreatePopupMenu Lib "user32" () As Long
Private Declare Function AppendMenu Lib "user32" Alias "AppendMenuA" (ByVal hMenu As Long, _
    ByVal wFlags As Long, ByVal wIDNewItem As Long, ByVal lpNewItem As String) As Long
Private Declare Function TrackPopupMenu Lib "user32" (ByVal hMenu As Long, ByVal wFlags As Long, _
    ByVal x As Long, ByVal y As Long, ByVal nReserved As Long, ByVal hWnd As Long, ByVal lprc As Long) As Long
Private Declare Function DestroyMenu Lib "user32" (ByVal hMenu As Long) As Long
Private Declare Function TaskDialog Lib "comctl32" (ByVal hWndParent As Long, ByVal hInstance As Long, _
    ByVal pszWindowTitle As Long, ByVal pszMainInstruction As Long, ByVal pszContent As Long, _
    ByVal dwCommonButtons As Long, ByVal pszIcon As Long, pnButton As Long) As Long

Private Const WS_CHILD = &H40000000, WS_VISIBLE = &H10000000
Private Const PBM_SETRANGE32 = &H406, PBM_SETPOS = &H402
Private Const TPM_RETURNCMD = &H100, MF_STRING = 0, MF_SEPARATOR = &H800
Private Const TDCBF_YES_BUTTON = 2, TDCBF_NO_BUTTON = 4, IDYES = 6
Private hBar As Long

Private Sub Form_Load()
    Me.ScaleMode = vbPixels
    hBar = CreateWindowEx(0, "msctls_progress32", "", WS_CHILD Or WS_VISIBLE, 10, 10, 200, 20, _
                          Me.hWnd, 0, App.hInstance, ByVal 0&)
    SendMessage hBar, PBM_SETRANGE32, 0, 100
    SendMessage hBar, PBM_SETPOS, 40, 0
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim m As Long, cmd As Long, answer As Long
    If Button <> vbRightButton Then Exit Sub
    m = CreatePopupMenu()
    AppendMenu m, MF_STRING, 1, "&Fill the bar"
    AppendMenu m, MF_SEPARATOR, 0, vbNullString
    AppendMenu m, MF_STRING, 2, "&Quit"
    cmd = TrackPopupMenu(m, TPM_RETURNCMD, Me.Left \ Screen.TwipsPerPixelX + X, _
                         Me.Top \ Screen.TwipsPerPixelY + Y, 0, Me.hWnd, 0)
    DestroyMenu m
    If cmd = 1 Then SendMessage hBar, PBM_SETPOS, 100, 0
    If cmd = 2 Then
        TaskDialog Me.hWnd, 0, StrPtr("LinBASIC Studio"), StrPtr("Quit now?"), _
                   StrPtr("The bar is at its place."), TDCBF_YES_BUTTON Or TDCBF_NO_BUTTON, 0, answer
        If answer = IDYES Then Unload Me
    End If
End Sub
```

Drawing with the flat API of GDI+ and saving the picture as a PNG file:

```vb
Private Type GdiplusStartupInput
    GdiplusVersion As Long
    DebugEventCallback As Long
    SuppressBackgroundThread As Long
    SuppressExternalCodecs As Long
End Type
Private Type CLSID
    Data1 As Long
    Data2 As Integer
    Data3 As Integer
    Data4(7) As Byte
End Type
Private Declare Function GdiplusStartup Lib "gdiplus" (token As Long, inputbuf As GdiplusStartupInput, _
    ByVal outputbuf As Long) As Long
Private Declare Function GdiplusShutdown Lib "gdiplus" (ByVal token As Long) As Long
Private Declare Function GdipCreateBitmapFromScan0 Lib "gdiplus" (ByVal Width As Long, ByVal Height As Long, _
    ByVal Stride As Long, ByVal PixelFormat As Long, scan0 As Any, Bitmap As Long) As Long
Private Declare Function GdipGetImageGraphicsContext Lib "gdiplus" (ByVal Image As Long, Graphics As Long) As Long
Private Declare Function GdipSetSmoothingMode Lib "gdiplus" (ByVal Graphics As Long, ByVal Mode As Long) As Long
Private Declare Function GdipGraphicsClear Lib "gdiplus" (ByVal Graphics As Long, ByVal lColor As Long) As Long
Private Declare Function GdipCreatePen1 Lib "gdiplus" (ByVal Color As Long, ByVal Width As Single, _
    ByVal Unit As Long, Pen As Long) As Long
Private Declare Function GdipCreateSolidFill Lib "gdiplus" (ByVal argb As Long, Brush As Long) As Long
Private Declare Function GdipFillEllipseI Lib "gdiplus" (ByVal Graphics As Long, ByVal Brush As Long, _
    ByVal x As Long, ByVal y As Long, ByVal Width As Long, ByVal Height As Long) As Long
Private Declare Function GdipDrawLineI Lib "gdiplus" (ByVal Graphics As Long, ByVal Pen As Long, _
    ByVal x1 As Long, ByVal y1 As Long, ByVal x2 As Long, ByVal y2 As Long) As Long
Private Declare Function GdipSaveImageToFile Lib "gdiplus" (ByVal Image As Long, ByVal FileName As Long, _
    clsidEncoder As CLSID, ByVal encoderParams As Long) As Long
Private Declare Function GdipDeletePen Lib "gdiplus" (ByVal Pen As Long) As Long
Private Declare Function GdipDeleteBrush Lib "gdiplus" (ByVal Brush As Long) As Long
Private Declare Function GdipDeleteGraphics Lib "gdiplus" (ByVal Graphics As Long) As Long
Private Declare Function GdipDisposeImage Lib "gdiplus" (ByVal Image As Long) As Long
Private Declare Function CLSIDFromString Lib "ole32" (ByVal lpsz As Long, pclsid As CLSID) As Long

Sub Main()
    Dim si As GdiplusStartupInput, token As Long, bmp As Long, g As Long, pen As Long, brush As Long
    Dim png As CLSID
    si.GdiplusVersion = 1
    GdiplusStartup token, si, 0
    GdipCreateBitmapFromScan0 200, 100, 0, &H26200A, ByVal 0&, bmp     ' 32 bpp ARGB
    GdipGetImageGraphicsContext bmp, g
    GdipSetSmoothingMode g, 4                                            ' anti-aliased
    GdipGraphicsClear g, &HFFFFFFFF
    GdipCreateSolidFill &HFF3070C0, brush
    GdipFillEllipseI g, brush, 10, 10, 80, 80
    GdipCreatePen1 &HFFC03030, 3, 2, pen
    GdipDrawLineI g, pen, 100, 90, 190, 10
    CLSIDFromString StrPtr("{557CF406-1A04-11D3-9A73-0000F81EF32E}"), png    ' the PNG encoder
    GdipSaveImageToFile bmp, StrPtr(App.Path & "\picture.png"), png, 0
    GdipDeletePen pen: GdipDeleteBrush brush: GdipDeleteGraphics g: GdipDisposeImage bmp
    GdiplusShutdown token
End Sub
```

## Advanced VB6 code

Some VB6 projects go far past forms and controls: they write machine code into memory, call COM interfaces
through type libraries, keep objects in the running object table, draw with GDI+ into streams and record
enhanced metafiles. LinBASIC Studio was checked against such code with the public projects of Vladimir Vissoultchev
(wqweto, 80 `.vbp` files: VbAsyncSocket, VbYoga, NinePatch, VbQRCodegen, VbVncServer, ZipArchive, PrintersCombo
and others) and every behaviour below was compared with what VB6 itself does. This section shows what works and
how, with small examples you can paste into a project.

### Conditional compilation with typed values

`#Const` and `#If` take the same expressions as VB6, with typed values and VB6's errors. The functions VB6
allows there are `Int`, `Fix`, `Abs`, `Sgn`, `Len`, `LenB` and the conversions `CBool`, `CByte`, `CCur`,
`CDate`, `CDbl`, `CInt`, `CLng`, `CSng`, `CStr` and `CVar`; any other name is "Variable not defined", as in VB6.

```vb
' in the project's properties (Make tab), Conditional Compilation Arguments: ASYNCSOCKET_CAPTURE_TRAFFIC = 1
#Const ImplCaptureTraffic = CLng(ASYNCSOCKET_CAPTURE_TRAFFIC)
#Const ImplUseShared = (ImplCaptureTraffic <> 0) And Not Win16

#If ImplCaptureTraffic Then
    Private m_sTraffic As String
#End If
```

A name that was never defined is a `Variant` 0 (not `Empty`), `Win32` is 1, and text comparisons ignore
case, as VB6's do. A `#Const` inside a branch that is left out still counts, and a second `#Const` of the
same name in a module is "Duplicate definition" even in another branch.

### Named arguments

Named arguments may follow positional ones, also on late-bound objects of the program's own classes:

```vb
' cBuffer.cls
Public Sub WriteLong(Buffer() As Byte, ByVal Value As Long, Optional ByVal Size As Long = 4, Optional ByVal Pos As Long = -1)
    ...
End Sub

' anywhere
Dim o As Object
Set o = New cBuffer
o.WriteLong baBuf, &H1234, Size:=2          ' positional, then named
o.WriteLong Pos:=10, Value:=7, Buffer:=baBuf ' any order
```

A name that is not a parameter gives error 448 ("Named argument not found"), as in VB6, and a `ByRef`
argument passed by name is written back.

### Declare functions that return an array or a Type

A `Declare` can return an array (VB6 takes it for `SafeArrayCreateVector`) or a user-defined type (returned
in registers up to 8 bytes, through a hidden pointer above that):

```vb
Private Declare Function SafeArrayCreateVector Lib "oleaut32" (ByVal vt As VbVarType, ByVal lLow As Long, ByVal lCount As Long) As Byte()
Private Declare Function YGNodeStyleGetWidth Lib "yoga" (ByVal node As Long) As YogaValue   ' Type YogaValue: Value As Single, Unit As Long

Dim b() As Byte
b = SafeArrayCreateVector(vbByte, 4, 0)      ' an empty array: LBound 4, UBound 3, as in VB6
```

### Machine code (thunks)

Projects write small x86 programs into memory and call them with `CallWindowProc`, or make COM objects of
them for subclassing and callbacks. On Windows that code runs as it is. On Linux (x86-64) it cannot run, so
the runtime reads the well-known thunks and does what they do:

* Paul Caton's `cSuperClass` (2002): the window procedure filter with its `Before` / `After` messages;
* Matthew Curland's `PushParamThunk` (`mdSubclass` and others), also through `CallWindowProc` and `SetTimer`;
* wqweto's Modern Subclassing Thunk (MST): `InitAddressOfMethod` (the address of a method of an object,
  which a Public Function of its class called on that object gives), `InitAsyncSelectNotifyThunk` (a subclass
  that gives each message of the window to that method, in a table of 1024) and `InitCleanupThunk` (a window
  destroyed when the object goes). With them and Winsock, VbAsyncSocket's `cAsyncSocket` works on Linux, its
  events and its `Sync...` calls alike. On 32-bit Windows the runtime does the same (the real thunks would make
  an object of VB6's layout, which no object variable of LinBASIC Studio can hold): the subclass is comctl32's on
  the helper window that `cAsyncSocket` makes with `CreateWindowEx`, `PeekMessage` / `GetMessage` for a window of
  Windows are user32's own (its `SyncWaitForEvent` takes what ws2_32's `WSAAsyncSelect` posted), and while the
  program is in `PeekMessage(..., PM_NOREMOVE)` those messages wait in the window's queue, as with VB6. On 64-bit
  Windows the runtime does the same: the `ObjPtr` that `cAsyncSocket` keeps in `GWL_USERDATA` stays its own
  number, and the cleanup thunk closes the object's socket with `closesocket` when the object goes;
* the other thunks of wqweto's MST (Phase 59): `InitAddressOfMethod` gives the address of a method where VB6's vtable
  of the class has it (the 7 slots of IDispatch, the Public variables - Get and Let, and Set for an Object or a
  Variant -, the Public procedures in the order of the source, each Property Get / Let / Set a slot of its own, then
  every other procedure: Private, Friend, `Class_Initialize`, event handlers), and the slots are real procedures of
  VB6's convention (stdcall, the object first, an HRESULT - `&H800A0000` + the error, which stays in `Err` - and the
  value through the last argument), so `DispCallFunc(ObjPtr(o), slot * 4, ...)` and machine code call them too;
  `InitFireOnceTimerThunk` (its two versions: 13.5.2020 and 27.3.2019), `InitSubclassingThunk` (the method first, then
  `DefSubclassProc` unless it set `Handled`) and `InitHookingThunk` (`CallNextHookEx` unless handled; `WH_CBT` sees the
  program's forms, UserControls and their controls being made, with VB6's class names: `ThunderRT6FormDC`,
  `ThunderRT6CommandButton`, `ThunderRT6ComboBox` with its `ComboLBox` and `Edit`) are done by the runtime on Linux and on 64-bit Windows, and on
  32-bit Windows for a form or control of the program (whose window is no window of Windows) and for `WH_CBT`; there
  the other ones are the real thunks. wqweto's VbVncServer, PrintersCombo, cHttpRequest, cRateLimiter and the tests of
  `tests/dev/w_vt59` give VB6's lines;
* wqweto's trampolines (`pvPatchTrampoline`, `pvPatchMethodTrampoline`): an empty procedure whose `AddressOf`
  the program overwrites with a jump calls the function it is given (the x86 thunk of VbAsyncSocket's
  `mdTlsThunks`: X25519, P-256 / P-384, SHA-2, ChaCha20-Poly1305, AES-GCM / CBC, RSA, done by the runtime with
  OpenSSL on Linux and with its own code in 64-bit programs of Windows) or a method of `Collection` (`Item`, `Remove`).

Code that relies on the stack of VB6 works too: the `ByVal Long` parameters of a procedure are one block in memory
(`CopyMemory buf(i), a01, 4 * 32` copies all 32 of them), and the pointers of two arrays swapped through
`ArrPtr` (`CopyMemory ByVal ArrPtr(a), ByVal ArrPtr(b), 4`) swap the arrays.

`AddressOf` procedures work everywhere (window procedures, timers, enumerations, sort callbacks), and so do
`VirtualProtect`, `VirtualAlloc`, `FlushInstructionCache`, `CopyMemory` / `RtlMoveMemory` and `PutMem4` on
the memory of the program's own variables.

### Message-only windows

A class of Windows made without a parent or with `HWND_MESSAGE` is found again by `FindWindowEx`, and keeps
its `GWL_USERDATA`. VbAsyncSocket's helper window is made this way:

```vb
Private Const HWND_MESSAGE As Long = -3
Private Const GWL_USERDATA As Long = -21

sName = GetCurrentProcessId() & ":" & App.ThreadID & ":My Helper Window"
hWnd = FindWindowEx(HWND_MESSAGE, 0, StrPtr("STATIC"), StrPtr(sName))
If hWnd = 0 Then
    hWnd = CreateWindowEx(0, StrPtr("STATIC"), StrPtr(sName), 0, 0, 0, 0, 0, HWND_MESSAGE, 0, App.hInstance, ByVal 0)
End If
Call SetWindowLong(hWnd, GWL_USERDATA, ObjPtr(Me))
Debug.Print GetWindowLong(hWnd, GWL_USERDATA) = ObjPtr(Me)    ' True
```

On Linux the window belongs to the runtime; on Windows a message-only window is a real one of `user32`, so
`WSAAsyncSelect` and the program's own machine code can use it.

### Windowless and transparent user controls

A user control with `BackStyle = 0 - Transparent` (and `Windowless = True`, `HasDC = False`) shows the form
behind it, and what its `Paint` event draws into `hDC` is shown on top. NinePatch's `ctxNineButton` draws its
buttons this way, with GDI+ or with `FillRect`:

```vb
' UserControl: BackStyle = 0 'Transparent, HasDC = False, Windowless = True
Private Declare Function FillRect Lib "user32" (ByVal hDC As Long, lpRect As RECT, ByVal hBrush As Long) As Long
Private Declare Function CreateSolidBrush Lib "gdi32" (ByVal crColor As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long

Private Sub UserControl_Paint()
    Dim r As RECT, hBrush As Long
    r.Right = ScaleX(ScaleWidth, ScaleMode, vbPixels)
    r.Bottom = ScaleY(ScaleHeight, ScaleMode, vbPixels) \ 2
    hBrush = CreateSolidBrush(vbRed)
    FillRect hDC, r, hBrush          ' the upper half is red, the lower half shows the form
    DeleteObject hBrush
End Sub
```

### Memory streams and GDI+

`SHCreateMemStream` and `CreateStreamOnHGlobal` give an `IStream` of memory, which `GdipLoadImageFromStream`
and `GdipSaveImageToStream` read and write. More than 110 functions of GDI+ are there on Linux too (bitmaps,
graphics, pens, brushes, paths, matrices, image attributes with color matrices, fonts and text, the blur effect).

```vb
Private Declare Function SHCreateMemStream Lib "shlwapi" Alias "#12" (pInit As Any, ByVal cbInit As Long) As IUnknown
Private Declare Function GdipLoadImageFromStream Lib "gdiplus" (ByVal Stream As IUnknown, Image As Long) As Long
Private Declare Function GdipGetImageWidth Lib "gdiplus" (ByVal Image As Long, Width As Long) As Long

Dim baPng() As Byte, pStream As IUnknown, hImage As Long, lWidth As Long
baPng = LoadResData("LOGO", "PNG")
Set pStream = SHCreateMemStream(baPng(0), UBound(baPng) + 1)
If GdipLoadImageFromStream(pStream, hImage) = 0 Then
    GdipGetImageWidth hImage, lWidth
End If
```

### Enhanced metafiles

`CreateEnhMetaFile` gives a device context that records a picture; `CloseEnhMetaFile` gives its handle and
`OleCreatePictureIndirect` with `PICTYPE_ENHMETAFILE` makes a `StdPicture` of it (`Picture.Type` = 4). The
picture keeps its drawing as vectors: an `Image` with `Stretch = True` and `PaintPicture` draw it again at the
size asked, so lines stay sharp at any size, as when VB6 plays a metafile. The map modes `MM_TEXT`,
`MM_LOMETRIC`, `MM_HIMETRIC`, `MM_LOENGLISH`, `MM_HIENGLISH` and `MM_TWIPS` are there.

```vb
Private Const MM_TWIPS As Long = 6
Private Const PICTYPE_ENHMETAFILE As Long = 4

hDC = CreateEnhMetaFile(0, vbNullString, ByVal 0, vbNullString)
SetMapMode hDC, MM_TWIPS                        ' y goes up, as in Windows
hBrush = SelectObject(hDC, GetStockObject(BLACK_BRUSH))
Rectangle hDC, 0, 0, 1440, -1440                ' one inch
hEmf = CloseEnhMetaFile(hDC)

With uDesc
    .Size = Len(uDesc)
    .Type = PICTYPE_ENHMETAFILE
    .hPic = hEmf
End With
OleCreatePictureIndirect uDesc, IID_IPicture(0), 1, oPic
Set Image1.Picture = oPic                       ' Image1.Stretch = True: a sharp square at any size
```

wqweto's VbQRCodegen draws its QR codes this way. Lines, shapes, polygons (`PolyPolygon`, `PolyPolyline`),
text and `FillRect` are kept as vectors; regions, edges and gradients drawn into a metafile are kept as pixels.

### Raw Input

`RegisterRawInputDevices` with `RIDEV_INPUTSINK` sends `WM_INPUT` to the window procedure of the program
(or to the queue of its `GetMessage` loop), and `GetRawInputData` gives the `RAWINPUT` of 32-bit Windows.
`GetRawInputDeviceList` and `GetRawInputDeviceInfo` list the keyboard. A barcode scanner that types like a
keyboard can be read this way (wqweto's UsbBarcodeScanner):

```vb
Private Type RAWINPUTDEVICE
    usUsagePage As Integer
    usUsage As Integer
    dwFlags As Long
    hwndTarget As Long
End Type
Private Const RIDEV_INPUTSINK As Long = &H100

Dim uDev As RAWINPUTDEVICE
uDev.usUsagePage = 1: uDev.usUsage = 6          ' the keyboard
uDev.dwFlags = RIDEV_INPUTSINK
uDev.hwndTarget = hWnd                          ' a window of the program, subclassed for WM_INPUT (&HFF)
RegisterRawInputDevices uDev, 1, Len(uDev)
```

### The running object table

`RegisterActiveObject`, `RevokeActiveObject` and `GetActiveObject` keep and find objects by CLSID. On Linux
with Wine the table is Wine's, so two programs (also a program of LinBASIC Studio and one of Windows in the same
Wine prefix) find each other's objects; without Wine the table is the program's own. As in VB6, an object of a
private class (`Instancing = Private` or `VB_Exposed = False`) cannot be registered:

```vb
hr = RegisterActiveObject(oWorker, uClsid, ACTIVEOBJECT_WEAK, lCookie)
' oWorker of a public class (an ActiveX DLL / EXE project): hr = 0, lCookie <> 0
' oWorker of a private class:                              hr = &H800A0062, and GetActiveObject finds nothing
```

### ActiveX DLLs made with VB6 (vbRichClient / RC6)

Libraries that were themselves written in VB6, such as Olaf Schmidt's vbRichClient 6 (`RC6.dll`, cairo
drawing), are used as VB6 uses them: early-bound calls with the Optional parameters left out (their default
values, or 0 / "" / False / Nothing for one without a default), enums of VB6's own libraries in their parameters
(`AlignmentConstants`), and a `StdPicture` the library returns can be put into `Picture` properties:

```vb
' a reference to RC6 (vbRichClient 6); in a UserControl with ScaleMode = vbPixels
Dim Srf As cCairoSurface, CC As cCairoContext
Set Srf = Cairo.CreateSurface(ScaleWidth, ScaleHeight)
Set CC = Srf.CreateContext
CC.RoundedRect 1, 1, Srf.Width - 2, Srf.Height - 2, 5     ' DrawInsideBounds, CornerMask = 15 ... left out
CC.SetSourceColor vbYellow
CC.Stroke
CC.SelectFont "Arial", 10, vbBlack, True
CC.DrawText 0, 0, Srf.Width, Srf.Height, "Caption", False, vbCenter, , 1
Set UserControl.Picture = Srf.Picture                     ' the library's picture, drawn by the control
```

On Windows the library runs in the program. On Linux it runs in Wine through `lbcomhost.exe`: register it there
(`wine regsvr32 RC6.dll`, with `cairo_sqlite.dll` and `DirectCOM.dll` next to it), and put the VB6 runtime
`msvbvm60.dll` into the prefix's `system32` if the prefix does not have it.

### Type library information (TLI)

`CreateObject("TLI.TLIApplication")` (and `TLI.TLIApplication` of a reference to `TLBINF32.DLL`) is the
runtime's own for the objects of the program, so test runners such as SimplyVBUnit can list the members of a
class and call them by name:

```vb
Dim oTli As Object, oMember As Object
Set oTli = CreateObject("TLI.TLIApplication")
For Each oMember In oTli.InterfaceInfoFromObject(oTests).Members
    If oMember.Name Like "Test*" Then oTli.InvokeHookSub oTests, oMember.Name, INVOKE_FUNC
Next
```

For the objects of other COM libraries the real `TLBINF32.DLL` is used (on Linux through Wine).

### Positions in whole twips

VB6 keeps the `Left`, `Top`, `Width` and `Height` of a control in whole twips, rounded half to even, whatever
the `ScaleMode` of its container; so does LinBASIC Studio. Millimeters and centimeters use VB6's own
56.692857 twips per millimeter, and a user scale goes through pixels in `Single` as VB6 does:

```vb
Command1.Left = 100.5: Command1.Top = 101.5
Debug.Print Command1.Left, Command1.Top          ' 100   102

Picture1.ScaleMode = vbPixels                     ' 15 twips a pixel
Command2.Left = 10.4                              ' 156 twips
Debug.Print Command2.Left                         ' 10,4
Command2.Width = 60.6                             ' 909 twips
Debug.Print Command2.Width                        ' 60,6

Picture1.ScaleMode = vbMillimeters
Command2.Left = 3.33                              ' 189 twips
Debug.Print Command2.Left                         ' 3,333753 (as VB6)
```

A control is placed at the nearest pixel (a PictureBox 4000 twips wide is 267 pixels, 263 inside its border),
as VB6 places it.

### Other DLLs next to the program

A `Declare` of a DLL that is not part of Windows looks for it in the program's folder (`App.Path`) first, as
Windows does. On Linux the same `Declare` loads a shared library of the same name: `Lib "yoga"` is `yoga.dll`
on Windows and `libyoga.so` on Linux, so a project like VbYoga's FlexContainer only needs the library built
for each system and put next to the program.

### The screen and the input of the desktop

Programs that read the whole screen and move the pointer of the desktop (wqweto's VbVncServer, a VNC server written
in VB6) do it on Linux too. `CreateDC` of the display, `GetDC(0)` and `BitBlt` from them give the pixels of the
screen: on X11 through XShm (the cursor's shape: XFixes), on Wayland through the desktop's portals - the
ScreenCast portal gives a PipeWire stream of the monitor, which the desktop asks the user for once (the portal's
restore token is kept in `~/.config/linbasic-studio/portal/<program>.token`; until the user answers, the picture is
black). `SetCursorPos`, `mouse_event`, `keybd_event` and `SendInput` (also `KEYEVENTF_UNICODE`, typed with the
right Shift) move the pointer and press the keys of the desktop: XTEST on X11, the RemoteDesktop portal on Wayland
(`NotifyPointerMotionAbsolute`, `NotifyPointerButton`, `NotifyPointerAxisDiscrete`, `NotifyKeyboardKeysym`).
`GetCursorInfo`, `EnumDisplayDevices`, `EnumDisplaySettings`, `MapVirtualKey` (a US keyboard) answer for that
screen. libX11 / libXext / libXfixes / libXtst and libdbus-1 / libpipewire-0.3 are opened when needed (a program
needs none of them otherwise). DXGI Desktop Duplication is not there (see [What does not work](#what-does-not-work)):
VbVncServer then uses its GDI path, as on Windows 7. The VNC client of the test (`tools/p59/rfbclient.py` of the
environment: VNC authentication, Raw, CopyRect, Zlib, Tight JPEG) sees the screen, moves the pointer, clicks and
types on X11 (Xvfb) and through a stand-in of the portals with a PipeWire stream (`LBVC_PORTAL=1` uses the portals on
another platform of Qt than Wayland, for such a test).

On Windows these are Windows' own: the real screen DC, `BitBlt` from it into a DIB section, the real pointer
(`SetCursorPos`, `GetCursorPos`, `mouse_event`) and `SendInput` (64-bit Windows: VB6's 28-byte `INPUT`s converted to
the 40-byte ones of 64-bit user32, and the bits of a DIB section of a DC of Windows a number the program can read).

### What does not work

* **DXGI Desktop Duplication** (`IDXGIOutput1.DuplicateOutput`, Windows 8 and later: VbVncServer's screen
  capture) gives `DXGI_ERROR_UNSUPPORTED` on Linux (DXVK has none) and in Wine; Windows 7 has no `IDXGIOutput1`.
  VbVncServer then takes the screen through GDI, which works on Linux (see
  [The screen and the input of the desktop](#the-screen-and-the-input-of-the-desktop)).
  A Windows program of Direct3D 11 run in Wine fails to make swap chains with multisampling (`0x8876086A`: Wine
  has none); the Linux program has them (see [Direct3D 11](#direct3d-11)).
* **Cryptography:** the hardware providers of Windows (smart cards), the certificate stores of the
  registry of other programs and the user interface of `cryptui` are not there on Linux. `CertGetCertificateChain`
  does not download missing certificates or revocation lists; it looks for the issuers in the additional store, the
  certificate's own store, CA and the roots of the system (`/etc/ssl/certs`), a trusted root first, as Windows does.
* **Thunks** other than the ones listed above do nothing on Linux: a program that needs them for its work
  (not only for subclassing) runs on Windows.
* Reading the internal tables of a VB6 executable (VbPeg's runner) or the VB6 IDE's `VBE` object (Xbrz's
  test) cannot work in a program that VB6 did not compile.

## Your own C and assembler code (object files)

`Declare` calls code written in C or assembler in two ways:

* **A DLL** (Windows) or a shared object `.so` (Linux), as in VB6: `Lib "mycode.dll"`. The DLL is given
  with the program.
* **An object file linked into the program** (an extension of LinBASIC Studio): `Lib` names the object
  file or the static library, and File → Make puts its code inside the `.exe`. Nothing is given with the
  program.

| System | Files | Made by |
|---|---|---|
| Windows 32-bit and 64-bit | `.obj`, `.lib` (Microsoft COFF) | Pelles C, POASM, Visual C++, MASM, mingw-w64, NASM (`-f win32` / `-f win64`) |
| Linux (x86-64) | `.o`, `.a` (ELF) | gcc, clang, NASM (`-f elf64`) |

TinyCC, which builds the programs in the Windows IDE and in the AppImage, reads only ELF objects.
LinBASIC Studio converts the COFF objects for it when the program is made. mingw-w64 links them as
they are.

* [A first example in C](#a-first-example-in-c)
* [Assembler](#assembler)
* [Building the object files](#building-the-object-files)
* [Calling conventions and names](#calling-conventions-and-names)
* [Arguments and results](#arguments-and-results)
* [What an object file can call](#what-an-object-file-can-call)
* [When it does not link](#when-it-does-not-link)

### A first example in C

`mycode.c`:

```c
#include <string.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#define API __stdcall               /* what Declare calls by default */
#else
#define API
#endif

typedef struct { int left, top, right, bottom; } RECTL_;   /* Type RECTL: four Longs */

int API AddS(int a, int b) { return a + b; }

int AddC(int a, int b) { return a + b; }                     /* a C procedure: Declare ... CDecl */

double API Average(const double *v, int n)                   /* v(0) ByRef: the first element of the array */
{
    double s = 0;
    int i;
    for (i = 0; i < n; i++) s += v[i];
    return n ? s / n : 0;
}

void API Upper(char *s)                                      /* ByVal As String: the procedure may change it */
{
    for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32;
}

int API Area(const RECTL_ *r) { return (r->right - r->left) * (r->bottom - r->top); }

long long API AddTax(long long price, int percent)           /* Currency: the number x 10000 */
{
    return price + price * percent / 100;
}

#ifdef _WIN32
BSTR API Hello(const char *name)                             /* As String: a BSTR of ANSI bytes */
{
    char buf[100];
    sprintf(buf, "Hello, %s!", name);
    CharUpperA(buf + 7);                                     /* user32 */
    return SysAllocStringByteLen(buf, (UINT)strlen(buf));    /* oleaut32 */
}
#else
const char *Hello(const char *name)                          /* Linux: a C string */
{
    static char buf[100];
    char *p;
    snprintf(buf, sizeof buf, "Hello, %s!", name);
    for (p = buf + 7; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
    return buf;
}
#endif
```

`Module1.bas`:

```vb
Option Explicit

Private Type RECTL
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function AddS Lib "mycode.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function AddC CDecl Lib "mycode.obj" (ByVal a As Long, ByVal b As Long) As Long
Private Declare Function Average Lib "mycode.obj" (v As Double, ByVal n As Long) As Double
Private Declare Sub Upper Lib "mycode.obj" (ByVal s As String)
Private Declare Function Area Lib "mycode.obj" (r As RECTL) As Long
Private Declare Function AddTax Lib "mycode.obj" (ByVal price As Currency, ByVal percent As Long) As Currency
Private Declare Function Hello Lib "mycode.obj" (ByVal name As String) As String
Private Declare Function Triple Lib "triple.obj" (ByVal n As Long) As Long

Sub Main()
    Dim v(2) As Double, s As String, r As RECTL
    Debug.Print AddS(2, 3)                    ' 5
    Debug.Print AddC(40, 2)                   ' 42
    v(0) = 1: v(1) = 2: v(2) = 6
    Debug.Print Average(v(0), 3)              ' 3
    s = "abc"
    Upper s
    Debug.Print s                             ' ABC
    r.Right = 4: r.Bottom = 3
    Debug.Print Area(r)                       ' 12
    Debug.Print AddTax(19.99@, 24)            ' 24.7876
    Debug.Print Hello("world")                ' Hello, WORLD!
    Debug.Print Triple(14)                    ' 42 (in assembler, below)
End Sub
```

The project keeps one object file for each system it is made for, in a folder named after the target,
next to the file that `Lib` names:

```
MyProject/
    MyProject.vbp
    Module1.bas
    mycode.c
    triple32.asm, triple64.asm
    win32/mycode.obj    win32/triple.obj     (File → Make, Windows 32-bit)
    win64/mycode.obj    win64/triple.obj     (File → Make, Windows 64-bit)
    linux/mycode.o      linux/triple.o       (File → Make, Linux; F5)
```

* The path in `Lib` is relative to the folder of the project. A full path works too.
* The folder of the target is looked in first (`win32\`, `win64\` or `linux/`), then the folder of the
  file itself.
* `Lib "mycode.obj"` finds `mycode.o` for a Linux program, and `Lib "mycode.o"` finds `mycode.obj` for a
  Windows one, so one `Declare` serves every system. `.lib` and `.a` are matched the same way.
* F5 in the IDE runs the program as a program of the system the IDE runs on, so it uses the object
  file of that system.

This example is the test `tests/link/t_readme` of the source, and every combination is checked:
Linux with gcc and TinyCC, and Windows 32-bit and 64-bit with mingw-w64 and TinyCC.

### Data in object files

`AddressOf` of a `Declare` of an object file gives the address of its symbol, as `EXTERN` of MASM and POASM
does: a procedure, or a block of data (a file made into an object by bin2coff or `objcopy -I binary`). This is
LinBASIC Studio's own; VB6 takes `AddressOf` only of a procedure of a standard module. Declare the symbol as a
`CDecl` Sub without arguments (or give its name with `Alias`):

```vb
Private Declare Sub pString CDecl Lib "Text.obj" ()          ' bin2coff Text.txt Text.obj pString
Private Declare Function lstrcpynA Lib "kernel32" (ByVal lpString1 As String, _
    ByVal lpString2 As Long, ByVal iMaxLength As Long) As Long

Dim p As Long, s As String
p = AddressOf pString                                         ' the first byte of the data
s = String$(1024, vbNullChar)
lstrcpynA s, p, 1023                                          ' a C string into a String
s = Left$(s, InStr(s, vbNullChar) - 1)                       ' "This is a test."
```

* The address is a number of 32 bits, as `VarPtr` gives (see [Windows API](#windows-api)): on 64-bit
  Windows and on Linux the runtime turns it, and `p + n` inside the block, into the real address when a
  `Declare` gets it (`CopyMemory`, `lstrcpynA` …).
* An object file of data alone (no code, nothing to relocate) is the same on every system: an x86 one links
  into Windows 64-bit and Linux programs too, and an x64 one into 32-bit ones; its names are made those of
  the system (`_pString` of x86 is `pString` of x64 and Linux). An object with code needs the object of
  its system (`win32\`, `win64\`, `linux/`), as above.
* On Linux, `objcopy -I binary -O elf64-x86-64 --redefine-sym _binary_Text_txt_start=pString Text.txt Text.o`
  makes the object of a file with the name the `Declare` above uses (`Lib "Text.obj"` finds `Text.o`).
* The address is the program's own: on 64-bit systems it is a number the runtime knows, which it turns into the
  real address when it goes to a `Declare` as `ByVal ... As Long` (or `LongPtr`, a `Long` here), and as
  `ByVal ... As LongLong` when the name of the parameter says it is a pointer, in the naming of the Windows API:
  `lp…` (`lpString2`, `lpBuffer`), `p` and a capital (`pData`, `pvSrc`, `pszText`), or a name with `Ptr` or `Addr`
  in it (`SrcPtr`, `lpAddress`). A `LongLong` of another name (`liDistanceToMove`, `qwSize`, `Offset`) is a
  number and the procedure gets it as it is, so file offsets and sizes are never taken for addresses:

  ```vb
  Private Declare PtrSafe Function lstrcpynA Lib "kernel32" (ByVal lpString1 As String, _
      ByVal lpString2 As LongLong, ByVal iMaxLength As Long) As Long

  Dim pStr As LongLong, s As String
  pStr = AddressOf pString                                  ' the number of the runtime, in a LongLong
  s = String$(1024, vbNullChar)
  lstrcpynA s, pStr, 1023                                   ' "This is a test." on 64-bit Windows and Linux
  lstrcpynA s, pStr + 5, 1023                               ' "is a test."
  ```

  On 32-bit Windows a pointer of the API is a `Long` (or `LongPtr`): a `LongLong` is 8 bytes on the stack, where
  the procedure takes 4.

This is the test `tests/link/t_extern` (Erol-2022's `Text.obj` of the issue), and `tests/link/t_llptr` for the
addresses in a `LongLong`.

### Assembler

NASM, 32-bit Windows (`triple32.asm`). A `__stdcall` procedure is named `_Name@bytes` and removes its
own arguments:

```nasm
section .text
global _Triple@4                ; __stdcall, 4 bytes of arguments
_Triple@4:
    mov eax, [esp+4]            ; n
    lea eax, [eax+eax*2]        ; n * 3, the result in EAX
    ret 4
```

NASM, 64-bit Windows and Linux (`triple64.asm`). On 64-bit there is one calling convention and no
decoration. The first arguments come in registers:

```nasm
section .text
global Triple
Triple:
%ifdef LINUX
    lea eax, [rdi+rdi*2]        ; System V: the first argument in RDI
%else
    lea eax, [rcx+rcx*2]        ; Windows x64: the first argument in RCX
%endif
    ret
```

POASM or MASM, 32-bit. With `.model flat, stdcall` the assembler names the procedure `_Triple@4`
and writes `ret 4` itself:

```asm
.386
.model flat, stdcall
.code
Triple proc n:DWORD
    mov eax, n
    lea eax, [eax+eax*2]
    ret
Triple endp
end
```

### Building the object files

| Compiler | 32-bit Windows (`win32\`) | 64-bit Windows (`win64\`) |
|---|---|---|
| Pelles C | `pocc /Ze /Tx86-coff mycode.c` | `pocc /Ze /Tamd64-coff mycode.c` |
| Visual C++ | `cl /c /O2 /GS- mycode.c` (x86 Native Tools prompt) | the same in the x64 Native Tools prompt |
| mingw-w64 | `i686-w64-mingw32-gcc -c -O2 -fno-asynchronous-unwind-tables -D__USE_MINGW_ANSI_STDIO=0 mycode.c -o win32/mycode.obj` | `x86_64-w64-mingw32-gcc` with the same options `-o win64/mycode.obj` |
| NASM | `nasm -f win32 triple32.asm -o win32/triple.obj` | `nasm -f win64 triple64.asm -o win64/triple.obj` |
| POASM | `poasm triple.asm` | `poasm /AAMD64 file.asm` (a 64-bit source) |
| MASM | `ml /c /coff triple.asm` | `ml64 /c file.asm` (a 64-bit source) |

For Linux: `gcc -c -O2 -fPIC mycode.c -o linux/mycode.o` and
`nasm -f elf64 -DLINUX triple64.asm -o linux/triple.o`. A static library is made with `ar rcs` (Linux),
`polib`, `lib` or `ar` (Windows) and given to `Lib` the same way.

* **Visual C++:** `/GS-` leaves out the security checks of the stack, because they call the C library of
  Visual C++. Without it the procedures need `__security_check_cookie`.
* **mingw-w64:** `-D__USE_MINGW_ANSI_STDIO=0` makes `printf` and its relatives call the ones of
  `msvcrt.dll`. Without it they call mingw's own, which TinyCC does not have.
  `-fno-asynchronous-unwind-tables` leaves out the unwind tables, which are not needed.

### Calling conventions and names

* `Declare` calls a procedure as `__stdcall`, as VB6 does. That is the convention of the Windows API,
  and of a procedure written as `int __stdcall F(...)` in C or `PROC STDCALL` in assembler.
* `CDecl` before `Lib` calls a C (`__cdecl`) procedure: one written without `__stdcall`, or `PROC C`
  in assembler. It works for a procedure in a DLL too (`msvcrt.dll`, a DLL of C).
  VB6 accepts the word `CDecl`, but calls the procedure as `__stdcall` anyway, which unbalances the
  stack.
* On 64-bit Windows and on Linux there is only one calling convention, so `CDecl` changes nothing there.

```vb
Private Declare Function strlen CDecl Lib "msvcrt.dll" (ByVal s As String) As Long   ' Windows
```

**Variadic C procedures** (`printf(const char *fmt, ...)`, `wsprintf`) are declared with a last parameter
`ByVal ParamArray Args() As Any` and `CDecl`, as in twinBASIC (`ByVal ParamArray Args As Any()` is the same).
VB6 has no way to declare them.

```vb
Private Declare Function wsprintf CDecl Lib "user32" Alias "wsprintfA" _
    (ByVal lpOut As String, ByVal lpFmt As String, ByVal ParamArray Args() As Any) As Long
Private Declare Function printf CDecl Lib "msvcrt.dll" (ByVal fmt As String, ByVal ParamArray Args() As Any) As Long
' Linux: Private Declare Function printf CDecl Lib "libc.so.6" (ByVal fmt As String, ByVal ParamArray Args() As Any) As Long

Sub Main()
    Dim b As String, n As Long
    b = String$(1024, 0)
    n = wsprintf(b, "%s has %d items (%#x)", "The list", 12, 255)
    Debug.Print Left$(b, n)                 ' The list has 12 items (0xff)
    printf "%d + %.2f = %.2f" & vbLf, 2, 0.5, 2.5   ' a console program (see Console programs)
End Sub
```

* Each argument goes as its own type, with the promotions of C: `Byte`, `Integer`, `Long` and `Boolean` as an
  `int`; `Single`, `Double` and `Date` as a `double`; `LongLong` and `Currency` as 8 bytes (a `Currency` is the
  number × 10000); a `String` as the address of its ANSI copy, as for a `ByVal String` of a `Declare`, or of the
  String itself (Unicode, UTF-16) when the name of the procedure ends in `W` (`wsprintfW`); a `Variant` as
  what it holds. `StrPtr`, `VarPtr` and `ObjPtr` are numbers (addresses). A `Type`, an array or an object cannot
  be passed (the compiler says so).
* The calls follow the convention of each system: on 32-bit Windows the caller takes the arguments off the stack;
  on 64-bit Windows a `Double` of `...` goes in its XMM register and in its integer register both; on Linux the
  number of XMM registers goes in AL. A `Declare` may have 16 arguments in all.
* `ByRef ParamArray Args() As Any` gives the arguments to a procedure that takes a `va_list`
  (`vsprintf(char *, const char *, va_list)`, `wvsprintfA`), built in the layout of the system.
* On Linux, `wsprintfA` and `wsprintfW` of `user32` are LinBASIC Studio's own, with the formats of Windows
  (`%c %C %d %i %u %x %X %s %S`, `h`, `l`, `I64`, the flags `-`, `#`, `0`, width and precision; no floating
  point; 1024 characters at most). On Windows they are those of Windows.
* A procedure of an object file can be variadic too (`Lib "mycode.obj"`, see above).

**The names in an object file.** The compiler of the procedure decorates its name on 32-bit Windows,
and LinBASIC Studio makes the same name from the `Declare`:

| The procedure | `Declare` | The name in the object file (32-bit) |
|---|---|---|
| `int __stdcall AddS(int a, int b)` | `Declare Function AddS Lib "mycode.obj" (ByVal a As Long, ByVal b As Long) As Long` | `_AddS@8` (the bytes of the arguments) |
| `int AddC(int a, int b)` | `Declare Function AddC CDecl Lib "mycode.obj" (...)` | `_AddC` |
| any | `... Alias "_AddS@8" ...` | `_AddS@8`, as it is written |

* The bytes of the arguments count 8 for a `ByVal Double`, `Currency` or `Date`, 16 for a `ByVal Variant`,
  and 4 for everything else (a `ByRef` argument is an address).
* `Alias "Name"` names a procedure of another name. An `Alias` with `@`, or one that starts with `_`, is
  used exactly as written.
* On 64-bit Windows and on Linux the names are not decorated: `AddS` is `AddS`.
* C++ names (`?AddS@@YGHHH@Z`) cannot be used. Write the procedures as `extern "C"`.

### Arguments and results

They are passed as VB6 passes them to a DLL:

| VB | C | Note |
|---|---|---|
| `ByVal x As Long` | `int x` (`long` on Windows) | |
| `ByVal x As Integer` | `short x` | |
| `ByVal x As Byte` | `unsigned char x` | |
| `ByVal x As Boolean` | `short x` | True is -1 |
| `ByVal x As Single` | `float x` | |
| `ByVal x As Double`, `Date` | `double x` | a Date is VB's day number |
| `ByVal x As Currency` | `long long x` | the number × 10000 |
| `ByVal s As String` | `char *s` | ANSI; the procedure may change the characters, not the length |
| `x As Long` (ByRef) | `int *x` | every `ByRef` argument is an address |
| `a(0) As Double` (ByRef) | `double *a` | the first element of an array, and the others after it |
| `r As MyType` (ByRef) | `struct MyType *r` | VB6's layout: each field at a multiple of its size, up to 4 |

Results can be `Long`, `Integer`, `Byte`, `Boolean`, `Single`, `Double`, `Currency`, `Date` and
`String`. A `Single` or `Double` comes back in the register of the floating-point unit (x86) or XMM0
(x64), and a `Currency` in EDX:EAX on 32-bit. A result `As String` is a BSTR of ANSI bytes on Windows
(`SysAllocStringByteLen`), as VB6 expects, and LinBASIC Studio frees it. On Linux it is a C string,
which is copied and not freed.

### What an object file can call

* **The C library of Windows** (`msvcrt.dll`: `sprintf`, `strlen`, `malloc`, `memcpy` …) and of Linux (glibc).
* **The DLLs of Windows:** kernel32, user32, gdi32, advapi32, shell32, ole32, oleaut32, comctl32,
  comdlg32, shlwapi, version, winmm, winspool, wininet, msimg32 and ws2_32 are linked when the program
  has object files. Only the procedures it calls are imported.
* **Another DLL, through its import library** (the `.lib` of the DLL, as Visual C++, Pelles C's POLIB,
  llvm-dlltool or mingw-w64's dlltool make it): name the import library in a `Declare`, for example
  `Private Declare Function Foo Lib "foo.lib" (ByVal a As Long) As Long`. The object files can then call
  every procedure of the DLL, and the `Declare` calls `Foo` in it. The DLL goes with the program, next to
  the `.exe`, as for `Lib "foo.dll"`. Procedures exported by ordinal only, variables of the DLL (`DATA`)
  and libraries that hold object files and imports together work too.
* **Another DLL, without an import library:** call it from VB with its own `Declare … Lib "foo.dll"`, or
  load it in the C code with `LoadLibrary` and `GetProcAddress`.

On 32-bit Windows an object file calls a procedure of a DLL by the name Microsoft's tools give it:
`_MessageBoxA@16` (the `invoke MessageBox` of POASM or MASM, or a C call), or the pointer
`__imp__MessageBoxA@16` of `__declspec(dllimport)`. LinBASIC Studio finds it in the DLL under the name
the DLL exports (`MessageBoxA`), as the import libraries of Windows do (issue #12). The tests
`tests/link/t_import` (an import library of Microsoft's form) and `tests/link/t_importg` (of dlltool) show
each case, in assembler, for 32-bit and 64-bit Windows.

It cannot use the C library of another compiler, which is not linked in: Pelles C's `crt.lib` and the
`libcmt.lib` of Visual C++ are not available. Neither are the helpers that a compiler takes from its
own library for some operations, for example `__chkstk` for a large array on the stack, or 64-bit
division on 32-bit with some compilers. Such code can be given as a DLL instead.

### When it does not link

File → Make stops with one of these messages in the Output window:

* `the object file a Declare names is not found`: the file is not in the folder of the project or in
  its `win32\`, `win64\` or `linux/` folder.
* `an object of x86, the program is win64` (or of x64 for win32): the object file was made for the other
  Windows. Put each build in the folder of its target.
* `an object file of Windows; for a Linux program put an ELF object … next to it`: there is no `.o` for Linux.
* `a 32-bit object; a Linux program of LinBASIC Studio is 64-bit`: build the object with `-m64` (the default
  of gcc on x86-64).
* `an import library of x86, the program is win64` (or of x64 for win32): the import library was made
  for the other Windows. Put each in the folder of its target, as the object files.
* `an object file of a Declare calls a procedure that is not found`: the object calls a procedure of a
  library that is not linked (see above), or the `Declare` and the procedure have different calling
  conventions (`CDecl`) or numbers of arguments. The procedure that is missing is named above the
  message.

## COM and OLE

A VB6 program can use the COM objects and ActiveX controls installed on the computer, as in VB6.
LinBASIC Studio uses them on Windows directly, and on Linux through [Wine](https://www.winehq.org/).

* [References and type libraries](#references-and-type-libraries)
* [Late binding: CreateObject](#late-binding-createobject)
* [Early binding: New and typed variables](#early-binding-new-and-typed-variables)
* [GetObject, and objects on another computer](#getobject-and-objects-on-another-computer)
* [Components from folders, and plug-ins](#components-from-folders-and-plug-ins)
* [Events of COM objects](#events-of-com-objects)
* [Implements: objects of the program called by COM](#implements-objects-of-the-program-called-by-com)
* [Errors](#errors)
* [ActiveX controls of other .ocx files](#activex-controls-of-other-ocx-files)
* [The OLE container control](#the-ole-container-control)
* [COM servers: ActiveX DLL, EXE and OCX](#com-servers-activex-dll-exe-and-ocx)
* [MTS and COM+](#mts-and-com)
* [Message Queuing (MSMQ)](#message-queuing-msmq)
* [What LinBASIC Studio has itself](#what-linbasic-studio-has-itself)
* [COM on Linux: Wine](#com-on-linux-wine)
* [What is not supported](#what-is-not-supported)

### References and type libraries

**Project → References** lists the type libraries that can be referenced:

* the type libraries in the registry (on Linux, the registry of the Wine prefix)
* the type libraries in the folders of **Tools → Options → Environment** (for all projects), or of
  the project (**References → Folders…**)
* any `.tlb`, `.olb`, `.dll`, `.exe` or `.ocx` file you browse to (**Browse…**)

A checked reference is saved in the `.vbp` as VB6 saves it, so the project opens in VB6 too. A reference with a
relative path (`..\libs\my.tlb`) is found from the folder of the project, as in VB6:

```
Reference=*\G{F5078F18-C551-11D3-89B9-0000F81FE221}#3.0#0#C:\Windows\System32\msxml3.dll#Microsoft XML, v3.0
```

LinBASIC Studio reads the type libraries itself, in both formats (MSFT and the older SLTG). A
reference that is not found shows as `MISSING:`, as in VB6. The Object Browser (F2) and IntelliSense
show the classes, members, constants and Enums of every referenced type library. The program can use:

* their constants and Enums, also qualified with the name of the library
* their records as `Type`
* the functions of their modules as `Declare` (the DLL entries of a type library, such as those of
  a `WinApi.tlb`)
* their interfaces with `Implements`
* the members of their interfaces that only a `Declare` could pass (records, `void *` as `As Any`, BSTRs and
  objects the member fills, an `[out, retval]` record): VB6 calls them through the vtable, and so does
  LinBASIC Studio on Windows
* the types one type library takes from another (a record of `Win32API.tlb` in `BaseEx.tlb`), when that
  library is next to it or in the folders of the references

```vb
' with a reference to Microsoft XML, v3.0
Debug.Print MSXML2.NODE_ELEMENT               ' 1, a constant of the type library
Dim n As MSXML2.IXMLDOMNode                   ' an interface as a type
```

### Late binding: CreateObject

`CreateObject` makes an object from its ProgID. A variable `As Object` (or a `Variant`) calls it by name,
without a reference, as in VB6:

```vb
Dim re As Object, m As Object
Set re = CreateObject("VBScript.RegExp")
re.Pattern = "(\d+)-(\d+)"
re.Global = True
For Each m In re.Execute("a 12-34 b 5-6")          ' For Each over a collection of COM
    Debug.Print m.Value, m.SubMatches(0)           ' 12-34  12 / 5-6  5
Next
Debug.Print re.Replace("a 12-34 b 5-6", "$2:$1")   ' a 34:12 b 6:5

Dim x As Object
Set x = CreateObject("MSXML2.DOMDocument")
x.async = False
x.loadXML "<a><b k='1'>hi</b><b k='2'>yo</b></a>"
Debug.Print x.selectSingleNode("//b[@k='2']").Text ' yo
```

* The default member (`m.SubMatches(0)` is `m.SubMatches.Item(0)`), `ByRef` arguments, optional
  arguments, arrays (a `Byte()` from `nodeTypedValue`) and named arguments work as in VB6:

```vb
doc.PrintOut Background:=False, Copies:=2
```

* `CallByName` works on COM objects too.

### Early binding: New and typed variables

With a reference, the classes of a type library are types: `Dim d As Lib.Class`, `New Lib.Class`,
and `Dim d As New Lib.Class`. The calls go through the vtable of the interface, as in VB6, and
IntelliSense lists the members.

```vb
' with a reference to Microsoft XML, v3.0
Dim d As MSXML2.DOMDocument, n As MSXML2.IXMLDOMNode
Set d = New MSXML2.DOMDocument
d.async = False
If d.loadXML("<r k='5'>1</r>") Then
    Set n = d.documentElement
    Debug.Print n.nodeName, n.Attributes(0).nodeValue   ' r  5
End If

Dim a As New MSXML2.DOMDocument          ' made when it is first used
Debug.Print a.loadXML("<q/>")            ' True
```

`TypeOf x Is Lib.Interface` asks the object for the interface (`QueryInterface`). `TypeOf Nothing Is …`
is error 91, as in VB6:

```vb
If TypeOf n Is MSXML2.IXMLDOMElement Then Debug.Print "an element"
```

### GetObject, and objects on another computer

```vb
Dim xl As Object
Set xl = GetObject(, "Excel.Application")        ' Excel that is running (error 429 if it is not)
Set xl = GetObject("C:\Data\Book1.xls")          ' the object of a file: Excel opens it (error 432 if none)
Set xl = GetObject("", "Excel.Application")      ' a new one, as CreateObject

Set xl = CreateObject("Excel.Application", "SERVER1")   ' Excel on the computer SERVER1, through DCOM (Windows)
```

### Components from folders, and plug-ins

`CreateObject`, `New Lib.Class` and `Controls.Add` look for a class in this order: the runtime's own classes, the
components compiled into the program, the components in the program's **folders of components**, then the registry
(Windows). The folders are the program's own folder, then `bin` and `plugins` in it; a file `<program>.components`
next to the program (`MyApp.components` for `MyApp.exe` or `MyApp`) lists them instead, in order:

```ini
; the folders of components of MyApp: relative to the program's folder, or absolute
path=libs\v2.1
path=libs\v2.0
order=files          ; files (the default when this file is there): the folders before the registry; registry: after it
trace=probe.log      ; which file each class comes from (1: on the standard error)
```

Without the file the registry comes first, as in VB6, and the folders are asked only for a class it does not have (or
whose file is missing). The program can set them too - LinBASIC Studio's own object, so code that runs in VB6 as well
should leave it out there:

```vb
Dim lc As Object
Set lc = CreateObject("LinBASIC.Components")
lc.Path = "libs\v2.1;libs\v2.0"         ' the folders, in order ("" none)
lc.AddPath "C:\Shared\Components", True  ' one more, first (True) or last
lc.RegistryFirst = False                  ' the folders before the registry
Debug.Print lc.Find("Billing.Invoice")    ' the file the class comes from, "" if none
```

* **Windows** (32 and 64 bits): the components are DLL / OCX files - made by VB6 or by LinBASIC Studio - with their
  type library inside (as VB6 makes them). Its creatable classes and controls are `Library.Class`; the file is loaded
  when one of them is first made and `DllGetClassObject` makes it, with no registration. A class works late bound,
  through an interface it implements (a type library the program references), with `New Lib.Class` (by its CLSID:
  binary compatible versions keep it) and in `Controls.Add`. A 32-bit program loads 32-bit files, a 64-bit one 64-bit
  files.
* **Linux**: the components are plug-ins of LinBASIC Studio. `lbvc --plugin MyLib.vbp` makes `MyLib.so` of an ActiveX
  DLL or control project (and of the components it uses); a program made with `lbvc --plugin-host` - or with
  `[LinBASIC] PluginHost=1` in its .vbp, Project Properties > Make > *Loads plug-ins* - loads `MyLib.so` from its
  folders the first time a class `MyLib.Class` (or a user control `MyLib.Ctl` of `Controls.Add`) is asked for. The
  program's runtime (its forms and data too) serves the plug-in, so a program that loads plug-ins with forms or user
  controls has forms itself. Interfaces work across them: the program and the plug-in each have the interface
  project (a component they reference), and a call through `As IfaceLib.IFace` reaches the plug-in's implementation.
  In a plug-in `App.Path` is its own folder and `App.EXEName` its name, as in a VB6 DLL. Project Properties > Make >
  *Make also builds a plug-in* makes `<Project>.so` at every Make of the component.

### Events of COM objects

`WithEvents` takes the events of an object of a type library, in a form or a class module. The events
come when the object fires them, also later, while the program waits in `DoEvents` or in its forms:

```vb
' Form1, with a reference to Microsoft XML, v3.0
Private WithEvents doc As MSXML2.DOMDocument

Private Sub Command1_Click()
    Set doc = New MSXML2.DOMDocument
    doc.async = True
    doc.Load App.Path & "\data.xml"
End Sub

Private Sub doc_onreadystatechange()
    If doc.readyState = 4 Then MsgBox doc.documentElement.nodeName
End Sub
```

```vb
' a class module, with a reference to Microsoft Script Control 1.0
Private WithEvents sc As MSScriptControl.ScriptControl

Private Sub sc_Error()
    Debug.Print "script error: "; sc.Error.Description; " (line"; sc.Error.Line; ")"
End Sub
```

(Wine's own MSXML and Script Control fire neither of these events. With the libraries of Windows
installed in the Wine prefix, they come on Linux too.)

### Implements: objects of the program called by COM

A class of the program can implement an interface of a type library, and be given to a COM object that
calls it back: a SAX handler of MSXML, an object given to the Script Control, a sink of events. Every
member of the interface must be there, as in VB6.

```vb
' class module Handler, with a reference to Microsoft XML, v3.0
Implements IVBSAXContentHandler
Public Log As String

Private Sub IVBSAXContentHandler_startElement(strNamespaceURI As String, strLocalName As String, _
        strQName As String, ByVal oAttributes As MSXML2.IVBSAXAttributes)
    Log = Log & "<" & strLocalName & ">"
End Sub

Private Sub IVBSAXContentHandler_characters(strChars As String)
    Log = Log & strChars
End Sub

' ... and the other members of IVBSAXContentHandler: documentLocator, startDocument, endDocument,
' startPrefixMapping, endPrefixMapping, endElement, ignorableWhitespace, processingInstruction,
' skippedEntity (they may be empty)
```

```vb
Dim r As New MSXML2.SAXXMLReader, h As New Handler
Set r.contentHandler = h
r.parse "<a><b>hi</b></a>"
Debug.Print h.Log                        ' <a><b>hi
```

An object of the program can also be called by its members, without `Implements`. The Script Control
gets it with `AddObject`, and the script calls it:

```vb
' class module Host:  Public Name As String
'                     Public Function Hello(ByVal s As String) As String: Hello = "hello " & s: End Function
Dim sc As Object, h As New Host
Set sc = CreateObject("MSScriptControl.ScriptControl")
sc.Language = "VBScript"
sc.AddObject "host", h
sc.ExecuteStatement "host.Name = ""from the script"""
Debug.Print h.Name                       ' from the script
Debug.Print sc.Eval("host.Hello(""world"")")   ' hello world
```

The same in JScript (on Linux and 64-bit Windows LinBASIC's own JScript engine runs it; JScript's names are
case-sensitive, the members of the program's objects are not):

```vb
sc.Language = "JScript"
sc.AddObject "host", h
sc.AddCode "function greet(who) { return host.Hello(who.toUpperCase()) + ' (' + who.length + ')'; }"
Debug.Print sc.Run("greet", "world")      ' hello WORLD (5)
Dim o As Object
Set o = sc.Eval("({ n: 2, twice: function (x) { return x * this.n; } })")
Debug.Print TypeName(o), o.twice(21)      ' JScriptTypeInfo  42
```

An interface that VB6 refuses for `Implements` gives VB6's compile error (`Bad interface for
Implements: method does not return HRESULT`, `… has out-only or LCID parameter`).

### Errors

The errors of COM objects arrive in `Err`, as in VB6: the object's own `Number`, `Source` and
`Description` (through `IErrorInfo` of an early-bound call, the `EXCEPINFO` of a late-bound one), or VB6's error
for the HRESULT.

```vb
On Error Resume Next
Dim o As Object
Set o = CreateObject("No.Such.Class")
Debug.Print Err.Number, Err.Description  ' 429  ActiveX component can't create object
Err.Clear

Set o = CreateObject("MSXML2.DOMDocument")
o.NoSuchMethod
Debug.Print Err.Number, Err.Description  ' 438  Object doesn't support this property or method
```

* An HRESULT that has no number of VB gives "Automation error" and the text of Windows for it.
* A server that has gone (a closed Internet Explorer or Excel) gives error 462, "The remote server
  machine does not exist or is unavailable".
* A late-bound call (an `Object` or `Variant`) follows VB6's rules exactly (measured with a COM object that fails in
  every way a server can, on Windows 7):
  * VB6 looks only at the `EXCEPINFO` of `DISP_E_EXCEPTION` - not at `IErrorInfo`, and it does not call a deferred
    fill-in (`pfnDeferredFillIn`): such an error, or one with neither `scode` nor `wCode`, is 440 "Automation error".
  * With a description (even an empty one) the number is the server's as it is (`&H800A…`: its low word) with its
    description and source; without one the number is VB6's for the code (`DISP_E_UNKNOWNNAME` and
    `DISP_E_MEMBERNOTFOUND` 438, `DISP_E_TYPEMISMATCH` 13, `DISP_E_PARAMNOTOPTIONAL` 449, `DISP_E_BADPARAMCOUNT` 450,
    `DISP_E_OVERFLOW` 6, `DISP_E_DIVBYZERO` 11, `DISP_E_BADINDEX` 9, `E_OUTOFMEMORY` 7, `E_INVALIDARG` 5,
    `E_ACCESSDENIED` 70, `E_NOTIMPL` 445, `E_ABORT` 287, `REGDB_E_CLASSNOTREG` 429, the `STG_E_*` file errors ...)
    with VB's text, and the server's source if it gave one.
  * An HRESULT VB6 has no number for: "Method '~' of object '~' failed" when the type information of the object
    knows the member, else "Automation error", a line feed and the text of Windows.
  * `HelpFile` and `HelpContext` come from the `EXCEPINFO`; VB6's own context is 1000000 + the number up to 746,
    1000095 above it, 1000440 for an HRESULT.
  * `CallByName` keeps only VB6's errors for the codes it knows; any other failure is 440 "Automation error".
  * The member name goes to `GetIDsOfNames` as VB6 spells it in the whole project (its last declaration, else its
    last occurrence): a server that tells names apart by their case (JScript) finds it. LinBASIC asks for the DISPID
    at each call, as VB6 does: an object may answer a name otherwise from one call to the next (`IDispatchEx`,
    expando objects of JScript and of the DOM of Internet Explorer).
* `TypeOf x Is Lib.IFace` asks a COM object for the interface (`QueryInterface` of its IID); `TypeOf x Is Lib.Class`
  for the default interface of the coclass - as VB6 does, so a `DOMDocument` of MSXML 6.0 is also `TypeOf ... Is
  DOMDocument` of MSXML 3.0's type library (both answer `IXMLDOMDocument2`). The runtime's own MSXML answers as
  Microsoft's objects do.
* An object of the program given to a COM client has type information, as VB6's objects: its name is the class
  (`Host`, `Form1`, `TextBox`), and it knows the DISPIDs of the object (`GetIDsOfNames`); nothing else (its
  `GetTypeAttr` is `E_NOTIMPL`, as VB6's). So `TypeName(x)` of VBScript gives the class's name.

### ActiveX controls of other .ocx files

**Project → Components** lists the controls that are registered or in the folders of the
references. A checked control goes to the Toolbox, and it is drawn on the form like the built-in ones.

* **On Windows** the control itself runs inside the form (it is hosted by `AtlAxWin` of Windows). It
  keeps the properties saved in the `.frm` and `.frx`, fires its events, and has the Extender
  (`Left`, `Top`, `Visible`, `TabIndex`, `Tag` …), and it takes part in the focus and Tab order.
  `UserControl.Extender` inside the control is the control on the form, as in VB6 (a user control of a VB6
  `.ocx` that reads `Extender.Height` in its `Resize`, such as Krool's VBFlexGrid, works). A 32-bit `.ocx`
  needs a 32-bit program (`win32`); the 64-bit one cannot load it and `Controls.Add` gives error 711.
  The control is windowless when it can be, as in VB6 (the Forms 2.0 `Label`, `CommandButton`, `TextBox` …
  of `FM20.DLL`): LinBASIC Studio draws it with the colour of the form behind it and passes it the mouse and the
  keys. `LBVC_AX_WINDOWED=1` asks every control for a window of its own instead. Tab moves from the control to
  the next one in the Tab order and back, and Enter clicks a control that acts like a button. The properties are
  saved in the `.frx` in the control's own form - a property bag, a stream (`IPersistStreamInit`) or a storage
  (`IPersistStorage`, the Forms 2.0 `Frame`) - and the `.frx` of VB6 is read in all three.
  The keys go as VB6's container sends them: first to the control that has the focus (its
  `IOleInPlaceActiveObject::TranslateAccelerator`), then Alt+key to the **access keys** of the controls of the
  form - an ActiveX control's own (`IOleControl::GetControlInfo` / `OnMnemonic`: the `Accelerator` of a Forms 2.0
  `CommandButton` clicks it and gives it the focus, that of a `Label` gives the focus to the control after it in the
  Tab order) and those of the form's own controls (`&Go` of a `CommandButton`: its Click, then the focus, as VB6).
  Inside the control, `UserControl.Parent` is the form it is on (the container of its site), as in VB6
  (vbAccelerator's Drop-Down Form control subclasses `UserControl.Parent.hwnd`). Calls into the control follow its
  type library as VB6's early binding does: a constant given to a `ByRef` parameter of another type goes as a
  temporary of that type (`lvw.Columns.Add , "K", "Name", , 1500` - `Width As Single`), and the arguments given to a
  property that has none go to the default member of what it returns (`lvw.ListItems("K3")`, `.SubItems(1)`).
* **When it compiles**, lbvc refuses a member that a control of another `.ocx` does not have, with VB6's error
  "Method or data member not found", when it has the control's type library (the `.ocx` registered, or in the
  folders of the references / `LBVC_TYPELIB_PATH`): the members of its default interface and those of VB6's
  Extender - for a control that is invisible at run time (its `.frm` has no `Width` / `Height`: vbAccelerator's
  `vbalImageList`) only `Name`, `Index`, `Tag`, `Parent` and `Object`, as VB6 (`vbalImageList1.Left` is refused); the
  data members (`DataField` ...) only for a control with a bindable property. As VB6, only a control whose default
  interface is marked `nonextensible` (the controls made with VB6, vbAccelerator's...) is checked: an extensible one
  (Forms 2.0's `TextBox`) may have members its type library does not list, so `TextBox1.NoSuchMember = 1` compiles
  and is error 438 when it runs. Without the type library (a placeholder build on Linux) nothing is refused and the
  member is looked for when the program runs.
* **On Linux** a control of another `.ocx` is a box with its name, in the program and in the designer. It is not
  run, and its data in the `.frm` and `.frx` is kept as it is, byte for byte, when the form is saved. To use the
  control, build the program for Windows (File → Make, Windows 32-bit or 64-bit, or `lbvc --target win32`) and
  run it on Windows.
* **In the designer on Windows** the control draws itself. Its properties are shown in the Properties
  window, as the type library describes them, and they are saved as VB6 saves them. **Properties** on the
  control's context menu opens the control's own property pages (those of its `ISpecifyPropertyPages`, as in
  VB6's `(Custom)` property); what is changed there goes to the form. **Project → Components → Browse...** takes an
  `.ocx` that is not registered yet and registers it (its `DllRegisterServer`, as VB6 does; with User Account
  Control this can need the IDE run as administrator - when it fails the IDE says that the control could not be
  registered). On Linux the designer shows the box (`LBSTUDIO_AX_WINE=1` still draws the control through Wine,
  if Wine is installed; this is not tested).

Checked against VB6 on Windows 7 32-bit (`tests/com` `f_fm20`, `f_fm20c`, `f_vbal`, `f_wmp`, `f_media`, `f_axkeys`,
`f_x62e`): the Forms 2.0 controls `Label`, `CommandButton`, `TextBox`, `ComboBox`, `ListBox`, `CheckBox` and
`ToggleButton` of Office 2000's `FM20.DLL` (and its `Frame` in the designer, their access keys), vbAccelerator's
`vbalGrid`, `vbalImageList`, `vbalListViewCtl` (`vbaListView6.ocx`), `vbalColumnTreeView` (`vbalColumnTreeView6.ocx`),
`vbalDropDownClient` and `vbalTitleBarModifier` (`vbalDDFm6.ocx`), the Windows Media Player control (`wmp.dll`) and
the old Media Player (`msdxm.ocx`, which VB6 itself cannot load on Windows 7; a LinBASIC program hosts it); the
compile-time check of the members against VB6's own (78 members of `vbalGrid` and `vbalImageList`). In the IDE on
Windows, Components → Browse registered SimplyVBUnit's `.ocx` (`tests/ide` `t_axreg62w`, Windows 7 32-bit), its
`UIRunner` runs a program's tests as in VB6 (`tests/com` `f_svu2`: `UIRunner1.Init(App)`, Phase 62c), and the
designer's helper works in the 64-bit IDE on Windows 7 64-bit (`t_ax62w`). These controls are 32-bit: a 64-bit
program cannot load them (error 711, as Windows gives for any 32-bit DLL). See [Known differences](#known-differences)
for what they do otherwise.

`Controls.Add` makes a control while the program runs. As in VB6, the properties of the Extender are
those of the control on the form, and the control's own ones are reached through `.Object`:

```vb
Private Sub Form_Load()
    Dim c As Object
    Set c = Controls.Add("MSCAL.Calendar", "cal2")    ' the Calendar control of MSCAL.OCX
    c.Move 120, 120, 2400, 1800                       ' the Extender
    c.Visible = True
    c.Object.Year = 1999                              ' the control itself
End Sub
```

**VBControlExtender:** a variable `WithEvents x As VBControlExtender` gets the events of the control it holds
in `x_ObjectEvent(Info As EventInfo)`, as in VB6. The extender's own events (GotFocus, LostFocus, Validate,
DragDrop, DragOver) come to their own procedures.
* `Info.Name` gives the event's name as the control's type library writes it (`"NavigateComplete2"`).
* `Info.EventParameters` holds the event's arguments. They can be taken by a number counted from 0
  (`(0)` is the first argument), by name (`("URL")`), with `Count`, or with `For Each`.
* Each `EventParameter` has a `Name` and a `Value`. Setting `Value` sends the new value back to the control,
  for example `Cancel` of `BeforeNavigate2`.

`Controls.Add("Shell.Explorer.2", …)` makes Internet Explorer's WebBrowser control on Windows. On Linux, where
it does not exist, it makes the WebBrowser control of LinBASIC Studio, which raises the same events (see
[The WebBrowser control](#the-webbrowser-control)).

```vb
Private WithEvents mBrowser As VBControlExtender

Private Sub Form_Load()
    Set mBrowser = Controls.Add("Shell.Explorer.2", "webRuntime", Me)
    mBrowser.Move 300, 300, 6000, 4000
    mBrowser.Visible = True
    mBrowser.Object.Navigate "https://www.example.com/"
End Sub

Private Sub mBrowser_ObjectEvent(Info As EventInfo)
    Select Case Info.Name
    Case "BeforeNavigate2"
        If InStr(Info.EventParameters("URL").Value, "ads.") Then Info.EventParameters("Cancel").Value = True
    Case "DocumentComplete"
        Debug.Print "DocumentComplete "; Info.EventParameters(1).Value
    End Select
End Sub
```

### The WebBrowser control

The WebBrowser of VB6 (*Microsoft Internet Controls*, `SHDocVwCtl.WebBrowser`, `Shell.Explorer.2`) and
`CreateObject("InternetExplorer.Application")`:

* **On Windows** a program made with LinBASIC Studio has Internet Explorer's own control (`ieframe.dll`), as a
  program of VB6, with everything it does: `pDisp Is WebBrowser1.Object` in its events, `PostData`, `ExecWB`'s
  `pvaOut`, VB6's errors ("Method 'GoForward' of object 'IWebBrowser2' failed") and focus, the same as in VB6.
* **On Linux** it has LinBASIC Studio's WebBrowser on **Qt WebEngine** (Chromium): pages run their JavaScript and
  look as in a browser of today. The control itself does what IE does, in IE's order, so the program sees what
  it saw in VB6:
  * `Navigate`, `Navigate2` (with `PostData` and `Headers`: a POST of a form, headers of your own), `GoBack`,
    `GoForward`, `GoHome`, `GoSearch`, `Refresh`, `Refresh2`, `Stop`, `Busy`, `LocationURL`, `LocationName`,
    `ReadyState`, `Silent`, `Offline`, `Document`, `Type`;
  * `ExecWB` and `QueryStatusWB`: print (with or without the dialog), Save As, zoom, select all, copy, refresh,
    stop;
  * the events: `BeforeNavigate2` (with `Cancel`; a link the user clicks has `Flags` 64, as IE), `NavigateComplete2`,
    `DocumentComplete`, `NewWindow2` (with `Cancel` and `ppDisp`: a link with `target="_blank"` or `window.open`
    can go to another WebBrowser of the form), `TitleChange`, `StatusTextChange`, `ProgressChange`,
    `CommandStateChange`, `DownloadBegin`, `DownloadComplete` and `NavigateError` (the HTTP status, 404 …,
    with IE's page "HTTP 404 Not Found");
  * `Document` is MSHTML's DOM, late bound: `body`, `all`, `getElementById`, `getElementsByTagName`, `forms`
    (`Forms("f1")`, `Forms(0).t1.Value`), `links`, `createElement`, `appendChild`, `innerHTML` / `innerText` /
    `outerHTML` written as IE writes them (`<P id=p1 class=c1>`), `value`, `checked`, `selectedIndex`, `style`,
    `click`, `getAttribute`, `title`, `parentWindow.execScript` (JScript), and whatever else the elements of
    the page have, by the names of the DOM;
  * `InternetExplorer.Application` opens a window of its own with the same control: `Visible`, `Navigate`,
    `Document`, `Quit` …

```vb
Private Sub Form_Load()
    WebBrowser1.Navigate App.Path & "orm.html"
End Sub

Private Sub WebBrowser1_DocumentComplete(ByVal pDisp As Object, URL As Variant)
    Dim d As Object
    Set d = WebBrowser1.Document
    d.getElementById("name").Value = "Demosthenes"
    d.Forms(0).submit                    ' a POST: BeforeNavigate2 gets its PostData
End Sub
```

Qt WebEngine is in the AppImage of LinBASIC Studio, so programs run from the IDE have it. On a Linux built from the
source it needs `qt6-webengine-dev` (`sudo apt install qt6-webengine-dev`); `runtime/forms/build.sh` then builds
`libvbweb.so`, which goes next to a program that has a WebBrowser. The package of such a program (`lbvc --package`,
the Package and Deployment Wizard) carries Qt WebEngine: `lib/libQt6WebEngine*`, `libexec/QtWebEngineProcess`,
`resources/`, `translations/qtwebengine_locales/` (about 210 MB more). Without Qt WebEngine (or with
`LINBASIC_WEB=simple`) the control is the simple browser of 1.5: it shows HTML and CSS, without JavaScript and
without the DOM.

The common controls of VB6 (MSCOMCTL, COMDLG32, the grids, MSChart, Winsock …) are not taken from
COM: LinBASIC Studio has its own (see [Forms and controls](#forms-and-controls)). They work on Linux
too.

#### Krool's VBCCR controls from their source

On Linux a control of another `.ocx` is still a box with its name while the program runs. When the source of
the control is free, the source can take the place of the `.ocx`: its controls are then user controls of the
program, and they run on Linux and on Windows. Krool's VBCCR (MIT, https://github.com/Kr00l/VBCCR) has a
*Standard EXE Version* for this. Its `Slider` (the `CCRSlider.ocx` of GitHub issue #5) is checked against VB6:
its properties, the keys and the mouse, its events (`KeyDown`, `MouseDown`, `Scroll`, `Change`, `Click`) in the
order of VB6, and the geometry of its trackbar (`tests/dev/w_vbccr`).

1. From VBCCR's `Standard EXE Version` copy to the project's folder: `Common\Common.bas`,
   `Common\VisualStyles.bas`, `Builds\ISubclass.cls`, `Builds\ComCtlsBase.bas`, `Builds\VTableHandle.bas`,
   the folder of the control (`Builds\Slider`: `Slider.ctl`, `Slider.ctx` and its two `.pag`) and
   `OLEGuids\OLEGuids.tlb`.
2. In the `.vbp`, the `Object=` line of the `.ocx` is replaced by the source and the type library:

   ```
   Reference=*\G{5A2B9220-BF07-11E6-9598-0800200C9A66}#1.0#0#OLEGuids.tlb#OLE Guid and interface definitions
   Module=Common; Common\Common.bas
   Module=VisualStyles; Common\VisualStyles.bas
   Class=ISubclass; Builds\ISubclass.cls
   Module=ComCtlsBase; Builds\ComCtlsBase.bas
   Module=VTableHandle; Builds\VTableHandle.bas
   UserControl=Builds\Slider\Slider.ctl
   PropertyPage=Builds\Slider\PPSliderGeneral.pag
   PropertyPage=Builds\Slider\PPSliderAppearance.pag
   ```

3. In the `.frm`, the library of the `.ocx` becomes the project's name: `Begin CCRSlider.Slider Slider1`
   becomes `Begin MyProject.Slider Slider1` (`Name="MyProject"` in the `.vbp`). The properties stay as they are.

The code of the form does not change:

```vb
Private Sub Form_Load()
    Slider1.Min = 0: Slider1.Max = 20
    Slider1.TickFrequency = 2
    Slider1.SmallChange = 1: Slider1.LargeChange = 5
    Slider1.Value = 10
End Sub

Private Sub Slider1_Scroll()                  ' while the thumb is dragged
    Label1.Caption = "Scroll " & Slider1.Value
End Sub

Private Sub Slider1_Change()                  ' the keys, a click on the channel, the end of a drag
    Label1.Caption = "Value " & Slider1.Value
End Sub
```

The Slider makes a window of comctl32's `msctls_trackbar32` with `CreateWindowEx` and subclasses it. On Linux
that window is LinBASIC Studio's own (`runtime/forms/trackbar.inc`): the same messages (`TBM_GETTHUMBRECT`,
`TBM_GETCHANNELRECT`, `TBM_GETTICPOS`, the selection range, the tics), the same `WM_HSCROLL` / `WM_VSCROLL`
(`TB_PAGEUP` … `TB_ENDTRACK`) in Windows' order, drawn in the classic look of Windows.

VBCCR's whole demo (`ComCtlsDemo`, all its controls and its four forms) builds and runs on Linux and was compared
with the same demo in VB6 on Windows 7: the ToolBar, CoolBar, TabStrip, StatusBar (its owner-drawn panels),
ProgressBar, Slider, UpDown, SpinBox, DTPicker, MonthView, Animation, ListView (tiles, groups with their subset
link, sorting, check boxes, subitem pictures, colours and bold of custom draw, the virtual mode), TreeView,
ImageCombo, FontCombo, HotKey, IPAddress, Pager, RichTextBox, VListBox and VirtualCombo. Some look different:
the month view is Qt's calendar, the tree shows arrows, the tiles are in one column.

In the form designer a user control of the project is drawn by its own code, as VB6 does: LinBASIC Studio
builds the project in the background and runs the control's `UserControl_Paint` (with `Ambient.UserMode`
False and its properties of the form) for each box of the designer.

### The OLE container control

The OLE container (`OLE1`) embeds or links a document of another program, such as a Word document, a
Paint picture or a package:

* `CreateEmbed` and `CreateLink`; the object is saved in the `.frx` of the form
* its picture on the form, `DoVerb` (the object is edited in the window of its program), the verbs of
  the object (`ObjectVerbs`, `ObjectVerbsCount`), and the `Updated` event
* `SaveToFile` and `ReadFromFile`, in VB6's format

```vb
Private Sub Form_Load()
    OLE1.CreateEmbed App.Path & "\picture.bmp"   ' a copy of the file inside the control
    OLE1.DoVerb vbOLEPrimary                    ' open it in its program (Paint)
End Sub

Private Sub OLE1_Updated(Code As Integer)
    Debug.Print "changed:"; Code
End Sub

Private Sub cmdSave_Click()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\object.ole" For Binary As #f
    OLE1.SaveToFile f                           ' read back later with OLE1.ReadFromFile
    Close #f
End Sub
```

It works in the programs made for Windows (`win32`, `win64`) and in the IDE on Windows. **On Linux** the OLE
container is a box: the object is not shown or run, and the object in the `.frx` is kept byte for byte when the
form is saved. Build the program for Windows to use it.

**Editing in place.** `DoVerb` (`vbOLEPrimary`, `vbOLEShow`, `vbOLEUIActivate`, `vbOLEInPlaceActivate`, a double click
when `AutoActivate` is 2) edits the object inside the control, as in VB6: Word, WordPad or Paint draws in the
control's rectangle (Word with its ruler), and the server's menus are on the form until the object is deactivated
(another control of the form takes the focus, or `OLE1.Close`) - merged with the form's own as VB6 merges them:

* the top menus of the form with `NegotiatePosition` 1 (Left) come first, those with 2 (Middle) after the server's
  Edit menu, those with 3 (Right) before the server's Help menu; those with 0 (None, the default) and hidden ones are
  not there - a form whose menus are all 0 shows only the server's;
* the form's menus there are its own: a command of theirs is its `Click`, opening one of them its `Click` (after
  the messages already waiting, as VB6), and `Checked` / `Enabled` / `Caption` set while merged show at once;
  `GetMenu(Me.hWnd)` gives the shared menu meanwhile, as in VB6;
* `NegotiateMenus = False` on the form: its own menus stay and the server's are never shown (also on a form without
  menus); `ScaleHeight` does not change and no `Resize` comes when the menus are swapped.

Keys typed in an object in place go to it: a server in its own process (Word: `Ctrl+B`) has them anyway, and an
in-process object (the Calendar control of `MSCAL.OCX` in an OLE container) gets them through its
`IOleInPlaceActiveObject::TranslateAccelerator` first, as VB6's container does (its arrows move the date). The
form's own menu shortcuts are not passed to Word while it is in place - VB6 does not either.
`vbOLEOpen` (-2) opens the object in the window of its program instead, and the control is hatched until that window
is closed. `SizeMode` (clip, stretch, autosize, zoom) is that of the in-place window too. When an object is made,
`Resize(HeightNew, WidthNew)` gives the size the server wants, as in VB6 (with autosize the control takes it).

**Insert Object and Paste Special.** `OLE1.InsertObjDlg` (or `Action = 14`) shows Windows' Insert Object dialog (new
object of a class, or from a file, embedded or linked, as an icon); `OLE1.PasteSpecialDlg` (`Action = 15`) shows Paste
Special for what is on the clipboard. Cancel leaves the control as it was. Both open where VB6 opens them: across the
middle of the screen's work area, a third of the way down, wherever the form is. `OLE1.Copy` (`Action = 4`) puts a
copy of the object on the clipboard (error 31028 "Object not running" when it is not running) - a copy of its data of
that moment, which can still be pasted after the object is closed or deleted -, `OLE1.PasteOK` tells whether the
clipboard has an object the control can take (a picture or a text alone is none, nor the control's own copy while
it is still in the control: as VB6), and `OLE1.Paste` (`Action = 5`) takes it (error 31007 when it cannot), embedded
or linked by `OLETypeAllowed`; `PasteSpecialDlg` with no object on the clipboard is error 31035 "Incorrect Clipboard
format", without a dialog, and it lists the object by its own name ("Microsoft Word Document"); a pasted object fires
`Resize`. `Delete` takes `Class` back to what the program set (an object made from a file leaves `""`).

```vb
Private Sub cmdInsert_Click()
    OLE1.InsertObjDlg
    If OLE1.OLEType = vbOLENone Then Exit Sub        ' Cancel
    Debug.Print OLE1.Class, OLE1.SourceDoc
End Sub

Private Sub cmdPaste_Click()
    If OLE1.PasteOK Then OLE1.Paste Else MsgBox "Nothing to paste"
End Sub

Private Sub OLE1_Resize(HeightNew As Single, WidthNew As Single)
    Debug.Print "server wants"; WidthNew; HeightNew
End Sub
```

`HostName` is the name the server shows in its title (VB6 gives an empty one unless it is set). `Object` is the
object's own automation object (for Word, its `Document`: `OLE1.Object.Content.Text`); for a link it is the linked
document. The object is saved in the `.frx` as VB6 saves it (`OleObjectBlob`), and the `.frx` of VB6 is read.

**In the designer on Windows** an OLE container drawn on a form opens the Insert Object dialog, as in VB6; Cancel
leaves an empty container. Its context menu has **Insert Object...**, **Edit** and **Open**: the object is edited
in its program and what is saved there goes into the `.frx`. The designer shows the object's picture. On Linux the
designer shows the box, and keeps the object of a form made on Windows unchanged.

Checked against VB6 on Windows 7 32-bit (`tests/com` `f_ole62`, `f_olefrx`): a Paint picture and a WordPad document
(new and from a file), an RTF file, a Word 2000 document (embedded, linked, in place, its `Object`), `Action` 0, 1, 4,
5, 6, 9, 10, 11 and 12, `SaveToFile` / `ReadFromFile`, a `.frx` made by LinBASIC Studio loaded by VB6 and by LinBASIC
Studio alike, in-place activation and deactivation, the open window and its hatching, the Insert Object dialog; on
Windows 7 64-bit, in a 64-bit program, the Paint and WordPad cases (new, from a file, in place). And (`f_olemenu`,
`f_oledlg`, `f_axkeys`, `f_frxvb`): the menus of Word 2000 merged with forms that have menus of their own (their
order, `NegotiateMenus = False`, the form's commands while merged, `Ctrl+B` in Word), the place of the Insert Object
and Paste Special dialogs (Paste Special: the same picture as VB6's), `Copy`, `Paste`, `PasteOK` and `PasteSpecialDlg`
with a Word object, a picture, a text and nothing on the clipboard, the Calendar control in place and its arrows, a
`.frx` that VB6's IDE wrote read by a LinBASIC program; on Windows 7 64-bit the dialogs' place and the clipboard cases
without Office.

### COM servers: ActiveX DLL, EXE and OCX

For Windows, an ActiveX DLL, ActiveX EXE or ActiveX Control project is made as a COM server that other
programs use, as VB6 makes it: VB6's own programs, VBScript and the scripts of Windows, Office's VBA, C and
C++ programs, and the forms of VB6 with the controls of an `.ocx`.

```sh
lbvc --target win32 MyLib.vbp       # Type=OleDll   -> MyLib.dll
lbvc --target win64 MyExe.vbp       # Type=OleExe   -> MyExe.exe
lbvc --target win32 MyCtl.vbp       # Type=Control  -> MyCtl.ocx
```

An example: the ActiveX DLL `MyLib` with one class, `CCalc` (Instancing 5 - MultiUse):

```vb
' CCalc.cls of MyLib.vbp (Type=OleDll, Name="MyLib")
Option Explicit
Public Event Changed(ByVal Total As Long)
Private m_Total As Long

Public Property Get Total() As Long
Attribute Total.VB_UserMemId = 0
    Total = m_Total
End Property

Public Function Add(ByVal n As Long) As Long
    If n < 0 Then Err.Raise vbObjectError + 1, "MyLib.CCalc", "Only positive numbers"
    m_Total = m_Total + n
    RaiseEvent Changed(m_Total)
    Add = m_Total
End Function
```

`lbvc --target win32 MyLib.vbp` makes `MyLib-win32\MyLib.dll`; after `regsvr32 MyLib.dll` a VBScript uses it:

```vb
' test.vbs:  cscript test.vbs
Set c = CreateObject("MyLib.CCalc")
c.Add 5
WScript.Echo c.Add(7)            ' 12
WScript.Echo c                   ' 12: Total is the default member
On Error Resume Next
c.Add -1
WScript.Echo Hex(Err.Number) & " " & Err.Source & ": " & Err.Description
' 80040001 MyLib.CCalc: Only positive numbers
```

and a program of VB6 (Project → References → MyLib), with its event:

```vb
Private WithEvents Calc As MyLib.CCalc

Private Sub Form_Load()
    Set Calc = New MyLib.CCalc
    Calc.Add 40
    Calc.Add 2
End Sub

Private Sub Calc_Changed(ByVal Total As Long)
    Me.Caption = "Total: " & Total            ' 40, then 42
End Sub
```

In the IDE, File → Make offers the same: **Windows 32-bit / 64-bit (… a COM server)**. The file goes into
a folder of its own with the DLLs it needs (Qt for the forms and the controls). On Linux the choice
**LinBASIC component** keeps the old way: the programs of LinBASIC Studio compile the project into
themselves, without COM.

**Registration.** On Windows the IDE registers what it makes, as VB6's Make does. By hand:

```bat
regsvr32 MyLib.dll                  :: HKEY_CLASSES_ROOT; for the user alone without administrator rights
regsvr32 /n /i:user MyLib.dll       :: always for the user alone (HKEY_CURRENT_USER)
regsvr32 /u MyLib.dll               :: unregister
MyExe.exe /regserver                :: an ActiveX EXE (/unregserver to remove it)
```

**What is the same as VB6's.** The type library is VB6's, member by member: the dual interface `_Class`,
the coclass, the events `__Class`, the public Enums and Types, the DISPIDs and the order of the vtable. The
registry gets VB6's keys (ProgID, CLSID, InprocServer32 or LocalServer32, TypeLib, Implemented Categories,
and for a control Control, MiscStatus and ToolboxBitmap32). So a program made by VB6 against a VB6 server
works with the server made by LinBASIC Studio from the same project, built with Binary Compatibility
against VB6's file:

* **Version Compatibility** (Project → Properties → Component): No Compatibility (new GUIDs), Project
  Compatibility (the library and the classes keep their GUIDs, the version major + 1) and Binary
  Compatibility (everything is kept, new members are added at the end of the interface, the earlier
  interface stays available; a member removed or changed is an error, as in VB6)
* Instancing: MultiUse, GlobalMultiUse, PublicNotCreatable and, in an ActiveX EXE, SingleUse (a process
  for each object)
* events (`RaiseEvent`) for `WithEvents` of VB6 and the event handlers of scripts, ByRef arguments
  included; `For Each` over a class with `NewEnum` or a Collection; Optional, ParamArray, arrays, Types,
  Enums; `Implements` of the project's own interfaces
* `Err.Raise` reaches the client with its number, Source and Description
* an ActiveX EXE runs Sub Main in each of its processes, its `Command$` is `-Embedding`, and it ends with
  the last object of its clients

**An ActiveX Control (.ocx).** Its user controls are controls of OLE, in the forms of VB6 and of other
containers: they are activated in place in the container's window, they load and save their properties
with ReadProperties and WriteProperties (in the container's stream of VB6, or a property bag), they ask
`Ambient` (UserMode, Font, BackColor …) and `Extender` (Name, Left, Visible …) of the container, and their
events reach it. A form of VB6 with such a control behaves as with the `.ocx` made by VB6 (Form_Load,
Controls.Add, the events, Form_Activate and Unload). Also as VB6's:

* the container's stream of the properties is VB6's byte for byte, objects included (a `Font` or `Picture`
  property of the user control: the StdFont and StdPicture of COM in it); the controls also load and save
  through IPersistStorage (Office, Access) and take IQuickActivate (the forms of VB6 use it)
* a user control with `Windowless = True` has no window in a container that has windowless controls (a form
  of VB6): the container draws it, `UserControl.hWnd` is 0; in another container it gets a window. The mouse
  comes to it from the container: MouseDown, MouseUp, Click, DblClick and MouseMove, and with
  `BackStyle = 0` (transparent) only where it has drawn something, as in VB6
* the property pages (`.pag`) of the project and the standard ones (StandardFont, StandardColor,
  StandardPicture) are the pages of the controls' `PropertyPages` in the designers of other programs
  (VB6's IDE, Access): `SelectedControls`, `Changed`, `SelectionChanged`, `ApplyChanges`, and `EditProperty`
  when the designer opens a page for one property
* a `Font` of the control given to the container is a `StdFont` there (`TypeName` is Font)

A program of LinBASIC Studio uses such an `.ocx` as any ActiveX control on Windows (the control of COM in
its form) when only the `.ocx` is there; with the source of the control project next to it, it compiles the
control into itself as before.

**Forms in a DLL or a control.** Modal forms work in any client. A modeless form (`Show` without
`vbModal`) needs a client that is a VB program, as in VB6: in VBScript or in a C program it is error 406,
and `App.NonModalAllowed` is False there.

**Packages.** The Package and Deployment Wizard (or `lbvc --package --target win32 MyLib.vbp`) makes the
folder of the server with its DLLs and a `register.cmd` and `unregister.cmd` to run on the other computer.

**Made by the IDE of Windows.** The IDE of Windows makes the servers with its own C compiler (tcc), as its
programs: the runtime is then `vbrt.dll` (and `vbforms.dll`) next to the server, and the type library is
the `.tlb` of the same name next to it (keep it with the server; `regsvr32` registers it from there).

An ActiveX Control project is made the same way. Its `.ocx` goes into VB6's Toolbox (Project → Components →
Browse), its controls are drawn by the forms of VB6 at design time and when the program runs, and their
property pages open from VB6's Properties window:

```vb
' UCGauge.ctl of MyCtl.vbp (Type=Control): a gauge with a Value and a Caption
Public Event Clicked(ByVal Value As Long)
Private m_Value As Long

Public Property Get Value() As Long
    Value = m_Value
End Property
Public Property Let Value(ByVal v As Long)
    m_Value = v
    PropertyChanged "Value"
    UserControl.Refresh
End Property

Private Sub UserControl_Paint()
    UserControl.Line (0, 0)-(ScaleWidth * m_Value / 100, ScaleHeight), vbBlue, BF
End Sub
Private Sub UserControl_Click()
    RaiseEvent Clicked(m_Value)
End Sub
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    m_Value = PropBag.ReadProperty("Value", 0)
End Sub
Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Value", m_Value, 0
End Sub
```

`lbvc --target win32 MyCtl.vbp` makes `MyCtl.ocx`. On a form of VB6 the control keeps its `Value` in the
form's `.frm` and `.frx`, and its `Clicked` event goes to the form's code, as with the `.ocx` made by VB6.

**Persistable classes.** A class of an ActiveX project that VB6 can create (MultiUse, GlobalMultiUse, SingleUse
…) with **Persistable** set to 1 - Persistable in the Properties window saves itself into a `PropertyBag`, as in
VB6. `New` runs its `Class_InitProperties` after `Class_Initialize`; `WriteProperty` asks its
`Class_WriteProperties` at once; `ReadProperty` makes a new object and runs its `Class_ReadProperties` (objects
inside objects too):

```vb
' CPoint.cls (Persistable = 1)
Public X As Long, Name As String, Child As CPoint
Private Sub Class_ReadProperties(PropBag As PropertyBag)
    X = PropBag.ReadProperty("X", 0)
    Name = PropBag.ReadProperty("Name", "")
    Set Child = PropBag.ReadProperty("Child", Nothing)
End Sub
Private Sub Class_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "X", X, 0
    PropBag.WriteProperty "Name", Name, ""
    PropBag.WriteProperty "Child", Child, Nothing
End Sub

' elsewhere
Dim pb As New PropertyBag, p As New CPoint, q As CPoint
p.X = 10
pb.WriteProperty "P", p           ' CPoint's WriteProperties runs now
Set q = pb.ReadProperty("P")      ' a new CPoint (q Is p is False), its ReadProperties ran
```

`Contents` has the bytes of VB6: the class's CLSID, then its own properties. The CLSID is the one of the
compatible component (Project → Properties → Component → Binary Compatibility: a component made by VB6, or its
`.tlb`), so a `Contents` written by a VB6 program is read by the program of LinBASIC Studio and the other way
round; without one the class has a CLSID of its own that stays the same from one build to the next (VB6 makes a
new one each time). A class of a Standard EXE cannot be Persistable (the compiler says so, as VB6), nor a
PublicNotCreatable one; a Private one is written but cannot be read back (713, as VB6). An object of a
Persistable class as a property of a user control is kept in the form's `.frm` as
`BeginProperty P {CLSID}` … `EndProperty`, as VB6's designer writes it.

**Debugging a server.** Run (F5) of an ActiveX DLL or Control does what Project → Properties →
Debugging says, as in VB6: **Wait for components to be created** registers the project while it runs, for
the programs that create its objects, and **Start program** starts a program too (the run ends with it);
Run → End gives the registry back. On Windows the server is made into a temporary folder and registered
for the user; on Linux the project is registered for the programs of LinBASIC Studio, which compile it into
themselves. On Windows its break points stop in the IDE while the other program calls it: the server of
the run is made with the debugger in it, and the IDE shows the line, the locals and the call stack there
(F5, F8, Alt+F5 at an error go on). With Error Trapping "Break on Unhandled Errors" an error of the
component goes to the program that called it; "Break in Class Module" stops at it first. On Linux the
component's code is compiled into the other program of LinBASIC Studio with the hooks of the debugger, idle
there: while the IDE runs the component, that program stops at its break points in the same way (a program
made before this version needs to be made again once). In a run of the program itself, the code of a
component it uses runs as compiled code, as in VB6: Step Into goes over its calls. (`LBVC_COMPONENT_HOOKS=0` in the
environment of `lbvc` leaves the hooks out of the components.)

Step by step, for the `MyLib` above and a program that uses it:

1. Open `MyLib.vbp` and set a break point (F9) on `m_Total = m_Total + n`.
2. Project → MyLib Properties → Debugging: **Start program**, and choose the program (on Windows a VB6 program
   or `cscript.exe` with the script's path; on Linux a program of LinBASIC Studio made with File → Make).
   **Wait for components to be created** instead lets you start the program yourself.
3. Press F5. The Output window says that the component is registered for this run.
4. When the program calls `Add`, the IDE stops at the line: the Locals window shows `n` and `Add`, the Call
   Stack the procedure, the Immediate window answers `? m_Total`. F8 steps, F5 goes on.
5. Run → End (or the end of the started program) ends the run and gives the registry back.

### Remote Server Files and Remote Automation

A component of VB6 Enterprise can run on another computer: its clients reach it through **DCOM** or through VB6's
own **Remote Automation** (the Automation Manager on the server, the Automation proxy `autprx32.dll` on the
client). What the client computer needs is in the component's **Remote Server Files**.

**Make.** With Project → Properties → Component → *Remote Server Files* checked (`ServerSupportFiles=1` in the
`.vbp`), File → Make of an ActiveX EXE, DLL or control writes, next to the component, `<name>.VBR` (the registry
entries of its classes and interfaces, as text) and `<name>.TLB` (its type library), as VB6 writes them - the same
bytes when the GUIDs are the same (Binary Compatibility against the file VB6 made). A win64 build writes the win32
files, VB6's, for the 32-bit clients. `lbvc --target win32 MyExe.vbp` writes them too.

```text
VB5SERVERINFO
VERSION=1.2.3
APPDESCRIPTION=Phase 65 remote server
HKEY_CLASSES_ROOT\Typelib\{C4A60808-...}\1.0 = Phase 65 remote server
HKEY_CLASSES_ROOT\Typelib\{C4A60808-...}\1.0\0\win32 = RaSrv65.exe
...
HKEY_CLASSES_ROOT\CLSID\{8FADDAFE-...}\LocalServer32 = RaSrv65.exe
```

**Client Registration** (Tools → Client Registration..., or `python3 -m lbstudio.clireg` from the `ide` folder) is
VB6's CLIREG32: it registers the classes of a `.VBR` on the client computer, with the same switches and the same
keys in the registry:

```sh
python3 -m lbstudio.clireg RaSrv65.VBR -s SERVER1 -p ncacn_ip_tcp -a 2 -t RaSrv65.TLB -q   # Remote Automation
python3 -m lbstudio.clireg RaSrv65.VBR -d -s SERVER1 -q                                    # DCOM
python3 -m lbstudio.clireg RaSrv65.VBR -u -t RaSrv65.TLB -q                                 # uninstall
```

`-s` the server, `-p` the RPC protocol, `-a` the authentication level (0 to 6), `-t` the type library to register,
`-d` DCOM, `-u` uninstall, `-q` no dialogs, `-l` the error into `CLIREG.LOG`, `-nologo`; without `-q` the
*Remote Transport* dialog asks for the transport, the address and the protocol. For Remote Automation a class gets
`InprocServer32` = `autprx32.dll` with `NetworkAddress`, `ProtocolSequence` and `AuthenticationLevel` (a server
registered on the same computer is kept as `_LocalServer32`); for DCOM its `AppID` with `RemoteServerName`. The exit
codes and what `-u` leaves behind are CLIREG32's.

**Remote Automation Connection Manager** (Tools → Remote Automation Connection Manager..., or
`python3 -m lbstudio.racmgr`) is VB6's RACMGR32: the COM classes of the computer; *Server Connection* switches a
class between Local, Remote Automation and Distributed COM (Register → Remote / Local, Apply) with the network
address, protocol and authentication level, writing what RACMGR32 writes (the settings of the other state kept as
`_NetworkAddress`, `_LocalServer32` ...); *Client Access* has the Automation Manager's System Security Policy and a
class's *Allow Remote Activation*.

On Windows both tools write the registry of Windows; on Linux they keep the same keys in
`~/.config/linbasic-studio/registry.reg` (REGEDIT4 text; `LBVC_REMOTE_REGISTRY` names another file).

**Packages.** When the package of a client has `.VBR` files - those of the components its references point to, or
ones you add - the Package and Deployment Wizard puts each `.VBR` with its `.TLB` into the package and shows VB6's
**Remote Servers** page: Net Address, Connection Type (RA or DCOM), Protocol and Authentication for each. The
package's `register.cmd` then registers them as VB6's setup does with `CLIREG32 /s /p /a /nologo /t`, with the
`reg.exe` of Windows (a blank address is asked when it runs); `unregister.cmd` removes them. The settings are kept in
the project's `.lbpkg` (`Remote1=RaSrv65.VBR|SERVER1|RA|ncacn_ip_tcp|1`). Remote Automation needs VB6's Automation
proxy (`autprx32.dll`) on the client, which the package does not carry (a file of Microsoft).

**The calls.** On Windows a client of LinBASIC Studio and a server of LinBASIC Studio work with VB6's through both
transports, with VB6's results: a client against VB6's ActiveX EXE on another computer and VB6's client against the
server LinBASIC Studio made, through Remote Automation (the server computer runs VB6's Automation Manager,
`AUTMGR32.EXE`, and lets the class be created: Client Access → Allow Remote Activation) and through DCOM (the
server's AppID gives the client's account Launch and Access). As in VB6, through Remote Automation an object a method
returns does not reach the client (`Nothing`), `TypeName` is `Object`, a class without permission is error 70, a
server computer whose Automation Manager does not run is the RPC error "no more endpoints" (&H800706D9) and an unknown
computer error 462. `CreateObject(class, "SERVER")` always creates the object on that computer, even when the
program has the component compiled in.

**On Linux.** A program of LinBASIC Studio on Linux is a client of both transports too, without Wine: the runtime has
its own DCE/RPC over TCP, the endpoint mapper, NTLMv2 (with signing and sealing: the authentication levels Connect to
Packet Privacy), the Remote Automation tunnel with the packing of VB6's Automation proxy, and DCOM (activation, OXID
resolution, `IRemUnknown`, pings, the marshaling of `VARIANT`s, strings and arrays of OLE Automation).

* `CreateObject("RaSrv65.CCalc65")` of a class that Client Registration or the Remote Automation Connection Manager
  registered for Remote Automation (`InprocServer32` = `autprx32.dll`, `NetworkAddress`, `ProtocolSequence`,
  `AuthenticationLevel` in `~/.config/linbasic-studio/registry.reg`) goes to the Automation Manager of that
  computer; registered for DCOM (`AppID` with `RemoteServerName`), to DCOM. `CreateObject(class, "SERVER")` is DCOM,
  as in VB6 (the class's CLSID from the registry file).
* Through Remote Automation the results are VB6's: `TypeName` is `Object`, an object a method returns is `Nothing`
  (error 91 on its use), a class without permission error 70, no Automation Manager &H800706D9, a protocol other than
  TCP/IP (`ncacn_ip_tcp`) &H800706A7, an unknown computer 462; the server's `Err.Raise` reaches the program with its
  number, source, description, help file and context; ByRef arguments come back.
* Through DCOM `TypeName` is the class's name and returned objects work (on the same computer's object exporter, or
  another one found by OXID resolution).
* `NetworkAddress` may name a port, `SERVER[port]`: the client then asks no endpoint mapper (the Automation Manager of
  Linux has a port of its own). `LBVC_RA_TRACE=1` writes the calls on stderr.

#### Credentials on Linux

Windows gives the account of the logged-on user to the server; on Linux the account comes from a file only you may
read: `~/.config/linbasic-studio/ra-credentials` (or the file `LBVC_RA_CREDENTIALS` names), `chmod 600` - a file
others may read is not used. Its lines are `user=`, `password=` and `domain=` (or `user=DOMAIN\name`); a section
`[SERVER]` (the name or address as the program gives it) has its own lines for that computer:

```ini
user=user
password=...
domain=
[server2]
user=OFFICE\clerk
password=...
```

The account must be one the server computer knows (an account of that computer, or of its domain). The file is read
when an object is created and its contents are kept no longer than the connection needs them; nothing of it is
written anywhere.

**The Automation Manager** (Tools → Automation Manager..., or `python3 -m lbstudio.automgr`) is our own server of
Remote Automation, as VB6's `AUTMGR32.EXE`.

* **On Windows** it is `lbautmgr.exe` (the 32-bit one, as AUTMGR32, so that it can make the 32-bit classes of VB6 in
  its process too), with a small window of its own (`/min` minimized, `/log:FILE`). It serves VB6's clients
  (`autprx32.dll`) and those of LinBASIC Studio with the COM classes of the computer, as the System Security Policy of
  the Connection Manager's Client Access allows (Disallow All, Allow by Key - the class's *Allow Remote Activation* -,
  Allow by ACL - the client may open the class's key -, Allow All); the protocols its key enables, NTLM and the
  endpoint mapper of Windows; objects given back and not taken are dropped after `DisconnectedObjectCleanupAge`. Run
  it instead of AUTMGR32 (not both). With VB6's client it gives AUTMGR32's results (VB6's client and server on two
  Windows 7 computers: the same output, every policy).
* **On Linux** it serves the components of LinBASIC Studio: ActiveX EXE and DLL projects made as plug-ins (`lbvc
  --plugin MyServer.vbp`) in the folders of components and the folders given to it; a class's CLSID gives its ProgID
  through the registry file (`HKEY_CLASSES_ROOT\CLSID\{...}\ProgID`, as Client Registration of the `.VBR` writes it)
  or the `.VBR` beside the plug-in. The policy is the Connection Manager's in the registry file (by ACL is by Key
  there). The accounts that may connect are in `~/.config/linbasic-studio/automation-manager-users` (lines
  `user:password`, `chmod 600`); *Clients without authentication* lets AuthenticationLevel 1 in. Its window starts
  and stops it and shows its log; the program itself is built the first time (`lbvc --automation-manager`, in the
  cache folder). A port of its own - the window shows it - which clients of LinBASIC Studio name
  (`NetworkAddress` = `computer[port]`); VB6's clients always ask the endpoint mapper on port 135, which only a
  program with that right may answer: `lbautmgr --epmap` (or `--epmap-port N`, with port 135 redirected to N by
  the administrator). The administrator can give that right to the manager's program alone:
  `sudo setcap cap_net_bind_service=+ep <the lbautmgr program>` (`sudo setcap -r` takes it back; building the program
  again drops it). Tested with VB6's clients on Windows 7 64-bit against the Linux manager through port 135: their
  output is byte for byte what they give against VB6's own AUTMGR32 (a class the policy refuses included). The
  components it serves see `-Embedding` in `Command$`, as VB6's ActiveX EXE started by COM.

```sh
python3 -m lbstudio.automgr --port 4900 --users ~/.config/linbasic-studio/automation-manager-users --path ~/servers
```

### MTS and COM+

The classes of an ActiveX DLL can be components of Microsoft Transaction Server and COM+, as in VB6: a class's
`MTSTransactionMode` (0 NotAnMTSObject, 1 NoTransactions, 2 RequiresTransaction, 3 UsesTransaction, 4
RequiresNewTransaction) and the *COM+ Services Type Library* (`comsvcs.dll`; the older *Microsoft Transaction Server
Type Library* is the same library) - its objects are LinBASIC Studio's own, so a project references it on Linux too.

**In a program of LinBASIC Studio** (Linux and Windows) the DLL is compiled into the program, and its classes behave
as COM+ runs them when the DLL is installed in a library application (as VB6 shows it on Windows 7):

* an object that the program makes (`CreateObject`, `New Lib.Class`, `ObjectContext.CreateInstance`) has a context
  of its own: `GetObjectContext` gives its `ObjectContext` there - from `Class_Initialize` on - and `Nothing` outside
  every context (a Standard EXE, a class with no context);
* every class of the DLL is a component with Just-In-Time activation: `ObjectControl_Activate` runs before the first
  call, and `SetComplete` / `SetAbort` deactivate the object when its call returns (`ObjectControl_Deactivate`,
  `Class_Terminate`); the next call makes it again (`Class_Initialize`, `Activate`) behind the same variable, so its
  module-level variables start again. `EnableCommit` / `DisableCommit` keep it;
* an object made inside the DLL with `New` shares the context of the code that made it;
* the transactions: `RequiresTransaction` takes the transaction of the object that makes it, or starts one (its
  root); `UsesTransaction` takes it if there is one; `RequiresNewTransaction` always starts one; `NoTransactions` and
  `NotAnMTSObject` none. The transaction ends with its root; a vote to abort (`SetAbort`, or `DisableCommit` when the
  object goes) dooms it, and the root's `SetComplete` then gives the client `mtsErrCtxAborted` (-2147164158). An
  object first activated in a transaction that is already doomed gets `CONTEXT_E_ABORTING` (-2147164157) at that
  call, and the `Commit` of a doomed `TransactionContext` fails at once, leaving its objects to their clients;
* the transactions are real for the databases of the program (below); `ContextInfo.GetTransaction` is an object
  (`TypeName` "Unknown", as COM+'s `ITransaction`);
* `ContextInfo` gives the IDs of the context, activity and transaction; `Security` gives `DOMAIN\user` (on Linux the
  computer's name and the user); `SafeRef(Me)` is `Me`; without a catalog (below) every class is in a library
  application without access checks: `IsSecurityEnabled` is False and `IsCallerInRole` True;
* `SharedPropertyGroupManager` (the Shared Property Manager: groups and properties of the process) and
  `TransactionContext` (`CreateInstance`, `Commit`, `Abort`), also by `CreateObject("MTxSpm.SharedPropertyGroupManager")`
  and `CreateObject("TxCtx.TransactionContext")`.

```vb
' COrder.cls of Orders.vbp (ActiveX DLL), MTSTransactionMode = 2 'RequiresTransaction
Implements ObjectControl

Public Sub Place(ByVal Item As String, ByVal Qty As Long)
    On Error GoTo bad
    ' ... the work of the order
    GetObjectContext.SetComplete            ' done: the object goes when the call returns
    Exit Sub
bad:
    GetObjectContext.SetAbort               ' the transaction aborts
    Err.Raise Err.Number, , Err.Description
End Sub

Private Sub ObjectControl_Activate(): End Sub
Private Sub ObjectControl_Deactivate(): End Sub
Private Function ObjectControl_CanBePooled() As Boolean: End Function
```

**The transactions of the databases.** An ADO `Connection` or a DAO `Database` that the code of a transaction opens
(an object of a class with `RequiresTransaction`, `UsesTransaction` or `RequiresNewTransaction` in a transaction, an
object a `TransactionContext` made) is enlisted in that transaction at once, as OLE DB's service components enlist a
connection of SQL Server under MSDTC - a Jet file, a SQLite file, an installable ISAM (dBASE, Text, Excel ...), an
ODBC data source:

* its changes from then on belong to the transaction: they are kept apart until it ends (other connections see the
  data as it was), `Close` keeps the database open for the transaction, and another connection of the same
  transaction to the same file uses the same database (the root and its children do not lock out each other);
  `BeginTrans` of an enlisted connection gives -2147168237 "Cannot start more transactions on this session."
  (`XACT_E_XTIONEXISTS`, as SQL Server's provider);
* when the root commits, the coordinator (`runtime/mts.c`) asks every database to prepare: a Jet file writes what it
  will be into `<file>.lbtx`; an ODBC data source, which has no phase 1, commits after all the others prepared (one
  ODBC data source in a transaction keeps it atomic); the coordinator's log then names the prepared files and every
  database commits. A database that cannot prepare aborts them all, and the root's `SetComplete` gives
  `mtsErrCtxAborted`. A vote to abort rolls them all back: **an aborted transaction leaves no change in any of the
  databases**;
* a program that ends between the two phases leaves `<file>.lbtx`: the next program that opens the Jet file puts it
  in place when the coordinator's log committed it, and throws it away when not. The log is in `LINBASIC_DTC_LOG`,
  else `~/.local/state/linbasic-studio/dtc` (Linux) or `%LOCALAPPDATA%\LinBASIC Studio\dtc` (Windows);
* `"OLE DB Services=-4"` (or another value without `DBPROPVAL_OS_TXNENLISTMENT`, 2) in a connection string opens a
  connection that is not enlisted.

Microsoft's Jet provider takes no part in COM+ transactions: in VB6, `Open` of a Jet connection inside a transaction
fails with -2147467262 (`E_NOINTERFACE`), and DAO is no part of them; VB6's programs under COM+ use SQL Server (or
another provider of MSDTC) for that. The same program in LinBASIC Studio gives with `.mdb` files the lines VB6 gives
with SQL Server (the test `tests/comp/c_mts54`).

**The catalog: applications, roles, object pooling.** The settings that COM+ keeps in its catalog for a component are
in `<Component>.complus` (an INI file) next to the program - every `*.complus` of its folder, or the files and
folders of `LINBASIC_COMPLUS` - and `lbvc --complus-admin` edits it as Component Services edits COM+'s catalog:

```ini
; Orders.complus - the COM+ application of the component Orders
[Application]
Name = OrdersApp
Activation = Library
AccessChecks = 1                    ; role-based security
AccessChecksLevel = 1               ; 0: of the process, 1: of the process and of the components

[Role Managers]
Users = %USERDOMAIN%\%USERNAME%, OFFICE\anna

[Role Readers]
Users = Everyone

[Component Orders.COrder]
AccessChecks = 1
Roles = Managers, Readers
JustInTimeActivation = 1
Transaction = Required              ; NotSupported, Supported, Required, RequiresNew (else MTSTransactionMode)

[Component Orders.CStock]
ThreadingModel = Both               ; COM+ pools only classes without thread affinity
ObjectPooling = 1
MinPoolSize = 2
MaxPoolSize = 10
CreationTimeout = 5000
```

```sh
lbvc --complus-admin Orders.complus new Orders.vbp          # the creatable classes, their transactions
lbvc --complus-admin Orders.complus role add Managers
lbvc --complus-admin Orders.complus member add Managers 'OFFICE\anna'
lbvc --complus-admin Orders.complus component Orders.COrder AccessChecks=1 Roles=Managers
lbvc --complus-admin Orders.complus                          # shows it, and what COM+ would refuse
lbvc --complus-admin Orders.complus vbs Orders.dll           # the same application in COM+ itself (COMAdmin)
```

* **roles**: with the access checks of the application at the level of its components and those of a component,
  `IsSecurityEnabled` is True, `IsCallerInRole` tells whether the caller (the user of the program, `DOMAIN\user`; on
  Linux the computer's name and the user) is a member of a role - a user, `Everyone`, a group of Windows the user is
  in, a group of the system on Linux; `%USERDOMAIN%`, `%USERNAME%` stand for the user - and a role the application
  has not gives `CONTEXT_E_ROLENOTFOUND` (-2147164148). A call from outside the application into a class whose roles
  have not the caller gives error 70 "Permission denied". `GetSecurityCallContext` gives the caller as COM+ does
  (`Count` 5; `NumCallers` 1, `MinAuthenticationLevel` 6; `DirectCaller`, `OriginalCaller` and `Callers` with
  `AccountName`, `AuthenticationService` 10, `ImpersonationLevel` 2, `AuthenticationLevel` 6; `IsUserInRole`);
* **object pooling**: COM+ pools the objects of a class with `ObjectPooling = 1` and no thread affinity
  (`ThreadingModel = Both`, `Free` or `Neutral`): when the application starts (its first object) it makes
  `MinPoolSize` objects of each pooled class (their `Class_Initialize`); an object comes from the pool (the last one
  put back first) or is made while the class has fewer than `MaxPoolSize` objects, else the request waits
  `CreationTimeout` milliseconds and gives -2147164124 (`CO_E_ACTIVATIONFAILED_TIMEOUT`, "Automation error" and the
  text of COM+); with Just-In-Time activation the object is taken when the client makes it and goes back at each
  `SetComplete` / `SetAbort` - `ObjectControl_Deactivate`, then `ObjectControl_CanBePooled`: True puts it back as it
  is (its fields, without `Class_Terminate`), False ends it (and the pool is made up to `MinPoolSize` again) - and
  the next call takes one again (`Activate`); without it, the object is activated when it is made and goes back when
  the client lets it go. COM+ refuses pooling for an apartment-threaded class, as VB6's classes are
  (`ObjectPoolingEnabled`: 0x8011043F) - so does LinBASIC Studio without `ThreadingModel = Both`, and
  `lbvc --complus-admin` says so.

**On Windows, in COM+ itself:** an ActiveX DLL made for Windows writes the transaction of each class into its type
library as VB6 does, so COM+ gives it to the component when the DLL is installed; inside a COM+ application
`GetObjectContext` is the context of COM+ and the objects are COM+'s (VB6's programs, scripts and LinBASIC
programs use them as VB6's). `lbvc --complus APP` installs the DLL it makes in the COM+ application APP (a library
application; `--complus-server`: a server application) and writes `<dll>.complus.vbs`, the same script for another
computer (`cscript Orders.complus.vbs`, as an administrator; `/remove` removes the application); Component Services
(`dcomcnfg`) does it too. With a catalog of the component (`Orders.complus` next to the project or the DLL) the
script also makes its roles, their members and the settings of its classes:

```sh
lbvc --target win32 --complus Orders Orders.vbp     # Orders.dll and Orders.complus.vbs
```

### Message Queuing (MSMQ)

Project → References → **Microsoft Message Queue 4.0 Object Library** (`mqoa.dll`; versions 1.0 to 3.0 of the
library have the same GUID and are the same reference) is the runtime's own: the reference is never MISSING, and
References, the Object Browser and IntelliSense show its classes (`MSMQQueueInfo`, `MSMQQueue`, `MSMQMessage`,
`MSMQEvent`, `MSMQQuery`, `MSMQTransaction`, the dispensers, `MSMQApplication`, `MSMQManagement` ...), their members
and the constants (`MQ_RECEIVE_ACCESS`, `MQ_DENY_NONE`, `MQMSG_FIRST`, `MQ_ERROR_IO_TIMEOUT` ...).

```vb
Private WithEvents qev As MSMQEvent
Private q As MSMQQueue

Private Sub Form_Load()
    Dim qi As New MSMQQueueInfo, m As New MSMQMessage
    qi.PathName = ".\private$\orders"
    On Error Resume Next
    qi.Create IsTransactional:=False             ' MQ_ERROR_QUEUE_EXISTS the next time
    On Error GoTo 0
    m.Label = "order 1"
    m.Body = "2 x Widget"
    m.Send qi.Open(MQ_SEND_ACCESS, MQ_DENY_NONE)
    Set q = qi.Open(MQ_RECEIVE_ACCESS, MQ_DENY_NONE)
    Set qev = New MSMQEvent
    q.EnableNotification qev, MQMSG_FIRST, 10000
End Sub

Private Sub qev_Arrived(ByVal Queue As Object, ByVal Cursor As Long)
    Dim m As MSMQMessage
    Set m = Queue.Receive(ReceiveTimeout:=0)
    Debug.Print m.Label, m.Body
    Queue.EnableNotification qev, MQMSG_FIRST, 10000
End Sub
```

* **Windows**: the program uses the MSMQ of Windows (Control Panel → Programs → Turn Windows features on or off →
  Microsoft Message Queue (MSMQ) Server) through COM, early and late bound, with its events; what it does and the
  errors it gives are MSMQ's (VB6 oracles VB-TESTS/DEV-67 on Windows 7 32 and 64-bit). DoEvents of a program without
  forms dispatches the messages of its thread, as VB6's DoEvents does: `MSMQEvent` fires `Arrived` and `ArrivedError`
  there. An object of a Persistable class of a LinBASIC ActiveX DLL (registered with regsvr32) gives MSMQ its
  `IPersistStream` - its CLSID and the property stream of `Class_WriteProperties`, the bytes VB6's object writes -, so
  it can be a message's `Body`; MSMQ makes it again with the DLL's class factory when `Body` is read
  (`Class_ReadProperties`; as with VB6, `Class_InitProperties` of an object made by COM fires on its first call, not
  when it is loaded). The runtime's ADO Recordset gives its ADTG the same way (the receiver gets ADO's own Recordset,
  as with VB6). `MSMQApplication.BytesInAllQueues` (a VT_I8) gives VB6's error 458 when it is used.
* **Linux**: the runtime is the queue manager. The private queues of the computer are files of the user, in
  `$LINBASIC_MSMQ_DIR` or `~/.local/share/linbasic-studio/msmq` (a folder for each queue, a file for each message,
  a lock for every change: several programs use a queue at once, and a message is either all there or not at all;
  what a program that ended left in a transaction is undone the next time the queue is used). As MSMQ of a
  computer in a workgroup:
  * path names `.\private$\name` (or the computer's name), format names `DIRECT=OS:`, `DIRECT=TCP:` (this
    computer), `PRIVATE=`, `MACHINE=guid;JOURNAL`, `;DEADLETTER`, `;DEADXACT` and `queue;JOURNAL`; public queues,
    `PUBLIC=` and `MSMQQuery.LookupQueue` give the errors of such an MSMQ (MQ_ERROR_UNSUPPORTED_OPERATION ...);
  * `Create`, `Delete`, `Refresh`, `Update`, `Open` with the access and share modes (`MQ_DENY_RECEIVE_SHARE`
    across programs), `Close`, `Purge`;
  * `Send`, `Receive`, `Peek`, `PeekNext`, `PeekCurrent`, `ReceiveCurrent`, `Reset`: the order of priority and
    arrival, the cursor as MSMQ moves it (and its errors), `ReceiveTimeout`, `WantBody`, `WantDestinationQueue`;
  * transactional queues: `MSMQTransactionDispenser` and `MSMQCoordinatedTransactionDispenser` (Commit, Abort),
    `MQ_SINGLE_MESSAGE`, `MQ_MTS_TRANSACTION` in a transaction of COM+ (the queues are one of its resource managers,
    see [MTS and COM+](#mts-and-com)), `IsFirstInTransaction` / `IsLastInTransaction`, `TransactionId`; a message
    sent with the wrong kind of transaction does not arrive, without an error, as with MSMQ;
  * `EnableNotification` with `MQMSG_FIRST`, `MQMSG_CURRENT`, `MQMSG_NEXT` and a timeout: `Arrived` and
    `ArrivedError` fire in DoEvents and the event loop of the forms, once for each call;
  * `Ack` and `AdminQueueInfo` (the acknowledgements of reaching the queue and of being received, the negative one
    of `MaxTimeToReceive`), `Journal` (`MQMSG_DEADLETTER`: the dead-letter queue) and the journal of a queue,
    `ResponseQueueInfo`, `CorrelationId`, `AppSpecific`, `Priority`, `Delivery`, `Label` ...;
  * `Body`: a String (UTF-16), Integer, Long, Single, Double, Currency, Date, Boolean, Byte, a Byte array (other arrays
    as their bytes), an object of a Persistable class (its CLSID and its property stream - the bytes VB6's object
    writes) and an ADO Recordset (its ADTG), each in the bytes MSMQ keeps; `Body` of a received object makes a new
    object each time (`Class_ReadProperties`);
  * `MSMQApplication` (`Machine`, `PrivateQueues`, `ActiveQueues`, `IsDsEnabled` False ...), `MSMQManagement`.

  **Queues of other computers** (MSMQ's own protocol over TCP, port 1801 - the one Windows' MSMQ speaks):
  * sending: a message to `DIRECT=TCP:address\private$\queue`, `DIRECT=OS:name\private$\queue` (or the path name
    `name\private$\queue`) first goes into an outgoing queue of the user (`q/.out/` of the folder above: `Send`
    returns at once, as with MSMQ); a delivery process of the runtime (one for the computer's queues, started by
    `Send` and ending when nothing is left) opens a session with that computer and sends the messages - express,
    recoverable and transactional ones (a transaction's messages in order, each exactly once: MSMQ acknowledges
    each), with their label, body, priority, `AppSpecific`, `CorrelationId`, `Journal`, `Ack`, the response and
    administration queue (a queue of this computer is named to the other one by this computer's address), the times
    to reach the queue and to be received. A message the other computer has acknowledged leaves the outgoing queue;
    one it cannot reach stays there (the next `Send` tries again; after `MaxTimeToReachQueue` it goes to the
    dead-letter queue, `MQMSG_DEADLETTER`). `PRIVATE=` and `PUBLIC=` format names of other computers need a
    directory service: such messages stay in the outgoing queue;
  * receiving: with `LINBASIC_MSMQ_LISTEN=1` (or an address, `address:port`) in the environment, the first use of
    MSMQ starts the computer's listener (once for the computer's queues: it stays, as the MSMQ service does;
    `LINBASIC_MSMQ_LISTEN_IDLE=seconds` ends it after so long without a session). It takes what the MSMQ of Windows
    - or another Linux computer - sends (`DIRECT=TCP:this-address\private$\queue`) into the private queue of that
    name (it must exist; a transactional message only into a transactional queue, as MSMQ), acknowledges it and
    gives each transactional message its order acknowledgement;
  * the port: `LINBASIC_MSMQ_PORT` (default 1801; the firewall of Windows must let MSMQ's TCP 1801 through, as for
    two Windows computers); `LINBASIC_MSMQ_NETLOG=file` writes the sessions down;
  * checked against Windows 7 32 and 64-bit (VB6 sending and receiving, VB-TESTS/DEV-67): Linux → Windows and
    Windows → Linux, express and transactional, every message once; `tests/comp` `c_mq67net` sends through the
    listener on 127.0.0.2.

  Reading a queue of another computer (remote read) is error MQ_ERROR_REMOTE_MACHINE_NOT_AVAILABLE, as before.
* The errors are MSMQ's: the number (an HRESULT, `&HC00E0003` ...), the class as Source, MSMQ's text (as mqoa.dll
  formats it, on one line); Tools → Error Lookup knows the MQ_ERROR_* values and their names.

### ActiveX Documents

An ActiveX Document DLL or EXE project (Project → Add User Document; File → New Project → ActiveX Document Dll or
ActiveX Document Exe) has user documents: forms that live in a document container. Each user document is a
`.dob` file (its binary data in a `.dox`), and Make writes a `.vbd` file for it next to the program - the file
that opens the document, with its class and, once saved, its properties.

```vb
' UserDocument1.dob of an ActiveX Document DLL
Private Sub UserDocument_InitProperties()
    Text1.Text = "new"
End Sub

Private Sub UserDocument_ReadProperties(PropBag As PropertyBag)
    Text1.Text = PropBag.ReadProperty("Text", "")
End Sub

Private Sub UserDocument_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Text", Text1.Text
End Sub

Private Sub Text1_Change()
    PropertyChanged "Text"                      ' the container asks "save changes?" when it leaves
End Sub

Private Sub cmdNext_Click()
    Hyperlink.NavigateTo App.Path & "\UserDocument2.vbd"
End Sub
```

* **Where they open.** On Linux the program of the project is the document host of LinBASIC: a window with File
  (Open, Close), Go (Back, Forward), Help, a toolbar and an address line, which opens `.vbd` files, web pages (with
  the WebBrowser of the runtime) and links between them; `lbvc MyDocs.vbp` makes it. `MyDocs Doc1.vbd` opens a
  document; without one, the first document of the project (its `.vbd` is made when it is not there). F5 of the IDE
  opens the document of Project → Properties → Debugging → Start component in it (the first document by default). For
  Windows, `lbvc --target win32` (or `win64`) makes the COM server that Internet Explorer opens, as VB6's: `regsvr32
  MyDocs.dll` (an EXE: `MyDocs.exe /regserver`), then open `Doc1.vbd` in Internet Explorer. `lbvc --udoc-host
  --target win32` makes the document host for Windows instead, and an ActiveX Document EXE started with a `.vbd` on
  its command line opens it in the host too. File → Make of the IDE makes on Linux what `lbvc MyDocs.vbp` makes
  (the host program and the `.vbd` files); for Windows the COM server and its `.vbd` files. The documents also open
  in Office Binder (Office 2000: Section → Add, the document's class), as VB6's: the same events, the section saved
  into the `.obd` file and read back, `Parent` the Binder's `Section` object.
* **Menus.** In Internet Explorer the document's menus go into IE's menu bar as VB6 puts them (IE 11): IE's File,
  the menus of `NegotiatePosition` 1 (Left) and 2 (Middle), IE's Go to and Favorites, the menus of 3 (Right), IE's
  Help; 0 (None) is not there, and a document without such menus leaves IE's bar as it is. A top-level menu's Click
  comes when it drops, an item's when it is chosen. Office Binder merges them the same way. The host of LinBASIC:
  File, Left, Middle, Go, Right, Help.
* **The life of the project.** As VB6's, the data of a document project lives as long as its objects: when
  Internet Explorer lets the last document of the project go (another page), the module-level variables and the
  `Static` variables start again, the objects the modules held get their `Class_Terminate`, and `Sub Main` runs
  again before the next document (`tests/forms/f_udoc56l`, VB6's lines). An ActiveX Document EXE, and the host of
  LinBASIC, do the same.
* **The UserDocument object:** the events of VB6 (Initialize, InitProperties / ReadProperties, Resize, Show,
  EnterFocus / ExitFocus, GotFocus / LostFocus, Scroll, Hide, WriteProperties, Terminate, AsyncReadProgress,
  AsyncReadComplete) in VB6's order; `Hyperlink` (`NavigateTo`, `GoBack`, `GoForward`; a relative target gives
  error 691), `Parent` (the container's `IWebBrowser2`; Office Binder's `Section`), `PropertyChanged` and the "save changes?" of the
  container (Yes writes the properties into the `.vbd`, No leaves it, Cancel stays), `AsyncRead` /
  `CancelAsyncRead`, `ScrollBars`, `MinWidth` / `MinHeight`, `HScrollSmallChange` / `VScrollSmallChange`,
  `ContinuousScroll`, `SetViewport` and `ViewportLeft` / `Top` / `Width` / `Height`, the menus with
  `NegotiatePosition`.
* **The `.vbd` file** is an OLE compound file, as VB6 writes it: the class in its root and the properties in its
  `CONTENTS` stream (with `_ExtentX` / `_ExtentY`), byte for byte VB6's but for the class and the time stamp.
  Internet Explorer saves through `IPersistFile`, LinBASIC's host itself.
* **In the IDE:** the user document designer (as the user control's, without a border), its properties
  (ScrollBars, HScrollSmallChange, VScrollSmallChange, ContinuousScroll …), Project → Add User Document (ActiveX DLL
  and EXE projects only), `.dob` files read and written as VB6 writes them (their binary data in a `.dox`, as a
  form's in its `.frx`; a new user document saved as VB6 saves it, byte for byte), and Add-Ins → ActiveX Document
  Migration Wizard, which makes user documents of the forms of a project with VB6's pages, texts and Summary
  Report, with "Comment out invalid code?" checked or not (see [Add-Ins and wizards](#add-ins-and-wizards)).

The tests `tests/forms/f_udoc56n` and `f_udoc56c` (No and Cancel at "save changes?") give the lines of VB6 in
Internet Explorer on Linux; `tests/forms/f_udoc56` (Yes) gives them on Linux (the host), on 32-bit Windows 7 (the
host, the ActiveX Document EXE started with a `.vbd`, and the DLL in Internet Explorer) and on 64-bit Windows 7
(the host, and the 32-bit and 64-bit DLLs in Internet Explorer); the EXE in Internet Explorer gives them but for
one focus event of VB6's own EXE (see [Known differences](#known-differences)). `tests/forms/f_udoc56l` (the life
of the project) gives VB6's lines on Linux and, as a DLL and as an EXE, in Internet Explorer on Windows 7.

### What LinBASIC Studio has itself

These libraries are LinBASIC Studio's own, so they work on Linux and on Windows without anything of
Microsoft installed. A reference to them, or `CreateObject` of one of their classes, uses LinBASIC
Studio's version and not COM:

* DAO, ADO (also ADOR), ADOX and RDO (see [The object libraries](#the-object-libraries))
* the Scripting Runtime: `FileSystemObject`, `Dictionary`, `TextStream`
* the binding and formatting libraries: `BindingCollection`, `StdDataFormat`
* the COM+ Services Type Library: `ObjectContext` (`GetObjectContext`), `SharedPropertyGroupManager`,
  `TransactionContext` (see [MTS and COM+](#mts-and-com))
* on Linux, MSXML (the libraries `MSXML2` and `MSXML`): `DOMDocument` (also `DOMDocument26`, `30`, `40`,
  `60`, `FreeThreadedDOMDocument`, `Microsoft.XMLDOM`) and its nodes, node lists, attribute maps and
  `parseError`, `XSLTemplate`, `XMLSchemaCache`, `XMLHTTP`, `ServerXMLHTTP`, `SAXXMLReader`, `MXXMLWriter`,
  `SAXAttributes`, with no Wine (see
  [XML: MSXML's DOM](#xml-msxmls-dom))
* the classes of the program and of its ActiveX DLL and EXE projects (see [The language](#the-language))

```vb
Dim cat As Object                        ' ADOX of LinBASIC Studio: no MDAC, no Wine
Set cat = CreateObject("ADOX.Catalog")
cat.Create "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "\new.mdb"
```

### XML: MSXML's DOM

On Linux a program has MSXML's DOM of its own, written again for LinBASIC Studio, so it needs no Wine. A
reference to *Microsoft XML, v3.0* (or v2.0, v4.0, v6.0), `New MSXML2.DOMDocument` and
`CreateObject("MSXML2.DOMDocument")` (`.3.0`, `.6.0` …) use it; a `.6.0` object behaves as msxml6 does (its
defaults, texts and errors), the others as msxml3. On Windows the program uses the MSXML of Windows, through COM.

```vb
Dim d As New MSXML2.DOMDocument, n As MSXML2.IXMLDOMNode
d.async = False
If Not d.loadXML("<books><book id='1'>VB6</book><book id='2'>Linux</book></books>") Then
    Debug.Print d.parseError.reason, d.parseError.Line
End If
For Each n In d.selectNodes("//book")
    Debug.Print n.Attributes.getNamedItem("id").Text, n.Text
Next
d.documentElement.appendChild(d.createElement("book")).Text = "More"
d.save App.Path & "\books.xml"
```

* **What there is:** `load`, `loadXML`, `save`, `xml` and `text` as msxml3 writes them (its line breaks and tabs),
  the nodes (elements, attributes, text, CDATA, comments, processing instructions, fragments, entity
  references) and their members, namespaces, `selectNodes` / `selectSingleNode` with XSL patterns (the
  default of `DOMDocument`) or XPath (`setProperty "SelectionLanguage", "XPath"`; the default of
  `DOMDocument40` / `60`), `SelectionNamespaces`, typed values (`dataType`, `nodeTypedValue`), `parseError`
  with msxml3's codes and texts, and the event `onreadystatechange` (`WithEvents`).
* **HTTP:** `XMLHTTP` and `ServerXMLHTTP` (`CreateObject("Microsoft.XMLHTTP")`, `"MSXML2.ServerXMLHTTP"`,
  `New MSXML2.XMLHTTP` …) over libcurl: `open`, `send` (a String, a Byte array, a DOMDocument),
  `setRequestHeader`, `status`, `statusText`, `responseText` (the charset of the reply, a BOM, else UTF-8),
  `responseBody`, `responseXML`, `getResponseHeader`, `getAllResponseHeaders`, `abort`, user and password,
  redirects, `setTimeouts`, `waitForResponse` and the errors of msxml3. One difference: when a server asks for
  a password that `open` did not give, `XMLHTTP` of Windows shows a dialog; LinBASIC Studio's gives the 401.
* **SAX:** `SAXXMLReader` calls the handlers of the program (a class that `Implements IVBSAXContentHandler`,
  `IVBSAXErrorHandler`, `IVBSAXLexicalHandler`, `IVBSAXDTDHandler`) with the events, attributes and locator
  positions msxml3 gives; `parse` (a String, a DOMDocument, bytes) and `parseURL`; `MXXMLWriter` and
  `SAXAttributes`. For example, a class `CBooks` that counts the books of a file:

  ```vb
  ' CBooks.cls
  Implements IVBSAXContentHandler
  Public Count As Long

  Private Sub IVBSAXContentHandler_startElement(strNamespaceURI As String, strLocalName As String, _
                                                strQName As String, ByVal oAttributes As MSXML2.IVBSAXAttributes)
      If strLocalName = "book" Then
          Count = Count + 1
          Debug.Print Count, oAttributes.getValueFromName("", "id")
      End If
  End Sub
  ' ... and the other members of IVBSAXContentHandler, empty: documentLocator, startDocument, endDocument,
  ' startPrefixMapping, endPrefixMapping, endElement, characters, ignorableWhitespace,
  ' processingInstruction, skippedEntity

  ' Module1.bas
  Sub Main()
      Dim reader As New MSXML2.SAXXMLReader, books As New CBooks
      Set reader.contentHandler = books
      reader.parse "<books><book id='1'>VB6</book><book id='2'>Linux</book></books>"
      Debug.Print books.Count & " books"
  End Sub
  ```
* **XSLT:** `transformNode` and `transformNodeToObject` (into a DOMDocument or a Stream-like object),
  `XSLTemplate` / `IXSLProcessor` (`input`, `output`, `addParameter`, `addObject`, `transform`), XSLT 1.0 with
  `xsl:output` as msxml writes it (xml, html, text; its line breaks, indenting and META), `xsl:sort` with msxml's
  collation, `xsl:number`, `format-number`, `key`, `document` (`AllowDocumentFunction`), the `msxsl:` functions of
  6.0, `msxsl:script` in VBScript and JScript (`AllowXsltScript`, through the Script Control) and the WD-xsl of
  3.0 (`http://www.w3.org/TR/WD-xsl`). The engine is LinBASIC Studio's own (no libxslt), so numbers, sorting and
  the texts of the errors are msxml's.

  ```vb
  Dim x As New MSXML2.DOMDocument60, s As New MSXML2.DOMDocument60
  x.async = False: s.async = False
  x.loadXML "<books><book>VB6</book><book>Linux</book></books>"
  s.loadXML "<xsl:stylesheet version='1.0' xmlns:xsl='http://www.w3.org/1999/XSL/Transform'>" & _
            "<xsl:output method='text'/><xsl:template match='/'>" & _
            "<xsl:for-each select='//book'><xsl:sort/><xsl:value-of select='.'/>;</xsl:for-each>" & _
            "</xsl:template></xsl:stylesheet>"
  Debug.Print x.transformNode(s)              ' Linux;VB6;
  ```
* **Validation:** the DTD (the internal and the external subset; `ELEMENT`, `ATTLIST` with ID / IDREF /
  NMTOKEN / enumerations / defaults / `#FIXED`, `ENTITY`: entity reference nodes and default attributes in the
  DOM, `nodeFromID`), XSD with 4.0 / 6.0 (`XMLSchemaCache`: `add`, `get`, `remove`, `namespaceURI`, `length`,
  `addCollection`; the `schemas` property, `xsi:schemaLocation` with `resolveExternals`; simple types with their
  facets, lists and unions, complex types, extension, `xsi:type`, `xsi:nil`, `any`, `key` / `keyref` / `unique`)
  and XDR with 3.0 (`x-schema:` and the cache; the `dt:type` of an element becomes its `dataType`).
  `validateOnParse`, `resolveExternals`, `ProhibitDTD`, `validate`, `validateNode`, `MultipleErrorMessages`, and
  `parseError` with the line, position, `srcText`, `errorXPath` and `allErrors` of msxml3 and msxml6:

  ```vb
  Dim c As New MSXML2.XMLSchemaCache60, d As New MSXML2.DOMDocument60
  c.Add "urn:books", App.Path & "\books.xsd"
  Set d.schemas = c
  d.async = False
  If Not d.Load(App.Path & "\books.xml") Then
      Debug.Print d.parseError.reason, d.parseError.Line, d.parseError.errorXPath
  End If
  ```
* **Not in it:** other classes of the library (`MXHTMLWriter`, `MXNamespaceManager` …) are made through COM
  (Wine), as other libraries. A program that needs the MSXML of Wine instead is compiled with `LBVC_MSXML=com` and run with
  `LINBASIC_MSXML=com`.
* As in VB6, MSXML's objects take no named arguments: `d.createNode(Type:=1, ...)` is error 448.

### COM on Linux: Wine

On Linux, the COM objects run in Wine, which you install yourself (`sudo apt install wine`).
A small Windows program of LinBASIC Studio, `lbcomhost.exe`, runs in Wine. It makes the objects
there and carries out the calls of the program, its events and its errors. The program itself
stays a Linux program, so the examples above run on Linux unchanged.

* **File → Make** copies `lbcomhost.exe` next to the program, and warns that the program needs Wine.
  Give that file with the program.
* **Which Wine and which prefix**, the first that is set:
  1. a file `<program>.wine` next to the program, so a program can carry its own prefix. A relative
     path is relative to the program's folder:

     ```
     wine=/usr/bin/wine
     prefix=wineprefix
     ```

  2. **Tools → Options → Environment → Objects of COM (Wine):** the Wine program and the prefix, for
     all programs (`~/.config/linbasic-studio/comhost.conf`)
  3. `WINEPREFIX`, else `~/.wine`
* **What is there:** Wine has its own VBScript, JScript, RegExp, MSXML (SAX, XMLHTTP), Script Control and
  WScript.Shell, so the examples of this section work in a new prefix. Other libraries of Windows can
  be installed in the prefix (for example with `winetricks`), and they are used too. So can the programs
  whose objects the program uses (Excel, Word), if they are installed in the prefix.
* **A 32-bit prefix:** `lbcomhost.exe` is a 32-bit program, as the programs of VB6 are, so it uses the
  32-bit libraries. Some `winetricks` packages install only into a 32-bit prefix (`mdac28`, `jet40` …).
  Make one and install them there:

  ```sh
  WINEARCH=win32 WINEPREFIX=~/.wine32 wineboot
  WINEPREFIX=~/.wine32 winetricks <package>
  ```

  Then choose `~/.wine32` in Tools → Options, or in `<program>.wine`.
* **ActiveX controls and the OLE container** need the windows of Windows inside the form, so on Linux
  they are boxes with their names. The objects without a window (most libraries) work.

### What is not supported

* on Linux, ActiveX controls of other `.ocx` files and the OLE container control: they are shown as a box (a
  placeholder) and are not run; build the program for Windows to use them (see
  [ActiveX controls of other .ocx files](#activex-controls-of-other-ocx-files) and
  [The OLE container control](#the-ole-container-control))
* on Linux, the members of an interface that only a `Declare` could pass (records, `void *`): the objects are
  in Wine, another process, so such a call is error 430
* COM servers on Linux

## IIS Applications (WebClasses)

An IIS Application (File → New Project → IIS Application, or Project → Add WebClass in an ActiveX DLL project) is
an ActiveX DLL with WebClasses: designers (`.Dsr`, all text, as VB6 writes them) whose WebItems answer the
requests of a web browser. An **HTML Template WebItem** sends a template - an `.htm` file copied into the project's
folder - with its `WC@` tags replaced by its `ProcessTag` event (`ReScanReplacements`, `TagPrefix`); a **Custom
WebItem** writes its page with `Response.Write`. The tags of a template with a URL (`A HREF`, `FORM ACTION`, `IMG
SRC` ...) can be connected to a WebItem or to a custom event of their item; in the template their URL becomes the
WebClass's own (`WebClass1.ASP?WCI=Page2&amp;WCU`), and a request of it runs that item's `Respond` or that event.

**The designer** is VB6's: the tree of the WebClass (HTML Template WebItems with the events of their tags, Custom
WebItems with their custom events), the tags of a template on the right (Tag, Attribute, Target, HTML Context),
Add HTML Template... (the file copied next to the project, an item `Template1`, `Template2` ... to rename; a form
without `METHOD=POST` gets it, with VB6's message), Add Custom WebItem, Add Custom Event (`Event1` ...), Edit HTML
Template... (`LBSTUDIO_HTML_EDITOR`, else the desktop's editor of `.htm`), Refresh HTML Template, Rename, Delete, Cut
/ Copy / Paste of a Custom WebItem (with its custom events; the copy is `WebItem<n>`), Start IIS / Stop IIS (the web
server of LinBASIC with the project, without a browser), and on a tag Connect to Custom Event (the event is named
after the tag - `Img1Src`, `Img1LowSrc`, `Applet1Code` for the kinds with several attributes), Connect to WebItem
(VB6's "Connect To WebItem" dialog), Disconnect and View Code. The tags listed are VB6's: those of the body - `A`
`HREF`, `FORM` `ACTION`, `IMG` `SRC` / `DYNSRC` / `LOWSRC` / `USEMAP`, `AREA`, `BGSOUND`, `FRAME`, `IFRAME`, `SCRIPT`,
`EMBED` `SRC`, `OBJECT` / `APPLET` `CODE`, `BODY` / `TABLE` / `TD` / `TH` `BACKGROUND`, `INPUT` `SRC` - with VB6's
`TagType` in the `.Dsr` (0 to 20), a tag without a name being `<Kind><n>` among the tags of its kind without one.
The copy of a template in the project's folder is written as VB6's designer writes it through MSHTML (Internet
Explorer 11's way: `<A href="..." >`, the attributes of `IMG` in MSHTML's order, `METHOD="post"`, the end tags of
the body in capitals and the ones MSHTML adds, a fragment put into `<HTML><HEAD><TITLE></TITLE></HEAD><BODY>` ...). The Properties window shows the WebClass ((Name), NameInURL, Public, StateManagement) and
the WebItem chosen ((Name), ReScanReplacements, TagPrefix); the code window has the WebClass and each WebItem with
their events (`Respond`, `ProcessTag`, `UserEvent` and the custom ones). **F5** runs the project in LinBASIC's web
server on a free port of `127.0.0.1` (`LBSTUDIO_WEBCLASS_PORT`: a port of your own), one request at a time on the
debugger's thread as VB6's IDE runs them, and opens the page of Project Properties → Debugging → Start component
(`http://127.0.0.1:<port>/<project>/WebClass1.ASP`) in the browser; End stops it. **File → Make** on Linux writes
the server program and the `.asp` of each WebClass (the same bytes as VB6's Make); for Windows, the COM DLL and the
`.asp` files.

**At run time** the WebClass has VB6's members and events: `Request`, `Response`, `Session`, `Application`,
`Server` (as ASP's objects, with their collections, cookies with keys, `Response.Redirect` with IIS's "Object
moved" page, `Buffer`, `Flush`, `Clear`, `End`, `Expires`, `CacheControl`, `Charset`, `Status`, `BinaryWrite`,
`Server.URLEncode` / `HTMLEncode` / `MapPath` ...), `BrowserType`, `NextItem`, `URLData`, `URLFor`, `Name`,
`NameInURL`, `StateManagement`, `ReleaseInstance`, `Error`, the events `Initialize`, `BeginRequest`, `Start`,
`EndRequest`, `FatalErrorResponse`, `Terminate`, and for each WebItem `Respond`, `ProcessTag`, `UserEvent`,
`WriteTemplate`, `ReScanReplacements`, `TagPrefix`. `WCI`, `WCE` and `WCU` of the URL choose the WebItem, its event
and the `URLData`, as VB6's runtime; its errors (9000 to 9016: "URL contains invalid WebItem", "Corresponding
close tag ... not found", "Cannot set NextItem ...") and ASP's error page (`Microsoft VBScript runtime error
'800a0005'` ..., status 500) are VB6's and IIS's. A `wcRetainInstance` WebClass lives in its `Session` until
`ReleaseInstance`.

**On Linux** the program `lbvc` makes of the project is its web server:

```sh
lbvc Shop.vbp                       # ./Shop (the server) and WebClass1.ASP next to it
./Shop -p 8080 -a /shop -r ~/shop   # http://127.0.0.1:8080/shop/WebClass1.ASP
./Shop -f 127.0.0.1:9000 -a /shop   # FastCGI on a port (or -f /run/shop.sock: a Unix socket)
```

Options: `-p PORT` (HTTP, default 8080), `-b ADDRESS` (default `127.0.0.1`; `0.0.0.0` for every interface), `-r
FOLDER` (the application's folder: the `.asp` files, the templates, the other files; default the program's
folder), `-a /PATH` (the virtual folder, as IIS's application: the `/shop` of `/shop/WebClass1.ASP`), `-f
[SOCKET]` (FastCGI instead of HTTP; without SOCKET the socket the web server gives, as `mod_fcgid` does), `-q`
(quiet), `-t COUNT` (requests at once, default 25 - ASP's threads per processor; `-t 1`: one at a time in one
process). As IIS with VB6's DLL, requests run at the same time and each "thread" has its own copy of the project's
data: the server is a master process that gives each connection to a worker - a copy of the program (`fork` on
Linux, the program started again on Windows) made when the others are busy - which serves its requests one after
another with its own module variables. The `Application` is the master's (its values - numbers, strings, dates,
arrays - go between the processes; `Application.Lock` makes the others wait, the end of a request unlocks; an object
cannot be kept there, as in ASP), and a `Session` stays with the worker that began it (its requests one at a time,
as ASP's). The other files of the folder (pictures, `.htm`) are sent as they are. Behind **nginx**:

```nginx
location /shop/ {
    include fastcgi_params;
    fastcgi_pass 127.0.0.1:9000;      # or unix:/run/shop.sock
}
```

and behind **Apache** (`mod_proxy_fcgi`):

```apache
ProxyPass "/shop/" "fcgi://127.0.0.1:9000/shop/"
# a Unix socket: ProxyPass "/shop/" "unix:/run/shop.sock|fcgi://localhost/shop/"
```

The data of the request comes from the FastCGI parameters (`REQUEST_URI`, `QUERY_STRING`, `HTTP_*`, `CONTENT_TYPE`,
`REMOTE_ADDR` ...), the headers of the response go back with `Status:`. `lbvc --webserver --target win32` makes the
same server program for Windows (`Shop.exe -p 8080 ...`).

**On Windows with IIS** the project is the COM DLL VB6 makes, and IIS runs it with VB6's `.asp` files:

```sh
lbvc --target win32 Shop.vbp        # Shop.dll (a COM server) and WebClass1.ASP
```

Copy the DLL, the `.asp` files and the templates into the folder of an IIS application, register the DLL
(`regsvr32 Shop.dll`), and turn on ASP in IIS. The `.asp` creates `WebClassRuntime.WebClassManager`: VB6's WebClass
runtime (`mswcrun.dll`, 32-bit: its `MSWcRun.CAB` installs it into `SysWOW64` on 64-bit Windows) where it is there -
a 32-bit DLL of LinBASIC in an application pool with `enable32BitAppOnWin64`, as VB6's; and `lbvc --target win64`'s
DLL in a 64-bit pool registers a manager of its own under the same name (only where no manager is registered; it
goes again with `regsvr32 /u` of that DLL). LinBASIC's DLL gives IIS the interface VB6's runtime calls
(`IProcessWebClass`), keeps a `wcRetainInstance` WebClass in the `Session` as VB6's, and is apartment-threaded as
VB6's: each thread of IIS that makes its objects gets its own copy of the project's data (a copy of the DLL file in
`%TEMP%\LinBASIC-apt`, loaded for that thread; the copies an ended process left are removed by the next one;
`LINBASIC_APT_COPIES=0`: one copy, the requests one at a time). The same holds for every ActiveX DLL without forms
that LinBASIC makes for Windows with mingw-w64 (not one tcc made: its runtime is the shared `vbrt.dll`).

The tests: `tests/web` makes the oracle project (VB-TESTS/DEV-57: a WebClass with two templates and a custom
WebItem, and a `wcRetainInstance` one) and asks its server the 75 requests VB6's DLL was asked under IIS 7.5 on
Windows 7 - every response (status, headers, cookies, redirects, error pages, body) is VB6's, normalized only for
the date, the server's name and the session cookie's value; the same through FastCGI. The same 75 requests gave
VB6's responses from LinBASIC's server program on Windows 7 32-bit and from LinBASIC's DLL under IIS 7.5 there.
Phase 57b: the same 75 requests under IIS 7.5 of Windows 7 64-bit - VB6's DLL (32-bit pool), LinBASIC's win32 DLL
(32-bit pool, VB6's `mswcrun.dll`) and win64 DLL (64-bit pool, LinBASIC's manager), LinBASIC's server programs
(win32 / win64) on both VMs, and F5 of the Windows IDE (tcc) on both: all VB6's responses. `tests/web` `thr57`: the
oracle Thr57 (VB-TESTS/DEV-57/thr: a module counter, the first request of each thread, an `Application` counter, 8
requests at once) - VB6's DLL under IIS runs them on several threads at once, each thread counting its own requests
and the `Application` counting them all; LinBASIC's server (and its DLLs under IIS, 32 and 64-bit) shows the same.
`tests/ide` `t_webclass57`: the template, the designer (the copies of seven templates as VB6 writes them, the tags
and `TagType` of every kind, the events' names, Cut / Copy / Paste, Start IIS / Stop IIS), F5 and Make.

## DHTML Applications

A DHTML Application (File → New Project → DHTML Application, or Project → Add DHTML Page in an ActiveX DLL project)
is an ActiveX DLL whose pages are HTML pages with VB code behind them: each page is a designer (`.Dsr`, with the
page's HTML in a `.dsx` file, or in an `.htm` file of its own - `SourceFile`), and its code handles the events of the
page and of its elements as Internet Explorer raises them. Make writes the DLL and an `.htm` for each page (the
page's HTML with the `<OBJECT>` of its class right after `<BODY>`, as VB6's Make writes it: `BuildFile`, else
`<Project>_<Page>.htm`); the page opened in Internet Explorer creates the object of its class, and the class runs as
long as the page is shown.

```vb
' DHTMLPage1 of a DHTML Application: a button Button1 and a text field TextField1 on the page
Private Sub DHTMLPage_Load()
    Document.title = "Hello"
End Sub

Private Function Button1_onclick() As Boolean
    TextField1.value = "clicked"
    Button1_onclick = True          ' False: the browser does not do what the click does (a link, a submit ...)
End Function
```

**The designer** is VB6's DHTML Page Designer: the tree of the page's elements on the left (Document, then the
elements - not SCRIPT, META, NOSCRIPT, HTML, HEAD and the comments - as VB6 labels them: the ID in bold, the tag and
the element's text, at most 48 characters - `Button1 INPUT ()`, `BODY (Hello)`; Show Details shows the tags in the
page), the page on the right,
edited where it is shown - in Qt WebEngine (Chromium) in design mode, as VB6's designer edits it in Internet
Explorer's MSHTML: in the AppImage (PyQt6-WebEngine, the Python module of its Qt WebEngine), in the IDE of Windows
(Qt WebEngine 5.15 of PyQtWebEngine for its PyQt5, Windows 7 included: Chromium 83, with Mesa's software OpenGL where
the computer has no OpenGL 2) and from source with PyQt6's Qt WebEngine module (Debian / Ubuntu:
`python3-pyqt6.qtwebengine`); as HTML text where the IDE's PyQt has no Qt WebEngine module or with
`LBSTUDIO_DHTML_ENGINE=source` - and the
toolbars of VB6: Paragraph Style (Normal, Formatted, Address, Heading 1 to 6, the lists ...), the font and its size,
Bold, Italic, Underline, the alignments; Properties (Save Mode: the HTML in the project, or in an external file -
`SourceFile`, read again when another program changes it), Launch Editor (the external file in
`LBSTUDIO_HTML_EDITOR`, else the desktop's editor of `.htm`), Wrap selection in `<SPAN>` / `<DIV>`, Make selection into
link, Table (insert a table, a row, a column, a cell; delete a row, a column), Show Table Borders, Absolute Position
(the element chosen positioned where it is), Absolute Position Mode (the new elements placed where they are dropped)
and Order (Bring to Front, Send to Back ...). The HTML tab of the Toolbox is in the designer: VB6's 16 tools - Button,
SubmitButton, ResetButton, TextField, TextArea, PasswordField, Option, Checkbox, Select, Image, Hyperlink,
HorizontalRule, FileUpload, HiddenField, InputImage, List - each inserting the HTML VB6's designer inserts - its
templates, with their two spaces where there is no style: `<input type="button"  name="Button1" id="Button1"
value="Button1">` - with VB6's ID (the tool's name and the first number not on the page), where the page is clicked
or (a double click on the tool) at the caret; in Absolute Position Mode VB6's style (`STYLE="Position: absolute;
left: 50 px; top: 300 px;"`, with `Width: 100 px; Height: 30 px;` before it when the element is drawn; not for the
Hyperlink). The Properties window shows the page ((Name), AsyncLoad, BuildFile, id, Public, SourceFile), the
document (`HTMLDocument`, its events included) or the element chosen as VB6 shows it (`Button1 DispHTMLInputElement`: `(Id)` -
unique on the page -, then in alphabetical order each property of the element's dispinterface that can be read and
written and is not an object, an event, `innerHTML`, `innerText`, `outerHTML`, `outerText` or `lang`, as the
Internet Explorer of Tools → Options has them: IE 11 more - `aria...`, `textContent` ... - than IE 7). A property is
written into the page as VB6's designer writes it (`disabled` True: `disabled`; `tabIndex`: `tabIndex=1`); those of
the element's state (`scrollTop`, `selectedIndex`, `textContent` ...) are shown and not changed. With Save Mode
"Save HTML in an external file" (New... or Open...) the page's `SourceFile` and, when it is empty, its `BuildFile`
are that file: New keeps the page and writes it there at Save, Open loads the file; the project then has no `.dsx`
(Save deletes it) and the `.Dsr` no `HTMLDocument` line; when another program changes the file the designer asks
"Reload changed HTML file?"; back to "Save HTML as part of the VB project", `SourceFile` and `BuildFile` are emptied
and the `.dsx` is written again (the file stays). Launch Editor without a `SourceFile` says so, as VB6. The code
window has
`DHTMLPage`, `BaseWindow`, `Document` and every element with an ID, with the events of MSHTML's event interfaces; an
event that returns a value (`onclick`, `onkeypress`, `onsubmit` ...) is a `Function ... As Boolean`, as VB6 writes
it. The `.Dsr` is written as VB6 writes it and the `.dsx` as VB6's designer saves it through MSHTML (Internet
Explorer's classic serialization: `<HTML>`, `<P>` and the other tags in capitals, a line break before a block,
attributes quoted only where they must be; the start tags of the page's source kept as they are written - quotes,
spaces, order -, except what MSHTML writes anew: a `TEXTAREA`, `type="text"` dropped, a style in IE's order and
capitals); a page that was not changed keeps its bytes. VB6's designer saves the page through the Internet Explorer
of the computer: Tools → Options → Environment → DHTML Page Designer chooses IE 11 (Windows 7 and later, the default)
or IE 7 (Windows XP: the `DOCTYPE` kept, a `META` of the code page and one of the `GENERATOR` added to a new page's
head, styles as `LEFT: 50px; WIDTH: 100px; ...`); `LBSTUDIO_DHTML_IE`=7 or 11 does the same. VB6 opens and makes the
projects of LinBASIC Studio, and LinBASIC Studio opens VB6's. **F5** shows the page of Project Properties → Debugging
→ Start component (on Linux in the program that shows the pages; in the IDE of Windows the DLL is made in a
temporary folder, registered, and the page opened in Internet Explorer - in the 64-bit IDE the 64-bit
`iexplore.exe` in a process of its own, IE 11's 64-bit tab: `TabProcGrowth` of the user is 0 while IE starts and is
given back after it, nothing of the computer's is changed; without a 64-bit IE, or with `LBSTUDIO_DHTML_IE64`=0,
Windows' HTML Application host `mshta.exe`; `LBSTUDIO_DHTML_BROWSER`: a program of your own). F5 of an ActiveX
Document project in the IDE of Windows makes its DLL and `.vbd` the same way and shows the document. **File →
Make** on Linux writes the program and the `.htm` of each
page; for Windows the DLL and the pages.

**At run time** the page's class has VB6's members: `Document` (the page's `HTMLDocument`), `BaseWindow` (its
`HTMLWindow2`), `DHTMLEvent` (the `event` object of the event being handled; outside an event error 13, as VB6), and
each element with an ID by its ID (`Button1.value`, `P1.innerText`, `Div1.style.color`), as typed objects of MSHTML
(early bound on Windows, with MSHTML's DISPIDs and interfaces). The events: `DHTMLPage_Initialize`, then
`DHTMLPage_Load` when the page's object is made - while the page loads (`readyState` "interactive"): an element
after the object is not there yet (error 424), as in VB6 -, the element events (`Button1_onclick` ...) and those of
`Document` and `BaseWindow`, a `Document_onclick` after the element's (bubbling; `DHTMLEvent.cancelBubble` stops it,
`DHTMLEvent.returnValue = False` or a `Function` that returns `False` cancels what the browser does next: the check
of a checkbox, a link, a submit), then `DHTMLPage_Unload` and `DHTMLPage_Terminate` when the browser leaves the page.
The module-level variables keep their values from page to page while the browser runs. An error the code does not
handle shows VB6's "Run-time error" message box, titled with the project's name, and the page's events stop.
`PutProperty` / `GetProperty` (the `modDHTML` of the template - LinBASIC Studio's own module, with the behaviour of
VB6's) keep values for the other pages in the page's cookies. `BaseWindow.navigate` of a relative address is error
-2147024891 "Access is denied." as in Internet Explorer 11 (`Document.location.href` and an absolute address work).

**On Linux** the program `lbvc` makes of the project shows its pages - Chromium (Qt WebEngine, as the WebBrowser
control of Phase 34) with the window of a browser (Back, Forward, Refresh, the address):

```sh
lbvc DHTMLProject.vbp               # ./DHTMLProject and DHTMLProject_DHTMLPage1.htm next to it
./DHTMLProject                      # the first page (Project Properties → Debugging → Start component)
./DHTMLProject Other.htm            # another page
```

The page's objects are those of Internet Explorer 11 for the VB code: an emulation of IE 11's DOM over Chromium's
(`document.all` with its comments, `documentMode` 11, `TypeName` of IE's objects - `HTMLDocument`,
`HTMLInputElement`, `DispHTMLStyle`, `DispCEventObj`, `JScriptTypeInfo` -, `innerHTML` and `outerHTML` written as IE
11 writes them, the attributes in IE's order, `srcElement`, `returnValue`, `cancelBubble`, `fireEvent`,
`createEventObject`, `currentStyle`, `navigate`, `readyState`, `document` of an element, `sourceIndex`,
`uniqueID`, `canHaveChildren`, `removeNode`, `swapNode`, `replaceNode`, a style's `pixelLeft` / `pixelTop` /
`pixelWidth` / `pixelHeight` and `posLeft` ...); the calls go to the page synchronously, so the code runs while the
page waits, as in IE, and the `onfocus` / `onblur` that the code's `focus()` or `blur()` raises come after that code,
as IE raises them. Cookies (`PutProperty`) with `Expires` are kept from run to run, as IE keeps them on disk, in a
file of the program's own (`~/.local/share/LinBASIC/dhtml-cookies/<Project>-<8 hex digits>.txt`); those without
last while the program runs. **For Windows**, `lbvc --target win32` (or `win64`) makes the DLL VB6 makes
(the page object is a control Internet Explorer creates: `IOleObject`, `IObjectWithSite`, `IObjectSafety`, the
events through MSHTML's connection points), and Make writes the pages next to it: register the DLL (`regsvr32
DHTMLProject.dll`) and open a page in Internet Explorer (a page of the computer with an ActiveX object shows IE's
"Allow blocked content" bar, as with VB6's DLL; a 64-bit DLL needs IE's 64-bit tabs, `TabProcGrowth`=0).

The tests: `tests/dhtml` (`d61_events`, `d61_dom`, `d61_nav`, `d61_samples`, `d61b_ie`) give the lines VB6's DLL
gave in Internet Explorer 11 on Windows 7 (VB-TESTS/DEV-61 and DEV-61b: the events, their order, cancelling, bubbling, `DHTMLEvent`,
the DOM and its `TypeName`s, `innerHTML`, styles, forms, tables, navigation between pages with `Unload` /
`Terminate`, module data across pages, `PutProperty` / `GetProperty`, the errors, pages like the DHTML samples of
VB6's MSDN, the focus events after the code and the members of IE's DOM of part 2) on Linux, and the same from LinBASIC's win32 DLL in IE 11 on Windows 7 32-bit and from its win32 and
win64 DLLs in IE 11 on Windows 7 64-bit (the 32-bit tabs; the 64-bit ones with `TabProcGrowth`=0); `tests/ide` `t_dhtml61`:
the template (VB6's new project), the designer, the Properties window, the code window, F5, Make, Save Mode, VB6's
saved page kept byte for byte and changed as VB6's designer writes it, and the designer without Qt WebEngine;
the tools' HTML, the tree's labels, the Properties window, `SourceFile` and a page saved as with IE 7 (Phase 61 part
2); on Windows `t_dhtml61w` (the designer of Qt WebEngine where the package has it, F5 in IE), `t_udoc61w` (F5 and
Make of an ActiveX Document) and `t_dhtml61w64` (the 64-bit IDE: F5 in IE 11's 64-bit process). `t_dhtml61` run by
the IDE of the AppImage checks that it is WYSIWYG there (Phase 61 part 3).

## DDE

Dynamic Data Exchange links a control of one program to an item of another program, as VB6 does it:
the `Link…` properties, methods and events of TextBoxes, Labels, PictureBoxes and forms. Existing VB6
programs that use DDE work without changes:

* **On Windows** LinBASIC Studio uses DDEML, the DDE of Windows, as VB6 does. Its programs exchange data
  with VB6's programs in both directions, and with other DDE programs (Excel, Word …) through the same
  messages.
* **On Linux** LinBASIC Studio programs exchange data with each other over local sockets, with the same
  properties, events and errors.

These were checked against VB6 on Windows 7, with every pair of source and destination: VB6 with
VB6, LinBASIC Studio with LinBASIC Studio, and each with the other. They give the same results, event
for event.

### A destination: a control linked to another program

`LinkTopic` is `Application|Topic`, `LinkItem` is the item, and `LinkMode` opens the link:

```vb
Private Sub Form_Load()
    txtPrice.LinkTopic = "Excel|Sheet1"       ' Application|Topic
    txtPrice.LinkItem = "R1C1"                ' a cell of the sheet
    txtPrice.LinkMode = vbLinkAutomatic       ' 1: the data now, and every change
End Sub

Private Sub txtPrice_Change()
    lblStatus.Caption = "Excel says " & txtPrice.Text
End Sub
```

| `LinkMode` | What the link does |
| --- | --- |
| `vbLinkNone` (0) | no link; setting it ends the conversation (`LinkClose`) |
| `vbLinkAutomatic` (1) | the data now, then each change of the source (`Change`) |
| `vbLinkManual` (2) | data only when the program asks for it: `LinkRequest` |
| `vbLinkNotify` (3) | `LinkNotify` when the data changes; `LinkRequest` gets it |

The methods of a linked control:

* `LinkRequest` gets the item now.
* `LinkPoke` sends the control's text (or picture) to the item.
* `LinkExecute "[command]"` asks the source to run a command.
* `LinkTimeout` is how long a method waits, in tenths of a second. The default is 50 (5 seconds); -1 waits
  as long as it takes.

A link set in the Properties window, or pasted with **Edit → Paste Link**, opens when the form loads,
before `Form_Load`.

### A source: a form that other programs link to

A form whose `LinkMode` is `1 - Source` is a topic, under the name in its `LinkTopic`. Its TextBoxes,
Labels and PictureBoxes are the items, by name (`txtData`, or `txtArr(1)` in a control array). The
application name is the program's `App.Title`, the Title of the project.

```vb
' Form1: LinkMode = 1 - Source, LinkTopic = "Prices" in the Properties window
Private Sub Form_LinkExecute(CmdStr As String, Cancel As Integer)
    Select Case CmdStr
    Case "[reset]"
        txtData.Text = "0"                    ' every Automatic link of txtData gets "0"
        Cancel = False                        ' done; Cancel left True: the destination gets error 285
    End Select
End Sub
```

Another program links to it with `LinkTopic = "MyApp|Prices"` and `LinkItem = "txtData"`. A TextBox or
Label sends each change to its Automatic links. A PictureBox sends its picture when `Picture` is set, and
with `LinkSend` after drawing in it.

### Events

| Event | Of | When |
| --- | --- | --- |
| `LinkOpen(Cancel)` | a control | before its conversation opens; `Cancel = True` does not open it |
| `LinkOpen(Cancel)` | a source form | a destination opened a conversation; `Cancel = True` ends it |
| `LinkClose` | both | the conversation ended (on the other side, or `LinkMode = 0`) |
| `Change` | a control | an Automatic link brought data (not the data of `LinkRequest`) |
| `LinkNotify` | a control | a Notify link's data changed |
| `LinkExecute(CmdStr, Cancel)` | a source form | a destination's `LinkExecute` |
| `LinkError(LinkErr)` | both | an error with no code running, e.g. 6 after the source's `LinkMode = 0` |

### Errors

| Error | When |
| --- | --- |
| 282 | No foreign application responded to a DDE initiate: no program with that name and topic, or the source ended the conversation |
| 285 | Foreign application won't perform DDE method or operation: an item it does not have, a command it refused |
| 286 | Timeout while waiting for DDE response (`LinkTimeout`) |
| 293 | DDE method invoked with no channel open (`LinkMode` is 0) |
| 380 | `LinkMode` out of range |
| 382 | a form's `LinkMode` set to 1 at run time when it was 0 in the form |

As in VB6:

* A program does not answer its own links (282).
* An Automatic link to an item the source does not have gives error 285 and stays as a Manual link.

### Paste Link and the clipboard

`Clipboard.SetText "MyApp|Prices!txtData", vbCFLink` puts a link on the clipboard, and
`Clipboard.GetText(vbCFLink)` reads one (on Windows this is the clipboard format "Link", which Excel's Copy
also writes). In the IDE, **Edit → Paste Link** puts the link on the clipboard into the selected TextBox,
Label or PictureBox: its `LinkTopic` and `LinkItem`, and `LinkMode` 1 - Automatic.

### DDE on Linux

The programs of LinBASIC Studio find each other through sockets in `$XDG_RUNTIME_DIR/linbasic-dde` (or
`/tmp/linbasic-dde-<user>`). Each source program has one socket, named after its `App.Title`. Programs of
other users, and Windows programs running in Wine, are not reached. Text is sent as Unicode, and pictures
as bitmaps.

## Microsoft Agent

The Microsoft Agent control (`AgentObjectsCtl.Agent`, Project → Components: *Microsoft Agent Control 2.0*)
puts animated characters on the desktop: they move, play animations, speak in word balloons, think, and
listen for spoken commands. Programs written for it in VB6 run without changes, on Linux and on Windows.
LinBASIC Studio has the control itself and does not need Microsoft Agent installed.

* **Characters.** LinBASIC Studio ships no characters. It reads the character files you have: `.acs` files
  (Agent 2 and Agent 1.5), and `.acf` files with their `.aca` animations. `Characters.Load "Merlin",
  "merlin.acs"` looks for the file in these places, in this order:
  * the folders in `LINBASIC_AGENT_CHARS`;
  * on Windows, `%WINDIR%\msagent\chars`;
  * on Linux, `~/.local/share/linbasic-studio/windows/msagent/chars`, the `msagent\chars` folder of the
    Windows folder that LinBASIC Studio's programs see, so programs that list that folder find the characters;
  * the folder of the program.

  In the IDE, *Tools → Options → Environment → Agent characters* sets the folder for the programs you run
  from the IDE.
* **Requests and events** work as in Agent 2.0:
  * `Show`, `Hide`, `Play`, `MoveTo`, `GestureAt`, `Speak`, `Think`, `Wait`, `Interrupt`, `Stop` and `StopAll`;
  * the `Request` objects, with their IDs, statuses and error numbers;
  * the events, in the same order as Agent's: `RequestStart` / `RequestComplete`, `Show` / `Hide`, `Move`,
    `Bookmark`, `BalloonShow` / `BalloonHide`, `Click`, `DragStart` …;
  * the word balloon, with its fonts, colours and pacing.
* **Speech.** On Windows, characters speak with the SAPI 5 voices of the system (as Agent 2 does on
  Windows 7 and later). On Linux they speak with `espeak-ng`, if it is installed. A recorded `.wav` given
  to `Speak` is played on both systems.
* **Commands.** Right-clicking a character opens its menu: "Open Voice Commands Window", "Hide", and the
  program's `Commands`. A command chosen there raises the `Command` event. The Voice Commands window and
  `CommandsWindow` work as in Agent.
* **Voice input.** `Listen`, the listening key (Scroll Lock) and the `Voice` grammar of the commands
  (`[optional] words`, `(one | another)`) work as in Agent. On Windows the program listens with the speech
  recogniser of the system (SAPI 5). On Linux it uses CMU PocketSphinx, if `libpocketsphinx` and its
  `en-us` model are installed, and records with `parec`, `pw-record` or `arecord`. The listening key works on
  X11. `LINBASIC_AGENT_SR=none` turns voice input off.

All of this was checked against VB6 with Agent 2.0 on Windows 7: the same programs give the same events,
statuses and errors with LinBASIC Studio, on Linux and as Windows programs.

An example, with an Agent control `Agent1` on a form and the character `merlin.acs` in one of the folders
above:

```vb
Private Merlin As IAgentCtlCharacterEx
Private ReqDone As IAgentCtlRequest

Private Sub Form_Load()
    Agent1.Characters.Load "Merlin", "merlin.acs"
    Set Merlin = Agent1.Characters("Merlin")
    Merlin.LanguageID = &H409
    Merlin.Commands.Caption = "Merlin"
    Merlin.Commands.Add "Time", "What time is it?", "(time | what time is it)"
    Merlin.Commands.Add "Bye", "Goodbye", "[good] bye"
    Merlin.MoveTo 400, 300
    Merlin.Show
    Merlin.Play "Greet"
    Merlin.Speak "Hello! Right-click me, or press Scroll Lock and speak."
End Sub

Private Sub Agent1_Command(ByVal UserInput As Object)
    Select Case UserInput.Name
    Case "Time"
        Merlin.Play "Explain"
        Merlin.Speak "It is " & Format$(Now, "h:nn") & "."
    Case "Bye"
        Merlin.Play "Wave"
        Set ReqDone = Merlin.Hide
    End Select
End Sub

Private Sub Agent1_RequestComplete(ByVal Request As Object)
    If Request Is ReqDone Then Unload Me
End Sub
```

## DirectX 7

Programs that use *DirectX 7 for Visual Basic Type Library* (`dx7vb.dll`, Project → References) compile and
run on Linux and on Windows. LinBASIC Studio has its own DirectX 7 for VB: `dx7vb.dll` and the DirectX runtime
are not needed, on either system. The objects behave as they do with `dx7vb.dll` on Windows 7: the same errors,
the same values of `Blt` and `BltFast`, the same descriptions of surfaces.

* **DirectDraw** (`dx.DirectDrawCreate`):
  * surfaces in memory in the pixel format of the display or their own (8 bits with a palette, 16, 24, 32);
  * `Blt`, `BltFast`, `BltFx`, `BltColorFill`, color keys (source and destination), stretching and mirroring,
    `BltToDC`;
  * `CreateSurfaceFromFile` / `FromResource`;
  * `Lock`, `GetLockedPixel`, `SetLockedPixel`, `GetLockedArray` (the array is the memory of the surface,
    until `Unlock`);
  * the drawing members (`DrawLine`, `DrawBox`, `DrawCircle`, `DrawText`, `SetFont` …) and `GetDC` for the
    GDI calls of the program;
  * clippers and palettes.
* **The screen.**
  * Windowed (`DDSCL_NORMAL`): what is blitted to the primary surface appears in the program's windows,
    clipped to the window of the clipper, as on Windows.
  * Full screen (`DDSCL_FULLSCREEN`, `SetDisplayMode`): the form fills the screen and the display mode is
    scaled into it, keeping its proportions. Any size, and 8, 16, 24 or 32 bits.
  * `Flip` shows the back buffer.
* **DirectSound** (`dx.DirectSoundCreate`):
  * buffers from WAV files, resources or memory (`WriteBuffer`);
  * play and loop; volume, pan and frequency;
  * the play and write cursors;
  * notifications at positions;
  * 3D buffers and the listener (distance and side);
  * `DuplicateSoundBuffer`;
  * capture.

  Sound goes to PulseAudio / PipeWire on Linux and to waveOut on Windows. `LINBASIC_DX_SOUND=none` turns it
  off. The cursors then follow the clock.
* **DirectInput** (`dx.DirectInputCreate`):
  * the system keyboard (`GetDeviceStateKeyboard`, the `DIK_` scan codes) and mouse (relative moves, buttons,
    wheel);
  * joysticks (`/dev/input/js*` on Linux, the joysticks of Windows);
  * buffered data (`GetDeviceData`);
  * the event of a device.

  On Linux the keys are read from X11. Under Wayland only the keys pressed in the program's windows are seen.
* **DirectX7 helpers:** `TickCount`, `GetWindowRect`, colors, vectors, matrices and quaternions, events
  (`CreateEvent` with a form or class that `Implements DirectXEvent`: `DXCallback` runs from the program's
  message loop).

* **Direct3D Retained Mode** (`dx.Direct3DRMCreate`):
  * frames (positions, orientations, `LookAt`, velocities and rotations that `Move` and `Tick` apply, move
    callbacks), meshes and mesh builders (faces, vertices, normals, texture coordinates, `GenerateNormals`,
    `CreateMesh`), materials, textures (`.bmp` files, `CreateTextureFromSurface`, decals), lights (ambient,
    directional, point, spot, parallel point), wraps, shadows, progressive meshes, animations and animation
    sets, interpolators;
  * devices from a clipper (drawn into the window of the clipper) or from a DirectDraw surface, viewports
    (perspective and orthographic, front and back clipping, `Transform` / `InverseTransform`);
  * `.x` files, text and binary: meshes with their materials, textures and normals, frames and animation sets
    (`LoadFromFile` of a mesh builder, a frame, an animation set or `Direct3DRM3.Load`), and `Save` of a mesh
    builder or a frame as text;
  * picking: `Viewport.Pick`, `Frame.RayPick`;
  * drawing: flat and Gouraud shading, wireframe and points, perspective-correct textures, transparency,
    fog, the z-buffer.

  The pictures are drawn by LinBASIC Studio's own software renderer, the same on Linux and Windows, with the
  colors and pixel rules of the RGB device of `d3drm.dll`. The RMCanvas control of the SDK samples
  (`RMControl7.RMCanvas`) is compiled from its source project (`rmcontrol.vbp`) when that project has been
  made (File → Make) once.

Checked against VB6 with `dx7vb.dll` (and `d3drm.dll`) on Windows 7 (VB6 oracles), including pixel-for-pixel
screenshots of windowed and full-screen programs and of rendered scenes, and with the Visual Basic samples of
the DirectX 7 SDK.

* **Direct3D Immediate Mode** (`dd.GetDirect3D`): the RGB and HAL devices (both LinBASIC Studio's software
  device), z-buffers, render and texture stage states, transforms, viewports, materials and lights, clip planes,
  state blocks, `DrawPrimitive` / `DrawIndexedPrimitive` and their vertex-buffer and strided forms, vertex
  buffers (`Lock`, `ProcessVertices`, `Optimize`). The rasterizer follows the RGB device of Windows: the same
  spans, colors, blending and texels (checked pixel by pixel against VB6). The IMCanvas control of the SDK
  samples is compiled from its source project, as the RMCanvas.
* **DirectMusic** (`dx.DirectMusicLoaderCreate`, `dx.DirectMusicPerformanceCreate`): MIDI files, segments of
  DirectMusic Producer (`.sgt`: sequences, curves, tempo, bands, waves and styles), styles with their patterns,
  motifs and bands, chord maps, WAV files, `...FromResource`; the performance with its music time, tempo,
  boundaries (measure, beat, grid), notifications, master volume / tempo / groove, `Send*PMSG`. The notes are
  played by FluidSynth (LGPL, loaded when there) with a General MIDI SoundFont (`LINBASIC_SOUNDFONT`, or
  `/usr/share/sounds/sf2/FluidR3_GM.sf2`, or an `.sf2` beside the program), mixed into the sound of
  DirectSound; on Windows the MIDI mapper plays them. DLS collections (`.dls`, `ConnectToCollection`, the
  `.dls` files of bands, `LoadCollectionFromResource`) are loaded into FluidSynth through libinstpatch, so
  their own instruments play. Styles of DirectMusic Producer and the older IMA styles play their patterns
  over the chords of the chord track: the notes follow the chord and the scale as the play mode of each part
  says. The composer composes as the composer of Windows (`dmcompos.dll`) does: `ComposeTemplateFromShape`
  makes the same templates (signposts, groove levels, fills, breaks, intro, end), `ComposeSegmentFromTemplate`
  the same chords from the chord map's signposts and graph of chords (its activity, cadences and beats), and
  `ChangeChordMap` the same chords of the new map, for the same random numbers (they come from the time, as on
  Windows; `LINBASIC_DM_SEED` fixes them for tests). The composed segment plays the style's patterns over its
  chords, by the groove level of each measure; `GetCommand` and `GetGrooveLevel` of the performance answer from
  its command track. What Windows answers a VB program is kept: `ComposeSegmentFromShape`, `AutoTransition` and
  `ComposeTransition` from a segment give error &H80004003 and `Nothing` (the composition behind
  `ComposeSegmentFromShape` is written too and composes as Windows' does, but a VB program never reaches it).
  Where the composer of Windows never returns (a path round a loop of the chord map's graph), LinBASIC
  Studio's goes on to another path.

**DirectPlay of DirectX 7** (`dx.DirectPlayCreate`, `dx.DirectPlayLobbyCreate`):

* `DirectPlay4`: the connections (`GetDPEnumConnections`: TCP/IP, IPX, modem and serial; TCP/IP, serial and
  modem can be opened, IPX not), `InitializeConnection` with an address (`DirectPlayLobby3.CreateINetAddress` and the other
  `Create…Address`; `DirectPlayAddress.GetAddress` gives the bytes of Windows' DPADDRESS), `GetDPEnumSessions`
  (by broadcast or to an address; `DPENUMSESSIONS_ASYNC` too), `Open` (create or join), `Close`, players and
  groups (`CreatePlayer`, `CreateGroup`, `CreateGroupInGroup`, `AddPlayerToGroup`, `AddGroupToGroup`, their
  names, data, flags, owners and enumerations, newest first as on Windows), `Send`, `SendEx`, `SendChatMessage`,
  `Receive` (`DPRECEIVE_PEEK`, `…TOPLAYER`, `…FROMPLAYER`), `GetMessageCount`, `GetMessageQueue`, `GetCaps`,
  `GetPlayerCaps`, `GetSessionDesc`, `SetSessionDesc`, and the receive event of `CreatePlayer` (an event of
  `dx.CreateEvent`).
* The system messages come as they come on Windows, to each local player: `DPSYS_CREATEPLAYERORGROUP`,
  `DESTROYPLAYERORGROUP`, `ADDPLAYERTOGROUP`, `DELETEPLAYERFROMGROUP`, `SETPLAYERORGROUPDATA`, `…NAME`,
  `SETSESSIONDESC`, `CHAT`, `ADDGROUPTOGROUP`, `HOST` (host migration with `DPSESSION_MIGRATEHOST`),
  `SESSIONLOST`, `SENDCOMPLETE`, with the layouts of DirectPlay (read them with `ReadLong` …,
  `ReadSysChatString`, `ReadSysMsgSessionDesc`); `ReadSysMsgData` answers as `dx7vb.dll` does (an empty String
  for a group, E_FAIL for a player).
* `DirectPlayMessage` writes and reads as `dx7vb.dll` (a String is its length in bytes, its characters and a 0).
* The protocol on the network is Microsoft's DirectPlay 4 protocol ([MC-DPL4CS]): the enumerations on UDP 47624
  (where DirectPlay Helper listens on Windows), the links of TCP and UDP on a port of 2300-2400, the name table
  (`SUPERENUMPLAYERSREPLY`), the ids of the host. A LinBASIC program and a VB6 program on Windows XP joined each
  other's sessions and exchanged messages, chat, data, names, groups and session descriptions both ways
  (`tools/dp4interop.sh`). The Windows Firewall has to let DirectPlay Helper and the program be reached.
* **Serial and modem connections** ([serial and modem](#directplay-over-a-serial-cable-or-a-modem)): a session over
  a null-modem cable (`CreateComPortAddress`) or a telephone line (`CreateModemAddress`, `GetModemCount`,
  `GetModemName`), with the frames of Microsoft's `dpmodemx.dll`, so a LinBASIC program and a VB6 program on Windows
  are host and client of each other over a cable or a modem.
* `DirectPlayLobby3`: `RegisterApplication` (kept in `~/.local/share/linbasic-studio/dplay4-applications.ini`, on
  Windows in `%LOCALAPPDATA%\linbasic-studio`), `GetDPEnumLocalApplications`, `RunApplication`,
  `GetConnectionSettings`, `SetConnectionSettings`, `SendLobbyMessage` / `ReceiveLobbyMessage` with the system
  messages of the lobby, and `Connect` (the started program creates or joins the session of its settings), between
  LinBASIC programs on one computer.

```vb
Dim dx As New DirectX7, dp As DirectPlay4, lob As DirectPlayLobby3, sd As DirectPlaySessionData
Dim es As DirectPlayEnumSessions, me1 As Long, m As DirectPlayMessage, fr As Long, t As Long
Set lob = dx.DirectPlayLobbyCreate
Set dp = dx.DirectPlayCreate("")
dp.InitializeConnection lob.CreateINetAddress("192.0.2.10", 0)      ' the host ("": broadcast)
Set sd = dp.CreateSessionData
sd.SetGuidApplication "{5A3C2B1D-7E6F-4A8B-9C0D-1E2F3A4B5C6D}"     ' the game's GUID
Set es = dp.GetDPEnumSessions(sd, 3000, DPENUMSESSIONS_AVAILABLE)
dp.Open es.GetItem(1), DPOPEN_JOIN
me1 = dp.CreatePlayer("Me", "Player One", 0, 0)
Set m = dp.CreateMessage
m.WriteString "hello"
dp.Send me1, DPID_ALLPLAYERS, DPSEND_GUARANTEED, m
Set m = dp.Receive(fr, t, DPRECEIVE_ALL)            ' fr = 0: a system message (m.ReadLong: its DPSYS_ type)
```

### Examples of DirectX 7

A sprite that moves in a PictureBox, with DirectDraw in a window, a sound with DirectSound and the Esc key
read with DirectInput (Project → References → *DirectX 7 for Visual Basic Type Library*; a Timer `Timer1`
with `Interval = 15`, a PictureBox `Picture1`, and `ball.bmp` and `ding.wav` beside the program):

```vb
Private dx As New DirectX7
Private dd As DirectDraw7, primary As DirectDrawSurface7, back As DirectDrawSurface7, ball As DirectDrawSurface7
Private ds As DirectSound, ding As DirectSoundBuffer
Private di As DirectInput, kb As DirectInputDevice
Private bx As Long, by As Long, vx As Long, vy As Long, bw As Long, bh As Long

Private Sub Form_Load()
    Dim sd As DDSURFACEDESC2, clip As DirectDrawClipper, bd As DSBUFFERDESC, wf As WAVEFORMATEX
    Picture1.ScaleMode = vbPixels
    Set dd = dx.DirectDrawCreate("")
    dd.SetCooperativeLevel Me.hWnd, DDSCL_NORMAL
    sd.lFlags = DDSD_CAPS
    sd.ddsCaps.lCaps = DDSCAPS_PRIMARYSURFACE
    Set primary = dd.CreateSurface(sd)                      ' the screen ...
    Set clip = dd.CreateClipper(0)
    clip.SetHWnd Picture1.hWnd                              ' ... seen through the PictureBox
    primary.SetClipper clip
    sd.lFlags = DDSD_CAPS Or DDSD_WIDTH Or DDSD_HEIGHT
    sd.ddsCaps.lCaps = DDSCAPS_OFFSCREENPLAIN
    sd.lWidth = Picture1.ScaleWidth: sd.lHeight = Picture1.ScaleHeight
    Set back = dd.CreateSurface(sd)                         ' the picture is made here, then shown
    sd.lFlags = DDSD_CAPS
    sd.lWidth = 0: sd.lHeight = 0                           ' the picture's own size (a width and a height
    Set ball = dd.CreateSurfaceFromFile(App.Path & "\ball.bmp", sd)   ' stretch it, as in dx7vb)
    ball.GetSurfaceDesc sd
    bw = sd.lWidth: bh = sd.lHeight
    Dim key As DDCOLORKEY                                   ' black is transparent
    ball.SetColorKey DDCKEY_SRCBLT, key

    Set ds = dx.DirectSoundCreate("")
    ds.SetCooperativeLevel Me.hWnd, DSSCL_PRIORITY
    bd.lFlags = DSBCAPS_CTRLPAN Or DSBCAPS_CTRLVOLUME
    Set ding = ds.CreateSoundBufferFromFile(App.Path & "\ding.wav", bd, wf)

    Set di = dx.DirectInputCreate()
    Set kb = di.CreateDevice("GUID_SysKeyboard")
    kb.SetCommonDataFormat DIFORMAT_KEYBOARD
    kb.SetCooperativeLevel Me.hWnd, DISCL_NONEXCLUSIVE Or DISCL_BACKGROUND
    kb.Acquire
    vx = 3: vy = 2
End Sub

Private Sub Timer1_Timer()
    Dim keys As DIKEYBOARDSTATE, r As RECT, src As RECT, w As Long, h As Long
    kb.GetDeviceStateKeyboard keys
    If keys.Key(DIK_ESCAPE) <> 0 Then Unload Me: Exit Sub
    w = Picture1.ScaleWidth: h = Picture1.ScaleHeight
    bx = bx + vx: by = by + vy
    If bx < 0 Or bx + bw > w Then vx = -vx: ding.SetPan IIf(bx < 0, -3000, 3000): ding.Play DSBPLAY_DEFAULT
    If by < 0 Or by + bh > h Then vy = -vy: ding.SetPan 0: ding.Play DSBPLAY_DEFAULT
    back.BltColorFill r, &H40&                              ' dark blue (a pixel of a 32-bit surface);
                                                            ' an empty RECT: the whole surface
    src.Right = bw: src.Bottom = bh
    back.BltFast bx, by, ball, src, DDBLTFAST_SRCCOLORKEY Or DDBLTFAST_WAIT
    dx.GetWindowRect Picture1.hWnd, r                       ' where the PictureBox is on the screen
    src.Right = w: src.Bottom = h
    primary.Blt r, back, src, DDBLT_WAIT
End Sub

Private Sub Form_Unload(Cancel As Integer)
    kb.Unacquire
End Sub
```

A turning model of an `.x` file with Direct3D Retained Mode, in the same PictureBox:

```vb
Private dx As New DirectX7, dd As DirectDraw7, rm As Direct3DRM3
Private dev As Direct3DRMDevice3, vp As Direct3DRMViewport2
Private scene As Direct3DRMFrame3, camera As Direct3DRMFrame3, model As Direct3DRMFrame3

Private Sub Form_Load()
    Dim clip As DirectDrawClipper, mesh As Direct3DRMMeshBuilder3, w As Long, h As Long
    Picture1.ScaleMode = vbPixels
    w = Picture1.ScaleWidth: h = Picture1.ScaleHeight
    Set dd = dx.DirectDrawCreate("")
    Set clip = dd.CreateClipper(0)
    clip.SetHWnd Picture1.hWnd
    Set rm = dx.Direct3DRMCreate()
    Set dev = rm.CreateDeviceFromClipper(clip, "", w, h)
    dev.SetQuality D3DRMRENDER_GOURAUD
    Set scene = rm.CreateFrame(Nothing)
    Set camera = rm.CreateFrame(scene)
    camera.SetPosition Nothing, 0, 0, -8
    Set vp = rm.CreateViewport(dev, camera, 0, 0, w, h)
    scene.SetSceneBackgroundRGB 0, 0, 0.25
    scene.AddLight rm.CreateLightRGB(D3DRMLIGHT_AMBIENT, 0.3, 0.3, 0.3)
    Dim sun As Direct3DRMFrame3
    Set sun = rm.CreateFrame(scene)
    sun.SetOrientation Nothing, 1, -1, 1, 0, 1, 0
    sun.AddLight rm.CreateLightRGB(D3DRMLIGHT_DIRECTIONAL, 1, 1, 1)
    Set mesh = rm.CreateMeshBuilder()
    mesh.LoadFromFile App.Path & "\teapot.x", 0, 0, Nothing, Nothing  ' the first mesh of the file
    Set model = rm.CreateFrame(scene)
    model.AddVisual mesh
    model.SetRotation Nothing, 0, 1, 0.2, 0.04              ' Move turns it a little at each frame
End Sub

Private Sub Timer1_Timer()
    scene.Move 1
    vp.Clear D3DRMCLEAR_ALL
    vp.Render scene
    dev.Update
End Sub
```

## DirectX 8

Programs that use *DirectX 8 for Visual Basic Type Library* (`dx8vb.dll`) compile and run on Linux and on
Windows, with LinBASIC Studio's own DirectX 8 for VB (no file of Microsoft is needed):

* **Direct3D 8 and D3DX 8** (`dx.Direct3DCreate`, `New D3DX8`): devices, surfaces, textures, vertex and index
  buffers, state blocks, `Present` into the window; the D3DX math (vectors, matrices, quaternions, planes,
  colors: the same values as `dx8vb.dll`), textures from files, sprites, fonts, meshes (box, sphere, cylinder,
  torus, `.x` files), `RenderToSurface`; vertex shaders (`vs.1.0`, `vs.1.1`, declarations of several streams)
  and pixel shaders (`ps.1.0`–`1.3`) assembled by `D3DXAssembleShader` as `dx8vb.dll` assembles them and run by
  the software device.
* **DirectSound 8 and DirectInput 8**: those of DirectX 7 under the interfaces of DirectX 8, with the action
  maps of DirectInput 8 (`GetDevicesBySemantics`, `BuildActionMap`, `SetActionMap`).
* **DirectSound 8 effects** (`SetFX` on a buffer made with `DSBCAPS_CTRLFX`): chorus, compressor,
  distortion, echo, flanger, gargle, parametric equalizer, waves reverb and I3DL2 reverb (with its presets
  and quality), each with its parameters, defaults and limits as in DirectX 8 (`GetAllParameters`,
  `SetAllParameters`, `AcquireResources`, `GetObjectinPath`). The effects of 8- and 16-bit buffers are
  computed as the DMOs of Windows (`dsdmo.dll`) compute them: the same samples, bit for bit.
* **DirectMusic 8**: that of DirectX 7, with `InitAudio` (it makes the DirectSound object when the program
  gives `Nothing`), audio paths (their own buffers, volume, 3D and effects), `PlaySegmentEx` / `StopEx`,
  segments of WAV files.
* **DirectPlay 8** (`dx.DirectPlayPeerCreate`, `…ClientCreate`, `…ServerCreate`, `…AddressCreate`):
  * peer-to-peer sessions and client/server sessions over TCP/IP, on one computer or on a network, between
    LinBASIC Studio programs and with Windows programs that use `dx8vb.dll`: `Host`, `EnumHosts` (the sessions of the network are found by broadcast, or ask a
    computer by name), `Connect` (with a password), `SendTo` / `Send` (to a player, a group or everyone),
    groups, player and session information, `DestroyPeer` / `DestroyClient`, `TerminateSession`, `Close`;
  * the messages of `DirectPlay8Event` (a form or class that `Implements DirectPlay8Event` and is given to
    `RegisterMessageHandler`) in the order and with the values of DirectPlay 8 on Windows: `CreatePlayer`,
    `Receive`, `SendComplete`, `ConnectComplete`, `EnumHostsResponse` …; they run from the program's message
    loop (`DoEvents`, or the program waiting), as the connection wizard of the SDK samples expects;
  * `DirectPlay8Address` and its URLs (`x-directplay:/provider=…;hostname=…;port=…`), and the buffer helpers
    `NewBuffer`, `AddDataToBuffer`, `AddStringToBuffer`, `GetDataFromBuffer`, `GetStringFromBuffer`.

  The protocol on the network is Microsoft's DirectPlay 8 protocol ([MC-DPL8R] reliable UDP, [MC-DPL8CS]
  core and service, [MC-DPLHP] enumerations), so a LinBASIC program and a VB6 program on Windows join each
  other's sessions either way: enumeration (also through DPNSVR, UDP port 6073), connect, data in both
  directions (large messages too), groups, player and session information, host migration and closing were
  checked against `dpnet.dll` of Windows 7. A session uses UDP port 2302 (the next free port up to 2400, or
  the port of its address); a firewall must let these ports through.
  * **Host migration:** in a peer-to-peer session hosted with `DPNSESSION_MIGRATE_HOST`, when the host leaves,
    the remaining peers reconnect to the one with the lowest player id, which becomes the host
    (`DestroyPlayer` of the old host, then `HostMigrate`), and the session goes on.
  * **DirectPlay Voice** (`DirectPlayVoiceClient`, `…Server`, `…Test`) with Microsoft's protocol
    ([MC-DPLVP]): the session types peer, forwarding, mixing and echo, server-controlled targets, host
    migration of the voice server. The voice of each player is captured from the microphone (8 kHz, voice
    activation, or push to talk with `DVCLIENTCONFIG_RECORDMUTE`), coded with MS-PCM, MS-ADPCM or GSM 6.10
    (GSM needs `libgsm`), sent through the session and played by the others, mixed with the program's sound,
    with the messages `ConnectResult`, `DisconnectResult`, `SessionLost`, `HostMigrated`, `RecordStart` /
    `RecordStop`, `PlayerVoiceStart` / `PlayerVoiceStop`, `CreateVoicePlayer`, `DeleteVoicePlayer`,
    `InputLevel` and `OutputLevel`. `LINBASIC_DX_SOUND_IN=file.wav` takes the voice from a WAV file (8 kHz,
    16 bits, mono, played again and again) instead of the microphone. The list of `GetCompressionType`, the
    errors of the members and the messages are those of `dpvoice.dll` of Windows XP, and VB6 programs there
    played the speech of LinBASIC programs, with either side as the voice server (Windows Vista and later have no DirectPlay Voice: there
    `DirectPlayVoiceClientCreate` fails with error 429). The Voxware and TrueSpeech codecs are not there: a
    session that names one of them sends MS-ADPCM, and a client refuses a Windows session that uses one
    (`ConnectResult` with `DVERR_COMPRESSIONNOTSUPPORTED`).
  * **Lobbies** (`DirectPlay8LobbyClient`, `DirectPlay8LobbiedApplication`): a program registers itself
    (`RegisterProgram`), a lobby client finds the registered programs (`GetCountLocalPrograms`), launches one
    or connects to one that waits (`ConnectApplication`), and the two send each other data, the connection
    settings and the session status (`Send`, `SetConnectionSettings`, `UpdateStatus`, the messages
    `Connect`, `Receive`, `SessionStatus`, `Disconnect`), on one computer, between LinBASIC programs. The
    registered programs are kept in `~/.local/share/linbasic-studio/dplay8-applications.ini` (on Windows in
    `%LOCALAPPDATA%\linbasic-studio`).
  * A message that arrives while the program is inside a DirectPlay call (`Host`, `Connect` with the sync
    flag) runs there, as in VB6, so an `Err` it leaves reaches the caller.
  * **The serial and modem service providers** (`DP8SP_SERIAL`, `DP8SP_MODEM`; see
    [serial and modem](#directplay-over-a-serial-cable-or-a-modem)): `GetServiceProvider` lists them as
    `dpnet.dll` does, a session runs over a null-modem cable or a telephone line with the frames of
    Microsoft's `dpnmodem.dll`, and LinBASIC and VB6 programs host and join each other's sessions there.

Checked against VB6 with `dx8vb.dll` on Windows 7 (VB6 oracles, the pictures of Direct3D 8 with the 3D
acceleration of the VM), and with the Visual Basic samples of the DirectX 8.1 SDK (Direct3D, DirectDraw,
DirectInput, DirectSound, DirectMusic, DirectPlay and the AirHockey demo).

### DirectPlay over a serial cable or a modem

DirectPlay of DirectX 7 and of DirectX 8 run a session over a serial line too, as Windows' service providers do
(`dpmodemx.dll`, `dpnmodem.dll`): two computers joined by a null-modem cable, or each with a modem and a telephone
line between them. The frames on the line are Microsoft's (DirectPlay 4: `AD 2B`, the length, two CRC-16 and the
DirectPlay message, its system messages sent with acknowledgement and retries; DirectPlay 8: `CC`, the kind, the
length, two CRC-16, then the enumeration or the frames of [MC-DPL8R]), so a LinBASIC program on Linux or Windows and
a VB6 program on Windows are host and client of each other over the same cable or modems.

* **The serial port**: CommPort *n* is `COMn` on Windows; on Linux it is the device in `VBRT_COMn` when that is set
  (`VBRT_COM1=/dev/ttyUSB0`, also a pty), otherwise the *n*-th serial port of the computer (`/dev/ttyS*`,
  `/dev/ttyUSB*`, `/dev/ttyACM*`), as MSComm finds it. The baud rate, stop bits, parity and flow control of the
  address are set on the port (RTS/CTS for `DPCPA_RTSFLOW` / `DPCPA_RTSDTRFLOW` and DirectPlay 8's `RTS`, `RTSDTR`;
  XON/XOFF).
* **DirectPlay 7**: `CreateComPortAddress(port, baud, stopbits, parity, flow)` and `InitializeConnection`, then
  `Open` with `DPOPEN_CREATE` on one side and `GetDPEnumSessions` / `Open` with `DPOPEN_JOIN` on the other. A port
  that cannot be opened, or an address without the port, shows the *Serial Connection* dialog of Windows (port,
  speed, stop bits, parity, flow control); Cancel gives `DPERR_USERCANCEL`. `GetCaps` and `GetPlayerCaps` give the
  values of `dpmodemx.dll` (the speed of the line in hundreds of bits per second, the latency, the header of 8
  bytes, the host flag), `GetPlayerAddress` the address of the local port.
* **DirectPlay 8**: the service providers `DP8SP_SERIAL` and `DP8SP_MODEM` (listed by `GetServiceProvider` as on
  Windows: Modem when there are modems, Serial, TCP/IP), their devices (`GetServiceProvider` / the device of an
  address: the GUIDs of `dpnmodem.dll` for COM*n* and for the *k*-th modem), the device address
  `x-directplay:/provider=…;device=…;baud=…;stopbits=…;parity=…;flowcontrol=…`, `Host`, `EnumHosts`, `Connect` and the
  rest of the session as over TCP/IP. With `DPNHOST_OKTOQUERYFORADDRESSING` / `…ENUMHOSTS…` / `…CONNECT…` and an
  incomplete address the *Serial Settings* or *Modem Settings* dialog asks (as the connection wizard of the SDK
  samples expects). What `dpnet.dll` does there, LinBASIC does too: `Host` on a serial or modem device returns error
  5 although the session is there, an enumeration over a line goes on until it is cancelled or `Connect` is called
  (its `AsyncOpComplete` then gives `DPNERR_CONNECTING` after `ConnectComplete`), `IndicateConnect` comes for the
  player on the line, and a guaranteed send completes once the other side acknowledged it.
* **Modems**: a Hayes-compatible modem on a serial port. The modems the programs see are named in
  `LINBASIC_DPLAY_MODEMS="name=port;name=port"` or in the lines `name=port` of
  `~/.local/share/linbasic-studio/dplay-modems.ini` (on Windows `%LOCALAPPDATA%\linbasic-studio\dplay-modems.ini`);
  without them there is no modem (as on a Windows computer without one): `GetModemCount` 0, no Modem provider in
  DirectPlay 8. `DirectPlayLobby3.GetModemName` / `CreateModemAddress(modem, phone)` (DirectPlay 7) and the device
  and `phonenumber` of a DirectPlay 8 address choose the modem and the number. The modem is set up with the commands
  Windows' standard modem sends (`AT`, `ATE0V1`, `ATS0=0`); the client dials (`ATDT`), the host waits and answers a
  `RING` (`ATA`), `CONNECT` starts the session, and `Close` hangs up (`+++`, `ATH`). Without a number the dialog
  of Windows asks for it (DirectPlay 7: *Modem Connection*; DirectPlay 8: *Modem Settings*).
* `LINBASIC_DPLAY_DIALOG=ok` or `cancel` answers the dialogs of the two service providers without a window (the
  default values, or Cancel), for programs that run unattended; `LINBASIC_DPLAY_SERIAL_TRACE=1` writes the opening
  of the port and the modem's commands to stderr (`2`: the bytes sent too).

Checked against VB6 with `dx7vb.dll` and `dx8vb.dll` (Windows 7 32-bit over serial ports joined by a null-modem
pair; Windows XP with two standard 33600 bps modems on its serial ports and a modem emulator between them): the
tests `tests/dx/r_dpser`, `r_dpser8`, `r_dpmdm`, `r_dpmdm8` give VB6's lines on Linux, on 32-bit Windows 7 and on
64-bit Windows 7 (a program with DirectX needs the Qt of the runtime, which does not run on Windows XP), and a
LinBASIC program on Linux and a VB6 program in the VM were host and client of each other over the serial line and
over the modems, both ways (`tests/dx/serialpair.py` joins two ports - ptys, or the serial ports of VMs over TCP -
by a null-modem cable or by two emulated Hayes modems).

### Examples of DirectX 8

A triangle with Direct3D 8, drawn into the form (Project → References → *DirectX 8 for Visual Basic Type
Library*; a Timer `Timer1`):

```vb
Private Type TLVERTEX                    ' a transformed, lit vertex: x, y in pixels
    x As Single: y As Single: z As Single: rhw As Single
    color As Long
End Type
Private Const FVF_TL = D3DFVF_XYZRHW Or D3DFVF_DIFFUSE
Private dx As New DirectX8, d3d As Direct3D8, dev As Direct3DDevice8
Private v(2) As TLVERTEX

Private Sub Form_Load()
    Dim pp As D3DPRESENT_PARAMETERS, mode As D3DDISPLAYMODE
    Set d3d = dx.Direct3DCreate()
    d3d.GetAdapterDisplayMode D3DADAPTER_DEFAULT, mode
    pp.Windowed = 1
    pp.SwapEffect = D3DSWAPEFFECT_COPY
    pp.BackBufferFormat = mode.Format
    Set dev = d3d.CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, Me.hWnd, _
                               D3DCREATE_SOFTWARE_VERTEXPROCESSING, pp)
    Vertex v(0), 150, 30, &HFFFF0000
    Vertex v(1), 260, 220, &HFF00FF00
    Vertex v(2), 40, 220, &HFF0000FF
End Sub

Private Sub Vertex(t As TLVERTEX, ByVal x As Single, ByVal y As Single, ByVal c As Long)
    t.x = x: t.y = y: t.z = 0.5: t.rhw = 1: t.color = c
End Sub

Private Sub Timer1_Timer()
    dev.Clear 0, ByVal 0, D3DCLEAR_TARGET, &HFF202040, 1, 0
    dev.BeginScene
    dev.SetVertexShader FVF_TL
    dev.DrawPrimitiveUP D3DPT_TRIANGLELIST, 1, v(0), Len(v(0))
    dev.EndScene
    dev.Present ByVal 0, ByVal 0, 0, ByVal 0
End Sub
```

A MIDI file with DirectMusic 8 (its notes played by FluidSynth on Linux, by the MIDI mapper of Windows):

```vb
Private dx As New DirectX8, loader As DirectMusicLoader8, perf As DirectMusicPerformance8
Private song As DirectMusicSegment8

Private Sub Form_Load()
    Dim ap As DMUS_AUDIOPARAMS
    Set loader = dx.DirectMusicLoaderCreate()
    Set perf = dx.DirectMusicPerformanceCreate()
    perf.InitAudio Me.hWnd, DMUS_AUDIOF_ALL, ap, Nothing, DMUS_APATH_SHARED_STEREOPLUSREVERB, 64
    Set song = loader.LoadSegment(App.Path & "\canyon.mid")
    song.SetStandardMidiFile
    song.Download perf.GetDefaultAudioPath
    perf.PlaySegmentEx song, 0, 0
End Sub

Private Sub Form_Unload(Cancel As Integer)
    perf.StopEx song, 0, 0
    perf.CloseDown
End Sub
```

A session of DirectPlay 8 between two programs, one that hosts it and one that joins it (on one computer
or on a network, LinBASIC Studio's or VB6's):

```vb
Implements DirectPlay8Event                  ' Form1, with a Timer Timer1 (Interval 500): the messages come
Private Const APP_GUID = "{6C1A2D4F-3B5E-4F60-9A71-82C3D4E5F601}"   ' to the DirectPlay8Event_ procedures
Private dx As New DirectX8, peer As DirectPlay8Peer
Private desc As DPN_APPLICATION_DESC, hostUrl As String, devUrl As String

Private Function Address(ByVal url As String) As DirectPlay8Address
    Set Address = dx.DirectPlayAddressCreate()
    If url = "" Then Address.SetSP DP8SP_TCPIP Else Address.BuildFromURL url
End Function

Private Sub Form_Load()
    Set peer = dx.DirectPlayPeerCreate()
    peer.RegisterMessageHandler Me
    desc.guidApplication = APP_GUID
    If Command$ = "host" Then                ' the program started with "host" makes the session
        desc.SessionName = "LinBASIC Studio"
        desc.lMaxPlayers = 8
        peer.Host desc, Address(""), 0
    Else                                     ' the others look for it on the network
        peer.EnumHosts desc, Address(""), Address(""), 3, 500, 2000, 0, ByVal 0&, 0
    End If
End Sub

Private Sub DirectPlay8Event_EnumHostsResponse(dpnotify As DPNMSG_ENUM_HOSTS_RESPONSE, fRejectMsg As Boolean)
    If hostUrl = "" Then hostUrl = dpnotify.AddressSenderUrl: devUrl = dpnotify.AddressDeviceUrl
End Sub

Private Sub Timer1_Timer()                   ' join the session that answered (not inside its message)
    If hostUrl = "" Or Not Timer1.Enabled Then Exit Sub
    Timer1.Enabled = False
    peer.Connect desc, Address(hostUrl), Address(devUrl), 0, ByVal 0&, 0
End Sub

Private Sub DirectPlay8Event_CreatePlayer(ByVal lPlayerID As Long, fRejectMsg As Boolean)
    Dim buf() As Byte, offset As Long
    offset = NewBuffer(buf)
    AddStringToBuffer buf, "Hello from " & IIf(Command$ = "host", "the host", "a peer"), offset
    peer.SendTo DPNID_ALL_PLAYERS_GROUP, buf, 0, DPNSEND_NOLOOPBACK
End Sub

Private Sub DirectPlay8Event_Receive(dpnotify As DPNMSG_RECEIVE, fRejectMsg As Boolean)
    Dim offset As Long
    Debug.Print GetStringFromBuffer(dpnotify.ReceivedData, offset)
End Sub

' ... and the other members of DirectPlay8Event, empty: AddRemovePlayerGroup, AppDesc, AsyncOpComplete,
' ConnectComplete, CreateGroup, DestroyGroup, DestroyPlayer, EnumHostsQuery, HostMigrate, IndicateConnect,
' IndicatedConnectAborted, InfoNotify, SendComplete, TerminateSession

Private Sub Form_Unload(Cancel As Integer)
    peer.UnRegisterMessageHandler
    peer.Close 0
End Sub
```

## Direct3D 11

Programs that use Direct3D 11 compile and run on Linux too: the `Declare`s of `d3d11.dll`, `dxgi.dll` and
`d3dcompiler_47.dll` (or `d3dcompiler_43.dll` ...) and wqweto's type library **VBD3D11** ("DirectX 11 for VB6",
https://github.com/wqweto/VBD3D11, MIT) with all its interfaces. On Windows the program calls Windows' own DLLs, as
a program of VB6 does: a 32-bit program with the records as they are (a `VarPtr` in a record that points into a Type
not in VB6's layout - `pSysMem` of tutorial 9 - is the address of a copy in that layout), a 64-bit one through the
same objects of the runtime as on Linux, which convert VBD3D11's records of 32 bits for the 64-bit DLLs (`Long`
pointers, `VarPtr` numbers; a program of `Sub Main` alone gets the forms runtime for them). On Linux the forms runtime
gives them:

* **DXVK** (https://github.com/doitsujin/dxvk, zlib license): Direct3D 11 and DXGI over **Vulkan**, built as
  libraries for Linux (`libdxvk_d3d11.so.0`, `libdxvk_dxgi.so.0`). Any Vulkan driver of the computer runs it: the
  one of the display card (Mesa's for Intel and AMD, NVIDIA's) or **lavapipe**, Mesa's software rasterizer, on a
  computer or a virtual machine without a GPU (`mesa-vulkan-drivers`; `libvulkan1`).
* **vkd3d** (https://gitlab.winehq.org/wine/vkd3d, LGPL-2.1-or-later): its HLSL compiler for `D3DCompile`,
  `D3DCompile2`, `D3DCompileFromFile` (with the standard include handler: `#include` relative to the file that
  includes), `D3DPreprocess`, `D3DDisassemble`, `D3DStripShader`, `D3DGetBlobPart`, the signature blobs and
  `D3DCreateBlob` - shader models 2 to 5.1, as separate shared libraries (`libvkd3d-utils.so.1`,
  `libvkd3d-shader.so.1`, `libvkd3d.so.1`) that may be replaced.

The libraries are loaded when the program first calls Direct3D 11: from `LINBASIC_D3D11` (a folder), the
program's folder and its `lib/`, the AppImage of LinBASIC Studio (a program run from the IDE), the cache of
`packaging/build-d3d11.sh`, then the system. Without them the call gives error 53 ("File not found: d3d11").
The portable package of a program (`lbvc --package`, the Package and Deployment Wizard) carries them in `lib/` and
their licenses in `licenses/d3d11/`; the computer it runs on needs a Vulkan driver.

**The program as VB6 has it.** The objects are 64-bit COM objects of DXVK; the program is a VB6 program, with its
32-bit records, its `Long` pointers and its `VarPtr` numbers. Every object the program gets is one of the runtime,
with the interfaces of the type library, that calls DXVK's: the records with pointers, `SIZE_T`, window handles
or strings in them (`D3D11_SUBRESOURCE_DATA`, `D3D11_INPUT_ELEMENT_DESC`, `D3D11_MAPPED_SUBRESOURCE`,
`DXGI_SWAP_CHAIN_DESC`, `DXGI_ADAPTER_DESC` ...) are converted both ways, `Map`'s `pData` and a blob's
`GetBufferPointer` are numbers that `CopyMemory` takes, `Is`, `TypeOf` and `TypeName` ("Unknown") are VB6's, and
an `HRESULT` that fails raises the error VB6 raises (`E_INVALIDARG`: 5; the others as automation errors).

**The window.** `CreateSwapChain`, `CreateSwapChainForHwnd`, `D3D11CreateDeviceAndSwapChain` take the program's
window (`Me.hWnd`, `Picture1.hWnd`): its client area (inside the border of a control) gets a window of the runtime
that the swap chain presents into - an X11 window, or a Wayland subsurface of the form's surface - which follows
its size; `Width = 0`, `Height = 0` are the size of the client area, also in `Form_Load`, before the form is shown,
as on Windows. Clicks and keys go through it to the form (`Form_MouseDown`, `Form_KeyDown` with the coordinates
of the client area). `Present` into a window that is hidden, minimized or gone gives `DXGI_STATUS_OCCLUDED`, and a
form unloaded while the swap chain still exists is no error.

**Devices.** `D3D_DRIVER_TYPE_HARDWARE` is the Vulkan device of the computer; `D3D_DRIVER_TYPE_WARP` (and `NULL`,
and `SOFTWARE` with a module) is lavapipe, the software rasterizer, as Windows' WARP is its software rasterizer -
when the computer has it, else the first device. A **sample count** the device does not have becomes the next one
it has, for the swap chain and the textures alike (lavapipe has 1 and 4: a swap chain of 2 samples - VBD3D11's
tutorials 8 to 10 - is made with 4), while `GetDesc` and `CheckMultisampleQualityLevels` give the program what it
asked, as on Windows. What Windows 7 without the SDK answers, Linux answers too (VB6 asked it every combination:
`tests/dx/d11_dbg`):

* `D3D11_CREATE_DEVICE_DEBUG` (and `DEBUGGABLE`): `E_FAIL` - the debug layer is the SDK's. VBD3D11's tutorials as
  shipped (`DebugBuild = True`) stop there in `Form_Load` with "Automation error / Unspecified error", in VB6 on
  Windows 7 and on Linux alike (`tests/dx/d11_t01d`);
* `D3D_DRIVER_TYPE_REFERENCE`: `DXGI_ERROR_UNSUPPORTED` (`0x887A0004`), as `VIDEO_SUPPORT` with `WARP` or `NULL`;
  `UNKNOWN` without an adapter and `SOFTWARE` without a module: `E_INVALIDARG` (error 5); the device, the context
  and the level given back are `Nothing` and 0 then;
* `ID3D11Debug` and `ID3D11InfoQueue` of a device: none (`QueryInterface`: `E_NOINTERFACE`, error 13 in a `Set`);
  `DXGIGetDebugInterface1`, `CreateDXGIFactory2` and `D3D11On12CreateDevice` are not in Windows 7's DLLs (error
  453), nor is `dxgidebug.dll` (error 53).

**Reflection.** `D3DReflect` gives the `ID3D11ShaderReflection` of a shader (vkd3d's reflection on Linux, Windows'
own on Windows). VBD3D11 has no interface for it, so a VB6 program calls it through `DispCallFunc` of oleaut32 with
the slot of each member, as it would any interface without a type library: `GetDesc`, `GetConstantBufferByIndex` /
`ByName` and their variables (`GetVariableByIndex`, `GetVariableByName`, `GetType`, `GetMemberTypeByIndex` ...),
`GetResourceBindingDesc(ByName)`, `GetInputParameterDesc`, `GetOutputParameterDesc`, `GetPatchConstantParameterDesc`,
the instruction counts, `GetGSInputPrimitive`, `IsSampleFrequencyShader`, `GetNumInterfaceSlots`,
`GetMinFeatureLevel`, `GetThreadGroupSize`, `GetRequiresFlags`, and `QueryInterface` / `AddRef` / `Release`. Its
records are VB6's (32-bit, the names `Long` pointers that `lstrlenA` and `CopyMemory` read), a wrong interface ID is
`E_NOINTERFACE` with 0 given back, a bad or short bytecode `D3DERR_INVALIDCALL`. On Linux `DispCallFunc` works for
these objects and for the `IUnknown` members of the runtime's Direct3D objects (any other instance: error 453). Also
`D3DReadFileToBlob` and `D3DWriteBlobToFile`. `tests/dx/d11_refl` reflects 24 shaders of `d3dcompiler_47.dll` -
vertex, pixel, geometry, hull, domain and compute, models 4.0 to 5.0 and level 9.1 / 9.3 - with VB6's lines on
Linux and in the Windows programs, then the same sources compiled by the program itself (see the differences below).

**What it was checked against.** `tests/dx/d11_*` are VBD3D11's ten tutorials (`tests/dx/mkd3d11.py` makes them):
each runs on a clock of its own, reads back the render target of frame 30 (resolved when it has samples) and
writes it to a picture, with the description of the back buffer, to its output. VB6 made the same programs on
Windows 7 with WARP (the oracle: `expected/`), and on Linux (lavapipe) the outputs are the same and the pictures
the same pixel for pixel, but for these, which the rasterizers decide:

* tutorials 3 and 7: the pixels whose centres lie on the left edge of the textured quad (one column of 504 in
  658 x 504) - WARP interpolates the texture coordinate there to 0, lavapipe to a hair under it, and the point
  sampler of `D3D11_TEXTURE_ADDRESS_BORDER` gives the border colour (white);
* tutorials 8, 9 and 10: the edges of the multisampled triangles - 2 samples a pixel on WARP, 4 on lavapipe (at
  most 0.32% of the pixels of 662 x 462).

Tutorials 9 and 10 as they are fail in VB6 on Windows too, with error 5 at `CreateInputLayout`: two of their
input elements take their `SemanticName` from one buffer, which holds the last name written (`"TEX"` twice,
`"NORM"` twice). LinBASIC gives the same error at the same line; `d11_t09f` and `d11_t10f` are the two with that
fixed, and their pictures are VB6's too. `d11_t02p` is tutorial 2 in a `PictureBox`, `d11_t07i` tutorial 7 with
a click and a key through the picture. The tests also take the picture of the window after the last `Present` and
compare it with the one read back: on X11 (Xvfb) and on Wayland (`tests/dx/wlhead.c`, a compositor without a
screen: the subsurface of the swap chain; its seat has a pointer and a keyboard that the test drives, so the click
and the key of `d11_t07i` reach the form there too, through the empty input region of the subsurface).

The same tests made for Windows (`lbvc --target win32` and `--target win64`, `--package`) ran on Windows 7 32-bit
and 64-bit with WARP: their outputs are VB6's line for line - the reflection, the answers of the debug flag and the
driver types, the click and the key of `d11_t07i` - and their pictures VB6's pixel for pixel, all of them.

In the lines of `d11_refl` for the shaders the program compiles itself on Linux, what vkd3d's compiler makes
differently from `d3dcompiler_47.dll` shows (the layouts of the constant buffers, the bindings and the signatures
are the same): its creator string and its instruction counts, the `StartTexture` / `StartSampler` of a variable
(0; `d3dcompiler_47` writes -1), the name of the type `uint` (`d3dcompiler_47` names it `dword`), the flag of a
comparison sampler, and the components of `SV_Position` a pixel shader reads. Two of its shaders vkd3d 2.2 does not
compile at all (`InterlockedAdd` on a `RWByteAddressBuffer`; arithmetic of doubles): their bytecode of
`d3dcompiler_47.dll` reflects as on Windows.

**Building it.** `packaging/build-d3d11.sh` downloads DXVK (v3.2.1 and its submodules, by their commits), vkd3d
(2.2) and glslang (16.7.0, a tool of DXVK's build only) from the projects' own sites, checks them (commits,
SHA-256) and builds the libraries into `~/.cache/linbasic-studio/d3d11/` (`LINBASIC_D3D11_CACHE`), outside the
source tree; `--src FOLDER` takes sources downloaded before. `packaging/build-appimage.sh` puts them from there
into the AppImage, fetching nothing.

## Help

LinBASIC Studio does **not** include any help files: the MSDN Library is Microsoft's work and is
not redistributed. If you own the MSDN Library for Visual Studio 6.0 (October 1998 or later)
legally, LinBASIC Studio can show its VB6 reference from your own copy.

### 1. Get the help files

LinBASIC Studio needs the folder with the `.CHM` help files of VB6 and their `.CHI` index files:
`VB98.CHM`, `VBENLR98.CHM` (the language reference), `VBCON98.CHM` (the programmer's guide), the
help files of the controls (`CMCTL198.CHM`, `MSHFLX98.CHM` …) and a `.CHI` file next to each one.
In the MSDN Library this is the folder `98VS\1033` (`1033` is English; other languages have their
own number). You can take it from any of these places:

* **The MSDN Library CD (disc 1):** copy the folder `98VS\1033` from the CD to your disk.
* **A Windows computer with the MSDN Library installed:** copy the folder
  `C:\Program Files\Microsoft Visual Studio\MSDN98\98VS\1033`. This only works if the Library was
  installed with the *Full* option. A *Typical* installation leaves some files on the CD.
* **A VirtualBox virtual machine with VB6 and the MSDN Library installed** (from Linux):
  `sudo tools/rea/extract-vb6-msdn.sh <disk.vdi> <output folder>` copies, read-only, the MSDN
  Library folder of the machine (the one with the `.CHM` files) to `<output folder>/_MSDN-full`.
  That is the folder to select in step 2. The virtual machine must be powered off, and the script
  needs `sudo apt install qemu-utils ntfs-3g`.

Keep the files in a folder of your own, outside LinBASIC Studio's folders: they are not part of
LinBASIC Studio and must not be given to others.

### 2. Connect them to the IDE

1. Choose **Help → Set Help Folder…** (or **Tools → Options → Environment**, **MSDN Library (your own copy)**, **…**).
2. Select the folder with the `.CHM` and `.CHI` files (the `1033` folder). Only a folder with
   `.CHM` files is accepted.
3. LinBASIC Studio remembers the folder.

To read the `.CHM` files, LinBASIC Studio unpacks each one the first time it is used, into
`~/.cache/linbasic-studio/msdn` on Linux (`settings\cache\msdn` in the portable Windows edition).
The original files are only read, never changed. The unpacking needs one of these tools:

* **Linux:** `sudo apt install libchm-bin` (`extract_chmLib`) or `sudo apt install p7zip-full` (`7z`).
* **Windows:** 7-Zip if it is installed, otherwise `hh.exe -decompile`, which Windows already has.

### 3. Use it

F1 opens the topic of the word under the caret in the code window, of a property in the Properties
window, or of the selected control in the designer. The topic is found through the help context
numbers of the type libraries, as VB6 does. **Help → Contents**, **Index** and **Search** open the
help window of the MSDN Library: the table of contents (Visual Basic Documentation, Data Access,
Books), the keyword index, full-text search (AND / OR / NOT / NEAR, titles only, similar words,
search within the previous results), Locate, Previous / Next, Back / Forward and Print. The pages are
always shown black on white, also with the dark theme. Without a folder set, F1 and the Help menu
offer **Set Help Folder…**.

## The compiler

```
lbvc [options] PROJECT.vbp | MODULE.bas ...
  -o FILE          the executable (a Windows program: FILE.exe, with its DLLs next to it)
  --target linux|win32|win64
                   the system of the executable (default: the system lbvc runs on)
  --check          check the syntax and the types only
  --debug          with the hooks of the debugger of LinBASIC Studio
  -C               write the generated C and stop
  --codepage CP    the code page of the source files (default cp1252; the IDE uses the system's)
  --order MODE[,overflow][,bounds][,flpoint][,unrounded]
                   the code of VB6 to follow: pcode, fast, small or noopt, with Remove Integer
                   Overflow / Array Bounds / Floating Point Error Checks and Allow Unrounded
                   Floating Point Operations (default: the Compile settings of the .vbp; pcode
                   for .bas files)
  --ide            a run as the IDE makes it (Run, F5): the order of P-code, and Debug.Print
                   (a made program has no Debug.Print, as in VB6: its arguments are not evaluated)
  --temp FOLDER    the folder of the temporary files of lbvc and of the C compiler it runs
                   (default: TMPDIR, TEMP or TMP, else the folder of the system; the IDE passes
                   its own Temporary folder)
```

* In the AppImage it runs as `LinBASIC-Studio-…AppImage --lbvc …`, and on Windows as `lbvc.cmd …`.
* Errors use the `file:line:col: error: message` format, with the messages of VB6 ("Variable not
  defined", "Method or data member not found", "Type mismatch"…).
* **Order of evaluation:** VB6 does not always evaluate an expression from left to right, and the order
  depends on how it compiles (in `a + f() * g()` the calls can come in either order). lbvc follows the
  same order as VB6: Run (F5) in the IDE uses the order of the VB6 IDE (P-Code), and Make uses the order
  of the code chosen in Project Properties (P-Code or Native Code; Fast, Small or No Optimization;
  Remove Integer Overflow Checks and Remove Array Bounds Checks). The rules were measured on VB6 SP6
  (`tests/order`, `compiler/lbvc/evalorder.py`).
* **Checks and precision:** as in VB6, Single and Double expressions are computed in extended precision
  (80 bits) and rounded when a value is stored, passed or compared; a floating-point error stores its
  result (Inf, NaN) before it is raised. The advanced options of the Compile settings work as in VB6:
  Remove Integer Overflow Checks (integers wrap around), Remove Array Bounds Checks, Remove Floating
  Point Error Checks (1.#INF, -1.#IND), Allow Unrounded Floating Point Operations (`tests/checks`).
  A program built by the Tiny C Compiler (a Windows program on Windows, and a Linux program of the
  AppImage) has no extended precision: its expressions are computed in a double.

**How a program is built:**

* **Linux:** with the bundled Tiny C Compiler, or with gcc when `CC=gcc` is set, as in a source tree.
* **Windows, on Windows:** with the bundled Tiny C Compiler.
* **Windows, on Linux:** with mingw-w64 (`sudo apt install mingw-w64`).
* **The runtime:** only the libraries a program uses are linked into it — `libvbrt` always,
  `libvbforms` for forms, `libvbdb` for databases.

## Printing

The **Printer** object, the **Printers** collection, **PrintForm**, **CommonDialog.ShowPrinter** and the
**Data Report** (`PrintReport`, the Print button of its window) print on the printers of the computer: on
Linux the printers of CUPS (no package more is needed: LinBASIC Studio uses CUPS when it is there), on
Windows the printers of Windows. A printer named **LinBASIC PDF** is always in `Printers`: it writes the
printout as a PDF file (`VBRT_PRINTER_FILE`, or `<program>-printer.pdf` next to the program), and it is the
default printer when the computer has none.

As in VB6, checked against VB6 on Windows 7 with the Microsoft XPS Document Writer and the Fax printer:

* `Printers(i)` in the order of Windows, with `DeviceName`, `DriverName`, `Port` and the settings of each
  printer; `Set Printer = Printers(i)`; `TrackDefault`.
* The page in the printer's resolution: `Width` / `Height` of the paper, `ScaleWidth` / `ScaleHeight` of the
  part that can be printed, `TwipsPerPixelX` / `Y`, the default font Arial 8.28 and font sizes in whole
  pixels of the printer.
* `Orientation`, `PaperSize`, `Copies`, `Duplex`, `ColorMode`, `PrintQuality`, `PaperBin`, `Zoom` are checked
  against the printer (error 380 for a paper or a tray it does not have), and within a page they are
  error 396; `NewPage`, `EndDoc`, `KillDoc` and `Page` as VB6 counts them.
* `Printer.hDC` for the `Declare`s of GDI (on Linux the runtime's GDI draws on the page; `GetDeviceCaps`
  gives the printer's resolution and paper).
* `PrintForm`: the picture of the form at its size, at the top left of the page.
* `CommonDialog.ShowPrinter`: the Print and Print Setup dialogs of Windows 7 (printers, page range, copies,
  collate, print to file; paper, tray, orientation), `Flags`, `Copies`, `FromPage` / `ToPage`, `Min` /
  `Max`, `hDC` with `cdlPDReturnDC`, `PrinterDefault`, error 32755 with `CancelError`.
* `DataReport.PrintReport(ShowDialog, Range, PageFrom, PageTo)` on the paper of the printer.
* `Tab(n)` and `Spc(n)` of the `Print` method of the Printer, forms and PictureBoxes in columns of the
  font's average character width, as VB6.

| Variable | Effect |
|---|---|
| `VBRT_PRINTER=name` | the default printer of the program |
| `VBRT_PRINTERS=pdf` | only the LinBASIC PDF printer (the tests: no printer of the computer is used) |
| `VBRT_PRINTER_OUTPUT=file.pdf` | what would go to a printer of the computer is written to this PDF file |

## Running compiled programs

| Variable | Effect |
|---|---|
| `VBRT_LCID=1033` | the regional settings (1033 English US, 1032 Greek…; default: `LANG`) |
| `VBRT_CODEPAGE=1253` | the ANSI code page of `Asc`, `Chr` and the files |
| `VBRT_PRINTER_FILE=file.pdf` | the file of the LinBASIC PDF printer, which is then the default printer (default `<program>-printer.pdf`) |
| `VBRT_COM1=/dev/ttyUSB0` | the device of a serial port of MSComm |
| `VBRT_NO_ERRBOX=1` | an unhandled run-time error is written to stderr instead of a message box |
| `VBRT_MONKEY=1` | the test robot: clicks every button, option, list and menu item and reports every run-time error |
| `VBRT_SCREENSHOT=file.png` | a picture of the forms after `VBRT_SCREENSHOT_DELAY` ms (default 1500), then the end |
| `VBRT_TRACE=2`, `VBRT_TRACE_ONLY=send,recv`, `VBRT_TRACE_TIME=1` | each call of a `Declare` on stderr (only those of these libraries / names), with the ms in front |
| `VBRT_PROF=file` (Windows) | a sampling profiler: each ms where the program is (`S`), the caller in the .exe of a DLL (`C`, `K`: three callers) and the procedures on its stack (`I`), written every 2 s; an unstripped build (`LBVC_NOSTRIP=1`) and its `nm` name them |

`python3 tests/samples/run_samples.py <folder> <out folder>` runs the robot over every Standard EXE
project under a folder (the samples of your VB6, for example), on a virtual screen. It reports
each project as OK, ERR, COMPILE, HANG or EXIT, with the run-time errors and pictures of the forms;
for a HANG it also says in which procedure and line the program was. The robot answers Yes to every
question, and some programs delete or install things, so every program runs inside bubblewrap
(`sudo apt install bubblewrap`): the disk is read-only for it except its own folder, and it has no
network and no access to your desktop session or your screen.

## Known differences

* **Not available:**
  * MSMQ on Linux: reading a queue of another computer is error MQ_ERROR_REMOTE_MACHINE_NOT_AVAILABLE (sending to
    it, and receiving what other computers send with `LINBASIC_MSMQ_LISTEN`, work over MSMQ's protocol - only
    `DIRECT=` format names, no `PRIVATE=` / `PUBLIC=` of other computers, no security header, no ping over UDP; a
    rejected transactional message - no such queue, the wrong kind of queue - gets its order acknowledgement but no
    negative acknowledgement back to the sender; an administration queue that a Windows sender names by its
    `PRIVATE=` format name gets no acknowledgements from Linux); message authentication, encryption and
    certificates (`SenderId` and `Signature` are empty), multicast and HTTP / SRMP queues, `LookupId` and the
    `...ByLookupId` methods. MSMQ of Windows: a Persistable class compiled into the program (not a registered COM
    DLL) can be a `Body` but MSMQ cannot make it again when it is received (error REGDB_E_CLASSNOTREG; with VB6 such a
    class is always a registered DLL); a 64-bit program: an array of Variants as a `Body` is MSMQ's 24 bytes a
    Variant (VB6, 32-bit: 16) and `MSMQTransaction.Transaction` is MSMQ's E_NOTIMPL.
  * the OLE DB Simple Provider: OLE DB's pooling of data source objects (a connection string without
    `OLE DB Services=-2` makes Microsoft's ADO reuse a data source object released a moment before); a new object
    each time here. A Filter of a server cursor takes one comparison (no AND / OR). `Recordset.Save` of a provider's
    recordset writes its fields as text. A LinBASIC ActiveX DLL as the provider of a VB6 program through Microsoft's
    ADO and MSDAOSP: an error the provider raises in a member MSDAOSP calls is not in that program's `Err` (a VB6 DLL
    shares msvbvm60's `Err` with its program; the runtimes of LinBASIC and VB6 are two), and when `getRowCount`,
    `getColumnCount` or `addOLEDBSimpleProviderListener` fails while the recordset opens, the program gets the
    provider's own Source and Description (with VB6's DLL: "Method '~' of object '~' failed" / "Object was open.")
  * Remote Server Files: the earlier event interfaces of a component made with Binary Compatibility against a
    LinBASIC Studio component (VB6 keeps them in its own file, where lbvc reads them from a VB6 component) are not in
    the `.VBR`; the `Version` of a class in the `.VBR` is that of the library, as VB6 writes it
  * DCOM on Linux: a program on Linux is no DCOM server, so no callbacks reach it - no events of a DCOM object
    (`WithEvents`), and an object of the program passed as an argument is error 70 (VB6 passes it and the server
    calls it back)
  * Remote Automation on Linux: an array held in a Variant ByRef parameter goes to the server as a Variant by
    reference (VB6 passes a reference to the caller's array itself): the results are the same
  * a program that has a component compiled into it (one of your component projects it uses) creates that
    component's classes itself, even when the registry sends the class to another computer through Remote
    Automation or DCOM; `CreateObject(class, "SERVER")` always goes to that computer
  * the Automation Manager of Linux: one call at a time (AUTMGR32 one thread for each client); the policy
    *by ACL* works as *by Key*; VB6's clients reach it only through the endpoint mapper's port 135 (`--epmap`), which
    needs a right only the administrator can give (`setcap cap_net_bind_service`); its texts and window are our own
  * native code: a String variable given to a late-bound call and read again in the same expression (`s & o.F(s)`
    where F changes `s`, or a module String a late-bound member changes): VB6's native code reads the string the call
    freed (garbage, often the call's own result); LinBASIC reads the value it had before the call
  * native code without late binding: where a function changes a module variable that the same expression reads, the
    moment VB6's native code reads it depends on its registers (Integer or Long, the optimization, On Error in the
    procedure); LinBASIC may read it before or after the call where VB6 does the other (P-code: as VB6)
  * the texts of Client Registration and of the Remote Automation Connection Manager are our own; a package's
    `register.cmd` registers the remote servers with `reg.exe` instead of CLIREG32 (the same keys)
  * on Linux, ActiveX controls of other `.ocx` files and the OLE container control: they are a box with the
    control's name (a placeholder) and are not run; their data in the `.frx` is kept unchanged. Build the program
    for Windows to use them (the COM objects without a window run in Wine, see [COM and OLE](#com-and-ole))
  * the Voxware and TrueSpeech codecs of DirectPlay Voice (see [DirectX 8](#directx-8)); in DirectPlay of DirectX
    7, the IPX connection (the serial and modem connections are there, see
    [serial and modem](#directplay-over-a-serial-cable-or-a-modem)), secure sessions (`SecureOpen` opens an ordinary one), the
    DirectPlay 4 Reliable Protocol (`DPSESSION_DIRECTPLAYPROTOCOL`), and lobbies of other programs than LinBASIC
    ones (see [DirectX 7](#directx-7))
  * on Linux, DDE with programs that are not of LinBASIC Studio (see [DDE](#dde))
  * in replication: Jet adds rows of its own Nickname to `MSysOthersHistory` (with GUIDs that are in no
    `MSysGenHistory`) at points of its exchanges and of `PopulatePartial`, so that table can have fewer rows in a
    LinBASIC replica than in Jet's (the generations, the records and the exchanges are Jet's). `lbrdsd -w` answers
    faster than IIS, so exchanges that follow each other can have the same `StartTime` (whole seconds) in
    `MSysExchangeLog`, and Jet then gives such rows of an `ORDER BY StartTime` in an order of its own. A replica
    set made replicable on Linux gets new ReplicaIDs when Jet on Windows synchronizes it (Jet keeps a replica's identity only on the computer and
    path it was made for; the same for Jet 3.5), so its Design Master is then a replica for Jet; a set made on
    Windows, by Jet or by LinBASIC Studio, keeps them. Jet itself (VB6, Access) merges by
    fields the changes of two replicas only in a replica set it made replicable: in a set LinBASIC Studio made
    replicable, Jet resolves them by record (the Design Master's version wins, the other goes to the conflict table),
    and a change a LinBASIC program made in a replica before Jet first opened it can then be lost when another
    replica changed another field of the same record (see [Replication](#replication))
  * setup programs: the Package and Deployment Wizard makes portable packages (an AppImage, a folder or
    an archive)
  * the T-SQL Debugger: with SQL Server's debugging (`sp_sdidebug`, Phase 64 part 3) a batch query (Batch Query, a
    batch of the SQL editor) is stepped by LinBASIC Studio's own stepper, because SQL Server does not step an ad hoc
    batch (VB6 shows it in the window and runs it); the messages have no ODBC driver prefix (`[Microsoft][ODBC SQL
    Server Driver][SQL Server]`, VB6's connection is ODBC's, LinBASIC Studio's is TDS); Global Variables stay empty
    with SQL Server 7.0 in that mode, as in VB6 (its `SDI.DLL` gives no value); the Linux IDE needs `lbsdicli.exe` on
    the SQL Server computer (the relay) where VB6 needs DCOM to the client; that mode needs a SQL Server login (a
    Windows login is stepped by LinBASIC Studio's stepper). Without `SDI.DLL` (LinBASIC Studio's
    stepper, see [The T-SQL Debugger](#the-t-sql-debugger)) each statement is a batch of its own: it cannot step into
    triggers or into dynamic SQL (`EXEC('...')` runs as one statement), cursor variables (`DECLARE @c CURSOR`) cannot
    be debugged, `text` / `ntext` / `image` parameters are held as `varchar(8000)` / `nvarchar(4000)` /
    `varbinary(8000)`, an error that aborts the batch ends the session at that statement and `@@NESTLEVEL` is the
    level of the debugger's call stack. A program's call (64d) debugged by LinBASIC Studio's stepper (no `SDI.DLL`, a
    Windows login, or *LinBASIC Studio* in the options) runs twice - once in the debugger, rolled back, then for real
    by the program - where VB6 (and SQL Server's debugging in LinBASIC Studio) debugs the program's own call. Through
    a Windows login (the runtime's ADO) the PRINT messages have no line numbers
  * ADO with SQL Server on Linux (FreeTDS): SQLOLEDB's closed recordsets of NextRecordset for the row counts of the
    statements inside a stored procedure (`SET NOCOUNT OFF`) and for a PRINT of a statement with parameters do not come
    (FreeTDS does not report them; the Windows build gives them, `tests/db/d_nextrsw64`). When to refuse another
    statement while results are pending (MSDASQL's "Connection is busy with results for another hstmt") follows VB6's
    observed rule (a Command object bound to the connection)
  * `Recordset.Save` / MSPersist: a file of a SQL Server recordset read through MSDASQL (the ODBC driver) has the
    metadata of SQLOLEDB's (`rs:basecatalog` ...) only for SQLOLEDB connections (the tests' case); the other
    providers' files (Oracle, MySQL ...) were not compared with ADO's
  * the add-ins DTC Framework Registrar, Source Code Control and T-SQL Debugger of LinBASIC Studio's own (on Windows
    with VB6 installed, VB6's compiled ones load); on Linux, add-ins compiled for VB6 (COM DLLs: they need Windows -
    use the add-ins of LinBASIC Studio, written in BASIC; see [Add-Ins and wizards](#add-ins-and-wizards))
* **The type library of a COM server:** a class with two or more `Implements` lists its interfaces in its coclass in
  another order than VB6 (VB6's order depends neither on the order of the lines nor on that of the modules - the
  same interfaces come in another order in another class - and was not found; it decides nothing for a client:
  the places in the vtables are VB6's). The Public variables `WithEvents` of an add-in's designer (`.Dsr`) are not
  in VB6's order.
* **Add-ins compiled by VB6 in the Windows IDE (Phase 63):** the add-ins run in `lbaddinhost.exe` (all of one bitness
  in one process), not inside the IDE: their forms and tool windows are windows of that process (on top of the IDE,
  docked in it) and `VBE.MainWindow.hWnd` is the IDE's window. What cannot work out of the IDE's process: subclassing
  the IDE's windows (`SetWindowLong(GWL_WNDPROC)` on a window of another process is refused by Windows), a thread hook
  on the IDE's thread, reading or patching VB6's memory, and finding VB6's own window classes (`wndclass_desked_gsk`,
  `VbaWindow` ...) - MZ-Tools and add-ins like it use these for some features. Loading the add-in into the IDE's process
  instead was weighed and not done: the IDE is Python without COM, a 32-bit add-in cannot load into the 64-bit IDE, the
  IDE would wait on itself while the add-in calls it, and the windows such an add-in looks for are VB6's, not the IDE's
  (Qt), so even in-process those features would not find what they expect. An add-in of the other bitness (64-bit)
  runs in the other helper and does not see the 32-bit add-ins' `AddIn.Object`. When the
  clipboard is opened by another program at the moment an add-in takes the picture it just put there, the add-in gets
  no picture - in VB6 too (the IDE itself leaves the clipboard alone while an add-in works). `ReadProperty` /
  `WriteProperty` of a component without a header keep their values while the IDE runs. The add-ins of VB6 that
  LinBASIC Studio has itself are not offered a second time as COM add-ins. A VB4-style add-in: the file names it puts
  into `DoGetAddFileName`'s `FileNames()` are not read back (with `CancelDefault` True the Add File dialog is simply
  not shown); `ProjectTemplate`'s source code control events (`CheckIn` ...) never come (no SourceSafe); a form's
  `Left` / `Top` in its designer are not VB6's (VB6 gives the form's place in its designer window, 105, 105).
* **The code window and the members' Attribute lines (Phase 63, part 3):** hidden and moved as VB6's code window does
  them (VB6 oracle DEV-63c). Not copied: VB6's Edit → Undo after Tools → Procedure Attributes (with nothing else to
  undo in that window) marks the module unchanged, so a Save writes nothing and the new attributes are saved only with
  a later change - LinBASIC Studio keeps the module changed; VB6's Undo goes to the module edited last even from
  another code window - LinBASIC Studio's Undo is that of the window in front; VB6's code window has an empty line
  after the last one (a paste there leaves one empty line more at the end of the file).
* **ActiveX controls and the OLE container on Windows (Phase 62):** VB6 with Office 2000's `FM20.DLL` refuses to set
  `Text` of a Forms 2.0 `TextBox` or `ComboBox` from code (error -2147417848), fires no `Change` while the user types
  and gives `""` for `ListBox.Text`; a LinBASIC program sets the text, fires `Change` and gives the item. The number
  of `Updated` events with code 0 (`vbOLEChanged`) that a server sends while it saves can differ from VB6's (they come
  when the server sends them, and their number changes from run to run). A 32-bit `.ocx` cannot be loaded in a
  64-bit program (error 711), as with any 32-bit DLL. VB6 cannot load the old Media Player (`msdxm.ocx`) on Windows 7;
  a LinBASIC program hosts it. lbvc lets `Cancel` and `Default` of a foreign control through at compile time: VB6
  gives them only to a control that acts like a button, which the registry says (`MiscStatus`), not the type
  library - a program that uses them on another control compiles and gets error 438 when it runs, where VB6 refuses it;
  without the control's type library lbvc refuses no member. The `Err` a control made with VB6 leaves is copied into
  the program's `Err` when the call of the control returns (VB6's program and control share one `Err` object): an
  error the control sets and clears again inside one call, or sets from its own events or timers between the
  program's calls, is not seen by the program, where VB6's program would see the last state at any moment; a control
  made with LinBASIC Studio has no such `Err` to share. The `App` a VB6-made control gets is the program's own `App`
  with VB6's `_App` interface (32-bit programs; the 64-bit programs cannot load VB6 controls). A test runner that
  lists the members of the **private** classes of a Standard EXE (SimplyVBUnit, through TLI) finds them in a
  LinBASIC program, as when VB6 runs the project in its IDE; the EXE VB6 compiles has no type information for its
  private classes (TLI's `Members` gives error 445), so VB6's compiled program finds no tests there - make the test
  classes Public in an ActiveX EXE or DLL for the same result in both. A lightweight object of COM that a program
  builds in memory of `CoTaskMemAlloc` with a vtable of `AddressOf` procedures (Matthew Curland's technique, as
  SimplyVBUnit's enumerator; `tests/compile` `c123_lwenum`) works in Linux and 32-bit Windows programs; in a 64-bit
  Windows program it stops the program (the address of the block does not fit in the `Long` such code keeps it in -
  VB6 has no 64-bit programs; build such projects as `win32`). On the test VM, whose
  clipboard VirtualBox shares with the host, a `PasteOK` right after a `Delete` was False once and True in the runs
  before and after (the clipboard is the system's: another program can take it in between).
* **Visual Component Manager and Visual Modeler (Phase 60):** the repository of the VCM is a SQLite file of LinBASIC
  Studio (`.lbvcm`), not a Microsoft Repository database; VB6 does not open a `.lbvcm` (copy its items into a
  `VCM.MDB`). Writing into VB6's `VCM.MDB` (Phase 68) is off until Tools → Options allows it, and then: VB6's VCM
  writes two values of the model of a type library it does not compute (IsAccessor 1 for some methods, IsBrowsable 1
  for enum constants, in later publishes of one session of VB6): LinBASIC Studio writes 0 (VB6's value of the first
  publish); a type of a type library VB6 cannot declare (VT_I1, VT_UI2/UI4, VT_I8, VT_DECIMAL, VT_ERROR, C
  strings) gets no type object, a C array the bounds of its first dimension, a dispinterface's properties and a
  module are not imported (none of them seen in VB6's output); the subfolders of a folder that is cut and pasted are
  copied before its items (VB6 copies the items by name; a folder with subfolders was not seen); the class of an item
  whose type was not seen in the oracle (Active Document, Design-Time Control, Java, Standard Binary, VB ActiveX
  Designer Template) is the Repository's class of that name or a document's; other repositories VB6's VCM can use
  (Microsoft Repository on SQL Server, or in a Jet 4 file) are not supported - only VB6's own `VCM.MDB` (Jet 3) was
  checked against VB6; a keyword added in the Item Keywords dialog is written with the first item that has it; the whole
  file is written again for each change (a few hundred milliseconds for VB6's 3 MB `VCM.MDB`, compacted as Jet's
  CompactDatabase would), and the file is held only while it is written, not while the VCM window shows it (VB6's VCM
  keeps it open); on Linux a program of Windows (VB6 in a virtual machine, on a shared folder) cannot see that the
  file is being written. Add to project of a module template in VB6's VCM needs the folder `VB98\Template\Modules`
  (VB6's own message "Template Failed to load correctly!" otherwise, with VB6's items too). On Linux, "registering" a COM server means LinBASIC Studio's folders of type
  libraries (there is no registry of COM there), and an ActiveX control that is not a LinBASIC Studio project is a box
  in a form (see [ActiveX controls of other .ocx files](#activex-controls-of-other-ocx-files)). The templates the VCM imports and those the Visual Modeler's code generation adds
  (`modErrorHandling`, `modClassIDGenerator`) are LinBASIC Studio's own text, so their code differs from VB6's
  templates (the code written into the classes is VB6's, line for line, in `t_vmod60` and `t_vmod60b`); a `.mdl`
  LinBASIC Studio makes has its own short `properties` section instead of Rose's (Microsoft's text), which VB6's Visual
  Modeler accepts (it uses its defaults); the section of a `.mdl` read is kept. Generating a class again, VB6 rewrites
  the documentation comment of its debug variable in two lines (`'... created in` / `'Class_Initialize`); LinBASIC
  Studio keeps the line the class has. The Class Options' Instancing changes the class only in an ActiveX project
  (VB6's Standard EXE keeps its classes private). The diagrams are drawn by LinBASIC Studio (the boxes, lines and
  fonts of VB6's look a little different); the Deployment View's diagram stays empty, as VB6's for a model of a
  project.
* **Win32 API:** on Linux the windows of other programs are found and changed on X11, not on Wayland, and messages
  with data and their child windows are not there (see [Windows of other programs](#windows-of-other-programs)). SChannel on Linux has TLS 1.1, 1.2 and 1.3
  by default for clients too (Windows 7: TLS 1.0, unless the registry enables more), and its signatures are
  OpenSSL's, so a TLS session of a program has other cipher suites than on Windows 7. `CryptDecodeObjectEx` of
  `X509_ECC_PRIVATE_KEY`, which Windows 7 does not know (error 2), works on Linux.
  `GetLastError` and `WSAGetLastError` through a `Declare` give the error of the call before them; in a
  program VB6 compiled to native code they give 0, because VB6 clears the error before each call (use
  `Err.LastDllError`, which is the same in both).
* **wqweto's projects (Phase 59):** cWebView2 is checked on 32-bit Windows only: the 64-bit Windows 7 of the tests
  has no WebView2 runtime (installing it is a download of Microsoft's). Its form's caption shows Unicode text where
  VB6's shows `?` for the letters outside the ANSI code page (a caption of VB6 is ANSI); whether its two JavaScript
  calls answer within cWebView2's 2 s or time out varies from run to run, in VB6's build too. PrintersCombo on Linux
  has the frame and the arrow of Qt's combo box around the owner-drawn face, and the status line of a printer is the
  one of CUPS (`Status: Ready, Model: ..., Default printer`), not Windows' (`Printer status: Ready, Documents: 0`).
* **Help:** on Linux the `.hlp` files are shown by the reader of the runtime: the macros that the reader does
  not know are ignored, and the annotations are in `$XDG_DATA_HOME/linbasic-studio/Help` (copy the `.ANN` files of
  `%APPDATA%\Help` there to keep the notes of WinHelp). CommonDialog.ShowHelp opens a `.chm` file (VB6 calls WinHelp,
  which cannot).
  On Linux the **?** of the title bar (WhatsThisButton) is there only if the window manager draws it;
  Shift+F1 and WhatsThisMode do the same.
* **Reports** follow the fonts of the computer, so an exported report has the text of VB6's but
  not always its page breaks.
* **Windowless Controls (MSWLESS.OCX):** a new WLCombo is written with `ListCount = 0` (VB6 writes a random
  number there). The controls are drawn as the intrinsic ones of the computer; a WLList moved with the keyboard
  scrolls without a Scroll event.
* **The old controls of the VB6 CD (THREED32, GAUGE32, SPIN32, KEYSTA32, ANIBTN32, GRID32, MSOUTL32, GRAPH32):** they
  are drawn by LinBASIC (close to the .ocx, not pixel for pixel; the Graph in a serif font of the computer). MhState shows
  and keeps its Value but does not switch the Caps / Num / Scroll Lock of the system. The frames of an AniPushButton
  (its Picture) are kept in the .frm but not drawn: the caption is. The Graph's data arrays (GraphData, LabelText …) are kept
  in the .frm as VB6 wrote them; the designer does not edit them (the program can). Grid.ColIsVisible measures a column against the
  height of the grid, as GRID32.OCX does.
* **Printing:** the page is drawn at the printer's resolution up to 600 dpi; `TextWidth` follows the
  fonts of the computer (GDI's hinted widths differ by a pixel or two); `PrintForm` prints what the form
  shows (also the AutoRedraw drawing of a PictureBox, which VB6 leaves out) in the colours of the program's
  theme (`[LinBASIC] Theme`, light by default).
* **Databases:** the ISAMs Btrieve, Exchange, Lotus WKS and Paradox 7 are not supported; a database made with
  `CreateDatabase` is not secured by the workgroup, and the system tables of a workgroup file are listed but cannot be
  read with `SELECT`. HTML: a field whose name is in the header twice is not named `Table.Field` as Jet names it in a
  recordset, and a column of dates in several formats may get another type than Jet gives it. Lotus: the cell
  format records of a WK3 file are not always Jet's bytes (the values are), and the characters beyond ASCII were
  measured with the Greek code page (1253) only. Jet 4 cannot read the Paradox memos of three blocks or more that it writes itself (error
  -5016); LinBASIC reads them. A `.mdb` file is shared between LinBASIC programs, not with VB6 or Access
  programs at the same time. See [Database limits](#database-limits).
* **Microsoft Agent:** no characters are included (use your own `.acs` / `.acf` files). The timing of
  speech can differ from Agent's by a fraction of a second. On Linux voice input needs PocketSphinx, and the
  listening key works on X11 only (not under Wayland). See [Microsoft Agent](#microsoft-agent).
* **Direct3D 11 on Linux** (DXVK on Vulkan, see [Direct3D 11](#direct3d-11)): the pictures are those of WARP but
  for what two rasterizers decide each in its own way - the texture coordinate at the very edge of a primitive
  (a point sampler with a border colour can give the border there), and the edges of a multisampled picture where
  the device has another count of samples than the one asked (lavapipe: 4 for 2). The HLSL compiler is vkd3d's: the
  bytecode of a shader is not byte for byte that of `d3dcompiler_47.dll` (it does the same), so `D3DReflect` of a
  shader the program compiled itself tells vkd3d's creator, instruction counts and a few details of its own (see
  [Direct3D 11](#direct3d-11)); vkd3d 2.2 does not compile `InterlockedAdd` on a `RWByteAddressBuffer` nor arithmetic
  of doubles, and a shader it cannot compile gives its own error text. The debug layer is not there, as on Windows 7
  without the SDK (`D3D11_CREATE_DEVICE_DEBUG`: `E_FAIL`; no `ID3D11InfoQueue`). `DispCallFunc` on Linux calls the
  objects of Direct3D 11's reflection and the `IUnknown` of the runtime's Direct3D objects only (another instance:
  error 453).
* **DirectX 7:** text drawn on surfaces uses the fonts of the computer. The following follow a real display
  card rather than the VM's software DirectDraw:
  * surfaces in video memory can be made;
  * there are display modes of 8, 16 and 32 bits;
  * the color helpers of `DirectX7` (`CreateColorRGB` …) work (on Windows 7 without `d3drm.dll` they give
    error 430).

  `CreateSurfaceFromFile` stretches a picture to its nearest pixels, not with GDI's HALFTONE.

  Direct3D Retained Mode:
  * every device draws as the RGB device (also the Ramp device that the empty GUID `""` gives, which draws
    nothing at 32 bits per pixel on Windows 7; `GetColorModel` still says Ramp);
  * a texel at the very edge of a face can be the neighboring one of `d3drm.dll`'s;
  * the update callbacks of a device (`AddUpdateCallback`) are kept but not called;
  * compressed `.x` files (`tzip`, `bzip`) are not read;
  * hardware devices (`IID_IDirect3DHALDevice`) are made as the RGB device.
* **JScript in the Script Control** (Linux and 64-bit Windows): in VB6 a `try` / `catch` of the script does
  not catch an error that an object of the VB6 program itself raises (the error goes back to the program, the
  `Error` object stays clear); LinBASIC's `catch` gets it, with the object's number and description. JScript's
  `Enumerator` goes through a VB `Collection` (VB6: error 438). The modules of `Modules.Add` share the global scope of
  the script; `Date`'s `toLocaleString`, `toLocaleDateString` and `toLocaleTimeString` write English (United
  States) dates (JScript: those of Windows' regional settings); conditional compilation
  (`@cc_on`) is not there (its comments stay comments).
* **MSXML of the runtime** (Linux): a node keeps its own settings only while its document is alive - after
  `Set root = doc.documentElement: Set doc = Nothing` the queries of `root` are XSL patterns of version 3.0 and `//`
  starts at `root` (MSXML keeps the document as long as one of its nodes); `TypeName` of the `parseError` of a
  document of version 6.0 is "IXMLDOMParseError" (msxml6.dll: "IXMLDOMParseError2") and of an `XMLHTTP` /
  `ServerXMLHTTP` of version 6.0 "IXMLHTTPRequest" / "IServerXMLHTTPRequest" (msxml6.dll: "IServerXMLHTTPRequest2"
  for both). The errors of a query follow the rules measured on some 220 queries (tests/com/c_xmlq); one far from
  those may be worded otherwise than MSXML words it.
* **DirectPlay over a serial line or a modem** (see [serial and modem](#directplay-over-a-serial-cable-or-a-modem)):
  the modems are the ones named in `LINBASIC_DPLAY_MODEMS` or `dplay-modems.ini`, driven with Hayes commands
  (Windows' TAPI and its modem drivers and dialing locations are not used). Windows hangs a modem up some seconds
  after `Close` (its telephony service does it, also after the program ended); LinBASIC hangs up in `Close`, and a
  line that ends shows only as the modem's `NO CARRIER`. In a session over modems, a VB6 host on Windows XP showed
  no `DPSYS_DELETEPLAYERFROMGROUP` / `DESTROYPLAYERORGROUP` for a VB6 client of the same computer that left, but
  shows them for a LinBASIC client whose frames are the same; a LinBASIC host shows them, as a VB6 host on Windows
  7 does over a cable. The dialogs of the service providers are drawn by the runtime (their fields and values are
  Windows'), the names of the service providers are the English ones, and `GetSPCaps` of DirectPlay 8 gives the
  6 threads of Windows 7 (Windows XP: 4).
* **ActiveX Documents** (see [ActiveX Documents](#activex-documents)):
  * on Linux, and with F5 or `lbvc --udoc-host`, the documents open in LinBASIC's own document host, not in
    Internet Explorer or Office Binder; `Parent` is the host's `IWebBrowser2` object (its common members:
    `LocationName`, `LocationURL`, `Navigate`, `GoBack`, `GoForward`, `Quit`, `Busy`, `ReadyState`, `Document`,
    the size and `hWnd`). The host shows web pages with the WebBrowser of the runtime (`LINBASIC_WEB=simple`: a plain
    HTML view, as the tests use), and its menus are File, Go and Help with the document's menus merged in by
    `NegotiatePosition`.
  * an ActiveX Document EXE in Internet Explorer: after `Hyperlink.GoBack` VB6's own EXE gives one more `ExitFocus`
    just after the `EnterFocus` of the document it made again (in every run of VB6's EXE); VB6's EXE keeps that
    document a moment in a top-level window of its own process, which Windows makes active before IE's window. A
    LinBASIC EXE puts the document straight into IE's window, so it has no such window, nor that event. The DLL
    gives VB6's lines.
  * Office Binder asks "Do you want to save changes to ...?" when it closes right after the binder was saved or
    opened, where with VB6's document it closes without the question (the events of the document are VB6's either
    way, and the section answers `IsDirty` false; what keeps the Binder's own "modified" mark was not found).
  * `.vbd` files: the same bytes as VB6's Make and VB6's save, but for the CLSID of the class (each project has its
    own) and the time stamp of the root storage.
* **IIS Applications (WebClasses)** (see [IIS Applications (WebClasses)](#iis-applications-webclasses)):
  * The template copy: VB6's designer does not write it itself but hands the template to the MSHTML of the
    machine's Internet Explorer and saves what MSHTML gives back, so VB6's copy depends on the Internet Explorer
    installed (it is not VB6's code). LinBASIC writes it with the rules Internet Explorer 11 showed for the elements of
    seven templates (VB-TESTS/DEV-57/tpl57b, o2: byte for byte); an element or a layout those templates do not have
    can come out otherwise than MSHTML writes it, and a `FRAMESET` document, which IE 11 writes again whole (its own
    line wrapping, a `GENERATOR` `META` with its build number, a NUL byte at the end), is left as it is. The tags of
    the head are not listed (as VB6) but neither are `LINK`, `META`, `STYLE`, `LAYER` (VB6 lists none of them and
    `TagType` 8, 10, 13, 15 and 19 never appeared). VB6 writes the URLs of new connections into the copy only when
    the designer closes, and when the project is opened again it takes the connections from the URLs in the copies
    (a connection whose URL never reached the copy is dropped, and the tags are named again: VB-TESTS/DEV-57 conn2);
    LinBASIC writes the copy at each change and keeps the connections of the `.Dsr`.
  * `For Each` over `Request.QueryString`, `Form` and `Cookies` of LinBASIC's server gives the items in the order
    they came; ASP's (VB-TESTS/DEV-57/hash) gives them grouped by the bucket of an 11-bucket hash table - each
    bucket's items together, the buckets in the order their first item came - and its `Set-Cookie` headers in the
    reverse of that order. The bucket is known for names of up to six characters (the sum of each upper-case
    character times 5 to the power of its place, modulo 11) but not for longer ones (the 32-bit function of
    `asp.dll` was not found), so LinBASIC keeps the order of arrival rather than an order right only for short
    names. (`Session.Contents` and `Application.Contents`: the order of arrival in both.) The server runs only the
    `.asp` files of WebClasses (VB6's: `Response.Buffer`, `Response.Expires`, the WebClassManager's call); other ASP
    script is not run. `BrowserType` answers from LinBASIC's table of IIS 7.5's answers (Internet Explorer 4 to 8,
    Opera, the Default entry), or from a `browscap.ini` of your own (`LINBASIC_BROWSCAP`). ASP's error page is the
    detailed one (IIS's `scriptErrorSentToBrowser` true).
  * Requests at once: IIS's threads are LinBASIC's worker processes (its own server) or copies of the DLL (under
    IIS), so what VB6 shares between the threads of one process - a file the program opened, the objects in global
    variables - is per worker / per copy; `Application` keeps no object (ASP keeps none of VB6's either). A session
    stays with one worker, where IIS may run its requests on any thread unless it keeps an object of VB6.
  * F5 runs the WebClasses in LinBASIC's server on `127.0.0.1` and the desktop's browser, not IIS / Personal Web
    Server and Internet Explorer with a virtual folder of the project (the application's path is `/<Project>`);
    Start IIS / Stop IIS start and stop that server, not the web server of the machine.
* **DHTML Applications** (see [DHTML Applications](#dhtml-applications)):
  * VB6's DHTML Page Designer stops with an error in `MSHtmPgd.dll` when an element is inserted into a page with
    Internet Explorer 11 on the computer (VB-TESTS/DEV-61: every tool, Windows 7 32-bit), and on Windows 7 its tree
    does not open past "Document": what the tools insert (the HTML, the ID, the style) was taken from the code of
    `MSHtmPgd.dll` (its templates and the way it fills them) and seen in pages saved by VB6 on XP; the size of an
    element drawn with a tool comes from where it is drawn, which was not observed. The HTML tab of the Toolbox is
    in the designer's window, not a tab of the Toolbox window; there is no Lock (absolutely positioned elements are
    not dragged in the designer: Absolute Position and the Properties window place them). What is typed into the
    page is Chromium's editing (a new paragraph is a `<P>` as in MSHTML; bold and italic are `<B>` and `<I>`),
    written back as VB6's designer writes MSHTML's page. The page saved as with IE 11 keeps the lines of its text
    as they are, where MSHTML 11 breaks a long line of text (its rule was not found); the spaces MSHTML 11 drops
    (before an `<A>` or `<IMG>` after an element) and the padding of a rewritten start tag follow the pages seen
    (VB-TESTS/DEV-61b t5w, t5x). In the Properties window the values of the element's state (`scrollTop`,
    `selectedIndex` ...) are Chromium's, and the lists of IE 7 are those of the elements' interfaces seen on XP.
    The Help button of the "File Changed" question is not there.
  * The page in the designer is Chromium's of the IDE's Qt WebEngine: Chromium 140 in the AppImage (Qt WebEngine
    6.12), Chromium 83 in the IDE of Windows (Qt WebEngine 5.15, the last one for Windows 7), the system's from
    source, so what typing into the page makes of it can differ a little between them. Where the IDE's PyQt has no
    Qt WebEngine module (from source without PyQt6's - Debian / Ubuntu: `python3-pyqt6.qtwebengine`) the page is
    edited as HTML text, with the same tree, tools and properties. F5 in the 64-bit IDE of Windows
    falls back to `mshta.exe` where there is no 64-bit Internet Explorer (or with `LBSTUDIO_DHTML_IE64`=0): there
    the page has the document mode of an HTML Application, not IE 11's.
  * On Linux the pages are Chromium's with an emulation of Internet Explorer 11's DOM for the VB code: what the code
    reads and changes is IE 11's (the tests' 4 projects, line for line), but the page is laid out and drawn by
    Chromium (sizes and positions in pixels, fonts, the default look of the controls), CSS and the page's own
    JavaScript run as Chromium runs them, a member of IE's DOM that the emulation does not have is Chromium's or is
    missing (error 438). Cookies with `Expires` are kept in a file of LinBASIC's own for each program, not with
    Internet Explorer's; an `Expires` with the names of another language (`Format` of `modDHTML` with another
    locale) makes a cookie of the session.
* **Projects of VB3 and VB4:** forms in the binary format of VB3 are not loaded (VB6 does not load them either); a
  `.VBX` control is upgraded only when its `.VBX` file is there (as in VB6). A missing folder of a `.VBX`, such as
  `C:\WINDOWS\SYSTEM`, is looked for in the Wine prefix (`$WINEPREFIX`, or `~/.wine`), so the question can say
  "Path not found" where Windows says "File not found". The `Object =` lines can differ from VB6's in the case of the
  file name (VB6 itself writes `COMDLG32.OCX` or `comdlg32.ocx`), and the `.vbp` has no `VersionCompanyName` (VB6 takes
  it from the registered organization of Windows). The `.FRX` files of VB3 (pictures, lists) are read as VB6 reads
  them, but no project of VB3 with them was at hand to check. *Upgrade ActiveX Controls* of Project → Properties (VB6's
  `NoControlUpgrade`) is not offered: a 16-bit `.ocx` of VB4 always becomes its 32-bit one, as with VB6's default.
  In `ListTables` the `RecordCount` of the system tables (`MSys...`) is not Jet's; in `ListFields`, `SourceTable` and
  `SourceField` of a field of an expression are empty (Jet names the first field the expression uses).
* **The IDE is in English only.**

## Building from source

On Ubuntu 24.04:

```sh
sudo apt install build-essential qt6-base-dev python3-pyqt6 python3-pyqt6.qsci zip
sh runtime/build.sh            # runtime/libvbrt.a
sh runtime/db/build.sh         # runtime/libvbdb.a (SQLite, the Jet .mdb files)
sh runtime/forms/build.sh      # runtime/forms/libvbforms.a and libvbforms.so (Qt 6)
python3 compiler/lbvc.py examples/Hello/Hello.vbp -o hello
ide/run.sh examples/Hello/Hello.vbp            # the IDE from the source tree
```

* **The AppImage:** `packaging/build-tcc-linux.sh` builds the Tiny C Compiler for Linux, then
  `packaging/build-appimage.sh` builds the AppImage.
* **Direct3D 11 for the Linux programs** (DXVK, vkd3d): `packaging/build-d3d11.sh` downloads and builds them into
  `~/.cache/linbasic-studio/d3d11/` (before `build-appimage.sh`, which takes them from there; see
  [Direct3D 11](#direct3d-11)). It needs git, curl, meson, ninja, cmake, bison, flex and a C++ compiler.
* **Qt WebEngine for the IDE's DHTML Page Designer:** `packaging/fetch-webengine.sh` downloads the wheels from PyPI
  into `~/.cache/linbasic-studio/wheels/` (pinned with their SHA-256): PyQt6-WebEngine 6.140.1 for the AppImage,
  PyQtWebEngine 5.15.6 and PyQtWebEngine-Qt5 5.15.2 (win32, win64) for the Windows editions. `build-appimage.sh` and
  `make-win.py` take them from there and stop without them (`make-win.py --no-webengine`: an edition whose designer
  edits the HTML text); `fetch-webengine.sh --check` checks the cache.
* **The runtime for Windows** (`sudo apt install mingw-w64`), for `win64` and `win32`:
  1. `packaging/build-qt-windows.sh win64` builds Qt 5.15 with mingw-w64.
  2. `packaging/build-tcc.sh` builds the Tiny C Compiler for Windows. It adds the import lists of
     more DLLs of Windows (`packaging/tcc-defs/`, made from Wine's DLLs by `packaging/tcc-defs.py`).
  3. `runtime/build-win.sh win64`, `runtime/db/build-win.sh win64` and
     `runtime/forms/build-win.sh win64` build the libraries.
  4. `runtime/build-dll-win.sh win64` builds the DLLs.
* **The portable Windows editions:**
  `packaging/make-win.py win64 python-3.8.10-embed-amd64.zip out/` (and the same for `win32`).
* **A release:** `packaging/make-release.sh <version> <AppImage> <win32 folder> <win64 folder>`
  makes the release folder with one zip per system.
* **The icon:** `python3 packaging/make-icons.py` (needs Pillow) makes the icons from `ide/lbstudio/res/Icon.png`:
  `ide/lbstudio/res/appicon/` (16 to 512 pixels, for the IDE and the AppImage) and
  `packaging/win/linbasic-studio.ico` (for `LinBASIC Studio.exe`). `make-icons.py --check` checks that they are
  those of `Icon.png`, and with an AppDir or a Windows edition after it, that these have them.
* **The pictures of this README:** `docs/screenshots/make_screenshots.py`.

**Tests:** each folder of `tests/` has a `run_tests.py`.

* `lang` (the language, 23 tests), `forms` (11), `db` (databases), `comp` (ActiveX components),
  `designer` (forms made by the designer, compared byte for byte with the same forms saved by VB6),
  `dev` (MCI, MSComm, SysInfo), `com` (COM objects, in Wine), `link` (object files of C and assembler),
  `dde` (DDE between programs, on Linux and with `--wine` in Wine),
  `debugger` and `ide`.
* The language, forms, database and component tests compare the output of each program, byte for
  byte, with the output of the same program compiled by VB6.
* `LBVC_TARGET=win64` runs them as Windows programs in Wine.

## How it was reverse engineered (REA)

* **The VB6 IDE** (VB6.EXE): the menus, toolbars, dialogs and shortcuts.
* **The type libraries** of VBA, VB, VBRUN, stdole and the `.ocx` controls, read by
  `compiler/lbvc/typelib.py`: every object, member, constant, parameter and help context.
  `data/vb6` has them as JSON.
* **MSVBVM60.DLL:** the run-time error numbers and messages, and the behaviour of the language. It
  was checked with VB6-compiled probe programs whose output is kept in `tests/*/expected`. This
  covers:
  * the order of the events of forms and controls
  * number and date formatting with the regional settings
  * the `Get` / `Put` record layout
  * the rounding and overflow rules
* **The file formats:**
  * `.vbp`, `.vbg`, `.frm`, `.ctl`, `.pag`, `.dsr`
  * the binary `.frx` (pictures, lists, long texts) and the `.dsx` of the Data Report
  * all of them are written back as VB6 writes them, checked byte for byte
* **The Planet Source Code corpus:** a robot run over thousands of VB6 projects, to find what real
  programs use.
* See [the feature map](docs/rea/vb6-feature-map.md).

## Layout of the source

```
compiler/lbvc/     the compiler: lexer, parser, code generator, driver; project/ (the VB6 file
                   formats), typelib.py (COM type libraries)
runtime/           the runtime (C): libvbrt (language, VBA, files, Declare and the Windows API,
                   Scripting, MCI, MSComm, TLI in tli.c, the debugger's end), forms/ (libvbforms, C++ and Qt: forms,
                   controls, .ocx controls, user controls, Data Report, the GUI Windows API, the
                   help of the programs with CHMLib in forms/chm and the .hlp reader forms/hlp.inc),
                   db/ (libvbdb: DAO, ADO, ODBC, data binding, SQLite, Jet .mdb files)
ide/lbstudio/      the IDE (Python, PyQt6 + QScintilla; the editor of Linpad++); res/ has the icon
                   (Icon.png, and appicon/ made from it) and the logo
data/vb6/          the VB6 object model recovered by REA (type libraries, IDE menus, error messages)
examples/          the example projects (see Examples above)
tests/             the tests, compared with VB6
tools/rea/         the REA tools
tools/mkapi.py     the database of the API Viewer (ide/lbstudio/data/api/LBAPI.TXT) from MinGW-w64
packaging/         the AppImage, the Tiny C Compiler, the Windows editions, the releases
licenses/          the licenses of the third-party software
docs/              the feature map and the pictures of this README
```

## License

LinBASIC Studio is free software under the **GNU General Public License v3.0 or later** (see
`LICENSE`).

**Your programs are yours.** The runtime that goes into every program you compile (libvbrt,
libvbforms, libvbdb) is under the GPL with the **LinBASIC Studio Runtime Library Exception**
(`RUNTIME-EXCEPTION`), in the spirit of the GCC Runtime Library Exception: you may give your
compiled programs to others under any license you choose, open or closed source, without
publishing their source. Only changes to the runtime itself must stay open (GPL). The IDE and the
compiler are GPL without the exception.

The third-party software LinBASIC Studio carries, with its licenses, is listed in
[licenses/](licenses/README.md):

* the Tiny C Compiler, SQLite and CHMLib
* Python, Qt, PyQt and QScintilla
* DXVK (zlib) and vkd3d (LGPL-2.1-or-later, as shared libraries): Direct3D 11 of the Linux programs
* the editor of Linpad++

A program with forms that shows .chm help contains CHMLib (LGPL-2.1-or-later). If you give such a
program to others, give them, or offer, the C source of your program (`lbvc -C`) or its object files,
so that they can link it again with a changed CHMLib.

LinBASIC Studio is an independent project. It is not affiliated with or endorsed by Microsoft, and it
contains no VB6 or other Microsoft program, type library, help or documentation file. The
`.mdb` files and the DAO / Jet DLLs of VB6 are not part of it either, nor the run-time of VB6's DHTML Page Designer
(`MSHtmPgr.dll`), its `modDHTML` or VB6's DHTML samples (the `modDHTML` of the DHTML Application template is LinBASIC
Studio's own). The Windows editions include
only the redistributable runtime DLLs that come with Python and Qt.
Microsoft, Visual Basic and Windows are trademarks of Microsoft Corporation.
