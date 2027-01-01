@echo off
setlocal
cd /d "%~dp0"
title Rivals Infinity - Joaquin Maker
echo RIVALS INFINITY    /    BETA 04    /    JOAQUIN MAKER
echo.
echo Requires Steam Rivals on Windows, Python 3.10+ and PowerShell 7.
echo A separate copy will be created under Local AppData.
echo Missing resources will be downloaded from GitHub.
echo Steam subscriptions stay unchanged. Close Rivals before continuing.
echo.
if /i "%~1"=="--test" goto check
choice /C YN /M "Continue"
if errorlevel 2 exit /b 1
:check
where python.exe >nul 2>&1 || goto missing
where pwsh.exe >nul 2>&1 || goto missing
set "DEST=%LOCALAPPDATA%\Joaquin Maker\Rivals Infinity Beta 04"
if /i "%~1"=="--test" set "DEST=%~2"
python.exe -I -S -B -X utf8 installer\setup.py "%DEST%" "Infinity-recursos.zip" e87b5418881b6e367d9e4250f6cbafd093ba9b075ab71ec753e856f0826b0e90
if errorlevel 1 goto failed
echo Verified. Open Infinity.exe in the build folder.
if /i "%~1"=="--test" exit /b 0
explorer.exe /select,"%DEST%\build\Infinity.exe"
pause
exit /b 0
:missing
echo Missing requirements. See INSTALL.md for Python and PowerShell.
:failed
echo Installation failed.
if /i not "%~1"=="--test" pause
exit /b 1
