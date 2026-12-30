@echo off
setlocal
if not exist "%~1" (
  echo Usage: Build.cmd "FULL_PATH_TO_ACIII.EXE"
  exit /b 1
)
for %%m in (QuickSelect Stealth EnglishKeys BAM\Diagnostics BAM\Combat) do (
    call "%~dp0%%m\Build.cmd" "%~f1" || exit /b 1
)
echo All release modules and offline tests passed.
