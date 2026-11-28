@echo off
rem Builds bin\HeatDlssBridge.asi (taa mode) and bin\HeatDlssBridgeFinal.asi (final mode).
rem Needs Visual Studio 2022+ (or Build Tools) with the C++ x64 tools and a Windows 10/11 SDK.
setlocal
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VS=%%i
if not defined VS (echo Visual Studio C++ tools not found & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set SRC=%~dp0src\native-probe
set NGX=%~dp0build\ngx-headers
set OBJ=%~dp0build\obj
set OUT=%~dp0bin
if not exist "%NGX%\nvsdk_ngx.h" powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\Get-NgxHeaders.ps1" -Destination "%NGX%" || exit /b 1
if not exist "%OBJ%" mkdir "%OBJ%"
if not exist "%OUT%" mkdir "%OUT%"
pushd "%OBJ%"
for %%f in (buffer hook trampoline) do cl /nologo /O2 /MT /c "%SRC%\minhook\src\%%f.c" || exit /b 1
cl /nologo /O2 /MT /c "%SRC%\minhook\src\hde\hde64.c" || exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /MT /W3 /LD "/I%NGX%" "%SRC%\bridge-dlaa.cpp" buffer.obj hook.obj trampoline.obj hde64.obj /Fe:"%OUT%\HeatDlssBridge.asi" /link d3d11.lib dxgi.lib dxguid.lib user32.lib bcrypt.lib d3dcompiler.lib || exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /MT /W3 /LD "/I%NGX%" "%SRC%\bridge-final.cpp" buffer.obj hook.obj trampoline.obj hde64.obj /Fe:"%OUT%\HeatDlssBridgeFinal.asi" /link d3d11.lib dxgi.lib dxguid.lib user32.lib bcrypt.lib d3dcompiler.lib || exit /b 1
popd
echo Built: %OUT%\HeatDlssBridge.asi, %OUT%\HeatDlssBridgeFinal.asi
