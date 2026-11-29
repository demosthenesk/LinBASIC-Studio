The tests of DDE on Windows 7 (Phase 16): in a folder of the VM, the win32 programs of LinBASIC Studio
(tests/dde/run_tests.py --wine leaves them in work/<test>-wine with their DLLs) and VB6's own programs of
the same projects, renamed vb<name>.exe. run-<test>.bat runs every pair of source and destination:
A: LinBASIC and LinBASIC, B: VB6's source and LinBASIC's destination, C: LinBASIC's source and VB6's destination.
Each A-/B-/C-<out>.txt must be expected/<out>.txt (the events of different controls in one DoEvents may come
in another order). Checked 29/11/2026: all of them.
