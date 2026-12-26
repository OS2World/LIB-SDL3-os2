@echo off
rem Make the import libraries from sdl3.dll.  Log: make_libs.log
set UNIXROOT=C:
set PATH=C:\usr\bin;%PATH%
D:
cd \Projects\LIBs\LIB-SDL3
if not exist package\out mkdir package\out
echo ==== make_libs %DATE% %TIME% > package\make_libs.log
emximp -o package\out\sdl3.a sdl3.dll >> package\make_libs.log 2>&1
emximp -o package\out\sdl3.lib sdl3.dll >> package\make_libs.log 2>&1
emximp -o package\out\sdl3.imp sdl3.dll >> package\make_libs.log 2>&1
echo ==== exit >> package\make_libs.log
