@echo off
setlocal enabledelayedexpansion

REM Portable packaging for local sharing: bundles Qt/QML and OpenSSL DLLs next to the EXE.
REM Prereqs: build Release anyclick_gui.exe with MSVC kit.

if "%QT_DIR%"=="" (
  echo Set QT_DIR to your Qt 6 MSVC install, e.g. C:\Qt\6.6.3\msvc2022_64
  exit /b 1
)

set ROOT=%~dp0\..
for %%I in ("%ROOT%") do set ROOT=%%~fI
set BUILD=%ROOT%\build
set APPDIR=%BUILD%\src\ui\qt
set EXE=%APPDIR%\anyclick_gui.exe

if not exist "%EXE%" (
  echo Build not found: %EXE%
  exit /b 1
)

"%QT_DIR%\bin\windeployqt.exe" --release --qmldir "%ROOT%\src\ui\qt" "%EXE%"

REM Copy OpenSSL v3 DLLs if available (update path if different)
if exist "C:\Program Files\OpenSSL-Win64\bin\libssl-3-x64.dll" (
  copy /Y "C:\Program Files\OpenSSL-Win64\bin\libssl-3-x64.dll" "%APPDIR%" >nul
  copy /Y "C:\Program Files\OpenSSL-Win64\bin\libcrypto-3-x64.dll" "%APPDIR%" >nul
)

REM Zip portable folder
set ZIP=%BUILD%\anyClick-windows-portable.zip
powershell -Command "Compress-Archive -Path '%APPDIR%\*' -DestinationPath '%ZIP%' -Force"

echo Created %ZIP%
exit /b 0
