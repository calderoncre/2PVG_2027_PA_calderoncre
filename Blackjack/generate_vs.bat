@echo off
setlocal
set "version=%~1"
if not defined version set "version=vs2026"
"%~dp0tools\premake\windows\premake5.exe" --file="%~dp0premake5.lua" "%version%"
exit /b %errorlevel%
