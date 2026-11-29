@echo off
cd /d Z:\VB-TESTS\DEV-16\lb2
taskkill /im Srv2.exe /f >nul 2>nul
taskkill /im vbSrv2.exe /f >nul 2>nul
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
start "" Srv2.exe
ping -n 4 127.0.0.1 > nul
echo built >> srv.txt
start "" Cli3.exe
ping -n 6 127.0.0.1 > nul
Cli2.exe
ping -n 3 127.0.0.1 > nul
move srv.txt A-srv.txt >nul
move cli.txt A-cli.txt >nul
move cli3.txt A-cli3.txt >nul
start "" vbSrv2.exe
ping -n 4 127.0.0.1 > nul
echo built >> srv.txt
start "" Cli3.exe
ping -n 6 127.0.0.1 > nul
Cli2.exe
ping -n 3 127.0.0.1 > nul
move srv.txt B-srv.txt >nul
move cli.txt B-cli.txt >nul
move cli3.txt B-cli3.txt >nul
start "" Srv2.exe
ping -n 4 127.0.0.1 > nul
echo built >> srv.txt
start "" vbCli3.exe
ping -n 6 127.0.0.1 > nul
vbCli2.exe
ping -n 3 127.0.0.1 > nul
move srv.txt C-srv.txt >nul
move cli.txt C-cli.txt >nul
move cli3.txt C-cli3.txt >nul
echo done > run.txt
