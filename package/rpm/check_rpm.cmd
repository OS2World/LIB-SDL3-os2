@echo off
rem Check the built RPMs without installing them.  Log: check_rpm.log
set UNIXROOT=C:
set PATH=C:\usr\bin;%PATH%
D:
cd \Projects\LIBs\LIB-SDL3\package\rpm
echo ==== check > check_rpm.log
echo == sdl3-3.4.22-0.2.a2.pentium4.rpm >> check_rpm.log
rpm -qpR top/RPMS/pentium4/sdl3-3.4.22-0.2.a2.pentium4.rpm >> check_rpm.log 2>&1
rpm -qlp top/RPMS/pentium4/sdl3-3.4.22-0.2.a2.pentium4.rpm >> check_rpm.log 2>&1
echo == sdl3-devel-3.4.22-0.2.a2.pentium4.rpm >> check_rpm.log
rpm -qpR top/RPMS/pentium4/sdl3-devel-3.4.22-0.2.a2.pentium4.rpm >> check_rpm.log 2>&1
rpm -qlp top/RPMS/pentium4/sdl3-devel-3.4.22-0.2.a2.pentium4.rpm >> check_rpm.log 2>&1
echo == test install >> check_rpm.log
rpm -U --test top/RPMS/pentium4/sdl3-3.4.22-0.2.a2.pentium4.rpm top/RPMS/pentium4/sdl3-devel-3.4.22-0.2.a2.pentium4.rpm >> check_rpm.log 2>&1
if errorlevel 1 echo TEST FAILED >> check_rpm.log
echo ==== done >> check_rpm.log
