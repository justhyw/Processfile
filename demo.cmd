@echo off
setlocal
chcp 65001 >nul
title ProcessFiles - WSL demo
echo ProcessFiles / Ubuntu-24.04
"%SystemRoot%\System32\wsl.exe" -d Ubuntu-24.04 --cd "%~dp0." --exec sh test.sh
if errorlevel 1 goto failed
echo Demo passed.
pause
exit /b 0
:failed
echo Demo failed. Check the output above.
echo Stop any previous copy of this server before running the demo.
pause
exit /b 1
