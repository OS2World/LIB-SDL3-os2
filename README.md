# SDL 3 for OS/2 and ArcaOS

[Simple DirectMedia Layer 3](https://libsdl.org) 3.4.22 ported to OS/2, with SDL3_image, SDL3_ttf,
SDL3_mixer and SDL3_net. The OS/2 drivers are ported from the SDL 2.32.8 OS/2 backend.

**Status: alpha.** Tried on ArcaOS in a VirtualBox machine only, not on real hardware.

| Library | Version | DLL |
|---|---|---|
| SDL 3 | 3.4.22 | `sdl3.dll` |
| SDL3_image | 3.4.10 | `sdl3img.dll` |
| SDL3_ttf | 3.2.2 | `sdl3ttf.dll` |
| SDL3_mixer | 3.2.6 (libxmp 4.7.4 built in) | `sdl3mix.dll` |
| SDL3_net | 3.2.0 | `sdl3net.dll` |

- Video: Presentation Manager window drawn through DIVE, software renderer.
- Audio: MMPM/2 DART, playback and recording.
- Joystick: GAME$ game port, including the virtual port of GAMEPAD.SYS.
- OpenGL: through `OSMesa8.dll` (Mesa for OS/2), loaded when it is needed.
- Not ported: GRADD/VMAN, window shapes, drag and drop, haptics, sensors, HIDAPI, camera.

`package/README.os2.txt` lists requirements, environment variables and what has been tried.

## Layout

| Path | What |
|---|---|
| `sdl3/` | SDL 3.4.22 sources with the OS/2 changes |
| `os2-sdl3.patch` | the same changes as a diff against upstream `release-3.4.22` |
| `Makefile.os2`, `build.cmd` | build `sdl3.dll` |
| `addons/` | the four satellite libraries and their build scripts |
| `package/` | import libraries, release zip and RPM scripts |
| `test/`, `addons/test/` | test programs |

## Building

Needs GCC 9.2, GNU make, the OS/2 Toolkit 4.5 headers and, for the add-ons, FreeType and libcx.
Python 3 runs the generator scripts.

The `.cmd` scripts expect the tree at `D:\Projects\LIBs\LIB-SDL3`; edit the paths to suit.

```
build.cmd
package\make_libs.cmd
cd addons
python gen.py
build.cmd image        (then ttf, mixer, net)
make_libs.cmd
```

Compile your own programs with `-mstackrealign`: OS/2 keeps the stack only 4-byte aligned and
GCC's SSE code expects 16.

## Licences

SDL and the satellite libraries use the zlib licence (`LICENSE.txt` here and in each folder).
libxmp uses the MIT licence (`addons/mixer/external/libxmp/docs/COPYING`).
The test media in `addons/test/` comes from the SDL_image and SDL_mixer sources.

OpenGL support was contributed by Jens (OS2World forum), who also reported the restore, FPU and
timer problems fixed in alpha 7.

The OS/2 drivers derive from the SDL2 OS/2 port (video and audio by Andrey Vasilkin, joystick by
Daniel Caetano).
