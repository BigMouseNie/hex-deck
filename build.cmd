@echo off
setlocal
rem Only this PowerShell process uses RemoteSigned. No machine settings change.
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0build.ps1" %*
set "result=%errorlevel%"
if "%~1"=="" pause
exit /b %result%
