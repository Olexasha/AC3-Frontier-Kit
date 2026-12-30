@echo off
setlocal
if not exist "%~1" exit /b 1
if "%~1"=="" exit /b 2
if exist "%~dp0build" exit /b 3
mkdir "%~dp0build" || exit /b 4
pushd "%~dp0build" || exit /b 5
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 6
set "opts=/nologo /std:c++17 /MT /O2 /W4 /WX /utf-8 /EHsc"
cl.exe %opts% /LD ..\Trace.cpp /link /Brepro /out:AC3_BAM_Trace.asi /DYNAMICBASE /NXCOMPAT || exit /b 7
cl.exe %opts% ..\TraceTest.cpp /link /out:TraceTest.exe || exit /b 8
TraceTest.exe "%~1" || exit /b 9
dumpbin.exe /nologo /dependents AC3_BAM_Trace.asi
popd
