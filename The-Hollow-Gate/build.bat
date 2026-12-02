@echo off
setlocal
cd /d "%~dp0"
g++ -std=c++20 -O2 -Wall -Wextra -isystem include -Isrc src\main.cpp lib\libraylib.a lib\libglfw3.dll.a -static -lopengl32 -lgdi32 -lwinmm -lshell32 -luser32 -mwindows -o game.exe
if errorlevel 1 (
 echo Build failed. Rebuild with 64-bit MinGW-w64 g++ on PATH.
 pause
 exit /b 1
)
echo Built game.exe
exit /b 0
