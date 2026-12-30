@echo off
setlocal
set "ps=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
if exist "%SystemRoot%\Sysnative\WindowsPowerShell\v1.0\powershell.exe" set "ps=%SystemRoot%\Sysnative\WindowsPowerShell\v1.0\powershell.exe"
"%ps%" -NoProfile -STA -ExecutionPolicy RemoteSigned -File "%~dp0Kit\UI.ps1"
if errorlevel 1 (
  echo Please read Guide.html. If Windows blocked the file, check the downloaded ZIP before extracting it.
  pause
  exit /b 1
)
