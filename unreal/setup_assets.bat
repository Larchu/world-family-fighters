@echo off
rem Assets importieren + Arena-Level bauen (nach erfolgreichem Build)
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" C:\Users\Lars\WorldFamilyFightersUE\WorldFamilyFighters.uproject -run=pythonscript -script=C:\Users\Lars\WorldFamilyFightersUE\Scripts\setup_project.py -unattended -nopause -nosplash > C:\Users\Lars\WorldFamilyFightersUE\setup.log 2>&1
echo SETUP_EXIT %ERRORLEVEL% >> C:\Users\Lars\WorldFamilyFightersUE\setup.log
