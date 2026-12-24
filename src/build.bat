@echo off
rem Compiles main.cpp into plugins\GTA4DialoguesVolume.asi. Needs Visual Studio 2022 or its Build Tools with C++.
setlocal
cd /d "%~dp0"
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist obj mkdir obj
cl /nologo /std:c++20 /O2 /MT /EHsc /W4 /utf-8 /LD main.cpp /Fo:obj\ /Fe:..\plugins\GTA4DialoguesVolume.asi || exit /b 1
