@echo off
rem regsnap.cmd OUTFILE - Phase 65: the registry keys of the oracle components (RaSrv65, RaDll65) as text (reg query /s)
set O=%1
echo === snapshot %date% %time% > %O%
for %%k in (RaSrv65.CCalc65 RaSrv65.CItem65 RaSrv65.CDeny65 RaDll65.CDll65) do reg query HKCR\%%k /s >> %O% 2>&1
for %%c in ({8FADDAFE-D48D-4B36-89A0-C5E5984A9892} {49A98C75-749A-46FB-903E-99FDF8274F47} {F60D794D-0DCD-4678-8BAB-9497C82F14BE} {ED72F508-2CC6-4A0A-90AE-A95B92A8FAB8}) do (
  reg query HKCR\CLSID\%%c /s >> %O% 2>&1
  reg query HKCR\AppID\%%c /s >> %O% 2>&1
)
for %%i in ({0B5F5B53-E74E-452B-8F8E-E18063423535} {F5018730-C679-4FE4-8BB5-5D308C37FDAF} {0DC367A7-5725-401E-BC09-94784BECAC80} {A815EE67-39F7-4BBB-B1D4-3AC304F8BA52} {62BFAC34-495A-4D67-AF29-0CCD57DC5B10}) do reg query HKCR\Interface\%%i /s >> %O% 2>&1
for %%t in ({C4A60808-4262-4100-8C28-7B48434A7DBA} {7289C293-AE0E-4EEC-8A03-7F04F2F37982}) do reg query HKCR\TypeLib\%%t /s >> %O% 2>&1
reg query "HKLM\SOFTWARE\Microsoft\Automation Manager" /s >> %O% 2>&1
reg query HKCR\AppID\RaSrv65.exe /s >> %O% 2>&1
reg query HKCU\Software\Microsoft\Clireg /s >> %O% 2>&1
reg query HKLM\Software\Microsoft\Clireg /s >> %O% 2>&1
