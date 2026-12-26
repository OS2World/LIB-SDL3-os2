@echo off
rem Build and run the satellite library tests.  Logs: <test>.log
set UNIXROOT=C:
set EMXOMFLD_TYPE=WLINK
set EMXOMFLD_LINKER=wl.exe
set EMXOMFLD_PRELINK=0
set PATH=C:\usr\bin;%PATH%
set C_INCLUDE_PATH=C:/usr/include;C:/usr/include/os2tk45
set LIBRARY_PATH=C:/usr/lib
set MMBASE=C:\MMOS2;
set DSPPATH=C:\MMOS2\DSP;
set ETC=C:\MPTN\ETC
set BEGINLIBPATH=D:\Projects\LIBs\LIB-SDL3;D:\Projects\LIBs\LIB-SDL3\addons
D:
cd \Projects\LIBs\LIB-SDL3\addons\test
if exist splash.flac del splash.flac
flac -s -o splash.flac splash.wav > flac.log 2>&1
echo ==== timg > timg.log
emximp -o sdl3img.a ..\sdl3img.dll >> timg.log 2>&1
gcc -Zomf -Zhigh-mem -O2 -std=gnu99 -I../../sdl3/include -I../image/include -o timg.exe timg.c sdl3img.a ../../package/out/sdl3.a -lm >> timg.log 2>&1
timg.exe >> timg.log 2>&1
echo ==== end >> timg.log
echo ==== tttf > tttf.log
emximp -o sdl3ttf.a ..\sdl3ttf.dll >> tttf.log 2>&1
gcc -Zomf -Zhigh-mem -O2 -std=gnu99 -I../../sdl3/include -I../ttf/include -o tttf.exe tttf.c sdl3ttf.a ../../package/out/sdl3.a -lm >> tttf.log 2>&1
tttf.exe >> tttf.log 2>&1
echo ==== end >> tttf.log
echo ==== tmix > tmix.log
emximp -o sdl3mix.a ..\sdl3mix.dll >> tmix.log 2>&1
gcc -Zomf -Zhigh-mem -O2 -std=gnu99 -I../../sdl3/include -I../mixer/include -o tmix.exe tmix.c sdl3mix.a ../../package/out/sdl3.a -lm >> tmix.log 2>&1
tmix.exe >> tmix.log 2>&1
echo ==== end >> tmix.log
echo ==== tnet > tnet.log
emximp -o sdl3net.a ..\sdl3net.dll >> tnet.log 2>&1
gcc -Zomf -Zhigh-mem -O2 -std=gnu99 -I../../sdl3/include -I../net/include -o tnet.exe tnet.c sdl3net.a ../../package/out/sdl3.a -lm >> tnet.log 2>&1
tnet.exe >> tnet.log 2>&1
echo ==== end >> tnet.log
