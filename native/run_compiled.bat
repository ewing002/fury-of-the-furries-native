@echo off
rem Inditas: run.bat [palyaszam]
rem A jatekmappa: az exe melletti DAT/DEC/KMD/PIC/SND/SPR mappak, vagy a fury_settings.ini "gamedir=" sora, vagy a regi telepites.
cd /d "%~dp0"
fury.exe "" %1
