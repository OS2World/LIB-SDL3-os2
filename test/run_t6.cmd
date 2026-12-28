@echo off
rem Build + run the SDL3 FPU control word test. Log: run_t6.log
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
echo ==== run_t6 %DATE% %TIME% > run_t6.log
emximp -o ..\sdl3.a ..\sdl3.dll >> run_t6.log 2>&1
gcc -Zomf -Zhigh-mem -Zmap -O2 -std=gnu99 -I../sdl3/include -o t6.exe t6.c ../sdl3.a >> run_t6.log 2>&1
t6.exe %1 >> run_t6.log 2>&1
echo ==== exit %ERRORLEVEL% >> run_t6.log
