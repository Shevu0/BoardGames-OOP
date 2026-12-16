@echo off
REM Builds the Windows GUI for all games (C++17) and opens it.
REM Uses g++ if installed, otherwise the Visual Studio 2022 compiler (cl).
cd /d "%~dp0"
setlocal EnableDelayedExpansion
REM Collect every .cpp file except main.cpp (console menu) and XO-Windows.cpp (doctor's example)
set SRC=
for %%f in (*.cpp) do if /i not "%%f"=="XO-Windows.cpp" if /i not "%%f"=="main.cpp" set SRC=!SRC! %%f
set LOG=%TEMP%\bg_build_log.txt
set PATH=C:\msys64\mingw64\bin;C:\msys64\ucrt64\bin;%PATH%
echo Building the games, please wait...
where g++ >nul 2>&1
if %errorlevel%==0 (
  g++ -std=c++17 %SRC% -o games_gui.exe -mwindows -static > "%LOG%" 2>&1
) else (
  call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
  cl /nologo /std:c++17 /EHsc /utf-8 %SRC% /Fe:games_gui.exe user32.lib gdi32.lib > "%LOG%" 2>&1
)
copy /y "%LOG%" build_log.txt > nul
del /q *.obj 2>nul
if not exist games_gui.exe (
  echo BUILD FAILED - see build_log.txt
  type build_log.txt
  pause
  exit /b 1
)
start "" games_gui.exe
