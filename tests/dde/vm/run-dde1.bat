@echo off
cd /d Z:\VB-TESTS\DEV-16\lb1
taskkill /im DdeSrv.exe /f >nul 2>nul
taskkill /im vbDdeSrv.exe /f >nul 2>nul
taskkill /im WerFault.exe /f >nul 2>nul
taskkill /im Cli2.exe /f >nul 2>nul
taskkill /im Cli3.exe /f >nul 2>nul
taskkill /im vbCli2.exe /f >nul 2>nul
taskkill /im vbCli3.exe /f >nul 2>nul
taskkill /im DdeCli.exe /f >nul 2>nul
taskkill /im vbDdeCli.exe /f >nul 2>nul
taskkill /im DdeSrv.exe /f >nul 2>nul
taskkill /im vbDdeSrv.exe /f >nul 2>nul
taskkill /im Srv2.exe /f >nul 2>nul
taskkill /im vbSrv2.exe /f >nul 2>nul
del *.txt 2>nul
start "" DdeSrv.exe
ping -n 4 127.0.0.1 > nul
DdeCli.exe
ping -n 3 127.0.0.1 > nul
move srv.txt A-srv.txt >nul
move cli.txt A-cli.txt >nul
start "" vbDdeSrv.exe
ping -n 4 127.0.0.1 > nul
DdeCli.exe
ping -n 3 127.0.0.1 > nul
move srv.txt B-srv.txt >nul
move cli.txt B-cli.txt >nul
start "" DdeSrv.exe
ping -n 4 127.0.0.1 > nul
vbDdeCli.exe
ping -n 3 127.0.0.1 > nul
move srv.txt C-srv.txt >nul
move cli.txt C-cli.txt >nul
echo done > run.txt
