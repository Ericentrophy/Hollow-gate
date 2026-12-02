@echo off
setlocal
cd /d "%~dp0"
if exist game.exe goto launch
where g++ >nul 2>nul
if errorlevel 1 if exist "C:\msys64\mingw64\bin\g++.exe" set "PATH=C:\msys64\mingw64\bin;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
call build.bat
if errorlevel 1 exit /b 1
:launch
start "" "%~dp0game.exe" %*
