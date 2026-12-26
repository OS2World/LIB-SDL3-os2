@echo off
rem Build the sdl3 and sdl3-devel RPMs from dist\ (run make_dist.py first).  Log: build_rpm.log
set UNIXROOT=C:
set TZ=UTC0
set PATH=C:\usr\bin;%PATH%
D:
cd \Projects\LIBs\LIB-SDL3\package\rpm
echo ==== build_rpm %DATE% %TIME% > build_rpm.log
rpmbuild -bb --target pentium4-pc-os2-emx --define "_topdir D:/Projects/LIBs/LIB-SDL3/package/rpm/top" --define "stage D:/Projects/LIBs/LIB-SDL3/dist/sdl3-3.4.22-os2-a3" sdl3.spec >> build_rpm.log 2>&1
echo ==== exit >> build_rpm.log
