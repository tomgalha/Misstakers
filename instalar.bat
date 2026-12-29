@echo off
setlocal
title Misstakers
set "SELF=%~f0"
set "SRC=%~dp0Misstakers.vst3"
set "DST=%CommonProgramFiles%\VST3"

if not exist "%SRC%\Contents" (
  echo.
  echo  No encuentro el plugin. Primero descomprimi el zip entero y despues abri este archivo.
  echo.
  pause
  exit /b 1
)

rem La carpeta de plugins pide permiso de administrador
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath $env:SELF -Verb RunAs"
  exit /b
)

echo.
echo  Instalando Misstakers en "%DST%" ...
xcopy "%SRC%" "%DST%\Misstakers.vst3" /E /I /Y /Q >nul
if errorlevel 1 (
  echo.
  echo  No pude reemplazar el plugin. Cerra Reaper o Ableton y proba de nuevo.
  echo.
  pause
  exit /b 1
)

rem Saca la version vieja, de cuando se llamaba Midwest Emo
if exist "%DST%\Midwest Emo.vst3" rmdir /s /q "%DST%\Midwest Emo.vst3"

echo.
echo  Listo. Ya podes abrir el DAW.
echo.
pause
