@echo off
rem Build SDL3 for ArcaOS.  Output is appended to build.log.
rem Usage: build.cmd [target]   (default: all; -k keeps going to list all errors)
set UNIXROOT=C:
set EMXOMFLD_TYPE=WLINK
set EMXOMFLD_LINKER=wl.exe
set EMXOMFLD_PRELINK=0
set PATH=C:\usr\bin;%PATH%
set C_INCLUDE_PATH=C:/usr/include;C:/usr/include/os2tk45
set LIBRARY_PATH=C:/usr/lib
D:
cd \Projects\LIBs\LIB-SDL3
echo ==== build %1 %DATE% %TIME% >> build.log
make -k -f Makefile.os2 %1 >> build.log 2>&1
echo ==== build exit %ERRORLEVEL% >> build.log
