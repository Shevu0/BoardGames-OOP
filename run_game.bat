@echo off
REM Builds the Qt GUI (see build_gui.bat) and opens it.
cd /d "%~dp0"
call build_gui.bat || (pause & exit /b 1)
start "" "build\BoardGames.exe"
