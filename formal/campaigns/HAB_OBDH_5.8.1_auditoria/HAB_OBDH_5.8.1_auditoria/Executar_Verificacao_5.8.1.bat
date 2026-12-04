@echo off
setlocal
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Executar_Verificacao_5.8.1.ps1" %*
set "RC=%ERRORLEVEL%"
echo.
echo Codigo final: %RC%
pause
exit /b %RC%
