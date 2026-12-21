@echo off
rem Compila (si hace falta) y arranca servidor + grua + lacado.
rem La logica esta en iniciar_todo.ps1, que busca Qt solo.
rem   iniciar_todo.bat                  compila y arranca
rem   iniciar_todo.bat sin-compilar     solo arranca
rem   iniciar_todo.bat comprobar        solo muestra lo que encuentra
rem   iniciar_todo.bat qt C:\Qt\6.11.2\mingw_64    usa esa carpeta de Qt
setlocal
set "ARGS="
if /I "%~1"=="sin-compilar" set "ARGS=-SinCompilar"
if /I "%~1"=="comprobar" set "ARGS=-SoloComprobar"
if /I "%~1"=="qt" set "ARGS=-Qt "%~2""
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0iniciar_todo.ps1" %ARGS%
echo.
pause
