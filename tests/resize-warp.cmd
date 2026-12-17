@echo off
setlocal
set "ROOT=%~dp0.."
set "OBJ=%ROOT%\build\obj"
if not exist "%OBJ%\hde64.obj" (echo Run build.cmd first. & exit /b 1)
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
pushd "%OBJ%" || exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /MT /W3 "/I%ROOT%\build\ngx-headers" "%~dp0resize-warp.cpp" buffer.obj hook.obj trampoline.obj hde64.obj /Fe:resize-warp.exe /link d3d11.lib dxgi.lib dxguid.lib user32.lib bcrypt.lib d3dcompiler.lib
if not errorlevel 1 resize-warp.exe
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
