@echo off
rem Build one satellite library.  Usage: build.cmd image (or ttf, mixer, net).  Log: <name>.log
set UNIXROOT=C:
set EMXOMFLD_TYPE=WLINK
set EMXOMFLD_LINKER=wl.exe
set EMXOMFLD_PRELINK=0
set PATH=C:\usr\bin;%PATH%
set C_INCLUDE_PATH=C:/usr/include;C:/usr/include/os2tk45
set LIBRARY_PATH=C:/usr/lib
D:
cd \Projects\LIBs\LIB-SDL3\addons
echo ==== %1 %DATE% %TIME% > %1.log
make -k -f %1.mk >> %1.log 2>&1
echo ==== done >> %1.log
