@echo off
rem Compile tout : bibliotheque Java, jeu de demo, JGL.3dsx et JGL.cia
cd /d "%~dp0"
python tools\build_lib.py --test || goto fin
set MSYSTEM=MSYS
set CHERE_INVOKING=1
set DEVKITPRO=/opt/devkitpro
set DEVKITARM=/opt/devkitpro/devkitARM
C:\devkitPro\msys2\usr\bin\bash.exe -lc "make && $DEVKITARM/bin/arm-none-eabi-strip -o build/jgl.elf JGL.elf" || goto fin
copy /y JGL.3dsx dist\ >nul
tools\bannertool.exe makebanner -i assets\banniere_home.png -a assets\jingle.wav -o build\jgl.bnr || goto fin
tools\bannertool.exe makesmdh -s "JGL" -l "Java Game Launcher" -p "JGL" -i icon.png -o build\jgl.icn || goto fin
tools\makerom.exe -f cia -o dist\JGL.cia -rsf assets\jgl.rsf -target t -exefslogo -elf build\jgl.elf -icon build\jgl.icn -banner build\jgl.bnr -major 1 -minor 0 -micro 0 || goto fin
echo.
echo OK : dist\JGL.cia, dist\JGL.3dsx et dist\demo.jar
:fin
if not "%1"=="auto" pause
