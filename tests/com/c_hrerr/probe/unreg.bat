@echo off
rem unreg.bat: removes what reg.bat registered
reg delete "HKCU\Software\Classes\CLSID\{6C1B5E20-7D3A-4C55-9E61-0B8F3A2D4C71}" /f >nul 2>nul
reg delete "HKCU\Software\Classes\LbDispErr.Probe" /f >nul 2>nul
