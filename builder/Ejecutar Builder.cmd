@echo off
REM AnalogHM Plugin Builder: Claude planea, Nemotron escribe el codigo.
cd /d "%~dp0"
where py >nul 2>nul
if %errorlevel%==0 (
  py -3 "%~dp0analoghm_builder.py" %*
) else (
  python "%~dp0analoghm_builder.py" %*
)
echo.
pause
