@echo off
rem Build: MinGW-w64 g++ / gcc + SDL2 (msys64). One exe: started plainly it is the launcher (src\launcher.c + src\port\lui.c), --play the game.
rem The finished game goes to D:\ai\compiled\Fury of the Furries\ : exe + DLLs + run.bat + manual.html + lang\ ; the game files come from
rem the player's own copy (the launcher imports them). A running fury.exe is locked: then it is copied as fury.new.exe (renamed at the next build).
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "OUT=D:\ai\compiled\Fury of the Furries"
set "PY=C:\Users\pmiha\AppData\Local\Python\pythoncore-3.14-64\python.exe"
cd /d "%~dp0"
if not exist build mkdir build
rem Nuked-OPL3 (LGPL 2.1, third_party\nuked-opl3) and the shared port code (src\port: launcher window, languages, messages, filters, touch buttons)
gcc -O2 -c ..\third_party\nuked-opl3\opl3.c -o build\opl3.o
if errorlevel 1 exit /b 1
set "CF=-O2 -Wall -Wno-unused-parameter -IC:/msys64/mingw64/include -IC:/msys64/mingw64/include/SDL2"
for %%s in (lui lang osd crt bicubic touchart) do (
  gcc %CF% -c src\port\%%s.c -o build\%%s.o
  if errorlevel 1 exit /b 1
)
gcc %CF% -c src\launcher.c -o build\launcher.o
if errorlevel 1 exit /b 1
rem the icon and the launcher's background: own drawings (tools\make_art.py, from code, nothing of the game), kept in art\
if not exist art\launcher_logo.bmp "%PY%" -I tools\make_art.py
set "ICON="
if not exist build\icon.o if exist art\fury.ico (
  (echo 1 ICON "../art/fury.ico"> build\icon.rc) && windres -I build build\icon.rc build\icon.o
)
if exist build\icon.o set "ICON=build\icon.o"
g++ -std=c++17 -IC:/msys64/mingw64/include -IC:/msys64/mingw64/include/SDL2 -Dmain=SDL_main -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -o build\fury.exe src\main.cpp build\opl3.o build\lui.o build\lang.o build\osd.o build\crt.o build\bicubic.o build\touchart.o build\launcher.o %ICON% -lmingw32 -lSDL2main -lSDL2 -lcomdlg32 -lgdi32 -lshell32 -lole32 -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic -mwindows
if errorlevel 1 exit /b 1
copy /y "C:\msys64\mingw64\bin\SDL2.dll" build\ >nul
copy /y "C:\msys64\mingw64\bin\libwinpthread-1.dll" build\ >nul
echo kesz: build\fury.exe
if not exist "%OUT%" mkdir "%OUT%"
if exist "%OUT%\fury.new.exe" (move /y "%OUT%\fury.new.exe" "%OUT%\fury.exe" >nul 2>nul)
copy /y build\fury.exe "%OUT%\" >nul 2>nul
if errorlevel 1 (
  copy /y build\fury.exe "%OUT%\fury.new.exe" >nul
  echo FIGYELEM: fury.exe fut, fury.new.exe neven masolva - a kovetkezo buildnel atnevezodik
)
copy /y build\SDL2.dll "%OUT%\" >nul 2>nul
copy /y build\libwinpthread-1.dll "%OUT%\" >nul 2>nul
copy /y run_compiled.bat "%OUT%\run.bat" >nul
if exist docs\manual.html copy /y docs\manual.html "%OUT%\" >nul
if not exist "%OUT%\data" mkdir "%OUT%\data"
copy /y art\launcher_scene.bmp "%OUT%\data\" >nul
copy /y art\launcher_logo.bmp "%OUT%\data\" >nul
if not exist "%OUT%\lang\game" mkdir "%OUT%\lang\game"
if exist lang\hu.txt copy /y lang\*.txt "%OUT%\lang\" >nul
if exist lang\game\hu.txt copy /y lang\game\*.txt "%OUT%\lang\game\" >nul
echo masolva: %OUT%
