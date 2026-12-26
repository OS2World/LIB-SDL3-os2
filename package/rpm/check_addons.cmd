@echo off
rem Test install of all SDL3 RPMs together, without installing.  Log: check_addons.log
set UNIXROOT=C:
set TZ=UTC0
set PATH=C:\usr\bin;%PATH%
D:
cd \Projects\LIBs\LIB-SDL3\package\rpm
echo ==== check > check_addons.log
rpm -U --test top/RPMS/pentium4/*.rpm top-addons/RPMS/pentium4/*.rpm >> check_addons.log 2>&1
if errorlevel 1 echo TEST FAILED >> check_addons.log
echo ==== done >> check_addons.log
