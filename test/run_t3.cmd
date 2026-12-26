@echo off
rem Build + run the SDL3 phase-3 audio smoke test. Log: run_t3.log
set UNIXROOT=C:
set EMXOMFLD_TYPE=WLINK
set EMXOMFLD_LINKER=wl.exe
set EMXOMFLD_PRELINK=0
set PATH=C:\usr\bin;D:\Projects\LIBs\LIB-SDL3;%PATH%
set C_INCLUDE_PATH=C:/usr/include;C:/usr/include/os2tk45
set LIBRARY_PATH=C:/usr/lib
set BEGINLIBPATH=D:\Projects\LIBs\LIB-SDL3
set MMBASE=C:\MMOS2;
set DSPPATH=C:\MMOS2\DSP;
D:
cd \Projects\LIBs\LIB-SDL3\test
echo ==== run_t3 %DATE% %TIME% > run_t3.log
emximp -o ..\sdl3.a ..\sdl3.dll >> run_t3.log 2>&1
gcc -Zomf -Zhigh-mem -Zmap -O2 -std=gnu99 -I../sdl3/include -o t3.exe t3.c ../sdl3.a >> run_t3.log 2>&1
t3.exe %1 >> run_t3.log 2>&1
echo ==== exit %ERRORLEVEL% >> run_t3.log
