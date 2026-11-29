@echo off
rem Forditas: MinGW-w64 g++ + SDL2 (msys64)
rem A kesz, indithato jatek helye (szabaly: D:\ai\compiled\<projekt>\): exe + DLL-ek + run.bat; a jatekadat az eredeti telepitesbol jon
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "OUT=D:\ai\compiled\Fury of the Furries"
cd /d "%~dp0"
if not exist build mkdir build
rem Nuked-OPL3 (LGPL 2.1, third_party\nuked-opl3) C-ben, kulon targykodkent
gcc -O2 -c ..\third_party\nuked-opl3\opl3.c -o build\opl3.o
if errorlevel 1 exit /b 1
g++ -std=c++17 -IC:/msys64/mingw64/include/SDL2 -Dmain=SDL_main -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -o build\fury.exe src\main.cpp build\opl3.o -lmingw32 -lSDL2main -lSDL2 -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic -mwindows
if errorlevel 1 exit /b 1
copy /y "C:\msys64\mingw64\bin\SDL2.dll" build\ >nul
copy /y "C:\msys64\mingw64\bin\libwinpthread-1.dll" build\ >nul
echo kesz: build\fury.exe
if not exist "%OUT%" mkdir "%OUT%"
copy /y build\fury.exe "%OUT%\" >nul
if errorlevel 1 (echo HIBA: nem sikerult masolni - fut a jatek? & exit /b 1)
copy /y build\SDL2.dll "%OUT%\" >nul
copy /y build\libwinpthread-1.dll "%OUT%\" >nul
copy /y run_compiled.bat "%OUT%\run.bat" >nul
echo masolva: %OUT%
