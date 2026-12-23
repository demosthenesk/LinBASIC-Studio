@echo off
rem Phase 62: sc.bat DIR EXE SCEN SECS - one scenario of a test in C:\p62\DIR: EXE SCEN run, killed after SECS+8 s with
rem the servers it started (mspaint, wordpad, winword, excel)
cd /d C:\p62\%1
start "" %2 %3 %4
set /a W=%4+8
ping -n %W% 127.0.0.1 > nul
taskkill /f /im %2 > nul 2>&1
for %%p in (mspaint.exe wordpad.exe winword.exe excel.exe) do taskkill /f /im %%p > nul 2>&1
if exist out-%3.txt type out-%3.txt
