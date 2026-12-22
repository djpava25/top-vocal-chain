@echo off
REM Chat con Nemotron (AnalogHM). Deja esta ventana abierta mientras lo usas.
cd /d "%~dp0"
where py >nul 2>nul
if %errorlevel%==0 (
  py -3 "%~dp0chat_nemotron.py"  %*
) else (
  python "%~dp0chat_nemotron.py"  %*
)
echo.
pause
