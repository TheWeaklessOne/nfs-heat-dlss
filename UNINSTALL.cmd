@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0heat-dlss.ps1" uninstall %*
pause
