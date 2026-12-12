@echo off
rem Banc d'essai PC (Visual Studio Build Tools, 32 bits comme la 3DS)
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul 2>nul
cd /d "%~dp0"
if not exist out mkdir out
set F=/nologo /utf-8 /std:c11 /O2 /Zi /D_CRT_SECURE_NO_WARNINGS /D_CRT_NONSTDC_NO_WARNINGS /wd4244 /wd4267 /Foout\ /Fdout\
cl %F% /Feout\host.exe main_host.c ..\source\vm.c ..\source\interp.c ..\source\native.c ..\source\audio.c ..\source\image.c ..\source\gfx.c ..\source\util.c
cl %F% /Feout\ui_host.exe ui_host.c ..\source\ui.c ..\source\gfx.c ..\source\util.c
