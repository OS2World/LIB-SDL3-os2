@echo off
set UNIXROOT=C:
set EMXOMFLD_TYPE=WLINK
set EMXOMFLD_LINKER=wl.exe
set EMXOMFLD_PRELINK=0
set PATH=C:\usr\bin;%PATH%
set C_INCLUDE_PATH=C:/usr/include;C:/usr/include/os2tk45
set LIBRARY_PATH=C:/usr/lib
D:
cd \Projects\LIBs\LIB-SDL3\test
echo ==== gp > gp.log
gcc -Zomf -o gp.exe gp.c >> gp.log 2>&1
gp.exe >> gp.log 2>&1
