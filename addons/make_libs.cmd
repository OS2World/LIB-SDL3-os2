@echo off
rem Make the import libraries of the satellite DLLs.  Log: make_libs.log
set UNIXROOT=C:
set PATH=C:\usr\bin;%PATH%
D:
cd \Projects\LIBs\LIB-SDL3\addons
if not exist out mkdir out
echo ==== make_libs > make_libs.log
emximp -o out\sdl3img.a sdl3img.dll >> make_libs.log 2>&1
emximp -o out\sdl3img.lib sdl3img.dll >> make_libs.log 2>&1
emximp -o out\sdl3ttf.a sdl3ttf.dll >> make_libs.log 2>&1
emximp -o out\sdl3ttf.lib sdl3ttf.dll >> make_libs.log 2>&1
emximp -o out\sdl3mix.a sdl3mix.dll >> make_libs.log 2>&1
emximp -o out\sdl3mix.lib sdl3mix.dll >> make_libs.log 2>&1
emximp -o out\sdl3net.a sdl3net.dll >> make_libs.log 2>&1
emximp -o out\sdl3net.lib sdl3net.dll >> make_libs.log 2>&1
echo ==== exit >> make_libs.log
