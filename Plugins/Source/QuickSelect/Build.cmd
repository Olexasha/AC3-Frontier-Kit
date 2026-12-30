@echo off
setlocal
if not exist "%~1" exit /b 1
pushd "%~dp0" || exit /b 1
if exist build exit /b 2
mkdir build || exit /b 3
pushd build || exit /b 4
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 5
set "opts=/nologo /std:c++17 /MT /O2 /W4 /WX /utf-8 /EHsc"
cl.exe %opts% /LD ..\QuickSelect.cpp /link /Brepro /out:AC3_QuickSelect.asi /DYNAMICBASE /NXCOMPAT || exit /b 6
cl.exe %opts% ..\Test.cpp /link /out:Test.exe || exit /b 7
Test.exe "%~1" || exit /b 8
cl.exe %opts% ..\TestHeavy.cpp /link /out:TestHeavy.exe || exit /b 19
TestHeavy.exe || exit /b 20
cl.exe %opts% ..\TestNaval.cpp /link /out:TestNaval.exe || exit /b 21
TestNaval.exe || exit /b 22
cl.exe %opts% ..\TestSound.cpp /link /out:TestSound.exe || exit /b 17
TestSound.exe || exit /b 18
set "sdk=..\SDK"
if not exist "%sdk%\reshade.hpp" exit /b 9
cl.exe %opts% /external:I"%sdk%" /external:anglebrackets /external:W0 ..\TestIcons.cpp /link /out:TestIcons.exe || exit /b 14
TestIcons.exe "%~dp1." || exit /b 15
cl.exe %opts% ..\Atlas.cpp || exit /b 9
Atlas.exe || exit /b 10
rc.exe /nologo /fo Hud.res ..\Hud.rc || exit /b 11
cl.exe %opts% /external:I"%sdk%" /external:anglebrackets /external:W0 /LD ..\Hud.cpp Hud.res /link /Brepro /out:AC3_QuickSelectHUD.addon64 /DYNAMICBASE /NXCOMPAT || exit /b 12
dumpbin.exe /nologo /dependents AC3_QuickSelect.asi AC3_QuickSelectHUD.addon64 || exit /b 13
popd
popd
