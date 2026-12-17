@echo off
rem f_probe (LinBASIC Studio, Windows in the VM): Host.exe made by lbvc --target win32 next to this file, with the
rem folders a1 (LbProbeA.dll + LbProbeC.ocx of a1 and c1) and a2 (those of a2 and c2); nothing registered.
rem Each case writes out.txt, copied to out_<case>.txt: compare with expected\out_<case>.txt (VB6's, registered).
pushd %~dp0
del /q out*.txt Host.components 2>nul
echo path=a1> Host.components
Host.exe
copy /y out.txt out_1.txt >nul
echo path=a2> Host.components
echo path=a1>> Host.components
Host.exe
copy /y out.txt out_2.txt >nul
del /q Host.components
Host.exe
copy /y out.txt out_none.txt >nul
echo done> done.txt
popd
