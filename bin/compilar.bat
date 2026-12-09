@echo off
setlocal
cd /d "%~dp0.."
set "COMPILADOR=gcc"
if exist "C:\msys64\ucrt64\bin\gcc.exe" set "COMPILADOR=C:\msys64\ucrt64\bin\gcc.exe"
"%COMPILADOR%" -std=c99 -O2 -Wall -Wextra -I bin/raylib/include src/main.c src/juego.c src/cinematica.c src/escena.c src/rostro.c bin/raylib/libraylib.a -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32 -lole32 -o bin/ElEscapeDeShark.exe
if errorlevel 1 (
    echo No se pudo compilar. Usa GCC de MSYS2 UCRT64 de 64 bits.
    exit /b 1
)
echo Compilacion lista. Abre bin\jugar.bat.
