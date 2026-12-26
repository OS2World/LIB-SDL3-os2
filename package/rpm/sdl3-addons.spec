# Binary repack of the satellite libraries (see ../../addons).  %{dist_dir} is LIB-SDL3/dist.
%define __check_files %{nil}
%define debug_package %{nil}
%define __os_install_post %{nil}

Name:           sdl3-addons
Version:        3.4.22
Release:        0.1.a1
Summary:        Satellite libraries of SDL 3 for OS/2
License:        zlib
URL:            https://libsdl.org
AutoReqProv:    no

%description
Source package of SDL3_image, SDL3_ttf, SDL3_mixer and SDL3_net.

%package -n sdl3-image
Version:        3.4.10
Summary:        Image loading and saving for SDL 3 (alpha)
Requires:       sdl3 >= 3.4.22-0.2.a2, libc >= 0.1.14, libgcc >= 9.2.0
AutoReqProv:    no
%description -n sdl3-image
SDL3_image ported to OS/2 and ArcaOS.  Alpha quality.

%package -n sdl3-image-devel
Version:        3.4.10
Summary:        Headers and import libraries for SDL3_image
Requires:       sdl3-image = 3.4.10-0.1.a1, sdl3-devel
AutoReqProv:    no
%description -n sdl3-image-devel
Files for building programs against SDL3_image.

%package -n sdl3-ttf
Version:        3.2.2
Summary:        TrueType text rendering for SDL 3 (alpha)
Requires:       sdl3 >= 3.4.22-0.2.a2, libc >= 0.1.14, libgcc >= 9.2.0, freetype
AutoReqProv:    no
%description -n sdl3-ttf
SDL3_ttf ported to OS/2 and ArcaOS.  Alpha quality.

%package -n sdl3-ttf-devel
Version:        3.2.2
Summary:        Headers and import libraries for SDL3_ttf
Requires:       sdl3-ttf = 3.2.2-0.1.a1, sdl3-devel
AutoReqProv:    no
%description -n sdl3-ttf-devel
Files for building programs against SDL3_ttf.

%package -n sdl3-mixer
Version:        3.2.6
Release:        0.2.a2
Summary:        Audio mixing for SDL 3 (alpha)
Requires:       sdl3 >= 3.4.22-0.2.a2, libc >= 0.1.14, libgcc >= 9.2.0
AutoReqProv:    no
%description -n sdl3-mixer
SDL3_mixer ported to OS/2 and ArcaOS.  Alpha quality.

%package -n sdl3-mixer-devel
Version:        3.2.6
Release:        0.2.a2
Summary:        Headers and import libraries for SDL3_mixer
Requires:       sdl3-mixer = 3.2.6-0.2.a2, sdl3-devel
AutoReqProv:    no
%description -n sdl3-mixer-devel
Files for building programs against SDL3_mixer.

%package -n sdl3-net
Version:        3.2.0
Summary:        TCP and UDP networking for SDL 3 (alpha)
Requires:       sdl3 >= 3.4.22-0.2.a2, libc >= 0.1.14, libgcc >= 9.2.0, libcx
AutoReqProv:    no
%description -n sdl3-net
SDL3_net ported to OS/2 and ArcaOS.  Alpha quality.

%package -n sdl3-net-devel
Version:        3.2.0
Summary:        Headers and import libraries for SDL3_net
Requires:       sdl3-net = 3.2.0-0.1.a1, sdl3-devel
AutoReqProv:    no
%description -n sdl3-net-devel
Files for building programs against SDL3_net.

%install
rm -rf %{buildroot}
mkdir -p %{buildroot}/@unixroot/usr/lib
mkdir -p %{buildroot}/@unixroot/usr/include/SDL3_image %{buildroot}/@unixroot/usr/share/doc/sdl3-image
cp %{dist_dir}/sdl3_image-3.4.10-os2-a1/bin/sdl3img.dll %{dist_dir}/sdl3_image-3.4.10-os2-a1/lib/sdl3img.a %{dist_dir}/sdl3_image-3.4.10-os2-a1/lib/sdl3img.lib %{buildroot}/@unixroot/usr/lib/
cp %{dist_dir}/sdl3_image-3.4.10-os2-a1/include/SDL3_image/*.h %{buildroot}/@unixroot/usr/include/SDL3_image/
cp %{dist_dir}/sdl3_image-3.4.10-os2-a1/LICENSE.txt %{dist_dir}/sdl3_image-3.4.10-os2-a1/README.os2.txt %{buildroot}/@unixroot/usr/share/doc/sdl3-image/
mkdir -p %{buildroot}/@unixroot/usr/include/SDL3_ttf %{buildroot}/@unixroot/usr/share/doc/sdl3-ttf
cp %{dist_dir}/sdl3_ttf-3.2.2-os2-a1/bin/sdl3ttf.dll %{dist_dir}/sdl3_ttf-3.2.2-os2-a1/lib/sdl3ttf.a %{dist_dir}/sdl3_ttf-3.2.2-os2-a1/lib/sdl3ttf.lib %{buildroot}/@unixroot/usr/lib/
cp %{dist_dir}/sdl3_ttf-3.2.2-os2-a1/include/SDL3_ttf/*.h %{buildroot}/@unixroot/usr/include/SDL3_ttf/
cp %{dist_dir}/sdl3_ttf-3.2.2-os2-a1/LICENSE.txt %{dist_dir}/sdl3_ttf-3.2.2-os2-a1/README.os2.txt %{buildroot}/@unixroot/usr/share/doc/sdl3-ttf/
mkdir -p %{buildroot}/@unixroot/usr/include/SDL3_mixer %{buildroot}/@unixroot/usr/share/doc/sdl3-mixer
cp %{dist_dir}/sdl3_mixer-3.2.6-os2-a2/bin/sdl3mix.dll %{dist_dir}/sdl3_mixer-3.2.6-os2-a2/lib/sdl3mix.a %{dist_dir}/sdl3_mixer-3.2.6-os2-a2/lib/sdl3mix.lib %{buildroot}/@unixroot/usr/lib/
cp %{dist_dir}/sdl3_mixer-3.2.6-os2-a2/include/SDL3_mixer/*.h %{buildroot}/@unixroot/usr/include/SDL3_mixer/
cp %{dist_dir}/sdl3_mixer-3.2.6-os2-a2/LICENSE.txt %{dist_dir}/sdl3_mixer-3.2.6-os2-a2/README.os2.txt %{dist_dir}/sdl3_mixer-3.2.6-os2-a2/LICENSE-libxmp.txt %{buildroot}/@unixroot/usr/share/doc/sdl3-mixer/
mkdir -p %{buildroot}/@unixroot/usr/include/SDL3_net %{buildroot}/@unixroot/usr/share/doc/sdl3-net
cp %{dist_dir}/sdl3_net-3.2.0-os2-a1/bin/sdl3net.dll %{dist_dir}/sdl3_net-3.2.0-os2-a1/lib/sdl3net.a %{dist_dir}/sdl3_net-3.2.0-os2-a1/lib/sdl3net.lib %{buildroot}/@unixroot/usr/lib/
cp %{dist_dir}/sdl3_net-3.2.0-os2-a1/include/SDL3_net/*.h %{buildroot}/@unixroot/usr/include/SDL3_net/
cp %{dist_dir}/sdl3_net-3.2.0-os2-a1/LICENSE.txt %{dist_dir}/sdl3_net-3.2.0-os2-a1/README.os2.txt %{buildroot}/@unixroot/usr/share/doc/sdl3-net/

%files -n sdl3-image
/@unixroot/usr/lib/sdl3img.dll
/@unixroot/usr/share/doc/sdl3-image

%files -n sdl3-image-devel
/@unixroot/usr/lib/sdl3img.a
/@unixroot/usr/lib/sdl3img.lib
/@unixroot/usr/include/SDL3_image

%files -n sdl3-ttf
/@unixroot/usr/lib/sdl3ttf.dll
/@unixroot/usr/share/doc/sdl3-ttf

%files -n sdl3-ttf-devel
/@unixroot/usr/lib/sdl3ttf.a
/@unixroot/usr/lib/sdl3ttf.lib
/@unixroot/usr/include/SDL3_ttf

%files -n sdl3-mixer
/@unixroot/usr/lib/sdl3mix.dll
/@unixroot/usr/share/doc/sdl3-mixer

%files -n sdl3-mixer-devel
/@unixroot/usr/lib/sdl3mix.a
/@unixroot/usr/lib/sdl3mix.lib
/@unixroot/usr/include/SDL3_mixer

%files -n sdl3-net
/@unixroot/usr/lib/sdl3net.dll
/@unixroot/usr/share/doc/sdl3-net

%files -n sdl3-net-devel
/@unixroot/usr/lib/sdl3net.a
/@unixroot/usr/lib/sdl3net.lib
/@unixroot/usr/include/SDL3_net
