@echo off
REM Builds the Qt GUI into the "build" folder and copies the Qt DLLs next to it.
REM Uses the Qt 6 + MinGW kit installed in C:\Qt (set QT_DIR to use another Qt).
cd /d "%~dp0"

if not defined QT_DIR set QT_DIR=C:\Qt\6.12.0\mingw_64
set PATH=C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;%QT_DIR%\bin;%PATH%

echo Building the games, please wait...
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_PREFIX_PATH=%QT_DIR% > build_log.txt 2>&1 || goto failed
cmake --build build >> build_log.txt 2>&1 || goto failed
windeployqt --no-translations --no-system-d3d-compiler --no-opengl-sw build\BoardGames.exe >> build_log.txt 2>&1 || goto failed
echo Build finished: build\BoardGames.exe
exit /b 0

:failed
echo BUILD FAILED - see build_log.txt
type build_log.txt
exit /b 1
