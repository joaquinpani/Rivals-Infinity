@echo off
setlocal
cd /d "%~dp0"
title Rivals Infinity - Joaquin Maker
echo RIVALS INFINITY    /    BETA 01    /    JOAQUIN MAKER
echo.
echo Se requiere Rivals of Aether de Steam en Windows, Python 3.10+ y PowerShell 7.
echo Se creara una copia independiente en tu carpeta local de aplicaciones.
echo Si falta el paquete de recursos se descargara de la version oficial en GitHub.
echo No se modificaran Steam ni suscripciones. Cierra Rivals antes de continuar.
echo.
if /i "%~1"=="--test" goto check
choice /C SN /M "Continuar"
if errorlevel 2 exit /b 1
:check
where python.exe >nul 2>&1 || goto missing
where pwsh.exe >nul 2>&1 || goto missing
set "DEST=%LOCALAPPDATA%\Joaquin Maker\Rivals Infinity Beta 01"
if /i "%~1"=="--test" set "DEST=%~2"
python.exe -X utf8 installer\setup.py "%DEST%" "Infinity-recursos.zip" e87b5418881b6e367d9e4250f6cbafd093ba9b075ab71ec753e856f0826b0e90
if errorlevel 1 goto failed
echo Instalacion verificada. Abre Infinity.exe en la carpeta build.
if /i "%~1"=="--test" exit /b 0
explorer.exe /select,"%DEST%\build\Infinity.exe"
pause
exit /b 0
:missing
echo Faltan dependencias. Consulta LEEME.md para Python y PowerShell.
:failed
echo No se completo la instalacion.
if /i not "%~1"=="--test" pause
exit /b 1
