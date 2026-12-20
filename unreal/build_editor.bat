@echo off
rem World Family Fighters - C++ Editor-Modul bauen (UE 5.8)
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" WorldFamilyFightersEditor Win64 Development -Project="C:\Users\Lars\WorldFamilyFightersUE\WorldFamilyFighters.uproject" -WaitMutex -NoHotReload > C:\Users\Lars\WorldFamilyFightersUE\build.log 2>&1
echo BUILD_EXIT %ERRORLEVEL% >> C:\Users\Lars\WorldFamilyFightersUE\build.log
