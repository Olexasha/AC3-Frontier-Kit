@echo off
setlocal
if not exist "%~1" exit /b 1
pushd "%~dp0" || exit /b 1
if exist build exit /b 2
mkdir build || exit /b 3
pushd build || exit /b 4
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 5
set "opts=/nologo /std:c++17 /MT /O2 /W4 /WX /utf-8 /EHsc"
cl.exe %opts% ..\Test.cpp /link /out:Test.exe || exit /b 6
Test.exe "%~1" || exit /b 7
cl.exe %opts% /LD ..\EnglishKeys.cpp /link /Brepro /out:AC3_EnglishKeys.asi /DYNAMICBASE /NXCOMPAT || exit /b 8
dumpbin.exe /nologo /dependents AC3_EnglishKeys.asi || exit /b 9
popd
popd
