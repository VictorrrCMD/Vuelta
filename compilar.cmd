@echo off
setlocal
cd /d "%~dp0"
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo No se encontro Visual Studio con C++. & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1

if not exist obj mkdir obj
cl /nologo /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /Fo:obj\ /Fe:obj\genicono.exe src\genicono.c || exit /b 1
obj\genicono.exe src\vuelta.ico || exit /b 1
rc /nologo /fo obj\vuelta.res src\vuelta.rc || exit /b 1
cl /nologo /utf-8 /W4 /O1 /GL /MT /Fo:obj\ /Fe:Vuelta.exe src\vuelta.c obj\vuelta.res ^
  /link /SUBSYSTEM:WINDOWS /MANIFEST:NO /LTCG /OPT:REF /OPT:ICF user32.lib gdi32.lib shell32.lib comctl32.lib advapi32.lib dwmapi.lib || exit /b 1
echo Listo: Vuelta.exe
