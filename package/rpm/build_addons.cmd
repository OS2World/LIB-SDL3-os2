@echo off
rem Build the satellite library RPMs from dist\ (run addons\make_dist.py first).  Log: build_addons.log
set UNIXROOT=C:
set TZ=UTC0
set PATH=C:\usr\bin;%PATH%
D:
cd \Projects\LIBs\LIB-SDL3\package\rpm
echo ==== build > build_addons.log
rpmbuild -bb --target pentium4-pc-os2-emx --define "_topdir D:/Projects/LIBs/LIB-SDL3/package/rpm/top-addons" --define "dist_dir D:/Projects/LIBs/LIB-SDL3/dist" sdl3-addons.spec >> build_addons.log 2>&1
echo ==== exit >> build_addons.log
