@echo off
rem Start: the launcher (settings, game files, Play). "run.bat --play" starts the game directly.
cd /d "%~dp0"
start "" fury.exe %*
