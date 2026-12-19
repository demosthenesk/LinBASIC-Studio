@echo off
rem reg.bat DLL: registers LbDispErr.Probe (lbdisperr32.dll or lbdisperr64.dll, a full path) for the user; unreg.bat
set C={6C1B5E20-7D3A-4C55-9E61-0B8F3A2D4C71}
reg add "HKCU\Software\Classes\CLSID\%C%" /ve /d "LbDispErr.Probe" /f >nul
reg add "HKCU\Software\Classes\CLSID\%C%\InprocServer32" /ve /d "%~1" /f >nul
reg add "HKCU\Software\Classes\CLSID\%C%\InprocServer32" /v ThreadingModel /d Apartment /f >nul
reg add "HKCU\Software\Classes\CLSID\%C%\ProgID" /ve /d "LbDispErr.Probe" /f >nul
reg add "HKCU\Software\Classes\LbDispErr.Probe\CLSID" /ve /d "%C%" /f >nul
