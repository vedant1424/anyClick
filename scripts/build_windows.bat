@echo off
setlocal enabledelayedexpansion

set ROOT_DIR=%~dp0..\

cmake -S %ROOT_DIR% -B %ROOT_DIR%\build -DCMAKE_BUILD_TYPE=Release
cmake --build %ROOT_DIR%\build --config Release -j

echo Built at %ROOT_DIR%\build


