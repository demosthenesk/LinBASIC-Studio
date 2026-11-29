# LinBASIC Studio

**A Visual Basic 6 compatible development environment for Linux and Windows.**

> **1.2.2** adds DDE: links between programs with the `Link…` properties, methods and events of VB6, with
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
  * add-ins written in BASIC, as in VB6: the Addin project, its Connect designer and the VBIDE objects
    (without COM: the add-in is a program of its own that talks to the IDE)
  * F1 help from your own MSDN Library (see [Help](#help): how to copy its files and connect them)

## Contents

* [Screenshots](#screenshots)
* [Download](#download)
* [Quick start](#quick-start)
* [Windows](#windows)
* [Examples](#examples)
* [The IDE](#the-ide)
* [Add-Ins and wizards](#add-ins-and-wizards)
* [The language](#the-language)
* [Forms and controls](#forms-and-controls)
* [Databases](#databases)
* [Windows API](#windows-api)
* [Your own C and assembler code](#your-own-c-and-assembler-code-object-files)
* [COM and OLE](#com-and-ole)
* [DDE](#dde)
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
unzip LinBASIC-Studio-1.1.2-linux-x86_64.zip
cd LinBASIC-Studio-1.1.2-linux-x86_64
chmod +x LinBASIC-Studio-1.1.2-x86_64.AppImage
./LinBASIC-Studio-1.1.2-x86_64.AppImage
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
./LinBASIC-Studio-1.1.2-x86_64.AppImage --lbvc examples/Hello/Hello.vbp -o hello                        # Linux
./hello
./LinBASIC-Studio-1.1.2-x86_64.AppImage --lbvc examples/Notepad/Notepad.vbp --target win64 -o out/Notepad.exe   # Windows
```

A program with forms gets `libvbforms.so` next to it and uses the Qt 6 of the computer when it runs on
its own (`sudo apt install libqt6widgets6`).

## Windows

The Windows editions are portable. Extract the zip anywhere you can write to, such as your
Documents folder or a USB stick (not *Program Files*), and start `LinBASIC Studio.exe`. Nothing is
installed, and the settings stay in the `settings` folder next to it.

```
LinBASIC-Studio-1.1.2-win64\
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
* On Windows, `Declare` calls the real DLLs (kernel32, user32 and your own, `__stdcall` on 32-bit).
  The code page and the regional settings are those of Windows.
* Windows 7 needs SP1 with the Universal C Runtime update KB2999226, which Windows Update installs.
* Qt 6 needs Windows 10, so the Windows IDE and the Windows programs use Qt 5.15 and Python 3.8, the
  last versions for Windows 7. The IDE is written for PyQt6 and runs on PyQt5 under the names of PyQt6.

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
    icons, cursors and custom resources in a `.res` file, byte for byte as VB6 writes it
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
  * File → Print with the options of VB6 (code, Form Image, Form As Text; Print to File as PDF)
* **The Object Browser (F2):** the libraries, classes and members of VB / VBA / VBRUN, of the
  References and Components and of your own project, with Search and View Definition.
* **The debugger:** breakpoints (F9), Step Into (F8), Step Over (Shift+F8), Step Out
  (Ctrl+Shift+F8), Run To Cursor (Ctrl+F8), Set Next Statement (Ctrl+F9), Break (Ctrl+Break),
  Locals, Watches (also Break When Value Is True / Changes), Quick Watch (Shift+F9), Call Stack
  (Ctrl+L), Error Trapping, the values under the mouse and the Immediate window.
* **Refactoring:**
  * Definition (Shift+F2), Last Position (Ctrl+Shift+F2) and Find References (Shift+F12)
  * Rename Symbol (Ctrl+Shift+R): variables, procedures, properties, Types, Enums, controls with
    their event procedures, forms, classes and modules
  * Extract Procedure (Ctrl+Shift+M)
* **The designers of the Data Environment and the Data Report.**
* **Output:** compile errors and run-time errors go to the Output tab at the bottom (with
  Immediate, Locals, Watches and References), and a double click opens the code at the line.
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
* **Data Object Wizard:** classes that are a source of data from the commands of a Data Environment,
  and user controls bound to them (single record, ListBox, ComboBox, DataGrid).
* **Visual Data Manager:** the VisData of VB6 (Add-Ins → Visual Data Manager): Access `.mdb` databases
  (Jet 3 and Jet 4) and ODBC sources; the Database Window with properties, tables, indexes
  and queries; the SQL Statement window; record forms (Table, Dynaset, Snapshot; with or without a Data
  control, or a grid) with Find and Seek; Table Structure (Add Field, Add Index, Print Structure); Copy
  Structure, Query Builder, Data Form Designer (a form added to the project), Global Replace,
  Attachments, Import / Export, transactions, Compact and Repair. The ISAM formats (dBASE, FoxPro,
  Paradox, Btrieve, Excel, Text) and workgroup security are in the menus and give the messages of Jet.
* **Package and Deployment Wizard** (and `lbvc --package`): a portable package of the program with
  everything it needs: on Linux an AppImage, a folder or a `.tar.gz`; for Windows a folder or a `.zip`
  (no setup program).
* **API Viewer:** the Constants, Declares and Types of the Windows API for VB6 (32 bits), copied into
  the code (Insert) or to the clipboard. Its database, `LBAPI.TXT` (4342 Declares, 26318 Constants,
  2351 Types), is made by `tools/mkapi.py` from the headers and import libraries of MinGW-w64; the
  status bar tells which procedures the runtime carries out itself on Linux. It also runs on its own:
  `python3 -m lbstudio.apiviewer`.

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
  * late binding of Object and Variant, `CallByName`, `TypeOf … Is`
* **Errors:** On Error GoTo / Resume / Resume Next, Err.Raise, Err.Number / Description / Source /
  HelpContext, with the error numbers and messages of VB6 (measured on VB6 SP6). Some details:
  * `Error$(n)` and `Err.Raise n` know only the 87 texts of VBA. Other numbers get "Application-defined
    or object-defined error".
  * `Err.Raise 0` (or a number above 65535) is error 5. An HRESULT becomes its VB error (`&H80070005`
    is 70) or "Automation error".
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
  * ActiveX DLL and EXE projects, with Instancing (including SingleUse and GlobalMultiUse)
  * user controls (`.ctl`) with PropertyBag, Extender and Ambient, and property pages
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
  The `.hlp` files of WinHelp 3.1 and 4 (all their compressions) are shown on Linux by a reader of the
  runtime, a window as WinHelp 4: Help Topics (Contents of the `.cnt` file, Index, Find), the
  non-scrolling region, jumps and pop-ups, bitmaps and metafiles, the common macros (JumpId, PopupId,
  ExecFile, CreateButton, BrowseButtons …); on Windows by WinHelp, as VB6.
* **Graphics:** `Print`, `Cls`, `PSet`, `Line`, `Circle`, `Point`, `PaintPicture`, Scale and ScaleMode,
  AutoRedraw, the Paint event, LoadPicture / SavePicture, the Screen, Clipboard and App objects.
  The Printer object writes a PDF file.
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

* **Multimedia:** `mciSendString` and the MCI devices waveaudio, sequencer (MIDI), avivideo,
  mpegvideo and cdaudio. On Linux they play through GStreamer.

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
* [Databases in the IDE](#databases-in-the-ide)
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
* **One program at a time:**
  * a `.mdb` file is not shared between programs that change it at the same time, as it is on a Jet
    network share
  * there is no record locking between programs, and no `.ldb` lock file is made
  * several databases, and several `Database` objects of the same file in one program, work as in VB6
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
  * Users and Groups need Jet's workgroup security (`system.mdw`), which LinBASIC Studio has not: they
    give Jet's errors for a database without one
* **RDO 2.0:** rdoEngine, rdoEnvironment, rdoConnection, rdoQuery, rdoResultset and their
  collections, over ODBC, with the error numbers of RDO.
* **Data binding:**
  * the Data control, the ADO Data Control, the RemoteData control, bound controls and the
    BindingCollection
  * DBGrid, DataGrid, DBList / DBCombo, DataList / DataCombo, MSHFlexGrid and DataRepeater
  * the DataFormat of the controls (StdDataFormat: number, currency, date, boolean, picture and custom
    formats, the Format / UnFormat events)
* **Data Environment and Data Report:** commands, hierarchies (MSDataShape) and aggregates, and the
  report sections. A report can be previewed, printed to PDF, and exported to HTML or text.

### Other databases: ODBC and linked tables

* **ODBC:** ADO (MSDASQL), RDO and DAO (`OpenDatabase` of an ODBC source, `RegisterDatabase`)
  reach SQL Server, MySQL / MariaDB, PostgreSQL, Oracle, SQLite and other ODBC databases. They go
  through unixODBC on Linux and odbc32.dll on Windows; install the driver of your database.
* **Pass-through queries** and **ODBC linked tables** of a `.mdb` run on the ODBC source.
* **Other `.mdb` files in Jet SQL:** `SELECT … FROM [;database=other.mdb].T` and `IN 'other.mdb'`. A
  file changed this way is written back too.

### Databases in the IDE

The database tools of the IDE work through the same runtime as the programs, so they read and write
`.mdb` files the same way. These are the Visual Data Manager, the Data View, the Query Designer, the
Data Form Wizard, the Data Object Wizard, the Data Environment designer, and the DataSource / DataField
lists of the Properties window. A database you change in the Visual Data Manager is a `.mdb` file
that Access opens.

### Database limits

* **Crosstab queries:**
  * `TRANSFORM … PIVOT` is kept in the file, but running it gives error 3001
* **Not supported:**
  * the workgroup security of Jet (`SYSTEM.MDW`, users, groups and permissions)
  * the ISAM formats of Jet (dBASE, FoxPro, Paradox, Excel, Text), which give error 3170 ("Couldn't
    find installable ISAM")
  * replication: `MakeReplica` and `Synchronize` do nothing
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
* **gdi32:** pens, brushes, fonts, memory DCs with `BitBlt` / `StretchBlt`, `GetDIBits` / `StretchDIBits`,
  regions, `TransparentBlt` and `AlphaBlend`.
* **comdlg32:** `GetOpenFileName`, `GetSaveFileName`, `ChooseColor`.
* **oleaut32:** `SysAllocString`, `SysAllocStringLen`, `SysAllocStringByteLen`, `SysStringLen`,
  `SysStringByteLen`, `SysReAllocString`, `SysFreeString`.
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
* `Err.LastDllError` is `GetLastError` right after the call. A call with a String argument (not
  `vbNullString`) or an `As String` result leaves 0 when the procedure does not set an error.
  `Err.Clear` and a missing DLL also leave 0. On Linux, the procedures of the runtime give the Windows
  error codes (2, 3, 5, 80, 183, 203 ...).

Code of your own in C or assembler is called with `Declare` too, from a DLL or from an object file linked
into the program: see [Your own C and assembler code](#your-own-c-and-assembler-code-object-files).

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
* **Another DLL:** call it from VB with its own `Declare`, or load it in the C code with
  `LoadLibrary` and `GetProcAddress`.

It cannot use the C library of another compiler, which is not linked in: Pelles C's `crt.lib` and the
`libcmt.lib` of Visual C++ are not available. Neither are the helpers that a compiler takes from its
own library for some operations, for example `__chkstk` for a large array on the stack, or 64-bit
division on 32-bit with some compilers. Such code can be given as a DLL instead. An import library (the `.lib` of a DLL) is not linked either: give the
DLL itself to `Declare`.

### When it does not link

File → Make stops with one of these messages in the Output window:

* `the object file a Declare names is not found`: the file is not in the folder of the project or in
  its `win32\`, `win64\` or `linux/` folder.
* `an object of x86, the program is win64` (or of x64 for win32): the object file was made for the other
  Windows. Put each build in the folder of its target.
* `an object file of Windows; for a Linux program put an ELF object … next to it`: there is no `.o` for Linux.
* `a 32-bit object; a Linux program of LinBASIC Studio is 64-bit`: build the object with `-m64` (the default
  of gcc on x86-64).
* `is an import library of a DLL`: the `.lib` only points to a DLL. Give the DLL to `Declare`.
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
* [Events of COM objects](#events-of-com-objects)
* [Implements: objects of the program called by COM](#implements-objects-of-the-program-called-by-com)
* [Errors](#errors)
* [ActiveX controls of other .ocx files](#activex-controls-of-other-ocx-files)
* [The OLE container control](#the-ole-container-control)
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

An interface that VB6 refuses for `Implements` gives VB6's compile error (`Bad interface for
Implements: method does not return HRESULT`, `… has out-only or LCID parameter`).

### Errors

The errors of COM objects arrive in `Err`, as in VB6: the object's own `Number`, `Source` and
`Description` (through `IErrorInfo`), or VB6's error for the HRESULT.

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

### ActiveX controls of other .ocx files

**Project → Components** lists the controls that are registered or in the folders of the
references. A checked control goes to the Toolbox, and it is drawn on the form like the built-in ones.

* **On Windows** the control itself runs inside the form (it is hosted by `AtlAxWin` of Windows). It
  keeps the properties saved in the `.frm` and `.frx`, fires its events, and has the Extender
  (`Left`, `Top`, `Visible`, `TabIndex`, `Tag` …), and it takes part in the focus and Tab order.
* **In the designer** the control draws itself. On Linux it is drawn through Wine, if Wine is
  installed; without Wine it is a box with its name. Its properties are shown in the Properties
  window, as the type library describes them, and they are saved as VB6 saves them.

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

The common controls of VB6 (MSCOMCTL, COMDLG32, the grids, MSChart, Winsock …) are not taken from
COM: LinBASIC Studio has its own (see [Forms and controls](#forms-and-controls)). They work on Linux
too.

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

It works on Windows. In-place editing and the menus of the server inside the form are not supported:
the object is edited in the window of its own program.

### What LinBASIC Studio has itself

These libraries are LinBASIC Studio's own, so they work on Linux and on Windows without anything of
Microsoft installed. A reference to them, or `CreateObject` of one of their classes, uses LinBASIC
Studio's version and not COM:

* DAO, ADO (also ADOR), ADOX and RDO (see [The object libraries](#the-object-libraries))
* the Scripting Runtime: `FileSystemObject`, `Dictionary`, `TextStream`
* the binding and formatting libraries: `BindingCollection`, `StdDataFormat`
* the classes of the program and of its ActiveX DLL and EXE projects (see [The language](#the-language))

```vb
Dim cat As Object                        ' ADOX of LinBASIC Studio: no MDAC, no Wine
Set cat = CreateObject("ADOX.Catalog")
cat.Create "Provider=Microsoft.Jet.OLEDB.4.0;Data Source=" & App.Path & "\new.mdb"
```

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
* **What is there:** Wine has its own VBScript, JScript, RegExp, MSXML, Script Control and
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

* ActiveX controls of other `.ocx` files and the OLE container control on Linux (see above)
* on Linux, the members of an interface that only a `Declare` could pass (records, `void *`): the objects are
  in Wine, another process, so such a call is error 430
* in-place editing of OLE objects, and the menus of an OLE server inside the form
* the classes of the program as COM servers for other programs (ActiveX DLL and EXE projects are
  compiled into the program that uses them, without registration)
* Users and Groups of ADOX (they need the workgroup file of Jet, `system.mdw`)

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
  A Windows program built by the Tiny C Compiler on Windows has no extended precision (its long
  double is a double).

**How a program is built:**

* **Linux:** with the bundled Tiny C Compiler, or with gcc when `CC=gcc` is set, as in a source tree.
* **Windows, on Windows:** with the bundled Tiny C Compiler.
* **Windows, on Linux:** with mingw-w64 (`sudo apt install mingw-w64`).
* **The runtime:** only the libraries a program uses are linked into it — `libvbrt` always,
  `libvbforms` for forms, `libvbdb` for databases.

## Running compiled programs

| Variable | Effect |
|---|---|
| `VBRT_LCID=1033` | the regional settings (1033 English US, 1032 Greek…; default: `LANG`) |
| `VBRT_CODEPAGE=1253` | the ANSI code page of `Asc`, `Chr` and the files |
| `VBRT_PRINTER_FILE=file.pdf` | where the Printer object and the reports print (default `<program>-printer.pdf`) |
| `VBRT_COM1=/dev/ttyUSB0` | the device of a serial port of MSComm |
| `VBRT_NO_ERRBOX=1` | an unhandled run-time error is written to stderr instead of a message box |
| `VBRT_MONKEY=1` | the test robot: clicks every button, option, list and menu item and reports every run-time error |
| `VBRT_SCREENSHOT=file.png` | a picture of the forms after `VBRT_SCREENSHOT_DELAY` ms (default 1500), then the end |

`python3 tests/samples/run_samples.py <folder> <out folder>` runs the robot over every Standard EXE
project under a folder (the samples of your VB6, for example), on a virtual screen. It reports
each project as OK, ERR, COMPILE, HANG or EXIT, with the run-time errors and pictures of the forms;
for a HANG it also says in which procedure and line the program was. The robot answers Yes to every
question, and some programs delete or install things, so every program runs inside bubblewrap
(`sudo apt install bubblewrap`): the disk is read-only for it except its own folder, and it has no
network and no access to your desktop session or your screen.

## Known differences

* **Not available:**
  * on Linux, ActiveX controls of other `.ocx` files and the OLE container control (they need Windows; the
    COM objects without a window run in Wine, see [COM and OLE](#com-and-ole))
  * DirectX 7 / 8 and Microsoft Agent on Linux
  * on Linux, DDE with programs that are not of LinBASIC Studio (see [DDE](#dde))
  * setup programs: the Package and Deployment Wizard makes portable packages (an AppImage, a folder or
    an archive)
* **Win32 API:** a window of another program cannot be found or changed on Linux. `FindWindow`
  finds the program's own forms.
* **Help:** on Linux the `.hlp` files are shown by the reader of the runtime: the files of WinHelp 3.0
  (1990) are not read, annotations and the hotspots of `.shg` pictures are not supported, and the macros
  that the reader does not know are ignored. CommonDialog.ShowHelp opens a `.chm` file (VB6 calls WinHelp,
  which cannot).
  On Linux the **?** of the title bar (WhatsThisButton) is there only if the window manager draws it;
  Shift+F1 and WhatsThisMode do the same.
* **Reports** follow the fonts of the computer, so an exported report has the text of VB6's but
  not always its page breaks.
* **Databases:** crosstab queries (`TRANSFORM … PIVOT`) do not run, and the ISAM formats of Jet and
  its workgroup security (`SYSTEM.MDW`, Groups / Users) are not supported. A `.mdb` file is not shared
  between programs that change it at the same time. See [Database limits](#database-limits).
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
                   Scripting, MCI, MSComm, the debugger's end), forms/ (libvbforms, C++ and Qt: forms,
                   controls, .ocx controls, user controls, Data Report, the GUI Windows API, the
                   help of the programs with CHMLib in forms/chm and the .hlp reader forms/hlp.inc),
                   db/ (libvbdb: DAO, ADO, ODBC, data binding, SQLite, Jet .mdb files)
ide/lbstudio/      the IDE (Python, PyQt6 + QScintilla; the editor of Linpad++)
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
* the editor of Linpad++

A program with forms that shows .chm help contains CHMLib (LGPL-2.1-or-later). If you give such a
program to others, give them, or offer, the C source of your program (`lbvc -C`) or its object files,
so that they can link it again with a changed CHMLib.

LinBASIC Studio is an independent project. It is not affiliated with or endorsed by Microsoft, and it
contains no VB6 or other Microsoft program, type library, help or documentation file. The
`.mdb` files and the DAO / Jet DLLs of VB6 are not part of it either. The Windows editions include
only the redistributable runtime DLLs that come with Python and Qt.
Microsoft, Visual Basic and Windows are trademarks of Microsoft Corporation.
