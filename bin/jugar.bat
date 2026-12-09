@echo off
setlocal
cd /d "%~dp0.."
if not exist "bin\ElEscapeDeShark.exe" (
    echo Falta el ejecutable. Abre bin\compilar.bat para generarlo.
    pause
    exit /b 1
)
"bin\ElEscapeDeShark.exe"
if errorlevel 1 pause
