@echo off
REM AnalogHM Plugin Builder, modo vigilar: dejalo abierto y Claude le pasa las instrucciones a Nemotron.
cd /d "%~dp0"
where py >nul 2>nul
if %errorlevel%==0 (
  py -3 "%~dp0analoghm_builder.py" --vigilar %*
) else (
  python "%~dp0analoghm_builder.py" --vigilar %*
)
echo.
pause
