@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 2
for /f "usebackq delims=" %%v in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%v"
if not defined VSROOT exit /b 3
call "%VSROOT%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 4
if not exist build mkdir build
pushd build
cl /nologo /std:c++17 /EHsc /MT /O1 /GL /Gy /Gw /W3 /utf-8 /DUNICODE /D_UNICODE /LD ..\src\Control50.cpp /link /LTCG /OPT:REF /OPT:ICF /INCREMENTAL:NO /out:RoAPad_50.dll /def:..\src\Control50.def Xinput.lib user32.lib gdi32.lib || exit /b 5
"%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe" /nologo /target:winexe /win32icon:..\media\Infinity.ico /optimize+ /out:Infinity.exe /reference:System.Windows.Forms.dll ..\Infinity.cs ..\installer\RuntimeTrust.cs || exit /b 8
"%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe" /nologo /optimize+ /r:System.Drawing.dll /out:Atlas.exe ..\installer\Atlas.cs || exit /b 9
"%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe" /nologo /optimize+ /r:System.Drawing.dll /out:Title.exe ..\installer\Title.cs || exit /b 9
if /i "%~1"=="test" (
 cl /nologo /std:c++17 /EHsc /O1 /GL /utf-8 ..\tests\icons.cpp /Fe:icons.exe || exit /b 6
 icons.exe || exit /b 7
)
popd
