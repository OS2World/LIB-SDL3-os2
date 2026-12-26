@echo off
rem Build + run the SDL3 fullscreen test. Log: run_t5.log
set UNIXROOT=C:
set EMXOMFLD_TYPE=WLINK
set EMXOMFLD_LINKER=wl.exe
set EMXOMFLD_PRELINK=0
set PATH=C:\usr\bin;D:\Projects\LIBs\LIB-SDL3;%PATH%
set C_INCLUDE_PATH=C:/usr/include;C:/usr/include/os2tk45
set LIBRARY_PATH=C:/usr/lib
set BEGINLIBPATH=D:\Projects\LIBs\LIB-SDL3
D:
cd \Projects\LIBs\LIB-SDL3\test
echo ==== run_t5 %DATE% %TIME% > run_t5.log
emximp -o ..\sdl3.a ..\sdl3.dll >> run_t5.log 2>&1
gcc -Zomf -Zhigh-mem -Zmap -O2 -std=gnu99 -I../sdl3/include -o t5.exe t5.c ../sdl3.a >> run_t5.log 2>&1
t5.exe %1 >> run_t5.log 2>&1
echo ==== exit %ERRORLEVEL% >> run_t5.log
