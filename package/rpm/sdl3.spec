# Binary repack of the files built by ../../build.cmd (see build_rpm.cmd).
%define __check_files %{nil}
%define debug_package %{nil}
%define __os_install_post %{nil}

Name:           sdl3
Version:        3.4.22
Release:        0.3.a3
Summary:        Simple DirectMedia Layer 3 for OS/2 (alpha)
License:        zlib
URL:            https://libsdl.org
AutoReqProv:    no
Requires:       libc >= 0.1.14, libgcc >= 9.2.0

%description
SDL 3 ported to OS/2 and ArcaOS: Presentation Manager and DIVE video, DART audio,
game port joysticks.  Alpha quality.

%package devel
Summary:        Headers and import libraries for SDL 3
Requires:       sdl3 = %{version}-%{release}
AutoReqProv:    no

%description devel
Headers, import libraries and pkg-config file for building programs against SDL 3.

%install
rm -rf %{buildroot}
mkdir -p %{buildroot}/@unixroot/usr/lib/pkgconfig
mkdir -p %{buildroot}/@unixroot/usr/include/SDL3
mkdir -p %{buildroot}/@unixroot/usr/share/doc/sdl3
cp %{stage}/bin/sdl3.dll %{buildroot}/@unixroot/usr/lib/sdl3.dll
cp %{stage}/lib/sdl3.a %{stage}/lib/sdl3.lib %{buildroot}/@unixroot/usr/lib/
sed 's,^prefix=.*,prefix=/@unixroot/usr,' %{stage}/lib/pkgconfig/sdl3.pc > %{buildroot}/@unixroot/usr/lib/pkgconfig/sdl3.pc
cp %{stage}/include/SDL3/*.h %{buildroot}/@unixroot/usr/include/SDL3/
cp %{stage}/LICENSE.txt %{stage}/README.os2.txt %{buildroot}/@unixroot/usr/share/doc/sdl3/

%files
/@unixroot/usr/lib/sdl3.dll
/@unixroot/usr/share/doc/sdl3

%files devel
/@unixroot/usr/lib/sdl3.a
/@unixroot/usr/lib/sdl3.lib
/@unixroot/usr/lib/pkgconfig/sdl3.pc
/@unixroot/usr/include/SDL3
