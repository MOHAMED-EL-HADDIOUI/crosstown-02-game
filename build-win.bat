@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "CXX=g++"
where g++ >nul 2>nul || if exist "C:\TDM-GCC-64\bin\g++.exe" set "CXX=C:\TDM-GCC-64\bin\g++.exe"
set "WINDRES=windres"
where windres >nul 2>nul || if exist "C:\TDM-GCC-64\bin\windres.exe" set "WINDRES=C:\TDM-GCC-64\bin\windres.exe"
"%CXX%" --version >nul 2>nul
if errorlevel 1 (
  echo ERROR: g++ was not found. Install TDM-GCC or add g++ to PATH.
  exit /b 1
)
"%WINDRES%" --version >nul 2>nul
if errorlevel 1 (
  echo ERROR: windres was not found. Install TDM-GCC or add windres to PATH.
  exit /b 1
)
echo Compiling gridlock.rc with "%WINDRES%" ...
"%WINDRES%" "gridlock.rc" -O coff -o "gridlock.res.o"
if errorlevel 1 (
  echo ERROR: resource compilation failed.
  exit /b 1
)
echo Building gridlock.exe with "%CXX%" ...
"%CXX%" -std=c++17 -O2 -Wa,-mbig-obj -mwindows -municode -static -static-libgcc -static-libstdc++ "gridlock.cpp" "gridlock.res.o" -o "gridlock.exe" -lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32
if errorlevel 1 (
  echo ERROR: build failed.
  exit /b 1
)
if not exist "gridlock.exe" (
  echo ERROR: gridlock.exe was not produced.
  exit /b 1
)
echo Built "%~dp0gridlock.exe"
exit /b 0
